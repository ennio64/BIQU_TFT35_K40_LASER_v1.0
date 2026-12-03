"""Validate the four Material Test popup BMPs and their SPI Flash slots."""
from pathlib import Path
import struct

root = Path(__file__).resolve().parents[1]
bmp_dir = root / 'Copy to SD Card root directory to update/TFT35/bmp'
assets = [
    ('09_P_INFO.bmp', 0x699000),
    ('09_P_ERROR.bmp', 0x6B4000),
    ('09_P_CONFIRM.bmp', 0x6CF000),
    ('09_P_WARNING.bmp', 0x6EA000),
]
for name, address in assets:
    data = (bmp_dir / name).read_bytes()
    assert data[:2] == b'BM'
    width, height = struct.unpack_from('<ii', data, 18)
    bits = struct.unpack_from('<H', data, 28)[0]
    assert (width, height, bits) == (300, 180, 24)
    assert len(data) == 162054
    assert address % 0x1000 == 0

slots = [(0x699000, 0x1B000), (0x6B4000, 0x1B000),
         (0x6CF000, 0x1B000), (0x6EA000, 0x1B000)]
for start, size in slots:
    assert start + size <= 0x800000
for current, following in zip(slots, slots[1:]):
    assert current[0] + current[1] <= following[0]

boot = (root / 'TFT35/src/User/API/boot.c').read_text()
for stem in ('09_P_INFO', '09_P_ERROR', '09_P_CONFIRM', '09_P_WARNING'):
    assert f'"{stem}"' in boot
print('Material Test popup BMP dimensions, names and flash slots passed')
