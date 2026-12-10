/* BLE central (ring master) message path, stock
 * D:\01_workspace\s200_ap510b_iar_git\platform\ble\app_ble_central.c.
 * Native 0x4a02e8..0x4a1518 and 0x4a1660..0x4a19ba:
 *   _masterConnect 0x4a02e8, dmDiscCancel 0x4a04fa, _bleMasterGetCB 0x4a0530 (2.2.7.14 0x4a1df4: stride and log lines only),
 *   _masterProcMsg 0x4a06d4, _masterMaybeNotifyRingConnectFailure 0x4a1660,
 *   _masterConnectEventRetry 0x4a1840.
 *
 * _masterProcMsg is the central half of the BLE application WSF handler
 * (ring_dm_event_dispatch 0x4a19c0 calls it before APP_BleRingProcMsg). It
 * consumes Cordio ATT/DM callback events for the master link plus the
 * product EVEN_MASTER_* messages (0xae..0xb4) posted by APP_Master*Event.
 * Ring link states (_SetRingLinkState): 0 idle, 1 opening, 2 connected,
 * 3 local disconnecting, 4 hand-switch disconnect, 5 open cancelled, 6 unpair. */
#include <stdint.h>
#include <stddef.h>
#include "../../include/g2_fw_version.h"
#if G2_FW_AT_LEAST(2, 2, 7, 14)
#include "../ble-diag/ble_diag_stats.h"
#endif
/* Cordio appConnCb_t row size: 0x30, 0x44 from 2.2.7.14 (array 0x200717b0 -> 0x20071680;
 * 20 bytes appended, the 0x00..0x2f fields keep their offsets). */
#ifndef APP_CONN_CB_STRIDE
#define APP_CONN_CB_STRIDE G2_FW_SINCE(2, 2, 7, 14, 0x44u, 0x30u)
#endif

/* wsfMsgHdr_t plus the event bodies this handler reads. */
typedef struct {
    uint16_t param;  /* +0 connection id for DM/ATT events */
    uint8_t event;   /* +2 */
    uint8_t status;  /* +3 */
} g2_wsf_msg_hdr_t;

typedef union {
    g2_wsf_msg_hdr_t hdr;
    struct { /* hciLeConnCmplEvt_t (DM_CONN_OPEN_IND) */
        g2_wsf_msg_hdr_t hdr;
        uint8_t status, reserved5;
        uint16_t handle;          /* +6 */
        uint8_t role, addr_type;  /* +8, +9 */
        uint8_t peer_addr[6];     /* +10 */
        uint16_t conn_interval;   /* +16, 1.25 ms units */
    } open;
    struct { /* hciDisconnectCmplEvt_t (DM_CONN_CLOSE_IND) */
        g2_wsf_msg_hdr_t hdr;
        uint8_t status, reserved5;
        uint16_t handle;          /* +6 */
        uint8_t reason;           /* +8 HCI error code */
    } close;
    struct { /* hciLeConnUpdateCmplEvt_t (DM_CONN_UPDATE_IND) */
        g2_wsf_msg_hdr_t hdr;
        uint8_t status, reserved5; /* +4 */
        uint16_t handle;          /* +6 */
        uint16_t conn_interval;   /* +8 */
    } update;
    struct { /* hciReadRssiCmdCmplEvt_t (DM_CONN_READ_RSSI_IND) */
        g2_wsf_msg_hdr_t hdr;
        uint8_t status, reserved5;
        uint16_t handle;          /* +6 */
        int8_t rssi;              /* +8 */
    } rssi;
    struct { /* attEvt_t (ATT_MTU_UPDATE_IND) */
        g2_wsf_msg_hdr_t hdr;
        uint8_t *value;           /* +4 */
        uint16_t value_len;       /* +8 */
        uint16_t handle;          /* +10 */
        uint8_t continuing, reserved13;
        uint16_t mtu;             /* +14 */
    } att;
    struct { /* 12-byte EVEN_MASTER_* message built by APP_Master*Event */
        g2_wsf_msg_hdr_t hdr;
        const uint8_t *addr;      /* +4 UNPAIR_DEV: addr[6] then addr type */
        uint16_t value;           /* +8 connect state / disconnect flags / scan state */
    } even;
} g2_master_msg_t;
_Static_assert(offsetof(g2_master_msg_t, open.conn_interval) == 16u, "hciLeConnCmplEvt_t");
_Static_assert(offsetof(g2_master_msg_t, att.mtu) == 14u, "attEvt_t mtu");
_Static_assert(offsetof(g2_master_msg_t, even.value) == 8u, "EVEN_MASTER message");

/* Master context (pointer cell RAM 0x200742fc, also shadowed at 0x20074304). */
typedef struct {
    uint8_t reserved_00[0x55];
    uint8_t conn_id;     /* +0x55 MConnId, 0 when no master link */
    uint8_t handler_id;  /* +0x56 WSF handler for EVEN_MASTER_* messages */
    uint8_t reserved_57[2];
    uint8_t flag_59;     /* +0x59 cleared on every connect attempt */
} g2_ble_master_ctx_t;

/* Master connection parameters (pointer cell RAM 0x20074300). */
typedef struct {
    uint8_t reserved_00[4];
    void *db_handle;     /* +0x04 appDbHdl_t of a bonded record, or NULL */
    uint8_t addr_type;   /* +0x08 */
    uint8_t addr[6];     /* +0x09 target address, LSB first */
    uint8_t reserved_0f[6];
    uint8_t flag_15;     /* +0x15 cleared on every connect attempt */
    uint8_t reserved_16[0x0e];
    uint16_t mtu;        /* +0x24 negotiated ATT MTU */
} g2_ble_master_conn_t;
_Static_assert(offsetof(g2_ble_master_conn_t, flag_15) == 0x15u, "conn cfg flag");
_Static_assert(offsetof(g2_ble_master_conn_t, mtu) == 0x24u, "conn cfg mtu");

/* appMasterCfg_t at ROM 0x78c9e4: {0xa0, 0x80, 10000 ms, discMode 0, scanType 1}. */
typedef struct {
    uint16_t scan_interval;
    uint16_t scan_window;
    uint16_t scan_duration;
    uint8_t disc_mode;
    uint8_t scan_type;
} g2_app_master_cfg_t;

enum {
    ATTC_READ_RSP = 0x05, ATTC_WRITE_RSP = 0x09, ATTC_WRITE_CMD_RSP = 0x0a,
    ATTC_HANDLE_VALUE_NTF = 0x0d, ATTC_HANDLE_VALUE_IND = 0x0e,
    ATTS_DB_HASH_CALC_CMPL_IND = 0x15, ATT_MTU_UPDATE_IND = 0x16,
    DM_SCAN_START_IND = 0x24, DM_SCAN_STOP_IND = 0x25, DM_SCAN_REPORT_IND = 0x26,
    DM_CONN_OPEN_IND = 0x27, DM_CONN_CLOSE_IND = 0x28, DM_CONN_UPDATE_IND = 0x29,
    DM_SEC_ENCRYPT_FAIL_IND = 0x2d, DM_CONN_READ_RSSI_IND = 0x39,
    EVEN_MASTER_CONNECT_EVT = 0xae, EVEN_MASTER_DISCONNECT_EVT = 0xaf,
    EVEN_MASTER_CONNECT_CANCEL_EVT = 0xb0, EVEN_MASTER_UNPAIR_DEV_EVT = 0xb1,
    EVEN_MASTER_SCAN_EVT = 0xb2, EVEN_MASTER_READ_RSSI_EVT = 0xb3,
    EVEN_MASTER_SET_PHY_EVT = 0xb4,
    EVEN_MASTER_RING_STALL_TICK_EVT = G2_FW_SINCE(2, 3, 0, 24, 0xc5, 0xc4), EVEN_MASTER_RING_STALL_ARM_EVT = G2_FW_SINCE(2, 3, 0, 24, 0xc6, 0xc5), /* 2.2.9.22; 2.3.0.24 renumbers 0xc0.. by +1 */
    EVEN_MASTER_RING_CPARAM_EVT = G2_FW_SINCE(2, 3, 0, 24, 0xc1, 0xc0), /* 2.2.9.22 ring track/idle conn params */
    EVEN_MASTER_RECONN_EVT = G2_FW_SINCE(2, 3, 0, 24, 0xc2, 0xc1), /* 2.2.9.22 dense timeout (0xfe) / reconnect kick */
    EVEN_MASTER_PEER_RING_UNPAIR_REQ_EVT = G2_FW_SINCE(2, 3, 0, 24, 0xc8, 0xc7), /* 2.2.9.22 peer arm asks the master to unpair the ring */
    EVEN_MASTER_RING_TOUCH_ARM_EVT = G2_FW_SINCE(2, 3, 0, 24, 0xc9, 0xc8), EVEN_MASTER_RING_TOUCH_TICK_EVT = G2_FW_SINCE(2, 3, 0, 24, 0xca, 0xc9) /* 2.2.9.22 Ring Touch */
};
enum { DM_ROLE_MASTER = 0u };
enum { HCI_ERR_CONN_TIMEOUT = 0x08u, HCI_ERR_CONN_FAIL = 0x3eu };
/* EVEN_MASTER_DISCONNECT_EVT flag bits (APP_MasterConnectEvent / UnpairConnId). */
enum { DISC_FLAG_DISCONNECT = 0x002u, DISC_FLAG_UNPAIR = 0x040u, DISC_FLAG_BY_LOCAL = 0x100u };
enum { RING_LINK_IDLE = 0u, RING_LINK_OPENING = 1u, RING_LINK_CONNECTED = 2u,
       RING_LINK_LOCAL_DISCONNECTING = 3u, RING_LINK_SWITCH_DISCONNECTING = 4u,
       RING_LINK_OPEN_CANCELLED = 5u, RING_LINK_UNPAIRING = 6u };
#define RING_CONN_EVENT_TICK_KEY 0x10102u  /* event-report key, ROM pool 0x4a15bc */

extern g2_ble_master_ctx_t *audio_ble_master_context;      /* RAM 0x200742fc */
extern g2_ble_master_conn_t *audio_ble_master_mode_slot;   /* RAM 0x20074300 */
extern g2_ble_master_ctx_t *audio_ble_master_state_shadow; /* RAM 0x20074304 */
extern uint8_t *g2_ble_master_conn_ccb;                     /* RAM 0x200742f8, row of 0x200717b0 */
extern uint8_t audio_ble_atts_connection_rows[];            /* RAM 0x200717b0, 0x30-byte rows */
extern uint32_t g2_ble_master_short_interval_tick;          /* RAM 0x2007430c */
extern volatile uint16_t audio_ble_master_connect_wait;     /* RAM 0x20074f18 retry count */
extern volatile uint8_t audio_ble_master_failure_notify;    /* RAM 0x20074f82 */
extern volatile uint8_t audio_ble_master_failure_count;     /* RAM 0x20074f83 */
extern volatile uint8_t audio_ble_master_connection_flag;   /* RAM 0x20074f84 auto-retry */
extern volatile uint8_t audio_ble_ring_link_state;          /* RAM 0x20074f85 */
extern volatile uint8_t audio_ble_master_open_connection;   /* RAM 0x20074f86 */
extern volatile uint8_t audio_ble_master_publish_flag;      /* RAM 0x20074f88 */
extern volatile uint8_t audio_ble_master_link_ready;        /* RAM 0x20074f89 */
extern uint8_t audio_ble_master_target_address[6];          /* RAM 0x200003c0 */
extern const g2_app_master_cfg_t audio_ble_master_registration_table; /* ROM 0x78c9e4 */

extern uint32_t audio_log_flags(void); /* 0x43d0ce */
extern void audio_log_extended(uint8_t, const char *, const char *, const char *, uint32_t, const char *, ...); /* 0x43d574 */
extern uint32_t compress_log_output(uint32_t, const char *, const char *, ...);
extern void *audio_queue_copy_bytes(void *dst, const void *src, uint32_t len);      /* 0x439be4 */
extern void audio_uart_buffer_zero(void *dst, uint32_t len, uint32_t fill);         /* 0x43c0e4 */
extern void elog_hexdump_43dacc(const char *name, uint32_t width, const uint8_t *buf, uint32_t size);
extern uint32_t osKernelGetTickCount(void);
extern void fw_event_loop_push_delayed(void (*callback)(void), uint32_t argument, uint32_t delay_ms);
extern uint32_t fw_event_loop_remove_delayed(void (*callback)(void));
#include "../ble-ring/ble_ring_link_reason.h"
extern void _SetRingLinkState(uint8_t state, g2_ring_link_reason_t reason);
extern const char *_ringLinkStateName(uint8_t state);
extern void ring_master_reconnect(const g2_master_msg_t *msg);
extern void ring_master_scan_start(const g2_master_msg_t *msg);
extern void _bleMasterScanStop(const g2_master_msg_t *msg);
extern void _bleMasterScanReport(const g2_master_msg_t *msg);
extern void _masterScan(uint8_t state);
extern void _masterConnectCancel(uint8_t conn_id);
extern void central_emit_ring_link_event_004a153c(uint8_t event);
extern void central_publish_ring_link_ready_work_004a285c(void);
extern void central_schedule_master_connect_004a2618(uint32_t delay_ms, uint8_t from_retry);
extern void APP_MasterClearRingConnectFailureNotifyAfterRetry(void);
extern uint32_t PB_TxEncodeNotifyRingConnectInfo(uint32_t reason);
#if G2_FW_AT_LEAST(2, 2, 9, 22)
extern void RING_ConnectPolicyResetRingConnectInfoThrottle(uint8_t quiet); /* 2.2.9.22 0x4aceb6 */
extern uint8_t ble_storm_active_4ad1ee(void);                             /* 2.2.9.22 0x4ad1ee */
extern void _ringStallArmOnBleTask(void);                                  /* 2.2.9.22 0x4ad4f8 */
extern void _ringStallDisarm(void);                                        /* 2.2.9.22 0x4ade0e */
extern void _ringStallOnRx(uint8_t status);                                /* 2.2.9.22 0x4ade8c */
extern uint8_t ble_att_agg_enabled(void);                                  /* 2.2.9.22 0x4c846e */
extern void ble_att_agg_track(uint8_t,uint8_t,uint8_t,uint16_t,uint8_t);   /* 2.2.9.22 0x4c831e */
extern void ble_att_agg_close(uint8_t,uint8_t,uint8_t,uint16_t);           /* 2.2.9.22 0x4c842e */
extern void _ringStallTick(void);                                          /* 2.2.9.22 0x4adf28 */
extern void _ringTouchArmOnBleTask(void);                                  /* 2.2.9.22 0x4ad664 */
extern void _ringTouchTick(void);                                          /* 2.2.9.22 0x4ad918 */
extern void ble_master_ring_cparam_update_done(uint8_t status, uint16_t interval); /* 2.2.9.22 0x4afcca */
extern void ble_master_ring_cparam_evt_c0(uint16_t param);                 /* 2.2.9.22 0x4b0f40 case */
extern void ble_master_reconn_evt_c1(uint16_t param);                      /* 2.2.9.22 0x4b0d50 case */
extern void ble_storm_note_failure_4adffc(uint8_t reason);                 /* 2.2.9.22 0x4adffc */
extern uint8_t ble_storm_note_suppressed_4ad1c0(void);                     /* 2.2.9.22 0x4ad1c0 */
extern void APP_BleReconnRetryReset(void);                                 /* 2.2.9.22 0x4b2328 */
#else
extern void RING_ConnectPolicyResetRingConnectInfoThrottle(void);
#endif
extern void thread_ble_wsf_tx_complete_notify(void);
extern int32_t Thread_MsgRxFromBle(uint32_t id, const void *bytes, uint32_t length);
extern void rpc_system_ble_status_sync_4b82e8(uint8_t state);
extern void ring_wear_state_reset_4728a0(void);
extern uint32_t ring_set_phy_process_472596(uint8_t conn_id);
extern void audio_uart_ring_wear_persist_48eb32(uint32_t key, uint32_t length, const void *payload);
extern uint8_t *audio_setting_unit_record_get_466010(void);
extern void audio_uart_ring_unpair_publish_hand_4661a6(void);
extern const uint8_t *AppMasterSecGetAddr(void);
extern void AppMasterSecClearAddr(void);
extern void *audio_ble_pair_record_find_47ad74(uint8_t addr_type, const uint8_t *addr); /* AppDbFindByAddr */
extern uint8_t app_db_paired_count_47a676(uint8_t role);
#if G2_FW_AT_LEAST(2, 2, 7, 14)
/* 2.2.7.14 reports whether the bond clear was confirmed in NVM. */
extern uint8_t ble_pair_record_remove_47b59c(uint8_t addr_type, const uint8_t *addr);
extern void APP_MasterReadRssiEvent(void); /* 2.2.7.14 0x4a3d80 */
#else
extern void ble_pair_record_remove_47b59c(uint8_t addr_type, const uint8_t *addr);
#endif
extern void app_conn_close_4bb04a(uint8_t conn_id); /* DmConnClose(DM_CLIENT_ID_APP, id, 0x13) */
extern uint8_t AppConnOpen(uint8_t addr_type, const uint8_t *addr, void *db_handle);
extern uint8_t DmConnRole(uint8_t conn_id);
extern const uint8_t *DmConnPeerAddr(uint8_t conn_id);
extern void DmConnReadRssi(uint8_t conn_id);
extern void DmConnSetScanInterval(uint16_t scan_interval, uint16_t scan_window);
extern uint8_t GattValueUpdate(const g2_ble_master_ctx_t *ctx, const g2_master_msg_t *msg);

