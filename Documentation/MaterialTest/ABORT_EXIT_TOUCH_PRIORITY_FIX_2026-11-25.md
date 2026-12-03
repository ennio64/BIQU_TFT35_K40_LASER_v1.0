# Material Test monitor touch priority fix

The live JOB monitor's `ABORT JOB` hitbox (x=348..464, y=225..263) overlaps
part of the main scene `EXIT` hitbox. The shared `KEY_GetValue()` rectangle
list could therefore resolve a monitor abort touch as EXIT (rectangle index 4).

While `monitorVisible` is true, MaterialTest now uses a dedicated press/release
sampler for the monitor's ABORT JOB rectangle. It emits only key 8 and never
emits EXIT, so the overlapping touch cancels the active job without leaving
the Material Test scene. Outside the monitor, the original `KEY_GetValue()`
list and EXIT callback remain unchanged.

The host regression checks cover the monitor-mode sampler selection and the
key-8-only release result. ARM firmware compilation and physical TFT touch
verification were not performed as part of this source update.
