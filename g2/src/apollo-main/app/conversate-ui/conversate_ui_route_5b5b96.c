/* Native Conversate UI previous-item route at 0x5b5b96. */
#include <stdint.h>

extern uint8_t audio_conversate_ui_settings_extension_20071369[];
extern void *audio_conversate_reply_list_get_5b43e8(void);
extern uint32_t audio_lv_child_44dce2(uint32_t parent, uint32_t index);
extern uint32_t audio_terminal_session_animate_5896fc(uint32_t old_object,
                                                        uint32_t new_object,
                                                        uint32_t duration);

#if G2_FW_AT_LEAST(2, 2, 10, 10)
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint32_t, const char *, const char *,
                               const char *, uint32_t, const char *, ...);
extern uint32_t compressed_log_output(uint32_t, const char *,
                                      const char *, ...);

static const char module[] = "conversate.ui";
static const char source[] =
    G2_STOCK_ROOT "\\app\\gui\\conversate\\conversate_ui_menu_page.c";
static const char function[] = "conversate_ui_action_menu_page_scroll_up";
static const char not_ready[] = "Prep note list UI is not ready";
static const char not_ready_short[] = "[conversate.ui]Prep note list UI is not ready";
#endif

static uint32_t word(uint32_t offset) {
    return *(const uint32_t *)(const void *)(audio_conversate_ui_settings_extension_20071369 + offset);
}

static void set_word(uint32_t offset, uint32_t value) {
    *(uint32_t *)(void *)(audio_conversate_ui_settings_extension_20071369 + offset) = value;
}

uint32_t audio_conversate_ui_route_5b5b96(uint32_t state, uint32_t value) {
    (void)state;
    (void)value;
    const uint8_t *const replies = audio_conversate_reply_list_get_5b43e8();
    const uint32_t index = word(0x83u);
    if (index == UINT32_MAX || replies == 0 ||
        *(const uint16_t *)(const void *)replies == 0u)
        return 0u;
#if G2_FW_AT_LEAST(2, 2, 10, 10)
    /* 2.2.10.10 0x5cfea8 (scroll_up 0x5cfe86): list/focus objects must exist (line 202). */
    if (word(0x63u) == 0u || word(0x7fu) == 0u) {
        if (audio_log_flags() & 2u)
            audio_log_extended(1u, module, source, function, G2_FW_SINCE(2, 3, 2, 14, 208u, 202u), not_ready);
        if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
            (void)compressed_log_output(0x04000000u, not_ready_short,
                                        not_ready_short);
        return UINT32_MAX;
    }
#endif
    const uint32_t next = index == 0u
        ? word(0x7bu)
        : audio_lv_child_44dce2(word(0x63u), index - 1u);
    (void)audio_terminal_session_animate_5896fc(word(0x7fu), next, 200u);
    set_word(0x7fu, next);
    set_word(0x83u, index - 1u);
    return 0u;
}
