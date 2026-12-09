/* Apollo terminal_pb_msg_handler.c functions new in 2.3.0.24 (stock 0x606d54..0x6073d2, 0x6075b6..0x607798).
 *
 * 2.3.0.24 replaced the mode-sync / host-status / session-status / agent-content / session-id-changed events
 * of 2.2.10.10 with OPEN (agents plus session list), CLOSE, SESSION_STATE_UPDATE, CONTENT_UPSERT,
 * NEW_SESSION_START, SESSION_CHANGE, CONTENT_SYNC and AGENT_FILTER_SYNC (terminal_machine_handler table
 * 0x73b6ac). The events shared with 2.2.10.10 keep their files (app/terminal-command/terminal_command_*.c). */
#include <stdint.h>
#include "g2_fw_version.h"

#if G2_FW_AT_LEAST(2, 3, 0, 24)

extern uint8_t audio_td_state[];
extern uint8_t audio_terminal_ui_mode;                     /* UI state +0x26d (stock RAM 0x2006fc85) */
extern uint8_t audio_terminal_runtime_flag_277;            /* UI state +0x26e */
extern uint8_t audio_terminal_runtime_flag_27f;            /* UI state +0x277 */
extern uint32_t audio_terminal_runtime_saved_session;      /* UI state +0x284 */
extern uint32_t audio_terminal_output_tracking_word;       /* UI state +0x294 (input block tick) */
extern uint8_t audio_terminal_selector_loading;            /* UI state +0x275 */
extern uint32_t audio_terminal_display_queue_handle;       /* stock RAM 0x20077ea4 */
extern uint32_t audio_terminal_request_display(uint8_t, uint32_t);
extern uint8_t audio_uart_device_role_get(void);
extern void audio_uart_ring_wear_persist_48eb32(uint32_t, uint32_t, const void *);
extern uint32_t audio_system_alert_command_45a8ee(uint32_t, uint32_t, uint32_t, uint32_t);
extern void audio_uart_buffer_zero(void *, uint32_t, uint32_t);
extern uint32_t osKernelGetTickCount(void);
extern uint16_t audio_td_current_session_index(void);           /* 0x60a294 */
extern uint32_t audio_terminal_agent_text_token(uint8_t, uint16_t); /* 0x603c10 */
extern uint8_t menu_display_off_get_468c8a(void); /* menu_page.c, 2.3.0.24 0x464826 */
extern int32_t audio_terminal_data_apply_open_context_602cce(const void *);
extern uint8_t audio_td_record_status_for_session(uint32_t);
extern int32_t audio_td_record_status_set_60294e(uint32_t, uint32_t, uint8_t *);
extern void audio_td_record_timer_clear(uint32_t);
extern void audio_td_dismiss_query_notification(uint32_t);
extern uint8_t audio_td_session_marked(uint32_t);
extern void audio_td_flag_set_with_reset(uint8_t);
extern void audio_td_session_bind_store(uint32_t);
extern void audio_td_ring_disarm_603056(void);
extern void audio_td_ring_touch_603072(void);
extern uint8_t audio_terminal_data_append_agent_content(const void *, uint16_t *);
extern void audio_td_session_ring_reset_603004(uint32_t);
extern void audio_td_ring_reset_wrapper(void);
extern void audio_terminal_timer_switch_clear_6069c2(void);
extern uint8_t audio_terminal_timer_switch_pending_6069e0(uint8_t);
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t, const char *, const char *, const char *,
                               uint32_t, const char *, ...);
extern uint32_t compressed_log_output(uint32_t, const char *, const char *, ...);

static const char module[] = "terminal.pb";
static const char path[] = G2_STOCK_ROOT "\\app\\gui\\terminal\\terminal_pb_msg_handler.c";

static uint16_t u16(const uint8_t *p) { return *(const uint16_t *)(const void *)p; }
static uint32_t u32(const uint8_t *p) { return *(const uint32_t *)(const void *)p; }
#define TD_U32(off) (*(uint32_t *)(void *)(audio_td_state + (off)))
#define LOG_EXT() ((audio_log_flags() & 2u) != 0u)
#define LOG_CMP() ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)

