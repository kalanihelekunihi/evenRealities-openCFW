/* Terminal UI FSM actions added in 2.3.0.24 (cells of table 0x676c68), stock terminal_ui.c.
 * functions.tsv pairs 0x603c5a, 0x60400c, 0x6040ee and 0x604138 with 2.2.10.10 helpers at ~0.5
 * similarity; their bodies and table cells show they are new actions (see PROGRESS).
 * Empty below 2.3.0.24. */
#include <stdint.h>

#if G2_FW_AT_LEAST(2, 3, 0, 24)
#include "terminal_i18n.h"

extern uint8_t audio_terminal_ui_state_base[]; /* stock 2.3.0.24 0x2006fa18 */
extern uint8_t audio_terminal_ui_close_pending; /* +0x4 */
extern uint32_t audio_terminal_ui_close_code;   /* +0x8 */
extern uint8_t audio_terminal_session_list_notify_skip; /* +0x26c */
extern uint32_t audio_terminal_display_queue_handle; /* page parent, 2.3.0.24 0x20077ea4 */
extern uint32_t audio_conversate_ui_message_send_58bfb2(void *parent, const char *text,
                                                          uint32_t app_id, uint32_t animated,
                                                          uint32_t hold_ms); /* common_exit_prompt_show */
extern uint8_t audio_uart_device_role_get(void); /* 1 = master */
extern uint8_t audio_terminal_timer_connecting_done_606808(void);
extern void audio_terminal_timer_connecting_stop_6067fa(void);
extern uint32_t audio_terminal_request_display(uint8_t event, uint32_t value);
extern void audio_lv_delete_44d7b8(void *object);
extern void audio_terminal_fsm_prepare_5eae94(void);
extern void audio_uart_page_58c238(uint32_t object, uint32_t duration, void (*completed_cb)(void)); /* common_fade_in_animation */
extern uint32_t audio_terminal_display_fallback_5ecafa(void); /* current_session_index_u16 */
extern int32_t audio_terminal_ui_action_5ed208(uint32_t old_state, uint32_t payload); /* session_list_show */
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t, const char *, const char *, const char *,
                               uint32_t, const char *, ...);
extern uint32_t compressed_log_output(uint32_t, const char *, const char *, ...);

#define TERMINAL_APP_ID 0x30u
#define PROMPT_HOLD_MS 5000u

static const char module[] = "terminal.ui";
static const char path[] = G2_STOCK_ROOT "\\app\\gui\\terminal\\terminal_ui.c";
static const char open_function[] = "terminal_ui_action_connecting_app_start";
static const char open_message[] =
    "terminal open received, keep connecting page until minimum display time";
static const char open_short[] =
    "[terminal.ui]terminal open received, keep connecting page until minimum display time";
static const char close_function[] = "terminal_ui_action_connecting_app_exit";
static const char close_message[] =
    "terminal close received, keep connecting page until minimum display time: code=%lu";
static const char close_short[] =
    "[terminal.ui]terminal close received, keep connecting page until minimum display time: code=%lu";

static void *page_parent(void) {
    return (void *)(uintptr_t)audio_terminal_display_queue_handle;
}

/* 0x603c5a: APP_EXIT from an open state -> CLOSING.  Shows the exit prompt; code 3 is the
 * welcome notice and code 4 the lost workspace connection, both held for 5 s. */
int32_t audio_terminal_ui_action_603c5a(uint32_t old_state, uint32_t code) {
    (void)old_state;
    const char *text = TUI_TEXT(0, "ID_TERMINAL_CLOSED");
    uint32_t hold = 0u;
    if (code == 3u) {
        text = TUI_TEXT(0, "ID_TERMINAL_WELCOME");
        hold = PROMPT_HOLD_MS;
    } else if (code == 4u) {
        text = TUI_TEXT(0, "ID_TERMINAL_WORKSPACE_CONNECTION_LOST");
        hold = PROMPT_HOLD_MS;
    }
    return (int32_t)audio_conversate_ui_message_send_58bfb2(page_parent(), text,
                                                             TERMINAL_APP_ID, 1u, hold);
}

/* 2.3.0.24 0x603cbc: MENU_EXIT -> CLOSING.  Reason 1 is a Bluetooth disconnect. */
int32_t audio_terminal_ui_action_603cbc(uint32_t old_state, uint32_t reason) {
    (void)old_state;
    if (reason == 1u) {
        (void)audio_conversate_ui_message_send_58bfb2(
            page_parent(), TUI_TEXT(0, "ID_GENERAL_BLUETOOTH_DISCONNECT"),
            TERMINAL_APP_ID, 0u, PROMPT_HOLD_MS);
        return 0;
    }
    (void)audio_conversate_ui_message_send_58bfb2(page_parent(), TUI_TEXT(0, "ID_TERMINAL_CLOSED"),
                                                   TERMINAL_APP_ID, 0u, 0u);
    return 0;
}

/* 0x60400c: APP_START while CONNECTING.  The master finishes the connecting page at once when
 * its minimum display time is over (CONNECTING_DONE); otherwise the timer does it later. */
