/* Apollo terminal_action_query, native 0x5e9900. */
#include <stdint.h>
#include "g2_fw_version.h"

extern uint32_t audio_terminal_display_queue_handle; /* native RAM 0x20074a90 */
extern uint8_t audio_terminal_ui_mode; /* native RAM 0x2006e345 */
extern uint32_t audio_terminal_message_session_matches(uint32_t,const char *);
extern uint32_t audio_td_session_struct_copy_out(const void *); /* 0x597be4: bl 0x5e99be after session_matches */
extern uint32_t audio_terminal_request_display(uint8_t,uint32_t);
extern void audio_uart_buffer_zero(void *,uint32_t,uint32_t);
extern uint8_t audio_uart_device_role_get(void);
extern uint32_t audio_system_alert_command_45a8ee(uint32_t,uint32_t,uint32_t,uint32_t);
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,
                               uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);

static const char module[]="terminal.pb";
static const char path[]=G2_STOCK_ROOT "\\app\\gui\\terminal\\terminal_pb_msg_handler.c";
static const char function[]="terminal_action_query";
#if G2_FW_AT_LEAST(2, 3, 0, 24)
static const char rx[]="terminal rx query: session=%lu query_id=%lu options=%u question_len=%u";
static const char rx_short[]="[terminal.pb]terminal rx query: session=%lu query_id=%lu options=%u question_len=%u";
static const char question[]="terminal rx query question: \"%.*s\"";
static const char question_short[]="[terminal.pb]terminal rx query question: \"%.*s\"";
static const char option_230[]="terminal rx query option[%u]: option_id=%lu text_len=%u text=\"%.*s\"";
static const char option_230_short[]="[terminal.pb]terminal rx query option[%u]: option_id=%lu text_len=%u text=\"%.*s\"";
static const char mismatch[]="terminal query session mismatch: rx=%lu current=%lu";
static const char mismatch_short[]="[terminal.pb]terminal query session mismatch: rx=%lu current=%lu";
extern uint8_t audio_td_state[];

static uint16_t u16(const uint8_t *p) { return *(const uint16_t *)(const void *)p; }
static uint32_t u32(const uint8_t *p) { return *(const uint32_t *)(const void *)p; }

/* 2.3.0.24 0x6079bc: query (id +0, question +4/+6, options +0x406, 0x88-byte options from +0x408, session
 * +0x848) for the current session only; stored as the session struct, then shown on the main page (18), the
 * session-list page re-binds the content ring and opens the session (32), or the terminal is started. */
