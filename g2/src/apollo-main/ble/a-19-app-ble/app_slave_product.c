/* Product variants of Cordio app_slave.c, stock
 * D:\01_workspace\s200_ap510b_iar_git\third_party\cordio\ble-profiles\sources\apps\app\app_slave.c.
 * Native appSlaveResolvedAddrInd 0x4b3792..0x4b38f1 and AppSlaveProcDmMsg
 * 0x4b3ca4..0x4b422f; literal pools 0x4b3c8c..0x4b3ca3, 0x4b3f8c..0x4b3f93,
 * 0x4b416c, 0x4b4230..0x4b423f, 0x4b42e4..0x4b42ef, 0x4b4504, 0x4b46f0..0x4b471b.
 *
 * Differences from public Cordio af/app_slave.c:
 *  - appSlaveResolvedAddrInd logs when no resolution is in progress; on a
 *    resolved RPA it restores the bonded CCC table, client-supported-features
 *    record, CSRK and sign counter (work public Cordio does at connection
 *    open), sets the "peer resolved" flag at RAM 0x20074f93, and on the way out
 *    sends a slave security request when the link has no bond record.
 *  - AppSlaveProcDmMsg ignores DM_CONN_UPDATE_IND, logs data-length changes,
 *    requests 251-byte / 2120 us PDUs when the peer's remote features include
 *    LE Data Packet Length Extension, and reboots the EM9305 and resets DM on
 *    event 0x79 (hardware error in this stack's event numbering). The
 *    connection control block lookup also tests hdr.param against 0x20/0x79.
 *  - 2.2.7.14 (AppSlaveProcDmMsg 0x4b604c..0x4b6663): DLE is requested only on an encrypted link,
 *    else deferred (appConnCb_t +0x30/+0x34) until appSecEncryptInd 0x4b5d40 or the deferred-DLE
 *    timer (appSlaveProcMsg 0x4b5eb0 -> appSlaveDleFlush 0x4b5828); the BLE diagnostics watchdog is
 *    armed on each request (0x4ba334) and disarmed on the data-length change (0x4ba39a); a
 *    hardware error first opens a stack-reset session (0x4b9bf4).
 * Other app_slave.c functions live in ble/ble-app and ble/u-02-cordio-variants. */
#include <stdint.h>
#include "../../include/g2_fw_version.h"
#include <stddef.h>
#include "../../include/g2_trace_compact.h"
/* Cordio appConnCb_t row size: 0x30, 0x44 from 2.2.7.14 (array 0x200717b0 -> 0x20071680;
 * 20 bytes appended, the 0x00..0x2f fields keep their offsets). */
#ifndef APP_CONN_CB_STRIDE
#define APP_CONN_CB_STRIDE G2_FW_SINCE(2, 2, 7, 14, 0x44u, 0x30u)
#endif

/* Cordio DM event ids as compared by the stock code. */
#define DM_RESET_CMPL_IND           0x20u
#define DM_ADV_STOP_IND             0x22u
#define DM_CONN_OPEN_IND            0x27u
#define DM_CONN_CLOSE_IND           0x28u
#define DM_CONN_UPDATE_IND          0x29u
#define DM_PRIV_RESOLVED_ADDR_IND   0x37u
#define DM_REM_CONN_PARAM_REQ_IND   0x40u
#define DM_CONN_DATA_LEN_CHANGE_IND 0x41u
#define DM_ADV_SET_STOP_IND         0x48u
#define DM_REMOTE_FEATURES_IND      0x57u
#define DM_HW_ERROR_IND             0x79u

#define HCI_SUCCESS                 0x00u
#define HCI_ERR_AUTH_FAILURE        0x05u
#define DM_KEY_IRK                  0x04u
#define DM_KEY_CSRK                 0x08u
#define ATTS_CLIENT_CHANGE_PENDING  0x03u /* change-aware state that needs a Service Changed */
#define HCI_LE_SUP_FEAT_DATA_LEN_EXT 0x20u /* remote features byte 0, bit 5 */
#define APP_DLE_TX_OCTETS           0xfbu
#define APP_DLE_TX_TIME_US          0x848u

/* Cordio wsfMsgHdr_t / dmEvt_t head. */
typedef struct {
    uint16_t param;  /* +0 connection id */
    uint8_t event;   /* +2 */
    uint8_t status;  /* +3 */
} app_dm_hdr_t;

/* Cordio appConnCb_t, 0x30-byte rows at RAM 0x200717b0. */
typedef struct {
    void *db_hdl;     /* +0x00 */
    uint8_t conn_id;  /* +0x04 */
    uint8_t rest[APP_CONN_CB_STRIDE - 5u];
} app_conn_cb_t;
_Static_assert(sizeof(app_conn_cb_t) == APP_CONN_CB_STRIDE, "appConnCb_t row");

/* Cordio appSecCfg_t behind the pointer cell 0x20074358. */
typedef struct {
    uint8_t auth;          /* +0 */
    uint8_t pad[3];
    uint8_t initiate_sec;  /* +4 */
} app_sec_cfg_t;

/* appSlaveCb (RAM 0x200719c8) fields used here. */
#define APP_SLAVE_FIND_LTK     0x6cu
#define APP_SLAVE_DB_HDL       0x70u
#define APP_SLAVE_IN_PROGRESS  0x74u
#define APP_SLAVE_ADV_STOP_CB  G2_FW_SINCE(2, 2, 9, 22, 0x7cu, 0x78u) /* 0x84-byte appSlaveCb_t from 2.2.9.22 */
/* appDbRec_t fields used here. */
#define APP_DB_CCC_TBL         0x6cu
#define APP_DB_PEER_SIGN_CNT   0x80u

