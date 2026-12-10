/* Teleprompt application controller, stock
 * D:\01_workspace\s200_ap510b_iar_git\app\gui\teleprompt\teleprompt.c
 * (path ROM 0x70665c, module tag "teleprompt" ROM 0x78c4d0).
 * Native 0x5899a4..0x58a30b; literal pool 0x58a30c..0x58a3fb.
 *
 * Registry entry 31 (ROM 0x6a46a0, app 6) points its data callback at
 * Teleprompt_common_data_handler (0x589fe6) and its UI callback at
 * Teleprompt_ui_event_handler (0x58a130); both run under the "teleprompt
 * action" mutex (RAM 0x20074a68, created with the priority-inherit attributes
 * at ROM 0x7896e0). Received frames are decoded by pb_service_teleprompt.c,
 * dispatched by command_id to the teleprompt FSM (teleprompt_fsm.c,
 * teleprompt_machine_handler 0x58c89e) and answered with a common response
 * (status 0 ok / 1 error; duplicates are acknowledged as ok). The UI is
 * driven through 8-byte {event, value} display requests to app 6
 * (teleprompt_request_display). While the page is in front, a 20 s phone
 * heartbeat watchdog closes it. */
#include <stdint.h>
#include "../../include/g2_fw_version.h"
#include <stddef.h>

#define WAIT_FOREVER 0xffffffffu

#define TP_APP_ID                 6u
#define TP_HEARTBEAT_TIMEOUT_MS   20000u
#define TP_EXIT_RECORD_KEY        0x40102u
#define TP_DURATION_RECORD_KEY    0x40103u
#define TP_RX_MSG_SIZE            0xf58u
#define TP_RX_DUPLICATE           0x0du
#define TP_UI_STATE_3             3u

/* teleprompt_request_display events (UI FSM events, see teleprompt_ui.c). */
enum {
    TP_REQ_EXIT = 0x09u,
    TP_REQ_ELAPSED = G2_FW_SINCE(2, 2, 7, 14, 0x10u, 0x12u), /* UPDATE_ELAPSED_TIME: stock cmp #18 at 2.2.6.10 0x589b90; #16 at 2.2.7.14 0x58f3fc, 2.2.8.4 0x58f434, 2.2.9.22 0x5a1808 (UI posts 16: 7.14 0x55a32a, 8.4 0x55a34e) */
};

/* UI events of the registry UI callback. */
enum {
    TP_UI_EVT_STARTUP = 2u,
    TP_UI_EVT_REQUEST = 3u,
    TP_UI_EVT_TICK = 4u,
    TP_UI_EVT_EXIT = 5u,
};

/* Input codes of the page event handler. */
enum {
    TP_INPUT_CLICK = 0x0au,
    TP_INPUT_FOREGROUND_COVERED = 0x42u,
    TP_INPUT_FOREGROUND_RESTORED = 0x43u,
    TP_INPUT_SCROLL_UP = 0x44u,
    TP_INPUT_SCROLL_DOWN = 0x45u,
    TP_INPUT_CLOSE = 0x48u,
    TP_INPUT_SCROLL_STOP = 0x4au,
    TP_INPUT_SYSTEM_EXIT = 0x4fu,
};

/* Teleprompt FSM control block (RAM 0x20109390, cleared as 0x44 bytes on exit). */
typedef struct {
    uint8_t state;              /* +0x00 0 idle, 1 running (app connected) */
    uint8_t reserved_01[G2_FW_SINCE(2, 2, 9, 22, 0x37, 0x3b)];
    uint8_t page_covered;       /* +0x3c another page is in front, heartbeat paused (2.2.9.22 +0x38) */
    uint8_t reserved_3d[7];
} g2_teleprompt_fsm_ctrl_t;
_Static_assert(offsetof(g2_teleprompt_fsm_ctrl_t, page_covered) == G2_FW_SINCE(2, 2, 9, 22, 0x38, 0x3c), "covered at +0x3c");
_Static_assert(sizeof(g2_teleprompt_fsm_ctrl_t) == G2_FW_SINCE(2, 2, 9, 22, 0x40, 0x44), "stock memset size (2.2.9.22 0x5a1f92: 0x40)");

/* Display request to app 6 (8 bytes). */
typedef struct {
    uint8_t event;
    uint8_t reserved_01[3];
    uint32_t value;
} g2_teleprompt_request_t;
_Static_assert(sizeof(g2_teleprompt_request_t) == 8u, "stock record is 8 bytes");

/* Usage record {app, value}. */
typedef struct {
    uint32_t app;
    uint32_t value;
} g2_teleprompt_usage_record_t;

/* Registry context of entry 31 (RAM 0x20003da4). */
typedef struct {
    uint32_t reserved_00;
    void *root;                 /* +0x04 page root after startup */
} g2_teleprompt_registry_ctx_t;

