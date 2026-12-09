/* Native _connectParamReq 0x47761c: peripheral handler and DM gating. */
#include <stdint.h>
#include "../../include/g2_fw_version.h"
extern uint8_t audio_ble_controller[]; /* direct product struct 0x200727f0, native getter returns address */
extern void *audio_ble_dm_conn_params(void); /* native dmGetConnParamPtr 0x46efcc */
extern uint32_t audio_settings_terminal_mode(void); /* native 0x46c630 */
extern void *audio_wsf_msg_alloc(uint16_t); /* native WsfMsgAlloc 0x4bf99e */
extern void audio_wsf_msg_send(uint8_t,void *); /* native WsfMsgSend 0x4bf9ba */
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);
static const char module[]="ble.param";
static const char path[]=G2_STOCK_ROOT "\\platform\\ble\\app_connect_params.c";
#if G2_FW_AT_LEAST(2, 3, 0, 24)
static const char function[]="_connectParamReqPost"; /* 2.3.0.24 ROM 0x7aafb8 */
static const char alloc_failed[]="[CPARAM] req alloc failed (mode=%u gen=%u)";
static const char alloc_failed_short[]="[ble.param][CPARAM] req alloc failed (mode=%u gen=%u)";
#else
static const char function[]="_connectParamReq";
#endif
static const char no_handler[]="_connectParamReq: pBleCb or handlerId is NULL";
static const char no_handler_short[]="[ble.param]_connectParamReq: pBleCb or handlerId is NULL";
static const char no_conn[]="_connectParamReq: no active slave connection, skip";
static const char no_conn_short[]="[ble.param]_connectParamReq: no active slave connection, skip";
#if !G2_FW_AT_LEAST(2, 3, 0, 24) /* 2.3.0.24 dropped the terminal-mode check */
static const char terminal[]="terminal mode is 1, skip slow mode";
static const char terminal_short[]="[ble.param]terminal mode is 1, skip slow mode";
#endif
static void log_skip(uint8_t severity,uint32_t line,uint32_t compressed,
                     const char *message,const char *short_message) {
    if((audio_log_flags()&2u)!=0u)
        audio_log_extended(severity,module,path,function,line,message);
    if((audio_log_flags()&1u)!=0u||(audio_log_flags()&4u)!=0u)
        (void)compressed_log_output(compressed,short_message,short_message);
}
#if G2_FW_AT_LEAST(2, 3, 0, 24)
/* 2.3.0.24 0x47c460 _connectParamReqPost: lines 606/611/616. The message carries the request generation
 * in its header param; 1 when it was sent. The terminal-mode check is gone. */
uint8_t _connectParamReqPost(uint8_t mode,uint16_t gen) {
    uint8_t *controller=audio_ble_controller;
    if(controller==0||controller[0x56u]==0u) {
        log_skip(1u,606u,0x04000000u,no_handler,no_handler_short);
        return 0u;
    }
    if(audio_ble_dm_conn_params()==0) {
        log_skip(2u,611u,0x08000000u,no_conn,no_conn_short);
        return 0u;
    }
    uint8_t *message=(uint8_t *)audio_wsf_msg_alloc(12u);
    if(message==0) {
        if((audio_log_flags()&2u)!=0u)
            audio_log_extended(2u,module,path,function,616u,alloc_failed,mode,gen);
        if((audio_log_flags()&1u)!=0u||(audio_log_flags()&4u)!=0u)
            (void)compressed_log_output(0x08800000u,alloc_failed_short,alloc_failed_short,mode,gen);
        return 0u;
    }
    message[2]=0xb9u;
    message[0]=(uint8_t)gen;message[1]=(uint8_t)(gen>>8);
    message[8]=mode;message[9]=0u;
    audio_wsf_msg_send(controller[0x56u],message);
    return 1u;
}

/* 2.3.0.24 0x47c450: event-loop callback (literal 0x47c451) for the argument mode | gen << 8. */
void _connectParamReqDelayed(uint32_t arg) {
    (void)_connectParamReqPost((uint8_t)arg,(uint16_t)(arg>>8));
}
#else
/* Stock 0x47761C (_connectParamReq) */
/* 2.2.9.22: _connectParamReq at 0x47B474 (see PROGRESS 09:54 stage 2g). */
void audio_ble_connect_param_request(uint8_t mode) {
    uint8_t *controller=audio_ble_controller;
    if(controller==0||controller[0x56u]==0u) {
        log_skip(1u,G2_FW_SINCE(2, 2, 9, 22, 504u, G2_FW_SINCE(2, 2, 7, 14, 289u, 288u)),0x04000000u,no_handler,no_handler_short);
        return;
    }
    if(audio_ble_dm_conn_params()==0) {
        log_skip(2u,G2_FW_SINCE(2, 2, 9, 22, 509u, G2_FW_SINCE(2, 2, 7, 14, 294u, 293u)),0x08000000u,no_conn,no_conn_short);
        return;
    }
    if(audio_settings_terminal_mode()==1u&&mode==0xa4u) {
        log_skip(2u,G2_FW_SINCE(2, 2, 9, 22, 514u, G2_FW_SINCE(2, 2, 7, 14, 299u, 298u)),0x08000000u,terminal,terminal_short);
        return;
    }
    uint8_t *message=(uint8_t *)audio_wsf_msg_alloc(12u);
    if(message!=0) {
        message[2]=0xb9u;
        message[0]=0u;message[1]=0u;
        message[8]=mode;message[9]=0u;
        audio_wsf_msg_send(controller[0x56u],message);
    }
}
#endif
