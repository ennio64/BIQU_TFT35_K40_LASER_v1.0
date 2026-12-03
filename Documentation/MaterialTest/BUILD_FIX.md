# Material Test build-fix notes

- The full `parseACK.c` parser from the stable baseline is restored in this archive (1,263 lines); the truncated 315-line version is not used.
- CUT/ENGRAVE button addresses and dimensions are declared in `SceneAssets.h`.
- FRAME, START JOB and the parameter panel now have dedicated SPI-flash addresses and are registered in `boot.c`.
- The parameter panel is drawn from `09_P_MaterialTest.bmp`; the obsolete matrix-size segment is removed from that bitmap.
- The bitmap update progress total includes the three newly registered Material Test assets.
- No machine motion or G-code streaming was enabled: FRAME and START JOB remain blocked pending safety and protocol implementation.

PlatformIO is not installed in the available environment, so a firmware compile could not be run here.
