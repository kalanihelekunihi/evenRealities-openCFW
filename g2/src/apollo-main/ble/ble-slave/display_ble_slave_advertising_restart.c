/* APP_BleSlaveAdvStartEvent native 0x46ee70. */
#include <stdint.h>
#include "../../include/g2_fw_version.h"
extern uint8_t *audio_ble_profile_connection_context; /* pointer cell 0x2007432c */
extern void *audio_wsf_msg_alloc(uint16_t);
extern void audio_wsf_msg_send(uint8_t,void *);
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);
/* Stock 0x0046EE70 (APP_BleSlaveAdvStartEvent) */
#if G2_FW_AT_LEAST(2, 2, 10, 10)
/* 2.2.10.10 0x474f2c: the restart takes a param (0 = 0xff, a plain restart); the enc-storm backoff
 * passes its generation | 0x100 so event 0xb6 can tell a backoff expiry from a plain restart. */
void audio_ble_phone_advertising_restart(uint32_t param) {
    uint8_t *message=(uint8_t *)audio_wsf_msg_alloc(12u);
    if(message==0) return;
    message[2]=0xb6u;
    if(param==0u) param=0xffu;
    *(uint16_t *)(void *)message=(uint16_t)param;
#else
void audio_ble_phone_advertising_restart(void) {
    uint8_t *message=(uint8_t *)audio_wsf_msg_alloc(12u);
    if(message==0) return;
    message[2]=0xb6u;
    *(uint16_t *)(void *)message=0xffu;
#endif
    audio_wsf_msg_send(audio_ble_profile_connection_context[0x56u],message);
    if(audio_log_flags()&2u)
      audio_log_extended(3u,"ble.Slave",
        G2_STOCK_ROOT "\\platform\\ble\\app_ble_peripheral.c",
        "APP_BleSlaveAdvStartEvent",G2_FW_SINCE(2, 2, 10, 10, 1497u, G2_FW_SINCE(2, 2, 9, 22, 0x493u, G2_FW_SINCE(2, 2, 7, 14, 0x2c2u, 0x28cu))),"EVEN_SLAVE_ADV_AGAIN_EVT sent");
    if((audio_log_flags()&1u)||(audio_log_flags()&4u))
      (void)compressed_log_output(0x0c000000u,
        "[ble.Slave]EVEN_SLAVE_ADV_AGAIN_EVT sent",
        "[ble.Slave]EVEN_SLAVE_ADV_AGAIN_EVT sent");
}