static const char module_tag[] = "ble.master"; /* ROM 0x78a028 */
static const char source_file[] = G2_STOCK_ROOT "\\platform\\ble\\app_ble_central.c"; /* ROM 0x6ff9b8 */
static const char fn_connect[] = "_masterConnect";                       /* ROM 0x784d10 */
static const char fn_get_cb[] = "_bleMasterGetCB";                       /* ROM 0x784d20 */
static const char fn_proc_msg[] = "_masterProcMsg";                       /* ROM 0x784d30 */
static const char fn_maybe_notify[] = "_masterMaybeNotifyRingConnectFailure"; /* ROM 0x747184 */
static const char fn_retry[] = "_masterConnectEventRetry";               /* ROM 0x768e10 */

/* Stock log macro: extended text when flag bit 1 is set, "[ble.master]"-prefixed
 * compressed record when bit 0 or 2 is set. mask = level << 26 | argc << 22. */
#define MASTER_LOG(level, fn, line, mask, fmt, ...) do { \
    if (audio_log_flags() & 2u) \
        audio_log_extended((level), module_tag, source_file, (fn), (line), fmt, ##__VA_ARGS__); \
    if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u)) \
        (void)compress_log_output((mask), "[ble.master]" fmt, "[ble.master]" fmt, ##__VA_ARGS__); \
} while (0)

void _masterMaybeNotifyRingConnectFailure(uint8_t reason);
void _masterConnectEventRetry(uint8_t reason);

#define EVT_CB(fn) ((void (*)(void))(fn))

#if G2_FW_AT_LEAST(2, 2, 10, 10)
/* 2.2.10.10 [RETARGET] pending connect (added span 0x4ae3d8..0x4ae540). When the retarget close
 * lands while app_ble.c has just executed a stack reset (0x4cb868), the connect to the new target
 * is deferred to DM_RESET_CMPL_IND ("reset-cmpl") or to the 10 s fallback timer (event 0xcd). */
enum { DM_RESET_CMPL_IND = 0x20, EVEN_MASTER_RETARGET_FALLBACK_EVT = G2_FW_SINCE(2, 3, 0, 24, 0xce, 0xcd) };
typedef struct {
    uint16_t param;   /* +0 */
    uint8_t event;    /* +2 */
    uint8_t status;   /* +3 */
    uint32_t addr;    /* +4 */
    uint16_t value;   /* +8 */
} g2_retarget_msg_t;
_Static_assert(sizeof(g2_retarget_msg_t) == 12u, "WsfMsgAlloc(12)");
extern uint8_t app_ble_recov_recent_4cb868(void);          /* 2.2.10.10 0x4cb868 */
extern void *WsfMsgAlloc(uint16_t length);                 /* 2.2.10.10 0x4d77f6 */
extern void WsfMsgSend(uint8_t handler, void *message);    /* 2.2.10.10 0x4d7812 */
volatile uint8_t ble_master_retarget_pending;               /* RAM 0x20077375 */
extern volatile uint8_t g2_ring_cancel_guard_fires;         /* RAM 0x20077374, defined with the cancel guard */
extern void app_ble_phone_link_flag_clear_4c9cba(void);    /* 2.2.10.10 0x4c9cba */
static const char fn_retarget_consume[] = "_retargetPendingConsume";

/* 0x4ae50a: fallback timer, posts event 0xcd to the master handler; re-arms in 1 s on alloc failure. */
void ble_master_retarget_fallback_4ae50a(void)
{
    g2_retarget_msg_t *msg = (g2_retarget_msg_t *)WsfMsgAlloc(sizeof *msg);
    if (msg != NULL) {
        msg->event = EVEN_MASTER_RETARGET_FALLBACK_EVT;
        msg->value = 0u;
        WsfMsgSend(audio_ble_master_context->handler_id, msg);
    } else {
        fw_event_loop_push_delayed(ble_master_retarget_fallback_4ae50a, 0u, 1000u);
    }
}

/* 0x4ae3d8 */
/* 2.3.0.24 0x4aeb4c (FUN_004ae3d8): only the app_ble_central.c log lines move. */
static void _retargetPendingConsume(const char *reason)
{
    if (ble_master_retarget_pending == 0u)
        return;
    (void)fw_event_loop_remove_delayed(ble_master_retarget_fallback_4ae50a);
    if (audio_ble_ring_link_state != 0u) {
        ble_master_retarget_pending = 0u;
        MASTER_LOG(3u, fn_retarget_consume, G2_FW_SINCE(2, 3, 2, 14, 337u, G2_FW_SINCE(2, 3, 0, 24, 338u, 319u)), 0x0c800000u, "[RETARGET] pending dropped (%s, state=%u)",
                   reason, audio_ble_ring_link_state);
    } else if (app_ble_recov_recent_4cb868() != 0u) {
        fw_event_loop_push_delayed(ble_master_retarget_fallback_4ae50a, 0u, 10000u);
        MASTER_LOG(3u, fn_retarget_consume, G2_FW_SINCE(2, 3, 2, 14, 343u, G2_FW_SINCE(2, 3, 0, 24, 344u, 325u)), 0x0c400000u, "[RETARGET] pending re-armed (%s, still resetting)", reason);
    } else {
        ble_master_retarget_pending = 0u;
        MASTER_LOG(3u, fn_retarget_consume, G2_FW_SINCE(2, 3, 2, 14, 347u, G2_FW_SINCE(2, 3, 0, 24, 348u, 329u)), 0x0c400000u, "[RETARGET] deferred connect (%s)", reason);
        central_schedule_master_connect_004a2618(0u, 0u);
    }
}
#endif

#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* 2.2.9.22 retry rework R3: _masterConnect 0x4af15c and _ringConnOpenCommon 0x4aed10. */
extern uint32_t audio_uart_ring_active(void);              /* 922 0x4b2fec owner check */
extern void vPortEnterCritical(void);                      /* 922 0x443ce0 */
extern void vPortExitCritical(void);                       /* 922 0x443cf8 */
extern void _reconnStop(const char *by);                   /* 922 0x4b2598 */
extern void APP_BleScanRestoreAdvIfNeeded(void);           /* 922 0x4b28b4 */
extern uint16_t APP_BleReconnRetryGet(void);               /* 922 0x4b23a0 */
extern void APP_BleSceneRetryInc(void);                    /* 922 0x4b2420 */
extern uint16_t APP_BleSceneRetryGet(void);                /* 922 0x4b242c */
extern int32_t APP_BleAdvSuppress(uint8_t reason, uint32_t max_ms); /* 922 0x473fd8 */
extern uint8_t audio_ble_app_adv_state(void);              /* 922 0x4c62dc AppSlaveIsAdvertising */
extern void AppAdvStop(void);                              /* 922 0x4c425e */
extern void AppScanStop(void);                             /* 922 0x51793a */
extern int32_t g2_lfs_memcmp(const void *a, const void *b, uint32_t len); /* 922 0x47cebc memcmp */
extern uint32_t audio_uart_ring_mac_ready(void);                   /* 922 0x4b3b54 APP_MasterRingMacIsSet */
extern void audio_ble_master_cleanup_ring_unpair_4a2c9c(const uint8_t *remove_record); /* 922 0x4b3780 */
#define BLE_ADV_SUPPRESS_SCAN_WINDOW 1u
/* Set by APP_MasterTryReconnectRingByScene, taken here under the critical section. */
volatile uint8_t g2_ble_scene_connect_pending;             /* RAM 0x200772fa */
static const char fn_conn_open[] = "_ringConnOpenCommon";  /* ROM 0x7a6dd4 */
static const uint8_t ring_addr_none[6];                    /* ROM 0x7b6920 */
#define MASTER_LOG_NS(...) do { if (ble_storm_note_suppressed_4ad1c0() == 0u) MASTER_LOG(__VA_ARGS__); } while (0)

#if G2_FW_AT_LEAST(2, 2, 10, 10)
uint8_t ble_master_adv_starve_gap_4b41ac(uint8_t stamp);   /* 2.2.10.10 0x4b41ac */
extern void ble_reconn_guard_or_restore_4b2618(void);       /* 2.2.10.10 0x4b44f4 */
#endif

/* 0x4AED10: open the ring link (scan_hit: from a scan report). Returns the connection id or 0. */
/* 2.3.0.24 0x4b0f38 (_ringConnOpenCommon, row FUN_004aed10): only the app_ble_central.c lines move (+19) */
uint8_t _ringConnOpenCommon(uint8_t scan_hit)
{
    g2_ble_master_conn_t *conn = audio_ble_master_mode_slot;
    uint8_t *ctx = (uint8_t *)(void *)audio_ble_master_context;
    if (audio_uart_ring_active() == 0u) {
        MASTER_LOG_NS(2u, fn_conn_open, G2_FW_SINCE(2, 3, 2, 14, 1780u, G2_FW_SINCE(2, 3, 0, 24, 1781u, G2_FW_SINCE(2, 2, 10, 10, 1762u, 1414u))), 0x08000000u, "[LE] connOpen: not owner anymore, stop");
        conn->flag_15 = 0u;
        audio_ble_master_context->flag_59 = 0u;
        if (ctx[0x58u] != 0u)
            AppScanStop();
        _reconnStop("not-owner");
        APP_BleScanRestoreAdvIfNeeded();
        return 0u;
    }
    if (g2_lfs_memcmp(audio_ble_master_target_address, ring_addr_none, 6u) == 0) {
        MASTER_LOG_NS(2u, fn_conn_open, G2_FW_SINCE(2, 3, 2, 14, 1801u, G2_FW_SINCE(2, 3, 0, 24, 1802u, G2_FW_SINCE(2, 2, 10, 10, 1783u, 1435u))), 0x08000000u, "[LE] connOpen skipped: target cleared (unpaired)");
        conn->flag_15 = 0u;
        audio_ble_master_context->flag_59 = 0u;
        _reconnStop("target-cleared");
        APP_BleScanRestoreAdvIfNeeded();
        return 0u;
    }
#if G2_FW_AT_LEAST(2, 2, 10, 10)
    if (ble_master_adv_starve_gap_4b41ac(1u) != 0u) { /* 2.2.10.10 0x4b08d6 */
        MASTER_LOG_NS(3u, fn_conn_open, G2_FW_SINCE(2, 3, 2, 14, 1814u, G2_FW_SINCE(2, 3, 0, 24, 1815u, 1796u)), 0x0c000000u, "[LE] connOpen deferred (adv-starve gap)");
        if (audio_ble_ring_link_state == RING_LINK_OPENING && audio_ble_master_open_connection == 0u)
            _SetRingLinkState(RING_LINK_IDLE, RING_LINK_REASON(RING_LINK_REASON_CONNECT_OPEN_FAIL, "connOpen deferred"));
        ble_reconn_guard_or_restore_4b2618();
        return 0u;
    }
#endif
    (void)APP_BleAdvSuppress(BLE_ADV_SUPPRESS_SCAN_WINDOW, 15000u);
    if (audio_ble_app_adv_state() != 0u) {
        if (scan_hit != 0u)
            MASTER_LOG_NS(3u, fn_conn_open, G2_FW_SINCE(2, 3, 2, 14, 1835u, G2_FW_SINCE(2, 3, 0, 24, 1836u, G2_FW_SINCE(2, 2, 10, 10, 1817u, 1452u))), 0x0c000000u, "[LE] adv->initiate (scan hit)");
        else
            MASTER_LOG_NS(3u, fn_conn_open, G2_FW_SINCE(2, 3, 2, 14, 1837u, G2_FW_SINCE(2, 3, 0, 24, 1838u, G2_FW_SINCE(2, 2, 10, 10, 1819u, 1454u))), 0x0c000000u, "[LE] adv->initiate");
        AppAdvStop();
    }
    if (audio_ble_ring_link_state != RING_LINK_OPENING)
        _SetRingLinkState(RING_LINK_OPENING, RING_LINK_REASON(RING_LINK_REASON_CONNECT_OPEN, "_masterConnect: AppConnOpen"));
    uint8_t src = (APP_BleReconnRetryGet() != 0u || audio_ble_master_connection_flag != 0u) ? 1u : 0u;
    ble_diag_connect_start(2u, src);
    uint8_t conn_id = AppConnOpen(conn->addr_type, conn->addr, conn->db_handle);
    uint32_t addr_hi = ((uint32_t)conn->addr[5] << 24) | ((uint32_t)conn->addr[4] << 16) |
                       ((uint32_t)conn->addr[3] << 8) | conn->addr[2];
    uint32_t addr_lo = ((uint32_t)conn->addr[1] << 8) | conn->addr[0];
    if (scan_hit != 0u)
        MASTER_LOG_NS(3u, fn_conn_open, G2_FW_SINCE(2, 3, 2, 14, 1871u, G2_FW_SINCE(2, 3, 0, 24, 1872u, G2_FW_SINCE(2, 2, 10, 10, 1853u, 1488u))), 0x0d000000u, "[LE] AppConnOpen(scan-hit) addr=%08x%04x connId=%d src=%d",
                      addr_hi, addr_lo, conn_id, src);
    else
        MASTER_LOG_NS(3u, fn_conn_open, G2_FW_SINCE(2, 3, 2, 14, 1874u, G2_FW_SINCE(2, 3, 0, 24, 1875u, G2_FW_SINCE(2, 2, 10, 10, 1856u, 1491u))), 0x0d000000u, "[LE] AppConnOpen(direct) addr=%08x%04x connId=%d src=%d",
                      addr_hi, addr_lo, conn_id, src);
    audio_ble_master_context->flag_59 = 0u;
    conn->flag_15 = 0u;
    if (conn_id != 0u) {
        /* A 4 s guard cancels an OPEN that never completes. */
        audio_ble_master_open_connection = conn_id;
        (void)fw_event_loop_remove_delayed(EVT_CB(_masterConnectCancel));
        fw_event_loop_push_delayed(EVT_CB(_masterConnectCancel), conn_id, 4000u);
        return conn_id;
    }
    BLE_DIAG_CONNECT_FAIL(2u, 7u, 0u, APP_BleReconnRetryGet());
    if (scan_hit != 0u)
        MASTER_LOG_NS(1u, fn_conn_open, G2_FW_SINCE(2, 3, 2, 14, 1895u, G2_FW_SINCE(2, 3, 0, 24, 1896u, G2_FW_SINCE(2, 2, 10, 10, 1877u, 1512u))), 0x04000000u, "[LE] AppConnOpen(scan-hit) rejected: connId=NONE");
    else
        MASTER_LOG_NS(1u, fn_conn_open, G2_FW_SINCE(2, 3, 2, 14, 1897u, G2_FW_SINCE(2, 3, 0, 24, 1898u, G2_FW_SINCE(2, 2, 10, 10, 1879u, 1514u))), 0x04000000u, "[LE] AppConnOpen(direct) rejected: connId=NONE");
    ble_storm_note_failure_4adffc(0u);
    _SetRingLinkState(RING_LINK_IDLE, RING_LINK_REASON(RING_LINK_REASON_CONNECT_OPEN_FAIL, "_masterConnect: AppConnOpen failed"));
    APP_BleScanRestoreAdvIfNeeded();
    return 0u;
}

