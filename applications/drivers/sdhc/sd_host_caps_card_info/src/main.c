/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Microchip Technology Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief SD Host & Card Information App
 *
 * Displays host controller and SD card capabilities:
 * - Host controller specs (speed modes, DMA, voltage)
 * - Card identification (manufacturer, product, capacity)
 * - Current operating mode
 */

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/sdhc.h>
#include <zephyr/sd/sd.h>
#include <zephyr/sd/sd_spec.h>
#include <zephyr/sys/byteorder.h>
#include <zephyr/logging/log.h>
#include <string.h>
#include <stdio.h>

LOG_MODULE_REGISTER(sd_host_card_info, LOG_LEVEL_INF);

#if DT_HAS_CHOSEN(zephyr_sdhc)
#define SD_NODE DT_CHOSEN(zephyr_sdhc)
#elif DT_HAS_CHOSEN(zephyr_sdhc_spi_slot)
#define SD_NODE DT_CHOSEN(zephyr_sdhc_spi_slot)
#else
#error "No zephyr,sdhc or zephyr,sdhc-spi-slot chosen node defined."
#endif

#if DT_NODE_HAS_COMPAT(SD_NODE, zephyr_sdhc_spi_slot)
#define SD_DRIVER_NAME "SD-SPI"
#else
#define SD_DRIVER_NAME "Native-SD"
#endif

#define CARD_WAIT_TIMEOUT_MS  30000
#define CARD_POLL_INTERVAL_MS 500
#define INIT_RETRIES          3
#define INIT_RETRY_DELAY_MS   500

static const struct device *sd_dev = DEVICE_DT_GET(SD_NODE);
static struct sd_card card;
static struct sdhc_host_props host_props;

static char g_manufacturer[32];
static char g_product_name[6];

static const char *sd_get_card_type_name(uint32_t capacity_mb, uint32_t card_flags)
{
	if (capacity_mb > 32 * 1024) {
		return "SDXC";
	}
	if (card_flags & SD_HIGH_CAPACITY_FLAG) {
		return "SDHC";
	}
	return "SDSC";
}

/*
 * Manufacturer ID lookup from SD Card Association registry.
 * Returns ID hex string for unknown manufacturers.
 */
static const char *sd_get_manufacturer_name(uint8_t mid, char *buf, size_t buf_len)
{
	const char *name = NULL;

	switch (mid) {
	case 0x01:
		name = "Panasonic";
		break;
	case 0x02:
		name = "Toshiba";
		break;
	case 0x03:
	case 0x30:
		name = "SanDisk";
		break;
	case 0x13:
		name = "KingMax";
		break;
	case 0x18:
		name = "Infineon";
		break;
	case 0x1B:
		name = "Samsung";
		break;
	case 0x1D:
		name = "AData";
		break;
	case 0x27:
		name = "Phison";
		break;
	case 0x28:
		name = "Lexar";
		break;
	case 0x31:
		name = "Silicon Power";
		break;
	case 0x41:
		name = "Kingston";
		break;
	case 0x6F:
		name = "STMicroelectronics";
		break;
	case 0x74:
		name = "Transcend";
		break;
	case 0x76:
		name = "Patriot";
		break;
	case 0x82:
		name = "Sony";
		break;
	case 0xAD:
		name = "Hynix";
		break;
	case 0xFE:
		name = "Micron";
		break;
	default:
		break;
	}

	if (name != NULL) {
		return name;
	}

	/* Unknown MID: return hex string so user can identify */
	snprintf(buf, buf_len, "MID:0x%02X", mid);
	return buf;
}

static void sd_sanitize_ascii_field(char *str)
{
	for (; *str != '\0'; str++) {
		if (*str < 0x20 || *str > 0x7E || *str == '"' || *str == '\\') {
			*str = '?';
		}
	}
}

