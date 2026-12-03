# Material Test scene - rebuild status (2026-11-23)

## Implemented in source
- Keeps the shared top and bottom fascia: the scene restores the same `C_TOP_BAR` and `C_BOTTOM_BAR` assets as the other scenes and does not clear/draw over them during normal scene redraws.
- Refreshes the live connection indicator in the upper fascia and controller status in the lower fascia through `MAINPAGE_DrawStatus()`.
- Keeps the common SETUP control in the header and routes its touch target to `menuSettings`.
- Removes the duplicate MATERIAL TEST title and any duplicate SETUP label from the central scene.
- Matrix is drawn in the central work area. Touching the matrix opens a popup with 3x3, 5x5, 7x7; 5x5 is selected on every scene entry.
- Removes matrix-size buttons from the parameter area.
- Uses one CUT/ENGRAVE toggle control. Two distinct 115x59 BMPs are loaded into SPI flash and alternated in the same position; CUT is the entry default.
- FRAME and START JOB are now loaded as their own 115x59 BMPs and drawn in the right-hand column. Their actions remain blocked; no machine motion or G-code is sent.
- The parameter area is replaced by a PARAMETER TEST navigation button. Parameter editing takes place on a dedicated page; `09_P_MaterialTest.bmp` is retained only as a source asset and is no longer registered for SPI flash loading or copied to the SD update payload.
- Button hit boxes and EXIT placement are aligned to the bitmap positions; shared header/footer remain intact.

## Material Test assets
- `09_B_Cut.bmp` -> `0x1E9000`, 115x59
- `09_B_Engrave.bmp` -> `0x1EF000`, 115x59
- `09_B_Frame.bmp` -> `0x1F5000`, 115x59
- `09_B_StartJob.bmp` -> `0x1FB000`, 115x59
- `09_P_MaterialTest.bmp` -> `0x201000` (legacy reserved slot; not loaded by this build), 300x46

All five assets are registered in `boot.c` and copied into `TFT35/bmp` for SD-card update. The panel occupies a 0x8000-byte flash slot; each 115x59 button occupies a 0x6000-byte slot. The bitmap update progress total was increased to account for the three additional assets.

## Validation
- Static source and archive checks: run for asset presence, names, dimensions, registration, and address-range overlap.
- PlatformIO firmware build: not run; PlatformIO is not installed in this environment.
- Physical TFT rendering/touch validation: not run. The device must still be checked for correct colors, image decode, and touch alignment.


## Dedicated parameter page (2026-11-23)
- The compact parameter-panel BMP has been removed from the Material Test overview. It is replaced by a PARAMETER TEST navigation button.
- PARAMETER TEST opens a separate page with large SPEED MIN/MAX and POWER MIN/MAX controls, matrix-size selection (3x3/5x5/7x7), and CUT/ENGRAVE mode.
- BACK returns to the Material Test overview. Settings persist while moving between the two pages.
- Values are UI settings only; START JOB and FRAME remain blocked and no machine motion/G-code is issued.
- Touch positions and physical TFT rendering still require device validation.


## Material Parameters and numeric keypad artwork (2026-11-23)
- `menuMaterialParameters()` now uses the user-supplied `09_P_TestMatParam.bmp` for the parameter page and `09_P_Tastierino.bmp` for numeric entry. The BMPs are drawn only in the central region; the common `C_TOP_BAR` and `C_BOTTOM_BAR` are loaded exactly as in `MaterialTest.c`, with `MAINPAGE_DrawStatus()` maintaining the live footer.
- Tapping SPEED MIN/MAX, POWER MIN/MAX/TEXT, WIDTH or HEIGHT replaces the central artwork with the keypad BMP. The parameter caption and current/editing value are overlaid with the firmware's existing 12x24 BYTE font. ENTER applies only values within the field limits; CLR and backspace edit the temporary input.
- The parameter page touch map also retains the common header SETUP action. BACK returns to the Material Test scene. Matrix choices update the shared `gridSize` setting.
- Added `powerText` to `MATERIAL_TEST_SETTINGS`; defaults now match the approved artwork: speed 200/1200, power 10/100, text power 50, area 80x60 mm.
- Added the two BMPs to the SD update directory and `MaterialTestAssets/`. `boot.c` registers both names for RGB565 conversion.
- Flash map: `09_P_TestMatParam.bmp` -> `0x210000` (480x225, 216000-byte RGB565 payload, 0x36000-byte allocation); `09_P_Tastierino.bmp` -> `0x246000` (480x219, 210240-byte RGB565 payload, 0x36000-byte allocation). Both ranges end before `WORD_ADDR` at `0x300000` and do not overlap the BYTE font reservation or existing Material Test buttons.
- Bitmap update progress total increased by two entries (162 to 164).
- Static checks include BMP header/dimensions/payload, registration names, flash-slot overlap, and source integration. Firmware compilation and physical touch/render verification remain pending where toolchain/device are unavailable.
