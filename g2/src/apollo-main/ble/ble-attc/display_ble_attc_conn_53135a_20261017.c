/* Cordio attcConnCback; stock Main 0x53135a. */
#include <stdint.h>
extern uint8_t audio_ble_attc_state[];
extern uint8_t audio_ble_att_cfg_ptr_200004b4[4];
extern uint8_t DmConnRole(uint8_t);
extern uint16_t audio_ble_hci_max_rx_acl_len_530d4c(void);
extern void audio_ble_attc_mtu_request(uint8_t, uint16_t);
extern void audio_ble_attc_req_clear_531af2(uint8_t, uint8_t *, uint8_t);
extern void audio_ble_attc_write_cmd_callback_530de6(uint8_t, uint8_t *, uint8_t);
extern void WsfTimerStop(void *);
#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* 2.2.9.22 0x54789a: the slot loop starts with the inlined attcReqClear connId check (WARN line 610,
 * level-1 arm also emits the compact record) and returns for connId 0. The same check is in 8.4
 * 0x536972 without the compact record; older versions are not changed here. */
#include "g2_trace_compact.h"
extern volatile uint8_t audio_ble_trace_level_cell;
extern int32_t audio_ble_hci_vendor_compare_44b610(const void *,const void *,uint32_t);
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,uint32_t,const char *,...);
extern void audio_ble_wsf_trace(const char *,const char *,...);
static void attc_conn_invalid_log(uint8_t connection)
{
    static const char warn[]="WARN",error[]="ERR",info[]="INFO",att[]="ATT",hci[]="HCI";
    static const char source[]=G2_STOCK_ROOT "\\third_party\\cordio\\ble-host\\sources\\stack\\att\\attc_main.c";
    static const char name[]="attcConnCback";
    static const char message[]="Invalid pCcb->connId in attcReqClear: %d";
    uint8_t level=0u;
    if(audio_ble_trace_level_cell!=0u && audio_ble_hci_vendor_compare_44b610(warn,error,3u)==0)level=1u;
    else if(audio_ble_trace_level_cell!=0u && audio_ble_hci_vendor_compare_44b610(warn,warn,4u)==0)level=2u;
    else if(audio_ble_trace_level_cell!=0u && audio_ble_hci_vendor_compare_44b610(warn,info,4u)==0)level=3u;
    else if(audio_ble_trace_level_cell!=0u)level=4u;
    if(level!=0u) {
        if((audio_log_flags()&2u)!=0u)audio_log_extended(level,att,source,name,0x262u,message,connection);
        if(level==1u)G2_TRACE_COMPACT_L1(message,connection);
    } else if(audio_ble_trace_level_cell==0u || audio_ble_hci_vendor_compare_44b610(att,hci,3u)!=0) {
        audio_ble_wsf_trace(warn,message,connection);
    }
}
#endif
static uint16_t read16(const uint8_t *p)
{
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}
void audio_ble_attc_conn_53135a(uint8_t *ccb, const uint8_t *event)
{
    const uint8_t connection = ccb[0x0eu];
    if (event[2u] == 0x27u) {
        if (DmConnRole(connection) == 0u) {
            const uint16_t rx_len = audio_ble_hci_max_rx_acl_len_530d4c();
            const uint32_t cfg_address =
                *(const uint32_t *)(const void *)audio_ble_att_cfg_ptr_200004b4;
            const uint16_t configured = read16((const uint8_t *)(uintptr_t)cfg_address + 4u);
            const uint16_t transport = (uint16_t)(rx_len - 4u);
            const uint16_t local = configured < transport ? configured :
                (uint16_t)(audio_ble_hci_max_rx_acl_len_530d4c() - 4u);
            if (local != 0xf7u)
                audio_ble_attc_mtu_request(connection, local);
        }
        return;
    }
    if (event[2u] != 0x28u)
        return;
    const uint8_t status = (uint8_t)((event[3u] == 0u ? event[8u] : event[3u]) - 0x60u);
    uint8_t *on_deck = audio_ble_attc_state + 0x180u + (uint32_t)connection * 12u;
    if (on_deck[2u] != 0u)
        audio_ble_attc_req_clear_531af2(connection, on_deck, status);
    for (uint8_t slot = 0u; slot < 3u; ++slot) {
#if G2_FW_AT_LEAST(2, 2, 9, 22)
        if (connection == 0u) { attc_conn_invalid_log(connection); return; }
#endif
        uint8_t *client = (uint8_t *)(uintptr_t)
            ((uintptr_t)audio_ble_attc_state + (uint32_t)connection * 0x84u +
             (uint32_t)slot * 0x2cu - 0x84u);
        if (client[6u] != 0u) {
            WsfTimerStop(client + 0x18u);
            audio_ble_attc_req_clear_531af2(client[0x29u], client + 4u, status);
        }
        ccb[(uint32_t)slot * 4u + 2u] &= (uint8_t)~0x12u;
        uint8_t *sign = *(uint8_t **)(audio_ble_attc_state + 0x1b0u);
        if (sign != 0u) {
            void (*callback)(uint8_t *, uint8_t) =
                *(void (**)(uint8_t *, uint8_t))(sign + 4u);
            callback(client, status);
        }
        audio_ble_attc_write_cmd_callback_530de6(connection, client, status);
    }
}
