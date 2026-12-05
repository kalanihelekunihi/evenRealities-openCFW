/* BLE peripheral connection-parameter manager, stock
 * D:\01_workspace\s200_ap510b_iar_git\platform\ble\app_connect_params.c (tag "ble.param").
 * Native _bleSlaveConnUpdate 0x476cbc, _bleConnParaConnectEvt 0x477774,
 * _connUpdateFinishInd 0x477adc, APP_ConnectParamOTASetFastMode 0x4781f4 and
 * APP_ConnectParamHandler 0x4782dc; literal pools 0x477740, 0x477a6c,
 * 0x478270 and 0x4786b4.
 *
 * Modes are the custom WSF events EVEN_CONN_PARAMS_FAST (0xa3) and
 * EVEN_CONN_PARAMS_SLOW (0xa4). Requests are deferred through the firmware
 * event loop to _connectParamReq (0x47761c), which posts
 * EVEN_SLAVE_CONN_PARAM_REQ (0xb9) back to this handler. The remaining
 * functions of this stock file (_isConnParamsFast/Slow, _connectParamReq_impl,
 * _connectParamReq, ble_msgtx_*, APP_ConnectParamESSSetFastMode) are defined in
 * g2/src/apollo-main/ble/ble-conn, ble-connect, ble-slave, ble-connected and ble-fast. */
#include <stdint.h>
#include "../../include/g2_fw_version.h"
#include <stddef.h>
/* Cordio appConnCb_t row size: 0x30, 0x44 from 2.2.7.14 (array 0x200717b0 -> 0x20071680;
 * 20 bytes appended, the 0x00..0x2f fields keep their offsets). */
#ifndef APP_CONN_CB_STRIDE
#define APP_CONN_CB_STRIDE G2_FW_SINCE(2, 2, 7, 14, 0x44u, 0x30u)
#endif

enum {
    MODE_FAST = 0xa3u,                 /* EVEN_CONN_PARAMS_FAST */
    MODE_SLOW = 0xa4u,                 /* EVEN_CONN_PARAMS_SLOW */
    EVT_SLAVE_CONN_PARAM_REQ = 0xb9u,  /* EVEN_SLAVE_CONN_PARAM_REQ */
    DM_CONN_OPEN_IND = 0x27u,
    DM_CONN_CLOSE_IND = 0x28u,
    DM_CONN_UPDATE_IND = 0x29u,
    DM_REM_CONN_PARAM_REQ_IND = 0x40u,
    DM_ROLE_SLAVE = 1u,
    HCI_ERR_CMD_DISALLOWED = 0x0cu,
    HCI_ERR_UNACCEPT_CONN_INTERVAL = 0x3bu,
    PHONE_ANDROID = 4u,
    APP_CONN_MAX = 3u,
};

/* Fast/slow classification in 1.25 ms units (see _isConnParamsFast/Slow). */
#define FAST_LIMIT_FIRST_CONNECT 25
#define FAST_LIMIT_DEFAULT 72

/* wsfMsgHdr_t */
typedef struct {
    uint16_t param;  /* +0 connection id */
    uint8_t event;   /* +2 */
    uint8_t status;  /* +3 */
} g2_wsf_msg_hdr_t;

/* hciLeConnCmplEvt_t */
typedef struct {
    g2_wsf_msg_hdr_t hdr;    /* +0x00 */
    uint8_t status;          /* +0x04 */
    uint16_t handle;         /* +0x06 */
    uint8_t role;            /* +0x08 */
    uint8_t addr_type;       /* +0x09 */
    uint8_t peer_addr[6];    /* +0x0a */
    uint16_t conn_interval;  /* +0x10 */
    uint16_t conn_latency;   /* +0x12 */
    uint16_t sup_timeout;    /* +0x14 */
} g2_hci_conn_cmpl_evt_t;
_Static_assert(offsetof(g2_hci_conn_cmpl_evt_t, conn_interval) == 0x10, "hciLeConnCmplEvt_t");

/* hciLeConnUpdateCmplEvt_t */
typedef struct {
    g2_wsf_msg_hdr_t hdr;    /* +0x00 */
    uint8_t status;          /* +0x04 */
    uint16_t handle;         /* +0x06 */
    uint16_t conn_interval;  /* +0x08 */
    uint16_t conn_latency;   /* +0x0a */
    uint16_t sup_timeout;    /* +0x0c */
} g2_hci_conn_update_evt_t;

/* hciLeRemConnParamReqEvt_t */
typedef struct {
    g2_wsf_msg_hdr_t hdr;    /* +0x00 */
    uint16_t handle;         /* +0x04 */
    uint16_t interval_min;   /* +0x06 */
    uint16_t interval_max;   /* +0x08 */
    uint16_t latency;        /* +0x0a */
    uint16_t timeout;        /* +0x0c */
} g2_hci_rem_conn_param_req_evt_t;

/* 12-byte EVEN_SLAVE_CONN_PARAM_REQ message built by _connectParamReq. */
typedef struct {
    g2_wsf_msg_hdr_t hdr;    /* +0x00 */
    uint8_t reserved[4];     /* +0x04 */
    uint16_t mode;           /* +0x08 */
} g2_conn_param_req_msg_t;

/* appUpdateCfg_t-shaped 16-byte ROM profiles at 0x784ea0/0x784eb0/0x784ec0. */
typedef struct {
    uint32_t idle_period;        /* +0x00 */
    uint16_t conn_interval_min;  /* +0x04 */
    uint16_t conn_interval_max;  /* +0x06 */
    uint16_t conn_latency;       /* +0x08 */
    uint16_t sup_timeout;        /* +0x0a */
    uint8_t max_attempts;        /* +0x0c */
} g2_conn_profile_t;
_Static_assert(sizeof(g2_conn_profile_t) == 16, "profile record is 16 bytes");

/* Cordio appConnCb_t (0x30 bytes per connection, array at RAM 0x200717b0). */
typedef struct {
    void *db_handle;          /* +0x00 */
    uint8_t conn_id;          /* +0x04 */
    uint8_t bonded;           /* +0x05 */
    uint8_t bond_by_ltk;      /* +0x06 */
    uint8_t bond_by_pairing;  /* +0x07 */
    uint8_t initiating_sec;   /* +0x08 */
    uint8_t set_connectable;  /* +0x09 */
    uint8_t conn_was_idle;    /* +0x0a */
    uint8_t rcvd_keys;        /* +0x0b */
    uint8_t attempts;         /* +0x0c */
    uint8_t rest[APP_CONN_CB_STRIDE - 0x0du]; /* +0x0d */
} g2_app_conn_cb_t;
_Static_assert(sizeof(g2_app_conn_cb_t) == APP_CONN_CB_STRIDE, "appConnCb_t stride");

/* Live parameter record behind the pointer cell 0x2007433c. */
typedef struct {
    uint8_t head[0x18];
    uint16_t conn_interval;  /* +0x18 */
    uint16_t conn_latency;   /* +0x1a */
    uint16_t sup_timeout;    /* +0x1c */
    uint8_t is_fast;         /* +0x1e */
} g2_conn_param_state_t;

/* hciConnSpec_t */
typedef struct {
    uint16_t conn_interval_min;
    uint16_t conn_interval_max;
    uint16_t conn_latency;
    uint16_t sup_timeout;
    uint16_t min_ce_len;
    uint16_t max_ce_len;
} g2_hci_conn_spec_t;

extern volatile uint8_t audio_ble_requested_conn_mode;             /* RAM 0x20004541 sCurrentParamsHopeUpdataMode */
extern volatile uint8_t audio_ble_current_conn_mode;               /* RAM 0x20004542 */
extern volatile uint8_t audio_tracepoint_pull_connection_flag_20074f8f; /* RAM 0x20074f8f sFirstConnectFlag */
extern volatile uint8_t audio_ble_fast_mode_throttle_enabled;      /* RAM 0x20074f90 */
extern volatile uint8_t audio_ble_connect_request_pending;         /* RAM 0x20074f91 */
extern uint32_t audio_ble_fast_mode_last_reject_tick;              /* RAM 0x20074340 */
extern uint8_t *audio_ble_cached_conn_params;                      /* RAM 0x2007433c pointer cell */
extern const uint8_t *audio_ble_msgtx_table_slot;                  /* RAM 0x2007435c selected profile */
extern uint8_t audio_ble_discovery_connection_records_200717b0[];  /* RAM 0x200717b0 appConnCb[] */
extern const uint8_t audio_ble_conn_param_slow_profile_784ea0[16]; /* ROM 0x784ea0 72..84, lat 4, 6 s */
extern const uint8_t audio_ble_msgtx_table[16];                    /* ROM 0x784eb0 iOS fast 12..24 */
extern const uint8_t audio_ble_conn_param_fast_profile_784ec0[16]; /* ROM 0x784ec0 Android fast 12..24 */