/* 0x4AF15C */
/* 2.3.0.24 0x4b142c (_masterConnect): only the app_ble_central.c log lines move. */
void _masterConnect(uint8_t event)
{
    if (!(event & 1u))
        return;
    MASTER_LOG(4u, fn_connect, G2_FW_SINCE(2, 3, 2, 14, 1916u, G2_FW_SINCE(2, 3, 0, 24, 1917u, G2_FW_SINCE(2, 2, 10, 10, 1898u, 1533u))), 0x10000000u, "_masterConnect: APP_BLE_MASTER_CONNECT_EVT");
    if (audio_uart_ring_active() == 0u) {
        MASTER_LOG_NS(2u, fn_connect, G2_FW_SINCE(2, 3, 2, 14, 1920u, G2_FW_SINCE(2, 3, 0, 24, 1921u, G2_FW_SINCE(2, 2, 10, 10, 1902u, 1537u))), 0x08000000u, "[RECONN] _masterConnect: not owner anymore, stop");
        _reconnStop("not-owner");
        return;
    }
    vPortEnterCritical();
    uint8_t scene = g2_ble_scene_connect_pending;
    g2_ble_scene_connect_pending = 0u;
    vPortExitCritical();
    if (scene != 0u) {
        if (APP_BleReconnRetryGet() >= 11u)
            APP_BleReconnRetryReset();
        APP_BleSceneRetryInc();
        MASTER_LOG_NS(3u, fn_connect, G2_FW_SINCE(2, 3, 2, 14, 1938u, G2_FW_SINCE(2, 3, 0, 24, 1939u, G2_FW_SINCE(2, 2, 10, 10, 1920u, 1555u))), 0x0c400000u, "[SCENE] retry=%d", APP_BleSceneRetryGet());
    }
    if (audio_ble_ring_link_state == RING_LINK_OPENING) {
        MASTER_LOG_NS(3u, fn_connect, G2_FW_SINCE(2, 3, 2, 14, 1945u, G2_FW_SINCE(2, 3, 0, 24, 1946u, G2_FW_SINCE(2, 2, 10, 10, 1927u, 1562u))), 0x0c000000u, "_masterConnect: already OPENING, return");
        return;
    }
    _SetRingLinkState(RING_LINK_OPENING, RING_LINK_REASON(RING_LINK_REASON_CONNECT_OPEN, "_masterConnect: AppConnOpen"));
    g2_ble_master_conn_t *conn = audio_ble_master_mode_slot;
    conn->addr_type = 1u;
    (void)audio_queue_copy_bytes(conn->addr, audio_ble_master_target_address, 6u);
    void *db_handle = audio_ble_pair_record_find_47ad74(conn->addr_type, conn->addr);
    if (db_handle != NULL)
        MASTER_LOG_NS(3u, fn_connect, G2_FW_SINCE(2, 3, 2, 14, 1957u, G2_FW_SINCE(2, 3, 0, 24, 1958u, G2_FW_SINCE(2, 2, 10, 10, 1939u, 1574u))), 0x0d800000u,
                      "_masterConnect: Found paired record, device address %02X:%02X:%02X:%02X:%02X:%02X",
                      conn->addr[5], conn->addr[4], conn->addr[3], conn->addr[2], conn->addr[1], conn->addr[0]);
    conn->db_handle = db_handle;
    DmConnSetScanInterval(audio_ble_master_registration_table.scan_interval,
                          audio_ble_master_registration_table.scan_window);
    audio_ble_master_publish_flag = 0u;
    audio_ble_master_link_ready = 0u;
    (void)_ringConnOpenCommon(0u);
}
#else
/* 2.2.7.14 0x4a1b58: adds the ble_diag connect start/fail records (0x4a1ce6, 0x4a1d8c). */
void _masterConnect(uint8_t event)
{
    if (!(event & 1u))
        return;
    MASTER_LOG(4u, fn_connect, G2_FW_SINCE(2, 2, 7, 14, 0x1fdu, 0x1d0u), 0x10000000u, "_masterConnect: APP_BLE_MASTER_CONNECT_EVT");
    if (audio_ble_ring_link_state == RING_LINK_OPENING) {
        MASTER_LOG(3u, fn_connect, G2_FW_SINCE(2, 2, 7, 14, 0x203u, 0x1d6u), 0x0c000000u, "_masterConnect: already OPENING, return");
        return;
    }
    _SetRingLinkState(RING_LINK_OPENING, RING_LINK_REASON(RING_LINK_REASON_CONNECT_OPEN, "_masterConnect: AppConnOpen"));
    g2_ble_master_conn_t *conn = audio_ble_master_mode_slot;
    conn->addr_type = 1u;
    (void)audio_queue_copy_bytes(conn->addr, audio_ble_master_target_address, 6u);
    void *db_handle = audio_ble_pair_record_find_47ad74(conn->addr_type, conn->addr);
    if (db_handle != NULL)
        MASTER_LOG(3u, fn_connect, G2_FW_SINCE(2, 2, 7, 14, 0x20eu, 0x1e1u), 0x0d800000u,
                   "_masterConnect: Found paired record, device address %02X:%02X:%02X:%02X:%02X:%02X",
                   conn->addr[5], conn->addr[4], conn->addr[3], conn->addr[2], conn->addr[1], conn->addr[0]);
    conn->db_handle = db_handle;
    DmConnSetScanInterval(audio_ble_master_registration_table.scan_interval,
                          audio_ble_master_registration_table.scan_window);
    audio_ble_master_publish_flag = 0u;
    audio_ble_master_link_ready = 0u;
#if G2_FW_AT_LEAST(2, 2, 7, 14)
    ble_diag_connect_start(2u, (audio_ble_master_connect_wait != 0u ||
                                audio_ble_master_connection_flag != 0u) ? 1u : 0u);
#endif
    uint8_t conn_id = AppConnOpen(conn->addr_type, conn->addr, conn->db_handle);
    MASTER_LOG(4u, fn_connect, G2_FW_SINCE(2, 2, 7, 14, 0x21du, 0x1eau), 0x10400000u, "_masterConnect: master connId = %d", conn_id);
    audio_ble_master_context->flag_59 = 0u;
    conn->flag_15 = 0u;
    if (conn_id == 0u) {
#if G2_FW_AT_LEAST(2, 2, 7, 14)
        BLE_DIAG_CONNECT_FAIL(2u, 7u, 0u, audio_ble_master_connect_wait);
#endif
        _SetRingLinkState(RING_LINK_IDLE, RING_LINK_REASON(RING_LINK_REASON_CONNECT_OPEN_FAIL, "_masterConnect: AppConnOpen failed"));
        return;
    }
    /* A 4 s guard cancels an OPEN that never completes. */
    audio_ble_master_open_connection = conn_id;
    (void)fw_event_loop_remove_delayed(EVT_CB(_masterConnectCancel));
    fw_event_loop_push_delayed(EVT_CB(_masterConnectCancel), conn_id, 4000u);
}
#endif

/* Read/notification responses on the master link go to the GATT client cache.
 * The stock body tests the result and does nothing with it. */
void dmDiscCancel(const g2_master_msg_t *msg)
{
    if (msg->hdr.status == 0u)
        (void)GattValueUpdate(audio_ble_master_state_shadow, msg);
}

#if G2_FW_AT_LEAST(2, 2, 7, 14)
/* 2.2.7.14 0x4a1d9c (replaces dmDiscCancel): a failed read/notify response is
 * logged as a GATT error, a good one goes to the GATT client cache. */
void master_gatt_value_rsp(const g2_master_msg_t *msg)
{
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    /* 2.2.9.22 0x4AF3BC: ring stall rx note, then the ATT aggregation request/response
     * accounting for link 0 (as in _bleSlaveProcMsg for link 1). */
    _ringStallOnRx(msg->hdr.status); /* 922 0x4af3c2 */
    const uint8_t agg = ble_att_agg_enabled() == 0u ? 1u : 0u;
    if (msg->hdr.status != 0u) {
        ble_diag_gatt_error(2u, msg->hdr.status, msg->hdr.event, msg->att.handle,
                            audio_ble_master_mode_slot->mtu);
        if (agg != 0u)
            ble_att_agg_track(0u, (uint8_t)msg->hdr.param, msg->hdr.event, msg->att.handle,
                              msg->hdr.status);
    } else if (agg != 0u) {
        ble_att_agg_close(0u, (uint8_t)msg->hdr.param, msg->hdr.event, msg->att.handle);
    }
#else
    if (msg->hdr.status != 0u)
        ble_diag_gatt_error(2u, msg->hdr.status, msg->hdr.event, msg->att.handle,
                            audio_ble_master_mode_slot->mtu);
#endif
    if (msg->hdr.status == 0u)
        (void)GattValueUpdate(audio_ble_master_state_shadow, msg);
}

/* 2.2.7.14 0x4a0f78: connection-update failure class. */
uint8_t master_update_status_class(uint8_t status)
{
    if (status == 0x23u || status == 0x2au)
        return 3u;
    if (status == 0x0cu || status == 0x3bu)
        return 2u;
    return 0u;
}

/* 2.2.7.14 0x4a0fa2: disconnect reason class. */
uint8_t master_close_reason_class(uint8_t reason)
{
    if (reason == 0x3eu)
        return 3u;
    if (reason == 0x3du || reason == 0x05u || reason == 0x06u)
        return 5u;
    return 7u;
}

/* 2.2.7.14: master link interval, latency and supervision timeout as last
 * opened/updated, packed into the disconnect diagnostics. */
volatile uint16_t master_conn_interval; /* RAM 0x200757b8 */
volatile uint16_t master_conn_latency;  /* RAM 0x200757ba */
volatile uint16_t master_conn_timeout;  /* RAM 0x200757bc */
#endif

/* 2.2.9.22 0x4AF444: unchanged body, lines 608/609 -> 1666/1667. */
void _bleMasterGetCB(const g2_master_msg_t *msg)
{
    g2_ble_master_conn_ccb = audio_ble_atts_connection_rows + (uint32_t)msg->hdr.param * APP_CONN_CB_STRIDE - APP_CONN_CB_STRIDE;
    audio_ble_master_context->conn_id = (uint8_t)msg->hdr.param;
    MASTER_LOG(4u, fn_get_cb, G2_FW_SINCE(2, 3, 2, 14, 2049u, G2_FW_SINCE(2, 3, 0, 24, 2050u, G2_FW_SINCE(2, 2, 10, 10, 2031u, G2_FW_SINCE(2, 2, 9, 22, 1666u, G2_FW_SINCE(2, 2, 7, 14, 0x260u, 0x221u))))), 0x10400000u, "MASTER ble_connect = 0x%x", g2_ble_master_conn_ccb);
    MASTER_LOG(4u, fn_get_cb, G2_FW_SINCE(2, 3, 2, 14, 2050u, G2_FW_SINCE(2, 3, 0, 24, 2051u, G2_FW_SINCE(2, 2, 10, 10, 2032u, G2_FW_SINCE(2, 2, 9, 22, 1667u, G2_FW_SINCE(2, 2, 7, 14, 0x261u, 0x222u))))), 0x10400000u, "MASTER MConnId = 0x%x", audio_ble_master_context->conn_id);
}

#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* 2.2.9.22 _masterProcMsg DM_CONN_CLOSE_IND (0x4afe6a..0x4b04de). The cancel intent (0x200772f7) recorded by
 * EVEN_MASTER_CONNECT_CANCEL_EVT turns a cancelled open into an unpair (1), switch (2) or retarget (3) close;
 * an abnormal close feeds the reconnect modes (guard resumes guard, idle enters dense) before the retry. */
extern volatile uint8_t ble_master_cancel_intent_922;                       /* RAM 0x200772f7 */
extern volatile uint8_t g2_reconn_mode;                                     /* RAM 0x20077307 */
extern void ble_ring_touch_reset_4ad61c(void);                              /* 0x4ad61c */
extern void ble_ring_cparam_reset_on_close(void);                           /* 0x4aff3e..0x4aff66 */
extern void ble_switch_pending_clear_on_close(void);                        /* 0x4aff2e..0x4aff3a */
extern uint16_t ble_switch_take_receipt(uint8_t ring_id[6]);                /* 0x4b0278..0x4b0298 */
extern void RPC_RingSwitchDiscReceiptToPeer(uint16_t tx_id, const uint8_t *ring_id); /* 0x47e222 */
extern void _reconnEnterDense(void);                                        /* 0x4b2448 */
extern void APP_BleScanRetryReset(void);                                    /* 0x4b2254 */
extern void APP_BleSceneRetryReset(void);                                   /* 0x4b23b8 */
extern int32_t APP_BleAdvUnsuppress(uint8_t reason);                        /* 0x47408c */
extern int32_t APP_BleFastBudgetAcquire(uint8_t link);                      /* 0x47a382 */
extern uint8_t g2_ring_cparam_current, g2_ring_cparam_inflight, g2_ring_cparam_queued; /* 0x200772fb/0x20004d7d/0x20004d7e */
#if G2_FW_AT_LEAST(2, 3, 0, 24)
extern void ble_ring_cparam_on_conn_open(void);
#endif
extern void _reconnEnterGuard(void);                                        /* 0x4b24d8 */
#if G2_FW_AT_LEAST(2, 2, 10, 10)
uint8_t ble_master_adv_starve_blocks_4b4184(void);
#endif
extern void audio_uart_ring_unpair_commit_hand_466016(void);                /* 922 0x486632 */
extern void audio_ble_status_reply(uint8_t status);                         /* 922 0x47ee3c UX_SendBLEStatusReply */
extern uint32_t audio_ring_address_is_unset_4a26e8(const uint8_t *address); /* 922 0x4b2d78 */
extern void RPC_RingUnpairReqToMaster(const uint8_t *ring_id, uint8_t flag); /* 922 0x47e308 */
extern uint8_t audio_uart_device_role_get(void);                            /* 922 0x45cfdc */
/* 922 0x4B3718: forget the stored ring MAC (hand record +12 -> all 0xff) and commit. The master arm
 * publishes the setting and replies BLE status 0; the other arm asks the master to unpair ring_id
 * (or the forgotten MAC when ring_id is NULL) unless that address is unset. */
