#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../TFT35/src/User/Menu/Job.c"

static const char *fakeData = "G21\nG90\nM3 S500\nG1 X10 Y10 F300\nM5\n";
static char sent[16][GRBL_COMM_COMMAND_MAX];
static unsigned sentCount;
static GCM_REQUEST_ID nextId = 1U;
static uint32_t fakeTicks;
static bool fakeLaserModeEnabled = true;

FRESULT f_open(FIL *fp, const TCHAR *path, BYTE mode)
{ (void)path; (void)mode; fp->fptr = 0; return FR_OK; }
FRESULT f_read(FIL *fp, void *buff, UINT requested, UINT *readCount)
{
    size_t len = strlen(fakeData);
    size_t remain = (fp->fptr < len) ? len - (size_t)fp->fptr : 0U;
    size_t n = remain < requested ? remain : requested;
    memcpy(buff, fakeData + fp->fptr, n);
    fp->fptr += (FSIZE_t)n; *readCount = (UINT)n; return FR_OK;
}
FRESULT f_close(FIL *fp) { (void)fp; return FR_OK; }
bool MaterialTestJob_IsActive(void) { return false; }
bool parseAckConnectionFresh(uint32_t age) { (void)age; return true; }
bool parseAckStatusFresh(uint32_t age) { (void)age; return true; }
bool parseAckMachineIdle(uint32_t age) { (void)age; return true; }
bool parseAckGetLaserMode(bool *enabled) { *enabled = fakeLaserModeEnabled; return true; }
bool GrblComm_IsBusy(void) { return false; }
bool GrblComm_SubmitLine(const char *line, GCM_REQUEST_ID *id)
{
    assert(sentCount < 16U);
    (void)snprintf(sent[sentCount++], GRBL_COMM_COMMAND_MAX, "%s", line);
    *id = nextId++;
    return true;
}
bool GrblComm_GetRequestResult(GCM_REQUEST_ID id, GCM_RESULT *result)
{ (void)id; *result = GCM_RESULT_OK; return true; }
void GrblComm_SoftReset(void) {}
bool GrblComm_QueueSequence(const char *const lines[], uint8_t count)
{ (void)lines; (void)count; return true; }
uint32_t OS_GetTime(void) { return ++fakeTicks; }

int main(void)
{
    unsigned guard = 0U;
    (void)snprintf(jobSelectedPath, sizeof(jobSelectedPath), "SD:/test.nc");
    (void)snprintf(jobSelectedName, sizeof(jobSelectedName), "test.nc");
    assert(jobAnalyzeFile());
    assert(jobHasLaserCommands);
    jobSdReady = true;
    jobStartRun();
    assert(jobRunState == JOB_RUN_STREAM);
    while(jobRunState != JOB_RUN_COMPLETE && jobRunState != JOB_RUN_FAILED && guard++ < 40U)
        jobRunTask();
    assert(jobRunState == JOB_RUN_COMPLETE);
    assert(sentCount == 7U);
    assert(strcmp(sent[0], "G21") == 0);
    assert(strcmp(sent[1], "G90") == 0);
    assert(strcmp(sent[2], "M3 S500") == 0);
    assert(strcmp(sent[3], "G1 X10 Y10 F300") == 0);
    assert(strcmp(sent[4], "M5") == 0);
    assert(strcmp(sent[5], "M5") == 0);
    assert(strcmp(sent[6], "G90") == 0);
    assert(jobRunLine == 5U);
    printf("job stream OK: %u acknowledged file lines; cached $32 gate + M5/G90 cleanup\n", (unsigned)jobRunLine);

    /* A laser file must never start streaming if the $32 preflight says OFF. */
    sentCount = 0U;
    fakeLaserModeEnabled = false;
    jobRunState = JOB_RUN_IDLE;
    jobRunRequestPending = false;
    jobRunRequestId = 0U;
    jobRunCommandReady = false;
    jobRunLine = 0U;
    jobRunFileOpen = false;
    assert(jobAnalyzeFile());
    jobStartRun();
    assert(jobRunState == JOB_RUN_FAILED);
    assert(sentCount == 0U);
    printf("laser-mode gate OK: cached $32=0 blocks all file G-code\n");
    return 0;
}
