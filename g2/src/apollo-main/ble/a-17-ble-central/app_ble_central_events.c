/* BLE central (ring master) event posters, stock
 * D:\01_workspace\s200_ap510b_iar_git\platform\ble\app_ble_central.c.
 * Native APP_MasterUnpairDevEvent 0x4a1f38, APP_MasterUnpairConnIdEvent 0x4a1fc4,
 * APP_MasterScanEvent 0x4a21cc, auth_state_clear_wrapper 0x4a22e8,
 * APP_MasterCancelRingConnectRetry 0x4a2ea4.
 *
 * The posters build a 12-byte EVEN_MASTER_* WSF message that _masterProcMsg
 * (0x4a06d4) consumes on the BLE stack thread. */
#include <stdint.h>
#include <stddef.h>
#include "../../include/g2_fw_version.h"

typedef struct {
    uint16_t param;       /* +0 connection id */
    uint8_t event;        /* +2 EVEN_MASTER_* */
    uint8_t status;       /* +3 */
    const void *addr;     /* +4 UNPAIR_DEV: device address record */
    uint16_t value;       /* +8 scan state / disconnect flags */
} g2_even_master_msg_t;
_Static_assert(sizeof(g2_even_master_msg_t) == 12u, "WsfMsgAlloc(12)");

/* Master context (pointer cell RAM 0x200742fc). */
typedef struct {
    uint8_t reserved_00[0x55];
    uint8_t conn_id;     /* +0x55 MConnId */
    uint8_t handler_id;  /* +0x56 WSF handler */
} g2_ble_master_ctx_t;

enum { EVEN_MASTER_DISCONNECT_EVT = 0xaf, EVEN_MASTER_UNPAIR_DEV_EVT = 0xb1, EVEN_MASTER_SCAN_EVT = 0xb2 };
/* Disconnect flags: 0x002 disconnect, 0x040 unpair, 0x100 initiated locally. */
#define DISC_FLAGS_UNPAIR_LOCAL 0x142u
#define DISC_FLAGS_LOCAL        0x102u

extern g2_ble_master_ctx_t *audio_ble_master_context;    /* RAM 0x200742fc */
extern volatile uint16_t audio_ble_master_connect_wait;   /* RAM 0x20074f18 */
extern volatile uint8_t audio_ble_ring_link_state;        /* RAM 0x20074f85 */

extern uint32_t audio_log_flags(void); /* 0x43d0ce */
extern void audio_log_extended(uint8_t, const char *, const char *, const char *, uint32_t, const char *, ...); /* 0x43d574 */
extern uint32_t compress_log_output(uint32_t, const char *, const char *, ...);
extern void *WsfMsgAlloc(uint16_t length);
extern void WsfMsgSend(uint8_t handler, void *message);
extern void fw_event_loop_push_delayed(void (*callback)(void), uint32_t argument, uint32_t delay_ms);
extern uint32_t fw_event_loop_remove_delayed(void (*callback)(void));
extern const char *_ringLinkStateName(uint8_t state);
extern void APP_MasterConnectEvent(uint32_t event);
extern void APP_MasterSysStartTryConnectRing(void);
extern void APP_MasterResetRetryConnectCnt(void);
extern void APP_MasterClearRingConnectFailureNotifyAfterRetry(void);
extern void APP_MasterResetSceneConnectPending(void);
extern uint8_t auth_mode_set(uint8_t mode);

static const char module_tag[] = "ble.master"; /* ROM 0x78a028 */
static const char source_file[] = G2_STOCK_ROOT "\\platform\\ble\\app_ble_central.c"; /* ROM 0x6ff9b8 */
static const char fn_unpair_dev[] = "APP_MasterUnpairDevEvent";            /* ROM 0x768e2c */
static const char fn_unpair_conn[] = "APP_MasterUnpairConnIdEvent";        /* ROM 0x768e64 */
static const char fn_scan[] = "APP_MasterScanEvent";                       /* ROM 0x77dba0 */
static const char fn_cancel[] = "APP_MasterCancelRingConnectRetry";        /* ROM 0x751b00 */
#if G2_FW_AT_LEAST(2, 2, 7, 14)
static const char fn_read_rssi[] = "APP_MasterReadRssiEvent";               /* 2.2.7.14 ROM 0x77cec4 */
#endif

#define MASTER_LOG(level, fn, line, mask, fmt, ...) do { \
    if (audio_log_flags() & 2u) \
        audio_log_extended((level), module_tag, source_file, (fn), (line), fmt, ##__VA_ARGS__); \
    if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u)) \
        (void)compress_log_output((mask), "[ble.master]" fmt, "[ble.master]" fmt, ##__VA_ARGS__); \
} while (0)

/* 2.2.9.22 0x4B1D2C: unchanged body, line 1271 -> 2822. */
/* 2.3.0.24 0x4b4280 (APP_MasterUnpairDevEvent): only the app_ble_central.c log lines move. */
void APP_MasterUnpairDevEvent(const void *device)
{
    MASTER_LOG(4u, fn_unpair_dev, G2_FW_SINCE(2, 3, 2, 14, 3286u, G2_FW_SINCE(2, 3, 0, 24, 3289u, G2_FW_SINCE(2, 2, 10, 10, 3209u, G2_FW_SINCE(2, 2, 9, 22, 2822u, G2_FW_SINCE(2, 2, 7, 14, 0x4f7u, 0x455u))))), 0x10400000u, "state = 0x%x", device);
    g2_even_master_msg_t *msg = (g2_even_master_msg_t *)WsfMsgAlloc(sizeof *msg);
    if (msg != NULL) {
        msg->event = EVEN_MASTER_UNPAIR_DEV_EVT;
        msg->param = audio_ble_master_context->conn_id;
        msg->addr = device;
        WsfMsgSend(audio_ble_master_context->handler_id, msg);
    }
}

/* Unpair: disconnect the given master link locally with the unpair flag set. */
/* 2.2.9.22 0x4b1dac APP_MasterUnpairConnIdEvent: only change is the log line (2843). */
void APP_MasterUnpairConnIdEvent(uint8_t conn_id)
{
    g2_even_master_msg_t *msg;
    if (conn_id != 0u && (msg = (g2_even_master_msg_t *)WsfMsgAlloc(sizeof *msg)) != NULL) {
        MASTER_LOG(3u, fn_unpair_conn, G2_FW_SINCE(2, 3, 2, 14, 3307u, G2_FW_SINCE(2, 3, 0, 24, 3310u, G2_FW_SINCE(2, 2, 10, 10, 3230u, G2_FW_SINCE(2, 2, 9, 22, 2843u, G2_FW_SINCE(2, 2, 7, 14, 0x50cu, 0x46au))))), 0x0c400000u, "APP_MasterUnpairConnIdEvent: connId=%d", conn_id);
        msg->event = EVEN_MASTER_DISCONNECT_EVT;
        msg->param = conn_id;
        msg->value = DISC_FLAGS_UNPAIR_LOCAL;
        WsfMsgSend(audio_ble_master_context->handler_id, msg);
    }
}

/* 2.2.9.22 0x4B2018: unchanged body, line 1338 -> 2917. */
/* 2.3.0.24 0x4b4578 (APP_MasterScanEvent): only the app_ble_central.c log lines move. */
void APP_MasterScanEvent(uint8_t state)
{
    MASTER_LOG(4u, fn_scan, G2_FW_SINCE(2, 3, 2, 14, 3386u, G2_FW_SINCE(2, 3, 0, 24, 3389u, G2_FW_SINCE(2, 2, 10, 10, 3309u, G2_FW_SINCE(2, 2, 9, 22, 2917u, G2_FW_SINCE(2, 2, 7, 14, 0x53au, 0x498u))))), 0x10400000u, "state = 0x%x", state);
    g2_even_master_msg_t *msg = (g2_even_master_msg_t *)WsfMsgAlloc(sizeof *msg);
    if (msg != NULL) {
        msg->event = EVEN_MASTER_SCAN_EVT;
        msg->param = audio_ble_master_context->conn_id;
        msg->value = state;
        WsfMsgSend(audio_ble_master_context->handler_id, msg);
    }
}

/* Despite the inventory name this only returns the current master connection id. */
uint8_t auth_state_clear_wrapper(void)
{
    return audio_ble_master_context->conn_id;
}

/* 2.2.9.22 0x4B3A14: retryCnt is read through APP_BleReconnRetryGet (0x4B23A0); lines 1684/1691 -> 3750/3757. */
#if G2_FW_AT_LEAST(2, 2, 9, 22)
uint16_t APP_BleReconnRetryGet(void);
#define CANCEL_RETRY_CNT APP_BleReconnRetryGet()
#else
#define CANCEL_RETRY_CNT audio_ble_master_connect_wait
#endif
/* 2.3.0.24 0x4b6300 (APP_MasterCancelRingConnectRetry): only the app_ble_central.c log lines move. */
void APP_MasterCancelRingConnectRetry(uint8_t disconnect_if_connected)
{
    MASTER_LOG(3u, fn_cancel, G2_FW_SINCE(2, 3, 2, 14, 4422u, G2_FW_SINCE(2, 3, 0, 24, 4401u, G2_FW_SINCE(2, 2, 10, 10, 4318u, G2_FW_SINCE(2, 2, 9, 22, 3750u, G2_FW_SINCE(2, 2, 7, 14, 0x694u, 0x5e7u))))), 0x0d000000u,
               "APP_MasterCancelRingConnectRetry: disconnectIfConnected=%d, retryCnt=%d, MConnId=%d state=%s",
               disconnect_if_connected, CANCEL_RETRY_CNT, audio_ble_master_context->conn_id,
               _ringLinkStateName(audio_ble_ring_link_state));
    (void)fw_event_loop_remove_delayed((void (*)(void))APP_MasterConnectEvent);
    (void)fw_event_loop_remove_delayed(APP_MasterSysStartTryConnectRing);
    APP_MasterResetRetryConnectCnt();
    APP_MasterClearRingConnectFailureNotifyAfterRetry();
    APP_MasterResetSceneConnectPending();
    if (disconnect_if_connected != 0u && audio_ble_master_context != NULL &&
        audio_ble_master_context->conn_id != 0u) {
        MASTER_LOG(3u, fn_cancel, G2_FW_SINCE(2, 3, 2, 14, 4429u, G2_FW_SINCE(2, 3, 0, 24, 4408u, G2_FW_SINCE(2, 2, 10, 10, 4325u, G2_FW_SINCE(2, 2, 9, 22, 3757u, G2_FW_SINCE(2, 2, 7, 14, 0x69bu, 0x5eeu))))), 0x0c000000u, "APP_MasterCancelRingConnectRetry: disconnect local ring");
        (void)auth_mode_set(0u);
        fw_event_loop_push_delayed((void (*)(void))APP_MasterConnectEvent, DISC_FLAGS_LOCAL, 0u);
    }
}

