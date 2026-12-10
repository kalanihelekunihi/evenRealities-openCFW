/* BLE peripheral (slave) application helpers, stock
 * D:\01_workspace\s200_ap510b_iar_git\platform\ble\app_ble_peripheral.c
 * (module tag "ble.Slave"). Native 0x46ed08..0x46ed5a, 0x46eeec..0x46ef56,
 * 0x46efe4..0x46efec, 0x46f0ec..0x46f1c2, 0x46f2c6..0x46f328; literal pool
 * 0x46f3c0..0x46f4a3 (shared with the rest of the object).
 *
 * The slave state lives behind two pointer cells bound by APP_SlaveHanderInit:
 *   profile context (0x2007432c): +0x54 connection id, +0x56 WSF handler id
 *   slave context   (0x20074330): +0x1f cmdPipe (LEFT = 2 | RIGHT = 1),
 *                                 +0x20 trusted-device flag,
 *                                 +0x22 negotiated ATT MTU (u16)
 * Application events are 12-byte WSF messages: +0 u16 param (conn id or 0xff),
 * +2 event, +8 u16 status. */
#include <stdint.h>
#include "../../include/g2_fw_version.h"
#include <stddef.h>

extern uint8_t *audio_ble_profile_connection_context; /* RAM pointer cell 0x2007432c */
extern uint8_t *audio_ble_slave_mode_context;         /* RAM pointer cell 0x20074330 */
extern uint8_t audio_ble_adv_name_buffer[];           /* RAM 0x200003ec, advertised name */
extern uint8_t audio_ble_slave_unpair_flag_20074f8b;  /* RAM 0x20074f8b, _g_unpairGlassesFlag */
extern uint8_t audio_ble_slave_link_flags_20074f8c;   /* RAM 0x20074f8c, keep-connect flags */

extern void *WsfMsgAlloc(uint16_t length);                /* 0x4bf99e */
extern void WsfMsgSend(uint8_t handler, void *message);   /* 0x4bf9ba */
extern uint8_t audio_uart_device_role_get(void);          /* 0x45a568 */
extern uint32_t audio_log_flags(void);                    /* 0x43d0ce */
extern void audio_log_extended(uint8_t level, const char *module, const char *file,
                               const char *function, uint32_t line,
                               const char *format, ...);  /* 0x43d574 */
extern uint32_t compress_log_output(uint32_t mask, const char *format,
                                    const char *copy, ...); /* 0x43ce9e */

#define EVEN_SLAVE_DISCONNECT_EVT 0xadu
#define EVEN_SLAVE_ADV_STOP_EVT 0xb7u

static const char module[] = "ble.Slave"; /* ROM 0x78a070 */
static const char file[] =
    G2_STOCK_ROOT "\\platform\\ble\\app_ble_peripheral.c"; /* ROM 0x6f809c */

static const char fn_name_get[] = "APP_BleNameGet";                 /* ROM 0x784e40 */
static const char adv_name[] = "adv name = %s";                     /* ROM 0x784e50 */
static const char adv_name_s[] = "[ble.Slave]adv name = %s";        /* ROM 0x769104 */
static const char fn_adv_stop[] = "APP_BleSlaveAdvStopEvent";       /* ROM 0x76913c */
static const char adv_stop[] = "EVEN_SLAVE_ADV_STOP_EVT sent";      /* ROM 0x75dbf0 */
static const char adv_stop_s[] = "[ble.Slave]EVEN_SLAVE_ADV_STOP_EVT sent"; /* ROM 0x74751c */
static const char fn_disconnect[] = "APP_BleSlaveDisconnect";       /* ROM 0x774f24 */
static const char disconnect[] = "pMsg->hdr.event = EVEN_SLAVE_DISCONNECT_EVT"; /* ROM 0x73bf5c */
static const char disconnect_s[] =
    "[ble.Slave]pMsg->hdr.event = EVEN_SLAVE_DISCONNECT_EVT";      /* ROM 0x71bdd0 */
