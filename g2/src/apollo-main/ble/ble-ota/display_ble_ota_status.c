/* Native UX_GetSelfOTAStatus/UX_GetPeerOTAStatus 0x47d8b8/0x47d8c2. */
#include <stdint.h>
#include <stddef.h>
#include "../../include/g2_fw_version.h"
#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* 2.2.9.22 ux_system.c: the self/peer OTA flags leave the packed status byte and become their own
 * cells (self RAM 0x20077408, peer RAM 0x20077407). The peer flag carries a 1 h fuse
 * (added span 0x47DCB4): a set arms _peerOtaFuseCb with the set generation, and a flag still set
 * after an hour is force-cleared. */
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);
extern void vPortEnterCritical(void);                                        /* 2.2.9.22 0x443ce0 */
extern void vPortExitCritical(void);                                         /* 2.2.9.22 0x443cf8 */
extern uint32_t osKernelGetTickCount(void);                                  /* 2.2.9.22 0x442880 */
extern void audio_event_loop_push_delayed(void (*)(void),uint32_t,uint32_t); /* 2.2.9.22 0x458a02 */
extern void audio_uart_ring_wear_persist_48eb32(uint32_t,uint32_t,const void *); /* 2.2.9.22 0x47c8ca tracepoint */

volatile uint8_t ux_self_ota_922;       /* 2.2.9.22 RAM 0x20077408 */
volatile uint8_t ux_peer_ota_922;       /* 2.2.9.22 RAM 0x20077407 */
volatile uint32_t ux_peer_ota_set_tick_922; /* 2.2.9.22 RAM 0x20077220 */
volatile uint32_t ux_peer_ota_gen_922;  /* 2.2.9.22 RAM 0x20077224 */

static const char module[]="ux.setting";
static const char path[]=G2_STOCK_ROOT "\\app\\ux\\ux_system\\ux_system.c";
static const char set_self_fn[]="UX_SetSelfOtaStatusLocal";
static const char set_self[]="[OTAFLAG] self OTA status %u -> %u";
static const char set_self_short[]="[ux.setting][OTAFLAG] self OTA status %u -> %u";
static const char fuse_fn[]="_peerOtaFuseCb";
static const char fuse_stuck[]="[OTAFUSE] peer OTA flag stuck %u min, force clear";
static const char fuse_stuck_short[]="[ux.setting][OTAFUSE] peer OTA flag stuck %u min, force clear";
static const char clear_fn[]="UX_ClearPeerSystemOTAStatus";
static const char clear_by[]="[OTAFUSE] clear peer OTA status by %s (was set %u min)";
static const char clear_by_short[]="[ux.setting][OTAFUSE] clear peer OTA status by %s (was set %u min)";
static const char unknown_by[]="?";

/* 2.2.9.22 0x47EE84 (UX_GetSelfOTAStatus) */
uint32_t audio_ota_self_status(void) {return ux_self_ota_922;}
/* 2.2.9.22 0x47EE8A (UX_GetPeerOTAStatus) */
uint32_t audio_ota_peer_status(void) {return ux_peer_ota_922;}

/* 2.2.9.22 0x47DCB4 (UX_SetSelfOtaStatusLocal), called by _RPC_SystemOtaStatusSync on BLE. */
void UX_SetSelfOtaStatusLocal(uint8_t state) {
    uint8_t value=state!=0u?1u:0u;
    if(ux_self_ota_922!=value) {
        if((audio_log_flags()&2u)!=0u)
            audio_log_extended(3u,module,path,set_self_fn,72u,set_self,ux_self_ota_922,value);
        if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
            (void)compressed_log_output(0x0c800000u,set_self_short,set_self_short,ux_self_ota_922,value);
    }
    ux_self_ota_922=value;
}

/* 2.2.9.22 0x47DD64: clear the peer flag; returns 1 when it was set. Writes the time it was
 * set (ms, 0 when it was not set) to *elapsed_ms. */