#if G2_FW_AT_LEAST(2, 2, 7, 14)
enum { EVEN_MASTER_READ_RSSI_EVT = 0xb3 };
/* 2.2.7.14 0x4a3d80: periodic RSSI read on the master link (armed 5 s after
 * DM_CONN_OPEN_IND, then every 10 s from EVEN_MASTER_READ_RSSI_EVT). */
/* 2.2.9.22 0x4B20A4: when WsfMsgAlloc fails, it re-arms itself in 10 s; line 1352 -> 2931. */
void APP_MasterReadRssiEvent(void)
{
    MASTER_LOG(4u, fn_read_rssi, G2_FW_SINCE(2, 3, 2, 14, 3400u, G2_FW_SINCE(2, 3, 0, 24, 3403u, G2_FW_SINCE(2, 2, 10, 10, 3323u, G2_FW_SINCE(2, 2, 9, 22, 2931u, 1352u)))), 0x10000000u, "APP_MasterReadRssiEvent triggered");
    g2_even_master_msg_t *msg = (g2_even_master_msg_t *)WsfMsgAlloc(sizeof *msg);
    if (msg != NULL) {
        msg->event = EVEN_MASTER_READ_RSSI_EVT;
        msg->param = audio_ble_master_context->conn_id;
        msg->value = 0u;
        WsfMsgSend(audio_ble_master_context->handler_id, msg);
    }
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    else {
        fw_event_loop_push_delayed(APP_MasterReadRssiEvent, 0u, 10000u);
    }
#endif
}
#endif

#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* 2.2.9.22 connect-failure STORM suppression state (added span 0x4AD1C0, RAM 0x20075790, 40 B).
 * While a storm is active the master code counts suppressed logs instead of printing them, keeps
 * up to four distinct failure reasons with counts, and prints one summary when it ends. */
typedef struct {
    uint8_t active;        /* +0 */
    uint8_t pad1;
    uint16_t fail_rounds;  /* +2 failed connect rounds since the last take (saturating) */
    uint16_t attempts;     /* +4 */
    uint16_t suppressed;   /* +6 */
    uint8_t reason[4];     /* +8  (rv) */
    uint16_t count[4];     /* +12 (rc) */
    uint16_t overflow;     /* +20 reasons beyond four slots */
    uint16_t retry_cnt;    /* +22 */
    uint16_t generation;   /* +24 kept across a take */
    uint16_t pad26;
    uint32_t first_tick;   /* +28 */
    uint32_t last_tick;    /* +32 */
    uint32_t summary_tick; /* +36 last periodic summary */
} g2_ble_storm_922_t;
_Static_assert(sizeof(g2_ble_storm_922_t) == 40u, "storm state 40 B");

extern void vPortEnterCritical(void);           /* 2.2.9.22 0x443ce0 */
extern void vPortExitCritical(void);            /* 2.2.9.22 0x443cf8 */
extern void *WsfMsgAlloc(uint16_t len);          /* 2.2.9.22 0x4d50b6 */
extern void WsfMsgSend(uint8_t handler_id, void *msg); /* 2.2.9.22 0x4d50d2 */

g2_ble_storm_922_t g2_ble_storm_922;            /* 2.2.9.22 RAM 0x20075790 */

/* 2.2.9.22 0x4AD1C0: is a storm active? If so, count one more suppressed log (saturating). */
uint8_t ble_storm_note_suppressed_4ad1c0(void) {
    vPortEnterCritical();
    uint8_t active=g2_ble_storm_922.active;
    if(active!=0u && g2_ble_storm_922.suppressed!=0xffffu) g2_ble_storm_922.suppressed++;
    vPortExitCritical();
    return active;
}

/* 2.2.9.22 0x4AD1EE: public wrapper (box detect, server discovery, master message paths). 2.2.10.10 0x4ae6f6, same code. */
uint8_t ble_storm_active_4ad1ee(void) {
    return ble_storm_note_suppressed_4ad1c0();
}

/* 2.2.9.22 0x4AD1F6: count a failure reason: same reason as a used slot → count++ (saturating);
 * else the first free slot gets it with count 1; else overflow++ (saturating). */
void ble_storm_record_reason_4ad1f6(uint8_t reason) {
    for(uint8_t i=0u;i<4u;i++) {
        if(g2_ble_storm_922.count[i]!=0u && g2_ble_storm_922.reason[i]==reason) {
            if(g2_ble_storm_922.count[i]!=0xffffu) g2_ble_storm_922.count[i]++;
            return;
        }
    }
    for(uint8_t i=0u;i<4u;i++) {
        if(g2_ble_storm_922.count[i]==0u) {
            g2_ble_storm_922.reason[i]=reason;
            g2_ble_storm_922.count[i]=1u;
            return;
        }
    }
    if(g2_ble_storm_922.overflow!=0xffffu) g2_ble_storm_922.overflow++;
}

/* 2.2.9.22 0x4AD3E6 (caller holds the critical section): copy the state out, clear it, bump the
 * generation; returns whether a storm was active. */
uint8_t ble_storm_take_4ad3e6(g2_ble_storm_922_t *out) {
    uint16_t generation=(uint16_t)(g2_ble_storm_922.generation+1u);
    __builtin_memcpy(out,&g2_ble_storm_922,sizeof *out);
    __builtin_memset(&g2_ble_storm_922,0,sizeof g2_ble_storm_922);
    g2_ble_storm_922.generation=generation;
    return out->active;
}

/* 2.2.9.22 0x4AD40E: is the storm still the given generation? */
uint8_t ble_storm_generation_is_4ad40e(uint16_t generation) {
    vPortEnterCritical();
    uint8_t same=g2_ble_storm_922.generation==generation?1u:0u;
    vPortExitCritical();
    return same;
}

/* 2.2.9.22 0x4AD4D0: post EVEN_MASTER event 0xc5 (storm/touch tick) to the master handler. */
void ble_master_post_evt_c5_4ad4d0(void) {
    if(audio_ble_master_context==NULL) return;
    uint8_t *msg=(uint8_t *)WsfMsgAlloc(12u);
    if(msg==NULL) return;
    msg[2]=G2_FW_SINCE(2, 3, 0, 24, 0xc6u, 0xc5u);
    WsfMsgSend(audio_ble_master_context->handler_id,msg);
}

/* 2.2.9.22 ring link stall watchdog (app_ble_central.c _ringStall*): armed on the BLE task once the
 * link is published (event 0xc5), a 10 s WSF timer (event 0xc4) checks the age of the last GATT
 * response/notification; 45 s without one marks the link stalled until the next one arrives. */
#define RING_STALL_THRESH_MS 45000u
#define RING_STALL_CHECK_MS  10000u
#define RING_STALL_TIMER_EVT G2_FW_SINCE(2, 3, 0, 24, 0xc5u, 0xc4u)
extern uint32_t osKernelGetTickCount(void);            /* 2.2.9.22 0x442880 */
extern void WsfTimerStartMs(void *timer, uint32_t ms); /* 2.2.9.22 0x4d05e8 */
extern void WsfTimerStop(void *timer);                 /* 2.2.9.22 0x4d05f6 */
extern uint32_t compress_log_flush_kick_43d2ca(void);  /* 2.2.9.22 0x43d2ca */
extern void ble_diag_gatt_stall(uint8_t link);         /* 2.2.9.22 0x4ccc38 */

uint8_t g2_ring_stall_timer[16] __attribute__((aligned(4))); /* RAM 0x20075f14 wsfTimer_t */
uint32_t g2_ring_stall_last_rx_tick;                     /* RAM 0x2007652c */
uint32_t g2_ring_stall_since_tick;                       /* RAM 0x20076530 */
uint32_t g2_ring_stall_miss_rounds;                      /* RAM 0x20076534 */
uint8_t g2_ring_stall_armed;                             /* RAM 0x20077308 */
uint8_t g2_ring_stall_stalled;                           /* RAM 0x20077309 */

static const char fn_stall_arm[] = "_ringStallArmOnBleTask"; /* ROM 0x79d658 */
static const char fn_stall_disarm[] = "_ringStallDisarm";    /* ROM 0x7a6d70 */
static const char fn_stall_rx[] = "_ringStallOnRx";          /* ROM 0x7ae594 */
static const char fn_stall_tick[] = "_ringStallTick";        /* ROM 0x7ae5a4 */

/* 0x4AD4F8 (2.2.10.10 0x4ae9fc) (event 0xc5): arm only for a live CONNECTED link; re-arming just refreshes the rx tick. */
void _ringStallArmOnBleTask(void) {
    uint32_t now=osKernelGetTickCount();
    if(audio_ble_master_context==NULL || audio_ble_master_context->conn_id==0u || audio_ble_ring_link_state!=2u) {
        MASTER_LOG(3u, fn_stall_arm, G2_FW_SINCE(2, 3, 2, 14, 790u, G2_FW_SINCE(2, 3, 0, 24, 791u, G2_FW_SINCE(2, 2, 10, 10, 772u, 657u))), 0x0c400000u, "[STALL] arm skipped (stale): state=%s",
                   _ringLinkStateName(audio_ble_ring_link_state));
        return;
    }
    g2_ring_stall_timer[12]=audio_ble_master_context->handler_id;
    g2_ring_stall_timer[10]=RING_STALL_TIMER_EVT;
    if(g2_ring_stall_armed!=0u) {
        g2_ring_stall_last_rx_tick=now;
        return;
    }
    g2_ring_stall_last_rx_tick=now;
    g2_ring_stall_stalled=0u;
    g2_ring_stall_since_tick=0u;
    g2_ring_stall_miss_rounds=0u;
    g2_ring_stall_armed=1u;
    WsfTimerStartMs(g2_ring_stall_timer,RING_STALL_CHECK_MS);
    MASTER_LOG(3u, fn_stall_arm, G2_FW_SINCE(2, 3, 2, 14, 814u, G2_FW_SINCE(2, 3, 0, 24, 815u, G2_FW_SINCE(2, 2, 10, 10, 796u, 681u))), 0x0c800000u, "[STALL] armed (thresh=%ums check=%ums)",
               RING_STALL_THRESH_MS, RING_STALL_CHECK_MS);
}