extern uint8_t audio_ble_subsystem_link_state_200719c8[];       /* appSlaveCb, RAM 0x200719c8 */
extern uint8_t audio_ble_atts_connection_rows[];                /* appConnCb[], RAM 0x200717b0 */
extern const app_sec_cfg_t *audio_ble_comm_profile_slot;        /* pAppSecCfg, RAM 0x20074358 */
extern volatile uint8_t g2_app_slave_peer_resolved;            /* RAM 0x20074f93 */

extern void AttsCccInitTable(uint8_t conn_id, uint16_t *ccc_tbl);                       /* 0x52c244 */
extern void AttsCsfConnOpen(uint8_t conn_id, uint8_t change_aware_state, uint8_t *csf); /* 0x52d370 */
extern void GattSendServiceChangedInd(uint8_t conn_id, uint16_t start, uint16_t end);    /* 0x4b5a44 */
extern void AttsSetCsrk(uint8_t conn_id, uint8_t *csrk, uint8_t authenticated);          /* 0x52dbb8 */
extern void AttsSetSignCounter(uint8_t conn_id, uint32_t sign_counter);                  /* 0x52dbd6 */
extern const uint8_t *DmConnPeerAddr(uint8_t conn_id);                                   /* 0x4b6eea */
extern void DmPrivResolveAddr(const uint8_t *addr, const uint8_t *irk, uint16_t param);  /* 0x4d27f6 */
extern void DmSecSlaveReq(uint8_t conn_id, uint8_t auth);                                /* 0x52bb00 */
extern void DmConnSetDataLen(uint8_t conn_id, uint16_t tx_octets, uint16_t tx_time);    /* 0x4b6e6c */
extern void DmDevReset(void);                                                            /* 0x4b3026 */
extern void HciDrvRadioBoot(uint8_t cold_boot);                                          /* 0x4b48a6 */
extern void WsfTrace(const char *level, const char *format, ...);                        /* 0x52a63c */

extern void audio_ble_pair_record_flags_47b40c(uint32_t db_hdl, void *change_aware_state,
                                               uint32_t *csf);          /* AppDbGetCsfRecord */
extern uint32_t audio_ble_link_mask_select_47ae78(uint32_t db_hdl, uint8_t type,
                                                  uint8_t *sec_level);  /* AppDbGetKey */
extern uint32_t audio_ble_pair_record_next_47a630(uint32_t db_hdl);    /* AppDbGetNextRecord */
extern void audio_ble_slave_resolve_4b36b2(void *conn_cb);              /* appSecRspLtk */
extern void audio_ble_subsystem_child_4b32d4(void);                     /* appSlaveAdvModeInit */
extern void appSlaveConnOpen_4b36fc(void *event, uint8_t *conn_cb);
extern void app_slave_conn_close_4b3720(const app_dm_hdr_t *event, app_conn_cb_t *conn_cb);
extern void app_slave_remote_conn_param_req_4b38f2(const app_dm_hdr_t *event, app_conn_cb_t *conn_cb);

extern uint32_t audio_ble_hci_vendor_log_enabled_4c9c50(void);
extern int32_t audio_l2c_strncmp(const char *a, const char *b, uint32_t n); /* strncmp 0x44b610 */
extern uint32_t audio_log_flags(void); /* 0x43d0ce */
extern void audio_log_extended(uint8_t, const char *, const char *, const char *, uint32_t, const char *, ...); /* 0x43d574 */
extern uint32_t compress_log_output(uint32_t, const char *, const char *, ...); /* 0x43ce9e */

static const char s_app[] = "APP";   /* ROM 0x4b4234 / 0x4b3f90 */
static const char s_err[] = "ERR";   /* ROM 0x4b423c / 0x4b3f8c */
static const char s_hci[] = "HCI";   /* ROM 0x4b4504 / 0x4b416c */
static const char s_info[] = "INFO"; /* ROM 0x78cb54 */
static const char s_warn[] = "WARN"; /* ROM 0x78cb5c */
static const char s_module[] = "app_slave"; /* ROM 0x78a2ec */
static const char s_path[] =
    G2_STOCK_ROOT "\\third_party\\cordio\\ble-profiles\\sources\\apps\\app\\app_slave.c"; /* ROM 0x6da160 */
static const char s_resolved[] = "appSlaveResolvedAddrInd"; /* ROM 0x7754f4 */
static const char s_not_in_progress[] =
    "appSlaveResolvedAddrInd: Address resolution not in progress, ignoring result"; /* ROM 0x6eb8f8 */
static const char s_not_in_progress_short[] =
    "[app_slave]appSlaveResolvedAddrInd: Address resolution not in progress, ignoring result"; /* ROM 0x6e26a0 */
#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* 2.2.9.22 resolution token: appSlaveCb +0x76 = connId | seq << 8 (DmPrivResolveAddr param), +0x79 = connId
 * of the LTK request waiting on the resolution. */
#define APP_SLAVE_RESOLVE_TOKEN   0x76u
#define APP_SLAVE_FIND_LTK_CONN   0x79u
static const char s_token_drop[] =
    "appSlaveResolvedAddrInd: token=%04x != owner=%04x, dropped";                  /* ROM 0x733b0c */