extern void *g2_teleprompt_action_mutex_20074a68;               /* RAM 0x20074a68 */
extern uint32_t g2_teleprompt_heartbeat_tick_20074a64;          /* RAM 0x20074a64 */
extern uint32_t g2_teleprompt_start_tick_20074a60;              /* RAM 0x20074a60 */
extern void *g2_teleprompt_root_20074a7c;                       /* RAM 0x20074a7c */
extern uint8_t g2_teleprompt_rx_result_2010938c;                /* RAM 0x2010938c */
extern uint8_t g2_teleprompt_pb_rx_msg_20060154[TP_RX_MSG_SIZE]; /* RAM 0x20060154 */
extern g2_teleprompt_fsm_ctrl_t g2_teleprompt_fsm_ctrl;         /* RAM 0x20109390 */
extern g2_teleprompt_registry_ctx_t audio_uart_registry_context_20003da4; /* RAM 0x20003da4 */
extern const uint8_t g2_teleprompt_action_mutex_attr_7896e0[];  /* ROM 0x7896e0 osMutexAttr_t */

extern uint32_t audio_log_flags(void);                                          /* 0x43d0ce */
extern void audio_log_extended(uint8_t, const char *, const char *, const char *, uint32_t,
                               const char *, ...);                              /* 0x43d574 */
extern uint32_t compress_log_output(uint32_t, const char *, const char *, ...); /* 0x43ce9e */
extern void *aeabi_memset_43c0e4(void *dst, uint32_t len, int32_t value);      /* 0x43c0e4 */
extern void *audio_queue_copy_bytes(void *dst, const void *src, uint32_t len);  /* memcpy 0x439be4 */
extern void *osMutexNew(const void *attr);                                      /* 0x44971c */
extern int32_t osMutexAcquire(void *mutex, uint32_t timeout);                   /* 0x4497b6 */
extern int32_t osMutexRelease(void *mutex);                                     /* 0x44981c */
extern uint32_t osKernelGetTickCount(void);                                     /* 0x4490cc */
extern uint8_t audio_uart_device_role_get(void);                                /* 0x45a568, 1 = master */
extern uint32_t audio_quicklist_refresh_enabled_4434d0(uint32_t app);
extern uint32_t audio_uart_master_display_refresh(uint32_t app, const void *data, uint16_t len,
                                                  uint32_t flags);              /* 0x464bb2 */
extern void audio_uart_ring_wear_persist_48eb32(uint32_t key, uint32_t length, const void *payload);
extern void audio_uart_display_audio_reset_441488(void *obj, uint32_t opa, uint32_t sel); /* style opa */
extern void ble_state_skip_manual_start(uint8_t value);                         /* 0x478110 */
extern void audio_ble_param_reset_delayed_event(uint32_t delay);                /* ble_param_reset_delayed_event 0x478252 */
extern uint32_t audio_terminal_reset_mode_notice_54f50e(uint32_t app);          /* AUDM_appRelease */
extern void teleprompt_file_list_reset(void);                                   /* 0x58bd74 */
#if G2_FW_AT_LEAST(2, 2, 7, 14)
extern void teleprompt_line_cache_deinit(void);                                /* 2.2.7.14 0x591d8c */
#else
extern void teleprompt_page_data_deinit(void);                                  /* 0x58b370 */
#endif
extern uint8_t teleprompt_ui_state_get_5540b2(void);
extern const char *teleprompt_ui_event_name_5540d6(uint8_t event);
extern void teleprompt_ui_fsm_handler_554170(uint8_t event, uint32_t arg);
extern void teleprompt_ui_init_55448e(void *parent);
extern void teleprompt_ui_deinit_55462e(void);
extern void teleprompt_ui_elapsed_time_update_55468c(void);
extern void teleprompt_ui_input_handler_555178(uint32_t code, const uint8_t *event);
extern void teleprompt_ui_pause_hint_show_556ad4(void);
extern void teleprompt_ui_pause_hint_hide_556b00(void);
#if G2_FW_AT_LEAST(2, 3, 2, 14)
extern uint8_t teleprompt_line_cache_alloc(void); /* 2.3.2.14 0x5b6d70 */
extern void teleprompt_line_cache_free(void);     /* 2.3.2.14 0x5b6e7c */
extern uint8_t teleprompt_file_list_alloc(void);  /* 2.3.2.14 0x5b5754 */
extern void teleprompt_file_list_free(void);      /* 2.3.2.14 0x5b57d0 */
extern int32_t audio_system_alert_close_464c36(uint32_t application_id, uint32_t payload, uint32_t length,
                                               uint32_t context); /* RequestDisplayStop, 2.3.2.14 0x46a1be */
