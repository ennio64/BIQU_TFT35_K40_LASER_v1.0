# WP17 MAIN 1 / MAIN 2 implementation

## Display model

The firmware continues to use one physical MAIN screen. `main2Active` is the
single mode flag in `TFT35/src/User/Menu/MainPage.c`:

- `false`: MAIN 1, original WP17 navigation and original touch dispatch.
- `true`: MAIN 2, new overlay icons and the Main2-specific touch dispatcher.

A touch in the logo box (x=202..476, y=49..154) toggles the flag. The six icon
cells use the same x/y coordinates in both modes. No full-screen redraw is
performed for the swap; only those six cells are overwritten. The coordinate
panel, top/bottom bars, logo box, settings touch area, MPos/WPos toggle and STOP
remain shared. STOP is not redrawn by the swap and remains active in both modes.

## MAIN 2 button cells

| Position | Image(s) | Behavior |
|---|---|---|
| (6,160) | `00_B_TestMat.bmp` | Visual button; action intentionally unbound |
| (124,160) | `00_B_JOB.bmp` | Visual button; action intentionally unbound |
| (242,160) | `00_B_LASER_MONITOR.bmp` | Visual button; action intentionally unbound |
| (360,160) | `00_B_CABIN_LIGHT_OFF/ON.bmp` | Toggle output P0 |
| (6,225) | `00_B_HOLD_YELLOW.bmp` / `00_B_CYCLE_START_GREEN.bmp` | GRBL Feed Hold / Cycle Start |
| (124,225) | `00_B_LOCK_RED.bmp`, `00_B_LOCK_YELLOW.bmp`, `00_B_UNLOCK_GREEN.bmp` | `$X` unlock and status indication |
| (242,225) | existing STOP 232x60 BMP | Shared STOP, unchanged |

The three unbound controls do not issue guessed commands or open unrelated
pages. The project has no unambiguous FREE mode, JOB manager or Laser Monitor
page/command contract yet; their images are ready and their slot/touch areas
are reserved.

## Dynamic behavior

### HOLD / CYCLE START

The button image follows the controller-reported state. When GRBL reports
`Hold`, the green CYCLE START image is displayed and a touch sends real-time
`~`. In all other fresh states, the yellow HOLD image is displayed and a touch
sends real-time `!`. The state changes only after the next controller status
report, not merely because the touch was received.

### LOCK / UNLOCK

The green open-lock image is shown only when a fresh controller status is
available and the state is not `Alarm`. When the controller is in `Alarm`,
the closed red LOCK image is shown for 750 ms and the closed yellow LOCK image
for 250 ms, repeating. A stale/disconnected controller is treated as not
confirmed unlocked and uses the same red/yellow fail-safe indication. Touching
LOCK while a fresh `Alarm` status is present submits `$X` through the tracked
GRBL command queue. Green is restored only when a later controller status
confirms a non-Alarm state.

### CABIN LIGHT

The button alternates between OFF and ON. OFF -> ON submits `M64 P0`; ON -> OFF
submits `M65 P0`. The icon is updated only after a successful `ok` response.
A controller error or rejected command leaves the previous image in place.
The initial display state after reset is OFF; there is no controller status
field in the current parser that reports this digital output state.

## SPI Flash assets

Ten new 114x60 BMPs (20,694 bytes each, RGB24 on SD) are decoded to RGB565 in
ten 0x6000-byte sector-aligned slots beginning at 0x130000. The region ends at
0x16C000 and is below the next existing occupied region at 0x1BA000. Each
RGB565 payload is 13,680 bytes, so each image fits safely in its 24 KiB slot.

The two LOCK images and UNLOCK image were originally 113x58. They were placed
on a 114x60 canvas without stretching or resampling, so all ten overlay BMPs
are exactly 20,694 bytes. The source originals are preserved in
`Source_Originals/`.

The BMP update progress count was increased from 149 to 159 to account for the
ten extra decoded assets.

## Controller startup settings

The existing serialized settings monitor now reads the three axis maximum
feed rates `$110`, `$111`, `$112` (X/Y/Z, mm/min), then the three travel values
`$130`, `$131`, `$132`. Each query waits for its own parsed setting and terminal
response before the next query is queued. Missing/error responses are retried.
The parser exposes `parseAckGetAxisMaxFeedRate()` and validity helpers; values
are reset on controller session changes. Startup now waits for all six values
before leaving the startup screen.

## Verification

- Ten `00_B_*` overlay assets verified: 114x60 RGB24, 20,694 bytes each.
- Ten RGB565 Flash slots checked for alignment and non-overlap.
- New assets added to the SD update folder and to the firmware BMP loader.
- BMP update progress total adjusted to 159 loader operations.
- Host tests `test_grbl_comm` and `test_parse_ack` passed, including the new
  `$110-$112` parser test and M64/M65 / `!` / `~` command transport tests.
- GCC syntax-only check passed for modified source modules. The only warnings
  are the existing 64-bit-host pointer-to-u32 casts in the LCD DMA setup.
- This environment has no PlatformIO or ARM cross-compiler; no target STM32
  build or physical TFT/controller test is claimed.