static void sd_parse_cid(const uint32_t cid[4], char *manufacturer, size_t manufacturer_len,
			 char *product, size_t product_len)
{
	uint8_t mid = (uint8_t)((cid[3] & 0xFF000000U) >> 24);
	char mid_buf[16];

	strncpy(manufacturer, sd_get_manufacturer_name(mid, mid_buf, sizeof(mid_buf)),
		manufacturer_len - 1);
	manufacturer[manufacturer_len - 1] = '\0';

	if (product_len > 0) {
		product[0] = '\0';
	}
	if (product_len >= 6) {
		product[0] = (char)(cid[3] & 0x000000FFU);
		product[1] = (char)((cid[2] & 0xFF000000U) >> 24);
		product[2] = (char)((cid[2] & 0x00FF0000U) >> 16);
		product[3] = (char)((cid[2] & 0x0000FF00U) >> 8);
		product[4] = (char)(cid[2] & 0x000000FFU);
		product[5] = '\0';
		sd_sanitize_ascii_field(product);
	}
}

static int send_select_card(struct sd_card *c, uint32_t arg)
{
	struct sdhc_command cmd = {0};

	cmd.opcode = SD_SELECT_CARD;
	cmd.arg = arg;
	cmd.response_type = (arg != 0) ? SD_RSP_TYPE_R1 : SD_RSP_TYPE_NONE;
	cmd.retries = CONFIG_SD_CMD_RETRIES;
	cmd.timeout_ms = CONFIG_SD_CMD_TIMEOUT;

	return sdhc_request(c->sdhc, &cmd, NULL);
}

/*
 * SD-SPI mode: CMD10 returns CID as 16-byte data block (not in response register).
 * Response is R1 + data token + 16 bytes CID + CRC.
 */
static int read_cid_spi(struct sd_card *c, uint32_t *cid)
{
	struct sdhc_command cmd = {0};
	struct sdhc_data data = {0};
	uint32_t cid_be[4];
	int ret;

	cmd.opcode = SD_SEND_CID;
	cmd.arg = 0;
	cmd.response_type = SD_SPI_RSP_TYPE_R1;
	cmd.retries = CONFIG_SD_CMD_RETRIES;
	cmd.timeout_ms = CONFIG_SD_CMD_TIMEOUT;

	data.block_size = 16;
	data.blocks = 1;
	data.data = cid_be;
	data.timeout_ms = CONFIG_SD_CMD_TIMEOUT;

	ret = sdhc_request(c->sdhc, &cmd, &data);
	if (ret != 0) {
		return ret;
	}

	/* CID arrives big-endian, swap to host order */
	for (int i = 0; i < 4; i++) {
		cid[3 - i] = sys_be32_to_cpu(cid_be[i]);
	}

	return 0;
}

static int read_cid_native(struct sd_card *c, uint32_t *cid)
{
	struct sdhc_command cmd = {0};
	uint32_t rca_arg = (uint32_t)c->relative_addr << 16;
	int ret, reselect_ret;

	ret = send_select_card(c, 0);
	if (ret != 0) {
		send_select_card(c, rca_arg);
		return ret;
	}

	cmd.opcode = SD_SEND_CID;
	cmd.arg = rca_arg;
	cmd.response_type = SD_RSP_TYPE_R2;
	cmd.retries = CONFIG_SD_CMD_RETRIES;
	cmd.timeout_ms = CONFIG_SD_CMD_TIMEOUT;
	ret = sdhc_request(c->sdhc, &cmd, NULL);
	if (ret == 0) {
		memcpy(cid, cmd.response, 16);
	}

	reselect_ret = send_select_card(c, rca_arg);
	if (reselect_ret != 0) {
		LOG_ERR("Failed to reselect card after CID read: %d", reselect_ret);
		return reselect_ret;
	}

	return ret;
}

static int read_cid_register(struct sd_card *c, uint32_t *cid)
{
	if (c->host_props.is_spi) {
		return read_cid_spi(c, cid);
	}
	return read_cid_native(c, cid);
}

