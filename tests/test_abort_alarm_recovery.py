from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]

def read(rel):
    return (ROOT / rel).read_text()

def test_soft_reset_disconnect_does_not_discard_abort_unlock():
    comm = read('TFT35/src/User/API/GrblComm.c')
    monitor = read('TFT35/src/User/API/ControllerMonitor.c')
    header = read('TFT35/src/User/API/GrblComm.h')
    assert 'intentionalSoftResetDisconnectPending = true;' in comm
    assert 'GrblComm_ConsumeIntentionalSoftResetDisconnect' in comm
    assert 'bool GrblComm_ConsumeIntentionalSoftResetDisconnect(void);' in header
    assert '&& !intentionalSoftReset' in monitor
    assert 'GrblComm_ResetSession();' in monitor

def test_abort_queues_laser_off_then_unlock_after_soft_reset():
    job = read('TFT35/src/User/Menu/MaterialTestJob.c')
    assert 'abortSafetySequence[] = {"M5", "$X"}' in job
    assert 'GrblComm_SoftReset();' in job
    assert 'GrblComm_QueueSequence(abortSafetySequence, 2U)' in job

def test_stale_not_idle_warning_clears_only_after_fresh_idle():
    job = read('TFT35/src/User/Menu/MaterialTestJob.c')
    task = job.split('void MaterialTestJob_Task(void)', 1)[1]
    block = task.split('/* Hard safety gate:', 1)[0]
    assert 'strcmp(mtjStatus, "CONTROLLER NOT IDLE") == 0' in block
    assert 'parseAckConnectionFresh(MTJ_STATUS_MAX_AGE)' in block
    assert 'parseAckStatusFresh(MTJ_STATUS_MAX_AGE)' in block
    assert 'parseAckMachineIdle(MTJ_STATUS_MAX_AGE)' in block
    assert 'mtjSetStatus("READY")' in block

def test_warning_dismissal_is_per_status_revision():
    ui = read('TFT35/src/User/Menu/MaterialTest.c')
    revision = ui.split('if(revision != observedStatusRevision)', 1)[1].split('if(!MaterialTestJob_HasError())', 1)[0]
    assert 'warningPopupDismissed = false;' in revision
    assert 'warningPopupVisible && strcmp(observedJobStatus, "READY") == 0' in revision
