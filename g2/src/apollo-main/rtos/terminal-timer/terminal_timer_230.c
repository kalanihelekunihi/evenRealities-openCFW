/* Stock 2.3.0.24 terminal_timer.c additions (0x6067c0..0x606a12): the connecting minimum-display
 * timer at +0 of the timer context and the operation-wait timer at +0x18 (kind +0x20, target
 * +0x24, 5 s), both new in 2.3.0.24. The context is audio_terminal_ui_timer_state_20073c38 (0x30
 * bytes here). */
#include <stdint.h>
#include "g2_fw_version.h"

#if G2_FW_AT_LEAST(2, 3, 0, 24)
extern uint8_t audio_terminal_ui_timer_state_20073c38[0x30];
extern uint8_t audio_uart_device_role_get(void);
extern uint32_t osKernelGetTickCount(void);
extern void audio_uart_buffer_zero(void *, uint32_t, uint32_t);
extern uint32_t audio_terminal_timer_expired_5e7ea4(const uint8_t *, uint32_t);
void audio_terminal_timer_switch_clear_6069c2(void);

#define TIMERS audio_terminal_ui_timer_state_20073c38
#define SET32(off, v) (*(uint32_t *)(void *)(TIMERS + (off)) = (v))
#define GET32(off) (*(const uint32_t *)(const void *)(TIMERS + (off)))

/* Stock 0x6067c0: clear the timer context (terminal init; 0x6067d2 is the stop path). */
void audio_terminal_timer_init_6067c0(void) {
    audio_uart_buffer_zero(TIMERS, 0x30u, 0u);
}

/* 2.3.0.24 0x6067e4: show the connecting page for at least 1 s. */
void audio_terminal_timer_connecting_start_6067e4(void) {
    TIMERS[0] = 1u;
    SET32(4u, osKernelGetTickCount() + 1000u);
}

/* Stock 0x6067fa */
void audio_terminal_timer_connecting_stop_6067fa(void) {
    TIMERS[0] = 0u;
    SET32(4u, 0u);
}

/* 2.3.0.24 0x606808: the minimum display time is over (or the timer is not running). */
uint8_t audio_terminal_timer_connecting_done_606808(void) {
    if (TIMERS[0] == 0u)
        return 1u;
    return (uint8_t)audio_terminal_timer_expired_5e7ea4(TIMERS, osKernelGetTickCount());
}

/* 2.3.0.24 0x60698a: wait up to 5 s for the host to complete operation `kind` (target value). */
void audio_terminal_timer_switch_start_60698a(uint8_t kind, uint32_t target) {
    if (audio_uart_device_role_get() != 1u)
        return;
    if (kind == 0u) {
        audio_terminal_timer_switch_clear_6069c2();
        return;
    }
    TIMERS[0x20u] = kind;
    SET32(0x24u, target);
    TIMERS[0x18u] = 1u;
    SET32(0x1cu, osKernelGetTickCount() + 5000u);
}

/* 2.3.0.24 0x6069c2 */
void audio_terminal_timer_switch_clear_6069c2(void) {
    if (audio_uart_device_role_get() != 1u)
        return;
    TIMERS[0x18u] = 0u;
    TIMERS[0x20u] = 0u;
    SET32(0x24u, 0u);
}

/* 2.3.0.24 0x6069e0: is an operation wait of `kind` running? */
uint8_t audio_terminal_timer_switch_pending_6069e0(uint8_t kind) {
    if (audio_uart_device_role_get() != 1u)
        return 0u;
    return TIMERS[0x18u] != 0u && TIMERS[0x20u] == kind ? 1u : 0u;
}

/* Stock 0x606a0c */
uint32_t audio_terminal_timer_switch_value_606a0c(void) {
    return GET32(0x24u);
}
#endif
