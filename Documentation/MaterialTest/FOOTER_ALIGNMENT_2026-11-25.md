# Footer alignment — 2026-11-25

All scene footer bitmap draws now use Y=293, matching the Material Test Monitor scene.

Updated runtime draw sites:
- `TFT35/src/User/API/UI/ui_draw.c`: common scene base and footer helper (Home/Main, Origin, Air Assist, Test Laser, Jog and shared scenes).
- `TFT35/src/User/Menu/Focus.c`: footer restoration when refreshing the footer area.
- `TFT35/src/User/Menu/MaterialParameters.c`: Material Parameters footer.

`TFT35/src/User/Menu/MaterialTest.c` was already at Y=293 and was not changed.
The separate controller status strip remains at Y=294; it was not moved.
