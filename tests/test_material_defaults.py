from pathlib import Path
from PIL import Image
import re

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / "TFT35/src/User"
BMP = ROOT / "Copy to SD Card root directory to update/TFT35/bmp"

params = Image.open(BMP / "09_P_TestMatParam.bmp")
defaults = Image.open(BMP / "09_P_DefaultTestMatParams.bmp")
assert params.size == (480, 240), params.size
assert defaults.size == (480, 240), defaults.size

scene = (SRC / "Menu/MaterialParameters.c").read_text()
flash = (SRC / "API/flashStore.c").read_text(encoding="latin1")
job = (SRC / "Menu/MaterialTestJob.c").read_text()
header = (SRC / "Menu/MaterialParameters.h").read_text()
boot = (SRC / "API/boot.c").read_text()
assets = (SRC / "Menu/SceneAssets.h").read_text()

fields = (
    "cutSpeedMin", "cutSpeedMax", "cutPowerMin", "cutPowerMax",
    "engraveSpeedMin", "engraveSpeedMax", "engravePowerMin", "engravePowerMax",
    "areaHeightMm", "areaWidthMm", "textSpeed", "textPower",
    "perimeterSpeed", "perimeterPower",
)
for field in fields:
    assert field in header and field in scene and field in flash, field
assert "materialTestApplyDefaults();" in scene
assert "materialTestApplyModeDefaults();" in (SRC / "Menu/MaterialTest.c").read_text()
assert "if(*target != previous && !storePara())" in scene
assert "0x4D544431UL /* MTD1 */" in flash
assert "MT_DEFAULTS_DATA_ADDRESS  (SETTING_ADDRESS + 12U)" in flash
assert "MT_DEFAULTS_DATA_ADDRESS + (i * 4U)" in flash
assert "readMaterialDefaults();" in flash
assert "MT_DEFAULTS_MAGIC_ADDRESS" in flash

# Exact touch geometry from the user's latest table, translated by the 54px header.
for rect in (
    "{ 13U,  93U,  71U, 118U}", "{ 77U,  93U, 135U, 118U}",
    "{145U,  93U, 203U, 118U}", "{209U,  93U, 267U, 118U}",
    "{ 13U, 171U,  71U, 196U}", "{ 77U, 171U, 135U, 196U}",
    "{145U, 171U, 203U, 196U}", "{209U, 171U, 267U, 196U}",
    "{ 13U, 249U, 135U, 274U}", "{145U, 249U, 267U, 274U}",
    "{378U,  88U, 466U, 113U}", "{378U, 117U, 466U, 142U}",
    "{378U, 183U, 466U, 208U}", "{378U, 212U, 466U, 237U}",
    "{344U, 246U, 474U, 284U}",
):
    assert rect in scene, rect

# Defaults have dedicated RGB565 SPI-Flash space; monitor is moved after it.
macros = dict(re.findall(r"#define\s+(MP_TESTMAT_PARAM_ADDR|MP_TESTMAT_PARAM_SLOT|MP_KEYPAD_ADDR|MP_KEYPAD_SLOT|MP_DEFAULTS_ADDR|MP_DEFAULTS_SLOT|MT_MONITOR_PANEL_ADDR)\s+(0x[0-9A-Fa-f]+)UL", assets))
assert macros["MP_TESTMAT_PARAM_ADDR"] == "0x210000"
assert macros["MP_DEFAULTS_ADDR"] == "0x28E000"
assert macros["MT_MONITOR_PANEL_ADDR"] == "0x2C7000"
assert '"09_P_DefaultTestMatParams", MP_DEFAULTS_ADDR' in boot
assert "200U, 1200U, 10U, 100U" in scene
assert "60U, 80U, 1200U, 50U, 200U, 100U" in scene

# Runtime job generation consumes the independent text and perimeter settings.
assert "mtjSettings->textSpeed" in job
assert "mtjSettings->perimeterSpeed" in job
assert "mtjSettings->perimeterPower" in job
print("Material Test defaults scene, 14-field persistence, touch geometry and job mapping checks passed")