static const char s_token_drop_short[] =
    "[app_slave]appSlaveResolvedAddrInd: token=%04x != owner=%04x, dropped";       /* ROM 0x716b5c */
static const char s_token_null[] =
    "appSlaveResolvedAddrInd: token=%04x matched but pCb is NULL, abort";            /* ROM 0x71f63c */
static const char s_token_null_short[] =
    "[app_slave]appSlaveResolvedAddrInd: token=%04x matched but pCb is NULL, abort"; /* ROM 0x70820c */
static const char s_exhausted[] =
    "appSlaveResolvedAddrInd: resolution exhausted with LTK req pending, reply negative"; /* 0x4c581c */
static const char s_exhausted_short[] =
    "[app_slave]appSlaveResolvedAddrInd: resolution exhausted with LTK req pending, reply negative";
static uint16_t rd16_token(const uint8_t *slave)
{
    return *(const uint16_t *)(const void *)(slave + APP_SLAVE_RESOLVE_TOKEN);
}
#endif
static const char s_proc_dm[] = "AppSlaveProcDmMsg"; /* ROM 0x77e118 */
#if !G2_FW_AT_LEAST(2, 2, 9, 22)
static const char s_data_len[] = "data length exchange, status= %d, maxRXLen= %d, maxTXlen= %d"; /* ROM 0x7096a4 */
#endif
static const char s_remote_feat[] = "remote feature: 0x%x,  DLE:0x%x"; /* ROM 0x75e090 */
static const char s_dle_yes[] = "Remote device support DLE"; /* ROM 0x769890 */
static const char s_dle_no[] = "Remote device doesn't support DLE"; /* ROM 0x7520e8 */

#if G2_FW_AT_LEAST(2, 2, 7, 14)
/* Deferred LE data length request (2.2.7.14). appConnCb_t +0x30 g2DlePending, +0x34 g2DleTimer
 * (wsfTimer_t; appSlaveProcConnOpen 0x4b57b4 sets handler appHandlerId, event 0x11, param connId). */
#define APP_CONN_CB_DLE_PENDING 0x30u
#define APP_CONN_CB_DLE_TIMER   0x34u
#define APP_DLE_TIMER_EVENT     0x11u
#define APP_DLE_RETRY_MS        1000u
extern uint8_t DmConnSecLevel(uint8_t conn_id);                  /* 2.2.7.14 0x4b9672 */
extern uint8_t DmConnCheckIdle(uint8_t conn_id);                 /* 2.2.7.14 0x4b9862 */
extern void WsfTimerStartMs(void *timer, uint32_t ms);           /* 2.2.7.14 0x52fa00 */
extern void WsfTimerStop(void *timer);                           /* 2.2.7.14 0x52fa0e */
#if G2_FW_AT_LEAST(2, 2, 9, 22)
extern void ble_diag_watch_arm(uint8_t link, uint8_t conn_id, uint16_t a, uint16_t b); /* 922 0x4cc7fa */
#define BLE_DIAG_WATCH_ARM(conn_id) ble_diag_watch_arm(1u, (uint8_t)(conn_id), APP_DLE_TX_OCTETS, APP_DLE_TX_TIME_US)
static const char s_dle_req[] = "[DLE] req(immediate) connId=%d maxTx=%d maxTime=%d";                /* 922 ROM 0x74ae10 */
static const char s_dle_req_short[] = "[app_slave][DLE] req(immediate) connId=%d maxTx=%d maxTime=%d"; /* 922 ROM 0x729750 */
static const char s_dle_done[] = "[DLE] done connId=%d maxRx=%d maxTx=%d";                          /* 922 ROM 0x76e168 */
static const char s_dle_done_short[] = "[app_slave][DLE] done connId=%d maxRx=%d maxTx=%d";           /* 922 ROM 0x74ae44 */
#else
extern void ble_diag_watch_arm(uint8_t link, uint16_t a, uint16_t b); /* 0x4ba334 */
#define BLE_DIAG_WATCH_ARM(conn_id) ble_diag_watch_arm(1u, APP_DLE_TX_OCTETS, APP_DLE_TX_TIME_US)
#endif
extern void ble_diag_watch_disarm(uint8_t link);                 /* 0x4ba39a */
extern void ble_diag_reset_begin(uint8_t reason);                /* 0x4b9bf4 */
static const char s_dle_deferred[] =
    "appSlaveDleDefer: connId=%d DLE deferred until encrypted";          /* ROM 0x71a100 */
static const char s_dle_deferred_short[] =
    "[app_slave]appSlaveDleDefer: connId=%d DLE deferred until encrypted"; /* ROM 0x707b5c */
static const char s_dle_flush_fn[] = "appSlaveDleFlush";                 /* ROM 0x786344 */
#if G2_FW_AT_LEAST(2, 2, 9, 22)
static const char s_dle_flush[] = "[DLE] req(deferred) connId=%d maxTx=%d maxTime=%d"; /* 922 ROM 0x74addc */
static const char s_dle_flush_short[] =
    "[app_slave][DLE] req(deferred) connId=%d maxTx=%d maxTime=%d";      /* 922 ROM 0x7296d0 */
