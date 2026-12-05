/* Product GATT discovery state machine, stock
 * D:\01_workspace\s200_ap510b_iar_git\platform\ble\app_ble_discovery.c.
 * Native 0x5355e0..0x53609b APP_BleServerDiscCback (registered with
 * AppDiscRegister in app_ble_startup.c); literal pool 0x53609c..0x53618b.
 * APP_StartServiceDiscovery 0x5354c2 from the same file is
 * ble/ble-service/display_ble_service_discovery_enqueue.c.
 *
 * Role 0 (master) is the ring link: ring handles state[0..4], GATT handles
 * via row 4, then the ring service, then two CCC writes. Role 1 (slave) is
 * the phone link: handles from state+0x2a (8), GATT, then ANCS (if the ANCS
 * discovery starts), then four CCC writes. state+0x57 is discState and
 * state+0x5a the ANCS retry counter. */
#include <stdint.h>
#include "../../include/g2_fw_version.h"

/* Cordio app_api.h discovery status values in this build */
enum {
    APP_DISC_INIT = 0u, APP_DISC_READ_DATABASE_HASH = 1u, APP_DISC_SEC_REQUIRED = 2u,
    APP_DISC_START = 3u, APP_DISC_CMPL = 4u, APP_DISC_FAILED = 5u, APP_DISC_CFG_START = 6u,
    APP_DISC_CFG_CONN_START = 7u, APP_DISC_CFG_CMPL = 8u,
};
#define DM_ROLE_MASTER 0u
#define DM_ROLE_SLAVE 1u
#define EVEN_BLE_DISC_SLAVE_ANCS_SVC 1u
#define RING_EVT_DISC_DONE 4u
#define STATE_DISC_STATE 0x57u
#define STATE_ANCS_RETRY 0x5au
#define SLAVE_HDL_OFFSET 0x2au /* bytes: uint16_t index 21 */

/* RAM 0x20074310..0x20074327, filled by audio_ble_profile_handler_init:
 * [0] discovery state/handle block, [2] slave GATT handles, [3] ANCS handles,
 * [4] master GATT handles, [5] ring handles. */
extern uint32_t audio_ble_profile_runtime_rows[6];
extern const uint8_t g2_disc_cfg_list_master[2][8]; /* ROM 0x784dc0 attcDiscCfg_t[2] */
extern const uint8_t g2_disc_cfg_list_slave[4][8];  /* ROM 0x75daf0 attcDiscCfg_t[4] */

extern uint32_t audio_log_flags(void); /* 0x43d0ce */
extern void audio_log_extended(uint8_t, const char *, const char *, const char *, uint32_t, const char *, ...); /* 0x43d574 */
extern uint32_t compress_log_output(uint32_t, const char *, const char *, ...); /* 0x43ce9e */
extern uint8_t DmConnRole(uint8_t); /* 0x4b73c4 */
extern uint8_t app_ble_phone_type_get_4b8128(void);
extern void app_disc_set_hdl_list_532eb4(uint8_t connId, uint8_t hdlListLen, uint16_t *pHdlList);
extern void app_disc_complete_53303c(uint8_t connId, uint8_t status);
extern void app_disc_configure_533474(uint8_t connId, uint8_t status, uint8_t cfgListLen,
                                      const void *pCfgList, uint8_t hdlListLen, uint16_t *pHdlList);
extern void audio_ble_service_discovery_followup_5336e0(uint8_t connection); /* AppDiscReadDatabaseHash */
extern void AppMasterSecurityReq_503ea8(uint8_t conn_id);
extern void GattDiscover_4b59c0(uint8_t connection, uint16_t *handles);
extern void APP_BleRingSvcDiscover(uint8_t conn_id, uint16_t *handles); /* 0x4c487c */
extern uint8_t APP_BleAnccSvcDiscover(uint8_t conn_id, uint16_t *handles); /* 0x4bf82c */
extern uint32_t Thread_SendEvtToRingTask(uint32_t flags); /* 0x4c543e */