extern uint16_t DmConnCheckIdle(uint8_t conn_id);                  /* 0x4b73a2 */
extern void DmConnUpdate(uint8_t conn_id, g2_hci_conn_spec_t *spec); /* 0x4b6d26 */
extern uint8_t DmConnRole(uint8_t conn_id);                        /* 0x4b73c4 */
extern void *dmGetConnParamPtr(void);                              /* 0x46efcc */
extern uint32_t settings_get_terminal_mode(void);                  /* 0x46c630 */
extern uint32_t osKernelGetTickCount(void);                        /* 0x4490cc */
extern uint8_t app_ble_phone_type_get_4b8128(void);                /* byte at RAM 0x200737b0 */
extern uint32_t audio_ble_is_conn_params_slow(const void *params);  /* _isConnParamsSlow 0x476fe2 */
extern void audio_ble_connect_param_request(uint8_t mode);         /* _connectParamReq 0x47761c */
extern void audio_ble_connect_param_request_impl(uint8_t mode);    /* _connectParamReq_impl 0x47720c */
extern uint32_t audio_event_loop_remove_delayed(void (*)(void));   /* fw_event_loop_remove_delayed 0x476ace */
extern void audio_event_loop_push_delayed(void (*)(void), uint32_t, uint32_t); /* fw_event_loop_push_delayed 0x47697e */

extern uint32_t audio_log_flags(void); /* 0x43d0ce */
extern void audio_log_extended(uint8_t, const char *, const char *, const char *, uint32_t, const char *, ...); /* 0x43d574 */
extern uint32_t compress_log_output(uint32_t, const char *, const char *, ...); /* 0x43ce9e */

static const char module_tag[] = "ble.param"; /* ROM 0x78a0b8 */
static const char source_file[] =
    G2_STOCK_ROOT "\\platform\\ble\\app_connect_params.c"; /* ROM 0x6f81bc */
static const char slave_update_fn[] = "_bleSlaveConnUpdate";        /* ROM 0x77dce0 */
static const char connect_evt_fn[] = "_bleConnParaConnectEvt";      /* ROM 0x774fcc */
static const char update_finish_fn[] = "_connUpdateFinishInd";      /* ROM 0x774ffc */
static const char ota_fast_fn[] = "APP_ConnectParamOTASetFastMode"; /* ROM 0x75dd10 */
static const char handler_fn[] = "APP_ConnectParamHandler";         /* ROM 0x775014 */

static const char mode_fast[] = "fast"; /* ROM 0x78ca04 */
static const char mode_slow[] = "slow"; /* ROM 0x78ca0c */

static const char check_idle[] = "DmConnCheckIdle %d, %d, 0x%x"; /* ROM 0x75dc50 */
static const char check_idle_short[] = "[ble.param]DmConnCheckIdle %d, %d, 0x%x"; /* ROM 0x74756c */
static const char opened[] = "connection opened"; /* ROM 0x77dd58 */
static const char opened_short[] = "[ble.param]connection opened"; /* ROM 0x75dcd0 */
static const char handle_msg[] = "handle = 0x%x"; /* ROM 0x784e80 */
static const char handle_short[] = "[ble.param]handle = 0x%x"; /* ROM 0x769200 */
static const char role_msg[] = "role = 0x%x"; /* ROM 0x78a0c4 */
static const char role_short[] = "[ble.param]role = 0x%x"; /* ROM 0x774fe4 */
static const char peer_msg[] = "peer addr = %02x%02x%02x%02x%02x%02x"; /* ROM 0x747594 */
static const char peer_short[] = "[ble.param]peer addr = %02x%02x%02x%02x%02x%02x"; /* ROM 0x731664 */
static const char interval_msg[] = "connInterval = %d ms"; /* ROM 0x774fb4 */
static const char interval_short[] = "[ble.param]connInterval = %d ms"; /* ROM 0x75dcb0 */
static const char latency_msg[] = "connLatency = %d"; /* ROM 0x77dd08 */
static const char latency_short[] = "[ble.param]connLatency = %d"; /* ROM 0x7691e4 */
static const char timeout_msg[] = "supTimeout = %d ms"; /* ROM 0x77dd1c */
static const char timeout_short[] = "[ble.param]supTimeout = %d ms"; /* ROM 0x75dc90 */
static const char opened_mode[] = "connection opened conn_params %d is %s"; /* ROM 0x7475bc */
static const char opened_mode_short[] = "[ble.param]connection opened conn_params %d is %s"; /* ROM 0x726bb4 */
static const char update_status[] = "connection update status = 0x%x role = %d(0=master)"; /* ROM 0x726be8 */
static const char update_status_short[] =
    "[ble.param]connection update status = 0x%x role = %d(0=master)"; /* ROM 0x708f24 */
static const char new_params[] = "new:%d,%d(%d)"; /* ROM 0x784e90 */
static const char new_params_short[] = "[ble.param]new:%d,%d(%d)"; /* ROM 0x76921c */
#if !G2_FW_AT_LEAST(2, 2, 9, 22) /* 2.2.9.22 dropped this message */
static const char hope_mode[] = "conn_params update_event sCurrentParamsHopeUpdataMode=%s"; /* ROM 0x712424 */
static const char hope_mode_short[] =
    "[ble.param]conn_params update_event sCurrentParamsHopeUpdataMode=%s"; /* ROM 0x7000a0 */
#endif
static const char new_vs_slow[] = "  new:%d,%d(%d)  slow:%d,%d(%d)"; /* ROM 0x75dc70 */
static const char new_vs_slow_short[] = "[ble.param]  new:%d,%d(%d)  slow:%d,%d(%d)"; /* ROM 0x73bf88 */
static const char update_failed[] = "Connection parameter update failed/rejected with status 0x%02x"; /* ROM 0x708f64 */
static const char update_failed_short[] =
    "[ble.param]Connection parameter update failed/rejected with status 0x%02x"; /* ROM 0x6f1684 */
#if !G2_FW_AT_LEAST(2, 2, 9, 22) /* 2.2.9.22 dropped this message */
static const char peer_rejected[] =
    "Connection parameter update rejected by peer (status=0x%02x), will retry after 30s"; /* ROM 0x6e6184 */
static const char peer_rejected_short[] =
    "[ble.param]Connection parameter update rejected by peer (status=0x%02x), will retry after 30s"; /* ROM 0x6dc3f4 */
#endif
static const char mode_fail[] = "conn_params update %s fail xxxxxxxxxxx"; /* ROM 0x7475e4 */
static const char mode_fail_short[] = "[ble.param]conn_params update %s fail xxxxxxxxxxx"; /* ROM 0x726c1c */
#if !G2_FW_AT_LEAST(2, 2, 9, 22) /* 2.2.9.22 dropped this message */
static const char retry_30s[] = "Connection parameter update failed, will retry after 30s"; /* ROM 0x712460 */
static const char retry_30s_short[] =
    "[ble.param]Connection parameter update failed, will retry after 30s"; /* ROM 0x7000e4 */
#endif
static const char mode_ok[] = "conn_params update %s ok *********"; /* ROM 0x751cf8 */
static const char mode_ok_short[] = "[ble.param]conn_params update %s ok *********"; /* ROM 0x731694 */
#if !G2_FW_AT_LEAST(2, 2, 9, 22) /* 2.2.9.22 dropped this message */
static const char first_connect[] = "--> sFirstConnectFlag sCurrentParamsHopeUpdataMode = %d"; /* ROM 0x71be40 */
static const char first_connect_short[] =
    "[ble.param]--> sFirstConnectFlag sCurrentParamsHopeUpdataMode = %d"; /* ROM 0x700128 */
