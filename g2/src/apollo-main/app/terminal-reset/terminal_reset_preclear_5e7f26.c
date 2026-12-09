/* Stock Terminal voice-timeout stop at 0x5e7f26. */
#include <stdint.h>

extern uint8_t audio_terminal_ui_timer_state_20073c38[G2_FW_SINCE(2, 3, 0, 24, 0x30u, 0x18u)]; /* stock RAM */
extern uint32_t audio_log_flags(void); /* stock 0x43d0ce */
extern void audio_log_extended(uint8_t, const char *, const char *, const char *,
                               uint32_t, const char *, ...); /* stock 0x43d574 */
extern uint32_t compressed_log_output(uint32_t, const char *, const char *, ...);

static const char module[] = "terminal.timer";
static const char path[] = G2_STOCK_ROOT "\\app\\gui\\terminal\\terminal_timer.c";
static const char function[] = "terminal_timer_voice_timeout_stop";
static const char message[] = "voice timeout stop";
static const char compact[] = "[terminal.timer]voice timeout stop";

void audio_terminal_reset_preclear_5e7f26(void) {
    /* 2.3.0.24 0x606884: voice timer at +8. */
    uint8_t *timer = audio_terminal_ui_timer_state_20073c38 + G2_FW_SINCE(2, 3, 0, 24, 8u, 0u);
    if (timer[0] == 0u)
        return;
    timer[0] = 0u;
    if ((audio_log_flags() & 2u) != 0u)
        audio_log_extended(4u, module, path, function, G2_FW_SINCE(2, 3, 0, 24, 85u, 0x39u), message);
    if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
        (void)compressed_log_output(0x10000000u, compact, compact);
}
