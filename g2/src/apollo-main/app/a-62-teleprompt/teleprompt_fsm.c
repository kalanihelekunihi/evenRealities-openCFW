/* Teleprompt FSM dispatcher and app-control actions, stock
 * D:\01_workspace\s200_ap510b_iar_git\app\gui\teleprompt\teleprompt_fsm.c.
 * Native 0x58c874..0x58cfff (the page_data, ai_sync, scroll_sync and
 * heartbeat actions at 0x58d000..0x58d40f are app/p-09-teleprompt);
 * literal pools 0x58d2d0..0x58d2f3 and 0x58d410..0x58d4af; action table
 * ROM 0x74ef4c; event-name table RAM 0x20003dc0 (.data).
 *
 * teleprompt_machine_handler_58c89e(event, data, len) logs the event and
 * runs action[event](ctrl, data, len); the actions post follow-up work to
 * the teleprompt controller (0x589b68) as (event, arg). */
#include <stddef.h>
#include "../../include/g2_fw_version.h"
#include <stdint.h>
#include "g2_teleprompt_page_data.h"

#define TELEPROMPT_EVENT_COUNT G2_FW_SINCE(2, 2, 9, 22, 11u, 10u) /* 2.2.9.22: + MODE_SWITCH_RSP */
#define DEVICE_ROLE_MASTER 1u
#define AUDIO_USER_TELEPROMPT 2u

enum {
    TELEPROMPT_UI_IDLE = 0u,
    TELEPROMPT_UI_MENU = 1u,
    TELEPROMPT_UI_MAIN = 2u,
};

/* Controller events (teleprompt_controller_post_589b68). */
enum {
    TELEPROMPT_CTRL_SHOW_MAIN = 2u,
    TELEPROMPT_CTRL_FILE_LIST = 3u,
    TELEPROMPT_CTRL_PAUSE = 7u,
    TELEPROMPT_CTRL_RESUME = 8u,
    TELEPROMPT_CTRL_EXIT = 10u,
};

/* Document parameters sent with APP_START (0x2c bytes). */
typedef struct {
    uint8_t mode;               /* +0x00 0 AI, 1 manual, 2 auto */
    uint8_t reserved_01[3];
    uint32_t start_page;        /* +0x04 */
    uint32_t start_line;        /* +0x08 */
    uint32_t total_pages;       /* +0x0c */
    uint32_t total_lines;       /* +0x10 */
    uint32_t display_width;     /* +0x14 px, default 567 */
    uint32_t scroll_interval_ms;/* +0x18 >= 800 */
    uint32_t countdown_seconds; /* +0x1c */
#if !G2_FW_AT_LEAST(2, 2, 9, 22)
    uint32_t use_audio;         /* +0x20 acquire the audio path (dropped in 2.2.9.22) */
#endif
    uint32_t display_lines;     /* +0x24 5..9 (2.2.9.22 +0x20) */
    uint8_t scroll_mode;        /* +0x28 0..2 (2.2.9.22 +0x24) */
    uint8_t reserved_29[3];
} g2_teleprompt_config_t;
_Static_assert(sizeof(g2_teleprompt_config_t) == G2_FW_SINCE(2, 2, 9, 22, 0x28, 0x2c), "stock config copy (2.2.9.22 0x5a5bb8: 0x28)");

/* Decoded APP_START control payload. */
typedef struct {
    uint8_t reserved_00;
    uint8_t has_config;         /* +0x01 */
    uint8_t reserved_02[2];
    g2_teleprompt_config_t config; /* +0x04 */
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    uint8_t field3;             /* +0x2c pb tag 3 (descriptor 0x7ad508); not read by the FSM */
#endif
} g2_teleprompt_app_start_t;

/* FSM control block (RAM 0x20109390, 0x44 bytes; cleared on APP_EXIT). */
typedef struct {
    uint8_t running;            /* +0x00 */
    uint8_t reserved_01[3];
    g2_teleprompt_config_t config; /* +0x04 */
    uint32_t ai_sync[3];        /* +0x30 page, line, char of the last AI sync */
    uint8_t reserved_3c;
    uint8_t jump_pending;       /* +0x3d */
    uint8_t reserved_3e[2];
    uint32_t jump_page;         /* +0x40 */
} g2_teleprompt_fsm_ctrl_t;
_Static_assert(offsetof(g2_teleprompt_fsm_ctrl_t, config.scroll_mode) == G2_FW_SINCE(2, 2, 9, 22, 0x28, 0x2c), "scroll_mode at +0x2c");
_Static_assert(offsetof(g2_teleprompt_fsm_ctrl_t, jump_page) == G2_FW_SINCE(2, 2, 9, 22, 0x3c, 0x40), "jump_page at +0x40 (2.2.9.22 jump_set 0x5a5954: +0x3c)");
_Static_assert(sizeof(g2_teleprompt_fsm_ctrl_t) == G2_FW_SINCE(2, 2, 9, 22, 0x40, 0x44), "stock memset size");

