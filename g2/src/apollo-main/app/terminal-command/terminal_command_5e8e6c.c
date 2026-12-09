/* Apollo terminal_action_asr_result, native 0x5e8e6c. */
#include <stdint.h>
#include "g2_fw_version.h"

extern uint8_t audio_terminal_ui_mode; /* native RAM 0x2006e345 */
extern uint32_t audio_td_ring_write(const void *); /* 0x5976d8: bl 0x5e8f84 */
extern const uint8_t *audio_td_state_ptr(void);
extern void audio_td_notify_state_clear(void);
extern uint32_t audio_terminal_request_display(uint8_t,uint32_t);
extern void audio_uart_buffer_zero(void *,uint32_t,uint32_t);
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,
                               uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);

static const char module[]="terminal.pb";
static const char path[]=G2_STOCK_ROOT "\\app\\gui\\terminal\\terminal_pb_msg_handler.c";
static const char function[]="terminal_action_asr_result";
#if G2_FW_AT_LEAST(2, 3, 0, 24)
static const char rx_message[]="terminal rx asr result: sentence_final=%u all_final=%u text_len=%u";
static const char rx_short[]="[terminal.pb]terminal rx asr result: sentence_final=%u all_final=%u text_len=%u";
static const char rx_text[]="terminal rx asr text: \"%.*s\"";
static const char rx_text_short[]="[terminal.pb]terminal rx asr text: \"%.*s\"";
extern uint8_t audio_td_state[];

/* 2.3.0.24 0x607476: append to the text buffer (td_ring_write 0x602ab6), then request display 10 (all-final
 * with no text: buffer cleared; value 1<<31 while a new session is pending), 9 (all-final text) or 8 (partial). */
uint32_t audio_terminal_command_5e8e6c(const void *payload,uint32_t length) {
    (void)length;
    const uint8_t *data=payload;
    if(data!=0) {
        uint32_t text_length=*(const uint16_t *)(const void *)data;
        if((audio_log_flags()&2u)!=0u)
            audio_log_extended(3u,module,path,function,309u,rx_message,data[0x202u],data[0x203u],text_length);
        if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
            (void)compressed_log_output(0x0cc00000u,rx_short,rx_short,data[0x202u],data[0x203u],text_length);
        if((audio_log_flags()&2u)!=0u)
            audio_log_extended(3u,module,path,function,310u,rx_text,text_length,data+2u);
        if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
            (void)compressed_log_output(0x0c800000u,rx_text_short,rx_text_short,text_length,data+2u);
    }
    if(data==0) return UINT32_MAX;
    (void)audio_td_ring_write(payload);
    uint8_t has_text=data[0x203u]!=0u && *(const uint16_t *)(const void *)(audio_td_state+0x802u)!=0u;
    if(data[0x203u]!=0u && has_text==0u) {
        audio_uart_buffer_zero(audio_td_state,0x804u,0u);
        (void)audio_terminal_request_display(10u,audio_td_state[0xa256u]!=0u?0x80000000u:0u);
    } else if(has_text!=0u) {
        (void)audio_terminal_request_display(9u,0u);
    } else {
        (void)audio_terminal_request_display(8u,0u);
    }
    return 0;
}
#else
static const char result_message[]="recv terminal asr result len: %d: sentence_final=%d all_final=%d";
static const char result_short[]="[terminal.pb]recv terminal asr result len: %d: sentence_final=%d all_final=%d";
static const char text_message[]="%s";
static const char text_short[]="[terminal.pb]%s";
static const char invalid_message[]="invalid ASR state: all_final arrived before release/timeout, ignored";
static const char invalid_short[]="[terminal.pb]invalid ASR state: all_final arrived before release/timeout, ignored";
static const char empty_message[]="ASR final with empty cached text after release/timeout, back to idle";
static const char empty_short[]="[terminal.pb]ASR final with empty cached text after release/timeout, back to idle";

uint32_t audio_terminal_command_5e8e6c(const void *payload,uint32_t length) {
    (void)length;
    if(payload==0) return UINT32_MAX;
    const uint8_t *data=payload;
    uint32_t text_length=(uint32_t)data[0]|((uint32_t)data[1]<<8);
    uint32_t sentence_final=data[0x202u];
    uint32_t all_final=data[0x203u];
    if((audio_log_flags()&2u)!=0u)
        audio_log_extended(3u,module,path,function,G2_FW_SINCE(2, 2, 9, 22, 409u, 401u),result_message,
                           text_length,sentence_final,all_final);
    if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
        (void)compressed_log_output(0x0cc00000u,result_short,result_short,
                                    text_length,sentence_final,all_final);
    if((audio_log_flags()&2u)!=0u)
        audio_log_extended(3u,module,path,function,G2_FW_SINCE(2, 2, 9, 22, 410u, 402u),text_message,data+2u);
    if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
        (void)compressed_log_output(0x0c400000u,text_short,text_short,data+2u);
    if(all_final!=0u && audio_terminal_ui_mode==4u) {
        if((audio_log_flags()&2u)!=0u)
            audio_log_extended(1u,module,path,function,G2_FW_SINCE(2, 2, 9, 22, 413u, 405u),invalid_message);
        if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
            (void)compressed_log_output(0x04000000u,invalid_short,invalid_short);
        return 0;
    }
    (void)audio_td_ring_write(payload);
    const uint8_t *state=audio_td_state_ptr();
    uint32_t has_cached=all_final!=0u && state!=0 &&
                        ((uint32_t)state[0x802u]|((uint32_t)state[0x803u]<<8))!=0u;
    if(all_final!=0u && has_cached==0u) {
        if((audio_log_flags()&2u)!=0u)
            audio_log_extended(2u,module,path,function,G2_FW_SINCE(2, 2, 9, 22, 424u, 416u),empty_message);
        if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
            (void)compressed_log_output(0x08000000u,empty_short,empty_short);
        audio_td_notify_state_clear();
        (void)audio_terminal_request_display(12u,0u);
    } else {
        (void)audio_terminal_request_display(has_cached!=0u?11u:10u,0u);
    }
    return 0;
}
#endif
