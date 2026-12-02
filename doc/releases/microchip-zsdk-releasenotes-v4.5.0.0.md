# Microchip zSDK v4.5.0.0 Release Notes

Microchip zSDK v4.5.0.0 is based on the Zephyr v4.5.0 release, integrated with Microchip-specific
enhancements, board support, and driver improvements that are not yet available in upstream Zephyr.

For the changes in upstream Zephyr, refer to the
[Zephyr v4.5.0 release notes](https://docs.zephyrproject.org/latest/releases/release-notes-4.5.html).

## Release Highlights

- Added **dsPIC33A architecture support**: new `dspic` architecture, MPLAB XC-DSC toolchain, dsPIC33A
  SoC series and the dsPIC33A Curiosity board
- **8 new board supports** added, including the **PIC32CZ CA91 Curiosity Ultra**
- Enabled the **I-cache and D-cache** at boot on the PIC32CZ CA family, with D-cache maintenance in
  the DMA G3 driver
- Added **ARM9 (ARM926EJ-S)** core and MMU support for the SAM9X60 and SAM9X7 MPU devices
- Added **XLCDC** and **LVDSC** display drivers for SAM9X75 and SAMA7D65
- Added the **camera capture pipeline** (image sensor controller, MIPI CSI-2 host, CSI-2
  demultiplexer) for SAMA7G5
- Added the **MUSB** USB device controller core and the USBHS G1 glue driver
- Added **NAND flash** support (NFC, PMECC, SAM NAND) with the SMC and EBI memory controllers
- Added **PTC** touch input and **Event System** drivers
- Added **MCUboot firmware upgrade over UART (MDFU)** and **SDHC** zSDK applications

## Changelog

### New Board Support

The following boards are added in zSDK v4.5.0.0:

| Board | Description | Family |
|-------|-------------|--------|
| dspic33a_curiosity | dsPIC33A Curiosity (DSPIC33AK128MC106) | dsPIC33A (DSC) |
| pic32cz_ca91_cult | PIC32CZ CA91 Curiosity Ultra | PIC32CZ CA (MCU) |
| pic32cz_ca70_cult | PIC32CZ CA70 Curiosity Ultra | PIC32CZ CA (MCU) |
| pic32ck_sg01_cnano | PIC32CK SG01 Curiosity Nano | PIC32CK SG/GC (MCU) |
| sam9x60_cpro | SAM9X60 Curiosity Pro | SAM9X6 (MPU) |
| sama7d65_cpro | SAMA7D65 Curiosity Pro Kit | SAMA7D6 (MPU) |
| sama7g54_cpro | SAMA7G54 Curiosity Pro Kit | SAMA7G5 (MPU) |
| sama5d27_som1_ek1 | SAMA5D27-SOM1-EK1 (from upstream Zephyr v4.5.0) | SAMA5D2 (MPU) |

The pic32ck_gc01_cult, pic32ck_sg01_cult, pic32cm_gc00_cpro and pic32cm_sg00_cpro boards, added in
zSDK v4.4.0.0, are now part of upstream Zephyr v4.5.0.

### Architecture and Toolchain

- **dsPIC33A**: Added the `dspic` architecture with the dsPIC33A core implementation, headers and
  build system integration
- **dsPIC33A**: Added the dsPIC33 SoC family, the dsPIC33A series and the devicetree bindings
- **XC-DSC**: Added the MPLAB XC-DSC toolchain (compiler, linker and bintools)
- **ARM9**: Added ARM926EJ-S (ARMv5) core and MMU support for the SAM9X60 and SAM9X7 SoCs

### New Drivers

| Driver | Description |
|--------|-------------|
| Timer | Added dsPIC33A system timer driver |
| GPIO | Added dsPIC33A GPIO driver |
| Pinctrl | Added dsPIC33A pin controller driver |
| GPIO | Added GPIO G2 driver for PIC32CZ CA |
| Serial | Added UART/USART drivers for Microchip devices |
| Clock Control | Added PMC clock driver for SAM MPU devices |
| ADC | Added ADC G2 multi-core driver and ADC G3 driver |
| DMA | Added XDMAC driver for SAMA7D65 |
| MSPI | Added MSPI G1 driver |
| Flash | Added NFC, PMECC and SAM NAND flash drivers |
| Memory Controller | Added SMC and EBI drivers |
| Display | Added XLCDC and LVDSC drivers |
| Video | Added SAMA7G5 image sensor controller, MIPI CSI-2 host and CSI-2 demultiplexer drivers |
| USB | Added MUSB device controller core and USBHS G1 glue driver |
| Input | Added PTC (Peripheral Touch Controller) driver |
| Event System | Added Event System G1 driver, with GPIO and interrupt controller support |

### Driver Enhancements

- **Cache**: I-cache and D-cache enabled at boot on PIC32CZ CA; the vector table is relocated to the BFM
- **DMA**: D-cache maintenance for the DMA G3 driver on PIC32CZ CA
- **DMA**: Scatter-gather transfer support in the SAM XDMAC driver
- **ADC**: ADC G2 driver updated for PIC32CK SG/GC
- **Clock Control**: Flash wait state support for PIC32CZ CA; SAMA5D2, SAM9X6 and SAM9X7 PMC clock support
- **Counter**: TC G2 driver updated for SAMA7D65
- **Ethernet**: GMAC G1 driver updates; OA TC6 level-triggered interrupt, error recovery and device reset
- **HWInfo**: HWInfo G1 driver support for PIC32CM SG/GC and PIC32CZ CA
- **Interrupt Controller**: EIC G1 driver support for PIC32CZ CA; secure support in the EIC driver
- **Reset**: RSTC G1 driver support for PIC32CZ CA
- **SDHC**: SAM SDMMC driver updates
- **SPI**: Flexcom SPI driver updates
- **Timer**: PIT G1 timer uses the generic timer core in tickless mode
- **USB**: MUSB ISO endpoint support

### Driver Bug Fixes

- **DMA**: Fixed the pending length reported from a stale CHSTATBC in the DMA G3 driver
- **Clock Control**: Fixed PIC32CZ CA clocking and a data bus error; reset the PIC32CM SG/GC clock state
  on warm boot
- **Counter**: Fixed the shared IRQ on PIC32CM JH and the TCC init return value
- **Entropy**: Rounded up the wait time in the TRNG G2 driver
- **GPIO**: Fixed dsPIC33A active-low pins
- **Interrupt Controller**: Fixed the NMI pin lookup on non-JH SoCs
- **SDHC**: Fixed timeout and response handling in the SDHC G1 driver
- **Serial**: Fixed the parity handling of the SERCOM G1 UART driver
- **Timer**: Fixed the dsPIC33A system timer timeout overflow
- **USB**: Fixed MUSB bulk transfer queue handling

### Twister Tests

- **Clock Control, GPIO, Pinctrl, UART**: Test support for the new PIC32CZ CA70, CA91 and PIC32CK SG01
  Curiosity Nano boards
- **Counter, PWM, SPI, UART, Watchdog**: Updated test entries and overlays for Microchip boards
- **DMA**: Test support for PIC32CZ CA80/CA90
- **I2C, Flash, SD, Entropy, MSPI**: Test support for multiple Microchip boards
- **Display, Video**: Test support for the SAM MPU display and camera drivers

### Tools

- **MPLAB IPE** is now the default `west flash` runner for PIC32C boards (upstream Zephyr v4.5.0);
  use `--runner jlink` to Flash/Debug with J-Link
- Added MPLAB X auto-discovery to the MPLAB IPE runner

### Samples

- XLCDC layers sample for SAM9X75 Curiosity
- Video capture configuration for SAMA7G54-EK
- Touch sample for PIC32CM JH with the QT7 board
- Event System sample
- ADC sample overlays for PIC32CK SG/GC, PIC32CZ CA80/CA90 and SAMA7 boards
- USB CDC ACM bridge overlays for PIC32CK SG01 and GC01

### zSDK Applications

- Added an MCUboot firmware upgrade application using the Microchip Device Firmware Update (MDFU)
  protocol over UART, with no debug probe needed for the upgrade.
  - **Path:** `applications/mcuboot/mcuboot_mdfu`
  - **Documentation:** [`applications/mcuboot/mcuboot_mdfu/README.md`](../../applications/mcuboot/mcuboot_mdfu/README.md)
- Added SDHC applications for SD card disk access and file system read/write.
  - **Path:** `applications/drivers/sdhc`

## Supported Boards

For detailed board documentation, refer to the
[Microchip Boards Documentation](https://zephyr4microchip.github.io/doc-microchip-zephyr/boards/microchip/index.html).

## Known Issues

- With the D-cache enabled on PIC32CZ CA, the DMA G3 driver supports a single block per transfer.
  A configuration with more than one block returns `-ENOTSUP`.
- The DMA scatter-gather test (`tests/drivers/dma/scatter_gather`) fails on the
  `pic32cz_ca80_cult` board.
- With the MPLAB XC-DSC toolchain, builds that enable `CONFIG_SHELL` fail:
  - Files that include `net_buf.h`, which the shell backend uses, do not compile.
  - The default kernel shell commands (`CONFIG_KERNEL_SHELL`) do not link.

  `CONFIG_SHELL` is not enabled by default, so default builds are not affected.

## How to Get the Code

```bash
west init -m https://github.com/Zephyr4Microchip/microchip-zsdk --mr v4.5.0.0 mchp_zephyrproject
cd mchp_zephyrproject
west update
```
