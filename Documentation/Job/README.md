# JOB scene (WP28)

The JOB entry on MAIN 2 opens the SD-card G-code browser.

## Screen flow

1. **JOB FILE BROWSER** – browse folders and supported G-code files. The browser accepts `.nc`, `.gco`, `.gcode`, `.tap`, and `.ngc` files.
2. **G-CODE PREVIEW** – displays a scaled XY toolpath preview, command count, XY move count, and approximate XY bounds.
3. **START JOB?** – explicit confirmation before controller transmission.
4. **JOB IN PROGRESS** – acknowledged-line progress, elapsed time, Feed Hold / Cycle Start pause and resume, and confirmed abort.
5. **JOB RESULT** – completion, abort, or error result.

## Controller handling

- A job can start only when the controller connection and Idle status are fresh and the GRBL command manager is not busy.
- Files containing `M3` or `M4` are gated by a single `$32` query; transmission starts only when GRBL laser mode is confirmed enabled.
- G-code is streamed one line at a time through the existing `GrblComm` request/ACK manager. The next line is not submitted until the previous line has been acknowledged.
- Pause and resume use GRBL real-time Feed Hold (`!`) and Cycle Start (`~`).
- Normal completion sends and waits for `M5`, then sends and waits for `G90`.
- Abort uses the same soft-reset, `M5`, and `$X` safety sequence already used by Material Test.

## Preview scope

The preview interprets XY moves using `G0`/`G1` and the endpoints of `G2`/`G3`, along with `G20`/`G21`, `G90`/`G91`, and `G92`. It samples long paths to keep memory use bounded. Arc curves are shown as straight endpoint segments; Z motion, tool power, work offsets, and full machine simulation are not represented. The preview is therefore an orientation aid, not a collision or travel-limit verification.

Before starting a file, verify the work origin, material placement, and machine setup. Physical display, SD-card, controller, laser, pause, and abort tests are still required on the target machine.