/* Stock 0x606d54: CLOSE / ERROR_MSG error code. */
const char *audio_terminal_err_code_name_606d54(uint32_t code) {
    switch ((uint8_t)code) {
    case 0: return "SUCCESS";
    case 1: return "FAIL";
    case 2: return "ASR_FAILED";
    case 3: return "NO_HOST";
    case 4: return "HOST_OFFLINE";
    default: return "INVALID";
    }
}

/* Stock 0x606d8c (functions.tsv pairs it with semantic_terminal_state_allows_runtime_event): session state. */
const char *audio_terminal_session_state_name_606d8c(uint32_t state) {
    switch ((uint8_t)state) {
    case 0: return "UNSPECIFIED";
    case 1: return "IDLE";
    case 2: return "THINKING";
    case 3: return "TOOL";
    case 4: return "RESPONDING";
    case 5: return "AWAIT_USER";
    default: return "INVALID";
    }
}

/* Stock 0x606dce: content kind. */
const char *audio_terminal_content_kind_name_606dce(uint32_t kind) {
    switch ((uint8_t)kind) {
    case 0: return "UNSPECIFIED";
    case 1: return "USER_INPUT";
    case 2: return "AGENT_RESULT";
    case 3: return "TOOL_ACTIVITY";
    case 4: return "QUERY";
    case 5: return "ANSWER";
    default: return "INVALID";
    }
}

/* Stock 0x606e10: switch / new-session result. */
const char *audio_terminal_result_name_606e10(uint32_t result) {
    switch ((uint8_t)result) {
    case 0: return "UNSPECIFIED";
    case 1: return "SUCCESS";
    case 2: return "FAILED";
    default: return "INVALID";
    }
}

/* 2.3.0.24 0x606e34: CONTENT_SYNC phase. */
const char *audio_terminal_sync_phase_name_606e34(uint32_t phase) {
    switch ((uint8_t)phase) {
    case 0: return "UNSPECIFIED";
    case 1: return "BEGIN";
    case 2: return "END";
    default: return "INVALID";
    }
}

/* 2.3.0.24 0x606e56 (terminal_log_session_list): session list = u32 current, u16 count, 0x90-byte entries from +8
 * (+0 id, +4 u16 title length, +6 title, +0x88 agent id, +0x8c state). */
void audio_terminal_log_session_list_606e56(const char *label, const void *payload) {
    static const char function[] = "terminal_log_session_list";
    static const char head[] = "terminal rx %s: current_session=%lu sessions=%u";
    static const char head_short[] = "[terminal.pb]terminal rx %s: current_session=%lu sessions=%u";
    static const char item[] = "terminal rx %s[%u]: id=%lu agent_id=%lu state=%d(%s) title_len=%u title=\"%.*s\"";
    static const char item_short[] =
        "[terminal.pb]terminal rx %s[%u]: id=%lu agent_id=%lu state=%d(%s) title_len=%u title=\"%.*s\"";
    const uint8_t *list = payload;
    if (label == 0 || list == 0)
        return;
    if (LOG_EXT())
        audio_log_extended(3u, module, path, function, 115u, head, label, u32(list), u16(list + 4u));
    if (LOG_CMP())
        (void)compressed_log_output(0x0cc00000u, head_short, head_short, label, u32(list), u16(list + 4u));
    uint32_t count = u16(list + 4u);
    if (count >= 11u)
        count = 10u;
    for (uint32_t i = 0u; i < count; ++i) {
        const uint8_t *e = list + i * 0x90u + 8u;
        if (LOG_EXT())
            audio_log_extended(3u, module, path, function, 127u, item, label, i, u32(e), u32(e + 0x88u),
                               e[0x8cu], audio_terminal_session_state_name_606d8c(e[0x8cu]),
                               u16(e + 4u), u16(e + 4u), e + 6u);
        if (LOG_CMP())
            (void)compressed_log_output(0x0e400000u, item_short, item_short, label, i, u32(e), u32(e + 0x88u),
                                        e[0x8cu], audio_terminal_session_state_name_606d8c(e[0x8cu]),
                                        u16(e + 4u), u16(e + 4u), e + 6u);
    }
}