typedef int32_t (*teleprompt_action_t)(g2_teleprompt_fsm_ctrl_t *ctrl, const void *data, uint32_t len);

g2_teleprompt_fsm_ctrl_t g2_teleprompt_fsm_ctrl; /* RAM 0x20109390 */

extern uint8_t teleprompt_ui_state_get_5540b2(void);
extern const char *teleprompt_ui_state_name_5540bc(uint8_t state);
extern uint32_t teleprompt_controller_post_589b68(uint8_t event, uint32_t arg);
extern uint32_t display_driver_uled_mode_45a568(void);        /* device role, 1 = master */
extern uint32_t audio_system_alert_command_45a8ee(uint32_t target, uint32_t payload, uint32_t length, uint32_t value);
extern void audio_uart_ring_wear_persist_48eb32(uint32_t key, uint32_t length, const void *payload); /* event report */
extern int32_t AUDM_appAcquire(uint32_t user);                /* 0x54f380 */ extern uint32_t audio_terminal_reset_mode_notice_54f50e(uint32_t app); /* AUDM_appRelease */
extern void *aeabi_memset_43c0e4(void *dst, uint32_t len, int32_t value);
extern void *audio_queue_copy_bytes(void *dst, const void *src, uint32_t len); /* 0x439be4 memcpy */
extern uint32_t audio_log_flags(void); /* 0x43d0ce */
extern void audio_log_extended(uint8_t, const char *, const char *, const char *, uint32_t, const char *, ...); /* 0x43d574 */
extern uint32_t compress_log_output(uint32_t, const char *, const char *, ...); /* 0x43ce9e */

/* Actions in app/p-09-teleprompt (two-argument definitions; the third
 * register is ignored). */
extern int32_t teleprompt_action_page_data_58d000(g2_teleprompt_fsm_ctrl_t *ctrl, const void *page_data);
extern int32_t teleprompt_action_ai_sync_58d0d0(g2_teleprompt_fsm_ctrl_t *ctrl, const void *sync);
extern int32_t teleprompt_action_scroll_sync_58d228(g2_teleprompt_fsm_ctrl_t *ctrl, const void *sync);
extern int32_t teleprompt_action_heartbeat_58d2f4(g2_teleprompt_fsm_ctrl_t *ctrl, const void *hb);

int32_t teleprompt_action_app_start_58ca2a(g2_teleprompt_fsm_ctrl_t *ctrl, const void *data, uint32_t len);
int32_t teleprompt_action_app_pause_58ceb4(g2_teleprompt_fsm_ctrl_t *ctrl, const void *data, uint32_t len);
int32_t teleprompt_action_app_resume_58cec2(g2_teleprompt_fsm_ctrl_t *ctrl, const void *data, uint32_t len);
int32_t teleprompt_action_app_exit_58cf12(g2_teleprompt_fsm_ctrl_t *ctrl, const void *data, uint32_t len);
int32_t teleprompt_action_file_list_58cf50(g2_teleprompt_fsm_ctrl_t *ctrl, const void *data, uint32_t len);
#if G2_FW_AT_LEAST(2, 2, 9, 22)
int32_t teleprompt_action_mode_switch_rsp_5a66cc(g2_teleprompt_fsm_ctrl_t *ctrl, const void *data, uint32_t len);
#endif

#define P09_ACTION(fn) ((teleprompt_action_t)(void (*)(void))(fn))

static const teleprompt_action_t teleprompt_actions[TELEPROMPT_EVENT_COUNT] = { /* ROM 0x74ef4c */
    NULL,
    teleprompt_action_app_start_58ca2a,
    teleprompt_action_app_pause_58ceb4,
    teleprompt_action_app_resume_58cec2,
    teleprompt_action_app_exit_58cf12,
    teleprompt_action_file_list_58cf50,
    P09_ACTION(teleprompt_action_page_data_58d000),
    P09_ACTION(teleprompt_action_ai_sync_58d0d0),
    P09_ACTION(teleprompt_action_scroll_sync_58d228),
    P09_ACTION(teleprompt_action_heartbeat_58d2f4),
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    teleprompt_action_mode_switch_rsp_5a66cc, /* 2.2.9.22 table ROM 0x76a814 */
#endif
};

static const char ev_none[] = "TELEPROMPT_EVENT_NONE"; /* ROM 0x77c454 */
static const char ev_app_start[] = "TELEPROMPT_EVENT_APP_START"; /* ROM 0x772a5c */
static const char ev_app_pause[] = "TELEPROMPT_EVENT_APP_PAUSE"; /* ROM 0x772a78 */
static const char ev_app_resume[] = "TELEPROMPT_EVENT_APP_RESUME"; /* ROM 0x772a94 */
static const char ev_app_exit[] = "TELEPROMPT_EVENT_APP_EXIT"; /* ROM 0x772ab0 */
static const char ev_file_list[] = "TELEPROMPT_EVENT_FILE_LIST"; /* ROM 0x772acc */
static const char ev_page_data[] = "TELEPROMPT_EVENT_PAGE_DATA"; /* ROM 0x772ae8 */
static const char ev_ai_sync[] = "TELEPROMPT_EVENT_AI_SYNC"; /* ROM 0x772b04 */
static const char ev_scroll_sync[] = "TELEPROMPT_EVENT_SCROLL_SYNC"; /* ROM 0x765d30 */
static const char ev_heartbeat[] = "TELEPROMPT_EVENT_HEARTBEAT"; /* ROM 0x772b20 */
#if G2_FW_AT_LEAST(2, 2, 9, 22)
static const char ev_mode_switch_rsp[] = "TELEPROMPT_EVENT_MODE_SWITCH_RSP";
#endif