static const char module_tag[] = "ble.disc"; /* ROM 0x78a058 */
static const char source_file[] = G2_STOCK_ROOT "\\platform\\ble\\app_ble_discovery.c"; /* ROM 0x6f7fc4 */
static const char fn_name[] = "APP_BleServerDiscCback"; /* ROM 0x774eac */
static const char s_init[] = "APP_DISC_INIT DmConnRole(connId) = %d"; /* ROM 0x74733c */
static const char c_init[] = "[ble.disc]APP_DISC_INIT DmConnRole(connId) = %d"; /* ROM 0x731394 */
static const char s_init_reset[] = "[Service Discovery] Reset discState in APP_DISC_INIT: discState=%d"; /* ROM 0x6ffe3c */
static const char c_init_reset[] = "[ble.disc][Service Discovery] Reset discState in APP_DISC_INIT: discState=%d"; /* ROM 0x6eb3a8 */
static const char s_dbh[] = "APP_DISC_READ_DATABASE_HASH"; /* ROM 0x768f60 */
static const char c_dbh[] = "[ble.disc]APP_DISC_READ_DATABASE_HASH"; /* ROM 0x747364 */
static const char s_sec[] = "APP_DISC_SEC_REQUIRED"; /* ROM 0x774ec4 */
static const char c_sec[] = "[ble.disc]APP_DISC_SEC_REQUIRED"; /* ROM 0x75da70 */
static const char s_start[] = "APP_DISC_START"; /* ROM 0x784da0 */
static const char c_start[] = "[ble.disc]APP_DISC_START"; /* ROM 0x768f7c */
static const char s_failed[] = "APP_DISC_FAILED, discState = %d role %d(%d)"; /* ROM 0x73be54 */
static const char c_failed[] = "[ble.disc]APP_DISC_FAILED, discState = %d role %d(%d)"; /* ROM 0x71bc10 */
static const char s_cmpl[] = "APP_DISC_CMPL, discState = %d role %d(%d), status = %d"; /* ROM 0x71bc48 */
static const char c_cmpl[] = "[ble.disc]APP_DISC_CMPL, discState = %d role %d(%d), status = %d"; /* ROM 0x6ffe80 */
static const char s_fallthrough[] = "[Service Discovery] Fall-through from APP_DISC_FAILED, discState = %d"; /* ROM 0x6f8054 */
static const char c_fallthrough[] = "[ble.disc][Service Discovery] Fall-through from APP_DISC_FAILED, discState = %d"; /* ROM 0x6eb3f8 */
static const char s_ancs_ok[] = "[ANCS] Service discovery succeeded, reset retry counter"; /* ROM 0x71bc80 */
static const char c_ancs_ok[] = "[ble.disc][ANCS] Service discovery succeeded, reset retry counter"; /* ROM 0x6ffec4 */
static const char s_after_inc[] = "[Service Discovery] After discState++, discState=%d, EVEN_BLE_DISC_SLAVE_ANCS_SVC=%d"; /* ROM 0x6e2228 */
static const char c_after_inc[] = "[ble.disc][Service Discovery] After discState++, discState=%d, EVEN_BLE_DISC_SLAVE_ANCS_SVC=%d"; /* ROM 0x6dc2d4 */
static const char s_ring[] = "discover Ring service = %d role %d(%d)"; /* ROM 0x74738c */
static const char c_ring[] = "[ble.disc]discover Ring service = %d role %d(%d)"; /* ROM 0x7269ac */
static const char s_done[] = "discovery complete"; /* ROM 0x77dbc8 */
static const char c_done[] = "[ble.disc]discovery complete"; /* ROM 0x75da90 */
static const char s_hdl[] = "*pHdl = 0x%04x"; /* ROM 0x784db0 */
static const char c_hdl[] = "[ble.disc]*pHdl = 0x%04x"; /* ROM 0x768f98 */
static const char s_slave[] = "[Service Discovery] SLAVE role: discState=%d, EVEN_BLE_DISC_SLAVE_ANCS_SVC=%d, phoneType=%d"; /* ROM 0x6df3d8 */
static const char c_slave[] = "[ble.disc][Service Discovery] SLAVE role: discState=%d, EVEN_BLE_DISC_SLAVE_ANCS_SVC=%d, phoneType=%d"; /* ROM 0x6d83ec */
static const char s_match[] = "[Service Discovery] discState matches EVEN_BLE_DISC_SLAVE_ANCS_SVC"; /* ROM 0x6fff08 */
static const char c_match[] = "[ble.disc][Service Discovery] discState matches EVEN_BLE_DISC_SLAVE_ANCS_SVC"; /* ROM 0x6eb448 */
static const char s_ancs_start[] = "[Service Discovery] Starting ANCS service discovery"; /* ROM 0x7269e0 */
static const char c_ancs_start[] = "[ble.disc][Service Discovery] Starting ANCS service discovery"; /* ROM 0x708da4 */
static const char s_ancs_busy[] = "Discovering ANCS."; /* ROM 0x77dbdc */
static const char c_ancs_busy[] = "[ble.disc]Discovering ANCS."; /* ROM 0x768fb4 */
static const char s_ancs_fail[] = "[Service Discovery] left ANCS service discovery failed, skipping ANCS discovery"; /* ROM 0x6eb498 */
static const char c_ancs_fail[] = "[ble.disc][Service Discovery] left ANCS service discovery failed, skipping ANCS discovery"; /* ROM 0x6df434 */
static const char s_ancs_skip[] = "[Service Discovery] discState (%d) != EVEN_BLE_DISC_SLAVE_ANCS_SVC (%d), skipping ANCS discovery"; /* ROM 0x6d9ddc */
static const char c_ancs_skip[] = "[ble.disc][Service Discovery] discState (%d) != EVEN_BLE_DISC_SLAVE_ANCS_SVC (%d), skipping ANCS discovery"; /* ROM 0x6a62a4 */
static const char s_ancs_done[] = "Finished ANCS discovering."; /* ROM 0x768fd0 */
static const char c_ancs_done[] = "[ble.disc]Finished ANCS discovering."; /* ROM 0x7473b4 */
static const char s_cfg[] = "start configuration"; /* ROM 0x77dbf0 */
static const char c_cfg[] = "[ble.disc]start configuration"; /* ROM 0x75dab0 */
static const char s_cfg_start[] = "APP_DISC_CFG_START"; /* ROM 0x77dc04 */
static const char c_cfg_start[] = "[ble.disc]APP_DISC_CFG_START"; /* ROM 0x75dad0 */
static const char s_cfg_cmpl[] = "APP_DISC_CFG_CMPL"; /* ROM 0x77dc18 */
static const char c_cfg_cmpl[] = "[ble.disc]APP_DISC_CFG_CMPL"; /* ROM 0x768fec */
static const char s_ancs_hdl[] = "ANCS Handles - NS: 0x%04x, NS_CCC: 0x%04x, CP: 0x%04x, DS: 0x%04x, DS_CCC: 0x%04x"; /* ROM 0x6e5ee4 */
static const char c_ancs_hdl[] = "[ble.disc]ANCS Handles - NS: 0x%04x, NS_CCC: 0x%04x, CP: 0x%04x, DS: 0x%04x, DS_CCC: 0x%04x"; /* ROM 0x6df490 */
static const char s_cfg_conn[] = "APP_DISC_CFG_CONN_START"; /* ROM 0x774edc */
static const char c_cfg_conn[] = "[ble.disc]APP_DISC_CFG_CONN_START"; /* ROM 0x751b6c */
#if G2_FW_AT_LEAST(2, 2, 9, 22)
static const char s_round_master[] = "[DISC] round cmpl role=master connId=%d"; /* ROM 0x76d8f8 */
static const char c_round_master[] = "[ble.disc][DISC] round cmpl role=master connId=%d"; /* ROM 0x74a520 */
static const char s_round_slave[] = "[DISC] round cmpl role=slave connId=%d"; /* ROM 0x76d920 */
static const char c_round_slave[] = "[ble.disc][DISC] round cmpl role=slave connId=%d"; /* ROM 0x74a588 */
extern uint8_t ble_storm_active_4ad1ee(void); /* 922 0x4ad1ee */
extern void audio_uart_buffer_zero(void *dst, uint32_t len, uint32_t fill); /* 922 0x43c0e4 */
#endif

