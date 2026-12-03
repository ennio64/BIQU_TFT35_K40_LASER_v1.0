from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
source = (ROOT / "TFT35/src/User/Menu/MaterialParameters.c").read_text()

# Matrix controls are drawn by a dedicated routine, not by clearing the page.
helper_start = source.index("static void mpDrawMatrixSelection(void)")
helper_end = source.index("static void mpDrawParameterPage(void)", helper_start)
helper = source[helper_start:helper_end]
assert "GUI_FillRectColor" not in helper
assert "MP_MATRIX_3X3_ADDR" in helper
assert "MP_MATRIX_5X5_ADDR" in helper
assert "MP_MATRIX_7X7_ADDR" in helper
assert "MP_MATRIX_3X3_SELECTED_ADDR" in helper
assert "MP_MATRIX_5X5_SELECTED_ADDR" in helper
assert "MP_MATRIX_7X7_SELECTED_ADDR" in helper

# Full page drawing invokes the matrix-only renderer once after its background.
page_start = source.index("static void mpDrawParameterPage(void)")
page_end = source.index("static u16 *mpIntegerFieldTarget", page_start)
page = source[page_start:page_end]
assert page.count("mpDrawMatrixSelection();") == 1

# Each grid touch updates only the matrix artwork, preserving BACK and all
# other screen elements without clearing/redrawing the complete page.
for key in ("MP_TOUCH_GRID_3", "MP_TOUCH_GRID_5", "MP_TOUCH_GRID_7"):
    case_start = source.index(f"case {key}:")
    next_case = source.find("case ", case_start + 5)
    case = source[case_start: next_case if next_case != -1 else len(source)]
    assert "mpDrawMatrixSelection();" in case
    assert "mpDrawParameterPage();" not in case

print("Material matrix selection redraws only the 3x3/5x5/7x7 controls; BACK remains intact")