/* 0x4ADE0E (2.2.10.10 0x4af34c): stop the watchdog when the master link closes. */
void _ringStallDisarm(void) {
    if(g2_ring_stall_armed==0u) return;
    WsfTimerStop(g2_ring_stall_timer);
    g2_ring_stall_armed=0u;
    g2_ring_stall_stalled=0u;
    g2_ring_stall_miss_rounds=0u;
    MASTER_LOG(3u, fn_stall_disarm, G2_FW_SINCE(2, 3, 2, 14, 1065u, G2_FW_SINCE(2, 3, 0, 24, 1066u, G2_FW_SINCE(2, 2, 10, 10, 1047u, 932u))), 0x0c000000u, "[STALL] disarmed");
}

/* 0x4ADE8C (2.2.10.10 0x4af3b8): a GATT read response / notification / indication arrived (status 0x71 does not count). */
void _ringStallOnRx(uint8_t status) {
    if(g2_ring_stall_armed==0u || status==0x71u) return;
    g2_ring_stall_last_rx_tick=osKernelGetTickCount();
    if(g2_ring_stall_stalled==0u) return;
    uint32_t stalled_ms=g2_ring_stall_last_rx_tick-g2_ring_stall_since_tick;
    g2_ring_stall_stalled=0u;
    g2_ring_stall_miss_rounds=0u;
    MASTER_LOG(3u, fn_stall_rx, G2_FW_SINCE(2, 3, 2, 14, 1083u, G2_FW_SINCE(2, 3, 0, 24, 1084u, G2_FW_SINCE(2, 2, 10, 10, 1065u, 950u))), 0x0c400000u, "[STALL] recovered after %ums", stalled_ms);
    (void)compress_log_flush_kick_43d2ca();
}

/* 0x4ADF28 (2.2.10.10 0x4af454) (timer event 0xc4): every check past the threshold counts a miss round; the first one
 * marks the stall, counts it in the bt diag GATT counters of link 2 (0x4ccc38) and kicks the flush. */
void _ringStallTick(void) {
    if(g2_ring_stall_armed==0u) return;
    uint32_t now=osKernelGetTickCount();
    uint32_t age=now-g2_ring_stall_last_rx_tick;
    if(age>=RING_STALL_THRESH_MS) {
        g2_ring_stall_miss_rounds++;
        if(g2_ring_stall_stalled==0u) {
            g2_ring_stall_stalled=1u;
            g2_ring_stall_since_tick=now;
            MASTER_LOG(2u, fn_stall_tick, G2_FW_SINCE(2, 3, 2, 14, 1108u, G2_FW_SINCE(2, 3, 0, 24, 1109u, G2_FW_SINCE(2, 2, 10, 10, 1090u, 975u))), 0x08800000u,
                       "[STALL] link stalled: last_rx_age_s=%u miss_rounds=%u", age/1000u, g2_ring_stall_miss_rounds);
            ble_diag_gatt_stall(2u); /* 0x4adfc0 */
            (void)compress_log_flush_kick_43d2ca();
        }
    }
    WsfTimerStartMs(g2_ring_stall_timer,RING_STALL_CHECK_MS);
}

/* Storm log emitters (app_ble_central.c _stormEmit*); each one ends with a compress-log flush kick. */
#define STORM_SUMMARY_PERIOD_MS 300000u
#define STORM_ENTER_ROUNDS 10u
static const char fn_storm_enter[] = "_stormEmitAndFlush_enter"; /* ROM 0x7910e0 */
static const char fn_storm_summary[] = "_stormEmitSummaryFrom";   /* ROM 0x79d640 */
static const char fn_storm_exit[] = "_stormEmitExit";             /* ROM 0x7ae574 */
static const char fn_retry_reset[] = "APP_BleReconnRetryReset";   /* ROM 0x79d790 */

static uint8_t storm_sat8(uint16_t v) { return v >= 0x100u ? 0xffu : (uint8_t)v; }

/* 0x4AD29E (2.2.10.10 0x4ae7a6: same body, log line 640 only) */
static void _stormEmitAndFlush_enter(uint16_t fail_rounds, uint32_t tick) {
    MASTER_LOG(2u, fn_storm_enter, G2_FW_SINCE(2, 3, 2, 14, 658u, G2_FW_SINCE(2, 3, 0, 24, 659u, G2_FW_SINCE(2, 2, 10, 10, 640u, 525u))), 0x08800000u, "[STORM] ENTER fail-rounds=%u tick=%u", fail_rounds, tick);
    (void)compress_log_flush_kick_43d2ca();
}

/* 0x4AD304: rv packs the four reasons, rc their counts (8-bit saturated; slot 3 reads 0xff once
 * reasons overflowed). */
/* 2.3.0.24 0x4aef7c (_stormEmitSummaryFrom): line 687; the 2.2.10.10 row 0x4ae7a6 also holds _stormEmitAndFlush_enter */
static void _stormEmitSummaryFrom(const g2_ble_storm_922_t *st) {
    uint32_t rv=(uint32_t)st->reason[0] | ((uint32_t)st->reason[1]<<8) |
                ((uint32_t)st->reason[2]<<16) | ((uint32_t)st->reason[3]<<24);
    uint32_t c3=st->overflow!=0u ? 0xffu : storm_sat8(st->count[3]);
    uint32_t rc=(uint32_t)storm_sat8(st->count[0]) | ((uint32_t)storm_sat8(st->count[1])<<8) |
                ((uint32_t)storm_sat8(st->count[2])<<16) | (c3<<24);
    MASTER_LOG(2u, fn_storm_summary, G2_FW_SINCE(2, 3, 2, 14, 686u, G2_FW_SINCE(2, 3, 0, 24, 687u, G2_FW_SINCE(2, 2, 10, 10, 668u, 553u))), 0x09c00000u,
               "[STORM] attempts=%u suppressed=%u first=%u last=%u rv=%08x rc=%08x retryCnt=%u",
               st->attempts, st->suppressed, st->first_tick, st->last_tick, rv, rc, st->retry_cnt);
    (void)compress_log_flush_kick_43d2ca();
}

/* 0x4AD432 */
/* 2.3.0.24 0x4af0aa (FUN_004ae936): only the app_ble_central.c log lines move. */
void _stormEmitExit(const g2_ble_storm_922_t *st, const char *by) {
    MASTER_LOG(2u, fn_storm_exit, G2_FW_SINCE(2, 3, 2, 14, 729u, G2_FW_SINCE(2, 3, 0, 24, 730u, G2_FW_SINCE(2, 2, 10, 10, 711u, 596u))), 0x08800000u, "[STORM] EXIT by=%s at=%u",
               by!=NULL ? by : "", osKernelGetTickCount());
    _stormEmitSummaryFrom(st);
}

/* 0x4AD4A8: end the storm (if any) and print its summary. */
void ble_storm_exit_4ad4a8(const char *by) {
    g2_ble_storm_922_t st;
    vPortEnterCritical();
    uint8_t was=ble_storm_take_4ad3e6(&st);
    vPortExitCritical();
    if(was!=0u) _stormEmitExit(&st,by);
}

/* 0x4ADFFC: one failed connect round. Ten rounds enter the storm; while active, reasons are counted
 * and a summary is printed every 5 min. The logs only go out while the storm generation read in the
 * critical section is still current. */
void ble_storm_note_failure_4adffc(uint8_t reason) {
    g2_ble_storm_922_t copy;
    uint32_t now=osKernelGetTickCount();
    uint8_t enter=0u, summary=0u;
    uint16_t enter_rounds=0u;
    vPortEnterCritical();
    if(g2_ble_storm_922.fail_rounds!=0xffffu) g2_ble_storm_922.fail_rounds++;
    g2_ble_storm_922.last_tick=now;
    g2_ble_storm_922.retry_cnt=audio_ble_master_connect_wait;
    if(g2_ble_storm_922.active==0u && g2_ble_storm_922.fail_rounds>=STORM_ENTER_ROUNDS) {
        g2_ble_storm_922.active=1u;
        g2_ble_storm_922.first_tick=now;
        g2_ble_storm_922.summary_tick=now;
        g2_ble_storm_922.attempts=0u;
        g2_ble_storm_922.suppressed=0u;
        enter=1u;
        enter_rounds=g2_ble_storm_922.fail_rounds;
    }
    if(g2_ble_storm_922.active!=0u) {
        if(g2_ble_storm_922.attempts!=0xffffu) g2_ble_storm_922.attempts++;
        ble_storm_record_reason_4ad1f6(reason);
        if(now-g2_ble_storm_922.summary_tick>=STORM_SUMMARY_PERIOD_MS) {
            g2_ble_storm_922.summary_tick=now;
            __builtin_memcpy(&copy,&g2_ble_storm_922,sizeof copy);
            summary=1u;
        }
    }
    uint16_t generation=g2_ble_storm_922.generation;
    vPortExitCritical();
    if((enter|summary)!=0u && ble_storm_generation_is_4ad40e(generation)==0u) return;
    if(enter!=0u) _stormEmitAndFlush_enter(enter_rounds,now);
    if(summary!=0u) _stormEmitSummaryFrom(&copy);
}

/* 0x4B2328: reset the reconnect retry count (logged unless a storm is active). */
void APP_BleReconnRetryReset(void) {
    if(audio_ble_master_connect_wait!=0u && ble_storm_note_suppressed_4ad1c0()==0u)
        MASTER_LOG(3u, fn_retry_reset, G2_FW_SINCE(2, 3, 2, 14, 3482u, G2_FW_SINCE(2, 3, 0, 24, 3485u, G2_FW_SINCE(2, 2, 10, 10, 3405u, 3013u))), 0x0c400000u, "[RECONN] retry reset (was %d)",
                   audio_ble_master_connect_wait);
    audio_ble_master_connect_wait=0u;
}
/* ---- 2.2.9.22 reconnect unit (app_ble_central.c 0x4b2254..0x4b29b2), retry rework R2 ----
 * Reconnect mode (RAM 0x20077307): 0 idle, 1 dense (fast scan, 120 s), 2 guard (low-duty scan).
 * Not called from the old connect path yet; the writers/callers (_masterConnect, _ringConnOpenCommon,
 * DM_CONN_OPEN_IND, close paths, scan stop/report) come in R3/R4. */
