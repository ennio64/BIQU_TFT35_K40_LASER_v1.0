from pathlib import Path
import re
import struct

ROOT = Path(__file__).resolve().parents[1]
BMP = ROOT / "Copy to SD Card root directory to update/TFT35/bmp"

def bmp_size(name):
    data = (BMP / name).read_bytes()
    assert data[:2] == b"BM"
    return struct.unpack("<ii", data[18:26])

assert bmp_size("09_P_TestMatParam.bmp") == (480, 240)
assert bmp_size("09_P_DefaultTestMatParams.bmp") == (480, 240)
assert bmp_size("09_B_Back.bmp") == (130, 38)
assert bmp_size("09_B_Back_Yellow.bmp") == (130, 38)
assert bmp_size("09_B_Back.bmp") == bmp_size("09_B_Back_Yellow.bmp")

assets = (ROOT / "TFT35/src/User/Menu/SceneAssets.h").read_text()
assert "#define MP_BACK_NORMAL_ADDR         0x596000UL" in assets
assert "#define MP_BACK_NORMAL_SLOT         0x004000UL" in assets

boot = (ROOT / "TFT35/src/User/API/boot.c").read_text()
assert '{"09_B_Back", MP_BACK_NORMAL_ADDR}' in boot
assert '{"09_B_Back_Yellow", MP_BACK_PRESSED_ADDR}' in boot

scene = (ROOT / "TFT35/src/User/Menu/MaterialParameters.c").read_text()
assert scene.count("K40_ExitButton_InitCustomStates(") == 2
assert scene.count("MP_BACK_NORMAL_ADDR, 344U, 248U") == 2
assert scene.count("MP_DEFAULT_BACK, 344U, 248U") == 1
assert scene.count("MP_TOUCH_BACK, 344U, 248U") == 1
assert "#define MP_BACK_PRESSED_WIDTH       130U" in assets
assert "#define MP_BACK_PRESSED_HEIGHT      38U" in assets

exit_c = (ROOT / "TFT35/src/User/Menu/ExitButton.c").read_text()
assert "CUSTOM_DrawBitmap(exitNormalX, exitNormalY" in exit_c
assert "CUSTOM_DrawBitmap(exitX, exitY, exitWidth, exitHeight" in exit_c
print("Material Parameters BACK normal/yellow assets and scene integration passed")