uint8_t ux_peer_ota_status_take_47dd64(uint32_t *elapsed_ms) {
    uint8_t was_set=0u;
    uint32_t elapsed=0u;
    vPortEnterCritical();
    if(ux_peer_ota_922==1u) {
        ux_peer_ota_gen_922++;
        elapsed=osKernelGetTickCount()-ux_peer_ota_set_tick_922;
        ux_peer_ota_922=0u;
        was_set=1u;
    }
    vPortExitCritical();
    if(elapsed_ms!=NULL) *elapsed_ms=elapsed;
    return was_set;
}

/* 2.2.9.22 0x47DDA8 (_peerOtaFuseCb): fires 1 h after a peer set; clears a flag that is
 * still the same set (generation) and traces 0x70505 {0, minutes}. */
static void peer_ota_fuse_cb(uint32_t gen) {
    uint8_t fired=0u;
    vPortEnterCritical();
    uint32_t elapsed=osKernelGetTickCount()-ux_peer_ota_set_tick_922;
    if(ux_peer_ota_922==1u && gen==ux_peer_ota_gen_922 && elapsed>=3600000u) {
        ux_peer_ota_gen_922++;
        ux_peer_ota_922=0u;
        fired=1u;
    }
    vPortExitCritical();
    if(fired==0u) return;
    if((audio_log_flags()&2u)!=0u)
        audio_log_extended(2u,module,path,fuse_fn,128u,fuse_stuck,elapsed/60000u);
    if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
        (void)compressed_log_output(0x08400000u,fuse_stuck_short,fuse_stuck_short,elapsed/60000u);
    uint32_t payload[2]={0u,0u};
    payload[1]=elapsed/60000u;
    audio_uart_ring_wear_persist_48eb32(0x70505u,2u,payload);
}

/* 2.2.9.22 0x47DD2C: peer reports OTA start; arm the 1 h fuse for this generation. */
void ux_peer_ota_status_set_47dd2c(void) {
    vPortEnterCritical();
    ux_peer_ota_gen_922++;
    uint32_t gen=ux_peer_ota_gen_922;
    ux_peer_ota_set_tick_922=osKernelGetTickCount();
    ux_peer_ota_922=1u;
    vPortExitCritical();
    audio_event_loop_push_delayed((void (*)(void))peer_ota_fuse_cb,gen,3600000u);
}

/* 2.2.9.22 0x47DE6C (UX_ClearPeerSystemOTAStatus), e.g. "peer-reboot" from
 * system_monitor_common_data_handler; traces 0x70505 {1, minutes}. */
void UX_ClearPeerSystemOTAStatus(const char *by) {
    uint32_t elapsed;
    if(ux_peer_ota_status_take_47dd64(&elapsed)==0u) return;
    if((audio_log_flags()&2u)!=0u)
        audio_log_extended(3u,module,path,clear_fn,140u,clear_by,by!=NULL?by:unknown_by,elapsed/60000u);
    if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
        (void)compressed_log_output(0x0c800000u,clear_by_short,clear_by_short,by!=NULL?by:unknown_by,elapsed/60000u);
    uint32_t payload[2]={1u,0u};
    payload[1]=elapsed/60000u;
    audio_uart_ring_wear_persist_48eb32(0x70505u,2u,payload);
}

/* 2.2.9.22 ring relay rx sequence (added span 0x47DFE4, ux_system.c). APP_RingConnResultOnRelay
 * 0x47e176 keeps the last relayed seq and drops stale/duplicate ones (not ported yet); the peer
 * reboot path resets it. */
volatile uint8_t ux_ring_relay_seq_valid_922;   /* 2.2.9.22 RAM 0x20077409 */
volatile uint16_t ux_ring_relay_last_seq_922;   /* 2.2.9.22 RAM 0x200772ba */
static const char ring_reset_fn[]="APP_RingConnResultResetRxSeq";
static const char ring_reset[]="[RINGNOTI] peer rebooted, reset rx seq (was %d)";
static const char ring_reset_short[]="[ux.setting][RINGNOTI] peer rebooted, reset rx seq (was %d)";

/* 2.2.9.22 0x47E110 (APP_RingConnResultResetRxSeq), called by system_monitor_common_data_handler
 * after the peer-reboot log. */