/* Product LOG macros: full log on flag bit 1, compressed log (code =
 * level << 26 | argc << 22) on flag bit 0 or 2. Arguments are evaluated
 * separately in each branch, as in stock. */
#define DISC_LOG0(level, line, plain, compact)                                                 \
    do {                                                                                       \
        if (audio_log_flags() & 2u)                                                            \
            audio_log_extended((level), module_tag, source_file, fn_name, (line), plain);      \
        if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))                              \
            (void)compress_log_output((uint32_t)(level) << 26, compact, compact);              \
    } while (0)
#define DISC_LOGN(level, line, argc, plain, compact, ...)                                      \
    do {                                                                                       \
        if (audio_log_flags() & 2u)                                                            \
            audio_log_extended((level), module_tag, source_file, fn_name, (line), plain,       \
                               __VA_ARGS__);                                                   \
        if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))                              \
            (void)compress_log_output(((uint32_t)(level) << 26) | ((uint32_t)(argc) << 22),     \
                                      compact, compact, __VA_ARGS__);                          \
    } while (0)

static uint8_t *disc_state(void)
{
    return (uint8_t *)(uintptr_t)audio_ble_profile_runtime_rows[0];
}

static uint16_t *row_handles(uint32_t row)
{
    return (uint16_t *)(uintptr_t)audio_ble_profile_runtime_rows[row];
}

#if G2_FW_AT_LEAST(2, 2, 7, 14)
#include "../ble-diag/ble_diag_stats.h"
extern uint32_t g2_irq_save_47dce4(void); /* 2.2.7.14 0x47ea64 */
extern uint32_t osKernelGetTickCount(void); /* 2.2.7.14 0x4493dc */
extern void audio_event_loop_remove_delayed(void (*)(void));
extern void audio_event_loop_push_delayed(void (*)(void), uint32_t, uint32_t);

/* 2.2.7.14 discovery watchdog (added 0x53aa7c..0x53acde and 0x53adf0): one slot per link
 * (DmConnRole 1 = slot 0 / diag link 1, else slot 1 / link 2). Discovery start arms a 30 s
 * timer; config complete cancels it; a timeout, a failed discovery or a disconnect while armed
 * reports ble_diag_gatt_disc_fail with the elapsed time. */
#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* 2.2.9.22 watchdog (0x54b1fc..0x54b4e8, close 0x54b5fc): 20-byte slots (RAM 0x200757b8) that also keep
 * the diag link, the discovery step and retry flag taken at arm time, and a silent flag (re-armed after a
 * failed round: no gatt_disc_fail report on timeout/close). A timeout also records connect-fail stage 6. */
extern void ble_att_agg_record(uint8_t kind, uint8_t conn, uint8_t evt, uint16_t hdl, uint8_t fst,
                               uint8_t sta, uint8_t cnt); /* 922 0x4c8404 */
typedef struct {
    uint8_t active;  /* +0 */
    uint32_t start;  /* +4 */
    uint8_t conn;    /* +8 */
    uint16_t gen;    /* +10 */
    uint8_t link;    /* +12 */
    uint16_t step;   /* +14 */
    uint8_t retry;   /* +16 */
    uint8_t silent;  /* +17 */
} app_disc_watch_t;
typedef struct {
    uint32_t start;  /* +0 */
    uint16_t step;   /* +4 */
    uint8_t link;    /* +6 */
    uint8_t retry;   /* +7 */
    uint8_t silent;  /* +8 */
} app_disc_watch_info_t;
static app_disc_watch_t app_disc_watch[2]; /* RAM 0x200757b8 */

static inline void disc_irq_restore(uint32_t primask)
{
    __asm volatile("msr primask, %0" : : "r"(primask) : "memory");
}

/* 2.2.9.22 0x54b1fc */
static uint8_t app_disc_watch_slot_53aa7c(uint8_t conn)
{
    return DmConnRole(conn) == 1u ? 0u : 1u;
}

