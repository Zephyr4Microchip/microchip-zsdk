<!--
SPDX-FileCopyrightText: Copyright (c) 2026 Microchip Technology Inc.
SPDX-License-Identifier: Apache-2.0
-->

# Filesystem R/W App

Pattern-based read/write verification with throughput metrics.

## Overview

This application verifies data integrity and measures filesystem throughput.

Configuration (defaults):

- File Size: 20 MB
- Buffer Size: 64 KB
- Iterations: 320

The app:

1. Fills a buffer with 8 test patterns
2. Writes the buffer repeatedly to create the test file
3. Reads back and verifies data integrity
4. Reports throughput (MB/s) and time (ms)

Supports Native-SD, SD-SPI, Flash, and RAM disk backends via DT auto-detection.

> **Note:** The buffer is aligned to `CONFIG_SDHC_BUFFER_ALIGNMENT` (typically
> 32 bytes for cache-line alignment). Devices with more SRAM can increase the
> buffer size (e.g., 128 KB or 256 KB) via Kconfig for better throughput.

### Throughput measurement

Throughput is measured at the filesystem level (FatFS), so the figures include
filesystem overhead and reflect real end-to-end application throughput rather
than raw block-device speed:

- The **write** figure times the write loop together with the `fs_sync()` flush
  and `fs_close()`, so the actual persist-to-card cost is counted (an
  `fs_write()` alone only copies into the FatFS buffer).
- The **read** figure is taken after an unmount/remount so data is fetched from
  the card rather than from cached filesystem state left warm by the write.
- Timing uses the kernel uptime clock (`k_uptime_get()`).

## Test Patterns

The buffer is filled with 8 patterns to test different bit conditions:

- 0x00 (zeros), 0xFF (ones)
- 0x55, 0xAA (alternating bits)
- 0x0F, 0xF0 (nibble patterns)
- 0x33, 0xCC (2-bit patterns)

## Requirements

- Board with disk media (SD card, eMMC, Flash, etc.)
- Media formatted with FAT32 or exFAT
- Serial terminal at 115200 baud

## Building and Running

### Native SD Mode

```bash
west build -p always -b pic32ck_sg01_cult microchip-zsdk/applications/drivers/sdhc/fs_read_write
west build -p always -b pic32ck_gc01_cult microchip-zsdk/applications/drivers/sdhc/fs_read_write
west build -p always -b sam_e54_xpro microchip-zsdk/applications/drivers/sdhc/fs_read_write
west flash
```

### SD-SPI Mode (with overlay)

```bash
west build -p always -b pic32ck_sg01_cult microchip-zsdk/applications/drivers/sdhc/fs_read_write -- -DDTC_OVERLAY_FILE=boards/mchp_pic32ck_sg01_cult_spi.overlay

west build -p always -b pic32ck_gc01_cult microchip-zsdk/applications/drivers/sdhc/fs_read_write -- -DDTC_OVERLAY_FILE=boards/mchp_pic32ck_gc01_cult_spi.overlay

west build -p always -b sam_e54_xpro microchip-zsdk/applications/drivers/sdhc/fs_read_write -- -DDTC_OVERLAY_FILE=boards/mchp_sam_e54_xpro_sdhc_spi.overlay
```

## Sample Output

The output below is only an example of the log format; the numbers do not
represent an actual test result. Throughput and time depend on the media used.

```console
[00:00:00.524,000] <inf> fs_read_write: Initializing disk (attempt 1/3)...
[00:00:01.547,000] <inf> fs_read_write: Disk initialized
[00:00:01.569,000] <inf> fs_read_write: Mounting FAT filesystem (attempt 1/3)...
[00:00:01.578,000] <inf> fs_read_write: Mounted at /SD:
[00:00:01.585,000] <inf> fs_read_write:
[00:00:01.590,000] <inf> fs_read_write: Running: 20MB file, 64KB buffer, 320 iterations
[00:00:01.600,000] <inf> fs_read_write: Writing...
[00:00:06.000,000] <inf> fs_read_write: Reading and verifying...
[00:00:10.100,000] <inf> fs_read_write: Write: 4.5 MB/s (4400 ms)
[00:00:10.110,000] <inf> fs_read_write: Read:  4.9 MB/s (4100 ms)
```