/* Stock 0x606f8a (terminal_log_open_context; functions.tsv pairs it with terminal_apply_session_id_changed):
 * OPEN = u16 agent count, 0x48-byte agents from +4 (+0 id, +4 u16 name length, +6 name), +0x2d4 has-list,
 * session list at +0x2d8. */
static void log_open_context(const uint8_t *context) {
    static const char function[] = "terminal_log_open_context";
    static const char head[] = "terminal rx open: agents=%u has_session_list=%u";
    static const char head_short[] = "[terminal.pb]terminal rx open: agents=%u has_session_list=%u";
    static const char agent[] = "terminal rx open agent[%u]: id=%lu name_len=%u name=\"%.*s\"";
    static const char agent_short[] = "[terminal.pb]terminal rx open agent[%u]: id=%lu name_len=%u name=\"%.*s\"";
    if (context == 0)
        return;
    if (LOG_EXT())
        audio_log_extended(3u, module, path, function, 140u, head, u16(context), context[0x2d4u] != 0u);
    if (LOG_CMP())
        (void)compressed_log_output(0x0c800000u, head_short, head_short, u16(context), context[0x2d4u] != 0u);
    uint32_t count = u16(context);
    if (count >= 11u)
        count = 10u;
    for (uint32_t i = 0u; i < count; ++i) {
        const uint8_t *e = context + i * 0x48u + 4u;
        if (LOG_EXT())
            audio_log_extended(3u, module, path, function, 151u, agent, i, u32(e), u16(e + 4u), u16(e + 4u), e + 6u);
        if (LOG_CMP())
            (void)compressed_log_output(0x0d400000u, agent_short, agent_short, i, u32(e), u16(e + 4u),
                                        u16(e + 4u), e + 6u);
    }
    if (context[0x2d4u] != 0u)
        audio_terminal_log_session_list_606e56("open session", context + 0x2d8u);
}

/* 2.3.0.24 0x607098: drop the output-tracking word and disarm the content ring. */
void audio_terminal_output_reset_607098(void) {
    audio_terminal_output_tracking_word = 0u;
    audio_td_ring_disarm_603056();
}

/* 2.3.0.24 0x6070aa: on the session-list page (UI state 11) request a list update (value 1<<30). */
uint32_t audio_terminal_session_list_refresh_6070aa(void) {
    if (audio_terminal_ui_mode != 11u)
        return 0u;
    (void)audio_terminal_request_display(25u, 0x40000000u);
    return 1u;
}

/* 2.3.0.24 0x6070d0: UI states where a query notification may be shown over the page. */
uint8_t audio_terminal_state_allows_query_notification_6070d0(uint32_t state) {
    uint8_t s = (uint8_t)state;
    return (uint8_t)(s == 0u || s == 2u || s == 7u || s == 12u);
}

/* 2.3.0.24 0x6070ea: make a session current, leave the temporary session, optionally re-bind the content ring,
 * clear the text buffer and the session struct, then open the session (32) or, with none, refresh the list
 * or show it at the current index (24). */
void audio_terminal_session_activate_6070ea(uint32_t session, uint8_t rebind_ring) {
    audio_td_session_bind_store(session);
    audio_td_flag_set_with_reset(0u);
    audio_terminal_output_reset_607098();
    if (rebind_ring != 0u) {
        audio_uart_buffer_zero(audio_td_state + 0x1050u, 0x820cu, 0u);
        TD_U32(0x9254u) = session;
    }
    audio_uart_buffer_zero(audio_td_state, 0x804u, 0u);
    audio_uart_buffer_zero(audio_td_state + 0x804u, 0x84cu, 0u);
    if (session != 0u) {
        (void)audio_terminal_request_display(32u, session);
        return;
    }
    if (audio_terminal_ui_mode == 11u)
        (void)audio_terminal_session_list_refresh_6070aa();
    else
        (void)audio_terminal_request_display(24u, audio_td_current_session_index());
}

