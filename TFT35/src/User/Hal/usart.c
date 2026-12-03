#include "usart.h"
#include "includes.h"
#include "serialLog.h"
#include <string.h>
#include <stdio.h>

#define USART1_RX_RING_SIZE 1024U
#define USART1_RX_RING_MASK (USART1_RX_RING_SIZE - 1U)
#define USART1_RT_RING_SIZE 8U
#define USART1_RT_RING_MASK (USART1_RT_RING_SIZE - 1U)

#if ((USART1_RX_RING_SIZE & USART1_RX_RING_MASK) != 0)
#error "USART1_RX_RING_SIZE must be a power of two"
#endif
#if ((USART1_RT_RING_SIZE & USART1_RT_RING_MASK) != 0)
#error "USART1_RT_RING_SIZE must be a power of two"
#endif

static volatile uint8_t rxRing[USART1_RX_RING_SIZE];
static volatile uint16_t rxHead, rxTail;
static volatile uint32_t rxOverflowCount, rxErrorCount, rxByteCount;

static uint8_t txFrame[USART1_TX_MAX_FRAME];
static volatile uint16_t txLength, txPosition, txToken;
static volatile bool txActive;
static volatile bool txCompletionPending;
static volatile bool txCompletionSuccess;
static volatile uint16_t txCompletionToken;

static volatile uint8_t rtRing[USART1_RT_RING_SIZE];
static volatile uint8_t rtHead, rtTail;
static volatile bool rtStatusPending;
static volatile bool deferredRealtimePending;
static volatile uint8_t deferredRealtimeByte;
static volatile uint32_t rtOverflowCount;
static volatile uint32_t txFrameCount, txAbortCount, txByteCount;

static uint32_t irqSave(void)
{
    uint32_t state = __get_PRIMASK();
    __disable_irq();
    return state;
}

static void irqRestore(uint32_t state)
{
    __set_PRIMASK(state);
}

void USART1_Config(u32 baud)
{
    float baudDiv;
    u32 baudBrr;
    NVIC_InitTypeDef nvic;

    if(baud == 0U)
        return;

    RCC->AHBENR |= (1U << 0);
    RCC->APB2ENR |= (1U << 2) | (1U << 14);

    GPIOA->CRH &= 0xFFFFF00FU;
    GPIOA->CRH |= 0x000008B0U;

    nvic.NVIC_IRQChannel = USART1_IRQn;
    nvic.NVIC_IRQChannelPreemptionPriority = 1;
    nvic.NVIC_IRQChannelSubPriority = 0;
    nvic.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&nvic);

    baudDiv = 72000000.0f / 16.0f / (float)baud;
    baudBrr = (u32)baudDiv << 4;
    baudBrr += (u8)((baudDiv - (u32)baudDiv) * 16.0f + 0.5f);
    USART1->BRR = baudBrr;

    rxHead = rxTail = 0U;
    rxOverflowCount = rxErrorCount = rxByteCount = 0U;
    txLength = txPosition = txToken = 0U;
    txActive = txCompletionPending = false;
    txCompletionSuccess = false;
    txCompletionToken = 0U;
    rtHead = rtTail = 0U;
    rtStatusPending = false;
    deferredRealtimePending = false;
    deferredRealtimeByte = 0U;
    rtOverflowCount = txFrameCount = txAbortCount = txByteCount = 0U;
    infoHost.rx_ok = false;

    USART1->CR3 &= ~(1U << 6); /* RX DMA disabled */
    USART1->CR1 &= ~((1U << 4) | (1U << 6) | (1U << 7));
    USART1->CR1 |= (1U << 13) | (1U << 3) | (1U << 2) | (1U << 5);
}

