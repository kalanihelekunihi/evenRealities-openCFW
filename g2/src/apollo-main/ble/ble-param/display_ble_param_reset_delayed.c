/* Native ble_param_reset_delayed_event 0x478252. */
#include <stdint.h>
#include "../../include/g2_fw_version.h"

#if G2_FW_AT_LEAST(2, 3, 0, 24)
extern void _postIntent(uint8_t kind,uint16_t arg); /* 2.3.0.24 0x47c5a0 */
/* 2.3.0.24 APP_ConnectParamSetSlowMode 0x47d740: slow now (kind 5) without a delay, else the delayed slow
 * intent (kind 6, delay capped at 0xffff ms); the OTA check moved to _intentApply 0x47c814. */
void audio_ble_param_reset_delayed_event(uint32_t delay) {
    if(delay==0u)
        _postIntent(5u,0u);
    else
        _postIntent(6u,(uint16_t)(delay<0x10000u?delay:0xffffu));
}
#else
extern void audio_ble_connect_param_request(uint8_t); /* literal 0x47761d */
extern uint32_t audio_event_loop_remove_delayed(void (*)(void)); /* 0x476ace */
extern void audio_event_loop_push_delayed(void (*)(void),uint32_t,uint32_t); /* 0x47697e */

#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* 2.2.9.22 0x47c2fc APP_ConnectParamSetSlowMode: drops the slow request while a BLE OTA
 * transfer is active, otherwise records slow as the newest request before re-arming. */
extern uint8_t ota_ble_transfer_active_4464e0(void); /* 0x4464e0 */
extern void app_connect_param_pending_mode_set(uint8_t); /* 0x47a686 */
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);
static const char module[]="ble.param";
static const char path[]=G2_STOCK_ROOT "\\platform\\ble\\app_connect_params.c";
static const char slow_fn[]="APP_ConnectParamSetSlowMode";
static const char ota_drop[]="[CPARAM] ota transfer active, drop slow request (timeout=%u)";
static const char ota_drop_short[]="[ble.param][CPARAM] ota transfer active, drop slow request (timeout=%u)";
#endif

void audio_ble_param_reset_delayed_event(uint32_t delay) {
    void (*callback)(void)=(void (*)(void))audio_ble_connect_param_request;
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    if(ota_ble_transfer_active_4464e0()!=0u) {
        if((audio_log_flags()&2u)!=0u)
            audio_log_extended(2u,module,path,slow_fn,0x315u,ota_drop,delay);
        if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
            (void)compressed_log_output(0x08400000u,ota_drop_short,ota_drop_short,delay);
        return;
    }
    app_connect_param_pending_mode_set(0xa4u);
#endif
    (void)audio_event_loop_remove_delayed(callback);
    audio_event_loop_push_delayed(callback,0xa4u,delay);
}
#endif