void APP_RingConnResultResetRxSeq(void) {
    vPortEnterCritical();
    uint8_t had=ux_ring_relay_seq_valid_922;
    uint16_t last=ux_ring_relay_last_seq_922;
    ux_ring_relay_seq_valid_922=0u;
    ux_ring_relay_last_seq_922=0u;
    vPortExitCritical();
    if(had==0u) return;
    if((audio_log_flags()&2u)!=0u)
        audio_log_extended(3u,module,path,ring_reset_fn,G2_FW_SINCE(2, 2, 10, 10, 260u, 250u),ring_reset,(uint32_t)last);
    if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
        (void)compressed_log_output(0x0c400000u,ring_reset_short,ring_reset_short,(uint32_t)last);
}

extern int32_t ring_conn_result_relay_deliver_4d1830(uint8_t code); /* 2.2.9.22 0x4d1830 */
static const char ring_relay_fn[]="APP_RingConnResultOnRelay";
static const char ring_stale[]="[RINGNOTI] stale/dup relay seq=%d (last=%d), drop";
static const char ring_stale_short[]="[ux.setting][RINGNOTI] stale/dup relay seq=%d (last=%d), drop";

/* 2.2.9.22 0x47E176 (APP_RingConnResultOnRelay): the peer relayed a ring connect result record
 * (+0 type, +1 code, +2 ringId[6], +10 seq). A seq not newer than the last one is dropped
 * (returns 1); otherwise the code is delivered on this leg's phone link. */
int32_t APP_RingConnResultOnRelay(const uint8_t *record) {
    if(record==NULL) return -1;
    const volatile int16_t *seq=(const volatile int16_t *)(const void *)(record+10u);
    uint8_t accept;
    vPortEnterCritical();
    uint16_t last=ux_ring_relay_last_seq_922;
    if(ux_ring_relay_seq_valid_922==0u) accept=1u;
    else if((int16_t)(*seq-(int16_t)ux_ring_relay_last_seq_922)>=1) accept=1u;
    else accept=0u;
    if(accept!=0u) {
        ux_ring_relay_seq_valid_922=1u;
        ux_ring_relay_last_seq_922=(uint16_t)*seq;
    }
    vPortExitCritical();
    if(accept==0u) {
        if((audio_log_flags()&2u)!=0u)
            audio_log_extended(2u,module,path,ring_relay_fn,G2_FW_SINCE(2, 2, 10, 10, 294u, 284u),ring_stale,(uint32_t)(uint16_t)*seq,(uint32_t)last);
        if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
            (void)compressed_log_output(0x08800000u,ring_stale_short,ring_stale_short,(uint32_t)(uint16_t)*seq,(uint32_t)last);
        return 1;
    }
    return ring_conn_result_relay_deliver_4d1830(record[1]);
}

extern uint8_t profile_get_conn_state_byte(void);                       /* 2.2.9.22 0x4745c4 */
extern uint32_t PB_TxEncodeNotifyRingConnectInfoImpl(uint8_t code);     /* 2.2.9.22 0x4d1528 */
extern uint8_t audio_uart_device_role_get(void);                        /* 2.2.9.22 0x45cfdc */
extern uint32_t audio_uart_request_send(uint32_t,const void *,uint32_t,uint32_t); /* 2.2.9.22 0x46aac8 */
volatile uint16_t ux_ring_relay_tx_seq_922;     /* 2.2.9.22 RAM 0x200772b8 */
/* 2.2.9.22 ROM 0x7ae32c: id 7 (SYSTEM_RING_CONN_RESULT_RELAY_ID), hdr 0c 00, rest filled in. */
static const uint8_t ring_relay_template[20]={0x07u,0x00u,0x0cu,0x00u};
static const char ring_notify_fn[]="APP_RingConnResultNotify";
static const char ring_via_peer[]="[RINGNOTI] relay via peer leg (type=%d code=%d seq=%d)";
static const char ring_via_peer_short[]="[ux.setting][RINGNOTI] relay via peer leg (type=%d code=%d seq=%d)";
static const char ring_send_failed[]="[RINGNOTI] relay send FAILED ret=%d (type=%d code=%d) - result lost";
static const char ring_send_failed_short[]="[ux.setting][RINGNOTI] relay send FAILED ret=%d (type=%d code=%d) - result lost";

