/* Native Conversate UI callback's directly accessed RAM cells. The registry
   context reservation covers the observed first eight bytes only. */
#include <stdint.h>
#include "g2_fw_version.h"

#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* 2.2.9.22 and later: full 0x20-byte page context as in the stock init image
 * (page 0x0b, +0x17 = 0x01, +0x18 page event handler, +0x1c name = 0).
 * Stock RAM:
 * 2.2.9.22 RAM 0x20000508
 * 2.2.10.10 RAM 0x20000508
 * 2.3.0.24 RAM 0x20000508
 * +0x18 is conversate_page_event_handler, which the page manager calls through the context
 * (page_manager_container_event_cb, three +0x18 call sites). Stock handler:
 * 2.2.9.22 0x5c5a1c
 * 2.2.10.10 0x5c8658
 * 2.3.0.24 0x5cb168
 * Other code views the object as bytes (uint8_t[]). */
extern uint32_t conversate_page_event_handler_5b05d0(uint32_t unused0, uint32_t unused1, uint32_t event,
                                                     const uint32_t *param);
struct conversate_page_context {
    uint8_t bytes[0x18];                                                   /* +0x00 */
    uint32_t (*handler)(uint32_t, uint32_t, uint32_t, const uint32_t *);   /* +0x18 */
    const char *name;                                                      /* +0x1c */
#if G2_FW_AT_LEAST(2, 3, 2, 14)
    void (*anim_hook)(void *, uint8_t, void *);                            /* +0x20 2.3.2.14, 0 */
#define CV_HOOK_INIT , 0
#else
#define CV_HOOK_INIT
#endif
};
__attribute__((used, section(".g2_conversate_registry_context_200004d8")))
struct conversate_page_context audio_uart_registry_context_200004d8 = {
    {0x0bu, [0x17] = 0x01u}, conversate_page_event_handler_5b05d0, 0 CV_HOOK_INIT};
_Static_assert(sizeof(audio_uart_registry_context_200004d8) == G2_FW_SINCE(2, 3, 2, 14, 36u, 32u),
               "conversate page context");
#else
__attribute__((used, section(".g2_conversate_registry_context_200004d8")))
uint8_t audio_uart_registry_context_200004d8[8] = {0x0bu}; /* stock .data init 0x200004d8 = 0b 00 00 00 00 00 00 00 */
#endif

__attribute__((used, section(".g2_conversate_ui_start_tick_20074390")))
uint32_t audio_conversate_ui_start_tick_20074390;

__attribute__((used, section(".g2_conversate_ui_app_id_200743a0")))
uint32_t audio_conversate_ui_app_id_200743a0;
