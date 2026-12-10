/* Native _ringLinkStateName 0x49f828 and _SetRingLinkState 0x49f870. */
#include <stdint.h>
#include "../../include/g2_fw_version.h"
#include "ble_ring_link_reason.h"
extern volatile uint8_t audio_ble_ring_link_state; /* RAM 0x20074f85 */
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);
static const char module[]="ble.master";
static const char source[]=G2_STOCK_ROOT "\\platform\\ble\\app_ble_central.c";
static const char function[]="_SetRingLinkState";
#if !G2_FW_AT_LEAST(2, 2, 9, 22)
static const char no_reason[]="";
#endif
/* Stock 0x49F828 (_ringLinkStateName) */
const char *audio_ble_ring_link_state_name(uint8_t state) {
    switch(state) {
    case 0u:return "IDLE";
    case 1u:return "OPENING";
    case 2u:return "CONNECTED";
    case 3u:return "LOCAL_DISCONNECTING";
    case 4u:return "SWITCH_DISCONNECTING";
    case 5u:return "CANCELLING";
    case 6u:return "UNPAIRING";
    default:return "?";
    }
}
#if G2_FW_AT_LEAST(2, 2, 9, 22)
extern uint8_t ble_storm_note_suppressed_4ad1c0(void); /* 2.2.9.22 0x4ad1c0 */
/* 2.2.9.22 RAM 0x200772f7: EVEN_MASTER_CONNECT_CANCEL_EVT intent; cleared on DM_CONN_CLOSE_IND. */
volatile uint8_t ble_master_cancel_intent_922;
#if G2_FW_AT_LEAST(2, 2, 10, 10)
extern void ble_master_cancel_guard_on_state_4ae574(uint8_t old_state, uint8_t new_state); /* 2.2.10.10 0x4ae574 */
#endif
static const char unknown_name[]="?"; /* ROM 0x4ad300 */
static const char *const reason_names[RING_LINK_REASON_COUNT]={ /* ROM 0x71eb9c */
    "connect-open","connect-open-fail","conn-open-ind","unpair-close","local-disconnect-close",
    "switch-disconnect-close","cancel-close","abnormal-close","evt-unpair","evt-by-local",
    "evt-connect-cancel","handler-init","dominant-disconnect","dominant-idle",
    "unpair-cleanup-disc","unpair-cleanup-idle","retarget-close",
#if G2_FW_AT_LEAST(2, 2, 10, 10)
    "cancel-guard-tmo",
#endif
};
/* 2.2.9.22 0x4AD080 (_ringLinkReasonName) */
static const char *ring_link_reason_name(uint8_t reason) {
    if(reason<RING_LINK_REASON_COUNT && reason_names[reason]!=0) return reason_names[reason];
    return unknown_name;
}
/* 2.2.9.22 0x4AD0A4 (_SetRingLinkState): a reason code instead of a string; entering IDLE or
 * OPENING (or CANCELLING with no cancel intent) during a connect-failure storm is silent. */
void audio_ble_set_ring_link_state(uint8_t next,uint8_t reason) {
    if(next==audio_ble_ring_link_state) {
        if(audio_log_flags()&2u)
            audio_log_extended(4u,module,source,function,G2_FW_SINCE(2, 3, 2, 14, 391u, G2_FW_SINCE(2, 3, 0, 24, 392u, G2_FW_SINCE(2, 2, 10, 10, 373u, 282u))),"[RingLink] stay %s reason=%s",
                audio_ble_ring_link_state_name(next),ring_link_reason_name(reason));
        if((audio_log_flags()&1u)||(audio_log_flags()&4u))
            (void)compressed_log_output(0x10800000u,
                "[ble.master][RingLink] stay %s reason=%s",
                "[ble.master][RingLink] stay %s reason=%s",
                audio_ble_ring_link_state_name(next),ring_link_reason_name(reason));
        return;
    }
#if G2_FW_AT_LEAST(2, 2, 10, 10)
    ble_master_cancel_guard_on_state_4ae574(audio_ble_ring_link_state,next); /* 2.2.10.10 0x4ae62a */
#endif
    if((next==1u||next==0u||(next==5u&&ble_master_cancel_intent_922==0u))
       && ble_storm_note_suppressed_4ad1c0()!=0u) {
        audio_ble_ring_link_state=next;
        return;
    }
    if(audio_log_flags()&2u)
        audio_log_extended(3u,module,source,function,G2_FW_SINCE(2, 3, 2, 14, 422u, G2_FW_SINCE(2, 3, 0, 24, 423u, G2_FW_SINCE(2, 2, 10, 10, 404u, 312u))),"[RingLink] %u -> %u reason=%u",
            (uint32_t)audio_ble_ring_link_state,(uint32_t)next,(uint32_t)reason);
    if((audio_log_flags()&1u)||(audio_log_flags()&4u))
        (void)compressed_log_output(0x0cc00000u,
            "[ble.master][RingLink] %u -> %u reason=%u",
            "[ble.master][RingLink] %u -> %u reason=%u",
            (uint32_t)audio_ble_ring_link_state,(uint32_t)next,(uint32_t)reason);
    audio_ble_ring_link_state=next;
}
#else
/* Stock 0x49F870 (_SetRingLinkState) */
void audio_ble_set_ring_link_state(uint8_t next,const char *reason) {
    uint8_t previous=audio_ble_ring_link_state;
    if(next==previous) {
        if(audio_log_flags()&2u)
            audio_log_extended(4u,module,source,function,G2_FW_SINCE(2, 2, 7, 14, 0xa9u, 0x9cu),
                "[RingLink] stay %s reason=\"%s\"",
                audio_ble_ring_link_state_name(next),reason?reason:no_reason);
        if((audio_log_flags()&1u)||(audio_log_flags()&4u))
            (void)compressed_log_output(0x10800000u,
                "[ble.master][RingLink] stay %s reason=\"%s\"",
                "[ble.master][RingLink] stay %s reason=\"%s\"",
                audio_ble_ring_link_state_name(next),reason?reason:no_reason);
    } else {
        if(audio_log_flags()&2u)
            audio_log_extended(3u,module,source,function,G2_FW_SINCE(2, 2, 7, 14, 0xafu, 0xa2u),
                "[RingLink] %s -> %s reason=\"%s\"",
                audio_ble_ring_link_state_name(previous),
                audio_ble_ring_link_state_name(next),reason?reason:no_reason);
        if((audio_log_flags()&1u)||(audio_log_flags()&4u))
            (void)compressed_log_output(0x0cc00000u,
                "[ble.master][RingLink] %s -> %s reason=\"%s\"",
                "[ble.master][RingLink] %s -> %s reason=\"%s\"",
                audio_ble_ring_link_state_name(previous),
                audio_ble_ring_link_state_name(next),reason?reason:no_reason);
        audio_ble_ring_link_state=next;
    }
}
#endif
