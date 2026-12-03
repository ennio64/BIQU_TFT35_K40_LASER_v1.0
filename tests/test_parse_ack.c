#include "includes.h"
#include "parseACK.h"
#include "GrblComm.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <math.h>

HOST infoHost;
static char rxData[2048];
static size_t rxLength, rxPosition;
static u32 nowTicks;
static unsigned okCount, errorCount, alarmCount, logCount;
static float mpos[3];

u32 OS_GetTime(void) { return nowTicks; }
size_t USART1_RxRead(char *destination, size_t capacity)
{
    size_t remaining = rxLength - rxPosition;
    size_t count = remaining < capacity ? remaining : capacity;
    memcpy(destination, rxData + rxPosition, count);
    rxPosition += count;
    infoHost.rx_ok = (rxPosition < rxLength);
    return count;
}
void USART1_RxFlush(void) { rxLength = rxPosition = 0U; infoHost.rx_ok = false; }
void serialLogRecord(const char *direction, const char *data, size_t length)
{ (void)direction; (void)data; (void)length; logCount++; }
void GrblComm_OnAck(void) { okCount++; }
void GrblComm_OnError(bool alarm, const char *response) { (void)response; if(alarm) alarmCount++; else errorCount++; }
void GrblComm_OnMachineState(const char *state) { (void)state; }
void coordinateSetMPos(float x, float y, float z) { mpos[0]=x; mpos[1]=y; mpos[2]=z; }

static void feed(const char *data)
{
    size_t length = strlen(data);
    assert(length <= sizeof(rxData) - rxLength);
    memcpy(rxData + rxLength, data, length);
    rxLength += length;
    infoHost.rx_ok = true;
}
static void drain(void)
{
    while(rxPosition < rxLength)
        parseACK();
    rxLength = rxPosition = 0U;
    infoHost.rx_ok = false;
}

