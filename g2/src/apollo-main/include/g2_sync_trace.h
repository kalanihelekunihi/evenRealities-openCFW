/* Sync-module failure tracepoint added in 2.2.7.14.
 *
 * Stock 2.2.7.14 follows the "malloc failed after retries!" log in every sync
 * interface sender (SendDataToBoth/BothExt/Peer/PeerExt, SendInputEventToPeers,
 * Send{Idle,StartUp}CommandtoScheduleManager, CommonEventDataPacket and the
 * async requests) with tracepoint 0x705 and two words {1, source line}; the
 * pairs are copied from ROM 0x796f84..0x79702c. The UART error statistics use
 * the same event id with kinds 2..5 (rtos-glue-gaps/uart_sync_irq.c). */
#ifndef G2_SYNC_TRACE_H
#define G2_SYNC_TRACE_H

#include <stdint.h>
#include "g2_fw_version.h"

#define G2_SYNC_TRACE_EVENT 0x705u
#define G2_SYNC_TRACE_ALLOC_FAILED 1u

#if G2_FW_AT_LEAST(2, 2, 7, 14)
extern void audio_uart_ring_wear_persist_48eb32(uint32_t key, uint32_t length, const void *payload); /* 2.2.7.14 0x475012 */
#define G2_SYNC_TRACE_ALLOC(line) do { \
    const uint32_t g2_sync_trace_[2] = { G2_SYNC_TRACE_ALLOC_FAILED, (uint32_t)(line) }; \
    audio_uart_ring_wear_persist_48eb32(G2_SYNC_TRACE_EVENT, 2u, g2_sync_trace_); \
} while (0)
#else
#define G2_SYNC_TRACE_ALLOC(line) do { } while (0)
#endif

#endif