uint32_t audio_terminal_command_5e9900(const void *payload,uint32_t length) {
    (void)length;
    const uint8_t *p=payload;
    if(p!=0) {
        if((audio_log_flags()&2u)!=0u)
            audio_log_extended(3u,module,path,function,433u,rx,u32(p+0x848u),u32(p),u16(p+0x406u),u16(p+4u));
        if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
            (void)compressed_log_output(0x0d000000u,rx_short,rx_short,u32(p+0x848u),u32(p),u16(p+0x406u),u16(p+4u));
        if((audio_log_flags()&2u)!=0u)
            audio_log_extended(3u,module,path,function,435u,question,u16(p+4u),p+6u);
        if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
            (void)compressed_log_output(0x0c800000u,question_short,question_short,u16(p+4u),p+6u);
        uint32_t count=u16(p+0x406u);
        if(count>=9u) count=8u;
        for(uint32_t i=0u;i<count;++i) {
            const uint8_t *row=p+i*0x88u;
            if((audio_log_flags()&2u)!=0u)
                audio_log_extended(3u,module,path,function,445u,option_230,i,u32(row+0x408u),
                                   u16(row+0x40cu),u16(row+0x40cu),row+0x40eu);
            if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
                (void)compressed_log_output(0x0d400000u,option_230_short,option_230_short,i,u32(row+0x408u),
                                            u16(row+0x40cu),u16(row+0x40cu),row+0x40eu);
        }
    }
    if(p==0) return UINT32_MAX;
    if(u32(p+0x848u)!=u32(audio_td_state+0x9534u)) {
        if((audio_log_flags()&2u)!=0u)
            audio_log_extended(1u,module,path,function,454u,mismatch,u32(p+0x848u),u32(audio_td_state+0x9534u));
        if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
            (void)compressed_log_output(0x04800000u,mismatch_short,mismatch_short,u32(p+0x848u),
                                        u32(audio_td_state+0x9534u));
        return UINT32_MAX;
    }
    (void)audio_td_session_struct_copy_out(payload);
    if(audio_terminal_display_queue_handle==0u || audio_terminal_ui_mode==0u) {
        if(audio_uart_device_role_get()==1u)
            (void)audio_system_alert_command_45a8ee(48u,0u,0u,0u);
        return 0u;
    }
    if(audio_terminal_ui_mode==11u) {
        if(u32(audio_td_state+0x9254u)!=u32(p+0x848u)) {
            audio_uart_buffer_zero(audio_td_state+0x1050u,0x820cu,0u);
            *(uint32_t *)(void *)(audio_td_state+0x9254u)=u32(p+0x848u);
        }
        (void)audio_terminal_request_display(32u,u32(p+0x848u));
        return 0u;
    }
    (void)audio_terminal_request_display(18u,0u);
    return 0u;
}
#else
static const char ignored[]="ignore terminal query outside main page: ui=%d state=%d session=%lu";
static const char ignored_short[]="[terminal.pb]ignore terminal query outside main page: ui=%d state=%d session=%lu";
static const char query[]="query";
static const char received[]="recv terminal query id=%d: question=%s";
static const char received_short[]="[terminal.pb]recv terminal query id=%d: question=%s";
static const char option[]="option[%d(id=%u)]:%s";
static const char option_short[]="[terminal.pb]option[%d(id=%u)]:%s";

static uint16_t load_u16(const uint8_t *p) {
    return (uint16_t)((uint16_t)p[0]|((uint16_t)p[1]<<8));
}
static uint32_t load_u32(const uint8_t *p) {
    return (uint32_t)p[0]|((uint32_t)p[1]<<8)|
           ((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);
}

uint32_t audio_terminal_command_5e9900(const void *payload,uint32_t length) {
    (void)length;
    if(payload==0) return UINT32_MAX;
    const uint8_t *p=payload;
    uint32_t session=load_u32(p+0x848u);
    if(audio_terminal_display_queue_handle==0u || audio_terminal_ui_mode!=7u) {
        uint32_t has_queue=audio_terminal_display_queue_handle!=0u;
        if((audio_log_flags()&2u)!=0u)
            audio_log_extended(2u,module,path,function,G2_FW_SINCE(2, 2, 9, 22, 638u, 628u),ignored,
                               has_queue,audio_terminal_ui_mode,session);
        if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
            (void)compressed_log_output(0x08c00000u,ignored_short,ignored_short,
                                        has_queue,audio_terminal_ui_mode,session);
        return 0u;
    }
    if(audio_terminal_message_session_matches(session,query)==0u) return 0u;
    (void)audio_td_session_struct_copy_out(payload);
    uint32_t query_id=load_u32(p);
    if((audio_log_flags()&2u)!=0u)
        audio_log_extended(3u,module,path,function,G2_FW_SINCE(2, 2, 9, 22, 646u, 636u),received,query_id,p+6u);
    if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
        (void)compressed_log_output(0x0c800000u,received_short,received_short,
                                    query_id,p+6u);
    uint32_t count=load_u16(p+0x406u);
    for(uint32_t i=0u;i<count;++i) {
        const uint8_t *row=p+i*0x88u;
        uint32_t option_id=load_u32(row+0x408u);
        if((audio_log_flags()&2u)!=0u)
            audio_log_extended(3u,module,path,function,G2_FW_SINCE(2, 2, 9, 22, 648u, 638u),option,
                               i,option_id,row+0x40eu);
        if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
            (void)compressed_log_output(0x0cc00000u,option_short,option_short,
                                        i,option_id,row+0x40eu);
    }
    (void)audio_terminal_request_display(21u,0u);
    return 0u;
}
#endif
