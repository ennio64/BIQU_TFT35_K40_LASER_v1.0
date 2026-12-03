#!/usr/bin/env python3
"""Static regression checks for the agreed Material Test popup/footer policy."""
from pathlib import Path
import re

root = Path(__file__).resolve().parents[1]
ui = (root / 'TFT35/src/User/Menu/MaterialTest.c').read_text()
job = (root / 'TFT35/src/User/Menu/MaterialTestJob.c').read_text()
comm = (root / 'TFT35/src/User/API/GrblComm.c').read_text()
boot = (root / 'TFT35/src/User/API/boot.c').read_text()
assets = (root / 'TFT35/src/User/Menu/SceneAssets.h').read_text()

# Footer is exclusively the common graphical controller fascia.
for forbidden in ('materialShowFooterMessage', 'materialFooterMessages',
                  'materialFooterCompactStatus', 'materialDrawFooterText'):
    assert forbidden not in ui
assert 'MAINPAGE_DrawStatus(false, 0U)' in ui

# INFO is restricted to preparation completion, job start and job completion.
for status in ('GCODE READY', 'FRAME COMPLETED', 'ENGRAVE JOB RUNNING',
               'CUT JOB RUNNING', 'JOB COMPLETE',
               'JOB COMPLETE / GCODE SAVED'):
    assert f'"{status}"' in ui
for status in ('READING LASER SETTINGS', 'PREPARING GCODE ON SD'):
    assert f'materialIsInfoStatus' in ui
# The preparatory status strings only reset the one-shot notification; they are
# not themselves INFO events.
info_fn = ui.split('static bool materialIsInfoStatus', 1)[1].split('}', 1)[0]
assert 'READING LASER SETTINGS' not in info_fn
assert 'PREPARING GCODE ON SD' not in info_fn

# Warning has a dedicated asset, and missing cached feed is WARNING severity.
assert 'MT_WARNING_PANEL_ADDR' in assets
assert '{"09_P_WARNING", MT_WARNING_PANEL_ADDR}' in boot
warn_list = job.split('warningMessages[] = {', 1)[1].split('};', 1)[0]
assert '"AXIS FEED NOT READY"' in warn_list
assert '"LASER MODE OFF ($32=1)"' in warn_list
assert 'strcmp(text, "AXIS FEED NOT READY") == 0' not in job
assert 'MaterialTestJob_DismissWarningRevision(warningPopupRevision);' in ui and 'MaterialTestJob_IsWarningDismissed()' in ui
assert 'warningPopupRevision = MaterialTestJob_StatusRevision();' in ui
assert 'void MaterialTestJob_DismissWarningRevision(uint16_t revision)' in job

# Confirmation touch rectangles exactly match the visible button pixel bounds
# measured from the supplied 300x180 BMP at popup origin (90,70).
assert '{114, 200, 233, 237}' in ui
assert '{249, 200, 369, 237}' in ui
assert 'position == 0U ? 114U : 249U, 200U' in ui

# Timeout popup preserves the numbered G-code line and distinguishes M5.
assert '"LASER OFF TIMEOUT\\nLINE %lu COMMAND M5"' in job
assert '"COMMAND TIMEOUT\\nLINE %lu %.12s"' in job
assert 'MT_POPUP_TEXT_MAX_CHARS 22U' in ui
assert 'MT_POPUP_TEXT_SCALE     2U' in ui
assert 'MT_POPUP_TEXT_LINE_H   16U' in ui
assert 'materialDrawPopupSmallText(y, message, color)' in ui
assert 'materialDrawPopupGlyphLine((u16)(y + MT_POPUP_TEXT_LINE_H)' in ui
assert 'FRAME COMPLETE' not in info_fn
assert 'ENGRAVE JOB RUNNING' not in info_fn
assert 'CUT JOB RUNNING' not in info_fn
assert 'jobStartedInfoShown' in ui
assert 'materialDrawInfoPopup("JOB STARTED")' in ui
assert 'materialRestoreAfterPopup(monitorStartedAt, monitorVisible' in ui
assert 'materialDrawJobMonitor(monitorStartedAt, true, monitorEvent)' in ui
# The compact renderer must advance the source pointer past each whole word;
# this guards against the V5 regression that repeatedly copied the first word.
small_text_fn = ui.split('static void materialDrawPopupSmallText', 1)[1].split('static u16 materialAlphaTextWidth', 1)[0]
assert "while(*p != '\\0' && *p != ' '" in small_text_fn
assert "case ',':" in ui and "case '=':" in ui and "case '%':" in ui
# Repeated polling of an unchanged status must not create new popup revisions.
status_fn = job.split('static void mtjSetStatus', 1)[1].split('static void mtjFail', 1)[0]
assert 'if(strcmp(mtjStatus, text) == 0)' in status_fn
assert 'strstr(text, "TIMEOUT") != NULL' in job

# Previously agreed timeout values remain narrowly scoped.
assert '#define CMD_ACK_TIMEOUT_MOTION_TICKS 3000U' in comm
assert '#define CMD_ACK_TIMEOUT_M5_TICKS   12000U' in comm

# Warning artwork exists in the update tree and is a 300x180 BMP.
import struct
warning_bmp = root / 'Copy to SD Card root directory to update/TFT35/bmp/09_P_WARNING.bmp'
data = warning_bmp.read_bytes()
assert data[:2] == b'BM' and len(data) == 162054
assert struct.unpack_from('<ii', data, 18) == (300, 180)
assert struct.unpack_from('<H', data, 28)[0] == 24

print('Material Test popup policy, touch geometry, timeout and footer checks passed')

# JOB STARTED is modal: the generator may service the controller while the
# popup is visible, but must not submit G-code until the INFO popup closes.
assert 'if(!infoPopupVisible)\n            MaterialTestJob_Task();' in ui
assert 'MaterialTestJob_ReleaseStartGate();' in ui
assert 'if(mtjState == MTJ_RUNNING && !mtjStartGateReleased)' in job
# Multi-part INFO status labels are split deliberately into two semantic lines.
assert 'separator = strstr(message, " - ");' in ui
assert "displayMessage[firstLength] = '\\n';" in ui

# Progress is time-based and remains coherent with the confirmation popup's
# total estimate; Ln is not used as a wall-clock progress percentage.
assert 'elapsed * 100U' in ui
assert 'estimate > 0U' in ui
assert 'MaterialTestJob_IsComplete()' in ui
assert 'parseAckGetLineNumber(300U, &currentLine)' not in ui
assert 'correctedSeconds = mtjEstimatedSeconds * 1.33f' in job

# A dismissed WARNING is deduplicated by message text, not reset by unrelated
# status revisions. A different warning can still be displayed, and a new
# preparation cycle rearms warning notifications.
assert 'mtjDismissedWarningRevision' in job
assert 'mtjDismissedWarningRevision = mtjStatusRevision;' in job
assert 'return (mtjStatusSeverity == MTJ_STATUS_WARNING)' in job
assert 'MaterialTestJob_DismissWarningRevision(warningPopupRevision);' in ui
assert 'warningPopupRevision = MaterialTestJob_StatusRevision();' in ui
assert 'void MaterialTestJob_DismissWarningRevision(uint16_t revision)' in job