static const char *g2_teleprompt_event_names[TELEPROMPT_EVENT_COUNT] = { /* RAM 0x20003dc0 */
    ev_none, ev_app_start, ev_app_pause, ev_app_resume, ev_app_exit,
    ev_file_list, ev_page_data, ev_ai_sync, ev_scroll_sync, ev_heartbeat,
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    ev_mode_switch_rsp,
#endif
};

/* Two-word event reports sent to the phone (ROM 0x78eae4 / 0x78eaec). */
#define TELEPROMPT_REPORT_START_KEY 0x40101u
#define TELEPROMPT_REPORT_EXIT_KEY 0x40102u
static const uint32_t teleprompt_report_start[2] = { 3u, 2u }; /* ROM 0x78eae4 */
static const uint32_t teleprompt_report_exit[2] = { 3u, 2u };  /* ROM 0x78eaec */

static const char module_tag[] = "teleprompt.fsm"; /* ROM 0x789730 */
static const char source_file[] = G2_STOCK_ROOT "\\app\\gui\\teleprompt\\teleprompt_fsm.c"; /* ROM 0x6fd8ec */

static const char fn_handler[] = "teleprompt_machine_handler"; /* ROM 0x772b3c */
static const char ev_invalid[] = "event is invalid"; /* ROM 0x783e10 */
static const char ev_invalid_c[] = "[teleprompt.fsm]event is invalid"; /* ROM 0x75abfc */
static const char ev_recv[] = "recv event [%d|%s]"; /* ROM 0x783e24 */
static const char ev_recv_c[] = "[teleprompt.fsm]recv event [%d|%s]"; /* ROM 0x75ac20 */
static const char ev_no_action[] = "event[%d|%s] no match action"; /* ROM 0x765d50 */
static const char ev_no_action_c[] = "[teleprompt.fsm]event[%d|%s] no match action"; /* ROM 0x739104 */
static const char ev_failed[] = "action execution failed"; /* ROM 0x77c484 */
static const char ev_failed_c[] = "[teleprompt.fsm]action execution failed"; /* ROM 0x74ef24 */

