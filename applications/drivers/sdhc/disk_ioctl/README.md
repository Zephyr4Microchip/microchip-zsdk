<!--
SPDX-FileCopyrightText: Copyright (c) 2026 Microchip Technology Inc.
SPDX-License-Identifier: Apache-2.0
-->

# Disk IOCTL App

Demonstrate disk IOCTL operations.

## Overview

This application demonstrates all disk IOCTL operations:

1. `DISK_IOCTL_CTRL_INIT` - Initialize the disk
2. `DISK_IOCTL_GET_SECTOR_COUNT` - Query total sectors
3. `DISK_IOCTL_GET_SECTOR_SIZE` - Query sector size (typically 512 bytes)
4. `DISK_IOCTL_GET_ERASE_BLOCK_SZ` - Query erase block granularity
5. `DISK_IOCTL_CTRL_SYNC` - Flush pending operations
6. `DISK_IOCTL_CTRL_DEINIT` - De-initialize the disk
7. Re-initialization cycle

Supports Native-SD, SD-SPI, Flash, and RAM disk backends via DT auto-detection.

## Requirements

- Board with disk media (SD card, eMMC, Flash, etc.)
- Serial terminal at 115200 baud

## Building and Running

### Native SD Mode

```bash
west build -p always -b pic32ck_sg01_cult microchip-zsdk/applications/drivers/sdhc/disk_ioctl
west build -p always -b pic32ck_gc01_cult microchip-zsdk/applications/drivers/sdhc/disk_ioctl
west build -p always -b sam_e54_xpro microchip-zsdk/applications/drivers/sdhc/disk_ioctl
west flash
```

### SD-SPI Mode (with overlay)

```bash
west build -p always -b pic32ck_sg01_cult microchip-zsdk/applications/drivers/sdhc/disk_ioctl -- -DDTC_OVERLAY_FILE=boards/mchp_pic32ck_sg01_cult_spi.overlay

west build -p always -b pic32ck_gc01_cult microchip-zsdk/applications/drivers/sdhc/disk_ioctl -- -DDTC_OVERLAY_FILE=boards/mchp_pic32ck_gc01_cult_spi.overlay

west build -p always -b sam_e54_xpro microchip-zsdk/applications/drivers/sdhc/disk_ioctl -- -DDTC_OVERLAY_FILE=boards/mchp_sam_e54_xpro_sdhc_spi.overlay
```

## Sample Output

Output below is illustrative; capacity and sector count depend on the media used.

```console
[00:00:00.500,000] <inf> disk_ioctl: Initializing disk (attempt 1/3)...
[00:00:00.600,000] <inf> disk_ioctl: Disk initialized
[00:00:00.610,000] <inf> disk_ioctl:
[00:00:00.615,000] <inf> disk_ioctl: DISK IOCTL OPERATIONS
[00:00:00.620,000] <inf> disk_ioctl: IOCTL Command: GET_SECTOR_COUNT: 31116288
[00:00:00.625,000] <inf> disk_ioctl: IOCTL Command: GET_SECTOR_SIZE: 512 bytes
[00:00:00.630,000] <inf> disk_ioctl: Disk Capacity: 15193 MB
[00:00:00.635,000] <inf> disk_ioctl: IOCTL Command: GET_ERASE_BLOCK_SZ: 1 sectors
[00:00:00.640,000] <inf> disk_ioctl: IOCTL Command: CTRL_SYNC: OK
[00:00:00.645,000] <inf> disk_ioctl: Re-initializing disk...
[00:00:00.650,000] <inf> disk_ioctl: IOCTL Command: CTRL_DEINIT: OK
[00:00:00.850,000] <inf> disk_ioctl: Re-init: OK
```
