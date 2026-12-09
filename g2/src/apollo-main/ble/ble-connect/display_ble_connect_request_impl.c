/* Native _connectParamReq_impl 0x47720c: connection profile arbitration,
 * duplicate backoff and WSF event submission. */
#include <stdint.h>
#include "../../include/g2_fw_version.h"
extern void *audio_ble_dm_conn_params(void); /* native 0x46efcc */
extern uint8_t *audio_ble_cached_conn_params; /* pointer cell RAM 0x2007433c */
extern volatile uint8_t audio_ble_connect_request_pending; /* RAM 0x20074f91 */
extern volatile uint8_t audio_ble_current_conn_mode; /* RAM 0x20004542 */
extern volatile uint8_t audio_ble_requested_conn_mode; /* RAM 0x20004541 */
extern volatile uint8_t audio_ble_connect_event_handler; /* RAM 0x20074f8e */
extern uint32_t audio_ble_is_conn_params_slow(const void *); /* native 0x476fe2 */
extern uint32_t audio_ble_is_conn_params_fast(const void *); /* native 0x476db8 */
extern uint32_t audio_event_loop_remove_delayed(void (*)(void)); /* native 0x476ace */
extern void audio_event_loop_push_delayed(void (*)(void),uint32_t,uint32_t); /* native 0x47697e */
extern void audio_ble_connect_param_request(uint8_t); /* native 0x47761c */
extern void *audio_wsf_msg_alloc(uint16_t); /* native 0x4bf99e */
extern void audio_wsf_msg_send(uint8_t,void *); /* native 0x4bf9ba */
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);
static const char module[]="ble.param";
static const char path[]=G2_STOCK_ROOT "\\platform\\ble\\app_connect_params.c";
static const char function[]="_connectParamReq_impl";
static const char invalid[]="_connectParamReq_impl: invalid pCb(%p) or connId, skip";
static const char invalid_short[]="[ble.param]_connectParamReq_impl: invalid pCb(%p) or connId, skip";
static const char mode_message[]="conn_params mode %d actural(%d) hope(%d)";
static const char mode_short[]="[ble.param]conn_params mode %d actural(%d) hope(%d)";
static const char interval[]="connInterval = %d ms";
static const char interval_short[]="[ble.param]connInterval = %d ms";
static const char latency[]="connLatency = %d";
static const char latency_short[]="[ble.param]connLatency = %d";
static const char timeout[]="supTimeout = %d ms";
static const char timeout_short[]="[ble.param]supTimeout = %d ms";
static const char slow_message[]="conn_params mode %d hope Slow ResultStatus(%d) actural(%d)";
static const char slow_short[]="[ble.param]conn_params mode %d hope Slow ResultStatus(%d) actural(%d)";
static const char fast_message[]="conn_params mode %d hope Fast ResultStatus(%d) actural(%d)";
static const char fast_short[]="[ble.param]conn_params mode %d hope Fast ResultStatus(%d) actural(%d)";
#if !G2_FW_AT_LEAST(2, 2, 9, 22) /* 2.2.9.22: "defer: ll procedure in flight" instead */
static const char duplicate[]="conn_params update already in progress, delay duplicate request. mode=%d";
static const char duplicate_short[]="[ble.param]conn_params update already in progress, delay duplicate request. mode=%d";
#endif
static const char update[]="conn_params need updata mode to %d";
static const char update_short[]="[ble.param]conn_params need updata mode to %d";
static uint16_t half(const uint8_t *p,uint32_t n) {return (uint16_t)p[n]|(uint16_t)((uint16_t)p[n+1u]<<8);}
static void log_one(uint8_t severity,uint32_t line,uint32_t mask,uint32_t prefix,
                    const char *text,const char *short_text,uint32_t value) {
    if((audio_log_flags()&2u)!=0u)audio_log_extended(severity,module,path,function,line,text,value);
    if((audio_log_flags()&mask)!=0u)(void)compressed_log_output(prefix,short_text,short_text,value);
}
static void log_three(uint32_t line,const char *text,const char *short_text,
                      uint32_t a,uint32_t b,uint32_t c) {
    if((audio_log_flags()&2u)!=0u)audio_log_extended(4u,module,path,function,line,text,a,b,c);
    if((audio_log_flags()&5u)!=0u)(void)compressed_log_output(0x10c00000u,short_text,short_text,a,b,c);
}
#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* 2.2.9.22 state and helpers (ble/p-04-connect-params/app_connect_params.c). The in-progress cell is
 * audio_ble_connect_request_pending (RAM 0x20077327 in 2.2.9.22). */