void ble_master_unpair_forget_ring_4b3718(const uint8_t *ring_id)
{
    uint8_t old_mac[6];
    (void)audio_queue_copy_bytes(old_mac, audio_setting_unit_record_get_466010() + 12u, 6u);
    audio_uart_buffer_zero(audio_setting_unit_record_get_466010() + 12u, 6u, 0xffu);
    audio_uart_ring_unpair_commit_hand_466016();
    if (audio_uart_device_role_get() == 1u) {
        audio_uart_ring_unpair_publish_hand_4661a6();
        audio_ble_status_reply(0u);
        return;
    }
    const uint8_t *target = ring_id != NULL ? ring_id : old_mac;
    if (audio_ring_address_is_unset_4a26e8(target) == 0u)
        RPC_RingUnpairReqToMaster(target, ring_id != NULL ? 1u : 0u);
}
static void master_conn_close(const g2_master_msg_t *msg, uint8_t conn_id)
{
    MASTER_LOG(4u, fn_proc_msg, G2_FW_SINCE(2, 3, 2, 14, 2366u, G2_FW_SINCE(2, 3, 0, 24, 2371u, G2_FW_SINCE(2, 2, 10, 10, 2309u, 1935u))), 0x10800000u, "DM_CONN_CLOSE_IND connId = %d, role = %d",
               conn_id, DmConnRole(conn_id));
    if (conn_id == 0u || DmConnRole(conn_id) != DM_ROLE_MASTER)
        return;
    (void)fw_event_loop_remove_delayed(APP_MasterReadRssiEvent);
    RING_ConnectPolicyResetRingConnectInfoThrottle(ble_storm_active_4ad1ee());
    uint8_t previous = audio_ble_ring_link_state;
    uint8_t intent = ble_master_cancel_intent_922;
    ble_master_cancel_intent_922 = 0u;
    _ringStallDisarm();
    ble_ring_touch_reset_4ad61c();
    audio_ble_master_context->conn_id = 0u;
    audio_ble_master_open_connection = 0u;
#if G2_FW_AT_LEAST(2, 2, 10, 10)
    g2_ring_cancel_guard_fires = 0u; /* 2.2.10.10 0x4b1ac6 */
    app_ble_phone_link_flag_clear_4c9cba(); /* 2.2.10.10 0x4b1acc */
    /* 2.2.10.10 0x4b1ad0: a CANCELLING close with switch intent keeps the switch pending as well */
    if (audio_ble_ring_link_state != RING_LINK_SWITCH_DISCONNECTING &&
        !(previous == RING_LINK_OPEN_CANCELLED && intent == 2u))
        ble_switch_pending_clear_on_close();
#else
    if (audio_ble_ring_link_state != RING_LINK_SWITCH_DISCONNECTING)
        ble_switch_pending_clear_on_close();
#endif
    ble_ring_cparam_reset_on_close();
    g2_ble_master_short_interval_tick = 0u;
    ring_wear_state_reset_4728a0();
    (void)fw_event_loop_remove_delayed(EVT_CB(_masterConnectCancel));
    uint8_t reason = msg->close.reason != 0u ? msg->close.reason : HCI_ERR_CONN_TIMEOUT;
    {
        uint8_t cls;
        if (previous == RING_LINK_OPEN_CANCELLED)
            cls = intent != 0u ? 4u : 2u;
        else if (previous == RING_LINK_UNPAIRING || previous == RING_LINK_LOCAL_DISCONNECTING ||
                 previous == RING_LINK_SWITCH_DISCONNECTING)
            cls = 4u;
        else
            cls = master_close_reason_class(msg->close.reason);
        uint32_t params = ((uint32_t)master_conn_interval << 20) |
                          (((uint32_t)master_conn_latency << 11) & 0xff800u) |
                          ((((uint32_t)master_conn_timeout / 10u) << 2) & 0x7fcu);
        ble_diag_link_close(2u, msg->close.reason, cls, params);
        BLE_DIAG_CONNECT_FAIL(2u, cls, msg->close.reason, APP_BleReconnRetryGet());
    }
    (void)fw_event_loop_remove_delayed(EVT_CB(PB_TxEncodeNotifyRingConnectInfo));
    (void)fw_event_loop_remove_delayed(central_publish_ring_link_ready_work_004a285c);
    if (previous != RING_LINK_OPEN_CANCELLED && audio_ble_master_link_ready != 0u) {
        rpc_system_ble_status_sync_4b82e8(2u);
        audio_ble_master_link_ready = 0u;
    } else if (previous != RING_LINK_OPEN_CANCELLED) {
        MASTER_LOG_NS(3u, fn_proc_msg, G2_FW_SINCE(2, 3, 2, 14, 2479u, G2_FW_SINCE(2, 3, 0, 24, 2484u, G2_FW_SINCE(2, 2, 10, 10, 2422u, 2039u))), 0x0c000000u, "Skip RING_DISCONNECTED notify: link never reached GATT ready");
    }
    MASTER_LOG_NS(3u, fn_proc_msg, G2_FW_SINCE(2, 3, 2, 14, 2488u, G2_FW_SINCE(2, 3, 0, 24, 2493u, G2_FW_SINCE(2, 2, 10, 10, 2431u, 2043u))), 0x0cc00000u, ">>> DM_ROLE_MASTER disconnect connId=%d reason=0x%x preState=%s <<<",
                  conn_id, msg->close.reason, _ringLinkStateName(previous));
    uint8_t kind = previous;
    if (previous == RING_LINK_OPEN_CANCELLED) {
        if (intent == 1u)
            kind = RING_LINK_UNPAIRING;
        else if (intent == 2u)
            kind = RING_LINK_SWITCH_DISCONNECTING;
    }
    if (kind == RING_LINK_UNPAIRING) {
        const uint8_t *addr = AppMasterSecGetAddr();
        uint8_t cleared = addr != NULL ? ble_pair_record_remove_47b59c(addr[6], addr) : 1u;
        if (cleared != 0u)
            AppMasterSecClearAddr();
        else
            MASTER_LOG(1u, fn_proc_msg, G2_FW_SINCE(2, 3, 2, 14, 2517u, G2_FW_SINCE(2, 3, 0, 24, 2522u, G2_FW_SINCE(2, 2, 10, 10, 2460u, 2072u))), 0x04000000u,
                       "[RingUnpair] bond clear FAILED (NVM not confirmed) - keeping unpair context for retry");
        APP_MasterClearRingConnectFailureNotifyAfterRetry();
        APP_BleReconnRetryReset();
        _reconnStop("unpair");
        _SetRingLinkState(RING_LINK_IDLE, RING_LINK_REASON(RING_LINK_REASON_UNPAIR_CLOSE, "unpair-close"));
        return;
    }
    if (!(previous == RING_LINK_OPEN_CANCELLED && intent == 3u))
        _masterMaybeNotifyRingConnectFailure(reason);
    if (kind == RING_LINK_LOCAL_DISCONNECTING) {
        MASTER_LOG(3u, fn_proc_msg, G2_FW_SINCE(2, 3, 2, 14, 2540u, G2_FW_SINCE(2, 3, 0, 24, 2545u, G2_FW_SINCE(2, 2, 10, 10, 2483u, 2095u))), 0x0c000000u, "Connection terminated by local");
        APP_MasterClearRingConnectFailureNotifyAfterRetry();
        APP_BleReconnRetryReset();
        _reconnStop("local-disconnect");
        central_emit_ring_link_event_004a153c(4u);
        audio_ble_master_publish_flag = 0u;
        _SetRingLinkState(RING_LINK_IDLE, RING_LINK_REASON(RING_LINK_REASON_LOCAL_DISCONNECT_CLOSE, "local-disconnect-close"));
        return;
    }
    if (kind == RING_LINK_SWITCH_DISCONNECTING) {
        uint8_t ring_id[6];
        MASTER_LOG(3u, fn_proc_msg, G2_FW_SINCE(2, 3, 2, 14, 2548u, G2_FW_SINCE(2, 3, 0, 24, 2553u, G2_FW_SINCE(2, 2, 10, 10, 2491u, 2103u))), 0x0c000000u, "Connection terminated by hand switch, silent for app notify");
        uint16_t tx_id = ble_switch_take_receipt(ring_id);
        APP_MasterClearRingConnectFailureNotifyAfterRetry();
        APP_BleReconnRetryReset();
        _reconnStop("switch-disconnect");
        audio_ble_master_publish_flag = 0u;
        _SetRingLinkState(RING_LINK_IDLE, RING_LINK_REASON(RING_LINK_REASON_SWITCH_DISCONNECT_CLOSE, "switch-disconnect-close"));
        RPC_RingSwitchDiscReceiptToPeer(tx_id, ring_id);
        return;
    }
    if (previous == RING_LINK_OPEN_CANCELLED && intent == 3u) {
        MASTER_LOG(3u, fn_proc_msg, G2_FW_SINCE(2, 3, 2, 14, 2576u, G2_FW_SINCE(2, 3, 0, 24, 2581u, G2_FW_SINCE(2, 2, 10, 10, 2519u, 2131u))), 0x0c000000u, "[RETARGET] old link closed, now connect current target");
        APP_MasterClearRingConnectFailureNotifyAfterRetry();
        APP_BleReconnRetryReset();
        audio_ble_master_publish_flag = 0u;
        _SetRingLinkState(RING_LINK_IDLE, RING_LINK_REASON(RING_LINK_REASON_RETARGET_CLOSE, "retarget-close"));
#if G2_FW_AT_LEAST(2, 2, 10, 10)
        if (app_ble_recov_recent_4cb868() != 0u) { /* 2.2.10.10 0x4b1f1c */
            ble_master_retarget_pending = 1u;
            (void)fw_event_loop_remove_delayed(ble_master_retarget_fallback_4ae50a);
            fw_event_loop_push_delayed(ble_master_retarget_fallback_4ae50a, 0u, 10000u);
            MASTER_LOG(3u, fn_proc_msg, G2_FW_SINCE(2, 3, 2, 14, 2590u, G2_FW_SINCE(2, 3, 0, 24, 2595u, 2533u)), 0x0c000000u, "[RETARGET] stack resetting, defer connect to reset-complete");
            return;
        }
#endif
        central_schedule_master_connect_004a2618(0u, 0u);
        return;
    }
    if (previous == RING_LINK_OPEN_CANCELLED)
        MASTER_LOG_NS(3u, fn_proc_msg, G2_FW_SINCE(2, 3, 2, 14, 2600u, G2_FW_SINCE(2, 3, 0, 24, 2605u, G2_FW_SINCE(2, 2, 10, 10, 2543u, 2143u))), 0x0c400000u, "OPEN timeout cancel, will retry with count=%d",
                      APP_BleReconnRetryGet());
    else
        MASTER_LOG_NS(3u, fn_proc_msg, G2_FW_SINCE(2, 3, 2, 14, 2603u, G2_FW_SINCE(2, 3, 0, 24, 2608u, G2_FW_SINCE(2, 2, 10, 10, 2546u, 2146u))), 0x0c800000u,
                      "Connection closed unexpectedly (reason=0x%02x), will retry with count=%d",
                      msg->close.reason, APP_BleReconnRetryGet());
    central_emit_ring_link_event_004a153c(audio_ble_master_publish_flag != 0u ? 4u : 5u);
    audio_ble_master_publish_flag = 0u;
    _SetRingLinkState(RING_LINK_IDLE,
                      previous == RING_LINK_OPEN_CANCELLED ? RING_LINK_REASON(RING_LINK_REASON_CANCEL_CLOSE, "cancel-close") : RING_LINK_REASON(RING_LINK_REASON_ABNORMAL_CLOSE, "abnormal-close"));
    if (g2_reconn_mode == 2u) {
        ble_storm_note_failure_4adffc(reason);
        MASTER_LOG_NS(3u, fn_proc_msg, G2_FW_SINCE(2, 3, 2, 14, 2622u, G2_FW_SINCE(2, 3, 0, 24, 2627u, G2_FW_SINCE(2, 2, 10, 10, 2565u, 2165u))), 0x0c400000u, "[RECONN] guard attempt failed (0x%02x), resume guard", reason);
        _reconnEnterGuard();
        return;
    }
#if G2_FW_AT_LEAST(2, 2, 10, 10)
    if (ble_master_adv_starve_blocks_4b4184() != 0u) { /* 2.2.10.10 0x4b2118 */
        ble_storm_note_failure_4adffc(reason);
        MASTER_LOG_NS(3u, fn_proc_msg, G2_FW_SINCE(2, 3, 2, 14, 2632u, G2_FW_SINCE(2, 3, 0, 24, 2637u, 2575u)), 0x0c400000u, "[RECONN] close (0x%02x), adv-starve -> guard", reason);
        _reconnEnterGuard();
        return;
    }
#endif
    if (g2_reconn_mode == 0u)
        _reconnEnterDense();
    _masterConnectEventRetry(reason);
    APP_BleScanRestoreAdvIfNeeded();
}
#else
static void master_conn_close(const g2_master_msg_t *msg, uint8_t conn_id)
{
    MASTER_LOG(4u, fn_proc_msg, G2_FW_SINCE(2, 2, 7, 14, 0x306u, 0x298u), 0x10800000u, "DM_CONN_CLOSE_IND connId = %d, role = %d",
               conn_id, DmConnRole(conn_id));
    if (conn_id == 0u || DmConnRole(conn_id) != DM_ROLE_MASTER)
        return;
#if G2_FW_AT_LEAST(2, 2, 7, 14)
    (void)fw_event_loop_remove_delayed(APP_MasterReadRssiEvent);
#endif
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    RING_ConnectPolicyResetRingConnectInfoThrottle(ble_storm_active_4ad1ee()); /* 0x4afef0..0x4afef6 */
    _ringStallDisarm(); /* 0x4aff0c */
#else
    RING_ConnectPolicyResetRingConnectInfoThrottle();
#endif
    uint8_t previous = audio_ble_ring_link_state;
    audio_ble_master_context->conn_id = 0u;
    audio_ble_master_open_connection = 0u;
    g2_ble_master_short_interval_tick = 0u;
    ring_wear_state_reset_4728a0();
    (void)fw_event_loop_remove_delayed(EVT_CB(_masterConnectCancel));
    uint8_t reason = msg->close.reason != 0u ? msg->close.reason : HCI_ERR_CONN_TIMEOUT;
#if G2_FW_AT_LEAST(2, 2, 7, 14)
    {   /* 2.2.7.14 _masterProcMsg 0x4a1f8c DM_CONN_CLOSE_IND diagnostics */
        uint8_t cls;
        if (previous == RING_LINK_OPEN_CANCELLED)
            cls = 2u;
        else if (previous == RING_LINK_UNPAIRING || previous == RING_LINK_LOCAL_DISCONNECTING ||
                 previous == RING_LINK_SWITCH_DISCONNECTING)
            cls = 4u;
        else
            cls = master_close_reason_class(msg->close.reason);
        uint32_t params = ((uint32_t)master_conn_interval << 20) |
                          (((uint32_t)master_conn_latency << 11) & 0xff800u) |
                          ((((uint32_t)master_conn_timeout / 10u) << 2) & 0x7fcu);
        ble_diag_link_close(2u, msg->close.reason, cls, params);
        BLE_DIAG_CONNECT_FAIL(2u, cls, msg->close.reason, audio_ble_master_connect_wait);
    }
#endif
    (void)fw_event_loop_remove_delayed(EVT_CB(PB_TxEncodeNotifyRingConnectInfo));
    (void)fw_event_loop_remove_delayed(central_publish_ring_link_ready_work_004a285c);
    if (previous != RING_LINK_OPEN_CANCELLED && audio_ble_master_link_ready != 0u) {
        rpc_system_ble_status_sync_4b82e8(2u);
        audio_ble_master_link_ready = 0u;
    } else if (previous != RING_LINK_OPEN_CANCELLED) {
        MASTER_LOG(3u, fn_proc_msg, G2_FW_SINCE(2, 2, 7, 14, 0x343u, 0x2b8u), 0x0c000000u,
                   "Skip RING_DISCONNECTED notify: link never reached GATT ready");
    }
    MASTER_LOG(3u, fn_proc_msg, G2_FW_SINCE(2, 2, 7, 14, 0x346u, 0x2bbu), 0x0cc00000u,
               ">>> DM_ROLE_MASTER disconnect connId=%d reason=0x%x preState=%s <<<",
               conn_id, msg->close.reason, _ringLinkStateName(previous));

    if (previous == RING_LINK_UNPAIRING) {
        const uint8_t *addr = AppMasterSecGetAddr();
#if G2_FW_AT_LEAST(2, 2, 7, 14)
        /* Keep the unpair context when the bond clear was not confirmed. */
        uint8_t cleared = addr != NULL ? ble_pair_record_remove_47b59c(addr[6], addr) : 1u;
        if (cleared != 0u)
            AppMasterSecClearAddr();
        else
            MASTER_LOG(1u, fn_proc_msg, 852u, 0x04000000u,
                       "[RingUnpair] bond clear FAILED (NVM not confirmed) - keeping unpair context for retry");
#else
        if (addr != NULL)
            ble_pair_record_remove_47b59c(addr[6], addr);
        AppMasterSecClearAddr();
#endif
        APP_MasterClearRingConnectFailureNotifyAfterRetry();
        audio_ble_master_connect_wait = 0u;
        _SetRingLinkState(RING_LINK_IDLE, RING_LINK_REASON(RING_LINK_REASON_UNPAIR_CLOSE, "unpair-close"));
        return;
    }
    _masterMaybeNotifyRingConnectFailure(reason);
    if (previous == RING_LINK_LOCAL_DISCONNECTING) {
        MASTER_LOG(3u, fn_proc_msg, G2_FW_SINCE(2, 2, 7, 14, 0x35fu, 0x2ccu), 0x0c000000u, "Connection terminated by local");
        APP_MasterClearRingConnectFailureNotifyAfterRetry();
        audio_ble_master_connect_wait = 0u;
        central_emit_ring_link_event_004a153c(4u);
        audio_ble_master_publish_flag = 0u;
        _SetRingLinkState(RING_LINK_IDLE, RING_LINK_REASON(RING_LINK_REASON_LOCAL_DISCONNECT_CLOSE, "local-disconnect-close"));
        return;
    }
    if (previous == RING_LINK_SWITCH_DISCONNECTING) {
        MASTER_LOG(3u, fn_proc_msg, G2_FW_SINCE(2, 2, 7, 14, 0x366u, 0x2d3u), 0x0c000000u,
                   "Connection terminated by hand switch, silent for app notify");
        APP_MasterClearRingConnectFailureNotifyAfterRetry();
        audio_ble_master_connect_wait = 0u;
        audio_ble_master_publish_flag = 0u;
        _SetRingLinkState(RING_LINK_IDLE, RING_LINK_REASON(RING_LINK_REASON_SWITCH_DISCONNECT_CLOSE, "switch-disconnect-close"));
        return;
    }
    if (previous == RING_LINK_OPEN_CANCELLED)
        MASTER_LOG(3u, fn_proc_msg, G2_FW_SINCE(2, 2, 7, 14, 0x36fu, 0x2dcu), 0x0c400000u,
                   "OPEN timeout cancel, will retry with count=%d", audio_ble_master_connect_wait);
    else
        MASTER_LOG(3u, fn_proc_msg, G2_FW_SINCE(2, 2, 7, 14, 0x372u, 0x2dfu), 0x0c800000u,
                   "Connection closed unexpectedly (reason=0x%02x), will retry with count=%d",
                   msg->close.reason, audio_ble_master_connect_wait);
    central_emit_ring_link_event_004a153c(audio_ble_master_publish_flag != 0u ? 4u : 5u);
    audio_ble_master_publish_flag = 0u;
    _SetRingLinkState(RING_LINK_IDLE,
                      previous == RING_LINK_OPEN_CANCELLED ? RING_LINK_REASON(RING_LINK_REASON_CANCEL_CLOSE, "cancel-close") : RING_LINK_REASON(RING_LINK_REASON_ABNORMAL_CLOSE, "abnormal-close"));
    _masterConnectEventRetry(reason);
}
#endif

