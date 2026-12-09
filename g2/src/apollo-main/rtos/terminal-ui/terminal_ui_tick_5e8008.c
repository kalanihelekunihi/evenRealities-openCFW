/* Stock Terminal timer processing callback at 0x5e8008. */
#include <stdint.h>
#include "g2_fw_version.h"

#if G2_FW_AT_LEAST(2, 3, 0, 24)
/* 2.3.0.24 0x606a12 (terminal_timer_process_auto_reflash): master only and not while idle or
 * connecting; adds the content-sync watchdog (5 s, force complete), the connecting
 * minimum-display timer and the operation-wait timer. The voice and ASR timers moved to +8/+0x10
 * and the ASR timeout now shows ASR_FAIL (10). */
extern uint8_t audio_terminal_ui_timer_state_20073c38[0x30];
extern uint8_t audio_td_state[];
extern uint8_t audio_terminal_ui_mode;          /* UI state +0x26d */
extern uint8_t audio_terminal_ui_close_pending; /* UI state +0x4 */
extern uint32_t audio_terminal_ui_close_code;   /* UI state +0x8 */
extern uint8_t audio_uart_device_role_get(void);
extern uint32_t osKernelGetTickCount(void);
extern uint32_t audio_terminal_timer_expired_5e7ea4(const uint8_t *, uint32_t);
extern void audio_terminal_timer_connecting_stop_6067fa(void);
extern void audio_terminal_timer_switch_clear_6069c2(void);
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t, const char *, const char *, const char *, uint32_t, const char *, ...);
extern uint32_t compressed_log_output(uint32_t, const char *, const char *, ...);
extern void audio_uart_buffer_zero(void *, uint32_t, uint32_t);
extern uint32_t audio_terminal_encode_voice_input_5cec72(const uint8_t *);
extern uint32_t audio_terminal_request_display(uint8_t, uint32_t);
extern uint32_t audio_td_record_elapsed_get_59769c(uint32_t, uint32_t *);

static const char module[] = "terminal.timer";
static const char path[] = G2_STOCK_ROOT "\\app\\gui\\terminal\\terminal_timer.c";
static const char function[] = "terminal_timer_process_auto_reflash";
static const char sync_message[] = "terminal content sync timeout, force complete: session=%lu";
static const char sync_short[] = "[terminal.timer]terminal content sync timeout, force complete: session=%lu";
static const char connecting_message[] = "terminal connecting minimum display complete: close=%u code=%lu";
static const char connecting_short[] =
    "[terminal.timer]terminal connecting minimum display complete: close=%u code=%lu";
static const char wait_message[] = "terminal operation timeout: wait=%d target=%lu";
static const char wait_short[] = "[terminal.timer]terminal operation timeout: wait=%d target=%lu";
static const char voice_message[] = "voice recording 60s timeout";
static const char voice_short[] = "[terminal.timer]voice recording 60s timeout";
static const char asr_message[] = "asr result wait 20s timeout, back to idle";
static const char asr_short[] = "[terminal.timer]asr result wait 20s timeout, back to idle";

#define LOG_EXT() ((audio_log_flags() & 2u) != 0u)
#define LOG_CMP() ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
#define TD_U32(off) (*(uint32_t *)(void *)(audio_td_state + (off)))
#define T32(off) (*(uint32_t *)(void *)(timers + (off)))

void audio_terminal_ui_tick_5e8008(void) {
    uint8_t *const timers = audio_terminal_ui_timer_state_20073c38;
    if (audio_uart_device_role_get() != 1u)
        return;
    if (audio_terminal_ui_mode == 0u || audio_terminal_ui_mode == 3u)
        return;
    uint32_t tick = osKernelGetTickCount();
    if (audio_td_state[0xa258u] != 0u && TD_U32(0xa260u) != 0u && tick - TD_U32(0xa260u) >= 5000u) {
        if (LOG_EXT())
            audio_log_extended(1u, module, path, function, 160u, sync_message, TD_U32(0xa25cu));
        if (LOG_CMP())
            (void)compressed_log_output(0x04400000u, sync_short, sync_short, TD_U32(0xa25cu));
        (void)audio_terminal_request_display(16u, TD_U32(0xa25cu));
        return;
    }
    if (audio_terminal_ui_mode == 1u && audio_terminal_timer_expired_5e7ea4(timers, tick) != 0u) {
        uint32_t code = 0u;
        if (audio_terminal_ui_close_pending != 0u)
            code = audio_terminal_ui_close_code | 0x80000000u;
        if (audio_terminal_ui_close_pending != 0u || audio_td_state[0xa255u] != 0u) {
            if (LOG_EXT())
                audio_log_extended(3u, module, path, function, 176u, connecting_message,
                                   audio_terminal_ui_close_pending != 0u, audio_terminal_ui_close_code);
            if (LOG_CMP())
                (void)compressed_log_output(0x0c800000u, connecting_short, connecting_short,
                                            audio_terminal_ui_close_pending != 0u, audio_terminal_ui_close_code);
            audio_terminal_timer_connecting_stop_6067fa();
            (void)audio_terminal_request_display(3u, code);
            return;
        }
    }
    if (audio_terminal_timer_expired_5e7ea4(timers + 0x18u, tick) != 0u) {
        uint8_t kind = timers[0x20u];
        if (LOG_EXT())
            audio_log_extended(2u, module, path, function, 187u, wait_message, kind, T32(0x24u));
        if (LOG_CMP())
            (void)compressed_log_output(0x08800000u, wait_short, wait_short, kind, T32(0x24u));
        audio_terminal_timer_switch_clear_6069c2();
        if (kind == 3u)
            (void)audio_terminal_request_display(29u, 0u);
        else
            (void)audio_terminal_request_display(27u, 2u);
    }
    if (audio_terminal_timer_expired_5e7ea4(timers + 8u, tick) != 0u) {
        timers[8] = 0u;
        if (LOG_EXT())
            audio_log_extended(3u, module, path, function, 199u, voice_message);
        if (LOG_CMP())
            (void)compressed_log_output(0x0c000000u, voice_short, voice_short);
        uint8_t command;
        audio_uart_buffer_zero(&command, 1u, 0u);
        command = 3u;
        (void)audio_terminal_encode_voice_input_5cec72(&command);
        (void)audio_terminal_request_display(7u, 1u);
    }
    if (audio_terminal_timer_expired_5e7ea4(timers + 0x10u, tick) != 0u) {
        timers[0x10] = 0u;
        if (LOG_EXT())
            audio_log_extended(2u, module, path, function, 210u, asr_message);
        if (LOG_CMP())
            (void)compressed_log_output(0x08000000u, asr_short, asr_short);
        (void)audio_terminal_request_display(10u, audio_td_state[0xa256u] != 0u ? 0x80000000u : 0u);
    }
    if (audio_terminal_ui_mode == 7u) {
        uint32_t session = TD_U32(0x9534u);
        uint32_t elapsed;
        if (audio_td_record_elapsed_get_59769c(session, &elapsed) == 0u) {
            T32(0x28u) = 0u;
            T32(0x2cu) = 0u;
        } else if (T32(0x28u) != session || T32(0x2cu) != elapsed) {
            T32(0x28u) = session;
            T32(0x2cu) = elapsed;
            (void)audio_terminal_request_display(17u, elapsed);
        }
    } else {
        T32(0x28u) = 0u;
        T32(0x2cu) = 0u;
    }
}