/* Stock 0x607174 (terminal_request_runtime_event_if_allowed): a session entered AWAIT_USER. */
void audio_terminal_request_runtime_event_if_allowed(uint32_t session, uint8_t entered) {
    uint8_t mode = audio_terminal_ui_mode;
    if (entered == 0u) {
        (void)audio_terminal_session_list_refresh_6070aa();
        return;
    }
    if (menu_display_off_get_468c8a() != 0u) {
        (void)audio_terminal_request_display(19u, session);
        return;
    }
    if (mode == 11u) {
        audio_td_dismiss_query_notification(session);
        (void)audio_terminal_session_list_refresh_6070aa();
        return;
    }
    if (session == TD_U32(0x9534u) && mode == 9u)
        return;
    if (audio_td_session_marked(session) != 0u)
        return;
    if (mode == 0u || audio_terminal_display_queue_handle == 0u) {
        audio_terminal_runtime_saved_session = session;
        audio_terminal_runtime_flag_277 = 0u;
        audio_terminal_runtime_flag_27f = 0u;
        if (audio_uart_device_role_get() == 1u)
            (void)audio_system_alert_command_45a8ee(48u, 0u, 0u, 0u);
        return;
    }
    if (audio_terminal_state_allows_query_notification_6070d0(mode) != 0u)
        (void)audio_terminal_request_display(19u, session);
    else
        audio_td_dismiss_query_notification(session);
}

/* 2.3.0.24 0x607224 (terminal_action_open) */
uint32_t audio_terminal_action_open_607224(const void *payload, uint32_t length) {
    static const char function[] = "terminal_action_open";
    static const char null_context[] = "terminal open rejected: null context";
    static const char null_context_short[] = "[terminal.pb]terminal open rejected: null context";
    static const char invalid[] = "terminal open rejected: invalid context agents=%u has_list=%u sessions=%u current=%lu";
    static const char invalid_short[] =
        "[terminal.pb]terminal open rejected: invalid context agents=%u has_list=%u sessions=%u current=%lu";
    static const char accepted[] = "terminal open accepted: agents=%u sessions=%u current=%lu";
    static const char accepted_short[] = "[terminal.pb]terminal open accepted: agents=%u sessions=%u current=%lu";
    (void)length;
    const uint8_t *context = payload;
    if (context == 0) {
        if (LOG_EXT())
            audio_log_extended(1u, module, path, function, 259u, null_context);
        if (LOG_CMP())
            (void)compressed_log_output(0x04000000u, null_context_short, null_context_short);
        return UINT32_MAX;
    }
    log_open_context(context);
    if (audio_terminal_data_apply_open_context_602cce(context) != 0) {
        if (LOG_EXT())
            audio_log_extended(1u, module, path, function, 266u, invalid, u16(context), context[0x2d4u] != 0u,
                               u16(context + 0x2dcu), u32(context + 0x2d8u));
        if (LOG_CMP())
            (void)compressed_log_output(0x05000000u, invalid_short, invalid_short, u16(context),
                                        context[0x2d4u] != 0u, u16(context + 0x2dcu), u32(context + 0x2d8u));
        return UINT32_MAX;
    }
    audio_terminal_output_reset_607098();
    if (audio_terminal_display_queue_handle == 0u || audio_terminal_ui_mode == 0u) {
        if (audio_uart_device_role_get() == 1u) {
            const uint32_t descriptor[2] = {5u, 2u};
            audio_uart_ring_wear_persist_48eb32(0x40101u, 2u, descriptor);
        }
        if (audio_uart_device_role_get() == 1u)
            (void)audio_system_alert_command_45a8ee(48u, 0u, 0u, 0u);
    } else {
        (void)audio_terminal_request_display(2u, 0u);
    }
    if (LOG_EXT())
        audio_log_extended(3u, module, path, function, 279u, accepted, u16(context), u16(context + 0x2dcu),
                           u32(context + 0x2d8u));
    if (LOG_CMP())
        (void)compressed_log_output(0x0cc00000u, accepted_short, accepted_short, u16(context),
                                    u16(context + 0x2dcu), u32(context + 0x2d8u));
    return 0u;
}

