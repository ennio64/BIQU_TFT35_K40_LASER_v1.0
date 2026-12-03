#!/usr/bin/env python3
"""Source checks for the dedicated Material Test pixel alphabet."""
from pathlib import Path

src = Path(__file__).resolve().parents[1] / "TFT35/src/User/Menu/MaterialTest.c"
s = src.read_text(encoding="utf-8")
start = s.index("static bool materialAlphaGlyph")
end = s.index("static u16 materialAlphaTextWidth", start)
font = s[start:end]
assert "case 'A'" in font and "case 'Z'" in font
assert "BYTE_ADDR" not in font and "W25Qxx_ReadBuffer" not in font
assert "FOCUS_DrawSegmentCharColor" not in font
assert "materialDrawAlphaCentered" in s
assert "materialDrawSegmentField" in s
assert "materialMonitorDrawAlphaCached" in s
print("Material Test dedicated pixel alphabet source checks passed")
