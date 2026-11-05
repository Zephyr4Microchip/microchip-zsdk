# Microchip zSDK Out-of-Tree Tests

Out-of-tree Zephyr test definitions for Microchip devices, maintained in the
zSDK

## Overview

Upstream Zephyr does not accept test coverage for every member of a device
family (it keeps one representative board per family in a given test). The
Microchip zSDK provides coverage across the full set of supported MIcrochip
boards. The directory holds out-of-tree test definitions so the Microchip
board list can grow independently of what upstream carries.

Each `tests.yaml` here mirrors the path of an upstream Zephyr test
application but contains only the test scenarios applicable to Microchip
boards, merged from upstream and downstream sources so no scenario or
platform is lost.

The directory layout mirrors `zephyr/tests/drivers/`:

```
tests/drivers/<peripheral>/<test_application>/tests.yaml
```

Only the `tests.yaml` is kept out-of-tree. The actual test sources,
`CMakeLists.txt`, `prj.conf`, and overlays continue to live in the upstream
Zephyr tree; twister is pointed at them with `--alt-config-root`.

## Supported boards

| Board                                          | Identifier          |
|------------------------------------------------|---------------------|
| PIC32CK GC01 Curiosity Ultra Development Board | `pic32ck_gc01_cult` |
| PIC32CK SG01 Curiosity Ultra Development Board | `pic32ck_sg01_cult` |
| PIC32CM GC00 Curiosity Pro Development Board   | `pic32cm_gc00_cpro` |
| PIC32CM JH01 Curiosity Pro Evaluation Kit      | `pic32cm_jh01_cpro` |
| PIC32CM SG00 Curiosity Pro Development Board   | `pic32cm_sg00_cpro` |
| PIC32CX SG41 Curiosity Ultra Evaluation Board  | `pic32cx_sg41_cult` |
| PIC32CX SG61 Curiosity Ultra Evaluation Board  | `pic32cx_sg61_cult` |
| PIC32CZ CA80 Curiosity Ultra Development Board | `pic32cz_ca80_cult` |
| PIC32CZ CA90 Curiosity Ultra Development Board | `pic32cz_ca90_cult` |
| SAM E54 Xplained Pro Evaluation Kit            | `sam_e54_xpro`      |

## Directory structure

Each peripheral has its own directory. A directory with `tests.yaml` files
has Microchip-applicable coverage; an empty directory is a placeholder for a
peripheral that has no applicable upstream test yet.

```
tests/drivers/
├── adc/
│   ├── adc_accuracy_test/tests.yaml
│   ├── adc_api/tests.yaml
│   └── adc_error_cases/tests.yaml
├── counter/
│   ├── counter_basic_api/tests.yaml
│   └── counter_seconds/tests.yaml
├── i2c/
│   ├── i2c_api/tests.yaml
│   ├── i2c_async/tests.yaml
│   └── ...
└── <peripheral>/<test_application>/tests.yaml
```

## Running the tests

Run twister from the Zephyr tree, pointing `--alt-config-root` at this
directory so the Microchip `tests.yaml` files are used in place of the
upstream ones.

Build and run a single scenario on hardware:

```sh
west twister \
  -p <board> \
  -T tests/drivers/<peripheral>/<test_application> \
  -s <scenario> \
  --alt-config-root ../microchip-zsdk/tests/drivers/<peripheral>/<test_application> \
  --device-testing --device-serial <COM_PORT> \
  -O <output_dir>
```

Example — counter basic API on the PIC32CM JH01 CURIOSITY PRO:

```sh
west twister \
  -p pic32cm_jh01_cpro \
  -T tests/drivers/counter/counter_basic_api \
  -s drivers.counter.basic_api.mchp_tcc_24_16 \
  --alt-config-root ../microchip-zsdk/tests/drivers/counter/counter_basic_api \
  --device-testing --device-serial COM22 \
  -O c:/out
```

## Adding a new test

1. Create the directory mirroring the upstream path:
   `tests/drivers/<peripheral>/<test_application>/`.
2. Add a `tests.yaml` containing only the scenarios that apply to Microchip
   boards, listing the supported board identifiers under `platform_allow`.
3. Confirm the corresponding test sources exist in the upstream Zephyr tree.
4. Run the scenario with twister (Running the tests) to validate.