extern uint8_t audio_ble_master_registration_table[8];   /* 922 RAM 0x200003e0 appMasterCfg_t */
extern uint8_t *audio_ble_master_mode_slot;              /* 922 0x20076518 */
extern volatile uint8_t audio_ble_master_open_connection; /* 922 0x20077300 */
extern uint8_t audio_ble_profile_get_connection_state(void); /* 922 0x4745c4 */
extern void audio_ble_master_cancel_retry(void);         /* 922 0x4b1564 */
extern void AppScanStart(uint8_t mode, uint8_t scan_type, uint16_t duration); /* 922 0x517904 */
extern int32_t APP_BleAdvUnsuppress(uint8_t reason);     /* 922 0x47408c */
extern int32_t APP_BleAdvRecover(void);                  /* 922 0x474424 */
#define BLE_ADV_SUPPRESS_SCAN_WINDOW 1u
#define RECONN_DENSE_TIMEOUT_MS 120000u
#define EVEN_MASTER_RECONN_DENSE_TIMEOUT_EVT G2_FW_SINCE(2, 3, 0, 24, 0xc2u, 0xc1u)

volatile uint8_t g2_reconn_mode;          /* RAM 0x20077307 */
volatile uint16_t g2_ble_scan_retry;      /* RAM 0x20077268 */
volatile uint16_t g2_ble_scene_retry;     /* RAM 0x2007726c */
static const char fn_scan_retry_reset[] = "APP_BleScanRetryReset";   /* ROM 0x79d778 */
static const char fn_scan_retry_inc[] = "APP_BleScanRetryInc";       /* ROM 0x7a6e9c */
static const char fn_scene_retry_reset[] = "APP_BleSceneRetryReset"; /* ROM 0x79d7a8 */
static const char fn_enter_dense[] = "_reconnEnterDense";            /* ROM 0x7a6eb0 */
static const char fn_enter_guard[] = "_reconnEnterGuard";            /* ROM 0x7a6ec4 */
static const char fn_reconn_stop[] = "_reconnStop";                  /* ROM 0x7b3d94 */
static const char fn_dense_timeout[] = "_reconnDenseTimeoutEvt";     /* ROM 0x79d7c0 */
static const char fn_restore_adv[] = "APP_BleScanRestoreAdvIfNeeded"; /* ROM 0x785428 */

static uint8_t *master_ctx_bytes(void) { return (uint8_t *)(void *)audio_ble_master_context; }

/* 0x4AE0F0: scan interval/window in appMasterCfg_t: low duty 1600/96 (1000/60 ms), dense 160/128. */
void ble_scan_duty_set_4ae0f0(uint8_t low_duty) {
    uint16_t *cfg=(uint16_t *)(void *)audio_ble_master_registration_table;
    if(low_duty!=0u) { cfg[0]=1600u; cfg[1]=96u; }
    else { cfg[0]=160u; cfg[1]=128u; }
}

/* 0x4B2254 (2.2.10.10 0x4b3dac) */
/* 2.3.0.24 0x4b47b4 (APP_BleScanRetryReset, row APP_MasterResetRetryConnectCnt): line 3471 */
void APP_BleScanRetryReset(void) {
    if(g2_ble_scan_retry!=0u && ble_storm_note_suppressed_4ad1c0()==0u)
        MASTER_LOG(3u, fn_scan_retry_reset, G2_FW_SINCE(2, 3, 2, 14, 3468u, G2_FW_SINCE(2, 3, 0, 24, 3471u, G2_FW_SINCE(2, 2, 10, 10, 3391u, 2999u))), 0x0c400000u, "[SCAN] retry reset (was %d)", g2_ble_scan_retry);
    g2_ble_scan_retry=0u;
}
/* 0x4B22B8 (2.2.10.10 0x4b3e10) */
void APP_BleScanRetryInc(void) {
    g2_ble_scan_retry++;
    if(ble_storm_note_suppressed_4ad1c0()==0u)
        MASTER_LOG(3u, fn_scan_retry_inc, G2_FW_SINCE(2, 3, 2, 14, 3475u, G2_FW_SINCE(2, 3, 0, 24, 3478u, G2_FW_SINCE(2, 2, 10, 10, 3398u, 3006u))), 0x0c400000u, "[SCAN] retry=%d", g2_ble_scan_retry);
}
uint16_t APP_BleScanRetryGet(void) { return g2_ble_scan_retry; }            /* 0x4B2318 (2.2.10.10 0x4b3e70) */
void APP_BleReconnRetryInc(void) { audio_ble_master_connect_wait++; }       /* 0x4B238C (2.2.10.10 0x4b3eec) */
uint16_t APP_BleReconnRetryGet(void) { return audio_ble_master_connect_wait; } /* 0x4B23A0 (2.2.10.10 0x4b3efc) */
/* 0x4B23B8 (2.2.10.10 0x4b3f14) */
void APP_BleSceneRetryReset(void) {
    if(g2_ble_scene_retry!=0u && ble_storm_note_suppressed_4ad1c0()==0u)
        MASTER_LOG(3u, fn_scene_retry_reset, G2_FW_SINCE(2, 3, 2, 14, 3492u, G2_FW_SINCE(2, 3, 0, 24, 3495u, G2_FW_SINCE(2, 2, 10, 10, 3415u, 3023u))), 0x0c400000u, "[SCENE] retry reset (was %d)", g2_ble_scene_retry);
    g2_ble_scene_retry=0u;
}
void APP_BleSceneRetryInc(void) { g2_ble_scene_retry++; }                 /* 0x4B2420 (2.2.10.10 0x4b3f74) */
uint16_t APP_BleSceneRetryGet(void) { return g2_ble_scene_retry; }         /* 0x4B242C (2.2.10.10 0x4b3f80) */
uint8_t ble_master_conn_id_get_4b21bc(void) { return master_ctx_bytes()[0x55u]; } /* 0x4B21BC (2.2.10.10 0x4b3d18) */

void _reconnDenseTimeoutEvt(void);
void _reconnEnterGuard(void);
#if G2_FW_AT_LEAST(2, 2, 10, 10)
extern uint8_t ble_master_adv_starve_blocks_4b4184(void);  /* 2.2.10.10 0x4b4184 */
extern void APP_MasterAdvStarveEpisodeEnd(const char *why); /* 2.2.10.10 0x4b421c */
static const char by_connected[] = "connected";             /* 2.2.10.10 ROM 0x7b7e5c */
#endif

/* 0x4B2448: dense reconnect for 120 s (fast scan). */
/* 0x4B2448 (2.2.10.10 0x4b4288: ADV-STARVE blocks dense) */
void _reconnEnterDense(void) {
#if G2_FW_AT_LEAST(2, 2, 10, 10)
    if(ble_master_adv_starve_blocks_4b4184()!=0u) { /* 2.2.10.10 0x4b4288 */
        if(ble_storm_note_suppressed_4ad1c0()==0u)
            MASTER_LOG(3u, fn_enter_dense, G2_FW_SINCE(2, 3, 2, 14, 3656u, G2_FW_SINCE(2, 3, 0, 24, 3659u, 3579u)), 0x0c000000u, "[RECONN] dense blocked (adv-starve) -> guard");
        _reconnEnterGuard();
        return;
    }
#endif
    if(g2_reconn_mode!=1u && ble_storm_note_suppressed_4ad1c0()==0u)
        MASTER_LOG(3u, fn_enter_dense, G2_FW_SINCE(2, 3, 2, 14, 3661u, G2_FW_SINCE(2, 3, 0, 24, 3664u, G2_FW_SINCE(2, 2, 10, 10, 3584u, 3034u))), 0x0c400000u, "[RECONN] enter dense (from %d)", g2_reconn_mode);
    g2_reconn_mode=1u;
    ble_scan_duty_set_4ae0f0(0u);
    (void)fw_event_loop_remove_delayed(_reconnDenseTimeoutEvt);
    fw_event_loop_push_delayed(_reconnDenseTimeoutEvt,0u,RECONN_DENSE_TIMEOUT_MS);
}

/* 0x4B24D8: dense -> guard: low-duty scan (started here if not scanning), then let ADV back. */
void _reconnEnterGuard(void) {
    if(ble_storm_note_suppressed_4ad1c0()==0u)
        MASTER_LOG(3u, fn_enter_guard, G2_FW_SINCE(2, 3, 2, 14, 3682u, G2_FW_SINCE(2, 3, 0, 24, 3685u, G2_FW_SINCE(2, 2, 10, 10, 3605u, 3055u))), 0x0c800000u, "[RECONN] dense->guard (low duty %d/%dms)", 60, 1000);
    g2_reconn_mode=2u;
    (void)fw_event_loop_remove_delayed(_reconnDenseTimeoutEvt);
    audio_ble_master_cancel_retry();
    uint8_t *ctx=master_ctx_bytes();
    if(ctx[0x58u]==0u) {
        ble_scan_duty_set_4ae0f0(1u);
        audio_ble_master_mode_slot[0x15u]=0u;
        ctx[0x59u]=1u;
        ctx[0x58u]=1u;
        AppScanStart(audio_ble_master_registration_table[6], audio_ble_master_registration_table[7], 0u);
    }
    (void)APP_BleAdvUnsuppress(BLE_ADV_SUPPRESS_SCAN_WINDOW);
    (void)APP_BleAdvRecover();
}

/* 0x4B2598 (2.2.10.10 0x4b4458: also ends the ADV-STARVE episode unless by=="connected"). */
void _reconnStop(const char *by) {
    uint8_t was=g2_reconn_mode!=0u ? 1u : 0u;
    g2_reconn_mode=0u;
    (void)fw_event_loop_remove_delayed(_reconnDenseTimeoutEvt);
#if G2_FW_AT_LEAST(2, 2, 10, 10)
    if(__builtin_strcmp(by, by_connected)!=0) /* 2.2.10.10 0x4b4478 */
        APP_MasterAdvStarveEpisodeEnd(by);
#endif
    if(was!=0u && ble_storm_note_suppressed_4ad1c0()==0u)
        MASTER_LOG(3u, fn_reconn_stop, G2_FW_SINCE(2, 3, 2, 14, 3727u, G2_FW_SINCE(2, 3, 0, 24, 3730u, G2_FW_SINCE(2, 2, 10, 10, 3650u, 3092u))), 0x0c400000u, "[RECONN] stop -> idle (%s)", by);
    ble_storm_exit_4ad4a8(by);
}

void APP_BleScanRestoreAdvIfNeeded(void);

