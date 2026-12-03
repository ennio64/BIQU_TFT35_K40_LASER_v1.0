# Material Test – Defaults scene implementation (2026-11-26)

## Scope

Replaces the former secondary Material Test parameter settings flow with the supplied `09_P_DefaultTestMatParams.bmp` scene. The WP25 reference archive is not modified; this implementation is in the working package.

## Scene fields

The Defaults page contains 14 editable values:

- CUT: Min Speed 200, Max Speed 1200, Min Power 10%, Max Power 100%.
- ENGRAVE: Min Speed 200, Max Speed 1200, Min Power 10%, Max Power 100%.
- TEST AREA: H 60 mm, W 80 mm.
- TEXT: Speed 1200, Power 50%.
- CUTTING PERIMETER: Speed 200, Power 100%.

Touch hitboxes follow the user's final coordinate table, translated by the 55 px shared top-bar offset. BACK uses x=344, y=251, w=130, h=38 in native screen coordinates.

## Behaviour

- The Defaults scene is opened from the DEF control on Material Parameters.
- Each accepted edit is saved immediately to internal STM32 Flash.
- BACK returns to Material Parameters and applies the saved defaults to the current test parameters.
- CUT and ENGRAVE retain separate Min/Max Speed and Min/Max Power defaults. Changing mode applies the corresponding four mode-specific values.
- TEXT and CUTTING PERIMETER have independent speed and power values and are used by the job generator.
- Factory defaults are used if no valid MTD1 record exists.
- Invalid combinations are rejected before the shared calibration/settings Flash page is erased.

## Persistence layout

The existing final 2 KiB STM32 internal-Flash page is shared by touch calibration and controller settings. The new record uses a marker at `SETTING_ADDRESS + 8` and fourteen 32-bit Flash words starting at `SETTING_ADDRESS + 12`. This stays within the existing page and preserves the existing calibration and options words. The record is validated on read; corrupt or unsupported records fall back to factory defaults.

## SPI Flash assets

- `09_P_TestMatParam.bmp`: 0x210000, 480x240, slot 0x39000.
- `09_P_Tastierino.bmp`: 0x249000, 480x219, slot 0x36000.
- matrix assets and pressed states occupy 0x27F000–0x28E000.
- `09_P_DefaultTestMatParams.bmp`: 0x28E000, 480x240, slot 0x39000.
- Material Test monitor moved to 0x2C7000, slot 0x39000, ending at WORD font base 0x300000.

## Verification

Host regression suite passes, including GRBL communication, parseACK, MaterialTestJob CUT/ENGRAVE, UI modal/touch checks, popup policy, 14-field defaults/persistence/geometry checks, pixel alphabet and monitor redraw checks. Changed C translation units pass host GCC syntax-only checks. The host GCC emits expected pointer-width warnings for memory-mapped STM32 Flash addresses in `flashStore.c`; a target ARM/PlatformIO build and on-device Flash/touch verification were not available in this environment.

## UI alignment and BACK assets — follow-up

- Both `09_P_TestMatParam.bmp` and `09_P_DefaultTestMatParams.bmp` are drawn 4 px higher (Y origin 55 → 51). Their scene touch rectangles and matrix-selection bitmap Y coordinates are shifted by the same 4 px; the common header SETUP hitbox is unchanged.
- The Defaults artwork is installed under the firmware naming convention `09_P_DefaultTestMatParams.bmp`; the boot asset table uses the same stem.
- Both `09_B_Back_Yellow.bmp` and `09_B_Back.bmp` are included in the SD `TFT35/bmp` folder. The yellow asset remains the one registered/used by the current scene; the base asset is included but intentionally not used.