#endif
static const char ota_fast_msg[] = "APP_ConnectParamOTASetFastMode"; /* ROM 0x75dd30 */
static const char ota_fast_short[] = "[ble.param]APP_ConnectParamOTASetFastMode"; /* ROM 0x73bfe0 */
#if !G2_FW_AT_LEAST(2, 2, 9, 22) /* EVEN_CONN_PARAMS_FAST/SLOW handling; 2.2.9.22 moved it into _connectParamReq_impl */
static const char fast_invalid[] = "EVEN_CONN_PARAMS_FAST: invalid connId %d, skip"; /* ROM 0x7316c4 */
static const char fast_invalid_short[] = "[ble.param]EVEN_CONN_PARAMS_FAST: invalid connId %d, skip"; /* ROM 0x71249c */
static const char fast_msg[] = "EVEN_CONN_PARAMS_FAST pMsg---->0x%x"; /* ROM 0x751d1c */
static const char fast_msg_short[] = "[ble.param]EVEN_CONN_PARAMS_FAST pMsg---->0x%x"; /* ROM 0x7316f4 */
static const char android_fast[] = "android conn_params set fast %d %d ##############"; /* ROM 0x726c50 */
static const char android_fast_short[] = "[ble.param]android conn_params set fast %d %d ##############"; /* ROM 0x708fa4 */
static const char ios_fast[] = "IOS conn_params set fast %d %d ##############"; /* ROM 0x731724 */
static const char ios_fast_short[] = "[ble.param]IOS conn_params set fast %d %d ##############"; /* ROM 0x7124d8 */
static const char slow_invalid[] = "EVEN_CONN_PARAMS_SLOW: invalid connId %d, skip"; /* ROM 0x731754 */
static const char slow_invalid_short[] = "[ble.param]EVEN_CONN_PARAMS_SLOW: invalid connId %d, skip"; /* ROM 0x712514 */
static const char slow_msg[] = "EVEN_CONN_PARAMS_SLOW pMsg---->0x%x"; /* ROM 0x751d40 */
static const char slow_msg_short[] = "[ble.param]EVEN_CONN_PARAMS_SLOW pMsg---->0x%x"; /* ROM 0x731784 */
static const char set_slow[] = "conn_params set slow %d %d @@@@@@@@@@@@@@@"; /* ROM 0x73c00c */
static const char set_slow_short[] = "[ble.param]conn_params set slow %d %d @@@@@@@@@@@@@@@"; /* ROM 0x71be78 */
#endif
static const char peer_initiator[] = "connect params updata is peer initiator"; /* ROM 0x74760c */
static const char peer_initiator_short[] = "[ble.param]connect params updata is peer initiator"; /* ROM 0x726c84 */
static const char rem_param_req[] = "DM_REM_CONN_PARAM_REQ_IND, [Min Max] = [%d, %d] %d,%d"; /* ROM 0x71beb0 */
static const char rem_param_req_short[] =
    "[ble.param]DM_REM_CONN_PARAM_REQ_IND, [Min Max] = [%d, %d] %d,%d"; /* ROM 0x70016c */
static const char slave_req[] = "EVEN_SLAVE_CONN_PARAM_REQ mode = %d"; /* ROM 0x751d64 */
static const char slave_req_short[] = "[ble.param]EVEN_SLAVE_CONN_PARAM_REQ mode = %d"; /* ROM 0x7317b4 */

#define PARAM_LOG(level, mask, fn, line, fmt, short_fmt, ...)                                \
    do {                                                                                     \
        if (audio_log_flags() & 2u)                                                          \
            audio_log_extended((level), module_tag, source_file, (fn), (line), (fmt), ##__VA_ARGS__); \
        if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))                            \
            (void)compress_log_output((mask), (short_fmt), (short_fmt), ##__VA_ARGS__);      \
    } while (0)

#define MODE_NAME(mode) ((mode) == MODE_FAST ? mode_fast : mode_slow)
#define CONNECT_PARAM_REQ ((void (*)(void))audio_ble_connect_param_request)

static g2_conn_param_state_t *param_state(void)
{
    return (g2_conn_param_state_t *)(void *)audio_ble_cached_conn_params;
}

static const g2_conn_profile_t *selected_profile(void)
{
    return (const g2_conn_profile_t *)(const void *)audio_ble_msgtx_table_slot;
}

/* Submits the selected profile once the link has been idle for two consecutive
 * checks; otherwise records the idle state and re-arms _connectParamReq after
 * 2 s (fast) or 4 s (slow). */
#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* 2.2.9.22 state, defined with the stage-1 helpers at the end of this file. */
extern uint8_t audio_ble_inflight_conn_mode_922;
extern uint32_t audio_ble_inflight_tick_922;
extern uint32_t audio_ble_request_gen_922;
extern uint32_t audio_ble_sent_gen_922;
/* RAM 0x20077327 (2.2.9.22 home of audio_ble_connect_request_pending): a connection update is on
 * the air; set when DmConnUpdate is issued, cleared by _connUpdateFinishInd or the 45 s resync. */
#define conn_update_in_progress audio_ble_connect_request_pending
/* RAM 0x20004d81: mode of the last failed attempt; 0x20077326: that failure was an explicit
 * reject (0x0c/0x3b). Both feed the fast-mode throttle (0x47c378). */
uint8_t audio_ble_failed_conn_mode_922;
uint8_t audio_ble_explicit_reject_922;
static const char stuck_msg[] = "[CPARAM] in-progress stuck >%dms (target=%d), resync";
static const char stuck_short[] = "[ble.param][CPARAM] in-progress stuck >%dms (target=%d), resync";
static const char defer_ll_msg[] = "[CPARAM] %s deferred: ll-in-progress (target=%d)";
static const char defer_ll_short[] = "[ble.param][CPARAM] %s deferred: ll-in-progress (target=%d)";
static const char defer_idle_msg[] = "[CPARAM] %s deferred: link-not-idle";
static const char defer_idle_short[] = "[ble.param][CPARAM] %s deferred: link-not-idle";
#define CONN_UPDATE_STUCK_MS 45000u

/* 2.2.9.22 0x47a6a4: while an update is on the air (for less than 45 s) the request is deferred;
 * a submitted update records its mode, tick and the request generation and arms a 46 s retry. */
void _bleSlaveConnUpdate(uint8_t mode, g2_app_conn_cb_t *cb)
{
    uint8_t idle;
    if (conn_update_in_progress != 0u) {
        if (osKernelGetTickCount() - audio_ble_inflight_tick_922 < CONN_UPDATE_STUCK_MS + 1u) {
            (void)audio_event_loop_remove_delayed(CONNECT_PARAM_REQ);
            audio_event_loop_push_delayed(CONNECT_PARAM_REQ, mode, mode == MODE_FAST ? 2000u : 4000u);
            PARAM_LOG(3u, 0x0c800000u, slave_update_fn, 0x144u, defer_ll_msg, defer_ll_short,
                      MODE_NAME(mode), audio_ble_inflight_conn_mode_922);
            return;
        }
        PARAM_LOG(1u, 0x04800000u, slave_update_fn, 0x13eu, stuck_msg, stuck_short,
                  CONN_UPDATE_STUCK_MS, audio_ble_inflight_conn_mode_922);
        conn_update_in_progress = 0u;
    }
    idle = DmConnCheckIdle(cb->conn_id) == 0u;
    PARAM_LOG(4u, 0x10c00000u, slave_update_fn, 0x14bu, check_idle, check_idle_short,
              idle, cb->conn_was_idle, DmConnCheckIdle(cb->conn_id));
    if (idle && cb->conn_was_idle) {
        g2_hci_conn_spec_t spec;
        cb->attempts++;
        spec.conn_interval_min = selected_profile()->conn_interval_min;
        spec.conn_interval_max = selected_profile()->conn_interval_max;
        spec.conn_latency = selected_profile()->conn_latency;
        spec.sup_timeout = selected_profile()->sup_timeout;
        spec.min_ce_len = 0u;
        spec.max_ce_len = 0xffffu;
        conn_update_in_progress = 1u;
        audio_ble_inflight_conn_mode_922 = mode;
        audio_ble_inflight_tick_922 = osKernelGetTickCount();
        audio_ble_sent_gen_922 = audio_ble_request_gen_922;
        audio_event_loop_push_delayed(CONNECT_PARAM_REQ, mode, 46000u);
        DmConnUpdate(cb->conn_id, &spec);
    } else {
        cb->conn_was_idle = idle;
        (void)audio_event_loop_remove_delayed(CONNECT_PARAM_REQ);
        audio_event_loop_push_delayed(CONNECT_PARAM_REQ, mode, mode == MODE_FAST ? 2000u : 4000u);
        PARAM_LOG(3u, 0x0c400000u, slave_update_fn, 0x168u, defer_idle_msg, defer_idle_short, MODE_NAME(mode));
    }
}
#else
void _bleSlaveConnUpdate(uint8_t mode, g2_app_conn_cb_t *cb)
{
    uint8_t idle = DmConnCheckIdle(cb->conn_id) == 0u;

    PARAM_LOG(4u, 0x10c00000u, slave_update_fn, G2_FW_SINCE(2, 2, 7, 14, 0xa1u, 0xa0u), check_idle, check_idle_short,
              idle, cb->conn_was_idle, DmConnCheckIdle(cb->conn_id));
    if (idle && cb->conn_was_idle) {
        g2_hci_conn_spec_t spec;
        cb->attempts++;
        spec.conn_interval_min = selected_profile()->conn_interval_min;
        spec.conn_interval_max = selected_profile()->conn_interval_max;
        spec.conn_latency = selected_profile()->conn_latency;
        spec.sup_timeout = selected_profile()->sup_timeout;
        spec.min_ce_len = 0u;
        spec.max_ce_len = 0xffffu;
        DmConnUpdate(cb->conn_id, &spec);
    } else {
        cb->conn_was_idle = idle;
        (void)audio_event_loop_remove_delayed(CONNECT_PARAM_REQ);
        audio_event_loop_push_delayed(CONNECT_PARAM_REQ, mode, mode == MODE_FAST ? 2000u : 4000u);
    }
}
#endif

