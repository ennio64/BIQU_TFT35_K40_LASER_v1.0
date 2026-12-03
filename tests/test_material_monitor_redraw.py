from pathlib import Path
root = Path(__file__).resolve().parents[1]
mt = (root / 'TFT35/src/User/Menu/MaterialTest.c').read_text()
ui = (root / 'TFT35/src/User/API/UI/ui_draw.c').read_text()
header = (root / 'TFT35/src/User/API/UI/ui_draw.h').read_text()
update_asset = root / 'Copy to SD Card root directory to update/TFT35/bmp/09_P_MaterialTestMonitor.bmp'
assert update_asset.is_file()
assert 'CUSTOM_RestoreBitmapRect' in mt and 'CUSTOM_RestoreBitmapRect' in ui and 'CUSTOM_RestoreBitmapRect' in header
assert 'materialRestoreMonitorCell(15U, 193U, 272U, 36U);' in mt
assert 'materialDrawAlphaCentered(90U, 134U, 300U, 24U, timeText, MT_COLOR_WHITE);' in mt
assert 'materialDrawAlphaCentered' in mt
assert 'const u16 trackX = 20U;' in mt
assert 'const u16 trackWidth = 216U;' in mt
assert 'materialDrawSegmentField((x), (u16)((y) + MT_PANEL_Y), (w), (h), (txt), 14U, (color))' in mt
assert 'MT_MONITOR_WELL_COLOR' not in mt
assert 'materialMonitorDrawCached(9U,317U,87U,47U,19U' in mt
assert 'materialMonitorDrawCached(10U,384U,87U,47U,19U' in mt
assert 'materialMonitorDrawCached(11U,317U,133U,29U,19U' in mt
assert 'materialMonitorDrawCached(12U,366U,133U,29U,19U' in mt
assert 'materialMonitorDrawAlphaCached(8U,317U,24U,147U,26U' in mt
assert 'lcd_frame_segment_display(width, address + sourceOffset);' in ui
assert '#define MT_PANEL_Y 49U' in mt
assert '#define MT_PANEL_HEIGHT            240U' in (root / 'TFT35/src/User/Menu/SceneAssets.h').read_text()
assert 'CUSTOM_DrawBitmap(3U, 293U, C_BOTTOM_BAR_WIDTH' in mt
assert 'MT_MONITOR_TRACK_X0' not in mt
print('Material monitor 480x240 placement and field alignment checks passed')