/* 2.2.10.10: the ux_system.c log lines after APP_RingConnResultNotify are +10 (stock 0x47f3c8..0x47f6e0:
 * 250 -> 260, 284 -> 294, 302 -> 312, 311 -> 321, 333 -> 343). */
/* 2.2.9.22 0x47DFE4 (APP_RingConnResultNotify): report a ring connect result record (+0 type,
 * +1 code, +2 ringId[6], +8, +10 seq). With a phone on this leg it goes straight to the phone;
 * otherwise it gets the next tx seq and is relayed to the peer arm (id 7 over 0x103, 18 bytes). */
#if G2_FW_AT_LEAST(2, 2, 10, 10)
extern void app_ble_phone_link_flag_set_4c9ca4(void); /* 2.2.10.10 0x4c9ca4 */
#endif
int32_t APP_RingConnResultNotify(uint8_t *record) {
    if(record==NULL) return -1;
#if G2_FW_AT_LEAST(2, 2, 10, 10)
    /* 2.2.10.10 0x47f290: a delivered type-0 result (to the phone or relayed) sets the phone-link flag. */
    if(profile_get_conn_state_byte()!=0u) {
        uint32_t sent=PB_TxEncodeNotifyRingConnectInfoImpl(record[1]);
        if(sent==0u && record[0]==0u) app_ble_phone_link_flag_set_4c9ca4();
        return (int32_t)sent;
    }
#else
    if(profile_get_conn_state_byte()!=0u)
        return (int32_t)PB_TxEncodeNotifyRingConnectInfoImpl(record[1]);
#endif
    ux_ring_relay_tx_seq_922++;
    *(uint16_t *)(void *)(record+10u)=ux_ring_relay_tx_seq_922;
    uint8_t packet[20];
    __builtin_memcpy(packet,ring_relay_template,sizeof packet);
    packet[4]=audio_uart_device_role_get();
    packet[5]=audio_uart_device_role_get()==1u?2u:1u;
    __builtin_memcpy(packet+6u,record,12u);
    if((audio_log_flags()&2u)!=0u)
        audio_log_extended(3u,module,path,ring_notify_fn,G2_FW_SINCE(2, 2, 10, 10, 209u, 205u),ring_via_peer,record[0],record[1],
                           *(const uint16_t *)(const void *)(record+10u));
    if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
        (void)compressed_log_output(0x0cc00000u,ring_via_peer_short,ring_via_peer_short,record[0],record[1],
                                    *(const uint16_t *)(const void *)(record+10u));
    uint32_t ret=audio_uart_request_send(0x103u,packet,18u,0u);
#if G2_FW_AT_LEAST(2, 2, 10, 10)
    if(ret==0u) {
        if(record[0]==0u) app_ble_phone_link_flag_set_4c9ca4();
        return 0;
    }
#else
    if(ret==0u) return 0;
#endif
    if((audio_log_flags()&2u)!=0u)
        audio_log_extended(1u,module,path,ring_notify_fn,G2_FW_SINCE(2, 2, 10, 10, 225u, 221u),ring_send_failed,ret,record[0],record[1]);
    if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
        (void)compressed_log_output(0x04c00000u,ring_send_failed_short,ring_send_failed_short,ret,record[0],record[1]);
    return -1;
}

/* 2.2.9.22 ROM 0x7b3c24 / 0x7b3c34: peer message templates, id 8 (switch disc receipt) and id 9
 * (ring unpair request, addressed to the master arm R = 1). */