int main(void)
{
    float value;
    bool air, exhaust;
    u32 coolantGeneration;

    memset(&infoHost, 0, sizeof(infoHost));
    nowTicks = 100U;

    feed("$110=6000.000\r\n$111=5500.000\n$112=1200.000\n");
    drain();
    assert(parseAckAllAxisFeedRatesValid());
    assert(parseAckGetAxisMaxFeedRate('X', &value) && value == 6000.0f);
    assert(parseAckGetAxisMaxFeedRate('Y', &value) && value == 5500.0f);
    assert(parseAckGetAxisMaxFeedRate('Z', &value) && value == 1200.0f);

    feed("$130=300.000\r\n$131=200.000\n$132=150.000\n");
    drain();
    assert(parseAckAllAxisTravelValid());
    assert(parseAckGetAxisMaxTravel('X', &value) && value == 300.0f);
    assert(parseAckGetAxisMaxTravel('Y', &value) && value == 200.0f);
    assert(parseAckGetAxisMaxTravel('Z', &value) && value == 150.0f);

    /* grblHAL homing settings are captured as an immutable boot-session cache. */
    {
        int setting = -1;
        feed("$22=3\n$44=3\n$45=0\n$46=0\n$47=0\n");
        drain();
        assert(parseAckAllGrblHalHomingSettingsValid());
        assert(parseAckGetGrblHalHomingSetting(22U, &setting) && setting == 3);
        assert(parseAckGetGrblHalHomingSetting(44U, &setting) && setting == 3);
        assert(parseAckGetGrblHalHomingSetting(45U, &setting) && setting == 0);
        assert(parseAckGetGrblHalHomingSetting(46U, &setting) && setting == 0);
        assert(!parseAckGetGrblHalHomingSetting(47U, &setting));
        feed("$22=1\n$44=0\n");
        drain();
        assert(parseAckGetGrblHalHomingSetting(22U, &setting) && setting == 3);
        assert(parseAckGetGrblHalHomingSetting(44U, &setting) && setting == 3);
    }

    feed("ok\nerror:2\nALARM:1\n");
    drain();
    assert(okCount == 1U && errorCount == 1U && alarmCount == 1U);

    feed("<Idle|MPos:1.000,2.000,3.000|WCO:0.000,0.000,0.000>\n");
    drain();
    assert(parseAckMachineIdle(10U));
    assert(parseAckGetFreshMPos(10U, &value, &mpos[1], &mpos[2]));
    assert(fabsf(value - 1.0f) < 0.001f);
    assert(fabsf(mpos[1] - 2.0f) < 0.001f);

    /* FluidNC Ln and Bf are parsed independently from the MPos payload. */
    {
        uint32_t ln = 0U;
        uint16_t planner = 0U, rx = 0U;
        feed("<Run|Ln:42|Bf:15,128>\n");
        drain();
        assert(parseAckGetLineNumber(10U, &ln) && ln == 42U);
        assert(parseAckGetBufferStatus(10U, &planner, &rx));
        assert(planner == 15U && rx == 128U);
    }

    /* Fragmented status lines must be reassembled across RX reads. */
    feed("<Idle|MPos:4.000,5.000");
    parseACK();
    rxLength = rxPosition = 0U;
    feed(",6.000|WCO:0.000,0.000,0.000>\r\n");
    drain();
    assert(parseAckGetFreshMPos(10U, &mpos[0], &mpos[1], &mpos[2]));
    assert(fabsf(mpos[0] - 4.0f) < 0.001f);
    assert(fabsf(mpos[2] - 6.0f) < 0.001f);

    coolantGeneration = parseAckCoolantStateGeneration();
    feed("[GC:G0 G54 G17 G21 G90 M7 M8 T0 F0 S0]\n");
    drain();
    assert(parseAckGetCoolantStateSince(coolantGeneration, &air, &exhaust));
    assert(air && exhaust);

    {
        char oversized[420];
        memset(oversized, 'A', sizeof(oversized) - 1U);
        oversized[sizeof(oversized) - 3U] = 'o';
        oversized[sizeof(oversized) - 2U] = 'k';
        oversized[sizeof(oversized) - 1U] = '\0';
        feed(oversized);
        feed("\n<Idle|MPos:7.000,8.000,9.000>\n");
        drain();
        assert(parseAckRxLineOverflowCount() > 0U);
        assert(okCount == 1U); /* trailing 'ok' from oversized line was ignored */
        assert(parseAckMachineIdle(10U));
        feed("ok\n");
        drain();
        assert(okCount == 2U);
    }

    parseAckResetAxisTravel();
    feed("$130=nan\n");
    drain();
    assert(!parseAckAxisTravelValid('X'));

    parseAckResetSession();
    assert(!parseAckStatusFresh(10U));
    assert(!parseAckAllAxisTravelValid());
    /* Feed rates are acquired at boot and survive a GRBL session reset. */
    assert(parseAckAllAxisFeedRatesValid());
    assert(parseAckGetAxisMaxFeedRate('X', &value) && value == 6000.0f);
    assert(parseAckGetAxisMaxFeedRate('Y', &value) && value == 5500.0f);
    assert(parseAckGetAxisMaxFeedRate('Z', &value) && value == 1200.0f);
    /* Later setting reports must not overwrite the boot-time cache. */
    feed("$110=3000.000\n$111=2500.000\n$112=900.000\n");
    drain();
    assert(parseAckGetAxisMaxFeedRate('X', &value) && value == 6000.0f);
    assert(parseAckGetAxisMaxFeedRate('Y', &value) && value == 5500.0f);
    assert(parseAckGetAxisMaxFeedRate('Z', &value) && value == 1200.0f);


    /* Laser scale and laser-mode settings are parsed from fresh $30/$32 queries. */
    parseAckResetLaserSettings();
    feed("$30=1000.000\n$32=1\n");
    drain();
    assert(parseAckLaserMaxPowerValid());
    assert(parseAckGetLaserMaxPower(&value) && fabsf(value - 1000.0f) < 0.001f);
    {
        bool laserMode = false;
        assert(parseAckLaserModeValid());
        assert(parseAckGetLaserMode(&laserMode) && laserMode);
    }

    /* GRBL $I build information is retained for the TFT session. */
    feed("[VER:1.1h.20261201:]\n[OPT:V,15,128]\nok\n");
    drain();
    {
        char version[40];
        assert(parseAckControllerFirmwareVersionValid());
        assert(parseAckGetControllerFirmwareVersion(version, sizeof(version)));
        assert(strcmp(version, "1.1h.20261201:") == 0);
    }

    /* A combined XY homing cycle only marks both axes after Home -> Idle -> ok. */
    parseAckHomingBeginXY();
    feed("<Home|MPos:0.000,0.000,0.000>\n"
         "<Idle|MPos:0.000,0.000,0.000>\n"
         "ok\n");
    drain();
    assert(parseAckAxisHomed('X'));
    assert(parseAckAxisHomed('Y'));

    parseAckResetSession();
    assert(parseAckLaserMaxPowerValid());
    assert(parseAckLaserModeValid());
    {
        char version[40];
        assert(parseAckGetControllerFirmwareVersion(version, sizeof(version)));
        assert(strcmp(version, "1.1h.20261201:") == 0);
    }
    assert(!parseAckAxisHomed('X'));
    assert(!parseAckAxisHomed('Y'));

    printf("parseACK tests passed; logs=%u\n", logCount);
    return 0;
}
