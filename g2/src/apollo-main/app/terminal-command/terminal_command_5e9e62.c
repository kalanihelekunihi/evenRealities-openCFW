/* Apollo terminal_action_session_switch_result, native 0x5e9e62. */
#include <stdint.h>
#include "g2_fw_version.h"

#if G2_FW_AT_LEAST(2, 3, 0, 24)
/* 2.3.0.24 0x607ee4 (terminal_action_session_switch_result): a successful switch on the master
 * arms the switch-wait timer; the result goes to the UI as event 27. */
extern uint8_t audio_td_state[];
extern uint8_t audio_terminal_ui_mode;                /* UI state +0x26d */
extern uint32_t audio_terminal_request_display(uint8_t, uint32_t);
extern uint8_t audio_uart_device_role_get(void);
extern void audio_uart_buffer_zero(void *, uint32_t, uint32_t);
extern void audio_td_flag_set_with_reset(uint8_t);
extern void audio_terminal_output_reset_607098(void);
extern void audio_terminal_timer_switch_clear_6069c2(void);
extern const char *audio_terminal_result_name_606e10(uint32_t);
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t, const char *, const char *, const char *, uint32_t, const char *, ...);
extern uint32_t compressed_log_output(uint32_t, const char *, const char *, ...);

static const char module[] = "terminal.pb";
static const char path[] = G2_STOCK_ROOT "\\app\\gui\\terminal\\terminal_pb_msg_handler.c";

#define LOG_EXT() ((audio_log_flags() & 2u) != 0u)
#define LOG_CMP() ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
extern uint32_t audio_terminal_timer_switch_value_606a0c(void);
extern void audio_terminal_timer_switch_start_60698a(uint8_t, uint32_t);

static const char function[] = "terminal_action_session_switch_result";
static const char message[] = "terminal rx session switch result: result=%d(%s)";
static const char short_message[] = "[terminal.pb]terminal rx session switch result: result=%d(%s)";

uint32_t audio_terminal_command_5e9e62(const void *payload, uint32_t length) {
    const uint8_t *data = (const uint8_t *)payload;
    (void)length;
    if (data != 0) {
        if (LOG_EXT())
            audio_log_extended(3u, module, path, function, 565u, message, data[0],
                               audio_terminal_result_name_606e10(data[0]));
        if (LOG_CMP())
            (void)compressed_log_output(0x0c800000u, short_message, short_message, data[0],
                                        audio_terminal_result_name_606e10(data[0]));
    }
    if (data == 0)
        return UINT32_MAX;
    if (audio_uart_device_role_get() == 1u && data[0] == 1u)
        audio_terminal_timer_switch_start_60698a(2u, audio_terminal_timer_switch_value_606a0c());
    else if (audio_uart_device_role_get() == 1u)
        audio_terminal_timer_switch_clear_6069c2();
    (void)audio_terminal_request_display(27u, data[0]);
    return 0u;
}

#else
extern uint32_t audio_terminal_request_display(uint8_t,uint32_t);
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,
                               uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);

static const char module[]="terminal.pb";
static const char path[]=G2_STOCK_ROOT "\\app\\gui\\terminal\\terminal_pb_msg_handler.c";
static const char function[]="terminal_action_session_switch_result";
static const char message[]="recv terminal session switch result=%d";
static const char short_message[]="[terminal.pb]recv terminal session switch result=%d";

uint32_t audio_terminal_command_5e9e62(const void *payload,uint32_t length) {
    (void)length;
    if(payload==0) return UINT32_MAX;
    uint8_t result=*(const uint8_t *)payload;
    (void)audio_terminal_request_display(31u,result);
    if((audio_log_flags()&2u)!=0u)
        audio_log_extended(3u,module,path,function,G2_FW_SINCE(2, 2, 9, 22, 761u, 751u),message,result);
    if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
        (void)compressed_log_output(0x0c400000u,short_message,short_message,result);
    return 0;
}
#endif /* 2.3.0.24 */