static const char fn_app_start[] = "teleprompt_action_app_start"; /* ROM 0x772b58 */
static const char st_null[] = "ctrl is NULL"; /* ROM 0x789740 */
static const char st_null_c[] = "[teleprompt.fsm]ctrl is NULL"; /* ROM 0x765d70 */
#if G2_FW_AT_LEAST(2, 3, 2, 14)
static const char st_alloc_failed[] = "teleprompt startup: memory allocation failed"; /* 2.3.2.14 ROM 0x78bc54 */
static const char st_alloc_failed_c[] = "[teleprompt.fsm]teleprompt startup: memory allocation failed"; /* 2.3.2.14 ROM 0x759aec */
#endif
static const char st_running[] = "teleprompt already running (MAIN), treat duplicate START as success"; /* ROM 0x70676c */
static const char st_running_c[] = "[teleprompt.fsm]teleprompt already running (MAIN), treat duplicate START as success"; /* ROM 0x6ea27c */
static const char st_bad_state[] = "teleprompt ui state is invalid, no need to start: [%d|%s]"; /* ROM 0x7193f0 */
static const char st_bad_state_c[] = "[teleprompt.fsm]teleprompt ui state is invalid, no need to start: [%d|%s]"; /* ROM 0x6f67dc */
#if G2_FW_AT_LEAST(2, 2, 9, 22)
static const char st_config[] = "mode = %d, start_page = %d, start_line = %d,total_pages = %d, total_lines = %d, display_width = %d,scroll_interval_ms = %d, countdown_seconds = %d,display_lines = %d, scroll_mode = %d";
static const char st_config_c[] = "[teleprompt.fsm]mode = %d, start_page = %d, start_line = %d,total_pages = %d, total_lines = %d, display_width = %d,scroll_interval_ms = %d, countdown_seconds = %d,display_lines = %d, scroll_mode = %d";
#else
static const char st_config[] = "mode = %d, start_page = %d, start_line = %d,total_pages = %d, total_lines = %d, display_width = %d,scroll_interval_ms = %d, countdown_seconds = %d, use_audio = %d,display_lines = %d, scroll_mode = %d"; /* ROM 0x6d1540 */
static const char st_config_c[] = "[teleprompt.fsm]mode = %d, start_page = %d, start_line = %d,total_pages = %d, total_lines = %d, display_width = %d,scroll_interval_ms = %d, countdown_seconds = %d, use_audio = %d,display_lines = %d, scroll_mode = %d"; /* ROM 0x6d0d1c */
#endif
static const char st_mode[] = "mode is invalid, set to %d"; /* ROM 0x772b74 */
static const char st_mode_c[] = "[teleprompt.fsm]mode is invalid, set to %d"; /* ROM 0x744514 */
static const char st_page[] = "start_page_id is invalid, set to %d"; /* ROM 0x75ac44 */
static const char st_page_c[] = "[teleprompt.fsm]start_page_id is invalid, set to %d"; /* ROM 0x72e594 */
static const char st_line[] = "start_line_id is invalid, set to %d"; /* ROM 0x75ac68 */
static const char st_line_c[] = "[teleprompt.fsm]start_line_id is invalid, set to %d"; /* ROM 0x72e5c8 */
static const char st_width[] = "display_width is invalid, set to %d"; /* ROM 0x75ac8c */
static const char st_width_c[] = "[teleprompt.fsm]display_width is invalid, set to %d"; /* ROM 0x72e5fc */
static const char st_lines[] = "display_lines is invalid, set to %d"; /* ROM 0x75acb0 */
static const char st_lines_c[] = "[teleprompt.fsm]display_lines is invalid, set to %d"; /* ROM 0x72e630 */
static const char st_scroll[] = "scroll_mode is invalid, set to %d"; /* ROM 0x75acd4 */
static const char st_scroll_c[] = "[teleprompt.fsm]scroll_mode is invalid, set to %d"; /* ROM 0x72e664 */
static const char st_interval[] = "scroll_interval_ms is invalid, set to %d"; /* ROM 0x744540 */
static const char st_interval_c[] = "[teleprompt.fsm]scroll_interval_ms is invalid, set to %d"; /* ROM 0x71942c */
#if G2_FW_AT_LEAST(2, 2, 7, 14)
static const char st_total[] = "total_lines is invalid, set to %d"; /* 2.2.7.14 ROM 0x735f10 */
static const char st_total_c[] = "[teleprompt.fsm]total_lines is invalid, set to %d"; /* 2.2.7.14 ROM 0x735f00 */
static const char st_total_max[] = "total_lines too large, clamp to %d"; /* 2.2.7.14 ROM 0x735f44 */
static const char st_total_max_c[] = "[teleprompt.fsm]total_lines too large, clamp to %d"; /* 2.2.7.14 ROM 0x735f34 */
#endif

static const char fn_app_resume[] = "teleprompt_action_app_resume"; /* ROM 0x765d90 */
static const char resume_msg[] = "teleprompt_action_resume"; /* ROM 0x772b90 */
static const char resume_msg_c[] = "[teleprompt.fsm]teleprompt_action_resume"; /* ROM 0x74456c */

static const char fn_file_list[] = "teleprompt_action_file_list"; /* ROM 0x772bac */
static const char fl_null[] = "file_list is NULL"; /* ROM 0x783e38 */
static const char fl_null_c[] = "[teleprompt.fsm]file_list is NULL"; /* ROM 0x75acf8 */
#if G2_FW_AT_LEAST(2, 2, 9, 22)
static const char fl_count[] = "file_count=%d, has_menu_config=%d";
static const char fl_count_c[] = "[teleprompt.fsm]file_count=%d, has_menu_config=%d";
static const char fl_bad_mode[] = "ignore invalid file list menu mode=%d";
static const char fl_bad_mode_c[] = "[teleprompt.fsm]ignore invalid file list menu mode=%d";
static const char fn_mode_switch_rsp[] = "teleprompt_action_mode_switch_rsp";
static const char msr_null[] = "mode switch rsp is NULL";
static const char msr_null_c[] = "[teleprompt.fsm]mode switch rsp is NULL";
static const char msr_rsp[] = "mode switch response: err=%d";
static const char msr_rsp_c[] = "[teleprompt.fsm]mode switch response: err=%d";
#else
static const char fl_count[] = "file_count=%d"; /* ROM 0x789750 */
static const char fl_count_c[] = "[teleprompt.fsm]file_count=%d"; /* ROM 0x765db0 */
#endif

#define TP_LOG(level, fn, line, msg, cflags, cmsg, ...)                                      \
    do {                                                                                     \
        if (audio_log_flags() & 2u)                                                          \
            audio_log_extended((level), module_tag, source_file, (fn), (line), (msg), ##__VA_ARGS__); \
        if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))                            \
            (void)compress_log_output((cflags), (cmsg), (cmsg), ##__VA_ARGS__);              \
    } while (0)

void teleprompt_fsm_jump_set_58c874(uint32_t page)
{
    g2_teleprompt_fsm_ctrl.jump_pending = 1u;
    g2_teleprompt_fsm_ctrl.jump_page = page;
}