#else
static const char s_dle_flush[] = "appSlaveDleFlush: connId=%d send deferred DLE"; /* ROM 0x739488 */
static const char s_dle_flush_short[] =
    "[app_slave]appSlaveDleFlush: connId=%d send deferred DLE";          /* ROM 0x71a088 */
#endif
static const char s_proc_msg_fn[] = "appSlaveProcMsg";                   /* ROM 0x78d58c */
static const char s_dle_busy[] =
    "appSlaveDleDefer: connId=%d SMP/ENC busy at timeout, retry in %dms";  /* ROM 0x707b18 */
static const char s_dle_busy_short[] =
    "[app_slave]appSlaveDleDefer: connId=%d SMP/ENC busy at timeout, retry in %dms"; /* ROM 0x6f2a5c */
#endif

/* Cordio APP_TRACE_INFOn expansion of this build: the level string picks the
 * extended-log level (ERR 1, WARN 2, INFO 3, other 4) when vendor logging is
 * enabled; otherwise the record goes to WsfTrace unless the module is HCI.
 * Every call site here uses level "INFO" and module "APP". */
#define APP_TRACE(line, ...)                                                                   \
    do {                                                                                            \
        uint8_t lvl_ = 0u;                                                                          \
        if (audio_ble_hci_vendor_log_enabled_4c9c50() != 0u && audio_l2c_strncmp(s_info, s_err, 3u) == 0)       \
            lvl_ = 1u;                                                                              \
        else if (audio_ble_hci_vendor_log_enabled_4c9c50() != 0u && audio_l2c_strncmp(s_info, s_warn, 4u) == 0) \
            lvl_ = 2u;                                                                              \
        else if (audio_ble_hci_vendor_log_enabled_4c9c50() != 0u && audio_l2c_strncmp(s_info, s_info, 4u) == 0) \
            lvl_ = 3u;                                                                              \
        else if (audio_ble_hci_vendor_log_enabled_4c9c50() != 0u)                                   \
            lvl_ = 4u;                                                                              \
        if (lvl_ != 0u) {                                                                           \
            if ((audio_log_flags() & 2u) != 0u)                                                     \
                audio_log_extended(lvl_, s_app, s_path, s_proc_dm, (line), __VA_ARGS__);           \
            if (lvl_ == 1u)                                                                         \
                G2_TRACE_COMPACT_L1(__VA_ARGS__);                                                   \
        } else if (audio_ble_hci_vendor_log_enabled_4c9c50() == 0u ||                               \
                   audio_l2c_strncmp(s_app, s_hci, 3u) != 0) {                                      \
            WsfTrace(s_info, __VA_ARGS__);                                                          \
        }                                                                                           \
    } while (0)

static uint32_t rd32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static void wr32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
}

/* 2.2.9.22 0x4c4ea6 appSlaveResolvedAddrInd: token check / NULL abort, LTK-conn match, IRK skip loop, exhausted
 * negative reply; checked instruction by instruction against 0x4c4ea6..0x4c5168.
 * 2.2.10.10 0x4c6fa8..0x4c726a: same code, only the four log lines move (0x314/0x324/0x32e/0x3d2). */