/* Only the UI state byte of the teleprompt UI window (2.3.2.14 RAM 0x20071adc +0x1ac). */
typedef struct {
    uint8_t reserved_000[0x1ac];
    uint8_t state; /* +0x1ac */
} g2_teleprompt_ui_state_view_t;
extern g2_teleprompt_ui_state_view_t g2_teleprompt_ui_window;
#endif
extern void teleprompt_timer_mgr_process_auto_reflash_58922c(void);
extern int32_t teleprompt_machine_handler_58c89e(uint8_t event, const void *data, uint32_t len);
extern uint32_t APP_PbRxTelepromptFrameDataProcess(const uint8_t *data, uint16_t len, void *msg); /* 0x5885b4 */
extern uint32_t APP_PbTelepromptTxEncodeCommResp(uint8_t magic, const uint8_t *status);           /* 0x588792 */
extern uint32_t APP_PbTxEncodeStatusNotify(const uint16_t *status);                               /* 0x58887a */

static const char module_tag[] = "teleprompt"; /* ROM 0x78c4d0 */
static const char source_file[] = G2_STOCK_ROOT "\\app\\gui\\teleprompt\\teleprompt.c"; /* ROM 0x70665c */

static const char fn_mutex_init[] = "teleprompt_action_mutex_init_internal"; /* ROM 0x74eed4 */
static const char fn_lock[] = "teleprompt_action_lock"; /* ROM 0x77c2bc */
static const char fn_unlock[] = "teleprompt_action_unlock"; /* ROM 0x77297c */
static const char fn_request_display[] = "teleprompt_request_display"; /* ROM 0x772998 */
static const char fn_heartbeat[] = "teleprompt_heartbeat_check"; /* ROM 0x7729b4 */
static const char fn_data_recv[] = "teleprompt_data_recv_handler"; /* ROM 0x765c70 */
static const char fn_page_event[] = "teleprompt_page_event_handler"; /* ROM 0x765cb0 */
static const char fn_common_data[] = "Teleprompt_common_data_handler"; /* ROM 0x765cf0 */
static const char fn_ui_event[] = "Teleprompt_ui_event_handler"; /* ROM 0x7729d0 */

static const char msg_mutex_failed[] = "Failed to create teleprompt action mutex"; /* ROM 0x7444bc */
static const char msg_mutex_failed_s[] = "[teleprompt]Failed to create teleprompt action mutex"; /* ROM 0x723c78 */
static const char msg_mutex_created[] = "Teleprompt action mutex created successfully with priority inherit"; /* ROM 0x7066a0 */
static const char msg_mutex_created_s[] = "[teleprompt]Teleprompt action mutex created successfully with priority inherit"; /* ROM 0x6f0038 */
static const char msg_lock_init_failed[] = "Failed to initialize teleprompt action mutex"; /* ROM 0x739044 */
static const char msg_lock_init_failed_s[] = "[teleprompt]Failed to initialize teleprompt action mutex"; /* ROM 0x719378 */
static const char msg_acquire_failed[] = "Failed to acquire teleprompt action mutex, status: %d"; /* ROM 0x723cb0 */
static const char msg_acquire_failed_s[] = "[teleprompt]Failed to acquire teleprompt action mutex, status: %d"; /* ROM 0x7066e4 */
static const char msg_release_failed[] = "Failed to release teleprompt action mutex, status: %d"; /* ROM 0x723ce8 */
static const char msg_release_failed_s[] = "[teleprompt]Failed to release teleprompt action mutex, status: %d"; /* ROM 0x706728 */
static const char msg_request[] = "teleprompt request reflash, event: %d|%s, value: %d"; /* ROM 0x72e4c4 */
static const char msg_request_s[] = "[teleprompt]teleprompt request reflash, event: %d|%s, value: %d"; /* ROM 0x70fba4 */
static const char msg_not_running[] = "teleprompt is not running, ignore reflash request"; /* ROM 0x72e4f8 */
static const char msg_not_running_s[] = "[teleprompt]teleprompt is not running, ignore reflash request"; /* ROM 0x70fbe4 */
static const char msg_heartbeat_timeout[] = "Heartbeat timeout! Time diff: %u ms, timeout: %u ms"; /* ROM 0x72e52c */
static const char msg_heartbeat_timeout_s[] = "[teleprompt]Heartbeat timeout! Time diff: %u ms, timeout: %u ms"; /* ROM 0x70fc24 */
static const char msg_unknown_ctrl[] = "unknown ctrl cmd=%d"; /* ROM 0x783d98 */
static const char msg_unknown_ctrl_s[] = "[teleprompt]unknown ctrl cmd=%d"; /* ROM 0x765c90 */
static const char msg_unknown_command[] = "unknown command id=%d"; /* ROM 0x77c2d4 */
static const char msg_unknown_command_s[] = "[teleprompt]unknown command id=%d"; /* ROM 0x75ab6c */
static const char msg_foreground[] = "foregroundID = %d"; /* ROM 0x783dac */
static const char msg_foreground_s[] = "[teleprompt]foregroundID = %d"; /* ROM 0x765cd0 */
static const char msg_duplicate[] = "teleprompt duplicate packet, ignore and send success response"; /* ROM 0x70fc64 */
static const char msg_duplicate_s[] = "[teleprompt]teleprompt duplicate packet, ignore and send success response"; /* ROM 0x6f6790 */
static const char msg_rx_error[] = "teleprompt error: %d, send error response"; /* ROM 0x7444e8 */
static const char msg_rx_error_s[] = "[teleprompt]teleprompt error: %d, send error response"; /* ROM 0x723d20 */
static const char msg_recv_failed[] = "teleprompt data recv handler failed, ret: %d"; /* ROM 0x739074 */
static const char msg_recv_failed_s[] = "[teleprompt]teleprompt data recv handler failed, ret: %d"; /* ROM 0x7193b4 */
static const char msg_startup[] = "Teleprompt display startup"; /* ROM 0x7729ec */
static const char msg_startup_s[] = "[teleprompt]Teleprompt display startup"; /* ROM 0x74eefc */
#if G2_FW_AT_LEAST(2, 3, 2, 14)
static const char msg_alloc_failed[] = "Teleprompt display startup: memory allocation failed"; /* 2.3.2.14 ROM 0x772848 */
static const char msg_alloc_failed_s[] = "[teleprompt]Teleprompt display startup: memory allocation failed"; /* 2.3.2.14 ROM 0x74e82c */
#endif
static const char msg_exit[] = "Teleprompt display exit"; /* ROM 0x77c2ec */
static const char msg_exit_s[] = "[teleprompt]Teleprompt display exit"; /* ROM 0x75ab90 */
static const char msg_notify_close[] = "notify app to close"; /* ROM 0x783dc0 */
static const char msg_notify_close_s[] = "[teleprompt]notify app to close"; /* ROM 0x765d10 */