extern uint8_t audio_ble_inflight_conn_mode_922;   /* RAM 0x20004d82 */
extern uint32_t audio_ble_inflight_tick_922;       /* RAM 0x20076574 */
extern const uint8_t *audio_ble_msgtx_table_slot;  /* RAM 0x200765a0 selected profile */
extern const uint8_t audio_ble_msgtx_table[16];    /* ROM 0x7ae7b4 fast profile */
extern const uint8_t audio_ble_conn_param_slow_profile_784ea0[16]; /* ROM 0x7ae7a4 slow profile */
extern uint32_t osKernelGetTickCount(void);
extern int32_t APP_BleFastBudgetAcquire(uint8_t link);
extern void APP_BleFastBudgetRelease(uint8_t link);
extern void _bleSlaveConnUpdate(uint8_t mode, void *cb);
static const char stuck[]="[CPARAM] in-progress stuck >%dms (target=%d), resync";
static const char stuck_short[]="[ble.param][CPARAM] in-progress stuck >%dms (target=%d), resync";
static const char defer[]="conn_params defer: ll procedure in flight (target=%d, req=%d)";
static const char defer_short[]="[ble.param]conn_params defer: ll procedure in flight (target=%d, req=%d)";
static const char set_fast[]="conn_params set fast %d %d ##############";
static const char set_fast_short[]="[ble.param]conn_params set fast %d %d ##############";
static const char set_slow[]="conn_params set slow %d %d @@@@@@@@@@@@@@@";
static const char set_slow_short[]="[ble.param]conn_params set slow %d %d @@@@@@@@@@@@@@@";
static const char sent[]="[CPARAM] req sent mode=%d connId=%d";
static const char sent_short[]="[ble.param][CPARAM] req sent mode=%d connId=%d";
static void log_two(uint8_t severity,uint32_t line,uint32_t prefix,const char *text,const char *short_text,
                    uint32_t a,uint32_t b) {
    if((audio_log_flags()&2u)!=0u)audio_log_extended(severity,module,path,function,line,text,a,b);
    if((audio_log_flags()&5u)!=0u)(void)compressed_log_output(prefix,short_text,short_text,a,b);
}
#if G2_FW_AT_LEAST(2, 3, 0, 24)
/* 2.3.0.24: re-armed requests go through the trampoline 0x47c450 and carry the generation. */
extern volatile uint16_t audio_ble_cparam_gen_230;  /* 2.3.0.24 RAM 0x2007835c */
extern void _connectParamReqDelayed(uint32_t arg);   /* 2.3.0.24 0x47c450 */
#define CONNECT_PARAM_REQ_FN ((void (*)(void))_connectParamReqDelayed)
#define CPARAM_ARG(mode) ((uint32_t)(uint8_t)(mode)|((uint32_t)audio_ble_cparam_gen_230<<8))
static const char stale[]="[CPARAM] stale req dropped (gen %u != %u, mode=%u)";
static const char stale_short[]="[ble.param][CPARAM] stale req dropped (gen %u != %u, mode=%u)";
#else
#define CONNECT_PARAM_REQ_FN ((void (*)(void))audio_ble_connect_param_request)
#define CPARAM_ARG(mode) (mode)
#endif
/* 2.2.9.22 0x47ae4c. While an update is on the air (for less than 45 s) the request only re-arms
 * (10 s if it repeats the in-flight mode, else 2/4 s); a mode the link already runs takes or drops
 * link 0's fast budget; a fast request over budget retries after 2 s. Otherwise the profile is
 * selected (fast is always the 0x7ae7b4 profile now) and _bleSlaveConnUpdate is called directly,
 * no longer through an EVEN_CONN_PARAMS_FAST/SLOW message. */