#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* _bleConnParaConnectEvt 2.2.9.22 0x47b5c8..0x47b8e6 (ndiff vs 8.4 0x478584, 2026-12-05 09:40 CST): lines
 * 537..553, the link-fast flag (RAM 0x20077321) and the first-connect phase entry ("conn-open", ROM 0x7b3e54). */
extern volatile uint8_t audio_ble_link_fast_922;
void _firstConnectPhaseSet(uint8_t enter, const char *reason);
static const char phase_conn_open[] = "conn-open"; /* ROM 0x7b3e54 */
#endif
/* DM_CONN_OPEN_IND as peripheral: cache the link parameters, classify them and
 * schedule the one-minute move to slow mode unless terminal mode is set. */
void _bleConnParaConnectEvt(const g2_hci_conn_cmpl_evt_t *evt)
{
    PARAM_LOG(4u, 0x10000000u, connect_evt_fn, G2_FW_SINCE(2, 2, 9, 22, 537u, G2_FW_SINCE(2, 2, 7, 14, 0x142u, 0x141u)), opened, opened_short);
    PARAM_LOG(4u, 0x10400000u, connect_evt_fn, G2_FW_SINCE(2, 2, 9, 22, 538u, G2_FW_SINCE(2, 2, 7, 14, 0x143u, 0x142u)), handle_msg, handle_short, evt->handle);
    PARAM_LOG(4u, 0x10400000u, connect_evt_fn, G2_FW_SINCE(2, 2, 9, 22, 539u, G2_FW_SINCE(2, 2, 7, 14, 0x144u, 0x143u)), role_msg, role_short, evt->role);
    PARAM_LOG(4u, 0x11800000u, connect_evt_fn, G2_FW_SINCE(2, 2, 9, 22, 540u, G2_FW_SINCE(2, 2, 7, 14, 0x145u, 0x144u)), peer_msg, peer_short,
              evt->peer_addr[5], evt->peer_addr[4], evt->peer_addr[3],
              evt->peer_addr[2], evt->peer_addr[1], evt->peer_addr[0]);
    PARAM_LOG(4u, 0x10400000u, connect_evt_fn, G2_FW_SINCE(2, 2, 9, 22, 541u, G2_FW_SINCE(2, 2, 7, 14, 0x146u, 0x145u)), interval_msg, interval_short,
              evt->conn_interval * 1250 / 1000);
    PARAM_LOG(4u, 0x10400000u, connect_evt_fn, G2_FW_SINCE(2, 2, 9, 22, 542u, G2_FW_SINCE(2, 2, 7, 14, 0x147u, 0x146u)), latency_msg, latency_short, evt->conn_latency);
    PARAM_LOG(4u, 0x10400000u, connect_evt_fn, G2_FW_SINCE(2, 2, 9, 22, 543u, G2_FW_SINCE(2, 2, 7, 14, 0x148u, 0x147u)), timeout_msg, timeout_short,
              evt->sup_timeout * 10000 / 1000);

    param_state()->conn_interval = evt->conn_interval;
    param_state()->conn_latency = evt->conn_latency;
    param_state()->sup_timeout = evt->sup_timeout;
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    { /* 2.2.9.22 0x47b822: classify the opened link against the fast profile, as _connUpdateFinishInd does */
        const g2_conn_profile_t *fast = (const g2_conn_profile_t *)(const void *)audio_ble_msgtx_table;
        audio_ble_link_fast_922 = (int)evt->conn_interval < 25 && evt->conn_latency == fast->conn_latency;
    }
#endif
    audio_ble_current_conn_mode = (uint8_t)audio_ble_is_conn_params_slow(param_state());
    audio_ble_requested_conn_mode = audio_ble_current_conn_mode;
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    _firstConnectPhaseSet(1u, phase_conn_open); /* 2.2.9.22 0x47b856 (was the flag store) */
#else
    audio_tracepoint_pull_connection_flag_20074f8f = 1u;
#endif

    PARAM_LOG(4u, 0x10800000u, connect_evt_fn, G2_FW_SINCE(2, 2, 9, 22, 553u, G2_FW_SINCE(2, 2, 7, 14, 0x14fu, 0x14eu)), opened_mode, opened_mode_short,
              evt->conn_interval, MODE_NAME(audio_ble_current_conn_mode));
    (void)audio_event_loop_remove_delayed(CONNECT_PARAM_REQ);
    if (settings_get_terminal_mode() == 0u)
        audio_event_loop_push_delayed(CONNECT_PARAM_REQ, MODE_SLOW, 60000u);
}

#if G2_FW_AT_LEAST(2, 2, 7, 14)
extern void ble_diag_link_event(uint8_t link, uint8_t a, uint8_t b, uint8_t c, uint32_t d); /* 2.2.7.14 0x4ba288 */
extern void ble_diag_conn_params_set(uint8_t link, uint16_t interval, uint16_t latency,
                                     uint16_t timeout); /* 2.2.7.14 0x4ba1b6, 2.2.8.4 0x4ba1da, 2.2.9.22 0x4cc614 */

/* 2.2.7.14 0x477a7c (new): HCI status class for the link trace: 3 for
 * 0x23/0x2a (LL procedure collision / different transaction collision),
 * 2 for a peer rejection (0x0c/0x3b), else 0. */
static uint8_t conn_update_status_class_477a7c(uint8_t status)
{
    if (status == 0x23u || status == 0x2au)
        return 3u;
    if (status == HCI_ERR_CMD_DISALLOWED || status == HCI_ERR_UNACCEPT_CONN_INTERVAL)
        return 2u;
    return 0u;
}
#endif

#if G2_FW_AT_LEAST(2, 2, 9, 22)
extern volatile uint8_t audio_ble_pending_conn_mode_922;
extern volatile uint8_t audio_ble_link_fast_922;
void _otaFastRejectTrack(uint8_t mode, uint8_t rejected);
void _firstConnectCycleFinish(uint8_t restart);
int32_t APP_BleFastBudgetAcquire(uint8_t link);
void APP_BleFastBudgetRelease(uint8_t link);
static const char target_hope[] = "conn_params update_event target=%s hope=%s";
static const char target_hope_short[] = "[ble.param]conn_params update_event target=%s hope=%s";
static const char stale_fail[] = "peer/stale conn update failed with status 0x%02x, ignore (no local procedure)";
static const char stale_fail_short[] =
    "[ble.param]peer/stale conn update failed with status 0x%02x, ignore (no local procedure)";
static const char explicit_reject[] = "explicit reject, retry after %d ms";
static const char explicit_reject_short[] = "[ble.param]explicit reject, retry after %d ms";
static const char budget_exceeded[] = "[CPARAM] peer-initiated fast exceeds budget";
static const char budget_exceeded_short[] = "[ble.param][CPARAM] peer-initiated fast exceeds budget";
static const char reconciled[] = "[CPARAM] peer conn update reconciled: phys=%s";
static const char reconciled_short[] = "[ble.param][CPARAM] peer conn update reconciled: phys=%s";

/* Retry with the newest requested mode when a newer request arrived after the one in flight. */
static uint8_t conn_retry_mode_922(void)
{
    return audio_ble_request_gen_922 != audio_ble_sent_gen_922 ? audio_ble_pending_conn_mode_922
                                                               : audio_ble_inflight_conn_mode_922;
}

/* 2.2.9.22 0x47b96c. Peripheral only. A failure with no local procedure in flight is ignored;
 * otherwise it is recorded for the fast throttle and retried (30 s after an explicit reject,
 * else 10 s and the first-connect cycle restarts). A success with nothing in flight is a peer
 * update: reconcile the fast budget and mode with what the link now runs. A success for our own
 * request is checked against the target (slow: interval >= 36; fast: interval < 25 at the fast
 * latency), then retried after 2/4 s or accepted. */
