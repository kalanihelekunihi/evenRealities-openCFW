/* Native _bleSlaveRequestMtuExchange 0x46dedc and its two Cordio children
 * AttGetMtu 0x4b5204 / AttcMtuReq 0x4b57fa. */
#include <stdint.h>
#include "../../include/g2_fw_version.h"

extern uint8_t *audio_ble_slave_mode_context; /* live pointer cell 0x20074330 */
extern uint8_t *audio_ble_att_ccb_by_conn_id(uint8_t); /* 0x4b4eee: bl 0x4b5208 in AttGetMtu 0x4b5204 */
extern uint8_t *attMsgAlloc(uint16_t);
extern void *audio_ble_attc_send_message_4b5640(uint8_t,uint16_t,uint8_t,void *,uint8_t);
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);

static const char module[]="ble.Slave";
static const char source[]=G2_STOCK_ROOT "\\platform\\ble\\app_ble_peripheral.c";
static const char function[]="_bleSlaveRequestMtuExchange";
static const char have[]="evenBleConnInfo.SMtu = %d";
static const char have_short[]="[ble.Slave]evenBleConnInfo.SMtu = %d";
static const char want[]="MtuExchange hope to : %d";
static const char want_short[]="[ble.Slave]MtuExchange hope to : %d";

uint32_t audio_ble_att_get_mtu_body(uint8_t connection)
{
    uint8_t *ccb=audio_ble_att_ccb_by_conn_id(connection);
    return (uint32_t)ccb[0] | ((uint32_t)ccb[1]<<8);
}

extern uint64_t audio_ble_att_get_mtu(uint8_t connection ); /* 0x4b5204: first bl 0x46dee4; opencfw U5 Cordio unit provides it */

void audio_ble_attc_mtu_request_body(uint32_t connection,uint32_t mtu,uint32_t *saved)
{
    uint8_t *packet=attMsgAlloc(11u);
    if (packet==0) return;
    packet[0]=3u; packet[1]=0u;
    packet[8]=2u;
    packet[9]=(uint8_t)mtu;
    packet[10]=(uint8_t)(mtu>>8);
    saved[0]=0u;
    (void)audio_ble_attc_send_message_4b5640((uint8_t)connection,0u,1u,packet,0u);
}

extern uint32_t audio_ble_attc_mtu_request( uint8_t connection ,uint16_t mtu , uint32_t unused ,uint32_t inherited ); /* 0x4b57fa: bl 0x46df78 with r1=0xf7; opencfw U5 Cordio unit provides it */

/* Stock 0x46DEDC (_bleSlaveRequestMtuExchange). The stock epilogue popped
 * spilled argument words (or their log-argument overwrites) into R0:R1; the
 * only caller (display_ble_slave_proc_msg.c) declares it void. */
void audio_ble_slave_request_mtu(const uint8_t *event)
{
    uint16_t connection=(uint16_t)event[0] | ((uint16_t)event[1]<<8);
    uint16_t mtu=(uint16_t)audio_ble_att_get_mtu((uint8_t)connection);
    uint8_t *row=audio_ble_slave_mode_context;
    row[0x22u]=(uint8_t)mtu;
    row[0x23u]=(uint8_t)(mtu>>8);
    if (audio_log_flags()&2u) {
        audio_log_extended(4u,module,source,function,G2_FW_SINCE(2, 2, 10, 10, 499u, G2_FW_SINCE(2, 2, 9, 22, 0x17eu, G2_FW_SINCE(2, 2, 7, 14, 0x131u, 0x130u))),have,mtu);
    }
    if ((audio_log_flags()&1u)||(audio_log_flags()&4u))
        (void)compressed_log_output(0x10400000u,have_short,have_short,mtu);
    if (audio_log_flags()&2u) {
        audio_log_extended(4u,module,source,function,G2_FW_SINCE(2, 2, 10, 10, 500u, G2_FW_SINCE(2, 2, 9, 22, 0x17fu, G2_FW_SINCE(2, 2, 7, 14, 0x132u, 0x131u))),want,0xf7u);
    }
    if ((audio_log_flags()&1u)||(audio_log_flags()&4u))
        (void)compressed_log_output(0x10400000u,want_short,want_short,0xf7u);
    (void)audio_ble_attc_mtu_request((uint8_t)connection,0xf7u,0u,0u);
}
