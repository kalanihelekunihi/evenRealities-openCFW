/* Native _anccAttrHandler 0x4bf228. Product ANCC/cache RAM remains typed.
 * This preserves the native two-stage parser and its exact callback order. */
#include <stdint.h>
#include "../../include/g2_fw_version.h"
extern uint8_t audio_ble_ancc_state[]; /* 0x200695c8 */
extern uint8_t audio_ble_ancc_cache[]; /* 0x2006ddd4 */
extern void audio_uart_buffer_zero(void *,uint32_t,uint32_t);
extern void *audio_queue_copy_bytes(void *,const void *,uint32_t);
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,...);
extern uint8_t audio_ble_ancc_whitelist_type_4d67b8(const uint8_t *);
extern uint32_t audio_ble_ancc_not_whitelisted_4d71bc(const uint8_t *,const uint8_t *);
extern void audio_ble_ancc_send_complete_4bedac(const uint8_t *,uint32_t);
extern void audio_ble_ancc_reset_state_machine(void);
extern void audio_ble_ancc_attr_callback_4bf06c(uint8_t *);
extern void audio_ble_ancc_perform_action_4beb82(uint32_t,uint32_t,uint32_t);
static const char module[]="ble.ancc";
static const char path[]=G2_STOCK_ROOT "\\platform\\ble\\profiles\\ancc\\profile_ancc.c";
static const char fn[]="_anccAttrHandler";
static uint16_t rd16(const uint8_t *p){return (uint16_t)p[0]|((uint16_t)p[1]<<8);}
static uint32_t rd32(const uint8_t *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|
    ((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static void wr16(uint8_t *p,uint16_t v){p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);}
static void wr32(uint8_t *p,uint32_t v){for(uint32_t i=0;i<4u;++i)p[i]=(uint8_t)(v>>(i*8u));}
static void log0(uint8_t level,uint32_t line,const char *plain,uint32_t code,const char *compact){
    if(audio_log_flags()&2u)audio_log_extended(level,module,path,fn,line,plain);
    if((audio_log_flags()&1u)||(audio_log_flags()&4u))
        (void)compressed_log_output(code,compact,compact);
}
static void log1(uint8_t level,uint32_t line,const char *plain,uint32_t code,const char *compact,uint32_t value){
    if(audio_log_flags()&2u)audio_log_extended(level,module,path,fn,line,plain,value);
    if((audio_log_flags()&1u)||(audio_log_flags()&4u))
        (void)compressed_log_output(code,compact,compact,value);
}
static void log2(uint8_t level,uint32_t line,const char *plain,uint32_t code,const char *compact,
                 const uint8_t *a,const uint8_t *b){
    if(audio_log_flags()&2u)audio_log_extended(level,module,path,fn,line,plain,a,b);
    if((audio_log_flags()&1u)||(audio_log_flags()&4u))
        (void)compressed_log_output(code,compact,compact,a,b);
}

#if G2_FW_AT_LEAST(2, 2, 7, 14)
static const char fn_app[]="_anccParseAppAttributes";
static void log0f(const char *f,uint8_t level,uint32_t line,const char *plain,uint32_t code,const char *compact){
    if(audio_log_flags()&2u)audio_log_extended(level,module,path,f,line,plain);
    if((audio_log_flags()&1u)||(audio_log_flags()&4u))
        (void)compressed_log_output(code,compact,compact);
}
static void log1f(const char *f,uint8_t level,uint32_t line,const char *plain,uint32_t code,const char *compact,uint32_t value){
    if(audio_log_flags()&2u)audio_log_extended(level,module,path,f,line,plain,value);
    if((audio_log_flags()&1u)||(audio_log_flags()&4u))
        (void)compressed_log_output(code,compact,compact,value);
}
static void log2f(const char *f,uint8_t level,uint32_t line,const char *plain,uint32_t code,const char *compact,
                  const uint8_t *a,const uint8_t *b){
    if(audio_log_flags()&2u)audio_log_extended(level,module,path,f,line,plain,a,b);
    if((audio_log_flags()&1u)||(audio_log_flags()&4u))
        (void)compressed_log_output(code,compact,compact,a,b);
}
/* 2.2.7.14 0x4c32dc: bounded NUL-terminated copy. */
static void ancc_copy_cstr(uint8_t *dst,uint16_t cap,const uint8_t *src,uint16_t len){
    if(dst==0||cap==0u)return;
    if(src==0){dst[0]=0u;return;}
    if(len>=cap)len=(uint16_t)(cap-1u);
    audio_queue_copy_bytes(dst,src,len);
    dst[len]=0u;
}
#if G2_FW_AT_LEAST(2, 3, 0, 24)
/* 2.3.0.24 0x4d7cd2 to 0x4d8320 (nine new functions): ANCS stale/duplicate notification filter. The fingerprint rings live
 * right after the 0x400 reassembly buffer: state +0x75c missed-call u32[64], +0x85c normal u32[64],
 * +0x95c/+0x95d missed count/head, +0x95e/+0x95f normal count/head (ancc_runtime_state.c). */
extern uint32_t audio_ble_radio_crc_local_4d34f8(const void *,uint32_t,const uint32_t *);
extern uint32_t service_time_calendar_to_epoch_wrapper(const void *);
extern int32_t service_time_current_epoch_get(void);
#define ANCC_FP_MISSED 0x75cu
#define ANCC_FP_NORMAL 0x85cu
#define ANCC_FP_MISSED_COUNT 0x95cu
#define ANCC_FP_MISSED_HEAD 0x95du
#define ANCC_FP_NORMAL_COUNT 0x95eu
#define ANCC_FP_NORMAL_HEAD 0x95fu
#define ANCC_STALE_SECONDS 1801u
static const char fn_missed[]="_anccShouldFilterMissedCall";
static const char fn_normal[]="_anccShouldFilterNormalNotification";
static void flt_log1(const char *f,uint8_t level,uint32_t line,const char *plain,uint32_t code,const char *compact,
                     uint32_t a){
    if(audio_log_flags()&2u)audio_log_extended(level,module,path,f,line,plain,a);
    if((audio_log_flags()&1u)||(audio_log_flags()&4u))
        (void)compressed_log_output(code,compact,compact,a);
}
static void flt_log1p(const char *f,uint8_t level,uint32_t line,const char *plain,uint32_t code,const char *compact,
                      const uint8_t *a){
    if(audio_log_flags()&2u)audio_log_extended(level,module,path,f,line,plain,a);
    if((audio_log_flags()&1u)||(audio_log_flags()&4u))
        (void)compressed_log_output(code,compact,compact,a);
}
static void flt_log2(const char *f,uint8_t level,uint32_t line,const char *plain,uint32_t code,const char *compact,
                     uint32_t a,uint32_t b){
    if(audio_log_flags()&2u)audio_log_extended(level,module,path,f,line,plain,a,b);
    if((audio_log_flags()&1u)||(audio_log_flags()&4u))
        (void)compressed_log_output(code,compact,compact,a,b);
}
static void flt_log4(const char *f,uint8_t level,uint32_t line,const char *plain,uint32_t code,const char *compact,
                     uint32_t a,uint32_t b,uint32_t c,uint32_t d){
    if(audio_log_flags()&2u)audio_log_extended(level,module,path,f,line,plain,a,b,c,d);
    if((audio_log_flags()&1u)||(audio_log_flags()&4u))
        (void)compressed_log_output(code,compact,compact,a,b,c,d);
}
/* 2.3.0.24 0x4d7cd2: bounded strlen. */
static uint16_t ancc_strnlen(const uint8_t *p,uint16_t max){
    uint16_t i=0u;
    while(i<max&&p[i]!=0u)i++;
    return i;
}
/* 2.3.0.24 0x4d7cf8: n decimal digits, all '0'..'9'. */
static uint32_t ancc_digits(const uint8_t *p,uint8_t n,uint32_t *out){
    uint32_t v=0u;
    for(uint8_t i=0u;i<n;++i){
        uint32_t d=(uint32_t)p[i]-48u;
        if(d>=10u)return 0u;
        v=v*10u+d;
    }
    *out=v;return 1u;
}
/* 2.3.0.24 0x4d7d34: ANCS date "YYYYMMDDTHHMMSS" (15 chars) to epoch seconds; days per month from the
 * stock ROM table, +1 for February when the year is a multiple of 4. */
static uint32_t ancc_parse_date(const uint8_t *d,uint32_t *epoch){
    static const uint8_t mdays[12]={31u,28u,31u,30u,31u,30u,31u,31u,30u,31u,30u,31u};
    uint32_t year,month,day,hour,minute,second;
    if(d==0||epoch==0)return 0u;
    if(ancc_strnlen(d,16u)!=15u||d[8]!=(uint8_t)'T')return 0u;
    if(!ancc_digits(d,4u,&year)||!ancc_digits(d+4,2u,&month)||!ancc_digits(d+6,2u,&day)||
       !ancc_digits(d+9,2u,&hour)||!ancc_digits(d+11,2u,&minute)||!ancc_digits(d+13,2u,&second))return 0u;
    if(year-2000u>=100u||month==0u||month>=13u||hour>=24u||minute>=60u||second>=60u)return 0u;
    uint8_t dim=mdays[month-1u];
    if(month==2u&&(year&3u)==0u)dim=(uint8_t)(dim+1u);
    if(day==0u||day>dim)return 0u;
    uint32_t t[10]={0u}; /* am_hal_rtc_time_t: +12 year-2000, +16 month, +20 day, +24 h, +28 m, +32 s */
    t[3]=year-2000u;t[4]=month;t[5]=day;t[6]=hour;t[7]=minute;t[8]=second;
    *epoch=service_time_calendar_to_epoch_wrapper(t);
    return 1u;
}
/* 2.3.0.24 0x4d7e44: CRC32 over the u16 length, then the bytes. */
static uint32_t ancc_fp_add(uint32_t crc,const uint8_t *p,uint16_t len){
    const uint8_t l[2]={(uint8_t)len,(uint8_t)(len>>8)};
    crc=audio_ble_radio_crc_local_4d34f8(l,2u,&crc);
    if(len!=0u)crc=audio_ble_radio_crc_local_4d34f8(p,len,&crc);
    return crc;
}
/* 2.3.0.24 0x4d7e82 (missed call) and 0x4d809c (normal): category, app id, date, title
 * [, subtitle, message]. */
static uint32_t ancc_fingerprint(const uint8_t *c,uint32_t normal){
    uint32_t crc=audio_ble_radio_crc_local_4d34f8(c+4u,1u,0);
    crc=ancc_fp_add(crc,c+8u,ancc_strnlen(c+8u,64u));
    crc=ancc_fp_add(crc,c+0x2e8u,ancc_strnlen(c+0x2e8u,16u));
    crc=ancc_fp_add(crc,c+0x68u,ancc_strnlen(c+0x68u,64u));
    if(normal){
        crc=ancc_fp_add(crc,c+0xa8u,ancc_strnlen(c+0xa8u,64u));
        crc=ancc_fp_add(crc,c+0xe8u,ancc_strnlen(c+0xe8u,512u));
    }
    return crc;
}
static uint32_t ancc_time_valid(uint32_t now){return now-1704067200u<2398377600u;} /* 2024-01-01 .. 2100-01-01 */
/* Returns 1 when fp is already in the ring, else records it (64 entries, oldest overwritten). */
static uint32_t ancc_fp_seen(uint8_t *s,uint32_t ring,uint32_t count_at,uint32_t head_at,uint32_t fp){
    for(uint8_t i=0u;i<s[count_at];++i)if(rd32(s+ring+4u*i)==fp)return 1u;
    wr32(s+ring+4u*s[head_at],fp);
    s[head_at]=(uint8_t)((s[head_at]+1u)&63u);
    if(s[count_at]<64u)s[count_at]=(uint8_t)(s[count_at]+1u);
    return 0u;
}
/* 2.3.0.24 0x4d7ee0 _anccShouldFilterMissedCall */
static uint32_t ancc_should_filter_missed(const uint8_t *c){
    uint8_t *s=audio_ble_ancc_state;
    uint32_t ts;
    if(c[4u]!=2u)return 0u;
    if(!ancc_parse_date(c+0x2e8u,&ts)){
        flt_log1p(fn_missed,2u,652u,"Missed-call filter bypassed: invalid date '%s'",0x08400000u,
                  "[ble.ancc]Missed-call filter bypassed: invalid date '%s'",c+0x2e8u);
        return 0u;
    }
    uint32_t now=(uint32_t)service_time_current_epoch_get();
    if(ancc_time_valid(now)&&ts<now&&now-ts>=ANCC_STALE_SECONDS){
        flt_log2(fn_missed,3u,664u,"Drop stale missed call: uid=%lu, age=%lu seconds",0x0c800000u,
                 "[ble.ancc]Drop stale missed call: uid=%lu, age=%lu seconds",rd32(c),now-ts);
        return 1u;
    }
    uint32_t fp=ancc_fingerprint(c,0u);
    if(ancc_fp_seen(s,ANCC_FP_MISSED,ANCC_FP_MISSED_COUNT,ANCC_FP_MISSED_HEAD,fp)){
        flt_log2(fn_missed,3u,674u,"Drop duplicate missed call: uid=%lu, fingerprint=0x%08lx",0x0c800000u,
                 "[ble.ancc]Drop duplicate missed call: uid=%lu, fingerprint=0x%08lx",rd32(c),fp);
        return 1u;
    }
    return 0u;
}
/* 2.3.0.24 0x4d8130 _anccShouldFilterNormalNotification: only added (event 0) or modified (1)
 * notifications outside the call categories; the age check applies to added ones. */
static uint32_t ancc_should_filter_normal(const uint8_t *c){
    uint8_t *s=audio_ble_ancc_state;
    if(c[4u]==1u||c[4u]==2u)return 0u;
    if(c[5u]!=0u&&c[5u]!=1u)return 0u;
    if(c[5u]==0u){
        uint32_t ts;
        if(ancc_parse_date(c+0x2e8u,&ts)){
            uint32_t now=(uint32_t)service_time_current_epoch_get();
            if(ancc_time_valid(now)&&ts<now&&now-ts>=ANCC_STALE_SECONDS){
                flt_log4(fn_normal,3u,729u,"Drop stale ANCS notification: uid=%lu, event=%u, flags=0x%02x, age=%lu",
                         0x0d000000u,"[ble.ancc]Drop stale ANCS notification: uid=%lu, event=%u, flags=0x%02x, age=%lu",
                         rd32(c),c[5u],c[6u],now-ts);
                return 1u;
            }
        }else{
            flt_log1(fn_normal,4u,734u,"ANCS time filter bypassed: uid=%lu, invalid date",0x10400000u,
                     "[ble.ancc]ANCS time filter bypassed: uid=%lu, invalid date",rd32(c));
        }
    }
    uint32_t fp=ancc_fingerprint(c,1u);
    if(ancc_fp_seen(s,ANCC_FP_NORMAL,ANCC_FP_NORMAL_COUNT,ANCC_FP_NORMAL_HEAD,fp)){
        flt_log4(fn_normal,3u,745u,"Drop duplicate ANCS notification: uid=%lu, event=%u, flags=0x%02x, fingerprint=0x%08lx",
                 0x0d000000u,"[ble.ancc]Drop duplicate ANCS notification: uid=%lu, event=%u, flags=0x%02x, fingerprint=0x%08lx",
                 rd32(c),c[5u],c[6u],fp);
        return 1u;
    }
    return 0u;
}
/* 2.3.0.24 0x4d8320: missed calls (category 2) and everything else. */
static uint32_t ancc_should_filter(const uint8_t *c){
    return c[4u]==2u?ancc_should_filter_missed(c):ancc_should_filter_normal(c);
}
#endif
/* 2.2.9.22 0x4d474c: log lines only (+4). */
/* 2.3.0.24 0x4d8530 (_anccAttrHandler row, stock _anccParseAppAttributes): notify/sched apps go through
 * the ANCS filter before the complete-notification message. */
/* 2.2.7.14 0x4c34d0 _anccParseAppAttributes: app attribute response buffered at +0x35c
 * (count +0x0c); every length is checked against the buffered count. */
static uint32_t ancc_parse_app_attributes(void){
    uint8_t *s=audio_ble_ancc_state;
    uint8_t *cache=audio_ble_ancc_cache;
    const uint8_t *buf=s+0x35cu;
    uint16_t count=rd16(s+0x0cu);
    uint16_t i=1u;
    while(i<count&&buf[i]!=0u)i++;
    if(i>=count)return 0u;
    ancc_copy_cstr(s+0x31cu,64u,buf+1u,(uint16_t)(i-1u));
    i++;
    if(count<(uint32_t)i+3u)return 0u;
    uint8_t attr_id=buf[i];
    uint16_t attr_len=(uint16_t)(buf[i+1u]|(buf[i+2u]<<8));
    i=(uint16_t)(i+3u);
    if(attr_id!=0u){
        log1f(fn_app,2u,G2_FW_SINCE(2, 3, 0, 24, 889u, G2_FW_SINCE(2, 2, 10, 10, 652u, G2_FW_SINCE(2, 2, 9, 22, 642u, 638u))),"Unsupported ANCS app attribute id: %u",0x08400000u,
              "[ble.ancc]Unsupported ANCS app attribute id: %u",attr_id);
        audio_ble_ancc_reset_state_machine();return 1u;
    }
    if(count<(uint32_t)attr_len+i)return 0u;
    ancc_copy_cstr(cache+0x48u,32u,buf+i,attr_len);
    uint8_t type=(cache[5u]==0u||cache[5u]==1u) ? audio_ble_ancc_whitelist_type_4d67b8(cache+8u) : 2u;
    log1f(fn_app,4u,G2_FW_SINCE(2, 3, 0, 24, 908u, G2_FW_SINCE(2, 2, 10, 10, 671u, G2_FW_SINCE(2, 2, 9, 22, 661u, 657u))),"appType is %d",0x10400000u,"[ble.ancc]appType is %d",type);
    if(type==1u){
        log2f(fn_app,3u,G2_FW_SINCE(2, 3, 0, 24, 921u, G2_FW_SINCE(2, 2, 10, 10, 684u, G2_FW_SINCE(2, 2, 9, 22, 674u, 670u))),"ANCS app(%s) name(%s) not on whitelist, ignore!!!!",0x0c800000u,
              "[ble.ancc]ANCS app(%s) name(%s) not on whitelist, ignore!!!!",cache+8u,cache+0x48u);
        audio_ble_ancc_not_whitelisted_4d71bc(cache+8u,cache+0x48u);
        audio_uart_buffer_zero(cache,0x2fcu,0u);
        audio_ble_ancc_reset_state_machine();return 1u;
    }
    if(type==2u||type==3u){
        if(type==3u)
            log2f(fn_app,3u,G2_FW_SINCE(2, 3, 0, 24, 916u, G2_FW_SINCE(2, 2, 10, 10, 679u, G2_FW_SINCE(2, 2, 9, 22, 669u, 665u))),"ANCS app(%s) name(%s) is on whitelist sched",0x0c800000u,
                  "[ble.ancc]ANCS app(%s) name(%s) is on whitelist sched",cache+8u,cache+0x48u);
        else
            log2f(fn_app,3u,G2_FW_SINCE(2, 3, 0, 24, 911u, G2_FW_SINCE(2, 2, 10, 10, 674u, G2_FW_SINCE(2, 2, 9, 22, 664u, 660u))),"ANCS app(%s) name(%s) is on whitelist notify",0x0c800000u,
                  "[ble.ancc]ANCS app(%s) name(%s) is on whitelist notify",cache+8u,cache+0x48u);
#if G2_FW_AT_LEAST(2, 3, 0, 24)
        if(!ancc_should_filter(cache))
#endif
        audio_ble_ancc_send_complete_4bedac(cache,0x2fcu);
        audio_uart_buffer_zero(cache,0x2fcu,0u);
        log0f(fn_app,4u,G2_FW_SINCE(2, 3, 0, 24, 942u, G2_FW_SINCE(2, 2, 10, 10, 703u, G2_FW_SINCE(2, 2, 9, 22, 693u, 689u))),"Resetting state machine after app attribute processing",0x10000000u,
              "[ble.ancc]Resetting state machine after app attribute processing");
        audio_ble_ancc_reset_state_machine();return 1u;
    }
    log0f(fn_app,3u,G2_FW_SINCE(2, 3, 0, 24, 929u, G2_FW_SINCE(2, 2, 10, 10, 692u, G2_FW_SINCE(2, 2, 9, 22, 682u, 678u))),"unknown appType, ignore!!!!",0x0c800000u,"[ble.ancc]unknown appType, ignore!!!!");
    audio_ble_ancc_reset_state_machine();return 1u;
}
/* 2.2.9.22 0x4d4ac0: log lines only (716/801/847). */
/* 2.2.7.14 0x4c3844 _anccAttrHandler: 0x400-byte reassembly buffer; app attribute
 * responses are reassembled (state 3) and parsed by _anccParseAppAttributes. */
/* 2.3.0.24 0x4d88b0 (FUN_004c3844): profile_ancc.c log lines only */
uint32_t audio_ble_ancc_attr_handler_4bf228(const uint8_t *input,uint16_t length){
    if(input==0||length==0u){audio_ble_ancc_reset_state_machine();return 0u;}
    uint8_t *s=audio_ble_ancc_state;
    uint8_t state=s[10u];
    if(state==0u){
        s[0x16u]=input[0u];
        if(s[0x16u]==0u){
            if(length<5u){
                log1(2u,G2_FW_SINCE(2, 3, 0, 24, 965u, G2_FW_SINCE(2, 2, 10, 10, 726u, G2_FW_SINCE(2, 2, 9, 22, 716u, 712u))),"ANCS notification attribute response too short: %u",0x08400000u,
                     "[ble.ancc]ANCS notification attribute response too short: %u",length);
                audio_ble_ancc_reset_state_machine();return 0u;
            }
            wr32(s+0x18u,rd32(input+1u));
            wr16(s+0xeu,(uint16_t)(rd16(s+0xeu)+4u+1u));
            s[10u]=1u;s[0x12u]=0u;wr16(s+0x14u,0u);
            uint16_t n=length<0x401u?length:0u;
            audio_uart_buffer_zero(s+0x35cu,0x400u,0u);
            wr16(s+0x0cu,0u);
            for(uint16_t i=0;i<n;++i){s[0x35cu+rd16(s+0x0cu)]=input[i];wr16(s+0x0cu,(uint16_t)(rd16(s+0x0cu)+1u));}
        }else if(s[0x16u]==1u){
            uint16_t n=length<0x401u?length:0x400u;
            audio_uart_buffer_zero(s+0x35cu,0x400u,0u);
            audio_queue_copy_bytes(s+0x35cu,input,n);
            wr16(s+0x0cu,n);
            s[10u]=3u;
            (void)ancc_parse_app_attributes();
            return 0u;
        }else return 0u;
    }else if(state==2u){
        if((uint32_t)rd16(s+0x0cu)+(uint32_t)length>=0x401u){
            s[10u]=0u;wr16(s+0xeu,0u);wr16(s+0x0cu,0u);return 0u;
        }
        for(uint16_t i=0;i<length;++i){s[0x35cu+rd16(s+0x0cu)]=input[i];wr16(s+0x0cu,(uint16_t)(rd16(s+0x0cu)+1u));}
        s[10u]=1u;return 1u;
    }else if(state==3u){
        if((uint32_t)rd16(s+0x0cu)+(uint32_t)length>=0x401u){
            log1(2u,G2_FW_SINCE(2, 3, 0, 24, 1096u, G2_FW_SINCE(2, 2, 10, 10, 857u, G2_FW_SINCE(2, 2, 9, 22, 847u, 843u))),"ANCS app attribute response overflow: %u",0x08400000u,
                 "[ble.ancc]ANCS app attribute response overflow: %u",length);
            audio_ble_ancc_reset_state_machine();return 0u;
        }
        audio_queue_copy_bytes(s+0x35cu+rd16(s+0x0cu),input,length);
        wr16(s+0x0cu,(uint16_t)(rd16(s+0x0cu)+length));
        (void)ancc_parse_app_attributes();
        return 0u;
    }else if(state!=1u)return 0u;
    uint16_t count=rd16(s+0x0cu),offset=rd16(s+0xeu);
    if((int32_t)((uint32_t)count-(uint32_t)offset)<3){s[10u]=2u;return 0u;}
    s[0x12u]=s[0x35cu+offset];
    uint16_t attr_len=rd16(s+0x35cu+offset+1u);wr16(s+0x10u,attr_len);
    if((int32_t)(((uint32_t)count-(uint32_t)offset)-3u)<(int32_t)(uint32_t)attr_len){s[10u]=2u;return 0u;}
    wr16(s+0x14u,(uint16_t)(rd16(s+0x14u)+1u));
    wr16(s+0xeu,(uint16_t)(offset+3u));
    audio_ble_ancc_attr_callback_4bf06c(s+8u);
    wr16(s+0xeu,(uint16_t)(rd16(s+0xeu)+rd16(s+0x10u)));
    if(rd16(s+0x14u)<8u)return 1u;
    log0(4u,G2_FW_SINCE(2, 3, 0, 24, 1050u, G2_FW_SINCE(2, 2, 10, 10, 811u, G2_FW_SINCE(2, 2, 9, 22, 801u, 797u))),"Notification attributes processing completed, resetting state machine",0x10000000u,
         "[ble.ancc]Notification attributes processing completed, resetting state machine");
    audio_ble_ancc_reset_state_machine();
    audio_ble_ancc_perform_action_4beb82(rd32(s+4u),rd32(s+0x18u),1u);
    return 0u;
}
#else
uint32_t audio_ble_ancc_attr_handler_4bf228(const uint8_t *input,uint16_t length){
    uint8_t *s=audio_ble_ancc_state;
    uint8_t *cache=audio_ble_ancc_cache;
    uint8_t state=s[10u];
    if(state==0u){
        uint8_t consumed=0u;
        s[0x16u]=input[0u];
        if(s[0x16u]==0u){
            wr32(s+0x18u,rd32(input+1u));consumed=4u;
        }else if(s[0x16u]==1u){
            while(input[(uint8_t)(consumed+1u)]!=0u){
                s[0x31cu+consumed]=input[(uint8_t)(consumed+1u)];
                consumed=(uint8_t)(consumed+1u);
            }
            s[0x31du+consumed]=0u;
            if(input[(uint8_t)(consumed+2u)]==0u){
                uint16_t name_len=rd16(input+(uint8_t)(consumed+3u));
                audio_uart_buffer_zero(cache+0x48u,0x20u,0u);
                audio_queue_copy_bytes(cache+0x48u,input+(uint8_t)(consumed+5u),name_len);
                cache[0x48u+name_len]=0u;
                uint8_t type=(cache[5u]==0u||cache[5u]==1u) ?
                    audio_ble_ancc_whitelist_type_4d67b8(cache+8u) : 2u;
                static const char type_msg[]="appType is %d";
                static const char type_short[]="[ble.ancc]appType is %d";
                log1(4u,0x256u,type_msg,0x10400000u,type_short,type);
                if(type==1u){
                    static const char msg[]="ANCS app(%s) name(%s) not on whitelist, ignore!!!!";
                    static const char short_msg[]="[ble.ancc]ANCS app(%s) name(%s) not on whitelist, ignore!!!!";
                    log2(3u,0x263u,msg,0x0c800000u,short_msg,cache+8u,cache+0x48u);
                    audio_ble_ancc_not_whitelisted_4d71bc(cache+8u,cache+0x48u);
                    audio_uart_buffer_zero(cache,0x2fcu,0u);
                    audio_ble_ancc_reset_state_machine();return 0u;
                }
                if(type==2u||type==3u){
                    if(type==3u){
                        static const char msg[]="ANCS app(%s) name(%s) is on whitelist sched";
                        static const char short_msg[]="[ble.ancc]ANCS app(%s) name(%s) is on whitelist sched";
                        log2(3u,0x25eu,msg,0x0c800000u,short_msg,cache+8u,cache+0x48u);
                    }else{
                        static const char msg[]="ANCS app(%s) name(%s) is on whitelist notify";
                        static const char short_msg[]="[ble.ancc]ANCS app(%s) name(%s) is on whitelist notify";
                        log2(3u,0x259u,msg,0x0c800000u,short_msg,cache+8u,cache+0x48u);
                    }
                    audio_ble_ancc_send_complete_4bedac(cache,0x2fcu);
                    audio_uart_buffer_zero(cache,0x2fcu,0u);
                    static const char reset[]="Resetting state machine after app attribute processing";
                    static const char reset_short[]="[ble.ancc]Resetting state machine after app attribute processing";
                    log0(4u,0x279u,reset,0x10000000u,reset_short);
                    audio_ble_ancc_reset_state_machine();return 0u;
                }
                static const char unknown[]="unknown appType, ignore!!!!";
                static const char unknown_short[]="[ble.ancc]unknown appType, ignore!!!!";
                log0(3u,0x26cu,unknown,0x0c800000u,unknown_short);
                audio_ble_ancc_reset_state_machine();return 0u;
            }
        }else return 0u;
        wr16(s+0xeu,(uint16_t)(rd16(s+0xeu)+(uint16_t)consumed+1u));
        s[10u]=1u;s[0x12u]=0u;wr16(s+0x14u,0u);
        uint16_t n=length<0x201u?length:0u;
        audio_uart_buffer_zero(s+0x35cu,0x200u,0u);
        wr16(s+0x0cu,0u);
        for(uint16_t i=0;i<n;++i){s[0x35cu+rd16(s+0x0cu)]=input[i];wr16(s+0x0cu,(uint16_t)(rd16(s+0x0cu)+1u));}
    }else if(state==2u){
        if((uint32_t)rd16(s+0x0cu)+(uint32_t)length>0x200u){
            s[10u]=0u;wr16(s+0xeu,0u);wr16(s+0x0cu,0u);return 0u;
        }
        for(uint16_t i=0;i<length;++i){s[0x35cu+rd16(s+0x0cu)]=input[i];wr16(s+0x0cu,(uint16_t)(rd16(s+0x0cu)+1u));}
        s[10u]=1u;return 1u;
    }else if(state>2u)return 0u;
    uint16_t count=rd16(s+0x0cu),offset=rd16(s+0xeu);
    if((int32_t)((uint32_t)count-(uint32_t)offset)<3){s[10u]=2u;return 0u;}
    s[0x12u]=s[0x35cu+offset];
    uint16_t attr_len=rd16(s+0x35cu+offset+1u);wr16(s+0x10u,attr_len);
    if((int32_t)(((uint32_t)count-(uint32_t)offset)-3u)<(int32_t)(uint32_t)attr_len){s[10u]=2u;return 0u;}
    wr16(s+0x14u,(uint16_t)(rd16(s+0x14u)+1u));
    wr16(s+0xeu,(uint16_t)(offset+3u));
    audio_ble_ancc_attr_callback_4bf06c(s+8u);
    wr16(s+0xeu,(uint16_t)(rd16(s+0xeu)+rd16(s+0x10u)));
    if(rd16(s+0x14u)<8u)return 1u;
    static const char done[]="Notification attributes processing completed, resetting state machine";
    static const char done_short[]="[ble.ancc]Notification attributes processing completed, resetting state machine";
    log0(4u,0x2bdu,done,0x10000000u,done_short);
    audio_ble_ancc_reset_state_machine();
    audio_ble_ancc_perform_action_4beb82(rd32(s+4u),rd32(s+0x18u),1u);
    return 0u;
}
#endif
