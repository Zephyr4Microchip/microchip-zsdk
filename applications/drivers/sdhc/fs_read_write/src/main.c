/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Microchip Technology Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief Filesystem Read/Write App
 *
 * Filesystem application using disk access APIs:
 * - Writes pattern data, reads back, and verifies integrity
 * - Reports throughput metrics
 *
 * Prerequisites: Media must be formatted with FAT32 or exFAT filesystem.
 */

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/disk.h>
#include <zephyr/storage/disk_access.h>
#include <zephyr/fs/fs.h>
#include <zephyr/logging/log.h>
#include <ff.h>
#include <string.h>

LOG_MODULE_REGISTER(fs_read_write, LOG_LEVEL_INF);

/* Auto-detect disk type from devicetree chosen nodes */
#if DT_HAS_CHOSEN(zephyr_sdhc)
#define DISK_NAME   "SD"
#define MOUNT_POINT "/SD:"
#define MEDIA_TYPE  "SD"
#if DT_NODE_HAS_COMPAT(DT_CHOSEN(zephyr_sdhc), zephyr_sdhc_spi_slot)
#define DRIVER_MODE "SD-SPI"
#else
#define DRIVER_MODE "Native-SD"
#endif
#elif DT_HAS_CHOSEN(zephyr_sdhc_spi_slot)
#define DISK_NAME   "SD"
#define MOUNT_POINT "/SD:"
#define MEDIA_TYPE  "SD"
#define DRIVER_MODE "SD-SPI"
#elif DT_HAS_CHOSEN(zephyr_flash_controller)
#define DISK_NAME   "NAND"
#define MOUNT_POINT "/NAND:"
#define MEDIA_TYPE  "Flash"
#define DRIVER_MODE "Flash"
#else
#define DISK_NAME   "RAM"
#define MOUNT_POINT "/RAM:"
#define MEDIA_TYPE  "RAM"
#define DRIVER_MODE "RAM"
#endif

#define MEDIA_WAIT_TIMEOUT_MS  30000
#define MEDIA_POLL_INTERVAL_MS 500
#define INIT_RETRIES           3
#define INIT_RETRY_DELAY_MS    500

#define TEST_FILE MOUNT_POINT "/fs_test.bin"

/* File size and buffer size from Kconfig (defaults: 20 MB file, 64 KB buffer) */
#define FILE_SIZE   CONFIG_FS_FILE_SIZE
#define BUFFER_SIZE CONFIG_FS_READ_WRITE_BUFFER_SIZE

struct pattern_info {
	uint8_t value;
	const char *name;
};

static const struct pattern_info patterns[] = {
	{0x00, "zeros"}, {0xFF, "ones"}, {0x55, "0x55"}, {0xAA, "0xAA"},
	{0x0F, "0x0F"},  {0xF0, "0xF0"}, {0x33, "0x33"}, {0xCC, "0xCC"},
};

#define NUM_PATTERNS ARRAY_SIZE(patterns)

static FATFS fat_fs;
static struct fs_mount_t mp = {
	.type = FS_FATFS,
	.fs_data = &fat_fs,
	.mnt_point = MOUNT_POINT,
};

static uint8_t __aligned(CONFIG_SDHC_BUFFER_ALIGNMENT) data_buf[BUFFER_SIZE];

