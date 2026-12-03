# BIQU TFT35 WP31 – controller session data and SPI usage persistence

WP31 is based on `BIQU_TFT35_WP30.ZIP`.

## Controller boot acquisition

`ControllerMonitor` now reads the following configuration in one serialized
boot/reconnect sequence: `$110`–`$112`, `$130`–`$132`, `$30`, `$32`, and `$I`.
The `$I` response parser stores the `[VER:...]` value for the TFT power session.
The cached values are not cleared by `parseAckResetSession()` and valid values
are skipped after reconnect. The query sequence preserves the existing
ACK/timeout/retry serialization.

Material Test and JOB no longer issue their own `$30` / `$32` queries for each
job. They require the boot-cached values and refuse laser execution when the
values are unavailable or laser mode is disabled.

Settings → Firmware & Machine Info now displays `Controller FW: <VER>`.

## Persistent W25Q64 asset usage

WP30 erases only the sectors belonging to each asset before writing it; it does
not bulk-erase the whole W25Q64. WP31 therefore reserves the previously unused
4 KB sector at `0x51B000` for a small validated usage record. The sector is
between the Material Test title slot ending at `0x51B000` and the next mapped
asset region beginning at `0x538000`.

The record stores separate BMP and font byte totals plus a checksum. At boot,
Settings usage is restored from this record even when no SD card is present.
When an update is detected, the record is invalidated before asset sectors are
modified. BMP and font subtotals are recalculated only for the updated category;
the final record is written and read back only after all requested updates
succeed. A failed or interrupted update leaves the record invalid rather than
showing a stale total. The Settings memory page displays used, total, free and
percentage for the external SPI Flash.

## Verification

- `tests/run_host_tests.sh`: passed.
- Modified C translation units (`ControllerMonitor.c`, `boot.c`, `parseACK.c`,
  `Settings.c`, `Job.c`, `MaterialTestJob.c`) compiled with host GCC.
- A full PlatformIO/ARM firmware build was not run in this environment because
  the PlatformIO and ARM cross-compilation toolchains are not installed.

## grblHAL homing configuration and MAIN access policy

At boot, grblHAL `$22`, `$44`, `$45` and `$46` are queried in the same
serialized controller-settings sequence and cached for the TFT power session.
The startup handshake waits until all five values have been received; a valid
but non-conforming value does not prevent the rest of the firmware from
starting.

On MAIN, selecting HOME with `$22 != 3` displays the existing WARNING popup
(`09_P_WARNING`) and keeps the user on MAIN. The HOMING scene also has a
defensive `$22 == 3` entry guard. In HOMING, X/Y/Z remain available when
`$22 == 3`; HOME XY is drawn and enabled only when `$44 == 3`. For grblHAL,
HOME XY sends `$H` (the configured homing cycle); individual axes send `$HX`,
`$HY` and `$HZ`. FluidNC retains `$H=XY` for HOME XY. No controller settings
are changed by the TFT.

The boot cache is immutable for the TFT power session and is not cleared by
reconnect/session reset. `$48` and `$49` are not queried.

## Homing verification

- `tests/run_host_tests.sh`: passed, including the new grblHAL homing cache and
  MAIN/HOMING policy checks.
- Host GCC syntax checks passed for `MainPage.c`, `Home.c`, `ui_draw.c`,
  `main.c`, `ControllerMonitor.c` and `parseACK.c`.
- Full PlatformIO/ARM firmware build and hardware homing test were not run.