/*
 * SD-SPI mode: sdhc_card_present() always returns 1 (no CD pin).
 * Detect "no card" from init failure and wait for insertion.
 */
static int sd_init_with_retry(const struct device *dev, struct sd_card *sd_card)
{
	uint32_t elapsed = 0;
	bool waiting_for_card = false;
	int ret;

	/* Native mode: check card detect first */
	if (!sd_card->host_props.is_spi) {
		if (sdhc_card_present(dev) != 1) {
			LOG_INF("No card detected. Please insert SD card...");
			waiting_for_card = true;

			while (sdhc_card_present(dev) != 1) {
				if (elapsed >= CARD_WAIT_TIMEOUT_MS) {
					LOG_ERR("Timeout waiting for card insertion");
					return -ETIMEDOUT;
				}
				k_msleep(CARD_POLL_INTERVAL_MS);
				elapsed += CARD_POLL_INTERVAL_MS;
			}

			LOG_INF("Card detected!");
			sdhc_hw_reset(dev);
			k_msleep(100);
		}
	}

	/* Try init with retries */
	for (int attempt = 1; attempt <= INIT_RETRIES; attempt++) {
		LOG_INF("Initializing card (attempt %d/%d)...", attempt, INIT_RETRIES);

		ret = sd_init(dev, sd_card);
		if (ret == 0) {
			return 0;
		}

		LOG_WRN("Card init failed: %d", ret);

		/* SD-SPI mode: init failure likely means no card */
		if (sd_card->host_props.is_spi && !waiting_for_card) {
			LOG_INF("No media found. Please insert SD card...");
			waiting_for_card = true;
		}

		if (attempt < INIT_RETRIES) {
			k_msleep(INIT_RETRY_DELAY_MS);
		}
	}

	/* SD-SPI mode: wait for card insertion and retry */
	if (sd_card->host_props.is_spi && waiting_for_card) {
		elapsed = 0;
		while (elapsed < CARD_WAIT_TIMEOUT_MS) {
			k_msleep(CARD_POLL_INTERVAL_MS);
			elapsed += CARD_POLL_INTERVAL_MS;

			ret = sd_init(dev, sd_card);
			if (ret == 0) {
				LOG_INF("Card detected and initialized!");
				return 0;
			}
		}
		LOG_ERR("Timeout waiting for card insertion");
		return -ETIMEDOUT;
	}

	return ret;
}

static void display_host_card_caps(void)
{
	uint64_t capacity_bytes;
	uint32_t capacity_mb;
	const char *card_type;

	LOG_INF("");
	LOG_INF("HOST CARD CAPABILITIES");

	/* Host info */
	LOG_INF("Host Frequency: %u kHz - %u MHz", host_props.f_min / 1000,
		host_props.f_max / 1000000);
	LOG_INF("Host Bus Width: 4-bit=%s, 8-bit=%s", host_props.bus_4_bit_support ? "YES" : "no",
		host_props.host_caps.bus_8_bit_support ? "YES" : "no");
	LOG_INF("Host Voltage: 3.3V=%s, 3.0V=%s, 1.8V=%s",
		host_props.host_caps.vol_330_support ? "YES" : "no",
		host_props.host_caps.vol_300_support ? "YES" : "no",
		host_props.host_caps.vol_180_support ? "YES" : "no");
	LOG_INF("Host Speed: HS=%s, SDR50=%s, SDR104=%s, DDR50=%s",
		host_props.host_caps.high_spd_support ? "YES" : "no",
		host_props.host_caps.sdr50_support ? "YES" : "no",
		host_props.host_caps.sdr104_support ? "YES" : "no",
		host_props.host_caps.ddr50_support ? "YES" : "no");
	LOG_INF("Host DMA: SDMA=%s, ADMA2=%s", host_props.host_caps.sdma_support ? "YES" : "no",
		host_props.host_caps.adma_2_support ? "YES" : "no");

	/* Card info */
	capacity_bytes = (uint64_t)card.block_count * card.block_size;
	capacity_mb = (uint32_t)(capacity_bytes / (1024 * 1024));
	card_type = sd_get_card_type_name(capacity_mb, card.flags);

	LOG_INF("");
	LOG_INF("SD CARD INFORMATION");
	LOG_INF("Manufacturer: %s", g_manufacturer);
	LOG_INF("Product: %s", g_product_name);
	LOG_INF("Type: %s", card_type);
	LOG_INF("Capacity: %u MB", capacity_mb);
	LOG_INF("Block Size: %u bytes", card.block_size);
	LOG_INF("Card Speed: SDR12=%s, HS=%s, SDR50=%s, SDR104=%s, DDR50=%s",
		(card.switch_caps.bus_speed & UHS_SDR12_BUS_SPEED) ? "YES" : "no",
		(card.switch_caps.bus_speed & HIGH_SPEED_BUS_SPEED) ? "YES" : "no",
		(card.switch_caps.bus_speed & UHS_SDR50_BUS_SPEED) ? "YES" : "no",
		(card.switch_caps.bus_speed & UHS_SDR104_BUS_SPEED) ? "YES" : "no",
		(card.switch_caps.bus_speed & UHS_DDR50_BUS_SPEED) ? "YES" : "no");
}

