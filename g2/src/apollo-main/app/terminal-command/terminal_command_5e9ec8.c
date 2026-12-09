/* Apollo terminal_action_new_session_result, native 0x5e9ec8. */
#include <stdint.h>
#include "g2_fw_version.h"

#if G2_FW_AT_LEAST(2, 3, 0, 24)
/* 2.3.0.24 0x607fa0 (terminal_action_new_session_result): stop the switch-wait timer; success
 * clears the output and opens a temporary session (event 28), failure drops it (event 29). */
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

static const char function[] = "terminal_action_new_session_result";
static const char message[] = "terminal rx new session result: result=%d(%s)";
static const char short_message[] = "[terminal.pb]terminal rx new session result: result=%d(%s)";

uint32_t audio_terminal_command_5e9ec8(const void *payload, uint32_t length) {
    const uint8_t *data = (const uint8_t *)payload;
    (void)length;
    if (data != 0) {
        if (LOG_EXT())
            audio_log_extended(3u, module, path, function, 588u, message, data[0],
                               audio_terminal_result_name_606e10(data[0]));
        if (LOG_CMP())
            (void)compressed_log_output(0x0c800000u, short_message, short_message, data[0],
                                        audio_terminal_result_name_606e10(data[0]));
    }
    if (data == 0)
        return UINT32_MAX;
    audio_terminal_timer_switch_clear_6069c2();
    if (data[0] == 1u) {
        audio_terminal_output_reset_607098();
        audio_uart_buffer_zero(audio_td_state, 0x804u, 0u);
        audio_uart_buffer_zero(audio_td_state + 0x804u, 0x84cu, 0u);
        audio_td_flag_set_with_reset(1u);
        (void)audio_terminal_request_display(28u, 0u);
    } else {
        audio_td_flag_set_with_reset(0u);
        (void)audio_terminal_request_display(29u, 0u);
    }
    return 0u;
}

#else
extern void audio_terminal_reset_output_tracking(void);
#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* 2.2.9.22 0x601568: td_record_flags_clear_all is gone; the session-switch reset 0x5ff802 takes its
 * place after the output-tracking reset (0x601580). */
extern void audio_terminal_reset_session_switch(void);
#else
extern void audio_td_record_flags_clear_all(void); /* 0x597664: bl 0x5e9ee0 */
#endif
extern void audio_td_ring_reset_wrapper(void);
extern void audio_td_notify_state_clear(void);
extern void audio_td_session_struct_clear(void);
extern void audio_td_flag_set_with_reset(uint8_t);
extern uint32_t audio_terminal_request_display(uint8_t,uint32_t);
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,
                               uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);

static const char module[]="terminal.pb";
static const char path[]=G2_STOCK_ROOT "\\app\\gui\\terminal\\terminal_pb_msg_handler.c";
static const char function[]="terminal_action_new_session_result";
static const char message[]="recv terminal new session result=%d";
static const char short_message[]="[terminal.pb]recv terminal new session result=%d";

uint32_t audio_terminal_command_5e9ec8(const void *payload,uint32_t length) {
    (void)length;
    if(payload==0) return UINT32_MAX;
    uint8_t result=*(const uint8_t *)payload;
    if(result==0u) {
        audio_terminal_reset_output_tracking();
#if G2_FW_AT_LEAST(2, 2, 9, 22)
        audio_terminal_reset_session_switch();
#else
        audio_td_record_flags_clear_all();
#endif
        audio_td_ring_reset_wrapper();
        audio_td_notify_state_clear();
        audio_td_session_struct_clear();
        audio_td_flag_set_with_reset(1u);
    } else {
        audio_td_flag_set_with_reset(0u);
    }
    (void)audio_terminal_request_display(result==0u?32u:33u,0u);
    if((audio_log_flags()&2u)!=0u)
        audio_log_extended(3u,module,path,function,G2_FW_SINCE(2, 2, 9, 22, 790u, 778u),message,result);
    if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
        (void)compressed_log_output(0x0c400000u,short_message,short_message,result);
    return 0;
}
#endif /* 2.3.0.24 */
