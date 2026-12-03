# Boot warning and HOME popup text fix

- Shortened the shared `$32=0` boot-warning line to `$32=0 (expected 1)` so it fits the diagnostic popup.
- Centered `TAP TO CONTINUE` in the popup footer area.
- Fixed the MAIN-page HOME warning text: the previous `GUI_DispStringInRect` rectangles were only 19 px high while the UI font is 24 px, so the renderer calculated zero text rows. The popup now clears the sample-text area and draws both warning lines directly.
- No controller settings are changed by these diagnostics.

## Startup display timing

The system timer increments every 10 ms. The initial logo is held for 300 ticks (3.0 s), while the serial/controller service continues in the background. The dedicated controller-startup screen then waits 200 ticks (2.0 s) before leaving once the controller is ready; it does not add a separate firmware-version grace delay. If the `$I` firmware identification has not arrived yet, it allows up to another 150 ticks (1.5 s). If the controller is still not ready at 2000 ticks (20 s), the screen changes to the failure/diagnostic view and continues polling until the controller becomes ready; it does not automatically time out to MAIN.

- Set the initial controller connection timeout to 10 seconds; the initial logo remains visible for 5 seconds while communication is serviced in the background.


## HOME popup presentation

- Popup title: `CHECK CONTROLLER`, centered, 24 px and bold.
- Popup message: `Single axis homing not configured`, centered and rendered with a compact 12 px glyph.
- The sample title/message in the warning artwork are cleared with the artwork's orange background color; no white text rectangle is drawn. The original warning border, icon and OK button remain intact.
- Initial connection timeout remains 10 seconds.
