/* Apollo terminal_request_display 0x5e43d2 with 0x464bb2 refresh contract. */
#include <stdint.h>
#include "g2_fw_version.h"

extern uint8_t audio_uart_device_role_get(void);
extern uint32_t audio_terminal_display_queue_handle; /* native RAM 0x20074a90 */
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,
                               uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);
extern int32_t audio_uart_master_request_core_464772(uint32_t,const void *,uint32_t,
                                                      uint32_t,uint32_t,uint32_t,uint32_t);

static const char terminal_module[]="terminal";
static const char terminal_path[]=G2_STOCK_ROOT "\\app\\gui\\terminal\\terminal.c";
static const char terminal_function[]="terminal_request_display";
#if G2_FW_AT_LEAST(2, 3, 0, 24)
static const char reflash_message[]="terminal request reflash, event: %d|%s, value: %lu";
static const char reflash_short[]="[terminal]terminal request reflash, event: %d|%s, value: %lu";
static const char not_running[]="terminal is not running, ignore reflash request";
static const char not_running_short[]="[terminal]terminal is not running, ignore reflash request";
extern uint8_t audio_terminal_ui_mode_get_6063a4(void);
extern const char *audio_terminal_ui_event_name_5e7b2a(uint32_t);
extern uint32_t audio_quicklist_refresh_enabled_4434d0(uint32_t);
extern void audio_uart_master_display_refresh(uint32_t,const void *,uint16_t,uint32_t);
#else
static const char missing_message[]="terminal is not initialized, ignore display request";
static const char missing_short[]="[terminal]terminal is not initialized, ignore display request";
static const char sync_module[]="sync.module.api";
static const char sync_path[]=G2_STOCK_ROOT "\\framework\\sync\\sync_interface_api.c";
static const char sync_function[]="RequestDisplayReflash";
static const char refresh_message[]="REQUEST_DISPLAY_REFLASH applictionID = %d,length = %d";
static const char refresh_short[]="[sync.module.api]REQUEST_DISPLAY_REFLASH applictionID = %d,length = %d";

#endif
struct display_request {
    uint8_t event;
    uint8_t reserved[3];
    uint32_t value;
};
_Static_assert(sizeof(struct display_request)==8u,"display request size");

#if G2_FW_AT_LEAST(2, 3, 0, 24)
/* 2.3.0.24 0x601f2c: sent while the terminal app is in the foreground (quicklist_refresh_enabled(48)) or its
 * UI state is neither 0 nor 3, through RequestDisplayReflash 0x46a6f6 (our version returns nothing; no
 * 2.3.0.24 caller uses the result). */
uint32_t audio_terminal_request_display(uint8_t event,uint32_t value) {
    if(audio_uart_device_role_get()!=1u) return 0u;
    struct display_request request={event,{0,0,0},value};
    uint8_t mode=audio_terminal_ui_mode_get_6063a4();
    if(audio_quicklist_refresh_enabled_4434d0(48u)==1u || (mode!=0u && mode!=3u)) {
        if((audio_log_flags()&2u)!=0u)
            audio_log_extended(3u,terminal_module,terminal_path,terminal_function,G2_FW_SINCE(2, 3, 2, 14, 209u, 206u),reflash_message,
                               event,audio_terminal_ui_event_name_5e7b2a(event),value);
        if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
            (void)compressed_log_output(0x0cc00000u,reflash_short,reflash_short,
                                        event,audio_terminal_ui_event_name_5e7b2a(event),value);
        audio_uart_master_display_refresh(48u,&request,8u,0u);
        return 0u;
    }
    if((audio_log_flags()&2u)!=0u)
        audio_log_extended(2u,terminal_module,terminal_path,terminal_function,G2_FW_SINCE(2, 3, 2, 14, 213u, 210u),not_running);
    if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
        (void)compressed_log_output(0x08000000u,not_running_short,not_running_short);
    return 0u;
}
#else
/* Stock 0x5E43D2 (terminal_request_display) */
uint32_t audio_terminal_request_display(uint8_t event,uint32_t value) {
    if(audio_uart_device_role_get()!=1u) return 0u;
    struct display_request request={event,{0,0,0},value};
    if(audio_terminal_display_queue_handle==0u) {
        if((audio_log_flags()&2u)!=0u)
            audio_log_extended(2u,terminal_module,terminal_path,terminal_function,
                               97u,missing_message);
        if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
            (void)compressed_log_output(0x08000000u,missing_short,missing_short);
        return 0u;
    }
    if((audio_log_flags()&2u)!=0u)
        audio_log_extended(4u,sync_module,sync_path,sync_function,G2_FW_SINCE(2, 2, 9, 22, 124u, 121u),
                           refresh_message,48u,8u);
    if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
        (void)compressed_log_output(0x10800000u,refresh_short,refresh_short,
                                    48u,8u);
    return (uint32_t)audio_uart_master_request_core_464772(48u,&request,8u,
                                                             0u,3u,2u,0u);
}
#endif