static const char fn_cmd_role[] = "APP_BleSlaveAsCmdRole";          /* ROM 0x774f3c */
static const char cmd_pipe_fmt[] = "pEvenSlaveConnInfo->cmdPipe = %d(%d)"; /* ROM 0x747544 */
static const char cmd_pipe_s[] = "[ble.Slave]pEvenSlaveConnInfo->cmdPipe = %d(%d)"; /* ROM 0x731544 */
static const char fn_keep[] = "APP_BleSlaveSetKeepConnectFlag";     /* ROM 0x75dc30 */
static const char keep[] = "APP_BleSlaveSetKeepConnectFlag %d";     /* ROM 0x751c44 */
static const char keep_s[] = "[ble.Slave]APP_BleSlaveSetKeepConnectFlag %d"; /* ROM 0x731574 */

#define SLAVE_LOG(level, mask, function, line, format, simple, ...)             \
    do {                                                                        \
        if (audio_log_flags() & 2u)                                             \
            audio_log_extended((level), module, file, (function), (line),       \
                               (format), ##__VA_ARGS__);                        \
        if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))               \
            (void)compress_log_output((mask), (simple), (simple),               \
                                      ##__VA_ARGS__);                           \
    } while (0)

const char *APP_BleNameGet(void);
#if G2_FW_AT_LEAST(2, 2, 10, 10)
void APP_BleSlaveAdvStopEvent(uint32_t param);
#else
void APP_BleSlaveAdvStopEvent(void);
#endif
void ble_ota_mode_set(uint8_t value);
void APP_BleSlaveDisconnect(void);
void APP_BleSlaveAsCmdRole(uint8_t cmd_pipe);
uint16_t slave_cmd_pipe_get_0046f2c6(void);
void slave_adv_stop_flag_or_0046f2dc(uint8_t flag);

/* WSF message words are naturally aligned (strh in stock). */
static void put_u16(uint8_t *p, uint16_t value)
{
    *(uint16_t *)(void *)p = value;
}

/* 0x46ed08. 2.2.9.22 APP_BleNameGet 0x473D30: line 1110 only. */
const char *APP_BleNameGet(void)
{
    SLAVE_LOG(4u, 0x10400000u, fn_name_get, G2_FW_SINCE(2, 2, 10, 10, 1435u, G2_FW_SINCE(2, 2, 9, 22, 1110u, G2_FW_SINCE(2, 2, 7, 14, 0x28au, 0x254u))), adv_name, adv_name_s,
              audio_ble_adv_name_buffer);
    return (const char *)audio_ble_adv_name_buffer;
}

/* 0x46eeec: post EVEN_SLAVE_ADV_STOP_EVT (param 0xff) to the slave handler.
 * 2.2.10.10 0x475080: takes a param, 0 = 0xff (only queued as a delayed callback with 0). */