void _connUpdateFinishInd(const g2_hci_conn_update_evt_t *evt)
{
    uint8_t conn_id = (uint8_t)evt->hdr.param;
    uint8_t in_progress;
    uint8_t ok;

    (void)dmGetConnParamPtr();
    PARAM_LOG(4u, 0x10800000u, update_finish_fn, 0x23cu, update_status, update_status_short,
              evt->status, DmConnRole(conn_id));
    PARAM_LOG(4u, 0x10c00000u, update_finish_fn, 0x23du, new_params, new_params_short,
              evt->conn_interval, evt->conn_interval, evt->conn_latency);
    PARAM_LOG(4u, 0x10400000u, update_finish_fn, 0x23eu, interval_msg, interval_short,
              evt->conn_interval * 1250 / 1000);
    PARAM_LOG(4u, 0x10400000u, update_finish_fn, 0x23fu, latency_msg, latency_short, evt->conn_latency);
    PARAM_LOG(4u, 0x10400000u, update_finish_fn, 0x240u, timeout_msg, timeout_short,
              evt->sup_timeout * 10000 / 1000);
    if (DmConnRole(conn_id) != DM_ROLE_SLAVE)
        return;

    const g2_conn_profile_t *slow = (const g2_conn_profile_t *)(const void *)audio_ble_conn_param_slow_profile_784ea0;
    const g2_conn_profile_t *fast = (const g2_conn_profile_t *)(const void *)audio_ble_msgtx_table;
    PARAM_LOG(4u, 0x10800000u, update_finish_fn, 0x247u, target_hope, target_hope_short,
              MODE_NAME(audio_ble_inflight_conn_mode_922), MODE_NAME(audio_ble_requested_conn_mode));
    PARAM_LOG(4u, 0x11800000u, update_finish_fn, 0x248u, new_vs_slow, new_vs_slow_short,
              evt->conn_interval, evt->conn_interval, evt->conn_latency,
              slow->conn_interval_min, slow->conn_interval_max, slow->conn_latency);

    in_progress = conn_update_in_progress;
    if (evt->status != 0u) {
        uint32_t mode;
        if (in_progress == 0u) {
            PARAM_LOG(2u, 0x08400000u, update_finish_fn, 0x254u, stale_fail, stale_fail_short, evt->status);
            return;
        }
        PARAM_LOG(2u, 0x08400000u, update_finish_fn, 0x257u, update_failed, update_failed_short, evt->status);
        _otaFastRejectTrack(audio_ble_inflight_conn_mode_922, 1u);
        /* Link trace: link 1, kind 2, status class, status, attempted mode
         * (1 fast on phone type 3, 2 fast otherwise, 3 slow). */
        if (audio_ble_inflight_conn_mode_922 == MODE_FAST)
            mode = app_ble_phone_type_get_4b8128() == 3u ? 1u : 2u;
        else
            mode = 3u;
        ble_diag_link_event(1u, 2u, conn_update_status_class_477a7c(evt->status), evt->status, mode);
        audio_ble_fast_mode_last_reject_tick = osKernelGetTickCount();
        audio_ble_fast_mode_throttle_enabled = 1u;
        audio_ble_failed_conn_mode_922 = audio_ble_inflight_conn_mode_922;
        audio_ble_explicit_reject_922 =
            evt->status == HCI_ERR_CMD_DISALLOWED || evt->status == HCI_ERR_UNACCEPT_CONN_INTERVAL;
        conn_update_in_progress = 0u;
        (void)audio_event_loop_remove_delayed(CONNECT_PARAM_REQ);
        if (evt->status == HCI_ERR_CMD_DISALLOWED || evt->status == HCI_ERR_UNACCEPT_CONN_INTERVAL) {
            PARAM_LOG(2u, 0x08400000u, update_finish_fn, 0x26eu, explicit_reject, explicit_reject_short, 30000);
            audio_event_loop_push_delayed(CONNECT_PARAM_REQ, conn_retry_mode_922(), 30000u);
            return;
        }
        audio_event_loop_push_delayed(CONNECT_PARAM_REQ, conn_retry_mode_922(), 10000u);
        _firstConnectCycleFinish(0u);
        return;
    }

    param_state()->conn_interval = evt->conn_interval;
    param_state()->conn_latency = evt->conn_latency;
    param_state()->sup_timeout = evt->sup_timeout;
    ble_diag_conn_params_set(1u, evt->conn_interval, evt->conn_latency, evt->sup_timeout);
    audio_ble_link_fast_922 = (int)evt->conn_interval < 25 && evt->conn_latency == fast->conn_latency;

    if (in_progress == 0u) {
        /* Peer-initiated update. */
        audio_ble_current_conn_mode = audio_ble_link_fast_922 != 0u ? MODE_FAST : MODE_SLOW;
        param_state()->is_fast = audio_ble_link_fast_922;
        if (audio_ble_link_fast_922 != 0u) {
            if (APP_BleFastBudgetAcquire(0u) != 0)
                PARAM_LOG(2u, 0x08000000u, update_finish_fn, 0x290u, budget_exceeded, budget_exceeded_short);
        } else {
            APP_BleFastBudgetRelease(0u);
        }
        if (audio_ble_fast_mode_throttle_enabled != 0u &&
            (uint8_t)(audio_ble_failed_conn_mode_922 == MODE_FAST) == (uint8_t)(audio_ble_link_fast_922 != 0u))
            audio_ble_fast_mode_throttle_enabled = 0u;
        if (audio_ble_link_fast_922 != 0u)
            _otaFastRejectTrack(MODE_FAST, 0u);
        PARAM_LOG(3u, 0x0c400000u, update_finish_fn, 0x29du, reconciled, reconciled_short,
                  audio_ble_link_fast_922 != 0u ? mode_fast : mode_slow);
        return;
    }

    if (audio_ble_inflight_conn_mode_922 == MODE_SLOW)
        ok = (int)evt->conn_interval >= 36;
    else
        ok = (int)evt->conn_interval < 25 && evt->conn_latency == fast->conn_latency;
    if (ok == 0u) {
        uint8_t retry;
        PARAM_LOG(1u, 0x04400000u, update_finish_fn, 0x2adu, mode_fail, mode_fail_short,
                  MODE_NAME(audio_ble_inflight_conn_mode_922));
        audio_ble_fast_mode_throttle_enabled = 0u;
        conn_update_in_progress = 0u;
        (void)audio_event_loop_remove_delayed(CONNECT_PARAM_REQ);
        retry = conn_retry_mode_922();
        audio_event_loop_push_delayed(CONNECT_PARAM_REQ, retry, retry == MODE_FAST ? 2000u : 4000u);
    } else {
        audio_ble_current_conn_mode = audio_ble_inflight_conn_mode_922;
        param_state()->is_fast = audio_ble_inflight_conn_mode_922 == MODE_FAST;
        PARAM_LOG(3u, 0x0c400000u, update_finish_fn, 0x2bau, mode_ok, mode_ok_short,
                  MODE_NAME(audio_ble_inflight_conn_mode_922));
        _otaFastRejectTrack(audio_ble_inflight_conn_mode_922, 0u);
        if (audio_ble_inflight_conn_mode_922 == MODE_SLOW)
            APP_BleFastBudgetRelease(0u);
        audio_ble_fast_mode_throttle_enabled = 0u;
        conn_update_in_progress = 0u;
    }
    _firstConnectCycleFinish(ok);
}
#else
/* DM_CONN_UPDATE_IND (2.2.7.14 0x4788cc). As peripheral: accept the update if it reached the
 * requested mode, otherwise retry (30 s after a peer rejection 0x0c/0x3b,
 * 10 s after another failure status, 2/4 s after a wrong-mode success). While
 * the first-connect flag is set, a reached fast mode re-arms the 60 s slow move. */