/* 2.2.9.22 0x5a5962: same code, fields at +0x39/+0x3c through the 0x28-byte config. */
void teleprompt_fsm_jump_clear_58c882(void)
{
    g2_teleprompt_fsm_ctrl.jump_pending = 0u;
    g2_teleprompt_fsm_ctrl.jump_page = 0u;
}

const char *teleprompt_event_name_58c892(uint8_t event)
{
    return g2_teleprompt_event_names[event];
}

/* 2.2.9.22 0x5a597e teleprompt_machine_handler: 11 events (MODE_SWITCH_RSP), log lines 0x63/0x67/0x6e/0x75. */
int32_t teleprompt_machine_handler_58c89e(uint8_t event, const void *data, uint32_t len)
{
    if (event >= TELEPROMPT_EVENT_COUNT) {
        TP_LOG(1u, fn_handler, G2_FW_SINCE(2, 3, 2, 14, 133u, G2_FW_SINCE(2, 2, 9, 22, 0x63u, G2_FW_SINCE(2, 2, 7, 14, 0x61u, 0x60u))), ev_invalid, 0x04000000u, ev_invalid_c);
        return -1;
    }
    if (audio_log_flags() & 2u)
        audio_log_extended(3u, module_tag, source_file, fn_handler, G2_FW_SINCE(2, 3, 2, 14, 137u, G2_FW_SINCE(2, 2, 9, 22, 103u, G2_FW_SINCE(2, 2, 7, 14, 101u, 100u))), ev_recv, event,
                           teleprompt_event_name_58c892(event));
    if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
        (void)compress_log_output(0x0c800000u, ev_recv_c, ev_recv_c, event, teleprompt_event_name_58c892(event));

    teleprompt_action_t action = teleprompt_actions[event];
    if (action == NULL) {
        if (audio_log_flags() & 2u)
            audio_log_extended(2u, module_tag, source_file, fn_handler, G2_FW_SINCE(2, 3, 2, 14, 144u, G2_FW_SINCE(2, 2, 9, 22, 0x6eu, G2_FW_SINCE(2, 2, 7, 14, 0x6cu, 0x6bu))), ev_no_action, event,
                               teleprompt_event_name_58c892(event));
        if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
            (void)compress_log_output(0x08800000u, ev_no_action_c, ev_no_action_c, event,
                                      teleprompt_event_name_58c892(event));
        return -1;
    }
    int32_t ret = action(&g2_teleprompt_fsm_ctrl, data, len);
    if (ret != 0)
        TP_LOG(2u, fn_handler, G2_FW_SINCE(2, 3, 2, 14, 151u, G2_FW_SINCE(2, 2, 9, 22, 0x75u, G2_FW_SINCE(2, 2, 7, 14, 0x73u, 0x72u))), ev_failed, 0x08000000u, ev_failed_c);
    return ret;
}

/* Starts the session from idle (report + system alert on the master arm) or
 * from the file menu (show the main page), copies and sanitises the
 * document parameters. A START while already on the main page succeeds.
 * 2.2.7.14 (0x592a2a..0x592f6c): start_line must be < 10, and total_lines is
 * forced to total_pages * 10 when 0 or larger, then clamped to 0xffff. */
