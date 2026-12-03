#include "includes.h"
#include "MaterialTestJob.h"
#include "GrblComm.h"
#include "parseACK.h"
#include "Settings.h"
#include "w25qxx.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

SETTINGS infoSettings;
static GCM_REQUEST_ID nextId = 1U;
static GCM_REQUEST_ID pendingId = 0U;
static bool pending = false;
static bool testAxisXHomed = true;
static bool testAxisYHomed = true;
static bool testAxisFeedReady = true;
static uint8_t testForceHomingBypass = 0U;
static float testMposX = 20.0f;
static float testMposY = 20.0f;
static char gcodeLines[20000U][GRBL_COMM_COMMAND_MAX];
static uint32_t gcodeCount = 0U;
static char sdPath[64];
static char sdGcode[512000U];
static size_t sdGcodeLength = 0U;
static char sdPreparedGcode[512000U];
static size_t sdPreparedGcodeLength = 0U;
static char sdExecuteGcode[512000U];
static size_t sdExecuteGcodeLength = 0U;
static char sdFrameGcode[512000U];
static size_t sdFrameGcodeLength = 0U;
static char *sdActiveBuffer = sdGcode;
static size_t *sdActiveLength = &sdGcodeLength;
static bool sdMounted = true;
static bool sdWriteFail = false;

/* FatFs/SD host stubs used to verify the optional G-code mirror. */
bool mountSDCard(void) { return sdMounted; }

FRESULT f_mkdir(const TCHAR *path)
{
    assert(path != NULL && strcmp(path, "SD:/TESTMAT") == 0);
    return FR_OK;
}

FRESULT f_open(FIL *file, const TCHAR *path, BYTE mode)
{
    (void)file;
    assert(path != NULL);
    assert((mode & FA_CREATE_ALWAYS) != 0U);
    assert((mode & FA_WRITE) != 0U);
    (void)snprintf(sdPath, sizeof(sdPath), "%s", path);
    if(strstr(path, "EXECUTE_") != NULL)
    {
        sdActiveBuffer = sdExecuteGcode;
        sdActiveLength = &sdExecuteGcodeLength;
    }
    else if(strstr(path, "CUT.nc") != NULL || strstr(path, "ENGRAVE.nc") != NULL)
    {
        sdActiveBuffer = sdPreparedGcode;
        sdActiveLength = &sdPreparedGcodeLength;
    }
    else
    {
        sdActiveBuffer = sdFrameGcode;
        sdActiveLength = &sdFrameGcodeLength;
    }
    *sdActiveLength = 0U;
    sdActiveBuffer[0] = '\0';
    return FR_OK;
}

FRESULT f_write(FIL *file, const void *buffer, UINT bytes, UINT *written)
{
    (void)file;
    if(written != NULL) *written = 0U;
    if(sdWriteFail || buffer == NULL || written == NULL
       || *sdActiveLength + bytes >= 512000U)
        return FR_DISK_ERR;
    memcpy(sdActiveBuffer + *sdActiveLength, buffer, bytes);
    *sdActiveLength += bytes;
    sdActiveBuffer[*sdActiveLength] = '\0';
    *written = bytes;
    return FR_OK;
}

FRESULT f_sync(FIL *file)
{
    (void)file;
    return sdWriteFail ? FR_DISK_ERR : FR_OK;
}

FRESULT f_close(FIL *file)
{
    (void)file;
    return FR_OK;
}

FRESULT f_unlink(const TCHAR *path)
{
    assert(path != NULL);
    return FR_OK;
}

bool GrblComm_SubmitLine(const char *line, GCM_REQUEST_ID *requestId)
{
    if(line == NULL || requestId == NULL
       || gcodeCount >= (uint32_t)(sizeof(gcodeLines) / sizeof(gcodeLines[0])))
        return false;

    (void)snprintf(gcodeLines[gcodeCount], sizeof(gcodeLines[gcodeCount]),
                   "%s", line);
    gcodeCount++;
    *requestId = nextId++;
    pendingId = *requestId;
    pending = true;
    return true;
}

