#!/usr/bin/env python3
"""Source-level regression checks for the Material Test confirmation modal."""
from pathlib import Path
root = Path(__file__).resolve().parents[1]
src = (root / 'TFT35/src/User/Menu/MaterialTest.c').read_text()

# Monitor rendering must be gated by RUNNING, never the broader ACTIVE state.
assert 'if(MaterialTestJob_IsRunning()\n           && !MaterialTestJob_IsFrame()\n           && !infoPopupVisible && !estimatePopupVisible\n           && !errorPopupVisible && !warningPopupVisible)' in src

# READY_CONFIRM uses its own touch sampler, not the scene's shared KEY_GetValue list.
modal = src.split('if(MaterialTestJob_IsAwaitingConfirmation())\n        {', 1)[1].split('/* Popup hit targets', 1)[0]
assert 'materialGetPopupTouchKey()' in src
assert 'KEY_GetValue' not in modal
assert 'if(key == 0U)' in modal and 'if(key == 1U)' in modal

# Popup geometry: native 300x180 at (90,70); hitboxes match the supplied
# ABORT and EXECUTE artwork in absolute display coordinates.
assert '#define MT_POPUP_X           90U' in src
assert '#define MT_POPUP_Y           70U' in src
assert '{114, 200, 233, 237}' in src
assert '{249, 200, 369, 237}' in src
assert 'MT_INFO_PANEL_ADDR' in src and 'MT_ERROR_PANEL_ADDR' in src
assert 'MT_WARNING_PANEL_ADDR' in src and 'materialDrawWarningPopup' in src
assert 'materialDrawErrorPopup(MaterialTestJob_StatusText())' in src
assert 'materialGetErrorTouchKey()' in src
assert 'if(key == 0U) /* OK dismisses the notice; it never restarts a failed job. */' in src
assert 'materialDrawInfoPopup(observedJobStatus)' in src

# JOB CANCELLED is terminal: clear the stale monitor state before restoring
# the Material Test scene, so the inactive-monitor branch cannot redraw values.
warning_dismiss = src.split('if(key == 0U) /* OK dismisses the notice; it never restarts a failed job. */', 1)[1].split('continue;', 1)[0]
assert 'strncmp(MaterialTestJob_StatusText(), "JOB CANCELLED", 13U) == 0' in warning_dismiss
assert warning_dismiss.index('monitorVisible = false;') < warning_dismiss.index('materialRestoreAfterPopup(')
assert warning_dismiss.index('monitorWasRunning = false;') < warning_dismiss.index('materialRestoreAfterPopup(')

# JOB STARTED is armed once per preparation cycle. Other INFO status revisions
# must not replace an already visible popup or restart its timer.
assert 'bool jobPreparationCycleActive = false;' in src
assert 'if(!jobPreparationCycleActive)' in src
assert 'else if(materialIsInfoStatus(observedJobStatus)\n                            && !infoPopupVisible)' in src
assert 'u32 infoPopupDurationTicks = 150U;' in src
assert '>= infoPopupDurationTicks' in src

# Dismissing JOB CANCELLED returns directly to Material Test; it must not
# restore the stale numeric JOB monitor for an intermediate frame.
cancel_dismiss = src.split('if(strncmp(observedJobStatus, "JOB CANCELLED", 13U) == 0)', 1)[1].split('else', 1)[0]
assert 'materialDrawScene();' in cancel_dismiss
assert 'materialDrawStatus();' in cancel_dismiss
assert 'monitorVisible = false;' in cancel_dismiss
assert 'jobStartPopupPending && jobStartPopupDismissed && !infoPopupVisible' in src

# While the live monitor is visible, use its dedicated touch sampler instead
# of the shared rectangle list where EXIT (index 4) overlaps ABORT JOB (8).
assert 'else if(monitorVisible)\n        {\n            /* ABORT JOB wins over the overlapping EXIT hitbox' in src
assert 'key = materialGetMonitorTouchKey();' in src
monitor_sampler = src.split('static u16 materialGetMonitorTouchKey(void)', 1)[1].split('static const GUI_RECT materialTouchRect', 1)[0]
assert 'materialMonitorTouchKey = 8U;' in monitor_sampler
assert 'return (releasedKey == 8U) ? 8U : 0xFFFFU;' in monitor_sampler
assert 'K40_ExitButton_TouchCallback(releasedKey, 0U);' not in monitor_sampler

# Active-job ABORT must stop the laser and then unlock GRBL, in that order.
job_src = (root / 'TFT35/src/User/Menu/MaterialTestJob.c').read_text()
assert 'abortSafetySequence[] = {"M5", "$X"}' in job_src
assert 'GrblComm_SoftReset();' in job_src
assert 'GrblComm_QueueSequence(abortSafetySequence, 2U)' in job_src

print('MaterialTest UI modal and monitor-touch priority source checks passed')

# While any modal popup is visible, the live monitor must not redraw over it.
assert '&& !infoPopupVisible && !estimatePopupVisible' in src
assert '&& !errorPopupVisible && !warningPopupVisible)' in src