/* Stock 0x6073d2 (terminal_action_close): +0 error code. */
uint32_t audio_terminal_action_close_6073d2(const void *payload, uint32_t length) {
    static const char function[] = "terminal_action_close";
    static const char closed[] = "terminal rx close: err_code=%d(%s)";
    static const char closed_short[] = "[terminal.pb]terminal rx close: err_code=%d(%s)";
    (void)length;
    const uint8_t *data = payload;
    if (data != 0) {
        if (LOG_EXT())
            audio_log_extended(3u, module, path, function, 290u, closed, data[0],
                               audio_terminal_err_code_name_606d54(data[0]));
        if (LOG_CMP())
            (void)compressed_log_output(0x0c800000u, closed_short, closed_short, data[0],
                                        audio_terminal_err_code_name_606d54(data[0]));
    }
    if (data == 0)
        return UINT32_MAX;
    if (audio_uart_device_role_get() == 1u) {
        const uint32_t descriptor[2] = {5u, 2u};
        audio_uart_ring_wear_persist_48eb32(0x40102u, 2u, descriptor);
    }
    audio_td_state[0xa255u] = 0u; /* open context applied (RAM 0x20113201) */
    (void)audio_terminal_request_display(4u, data[0]);
    return 0u;
}

/* Stock 0x6075b6 (terminal_action_session_state_update): +0 session, +4 state. */
uint32_t audio_terminal_action_session_state_update_6075b6(const void *payload, uint32_t length) {
    static const char function[] = "terminal_action_session_state_update";
    static const char update[] = "terminal rx session state update: session=%lu old_state=%d(%s) new_state=%d(%s)";
    static const char update_short[] =
        "[terminal.pb]terminal rx session state update: session=%lu old_state=%d(%s) new_state=%d(%s)";
    (void)length;
    const uint8_t *data = payload;
    uint8_t entered = 0u;
    if (data == 0)
        return UINT32_MAX;
    uint8_t old_state = audio_td_record_status_for_session(u32(data));
    if (LOG_EXT())
        audio_log_extended(3u, module, path, function, 344u, update, u32(data), old_state,
                           audio_terminal_session_state_name_606d8c(old_state), data[4],
                           audio_terminal_session_state_name_606d8c(data[4]));
    if (LOG_CMP())
        (void)compressed_log_output(0x0d400000u, update_short, update_short, u32(data), old_state,
                                    audio_terminal_session_state_name_606d8c(old_state), data[4],
                                    audio_terminal_session_state_name_606d8c(data[4]));
    if (audio_td_record_status_set_60294e(u32(data), data[4], &entered) != 0)
        return UINT32_MAX;
    if (data[4] == 5u) {
        audio_terminal_request_runtime_event_if_allowed(u32(data), entered);
        return 0u;
    }
    if (audio_terminal_ui_mode == 10u && audio_terminal_runtime_saved_session == u32(data))
        (void)audio_terminal_request_display(21u, 1u);
    if (u32(data) != TD_U32(0x9534u)) {
        (void)audio_terminal_session_list_refresh_6070aa();
        return 0u;
    }
    if (data[4] == 1u) {
        audio_td_record_timer_clear(u32(data));
        audio_uart_buffer_zero(audio_td_state, 0x804u, 0u);
        audio_uart_buffer_zero(audio_td_state + 0x804u, 0x84cu, 0u);
    }
    if (audio_terminal_ui_mode == 11u) {
        (void)audio_terminal_session_list_refresh_6070aa();
        return 0u;
    }
    if (audio_uart_device_role_get() != 1u)
        return 0u;
    if (data[4] == 1u) {
        (void)audio_terminal_request_display(14u, 0u);
        return 0u;
    }
    /* Bit 3: the session went to THINKING or TOOL from another state (response timer restart). */
    uint8_t restarted = (uint8_t)((data[4] == 2u && old_state != 2u) || (data[4] == 3u && old_state != 3u));
    (void)audio_terminal_request_display(13u, (uint32_t)(data[4] & 7u) | ((uint32_t)restarted << 3) |
                                                   (osKernelGetTickCount() << 4));
    return 0u;
}

/* Stock 0x607798 (terminal_action_content_upsert): +0 session, +4 content id, +8 kind, +10 u16 text length,
 * +12 text. Accepted for the current session bound to the ring while no other session's sync is armed. */
