from pathlib import Path

root = Path(__file__).resolve().parents[1]
mt = (root / "TFT35/src/User/Menu/MaterialTest.c").read_text(encoding="utf-8")
job_h = (root / "TFT35/src/User/Menu/MaterialTestJob.h").read_text(encoding="utf-8")

assert "parseAckGetLineNumber(100U, &lineNumber)" in mt
assert "MaterialTestJob_GetPhaseForLine(lineNumber)" in mt
assert "materialMonitorCurrentPhase = reportedPhase" in mt
assert "materialMonitorCurrentLine = lineNumber" in mt
assert "materialMonitorGetLineProgress(materialMonitorCurrentLine, &percent)" in mt
assert "uint32_t totalLines = MaterialTestJob_TotalGcodeLines();" in mt
assert "((uint64_t)lineNumber * 100ULL) / totalLines" in mt
assert "materialMonitorGetPhaseProgress" not in mt
assert 'return "PHASE 1/3 TEXT/SCALE";' in mt
assert 'return "PHASE 2/3 TEST MATRIX";' in mt
assert 'return "PHASE 3/3 PANEL CUT";' in mt
print("Material Test live Ln-to-total-G-code progress checks passed")