int32_t teleprompt_action_app_start_58ca2a(g2_teleprompt_fsm_ctrl_t *ctrl, const void *data, uint32_t len)
{
    const g2_teleprompt_app_start_t *start = data;
    (void)len;

    if (start == NULL) {
        TP_LOG(1u, fn_app_start, G2_FW_SINCE(2, 3, 2, 14, 170u, G2_FW_SINCE(2, 2, 9, 22, 0x88u, G2_FW_SINCE(2, 2, 7, 14, 0x86u, 0x85u))), st_null, 0x04000000u, st_null_c);
        return -1;
    }

    uint8_t state = teleprompt_ui_state_get_5540b2();
#if G2_FW_AT_LEAST(2, 3, 2, 14)
    /* 2.3.2.14 0x5b1996..0x5b1a04: starting from idle or the file menu allocates the line cache and
     * the file list; on failure both are released and the start fails (line 181). */
    if (state == TELEPROMPT_UI_IDLE || state == TELEPROMPT_UI_MENU) {
        if (teleprompt_line_cache_alloc() == 0u || teleprompt_file_list_alloc() == 0u) {
            teleprompt_line_cache_free();
            teleprompt_file_list_free();
            TP_LOG(1u, fn_app_start, 181u, st_alloc_failed, 0x04000000u, st_alloc_failed_c);
            return -1;
        }
    }
#endif
    if (state == TELEPROMPT_UI_IDLE) {
        if (display_driver_uled_mode_45a568() == DEVICE_ROLE_MASTER) {
            uint32_t report[2] = { teleprompt_report_start[0], teleprompt_report_start[1] };
            audio_uart_ring_wear_persist_48eb32(TELEPROMPT_REPORT_START_KEY, 2u, report);
        }
        if (display_driver_uled_mode_45a568() == DEVICE_ROLE_MASTER)
            (void)audio_system_alert_command_45a8ee(6u, 0u, 0u, 500u);
    } else if (state == TELEPROMPT_UI_MENU) {
        (void)teleprompt_controller_post_589b68(TELEPROMPT_CTRL_SHOW_MAIN, 0u);
    } else if (state == TELEPROMPT_UI_MAIN) {
        TP_LOG(2u, fn_app_start, G2_FW_SINCE(2, 3, 2, 14, 197u, G2_FW_SINCE(2, 2, 9, 22, 0x99u, G2_FW_SINCE(2, 2, 7, 14, 0x97u, 0x96u))), st_running, 0x08000000u, st_running_c);
        return 0;
    } else {
        if (audio_log_flags() & 2u)
            audio_log_extended(1u, module_tag, source_file, fn_app_start, G2_FW_SINCE(2, 3, 2, 14, 200u, G2_FW_SINCE(2, 2, 9, 22, 0x9cu, G2_FW_SINCE(2, 2, 7, 14, 0x9au, 0x99u))), st_bad_state, state,
                               teleprompt_ui_state_name_5540bc(state));
        if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
            (void)compress_log_output(0x04800000u, st_bad_state_c, st_bad_state_c, state,
                                      teleprompt_ui_state_name_5540bc(state));
        return -1;
    }

    ctrl->running = 1u;
    teleprompt_fsm_jump_clear_58c882();

    g2_teleprompt_config_t *cfg = &ctrl->config;
    if (start != NULL && start->has_config != 0u) {
        (void)audio_queue_copy_bytes(cfg, &start->config, sizeof *cfg);
#if G2_FW_AT_LEAST(2, 2, 9, 22)
        /* 2.2.9.22 0x5a5bc4..0x5a5c58: ten arguments, count 10 in the compressed header. */
        if (audio_log_flags() & 2u)
            audio_log_extended(3u, module_tag, source_file, fn_app_start, G2_FW_SINCE(2, 3, 2, 14, 217u, 0xadu), st_config, cfg->mode,
                               cfg->start_page, cfg->start_line, cfg->total_pages, cfg->total_lines,
                               cfg->display_width, cfg->scroll_interval_ms, cfg->countdown_seconds,
                               cfg->display_lines, cfg->scroll_mode);
        if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
            (void)compress_log_output(0x0e800000u, st_config_c,
                                      st_config_c, cfg->mode, cfg->start_page, cfg->start_line,
                                      cfg->total_pages, cfg->total_lines, cfg->display_width,
                                      cfg->scroll_interval_ms, cfg->countdown_seconds,
                                      cfg->display_lines, cfg->scroll_mode);
#else
        if (audio_log_flags() & 2u)
            audio_log_extended(3u, module_tag, source_file, fn_app_start, G2_FW_SINCE(2, 2, 7, 14, 0xabu, 0xaau), st_config, cfg->mode,
                               cfg->start_page, cfg->start_line, cfg->total_pages, cfg->total_lines,
                               cfg->display_width, cfg->scroll_interval_ms, cfg->countdown_seconds,
                               cfg->use_audio, cfg->display_lines, cfg->scroll_mode);
        /* Eleven arguments overflow the log macro's 4-bit count field; stock
         * encodes the last argument (scroll_mode & 0xf) as the count. */
        if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
            (void)compress_log_output(((uint32_t)(cfg->scroll_mode & 0xfu) << 22) | 0x0c000000u, st_config_c,
                                      st_config_c, cfg->mode, cfg->start_page, cfg->start_line,
                                      cfg->total_pages, cfg->total_lines, cfg->display_width,
                                      cfg->scroll_interval_ms, cfg->countdown_seconds, cfg->use_audio,
                                      cfg->display_lines, cfg->scroll_mode);
#endif
    }

    if (cfg->mode > 2u) {
        cfg->mode = 1u;
        TP_LOG(2u, fn_app_start, G2_FW_SINCE(2, 3, 2, 14, 223u, G2_FW_SINCE(2, 2, 9, 22, 0xb3u, G2_FW_SINCE(2, 2, 7, 14, 0xb1u, 0xb0u))), st_mode, 0x08400000u, st_mode_c, cfg->mode);
    }
    if (cfg->start_page > cfg->total_pages - 1u) {
        cfg->start_page = 0u;
        TP_LOG(2u, fn_app_start, G2_FW_SINCE(2, 3, 2, 14, 228u, G2_FW_SINCE(2, 2, 9, 22, 0xb8u, G2_FW_SINCE(2, 2, 7, 14, 0xb6u, 0xb5u))), st_page, 0x08400000u, st_page_c, cfg->start_page);
    }
    if (cfg->start_line > G2_FW_SINCE(2, 2, 7, 14, 9u, 30u)) {
        cfg->start_line = 0u;
        TP_LOG(2u, fn_app_start, G2_FW_SINCE(2, 3, 2, 14, 233u, G2_FW_SINCE(2, 2, 9, 22, 0xbdu, G2_FW_SINCE(2, 2, 7, 14, 0xbbu, 0xbau))), st_line, 0x08400000u, st_line_c, cfg->start_line);
    }
#if G2_FW_AT_LEAST(2, 2, 7, 14)
    if (cfg->total_lines == 0u || cfg->total_pages * 10u < cfg->total_lines) {
        cfg->total_lines = cfg->total_pages * 10u;
        TP_LOG(2u, fn_app_start, G2_FW_SINCE(2, 3, 2, 14, 240u, G2_FW_SINCE(2, 2, 9, 22, 0xc4u, 0xc2u)), st_total, 0x08400000u, st_total_c, cfg->total_lines);
    }
    if (cfg->total_lines > 0xffffu) {
        cfg->total_lines = 0xffffu;
        TP_LOG(2u, fn_app_start, G2_FW_SINCE(2, 3, 2, 14, 244u, G2_FW_SINCE(2, 2, 9, 22, 0xc8u, 0xc6u)), st_total_max, 0x08400000u, st_total_max_c, cfg->total_lines);
    }
#endif
    if (cfg->display_width == 0u) {
        cfg->display_width = 567u;
        TP_LOG(2u, fn_app_start, G2_FW_SINCE(2, 3, 2, 14, 249u, G2_FW_SINCE(2, 2, 9, 22, 0xcdu, G2_FW_SINCE(2, 2, 7, 14, 0xcbu, 0xbfu))), st_width, 0x08400000u, st_width_c, cfg->display_width);
    }
    if (cfg->display_lines - 5u > 4u) {
        cfg->display_lines = 5u;
        TP_LOG(2u, fn_app_start, G2_FW_SINCE(2, 3, 2, 14, 255u, G2_FW_SINCE(2, 2, 9, 22, 0xd3u, G2_FW_SINCE(2, 2, 7, 14, 0xd1u, 0xc5u))), st_lines, 0x08400000u, st_lines_c, cfg->display_lines);
    }
    if (cfg->scroll_mode > 2u) {
        cfg->scroll_mode = 0u;
        TP_LOG(2u, fn_app_start, G2_FW_SINCE(2, 3, 2, 14, 261u, G2_FW_SINCE(2, 2, 9, 22, 0xd9u, G2_FW_SINCE(2, 2, 7, 14, 0xd7u, 0xcbu))), st_scroll, 0x08400000u, st_scroll_c, cfg->scroll_mode);
    }
    if (cfg->scroll_interval_ms < 800u) {
        cfg->scroll_interval_ms = 800u;
        TP_LOG(2u, fn_app_start, G2_FW_SINCE(2, 3, 2, 14, 266u, G2_FW_SINCE(2, 2, 9, 22, 0xdeu, G2_FW_SINCE(2, 2, 7, 14, 0xdcu, 0xd0u))), st_interval, 0x08400000u, st_interval_c, cfg->scroll_interval_ms);
    }
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    /* 2.2.9.22 0x5a5f62: AI mode takes the audio path, every other mode releases it. */
    if (cfg->mode == 0u)
        (void)AUDM_appAcquire(AUDIO_USER_TELEPROMPT);
    else
        (void)audio_terminal_reset_mode_notice_54f50e(AUDIO_USER_TELEPROMPT);
#else
    if (cfg->use_audio != 0u)
        (void)AUDM_appAcquire(AUDIO_USER_TELEPROMPT);
#endif
    return 0;
}