void appSlaveResolvedAddrInd_4b3792(const app_dm_hdr_t *msg, app_conn_cb_t *cb)
{
    uint8_t *const slave = audio_ble_subsystem_link_state_200719c8;

    if (slave[APP_SLAVE_IN_PROGRESS] == 0u) {
        if ((audio_log_flags() & 2u) != 0u)
            audio_log_extended(2u, s_module, s_path, s_resolved, G2_FW_SINCE(2, 2, 10, 10, 0x314u, G2_FW_SINCE(2, 2, 9, 22, 0x2c5u, G2_FW_SINCE(2, 2, 7, 14, 0x29bu, 0x270u))), s_not_in_progress);
        if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
            (void)compress_log_output(0x08000000u, s_not_in_progress_short, s_not_in_progress_short);
        return;
    }
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    /* 2.2.9.22 0x4c4efe: drop results for a superseded resolution, abort without a connection. */
    if (msg->param != rd16_token(slave)) {
        if ((audio_log_flags() & 2u) != 0u)
            audio_log_extended(2u, s_module, s_path, s_resolved, G2_FW_SINCE(2, 2, 10, 10, 0x324u, 0x2d5u), s_token_drop, msg->param, rd16_token(slave));
        if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
            (void)compress_log_output(0x08800000u, s_token_drop_short, s_token_drop_short, msg->param, rd16_token(slave));
        return;
    }
    if (cb == NULL) {
        if ((audio_log_flags() & 2u) != 0u)
            audio_log_extended(1u, s_module, s_path, s_resolved, G2_FW_SINCE(2, 2, 10, 10, 0x32eu, 0x2dfu), s_token_null, rd16_token(slave));
        if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
            (void)compress_log_output(0x04400000u, s_token_null_short, s_token_null_short, rd16_token(slave));
        slave[APP_SLAVE_IN_PROGRESS] = 0u;
        *(uint16_t *)(void *)(slave + APP_SLAVE_RESOLVE_TOKEN) = 0u;
        slave[APP_SLAVE_FIND_LTK] = 0u;
        slave[APP_SLAVE_FIND_LTK_CONN] = 0u;
        return;
    }
#endif

    if (msg->status == HCI_SUCCESS) {
        g2_app_slave_peer_resolved = 1u;
        cb->db_hdl = (void *)(uintptr_t)rd32(slave + APP_SLAVE_DB_HDL);
        if (cb->db_hdl != NULL) {
            uint8_t *rec = (uint8_t *)cb->db_hdl;
            uint8_t change_aware;
            uint32_t csf;
            if ((uintptr_t)rec + APP_DB_CCC_TBL != 0u)
                AttsCccInitTable(cb->conn_id, (uint16_t *)(void *)(rec + APP_DB_CCC_TBL));
            audio_ble_pair_record_flags_47b40c((uint32_t)(uintptr_t)rec, &change_aware, &csf);
            AttsCsfConnOpen(cb->conn_id, change_aware, (uint8_t *)(uintptr_t)csf);
            if (change_aware == ATTS_CLIENT_CHANGE_PENDING)
                GattSendServiceChangedInd(cb->conn_id, 1u, 0xffffu);
            uint32_t csrk = audio_ble_link_mask_select_47ae78((uint32_t)(uintptr_t)rec, DM_KEY_CSRK, NULL);
            if (csrk != 0u) {
                AttsSetCsrk(cb->conn_id, (uint8_t *)(uintptr_t)csrk, 0u);
                AttsSetSignCounter(cb->conn_id, rd32((uint8_t *)cb->db_hdl + APP_DB_PEER_SIGN_CNT));
            }
        }
        /* LTK was requested while the master's address was being resolved. */
#if G2_FW_AT_LEAST(2, 2, 9, 22)
        if (slave[APP_SLAVE_FIND_LTK] != 0u && slave[APP_SLAVE_FIND_LTK_CONN] == cb->conn_id) {
            audio_ble_slave_resolve_4b36b2(cb);
            slave[APP_SLAVE_FIND_LTK] = 0u;
            slave[APP_SLAVE_FIND_LTK_CONN] = 0u;
        }
#else
        if (slave[APP_SLAVE_FIND_LTK] != 0u) {
            audio_ble_slave_resolve_4b36b2(cb);
            slave[APP_SLAVE_FIND_LTK] = 0u;
        }
#endif
    } else if (msg->status == HCI_ERR_AUTH_FAILURE && rd32(slave + APP_SLAVE_DB_HDL) != 0u) {
        /* Not resolved: try the IRK of the next bonded record. */
        if (audio_ble_link_mask_select_47ae78(rd32(slave + APP_SLAVE_DB_HDL), DM_KEY_IRK, NULL) != 0u)
            (void)DmConnPeerAddr(cb->conn_id);
#if G2_FW_AT_LEAST(2, 2, 9, 22)
        /* 2.2.9.22 0x4c508e: skip records without an IRK; resolve again under the same token. */
        uint32_t irk = 0u;
        wr32(slave + APP_SLAVE_DB_HDL, audio_ble_pair_record_next_47a630(rd32(slave + APP_SLAVE_DB_HDL)));
        while (rd32(slave + APP_SLAVE_DB_HDL) != 0u) {
            irk = audio_ble_link_mask_select_47ae78(rd32(slave + APP_SLAVE_DB_HDL), DM_KEY_IRK, NULL);
            if (irk != 0u)
                break;
            wr32(slave + APP_SLAVE_DB_HDL, audio_ble_pair_record_next_47a630(rd32(slave + APP_SLAVE_DB_HDL)));
        }
        if (rd32(slave + APP_SLAVE_DB_HDL) != 0u && irk != 0u) {
            DmPrivResolveAddr(DmConnPeerAddr(cb->conn_id), (const uint8_t *)(uintptr_t)irk, rd16_token(slave));
            return; /* not done yet */
        }
#else
        wr32(slave + APP_SLAVE_DB_HDL, audio_ble_pair_record_next_47a630(rd32(slave + APP_SLAVE_DB_HDL)));
        if (rd32(slave + APP_SLAVE_DB_HDL) != 0u) {
            uint32_t irk = audio_ble_link_mask_select_47ae78(rd32(slave + APP_SLAVE_DB_HDL), DM_KEY_IRK, NULL);
            if (irk != 0u) {
                DmPrivResolveAddr(DmConnPeerAddr(cb->conn_id), (const uint8_t *)(uintptr_t)irk, msg->param);
                return; /* not done yet */
            }
        }
#endif
    }

    slave[APP_SLAVE_IN_PROGRESS] = 0u;
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    *(uint16_t *)(void *)(slave + APP_SLAVE_RESOLVE_TOKEN) = 0u;
    if (slave[APP_SLAVE_FIND_LTK] != 0u && slave[APP_SLAVE_FIND_LTK_CONN] == cb->conn_id) {
        if ((audio_log_flags() & 2u) != 0u)
            audio_log_extended(2u, s_module, s_path, s_resolved, G2_FW_SINCE(2, 2, 10, 10, 0x3d2u, 0x383u), s_exhausted);
        if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
            (void)compress_log_output(0x08000000u, s_exhausted_short, s_exhausted_short);
        audio_ble_slave_resolve_4b36b2(cb);
        slave[APP_SLAVE_FIND_LTK] = 0u;
        slave[APP_SLAVE_FIND_LTK_CONN] = 0u;
    }
#endif
    if (cb->db_hdl == NULL && audio_ble_comm_profile_slot->initiate_sec != 0u)
        DmSecSlaveReq(cb->conn_id, audio_ble_comm_profile_slot->auth);
}

