<!--
SPDX-FileCopyrightText: Copyright (c) 2026 Microchip Technology Inc.
SPDX-License-Identifier: Apache-2.0
-->

# SD Host & Card Info App

Display SD host controller and card capabilities.

## Overview

This application displays host controller and SD card capabilities:

1. Host controller specs (frequency, bus width, voltage, speed modes, DMA)
2. Card identification (manufacturer, product, capacity)
3. Current operating mode (timing, clock, bus width)

Supports both Native-SD and SD-SPI modes with hotplug detection.

## Requirements

- Board with SD host controller (`zephyr,sdhc` or `zephyr,sdhc-spi-slot`)
- SD/SDHC/SDXC card
- Serial terminal at 115200 baud

## Building and Running

### Native SD Mode

```bash
west build -p always -b pic32ck_sg01_cult microchip-zsdk/applications/drivers/sdhc/sd_host_caps_card_info
west build -p always -b pic32ck_gc01_cult microchip-zsdk/applications/drivers/sdhc/sd_host_caps_card_info
west build -p always -b sam_e54_xpro microchip-zsdk/applications/drivers/sdhc/sd_host_caps_card_info
west flash
```

### SPI Mode (with overlay)

```bash
west build -p always -b pic32ck_sg01_cult microchip-zsdk/applications/drivers/sdhc/sd_host_caps_card_info -- -DDTC_OVERLAY_FILE=boards/mchp_pic32ck_sg01_cult_spi.overlay

west build -p always -b pic32ck_gc01_cult microchip-zsdk/applications/drivers/sdhc/sd_host_caps_card_info -- -DDTC_OVERLAY_FILE=boards/mchp_pic32ck_gc01_cult_spi.overlay

west build -p always -b sam_e54_xpro microchip-zsdk/applications/drivers/sdhc/sd_host_caps_card_info -- -DDTC_OVERLAY_FILE=boards/mchp_sam_e54_xpro_sdhc_spi.overlay
```

## Sample Output

Output below is illustrative; host controller specs are fixed properties of
the board, but card manufacturer, product, capacity, and the negotiated
operating mode depend on the SD card used.

```console
[00:00:00.500,000] <inf> sd_host_card_info: SD device: sdhc@45000000
[00:00:00.510,000] <inf> sd_host_card_info: Initializing card (attempt 1/3)...
[00:00:01.200,000] <inf> sd_host_card_info: Card initialized: SanDisk SS08G (7580 MB)
[00:00:01.210,000] <inf> sd_host_card_info:
[00:00:01.215,000] <inf> sd_host_card_info: HOST CARD CAPABILITIES
[00:00:01.220,000] <inf> sd_host_card_info: Host Frequency: 400 kHz - 50 MHz
[00:00:01.225,000] <inf> sd_host_card_info: Host Bus Width: 4-bit=YES, 8-bit=no
[00:00:01.230,000] <inf> sd_host_card_info: Host Voltage: 3.3V=YES, 3.0V=YES, 1.8V=no
[00:00:01.235,000] <inf> sd_host_card_info: Host Speed: HS=YES, SDR50=no, SDR104=no, DDR50=no
[00:00:01.240,000] <inf> sd_host_card_info: Host DMA: SDMA=YES, ADMA2=YES
[00:00:01.245,000] <inf> sd_host_card_info:
[00:00:01.250,000] <inf> sd_host_card_info: SD CARD INFORMATION
[00:00:01.255,000] <inf> sd_host_card_info: Manufacturer: SanDisk
[00:00:01.260,000] <inf> sd_host_card_info: Product: SS08G
[00:00:01.265,000] <inf> sd_host_card_info: Type: SDHC
[00:00:01.270,000] <inf> sd_host_card_info: Capacity: 7580 MB
[00:00:01.275,000] <inf> sd_host_card_info: Block Size: 512 bytes
[00:00:01.280,000] <inf> sd_host_card_info: Card Speed: SDR12=YES, HS=YES, SDR50=no, SDR104=no, DDR50=no
[00:00:01.285,000] <inf> sd_host_card_info:
[00:00:01.290,000] <inf> sd_host_card_info: CURRENT OPERATING MODE
[00:00:01.295,000] <inf> sd_host_card_info: Timing: SDR25 (High-Speed)
[00:00:01.300,000] <inf> sd_host_card_info: Bus Width: 4-bit
[00:00:01.305,000] <inf> sd_host_card_info: Clock: 50 MHz
```
