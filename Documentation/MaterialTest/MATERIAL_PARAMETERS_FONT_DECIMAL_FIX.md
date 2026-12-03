# Material Parameters – numeric display and decimal keypad fix

## Changes

- Numeric values in the Material Parameters fields now use the Focus seven-segment renderer at 18 px instead of 20 px.
- The keypad's numeric readout uses the same renderer at 24 px instead of 28 px.
- H and W dimension values are formatted without `%f`. The STM32 firmware uses newlib-nano without `_printf_float`, so floating-point printf formatting could leave those cells blank on the device. Values are now formatted as integer hundredths, trimmed to 0–2 decimal places.
- Width/height keypad input is parsed manually as integer hundredths (1.00–500.00 mm, up to two decimal places), then converted to `float` for the existing settings structure. This avoids dependency on `strtof`.
- Pressing the decimal key as the first key replaces the initial value with `0.`; after that, digits append normally. The decimal key is only enabled for WIDTH and HEIGHT.
- The installed `09_P_Tastierino.bmp` is the 480x219, 24-bit RGB version with the visible decimal-point key. The same BMP is included in the SD-card update folder and MaterialTestAssets reference folder.

## Verification

- Host GRBL/parseACK test suite: passed.
- Standalone C99 test of dimension parsing/formatting: passed for `80`, `80.5`, `60.25`, `1.0`, `500.00`; rejects `0.5`, `80.`, `80.123`, and non-numeric input.
- Full PlatformIO cross-build and physical TFT35 test remain to be performed in the target build environment.
