/* Native delayed callback bodies 0x4a01fc and 0x4bc418. */
#include <stdint.h>
#include "../../include/g2_fw_version.h"
extern uint8_t *audio_ble_master_context; /* product pointer cell 0x200742fc */
extern uint8_t audio_ble_controller[]; /* direct product struct 0x200727f0; getter returns address */
extern void *audio_wsf_msg_alloc(uint16_t);
extern void audio_wsf_msg_send(uint8_t,void *);
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);
#if G2_FW_AT_LEAST(2, 2, 10, 10)
extern void fw_event_loop_push_delayed(void (*callback)(void), uint32_t argument, uint32_t delay_ms);
#define EVT_CB(fn) ((void (*)(void))(fn))
#endif
static const char master_module[]="ble.master";
static const char master_source[]=G2_STOCK_ROOT "\\platform\\ble\\app_ble_central.c";
/* Stock 0x4A01FC (_masterConnectCancel); 2.2.9.22 0x4AEBE4 */
/* 2.3.0.24 0x4b08e4 (_masterConnectCancel, row FUN_004b0036): only lines 1524/1527/1548 move */
void audio_ble_master_disconnect_delayed(uint32_t connection) {
    if(audio_log_flags()&2u)
      audio_log_extended(4u,master_module,master_source,"_masterConnectCancel",G2_FW_SINCE(2, 3, 2, 14, 1523u, G2_FW_SINCE(2, 3, 0, 24, 1524u, G2_FW_SINCE(2, 2, 10, 10, 1505u, G2_FW_SINCE(2, 2, 9, 22, 1383u, G2_FW_SINCE(2, 2, 7, 14, 0x1eeu, 0x1c1u))))),"_masterConnectCancel");
    if((audio_log_flags()&1u)||(audio_log_flags()&4u))
      (void)compressed_log_output(0x10000000u,"[ble.master]_masterConnectCancel","[ble.master]_masterConnectCancel");
    uint8_t *message=(uint8_t *)audio_wsf_msg_alloc(12u);
    if(message!=0) {
      if(audio_log_flags()&2u)
        audio_log_extended(4u,master_module,master_source,"_masterConnectCancel",G2_FW_SINCE(2, 3, 2, 14, 1526u, G2_FW_SINCE(2, 3, 0, 24, 1527u, G2_FW_SINCE(2, 2, 10, 10, 1508u, G2_FW_SINCE(2, 2, 9, 22, 1386u, G2_FW_SINCE(2, 2, 7, 14, 0x1f1u, 0x1c4u))))),
          "pMsg->hdr.event = EVEN_MASTER_CONNECT_CANCEL_EVT");
      if((audio_log_flags()&1u)||(audio_log_flags()&4u))
        (void)compressed_log_output(0x10000000u,
          "[ble.master]pMsg->hdr.event = EVEN_MASTER_CONNECT_CANCEL_EVT",
          "[ble.master]pMsg->hdr.event = EVEN_MASTER_CONNECT_CANCEL_EVT");
      message[2]=0xb0u;
      *(uint16_t *)(void *)message=(uint16_t)((uint16_t)connection&0xffu);
#if G2_FW_AT_LEAST(2, 2, 9, 22)
      *(uint16_t *)(void *)(message+8u)=(uint16_t)((connection>>8)&0xffu); /* 922 0x4aec88: close flags byte */
#else
      *(uint16_t *)(void *)(message+8u)=0u;
#endif
      audio_wsf_msg_send(audio_ble_master_context[0x56u],message);
    }
#if G2_FW_AT_LEAST(2, 2, 10, 10)
    else {
        /* 2.2.10.10 0x4b022e: on alloc failure, bump the retry count in bits 16..23 (cap 255) and re-arm in 500 ms. */
        uint32_t retry = (connection >> 16) & 0xffu;
        if (retry < 255u)
            connection = connection + 0x10000u;
        if (audio_log_flags() & 2u)
            audio_log_extended(2u, master_module, master_source, "_masterConnectCancel", G2_FW_SINCE(2, 3, 2, 14, 1547u, G2_FW_SINCE(2, 3, 0, 24, 1548u, 1529u)),
                               "[LE] cancel alloc failed, re-post (retry=%lu)", (connection >> 16) & 0xffu);
        if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
            (void)compressed_log_output(0x08400000u,
                                        "[ble.master][LE] cancel alloc failed, re-post (retry=%lu)",
                                        "[ble.master][LE] cancel alloc failed, re-post (retry=%lu)",
                                        (connection >> 16) & 0xffu);
        fw_event_loop_push_delayed(EVT_CB(audio_ble_master_disconnect_delayed), connection, 500u);
    }
#endif
}
uint32_t audio_ble_master_success_delayed(uint32_t notification) {
    uint8_t *controller=audio_ble_controller;
    if(controller==0 || controller[0x56u]==0u) {
      if(audio_log_flags()&2u)
        audio_log_extended(1u,"pb.devc",
          G2_STOCK_ROOT "\\platform\\protocols\\pb_service_dev_config\\pb_service_pair_mgr.c",
          "PB_TxEncodeNotifyRingConnectInfo",0x1d4u,
          "PB_TxEncodeNotifyRingConnectInfo: pBleCb or handlerId is NULL");
      if((audio_log_flags()&1u)||(audio_log_flags()&4u))
        (void)compressed_log_output(0x04000000u,
          "[pb.devc]PB_TxEncodeNotifyRingConnectInfo: pBleCb or handlerId is NULL",
          "[pb.devc]PB_TxEncodeNotifyRingConnectInfo: pBleCb or handlerId is NULL");
      return UINT32_MAX;
    }
    uint8_t *message=(uint8_t *)audio_wsf_msg_alloc(12u);
    if(message==0) return UINT32_MAX;
    message[2]=G2_FW_SINCE(2, 3, 0, 24, 0xbcu, 0xbbu);
    *(uint16_t *)(void *)message=0u;
    *(uint16_t *)(void *)(message+8u)=(uint16_t)(notification&0xffu);
    audio_wsf_msg_send(controller[0x56u],message);
    return 0u;
}
/* Stock 0x4BC418 is also entered as audio_ble_comm_notify_ring_delayed and
 * PB_TxEncodeNotifyRingConnectInfo. Aliases keep one address, so delayed-event
 * removal by any of the three names matches a push by another, as in stock. */