/* 0x4B2618: in guard mode with no link, open or opening: restart the guard scan; else restore ADV. */
void ble_reconn_guard_or_restore_4b2618(void) {
    if(g2_reconn_mode==2u &&
       (uint8_t)(master_ctx_bytes()[0x55u] | audio_ble_master_open_connection)==0u &&
       audio_ble_ring_link_state!=1u && audio_ble_ring_link_state!=5u)
        _reconnEnterGuard();
    else
        APP_BleScanRestoreAdvIfNeeded();
}

/* 0x4B2664: dense window over: post 0xc1 (param 0xfe) to the master handler; re-arm 1 s if no buffer. */
void _reconnDenseTimeoutEvt(void) {
    if(audio_ble_master_context!=NULL) {
        g2_even_master_msg_t *msg=(g2_even_master_msg_t *)WsfMsgAlloc(12u);
        if(msg!=NULL) {
            msg->event=EVEN_MASTER_RECONN_DENSE_TIMEOUT_EVT;
            msg->param=0xfeu;
            WsfMsgSend(audio_ble_master_context->handler_id,msg);
            return;
        }
    }
    if(ble_storm_note_suppressed_4ad1c0()==0u)
        MASTER_LOG(2u, fn_dense_timeout, G2_FW_SINCE(2, 3, 2, 14, 3762u, G2_FW_SINCE(2, 3, 0, 24, 3765u, G2_FW_SINCE(2, 2, 10, 10, 3685u, 3127u))), 0x08000000u, "[RECONN] dense timeout msg alloc failed, re-arm 1s");
    (void)fw_event_loop_remove_delayed(_reconnDenseTimeoutEvt);
    fw_event_loop_push_delayed(_reconnDenseTimeoutEvt,0u,1000u);
}

/* 0x4B28B4: with no phone link and the central idle (not scanning outside guard, nothing opening),
 * lift the scan_window ADV suppress and recover ADV. */
void APP_BleScanRestoreAdvIfNeeded(void) {
    if(audio_ble_profile_get_connection_state()!=0u) return;
    uint8_t *ctx=master_ctx_bytes();
    if((ctx[0x58u]!=0u && g2_reconn_mode!=2u) || audio_ble_master_open_connection!=0u ||
       audio_ble_ring_link_state==1u || audio_ble_ring_link_state==5u) {
        MASTER_LOG(4u, fn_restore_adv, G2_FW_SINCE(2, 3, 2, 14, 3908u, G2_FW_SINCE(2, 3, 0, 24, 3887u, G2_FW_SINCE(2, 2, 10, 10, 3804u, 3246u))), 0x10800000u, "[LE] restore skip (central busy: scan=%d, link=%s)",
                   ctx[0x58u], _ringLinkStateName(audio_ble_ring_link_state));
        return;
    }
    (void)APP_BleAdvUnsuppress(BLE_ADV_SUPPRESS_SCAN_WINDOW);
    if(ble_storm_note_suppressed_4ad1c0()==0u)
        MASTER_LOG(3u, fn_restore_adv, G2_FW_SINCE(2, 3, 2, 14, 3912u, G2_FW_SINCE(2, 3, 0, 24, 3891u, G2_FW_SINCE(2, 2, 10, 10, 3808u, 3250u))), 0x0c000000u, "[LE] scan->adv restore");
    (void)APP_BleAdvRecover();
}
/* 0x4B26F8: load the stored ring MAC (hand record +12) as the connect target "EVEN R1";
 * 0 when no ring MAC is stored (all 0xff). The 14-byte name copy includes the ROM bytes after
 * the NUL, as in APP_MasterTryReconnectRingByScene. */
extern uint8_t *audio_setting_unit_record_get_466010(void);  /* 922 0x48662c */
extern void *audio_queue_copy_bytes(void *dst, const void *src, uint32_t len); /* 922 0x439be4 */
extern void APP_MasterSetTargetAddrName(const uint8_t *address, const char *name, uint8_t name_length); /* 922 0x4b1e5c */
static const char ring_target_name_seed[14] = {'E','V','E','N',' ','R','1','\0','r','i','n','g','M','a'}; /* ROM 0x7b6908 */
uint8_t ble_reconn_load_ring_target_4b26f8(void) {
    uint8_t mac[6];
    char name[15];
    (void)audio_queue_copy_bytes(mac, audio_setting_unit_record_get_466010() + 12u, 6u);
    if(mac[5]==0xffu && mac[4]==0xffu && mac[3]==0xffu && mac[2]==0xffu && mac[1]==0xffu && mac[0]==0xffu)
        return 0u;
    (void)audio_queue_copy_bytes(name, ring_target_name_seed, 14u);
    name[14]='\0';
    APP_MasterSetTargetAddrName(mac, name, 15u);
    return 1u;
}

/* 0x4B2774: post a reconnect kick (0xc1, reason 0 wear .. 4 wakeup) when this side owns the ring and
 * no ring link is up. */
extern uint32_t audio_uart_ring_active(void);                /* 922 0x4b2fec */
int32_t ble_reconn_kick_post_4b2774(uint8_t reason) {
    if(reason>=5u) return -2;
    if(audio_ble_master_context==NULL || audio_uart_ring_active()==0u) return -1;
    if(audio_ble_master_context->conn_id!=0u) return -1;
    g2_even_master_msg_t *msg=(g2_even_master_msg_t *)WsfMsgAlloc(12u);
    if(msg==NULL) return -3;
    msg->event=EVEN_MASTER_RECONN_DENSE_TIMEOUT_EVT;
    msg->param=reason;
    WsfMsgSend(audio_ble_master_context->handler_id,msg);
    return 0;
}

/* 922 _masterProcMsg case 0xc1 (0x4b0d50): dense timeout (param 0xfe) or reconnect kick. */
extern uint8_t auth_mode_set(uint8_t mode);                  /* 922 0x4b1fb8 */
extern void central_schedule_master_connect_004a2618(uint32_t delay_ms, uint8_t from_retry); /* 922 0x4b2c60 */
extern void AppScanStop(void);                               /* 922 0x51793a */
static const char fn_master_proc_msg[] = "_masterProcMsg";   /* ROM 0x7ae5f4 */
static const char *const reconn_kick_reason_name[5] = {"wear", "box", "key", "touch", "wakeup"}; /* ROM 0x7a6eec */
static const char *reconn_kick_name(uint16_t reason) { return reason<5u ? reconn_kick_reason_name[reason] : "unknown"; }
void ble_master_reconn_evt_c1(uint16_t param) {
    uint8_t *ctx=master_ctx_bytes();
    if(param==0xfeu) {
        if(ctx[0x55u]!=0u || (g2_reconn_mode!=1u && g2_reconn_mode!=2u)) return;
        if(audio_ble_master_open_connection!=0u || audio_ble_ring_link_state==1u || audio_ble_ring_link_state==5u) {
            (void)fw_event_loop_remove_delayed(_reconnDenseTimeoutEvt);
            fw_event_loop_push_delayed(_reconnDenseTimeoutEvt,0u,2000u);
            return;
        }
        _reconnEnterGuard();
        return;
    }
    if(audio_uart_ring_active()==0u || ctx[0x55u]!=0u) return;
    if(g2_reconn_mode==1u) {
        MASTER_LOG(4u, fn_master_proc_msg, G2_FW_SINCE(2, 3, 2, 14, 2892u, G2_FW_SINCE(2, 3, 0, 24, 2897u, G2_FW_SINCE(2, 2, 10, 10, 2835u, 2458u))), 0x10400000u, "[RECONN] kick ignored (already dense), reason=%s",
                   reconn_kick_name(param));
        return;
    }
    if(ble_storm_note_suppressed_4ad1c0()==0u)
        MASTER_LOG(3u, fn_master_proc_msg, G2_FW_SINCE(2, 3, 2, 14, 2898u, G2_FW_SINCE(2, 3, 0, 24, 2903u, G2_FW_SINCE(2, 2, 10, 10, 2841u, 2464u))), 0x0c400000u, "[RECONN] event reset->dense reason=%s",
                   reconn_kick_name(param));
    if(g2_reconn_mode==2u && ctx[0x58u]!=0u) {
        ctx[0x59u]=0u;
        AppScanStop();
    }
    _reconnEnterDense();
    if(audio_ble_ring_link_state==0u && ble_reconn_load_ring_target_4b26f8()!=0u) {
        (void)auth_mode_set(1u);
        central_schedule_master_connect_004a2618(500u, 0u);
    }
}
/* Ring connection-parameter (CPARAM) unit, 922 only. Cells: in-flight 0x20004d7d (.data 0xff, confirmed by
 * lz77init), queued 0x20004d7e (.data 0xff), current 0x200772fb (.bss). Desired 0 = track, 1 = idle. */
typedef struct {
    uint16_t conn_interval_min, conn_interval_max, conn_latency, sup_timeout, min_ce_len, max_ce_len;
} g2_ring_conn_spec_t;
extern void DmConnUpdate(uint8_t conn_id, g2_ring_conn_spec_t *spec);   /* 922 0x4cb218 */
extern uint8_t wear_detect_sensor_state_get_502dae(void);              /* 922 0x51715e */
extern int32_t APP_BleFastBudgetAcquire(uint8_t link);                 /* 922 0x47a382 */
uint8_t g2_ring_cparam_inflight = 0xffu;                               /* 922 0x20004d7d */
uint8_t g2_ring_cparam_queued = 0xffu;                                 /* 922 0x20004d7e */
uint8_t g2_ring_cparam_current;                                        /* 922 0x200772fb */
#if G2_FW_AT_LEAST(2, 3, 0, 24)
static uint8_t g2_ring_cparam_wear_state;      /* 2.3.0.24 RAM 0x200783d9: last wear-hook state, 1 unworn / 2 worn */
static uint32_t g2_ring_link_open_tick;        /* 2.3.0.24 RAM 0x2007759c: tick of the last ring DM_CONN_OPEN_IND */
#endif
static g2_ring_conn_spec_t ring_cparam_track = {0x10u, 0x18u, 2u, 600u, 0u, 0xffffu}; /* 922 0x7b3da0 */
static g2_ring_conn_spec_t ring_cparam_idle  = {0x48u, 0x54u, 4u, 600u, 0u, 0xffffu}; /* 922 0x7b3dac */