void _connUpdateFinishInd(const g2_hci_conn_update_evt_t *evt)
{
    uint8_t conn_id = (uint8_t)evt->hdr.param;
    uint8_t rejected;
    uint8_t reached;

    (void)dmGetConnParamPtr();
    PARAM_LOG(4u, 0x10800000u, update_finish_fn, G2_FW_SINCE(2, 2, 7, 14, 0x162u, 0x161u), update_status, update_status_short,
              evt->status, DmConnRole(conn_id));
    PARAM_LOG(4u, 0x10c00000u, update_finish_fn, G2_FW_SINCE(2, 2, 7, 14, 0x163u, 0x162u), new_params, new_params_short,
              evt->conn_interval, evt->conn_interval, evt->conn_latency);
    PARAM_LOG(4u, 0x10400000u, update_finish_fn, G2_FW_SINCE(2, 2, 7, 14, 0x164u, 0x163u), interval_msg, interval_short,
              evt->conn_interval * 1250 / 1000);
    PARAM_LOG(4u, 0x10400000u, update_finish_fn, G2_FW_SINCE(2, 2, 7, 14, 0x165u, 0x164u), latency_msg, latency_short, evt->conn_latency);
    PARAM_LOG(4u, 0x10400000u, update_finish_fn, G2_FW_SINCE(2, 2, 7, 14, 0x166u, 0x165u), timeout_msg, timeout_short,
              evt->sup_timeout * 10000 / 1000);
    if (DmConnRole(conn_id) != DM_ROLE_SLAVE)
        return;

    const g2_conn_profile_t *slow = (const g2_conn_profile_t *)(const void *)audio_ble_conn_param_slow_profile_784ea0;
    PARAM_LOG(4u, 0x10400000u, update_finish_fn, G2_FW_SINCE(2, 2, 7, 14, 0x16au, 0x169u), hope_mode, hope_mode_short,
              MODE_NAME(audio_ble_requested_conn_mode));
    PARAM_LOG(4u, 0x11800000u, update_finish_fn, G2_FW_SINCE(2, 2, 7, 14, 0x16bu, 0x16au), new_vs_slow, new_vs_slow_short,
              evt->conn_interval, evt->conn_interval, evt->conn_latency,
              slow->conn_interval_min, slow->conn_interval_max, slow->conn_latency);

    rejected = 0u;
    if (evt->status != 0u) {
        rejected = 1u;
        PARAM_LOG(2u, 0x08400000u, update_finish_fn, G2_FW_SINCE(2, 2, 7, 14, 0x173u, 0x172u), update_failed, update_failed_short, evt->status);
#if G2_FW_AT_LEAST(2, 2, 7, 14)
        {
            /* Link trace: link 1, kind 2, status class, status, requested mode
             * (1 fast on phone type 3, 2 fast otherwise, 3 slow). */
            uint32_t mode = 3u;
            if (audio_ble_requested_conn_mode == MODE_FAST)
                mode = app_ble_phone_type_get_4b8128() == 3u ? 1u : 2u;
            ble_diag_link_event(1u, 2u, conn_update_status_class_477a7c(evt->status), evt->status, mode);
        }
#endif
        if (evt->status == HCI_ERR_CMD_DISALLOWED || evt->status == HCI_ERR_UNACCEPT_CONN_INTERVAL) {
            PARAM_LOG(2u, 0x08400000u, update_finish_fn, G2_FW_SINCE(2, 2, 7, 14, 0x186u, 0x177u), peer_rejected, peer_rejected_short,
                      evt->status);
            audio_ble_fast_mode_last_reject_tick = osKernelGetTickCount();
            audio_ble_fast_mode_throttle_enabled = 1u;
            audio_ble_connect_request_pending = 0u;
            (void)audio_event_loop_remove_delayed(CONNECT_PARAM_REQ);
            audio_event_loop_push_delayed(CONNECT_PARAM_REQ, audio_ble_requested_conn_mode, 30000u);
            return;
        }
    }

    if (audio_tracepoint_pull_connection_flag_20074f8f != 0u)
        reached = (int)evt->conn_interval < FAST_LIMIT_DEFAULT ? MODE_FAST : MODE_SLOW;
    else
        reached = (int)evt->conn_interval < FAST_LIMIT_FIRST_CONNECT ? MODE_FAST : MODE_SLOW;

    if (reached == audio_ble_requested_conn_mode) {
        param_state()->conn_interval = evt->conn_interval;
        param_state()->conn_latency = evt->conn_latency;
        param_state()->sup_timeout = evt->sup_timeout;
#if G2_FW_AT_LEAST(2, 2, 7, 14)
        /* Correction toward stock (2026-12-04): 2.2.7.14 0x478e12 and 2.2.8.4 0x478e36 record the new
         * parameters in the link diagnostics here; 2.2.6.10 (0x477adc) has no such call. */
        ble_diag_conn_params_set(1u, evt->conn_interval, evt->conn_latency, evt->sup_timeout);
#endif
        audio_ble_current_conn_mode = audio_ble_requested_conn_mode;
        param_state()->is_fast = audio_ble_requested_conn_mode == MODE_FAST;
        PARAM_LOG(3u, 0x0c400000u, update_finish_fn, G2_FW_SINCE(2, 2, 7, 14, 0x1b7u, 0x1a5u), mode_ok, mode_ok_short,
                  MODE_NAME(audio_ble_requested_conn_mode));
        audio_ble_fast_mode_throttle_enabled = 0u;
        audio_ble_connect_request_pending = 0u;
    } else {
        PARAM_LOG(1u, 0x04400000u, update_finish_fn, G2_FW_SINCE(2, 2, 7, 14, 0x19cu, 0x18du), mode_fail, mode_fail_short,
                  MODE_NAME(audio_ble_requested_conn_mode));
        if (rejected) {
            /* The message says 30 s; the stock delay is 10 s. */
            PARAM_LOG(2u, 0x08000000u, update_finish_fn, G2_FW_SINCE(2, 2, 7, 14, 0x1a0u, 0x191u), retry_30s, retry_30s_short);
            audio_ble_fast_mode_last_reject_tick = osKernelGetTickCount();
            audio_ble_fast_mode_throttle_enabled = 1u;
            audio_ble_connect_request_pending = 0u;
            (void)audio_event_loop_remove_delayed(CONNECT_PARAM_REQ);
            audio_event_loop_push_delayed(CONNECT_PARAM_REQ, audio_ble_requested_conn_mode, 10000u);
        } else {
            audio_ble_fast_mode_throttle_enabled = 0u;
            audio_ble_connect_request_pending = 0u;
            (void)audio_event_loop_remove_delayed(CONNECT_PARAM_REQ);
            audio_event_loop_push_delayed(CONNECT_PARAM_REQ, audio_ble_requested_conn_mode,
                                          audio_ble_requested_conn_mode == MODE_FAST ? 2000u : 4000u);
        }
    }

    if (audio_tracepoint_pull_connection_flag_20074f8f != 0u) {
        PARAM_LOG(4u, 0x10400000u, update_finish_fn, G2_FW_SINCE(2, 2, 7, 14, 0x1bfu, 0x1adu), first_connect, first_connect_short,
                  audio_ble_requested_conn_mode);
        if (audio_ble_requested_conn_mode == MODE_SLOW) {
            audio_tracepoint_pull_connection_flag_20074f8f = 0u;
        } else {
            (void)audio_event_loop_remove_delayed(CONNECT_PARAM_REQ);
            audio_event_loop_push_delayed(CONNECT_PARAM_REQ, MODE_SLOW, 60000u);
        }
    }
}
#endif

/* OTA start: clear the first-connect flag and request fast mode immediately
 * (no rejection throttle, unlike APP_ConnectParamESSSetFastMode). */
#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* Stage-1 helpers, defined at the end of this file. */
void _firstConnectPhaseSet(uint8_t enter, const char *reason);
void app_connect_param_pending_mode_set(uint8_t mode);
extern uint8_t audio_ble_ota_fast_reject_count_922;
static const char phase_ota_fast[] = "ota-fast";
#endif
/* 2.2.9.22 0x47c27c: the first-connect phase ends through _firstConnectPhaseSet, the OTA reject
 * count restarts and the fast request is recorded as the newest one. */
void APP_ConnectParamOTASetFastMode(void)
{
    PARAM_LOG(4u, 0x10000000u, ota_fast_fn, G2_FW_SINCE(2, 2, 9, 22, 776u, G2_FW_SINCE(2, 2, 7, 14, 517u, 499u)), ota_fast_msg, ota_fast_short);
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    _firstConnectPhaseSet(0u, phase_ota_fast);
    audio_ble_ota_fast_reject_count_922 = 0u;
    app_connect_param_pending_mode_set(MODE_FAST);
#else
    audio_tracepoint_pull_connection_flag_20074f8f = 0u;
#endif
    (void)audio_event_loop_remove_delayed(CONNECT_PARAM_REQ);
    audio_event_loop_push_delayed(CONNECT_PARAM_REQ, MODE_FAST, 0u);
}

#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* 2.2.9.22 0x47c418. The EVEN_CONN_PARAMS_FAST/SLOW (0xa3/0xa4) events are gone: _connectParamReq_impl
 * 0x47ae4c now picks the profile and calls _bleSlaveConnUpdate itself. A peripheral link close also
 * drops the in-flight update, the fast-link flag and link 0's fast budget. (Stock still computes the
 * appConnCb pointer, now 0x20072a40 + 0x44 * (id - 1), but no case uses it.) */