#if G2_FW_AT_LEAST(2, 2, 10, 10)
/* 2.2.10.10 ring cancel guard (app_ble_central.c, added 0x4ae540/0x4ae574/0x4b029c/0x4b02e0/0x4b03a8).
 * While the ring link sits in OPEN_CANCELLED (5) a 5 s WSF timer (event 0xcc, param = generation)
 * watches for the cancel close. On timeout the controller is recovered first (ADV suppress reason 5
 * for 15 s, APP_BleHwErrorReset) and the guard re-arms; when the stack reset completes and the link
 * is still cancelling, the close is completed locally ("local unstick") by intent. */
enum { EVEN_MASTER_CANCEL_GUARD_EVT = G2_FW_SINCE(2, 3, 0, 24, 0xcd, 0xcc) };
extern void WsfTimerStartMs(void *timer, uint32_t ms);     /* 2.2.10.10 0x4d2c2c */
extern void WsfTimerStop(void *timer);                     /* 2.2.10.10 0x4d2c3a */
extern void app_ble_phone_link_flag_clear_4c9cba(void);    /* 2.2.10.10 0x4c9cba */
extern void app_ble_hw_error_reset_4b8224(void);           /* APP_BleHwErrorReset, 2.2.10.10 0x4cb93c */
extern volatile uint8_t ble_master_adv_starve_episode_20077386; /* RAM 0x20077386 */
uint8_t g2_ring_cancel_guard_timer[16] __attribute__((aligned(4))); /* RAM 0x20075f2c wsfTimer_t */
volatile uint16_t g2_ring_cancel_guard_gen;                 /* RAM 0x200772dc */
volatile uint8_t g2_ring_cancel_guard_fires;                /* RAM 0x20077374 */
volatile uint8_t ble_master_adv_starve_state;               /* RAM 0x20077385: 0 none, 1 running, 2 budget spent */
volatile uint8_t ble_master_adv_starve_synced;              /* RAM 0x20077387: episode the state belongs to */
volatile uint32_t ble_master_adv_starve_gap_tick;           /* RAM 0x20076578 */
volatile uint32_t ble_master_adv_starve_start_tick;         /* RAM 0x20076574: read by _advStarveDeadline only */
uint8_t ble_master_adv_starve_timer[16] __attribute__((aligned(4))); /* RAM 0x20075f5c wsfTimer_t (event 0xca) */
static const char fn_guard_timeout[] = "_ringCancelGuardTimeout";
static const char fn_guard_reset_cmpl[] = "_ringCancelGuardOnResetCmpl";

/* 0x4b3f94 (2.2.10.10): a new ADV-STARVE episode resets the per-episode state. */
void ble_master_adv_starve_sync_4b3f94(void)
{
    if (ble_master_adv_starve_synced != ble_master_adv_starve_episode_20077386) {
        ble_master_adv_starve_synced = ble_master_adv_starve_episode_20077386;
        ble_master_adv_starve_state = 0u;
        ble_master_adv_starve_gap_tick = 0u;
    }
}

/* 0x4b4184 (2.2.10.10): ADV budget spent in this episode and no phone link (ctx +0x54). */
uint8_t ble_master_adv_starve_blocks_4b4184(void)
{
    ble_master_adv_starve_sync_4b3f94();
    return (ble_master_adv_starve_state == 2u &&
            ((const uint8_t *)audio_ble_master_context)[0x54u] == 0u) ? 1u : 0u;
}

/* 2.2.10.10 0x4b41ac: inside the 30 s ADV gap of a spent episode (no phone link); stamp opens the gap. */
uint8_t ble_master_adv_starve_gap_4b41ac(uint8_t stamp)
{
    ble_master_adv_starve_sync_4b3f94();
    if (ble_master_adv_starve_state != 2u || ((const uint8_t *)audio_ble_master_context)[0x54u] != 0u)
        return 0u;
    uint32_t now = osKernelGetTickCount();
    if (ble_master_adv_starve_gap_tick != 0u && now - ble_master_adv_starve_gap_tick < 30000u)
        return 1u;
    if (stamp != 0u)
        ble_master_adv_starve_gap_tick = now;
    return 0u;
}

extern void APP_MasterAdvStarveEpisodeEnd(const char *why);    /* 2.2.10.10 0x4b421c */
extern void APP_BleSlaveSetBlockAutoAdvRestart(uint8_t flag);  /* 2.2.10.10 0x475744 */
extern int32_t APP_BleAdvRecover(void);                        /* 2.2.10.10 0x475618 */
void _masterConnectCancelOnBleTask(uint8_t conn_id, uint8_t intent);
static const char fn_adv_starve_deadline[] = "_advStarveDeadline"; /* 2.2.10.10 ROM 0x7aaf98 */

/* 2.2.10.10 0x4b3fe0 _advStarveDeadline (event 0xca, param = episode): while the master is still busy (scanning
 * outside guard, connect pending, OPENING or CANCELLING) the 8 s ADV budget is extended; once spent, the episode
 * yields to ADV. Stock 2.2.10.10 never sets the state to 1 or writes the start tick (RAM 0x20077385 / 0x20076574
 * have no other writer), so this handler returns at the state check. */
static void _advStarveDeadline(uint8_t episode)
{
    ble_master_adv_starve_sync_4b3f94();
    if (episode != ble_master_adv_starve_synced || ble_master_adv_starve_state != 1u)
        return;
    const uint8_t *ctx = (const uint8_t *)audio_ble_master_context;
    if (ctx[0x54u] != 0u) {
        APP_MasterAdvStarveEpisodeEnd("phone-connected");
        return;
    }
    uint32_t elapsed = osKernelGetTickCount() - ble_master_adv_starve_start_tick;
    uint8_t busy = ((ctx[0x58u] != 0u && g2_reconn_mode != 2u) || audio_ble_master_open_connection != 0u ||
                    audio_ble_ring_link_state == RING_LINK_OPENING ||
                    audio_ble_ring_link_state == RING_LINK_OPEN_CANCELLED) ? 1u : 0u;
    if (busy != 0u && elapsed < 8000u) {
        *(volatile uint16_t *)(void *)&ble_master_adv_starve_timer[8] = ble_master_adv_starve_synced;
        WsfTimerStartMs(ble_master_adv_starve_timer, 8000u - elapsed);
        return;
    }
    ble_master_adv_starve_state = 2u;
    ble_master_adv_starve_gap_tick = 0u;
    MASTER_LOG_NS(2u, fn_adv_starve_deadline, G2_FW_SINCE(2, 3, 2, 14, 3545u, G2_FW_SINCE(2, 3, 0, 24, 3548u, 3468u)), 0x08800000u,
                  "[ADV-STARVE] budget spent (%lums busy=%d) -> yield", elapsed, (uint32_t)busy);
    uint32_t secs = elapsed / 1000u;
    ble_diag_slave_event(4u, secs >= 256u ? 255u : (uint8_t)secs, 3u, 6u);
    APP_BleSlaveSetBlockAutoAdvRestart(0u);
    if (audio_ble_ring_link_state == RING_LINK_OPENING && audio_ble_master_open_connection != 0u) {
        _masterConnectCancelOnBleTask(audio_ble_master_open_connection, 0u);
    } else if (ctx[0x58u] != 0u && g2_reconn_mode != 2u) {
        audio_ble_master_mode_slot->flag_15 = 0u;
        audio_ble_master_context->flag_59 = 0u;
        AppScanStop();
        _reconnEnterGuard();
    } else if (g2_reconn_mode == 1u) {
        _reconnEnterGuard();
    } else {
        (void)APP_BleAdvUnsuppress(1u);
        (void)APP_BleAdvRecover();
    }
}

/* 0x4ae540 */
static void _ringCancelGuardStart(void)
{
    if (audio_ble_master_context == NULL)
        return;
    g2_ring_cancel_guard_gen = (uint16_t)(g2_ring_cancel_guard_gen + 1u);
    g2_ring_cancel_guard_timer[12] = audio_ble_master_context->handler_id;
    g2_ring_cancel_guard_timer[10] = EVEN_MASTER_CANCEL_GUARD_EVT;
    *(volatile uint16_t *)(void *)&g2_ring_cancel_guard_timer[8] = g2_ring_cancel_guard_gen;
    WsfTimerStartMs(g2_ring_cancel_guard_timer, 5000u);
}

/* 0x4ae574, from _SetRingLinkState on a real change: entering CANCELLING arms, leaving it disarms. */
void ble_master_cancel_guard_on_state_4ae574(uint8_t old_state, uint8_t new_state)
{
    if (new_state == RING_LINK_OPEN_CANCELLED) {
        _ringCancelGuardStart();
    } else if (old_state == RING_LINK_OPEN_CANCELLED) {
        WsfTimerStop(g2_ring_cancel_guard_timer);
        g2_ring_cancel_guard_gen = (uint16_t)(g2_ring_cancel_guard_gen + 1u);
    }
}

/* 0x4b029c: the abnormal-close tail of DM_CONN_CLOSE_IND, silent, reason 0x16. */
static void _ringCancelGuardAbnormalTail(void)
{
    if (g2_reconn_mode == 2u || ble_master_adv_starve_blocks_4b4184() != 0u) {
        ble_storm_note_failure_4adffc(0x16u);
        _reconnEnterGuard();
        return;
    }
    if (g2_reconn_mode == 0u)
        _reconnEnterDense();
    _masterConnectEventRetry(0x16u);
    APP_BleScanRestoreAdvIfNeeded();
}

/* 0x4b02e0 (event 0xcc) */
static void _ringCancelGuardTimeout(uint16_t gen)
{
    if (gen != g2_ring_cancel_guard_gen || audio_ble_ring_link_state != RING_LINK_OPEN_CANCELLED)
        return;
    g2_ring_cancel_guard_fires = (uint8_t)(g2_ring_cancel_guard_fires + 1u);
    MASTER_LOG(1u, fn_guard_timeout, G2_FW_SINCE(2, 3, 2, 14, 1594u, G2_FW_SINCE(2, 3, 0, 24, 1595u, 1576u)), 0x04800000u,
               "[RingLink] cancel-close lost (intent=%u, fire=%u), recover controller first",
               ble_master_cancel_intent_922, g2_ring_cancel_guard_fires);
    (void)APP_BleAdvSuppress(5u, 15000u);
    app_ble_hw_error_reset_4b8224();
    _ringCancelGuardStart();
}

/* 0x4b03a8 (DM_RESET_CMPL_IND) */
/* 2.3.0.24 0x4b0b1c (row _masterConnectCancel): only lines 1612/1667 move */
static void _ringCancelGuardOnResetCmpl(void)
{
    if (audio_ble_ring_link_state != RING_LINK_OPEN_CANCELLED)
        return;
    uint8_t intent = ble_master_cancel_intent_922;
    MASTER_LOG(1u, fn_guard_reset_cmpl, G2_FW_SINCE(2, 3, 2, 14, 1611u, G2_FW_SINCE(2, 3, 0, 24, 1612u, 1593u)), 0x04400000u,
               "[RingLink] still CANCELLING after stack reset (intent=%u), local unstick", intent);
    ble_master_cancel_intent_922 = 0u;
    _ringStallDisarm();
    ble_ring_touch_reset_4ad61c();
    (void)fw_event_loop_remove_delayed(APP_MasterReadRssiEvent);
    RING_ConnectPolicyResetRingConnectInfoThrottle(ble_storm_active_4ad1ee());
    if (audio_ble_master_context != NULL)
        audio_ble_master_context->conn_id = 0u;
    audio_ble_master_open_connection = 0u;
    app_ble_phone_link_flag_clear_4c9cba();
    ble_ring_cparam_reset_on_close();
    g2_ble_master_short_interval_tick = 0u;
    ring_wear_state_reset_4728a0();
    (void)fw_event_loop_remove_delayed(EVT_CB(_masterConnectCancel));
    (void)fw_event_loop_remove_delayed(EVT_CB(PB_TxEncodeNotifyRingConnectInfo));
    (void)fw_event_loop_remove_delayed(central_publish_ring_link_ready_work_004a285c);
    audio_ble_master_publish_flag = 0u;
    if (audio_ble_master_link_ready != 0u) {
        rpc_system_ble_status_sync_4b82e8(2u);
        audio_ble_master_link_ready = 0u;
    }
    _SetRingLinkState(RING_LINK_IDLE, RING_LINK_REASON(RING_LINK_REASON_CANCEL_GUARD_TMO, "cancel-guard-tmo"));
    if (intent == 1u) {
        const uint8_t *addr = AppMasterSecGetAddr();
        uint8_t cleared = addr != NULL ? ble_pair_record_remove_47b59c(addr[6], addr) : 1u;
        if (cleared != 0u)
            AppMasterSecClearAddr();
        else
            MASTER_LOG(1u, fn_guard_reset_cmpl, G2_FW_SINCE(2, 3, 2, 14, 1666u, G2_FW_SINCE(2, 3, 0, 24, 1667u, 1648u)), 0x04000000u,
                       "[RingUnpair] bond clear FAILED (NVM not confirmed) - keeping unpair context for retry");
        APP_MasterClearRingConnectFailureNotifyAfterRetry();
        APP_BleReconnRetryReset();
        _reconnStop("unpair");
    } else if (intent == 2u) {
        ble_switch_pending_clear_on_close();
        APP_MasterClearRingConnectFailureNotifyAfterRetry();
        APP_BleReconnRetryReset();
        _reconnStop("switch-disconnect");
    } else if (intent == 3u) {
        APP_MasterClearRingConnectFailureNotifyAfterRetry();
        APP_BleReconnRetryReset();
        central_schedule_master_connect_004a2618(0u, 0u);
    } else {
        _ringCancelGuardAbnormalTail();
    }
    g2_ring_cancel_guard_fires = 0u;
}
#endif