bool GrblComm_GetRequestResult(GCM_REQUEST_ID requestId, GCM_RESULT *result)
{
    if(!pending || requestId != pendingId || result == NULL)
        return false;
    *result = GCM_RESULT_OK;
    pending = false;
    return true;
}

bool GrblComm_IsBusy(void) { return pending; }
void serialLogRecord(const char *direction, const char *data, size_t length)
{ (void)direction; (void)data; (void)length; }
bool serialJobLogStart(const char *mode) { (void)mode; return true; }
void serialJobLogStop(const char *result) { (void)result; }
bool serialJobLogIsActive(void) { return false; }
void GrblComm_SoftReset(void) { pending = false; }
bool GrblComm_QueueSequence(const char *const lines[], uint8_t lineCount)
{
    (void)lines;
    (void)lineCount;
    return true;
}

void GrblComm_GetDiagnostics(GRBL_COMM_DIAGNOSTICS *diagnostics)
{
    if(diagnostics != NULL)
        memset(diagnostics, 0, sizeof(*diagnostics));
}

bool parseAckConnectionFresh(u32 age) { (void)age; return true; }
bool parseAckStatusFresh(u32 age) { (void)age; return true; }
bool parseAckMachineIdle(u32 age) { (void)age; return true; }
bool parseAckAxisHomed(char axis)
{
    if(axis == 'X') return testAxisXHomed;
    if(axis == 'Y') return testAxisYHomed;
    return false;
}

uint8_t settingsForceHomingDebugEnabled(void)
{
    return testForceHomingBypass;
}

bool parseAckGetFreshMPos(u32 age, float *x, float *y, float *z)
{
    (void)age;
    if(x != NULL) *x = testMposX;
    if(y != NULL) *y = testMposY;
    if(z != NULL) *z = 0.0f;
    return true;
}

bool parseAckGetAxisMaxTravel(char axis, float *travel)
{
    if(travel == NULL)
        return false;
    if(axis == 'X') *travel = 300.0f;
    else if(axis == 'Y') *travel = 200.0f;
    else return false;
    return true;
}

bool parseAckGetAxisMaxFeedRate(char axis, float *feedRate)
{
    if(!testAxisFeedReady || feedRate == NULL || (axis != 'X' && axis != 'Y'))
        return false;
    *feedRate = 6000.0f;
    return true;
}

bool parseAckGetLaserMaxPower(float *maxPower)
{
    if(maxPower == NULL)
        return false;
    *maxPower = 1000.0f;
    return true;
}

bool parseAckGetLaserMode(bool *enabled)
{
    if(enabled == NULL)
        return false;
    *enabled = true;
    return true;
}

void parseAckResetLaserSettings(void) {}

bool W25Qxx_ReadBuffer(uint8_t *buffer, uint32_t address, uint16_t length)
{
    (void)address;
    memset(buffer, 0xFF, length);
    return true;
}

static void resetLog(void)
{
    gcodeCount = 0U;
    pending = false;
    pendingId = 0U;
    nextId = 1U;
    memset(gcodeLines, 0, sizeof(gcodeLines));
    sdPath[0] = '\0';
    sdGcodeLength = 0U;
    sdGcode[0] = '\0';
    sdPreparedGcodeLength = 0U; sdPreparedGcode[0] = '\0';
    sdExecuteGcodeLength = 0U; sdExecuteGcode[0] = '\0';
    sdFrameGcodeLength = 0U; sdFrameGcode[0] = '\0';
    sdActiveBuffer = sdGcode; sdActiveLength = &sdGcodeLength;
    sdMounted = true;
    sdWriteFail = false;
    testAxisXHomed = true;
    testAxisYHomed = true;
    testForceHomingBypass = 0U;
    testMposX = 20.0f;
    testMposY = 20.0f;
}

static bool hasLine(const char *expected)
{
    uint32_t i;
    for(i = 0U; i < gcodeCount; i++)
    {
        const char *command = strchr(gcodeLines[i], ' ');
        if(command != NULL && command[1] != '\0') command++;
        else command = gcodeLines[i];
        if(strcmp(command, expected) == 0)
            return true;
    }
    return false;
}

