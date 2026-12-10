/* Apollo terminal_data_recv_handler 0x5e4604. */
#include <stdint.h>
#include "g2_fw_version.h"

extern uint32_t audio_terminal_command_route_5ea028(uint32_t,const void *,uint32_t);
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,
                               uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);

static const char module[]="terminal";
static const char path[]=G2_STOCK_ROOT "\\app\\gui\\terminal\\terminal.c";
static const char function[]="terminal_data_recv_handler";
#if !G2_FW_AT_LEAST(2, 3, 0, 24)
static const char ignore_message[]="ignore terminal query reply from app";
static const char ignore_short[]="[terminal]ignore terminal query reply from app";
#endif
static const char unknown_message[]="unsupported terminal command id=%d";
static const char unknown_short[]="[terminal]unsupported terminal command id=%d";

#if G2_FW_AT_LEAST(2, 3, 0, 24)
/* 2.3.0.24 0x6024fc: fifteen commands (event = table index in terminal_machine_handler 0x6086cc), payload
 * sizes of the 2.3.0.24 messages; the query-reply id 163 is no longer special. */
uint32_t audio_registry_ring_connect_check_5e4604(const uint8_t *command) {
    if(command==0) return UINT32_MAX;
    uint32_t id=command[0],route=0u,length=0u;
    switch(id) {
    case 1u: route=1u;length=0x880u;break;   /* OPEN */
    case 2u: route=2u;length=1u;break;       /* CLOSE */
    case 3u: route=3u;length=516u;break;     /* ASR_RESULT */
    case 4u: route=4u;length=8u;break;       /* SESSION_STATE_UPDATE */
    case 5u: route=5u;length=524u;break;     /* CONTENT_UPSERT */
    case 6u: route=6u;length=2124u;break;    /* QUERY */
    case 7u: route=8u;length=1u;break;       /* ERROR_MSG */
    case 8u: route=9u;length=1448u;break;    /* SESSION_LIST */
    case 9u: route=10u;length=1u;break;      /* SESSION_SWITCH_RESULT */
    case 10u: route=13u;length=4u;break;     /* SESSION_CHANGE */
    case 11u: route=11u;length=1u;break;     /* NEW_SESSION_RESULT */
    case 12u: route=14u;length=8u;break;     /* CONTENT_SYNC */
    case 13u: route=12u;length=4u;break;     /* NEW_SESSION_START */
    case 172u: route=15u;length=4u;break;    /* AGENT_FILTER_SYNC */
    case 255u: route=7u;length=1u;break;     /* HEART_BEAT */
    default:
        if((audio_log_flags()&2u)!=0u)
            audio_log_extended(2u,module,path,function,G2_FW_SINCE(2, 3, 2, 14, 457u, 439u),unknown_message,id);
        if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
            (void)compressed_log_output(0x08400000u,unknown_short,unknown_short,id);
        return UINT32_MAX;
    }
    return audio_terminal_command_route_5ea028(route,command+4u,length);
}
#else
uint32_t audio_registry_ring_connect_check_5e4604(const uint8_t *command) {
    if(command==0) return UINT32_MAX;
    uint32_t id=command[0],route=0u,length=0u;
    switch(id) {
    case 1u: route=1u;length=2u;break;
    case 2u: route=2u;length=2u;break;
    case 3u: route=3u;length=516u;break;
    case 4u: route=4u;length=8u;break;
    case 5u: route=5u;length=532u;break;
    case 6u: route=6u;length=2124u;break;
    case 7u: route=8u;length=1u;break;
    case 8u: route=9u;length=1372u;break;
    case 9u: route=10u;length=1u;break;
    case 10u: route=12u;length=4u;break;
    case 11u: route=11u;length=1u;break;
    case 255u: route=7u;length=1u;break;
    case 163u:
        if((audio_log_flags()&2u)!=0u)
            audio_log_extended(3u,module,path,function,227u,ignore_message);
        if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
            (void)compressed_log_output(0x0c000000u,ignore_short,ignore_short);
        return 0u;
    default:
        if((audio_log_flags()&2u)!=0u)
            audio_log_extended(2u,module,path,function,245u,unknown_message,id);
        if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
            (void)compressed_log_output(0x08400000u,unknown_short,unknown_short,id);
        return UINT32_MAX;
    }
    return audio_terminal_command_route_5ea028(route,command+4u,length);
}
#endif
