/* Native _isConnParamsFast 0x476db8 and _isConnParamsSlow 0x476fe2. */
#include <stdint.h>
#include "../../include/g2_fw_version.h"
#if G2_FW_AT_LEAST(2, 2, 9, 22)
static const uint16_t slow_profile[6]={0u,0u,36u,72u,4u,600u}; /* 2.2.9.22 ROM 0x7ae7a4 */
extern const uint8_t audio_ble_msgtx_table[16]; /* 2.2.9.22 ROM 0x7ae7b4 fast profile (latency at +8) */
#else
static const uint16_t slow_profile[6]={0u,0u,72u,84u,4u,600u}; /* ROM 0x784ea0 */
#endif
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);
static const char module[]="ble.param";
static const char path[]=G2_STOCK_ROOT "\\platform\\ble\\app_connect_params.c";
static const char fast_function[]="_isConnParamsFast";
static const char slow_function[]="_isConnParamsSlow";
static const char profile[]="  new:%d,%d(%d)  slow:%d,%d(%d)";
static const char profile_short[]="[ble.param]  new:%d,%d(%d)  slow:%d,%d(%d)";
static const char interval[]="connInterval = %d(%d) ms";
static const char interval_short[]="[ble.param]connInterval = %d(%d) ms";
static const char latency[]="connLatency = %d";
static const char latency_short[]="[ble.param]connLatency = %d";
static const char timeout[]="supTimeout = %d ms";
static const char timeout_short[]="[ble.param]supTimeout = %d ms";
static const char is_fast[]="is fast mode";
static const char is_fast_short[]="[ble.param]is fast mode";
static const char is_slow[]="is slow mode";
static const char is_slow_short[]="[ble.param]is slow mode";
static uint16_t half(const uint8_t *p,uint32_t n) {return (uint16_t)p[n]|(uint16_t)((uint16_t)p[n+1u]<<8);}
static void log_one(const char *function,uint32_t line,uint32_t prefix,
                    const char *text,const char *short_text,uint32_t value) {
    if((audio_log_flags()&2u)!=0u)audio_log_extended(4u,module,path,function,line,text,value);
    if((audio_log_flags()&1u)!=0u||(audio_log_flags()&4u)!=0u)
        (void)compressed_log_output(prefix,short_text,short_text,value);
}
static void log_plain(const char *function,uint32_t line,const char *text,const char *short_text) {
    if((audio_log_flags()&2u)!=0u)audio_log_extended(4u,module,path,function,line,text);
    if((audio_log_flags()&1u)!=0u||(audio_log_flags()&4u)!=0u)
        (void)compressed_log_output(0x10000000u,short_text,short_text);
}
static uint32_t classify(const uint8_t *params,uint32_t threshold,uint32_t slow) {
    const char *function=slow?slow_function:fast_function;
    /* 2.3.0.24 0x47b890 (fast) / 0x47bad8 (slow): every line +84. */
    uint32_t base=slow?G2_FW_SINCE(2, 3, 0, 24, 0x1e4u, G2_FW_SINCE(2, 2, 9, 22, 0x190u, G2_FW_SINCE(2, 2, 7, 14, 0xd8u, 0xd7u)))
                      :G2_FW_SINCE(2, 3, 0, 24, 0x1d0u, G2_FW_SINCE(2, 2, 9, 22, 0x17cu, G2_FW_SINCE(2, 2, 7, 14, 0xc7u, 0xc6u)));
    uint32_t interval_value=half(params,24u),latency_value=half(params,26u),timeout_value=half(params,28u);
    if((audio_log_flags()&2u)!=0u)
        audio_log_extended(4u,module,path,function,base,profile,interval_value,interval_value,
                           latency_value,slow_profile[2],slow_profile[3],slow_profile[4]);
    if((audio_log_flags()&1u)!=0u||(audio_log_flags()&4u)!=0u)
        (void)compressed_log_output(0x11800000u,profile_short,profile_short,
                                    interval_value,interval_value,latency_value,
                                    slow_profile[2],slow_profile[3],slow_profile[4]);
    if((audio_log_flags()&2u)!=0u)
        audio_log_extended(4u,module,path,function,base+3u,interval,
                           (interval_value*1250u)/1000u,24u);
    if((audio_log_flags()&1u)!=0u||(audio_log_flags()&4u)!=0u)
        (void)compressed_log_output(0x10800000u,interval_short,interval_short,
                                    (interval_value*1250u)/1000u,24u);
    log_one(function,base+4u,0x10400000u,latency,latency_short,latency_value);
    log_one(function,base+5u,0x10400000u,timeout,timeout_short,(timeout_value*10000u)/1000u);
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    /* 2.2.9.22 0x47a95a: fast also needs the fast profile's latency. */
    if(interval_value<threshold&&(slow||latency_value==half(audio_ble_msgtx_table,8u))) {
        log_plain(function,slow?G2_FW_SINCE(2, 3, 0, 24, 0x1efu, 0x19bu):G2_FW_SINCE(2, 3, 0, 24, 0x1dbu, 0x187u),is_fast,is_fast_short);
        return 0xa3u;
    }
    log_plain(function,slow?G2_FW_SINCE(2, 3, 0, 24, 0x1ecu, 0x198u):G2_FW_SINCE(2, 3, 0, 24, 0x1deu, 0x18au),is_slow,is_slow_short);
#else
    if(interval_value<threshold) {
        log_plain(function,slow?G2_FW_SINCE(2, 2, 7, 14, 0xe3u, 0xe2u):G2_FW_SINCE(2, 2, 7, 14, 0xcfu, 0xceu),is_fast,is_fast_short);
        return 0xa3u;
    }
    log_plain(function,slow?G2_FW_SINCE(2, 2, 7, 14, 0xe0u, 0xdfu):G2_FW_SINCE(2, 2, 7, 14, 0xd2u, 0xd1u),is_slow,is_slow_short);
#endif
    return 0xa4u;
}
/* Stock 0x476DB8 (_isConnParamsFast) */
uint32_t audio_ble_is_conn_params_fast(const void *params) {
    return classify((const uint8_t *)params,25u,0u);
}
/* 2.2.9.22: _isConnParamsSlow at 0x47AB90 (slow profile, see PROGRESS 09:42). */
/* Stock 0x476FE2 (_isConnParamsSlow) */
uint32_t audio_ble_is_conn_params_slow(const void *params) {
    return classify((const uint8_t *)params,G2_FW_SINCE(2, 2, 9, 22, 36u, 72u),1u);
}
