# Material Test popup artwork — 2026-11-26

The three user-supplied Material Test popup BMPs are 300x180, 24-bit RGB. The SD update payload uses the exact firmware names below; the boot updater converts them to RGB565 in sector-aligned W25Q64 slots.

| Asset | Flash address | Dimensions | RGB565 payload | Allocated slot |
|---|---:|---:|---:|---:|
| `09_P_INFO.bmp` | `0x699000` | 300x180 | 108000 bytes | `0x1B000` |
| `09_P_ERROR.bmp` | `0x6B4000` | 300x180 | 108000 bytes | `0x1B000` |
| `09_P_CONFIRM.bmp` | `0x6CF000` | 300x180 | 108000 bytes | `0x1B000` |

The three popup slots are non-overlapping and end at `0x6EA000`, below the 8 MiB W25Q64 limit. They are placed immediately after the final Focus artwork allocation. The Material Test monitor remains at `0x2C5000` (`480x240`, `0x39000` slot).

## Runtime behavior

- INFO: displays the dynamic preparation status for laser-setting reads and G-code preparation, then closes automatically.
- ERROR: displays the current Material Test error status for pre-job and post-cleanup job failures. OK dismisses the dialog only; it does not resume or restart the job.
- CONFIRM: replaces the former 244x145 panel. The estimated `min` / `sec` string is centered dynamically. ABORT and EXECUTE touch rectangles are aligned to the 300x180 artwork.

## Communication timeout

`CMD_ACK_TIMEOUT_M5_TICKS` is now `12000U` (120 seconds at 10 ms/tick). `CMD_ACK_TIMEOUT_MOTION_TICKS` remains `3000U` (30 seconds), and the ordinary ACK and TX timeouts are unchanged.

## Verification limits

The host GrblComm, parseACK, MaterialTestJob and source-level UI tests were run. Syntax-only GCC checks were run for `MaterialTest.c` and `boot.c`. The target STM32 PlatformIO toolchain was not available in this environment, so no target firmware build or physical TFT/controller test is claimed.

The existing G-code generator and M3/M5 command sequence were not modified. Only the M5 ACK timeout constant was extended; M5 remains the same planner-drain barrier.

## Follow-up correction — feed cache and error popup

- `$110-$112` are reset only during TFT boot initialization. Controller disconnect/reconnect and `parseAckResetSession()` no longer clear the acquired feed-rate cache.
- The reconnect query cursor restarts, but `ControllerMonitor_QueryAxisSettings()` skips each feed-rate setting whose cached validity bit is already set. Missing values can still be retried; valid values are not queried again.
- The feed-rate parser now preserves the first valid boot-time value and ignores later reports for that axis during the same TFT power session.
- `AXIS FEED NOT READY` is classified as `MTJ_STATUS_ERROR` rather than a footer warning. The existing Material Test ERROR popup path therefore displays it as a modal error with OK.
- Host regression tests now verify feed-rate cache persistence across `parseAckResetSession()`, immutability against later setting reports, and ERROR severity for `AXIS FEED NOT READY`.


## Progress and ETA refinement

The JOB IN PROGRESS percentage is calculated from FluidNC `Ln` (currently executing numbered G-code line) divided by the total numbered G-code lines. It is capped at 99% until the job state is actually complete. The ETA no longer derives total duration from elapsed time divided by line percentage, since G-code lines have unequal execution durations. The nominal G0/G1 estimate is corrected by 1.33 based on the 25/11/2026 observed run (about 4:02 actual versus 3:02 nominal).