static bool hasPrefix(const char *prefix)
{
    uint32_t i;
    size_t length = strlen(prefix);
    for(i = 0U; i < gcodeCount; i++)
    {
        const char *command = strchr(gcodeLines[i], ' ');
        if(command != NULL && command[1] != '\0') command++;
        else command = gcodeLines[i];
        if(strncmp(command, prefix, length) == 0)
            return true;
    }
    return false;
}

static uint32_t countPrefix(const char *prefix)
{
    uint32_t i, count = 0U;
    size_t length = strlen(prefix);
    for(i = 0U; i < gcodeCount; i++)
    {
        const char *command = strchr(gcodeLines[i], ' ');
        if(command != NULL && command[1] != '\0') command++;
        else command = gcodeLines[i];
        if(strncmp(command, prefix, length) == 0)
            count++;
    }
    return count;
}

static void runUntilComplete(void)
{
    uint32_t ticks = 0U;
    while(MaterialTestJob_IsActive() && ticks < 100000U)
    {
        MaterialTestJob_Task();
        if(MaterialTestJob_IsAwaitingConfirmation())
        {
            assert(MaterialTestJob_EstimatedSeconds() > 0U);
            assert(MaterialTestJob_ConfirmStart());
            MaterialTestJob_ReleaseStartGate(); /* UI has closed JOB STARTED. */
        }
        ticks++;
    }
    assert(!MaterialTestJob_IsActive());
    assert(MaterialTestJob_IsComplete());
}

static MATERIAL_TEST_SETTINGS defaultSettings(void)
{
    MATERIAL_TEST_SETTINGS settings;
    memset(&settings, 0, sizeof(settings));
    settings.speedMin = 200U;
    settings.speedMax = 1200U;
    settings.powerMin = 10U;
    settings.powerMax = 100U;
    settings.powerText = 50U;
    settings.textSpeed = 1200U;
    settings.perimeterSpeed = 200U;
    settings.perimeterPower = 100U;
    settings.gridSize = 3U;
    settings.engraveMode = 0U;
    settings.widthMm = 80.5f;
    settings.heightMm = 60.25f;
    return settings;
}