/* 2.2.9.22 0x54b212: with interrupts off. */
static uint8_t app_disc_watch_take_locked_53aa92(uint8_t slot, uint8_t conn, uint8_t check_gen,
                                                 uint16_t gen, app_disc_watch_info_t *info)
{
    app_disc_watch_t *w = &app_disc_watch[slot];
    if (w->active == 0u || w->conn != conn || conn == 0u)
        return 0u;
    if (check_gen != 0u && w->gen != gen)
        return 0u;
    w->active = 0u;
    w->conn = 0u;
    w->gen++;
    if (info != 0) {
        info->start = w->start;
        info->step = w->step;
        info->link = w->link;
        info->retry = w->retry;
        info->silent = w->silent;
    }
    return 1u;
}

/* 2.2.9.22 0x54b278 */
static uint8_t app_disc_watch_take_53aae8(uint8_t slot, uint8_t conn, uint8_t check_gen, uint16_t gen,
                                          app_disc_watch_info_t *info)
{
    uint32_t primask = g2_irq_save_47dce4();
    uint8_t ok = app_disc_watch_take_locked_53aa92(slot, conn, check_gen, gen, info);
    disc_irq_restore(primask);
    return ok;
}

/* 2.2.9.22 0x54b2b2 */
static uint8_t app_disc_watch_take_any_53ab22(uint8_t conn, app_disc_watch_info_t *info)
{
    for (uint8_t i = 0u; i < 2u; i++) {
        if (app_disc_watch_take_53aae8(i, conn, 0u, 0u, info))
            return i;
    }
    return 2u;
}

/* 2.2.9.22 0x54b4a4 */
static uint16_t app_disc_watch_step_53ac98(uint8_t conn)
{
    uint8_t st = disc_state()[STATE_DISC_STATE];
    if (st == 0u)
        return 1u;
    if (st == 1u)
        return DmConnRole(conn) == DM_ROLE_MASTER ? 3u : 2u;
    return 0xffffu;
}

/* 2.2.9.22 0x54b434 */
static void app_disc_watch_timeout_53ac2a(uint8_t slot, uint32_t param)
{
    app_disc_watch_info_t info;
    uint8_t conn = (uint8_t)param;
    if (app_disc_watch_take_53aae8(slot, conn, 1u, (uint16_t)(param >> 8), &info)) {
        if (info.silent == 0u)
            ble_diag_gatt_disc_fail(info.link, 0u, info.step, info.retry, 0u,
                                    osKernelGetTickCount() - info.start);
        ble_diag_connect_fail(info.link, 6u, 0u, 0u);
    }
}

/* 2.2.9.22 0x54b48c / 0x54b498: timer handlers (ROM table 0x7b6930). */
static void app_disc_watch_timeout0_53ac80(uint32_t param) { app_disc_watch_timeout_53ac2a(0u, param); }
static void app_disc_watch_timeout1_53ac8c(uint32_t param) { app_disc_watch_timeout_53ac2a(1u, param); }
static void (*const app_disc_watch_handler[2])(uint32_t) = {
    app_disc_watch_timeout0_53ac80, app_disc_watch_timeout1_53ac8c,
};
#define WATCH_HANDLER(i) ((void (*)(void))app_disc_watch_handler[(i)])

/* 2.2.9.22 0x54b2e6: arm (30 s); diag_start reports ble_diag_gatt_disc_start, silent suppresses the failure report. */
static uint8_t app_disc_watch_arm_922(uint8_t conn, uint8_t unused, uint8_t link, uint8_t diag_start,
                                      uint8_t silent)
{
    (void)unused;
    uint8_t slot = app_disc_watch_slot_53aa7c(conn);
    uint32_t primask = g2_irq_save_47dce4();
    if (diag_start != 0u)
        ble_diag_gatt_disc_start(link);
    app_disc_watch_t *w = &app_disc_watch[slot];
    w->active = 1u;
    w->start = osKernelGetTickCount();
    w->conn = conn;
    w->link = link;
    w->step = app_disc_watch_step_53ac98(conn);
    w->retry = (link == 2u && w->step == 3u) ? 1u : 0u;
    w->silent = silent;
    w->gen++;
    uint16_t gen = w->gen;
    disc_irq_restore(primask);
    audio_event_loop_remove_delayed(WATCH_HANDLER(slot));
    audio_event_loop_push_delayed(WATCH_HANDLER(slot), (uint32_t)conn | ((uint32_t)gen << 8), 30000u);
    return 1u;
}

/* 2.2.9.22 0x54b3e8: discovery start. */
static void app_disc_watch_arm_53abfa(uint8_t conn, uint8_t link)
{
    (void)app_disc_watch_arm_922(conn, 0u, link, 1u, 0u);
}

/* 2.2.9.22 0x54b3fe: re-arm after a failed round, silently. */
static void app_disc_watch_rearm_silent_922(uint8_t conn, uint8_t link)
{
    (void)app_disc_watch_arm_922(conn, 0u, link, 0u, 1u);
}

/* 2.2.9.22 0x54b414: cancel. */
static void app_disc_watch_cancel_53ac0a(uint8_t conn)
{
    uint8_t slot = app_disc_watch_take_any_53ab22(conn, 0);
    if (slot < 2u)
        audio_event_loop_remove_delayed(WATCH_HANDLER(slot));
}