int32_t audio_terminal_ui_action_60400c(uint32_t old_state, uint32_t payload) {
    (void)old_state;
    (void)payload;
    if (audio_log_flags() & 2u)
        audio_log_extended(3u, module, path, open_function, 0x38cu, open_message);
    if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
        (void)compressed_log_output(0x0c000000u, open_short, open_short);
    if (audio_uart_device_role_get() == 1u && audio_terminal_timer_connecting_done_606808() != 0u) {
        audio_terminal_timer_connecting_stop_6067fa();
        (void)audio_terminal_request_display(3u, 0u);
    }
    return 0;
}

/* 2.3.0.24 0x604072: APP_EXIT while CONNECTING.  Records the close for CONNECTING_DONE; bit 31 of the
 * CONNECTING_DONE payload marks a pending close. */
int32_t audio_terminal_ui_action_604072(uint32_t old_state, uint32_t code) {
    (void)old_state;
    audio_terminal_ui_close_pending = 1u;
    audio_terminal_ui_close_code = code;
    if (audio_log_flags() & 2u)
        audio_log_extended(3u, module, path, close_function, 0x39cu, close_message, code);
    if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
        (void)compressed_log_output(0x0c400000u, close_short, close_short, code);
    if (audio_uart_device_role_get() == 1u && audio_terminal_timer_connecting_done_606808() != 0u) {
        audio_terminal_timer_connecting_stop_6067fa();
        (void)audio_terminal_request_display(3u, code | 0x80000000u);
    }
    return 0;
}

/* 0x604138: APP_START from CLOSED (or SESSION_LIST) -> SESSION_LIST.  Drops the connecting
 * page, rebuilds the terminal page and opens the session list on the current session. */
int32_t audio_terminal_ui_action_604138(uint32_t old_state, uint32_t payload) {
    (void)payload;
    void *page = *(void **)(void *)audio_terminal_ui_state_base;
    if (page != 0) {
        audio_lv_delete_44d7b8(page);
        *(void **)(void *)audio_terminal_ui_state_base = 0;
    }
    audio_terminal_fsm_prepare_5eae94();
    audio_uart_page_58c238(audio_terminal_display_queue_handle, 250u, 0);
    audio_terminal_session_list_notify_skip = 1u;
    uint32_t index = audio_terminal_display_fallback_5ecafa();
    if (audio_terminal_ui_action_5ed208((uint8_t)old_state, index) != 0)
        return -1;
    return 0;
}

/* 0x6040ee: CONNECTING_DONE -> SESSION_LIST, or CLOSING (result 4) when a close arrived while
 * the connecting page was up (payload bit 31, code in the low bits). */
int32_t audio_terminal_ui_action_6040ee(uint32_t old_state, uint32_t payload) {
    audio_terminal_timer_connecting_stop_6067fa();
    if ((int32_t)payload < 0) {
        payload &= ~0x80000000u;
        audio_terminal_ui_close_pending = 0u;
        audio_terminal_ui_close_code = 0u;
        if (audio_terminal_ui_action_603c5a((uint8_t)old_state, payload) == -1)
            return -1;
        return 4;
    }
    return audio_terminal_ui_action_604138((uint8_t)old_state, payload);
}
/* Stock 2.3.0.24 terminal_ui_action_content_sync_complete 0x604bec: completes the content
 * sync only for the armed session (store +0xa258 armed, +0xa25c session); a stale one is
 * logged and ignored.  The state is kept either way. */
extern uint8_t audio_td_state[];
extern void audio_terminal_content_sync_complete_60201e(uint32_t session);

static const char sync_function[] = "terminal_ui_action_content_sync_complete";
static const char sync_stale[] =
    "stale content sync complete ignored: session=%lu active=%u active_session=%lu";
static const char sync_stale_short[] =
    "[terminal.ui]stale content sync complete ignored: session=%lu active=%u active_session=%lu";

static uint32_t td_word(uint32_t offset) {
    return *(const uint32_t *)(const void *)(audio_td_state + offset);
}

int32_t audio_terminal_ui_action_604bec(uint32_t old_state, uint32_t session) {
    if (audio_td_state[0xa258u] != 0u && td_word(0xa25cu) == session) {
        audio_terminal_content_sync_complete_60201e(session);
        return (int32_t)((uint8_t)old_state + 1u);
    }
    if ((audio_log_flags() & 2u) != 0u)
        audio_log_extended(2u, module, path, sync_function, 0x523u, sync_stale, session,
                           audio_td_state[0xa258u] != 0u ? 1u : 0u, td_word(0xa25cu));
    if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
        (void)compressed_log_output(0x08c00000u, sync_stale_short, sync_stale_short, session,
                                    audio_td_state[0xa258u] != 0u ? 1u : 0u, td_word(0xa25cu));
    return (int32_t)((uint8_t)old_state + 1u);
}
/* Stock 2.3.0.24 terminal_ui_action_menu_start 0x603ea4 (NONE + MENU_START -> CONNECTING):
 * without Bluetooth it shows the disconnect prompt and fails; otherwise it rebuilds the
 * system menu, builds the connecting page (UI +0: 576x288 transparent panel with a centred
 * white "connecting to host" label), fades it in over 250 ms, starts the connecting timer
 * and sends the start request. */
