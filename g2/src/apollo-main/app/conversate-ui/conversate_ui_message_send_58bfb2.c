/* Native common exit-prompt sender at 0x58bfb2. */
#include <stdint.h>

extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t level, const char *module,
                               const char *path, const char *function,
                               uint32_t line, const char *format, ...);
extern uint32_t compressed_log_output(uint32_t mask, const char *format,
                                      const char *copy, ...);
extern uint32_t audio_uart_lv_style_unlink_450500(void *object, void *style);
extern void audio_conversate_exit_prompt_prepare_58bda8(void);
extern void audio_conversate_exit_prompt_show_58bf12(void);
extern void audio_terminal_fade_out_58c426(uint32_t object, uint32_t duration,
                                            void (*complete)(void));

__attribute__((used, section(".g2_conversate_exit_prompt_state_200745d0")))
uint32_t audio_conversate_exit_prompt_state_200745d0[3];
__attribute__((used, section(".g2_conversate_exit_prompt_hold_20000be4")))
uint32_t audio_conversate_exit_prompt_hold_20000be4 = 750u; /* stock .data init 0x20000be4 = 0x2ee */

static const char module[] = "exit_prompt";
static const char path[] =
    G2_STOCK_ROOT "\\app\\gui\\anim\\exit_prompt.c";
static const char function[] = "common_exit_prompt_show";
static const char invalid[] = "obj is not valid";
static const char invalid_short[] = "[exit_prompt]obj is not valid";
static const char prompt[] = "exit prompt: text=%s, app_id=%u, text_hold_ms=%u";
static const char prompt_short[] =
    "[exit_prompt]exit prompt: text=%s, app_id=%u, text_hold_ms=%u";

#if G2_FW_AT_LEAST(2, 2, 9, 22)
extern uint8_t lv_obj_is_valid(const void *object);
extern void audio_conversate_exit_prompt_fade_step3_58be1a(void);

static const char fade_function[] = "common_exit_fade_out";
static const char fade_invalid[] = "common_exit_fade_out: obj is not valid";
static const char fade_invalid_short[] = "[exit_prompt]common_exit_fade_out: obj is not valid";
static const char fade_msg[] = "exit fade out: app_id=%u";
static const char fade_msg_short[] = "[exit_prompt]exit fade out: app_id=%u";

/* 2.2.9.22 common_exit_fade_out (stock 0x5a3b30): fade the parent out with no text; same cells as the
 * prompt (text = NULL, hold 750), completion step at stock 0x5a3984.  Returns -1 for an invalid object. */
int32_t common_exit_fade_out_5a3b30(void *parent, uint32_t app_id)
{
    if (parent == 0 || lv_obj_is_valid(parent) == 0u) {
        if (audio_log_flags() & 2u)
            audio_log_extended(1u, module, path, fade_function, 79u, fade_invalid);
        if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
            (void)compressed_log_output(0x04000000u, fade_invalid_short, fade_invalid_short);
        return -1;
    }
    if (audio_log_flags() & 2u)
        audio_log_extended(3u, module, path, fade_function, 82u, fade_msg, app_id);
    if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
        (void)compressed_log_output(0x0c400000u, fade_msg_short, fade_msg_short, app_id);
    (void)audio_uart_lv_style_unlink_450500(parent, 0);
    audio_conversate_exit_prompt_state_200745d0[0] = (uint32_t)(uintptr_t)parent;
    audio_conversate_exit_prompt_state_200745d0[1] = 0u;
    audio_conversate_exit_prompt_state_200745d0[2] = app_id;
    audio_conversate_exit_prompt_hold_20000be4 = 750u;
    audio_conversate_exit_prompt_prepare_58bda8();
    audio_terminal_fade_out_58c426(audio_conversate_exit_prompt_state_200745d0[0], 250u,
                                   audio_conversate_exit_prompt_fade_step3_58be1a);
    return 0;
}
#endif

/* Stock logs arg1 with %s and arg2 as app_id ("text=%s, app_id=%u"); arg0 is the
 * parent LVGL object handed to lv_style unlink and the fade-out. */
/* 2.2.9.22 0x5a3bf0 common_exit_prompt_show: as 8.4 0x590a86 except log lines 100/104. */
uint32_t audio_conversate_ui_message_send_58bfb2(void *parent,
                                                   const char *text,
                                                   uint32_t app_id,
                                                   uint32_t animated,
                                                   uint32_t hold_ms) {
    if (parent == 0) {
        if (audio_log_flags() & 2u)
            audio_log_extended(1u, module, path, function, G2_FW_SINCE(2, 2, 9, 22, 100u, 0x50u), invalid);
        if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
            (void)compressed_log_output(0x04000000u, invalid_short,
                                        invalid_short);
        return UINT32_MAX;
    }
    const uint32_t effective_hold = hold_ms != 0u ? hold_ms : 750u;
    if (audio_log_flags() & 2u)
        audio_log_extended(3u, module, path, function, G2_FW_SINCE(2, 2, 9, 22, 104u, 0x54u), prompt,
                           text, app_id, effective_hold);
    if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
        (void)compressed_log_output(0x0cc00000u, prompt_short,
                                    prompt_short, text, app_id, effective_hold);
    (void)audio_uart_lv_style_unlink_450500(parent, 0);
    audio_conversate_exit_prompt_state_200745d0[0] = (uint32_t)(uintptr_t)parent;
    audio_conversate_exit_prompt_state_200745d0[1] = (uint32_t)(uintptr_t)text;
    audio_conversate_exit_prompt_state_200745d0[2] = app_id;
    audio_conversate_exit_prompt_hold_20000be4 = effective_hold;
    audio_conversate_exit_prompt_prepare_58bda8();
    if ((uint8_t)animated != 0u)
        audio_terminal_fade_out_58c426(
            audio_conversate_exit_prompt_state_200745d0[0], 250u,
            audio_conversate_exit_prompt_show_58bf12);
    else
        audio_conversate_exit_prompt_show_58bf12();
    return 0u;
}
