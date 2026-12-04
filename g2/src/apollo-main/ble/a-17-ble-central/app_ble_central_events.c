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

void APP_MasterUnpairDevEvent(const void *device)
{
    MASTER_LOG(4u, fn_unpair_dev, G2_FW_SINCE(2, 2, 7, 14, 0x4f7u, 0x455u), 0x10400000u, "state = 0x%x", device);
    g2_even_master_msg_t *msg = (g2_even_master_msg_t *)WsfMsgAlloc(sizeof *msg);
    if (msg != NULL) {
        msg->event = EVEN_MASTER_UNPAIR_DEV_EVT;
        msg->param = audio_ble_master_context->conn_id;
        msg->addr = device;
        WsfMsgSend(audio_ble_master_context->handler_id, msg);
    }
}

/* Unpair: disconnect the given master link locally with the unpair flag set. */
void APP_MasterUnpairConnIdEvent(uint8_t conn_id)
{
    g2_even_master_msg_t *msg;
    if (conn_id != 0u && (msg = (g2_even_master_msg_t *)WsfMsgAlloc(sizeof *msg)) != NULL) {
        MASTER_LOG(3u, fn_unpair_conn, G2_FW_SINCE(2, 2, 9, 22, 2843u, G2_FW_SINCE(2, 2, 7, 14, 0x50cu, 0x46au)), 0x0c400000u, "APP_MasterUnpairConnIdEvent: connId=%d", conn_id);
        msg->event = EVEN_MASTER_DISCONNECT_EVT;
        msg->param = conn_id;
        msg->value = DISC_FLAGS_UNPAIR_LOCAL;
        WsfMsgSend(audio_ble_master_context->handler_id, msg);
    }
}

void APP_MasterScanEvent(uint8_t state)
{
    MASTER_LOG(4u, fn_scan, G2_FW_SINCE(2, 2, 7, 14, 0x53au, 0x498u), 0x10400000u, "state = 0x%x", state);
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

void APP_MasterCancelRingConnectRetry(uint8_t disconnect_if_connected)
{
    MASTER_LOG(3u, fn_cancel, G2_FW_SINCE(2, 2, 7, 14, 0x694u, 0x5e7u), 0x0d000000u,
               "APP_MasterCancelRingConnectRetry: disconnectIfConnected=%d, retryCnt=%d, MConnId=%d state=%s",
               disconnect_if_connected, audio_ble_master_connect_wait, audio_ble_master_context->conn_id,
               _ringLinkStateName(audio_ble_ring_link_state));
    (void)fw_event_loop_remove_delayed((void (*)(void))APP_MasterConnectEvent);
    (void)fw_event_loop_remove_delayed(APP_MasterSysStartTryConnectRing);
    APP_MasterResetRetryConnectCnt();
    APP_MasterClearRingConnectFailureNotifyAfterRetry();
    APP_MasterResetSceneConnectPending();
    if (disconnect_if_connected != 0u && audio_ble_master_context != NULL &&
        audio_ble_master_context->conn_id != 0u) {
        MASTER_LOG(3u, fn_cancel, G2_FW_SINCE(2, 2, 7, 14, 0x69bu, 0x5eeu), 0x0c000000u, "APP_MasterCancelRingConnectRetry: disconnect local ring");
        (void)auth_mode_set(0u);
        fw_event_loop_push_delayed((void (*)(void))APP_MasterConnectEvent, DISC_FLAGS_LOCAL, 0u);
    }
}

#if G2_FW_AT_LEAST(2, 2, 7, 14)
enum { EVEN_MASTER_READ_RSSI_EVT = 0xb3 };
/* 2.2.7.14 0x4a3d80: periodic RSSI read on the master link (armed 5 s after
 * DM_CONN_OPEN_IND, then every 10 s from EVEN_MASTER_READ_RSSI_EVT). */
void APP_MasterReadRssiEvent(void)
{
    MASTER_LOG(4u, fn_read_rssi, 1352u, 0x10000000u, "APP_MasterReadRssiEvent triggered");
    g2_even_master_msg_t *msg = (g2_even_master_msg_t *)WsfMsgAlloc(sizeof *msg);
    if (msg != NULL) {
        msg->event = EVEN_MASTER_READ_RSSI_EVT;
        msg->param = audio_ble_master_context->conn_id;
        msg->value = 0u;
        WsfMsgSend(audio_ble_master_context->handler_id, msg);
    }
}
#endif

#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* 2.2.9.22 connect-failure STORM suppression state (added span 0x4AD1C0, RAM 0x20075790, 40 B).
 * While a storm is active the master code counts suppressed logs instead of printing them, keeps
 * up to four distinct failure reasons with counts, and prints one summary when it ends. */
typedef struct {
    uint8_t active;        /* +0 */
    uint8_t pad1[3];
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
    uint32_t pad36;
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

/* 2.2.9.22 0x4AD1EE: public wrapper (box detect, server discovery, master message paths). */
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
    msg[2]=0xc5u;
    WsfMsgSend(audio_ble_master_context->handler_id,msg);
}
#endif