void APP_ConnectParamHandler(uint8_t event, const g2_wsf_msg_hdr_t *msg)
{
    (void)event;
    if (msg == NULL)
        return;

    switch (msg->event) {
    case DM_CONN_OPEN_IND:
        if (DmConnRole((uint8_t)msg->param) == DM_ROLE_SLAVE)
            _bleConnParaConnectEvt((const g2_hci_conn_cmpl_evt_t *)(const void *)msg);
        break;
    case DM_CONN_CLOSE_IND:
        if (DmConnRole((uint8_t)msg->param) == DM_ROLE_SLAVE) {
            (void)audio_event_loop_remove_delayed(CONNECT_PARAM_REQ);
            conn_update_in_progress = 0u;
            audio_ble_link_fast_922 = 0u;
            APP_BleFastBudgetRelease(0u);
        }
        break;
    case DM_CONN_UPDATE_IND:
        _connUpdateFinishInd((const g2_hci_conn_update_evt_t *)(const void *)msg);
        break;
    case DM_REM_CONN_PARAM_REQ_IND: {
        const g2_hci_rem_conn_param_req_evt_t *req = (const g2_hci_rem_conn_param_req_evt_t *)(const void *)msg;
        PARAM_LOG(4u, 0x10000000u, handler_fn, 0x35fu, peer_initiator, peer_initiator_short);
        PARAM_LOG(4u, 0x11000000u, handler_fn, 0x364u, rem_param_req, rem_param_req_short,
                  req->interval_min, req->interval_max, req->latency, req->timeout);
        break;
    }
    case EVT_SLAVE_CONN_PARAM_REQ: {
        uint8_t mode = (uint8_t)((const g2_conn_param_req_msg_t *)(const void *)msg)->mode;
        PARAM_LOG(4u, 0x10400000u, handler_fn, 0x36au, slave_req, slave_req_short, mode);
        audio_ble_connect_param_request_impl(mode);
        break;
    }
    default:
        break;
    }
}
#else
/* WSF handler for DM connection events and the EVEN_* parameter events. */
/* 2.2.7.14 0x47910c: same logic, log lines moved. */
void APP_ConnectParamHandler(uint8_t event, const g2_wsf_msg_hdr_t *msg)
{
    (void)event;
    if (msg == NULL)
        return;

    g2_app_conn_cb_t *cb = NULL;
    if (msg->param != 0u && msg->param < APP_CONN_MAX + 1u)
        cb = (g2_app_conn_cb_t *)(void *)audio_ble_discovery_connection_records_200717b0 + (msg->param - 1u);

    switch (msg->event) {
    case DM_CONN_OPEN_IND:
        if (DmConnRole((uint8_t)msg->param) == DM_ROLE_SLAVE)
            _bleConnParaConnectEvt((const g2_hci_conn_cmpl_evt_t *)(const void *)msg);
        break;
    case DM_CONN_CLOSE_IND:
        (void)audio_event_loop_remove_delayed(CONNECT_PARAM_REQ);
        audio_ble_connect_request_pending = 0u;
        break;
    case DM_CONN_UPDATE_IND:
        _connUpdateFinishInd((const g2_hci_conn_update_evt_t *)(const void *)msg);
        break;
    case DM_REM_CONN_PARAM_REQ_IND: {
        const g2_hci_rem_conn_param_req_evt_t *req = (const g2_hci_rem_conn_param_req_evt_t *)(const void *)msg;
        PARAM_LOG(4u, 0x10000000u, handler_fn, G2_FW_SINCE(2, 2, 7, 14, 0x250u, 0x23eu), peer_initiator, peer_initiator_short);
        PARAM_LOG(4u, 0x11000000u, handler_fn, G2_FW_SINCE(2, 2, 7, 14, 0x255u, 0x243u), rem_param_req, rem_param_req_short,
                  req->interval_min, req->interval_max, req->latency, req->timeout);
        break;
    }
    case MODE_FAST:
        if (cb == NULL) {
            PARAM_LOG(1u, 0x04400000u, handler_fn, G2_FW_SINCE(2, 2, 7, 14, 0x220u, 0x20eu), fast_invalid, fast_invalid_short, msg->param);
            audio_ble_connect_request_pending = 0u;
            break;
        }
        PARAM_LOG(4u, 0x10400000u, handler_fn, G2_FW_SINCE(2, 2, 7, 14, 0x224u, 0x212u), fast_msg, fast_msg_short, msg);
        if (app_ble_phone_type_get_4b8128() == PHONE_ANDROID) {
            audio_ble_msgtx_table_slot = audio_ble_conn_param_fast_profile_784ec0;
            PARAM_LOG(4u, 0x10800000u, handler_fn, G2_FW_SINCE(2, 2, 7, 14, 0x227u, 0x215u), android_fast, android_fast_short,
                      selected_profile()->conn_interval_min, selected_profile()->conn_interval_max);
            _bleSlaveConnUpdate(MODE_FAST, cb);
        } else {
            audio_ble_msgtx_table_slot = audio_ble_msgtx_table;
            PARAM_LOG(4u, 0x10800000u, handler_fn, G2_FW_SINCE(2, 2, 7, 14, 0x22bu, 0x219u), ios_fast, ios_fast_short,
                      selected_profile()->conn_interval_min, selected_profile()->conn_interval_max);
            _bleSlaveConnUpdate(MODE_FAST, cb);
        }
        audio_ble_requested_conn_mode = MODE_FAST;
        break;
    case MODE_SLOW:
        if (cb == NULL) {
            PARAM_LOG(1u, 0x04400000u, handler_fn, G2_FW_SINCE(2, 2, 7, 14, 0x234u, 0x222u), slow_invalid, slow_invalid_short, msg->param);
            audio_ble_connect_request_pending = 0u;
            break;
        }
        PARAM_LOG(4u, 0x10400000u, handler_fn, G2_FW_SINCE(2, 2, 7, 14, 0x238u, 0x226u), slow_msg, slow_msg_short, msg);
        audio_ble_msgtx_table_slot = audio_ble_conn_param_slow_profile_784ea0;
        PARAM_LOG(4u, 0x10800000u, handler_fn, G2_FW_SINCE(2, 2, 7, 14, 0x23au, 0x228u), set_slow, set_slow_short,
                  selected_profile()->conn_interval_min, selected_profile()->conn_interval_max);
        _bleSlaveConnUpdate(MODE_SLOW, cb);
        audio_ble_requested_conn_mode = MODE_SLOW;
        break;
    case EVT_SLAVE_CONN_PARAM_REQ: {
        uint8_t mode = (uint8_t)((const g2_conn_param_req_msg_t *)(const void *)msg)->mode;
        PARAM_LOG(4u, 0x10400000u, handler_fn, G2_FW_SINCE(2, 2, 7, 14, 0x25bu, 0x249u), slave_req, slave_req_short, mode);
        audio_ble_connect_param_request_impl(mode);
        break;
    }
    default:
        break;
    }
}
#endif

#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* ---- 2.2.9.22 connection-parameter state and helpers (stage 1 of the port) --------------------
 * New in 2.2.9.22 (app_connect_params.c, 0x47a2e2..0x47a6a4). Stage 1 adds the state and the
 * self-contained helpers only; the rewritten callers (_bleSlaveConnUpdate 0x47a6a4,
 * _connUpdateFinishInd 0x47b96c, APP_ConnectParamHandler 0x47c418, the mode setters 0x47c1dc /
 * 0x47c27c / 0x47c2fc / 0x47c378 and ble_state_skip_manual_start 0x47c18c) are not wired yet; see
 * g2/symbols/versions/2.2.9.22/PROGRESS.md. */
extern void vPortEnterCritical(void);                              /* 2.2.9.22 0x443ce0 */
extern void vPortExitCritical(void);                               /* 2.2.9.22 0x443cf8 */
extern uint32_t semantic_OtaTransferActive(void);                  /* 2.2.9.22 0x44ac94 */
extern void audio_uart_ring_wear_persist_48eb32(uint32_t key, uint32_t length,
                                                const void *payload); /* 2.2.9.22 0x47c8ca */

/* RAM 0x20004d82: mode of the request on the air; 0x20004d83: newest requested mode. */
uint8_t audio_ble_inflight_conn_mode_922;
volatile uint8_t audio_ble_pending_conn_mode_922;
/* RAM 0x20076574: tick of the last sent request; 0x20076578: request generation (bumped by every
 * pending-mode set); 0x2007657c: generation captured when the request was sent. */
uint32_t audio_ble_inflight_tick_922;
uint32_t audio_ble_request_gen_922;
uint32_t audio_ble_sent_gen_922;
/* RAM 0x20077321: the link currently runs the fast profile (set by _connUpdateFinishInd). */
volatile uint8_t audio_ble_link_fast_922;
/* RAM 0x20077323: consecutive OTA fast-request rejects; 0x20077324: fast-budget holder bitmask. */
uint8_t audio_ble_ota_fast_reject_count_922;
volatile uint8_t audio_ble_fast_budget_mask_922;