static void display_current_config(void)
{
	const char *timing;

	switch (card.card_speed) {
	case SD_TIMING_SDR12:
		timing = "SDR12 (Default)";
		break;
	case SD_TIMING_SDR25:
		timing = "SDR25 (High-Speed)";
		break;
	case SD_TIMING_SDR50:
		timing = "SDR50 (UHS-I)";
		break;
	case SD_TIMING_SDR104:
		timing = "SDR104 (UHS-I)";
		break;
	case SD_TIMING_DDR50:
		timing = "DDR50 (UHS-I)";
		break;
	default:
		timing = "Unknown";
		break;
	}

	LOG_INF("");
	LOG_INF("CURRENT OPERATING MODE");
	LOG_INF("Timing: %s", timing);
	LOG_INF("Bus Width: %s", (card.bus_io.bus_width == SDHC_BUS_WIDTH4BIT) ? "4-bit" : "1-bit");
	LOG_INF("Clock: %u MHz", card.bus_io.clock / 1000000);
}

static int init_card(void)
{
	int ret;
	uint32_t cid[4] = {0};

	ret = sd_init_with_retry(sd_dev, &card);
	if (ret != 0) {
		LOG_ERR("Card initialization failed: %d", ret);
		return ret;
	}

	if (read_cid_register(&card, cid) == 0) {
		sd_parse_cid(cid, g_manufacturer, sizeof(g_manufacturer), g_product_name,
			     sizeof(g_product_name));
	} else {
		strncpy(g_manufacturer, "Unknown", sizeof(g_manufacturer));
		strncpy(g_product_name, "?????", sizeof(g_product_name));
	}

	uint32_t capacity_mb =
		(uint32_t)((uint64_t)card.block_count * card.block_size / (1024 * 1024));

	LOG_INF("Card initialized: %s %s (%u MB)", g_manufacturer, g_product_name, capacity_mb);
	return 0;
}

int main(void)
{
	int ret;

	k_msleep(500);

	if (!device_is_ready(sd_dev)) {
		LOG_ERR("SD device not ready");
		return -ENODEV;
	}
	LOG_INF("SD device: %s", sd_dev->name);

	ret = sdhc_get_host_props(sd_dev, &host_props);
	if (ret != 0) {
		LOG_ERR("Failed to get host properties: %d", ret);
		return ret;
	}

	/* Need host_props for SPI detection in init */
	card.host_props = host_props;

	ret = init_card();
	if (ret != 0) {
		LOG_ERR("Card initialization failed");
		return ret;
	}

	display_host_card_caps();
	display_current_config();

	return 0;
}