#if G2_FW_AT_LEAST(2, 2, 10, 10)
static const char fn_cancel_on_ble_task[] = "_masterConnectCancelOnBleTask";
/* 2.2.10.10 0x4b059c: EVEN_MASTER_CONNECT_CANCEL_EVT body, now a function (also called by the ADV-STARVE deadline
 * handler 0x4b412c). intent: 0 timeout, 1 unpair, 2 switch, 3 retarget. */
/* 2.3.0.24 0x4b0d10 (row FUN_004b029c): only lines 1738/1742/1757 move */
void _masterConnectCancelOnBleTask(uint8_t conn_id, uint8_t intent)
{
    uint8_t ok = 0u, promote = 0u;
    if (conn_id != 0u) {
        if (audio_ble_ring_link_state == RING_LINK_OPENING && audio_ble_master_open_connection == conn_id)
            ok = 1u;
        else if (intent != 0u && audio_ble_ring_link_state == RING_LINK_CONNECTED &&
                 audio_ble_master_context != NULL && audio_ble_master_context->conn_id == conn_id)
            ok = 1u;
        else if (intent != 0u && audio_ble_ring_link_state == RING_LINK_OPEN_CANCELLED &&
                 ble_master_cancel_intent_922 == 0u)
            promote = 1u;
    }
    if (promote != 0u) {
        MASTER_LOG(3u, fn_cancel_on_ble_task, G2_FW_SINCE(2, 3, 2, 14, 1737u, G2_FW_SINCE(2, 3, 0, 24, 1738u, 1719u)), 0x0c800000u, "[RingLink] cancel intent promote %u -> %u (close in flight)",
                   ble_master_cancel_intent_922, intent);
        ble_master_cancel_intent_922 = intent;
    }
    if (ok != 0u) {
        MASTER_LOG(4u, fn_cancel_on_ble_task, G2_FW_SINCE(2, 3, 2, 14, 1741u, G2_FW_SINCE(2, 3, 0, 24, 1742u, 1723u)), 0x10800000u, "EVEN_MASTER_CONNECT_CANCEL_EVT connId=%d intent=%u", conn_id, intent);
        if (intent != 0u) { /* 0x4b06d2: a new unpair/switch/retarget cancel supersedes a pending retarget */
            ble_master_retarget_pending = 0u;
            (void)fw_event_loop_remove_delayed(ble_master_retarget_fallback_4ae50a);
        }
        ble_master_cancel_intent_922 = intent;
        _SetRingLinkState(RING_LINK_OPEN_CANCELLED, RING_LINK_REASON(RING_LINK_REASON_EVT_CONNECT_CANCEL, "EVEN_MASTER_CONNECT_CANCEL_EVT"));
        app_conn_close_4bb04a(conn_id);
    } else {
        MASTER_LOG(4u, fn_cancel_on_ble_task, G2_FW_SINCE(2, 3, 2, 14, 1756u, G2_FW_SINCE(2, 3, 0, 24, 1757u, 1738u)), 0x10800000u, "EVEN_MASTER_CONNECT_CANCEL_EVT stale (connId=%d, state=%s), drop",
                   conn_id, _ringLinkStateName(audio_ble_ring_link_state));
    }
}
#endif