int32_t teleprompt_action_app_pause_58ceb4(g2_teleprompt_fsm_ctrl_t *ctrl, const void *data, uint32_t len)
{
    (void)ctrl;
    (void)data;
    (void)len;
    (void)teleprompt_controller_post_589b68(TELEPROMPT_CTRL_PAUSE, 0u);
    return 0;
}

int32_t teleprompt_action_app_resume_58cec2(g2_teleprompt_fsm_ctrl_t *ctrl, const void *data, uint32_t len)
{
    (void)ctrl;
    (void)data;
    (void)len;
    TP_LOG(4u, fn_app_resume, G2_FW_SINCE(2, 3, 2, 14, 300u, G2_FW_SINCE(2, 2, 9, 22, 0x100u, G2_FW_SINCE(2, 2, 7, 14, 0xfbu, 0xefu))), resume_msg, 0x10000000u, resume_msg_c);
    (void)teleprompt_controller_post_589b68(TELEPROMPT_CTRL_RESUME, 0u);
    return 0;
}

#if G2_FW_AT_LEAST(2, 2, 9, 22)
static const char fn_app_exit[] = "teleprompt_action_app_exit"; /* 922 ROM 0x79b288 */
static const char exit_err[] = "teleprompt app close, errCode: %d"; /* 922 ROM 0x7824cc */
static const char exit_err_c[] = "[teleprompt.fsm]teleprompt app close, errCode: %d"; /* 922 ROM 0x7528f4 */
#endif
/* 2.2.9.22 teleprompt_action_app_exit 0x5a609e (functions.tsv pairs it as FUN_00593008): logs the
 * exit message's errCode byte (+0x2c, line 277) and passes it with the exit request. */
