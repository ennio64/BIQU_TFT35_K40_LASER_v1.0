from pathlib import Path

root = Path(__file__).resolve().parents[1]
main = (root / "TFT35/src/User/Menu/MainPage.c").read_text()
home = (root / "TFT35/src/User/Menu/Home.c").read_text()
ui = (root / "TFT35/src/User/API/UI/ui_draw.c").read_text()
startup = (root / "TFT35/src/User/main.c").read_text()
monitor = (root / "TFT35/src/User/API/ControllerMonitor.c").read_text()

assert 'homingEnable != 3' in main
assert 'mainShowHomingConfigWarning();' in main
assert 'CHECK CONTROLLER' in main
assert 'Single axis homing not configured' in main
assert 'mainDrawSmallPopupText(138U, 162U' in main
assert 'GUI_FillRectColor(104U, 143U, 376U, 194U, WHITE)' not in main
assert 'touchX >= 190U && touchX <= 290U' in main
assert 'touchY >= 195U && touchY <= 235U' in main
assert 'while(!okButtonPressed)' in main
assert 'startedAt' not in main[main.index('static void mainShowHomingConfigWarning'):main.index('#define MAIN_STATUS_MAX_AGE')]
assert 'firstHomingPass == 3' in ui
assert 'homeGrblHalXYCycleEnabled()' in home
assert 'QueueFormatted("$H\\n")' in home
assert 'QueueFormatted("$H=XY\\n")' in home
assert 'parseAckAllGrblHalHomingSettingsValid()' in startup
assert 'if(s22 != 3)' in startup
assert 'if(s44 != 3)' in startup
assert 'if(s45 != 0)' in startup
assert 'if(s46 != 0)' in startup
assert 'if(mismatchCount == 0U)' in startup
assert 'CONTROLLER SETTINGS WARNING' in startup
assert 'parseAckGetLaserMode(&laserModeEnabled)' in startup
assert '$32=0 (expected 1)' in startup
assert 'STARTUP_LOGO_DURATION_TICKS       300U' in startup
assert 'elapsed >= 200U' in startup
assert 'readyWithoutVersionWaiting' not in startup
assert 'readyWithoutVersionAt' not in startup
assert 'STARTUP_CONTROLLER_TIMEOUT_TICKS 1000U' in startup
assert 'STARTUP_CONTROLLER_TIMEOUT_TICKS 2000U' not in startup
assert 'logoStartedAt' in startup
assert 'GUI_DispString(150U, 241U' in startup
assert 'TSC_ReDrawTouchItem = startupTouchNoOp;' in startup
assert 'infoMenu.cur = savedMenuCur;' in startup
assert 'const bool isGrblHal' in startup
settings = (root / 'TFT35/src/User/Menu/Settings.c').read_text()
assert 'Controller FW: %.10s %.24s' in settings
assert 'FluidNC v4.1.1' not in settings
assert 'expected 0' in startup
assert '"$22\\n", "$44\\n", "$45\\n", "$46\\n"' in monitor
assert '"$47\\n"' not in monitor
print("grblHAL homing UI/boot policy tests passed")