void _masterProcMsg(const g2_master_msg_t *msg)
{
    uint8_t conn_id = (uint8_t)msg->hdr.param;
    switch (msg->hdr.event) {
    case ATTC_READ_RSP:
    case ATTC_HANDLE_VALUE_NTF:
    case ATTC_HANDLE_VALUE_IND:
        if (conn_id != 0u && DmConnRole(conn_id) == DM_ROLE_MASTER)
#if G2_FW_AT_LEAST(2, 2, 7, 14)
            master_gatt_value_rsp(msg);
#else
            dmDiscCancel(msg);
#endif
        break;

#if G2_FW_AT_LEAST(2, 2, 7, 14)
    case ATTC_WRITE_RSP:
        if (conn_id == 0u || DmConnRole(conn_id) != DM_ROLE_MASTER)
            break;
        MASTER_LOG(4u, fn_proc_msg, G2_FW_SINCE(2, 3, 2, 14, 2080u, G2_FW_SINCE(2, 3, 0, 24, 2081u, G2_FW_SINCE(2, 2, 10, 10, 2062u, G2_FW_SINCE(2, 2, 9, 22, 1697u, G2_FW_SINCE(2, 2, 7, 14, 0x27fu, 0x241u))))), 0x10000000u, "DM_ROLE_MASTER ATTC_WRITE_RSP");
        if (msg->hdr.status == 0u)
            ble_diag_gatt_rx(2u, 1u);
        else
            ble_diag_gatt_error(2u, msg->hdr.status, msg->hdr.event, msg->att.handle,
                                audio_ble_master_mode_slot->mtu);
        thread_ble_wsf_tx_complete_notify();
        break;

    case ATTC_WRITE_CMD_RSP:
        if (conn_id != 0u && DmConnRole(conn_id) == DM_ROLE_MASTER)
            thread_ble_wsf_tx_complete_notify();
        break;
#else
    case ATTC_WRITE_RSP:
    case ATTC_WRITE_CMD_RSP:
        if (conn_id == 0u || DmConnRole(conn_id) != DM_ROLE_MASTER)
            break;
        MASTER_LOG(4u, fn_proc_msg, G2_FW_SINCE(2, 2, 7, 14, 0x27fu, 0x241u), 0x10000000u, "DM_ROLE_MASTER ATTC_WRITE_RSP");
        thread_ble_wsf_tx_complete_notify();
        break;
#endif

    case ATTS_DB_HASH_CALC_CMPL_IND:
        MASTER_LOG(4u, fn_proc_msg, G2_FW_SINCE(2, 3, 2, 14, 2150u, G2_FW_SINCE(2, 3, 0, 24, 2151u, G2_FW_SINCE(2, 2, 10, 10, 2132u, G2_FW_SINCE(2, 2, 9, 22, 1767u, G2_FW_SINCE(2, 2, 7, 14, 0x2adu, 0x256u))))), 0x10000000u, "ATTS_DB_HASH_CALC_CMPL_IND");
        ring_master_reconnect(msg);
        break;

    case ATT_MTU_UPDATE_IND:
        if (conn_id == 0u || DmConnRole(conn_id) != DM_ROLE_MASTER)
            break;
        audio_ble_master_mode_slot->mtu = msg->att.mtu;
#if G2_FW_AT_LEAST(2, 2, 9, 22)
        MASTER_LOG(3u, fn_proc_msg, G2_FW_SINCE(2, 3, 2, 14, 2160u, G2_FW_SINCE(2, 3, 0, 24, 2161u, G2_FW_SINCE(2, 2, 10, 10, 2142u, 1777u))), 0x0c400000u, "[LE] master MTU negotiated = %d", audio_ble_master_mode_slot->mtu);
#else
        MASTER_LOG(4u, fn_proc_msg, G2_FW_SINCE(2, 2, 7, 14, 0x2b4u, 0x25du), 0x10400000u, "Master Negotiated MTU = %d",
                   audio_ble_master_mode_slot->mtu);
#endif
        break;

    case DM_SCAN_START_IND:
        MASTER_LOG(4u, fn_proc_msg, G2_FW_SINCE(2, 3, 2, 14, 2135u, G2_FW_SINCE(2, 3, 0, 24, 2136u, G2_FW_SINCE(2, 2, 10, 10, 2117u, G2_FW_SINCE(2, 2, 9, 22, 1752u, G2_FW_SINCE(2, 2, 7, 14, 0x29eu, 0x247u))))), 0x10000000u, "DM_SCAN_START_IND");
        ring_master_scan_start(msg);
        break;

    case DM_SCAN_STOP_IND:
        MASTER_LOG(4u, fn_proc_msg, G2_FW_SINCE(2, 3, 2, 14, 2140u, G2_FW_SINCE(2, 3, 0, 24, 2141u, G2_FW_SINCE(2, 2, 10, 10, 2122u, G2_FW_SINCE(2, 2, 9, 22, 1757u, G2_FW_SINCE(2, 2, 7, 14, 0x2a3u, 0x24cu))))), 0x10000000u, "DM_SCAN_STOP_IND");
        _bleMasterScanStop(msg);
        break;

    case DM_SCAN_REPORT_IND:
        _bleMasterScanReport(msg);
        break;

#if G2_FW_AT_LEAST(2, 2, 9, 22)
    case DM_CONN_OPEN_IND: { /* 922 0x4af90c */
        if (conn_id == 0u || DmConnRole(conn_id) != DM_ROLE_MASTER)
            break;
        MASTER_LOG_NS(3u, fn_proc_msg, G2_FW_SINCE(2, 3, 2, 14, 2176u, G2_FW_SINCE(2, 3, 0, 24, 2177u, G2_FW_SINCE(2, 2, 10, 10, 2158u, 1793u))), 0x0c800000u, "[LE] DM_CONN_OPEN_IND connId=%d role=%d",
                      conn_id, DmConnRole(conn_id));
        APP_BleScanRetryReset();
        APP_BleReconnRetryReset();
        APP_BleSceneRetryReset();
        (void)APP_BleAdvUnsuppress(1u);
        if (APP_BleFastBudgetAcquire(1u) != 0)
            MASTER_LOG_NS(2u, fn_proc_msg, G2_FW_SINCE(2, 3, 2, 14, 2188u, G2_FW_SINCE(2, 3, 0, 24, 2189u, G2_FW_SINCE(2, 2, 10, 10, 2170u, 1805u))), 0x08000000u, "[CPARAM] ring open but fast budget busy (debug placeholder?)");
        g2_ring_cparam_current = 0u;
        g2_ring_cparam_inflight = 0xffu;
        g2_ring_cparam_queued = 0xffu;
#if G2_FW_AT_LEAST(2, 3, 0, 24)
        ble_ring_cparam_on_conn_open();
#endif
        _reconnStop("connected");
        audio_ble_master_open_connection = 0u;
#if G2_FW_AT_LEAST(2, 2, 10, 10)
        g2_ring_cancel_guard_fires = 0u; /* 2.2.10.10 0x4b15ae */
#endif
        _SetRingLinkState(RING_LINK_CONNECTED, RING_LINK_REASON(RING_LINK_REASON_CONN_OPEN_IND, "DM_CONN_OPEN_IND"));
        (void)fw_event_loop_remove_delayed(EVT_CB(_masterConnectCancel));
        _bleMasterGetCB(msg);
#if G2_FW_AT_LEAST(2, 2, 10, 10)
        app_ble_phone_link_flag_clear_4c9cba(); /* 2.2.10.10 0x4b15ca */
#endif
        ble_diag_link_open(2u);
        {
            const uint8_t *m = (const uint8_t *)(const void *)msg;
            master_conn_interval = (uint16_t)(m[16] | (m[17] << 8));
            master_conn_latency = (uint16_t)(m[18] | (m[19] << 8));
            master_conn_timeout = (uint16_t)(m[20] | (m[21] << 8));
#if G2_FW_AT_LEAST(2, 2, 10, 10)
            ble_diag_link_peer_set(2u, 1u, m + 10u); /* 2.2.10.10 0x4b15f6 */
#endif
            uint16_t intv = (uint16_t)(m[16] | (m[17] << 8)), lat = (uint16_t)(m[18] | (m[19] << 8)),
                     sto = (uint16_t)(m[20] | (m[21] << 8));
            MASTER_LOG(3u, fn_proc_msg, G2_FW_SINCE(2, 3, 2, 14, 2233u, G2_FW_SINCE(2, 3, 0, 24, 2238u, G2_FW_SINCE(2, 2, 10, 10, 2205u, 1831u))), 0x0d000000u,
                       "ring conn open connInterval=%d (%d ms) latency=%d supTimeout=%d ms",
                       intv, (int32_t)intv * 1250 / 1000, lat, (int32_t)sto * 10000 / 1000);
        }
        if (msg->open.conn_interval < 25u)
            g2_ble_master_short_interval_tick = osKernelGetTickCount();
        else
            g2_ble_master_short_interval_tick = 0u;
        (void)fw_event_loop_remove_delayed(central_publish_ring_link_ready_work_004a285c);
        fw_event_loop_push_delayed(central_publish_ring_link_ready_work_004a285c, 0u, 6000u);
        uint8_t paired = app_db_paired_count_47a676(1u);
        MASTER_LOG(3u, fn_proc_msg, G2_FW_SINCE(2, 3, 2, 14, 2249u, G2_FW_SINCE(2, 3, 0, 24, 2254u, G2_FW_SINCE(2, 2, 10, 10, 2221u, 1847u))), 0x0c400000u, "Current paired devices: Master=%d", paired);
        DmConnReadRssi(conn_id);
        (void)fw_event_loop_remove_delayed(APP_MasterReadRssiEvent);
        fw_event_loop_push_delayed(APP_MasterReadRssiEvent, 0u, 5000u);
        break;
    }
#else
    case DM_CONN_OPEN_IND: {
        MASTER_LOG(4u, fn_proc_msg, G2_FW_SINCE(2, 2, 7, 14, 0x2b9u, 0x262u), 0x10800000u, "DM_CONN_OPEN_IND connId = %d, role = %d",
                   conn_id, DmConnRole(conn_id));
        if (conn_id == 0u || DmConnRole(conn_id) != DM_ROLE_MASTER)
            break;
        audio_ble_master_connect_wait = 0u;
        audio_ble_master_open_connection = 0u;
        _SetRingLinkState(RING_LINK_CONNECTED, RING_LINK_REASON(RING_LINK_REASON_CONN_OPEN_IND, "DM_CONN_OPEN_IND"));
        (void)fw_event_loop_remove_delayed(EVT_CB(_masterConnectCancel));
        _bleMasterGetCB(msg);
#if G2_FW_AT_LEAST(2, 2, 7, 14)
        ble_diag_link_open(2u);
        {
            const uint8_t *m = (const uint8_t *)(const void *)msg;
            master_conn_interval = (uint16_t)(m[16] | (m[17] << 8));
            master_conn_latency = (uint16_t)(m[18] | (m[19] << 8));
            master_conn_timeout = (uint16_t)(m[20] | (m[21] << 8));
        }
#endif
        /* Start timing a short (< 31.25 ms) connection interval; DM_CONN_UPDATE_IND reports it. */
        if (msg->open.conn_interval < 25u)
            g2_ble_master_short_interval_tick = osKernelGetTickCount();
        else
            g2_ble_master_short_interval_tick = 0u;
        (void)fw_event_loop_remove_delayed(central_publish_ring_link_ready_work_004a285c);
        fw_event_loop_push_delayed(central_publish_ring_link_ready_work_004a285c, 0u, 6000u);
        uint8_t paired = app_db_paired_count_47a676(1u);
        MASTER_LOG(3u, fn_proc_msg, G2_FW_SINCE(2, 2, 7, 14, 0x2d9u, 0x277u), 0x0c400000u, "Current paired devices: Master=%d", paired);
        DmConnReadRssi(conn_id);
#if G2_FW_AT_LEAST(2, 2, 7, 14)
        (void)fw_event_loop_remove_delayed(APP_MasterReadRssiEvent);
        fw_event_loop_push_delayed(APP_MasterReadRssiEvent, 0u, 5000u);
#endif
        break;
    }
#endif

    case DM_CONN_CLOSE_IND:
        master_conn_close(msg, conn_id);
        break;

    case DM_CONN_UPDATE_IND:
        if (conn_id == 0u || DmConnRole(conn_id) != DM_ROLE_MASTER)
            break;
#if G2_FW_AT_LEAST(2, 2, 9, 22)
        {   /* 922 0x4afbb0: adds latency and supTimeout (ms) to the update log. */
            const uint8_t *m = (const uint8_t *)(const void *)msg;
            uint16_t lat = (uint16_t)(m[10] | (m[11] << 8)), sto = (uint16_t)(m[12] | (m[13] << 8));
            MASTER_LOG(3u, fn_proc_msg, G2_FW_SINCE(2, 3, 2, 14, 2269u, G2_FW_SINCE(2, 3, 0, 24, 2274u, G2_FW_SINCE(2, 2, 10, 10, 2241u, 1867u))), 0x0d400000u,
                       "ring conn update status=0x%02x connInterval=%d (%d ms) latency=%d supTimeout=%d ms",
                       msg->update.status, msg->update.conn_interval,
                       (int32_t)msg->update.conn_interval * 1250 / 1000, lat, (int32_t)sto * 10000 / 1000);
        }
#else
        MASTER_LOG(3u, fn_proc_msg, G2_FW_SINCE(2, 2, 7, 14, 0x2e9u, 0x287u), 0x0cc00000u,
                   "ring conn update status=0x%02x connInterval=%d (%d ms)", msg->update.status,
                   msg->update.conn_interval, (uint32_t)msg->update.conn_interval * 1250u / 1000u);
#endif
#if G2_FW_AT_LEAST(2, 2, 7, 14)
        if (msg->update.status != 0u)
            ble_diag_link_event(2u, 2u, master_update_status_class(msg->update.status),
                                msg->update.status, 0u);
#endif
#if G2_FW_AT_LEAST(2, 2, 9, 22)
        if (msg->update.status == 0u) { /* 922 falls through to the CPARAM completion below */
#else
        if (msg->update.status != 0u)
            break;
#endif
#if G2_FW_AT_LEAST(2, 2, 7, 14)
        {
            const uint8_t *m = (const uint8_t *)(const void *)msg;
            master_conn_interval = (uint16_t)(m[8] | (m[9] << 8));
            master_conn_latency = (uint16_t)(m[10] | (m[11] << 8));
            master_conn_timeout = (uint16_t)(m[12] | (m[13] << 8));
        }
#endif
        if (msg->update.conn_interval < 25u) {
            if (g2_ble_master_short_interval_tick == 0u)
                g2_ble_master_short_interval_tick = osKernelGetTickCount();
        } else if (g2_ble_master_short_interval_tick != 0u) {
            uint32_t elapsed = osKernelGetTickCount() - g2_ble_master_short_interval_tick;
            audio_uart_ring_wear_persist_48eb32(RING_CONN_EVENT_TICK_KEY, 1u, &elapsed);
            g2_ble_master_short_interval_tick = 0u;
        }
#if G2_FW_AT_LEAST(2, 2, 9, 22)
        }
        ble_master_ring_cparam_update_done(msg->update.status, msg->update.conn_interval); /* 922 0x4afcca */
#endif
        break;

    case DM_CONN_READ_RSSI_IND: {
        if (conn_id == 0u || DmConnRole(conn_id) != DM_ROLE_MASTER)
            break;
        if (msg->hdr.status != 0u) {
            MASTER_LOG(2u, fn_proc_msg, G2_FW_SINCE(2, 3, 2, 14, 2673u, G2_FW_SINCE(2, 3, 0, 24, 2678u, G2_FW_SINCE(2, 2, 10, 10, 2616u, G2_FW_SINCE(2, 2, 9, 22, 2206u, G2_FW_SINCE(2, 2, 7, 14, 0x391u, 0x2f9u))))), 0x08400000u, "Failed to read RSSI, status: 0x%02X",
                       msg->hdr.status);
            break;
        }
        int8_t rssi = msg->rssi.rssi;
        const uint8_t *peer = DmConnPeerAddr(conn_id);
#if G2_FW_AT_LEAST(2, 2, 7, 14)
        /* 2.2.7.14 samples the RSSI and logs it at info level 4. */
        ble_diag_rssi_sample(2u, rssi);
        MASTER_LOG(4u, fn_proc_msg, G2_FW_SINCE(2, 3, 2, 14, 2671u, G2_FW_SINCE(2, 3, 0, 24, 2676u, G2_FW_SINCE(2, 2, 10, 10, 2614u, G2_FW_SINCE(2, 2, 9, 22, 2204u, G2_FW_SINCE(2, 2, 7, 14, 1073u, 911u))))), 0x11c00000u,
                   "Master connected to slave RSSI: %d dBm, Peer Address: %02X:%02X:%02X:%02X:%02X:%02X",
                   rssi, peer[5], peer[4], peer[3], peer[2], peer[1], peer[0]);
#else
        MASTER_LOG(3u, fn_proc_msg, 0x2f7u, 0x0dc00000u,
                   "Master connected to slave RSSI: %d dBm, Peer Address: %02X:%02X:%02X:%02X:%02X:%02X",
                   rssi, peer[5], peer[4], peer[3], peer[2], peer[1], peer[0]);
#endif
        break;
    }

    case DM_SEC_ENCRYPT_FAIL_IND:
#if G2_FW_AT_LEAST(2, 2, 9, 22)
        /* 922 0x4b05f4: master links only, new log text. */
        if (conn_id == 0u || DmConnRole(conn_id) != DM_ROLE_MASTER)
            break;
        MASTER_LOG(3u, fn_proc_msg, G2_FW_SINCE(2, 3, 2, 14, 2691u, G2_FW_SINCE(2, 3, 0, 24, 2696u, G2_FW_SINCE(2, 2, 10, 10, 2634u, 2224u))), 0x0c000000u, "[SEC] encrypt fail -> pair erase requested (ring)");
#else
        MASTER_LOG(4u, fn_proc_msg, G2_FW_SINCE(2, 2, 7, 14, 0x397u, 0x2ffu), 0x10000000u, "DM_SEC_ENCRYPT_FAIL_IND");
#endif
        (void)Thread_MsgRxFromBle(0x200u, audio_ble_master_target_address, 6u);
        break;

    case EVEN_MASTER_CONNECT_EVT: {
        if (conn_id != 0u)
            break;
        uint8_t state = (uint8_t)msg->even.value;
#if G2_FW_AT_LEAST(2, 2, 9, 22)
        /* 922 0x4b06c0: address logs storm-gated; the stale bond is kept (no clear) for the reconnect. */
        MASTER_LOG(4u, fn_proc_msg, G2_FW_SINCE(2, 3, 2, 14, 2742u, G2_FW_SINCE(2, 3, 0, 24, 2747u, G2_FW_SINCE(2, 2, 10, 10, 2685u, 2256u))), 0x10400000u, "EVEN_MASTER_CONNECT_EVT state = %d", state);
        MASTER_LOG_NS(3u, fn_proc_msg, G2_FW_SINCE(2, 3, 2, 14, 2745u, G2_FW_SINCE(2, 3, 0, 24, 2750u, G2_FW_SINCE(2, 2, 10, 10, 2688u, 2259u))), 0x0cc00000u, "ring addr[5-3] = %02X:%02X:%02X:",
                      audio_ble_master_target_address[5], audio_ble_master_target_address[4],
                      audio_ble_master_target_address[3]);
        MASTER_LOG_NS(3u, fn_proc_msg, G2_FW_SINCE(2, 3, 2, 14, 2746u, G2_FW_SINCE(2, 3, 0, 24, 2751u, G2_FW_SINCE(2, 2, 10, 10, 2689u, 2260u))), 0x0cc00000u, "ring addr[2-0] = %02X:%02X:%02X",
                      audio_ble_master_target_address[2], audio_ble_master_target_address[1],
                      audio_ble_master_target_address[0]);
        MASTER_LOG(4u, fn_proc_msg, G2_FW_SINCE(2, 3, 2, 14, 2760u, G2_FW_SINCE(2, 3, 0, 24, 2765u, G2_FW_SINCE(2, 2, 10, 10, 2703u, 2274u))), 0x10000000u, "[RECONN] keep bond (no clear)");
        AppMasterSecClearAddr();
        _masterConnect(1u);
        break;
#else
        MASTER_LOG(4u, fn_proc_msg, G2_FW_SINCE(2, 2, 7, 14, 0x39eu, 0x306u), 0x10400000u, "EVEN_MASTER_CONNECT_EVT state = %d", state);
        MASTER_LOG(3u, fn_proc_msg, G2_FW_SINCE(2, 2, 7, 14, 0x39fu, 0x307u), 0x0cc00000u, "ring addr[5-3] = %02X:%02X:%02X:",
                   audio_ble_master_target_address[5], audio_ble_master_target_address[4],
                   audio_ble_master_target_address[3]);
        MASTER_LOG(3u, fn_proc_msg, G2_FW_SINCE(2, 2, 7, 14, 0x3a0u, 0x308u), 0x0cc00000u, "ring addr[2-0] = %02X:%02X:%02X",
                   audio_ble_master_target_address[2], audio_ble_master_target_address[1],
                   audio_ble_master_target_address[0]);
#if G2_FW_AT_LEAST(2, 2, 7, 14)
        if (ble_pair_record_remove_47b59c(1u, audio_ble_master_target_address) == 0u)
            MASTER_LOG(2u, fn_proc_msg, 935u, 0x08000000u,
                       "EVEN_MASTER_CONNECT_EVT: stale bond clear not confirmed - proceeding, repair will overwrite in place");
#else
        ble_pair_record_remove_47b59c(1u, audio_ble_master_target_address);
#endif
        AppMasterSecClearAddr();
        _masterConnect(1u);
        break;
#endif
    }

    case EVEN_MASTER_DISCONNECT_EVT: {
        if (conn_id == 0u || DmConnRole(conn_id) != DM_ROLE_MASTER)
            break;
        uint16_t flags = msg->even.value;
        MASTER_LOG(3u, fn_proc_msg, G2_FW_SINCE(2, 3, 2, 14, 2770u, G2_FW_SINCE(2, 3, 0, 24, 2775u, G2_FW_SINCE(2, 2, 10, 10, 2713u, G2_FW_SINCE(2, 2, 9, 22, 2284u, G2_FW_SINCE(2, 2, 7, 14, 0x3b2u, 0x315u))))), 0x0c400000u, "EVEN_MASTER_DISCONNECT_EVT event = %d", flags);
        if (flags & DISC_FLAG_UNPAIR)
            _SetRingLinkState(RING_LINK_UNPAIRING, RING_LINK_REASON(RING_LINK_REASON_EVT_UNPAIR, "EVEN_MASTER_DISCONNECT_EVT(UNPAIR)"));
        else if ((flags & DISC_FLAG_DISCONNECT) && (flags & DISC_FLAG_BY_LOCAL))
            _SetRingLinkState(RING_LINK_LOCAL_DISCONNECTING, RING_LINK_REASON(RING_LINK_REASON_EVT_BY_LOCAL, "EVEN_MASTER_DISCONNECT_EVT(BY_LOCAL)"));
        else if (flags & DISC_FLAG_DISCONNECT)
            MASTER_LOG(3u, fn_proc_msg, G2_FW_SINCE(2, 3, 2, 14, 2785u, G2_FW_SINCE(2, 3, 0, 24, 2790u, G2_FW_SINCE(2, 2, 10, 10, 2728u, G2_FW_SINCE(2, 2, 9, 22, 2299u, G2_FW_SINCE(2, 2, 7, 14, 0x3c1u, 0x324u))))), 0x0c000000u,
                       "EVEN_MASTER_DISCONNECT_EVT: peer/remote initiated, no state change");
        if ((flags & DISC_FLAG_DISCONNECT) && conn_id != 0u) {
            MASTER_LOG(4u, fn_proc_msg, G2_FW_SINCE(2, 3, 2, 14, 2789u, G2_FW_SINCE(2, 3, 0, 24, 2794u, G2_FW_SINCE(2, 2, 10, 10, 2732u, G2_FW_SINCE(2, 2, 9, 22, 2303u, G2_FW_SINCE(2, 2, 7, 14, 0x3c5u, 0x328u))))), 0x10000000u, "APP_BLE_MASTER_DISCONNECT_EVT");
            app_conn_close_4bb04a(conn_id);
        }
        break;
    }

#if G2_FW_AT_LEAST(2, 2, 10, 10)
    case EVEN_MASTER_CONNECT_CANCEL_EVT: /* 2.2.10.10 0x4b2688: moved to _masterConnectCancelOnBleTask */
        _masterConnectCancelOnBleTask(conn_id, (uint8_t)msg->even.value);
        break;
#elif G2_FW_AT_LEAST(2, 2, 9, 22)
    case EVEN_MASTER_CONNECT_CANCEL_EVT: { /* 922 0x4b09bc: msg+8 = cancel intent (0 timeout, 1 unpair, 2 switch, 3 retarget) */
        uint8_t intent = (uint8_t)msg->even.value;
        uint8_t ok = 0u, promote = 0u;
        if (conn_id != 0u) {
            if (audio_ble_ring_link_state == RING_LINK_OPENING && audio_ble_master_open_connection == conn_id)
                ok = 1u;
            else if (intent != 0u && audio_ble_ring_link_state == RING_LINK_CONNECTED &&
                     audio_ble_master_context != NULL && audio_ble_master_context->conn_id == conn_id)
                ok = 1u;
            else if (intent != 0u && audio_ble_ring_link_state == RING_LINK_OPEN_CANCELLED &&
                     ble_master_cancel_intent_922 == 0u)
                promote = 1u;
        }
        if (promote != 0u) {
            MASTER_LOG(3u, fn_proc_msg, 2356u, 0x0c800000u, "[RingLink] cancel intent promote %u -> %u (close in flight)",
                       ble_master_cancel_intent_922, intent);
            ble_master_cancel_intent_922 = intent;
        }
        if (ok != 0u) {
            MASTER_LOG(4u, fn_proc_msg, 2360u, 0x10800000u, "EVEN_MASTER_CONNECT_CANCEL_EVT connId=%d intent=%u", conn_id, intent);
            ble_master_cancel_intent_922 = intent;
            _SetRingLinkState(RING_LINK_OPEN_CANCELLED, RING_LINK_REASON(RING_LINK_REASON_EVT_CONNECT_CANCEL, "EVEN_MASTER_CONNECT_CANCEL_EVT"));
            app_conn_close_4bb04a(conn_id);
        } else {
            MASTER_LOG(4u, fn_proc_msg, 2369u, 0x10800000u, "EVEN_MASTER_CONNECT_CANCEL_EVT stale (connId=%d, state=%s), drop",
                       conn_id, _ringLinkStateName(audio_ble_ring_link_state));
        }
        break;
    }
#else
    case EVEN_MASTER_CONNECT_CANCEL_EVT:
        if (conn_id == 0u)
            break;
        MASTER_LOG(4u, fn_proc_msg, G2_FW_SINCE(2, 2, 7, 14, 0x3d1u, 0x334u), 0x10400000u, "EVEN_MASTER_CONNECT_CANCEL_EVT connId=%d", conn_id);
        _SetRingLinkState(RING_LINK_OPEN_CANCELLED, RING_LINK_REASON(RING_LINK_REASON_EVT_CONNECT_CANCEL, "EVEN_MASTER_CONNECT_CANCEL_EVT"));
        app_conn_close_4bb04a(conn_id);
        break;
#endif

#if G2_FW_AT_LEAST(2, 2, 9, 22)
    case EVEN_MASTER_UNPAIR_DEV_EVT: { /* 922 0x4b0b74 */
        const uint8_t *addr = msg->even.addr;
        uint8_t mac[6];
        elog_hexdump_43dacc("EVEN_MASTER_UNPAIR_DEV_EVT", 16u, addr, 6u);
        MASTER_LOG(4u, fn_proc_msg, G2_FW_SINCE(2, 3, 2, 14, 2812u, G2_FW_SINCE(2, 3, 0, 24, 2817u, G2_FW_SINCE(2, 2, 10, 10, 2755u, 2378u))), 0x10400000u, "EVEN_MASTER_UNPAIR_DEV_EVT addrType = %d", addr[6]);
        (void)audio_queue_copy_bytes(mac, addr, 6u);
        if (ble_pair_record_remove_47b59c(addr[6], addr) != 0u)
            AppMasterSecClearAddr();
        else
            MASTER_LOG(1u, fn_proc_msg, G2_FW_SINCE(2, 3, 2, 14, 2821u, G2_FW_SINCE(2, 3, 0, 24, 2826u, G2_FW_SINCE(2, 2, 10, 10, 2764u, 2387u))), 0x04000000u,
                       "EVEN_MASTER_UNPAIR_DEV_EVT: bond clear FAILED (NVM not confirmed) - keeping unpair context, bond may revive after reboot");
        ble_master_unpair_forget_ring_4b3718(mac);
        break;
    }
#else
    case EVEN_MASTER_UNPAIR_DEV_EVT: {
        const uint8_t *addr = msg->even.addr;
        elog_hexdump_43dacc("EVEN_MASTER_UNPAIR_DEV_EVT", 16u, addr, 6u);
        MASTER_LOG(4u, fn_proc_msg, G2_FW_SINCE(2, 2, 7, 14, 0x3dcu, 0x33fu), 0x10400000u, "EVEN_MASTER_UNPAIR_DEV_EVT addrType = %d", addr[6]);
#if G2_FW_AT_LEAST(2, 2, 7, 14)
        if (ble_pair_record_remove_47b59c(addr[6], addr) != 0u)
            AppMasterSecClearAddr();
        else
            MASTER_LOG(1u, fn_proc_msg, 994u, 0x04000000u,
                       "EVEN_MASTER_UNPAIR_DEV_EVT: bond clear FAILED (NVM not confirmed) - keeping unpair context, bond may revive after reboot");
#else
        ble_pair_record_remove_47b59c(addr[6], addr);
        AppMasterSecClearAddr();
#endif
        /* Forget the ring MAC in the settings record (+12, all-FF = unset) and publish. */
        audio_uart_buffer_zero(audio_setting_unit_record_get_466010() + 12u, 6u, 0xffu);
        audio_uart_ring_unpair_publish_hand_4661a6();
        break;
    }
#endif

    case EVEN_MASTER_SCAN_EVT: {
        if (conn_id == 0u || DmConnRole(conn_id) != DM_ROLE_MASTER)
            break;
        uint8_t state = (uint8_t)msg->even.value;
        MASTER_LOG(4u, fn_proc_msg, G2_FW_SINCE(2, 3, 2, 14, 2849u, G2_FW_SINCE(2, 3, 0, 24, 2854u, G2_FW_SINCE(2, 2, 10, 10, 2792u, G2_FW_SINCE(2, 2, 9, 22, 2415u, G2_FW_SINCE(2, 2, 7, 14, 0x3edu, 0x34bu))))), 0x10400000u, "EVEN_MASTER_SCAN_EVT state = %d", state);
        _masterScan(state);
        break;
    }

    case EVEN_MASTER_READ_RSSI_EVT:
        if (audio_ble_master_context->conn_id == 0u ||
            DmConnRole(audio_ble_master_context->conn_id) != DM_ROLE_MASTER)
            break;
        MASTER_LOG(4u, fn_proc_msg, G2_FW_SINCE(2, 3, 2, 14, 2986u, G2_FW_SINCE(2, 3, 0, 24, 2989u, G2_FW_SINCE(2, 2, 10, 10, 2909u, G2_FW_SINCE(2, 2, 9, 22, 2526u, G2_FW_SINCE(2, 2, 7, 14, 0x3f5u, 0x353u))))), 0x10400000u,
                   "EVEN_MASTER_READ_RSSI_EVT: Reading RSSI for connId = %d", audio_ble_master_context->conn_id);
        DmConnReadRssi(audio_ble_master_context->conn_id);
#if G2_FW_AT_LEAST(2, 2, 9, 22)
        (void)fw_event_loop_remove_delayed(APP_MasterReadRssiEvent); /* 922 0x4b11ea */
#endif
#if G2_FW_AT_LEAST(2, 2, 7, 14)
        fw_event_loop_push_delayed(APP_MasterReadRssiEvent, 0u, 10000u); /* periodic RSSI */
#endif
        break;

#if G2_FW_AT_LEAST(2, 2, 9, 22)
    case EVEN_MASTER_RING_STALL_TICK_EVT: /* 922 0x4af688 -> 0x4b06b8 */
        _ringStallTick();
        break;
    case EVEN_MASTER_RING_STALL_ARM_EVT:  /* 922 0x4af68e -> 0x4b06a0 */
        _ringStallArmOnBleTask();
        break;
    case EVEN_MASTER_RING_TOUCH_ARM_EVT:  /* 922 -> 0x4b06a8 */
        _ringTouchArmOnBleTask();
        break;
    case EVEN_MASTER_RING_TOUCH_TICK_EVT: /* 922 -> 0x4b06b0 */
        _ringTouchTick();
        break;
    case EVEN_MASTER_RECONN_EVT:          /* 922 0x4af682 -> 0x4b0d50 */
        ble_master_reconn_evt_c1(msg->hdr.param);
        break;
    case EVEN_MASTER_RING_CPARAM_EVT:     /* 922 -> 0x4b0f40 */
        ble_master_ring_cparam_evt_c0(msg->hdr.param);
        break;
    case EVEN_MASTER_PEER_RING_UNPAIR_REQ_EVT: { /* 922 0x4b0c4c: posted by APP_MasterOnPeerRingUnpairReq */
        const uint8_t *ring_id = msg->even.addr;
        if (audio_uart_device_role_get() != 1u || audio_uart_ring_mac_ready() == 0u)
            break;
        if (g2_lfs_memcmp(ring_id, audio_setting_unit_record_get_466010() + 12u, 6u) != 0) {
            MASTER_LOG(2u, fn_proc_msg, G2_FW_SINCE(2, 3, 2, 14, 2838u, G2_FW_SINCE(2, 3, 0, 24, 2843u, G2_FW_SINCE(2, 2, 10, 10, 2781u, 2404u))), 0x08000000u, "[RingUnpair] peer req target mismatch, skip");
            break;
        }
        audio_ble_master_cleanup_ring_unpair_4a2c9c(msg->hdr.status != 0u ? ring_id : NULL);
        break;
    }
#endif
    case EVEN_MASTER_SET_PHY_EVT:
        if (audio_ble_master_context->conn_id == 0u ||
            DmConnRole(audio_ble_master_context->conn_id) != DM_ROLE_MASTER)
            break;
        MASTER_LOG(4u, fn_proc_msg, G2_FW_SINCE(2, 3, 2, 14, 3001u, G2_FW_SINCE(2, 3, 0, 24, 3004u, G2_FW_SINCE(2, 2, 10, 10, 2924u, G2_FW_SINCE(2, 2, 9, 22, 2541u, G2_FW_SINCE(2, 2, 7, 14, 0x401u, 0x35fu))))), 0x10400000u,
                   "EVEN_MASTER_SET_PHY_EVT: Setting PHY for connId = %d", audio_ble_master_context->conn_id);
        (void)ring_set_phy_process_472596(audio_ble_master_context->conn_id);
        break;

#if G2_FW_AT_LEAST(2, 2, 10, 10)
    case DM_RESET_CMPL_IND: /* 2.2.10.10 0x4b2376 */
        _ringCancelGuardOnResetCmpl();
        _retargetPendingConsume("reset-cmpl");
        break;
    case G2_FW_SINCE(2, 3, 0, 24, 0xcbu, 0xcau): /* 2.2.10.10 0x4b2a5c: ADV-STARVE deadline timer */
        _advStarveDeadline((uint8_t)msg->hdr.param);
        break;
    case EVEN_MASTER_CANCEL_GUARD_EVT: /* 2.2.10.10 0x4b236c */
        _ringCancelGuardTimeout(msg->hdr.param);
        break;
    case EVEN_MASTER_RETARGET_FALLBACK_EVT: /* 2.2.10.10 0x4b2386 */
        _retargetPendingConsume("fallback");
        break;
#endif
    default:
        break;
    }
}

