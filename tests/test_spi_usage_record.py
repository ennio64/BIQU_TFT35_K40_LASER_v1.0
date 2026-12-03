from pathlib import Path
import re

root = Path(__file__).resolve().parents[1]
assets = (root / "TFT35/src/User/Menu/SceneAssets.h").read_text()
boot = (root / "TFT35/src/User/API/boot.c").read_text()

reserved = re.search(r"#define SPI_USAGE_RECORD_ADDR\s+(0x[0-9A-Fa-f]+)UL", assets)
assert reserved, "persistent SPI usage sector must be explicitly reserved"
reserved_addr = int(reserved.group(1), 16)
assert reserved_addr % 0x1000 == 0

# No other fixed asset address may occupy the reserved 4 KB sector.
for name, value in re.findall(r"^#define\s+(\w+_ADDR)\s+(0x[0-9A-Fa-f]+)UL", assets, re.M):
    if name != "SPI_USAGE_RECORD_ADDR":
        address = int(value, 16)
        assert not (reserved_addr <= address < reserved_addr + 0x1000), (name, value)

assert "static bool spiUsageLoad(void)" in boot
assert "static bool spiUsageSave(void)" in boot
assert "W25Qxx_ReadBuffer" in boot and "W25Qxx_WriteBuffer" in boot
assert "record.checksum != spiUsageChecksum(&record)" in boot
assert boot.index("(void)spiUsageLoad();") < boot.index("if (!mountSDCard())")
assert boot.index("metadataReady = spiUsageEraseRecord();") < boot.index("updateBmpAssets()")
assert boot.index("metadataReady = spiUsageEraseRecord();") < boot.index("if(!updateFont(FONT_ROOT_DIR")
assert "if(updateOk && !spiUsageSave())" in boot
print("SPI usage record persistence, checksum and reserved-sector checks passed")