/* 2.2.9.22 0x4c582c AppSlaveProcDmMsg: resolved-address token connId, APP_TRACE compact ERR record and 922
 * lines, DLE immediate/done logs, no diag reset on HW error; checked against 0x4c582c..0x4c5e4c. */
void AppSlaveProcDmMsg_4b3ca4(const app_dm_hdr_t *msg)
{
    app_conn_cb_t *cb = NULL;
    uint8_t *const slave = audio_ble_subsystem_link_state_200719c8;

#if G2_FW_AT_LEAST(2, 2, 9, 22)
    /* 0x4c5834: a resolved-address event carries the token; its low byte is the connId. */
    if (msg->event == DM_PRIV_RESOLVED_ADDR_IND) {
        if ((uint8_t)msg->param != 0u && (uint8_t)msg->param < 4u)
            cb = (app_conn_cb_t *)(void *)(audio_ble_atts_connection_rows + (uint32_t)(uint8_t)msg->param * APP_CONN_CB_STRIDE - APP_CONN_CB_STRIDE);
    } else
#endif
    if (msg->event != DM_ADV_STOP_IND && msg->event != DM_ADV_SET_STOP_IND &&
        msg->param != DM_RESET_CMPL_IND && msg->param != DM_HW_ERROR_IND &&
        msg->param != 0u && msg->param < 4u)
        cb = (app_conn_cb_t *)(void *)(audio_ble_atts_connection_rows + (uint32_t)msg->param * APP_CONN_CB_STRIDE - APP_CONN_CB_STRIDE);

    switch (msg->event) {
    case DM_RESET_CMPL_IND:
        audio_ble_subsystem_child_4b32d4();
        break;

    case DM_ADV_STOP_IND:
    case DM_ADV_SET_STOP_IND: {
        void (*adv_stop_cb)(const app_dm_hdr_t *) =
            (void (*)(const app_dm_hdr_t *))(uintptr_t)rd32(slave + APP_SLAVE_ADV_STOP_CB);
        if (adv_stop_cb != NULL)
            adv_stop_cb(msg);
        break;
    }

    case DM_CONN_OPEN_IND:
        appSlaveConnOpen_4b36fc((void *)(uintptr_t)msg, (uint8_t *)cb);
        break;

    case DM_CONN_CLOSE_IND:
        app_slave_conn_close_4b3720(msg, cb);
        break;

    case DM_CONN_UPDATE_IND:
        break;

    case DM_PRIV_RESOLVED_ADDR_IND:
        appSlaveResolvedAddrInd_4b3792(msg, cb);
        break;

    case DM_REM_CONN_PARAM_REQ_IND:
        app_slave_remote_conn_param_req_4b38f2(msg, cb);
        break;

    case DM_CONN_DATA_LEN_CHANGE_IND: {
        /* hciLeDataLenChangeEvt_t: +6 maxTxOctets, +10 maxRxOctets. */
        const uint16_t *f = (const uint16_t *)(const void *)msg;
#if G2_FW_AT_LEAST(2, 2, 9, 22)
        /* 2.2.9.22 0x4c5ddc: plain app_slave log instead of the APP_TRACE record. */
        if ((audio_log_flags() & 2u) != 0u)
            audio_log_extended(3u, s_module, s_path, s_proc_dm, G2_FW_SINCE(2, 2, 10, 10, 1743u, 0x678u), s_dle_done, msg->param, f[5], f[3]);
        if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
            (void)compress_log_output(0x0cc00000u, s_dle_done_short, s_dle_done_short, msg->param, f[5], f[3]);
#else
        APP_TRACE(G2_FW_SINCE(2, 2, 7, 14, 0x5dfu, 0x574u), s_data_len, msg->status, f[5], f[3]);
#endif
#if G2_FW_AT_LEAST(2, 2, 7, 14)
        ble_diag_watch_disarm(1u); /* 2.2.7.14 0x4b663a */
#endif
        break;
    }

    case DM_REMOTE_FEATURES_IND: {
        const uint8_t *features = (const uint8_t *)(const void *)msg + 8u;
        uint8_t dle = features[0] & HCI_LE_SUP_FEAT_DATA_LEN_EXT;
        APP_TRACE(G2_FW_SINCE(2, 2, 10, 10, 1692u, G2_FW_SINCE(2, 2, 9, 22, 0x645u, G2_FW_SINCE(2, 2, 7, 14, 0x5b8u, 0x55bu))), s_remote_feat, features[0], dle);
        if (dle == HCI_LE_SUP_FEAT_DATA_LEN_EXT) {
            APP_TRACE(G2_FW_SINCE(2, 2, 10, 10, 1695u, G2_FW_SINCE(2, 2, 9, 22, 0x648u, G2_FW_SINCE(2, 2, 7, 14, 0x5bbu, 0x55eu))), s_dle_yes);
#if G2_FW_AT_LEAST(2, 2, 7, 14)
            /* 2.2.7.14 0x4b6360: request DLE only on an encrypted link; otherwise defer it until
             * appSecEncryptInd, or the 5 s timer (appSlaveProcMsg event 0x11). */
            if (DmConnSecLevel((uint8_t)msg->param) != 0u) {
                DmConnSetDataLen((uint8_t)msg->param, APP_DLE_TX_OCTETS, APP_DLE_TX_TIME_US);
#if G2_FW_AT_LEAST(2, 2, 9, 22)
                /* 2.2.9.22 0x4c5bda */
                if ((audio_log_flags() & 2u) != 0u)
                    audio_log_extended(3u, s_module, s_path, s_proc_dm, G2_FW_SINCE(2, 2, 10, 10, 1705u, 0x652u), s_dle_req, msg->param,
                                       APP_DLE_TX_OCTETS, APP_DLE_TX_TIME_US);
                if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
                    (void)compress_log_output(0x0cc00000u, s_dle_req_short, s_dle_req_short, msg->param,
                                              APP_DLE_TX_OCTETS, APP_DLE_TX_TIME_US);
#endif
                BLE_DIAG_WATCH_ARM(msg->param); /* 922 0x4c5c3a */
            } else if (cb != NULL) {
                uint8_t *row = (uint8_t *)cb;
                row[APP_CONN_CB_DLE_PENDING] = 1u;
                WsfTimerStartMs(row + APP_CONN_CB_DLE_TIMER, 5000u);
                if ((audio_log_flags() & 2u) != 0u)
                    audio_log_extended(3u, s_module, s_path, s_proc_dm, G2_FW_SINCE(2, 2, 10, 10, 1716u, G2_FW_SINCE(2, 2, 9, 22, 0x65du, 0x5c9u)), s_dle_deferred, msg->param);
                if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
                    (void)compress_log_output(0x0c400000u, s_dle_deferred_short, s_dle_deferred_short,
                                              msg->param);
            }
#else
            DmConnSetDataLen((uint8_t)msg->param, APP_DLE_TX_OCTETS, APP_DLE_TX_TIME_US);
#endif
        } else {
            APP_TRACE(G2_FW_SINCE(2, 2, 10, 10, 1721u, G2_FW_SINCE(2, 2, 9, 22, 0x662u, G2_FW_SINCE(2, 2, 7, 14, 0x5ceu, 0x563u))), s_dle_no);
        }
        break;
    }

    case DM_HW_ERROR_IND:
#if G2_FW_AT_LEAST(2, 2, 7, 14) && !G2_FW_AT_LEAST(2, 2, 9, 22)
        ble_diag_reset_begin(((const uint8_t *)(const void *)msg)[4]); /* 2.2.7.14 0x4b6642; gone in 2.2.9.22 (0x4c5e3e) */
#endif
#if !G2_FW_AT_LEAST(2, 2, 10, 10)
        HciDrvRadioBoot(0u);
        DmDevReset();
#endif
        /* 2.2.10.10 0x4c7f68 (2.2.9.22 0x4c5e3e): the hardware-error case no longer reboots the radio here. */
        break;

    default:
        break;
    }
}

