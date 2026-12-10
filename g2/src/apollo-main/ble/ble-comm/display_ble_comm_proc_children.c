/* Native connected children 0x4bb07c and 0x4b82e8. */
#include <stdint.h>
#include "g2_fw_version.h"
extern uint8_t audio_ble_atts_connection_rows[]; /* live RAM 0x200717b0 */
extern const uint8_t audio_ble_comm_profile_table[]; /* immutable ROM 0x78c9a4 */
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);
extern uint8_t audio_uart_device_role_get(void); /* selected 0x45a568 */
extern int32_t audio_ble_send_status_message(uint32_t,const uint8_t *,uint32_t,uint32_t); /* selected 0x464d1c */
/* Stock 0x4B82E8 (RPC_SystemBleStatusSync) */
void audio_ble_slave_security_state(uint8_t state) {
    static const char module[]="ble.comm";
    static const char path[]=G2_STOCK_ROOT "\\platform\\ble\\app_ble.c";
    static const char function[]="RPC_SystemBleStatusSync";
    static const char message[]="RPC_SystemBleStatusSync state = %d";
    static const char short_message[]="[ble.comm]RPC_SystemBleStatusSync state = %d";
    if(audio_log_flags()&2u)
        audio_log_extended(4u,module,path,function,G2_FW_SINCE(2, 3, 0, 24, 1909u, G2_FW_SINCE(2, 2, 10, 10, 1870u, G2_FW_SINCE(2, 2, 9, 22, 1645u, G2_FW_SINCE(2, 2, 7, 14, 1118u, 952u)))),message,state);
    if((audio_log_flags()&1u)||(audio_log_flags()&4u))
        (void)compressed_log_output(0x10400000u,short_message,short_message,state);
    uint8_t payload[8];
    for(uint32_t i=0u;i<8u;i++)payload[i]=audio_ble_comm_profile_table[8u+i];
    payload[4u]=audio_uart_device_role_get();
    payload[5u]=audio_uart_device_role_get()==1u?2u:1u;
    payload[6u]=state;
    (void)audio_ble_send_status_message(0x103u,payload,8u,0u);
}