extern uint8_t audio_ux_get_system_ble_status(void);
extern void audio_terminal_system_menu_build_601bd8(uint32_t);
extern void *audio_uart_page_43de82(void *parent);                  /* lv_obj_create */
extern void audio_uart_page_43f4c0(void *, uint32_t, uint32_t);     /* lv_obj_set_size */
extern void audio_uart_page_43f09a(void *obj, int32_t x, int32_t y); /* lv_obj_set_pos */
extern void audio_uart_page_43dfa4(void *, uint32_t);               /* lv_obj_remove_flag */
extern void audio_uart_page_44129e(void *, uint32_t, uint32_t);     /* bg_opa */
extern void lv_obj_set_style_border_width(void *, uint32_t, uint32_t);
extern void lv_obj_set_style_radius(void *, uint32_t, uint32_t);
extern void audio_terminal_ui_theme_5e47cc(uint32_t, uint32_t, uint32_t);
extern void *audio_uart_page_499416(void *parent);                  /* lv_label_create */
extern void audio_uart_page_43f6b8(void *, uint32_t, uint32_t, uint32_t); /* lv_obj_align */
extern void audio_uart_page_49942e(void *, const char *);           /* lv_label_set_text */
extern void audio_uart_page_layout_499678(void *, uint32_t);        /* lv_label_set_long_mode */
extern uint32_t audio_uart_page_44104c(uint32_t);                   /* lv_color_hex */
extern void audio_uart_page_44140e(void *, uint32_t, uint32_t);     /* text_color */
extern void audio_uart_page_44143e(void *, const void *, uint32_t); /* text_font */
extern void audio_lv_style_a_44145a(uint32_t object, uint32_t value, uint32_t selector); /* text_align */
extern const void *audio_uart_ring_primary_head_cell;               /* active lv_font_t *, 2.3.0.24 0x20077a54 */
extern void audio_terminal_timer_connecting_start_6067e4(void);
extern void audio_terminal_encode_start_request_5ebbce(void);

static const char menu_start_function[] = "terminal_ui_action_menu_start";
static const char menu_start_rejected[] = "terminal menu start rejected: bluetooth disconnected";
static const char menu_start_rejected_short[] =
    "[terminal.ui]terminal menu start rejected: bluetooth disconnected";

int32_t audio_terminal_ui_action_603ea4(uint32_t old_state, uint32_t payload) {
    (void)old_state;
    (void)payload;
    if (audio_ux_get_system_ble_status() == 0u) {
        if ((audio_log_flags() & 2u) != 0u)
            audio_log_extended(1u, module, path, menu_start_function, 0x367u, menu_start_rejected);
        if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
            (void)compressed_log_output(0x04000000u, menu_start_rejected_short,
                                        menu_start_rejected_short);
        (void)audio_conversate_ui_message_send_58bfb2(page_parent(),
                                                      TUI_TEXT(0, "ID_GENERAL_BLUETOOTH_DISCONNECT"),
                                                      TERMINAL_APP_ID, 0u, PROMPT_HOLD_MS);
        return -1;
    }
    audio_terminal_system_menu_build_601bd8(0u);
    void *page = audio_uart_page_43de82(page_parent());
    *(void **)(void *)audio_terminal_ui_state_base = page;
    audio_uart_page_43f4c0(page, 0x240u, 0x120u);
    audio_uart_page_43f09a(page, 0, 0);
    audio_uart_page_43dfa4(page, 0x10u);
    audio_uart_page_44129e(page, 0u, 0u);
    lv_obj_set_style_border_width(page, 0u, 0u);
    lv_obj_set_style_radius(page, 0u, 0u);
    audio_terminal_ui_theme_5e47cc((uint32_t)(uintptr_t)page, 0u, 0u);
    void *label = audio_uart_page_499416(page);
    audio_uart_page_43f4c0(label, 0x240u, 0x3fffffffu); /* LV_SIZE_CONTENT height */
    audio_uart_page_43f6b8(label, 9u, 0u, 0u);          /* LV_ALIGN_CENTER */
    audio_uart_page_49942e(label, TUI_TEXT(0, "ID_TERMINAL_CONNECTING_TO_HOST"));
    audio_uart_page_layout_499678(label, 0u);
    audio_uart_page_44140e(label, audio_uart_page_44104c(0x00ffffffu), 0u);
    audio_uart_page_44143e(label, audio_uart_ring_primary_head_cell, 0u);
    audio_lv_style_a_44145a((uint32_t)(uintptr_t)label, 2u, 0u); /* LV_TEXT_ALIGN_CENTER */
    audio_uart_page_58c238((uint32_t)(uintptr_t)page, 0xfau, 0);
    audio_terminal_timer_connecting_start_6067e4();
    audio_terminal_encode_start_request_5ebbce();
    return 0;
}
#endif