/* 2.2.9.22 0x54b5fc: link closed while discovery was armed. */
void app_disc_watch_close_53adf0(uint8_t conn)
{
    app_disc_watch_info_t info;
    uint8_t slot = 2u;
    audio_uart_buffer_zero(&info, sizeof(info), 0u);
    uint32_t primask = g2_irq_save_47dce4();
    for (uint8_t i = 0u; i < 2u; i++) {
        if (app_disc_watch_take_locked_53aa92(i, conn, 0u, 0u, &info)) {
            slot = i;
            break;
        }
    }
    disc_irq_restore(primask);
    if (slot < 2u) {
        audio_event_loop_remove_delayed(WATCH_HANDLER(slot));
        if (info.silent == 0u)
            ble_diag_gatt_disc_fail(info.link, 0u, info.step, info.retry, 0u,
                                    osKernelGetTickCount() - info.start);
    }
}
#else
typedef struct {
    uint8_t active; /* +0 */
    uint32_t start; /* +4 tick when armed */
    uint8_t conn;   /* +8 */
    uint16_t gen;   /* +10 bumped on arm and on take; the timer carries it */
} app_disc_watch_t;
static app_disc_watch_t app_disc_watch[2]; /* RAM 0x20074274 */

static inline void disc_irq_restore(uint32_t primask)
{
    __asm volatile("msr primask, %0" : : "r"(primask) : "memory");
}

/* 0x53aa7c */
static uint8_t app_disc_watch_slot_53aa7c(uint8_t conn)
{
    return DmConnRole(conn) == 1u ? 0u : 1u;
}

/* 0x53aa92: with interrupts off. */
static uint8_t app_disc_watch_take_locked_53aa92(uint8_t slot, uint8_t conn, uint8_t check_gen,
                                                 uint16_t gen, uint32_t *p_start)
{
    app_disc_watch_t *w = &app_disc_watch[slot];
    if (w->active == 0u || w->conn != conn || conn == 0u)
        return 0u;
    if (check_gen != 0u && w->gen != gen)
        return 0u;
    w->active = 0u;
    w->conn = 0u;
    w->gen++;
    if (p_start != 0)
        *p_start = w->start;
    return 1u;
}

/* 0x53aae8 */
static uint8_t app_disc_watch_take_53aae8(uint8_t slot, uint8_t conn, uint8_t check_gen, uint16_t gen,
                                          uint32_t *p_start)
{
    uint32_t primask = g2_irq_save_47dce4();
    uint8_t ok = app_disc_watch_take_locked_53aa92(slot, conn, check_gen, gen, p_start);
    disc_irq_restore(primask);
    return ok;
}

/* 0x53ab22: the slot that was armed for conn (2 if none). */
static uint8_t app_disc_watch_take_any_53ab22(uint8_t conn, uint32_t *p_start)
{
    for (uint8_t i = 0u; i < 2u; i++) {
        if (app_disc_watch_take_53aae8(i, conn, 0u, 0u, p_start))
            return i;
    }
    return 2u;
}

/* 0x53ac98: discovery step for the report: 1 at the first stage, then 3 (master) or 2 (slave). */
static uint16_t app_disc_watch_step_53ac98(uint8_t conn)
{
    uint8_t st = disc_state()[STATE_DISC_STATE];
    if (st == 0u)
        return 1u;
    if (st == 1u)
        return DmConnRole(conn) == DM_ROLE_MASTER ? 3u : 2u;
    return 0xffffu;
}

static void app_disc_watch_timeout_53ac2a(uint8_t slot, uint32_t param)
{
    uint32_t start = 0u;
    uint8_t conn = (uint8_t)param;
    if (app_disc_watch_take_53aae8(slot, conn, 1u, (uint16_t)(param >> 8), &start)) {
        uint32_t now = osKernelGetTickCount();
        uint16_t step = app_disc_watch_step_53ac98(conn);
        ble_diag_gatt_disc_fail(slot == 0u ? 1u : 2u, 0u, step, 0u, 0u, now - start);
    }
}

/* 0x53ac80 / 0x53ac8c: timer handlers (ROM table 0x794f44). */
static void app_disc_watch_timeout0_53ac80(uint32_t param) { app_disc_watch_timeout_53ac2a(0u, param); }
static void app_disc_watch_timeout1_53ac8c(uint32_t param) { app_disc_watch_timeout_53ac2a(1u, param); }
static void (*const app_disc_watch_handler[2])(uint32_t) = {
    app_disc_watch_timeout0_53ac80, app_disc_watch_timeout1_53ac8c,
};
#define WATCH_HANDLER(i) ((void (*)(void))app_disc_watch_handler[(i)])

/* 0x53ab56 / 0x53abfa: arm (30 s). */
static void app_disc_watch_arm_53abfa(uint8_t conn, uint8_t link)
{
    uint8_t slot = app_disc_watch_slot_53aa7c(conn);
    uint32_t primask = g2_irq_save_47dce4();
    ble_diag_gatt_disc_start(link);
    app_disc_watch_t *w = &app_disc_watch[slot];
    w->active = 1u;
    w->start = osKernelGetTickCount();
    w->conn = conn;
    w->gen++;
    uint16_t gen = w->gen;
    disc_irq_restore(primask);
    audio_event_loop_remove_delayed(WATCH_HANDLER(slot));
    audio_event_loop_push_delayed(WATCH_HANDLER(slot), (uint32_t)conn | ((uint32_t)gen << 8), 30000u);
}

/* 0x53ac0a: cancel. */
static void app_disc_watch_cancel_53ac0a(uint8_t conn)
{
    uint8_t slot = app_disc_watch_take_any_53ab22(conn, 0);
    if (slot < 2u)
        audio_event_loop_remove_delayed(WATCH_HANDLER(slot));
}