size_t USART1_RxRead(char *destination, size_t capacity)
{
    size_t count = 0U;
    uint32_t irqState;

    if(destination == NULL || capacity == 0U)
        return 0U;

    irqState = irqSave();
    while(count < capacity && rxTail != rxHead)
    {
        destination[count++] = (char)rxRing[rxTail];
        rxTail = (uint16_t)((rxTail + 1U) & USART1_RX_RING_MASK);
    }
    infoHost.rx_ok = (rxTail != rxHead);
    irqRestore(irqState);
    return count;
}

void USART1_RxFlush(void)
{
    uint32_t irqState = irqSave();
    rxTail = rxHead;
    infoHost.rx_ok = false;
    irqRestore(irqState);
}

bool USART1_TxSubmit(const uint8_t *data, size_t length, uint16_t token)
{
    uint32_t irqState;
    size_t i;

    if(data == NULL || length == 0U || length > USART1_TX_MAX_FRAME)
        return false;

    irqState = irqSave();
    if(txActive || txCompletionPending || deferredRealtimePending)
    {
        irqRestore(irqState);
        return false;
    }

    for(i = 0U; i < length; i++)
        txFrame[i] = data[i];

    txLength = (uint16_t)length;
    txPosition = 0U;
    txToken = token;
    txActive = true;
    USART1->CR1 |= (1U << 7); /* TXE interrupt */
    irqRestore(irqState);

    serialLogRecord("TX", (const char *)data, length);
    return true;
}

bool USART1_SendRealtime(uint8_t value)
{
    uint32_t irqState = irqSave();
    uint8_t next = (uint8_t)((rtHead + 1U) & USART1_RT_RING_MASK);

    /* Coalesce status requests so a delayed main loop cannot fill the
     * realtime queue with redundant '?' bytes. */
    if(value == (uint8_t)'?' && rtStatusPending)
    {
        irqRestore(irqState);
        return true;
    }

    if(next == rtTail)
    {
        rtOverflowCount++;
        irqRestore(irqState);
        return false;
    }

    if(value == (uint8_t)'?')
        rtStatusPending = true;

    /* Safety controls jump ahead of queued polling bytes. */
    if(value == 0x85U || value == 0x18U || value == (uint8_t)'!' || value == (uint8_t)'~')
    {
        rtTail = (uint8_t)((rtTail - 1U) & USART1_RT_RING_MASK);
        rtRing[rtTail] = value;
    }
    else
    {
        rtRing[rtHead] = value;
        rtHead = next;
    }
    USART1->CR1 |= (1U << 7);
    irqRestore(irqState);

    {
        char event[24];
        int n = snprintf(event, sizeof(event), "REALTIME 0x%02X", value);
        if(n > 0)
            serialLogRecord("TXRT", event, (size_t)n);
    }
    return true;
}

bool USART1_SendRealtimeAfterFrame(uint8_t value)
{
    uint32_t irqState = irqSave();

    if(deferredRealtimePending)
    {
        /* Jog Cancel is idempotent; coalesce repeated releases. */
        if(value == 0x85U && deferredRealtimeByte == 0x85U)
        {
            irqRestore(irqState);
            return true;
        }
        rtOverflowCount++;
        irqRestore(irqState);
        return false;
    }

    deferredRealtimeByte = value;
    deferredRealtimePending = true;
    if(!txActive)
        USART1->CR1 |= (1U << 7);
    irqRestore(irqState);

    {
        char event[24];
        int n = snprintf(event, sizeof(event), "REALTIME AFTER 0x%02X", value);
        if(n > 0)
            serialLogRecord("TXRT", event, (size_t)n);
    }
    return true;
}

bool USART1_TxTakeComplete(uint16_t *token, bool *success)
{
    uint32_t irqState = irqSave();
    if(!txCompletionPending)
    {
        irqRestore(irqState);
        return false;
    }

    if(token != NULL)
        *token = txCompletionToken;
    if(success != NULL)
        *success = txCompletionSuccess;
    txCompletionPending = false;
    irqRestore(irqState);
    return true;
}