/* Supervision timeout (0x08) notifies at once; other reasons only once the
 * notify was armed and on the second failure (never for 0x3e conn-fail). */
/* 2.2.9.22 0x4B13B8: the three skip logs are suppressed while a BLE storm is active (still returning);
 * the notify log is not. Lines 2577/2583/2589/2604. */
#if G2_FW_AT_LEAST(2, 2, 9, 22)
#define MAYBE_NOTIFY_SKIP_LOG MASTER_LOG_NS
#else
#define MAYBE_NOTIFY_SKIP_LOG MASTER_LOG
#endif
void _masterMaybeNotifyRingConnectFailure(uint8_t reason)
{
    if (audio_ble_master_connection_flag != 0u) {
        MAYBE_NOTIFY_SKIP_LOG(3u, fn_maybe_notify, G2_FW_SINCE(2, 3, 2, 14, 3037u, G2_FW_SINCE(2, 3, 0, 24, 3040u, G2_FW_SINCE(2, 2, 10, 10, 2960u, G2_FW_SINCE(2, 2, 9, 22, 2577u, G2_FW_SINCE(2, 2, 7, 14, 0x425u, 0x383u))))), 0x0c400000u,
                   "Skip ring connect failure notify for auto retry, reason=%d", reason);
        return;
    }
    if (reason != HCI_ERR_CONN_TIMEOUT) {
        if (audio_ble_master_failure_notify == 0u) {
            MAYBE_NOTIFY_SKIP_LOG(3u, fn_maybe_notify, G2_FW_SINCE(2, 3, 2, 14, 3043u, G2_FW_SINCE(2, 3, 0, 24, 3046u, G2_FW_SINCE(2, 2, 10, 10, 2966u, G2_FW_SINCE(2, 2, 9, 22, 2583u, G2_FW_SINCE(2, 2, 7, 14, 0x42bu, 0x389u))))), 0x0c400000u,
                       "Ring connect failure notify not armed, reason=%d", reason);
            return;
        }
        audio_ble_master_failure_count++;
        if (reason == HCI_ERR_CONN_FAIL || audio_ble_master_failure_count < 2u) {
            MAYBE_NOTIFY_SKIP_LOG(3u, fn_maybe_notify, G2_FW_SINCE(2, 3, 2, 14, 3049u, G2_FW_SINCE(2, 3, 0, 24, 3052u, G2_FW_SINCE(2, 2, 10, 10, 2972u, G2_FW_SINCE(2, 2, 9, 22, 2589u, G2_FW_SINCE(2, 2, 7, 14, 0x431u, 0x38fu))))), 0x0c400000u,
                       "Skip ring connect failure notify for first failure, reason=%d", reason);
            return;
        }
    }
    MASTER_LOG(3u, fn_maybe_notify, G2_FW_SINCE(2, 3, 2, 14, 3064u, G2_FW_SINCE(2, 3, 0, 24, 3067u, G2_FW_SINCE(2, 2, 10, 10, 2987u, G2_FW_SINCE(2, 2, 9, 22, 2604u, G2_FW_SINCE(2, 2, 7, 14, 0x436u, 0x394u))))), 0x0c400000u,
               "Notify ring connect failure after second failure, reason=%d", reason);
    audio_ble_master_failure_notify = 0u;
    audio_ble_master_failure_count = 0u;
    fw_event_loop_push_delayed(EVT_CB(PB_TxEncodeNotifyRingConnectInfo), reason, 1000u);
}

/* Back-off: 2 s for the first 10 retries, then (n - 10) * 10 s, capped at 30 min
 * from retry 190 on. A 0x3e near miss resets the count and retries in 2 s. */
#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* 2.2.9.22 0x4B15A4: every failure feeds the storm tracker; the retry delay is a flat 2 s and the
 * logs are suppressed (counted) while a storm is active. */
/* 2.3.0.24 0x4b3ae4 (_masterConnectEventRetry): only the app_ble_central.c log lines move. */
void _masterConnectEventRetry(uint8_t reason)
{
    ble_storm_note_failure_4adffc(reason);
    if (reason == HCI_ERR_CONN_FAIL) {
        APP_BleReconnRetryReset();
        if (ble_storm_note_suppressed_4ad1c0() == 0u)
            MASTER_LOG(3u, fn_retry, G2_FW_SINCE(2, 3, 2, 14, 3095u, G2_FW_SINCE(2, 3, 0, 24, 3098u, G2_FW_SINCE(2, 2, 10, 10, 3018u, 2635u))), 0x0c400000u,
                       "_masterConnectEventRetry: reason=0x%02x (conn-fail near miss), reset cnt, scheduleDelay = 2000 ms",
                       reason);
        central_schedule_master_connect_004a2618(2000u, 1u);
        return;
    }
    audio_ble_master_connect_wait++;
    if (ble_storm_note_suppressed_4ad1c0() == 0u)
        MASTER_LOG(3u, fn_retry, G2_FW_SINCE(2, 3, 2, 14, 3102u, G2_FW_SINCE(2, 3, 0, 24, 3105u, G2_FW_SINCE(2, 2, 10, 10, 3025u, 2642u))), 0x0c400000u, "[RECONN] retry=%d", audio_ble_master_connect_wait);
    if (ble_storm_note_suppressed_4ad1c0() == 0u)
        MASTER_LOG(3u, fn_retry, G2_FW_SINCE(2, 3, 2, 14, 3106u, G2_FW_SINCE(2, 3, 0, 24, 3109u, G2_FW_SINCE(2, 2, 10, 10, 3029u, 2646u))), 0x0c800000u, "_masterConnectEventRetry: reason=0x%02x nextInterval = %u ms",
                   reason, 2000u);
    central_schedule_master_connect_004a2618(2000u, 1u);
}
#else
void _masterConnectEventRetry(uint8_t reason)
{
    if (reason == HCI_ERR_CONN_FAIL) {
        audio_ble_master_connect_wait = 0u;
        MASTER_LOG(3u, fn_retry, G2_FW_SINCE(2, 2, 7, 14, 0x450u, 0x3aeu), 0x0c400000u,
                   "_masterConnectEventRetry: reason=0x%02x (conn-fail near miss), reset cnt, scheduleDelay = 2000 ms",
                   reason);
        central_schedule_master_connect_004a2618(2000u, 1u);
        return;
    }
    audio_ble_master_connect_wait++;
    MASTER_LOG(3u, fn_retry, G2_FW_SINCE(2, 2, 7, 14, 0x457u, 0x3b5u), 0x0c400000u, "_masterConnectEventRetry: retryCnt = %d",
               audio_ble_master_connect_wait);
    uint32_t interval = 1800000u;
    if (audio_ble_master_connect_wait >= 190u)
        MASTER_LOG(3u, fn_retry, G2_FW_SINCE(2, 2, 7, 14, 0x45fu, 0x3bdu), 0x0c000000u,
                   "_masterConnectEventRetry: retryCnt >= 30, switch to 30 min interval");
    else if (audio_ble_master_connect_wait <= 10u)
        interval = 2000u;
    else
        interval = ((uint32_t)audio_ble_master_connect_wait - 10u) * 10000u;
    MASTER_LOG(3u, fn_retry, G2_FW_SINCE(2, 2, 7, 14, 0x46bu, 0x3c9u), 0x0c800000u,
               "_masterConnectEventRetry: reason=0x%02x nextInterval = %lu ms", reason, (unsigned long)interval);
    central_schedule_master_connect_004a2618(interval, 1u);
}
#endif