/* 0x53adf0: link closed while discovery was armed (called from _bleCommProcMsg 0x4bb4ac). */
void app_disc_watch_close_53adf0(uint8_t conn)
{
    uint32_t start = 0u;
    uint8_t slot = 2u;
    uint32_t primask = g2_irq_save_47dce4();
    for (uint8_t i = 0u; i < 2u; i++) {
        if (app_disc_watch_take_locked_53aa92(i, conn, 0u, 0u, &start)) {
            slot = i;
            break;
        }
    }
    disc_irq_restore(primask);
    if (slot < 2u) {
        audio_event_loop_remove_delayed(WATCH_HANDLER(slot));
        uint32_t now = osKernelGetTickCount();
        uint16_t step = app_disc_watch_step_53ac98(conn);
        ble_diag_gatt_disc_fail(slot == 0u ? 1u : 2u, 0u, step, 0u, 0u, now - start);
    }
}
#endif /* 2.2.9.22 watchdog */
#endif

/* 2.2.7.14 0x53aed0: arms/cancels the discovery watchdog and reports failures; lines move.
 * 2.2.9.22 0x54b6dc: levels of FAILED/fall-through/after-inc go to 4, FAILED adds an ATT aggregation
 * record and a silent re-arm, and both roles log "round cmpl" at state 2. */