#if G2_FW_AT_LEAST(2, 2, 10, 10)
void APP_BleSlaveAdvStopEvent(uint32_t param)
{
    uint8_t *msg = (uint8_t *)WsfMsgAlloc(12u);

    if (msg == NULL)
        return;
    msg[2] = EVEN_SLAVE_ADV_STOP_EVT;
    if (param == 0u)
        param = 0xffu;
    put_u16(msg, (uint16_t)param);
#else
void APP_BleSlaveAdvStopEvent(void)
{
    uint8_t *msg = (uint8_t *)WsfMsgAlloc(12u);

    if (msg == NULL)
        return;
    msg[2] = EVEN_SLAVE_ADV_STOP_EVT;
    put_u16(msg, 0xffu);
#endif
    WsfMsgSend(audio_ble_profile_connection_context[0x56u], msg);
    SLAVE_LOG(3u, 0x0c000000u, fn_adv_stop, G2_FW_SINCE(2, 2, 10, 10, 1541u, G2_FW_SINCE(2, 2, 9, 22, 0x49eu, G2_FW_SINCE(2, 2, 7, 14, 0x2cdu, 0x297u))), adv_stop, adv_stop_s);
}

/* 0x46efe4: stores the shared 0x20074f8b byte, which _bleSlaveProcMsg reads
 * as _g_unpairGlassesFlag on disconnect (TSV name kept). */
void ble_ota_mode_set(uint8_t value)
{
    audio_ble_slave_unpair_flag_20074f8b = value;
}

/* 0x46f0ec (2.2.7.14 0x46f84c): post EVEN_SLAVE_DISCONNECT_EVT for the active connection. */
void APP_BleSlaveDisconnect(void)
{
    uint8_t *msg = (uint8_t *)WsfMsgAlloc(12u);

    if (msg == NULL)
        return;
    SLAVE_LOG(4u, 0x10000000u, fn_disconnect, G2_FW_SINCE(2, 2, 10, 10, 1955u, G2_FW_SINCE(2, 2, 9, 22, 0x615u, G2_FW_SINCE(2, 2, 7, 14, 0x33au, 0x304u))), disconnect, disconnect_s);
    msg[2] = EVEN_SLAVE_DISCONNECT_EVT;
    put_u16(msg, audio_ble_profile_connection_context[0x54u]);
    put_u16(msg + 8, 0u);
    WsfMsgSend(audio_ble_profile_connection_context[0x56u], msg);
}

/* 0x46f164 */
void APP_BleSlaveAsCmdRole(uint8_t cmd_pipe)
{
    audio_ble_slave_mode_context[0x1fu] = cmd_pipe;
    SLAVE_LOG(4u, 0x10800000u, fn_cmd_role, G2_FW_SINCE(2, 2, 10, 10, 1966u, G2_FW_SINCE(2, 2, 9, 22, 0x620u, G2_FW_SINCE(2, 2, 7, 14, 0x345u, 0x30fu))), cmd_pipe_fmt, cmd_pipe_s,
              audio_ble_slave_mode_context[0x1fu], audio_uart_device_role_get());
}

/* 0x46f2c6: slave context +0x22, the negotiated ATT MTU stored by
 * _bleSlaveProcMsg on ATT_MTU_UPDATE_IND (TSV name kept). */
uint16_t slave_cmd_pipe_get_0046f2c6(void)
{
    return *(const uint16_t *)(const void *)(audio_ble_slave_mode_context + 0x22u);
}

/* 0x46f2dc: stock APP_BleSlaveSetKeepConnectFlag; ORs into 0x20074f8c and
 * logs the resulting value. */
void slave_adv_stop_flag_or_0046f2dc(uint8_t flag)
{
    audio_ble_slave_link_flags_20074f8c |= flag;
    SLAVE_LOG(4u, 0x10400000u, fn_keep, G2_FW_SINCE(2, 2, 10, 10, 1990u, G2_FW_SINCE(2, 2, 9, 22, 0x638u, G2_FW_SINCE(2, 2, 7, 14, 0x35du, 0x327u))), keep, keep_s,
              audio_ble_slave_link_flags_20074f8c);
}

#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* 2.2.9.22 ADV suppress unit (new, 0x473f82..0x474554). Six suppress reasons, each an
 * {active, deadline tick} slot (RAM 0x20075304, 8 bytes per slot; deadline 0 = no limit).
 * APP_BleAdvWatchdogCheck 0x474180 escalates through the 922 BT recovery unit (0x4c9658).
 * Callers in tree: _bleAdvInit, APP_SlaveHanderInit, _bleSlaveProcMsg; the master scan/connect,
 * box detect and gesture callers come with their stages. */
extern uint32_t osKernelGetTickCount(void);                     /* 922 0x442880 */
extern uint8_t audio_ble_dm_adv_state(uint8_t handle);          /* 922 0x4ceb92 */
extern uint8_t audio_ble_app_adv_state(void);                   /* 922 0x4c62dc AppSlaveIsAdvertising */
#if G2_FW_AT_LEAST(2, 2, 10, 10)
extern void audio_ble_phone_advertising_restart(uint32_t param); /* 2.2.10.10 0x474f2c, 0 = plain restart */
#define BLE_ADV_RESTART() audio_ble_phone_advertising_restart(0u)
#else
extern void audio_ble_phone_advertising_restart(void);          /* 922 0x473ea4 APP_BleSlaveAdvStartEvent */
#define BLE_ADV_RESTART() audio_ble_phone_advertising_restart()
#endif
extern uint8_t audio_ble_subsystem_link_state_200719c8[];       /* 922 0x200736d8; +0x57 adv state */
extern void fw_event_loop_push_delayed(void (*fn)(uint32_t), uint32_t param, uint32_t delay); /* 922 0x458a02 */

/* 2.2.10.10: a seventh reason, enc_storm_backoff (RAM 0x2007523c, names ROM 0x7955b4). */
#define BLE_ADV_SUPPRESS_COUNT G2_FW_SINCE(2, 2, 10, 10, 7u, 6u)
#define EVEN_SLAVE_ADV_WATCHDOG_EVT G2_FW_SINCE(2, 3, 0, 24, 0xc7u, 0xc6u)
#define EVEN_SLAVE_EVT_BC G2_FW_SINCE(2, 3, 0, 24, 0xbdu, 0xbcu)
#define EVEN_SLAVE_EVT_BD G2_FW_SINCE(2, 3, 0, 24, 0xbeu, 0xbdu)
typedef struct { uint8_t active; uint8_t pad[3]; uint32_t deadline; } g2_ble_adv_suppress_t;
g2_ble_adv_suppress_t g2_ble_adv_suppress[BLE_ADV_SUPPRESS_COUNT]; /* RAM 0x20075304 */
/* ADV watchdog WSF timer (event 0xbe): set up and first started by APP_SlaveHanderInit, re-armed for
 * 10 s by _bleSlaveProcMsg. */
uint8_t g2_ble_adv_wd_timer[16] __attribute__((aligned(4)));       /* RAM 0x20075f34 wsfTimer_t */
static const char *const g2_ble_adv_suppress_name[BLE_ADV_SUPPRESS_COUNT] = { /* ROM 0x79d940 */
    "phone_connected", "scan_window", "factory", "ring_link_window", "ble_not_ready", "ctrl_recovery"
#if G2_FW_AT_LEAST(2, 2, 10, 10)
    , "enc_storm_backoff"
#endif
};
static const char fn_adv_suppress[] = "APP_BleAdvSuppress";     /* ROM 0x7a7018 */
static const char fn_adv_unsuppress[] = "APP_BleAdvUnsuppress"; /* ROM 0x79d880 */
static const char fn_adv_recover[] = "APP_BleAdvRecover";       /* ROM 0x7a7040 */

/* 0x473F82: post the ADV watchdog tick (0xc6) to the slave handler; re-arm 10 s if no buffer. */
void ble_adv_watchdog_post_473f82(uint32_t unused) {
    (void)unused;
    uint8_t *msg=(uint8_t *)WsfMsgAlloc(12u);
    if(msg!=NULL) {
        msg[2]=EVEN_SLAVE_ADV_WATCHDOG_EVT;
        *(uint16_t *)(void *)msg=audio_ble_profile_connection_context[0x54u];
        *(uint16_t *)(void *)(msg+8)=0u;
        WsfMsgSend(audio_ble_profile_connection_context[0x56u],msg);
    } else {
        fw_event_loop_push_delayed(ble_adv_watchdog_post_473f82,0u,10000u);
    }
}

#if G2_FW_AT_LEAST(2, 2, 10, 10)
/* 2.2.10.10 enc-storm backoff and [ZOMBIE] posts (new, 0x474fac..0x4751d8). RAM 0x20077394 is the
 * backoff-armed flag (audio_ble_enc_state_2007731b of 922, display_ble_slave_proc_callbacks.c). */
extern volatile uint8_t audio_ble_enc_state_2007731b;
static const char fn_backoff_expiry[] = "APP_BleEncStormBackoffExpiry"; /* ROM 0x78950c */

/* 0x474fac: backoff expiry, post EVEN_SLAVE_ADV_AGAIN_EVT (0xb6) with param gen | 0x100; re-queue
 * itself after 200 ms if no buffer. */
void APP_BleEncStormBackoffExpiry(uint32_t param) {
    uint8_t *msg=(uint8_t *)WsfMsgAlloc(12u);
    if(msg!=NULL) {
        msg[2]=0xb6u;
        *(uint16_t *)(void *)msg=(uint16_t)param;
        WsfMsgSend(audio_ble_profile_connection_context[0x56u],msg);
        SLAVE_LOG(3u, 0x0c000000u, fn_backoff_expiry, 1512u, "EVEN_SLAVE_ADV_AGAIN_EVT sent (backoff expiry)",
                  "[ble.Slave]EVEN_SLAVE_ADV_AGAIN_EVT sent (backoff expiry)");
    } else {
        fw_event_loop_push_delayed(APP_BleEncStormBackoffExpiry,param,200u);
    }
}

/* 2.2.10.10 0x475028: 1 when suppress reason is valid and active (caller 0x4cb3ea). */
uint8_t ble_adv_suppress_active_475028(uint8_t reason) {
    return (reason<BLE_ADV_SUPPRESS_COUNT && g2_ble_adv_suppress[reason].active!=0u) ? 1u : 0u;
}

/* 2.2.10.10 0x475054: 1 while the enc-storm backoff is armed or its suppress slot is held (caller 0x4c6c4e). */
uint8_t ble_adv_enc_backoff_active_475054(void) {
    return (audio_ble_enc_state_2007731b!=0u || g2_ble_adv_suppress[6].active!=0u) ? 1u : 0u;
}
#endif

#if G2_FW_AT_LEAST(2, 2, 10, 10)
/* 0x475100: backoff stop, post EVEN_SLAVE_ADV_STOP_EVT (0xb7) with param gen | 0x100; re-queue
 * itself after 200 ms if no buffer. */
void ble_slave_backoff_stop_post_475100(uint32_t param) {
    uint8_t *msg=(uint8_t *)WsfMsgAlloc(12u);
    if(msg!=NULL) {
        msg[2]=EVEN_SLAVE_ADV_STOP_EVT;
        *(uint16_t *)(void *)msg=(uint16_t)param;
        WsfMsgSend(audio_ble_profile_connection_context[0x56u],msg);
    } else {
        fw_event_loop_push_delayed(ble_slave_backoff_stop_post_475100,param,200u);
    }
}

/* 0x47517c: [ZOMBIE] close confirm window expired, post event 0xcb for the phone link; re-queue
 * itself after 1 s if no buffer. */
void ble_slave_zombie_check_post_47517c(uint32_t unused) {
    (void)unused;
    uint8_t *msg=(uint8_t *)WsfMsgAlloc(12u);
    if(msg!=NULL) {
        msg[2]=G2_FW_SINCE(2, 3, 0, 24, 0xccu, 0xcbu);
        *(uint16_t *)(void *)msg=audio_ble_profile_connection_context[0x54u];
        *(uint16_t *)(void *)(msg+8)=0u;
        WsfMsgSend(audio_ble_profile_connection_context[0x56u],msg);
    } else {
        fw_event_loop_push_delayed(ble_slave_zombie_check_post_47517c,0u,1000u);
    }
}

/* 0x475744 APP_BleSlaveSetBlockAutoAdvRestart: the ring connection blocks the automatic ADV restart
 * (flag read by dmConnGetAdvState, 0x4757b4 = audio_ble_connection_get) and holds suppress slot 3 for
 * at most 8 s while it is set. Callers: phone connected (0x4ca876, flag 0) and ADV-STARVE (0x4b4110). */
extern uint8_t audio_ble_slave_adv_stop_flag_20074f8d; /* 2.2.10.10 RAM 0x2007738c */
int32_t APP_BleAdvSuppress(uint8_t reason, uint32_t max_ms);
int32_t APP_BleAdvUnsuppress(uint8_t reason);
static const char fn_block_restart[] = "APP_BleSlaveSetBlockAutoAdvRestart";
void APP_BleSlaveSetBlockAutoAdvRestart(uint8_t flag) {
    audio_ble_slave_adv_stop_flag_20074f8d=flag;
    if(flag!=0u) (void)APP_BleAdvSuppress(3u,8000u);
    else (void)APP_BleAdvUnsuppress(3u);
    SLAVE_LOG(3u, 0x0c400000u, fn_block_restart, 1782u, "[Ring Connection] Set block auto adv restart flag = %d",
              "[ble.Slave][Ring Connection] Set block auto adv restart flag = %d", flag);
}
#endif

/* 0x473FD8: set suppress reason (max_ms 0 = no deadline). */
int32_t APP_BleAdvSuppress(uint8_t reason, uint32_t max_ms) {
    if(reason>=BLE_ADV_SUPPRESS_COUNT) return -2;
    g2_ble_adv_suppress[reason].active=1u;
    g2_ble_adv_suppress[reason].deadline=max_ms!=0u ? osKernelGetTickCount()+max_ms : 0u;
    SLAVE_LOG(4u, 0x10800000u, fn_adv_suppress, G2_FW_SINCE(2, 2, 10, 10, 1603u, 1214u), "[ADV] suppress %s (max=%ums)",
              "[ble.Slave][ADV] suppress %s (max=%ums)", g2_ble_adv_suppress_name[reason], max_ms);
    return 0;
}

/* 0x47408C: clear suppress reason (logged only if it was set). */
int32_t APP_BleAdvUnsuppress(uint8_t reason) {
    if(reason>=BLE_ADV_SUPPRESS_COUNT) return -2;
    if(g2_ble_adv_suppress[reason].active!=0u) {
        g2_ble_adv_suppress[reason].active=0u;
        SLAVE_LOG(4u, 0x10400000u, fn_adv_unsuppress, G2_FW_SINCE(2, 2, 10, 10, 1614u, 1225u), "[ADV] unsuppress %s",
                  "[ble.Slave][ADV] unsuppress %s", g2_ble_adv_suppress_name[reason]);
    }
    return 0;
}

/* 0x474124: 1 when no suppress reason is active. */
uint8_t ble_adv_not_suppressed_474124(void) {
    for(uint8_t i=0u;i<BLE_ADV_SUPPRESS_COUNT;i++)
        if(g2_ble_adv_suppress[i].active!=0u) return 0u;
    return 1u;
}

/* 0x474424: with no phone link, fix an app/DM adv state mismatch (app says advertising, DM idle)
 * by forcing the app adv state to 3, then post EVEN_SLAVE_ADV_AGAIN_EVT. */
int32_t APP_BleAdvRecover(void) {
    if(audio_ble_profile_connection_context==NULL) return -1;
    if(audio_ble_profile_connection_context[0x54u]!=0u) return -1;
    if(audio_ble_dm_adv_state(0u)==0u && audio_ble_app_adv_state()!=0u) {
        SLAVE_LOG(2u, 0x08400000u, fn_adv_recover, G2_FW_SINCE(2, 2, 10, 10, 1719u, 1330u), "[ADV] recover: fix app/dm state mismatch (advState=%d)",
                  "[ble.Slave][ADV] recover: fix app/dm state mismatch (advState=%d)",
                  audio_ble_subsystem_link_state_200719c8[0x57u]);
        audio_ble_subsystem_link_state_200719c8[0x57u]=3u;
    }
    BLE_ADV_RESTART();
    return 0;
}

/* 0x474180 APP_BleAdvWatchdogCheck (ADV watchdog tick, event 0xc6): clear leaked suppress
 * reasons past their deadline; with nothing suppressed, a DM adv state that stays off (two ticks,
 * or 2 s in states 3/5) is a mismatch: persist record 0x10705, then retry APP_BleAdvRecover up to
 * three times before suppressing for 15 s and escalating to BT controller recovery (0x4c9658). */
extern void audio_uart_ring_wear_persist_48eb32(uint32_t key, uint32_t length, const void *payload); /* 922 0x47c8ca */
extern void app_ble_hw_error_reset_4b8224(void);                /* 922 0x4c9658 */
uint8_t g2_ble_adv_wd_retry;     /* RAM 0x2007731e */
uint8_t g2_ble_adv_wd_miss;      /* RAM 0x2007731f */
uint32_t g2_ble_adv_wd_since;    /* RAM 0x20076564 */
static const char fn_adv_watchdog[] = "APP_BleAdvWatchdogCheck"; /* ROM 0x79d898 */
void APP_BleAdvWatchdogCheck(void) {
    uint32_t now=osKernelGetTickCount();
    for(uint8_t i=0u;i<BLE_ADV_SUPPRESS_COUNT;i++) {
        if(g2_ble_adv_suppress[i].active==0u || g2_ble_adv_suppress[i].deadline==0u) continue;
        if((int32_t)(now-g2_ble_adv_suppress[i].deadline)<1) continue;
        g2_ble_adv_suppress[i].active=0u;
        SLAVE_LOG(2u, 0x08400000u, fn_adv_watchdog, G2_FW_SINCE(2, 2, 10, 10, 1638u, 1249u), "[ADV] suppress %s leaked, force clear",
                  "[ble.Slave][ADV] suppress %s leaked, force clear", g2_ble_adv_suppress_name[i]);
    }
    if(ble_adv_not_suppressed_474124()==0u) {
        if(g2_ble_adv_suppress[1].active!=0u)
            SLAVE_LOG(4u, 0x10000000u, fn_adv_watchdog, G2_FW_SINCE(2, 2, 10, 10, 1644u, 1255u), "[ADV] selfcheck skip (scanning)",
                      "[ble.Slave][ADV] selfcheck skip (scanning)");
        g2_ble_adv_wd_miss=0u;
        g2_ble_adv_wd_since=0u;
        return;
    }
    uint8_t dm=audio_ble_dm_adv_state(0u);
    if(dm==1u) {
        g2_ble_adv_wd_miss=0u;
        g2_ble_adv_wd_since=0u;
        g2_ble_adv_wd_retry=0u;
        return;
    }
    if(dm==3u || dm==5u) {
        if(g2_ble_adv_wd_since==0u) {
            g2_ble_adv_wd_since=now;
            return;
        }
        if(now-g2_ble_adv_wd_since<2001u) return;
    } else {
        g2_ble_adv_wd_since=0u;
        if(g2_ble_adv_wd_miss==0u) {
            g2_ble_adv_wd_miss=1u;
            return;
        }
    }
    g2_ble_adv_wd_miss=0u;
    g2_ble_adv_wd_since=0u;
    SLAVE_LOG(1u, 0x04c00000u, fn_adv_watchdog, G2_FW_SINCE(2, 2, 10, 10, 1686u, 1297u), "[ADV] watchdog mismatch (dmState=%d, appAdv=%d, retry=%d)",
              "[ble.Slave][ADV] watchdog mismatch (dmState=%d, appAdv=%d, retry=%d)",
              dm, audio_ble_app_adv_state(), g2_ble_adv_wd_retry);
    uint32_t record[8]={0u,0u,0u,0u,0u,2u,1u,0u}; /* ROM template 0x785768 */
    record[7]=dm;
    audio_uart_ring_wear_persist_48eb32(0x10705u, 8u, record);
    if(g2_ble_adv_wd_retry<3u) {
        g2_ble_adv_wd_retry++;
        (void)APP_BleAdvRecover();
        return;
    }
    SLAVE_LOG(1u, 0x04000000u, fn_adv_watchdog, G2_FW_SINCE(2, 2, 10, 10, 1697u, 1308u), "[ADV] watchdog retry exhausted, escalate controller recovery",
              "[ble.Slave][ADV] watchdog retry exhausted, escalate controller recovery");
    g2_ble_adv_wd_retry=0u;
    (void)APP_BleAdvSuppress(5u, 15000u);
    app_ble_hw_error_reset_4b8224();
}

/* 0x4744C8: post event 0xbc (param < 4) to the slave handler. */
int32_t ble_slave_post_evt_bc_4744c8(uint8_t param) {
    if(param>=4u) return -2;
    if(audio_ble_profile_connection_context==NULL) return -1;
    uint8_t *msg=(uint8_t *)WsfMsgAlloc(12u);
    if(msg==NULL) return -3;
    msg[2]=EVEN_SLAVE_EVT_BC;
    *(uint16_t *)(void *)msg=param;
    WsfMsgSend(audio_ble_profile_connection_context[0x56u],msg);
    return 0;
}

/* 0x474518: post event 0xbd with a 16-bit param to the slave handler. */
void ble_slave_post_evt_bd_474518(uint16_t param) {
    if(audio_ble_profile_connection_context==NULL) return;
    uint8_t *msg=(uint8_t *)WsfMsgAlloc(12u);
    if(msg==NULL) return;
    msg[2]=EVEN_SLAVE_EVT_BD;
    *(uint16_t *)(void *)msg=param;
    WsfMsgSend(audio_ble_profile_connection_context[0x56u],msg);
}
#endif