static int disk_init_with_retry(const char *disk_name)
{
	int ret;
#if DT_HAS_CHOSEN(zephyr_sdhc) || DT_HAS_CHOSEN(zephyr_sdhc_spi_slot)
	uint32_t elapsed = 0;
	int status;
#endif

	for (int attempt = 1; attempt <= INIT_RETRIES; attempt++) {
		LOG_INF("Initializing disk (attempt %d/%d)...", attempt, INIT_RETRIES);

#if DT_HAS_CHOSEN(zephyr_sdhc) || DT_HAS_CHOSEN(zephyr_sdhc_spi_slot)
		/* Media wait only for SD - Flash/RAM are always present */
		status = disk_access_status(disk_name);
		if (status == DISK_STATUS_NOMEDIA) {
			LOG_INF("No media found. Please insert SD card...");
			while (disk_access_status(disk_name) == DISK_STATUS_NOMEDIA) {
				if (elapsed >= MEDIA_WAIT_TIMEOUT_MS) {
					LOG_ERR("Timeout waiting for media insertion");
					return -ETIMEDOUT;
				}
				k_msleep(MEDIA_POLL_INTERVAL_MS);
				elapsed += MEDIA_POLL_INTERVAL_MS;
			}
			LOG_INF("Media detected!");
		}
#endif

		ret = disk_access_init(disk_name);
		if (ret == 0) {
			LOG_INF("Disk initialized");
			return 0;
		}

		LOG_WRN("Disk init failed: %d", ret);

		if (attempt < INIT_RETRIES) {
			k_msleep(INIT_RETRY_DELAY_MS);
		}
	}

	return ret;
}

static int fs_mount_with_retry(void)
{
	int ret;

	for (int attempt = 1; attempt <= INIT_RETRIES; attempt++) {
		LOG_INF("Mounting FAT filesystem (attempt %d/%d)...", attempt, INIT_RETRIES);

		ret = fs_mount(&mp);
		if (ret == 0) {
			LOG_INF("Mounted at %s", MOUNT_POINT);
			return 0;
		}

		LOG_WRN("Mount failed: %d", ret);

		if (attempt < INIT_RETRIES) {
			LOG_INF("Retrying... (ensure media is FAT formatted)");
			k_msleep(INIT_RETRY_DELAY_MS);

			disk_access_ioctl(DISK_NAME, DISK_IOCTL_CTRL_DEINIT, NULL);
			disk_access_init(DISK_NAME);
		}
	}

	LOG_ERR("Failed to mount filesystem. Media may need FAT formatting.");
	return ret;
}

