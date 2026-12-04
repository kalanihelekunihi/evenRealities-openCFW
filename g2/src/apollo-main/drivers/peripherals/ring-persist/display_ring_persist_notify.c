/* Native 0x47dd92; literals resolve RAM words 0x20074acc/0x20074ad0. */
#include <stdint.h>
#include "g2_fw_version.h"
extern volatile uint32_t audio_uart_ring_persist_event_object; /* 0x20074acc */
extern volatile uint32_t audio_uart_ring_persist_event_pending; /* 0x20074ad0 */
extern void audio_uart_ring_persist_event_set_47dd62(void);
#if G2_FW_AT_LEAST(2, 2, 7, 14)
/* 2.2.7.14 0x47eb26: a request before the timer exists is remembered
 * (flag RAM 0x200758f1) and replayed by tracepoint_defer_init 0x47efe4. */
volatile uint8_t g2_tracepoint_preinit_flush_200758f1;
#endif
void audio_uart_ring_persist_notify_47dd92(void) {
    if(audio_uart_ring_persist_event_object!=0u) {
        audio_uart_ring_persist_event_pending=0u;
        audio_uart_ring_persist_event_set_47dd62();
    }
#if G2_FW_AT_LEAST(2, 2, 7, 14)
    else {
        g2_tracepoint_preinit_flush_200758f1=1u;
    }
#endif
}