#if G2_FW_AT_LEAST(2, 2, 7, 14)
/* 2.2.7.14 appSlaveDleFlush 0x4b5828 (new): send a deferred DLE request (appSecEncryptInd on
 * success, or the deferred-DLE timer once SMP/encryption is idle). */
void app_slave_dle_flush_4b5828(uint8_t conn_id, uint8_t *conn_cb)
{
    if (conn_cb[APP_CONN_CB_DLE_PENDING] == 0u)
        return;
    conn_cb[APP_CONN_CB_DLE_PENDING] = 0u;
    WsfTimerStop(conn_cb + APP_CONN_CB_DLE_TIMER);
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    /* 2.2.9.22 appSlaveDleFlush 0x4C4E04: "[DLE] req(deferred)" with the requested sizes, line 637. */
    if ((audio_log_flags() & 2u) != 0u)
        audio_log_extended(3u, s_module, s_path, s_dle_flush_fn, G2_FW_SINCE(2, 2, 10, 10, 716u, 637u), s_dle_flush, conn_id,
                           APP_DLE_TX_OCTETS, APP_DLE_TX_TIME_US);
    if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
        (void)compress_log_output(0x0cc00000u, s_dle_flush_short, s_dle_flush_short, conn_id,
                                  APP_DLE_TX_OCTETS, APP_DLE_TX_TIME_US);
#else
    if ((audio_log_flags() & 2u) != 0u)
        audio_log_extended(3u, s_module, s_path, s_dle_flush_fn, 0x253u, s_dle_flush, conn_id);
    if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
        (void)compress_log_output(0x0c400000u, s_dle_flush_short, s_dle_flush_short, conn_id);
#endif
    DmConnSetDataLen(conn_id, APP_DLE_TX_OCTETS, APP_DLE_TX_TIME_US);
    BLE_DIAG_WATCH_ARM(conn_id); /* 922 0x4c4e9e */
}

/* 2.2.9.22 appSlaveProcMsg 0x4C5674: busy log line 1458 only.
 * 2.2.7.14 appSlaveProcMsg 0x4b5eb0 (was 0x4b3bec): event 0x11 is the deferred-DLE timer. While
 * SMP pairing or encryption is still running (DmConnCheckIdle bits 0..1) it retries in 1 s,
 * otherwise it flushes the request. */