/* 0x4B2800: post 0xc0 with desired 0/1 (else -2); -1 without ctx or ring conn; -3 on alloc failure. */
int32_t ble_ring_cparam_post_4b2800(uint8_t desired) {
    if(desired!=0u && desired!=1u) return -2;
    if(audio_ble_master_context==NULL || audio_ble_master_context->conn_id==0u) return -1;
    g2_even_master_msg_t *msg=(g2_even_master_msg_t *)WsfMsgAlloc(12u);
    if(msg==NULL) return -3;
    msg->event=G2_FW_SINCE(2, 3, 0, 24, 0xc1u, 0xc0u);
    msg->param=desired;
    WsfMsgSend(audio_ble_master_context->handler_id,msg);
    return 0;
}
/* 0x4B27EC: delayed retry callback (argument = desired). */
static void ble_ring_cparam_retry_4b27ec(uint32_t desired) { (void)ble_ring_cparam_post_4b2800((uint8_t)desired); }
/* 0x4B27F6: delayed idle request. */
static void ble_ring_cparam_idle_4b27f6(void) { (void)ble_ring_cparam_post_4b2800(1u); }
/* 0x4B285C: wear-detect hook: 0 -> cancel pending idle, request track now; 1 -> request idle in 30 s. */
void ble_ring_cparam_on_wear_4b285c(uint8_t state) {
    if(state==0u) {
#if G2_FW_AT_LEAST(2, 3, 0, 24)
        g2_ring_cparam_wear_state=2u;
#endif
        (void)fw_event_loop_remove_delayed(ble_ring_cparam_idle_4b27f6);
        (void)ble_ring_cparam_post_4b2800(0u);
    } else if(state==1u) {
#if G2_FW_AT_LEAST(2, 3, 0, 24)
        g2_ring_cparam_wear_state=1u;
#endif
        (void)fw_event_loop_remove_delayed(ble_ring_cparam_idle_4b27f6);
        fw_event_loop_push_delayed(ble_ring_cparam_idle_4b27f6,0u,30000u);
    }
}
#if G2_FW_AT_LEAST(2, 3, 0, 24)
/* 2.3.0.24 _masterProcMsg (0x4b18dc) DM_CONN_OPEN_IND, after the CPARAM resets: stamp the link-open tick and, when the
 * ring was last reported unworn, (re)arm the 30 s idle request. */
void ble_ring_cparam_on_conn_open(void) {
    g2_ring_link_open_tick=osKernelGetTickCount();
    if(g2_ring_cparam_wear_state==1u) {
        (void)fw_event_loop_remove_delayed(ble_ring_cparam_idle_4b27f6);
        fw_event_loop_push_delayed(ble_ring_cparam_idle_4b27f6,0u,30000u);
        MASTER_LOG(3u, fn_master_proc_msg, 2206u, 0x0c400000u, "[CPARAM] ring open while unworn, idle timer armed (%dms)", 30000);
    }
}
#endif
/* 922 _masterProcMsg case 0xc0 (0x4b0f40). */
void ble_master_ring_cparam_evt_c0(uint16_t param) {
    uint8_t desired=(uint8_t)param;
    (void)fw_event_loop_remove_delayed((void (*)(void))ble_ring_cparam_retry_4b27ec);
    if(audio_ble_master_context->conn_id==0u) return;
    if(desired==1u && wear_detect_sensor_state_get_502dae()==2u) {
        MASTER_LOG(3u, fn_master_proc_msg, G2_FW_SINCE(2, 3, 0, 24, 2940u, G2_FW_SINCE(2, 2, 10, 10, 2873u, 2490u)), 0x0c000000u, "[CPARAM] ring idle req stale (worn), skip");
        return;
    }
#if G2_FW_AT_LEAST(2, 3, 0, 24)
    /* 2.3.0.24: an idle request within 30 s of the link opening comes from a stale wear timer. */
    if(desired==1u && osKernelGetTickCount()-g2_ring_link_open_tick<30000u) {
        MASTER_LOG(3u, fn_master_proc_msg, G2_FW_SINCE(2, 3, 2, 14, 2950u, 2953u), 0x0c400000u, "[CPARAM] ring idle req from stale timer (link age %ums), skip",
                   osKernelGetTickCount()-g2_ring_link_open_tick);
        return;
    }
#endif
    if(g2_ring_cparam_inflight!=0xffu) {
        g2_ring_cparam_queued=(uint8_t)param;
        MASTER_LOG(3u, fn_master_proc_msg, G2_FW_SINCE(2, 3, 2, 14, 2958u, G2_FW_SINCE(2, 3, 0, 24, 2961u, G2_FW_SINCE(2, 2, 10, 10, 2881u, 2498u))), 0x0c400000u, "[CPARAM] ring update in flight, desired=%s queued",
                   desired==0u ? "track" : "idle");
        return;
    }
    if(desired==g2_ring_cparam_current) {
        g2_ring_cparam_queued=0xffu;
        return;
    }
    if(desired==0u) {
        if(APP_BleFastBudgetAcquire(1u)!=0) {
            (void)fw_event_loop_remove_delayed((void (*)(void))ble_ring_cparam_retry_4b27ec);
            fw_event_loop_push_delayed((void (*)(void))ble_ring_cparam_retry_4b27ec,0u,2000u);
            return;
        }
        DmConnUpdate(audio_ble_master_context->conn_id,&ring_cparam_track);
        g2_ring_cparam_inflight=0u;
        MASTER_LOG(3u, fn_master_proc_msg, G2_FW_SINCE(2, 3, 0, 24, 2977u, G2_FW_SINCE(2, 2, 10, 10, 2897u, 2514u)), 0x0cc00000u, "[CPARAM] ring track %d~%d/lat%d requested", 20, 30, 2);
    } else {
        DmConnUpdate(audio_ble_master_context->conn_id,&ring_cparam_idle);
        g2_ring_cparam_inflight=1u;
        MASTER_LOG(3u, fn_master_proc_msg, G2_FW_SINCE(2, 3, 0, 24, 2982u, G2_FW_SINCE(2, 2, 10, 10, 2902u, 2519u)), 0x0cc00000u, "[CPARAM] ring idle %d~%d/lat%d requested", 90, 105, 4);
    }
}
/* 922 _masterProcMsg case 41 tail (0x4afcca): complete an in-flight ring CPARAM request. Track is reached when
 * interval < 25 (31.25 ms), idle when interval >= 72 (90 ms). Replays the queued request, or retries a missed one,
 * through the 2 s retry timer. */
extern void APP_BleFastBudgetRelease(uint8_t link);                    /* 922 0x47a49a */
void ble_master_ring_cparam_update_done(uint8_t status, uint16_t interval) {
    uint8_t req, next=0xffu, achieved=0u;
    if(g2_ring_cparam_inflight==0xffu) {
#if G2_FW_AT_LEAST(2, 3, 0, 24)
        /* 2.3.0.24: nothing in flight, so the ring (peer) changed the interval itself; follow it in the mode and the
         * fast budget. Intervals between the track and idle limits leave both alone. */
        if(status!=0u) return;
        if(interval<25u) {
            if(g2_ring_cparam_current==0u) return;
            g2_ring_cparam_current=0u;
            if(APP_BleFastBudgetAcquire(1u)!=0)
                MASTER_LOG(2u, fn_master_proc_msg, G2_FW_SINCE(2, 3, 2, 14, 2347u, 2352u), 0x08000000u, "[CPARAM] ring peer-initiated track exceeds budget");
            MASTER_LOG(3u, fn_master_proc_msg, G2_FW_SINCE(2, 3, 2, 14, 2349u, 2354u), 0x0c000000u, "[CPARAM] ring peer conn update reconciled: phys=track");
        } else if(interval>=72u) {
            if(g2_ring_cparam_current==1u) return;
            g2_ring_cparam_current=1u;
            APP_BleFastBudgetRelease(1u);
            MASTER_LOG(3u, fn_master_proc_msg, G2_FW_SINCE(2, 3, 2, 14, 2355u, 2360u), 0x0c000000u, "[CPARAM] ring peer conn update reconciled: phys=idle");
        } else {
            MASTER_LOG(2u, fn_master_proc_msg, G2_FW_SINCE(2, 3, 2, 14, 2359u, 2364u), 0x08400000u, "[CPARAM] ring peer update in gap (intv=%d), mode/budget unchanged", interval);
        }
#endif
        return;
    }
    req=g2_ring_cparam_inflight;
    g2_ring_cparam_inflight=0xffu;
    if(status==0u) achieved = (req==0u) ? (interval<25u) : (interval>=72u);
    if(achieved!=0u) {
        g2_ring_cparam_current=req;
        if(g2_ring_cparam_current==1u) APP_BleFastBudgetRelease(1u);
        MASTER_LOG(3u, fn_master_proc_msg, G2_FW_SINCE(2, 3, 2, 14, 2309u, G2_FW_SINCE(2, 3, 0, 24, 2314u, G2_FW_SINCE(2, 2, 10, 10, 2281u, 1907u))), 0x0c400000u, "[CPARAM] ring %s confirmed", req==0u ? "track" : "idle");
    } else {
        MASTER_LOG(2u, fn_master_proc_msg, G2_FW_SINCE(2, 3, 2, 14, 2314u, G2_FW_SINCE(2, 3, 0, 24, 2319u, G2_FW_SINCE(2, 2, 10, 10, 2286u, 1912u))), 0x08c00000u, "[CPARAM] ring %s update not achieved (status=0x%02x intv=%d)",
                   req==0u ? "track" : "idle", status, interval);
        if(req==0u) APP_BleFastBudgetRelease(1u);
    }
    if(g2_ring_cparam_queued!=0xffu) {
        next=g2_ring_cparam_queued;
        g2_ring_cparam_queued=0xffu;
    } else if(achieved==0u) {
        next=req;
    }
    if(next!=0xffu && next!=g2_ring_cparam_current) {
        (void)fw_event_loop_remove_delayed((void (*)(void))ble_ring_cparam_retry_4b27ec);
        fw_event_loop_push_delayed((void (*)(void))ble_ring_cparam_retry_4b27ec,next,2000u);
    }
}
/* DM_CONN_CLOSE_IND 0x4aff3e..0x4aff66: drop the ring fast budget and forget any CPARAM state/timers. */
void ble_ring_cparam_reset_on_close(void) {
    APP_BleFastBudgetRelease(1u);
    g2_ring_cparam_current=0u;
    g2_ring_cparam_inflight=0xffu;
    g2_ring_cparam_queued=0xffu;
    (void)fw_event_loop_remove_delayed(ble_ring_cparam_idle_4b27f6);
    (void)fw_event_loop_remove_delayed((void (*)(void))ble_ring_cparam_retry_4b27ec);
}