uint32_t audio_terminal_action_content_upsert_607798(const void *payload, uint32_t length) {
    static const char function[] = "terminal_action_content_upsert";
    static const char upsert[] = "terminal rx content upsert: session=%lu content_id=%lu kind=%d(%s) text_len=%u";
    static const char upsert_short[] =
        "[terminal.pb]terminal rx content upsert: session=%lu content_id=%lu kind=%d(%s) text_len=%u";
    static const char text[] = "terminal rx content text: \"%.*s\"";
    static const char text_short[] = "[terminal.pb]terminal rx content text: \"%.*s\"";
    static const char mismatch[] =
        "terminal content upsert session mismatch: rx=%lu current=%lu bound=%lu sync_active=%u sync_session=%lu";
    static const char mismatch_short[] =
        "[terminal.pb]terminal content upsert session mismatch: rx=%lu current=%lu bound=%lu sync_active=%u sync_session=%lu";
    (void)length;
    const uint8_t *data = payload;
    uint16_t index = 0xffffu;
    if (data == 0)
        return UINT32_MAX;
    if (LOG_EXT())
        audio_log_extended(3u, module, path, function, 399u, upsert, u32(data), u32(data + 4u), data[8],
                           audio_terminal_content_kind_name_606dce(data[8]), u16(data + 10u));
    if (LOG_CMP())
        (void)compressed_log_output(0x0d400000u, upsert_short, upsert_short, u32(data), u32(data + 4u), data[8],
                                    audio_terminal_content_kind_name_606dce(data[8]), u16(data + 10u));
    if (LOG_EXT())
        audio_log_extended(3u, module, path, function, 400u, text, u16(data + 10u), data + 12u);
    if (LOG_CMP())
        (void)compressed_log_output(0x0c800000u, text_short, text_short, u16(data + 10u), data + 12u);
    if (u32(data) == 0u || u32(data) != TD_U32(0x9534u) || u32(data) != TD_U32(0x9254u) ||
        (audio_td_state[0xa258u] != 0u && u32(data) != TD_U32(0xa25cu))) {
        if (LOG_EXT())
            audio_log_extended(1u, module, path, function, 411u, mismatch, u32(data), TD_U32(0x9534u),
                               TD_U32(0x9254u), audio_td_state[0xa258u] != 0u, TD_U32(0xa25cu));
        if (LOG_CMP())
            (void)compressed_log_output(0x05400000u, mismatch_short, mismatch_short, u32(data), TD_U32(0x9534u),
                                        TD_U32(0x9254u), audio_td_state[0xa258u] != 0u, TD_U32(0xa25cu));
        return UINT32_MAX;
    }
    uint8_t kind = audio_terminal_data_append_agent_content(data, &index);
    if (audio_td_state[0xa258u] != 0u)
        audio_td_ring_touch_603072();
    if (audio_terminal_ui_mode != 11u)
        (void)audio_terminal_request_display(15u, audio_terminal_agent_text_token(kind, index));
    return 0u;
}

/* 2.3.0.24 0x60201e (terminal.c): content sync finished for the active session. */
void audio_terminal_content_sync_complete_60201e(uint32_t session) {
    audio_td_ring_reset_wrapper();
    audio_terminal_output_tracking_word = 0u;
    uint8_t status = audio_td_record_status_for_session(session);
    if (status == 1u)
        (void)audio_terminal_request_display(14u, 0u);
    else
        (void)audio_terminal_request_display(13u, (uint32_t)(status & 7u) | (osKernelGetTickCount() << 4));
}