static const char phase_set_fn[] = "_firstConnectPhaseSet";
static const char budget_acquire_fn[] = "APP_BleFastBudgetAcquire";
static const char budget_release_fn[] = "APP_BleFastBudgetRelease";
static const char cycle_finish_fn[] = "_firstConnectCycleFinish";
static const char ota_reject_fn[] = "_otaFastRejectTrack";
static const char phase_enter[] = "enter";
static const char phase_exit[] = "exit";
static const char phase_msg[] = "[CPARAM] first-connect phase %s (%s)";
static const char phase_short[] = "[ble.param][CPARAM] first-connect phase %s (%s)";
static const char capped_msg[] = "[CPARAM] fast capped, defer (link=%d, le=%d)";
static const char capped_short[] = "[ble.param][CPARAM] fast capped, defer (link=%d, le=%d)";
static const char granted_msg[] = "[CPARAM] fast le=%d (cap%d) link=%d";
static const char granted_short[] = "[ble.param][CPARAM] fast le=%d (cap%d) link=%d";
static const char release_msg[] = "[CPARAM] fast budget release link=%d, le=%d";
static const char release_short[] = "[ble.param][CPARAM] fast budget release link=%d, le=%d";
static const char cycle_msg[] = "--> sFirstConnectFlag sCurrentParamsHopeUpdataMode = %d";
static const char cycle_short[] = "[ble.param]--> sFirstConnectFlag sCurrentParamsHopeUpdataMode = %d";
static const char slow_cycle_done[] = "first-slow-cycle-done";
static const char ota_reject_msg[] = "[CPARAM] OTA fast request rejected %d/%d";
static const char ota_reject_short[] = "[ble.param][CPARAM] OTA fast request rejected %d/%d";
/* ROM 0x785888: 32-byte record; the first 8 bytes (zero) are persisted under key 0x10107. */
static const uint32_t ota_reject_record[8] = {0u, 0u, 0u, 0u, 0u, 1u, 1u, 3u};

#define FAST_BUDGET_LINKS 3u
#define FAST_BUDGET_CAP 2
#define OTA_FAST_REJECT_LIMIT 3u

/* 2.2.9.22 0x47a2e2 */
void _firstConnectPhaseSet(uint8_t enter, const char *reason)
{
    if (audio_tracepoint_pull_connection_flag_20074f8f != enter) {
        if (audio_log_flags() & 2u)
            audio_log_extended(3u, module_tag, source_file, phase_set_fn, 0x81u, phase_msg,
                               enter != 0u ? phase_enter : phase_exit, reason);
        if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
            (void)compress_log_output(0x0c800000u, phase_short, phase_short,
                                      enter != 0u ? phase_enter : phase_exit, reason);
    }
    audio_tracepoint_pull_connection_flag_20074f8f = enter;
}

/* 2.2.9.22 0x47a366 */
static uint8_t popcount8(uint8_t bits)
{
    uint8_t count = 0u;
    while (bits != 0u) {
        count = (uint8_t)(count + (bits & 1u));
        bits = (uint8_t)(bits >> 1);
    }
    return count;
}

/* 2.2.9.22 0x47a51a: links holding the fast budget. */
uint8_t APP_BleFastBudgetCount(void)
{
    return popcount8(audio_ble_fast_budget_mask_922);
}

/* 2.2.9.22 0x47a382: 0 when granted (or already held), -3 when FAST_BUDGET_CAP links hold it,
 * -2 for a bad link index. */
int32_t APP_BleFastBudgetAcquire(uint8_t link)
{
    int32_t status;
    if (link >= FAST_BUDGET_LINKS)
        return -2;
    vPortEnterCritical();
    if ((audio_ble_fast_budget_mask_922 & (1u << link)) != 0u) {
        status = 0;
    } else if (popcount8(audio_ble_fast_budget_mask_922) >= FAST_BUDGET_CAP) {
        status = -3;
    } else {
        audio_ble_fast_budget_mask_922 = (uint8_t)(audio_ble_fast_budget_mask_922 | (1u << link));
        status = 0;
    }
    vPortExitCritical();
    if (status == -3) {
        PARAM_LOG(3u, 0x0c800000u, budget_acquire_fn, 0xa3u, capped_msg, capped_short, link,
                  APP_BleFastBudgetCount());
    } else {
        PARAM_LOG(3u, 0x0cc00000u, budget_acquire_fn, 0xa5u, granted_msg, granted_short,
                  APP_BleFastBudgetCount(), FAST_BUDGET_CAP, link);
    }
    return status;
}

/* 2.2.9.22 0x47a49a */
void APP_BleFastBudgetRelease(uint8_t link)
{
    if (link >= FAST_BUDGET_LINKS)
        return;
    vPortEnterCritical();
    audio_ble_fast_budget_mask_922 = (uint8_t)(audio_ble_fast_budget_mask_922 & ~(1u << link));
    vPortExitCritical();
    PARAM_LOG(4u, 0x10800000u, budget_release_fn, 0xb2u, release_msg, release_short, link,
              APP_BleFastBudgetCount());
}

/* 2.2.9.22 0x47a528: end of a first-connect cycle. After the slow cycle the phase ends;
 * otherwise schedule the 60 s slow request and, when the link is not already fast and a restart
 * was asked for, an immediate fast request. */
void _firstConnectCycleFinish(uint8_t restart)
{
    if (audio_tracepoint_pull_connection_flag_20074f8f == 0u)
        return;
    PARAM_LOG(4u, 0x10400000u, cycle_finish_fn, 0xc2u, cycle_msg, cycle_short,
              audio_ble_requested_conn_mode);
    if (audio_ble_requested_conn_mode == MODE_SLOW) {
        _firstConnectPhaseSet(0u, slow_cycle_done);
        return;
    }
    if (restart != 0u) {
        (void)audio_event_loop_remove_delayed(CONNECT_PARAM_REQ);
        audio_event_loop_push_delayed(CONNECT_PARAM_REQ, MODE_SLOW, 60000u);
        if (audio_ble_link_fast_922 == 0u)
            audio_event_loop_push_delayed(CONNECT_PARAM_REQ, MODE_FAST, 0u);
    } else {
        audio_event_loop_push_delayed(CONNECT_PARAM_REQ, MODE_SLOW, 60000u);
    }
}

/* 2.2.9.22 0x47a5de: count OTA fast requests the central rejected; after three in a row
 * persist a trace record (key 0x10107) and start over. */
void _otaFastRejectTrack(uint8_t mode, uint8_t rejected)
{
    uint32_t record[8];
    if (semantic_OtaTransferActive() == 0u || mode != MODE_FAST)
        return;
    if (rejected == 0u) {
        audio_ble_ota_fast_reject_count_922 = 0u;
        return;
    }
    audio_ble_ota_fast_reject_count_922++;
    PARAM_LOG(1u, 0x04800000u, ota_reject_fn, 0xe0u, ota_reject_msg, ota_reject_short,
              audio_ble_ota_fast_reject_count_922, OTA_FAST_REJECT_LIMIT);
    if (audio_ble_ota_fast_reject_count_922 >= OTA_FAST_REJECT_LIMIT) {
        __builtin_memcpy(record, ota_reject_record, sizeof(record));
        audio_uart_ring_wear_persist_48eb32(0x10107u, 8u, record);
        audio_ble_ota_fast_reject_count_922 = 0u;
    }
}

/* 2.2.9.22 0x47a686: record the newest requested mode and bump the request generation, so a
 * retry in _connUpdateFinishInd sends the newest request instead of the one in flight. */
void app_connect_param_pending_mode_set(uint8_t mode)
{
    vPortEnterCritical();
    audio_ble_pending_conn_mode_922 = mode;
    audio_ble_request_gen_922++;
    vPortExitCritical();
}

/* 2.2.9.22 0x47c362 */
uint8_t app_connect_param_link_is_fast(void)
{
    return audio_ble_link_fast_922;
}

/* 2.2.9.22 0x47c378 (caller: _otaAcceptedRxMark 0x44645a, keep-fast during an OTA transfer).
 * 1 "deferred:in-progress" while an update has been on the air for less than 45 s; 2
 * "deferred:reject-backoff" within 30 s of an explicit peer reject of a fast request (while the
 * throttle is on); otherwise records fast as the newest request and queues it now (0 "queued"). */
uint8_t conn_param_set_mode_a3_47c378(void)
{
    if (conn_update_in_progress != 0u &&
        osKernelGetTickCount() - audio_ble_inflight_tick_922 < CONN_UPDATE_STUCK_MS + 1u)
        return 1u;
    if (audio_ble_fast_mode_throttle_enabled != 0u && audio_ble_fast_mode_last_reject_tick != 0u &&
        audio_ble_failed_conn_mode_922 == MODE_FAST && audio_ble_explicit_reject_922 != 0u &&
        osKernelGetTickCount() - audio_ble_fast_mode_last_reject_tick < 30000u)
        return 2u;
    app_connect_param_pending_mode_set(MODE_FAST);
    (void)audio_event_loop_remove_delayed(CONNECT_PARAM_REQ);
    audio_event_loop_push_delayed(CONNECT_PARAM_REQ, MODE_FAST, 0u);
    return 0u;
}
#endif /* G2_FW_AT_LEAST(2, 2, 9, 22) */