/* Usage records (ROM initialisers); the duration record's second word is
 * replaced by the session length in ms. */
static const g2_teleprompt_usage_record_t heartbeat_exit_record = {3u, 3u}; /* ROM 0x78eaac */
static const g2_teleprompt_usage_record_t system_exit_record = {3u, 1u};    /* ROM 0x78eab4 */
static const g2_teleprompt_usage_record_t duration_record = {3u, 0u};       /* ROM 0x78eabc */
static const uint16_t close_status = 4u;                                    /* ROM 0x78f6be */
#if G2_FW_AT_LEAST(2, 3, 2, 14)
static const uint16_t startup_failed_status = 0x0104u; /* 2.3.2.14 ROM 0x7f07e2 (bytes 04 01) */
#endif

#define TP_LOG(level, fn, line, cflags, name, ...)                                                 \
    do {                                                                                          \
        if ((audio_log_flags() & 2u) != 0u)                                                       \
            audio_log_extended((level), module_tag, source_file, (fn), (line), name,              \
                               ##__VA_ARGS__);                                                    \
        if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)                     \
            (void)compress_log_output((cflags), name##_s, name##_s, ##__VA_ARGS__);              \
    } while (0)

/* 2.2.9.22 0x5a161c / 0x5a16c6 / 0x5a1780 (init, lock, unlock): same code, log lines +2. */
int32_t teleprompt_action_mutex_init_internal_5899a4(void)
{
    if (g2_teleprompt_action_mutex_20074a68 == NULL) {
        g2_teleprompt_action_mutex_20074a68 = osMutexNew(g2_teleprompt_action_mutex_attr_7896e0);
        if (g2_teleprompt_action_mutex_20074a68 == NULL) {
            TP_LOG(1u, fn_mutex_init, G2_FW_SINCE(2, 3, 2, 14, 85u, G2_FW_SINCE(2, 2, 9, 22, 0x51u, G2_FW_SINCE(2, 2, 7, 14, 0x4fu, 0x4eu))), 0x04000000u, msg_mutex_failed);
            return -1;
        }
        TP_LOG(4u, fn_mutex_init, G2_FW_SINCE(2, 3, 2, 14, 88u, G2_FW_SINCE(2, 2, 9, 22, 0x54u, G2_FW_SINCE(2, 2, 7, 14, 0x52u, 0x51u))), 0x10000000u, msg_mutex_created);
    }
    return 0;
}

/* 1 when the action mutex is held. */
uint32_t teleprompt_action_lock_589a4e(void)
{
    int32_t status;

    if (g2_teleprompt_action_mutex_20074a68 == NULL && teleprompt_action_mutex_init_internal_5899a4() != 0) {
        TP_LOG(1u, fn_lock, G2_FW_SINCE(2, 3, 2, 14, 103u, G2_FW_SINCE(2, 2, 9, 22, 0x63u, G2_FW_SINCE(2, 2, 7, 14, 0x61u, 0x60u))), 0x04000000u, msg_lock_init_failed);
        return 0u;
    }
    status = osMutexAcquire(g2_teleprompt_action_mutex_20074a68, WAIT_FOREVER);
    if (status == 0)
        return 1u;
    TP_LOG(1u, fn_lock, G2_FW_SINCE(2, 3, 2, 14, 110u, G2_FW_SINCE(2, 2, 9, 22, 0x6au, G2_FW_SINCE(2, 2, 7, 14, 0x68u, 0x67u))), 0x04400000u, msg_acquire_failed, status);
    return 0u;
}

void teleprompt_action_unlock_589b08(void)
{
    int32_t status;

    if (g2_teleprompt_action_mutex_20074a68 == NULL)
        return;
    status = osMutexRelease(g2_teleprompt_action_mutex_20074a68);
    if (status != 0)
        TP_LOG(1u, fn_unlock, G2_FW_SINCE(2, 3, 2, 14, 124u, G2_FW_SINCE(2, 2, 9, 22, 0x78u, G2_FW_SINCE(2, 2, 7, 14, 0x76u, 0x75u))), 0x04400000u, msg_release_failed, status);
}

/* Stock teleprompt_request_display: send {event, value} to the app 6 page
 * on the master side while app 6 refresh is enabled. */
uint32_t teleprompt_controller_post_589b68(uint8_t event, uint32_t arg)
{
    g2_teleprompt_request_t request;

    if (audio_uart_device_role_get() != 1u)
        return 0u;
    request.event = event;
    request.value = arg;
    if (audio_quicklist_refresh_enabled_4434d0(TP_APP_ID) != 1u) {
        TP_LOG(2u, fn_request_display, G2_FW_SINCE(2, 3, 2, 14, 149u, G2_FW_SINCE(2, 2, 9, 22, 0x91u, G2_FW_SINCE(2, 2, 7, 14, 0x8fu, 0x8eu))), 0x08000000u, msg_not_running);
        return 0u;
    }
    if (event == TP_REQ_ELAPSED)
        TP_LOG(4u, fn_request_display, G2_FW_SINCE(2, 3, 2, 14, 142u, G2_FW_SINCE(2, 2, 9, 22, 0x8au, G2_FW_SINCE(2, 2, 7, 14, 0x88u, 0x87u))), 0x10c00000u, msg_request, TP_REQ_ELAPSED,
               teleprompt_ui_event_name_5540d6(TP_REQ_ELAPSED), arg);
    else
        TP_LOG(3u, fn_request_display, G2_FW_SINCE(2, 3, 2, 14, 144u, G2_FW_SINCE(2, 2, 9, 22, 0x8cu, G2_FW_SINCE(2, 2, 7, 14, 0x8au, 0x89u))), 0x0cc00000u, msg_request, event,
               teleprompt_ui_event_name_5540d6(event), arg);
    return audio_uart_master_display_refresh(TP_APP_ID, &request, sizeof request, 0u);
}

/* Heartbeat refresh: any accepted frame or page restore re-arms the watchdog.
 * 2.2.9.22 0x5a192c (same body); the check below is 2.2.9.22 0x5a1942 (line 181, covered flag at +0x38). */
void teleprompt_activity_tick_update_589cb4(void)
{
    if (audio_uart_device_role_get() == 1u)
        g2_teleprompt_heartbeat_tick_20074a64 = osKernelGetTickCount();
}

void teleprompt_heartbeat_check_589cca(void)
{
    uint32_t diff;
    g2_teleprompt_usage_record_t record;

    if (audio_uart_device_role_get() != 1u)
        return;
    if (g2_teleprompt_fsm_ctrl.page_covered != 0u)
        return;
    diff = osKernelGetTickCount() - g2_teleprompt_heartbeat_tick_20074a64;
    if (diff <= TP_HEARTBEAT_TIMEOUT_MS)
        return;
    TP_LOG(1u, fn_heartbeat, G2_FW_SINCE(2, 3, 2, 14, 185u, G2_FW_SINCE(2, 2, 9, 22, 0xb5u, G2_FW_SINCE(2, 2, 7, 14, 0xb3u, 0xb2u))), 0x04800000u, msg_heartbeat_timeout, diff,
           TP_HEARTBEAT_TIMEOUT_MS);
    teleprompt_activity_tick_update_589cb4();
    record = heartbeat_exit_record;
    audio_uart_ring_wear_persist_48eb32(TP_EXIT_RECORD_KEY, 2u, &record);
    (void)teleprompt_controller_post_589b68(TP_REQ_EXIT, 1u);
}

/* command_id -> teleprompt FSM event (payload after the 4-byte header):
 * 1 control (sub-command byte 1..4 -> events 1..4, 0x30 bytes),
 * 2 page data (5, 0xf52), 3 file list (6, 0x40c), 4 AI sync (7, 0xc),
 * 0xa5 scroll sync (8, 0xc), 0xff heartbeat (9, 0x10).
 * 2.2.9.22 0x5a19ec: page data 0xf54, scroll sync 0x8, new 0xa9 mode-switch response (10, 0x1),
 * log lines 0xd0 / 0xe0. */
int32_t teleprompt_data_recv_handler_589d74(const uint8_t *msg)
{
    const uint8_t *payload = msg + 4;

    switch (msg[0]) {
    case 0x01u:
        switch (payload[0]) {
        case 1u: return teleprompt_machine_handler_58c89e(1u, payload, 0x30u);
        case 2u: return teleprompt_machine_handler_58c89e(2u, payload, 0x30u);
        case 3u: return teleprompt_machine_handler_58c89e(3u, payload, 0x30u);
        case 4u: return teleprompt_machine_handler_58c89e(4u, payload, 0x30u);
        default:
            TP_LOG(2u, fn_data_recv, G2_FW_SINCE(2, 3, 2, 14, 212u, G2_FW_SINCE(2, 2, 9, 22, 0xd0u, G2_FW_SINCE(2, 2, 7, 14, 0xceu, 0xcdu))), 0x08400000u, msg_unknown_ctrl, payload[0]);
            return -1;
        }
    case 0x02u: return teleprompt_machine_handler_58c89e(5u, payload, G2_FW_SINCE(2, 2, 9, 22, 0xf54u, 0xf52u));
    case 0x03u: return teleprompt_machine_handler_58c89e(6u, payload, 0x40cu);
    case 0x04u: return teleprompt_machine_handler_58c89e(7u, payload, 0x0cu);
    case 0xa5u: return teleprompt_machine_handler_58c89e(8u, payload, G2_FW_SINCE(2, 2, 9, 22, 0x08u, 0x0cu));
    case 0xffu: return teleprompt_machine_handler_58c89e(9u, payload, 0x10u);
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    case 0xa9u: return teleprompt_machine_handler_58c89e(10u, payload, 0x01u); /* mode switch response (0x5a1ae2) */
#endif
    default:
        TP_LOG(2u, fn_data_recv, G2_FW_SINCE(2, 3, 2, 14, 232u, G2_FW_SINCE(2, 2, 9, 22, 0xe0u, G2_FW_SINCE(2, 2, 7, 14, 0xdcu, 0xdbu))), 0x08400000u, msg_unknown_command, msg[0]);
        return -1;
    }
}

/* Page input / foreground callback; scroll directions are swapped before
 * they reach the UI. Always returns 1 (handled). */
#if G2_FW_AT_LEAST(2, 2, 9, 22)
extern uint8_t menu_display_off_get_468c8a(void);
extern void menu_display_restore_468c92(void);
extern void menu_clear_custom_463388(uint32_t owner_sid);
extern void teleprompt_ui_mode_reset_56d0a0(void);
#endif

/* 2.2.9.22 teleprompt_page_event_handler 0x5a1b3e..0x5a1cc0 (whole body checked). */
uint32_t teleprompt_page_event_handler_589eb6(void *ctx, uint32_t arg, uint32_t code,
                                              const uint32_t *event)
{
    uint32_t mapped = code;
    uint32_t foreground_id;
    g2_teleprompt_usage_record_t record;

    (void)ctx;
    (void)arg;
    if (code == TP_INPUT_SCROLL_UP)
        mapped = TP_INPUT_SCROLL_DOWN;
    else if (code == TP_INPUT_SCROLL_DOWN)
        mapped = TP_INPUT_SCROLL_UP;

#if G2_FW_AT_LEAST(2, 2, 9, 22)
    /* 0x5a1b56: while the menu turned the display off, swallow click, long
     * press and swipe/scroll keys (raw, unswapped code). */
    if (menu_display_off_get_468c8a() != 0u &&
        (code == 0x0au || code == 0x08u || code == 0x44u || code == 0x45u || code == 0x4au))
        return 1u;
#endif

    switch (code) {
    case TP_INPUT_CLICK:
    case TP_INPUT_SCROLL_UP:
    case TP_INPUT_SCROLL_DOWN:
    case TP_INPUT_CLOSE:
    case TP_INPUT_SCROLL_STOP:
#if G2_FW_AT_LEAST(2, 2, 9, 22)
        /* 0x5a1c60: a double click wakes the display instead. */
        if (code == 0x48u && menu_display_off_get_468c8a() != 0u) {
            menu_display_restore_468c92();
            break;
        }
        /* 0x5a1c74: a key while the UI is in state 1 also counts as activity. */
        if (teleprompt_ui_state_get_5540b2() == 1u)
            teleprompt_activity_tick_update_589cb4();
#endif
        teleprompt_ui_input_handler_555178(mapped, (const uint8_t *)event);
        break;

    case TP_INPUT_FOREGROUND_COVERED:
        if (teleprompt_ui_state_get_5540b2() == TP_UI_STATE_3)
            break;
        foreground_id = event != NULL ? *event : 0u;
        TP_LOG(3u, fn_page_event, G2_FW_SINCE(2, 3, 2, 14, 282u, G2_FW_SINCE(2, 2, 9, 22, 0x106u, G2_FW_SINCE(2, 2, 7, 14, 0xf8u, 0xf7u))), 0x0c400000u, msg_foreground, foreground_id);
        if (g2_teleprompt_root_20074a7c != NULL && foreground_id != 0u && foreground_id != 0x21u
#if G2_FW_AT_LEAST(2, 2, 9, 22)
            && foreground_id != 0x111u /* 0x5a1c08 */
#endif
            )
            audio_uart_display_audio_reset_441488(g2_teleprompt_root_20074a7c, 0x7fu, 0u);
        if (foreground_id == 0x22u)
            teleprompt_ui_pause_hint_show_556ad4();
        g2_teleprompt_fsm_ctrl.page_covered = 1u;
        break;

    case TP_INPUT_FOREGROUND_RESTORED:
        if (teleprompt_ui_state_get_5540b2() == TP_UI_STATE_3)
            break;
        audio_uart_display_audio_reset_441488(g2_teleprompt_root_20074a7c, 0xffu, 0u);
        teleprompt_ui_pause_hint_hide_556b00();
        teleprompt_activity_tick_update_589cb4();
        g2_teleprompt_fsm_ctrl.page_covered = 0u;
        break;

    case TP_INPUT_SYSTEM_EXIT:
        if (audio_uart_device_role_get() == 1u) {
            record = system_exit_record;
            audio_uart_ring_wear_persist_48eb32(TP_EXIT_RECORD_KEY, 2u, &record);
        }
        (void)teleprompt_controller_post_589b68(TP_REQ_EXIT, G2_FW_SINCE(2, 2, 9, 22, 2u, 0u)); /* 0x5a1cae */
        break;

    default:
        break;
    }
    return 1u;
}

/* Stock Teleprompt_common_data_handler (registry data callback; 2.2.7.14
 * 0x58f852, log lines only; functions.tsv's 0x58f8de start is wrong). */
/* 2.2.9.22 Teleprompt_common_data_handler 0x5a1cc0..0x5a1e0c: lines only. */
uint32_t audio_uart_registry_callback_589fe6(uint32_t event, const uint8_t *data, uint32_t len)
{
    uint8_t *result = &g2_teleprompt_rx_result_2010938c;
    const uint8_t *msg = g2_teleprompt_pb_rx_msg_20060154;
    int32_t ret;

    (void)teleprompt_action_lock_589a4e();
    if (event == 0u) {
        *result = (uint8_t)APP_PbRxTelepromptFrameDataProcess(data, (uint16_t)len,
                                                              g2_teleprompt_pb_rx_msg_20060154);
        if (*result == TP_RX_DUPLICATE) {
            TP_LOG(2u, fn_common_data, G2_FW_SINCE(2, 3, 2, 14, 347u, G2_FW_SINCE(2, 2, 9, 22, 0x145u, G2_FW_SINCE(2, 2, 7, 14, 0x12bu, 0x12au))), 0x08000000u, msg_duplicate);
            *result = 0u;
            (void)APP_PbTelepromptTxEncodeCommResp(msg[1], result);
        } else if (*result == 0u) {
            ret = teleprompt_data_recv_handler_589d74(msg);
            if (ret == 0) {
                *result = 0u;
                (void)APP_PbTelepromptTxEncodeCommResp(msg[1], result);
                teleprompt_activity_tick_update_589cb4();
            } else {
                TP_LOG(2u, fn_common_data, G2_FW_SINCE(2, 3, 2, 14, 360u, G2_FW_SINCE(2, 2, 9, 22, 0x152u, G2_FW_SINCE(2, 2, 7, 14, 0x138u, 0x137u))), 0x08400000u, msg_recv_failed, ret);
                *result = 1u;
                (void)APP_PbTelepromptTxEncodeCommResp(msg[1], result);
            }
        } else {
            TP_LOG(2u, fn_common_data, G2_FW_SINCE(2, 3, 2, 14, 353u, G2_FW_SINCE(2, 2, 9, 22, 0x14bu, G2_FW_SINCE(2, 2, 7, 14, 0x131u, 0x130u))), 0x08400000u, msg_rx_error, *result);
            *result = 1u;
            (void)APP_PbTelepromptTxEncodeCommResp(msg[1], result);
        }
    }
    teleprompt_action_unlock_589b08();
    return 0u;
}

/* Stock Teleprompt_ui_event_handler (registry UI callback; 2.2.7.14 0x58f99c:
 * the exit path frees the line cache instead of the page window). */
/* 2.2.9.22 Teleprompt_ui_event_handler 0x5a1e0c..0x5a1ff2: lines; exit clears menu owner 6 and the UI mode request. */
uint32_t audio_uart_registry_callback_58a130(uint32_t event, const void *payload, uint32_t length,
                                             void *parent)
{
    g2_teleprompt_request_t request;
    g2_teleprompt_usage_record_t record;
    uint16_t status;
    uint32_t duration_ms;
    uint64_t scaled;

    (void)length;
    (void)aeabi_memset_43c0e4(&request, sizeof request, 0);
    (void)teleprompt_action_lock_589a4e();
    switch (event) {
    case TP_UI_EVT_STARTUP:
        TP_LOG(3u, fn_ui_event, G2_FW_SINCE(2, 3, 2, 14, 384u, G2_FW_SINCE(2, 2, 9, 22, 0x168u, G2_FW_SINCE(2, 2, 7, 14, 0x14eu, 0x14du))), 0x0c000000u, msg_startup);
        g2_teleprompt_start_tick_20074a60 = osKernelGetTickCount();
        request.event = g2_teleprompt_fsm_ctrl.state == 0u ? 1u : 2u;
        ble_state_skip_manual_start(0u);
        teleprompt_activity_tick_update_589cb4();
        teleprompt_ui_init_55448e(parent);
#if G2_FW_AT_LEAST(2, 3, 2, 14)
        /* 2.3.2.14 0x5b3d38..0x5b3dbe: root first, then allocate the line cache and the file list. On
         * failure: UI state 3, status 0x0104 to the phone, controller state 0 and RequestDisplayStop(6);
         * the UI FSM only runs once both exist. */
        audio_uart_registry_context_20003da4.root = g2_teleprompt_root_20074a7c;
        if (teleprompt_line_cache_alloc() == 0u || teleprompt_file_list_alloc() == 0u) {
            TP_LOG(1u, fn_ui_event, 396u, 0x04000000u, msg_alloc_failed);
            g2_teleprompt_ui_window.state = 3u;
            status = startup_failed_status;
            (void)APP_PbTxEncodeStatusNotify(&status);
            g2_teleprompt_fsm_ctrl.state = 0u;
            (void)audio_system_alert_close_464c36(6u, 0u, 0u, 0u);
            break;
        }
        teleprompt_ui_fsm_handler_554170(request.event, request.value);
#else
        teleprompt_ui_fsm_handler_554170(request.event, request.value);
        audio_uart_registry_context_20003da4.root = g2_teleprompt_root_20074a7c;
#endif
        break;

    case TP_UI_EVT_REQUEST:
        (void)audio_queue_copy_bytes(&request, payload, sizeof request);
        teleprompt_ui_fsm_handler_554170(request.event, request.value);
        break;

    case TP_UI_EVT_TICK:
        teleprompt_timer_mgr_process_auto_reflash_58922c();
        teleprompt_heartbeat_check_589cca();
        teleprompt_ui_elapsed_time_update_55468c();
        break;

    case TP_UI_EVT_EXIT:
        TP_LOG(3u, fn_ui_event, G2_FW_SINCE(2, 3, 2, 14, 423u, G2_FW_SINCE(2, 2, 9, 22, 0x17fu, G2_FW_SINCE(2, 2, 7, 14, 0x165u, 0x164u))), 0x0c000000u, msg_exit);
#if G2_FW_AT_LEAST(2, 2, 9, 22)
        menu_clear_custom_463388(6u);      /* 0x5a1f16 */
        teleprompt_ui_mode_reset_56d0a0(); /* 0x5a1f1c */
#endif
        teleprompt_file_list_reset();
#if G2_FW_AT_LEAST(2, 2, 7, 14)
        teleprompt_line_cache_deinit(); /* 2.2.7.14 0x58faaa */
#else
        teleprompt_page_data_deinit();
#endif
        teleprompt_ui_deinit_55462e();
#if G2_FW_AT_LEAST(2, 3, 2, 14)
        teleprompt_file_list_free();  /* 2.3.2.14 0x5b3e40 */
        teleprompt_line_cache_free(); /* 2.3.2.14 0x5b3e44 */
#endif
        audio_ble_param_reset_delayed_event(10000u);
        (void)audio_terminal_reset_mode_notice_54f50e(2u);
        if (g2_teleprompt_fsm_ctrl.state == 1u && audio_uart_device_role_get() == 1u) {
            TP_LOG(3u, fn_ui_event, G2_FW_SINCE(2, 3, 2, 14, 435u, G2_FW_SINCE(2, 2, 9, 22, 0x189u, G2_FW_SINCE(2, 2, 7, 14, 0x16du, 0x16cu))), 0x0c000000u, msg_notify_close);
            status = close_status;
            (void)APP_PbTxEncodeStatusNotify(&status);
        }
        (void)aeabi_memset_43c0e4(&g2_teleprompt_fsm_ctrl, sizeof g2_teleprompt_fsm_ctrl, 0);
        /* ticks -> ms through a u64 multiply and divide by the 1000 Hz tick rate */
        scaled = (uint64_t)(osKernelGetTickCount() - g2_teleprompt_start_tick_20074a60) * 1000u;
        duration_ms = (uint32_t)(scaled / 1000u);
        if (audio_uart_device_role_get() == 1u) {
            record = duration_record;
            record.value = duration_ms;
            audio_uart_ring_wear_persist_48eb32(TP_DURATION_RECORD_KEY, 2u, &record);
        }
        break;

    default:
        break;
    }
    teleprompt_action_unlock_589b08();
    return 0u;
}