#if G2_FW_AT_LEAST(2, 3, 0, 24)
/* 2.3.0.24 0x47bdb0: a request whose generation is not the newest is dropped (line 510); lines 516..586. */
void audio_ble_connect_param_request_impl(uint8_t mode,uint16_t gen) {
    uint8_t *conn=(uint8_t *)audio_ble_dm_conn_params();
    if(gen!=audio_ble_cparam_gen_230) {
        if((audio_log_flags()&2u)!=0u)
            audio_log_extended(3u,module,path,function,510u,stale,gen,audio_ble_cparam_gen_230,mode);
        if((audio_log_flags()&1u)!=0u||(audio_log_flags()&4u)!=0u)
            (void)compressed_log_output(0x0cc00000u,stale_short,stale_short,gen,audio_ble_cparam_gen_230,mode);
        return;
    }
#else
void audio_ble_connect_param_request_impl(uint8_t mode) {
    uint8_t *conn=(uint8_t *)audio_ble_dm_conn_params();
#endif
    if(conn==0||conn[4u]==0u||conn[4u]>3u) {
        log_one(2u,G2_FW_SINCE(2, 3, 0, 24, 516u, 0x1a6u),5u,0x08400000u,invalid,invalid_short,(uint32_t)(uintptr_t)conn);
        return;
    }
    uint8_t *cached=audio_ble_cached_conn_params;
    log_three(G2_FW_SINCE(2, 3, 0, 24, 520u, 0x1aau),mode_message,mode_short,mode,audio_ble_current_conn_mode,audio_ble_requested_conn_mode);
    log_one(4u,G2_FW_SINCE(2, 3, 0, 24, 521u, 0x1abu),5u,0x10400000u,interval,interval_short,((uint32_t)half(cached,24u)*1250u)/1000u);
    log_one(4u,G2_FW_SINCE(2, 3, 0, 24, 522u, 0x1acu),5u,0x10400000u,latency,latency_short,half(cached,26u));
    log_one(4u,G2_FW_SINCE(2, 3, 0, 24, 523u, 0x1adu),5u,0x10400000u,timeout,timeout_short,((uint32_t)half(cached,28u)*10000u)/1000u);
    if(audio_ble_connect_request_pending!=0u) {
        if(osKernelGetTickCount()-audio_ble_inflight_tick_922<45001u) {
            audio_ble_requested_conn_mode=mode;
            log_two(4u,G2_FW_SINCE(2, 3, 0, 24, 537u, 0x1bbu),0x10800000u,defer,defer_short,audio_ble_inflight_conn_mode_922,mode);
            (void)audio_event_loop_remove_delayed(CONNECT_PARAM_REQ_FN);
            audio_event_loop_push_delayed(CONNECT_PARAM_REQ_FN,CPARAM_ARG(mode),
                                          mode==audio_ble_inflight_conn_mode_922?10000u:(mode==0xa3u?2000u:4000u));
            return;
        }
        log_two(1u,G2_FW_SINCE(2, 3, 0, 24, 531u, 0x1b5u),0x04800000u,stuck,stuck_short,45000u,audio_ble_inflight_conn_mode_922);
        audio_ble_connect_request_pending=0u;
    }
    if(mode==0xa4u) {
        uint8_t status=(uint8_t)audio_ble_is_conn_params_slow(cached);
        log_three(G2_FW_SINCE(2, 3, 0, 24, 548u, 0x1c6u),slow_message,slow_short,mode,audio_ble_current_conn_mode,status);
        if(status==0xa4u) {audio_ble_current_conn_mode=status;APP_BleFastBudgetRelease(0u);return;}
    } else if(mode==0xa3u) {
        uint8_t status=(uint8_t)audio_ble_is_conn_params_fast(cached);
        log_three(G2_FW_SINCE(2, 3, 0, 24, 557u, 0x1cfu),fast_message,fast_short,mode,audio_ble_current_conn_mode,status);
        if(status==0xa3u) {audio_ble_current_conn_mode=status;(void)APP_BleFastBudgetAcquire(0u);return;}
    }
    if(mode==0xa3u&&APP_BleFastBudgetAcquire(0u)!=0) {
        (void)audio_event_loop_remove_delayed(CONNECT_PARAM_REQ_FN);
        audio_event_loop_push_delayed(CONNECT_PARAM_REQ_FN,CPARAM_ARG(mode),2000u);
        return;
    }
    log_one(4u,G2_FW_SINCE(2, 3, 0, 24, 575u, 0x1e1u),5u,0x10400000u,update,update_short,mode);
    if(mode==0xa3u) {
        audio_ble_msgtx_table_slot=audio_ble_msgtx_table;
        log_two(4u,G2_FW_SINCE(2, 3, 0, 24, 581u, 0x1e7u),0x10800000u,set_fast,set_fast_short,half(audio_ble_msgtx_table_slot,4u),
                half(audio_ble_msgtx_table_slot,6u));
    } else {
        audio_ble_msgtx_table_slot=audio_ble_conn_param_slow_profile_784ea0;
        log_two(4u,G2_FW_SINCE(2, 3, 0, 24, 584u, 0x1eau),0x10800000u,set_slow,set_slow_short,half(audio_ble_msgtx_table_slot,4u),
                half(audio_ble_msgtx_table_slot,6u));
    }
    log_two(3u,G2_FW_SINCE(2, 3, 0, 24, 586u, 0x1ecu),0x0c800000u,sent,sent_short,mode,conn[4u]);
    _bleSlaveConnUpdate(mode,conn);
    audio_ble_requested_conn_mode=mode;
}
#else
/* Stock 0x47720C (_connectParamReq_impl) */
void audio_ble_connect_param_request_impl(uint8_t mode) {
    uint8_t *conn=(uint8_t *)audio_ble_dm_conn_params();
    if(conn==0||conn[4u]==0u||conn[4u]>3u) {
        log_one(2u,G2_FW_SINCE(2, 2, 7, 14, 238u, 237u),5u,0x08400000u,invalid,invalid_short,(uint32_t)(uintptr_t)conn);
        audio_ble_connect_request_pending=0u;
        return;
    }
    uint8_t *cached=audio_ble_cached_conn_params;
    log_three(G2_FW_SINCE(2, 2, 7, 14, 243u, 242u),mode_message,mode_short,mode,audio_ble_current_conn_mode,
              audio_ble_requested_conn_mode);
    uint32_t milliseconds=((uint32_t)half(cached,24u)*1250u)/1000u;
    log_one(4u,G2_FW_SINCE(2, 2, 7, 14, 244u, 243u),5u,0x10400000u,interval,interval_short,milliseconds);
    log_one(4u,G2_FW_SINCE(2, 2, 7, 14, 245u, 244u),5u,0x10400000u,latency,latency_short,half(cached,26u));
    log_one(4u,G2_FW_SINCE(2, 2, 7, 14, 246u, 245u),5u,0x10400000u,timeout,timeout_short,
            ((uint32_t)half(cached,28u)*10000u)/1000u);
    if(mode==0xa4u) {
        uint8_t status=(uint8_t)audio_ble_is_conn_params_slow(cached);
        log_three(G2_FW_SINCE(2, 2, 7, 14, 249u, 248u),slow_message,slow_short,mode,audio_ble_current_conn_mode,status);
        if(status==0xa4u) {audio_ble_current_conn_mode=0xa4u;return;}
    } else if(mode==0xa3u) {
        uint8_t status=(uint8_t)audio_ble_is_conn_params_fast(cached);
        log_three(G2_FW_SINCE(2, 2, 7, 14, 256u, 255u),fast_message,fast_short,mode,audio_ble_current_conn_mode,status);
        if(status==0xa3u) {
            audio_ble_current_conn_mode=0xa3u;
            audio_ble_connect_request_pending=0u;
            return;
        }
    }
    if(audio_ble_connect_request_pending!=0u&&mode==audio_ble_requested_conn_mode) {
        log_one(4u,G2_FW_SINCE(2, 2, 7, 14, 266u, 265u),5u,0x10400000u,duplicate,duplicate_short,mode);
        audio_ble_connect_request_pending=0u;
        (void)audio_event_loop_remove_delayed((void (*)(void))audio_ble_connect_param_request);
        audio_event_loop_push_delayed((void (*)(void))audio_ble_connect_param_request,mode,10000u);
        return;
    }
    log_one(4u,G2_FW_SINCE(2, 2, 7, 14, 273u, 272u),5u,0x10400000u,update,update_short,mode);
    audio_ble_connect_request_pending=1u;
    uint8_t *message=(uint8_t *)audio_wsf_msg_alloc(12u);
    if(message!=0) {
        message[2]=mode;
        message[0]=conn[4u];message[1]=0u;
        audio_wsf_msg_send(audio_ble_connect_event_handler,message);
    }
}
#endif
