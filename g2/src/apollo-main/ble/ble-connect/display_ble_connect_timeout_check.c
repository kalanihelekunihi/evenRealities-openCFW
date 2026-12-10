/* Product APP_BleConnectTimeoutCheckEvt 0x4b81b8 (2.2.7.14 0x4bc3ac): diagnostic timer callback. */
#include <stdint.h>
#include "g2_fw_version.h"
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,...);
void audio_ble_comm_link_delayed(void)
{
    static const char module[]="ble.comm";
    static const char source[]=G2_STOCK_ROOT "\\platform\\ble\\app_ble.c";
    static const char function[]="APP_BleConnectTimeoutCheckEvt";
    static const char message[]="APP_BleConnectTimeoutCheckEvt failed disconnect";
    static const char compact[]="[ble.comm]APP_BleConnectTimeoutCheckEvt failed disconnect";
    if (audio_log_flags()&2u)
        audio_log_extended(2u,module,source,function,G2_FW_SINCE(2, 3, 0, 24, 0x6e1u, G2_FW_SINCE(2, 2, 10, 10, 1722u, G2_FW_SINCE(2, 2, 9, 22, 0x647u, G2_FW_SINCE(2, 2, 7, 14, 0x438u, 0x392u)))),message);
    uint32_t flags=audio_log_flags();
    if ((flags&1u)||((flags=audio_log_flags())&4u))
        (void)compressed_log_output(0x08000000u,compact,compact);
}