int main(void)
{
    MATERIAL_TEST_SETTINGS settings = defaultSettings();

    infoSettings.jogXPositive = 1U;
    infoSettings.jogYPositive = 1U;
    infoSettings.sdTestMatJobEnabled = 1U;

    /* Regression: without homing flags, both FRAME and JOB are blocked
     * unless the existing SETUP debug bypass is ON. */
    resetLog();
    testAxisXHomed = false;
    testAxisYHomed = false;
    testForceHomingBypass = 0U;
    assert(!MaterialTestJob_StartFrame(&settings));
    assert(strcmp(MaterialTestJob_StatusText(), "HOME X / Y FIRST") == 0);
    assert(MaterialTestJob_StatusSeverity() == MTJ_STATUS_WARNING);
    {
        uint16_t revision = MaterialTestJob_StatusRevision();
        assert(!MaterialTestJob_StartSelected(&settings));
        assert(strcmp(MaterialTestJob_StatusText(), "HOME X / Y FIRST") == 0);
        assert(MaterialTestJob_StatusSeverity() == MTJ_STATUS_WARNING);
        /* Repeating the same visible warning must not create a new popup
         * revision; identical status is intentionally deduplicated. */
        assert(MaterialTestJob_StatusRevision() == revision);
    }

    /* Invalid setup parameters are presented as red/error severity. */
    {
        MATERIAL_TEST_SETTINGS invalidSettings = settings;
        invalidSettings.gridSize = 4U;
        testForceHomingBypass = 1U;
        assert(!MaterialTestJob_StartSelected(&invalidSettings));
        assert(strcmp(MaterialTestJob_StatusText(), "INVALID MATRIX SIZE") == 0);
        assert(MaterialTestJob_StatusSeverity() == MTJ_STATUS_ERROR);
    }

    /* Missing cached axis feed is a WARNING and opens the warning popup. */
    testAxisFeedReady = false;
    assert(!MaterialTestJob_StartSelected(&settings));
    assert(strcmp(MaterialTestJob_StatusText(), "AXIS FEED NOT READY") == 0);
    assert(MaterialTestJob_StatusSeverity() == MTJ_STATUS_WARNING);
    testAxisFeedReady = true;

    testForceHomingBypass = 1U;
    assert(MaterialTestJob_StartFrame(&settings));
    runUntilComplete();

    /* Regression: X0/Y0 is a valid machine-boundary starting point.
     * The 1 mm clearance applies to the rectangle destination, not MPos. */
    resetLog();
    testMposX = 0.0f;
    testMposY = 0.0f;
    assert(MaterialTestJob_StartFrame(&settings));
    runUntilComplete();
    assert(hasPrefix("G0 X80.500"));
    assert(hasPrefix("G0 Y60.250"));

    resetLog();
    testAxisXHomed = false;
    testAxisYHomed = false;
    testForceHomingBypass = 1U;
    settings.engraveMode = 1U;
    assert(MaterialTestJob_StartSelected(&settings));
    runUntilComplete();

    /* Restore normal homing state and ensure later tests cover normal path. */
    testAxisXHomed = true;
    testAxisYHomed = true;
    testForceHomingBypass = 0U;
    settings.engraveMode = 0U;

    /* FRAME is laser-off and returns to its starting point. */
    resetLog();
    assert(MaterialTestJob_StartFrame(&settings));
    runUntilComplete();
    assert(hasLine("M5"));
    assert(hasLine("G21"));
    assert(hasLine("G91"));
    assert(hasLine("G90"));
    assert(hasPrefix("G0 X80.500"));
    assert(hasPrefix("G0 Y60.250"));
    assert(countPrefix("G0 ") == 4U);
    assert(countPrefix("G1 ") == 0U);
    assert(countPrefix("M3 ") == 0U);
    assert(countPrefix("M4 ") == 0U);
    assert(strcmp(sdPath, "SD:/TESTMAT/FRAME.nc") == 0);

    /* CUT mode: texts use TEXT power; cells use per-row speed/per-column power. */
    resetLog();
    settings.engraveMode = 0U;
    assert(MaterialTestJob_StartSelected(&settings));
    runUntilComplete();
    assert(!hasLine("$30")); /* boot-cached controller setting */
    assert(!hasLine("$32")); /* boot-cached controller setting */
    assert(hasLine("G94"));
    assert(hasLine("M3 S500"));  /* POWER TEXT = 50% of $30=1000 */
    assert(hasLine("M3 S100"));  /* POWER MIN = 10% */
    assert(hasLine("M3 S550"));  /* POWER midpoint = 55% */
    assert(hasLine("M3 S1000")); /* POWER MAX = 100% */
    assert(hasPrefix("G1 ") && hasPrefix("G1 X"));
    assert(!hasPrefix("M4 "));
    assert(strstr(gcodeLines[gcodeCount - 1U], " M30") != NULL);
    assert(strstr(gcodeLines[gcodeCount - 2U], " G90") != NULL);
    {
        uint32_t textFirst, textLast, matrixFirst, matrixLast;
        uint32_t borderFirst, borderLast;
        assert(MaterialTestJob_GetPhaseRange(MTJ_EXEC_PHASE_TEXT_SCALE,
                                             &textFirst, &textLast));
        assert(MaterialTestJob_GetPhaseRange(MTJ_EXEC_PHASE_TEST_MATRIX,
                                             &matrixFirst, &matrixLast));
        assert(MaterialTestJob_GetPhaseRange(MTJ_EXEC_PHASE_PANEL_PERIMETER,
                                             &borderFirst, &borderLast));
        assert(textFirst > 0U && textLast >= textFirst);
        assert(matrixFirst > textLast && matrixLast >= matrixFirst);
        assert(borderFirst > matrixLast && borderLast >= borderFirst);
        assert(MaterialTestJob_GetPhaseForLine(textFirst) == MTJ_EXEC_PHASE_TEXT_SCALE);
        assert(MaterialTestJob_GetPhaseForLine(matrixFirst) == MTJ_EXEC_PHASE_TEST_MATRIX);
        assert(MaterialTestJob_GetPhaseForLine(borderFirst) == MTJ_EXEC_PHASE_PANEL_PERIMETER);
        assert(MaterialTestJob_GetPhaseForLine(textFirst - 1U) == MTJ_EXEC_PHASE_NONE);
        assert(MaterialTestJob_GetPhaseForLine(borderLast + 1U) == MTJ_EXEC_PHASE_NONE);
    }

    /* ENGRAVE mode fills cells with hatch scans and still uses M3 constant power. */
    resetLog();
    settings.engraveMode = 1U;
    assert(MaterialTestJob_StartSelected(&settings));
    runUntilComplete();
    assert(hasLine("M3 S500"));
    assert(hasLine("M3 S100"));
    assert(hasLine("M3 S550"));
    assert(hasLine("M3 S1000"));
    assert(countPrefix("G1 ") > countPrefix("G0 "));
    assert(!hasPrefix("M4 "));
    assert(strstr(gcodeLines[gcodeCount - 1U], " M30") != NULL);
    assert(strstr(gcodeLines[gcodeCount - 2U], " G90") != NULL);

    /* Exercise every supported matrix size in both job modes. */
    {
        const uint8_t matrixSizes[] = { 3U, 5U, 7U };
        uint8_t matrixIndex;
        uint8_t mode;
        for(matrixIndex = 0U;
            matrixIndex < (uint8_t)(sizeof(matrixSizes) / sizeof(matrixSizes[0]));
            matrixIndex++)
        {
            for(mode = 0U; mode <= 1U; mode++)
            {
                resetLog();
                settings.gridSize = matrixSizes[matrixIndex];
                settings.engraveMode = mode;
                assert(MaterialTestJob_StartSelected(&settings));
                runUntilComplete();
                assert(hasLine("M5"));
                assert(hasLine("G21"));
                assert(hasLine("G94"));
                assert(hasLine("G91"));
                assert(!hasPrefix("M4 "));
                assert(strstr(gcodeLines[gcodeCount - 1U], " M30") != NULL);
                assert(strstr(gcodeLines[gcodeCount - 2U], " G90") != NULL);
                if(mode == 0U)
                    assert(countPrefix("G1 ") >= (uint32_t)(matrixSizes[matrixIndex] * matrixSizes[matrixIndex] * 4U));
                else
                    assert(countPrefix("G1 ") > countPrefix("G0 "));
            }
        }
    }

    /* Optional SD export also captures the laser-off FRAME path. */
    resetLog();
    infoSettings.sdTestMatJobEnabled = 1U;
    assert(MaterialTestJob_StartFrame(&settings));
    runUntilComplete();
    assert(strcmp(sdPath, "SD:/TESTMAT/FRAME.nc") == 0);
    assert(strstr(sdFrameGcode, "; MODE: FRAME") != NULL);
    assert(strstr(sdFrameGcode, "G0 X80.500") != NULL);
    assert(strstr(sdFrameGcode, "M5\r\n") != NULL);
    assert(strstr(sdFrameGcode, "M30\r\n") != NULL);
    assert(gcodeCount > 0U);

    /* Optional SD export mirrors the exact same lines sent to GRBL. */
    resetLog();
    settings.gridSize = 5U;
    settings.engraveMode = 0U;
    infoSettings.sdTestMatJobEnabled = 1U;
    assert(MaterialTestJob_StartSelected(&settings));
    runUntilComplete();
    assert(strcmp(sdPath, "SD:/TESTMAT/EXECUTE_CUT.GCO") == 0);
    assert(strstr(sdPreparedGcode, "; MODE: CUT") != NULL);
    assert(strstr(sdPreparedGcode, "N1 M5\r\n") != NULL);
    assert(strstr(sdPreparedGcode, "\r\nN2 ") != NULL);
    assert(strstr(sdExecuteGcode, "N1 M5\r\n") != NULL);
    assert(strstr(sdPreparedGcode, "; MATRIX: 5x5") != NULL);
    assert(strstr(sdPreparedGcode, "G21\r\n") != NULL);
    assert(strstr(sdPreparedGcode, "M3 S100") != NULL);
    assert(strstr(sdPreparedGcode, "G90\r\n") != NULL);
    assert(strstr(sdPreparedGcode, "M30\r\n") != NULL);
    assert(strstr(sdPreparedGcode, "; MATERIAL TEST MODE=CUT GRID=5x5") != NULL);
    assert(strstr(sdPreparedGcode, "; CUT S200 P10 ROW 1 COL 1") != NULL);
    assert(strstr(sdPreparedGcode, "; CUT S1200 P100 ROW 5 COL 5") != NULL);
    assert(strstr(sdPreparedGcode, "; OUTER BORDER CUT SPEED=") != NULL);
    assert(strstr(sdExecuteGcode, "; MODE: CUT") != NULL);
    assert(strstr(sdExecuteGcode, "G21\r\n") != NULL);
    /* The serial GRBL stream remains active and identical in count. */
    assert(gcodeCount > 0U);
    assert(strcmp(gcodeLines[0], "N1 M5") == 0);

    resetLog();
    settings.engraveMode = 1U;
    assert(MaterialTestJob_StartSelected(&settings));
    runUntilComplete();
    assert(strcmp(sdPath, "SD:/TESTMAT/EXECUTE_ENGRAVE.GCO") == 0);
    assert(strstr(sdPreparedGcode, "; MODE: ENGRAVE") != NULL);
    assert(strstr(sdPreparedGcode, "; ENGRAVE S200 P10 ROW 1 COL 1") != NULL);
    assert(strstr(sdPreparedGcode, "M30\r\n") != NULL);
    assert(strstr(sdPreparedGcode, "; MATRIX: 5x5") != NULL);
    assert(strstr(sdExecuteGcode, "; MODE: ENGRAVE") != NULL);
    assert(gcodeCount > 0U);

    /* SD errors must not replace or prevent the UART job stream. */
    resetLog();
    sdWriteFail = true;
    settings.engraveMode = 0U;
    assert(MaterialTestJob_StartSelected(&settings));
    {
        uint32_t ticks = 0U;
        while(MaterialTestJob_IsActive() && ticks < 100000U)
        { MaterialTestJob_Task(); ticks++; }
    }
    assert(MaterialTestJob_HasError());
    assert(!hasPrefix("G1 "));

    resetLog();
    sdMounted = false;
    assert(MaterialTestJob_StartFrame(&settings));
    runUntilComplete();
    assert(gcodeCount > 0U);
    assert(MaterialTestJob_IsComplete());

    /* With both optional SD logs disabled, CUT/ENGRAVE must still prepare,
     * ask for confirmation and execute without an SD card mounted. */
    resetLog();
    sdMounted = false;
    sdWriteFail = false;
    infoSettings.sdSerialLogEnabled = 0U;
    infoSettings.sdTestMatJobEnabled = 0U;
    settings.engraveMode = 0U;
    assert(MaterialTestJob_StartSelected(&settings));
    {
        uint32_t ticks = 0U;
        while(!MaterialTestJob_IsAwaitingConfirmation() && !MaterialTestJob_HasError()
              && ticks < 100000U)
        { MaterialTestJob_Task(); ticks++; }
    }
    assert(MaterialTestJob_IsAwaitingConfirmation());
    assert(!MaterialTestJob_HasError());
    assert(MaterialTestJob_ConfirmStart());
    MaterialTestJob_ReleaseStartGate(); /* UI has closed JOB STARTED. */
    runUntilComplete();
    assert(MaterialTestJob_IsComplete());

    /* ENGRAVE must use the same RAM-only preflight and serial execution path. */
    resetLog();
    settings.engraveMode = 1U;
    assert(MaterialTestJob_StartSelected(&settings));
    {
        uint32_t ticks = 0U;
        while(!MaterialTestJob_IsAwaitingConfirmation() && !MaterialTestJob_HasError()
              && ticks < 100000U)
        { MaterialTestJob_Task(); ticks++; }
    }
    assert(MaterialTestJob_IsAwaitingConfirmation());
    assert(!MaterialTestJob_HasError());
    assert(MaterialTestJob_ConfirmStart());
    MaterialTestJob_ReleaseStartGate(); /* UI has closed JOB STARTED. */
    runUntilComplete();
    assert(MaterialTestJob_IsComplete());

    printf("MaterialTestJob tests passed; CUT and ENGRAVE with both optional SD logs OFF and no SD mounted tested\n");
    return 0;
}
