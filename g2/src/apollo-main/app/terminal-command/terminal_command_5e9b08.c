/* Apollo terminal_action_error_msg, native 0x5e9b08. */
#include <stdint.h>
#include "g2_fw_version.h"

extern void audio_uart_buffer_zero(void *,uint32_t,uint32_t);
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,
                               uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);
extern void audio_td_notify_state_clear(void);
extern uint32_t audio_terminal_request_display(uint8_t,uint32_t);

static const char module[]="terminal.pb";
static const char path[]=G2_STOCK_ROOT "\\app\\gui\\terminal\\terminal_pb_msg_handler.c";
static const char function[]="terminal_action_error_msg";
#if G2_FW_AT_LEAST(2, 3, 0, 24)
static const char message_230[]="terminal rx error msg: err_code=%d(%s)";
static const char short_230[]="[terminal.pb]terminal rx error msg: err_code=%d(%s)";
extern uint8_t audio_td_state[];
extern const char *audio_terminal_err_code_name_606d54(uint32_t);

/* 2.3.0.24 0x607c90: any error clears the text buffer and requests display 10 (1<<31 while a new session is
 * pending). */
uint32_t audio_terminal_command_5e9b08(const void *payload,uint32_t length) {
    (void)length;
    if(payload==0) return UINT32_MAX;
    uint8_t code=*(const uint8_t *)payload;
    if((audio_log_flags()&2u)!=0u)
        audio_log_extended(3u,module,path,function,494u,message_230,code,audio_terminal_err_code_name_606d54(code));
    if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
        (void)compressed_log_output(0x0c800000u,short_230,short_230,code,audio_terminal_err_code_name_606d54(code));
    audio_uart_buffer_zero(audio_td_state,0x804u,0u);
    (void)audio_terminal_request_display(10u,audio_td_state[0xa256u]!=0u?0x80000000u:0u);
    return 0;
}
#else
static const char message[]="recv terminal error msg: err_code=%d";
static const char short_message[]="[terminal.pb]recv terminal error msg: err_code=%d";

uint32_t audio_terminal_command_5e9b08(const void *payload,uint32_t length) {
    (void)length;
    if(payload==0) return UINT32_MAX;
    uint8_t code=*(const uint8_t *)payload;
    if((audio_log_flags()&2u)!=0u)
        audio_log_extended(1u,module,path,function,G2_FW_SINCE(2, 2, 9, 22, 671u, 661u),message,code);
    if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
        (void)compressed_log_output(0x04400000u,short_message,short_message,code);
    if(code==2u) {
        audio_td_notify_state_clear();
        (void)audio_terminal_request_display(12u,0u);
    }
    return 0;
}
#endif
