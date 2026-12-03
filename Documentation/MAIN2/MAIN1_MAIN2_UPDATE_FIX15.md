# MAIN1 / MAIN2 layout update - FIX15

Base archive: BIQU_TFT35_WP18_MATERIAL_TEST_ENTRY_SCENE_REWORK_FIX14.zip

## MAIN 1
- The bottom-row AIR/EXHAUST button position (x=124, y=225) is now CABIN LIGHT.
- It uses the existing CABIN_LIGHT_OFF / CABIN_LIGHT_ON artwork and toggles P0 using M64 P0 / M65 P0.

## MAIN 2
- Top row, left to right: CABIN LIGHT, AIR/EXHAUST, JOB, MATERIAL TEST.
- CABIN LIGHT reuses the same state and toggle command as MAIN 1.
- AIR/EXHAUST opens the existing Air/Fume page.
- JOB remains visual-only because its destination/action is not yet implemented.
- MATERIAL TEST opens the existing Material Test page.
- The lower HOLD/CYCLE START and LOCK/UNLOCK controls are unchanged.
- LASER MONITOR is removed from the flash load table and SD update BMP payload.

## Startup / Alarm recovery
- No duplicate startup command was added: startupConnectController() already detects a fresh Alarm state, queues `$X` when the command manager is idle, and waits for a fresh Idle state plus axis configuration checks.
- The existing recovery path is retained unchanged.

## Validation
- GCC syntax-only checks passed for MainPage.c, ui_draw.c, boot.c and main.c.
- ui_draw.c emitted only expected host-width pointer-cast warnings due to compiling STM32 code with a desktop GCC.
- ZIP integrity and BMP dimensions/registration checked.
- No PlatformIO/ARM firmware build or physical TFT test performed.
