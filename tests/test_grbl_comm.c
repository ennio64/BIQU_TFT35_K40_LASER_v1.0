#include "includes.h"
#include "GrblComm.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <math.h>

HOST infoHost;
static u32 mockTime;
static u32 mockStatusGeneration;
static bool mockIdle;
static bool mockStatusFresh;
static const char *mockMachineState = "Unknown";
static bool txAccepted;
static bool txDone;
static bool txSuccess;
static uint16_t txToken;
static char txPayload[USART1_TX_MAX_FRAME + 1U];
static uint8_t realtimeBytes[16];
static size_t realtimeCount;
static unsigned afterFrameCount;
static uint32_t serialLogs;
static float coordinateValues[3];
static bool relativeMode;

u32 OS_GetTime(void) { return mockTime; }

bool USART1_TxSubmit(const uint8_t *data, size_t length, uint16_t token)
{
    if(txAccepted || length > USART1_TX_MAX_FRAME) return false;
    memcpy(txPayload, data, length);
    txPayload[length] = '\0';
    txToken = token;
    txAccepted = true;
    txDone = false;
    return true;
}
bool USART1_TxTakeComplete(uint16_t *token, bool *success)
{
    if(!txDone) return false;
    if(token) *token = txToken;
    if(success) *success = txSuccess;
    txDone = false;
    txAccepted = false;
    return true;
}
bool USART1_SendRealtime(uint8_t value)
{
    if(realtimeCount >= sizeof(realtimeBytes)) return false;
    realtimeBytes[realtimeCount++] = value;
    return true;
}
bool USART1_SendRealtimeAfterFrame(uint8_t value)
{
    afterFrameCount++;
    return USART1_SendRealtime(value);
}
void USART1_TxAbort(void)
{
    if(txAccepted)
    {
        txSuccess = false;
        txDone = true;
    }
}
void USART1_GetDiagnostics(USART1_DIAGNOSTICS *out)
{
    if(out) memset(out, 0, sizeof(*out));
}
void USART1_RxFlush(void) {}
void serialLogRecord(const char *direction, const char *data, size_t length)
{
    (void)direction; (void)data; (void)length; serialLogs++;
}
void coordinateSetAxis(AXIS axis, float position) { coordinateValues[axis] = position; }
void coorSetRelative(bool mode) { relativeMode = mode; }
u32 parseAckStatusGeneration(void) { return mockStatusGeneration; }
const char *parseAckMachineState(void) { return mockMachineState; }
bool parseAckStatusFresh(u32 maxAgeTicks) { (void)maxAgeTicks; return mockStatusFresh; }
bool parseAckMachineIdle(u32 maxAgeTicks) { (void)maxAgeTicks; return mockIdle; }
void parseAckInvalidateMPos(void) {}
void parseAckInvalidateHoming(void) {}
void parseAckResetAxisTravel(void) {}
uint32_t parseAckRxLineOverflowCount(void) { return 0U; }
uint32_t serialLogGetDroppedCount(void) { return 0U; }
void parseAckResetSession(void) { infoHost.connected = false; }

static uint8_t queuedCount(void)
{
    GRBL_COMM_DIAGNOSTICS diagnostics;
    GrblComm_GetDiagnostics(&diagnostics);
    return diagnostics.queued_commands;
}

static void completeTx(bool success)
{
    assert(txAccepted);
    txSuccess = success;
    txDone = true;
}

