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
/* 2.2.9.22 0x4d474c: log lines only (+4). */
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