static const uint8_t ring_disc_receipt_template[16]={0x08u,0x00u,0x08u,0x00u};
static const uint8_t ring_unpair_req_template[16]={0x09u,0x00u,0x08u,0x00u,0x00u,0x01u};
static const char disc_receipt_fn[]="RPC_RingSwitchDiscReceiptToPeer";
static const char disc_receipt_send[]="[SWITCH] send old-leg disc receipt txId=%u";
static const char disc_receipt_send_short[]="[ux.setting][SWITCH] send old-leg disc receipt txId=%u";
static const char disc_receipt_failed[]="[SWITCH] disc receipt send FAILED ret=%d txId=%u - peer may wait until timeout";
static const char disc_receipt_failed_short[]=
    "[ux.setting][SWITCH] disc receipt send FAILED ret=%d txId=%u - peer may wait until timeout";
static const char unpair_req_fn[]="RPC_RingUnpairReqToMaster";
static const char unpair_req_failed[]="[RingUnpair] req to MASTER send FAILED";
static const char unpair_req_failed_short[]="[ux.setting][RingUnpair] req to MASTER send FAILED";

/* 2.2.9.22 0x47E222 (RPC_RingSwitchDiscReceiptToPeer): tell the peer that the old ring leg
 * disconnected for handoff txId (id 8: +6 txId, +8 ringId[6]; 14 bytes over 0x103). */
void RPC_RingSwitchDiscReceiptToPeer(uint16_t tx_id,const uint8_t *ring_id) {
    uint8_t packet[16];
    __builtin_memcpy(packet,ring_disc_receipt_template,sizeof packet);
    packet[4]=audio_uart_device_role_get();
    packet[5]=audio_uart_device_role_get()==1u?2u:1u;
    *(uint16_t *)(void *)(packet+6u)=tx_id;
    __builtin_memcpy(packet+8u,ring_id,6u);
    if((audio_log_flags()&2u)!=0u)
        audio_log_extended(3u,module,path,disc_receipt_fn,G2_FW_SINCE(2, 2, 10, 10, 312u, 302u),disc_receipt_send,(uint32_t)tx_id);
    if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
        (void)compressed_log_output(0x0c400000u,disc_receipt_send_short,disc_receipt_send_short,(uint32_t)tx_id);
    uint32_t ret=audio_uart_request_send(0x103u,packet,14u,0u);
    if(ret==0u) return;
    if((audio_log_flags()&2u)!=0u)
        audio_log_extended(1u,module,path,disc_receipt_fn,G2_FW_SINCE(2, 2, 10, 10, 321u, 311u),disc_receipt_failed,ret,(uint32_t)tx_id);
    if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
        (void)compressed_log_output(0x04800000u,disc_receipt_failed_short,disc_receipt_failed_short,ret,(uint32_t)tx_id);
}

/* 2.2.9.22 0x47E308 (RPC_RingUnpairReqToMaster): a non-master arm asks the master to unpair
 * ring ring_id (id 9: +6 ringId[6], +12 flag; 14 bytes over 0x103). */
void RPC_RingUnpairReqToMaster(const uint8_t *ring_id,uint8_t flag) {
    uint8_t packet[16];
    __builtin_memcpy(packet,ring_unpair_req_template,sizeof packet);
    packet[4]=audio_uart_device_role_get();
    packet[12]=flag!=0u?1u:0u;
    if(audio_uart_device_role_get()==1u || ring_id==NULL) return;
    __builtin_memcpy(packet+6u,ring_id,6u);
    if(audio_uart_request_send(0x103u,packet,14u,0u)==0u) return;
    if((audio_log_flags()&2u)!=0u)
        audio_log_extended(1u,module,path,unpair_req_fn,G2_FW_SINCE(2, 2, 10, 10, 343u, 333u),unpair_req_failed);
    if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
        (void)compressed_log_output(0x04000000u,unpair_req_failed_short,unpair_req_failed_short);
}
#else
extern volatile uint8_t audio_ota_packed_status; /* RAM 0x20075043 */
/* Stock 0x47D8B8 (UX_GetSelfOTAStatus) */
uint32_t audio_ota_self_status(void) {return audio_ota_packed_status&1u;}
/* Stock 0x47D8C2 (UX_GetPeerOTAStatus) */
uint32_t audio_ota_peer_status(void) {return (audio_ota_packed_status&3u)>>1u;}
#endif