int32_t teleprompt_action_app_exit_58cf12(g2_teleprompt_fsm_ctrl_t *ctrl, const void *data, uint32_t len)
{
    (void)ctrl;
    (void)data;
    (void)len;
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    uint32_t err = data != NULL ? ((const uint8_t *)data)[0x2c] : 0u;
    TP_LOG(3u, fn_app_exit, G2_FW_SINCE(2, 3, 2, 14, 321u, 0x115u), exit_err, 0x0c400000u, exit_err_c, err);
#endif
    (void)aeabi_memset_43c0e4(&g2_teleprompt_fsm_ctrl, sizeof g2_teleprompt_fsm_ctrl, 0);
    if (display_driver_uled_mode_45a568() == DEVICE_ROLE_MASTER) {
        uint32_t report[2] = { teleprompt_report_exit[0], teleprompt_report_exit[1] };
        audio_uart_ring_wear_persist_48eb32(TELEPROMPT_REPORT_EXIT_KEY, 2u, report);
    }
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    (void)teleprompt_controller_post_589b68(TELEPROMPT_CTRL_EXIT, err);
#else
    (void)teleprompt_controller_post_589b68(TELEPROMPT_CTRL_EXIT, 0u);
#endif
    return 0;
}

/* 2.2.7.14 0x593008..0x5930b0 (log lines only; functions.tsv's 0x593056 start is mid-function). */
int32_t teleprompt_action_file_list_58cf50(g2_teleprompt_fsm_ctrl_t *ctrl, const void *data, uint32_t len)
{
    (void)ctrl;
    (void)len;
    if (data == NULL) {
        TP_LOG(1u, fn_file_list, G2_FW_SINCE(2, 3, 2, 14, 340u, G2_FW_SINCE(2, 2, 9, 22, 0x128u, G2_FW_SINCE(2, 2, 7, 14, 0x11bu, 0x10fu))), fl_null, 0x04000000u, fl_null_c);
        return -1;
    }
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    /* 2.2.9.22 0x5a612c: the list carries an optional menu config (has @0xf52, mode @0xf53);
     * while no session runs it presets the document mode. */
    const uint8_t *fl = data;
    if (audio_log_flags() & 2u)
        audio_log_extended(3u, module_tag, source_file, fn_file_list, G2_FW_SINCE(2, 3, 2, 14, 344u, 0x12cu), fl_count, *(const uint16_t *)data,
                           fl[0xf52]);
    if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
        (void)compress_log_output(0x0c800000u, fl_count_c, fl_count_c, *(const uint16_t *)data, fl[0xf52]);
    if (ctrl->running == 0u && fl[0xf52] != 0u) {
        uint8_t mode = fl[0xf53];
        if (mode < 3u)
            ctrl->config.mode = mode;
        else
            TP_LOG(2u, fn_file_list, 0x135u, fl_bad_mode, 0x08400000u, fl_bad_mode_c, mode);
    }
#else
    uint32_t count = *(const uint16_t *)data;
    TP_LOG(3u, fn_file_list, G2_FW_SINCE(2, 2, 7, 14, 0x11fu, 0x113u), fl_count, 0x0c400000u, fl_count_c, count);
#endif
#if G2_FW_AT_LEAST(2, 3, 2, 14)
    /* 2.3.2.14 0x5b20cc: fails when the list is not allocated. */
    if (teleprompt_file_list_update(data) == 0u)
        return -1;
#else
    teleprompt_file_list_update(data);
#endif
    (void)teleprompt_controller_post_589b68(TELEPROMPT_CTRL_FILE_LIST, 0u);
    return 0;
}

#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* 2.2.9.22 0x5a66cc (new): phone's answer to a mode switch (command 0xa9 -> event 10, one byte
 * err). Posts controller/UI event 18 (TELEPROMPT_UI_EVENT_MODE_APPLIED) on err == 0, else 19
 * (MODE_FAILED). */
#define TELEPROMPT_CTRL_MODE_APPLIED 18u
#define TELEPROMPT_CTRL_MODE_FAILED 19u
int32_t teleprompt_action_mode_switch_rsp_5a66cc(g2_teleprompt_fsm_ctrl_t *ctrl, const void *data, uint32_t len)
{
    const uint8_t *rsp = data;
    (void)ctrl;
    (void)len;
    if (rsp == NULL) {
        TP_LOG(1u, fn_mode_switch_rsp, G2_FW_SINCE(2, 3, 2, 14, 512u, 0x1c4u), msr_null, 0x04000000u, msr_null_c);
        return -1;
    }
    uint8_t ok = rsp[0] == 0u ? 1u : 0u;
    TP_LOG(3u, fn_mode_switch_rsp, G2_FW_SINCE(2, 3, 2, 14, 517u, 0x1c9u), msr_rsp, 0x0c400000u, msr_rsp_c, rsp[0]);
    (void)teleprompt_controller_post_589b68(ok != 0u ? TELEPROMPT_CTRL_MODE_APPLIED : TELEPROMPT_CTRL_MODE_FAILED, 0u);
    return 0;
}
#endif