/* 2.3.0.24 0x60807c (terminal_action_new_session_start) */
uint32_t audio_terminal_action_new_session_start_60807c(const void *payload, uint32_t length) {
    static const char function[] = "terminal_action_new_session_start";
    static const char start[] = "terminal rx new session start: agent=%lu state=%d";
    static const char start_short[] = "[terminal.pb]terminal rx new session start: agent=%lu state=%d";
    static const char rejected[] =
        "terminal new session start rejected: run=%u pending=%u state=%d loading=%u sync=%u input_block=%u";
    static const char rejected_short[] =
        "[terminal.pb]terminal new session start rejected: run=%u pending=%u state=%d loading=%u sync=%u input_block=%u";
    const uint8_t *data = (const uint8_t *)payload;
    uint8_t mode = audio_terminal_ui_mode;
    (void)length;
    if (data == 0)
        return UINT32_MAX;
    if (LOG_EXT())
        audio_log_extended(3u, module, path, function, 616u, start, u32(data), mode);
    if (LOG_CMP())
        (void)compressed_log_output(0x0c800000u, start_short, start_short, u32(data), mode);
    if (audio_td_state[0xa255u] == 0u || audio_td_state[0xa256u] != 0u || audio_terminal_selector_loading != 0u ||
        audio_td_state[0xa258u] != 0u || audio_terminal_output_tracking_word != 0u ||
        (mode != 11u && mode != 2u && mode != 7u)) {
        if (LOG_EXT())
            audio_log_extended(1u, module, path, function, 629u, rejected, audio_td_state[0xa255u] != 0u,
                               audio_td_state[0xa256u] != 0u, mode, audio_terminal_selector_loading != 0u,
                               audio_td_state[0xa258u] != 0u, audio_terminal_output_tracking_word != 0u);
        if (LOG_CMP())
            (void)compressed_log_output(0x05800000u, rejected_short, rejected_short, audio_td_state[0xa255u] != 0u,
                                        audio_td_state[0xa256u] != 0u, mode, audio_terminal_selector_loading != 0u,
                                        audio_td_state[0xa258u] != 0u, audio_terminal_output_tracking_word != 0u);
        return UINT32_MAX;
    }
    TD_U32(0x9530u) = u32(data);
    audio_terminal_output_reset_607098();
    audio_uart_buffer_zero(audio_td_state, 0x804u, 0u);
    audio_uart_buffer_zero(audio_td_state + 0x804u, 0x84cu, 0u);
    audio_td_flag_set_with_reset(1u);
    (void)audio_terminal_request_display(30u, 0u);
    return 0u;
}

/* Stock 0x608284 (terminal_action_session_change) */
uint32_t audio_terminal_action_session_change_608284(const void *payload, uint32_t length) {
    static const char function[] = "terminal_action_session_change";
    static const char change[] = "terminal rx session change: session=%lu";
    static const char change_short[] = "[terminal.pb]terminal rx session change: session=%lu";
    const uint8_t *data = (const uint8_t *)payload;
    (void)length;
    if (data != 0) {
        if (LOG_EXT())
            audio_log_extended(3u, module, path, function, 648u, change, u32(data));
        if (LOG_CMP())
            (void)compressed_log_output(0x0c400000u, change_short, change_short, u32(data));
    }
    if (data == 0)
        return UINT32_MAX;
    if (audio_terminal_timer_switch_pending_6069e0(2u) != 0u)
        audio_terminal_timer_switch_clear_6069c2();
    audio_terminal_session_activate_6070ea(u32(data), 1u);
    return 0u;
}

