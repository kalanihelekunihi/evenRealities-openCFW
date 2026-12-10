/* Bounded C ownership for two stock UI registry context pointers.
 * Rows 18 and 19 at 0x6a45d0/0x6a45e0 point at native RAM
 * 0x20003080/0x200030a0. Their event callbacks write a root pointer at +4.
 * Eight bytes is only the observed minimum, not the complete allocation. */
#include <stdint.h>
#include "g2_fw_version.h"

#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* 2.2.9.22 and later: full 0x20-byte page contexts as in the stock init image
 * (+0x16 = 0x64, +0x17 = 0x01, +0x18 page event handler, +0x1c name = 0).
 * Stock RAM (gray / production):
 * 2.2.9.22 RAM 0x20003794 / 0x200037b8
 * 2.2.10.10 RAM 0x20003794 / 0x200037b8
 * 2.3.0.24 RAM 0x20003ef0 / 0x20003f14
 * +0x18 is the page event handler the page manager calls through the context
 * (page_manager_container_event_cb); stock's are "movs r0,#1; bx lr" (gray / production):
 * 2.2.9.22 0x5e6eea / 0x5e705e
 * 2.2.10.10 0x5e9bda / 0x5e9d4e
 * 2.3.0.24 0x5ed07e / 0x5ed1f2
 * Other code views the objects as uint32_t[] (root at word 1). */
extern uint32_t semantic_gray_screen_predicate_true(void);
extern uint32_t semantic_production_test_predicate_true(void);
struct test_screen_page_context {
    uint32_t words[5];             /* +0x00 page id, root, page words */
    uint8_t bytes[4];              /* +0x14 */
    uint32_t (*handler)(void);     /* +0x18 page event handler */
    const char *name;              /* +0x1c */
#if G2_FW_AT_LEAST(2, 3, 2, 14)
    void (*anim_hook)(void *, uint8_t, void *); /* +0x20 2.3.2.14 custom page animation, 0 */
#define TS_HOOK_INIT , 0
#else
#define TS_HOOK_INIT
#endif
};
struct test_screen_page_context audio_uart_registry_context_20003080 = {
    {0x10fu, 0u, 0u, 0u, 0u}, {0x00u, 0x00u, 0x64u, 0x01u}, semantic_gray_screen_predicate_true, 0 TS_HOOK_INIT};
struct test_screen_page_context audio_uart_registry_context_200030a0 = {
    {0x10bu, 0u, 0u, 0u, 0u}, {0x00u, 0x00u, 0x64u, 0x01u}, semantic_production_test_predicate_true, 0 TS_HOOK_INIT};

_Static_assert(sizeof(audio_uart_registry_context_20003080) == G2_FW_SINCE(2, 3, 2, 14, 36u, 32u), "gray-screen page context");
_Static_assert(sizeof(audio_uart_registry_context_200030a0) == G2_FW_SINCE(2, 3, 2, 14, 36u, 32u), "production-test page context");
#else
/* stock .data init word0 = registry id (0x10f / 0x10b) */
uint32_t audio_uart_registry_context_20003080[2] = {0x10fu, 0u};
uint32_t audio_uart_registry_context_200030a0[2] = {0x10bu, 0u};

_Static_assert(sizeof(audio_uart_registry_context_20003080) == 8u,
               "gray-screen observed context minimum");
_Static_assert(sizeof(audio_uart_registry_context_200030a0) == 8u,
               "production-test observed context minimum");
#endif
