# Material Test - Entry Scene Revision

## Entry scene
- The matrix and its SPEED/POWER scales occupy the left work area.
- Touching the matrix opens `menuMaterialParameters` directly; the former matrix-size popup and the separate PARAMETER TEST button are removed from this scene.
- The right-hand column contains four vertically aligned 115x59 controls:
  1. FRAME (orange gradient)
  2. START JOB (green gradient)
  3. CUT / ENGRAVE toggle (red / yellow gradient)
  4. EXIT (original blue bitmap)
- Header and footer drawing remain shared and unchanged.
- FRAME and START JOB remain blocked and only show a not-ready notice; no machine motion or G-code command is issued.

## Touch map
- Matrix/scales: Parameter Test page
- Mode button: toggles CUT / ENGRAVE
- FRAME: blocked notice
- START JOB: blocked notice
- Header SETUP: existing settings page
- EXIT: existing ExitButton handler

## Button assets
All four buttons are 115x59 RGB BMP files. FRAME and START JOB retain their glossy source artwork with hue-shifted button surfaces. CUT and ENGRAVE use the same glossy shell as the original blue EXIT button, recolored red/yellow and with replacement pictograms and labels.


## Follow-up corrections (2026-11-23)
- EXIT touch target is now explicitly entry 4 in the touch table, matching `K40_ExitButton_Init(4U, ...)`; SETUP moves to entry 5.
- EXIT artwork is redrawn after every central-scene refresh so toggling CUT/ENGRAVE or showing FRAME/START notices cannot erase it. The shared ExitButton callback and press/release behavior remain in use.
- Matrix moved right to x=62 and narrowed from 286 px to 250 px, leaving a dedicated 58 px lane for the SPEED labels. POWER scale values are compacted to numbers, with the percent unit in the POWER caption.
- CUT flash mapping was audited: `09_B_Cut.bmp` is present in the SD update folder and `sceneAssets[]` registers it at `MT_CUT_BUTTON_ADDR = 0x209000` (dedicated replacement slot); its replacement 0x6000 slot ends at 0x20F000; ENGRAVE remains at 0x1EF000. The four Material Test assets have distinct, non-overlapping 0x6000 slots. No incorrect index or address collision was found in source. If the physical display still shows a wrong CUT image after a full bitmap update, capture the update result and the rendered button to distinguish stale flash contents from rendering issues.


## Follow-up layout and CUT isolation
- The complete matrix/POWER block moves 8 px right and 8 px down; the SPEED heading is centered above the matrix border.
- SPEED values are vertically centered in each corresponding matrix row for all supported grid sizes.
- POWER values and caption move down with the matrix.
- CUT now uses a separate 0x6000 Flash slot at 0x209000; the SD filename and draw call remain explicit (`09_B_Cut` -> `MT_CUT_BUTTON_ADDR`). This isolates the CUT image from the previous Flash address.

## FIX4 – SPEED scale alignment

- Moved the SPEED heading above the left numeric SPEED scale, centered over its column rather than over the matrix.
- Vertically centered each SPEED value using the actual GUI font height (`BYTE_HEIGHT`, 24 px) against the exact top and bottom of its corresponding matrix row. This also keeps the text centered for 3x3, 5x5 and 7x7 grids; 7x7 cells are shorter than the font, so adjacent glyph boxes may approach/overlap slightly by design.
- No changes to matrix geometry, POWER scale, buttons, header, footer, touch areas, or Flash asset addresses.
- Not compiled or tested on physical hardware.