void APP_BleServerDiscCback(uint8_t connId, uint8_t status)
{
    switch (status) {
    case APP_DISC_INIT:
        DISC_LOGN(4u, G2_FW_SINCE(2, 2, 9, 22, 612u, G2_FW_SINCE(2, 2, 7, 14, 0x22cu, 0x121u)), 1u, s_init, c_init, (uint32_t)DmConnRole(connId));
        if (DmConnRole(connId) == DM_ROLE_MASTER) {
            disc_state()[STATE_DISC_STATE] = 0u;
            app_disc_set_hdl_list_532eb4(connId, 5u, (uint16_t *)(void *)disc_state());
        } else {
            disc_state()[STATE_DISC_STATE] = 0u;
            app_disc_set_hdl_list_532eb4(connId, 8u, (uint16_t *)(void *)(disc_state() + SLAVE_HDL_OFFSET));
        }
        DISC_LOGN(4u, G2_FW_SINCE(2, 2, 9, 22, 638u, G2_FW_SINCE(2, 2, 7, 14, 0x246u, 0x131u)), 1u, s_init_reset, c_init_reset, (uint32_t)disc_state()[STATE_DISC_STATE]);
        return;

    case APP_DISC_READ_DATABASE_HASH:
        DISC_LOG0(4u, G2_FW_SINCE(2, 2, 9, 22, 642u, G2_FW_SINCE(2, 2, 7, 14, 0x24au, 0x135u)), s_dbh, c_dbh);
        audio_ble_service_discovery_followup_5336e0(connId);
        return;

    case APP_DISC_SEC_REQUIRED:
        DISC_LOG0(4u, G2_FW_SINCE(2, 2, 9, 22, 648u, G2_FW_SINCE(2, 2, 7, 14, 0x250u, 0x13bu)), s_sec, c_sec);
        if (DmConnRole(connId) == DM_ROLE_MASTER)
            AppMasterSecurityReq_503ea8(connId);
        return;

    case APP_DISC_START:
        DISC_LOG0(4u, G2_FW_SINCE(2, 2, 9, 22, 661u, G2_FW_SINCE(2, 2, 7, 14, 0x25du, 0x148u)), s_start, c_start);
#if G2_FW_AT_LEAST(2, 2, 7, 14)
        app_disc_watch_arm_53abfa(connId, DmConnRole(connId) == 1u ? 1u : 2u);
#endif
        disc_state()[STATE_ANCS_RETRY] = 0u;
        if (DmConnRole(connId) == DM_ROLE_MASTER) {
            disc_state()[STATE_DISC_STATE] = 0u;
            GattDiscover_4b59c0(connId, row_handles(4u));
        } else {
            disc_state()[STATE_DISC_STATE] = 0u;
            GattDiscover_4b59c0(connId, row_handles(2u));
        }
        return;

    case APP_DISC_FAILED:
        DISC_LOGN(G2_FW_SINCE(2, 2, 9, 22, 4u, 2u), G2_FW_SINCE(2, 2, 9, 22, 711u, G2_FW_SINCE(2, 2, 7, 14, 0x28au, 0x16eu)), 3u, s_failed, c_failed, (uint32_t)disc_state()[STATE_DISC_STATE],
                 (uint32_t)DmConnRole(connId), 0u);
#if G2_FW_AT_LEAST(2, 2, 9, 22)
        /* 0x54b9e6: ATT aggregation record, then the watchdog is re-armed silently (0x54baa6). */
        ble_att_agg_record(DmConnRole(connId), connId, 5u, 0u, 5u, 0u, disc_state()[STATE_DISC_STATE]);
        {
            app_disc_watch_info_t info;
            audio_uart_buffer_zero(&info, sizeof(info), 0u);
            uint8_t slot = app_disc_watch_take_any_53ab22(connId, &info);
            if (slot < 2u) {
                uint8_t retry = (DmConnRole(connId) == DM_ROLE_MASTER &&
                                 disc_state()[STATE_DISC_STATE] == 1u) ? 1u : 0u;
                uint32_t now = osKernelGetTickCount();
                uint16_t step = app_disc_watch_step_53ac98(connId);
                ble_diag_gatt_disc_fail(DmConnRole(connId) == 1u ? 1u : 2u, 0u, step, retry, 1u, now - info.start);
                audio_event_loop_remove_delayed(WATCH_HANDLER(slot));
                app_disc_watch_rearm_silent_922(connId, info.link);
            }
        }
#elif G2_FW_AT_LEAST(2, 2, 7, 14)
        {
            uint32_t start = 0u;
            uint8_t slot = app_disc_watch_take_any_53ab22(connId, &start);
            if (slot < 2u) {
                uint8_t retry = (DmConnRole(connId) == DM_ROLE_MASTER &&
                                 disc_state()[STATE_DISC_STATE] == 1u) ? 1u : 0u;
                uint32_t now = osKernelGetTickCount();
                uint16_t step = app_disc_watch_step_53ac98(connId);
                ble_diag_gatt_disc_fail(DmConnRole(connId) == 1u ? 1u : 2u, 0u, step, retry, 1u, now - start);
                audio_event_loop_remove_delayed(WATCH_HANDLER(slot));
            }
        }
#endif
        disc_state()[STATE_DISC_STATE]++;
        /* fall through */
    case APP_DISC_CMPL:
        DISC_LOGN(4u, G2_FW_SINCE(2, 2, 9, 22, 815u, G2_FW_SINCE(2, 2, 7, 14, 0x2e1u, 0x19du)), 4u, s_cmpl, c_cmpl, (uint32_t)disc_state()[STATE_DISC_STATE],
                 (uint32_t)DmConnRole(connId), 0u, (uint32_t)status);
        if (status != APP_DISC_CMPL && status != APP_DISC_CFG_CMPL) {
            DISC_LOGN(G2_FW_SINCE(2, 2, 9, 22, 4u, 2u), G2_FW_SINCE(2, 2, 9, 22, 824u, G2_FW_SINCE(2, 2, 7, 14, 0x2e7u, 0x1a3u)), 1u, s_fallthrough, c_fallthrough, (uint32_t)disc_state()[STATE_DISC_STATE]);
            disc_state()[STATE_DISC_STATE]++;
            return;
        }
        if (DmConnRole(connId) == DM_ROLE_SLAVE &&
            disc_state()[STATE_DISC_STATE] == EVEN_BLE_DISC_SLAVE_ANCS_SVC) {
            DISC_LOG0(3u, G2_FW_SINCE(2, 2, 9, 22, 838u, G2_FW_SINCE(2, 2, 7, 14, 0x2f5u, 0x1b1u)), s_ancs_ok, c_ancs_ok);
            disc_state()[STATE_ANCS_RETRY] = 0u;
        }
        if (status == APP_DISC_CMPL) {
            disc_state()[STATE_DISC_STATE]++;
            DISC_LOGN(G2_FW_SINCE(2, 2, 9, 22, 4u, 3u), G2_FW_SINCE(2, 2, 9, 22, 856u, G2_FW_SINCE(2, 2, 7, 14, 0x301u, 0x1bdu)), 2u, s_after_inc, c_after_inc, (uint32_t)disc_state()[STATE_DISC_STATE],
                     (uint32_t)EVEN_BLE_DISC_SLAVE_ANCS_SVC);
        }
        if (DmConnRole(connId) == DM_ROLE_MASTER) {
            if (disc_state()[STATE_DISC_STATE] == 1u) {
                DISC_LOGN(4u, G2_FW_SINCE(2, 2, 9, 22, 866u, G2_FW_SINCE(2, 2, 7, 14, 0x30bu, 0x1c7u)), 3u, s_ring, c_ring, (uint32_t)disc_state()[STATE_DISC_STATE],
                         (uint32_t)DmConnRole(connId), 0u);
                APP_BleRingSvcDiscover(connId, row_handles(5u));
            } else if (disc_state()[STATE_DISC_STATE] == 2u) {
#if G2_FW_AT_LEAST(2, 2, 9, 22)
                if (ble_storm_active_4ad1ee() == 0u) /* 0x54bd3e */
                    DISC_LOGN(3u, 878u, 1u, s_round_master, c_round_master, (uint32_t)connId);
#endif
                DISC_LOG0(4u, G2_FW_SINCE(2, 2, 9, 22, 880u, G2_FW_SINCE(2, 2, 7, 14, 0x313u, 0x1cfu)), s_done, c_done);
                const uint16_t *hdl = (const uint16_t *)(const void *)disc_state();
                for (uint8_t n = 5u; n != 0u; n--) {
                    DISC_LOGN(4u, G2_FW_SINCE(2, 2, 9, 22, 885u, G2_FW_SINCE(2, 2, 7, 14, 0x318u, 0x1d4u)), 1u, s_hdl, c_hdl, (uint32_t)*hdl);
                    hdl++;
                }
                app_disc_complete_53303c(connId, APP_DISC_CMPL);
                app_disc_configure_533474(connId, APP_DISC_CFG_START, 2u, g2_disc_cfg_list_master, 5u,
                                          (uint16_t *)(void *)disc_state());
            }
            return;
        }
        DISC_LOGN(4u, G2_FW_SINCE(2, 2, 9, 22, 901u, G2_FW_SINCE(2, 2, 7, 14, 0x328u, 0x1e4u)), 3u, s_slave, c_slave, (uint32_t)disc_state()[STATE_DISC_STATE],
                 (uint32_t)EVEN_BLE_DISC_SLAVE_ANCS_SVC, (uint32_t)app_ble_phone_type_get_4b8128());
        if (disc_state()[STATE_DISC_STATE] == EVEN_BLE_DISC_SLAVE_ANCS_SVC) {
            DISC_LOG0(4u, G2_FW_SINCE(2, 2, 9, 22, 904u, G2_FW_SINCE(2, 2, 7, 14, 0x32bu, 0x1e7u)), s_match, c_match);
            DISC_LOG0(3u, G2_FW_SINCE(2, 2, 9, 22, 908u, G2_FW_SINCE(2, 2, 7, 14, 0x32fu, 0x1ebu)), s_ancs_start, c_ancs_start);
            if (APP_BleAnccSvcDiscover(connId, row_handles(3u)) == 0u) {
                /* ANCS service absent: skip straight to configuration */
                DISC_LOG0(2u, G2_FW_SINCE(2, 2, 9, 22, 912u, G2_FW_SINCE(2, 2, 7, 14, 0x333u, 0x1efu)), s_ancs_fail, c_ancs_fail);
                disc_state()[STATE_DISC_STATE]++;
            } else {
                DISC_LOG0(4u, G2_FW_SINCE(2, 2, 9, 22, 910u, G2_FW_SINCE(2, 2, 7, 14, 0x331u, 0x1edu)), s_ancs_busy, c_ancs_busy);
            }
        } else {
            DISC_LOGN(2u, G2_FW_SINCE(2, 2, 9, 22, 925u, G2_FW_SINCE(2, 2, 7, 14, 0x340u, 0x1fcu)), 2u, s_ancs_skip, c_ancs_skip, (uint32_t)disc_state()[STATE_DISC_STATE],
                     (uint32_t)EVEN_BLE_DISC_SLAVE_ANCS_SVC);
        }
        if (disc_state()[STATE_DISC_STATE] == 2u) {
#if G2_FW_AT_LEAST(2, 2, 9, 22)
            DISC_LOGN(3u, 934u, 1u, s_round_slave, c_round_slave, (uint32_t)connId); /* 0x54c090 */
#endif
            DISC_LOG0(4u, G2_FW_SINCE(2, 2, 9, 22, 935u, G2_FW_SINCE(2, 2, 7, 14, 0x347u, 0x203u)), s_done, c_done);
            app_disc_complete_53303c(connId, APP_DISC_CMPL);
            DISC_LOG0(4u, G2_FW_SINCE(2, 2, 9, 22, 937u, G2_FW_SINCE(2, 2, 7, 14, 0x349u, 0x205u)), s_ancs_done, c_ancs_done);
            DISC_LOG0(4u, G2_FW_SINCE(2, 2, 9, 22, 939u, G2_FW_SINCE(2, 2, 7, 14, 0x34bu, 0x207u)), s_cfg, c_cfg);
            app_disc_configure_533474(connId, APP_DISC_CFG_START, 4u, g2_disc_cfg_list_slave, 8u,
                                      (uint16_t *)(void *)(disc_state() + SLAVE_HDL_OFFSET));
        }
        return;

    case APP_DISC_CFG_START:
        DISC_LOG0(4u, G2_FW_SINCE(2, 2, 9, 22, 948u, G2_FW_SINCE(2, 2, 7, 14, 0x354u, 0x210u)), s_cfg_start, c_cfg_start);
        if (DmConnRole(connId) == DM_ROLE_MASTER)
            app_disc_configure_533474(connId, APP_DISC_CFG_START, 2u, g2_disc_cfg_list_master, 5u,
                                      (uint16_t *)(void *)disc_state());
        else
            app_disc_configure_533474(connId, APP_DISC_CFG_START, 4u, g2_disc_cfg_list_slave, 8u,
                                      (uint16_t *)(void *)(disc_state() + SLAVE_HDL_OFFSET));
        return;

    case APP_DISC_CFG_CONN_START:
        DISC_LOG0(4u, G2_FW_SINCE(2, 2, 9, 22, 993u, G2_FW_SINCE(2, 2, 7, 14, 0x381u, 0x234u)), s_cfg_conn, c_cfg_conn);
        return;

    case APP_DISC_CFG_CMPL:
        app_disc_complete_53303c(connId, APP_DISC_CFG_CMPL);
        DISC_LOG0(4u, G2_FW_SINCE(2, 2, 9, 22, 967u, G2_FW_SINCE(2, 2, 7, 14, 0x367u, 0x223u)), s_cfg_cmpl, c_cfg_cmpl);
#if G2_FW_AT_LEAST(2, 2, 7, 14)
        app_disc_watch_cancel_53ac0a(connId);
#endif
        if (DmConnRole(connId) == DM_ROLE_MASTER) {
            (void)Thread_SendEvtToRingTask(RING_EVT_DISC_DONE);
            return;
        }
#if G2_FW_AT_LEAST(2, 2, 7, 14)
        ble_diag_link_ready(1u);
#endif
        if (audio_ble_profile_runtime_rows[3] != 0u) {
            const uint16_t *h = row_handles(3u);
            DISC_LOGN(4u, G2_FW_SINCE(2, 2, 9, 22, 987u, G2_FW_SINCE(2, 2, 7, 14, 0x37bu, 0x22eu)), 5u, s_ancs_hdl, c_ancs_hdl, (uint32_t)h[0], (uint32_t)h[1],
                     (uint32_t)h[2], (uint32_t)h[3], (uint32_t)h[4]);
        }
        return;

    default:
        return;
    }
}