/* Ring touch unit (app_ble_central.c _ringTouch*, 922 0x4ad61c..0x4ade0c): after the ring link encrypts or
 * reconnects, the glasses status is sent to the ring and the ring must ack it (notification 0x89 0x01,
 * _bleRingReceiveData). Without an ack the status is resent 3 times at 2.5 s, then the ring link is closed
 * (up to 3 drop rounds per target, close retried 3 times), then it falls back to a 60 s resend ("nagging").
 * State: active 0x2007730a, state[0] closing 0x2007730b, [1] nagging 0x2007730c, [2] resends 0x2007730d,
 * [3] close tries 0x2007730e, [4] armed connId 0x2007730f; WSF timer 0x20075f24 (event 0xc9).
 * 2.2.10.10: the same unit moved to 0x4aeb20..0x4af348 (reset 0x4aeb20), state 0x2007737f..0x20077384, timer
 * 0x20075f4c; only log lines changed. */
uint8_t g2_ring_touch_timer[16] __attribute__((aligned(4))); /* RAM 0x20075f24 wsfTimer_t */
uint8_t g2_ring_touch_active;                                /* RAM 0x2007730a */
uint8_t g2_ring_touch_state[5];                              /* RAM 0x2007730b..0x2007730f */
void ble_ring_touch_reset_4ad61c(void) {
    if(g2_ring_touch_active==0u) return;
    WsfTimerStop(g2_ring_touch_timer);
    g2_ring_touch_active=0u;
    g2_ring_touch_state[0]=0u;
    g2_ring_touch_state[1]=0u;
    g2_ring_touch_state[2]=0u;
    g2_ring_touch_state[3]=0u;
    g2_ring_touch_state[4]=0u;
}

#define RING_TOUCH_TIMEOUT_MS 2500u
#define RING_TOUCH_RETRY_MAX  3u
#define RING_TOUCH_NAG_S      60u
#define RING_TOUCH_TICK_EVT   G2_FW_SINCE(2, 3, 0, 24, 0xcau, 0xc9u)
#define RING_TOUCH_ARM_EVT    G2_FW_SINCE(2, 3, 0, 24, 0xc9u, 0xc8u)
#define touch_closing    g2_ring_touch_state[0]
#define touch_nagging    g2_ring_touch_state[1]
#define touch_resends    g2_ring_touch_state[2]
#define touch_close_try  g2_ring_touch_state[3]
#define touch_conn_id    g2_ring_touch_state[4]
extern volatile uint16_t g2_ring_target_generation;                   /* RAM 0x2007727e */
extern uint16_t ble_ring_epoch_4d9dd8(void);                         /* 922 0x4d9dd8 ringCb epoch */
extern int32_t audio_uart_display_housekeep(void);                   /* 922 0x478036 glasses status to ring */
extern void app_conn_close_4bb04a(uint8_t conn_id);                  /* 922 0x4d0132 */
extern void audio_uart_ring_publish_link_ready_4a271e(void);         /* 922 0x4b2dae */
uint16_t g2_ring_touch_epoch;                                         /* RAM 0x2007727c */
uint16_t g2_ring_touch_armed_gen;                                     /* RAM 0x20077280 */
uint16_t g2_ring_touch_seen_gen;                                      /* RAM 0x20077282 */
uint8_t g2_ring_touch_drop_rounds;                                    /* RAM 0x20077310 */
static const char fn_touch_arm[] = "_ringTouchArmOnBleTask";          /* ROM 0x79d670 */
static const char fn_touch_ack[] = "APP_MasterRingTouchAckOnBleTask"; /* ROM 0x785108 */
static const char fn_touch_tick[] = "_ringTouchTick";                 /* ROM 0x7ae584 */
static const char fn_touch_post[] = "APP_MasterRingTouchArm";         /* ROM 0x79d688 */
static const char fn_publish_evt[] = "APP_MasterPublishRingLinkReadyEvt"; /* ROM 0x778b3c */

/* 0x4AD664 (2.2.10.10 0x4aeb68) (event 0xc8, and directly from DM_SEC_ENCRYPT_IND via 0x4ade00). */
void _ringTouchArmOnBleTask(void) {
    if(audio_ble_master_context==NULL || audio_ble_master_context->conn_id==0u || audio_ble_ring_link_state!=2u) {
        MASTER_LOG(3u, fn_touch_arm, G2_FW_SINCE(2, 3, 2, 14, 842u, G2_FW_SINCE(2, 3, 0, 24, 843u, G2_FW_SINCE(2, 2, 10, 10, 824u, 709u))), 0x0c400000u, "[Ring Touch] arm skipped (stale): state=%s",
                   _ringLinkStateName(audio_ble_ring_link_state));
        return;
    }
    g2_ring_touch_timer[12]=audio_ble_master_context->handler_id;
    g2_ring_touch_timer[10]=RING_TOUCH_TICK_EVT;
    if(g2_ring_touch_active!=0u) {
        if(touch_closing!=0u) return;
        WsfTimerStop(g2_ring_touch_timer);
    }
    touch_resends=0u;
    touch_close_try=0u;
    touch_conn_id=audio_ble_master_context->conn_id;
    g2_ring_touch_epoch=ble_ring_epoch_4d9dd8();
    if(g2_ring_touch_seen_gen!=g2_ring_target_generation) {
        g2_ring_touch_seen_gen=g2_ring_target_generation;
        g2_ring_touch_drop_rounds=0u;
        MASTER_LOG(3u, fn_touch_arm, G2_FW_SINCE(2, 3, 2, 14, 868u, G2_FW_SINCE(2, 3, 0, 24, 869u, G2_FW_SINCE(2, 2, 10, 10, 850u, 735u))), 0x0c000000u, "[Ring Touch] target changed, drop rounds reset");
    }
    g2_ring_touch_armed_gen=g2_ring_target_generation;
    g2_ring_touch_active=1u;
    WsfTimerStartMs(g2_ring_touch_timer,RING_TOUCH_TIMEOUT_MS);
    MASTER_LOG(3u, fn_touch_arm, G2_FW_SINCE(2, 3, 2, 14, 875u, G2_FW_SINCE(2, 3, 0, 24, 876u, G2_FW_SINCE(2, 2, 10, 10, 857u, 742u))), 0x0d000000u, "[Ring Touch] armed on connId=%d epoch=%u (timeout=%ums retryMax=%u)",
               touch_conn_id, g2_ring_touch_epoch, RING_TOUCH_TIMEOUT_MS, RING_TOUCH_RETRY_MAX);
}

/* 0x4AD808 (2.2.10.10 0x4aed0a): the ring acked the glasses status (_bleRingReceiveData, notification 0x89 0x01). */
void APP_MasterRingTouchAckOnBleTask(void) {
    if(g2_ring_touch_active==0u) return;
    if(touch_closing!=0u) {
        MASTER_LOG(2u, fn_touch_ack, G2_FW_SINCE(2, 3, 2, 14, 887u, G2_FW_SINCE(2, 3, 0, 24, 888u, G2_FW_SINCE(2, 2, 10, 10, 869u, 754u))), 0x08000000u, "[Ring Touch] ack arrived after close was issued, ignored");
        return;
    }
    MASTER_LOG(3u, fn_touch_ack, G2_FW_SINCE(2, 3, 2, 14, 891u, G2_FW_SINCE(2, 3, 0, 24, 892u, G2_FW_SINCE(2, 2, 10, 10, 873u, 758u))), 0x0c800000u, "[Ring Touch] ack received on connId=%d after %u resend(s)",
               touch_conn_id, touch_resends);
    g2_ring_touch_drop_rounds=0u;
    ble_ring_touch_reset_4ad61c();
}

