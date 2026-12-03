# WP17 MAIN 1 / MAIN 2 - build and verification status

## Included changes

- MAIN 1 retains its original six-button dispatch and original destination scenes.
- `main2Active` selects the MAIN 2 overlay and its separate touch dispatch.
- Touching the logo toggles the two icon configurations in the same six cells.
- STOP remains visible and uses its original touch area and handler in both modes.
- MAIN 2 includes the tracked GRBL actions documented in `MAIN2_IMPLEMENTATION.md`.
- The controller monitor reads `$110`, `$111`, `$112` and `$130`, `$131`, `$132` sequentially during startup/reconnection.

## Deliberately unbound MAIN 2 controls

The former FREE slot now opens Material Test. AIR/EXHAUST opens the existing Air/Fume page. JOB remains visual-only until its page/action is implemented. The LASER MONITOR button and its SD update BMP have been removed. CABIN LIGHT is shared between MAIN 1 and MAIN 2 and uses one command/state.

## Host verification performed

Run from the project root:

```sh
bash tests/run_host_tests.sh
```

Result in this work session:

- `GrblComm tests passed; logs=3`
- `parseACK tests passed; logs=13`

A GCC `-fsyntax-only` check was also run for the modified source modules. It completed without errors. It emitted the two existing host-width warnings for pointer-to-32-bit DMA register assignments in `ui_draw.c`.

## Target build not performed here

This environment does not contain PlatformIO or `arm-none-eabi-gcc`, so this package has **not** been target-compiled for STM32 and has not been tested on the physical TFT/controller.

For the target build, open the folder containing `platformio.ini` (the project root) in VS Code/PlatformIO and run:

```sh
platformio run -e BIGTREE_TFT35_V1_2
```

Do not run PlatformIO from the `Copy to SD Card root directory to update` folder. The SD update folder is a separate delivery payload, not the PlatformIO project root.

## SD update notes

Copy the contents of `Copy to SD Card root directory to update` to the SD card root, preserving the `TFT35/bmp` folder structure. The ten new `00_B_*` images are included in the bitmap update list. The update progress total is 159 loader operations.

The initial CABIN LIGHT icon state is OFF because the existing controller status protocol does not report the state of output P0. After a user command, the icon only changes on a successful `ok` response.
