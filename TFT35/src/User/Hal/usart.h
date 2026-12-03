#ifndef _USART_H_
#define _USART_H_

#include "stm32f10x.h"
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#define USART1_TX_MAX_FRAME 256U

typedef struct
{
    uint32_t rx_overflow;
    uint32_t rx_errors;
    uint32_t tx_frames_completed;
    uint32_t tx_frames_aborted;
    uint32_t realtime_overflow;
    uint32_t rx_bytes;
    uint32_t tx_bytes;
} USART1_DIAGNOSTICS;

void USART1_Config(u32 baud);
size_t USART1_RxRead(char *destination, size_t capacity);
void USART1_RxFlush(void);

/* Non-blocking TX. A normal frame is copied into the driver and completed
 * asynchronously; realtime bytes have a separate priority FIFO. */
bool USART1_TxSubmit(const uint8_t *data, size_t length, uint16_t token);
bool USART1_SendRealtime(uint8_t value);
bool USART1_SendRealtimeAfterFrame(uint8_t value);
bool USART1_TxTakeComplete(uint16_t *token, bool *success);
void USART1_TxAbort(void);
void USART1_GetDiagnostics(USART1_DIAGNOSTICS *out);


#endif