void USART1_TxAbort(void)
{
    uint32_t irqState = irqSave();

    USART1->CR1 &= ~((1U << 6) | (1U << 7));
    if(txActive)
    {
        txCompletionToken = txToken;
        txCompletionSuccess = false;
        txCompletionPending = true;
        txActive = false;
        txLength = txPosition = 0U;
        txAbortCount++;
    }
    rtHead = rtTail = 0U;
    rtStatusPending = false;
    deferredRealtimePending = false;
    irqRestore(irqState);
}

void USART1_GetDiagnostics(USART1_DIAGNOSTICS *out)
{
    uint32_t irqState;
    if(out == NULL)
        return;
    irqState = irqSave();
    out->rx_overflow = rxOverflowCount;
    out->rx_errors = rxErrorCount;
    out->tx_frames_completed = txFrameCount;
    out->tx_frames_aborted = txAbortCount;
    out->realtime_overflow = rtOverflowCount;
    out->rx_bytes = rxByteCount;
    out->tx_bytes = txByteCount;
    irqRestore(irqState);
}

void USART1_IRQHandler(void)
{
    const uint32_t status = USART1->SR;
    bool wroteData = false;

    if((status & ((1U << 5) | (1U << 3) | (1U << 2) | (1U << 1))) != 0U)
    {
        const uint8_t received = (uint8_t)USART1->DR;
        if((status & (1U << 5)) != 0U)
        {
            uint16_t next = (uint16_t)((rxHead + 1U) & USART1_RX_RING_MASK);
            if(next != rxTail)
            {
                rxRing[rxHead] = received;
                rxHead = next;
                rxByteCount++;
                infoHost.rx_ok = true;
            }
            else
                rxOverflowCount++;
        }
        if((status & ((1U << 3) | (1U << 2) | (1U << 1))) != 0U)
            rxErrorCount++;
    }

    if((status & (1U << 7)) != 0U && (USART1->CR1 & (1U << 7)) != 0U)
    {
        if(txActive)
        {
            if(rtTail != rtHead)
            {
                uint8_t realtimeByte = rtRing[rtTail];
                USART1->DR = realtimeByte;
                rtTail = (uint8_t)((rtTail + 1U) & USART1_RT_RING_MASK);
                if(realtimeByte == (uint8_t)'?')
                    rtStatusPending = false;
                txByteCount++;
                wroteData = true;
            }
            else if(txPosition < txLength)
            {
                USART1->DR = txFrame[txPosition++];
                txByteCount++;
                wroteData = true;
            }
            else
            {
                USART1->CR1 &= ~(1U << 7);
                USART1->CR1 |= (1U << 6); /* wait for final frame TC */
            }
        }
        else if(deferredRealtimePending)
        {
            USART1->DR = deferredRealtimeByte;
            deferredRealtimePending = false;
            txByteCount++;
            wroteData = true;
        }
        else if(rtTail != rtHead)
        {
            uint8_t realtimeByte = rtRing[rtTail];
            USART1->DR = realtimeByte;
            rtTail = (uint8_t)((rtTail + 1U) & USART1_RT_RING_MASK);
            if(realtimeByte == (uint8_t)'?')
                rtStatusPending = false;
            txByteCount++;
            wroteData = true;
        }
        else
            USART1->CR1 &= ~(1U << 7);
    }

    if(!wroteData && (status & (1U << 6)) != 0U
       && (USART1->CR1 & (1U << 6)) != 0U)
    {
        USART1->CR1 &= ~(1U << 6);
        if(txActive && txPosition >= txLength)
        {
            txCompletionToken = txToken;
            txCompletionSuccess = true;
            txCompletionPending = true;
            txActive = false;
            txLength = txPosition = 0U;
            txFrameCount++;
        }
        if(deferredRealtimePending || rtTail != rtHead)
            USART1->CR1 |= (1U << 7);
    }
}

int fputc(int ch, FILE *f)
{
    (void)f;
    /* stdio must not inject debug text into the GRBL command channel. */
    return ch;
}