static int run_test(void)
{
	struct fs_file_t file;
	ssize_t ret;
	int64_t start_ms, write_ms, read_ms;
	uint32_t iterations = FILE_SIZE / BUFFER_SIZE;
	uint32_t pattern_chunk_size = BUFFER_SIZE / NUM_PATTERNS;
	bool verified = true;
	uint32_t write_mbps_x10, read_mbps_x10;

	LOG_INF("");
	LOG_INF("Running: %uMB file, %uKB buffer, %u iterations", FILE_SIZE / (1024 * 1024),
		BUFFER_SIZE / 1024, iterations);

	/* Fill buffer with patterns */
	for (int p = 0; p < NUM_PATTERNS; p++) {
		memset(&data_buf[p * pattern_chunk_size], patterns[p].value, pattern_chunk_size);
	}

	/* Write phase */
	LOG_INF("Writing...");

	fs_file_t_init(&file);
	ret = fs_open(&file, TEST_FILE, FS_O_CREATE | FS_O_WRITE);
	if (ret != 0) {
		LOG_ERR("Open for write failed: %zd", ret);
		return -1;
	}

	/*
	 * Measure actual card write throughput using the kernel uptime clock
	 * (k_uptime_get), which is reliable on this SoC. The timing/timing.h
	 * cycle-counter API was found to under-report by ~47x here.
	 *
	 * Time the full persist path: the write loop, the fs_sync() flush, AND
	 * fs_close(). fs_write() only copies into the FatFS buffer; data is not
	 * guaranteed on the card until it is flushed, and FatFS/ELM may defer the
	 * final metadata/data flush to fs_close(). Timing through close ensures
	 * the real card-write cost is counted.
	 */
	start_ms = k_uptime_get();
	for (uint32_t i = 0; i < iterations; i++) {
		ret = fs_write(&file, data_buf, BUFFER_SIZE);
		if (ret != BUFFER_SIZE) {
			LOG_ERR("Write failed at iter %u: %zd", i, ret);
			verified = false;
			break;
		}
	}
	if (verified) {
		ret = fs_sync(&file);
		if (ret != 0) {
			LOG_ERR("Sync failed: %zd", ret);
			verified = false;
		}
	}
	fs_close(&file);
	write_ms = k_uptime_get() - start_ms;

	if (!verified) {
		fs_unlink(TEST_FILE);
		return -1;
	}

	/*
	 * Drop all cached filesystem state before the read phase so the read
	 * loop fetches from the card, not from the FatFS window / disk buffers
	 * left warm by the write. Unmount + remount is the reliable way to do
	 * this through the filesystem API.
	 */
	ret = fs_unmount(&mp);
	if (ret != 0) {
		LOG_ERR("Unmount before read failed: %d", ret);
		fs_unlink(TEST_FILE);
		return -1;
	}
	ret = fs_mount(&mp);
	if (ret != 0) {
		LOG_ERR("Remount before read failed: %d", ret);
		return -1;
	}

	/* Read and verify phase */
	LOG_INF("Reading and verifying...");

	fs_file_t_init(&file);
	ret = fs_open(&file, TEST_FILE, FS_O_READ);
	if (ret != 0) {
		LOG_ERR("Open for read failed: %zd", ret);
		fs_unlink(TEST_FILE);
		return -1;
	}

	/*
	 * Accumulate only the fs_read() time (kernel uptime clock); keep the
	 * byte-pattern verification outside the timed region so it does not
	 * inflate the read result.
	 */
	read_ms = 0;
	for (uint32_t i = 0; i < iterations; i++) {
		start_ms = k_uptime_get();
		ret = fs_read(&file, data_buf, BUFFER_SIZE);
		read_ms += k_uptime_get() - start_ms;

		if (ret != BUFFER_SIZE) {
			LOG_ERR("Read failed at iter %u: %zd", i, ret);
			verified = false;
			break;
		}

		/* Verify by checking each pattern region (not timed) */
		for (int p = 0; p < NUM_PATTERNS; p++) {
			uint8_t *region = &data_buf[p * pattern_chunk_size];

			for (uint32_t j = 0; j < pattern_chunk_size; j++) {
				if (region[j] != patterns[p].value) {
					LOG_ERR("Data mismatch at iter %u, pattern %d, offset %u",
						i, p, j);
					verified = false;
					break;
				}
			}
			if (!verified) {
				break;
			}
		}
		if (!verified) {
			break;
		}
	}

	fs_close(&file);
	fs_unlink(TEST_FILE);

	if (!verified) {
		LOG_ERR("FAILED");
		return -1;
	}

	/*
	 * Throughput in 0.1 MB/s units: (bytes / 1MB) / (ms / 1000) * 10.
	 * Guard against a zero elapsed time (sub-millisecond, should not happen
	 * for a 20 MB transfer to a real card).
	 */
	if (write_ms <= 0) {
		write_ms = 1;
	}
	if (read_ms <= 0) {
		read_ms = 1;
	}
	write_mbps_x10 = (uint32_t)(((uint64_t)FILE_SIZE * 10 * 1000) /
				    ((uint64_t)(1024 * 1024) * (uint64_t)write_ms));
	read_mbps_x10 = (uint32_t)(((uint64_t)FILE_SIZE * 10 * 1000) /
				   ((uint64_t)(1024 * 1024) * (uint64_t)read_ms));

	/* Display results (throughput at filesystem level, incl. FS overhead) */
	LOG_INF("Write: %u.%u MB/s (%lld ms)", write_mbps_x10 / 10, write_mbps_x10 % 10, write_ms);
	LOG_INF("Read:  %u.%u MB/s (%lld ms)", read_mbps_x10 / 10, read_mbps_x10 % 10, read_ms);

	return 0;
}

int main(void)
{
	int ret;

	k_msleep(500);

	ret = disk_init_with_retry(DISK_NAME);
	if (ret != 0) {
		LOG_ERR("Disk initialization failed: %d", ret);
		return ret;
	}

	ret = fs_mount_with_retry();
	if (ret != 0) {
		return ret;
	}

	/* Run test */
	run_test();

	fs_unmount(&mp);

	return 0;
}
