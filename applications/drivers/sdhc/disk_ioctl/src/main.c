/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Microchip Technology Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief Disk IOCTL App
 *
 * Demonstrates disk IOCTL operations:
 * - DISK_IOCTL_CTRL_INIT: Initialize the disk
 * - DISK_IOCTL_GET_SECTOR_COUNT: Query total sectors
 * - DISK_IOCTL_GET_SECTOR_SIZE: Query sector size (typically 512 bytes)
 * - DISK_IOCTL_GET_ERASE_BLOCK_SZ: Query erase block granularity
 * - DISK_IOCTL_CTRL_SYNC: Flush pending operations
 * - DISK_IOCTL_CTRL_DEINIT: De-initialize the disk
 *
 * This app shows the basic disk access API usage pattern.
 */

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/disk.h>
#include <zephyr/storage/disk_access.h>
#include <zephyr/logging/log.h>
#include <string.h>

LOG_MODULE_REGISTER(disk_ioctl, LOG_LEVEL_INF);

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

int main(void)
{
	int ret;
	uint32_t sector_count = 0;
	uint32_t sector_size = 0;
	uint32_t erase_block_sz = 0;

	k_msleep(500);

	ret = disk_init_with_retry(DISK_NAME);
	if (ret != 0) {
		LOG_ERR("Disk initialization failed: %d", ret);
		return ret;
	}

	LOG_INF("");
	LOG_INF("DISK IOCTL OPERATIONS");

	ret = disk_access_ioctl(DISK_NAME, DISK_IOCTL_GET_SECTOR_COUNT, &sector_count);
	if (ret != 0) {
		LOG_ERR("GET_SECTOR_COUNT: failed (%d)", ret);
		return ret;
	}
	LOG_INF("IOCTL Command: GET_SECTOR_COUNT: %u", sector_count);

	ret = disk_access_ioctl(DISK_NAME, DISK_IOCTL_GET_SECTOR_SIZE, &sector_size);
	if (ret != 0) {
		LOG_ERR("GET_SECTOR_SIZE: failed (%d)", ret);
		return ret;
	}
	LOG_INF("IOCTL Command: GET_SECTOR_SIZE: %u bytes", sector_size);

	uint64_t capacity_bytes = (uint64_t)sector_count * sector_size;
	uint32_t capacity_mb = (uint32_t)(capacity_bytes / (1024 * 1024));

	LOG_INF("Disk Capacity: %u MB", capacity_mb);

	ret = disk_access_ioctl(DISK_NAME, DISK_IOCTL_GET_ERASE_BLOCK_SZ, &erase_block_sz);
	if (ret != 0) {
		LOG_ERR("GET_ERASE_BLOCK_SZ: failed (%d)", ret);
		return ret;
	}
	LOG_INF("IOCTL Command: GET_ERASE_BLOCK_SZ: %u sectors", erase_block_sz);

	ret = disk_access_ioctl(DISK_NAME, DISK_IOCTL_CTRL_SYNC, NULL);
	if (ret != 0) {
		LOG_ERR("CTRL_SYNC: failed (%d)", ret);
		return ret;
	}
	LOG_INF("IOCTL Command: CTRL_SYNC: OK");

	LOG_INF("Re-initializing disk...");
	ret = disk_access_ioctl(DISK_NAME, DISK_IOCTL_CTRL_DEINIT, NULL);
	if (ret != 0) {
		LOG_ERR("CTRL_DEINIT: failed (%d)", ret);
		return ret;
	}
	LOG_INF("IOCTL Command: CTRL_DEINIT: OK");

	ret = disk_access_init(DISK_NAME);
	if (ret != 0) {
		LOG_ERR("Re-init: failed (%d)", ret);
		return ret;
	}
	LOG_INF("Re-init: OK");

	return 0;
}