__typeof__(audio_ble_master_success_delayed) audio_ble_comm_notify_ring_delayed
    __attribute__((alias("audio_ble_master_success_delayed")));
__typeof__(audio_ble_master_success_delayed) PB_TxEncodeNotifyRingConnectInfo
    __attribute__((alias("audio_ble_master_success_delayed")));
#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* 2.2.9.22 0x4D1830 (pb_service_pair_mgr.c, no log): the peer-relayed ring connect result. Same
 * EVEN_SLAVE_NOTIFY_RING_CONNECT_INFO event 0xbb as above, but hdr.param 1 marks it as relayed,
 * so _bleSlaveProcMsg delivers it on the phone leg. Called by APP_RingConnResultOnRelay 0x47e176. */
int32_t ring_conn_result_relay_deliver_4d1830(uint8_t code) {
    uint8_t *controller=audio_ble_controller;
    if(controller==0 || controller[0x56u]==0u) return -1;
    uint8_t *message=(uint8_t *)audio_wsf_msg_alloc(12u);
    if(message==0) return -1;
    message[2]=G2_FW_SINCE(2, 3, 0, 24, 0xbcu, 0xbbu);
    *(uint16_t *)(void *)message=1u;
    *(uint16_t *)(void *)(message+8u)=(uint16_t)code;
    audio_wsf_msg_send(controller[0x56u],message);
    return 0;
}
#endif