int main(void)
{
    const char *seq[3] = {"M3 S50\n", "G4 P0.1\n", "M5\n"};
    GCM_REQUEST_ID requestId;
    GCM_RESULT requestResult;
    uint8_t i;

    memset(&infoHost, 0, sizeof(infoHost));
    GrblComm_Init();

    assert(GrblComm_QueueFormatted("G90\n"));
    assert(GrblComm_QueueFormatted("G91"));
    assert(queuedCount() == 2U);
    infoHost.connected = true;
    GrblComm_Task();
    assert(txAccepted && strcmp(txPayload, "G90\n") == 0);
    completeTx(true);
    GrblComm_Task();
    GrblComm_OnAck();
    GrblComm_Task();
    assert(txAccepted && strcmp(txPayload, "G91\n") == 0);
    completeTx(true);
    GrblComm_Task();
    GrblComm_OnAck();
    assert(queuedCount() == 0U);

    assert(GrblComm_QueueFormatted("G1 X%.3f F%d", 12.345, 3000));
    GrblComm_Task();
    assert(txAccepted && strcmp(txPayload, "G1 X12.345 F3000\n") == 0);
    completeTx(true);
    GrblComm_Task();
    GrblComm_OnAck();
    assert(GrblComm_QueueFormatted("G1 Z%.3f", -0.125));
    GrblComm_Task();
    assert(txAccepted && strcmp(txPayload, "G1 Z-0.125\n") == 0);
    completeTx(true);
    GrblComm_Task();
    GrblComm_OnAck();
    assert(GrblComm_QueueFormatted("G90\n"));
    GrblComm_Task();
    completeTx(true);
    GrblComm_Task();
    GrblComm_OnAck();
    assert(GrblComm_QueueFormatted("G21 G53 G1 Z5.000 F3000"));
    GrblComm_Task();
    assert(txAccepted && strcmp(txPayload, "G21 G53 G1 Z5.000 F3000\n") == 0);
    completeTx(true);
    GrblComm_Task();
    GrblComm_OnAck();
    assert(coordinateValues[Z_AXIS] == 5.0f);
    {
        char tooLong[120];
        memset(tooLong, 'X', sizeof(tooLong) - 1U);
        tooLong[sizeof(tooLong) - 1U] = '\0';
        assert(!GrblComm_QueueFormatted("%s", tooLong));
        assert(!GrblComm_QueueFormatted("M7\nM8"));
        assert(!GrblComm_QueueFormatted("G1 X%.3f", NAN));
        assert(queuedCount() == 0U);
    }

    for(i = 0U; i < GRBL_COMM_QUEUE_CAPACITY; i++)
        assert(GrblComm_QueueFormatted("G1 X%u", (unsigned)i));
    assert(!GrblComm_QueueFormatted("G1 X999"));
    GrblComm_ResetSession();

    for(i = 0U; i < (GRBL_COMM_QUEUE_CAPACITY - 1U); i++)
        assert(GrblComm_QueueFormatted("G1 X%u", (unsigned)i));
    assert(!GrblComm_QueueSequence(seq, 3U));
    assert(queuedCount() == GRBL_COMM_QUEUE_CAPACITY - 1U);
    GrblComm_ResetSession();

    infoHost.connected = false;
    assert(GrblComm_QueueFormatted("G1 X12.5\n"));
    GrblComm_Task();
    assert(!txAccepted); /* disconnected commands remain queued */
    infoHost.connected = true;
    GrblComm_Task();
    assert(txAccepted);
    assert(strcmp(txPayload, "G1 X12.5\n") == 0);
    assert(queuedCount() == 0U);
    assert(GrblComm_IsBusy());
    completeTx(true);
    GrblComm_Task();
    {
        GRBL_COMM_DIAGNOSTICS diagnostics;
        GrblComm_GetDiagnostics(&diagnostics);
        assert(diagnostics.ack_waiting);
    }
    GrblComm_OnAck();
    assert(!GrblComm_IsBusy());
    assert(coordinateValues[X_AXIS] == 12.5f);

    /* MAIN 2 cabin-light commands use the normal acknowledged G-code queue. */
    assert(GrblComm_QueueFormatted("M64 P0"));
    GrblComm_Task();
    assert(txAccepted && strcmp(txPayload, "M64 P0\n") == 0);
    completeTx(true);
    GrblComm_Task();
    GrblComm_OnAck();
    assert(GrblComm_QueueFormatted("M65 P0"));
    GrblComm_Task();
    assert(txAccepted && strcmp(txPayload, "M65 P0\n") == 0);
    completeTx(true);
    GrblComm_Task();
    GrblComm_OnAck();

    /* MAIN 2 HOLD/CYCLE START use GRBL real-time bytes, not queued G-code. */
    assert(GrblComm_SendRealtime((uint8_t)'!'));
    assert(GrblComm_SendRealtime((uint8_t)'~'));
    assert(realtimeCount >= 2U);
    assert(realtimeBytes[realtimeCount - 2U] == (uint8_t)'!');
    assert(realtimeBytes[realtimeCount - 1U] == (uint8_t)'~');

    assert(GrblComm_QueueSequence(seq, 3U));
    assert(queuedCount() == 3U);
    GrblComm_Task();
    assert(txAccepted && strcmp(txPayload, "M3 S50\n") == 0);
    completeTx(true);
    GrblComm_Task();
    GrblComm_OnAck();
    GrblComm_Task();
    assert(txAccepted && strcmp(txPayload, "G4 P0.1\n") == 0);

    /* Timeout blocks the queue until a fresh Idle status report. */
    completeTx(true);
    GrblComm_Task();
    mockTime += 51U;
    GrblComm_TimeoutTask();
    assert(GrblComm_IsBusy());
    assert(GrblComm_QueueFormatted("G90\n"));
    GrblComm_Task();
    assert(!txAccepted);
    mockStatusGeneration++;
    mockIdle = true;
    GrblComm_Task();
    assert(txAccepted && strcmp(txPayload, "M5\n") == 0);

    /* Session reset discards queued work and sends only realtime reset. */
    GrblComm_SoftReset();
    assert(queuedCount() == 1U); /* safety M5 survives reset */
    assert(GrblComm_IsBusy());
    assert(realtimeCount == 3U && realtimeBytes[2] == 0x18U);
    infoHost.connected = true;
    GrblComm_Task();
    assert(txAccepted && strcmp(txPayload, "M5\n") == 0);
    completeTx(true);
    GrblComm_Task();
    GrblComm_OnAck();
    assert(queuedCount() == 0U);

    /* TX watchdog aborts a stuck frame, resets the parser boundary, and never
     * retries the uncertain command. */
    infoHost.connected = true;
    assert(GrblComm_SubmitLine("G90", &requestId));
    GrblComm_Task();
    assert(txAccepted);
    mockTime += 100U;
    GrblComm_TimeoutTask();
    GrblComm_Task();
    assert(!txAccepted);
    assert(!GrblComm_IsBusy());
    assert(realtimeCount == 4U && realtimeBytes[3] == 0x18U);
    assert(GrblComm_GetRequestResult(requestId, &requestResult));
    assert(requestResult == GCM_RESULT_TX_UNCERTAIN);
    infoHost.connected = true; /* simulated post-reset status */

    /* Explicit controller errors complete the transaction as failure. */
    assert(GrblComm_QueueFormatted("G91\n"));
    GrblComm_Task();
    assert(txAccepted);
    completeTx(true);
    GrblComm_Task();
    GrblComm_OnError(false, "error:2");
    assert(!GrblComm_IsBusy());
    assert(!GrblComm_LastResponseOk());
    {
        GRBL_COMM_DIAGNOSTICS diagnostics;
        GrblComm_GetDiagnostics(&diagnostics);
        assert(diagnostics.last_result == GCM_RESULT_CONTROLLER_ERROR);
        assert(strcmp(diagnostics.last_response, "error:2") == 0);
        assert(strcmp(diagnostics.last_command, "G91\n") == 0);
    }

    /* Request IDs expose pending and terminal results without queue access. */
    assert(GrblComm_SubmitLine("G1 Y7", &requestId));
    assert(requestId != 0U);
    assert(GrblComm_GetRequestResult(requestId, &requestResult));
    assert(requestResult == GCM_RESULT_PENDING);
    GrblComm_Task();
    completeTx(true);
    GrblComm_Task();
    GrblComm_OnAck();
    assert(GrblComm_GetRequestResult(requestId, &requestResult));
    assert(requestResult == GCM_RESULT_OK);

    /* The controller may return its terminal line before the main loop has
     * consumed the physical TX-complete token. Preserve and apply that reply. */
    assert(GrblComm_SubmitLine("G1 X9", &requestId));
    GrblComm_Task();
    assert(txAccepted);
    GrblComm_OnAck();
    {
        GRBL_COMM_DIAGNOSTICS diagnostics;
        GrblComm_GetDiagnostics(&diagnostics);
        assert(diagnostics.early_response_pending);
    }
    completeTx(true);
    GrblComm_Task();
    assert(GrblComm_GetRequestResult(requestId, &requestResult));
    assert(requestResult == GCM_RESULT_OK);
    assert(!GrblComm_IsBusy());

    assert(GrblComm_SubmitLine("G1 X10", &requestId));
    GrblComm_Task();
    assert(txAccepted);
    GrblComm_OnError(false, "error:2");
    completeTx(true);
    GrblComm_Task();
    assert(GrblComm_GetRequestResult(requestId, &requestResult));
    assert(requestResult == GCM_RESULT_CONTROLLER_ERROR);
    assert(!GrblComm_IsBusy());

    assert(GrblComm_SubmitLine("$J=G21 G91 X1 F100", &requestId));
    GrblComm_CancelQueuedJog();
    assert(GrblComm_GetRequestResult(requestId, &requestResult));
    assert(requestResult == GCM_RESULT_CANCELLED);
    assert(realtimeBytes[realtimeCount - 1U] == 0x85U);
    assert(afterFrameCount == 1U);

    /* An Alarm arriving while a line is still in TX does not cut the frame
     * mid-line; it waits for physical completion before changing session state. */
    assert(GrblComm_SubmitLine("G1 X2", &requestId));
    GrblComm_Task();
    assert(txAccepted);
    GrblComm_OnMachineState("Alarm");
    assert(txAccepted);
    completeTx(true);
    GrblComm_Task();
    assert(GrblComm_GetRequestResult(requestId, &requestResult));
    assert(requestResult == GCM_RESULT_ALARM);
    GrblComm_OnMachineState("Idle");
    assert(!GrblComm_IsBusy());

    /* Alarm state purges queued motion but still permits the explicit unlock. */
    assert(GrblComm_SubmitLine("G1 X5", &requestId));
    assert(GrblComm_QueueFormatted("$X\n"));
    GrblComm_OnMachineState("Alarm");
    assert(GrblComm_GetRequestResult(requestId, &requestResult));
    assert(requestResult == GCM_RESULT_ALARM);
    infoHost.connected = true;
    GrblComm_Task();
    assert(txAccepted && strcmp(txPayload, "$X\n") == 0);
    completeTx(true);
    GrblComm_Task();
    GrblComm_OnAck();
    GrblComm_OnMachineState("Idle");
    assert(!GrblComm_IsBusy());

    /* An Alarm state safely breaks an ambiguous timed-out transaction and
     * permits only the explicit $X recovery command. A fresh Idle status
     * confirms unlock if its ACK was quarantined as potentially late. */
    assert(GrblComm_SubmitLine("G1 Y3", &requestId));
    GrblComm_Task();
    completeTx(true);
    GrblComm_Task();
    mockTime += 51U;
    GrblComm_TimeoutTask();
    assert(GrblComm_IsBusy());
    assert(GrblComm_SubmitLine("$X", &requestId));
    GrblComm_OnMachineState("Alarm");
    assert(GrblComm_GetRequestResult(requestId, &requestResult));
    assert(requestResult == GCM_RESULT_PENDING);
    GrblComm_Task();
    assert(txAccepted && strcmp(txPayload, "$X\n") == 0);
    completeTx(true);
    GrblComm_Task();
    GrblComm_OnMachineState("Idle");
    assert(GrblComm_GetRequestResult(requestId, &requestResult));
    assert(requestResult == GCM_RESULT_OK);
    assert(!GrblComm_IsBusy());

    /* A reset invalidates every outstanding request in the old session. */
    assert(GrblComm_SubmitLine("G1 Z1", &requestId));
    GrblComm_ResetSession();
    assert(GrblComm_GetRequestResult(requestId, &requestResult));
    assert(requestResult == GCM_RESULT_SESSION_LOST);

    /* The safety M5 cleanup is the sole command preserved across a reset. */
    assert(GrblComm_SubmitLine("M5", &requestId));
    GrblComm_ResetSession();
    assert(queuedCount() == 1U);
    assert(GrblComm_GetRequestResult(requestId, &requestResult));
    assert(requestResult == GCM_RESULT_PENDING);
    infoHost.connected = true;
    GrblComm_Task();
    assert(txAccepted && strcmp(txPayload, "M5\n") == 0);
    completeTx(true);
    GrblComm_Task();
    GrblComm_OnAck();
    assert(GrblComm_GetRequestResult(requestId, &requestResult));
    assert(requestResult == GCM_RESULT_OK);

    /* M5 gets a bounded 60 s ACK window: the 500 ms default must not
     * prematurely fail the final laser-off command. */
    assert(GrblComm_SubmitLine("M5", &requestId));
    infoHost.connected = true;
    GrblComm_Task();
    assert(txAccepted && strcmp(txPayload, "M5\n") == 0);
    completeTx(true);
    GrblComm_Task();
    /* Reproduce the reported late response at roughly 720 ms. */
    mockTime += 72U;
    GrblComm_TimeoutTask();
    assert(GrblComm_GetRequestResult(requestId, &requestResult));
    assert(requestResult == GCM_RESULT_PENDING);
    assert(GrblComm_IsBusy());
    GrblComm_OnAck();
    assert(GrblComm_GetRequestResult(requestId, &requestResult));
    assert(requestResult == GCM_RESULT_OK);

    /* Reproduce the FIX 6 hardware trace: the final M5 ACK can take 9.12 s
     * while GRBL drains the planner. It must remain pending until the ACK. */
    assert(GrblComm_SubmitLine("M5", &requestId));
    GrblComm_Task();
    assert(txAccepted && strcmp(txPayload, "M5\n") == 0);
    completeTx(true);
    GrblComm_Task();
    mockTime += 912U;
    GrblComm_TimeoutTask();
    assert(GrblComm_GetRequestResult(requestId, &requestResult));
    assert(requestResult == GCM_RESULT_PENDING);
    GrblComm_OnAck();
    assert(GrblComm_GetRequestResult(requestId, &requestResult));
    assert(requestResult == GCM_RESULT_OK);

    /* A G-code command may be acknowledged late while FluidNC is actively
     * running. Reproduce the ENGRAVE trace: Run + fresh status, then an ACK
     * after 3.58 s. It must remain pending, must not enter timeout recovery,
     * and must complete normally without retransmitting the command. */
    mockMachineState = "Run";
    mockStatusFresh = true;
    assert(GrblComm_SubmitLine("G0 Y0.300", &requestId));
    GrblComm_Task();
    assert(txAccepted && strcmp(txPayload, "G0 Y0.300\n") == 0);
    completeTx(true);
    GrblComm_Task();
    assert(GrblComm_QueueFormatted("G90"));
    mockTime += 358U;
    GrblComm_TimeoutTask();
    GrblComm_Task();
    assert(!txAccepted); /* no following command is sent before this ACK */
    assert(GrblComm_GetRequestResult(requestId, &requestResult));
    assert(requestResult == GCM_RESULT_PENDING);
    assert(GrblComm_IsBusy());
    {
        GRBL_COMM_DIAGNOSTICS diagnostics;
        GrblComm_GetDiagnostics(&diagnostics);
        assert(diagnostics.ack_waiting);
        assert(!diagnostics.recovery_required);
    }
    GrblComm_OnAck();
    assert(GrblComm_GetRequestResult(requestId, &requestResult));
    assert(requestResult == GCM_RESULT_OK);
    GrblComm_Task();
    assert(txAccepted && strcmp(txPayload, "G90\n") == 0);
    completeTx(true);
    GrblComm_Task();
    GrblComm_OnAck();
    assert(!GrblComm_IsBusy());
    /* The extended Run-state wait is still bounded at 30 s; it does not
     * turn a missing terminal response into an infinite wait. */
    assert(GrblComm_SubmitLine("G1 X10 F200", &requestId));
    GrblComm_Task();
    assert(txAccepted && strcmp(txPayload, "G1 X10 F200\n") == 0);
    completeTx(true);
    GrblComm_Task();
    mockTime += 3000U;
    GrblComm_TimeoutTask();
    assert(GrblComm_GetRequestResult(requestId, &requestResult));
    assert(requestResult == GCM_RESULT_ACK_TIMEOUT);
    {
        GRBL_COMM_DIAGNOSTICS diagnostics;
        GrblComm_GetDiagnostics(&diagnostics);
        assert(diagnostics.recovery_required);
    }
    GrblComm_ResetSession();
    infoHost.connected = true;
    mockMachineState = "Unknown";
    mockStatusFresh = false;

    /* The Material Test sends numbered lines: N5084 M5 must receive the full
     * 120-second laser-off timeout, not the ordinary 500 ms timeout. */
    infoHost.connected = true;
    mockMachineState = "Unknown";
    mockStatusFresh = false;
    assert(GrblComm_SubmitLine("N5084 M5", &requestId));
    GrblComm_Task();
    assert(txAccepted && strcmp(txPayload, "N5084 M5\n") == 0);
    completeTx(true);
    GrblComm_Task();
    mockTime += 11999U;
    GrblComm_TimeoutTask();
    assert(GrblComm_GetRequestResult(requestId, &requestResult));
    assert(requestResult == GCM_RESULT_PENDING);
    mockTime += 1U;
    GrblComm_TimeoutTask();
    assert(GrblComm_GetRequestResult(requestId, &requestResult));
    assert(requestResult == GCM_RESULT_ACK_TIMEOUT);
    GrblComm_ResetSession();

    printf("GrblComm tests passed; logs=%lu\n", (unsigned long)serialLogs);
    return 0;
}