/* 0x4AD918 (2.2.10.10 0x4aee48; its inner branch target 2.2.10.10 0x4af1c6 = 922 0x4adc96) (timer event 0xc9). */
void _ringTouchTick(void) {
    if(g2_ring_touch_active==0u) return;
    if(g2_ring_touch_armed_gen!=g2_ring_target_generation) {
        MASTER_LOG(3u, fn_touch_tick, G2_FW_SINCE(2, 3, 2, 14, 911u, G2_FW_SINCE(2, 3, 0, 24, 912u, G2_FW_SINCE(2, 2, 10, 10, 893u, 778u))), 0x0c800000u, "[Ring Touch] tick dropped (target changed): armedGen=%u nowGen=%u",
                   g2_ring_touch_armed_gen, g2_ring_target_generation);
        ble_ring_touch_reset_4ad61c();
        return;
    }
    if(g2_ring_touch_epoch!=ble_ring_epoch_4d9dd8()) {
        MASTER_LOG(3u, fn_touch_tick, G2_FW_SINCE(2, 3, 2, 14, 920u, G2_FW_SINCE(2, 3, 0, 24, 921u, G2_FW_SINCE(2, 2, 10, 10, 902u, 787u))), 0x0c800000u, "[Ring Touch] tick dropped (epoch changed): armed=%u now=%u",
                   g2_ring_touch_epoch, ble_ring_epoch_4d9dd8());
        ble_ring_touch_reset_4ad61c();
        return;
    }
    if(audio_ble_master_context==NULL || audio_ble_master_context->conn_id!=touch_conn_id ||
       audio_ble_ring_link_state!=2u) {
        MASTER_LOG(3u, fn_touch_tick, G2_FW_SINCE(2, 3, 2, 14, 933u, G2_FW_SINCE(2, 3, 0, 24, 934u, G2_FW_SINCE(2, 2, 10, 10, 915u, 800u))), 0x0cc00000u, "[Ring Touch] tick dropped (relinked/gone): armed=%d now=%d state=%s",
                   touch_conn_id, audio_ble_master_context!=NULL ? audio_ble_master_context->conn_id : 0u,
                   _ringLinkStateName(audio_ble_ring_link_state));
        ble_ring_touch_reset_4ad61c();
        return;
    }
    if(touch_closing!=0u) {
        if(touch_close_try<RING_TOUCH_RETRY_MAX) {
            touch_close_try++;
            MASTER_LOG(2u, fn_touch_tick, G2_FW_SINCE(2, 3, 2, 14, 950u, G2_FW_SINCE(2, 3, 0, 24, 951u, G2_FW_SINCE(2, 2, 10, 10, 932u, 817u))), 0x08c00000u, "[Ring Touch] close not effective, retry %u/%u on connId=%d",
                       touch_close_try, RING_TOUCH_RETRY_MAX, touch_conn_id);
            app_conn_close_4bb04a(touch_conn_id);
            WsfTimerStartMs(g2_ring_touch_timer,RING_TOUCH_TIMEOUT_MS);
            return;
        }
        MASTER_LOG(1u, fn_touch_tick, G2_FW_SINCE(2, 3, 2, 14, 957u, G2_FW_SINCE(2, 3, 0, 24, 958u, G2_FW_SINCE(2, 2, 10, 10, 939u, 824u))), 0x04c00000u,
                   "[Ring Touch] close ineffective after %u tries on connId=%d, fall back to %us nagging",
                   RING_TOUCH_RETRY_MAX, touch_conn_id, RING_TOUCH_NAG_S);
        touch_closing=0u;
        touch_nagging=1u;
    }
    if(touch_nagging!=0u) {
        (void)audio_uart_display_housekeep();
        WsfTimerStartMs(g2_ring_touch_timer,RING_TOUCH_NAG_S*1000u);
        return;
    }
    if(touch_resends<RING_TOUCH_RETRY_MAX) {
        if(audio_uart_display_housekeep()==0) {
            touch_resends++;
            MASTER_LOG(2u, fn_touch_tick, G2_FW_SINCE(2, 3, 2, 14, 980u, G2_FW_SINCE(2, 3, 0, 24, 981u, G2_FW_SINCE(2, 2, 10, 10, 962u, 847u))), 0x08800000u, "[Ring Touch] no ack, resend glasses status %u/%u",
                       touch_resends, RING_TOUCH_RETRY_MAX);
        } else {
            MASTER_LOG(2u, fn_touch_tick, G2_FW_SINCE(2, 3, 2, 14, 982u, G2_FW_SINCE(2, 3, 0, 24, 983u, G2_FW_SINCE(2, 2, 10, 10, 964u, 849u))), 0x08000000u, "[Ring Touch] resend post to ring task failed, not counted");
        }
        WsfTimerStartMs(g2_ring_touch_timer,RING_TOUCH_TIMEOUT_MS);
        return;
    }
    ble_diag_gatt_stall(2u); /* 0x4adc86 */
    (void)compress_log_flush_kick_43d2ca();
    if(g2_ring_touch_drop_rounds>=RING_TOUCH_RETRY_MAX) {
        touch_nagging=1u;
        MASTER_LOG(1u, fn_touch_tick, G2_FW_SINCE(2, 3, 2, 14, 1007u, G2_FW_SINCE(2, 3, 0, 24, 1008u, G2_FW_SINCE(2, 2, 10, 10, 989u, 874u))), 0x04c00000u,
                   "[Ring Touch] drop limit (%u) reached \xe2\x80\x94 stop closing, fall back to %us nagging on connId=%d",
                   RING_TOUCH_RETRY_MAX, RING_TOUCH_NAG_S, touch_conn_id);
        (void)audio_uart_display_housekeep();
        WsfTimerStartMs(g2_ring_touch_timer,RING_TOUCH_NAG_S*1000u);
        return;
    }
    g2_ring_touch_drop_rounds++;
    MASTER_LOG(1u, fn_touch_tick, G2_FW_SINCE(2, 3, 2, 14, 1016u, G2_FW_SINCE(2, 3, 0, 24, 1017u, G2_FW_SINCE(2, 2, 10, 10, 998u, 883u))), 0x05000000u,
               "[Ring Touch] no ack after %u resends, closing ring link connId=%d (drop round %u/%u)",
               RING_TOUCH_RETRY_MAX, touch_conn_id, g2_ring_touch_drop_rounds, RING_TOUCH_RETRY_MAX);
    touch_closing=1u;
    touch_close_try=1u;
    app_conn_close_4bb04a(touch_conn_id);
    WsfTimerStartMs(g2_ring_touch_timer,RING_TOUCH_TIMEOUT_MS);
}

/* 0x4ADD94 (2.2.10.10 0x4af2c4): from the ring task (after the glasses status is sent): post event 0xc8 to the master. */
void APP_MasterRingTouchArm(void) {
    if(audio_ble_master_context==NULL) return;
    uint8_t *msg=(uint8_t *)WsfMsgAlloc(12u);
    if(msg!=NULL) {
        msg[2]=RING_TOUCH_ARM_EVT;
        WsfMsgSend(audio_ble_master_context->handler_id,msg);
        return;
    }
    MASTER_LOG(2u, fn_touch_post, G2_FW_SINCE(2, 3, 2, 14, 1039u, G2_FW_SINCE(2, 3, 0, 24, 1040u, G2_FW_SINCE(2, 2, 10, 10, 1021u, 906u))), 0x08000000u,
               "[Ring Touch] arm post dropped (wsf msg alloc), encrypt-side arm still applies");
}

/* 0x4ADE00 (2.2.10.10 0x4af332): DM_SEC_ENCRYPT_IND (master role) arms on the BLE task directly. */
void APP_MasterRingTouchArmOnEncrypt(void) {
    _ringTouchArmOnBleTask();
}

/* 0x4ADE08 (2.2.10.10 0x4af33a) */
uint8_t ble_ring_touch_active_4ade08(void) {
    return g2_ring_touch_active;
}

/* 0x4B2F10 (ring task timer, 3 s after service discovery / pairing): warn when the glasses-status ack has not
 * arrived yet, then publish the link (0x4b2dae). */
/* 2.3.0.24 0x4b57e8 (FUN_004b2f10): only the app_ble_central.c log lines move. */
void APP_MasterPublishRingLinkReadyEvt(void) {
    if(ble_ring_touch_active_4ade08()!=0u) {
        MASTER_LOG(1u, fn_publish_evt, G2_FW_SINCE(2, 3, 2, 14, 4067u, G2_FW_SINCE(2, 3, 0, 24, 4046u, G2_FW_SINCE(2, 2, 10, 10, 3963u, 3399u))), 0x04000000u,
                   "[Ring Connection] publish WITHOUT glasses-status ack: touch may be dead on this link");
        (void)compress_log_flush_kick_43d2ca();
    }
    audio_uart_ring_publish_link_ready_4a271e();
}

/* Ring switch handoff record, written by the old owner in APP_MasterOnDominantHandChangedEx
 * (ble_master_hand_changed_4a2948.c): pending 0x20077304, txId 0x2007727a, ring id 0x200762e8. */
extern void vPortEnterCritical(void);                                  /* 922 0x443ce0 */
extern void vPortExitCritical(void);                                   /* 922 0x443cf8 */
volatile uint8_t g2_switch_pending;                                    /* RAM 0x20077304 */
volatile uint16_t g2_switch_tx_id;                                     /* RAM 0x2007727a */
uint8_t g2_switch_ring_id[6];                                          /* RAM 0x200762e8 */
/* 0x4aff2e: any close other than a switch close drops the pending handoff. */
void ble_switch_pending_clear_on_close(void) {
    vPortEnterCritical();
    g2_switch_pending=0u;
    vPortExitCritical();
}
/* 0x4b0278: switch close takes the handoff txId and ring id for the disc receipt. */
uint16_t ble_switch_take_receipt(uint8_t ring_id[6]) {
    vPortEnterCritical();
    uint16_t tx_id=g2_switch_tx_id;
    (void)audio_queue_copy_bytes(ring_id,g2_switch_ring_id,6u);
    g2_switch_pending=0u;
    vPortExitCritical();
    return tx_id;
}
/* 922 APP_MasterSetTargetAddrName 0x4b1e6c..0x4b1ecc: under the critical section, a changed address ends any
 * connect storm and bumps the target generation 0x2007727e (read by the ring touch unit); the storm summary is
 * printed after the lock with by="target-change". */
extern uint8_t audio_ble_master_target_address[6];
volatile uint16_t g2_ring_target_generation;                          /* RAM 0x2007727e */
#if G2_FW_AT_LEAST(2, 2, 10, 10)
extern volatile uint8_t ble_master_adv_starve_episode_20077386;       /* 2.2.10.10 RAM 0x20077386 */
#endif
static const char by_target_change[] = "target-change";               /* ROM 0x7ae614 */
void ble_master_target_addr_store_922(const uint8_t *address) {
    g2_ble_storm_922_t st;
    uint8_t was=0u, changed;
    vPortEnterCritical();
    changed = __builtin_memcmp(audio_ble_master_target_address,address,6u)!=0 ? 1u : 0u;
    (void)audio_queue_copy_bytes(audio_ble_master_target_address,address,6u);
    if(changed!=0u) {
        was=ble_storm_take_4ad3e6(&st);
        g2_ring_target_generation++;
#if G2_FW_AT_LEAST(2, 2, 10, 10)
        ble_master_adv_starve_episode_20077386++; /* 2.2.10.10 0x4b3a08: a new target starts a new episode */
#endif
    }
    vPortExitCritical();
    if(was!=0u) _stormEmitExit(&st,by_target_change);
}

/* 922 0x4B1C7C (APP_MasterOnPeerRingUnpairReq, UX peer id 9 on the master arm): queue
 * EVEN_MASTER 0xc7 with the 6-byte ring id copied into the message (+12), status = flag. */
static const char fn_peer_unpair_req[] = "APP_MasterOnPeerRingUnpairReq";  /* ROM 0x785348 */
/* 2.3.0.24 0x4b41d0 (APP_MasterOnPeerRingUnpairReq): line 3275, event 0xc8 */
void APP_MasterOnPeerRingUnpairReq(const uint8_t *ring_id, uint8_t flag) {
    uint8_t *msg;
    if(ring_id==NULL) return;
    msg=(uint8_t *)WsfMsgAlloc(18u);
    if(msg==NULL) {
        MASTER_LOG(1u, fn_peer_unpair_req, G2_FW_SINCE(2, 3, 2, 14, 3272u, G2_FW_SINCE(2, 3, 0, 24, 3275u, G2_FW_SINCE(2, 2, 10, 10, 3195u, 2808u))), 0x04000000u, "[RingUnpair] peer req: WsfMsgAlloc failed, dropped");
        return;
    }
    msg[2]=G2_FW_SINCE(2, 3, 0, 24, 0xc8u, 0xc7u);
    *(uint16_t *)(void *)msg=0u;
    msg[3]=flag!=0u?1u:0u;
    *(uint8_t **)(void *)(msg+4)=msg+12;
    *(uint16_t *)(void *)(msg+8)=6u;
    (void)audio_queue_copy_bytes(msg+12,ring_id,6u);
    WsfMsgSend(audio_ble_master_context->handler_id, msg);
}
#endif
