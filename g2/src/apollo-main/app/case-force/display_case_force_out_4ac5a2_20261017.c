/* Stock Main BoxDetect_SetForceOutBox 0x4ac5a2.
 * 2.2.9.22 BoxDetect_SetForceOutBox 0x4BD7E0: lines 437/442; 0x4744c8(1) and 0x4b2774(1) when forced. */
#include <stdint.h>
#include "../../include/g2_fw_version.h"
#include "../case-reconnect/case_reconnect_state.h"
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,...);
extern void audio_uart_case_force_out_apply_4ac798(void);
extern void audio_uart_case_display_refresh_4abf86(void);
extern void audio_uart_case_notify_4abec8(void);
extern void audio_uart_display_housekeep(void); /* 0x47243a */
extern void audio_uart_case_force_out_finish_4ac19c(uint32_t);
#if G2_FW_AT_LEAST(2, 2, 9, 22)
extern int32_t ble_slave_post_evt_bc_4744c8(uint8_t param); /* 0x4744c8 */
extern int32_t ble_reconn_kick_post_4b2774(uint8_t reason); /* 0x4b2774 */
#endif

static const char module[]="box.detect";
static const char path[]=G2_STOCK_ROOT "\\platform\\service\\box_detect\\service_box_detect.c";
static const char function_name[]="BoxDetect_SetForceOutBox";
static void log_flag(const char *message,const char *compact,uint32_t line,uint8_t flag)
{
    if (audio_log_flags()&2u)
        audio_log_extended(3u,module,path,function_name,line,message,flag);
    if ((audio_log_flags()&1u)||(audio_log_flags()&4u))
        (void)compressed_log_output(0x0c400000u,compact,compact,flag);
}

void audio_uart_case_force_out_4ac5a2(uint32_t value)
{
    uint8_t flag=(uint8_t)value;
    if (audio_uart_case_status_disabled==flag) {
        log_flag("force out box flag already %d",
                 "[box.detect]force out box flag already %d",G2_FW_SINCE(2, 2, 9, 22, 0x1b5u, G2_FW_SINCE(2, 2, 7, 14, 0x1a7u, 0x195u)),flag);
        return;
    }
    audio_uart_case_status_disabled=flag;
    log_flag("force out box flag set to %d",
             "[box.detect]force out box flag set to %d",G2_FW_SINCE(2, 2, 9, 22, 0x1bau, G2_FW_SINCE(2, 2, 7, 14, 0x1acu, 0x19au)),flag);
    audio_uart_case_force_out_apply_4ac798();
    audio_uart_case_display_refresh_4abf86();
    audio_uart_case_notify_4abec8();
    audio_uart_display_housekeep();
    if (flag!=0u) {
        audio_uart_case_force_out_finish_4ac19c(0u);
#if G2_FW_AT_LEAST(2, 2, 9, 22)
        (void)ble_slave_post_evt_bc_4744c8(1u); /* 0x4bd8a6 */
        (void)ble_reconn_kick_post_4b2774(1u);  /* 0x4bd8ac */
#endif
    }
}