/* 2.3.0.24 0x608338 (terminal_action_content_sync) */
uint32_t audio_terminal_action_content_sync_608338(const void *payload, uint32_t length) {
    static const char function[] = "terminal_action_content_sync";
    static const char sync[] = "terminal rx content sync: session=%lu phase=%d(%s)";
    static const char sync_short[] = "[terminal.pb]terminal rx content sync: session=%lu phase=%d(%s)";
    static const char begin_rejected[] =
        "terminal content sync begin rejected: session=%lu current=%lu active=%u active_session=%lu";
    static const char begin_rejected_short[] =
        "[terminal.pb]terminal content sync begin rejected: session=%lu current=%lu active=%u active_session=%lu";
    static const char end_ignored[] = "terminal content sync end ignored: session=%lu sync already complete";
    static const char end_ignored_short[] =
        "[terminal.pb]terminal content sync end ignored: session=%lu sync already complete";
    static const char end_inactive[] = "terminal content sync end rejected: session=%lu current=%lu active=0";
    static const char end_inactive_short[] =
        "[terminal.pb]terminal content sync end rejected: session=%lu current=%lu active=0";
    static const char end_rejected[] = "terminal content sync end rejected: session=%lu active=%u active_session=%lu";
    static const char end_rejected_short[] =
        "[terminal.pb]terminal content sync end rejected: session=%lu active=%u active_session=%lu";
    static const char phase_rejected[] = "terminal content sync phase rejected: session=%lu phase=%d";
    static const char phase_rejected_short[] = "[terminal.pb]terminal content sync phase rejected: session=%lu phase=%d";
    const uint8_t *data = (const uint8_t *)payload;
    (void)length;
    if (data == 0)
        return UINT32_MAX;
    if (LOG_EXT())
        audio_log_extended(3u, module, path, function, 670u, sync, u32(data), data[4],
                           audio_terminal_sync_phase_name_606e34(data[4]));
    if (LOG_CMP())
        (void)compressed_log_output(0x0cc00000u, sync_short, sync_short, u32(data), data[4],
                                    audio_terminal_sync_phase_name_606e34(data[4]));
    uint32_t session = u32(data);
    if (data[4] == 1u) {
        if (session == 0u || audio_td_state[0xa258u] != 0u || session != TD_U32(0x9534u)) {
            if (LOG_EXT())
                audio_log_extended(1u, module, path, function, 680u, begin_rejected, session, TD_U32(0x9534u),
                                   audio_td_state[0xa258u] != 0u, TD_U32(0xa25cu));
            if (LOG_CMP())
                (void)compressed_log_output(0x05000000u, begin_rejected_short, begin_rejected_short, session,
                                            TD_U32(0x9534u), audio_td_state[0xa258u] != 0u, TD_U32(0xa25cu));
            return UINT32_MAX;
        }
        audio_td_session_ring_reset_603004(session);
        audio_terminal_output_tracking_word = osKernelGetTickCount();
        if (audio_terminal_output_tracking_word == 0u)
            audio_terminal_output_tracking_word = 1u;
        (void)audio_terminal_request_display(15u, audio_terminal_agent_text_token(4u, 0xffffu));
        return 0u;
    }
    if (data[4] == 2u) {
        if (audio_td_state[0xa258u] == 0u) {
            if (session == TD_U32(0x9534u)) {
                if (LOG_EXT())
                    audio_log_extended(2u, module, path, function, 696u, end_ignored, session);
                if (LOG_CMP())
                    (void)compressed_log_output(0x08400000u, end_ignored_short, end_ignored_short, session);
                return 0u;
            }
            if (LOG_EXT())
                audio_log_extended(1u, module, path, function, 701u, end_inactive, session, TD_U32(0x9534u));
            if (LOG_CMP())
                (void)compressed_log_output(0x04800000u, end_inactive_short, end_inactive_short, session,
                                            TD_U32(0x9534u));
            return UINT32_MAX;
        }
        if (session != TD_U32(0xa25cu)) {
            if (LOG_EXT())
                audio_log_extended(1u, module, path, function, 708u, end_rejected, session,
                                   audio_td_state[0xa258u] != 0u, TD_U32(0xa25cu));
            if (LOG_CMP())
                (void)compressed_log_output(0x04c00000u, end_rejected_short, end_rejected_short, session,
                                            audio_td_state[0xa258u] != 0u, TD_U32(0xa25cu));
            return UINT32_MAX;
        }
        audio_terminal_content_sync_complete_60201e(session);
        return 0u;
    }
    if (LOG_EXT())
        audio_log_extended(1u, module, path, function, 714u, phase_rejected, session, data[4]);
    if (LOG_CMP())
        (void)compressed_log_output(0x04800000u, phase_rejected_short, phase_rejected_short, session, data[4]);
    return UINT32_MAX;
}

/* Stock 0x608638 (terminal_action_agent_filter_sync) */
uint32_t audio_terminal_action_agent_filter_sync_608638(const void *payload, uint32_t length) {
    static const char function[] = "terminal_action_agent_filter_sync";
    static const char filter[] = "terminal rx agent filter sync: agent=%lu";
    static const char filter_short[] = "[terminal.pb]terminal rx agent filter sync: agent=%lu";
    const uint8_t *data = (const uint8_t *)payload;
    (void)length;
    if (data == 0)
        return UINT32_MAX;
    if (LOG_EXT())
        audio_log_extended(3u, module, path, function, 729u, filter, u32(data));
    if (LOG_CMP())
        (void)compressed_log_output(0x0c400000u, filter_short, filter_short, u32(data));
    TD_U32(0x9530u) = u32(data);
    if (audio_terminal_ui_mode == 11u)
        (void)audio_terminal_request_display(25u, 0u);
    return 0u;
}

#endif
