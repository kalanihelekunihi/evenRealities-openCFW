/* Apollo terminal_machine_handler 0x5ea028. */
#include <stdint.h>
#include "g2_fw_version.h"

typedef uint32_t (*audio_terminal_command_handler)(const void *,uint32_t);
extern const audio_terminal_command_handler audio_terminal_command_handlers[G2_FW_SINCE(2, 3, 0, 24, 16, 13)]; /* 0x72eb78: pool 0x5ea218; entry0 NULL, entries 1-12 = 0x5e8847..0x5e9f75 */
extern const char *audio_terminal_event_name_5ea004(uint32_t);
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,
                               uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);

static const char module[]="terminal.pb";
static const char path[]=G2_STOCK_ROOT "\\app\\gui\\terminal\\terminal_pb_msg_handler.c";
static const char function[]="terminal_machine_handler";

#if G2_FW_AT_LEAST(2, 3, 0, 24)
static const char received_230[]="recv terminal event=%s";
static const char received_230_short[]="[terminal.pb]recv terminal event=%s";
static const char rejected[]="terminal event rejected: event=%s ret=%d";
static const char rejected_short[]="[terminal.pb]terminal event rejected: event=%s ret=%d";

/* 2.3.0.24 0x6086cc: events 1..15, no invalid/unsupported logs; a handler error is logged. */
uint32_t audio_terminal_command_route_5ea028(uint32_t event,
                                               const void *payload,
                                               uint32_t length) {
    uint32_t id=(uint8_t)event;
    if(id==0u || id>=16u) return UINT32_MAX;
    audio_terminal_command_handler handler=audio_terminal_command_handlers[id];
    if(handler==0) return UINT32_MAX;
    if((audio_log_flags()&2u)!=0u)
        audio_log_extended(3u,module,path,function,777u,received_230,audio_terminal_event_name_5ea004(id));
    if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
        (void)compressed_log_output(0x0c400000u,received_230_short,received_230_short,
                                    audio_terminal_event_name_5ea004(id));
    uint32_t result=handler(payload,length);
    if(result!=0u) {
        if((audio_log_flags()&2u)!=0u)
            audio_log_extended(1u,module,path,function,780u,rejected,audio_terminal_event_name_5ea004(id),result);
        if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
            (void)compressed_log_output(0x04800000u,rejected_short,rejected_short,
                                        audio_terminal_event_name_5ea004(id),result);
    }
    return result;
}
#else
static const char invalid_message[]="invalid terminal event=%d";
static const char invalid_short[]="[terminal.pb]invalid terminal event=%d";
static const char received_message[]="recv terminal event=%d(%s)";
static const char received_short[]="[terminal.pb]recv terminal event=%d(%s)";
static const char unsupported_message[]="unsupported terminal event=%d(%s)";
static const char unsupported_short[]="[terminal.pb]unsupported terminal event=%d(%s)";

uint32_t audio_terminal_command_route_5ea028(uint32_t event,
                                               const void *payload,
                                               uint32_t length) {
    uint32_t id=(uint8_t)event;
    if(id>=13u) {
        if((audio_log_flags()&2u)!=0u)
            audio_log_extended(2u,module,path,function,G2_FW_SINCE(2, 2, 9, 22, 850u, 835u),invalid_message,id);
        if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
            (void)compressed_log_output(0x08400000u,invalid_short,invalid_short,id);
        return UINT32_MAX;
    }
    if((audio_log_flags()&2u)!=0u)
        audio_log_extended(3u,module,path,function,G2_FW_SINCE(2, 2, 9, 22, 854u, 839u),received_message,
                           id,audio_terminal_event_name_5ea004(id));
    if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
        (void)compressed_log_output(0x0c800000u,received_short,received_short,
                                    id,audio_terminal_event_name_5ea004(id));
    audio_terminal_command_handler handler=audio_terminal_command_handlers[id];
    if(handler==0) {
        if((audio_log_flags()&2u)!=0u)
            audio_log_extended(2u,module,path,function,G2_FW_SINCE(2, 2, 9, 22, 858u, 843u),unsupported_message,
                               id,audio_terminal_event_name_5ea004(id));
        if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
            (void)compressed_log_output(0x08800000u,unsupported_short,
                                        unsupported_short,id,
                                        audio_terminal_event_name_5ea004(id));
        return UINT32_MAX;
    }
    return handler(payload,length);
}
#endif