#else
extern uint8_t audio_terminal_ui_timer_state_20073c38[0x18];
extern uint8_t audio_terminal_ui_mode; /* stock base+0x275 */
extern uint8_t audio_uart_device_role_get(void);
extern uint32_t g2_flashdb_candidate_tick(void);
extern uint32_t audio_terminal_timer_expired_5e7ea4(const uint8_t *, uint32_t);
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t, const char *, const char *, const char *,
                               uint32_t, const char *, ...);
extern uint32_t compressed_log_output(uint32_t, const char *, const char *, ...);
extern void audio_uart_buffer_zero(void *, uint32_t, uint32_t);
extern uint32_t audio_terminal_encode_voice_input_5cec72(const uint8_t *);
extern uint32_t audio_terminal_request_display(uint8_t, uint32_t);
extern uint32_t audio_td_counter_b_get(void);
extern uint32_t audio_td_record_elapsed_get_59769c(uint32_t, uint32_t *);

static const char module[] = "terminal.timer";
static const char path[] =
    G2_STOCK_ROOT "\\app\\gui\\terminal\\terminal_timer.c";
static const char function[] = "terminal_timer_process_auto_reflash";
static const char voice_message[] = "voice recording 60s timeout";
static const char voice_short[] = "[terminal.timer]voice recording 60s timeout";
static const char asr_message[] = "asr result wait 20s timeout, back to idle";
static const char asr_short[] =
    "[terminal.timer]asr result wait 20s timeout, back to idle";

static uint32_t load32(const uint8_t *p) {
    return *(const uint32_t *)(const void *)p;
}

static void store32(uint8_t *p, uint32_t value) {
    *(uint32_t *)(void *)p = value;
}

void audio_terminal_ui_tick_5e8008(void) {
    if (audio_uart_device_role_get() != 1u)
        return;
    uint8_t *const timers = audio_terminal_ui_timer_state_20073c38;
    uint32_t tick = g2_flashdb_candidate_tick();
    if (audio_terminal_timer_expired_5e7ea4(timers, tick) != 0u) {
        timers[0] = 0u;
        if (audio_log_flags() & 2u)
            audio_log_extended(3u, module, path, function, 0x62u, voice_message);
        if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
            (void)compressed_log_output(0x0c000000u, voice_short, voice_short);
        uint8_t command;
        audio_uart_buffer_zero(&command, 1u, 0u);
        command = 3u;
        (void)audio_terminal_encode_voice_input_5cec72(&command);
        (void)audio_terminal_request_display(9u, 1u);
    }
    if (audio_terminal_timer_expired_5e7ea4(timers + 8u, tick) != 0u) {
        timers[8] = 0u;
        if (audio_log_flags() & 2u)
            audio_log_extended(2u, module, path, function, 0x6du, asr_message);
        if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
            (void)compressed_log_output(0x08000000u, asr_short, asr_short);
        (void)audio_terminal_request_display(0x0cu, 0u);
    }
    if (audio_terminal_ui_mode == 7u) {
        uint32_t session = audio_td_counter_b_get();
        uint32_t elapsed = 0u;
        if (audio_td_record_elapsed_get_59769c(session, &elapsed) == 0u) {
            store32(timers + 0x10u, 0u);
            store32(timers + 0x14u, 0u);
        } else if (load32(timers + 0x10u) != session ||
                   load32(timers + 0x14u) != elapsed) {
            store32(timers + 0x10u, session);
            store32(timers + 0x14u, elapsed);
            (void)audio_terminal_request_display(0x14u, elapsed);
        }
    } else {
        store32(timers + 0x10u, 0u);
        store32(timers + 0x14u, 0u);
    }
}
#endif /* 2.3.0.24 */
