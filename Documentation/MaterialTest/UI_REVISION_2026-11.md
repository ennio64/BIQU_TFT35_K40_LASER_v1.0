# Material Test UI revision — 2026-11

## Corrections

- Reworked the estimated-time confirmation overlay as a distinct modal card with a clear heading, large calculated duration, prompt, and ABORT / EXECUTE actions.
- Added pressed-state touch feedback for both modal actions. The former screen callback handled only EXIT and ignored popup button feedback.
- Reworked the active-job monitor into two distinct information panels with accent headers, position/timing rows, and clearer operational data hierarchy.
- Added a compact temporal progress strip and the latest JOB status in the left panel; GRBL state is shown in the right panel.
- Kept the monitor free of a drawn matrix; matrix dimensions remain textual metadata.
- Kept all new graphics in native TFT drawing primitives; no bitmap assets were added.
- Aligned the ABORT JOB hit area and pressed feedback with its visible button.

## Data semantics

- Elapsed time is measured from the monitor start tick.
- Remaining time and progress are derived from `MaterialTestJob_EstimatedSeconds()` and are estimates, not physical job completion measurements.
- X/Y are shown only when a fresh GRBL MPos sample is available; otherwise the UI marks them stale.
- Feed and power are displayed as configured ranges, not instantaneous telemetry.
- The JOB line is the current MaterialTestJob status string; GRBL is shown separately as controller state.

## Verification

`bash tests/run_host_tests.sh` passes:

- GrblComm tests
- parseACK tests
- MaterialTestJob tests, including pre-save / confirmation / execute and streamed CUT/ENGRAVE cases

The host tests do not compile the STM32 UI translation unit or verify TFT rendering/touch on hardware. PlatformIO and `arm-none-eabi-gcc` were not available in the build environment; no `.bin` is included. The preview PNGs are layout illustrations, not captured hardware output.