void app_slave_proc_msg_4b5eb0(const app_dm_hdr_t *msg)
{
    uint8_t *row = audio_ble_atts_connection_rows + (uint32_t)msg->param * APP_CONN_CB_STRIDE - APP_CONN_CB_STRIDE;
    if (msg->event != APP_DLE_TIMER_EVENT)
        return;
    uint16_t conn = msg->param;
    if (row[4] != (uint8_t)conn || row[APP_CONN_CB_DLE_PENDING] == 0u)
        return;
    if ((DmConnCheckIdle((uint8_t)conn) & 3u) != 0u) {
        if ((audio_log_flags() & 2u) != 0u)
            audio_log_extended(3u, s_module, s_path, s_proc_msg_fn, G2_FW_SINCE(2, 2, 10, 10, 1545u, G2_FW_SINCE(2, 2, 9, 22, 1458u, 0x537u)), s_dle_busy,
                               (uint8_t)conn, APP_DLE_RETRY_MS);
        if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
            (void)compress_log_output(0x0c800000u, s_dle_busy_short, s_dle_busy_short,
                                      (uint8_t)conn, APP_DLE_RETRY_MS);
        WsfTimerStartMs(row + APP_CONN_CB_DLE_TIMER, APP_DLE_RETRY_MS);
    } else {
        app_slave_dle_flush_4b5828((uint8_t)conn, row);
    }
}
#endif

#if G2_FW_AT_LEAST(2, 2, 10, 10)
/* 2.2.10.10 0x4c6db6 (new, app_slave.c, placed before appSlaveProcConnClose): local teardown of a
 * slave connection whose DM_CONN_CLOSE_IND will never arrive (stack reset with a stale connId,
 * _bleSlaveProcMsg DM_RESET_CMPL_IND). appSecConnClose + appSlaveProcConnClose without the
 * connectable-mode re-sync: the row is only cleared when it still holds conn_id, the pending
 * address resolution / LTK lookup only when it belongs to conn_id. */
extern void appConnUpdateTimerStop(app_conn_cb_t *conn_cb);          /* 2.2.10.10 0x4c6a0a */
extern void audio_ble_master_child_47a5c0(uint32_t handle);          /* AppDbCheckValidRecord, 2.2.10.10 0x483684 */
void AppSlaveConnForceClose_4c6db6(uint8_t conn_id)
{
    app_conn_cb_t *cb;
    uint8_t *slave;
    if (conn_id == 0u || conn_id >= 4u)
        return;
    cb = (app_conn_cb_t *)(void *)audio_ble_atts_connection_rows + (conn_id - 1);
    if (cb->conn_id == conn_id) {
        appConnUpdateTimerStop(cb);
        WsfTimerStop((uint8_t *)cb + APP_CONN_CB_DLE_TIMER);
        ((uint8_t *)cb)[APP_CONN_CB_DLE_PENDING] = 0u;
        if (cb->db_hdl != NULL)
            audio_ble_master_child_47a5c0((uint32_t)(uintptr_t)cb->db_hdl);
        g2_app_slave_peer_resolved = 0u;
        cb->conn_id = 0u;
        ((uint8_t *)cb)[13] = 0u; /* updateState = APP_CU_STATE_NONE */
        ((uint8_t *)cb)[9] = 0u;  /* setConnectable = FALSE */
    }
    slave = audio_ble_subsystem_link_state_200719c8;
    if (slave[APP_SLAVE_IN_PROGRESS] != 0u && (uint8_t)rd16_token(slave) == conn_id) {
        slave[APP_SLAVE_IN_PROGRESS] = 0u;
        *(uint16_t *)(void *)(slave + APP_SLAVE_RESOLVE_TOKEN) = 0u;
    }
    if (slave[APP_SLAVE_FIND_LTK] != 0u && slave[APP_SLAVE_FIND_LTK_CONN] == conn_id) {
        slave[APP_SLAVE_FIND_LTK] = 0u;
        slave[APP_SLAVE_FIND_LTK_CONN] = 0u;
    }
}
#endif

#if G2_FW_AT_LEAST(2, 2, 10, 10)
/* 2.2.10.10 appSlaveConnClose (0x4c6c2c, vendor app_slave.c body patched in sources.json): while the
 * enc-storm backoff is active (ble_adv_enc_backoff_active_475054) the advRestartCback call is vetoed
 * and this APP_TRACE_INFO0 is issued instead (line 528, 0x4c6c58). */
static const char s_conn_close_fn[] = "appSlaveConnClose";
static const char s_conn_close_veto[] = "appSlaveConnClose: adv restart vetoed (enc-storm backoff)";
void appSlaveConnCloseVetoTrace_4c6c58(void)
{
    uint8_t lvl = 0u;
    if (audio_ble_hci_vendor_log_enabled_4c9c50() != 0u && audio_l2c_strncmp(s_info, s_err, 3u) == 0)
        lvl = 1u;
    else if (audio_ble_hci_vendor_log_enabled_4c9c50() != 0u && audio_l2c_strncmp(s_info, s_warn, 4u) == 0)
        lvl = 2u;
    else if (audio_ble_hci_vendor_log_enabled_4c9c50() != 0u && audio_l2c_strncmp(s_info, s_info, 4u) == 0)
        lvl = 3u;
    else if (audio_ble_hci_vendor_log_enabled_4c9c50() != 0u)
        lvl = 4u;
    if (lvl != 0u) {
        if ((audio_log_flags() & 2u) != 0u)
            audio_log_extended(lvl, s_app, s_path, s_conn_close_fn, 528u, s_conn_close_veto);
        if (lvl == 1u)
            G2_TRACE_COMPACT_L1(s_conn_close_veto);
    } else if (audio_ble_hci_vendor_log_enabled_4c9c50() == 0u || audio_l2c_strncmp(s_app, s_hci, 3u) != 0) {
        WsfTrace(s_info, s_conn_close_veto);
    }
}
#endif
