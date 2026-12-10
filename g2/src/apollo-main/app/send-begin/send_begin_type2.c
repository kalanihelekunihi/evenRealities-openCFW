/* _MasterDisplayCmd_Listener, native 0x45e024. */
#include <stdint.h>
#include "../../include/g2_fw_version.h"
typedef void (*uart_timeout_callback)(uint32_t);
typedef void (*uart_timeout_dispatch)(uint32_t,void *,uint32_t,uint32_t);
extern void audio_uart_timeout_dispatch(uint32_t,void *,uint32_t,uint32_t); /* 0x45ade8 */
extern uint32_t audio_uart_timeout_submit(uart_timeout_dispatch,uint32_t,void *,uint32_t,uint32_t); /* 0x491184: bl at 0x45e1a4 when word 20 != 0 */
extern int32_t audio_uart_slave_display_start(uint32_t,const void *,uint32_t); /* 0x4441ec */
extern int32_t audio_uart_slave_display_refresh(uint32_t,const void *,uint32_t); /* 0x4442d0 */
extern int32_t audio_uart_slave_display_stop(uint32_t,const void *,uint32_t); /* 0x4443cc */
extern int32_t audio_uart_slave_display_control(const void *,uint32_t); /* 0x4444b8 */
extern void audio_file_heap_free(void *);
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,
                               uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);
static const char module[]="sync.module.framework";
static const char source[]=G2_STOCK_ROOT "\\framework\\sync\\sync_framework.c";
static const char fn[]="_MasterDisplayCmd_Listener";
static const char e_null[]="msg data is null,timeout resource release";
static const char c_null[]="[sync.module.framework]msg data is null,timeout resource release";
static const char e_event[]="SyncEventType = %d";
static const char c_event[]="[sync.module.framework]SyncEventType = %d";
static const char e_userdata[]="userdata is null";
static const char c_userdata[]="[sync.module.framework]userdata is null";
static const char e_start[]="received display start response";
static const char c_start[]="[sync.module.framework]received display start response";
static const char e_refresh[]="received display refresh response";
static const char c_refresh[]="[sync.module.framework]received display refresh response";
static const char e_stop[]="received display stop response";
static const char c_stop[]="[sync.module.framework]received display stop response";
static const char e_exit[]="received display all page exit response";
static const char c_exit[]="[sync.module.framework]received display all page exit response";
static const char e_submit[]="submit work failed,";
static const char c_submit[]="[sync.module.framework]submit work failed,";
static const char e_unknown[]="unknown command,cmd = %d";
static const char c_unknown[]="[sync.module.framework]unknown command,cmd = %d";
static uint32_t word(const void *p,uint32_t offset) {
    return *(const uint32_t *)(const void *)((const uint8_t *)p+offset);
}
static void log0(uint8_t level,uint32_t line,const char *e,const char *c) {
    if(audio_log_flags()&2u)
        audio_log_extended(level,module,source,fn,line,e);
    if((audio_log_flags()&1u)||(audio_log_flags()&4u))
        (void)compressed_log_output((uint32_t)level<<26,c,c);
}
static void log1(uint8_t level,uint32_t line,const char *e,const char *c,
                 uint32_t value) {
    if(audio_log_flags()&2u)
        audio_log_extended(level,module,source,fn,line,e,value);
    if((audio_log_flags()&1u)||(audio_log_flags()&4u))
        (void)compressed_log_output(((uint32_t)level<<26)|0x400000u,
                                    c,c,value);
}
static void release_node(void *node) {
    audio_file_heap_free((void *)(uintptr_t)word(node,8u));
    audio_file_heap_free(node);
}
/* 2.3.0.24 _MasterDisplayCmd_Listener 0x4695b4: same code, log lines +6. */
/* Stock 0x45E024 (_MasterDisplayCmd_Listener); 2.2.7.14 exit/unknown lines 0x5b7/0x5ba/0x5c4 fixed 2026-12-04 */
uint32_t audio_uart_send_begin_type2(uint32_t unused,void *message,
                                      uint32_t unused3,uint32_t unused4) {
    (void)unused;(void)unused3;(void)unused4;
    uint32_t data_word=word(message,8u);
    uint32_t node_word=word(message,16u);
    if(data_word==0u) {
        log0(4u,G2_FW_SINCE(2, 3, 2, 14, 1406u, G2_FW_SINCE(2, 3, 0, 24, 0x560u, G2_FW_SINCE(2, 2, 9, 22, 0x55au, G2_FW_SINCE(2, 2, 7, 14, 0x563u, 0x55fu)))),e_null,c_null);
        if(node_word!=0u) {
            void *node=(void *)(uintptr_t)node_word;
            log1(4u,G2_FW_SINCE(2, 3, 2, 14, 1409u, G2_FW_SINCE(2, 3, 0, 24, 0x563u, G2_FW_SINCE(2, 2, 9, 22, 0x55du, G2_FW_SINCE(2, 2, 7, 14, 0x566u, 0x562u)))),e_event,c_event,
                 *(const uint16_t *)(const void *)((const uint8_t *)node+4u));
            release_node(node);
        }
        return 3u;
    }
    const uint8_t *data=(const uint8_t *)(uintptr_t)data_word;
    uint8_t kind=data[0];
    uint32_t line_missing,line_received,line_failed;
    const char *e_received,*c_received;
    if(kind==2u) {
        line_missing=G2_FW_SINCE(2, 3, 2, 14, 1420u, G2_FW_SINCE(2, 3, 0, 24, 0x56eu, G2_FW_SINCE(2, 2, 9, 22, 0x568u, G2_FW_SINCE(2, 2, 7, 14, 0x571u, 0x56du))));line_received=G2_FW_SINCE(2, 3, 2, 14, 1427u, G2_FW_SINCE(2, 3, 0, 24, 0x575u, G2_FW_SINCE(2, 2, 9, 22, 0x56fu, G2_FW_SINCE(2, 2, 7, 14, 0x578u, 0x574u))));line_failed=G2_FW_SINCE(2, 3, 2, 14, 1430u, G2_FW_SINCE(2, 3, 0, 24, 0x578u, G2_FW_SINCE(2, 2, 9, 22, 0x572u, G2_FW_SINCE(2, 2, 7, 14, 0x57bu, 0x577u))));
        e_received=e_start;c_received=c_start;
    } else if(kind==4u) {
        line_missing=G2_FW_SINCE(2, 3, 2, 14, 1441u, G2_FW_SINCE(2, 3, 0, 24, 0x583u, G2_FW_SINCE(2, 2, 9, 22, 0x57du, G2_FW_SINCE(2, 2, 7, 14, 0x586u, 0x582u))));line_received=G2_FW_SINCE(2, 3, 2, 14, 1448u, G2_FW_SINCE(2, 3, 0, 24, 0x58au, G2_FW_SINCE(2, 2, 9, 22, 0x584u, G2_FW_SINCE(2, 2, 7, 14, 0x58du, 0x589u))));line_failed=G2_FW_SINCE(2, 3, 2, 14, 1451u, G2_FW_SINCE(2, 3, 0, 24, 0x58du, G2_FW_SINCE(2, 2, 9, 22, 0x587u, G2_FW_SINCE(2, 2, 7, 14, 0x590u, 0x58cu))));
        e_received=e_refresh;c_received=c_refresh;
    } else if(kind==6u) {
        line_missing=G2_FW_SINCE(2, 3, 2, 14, 1462u, G2_FW_SINCE(2, 3, 0, 24, 0x598u, G2_FW_SINCE(2, 2, 9, 22, 0x592u, G2_FW_SINCE(2, 2, 7, 14, 0x59bu, 0x597u))));line_received=G2_FW_SINCE(2, 3, 2, 14, 1469u, G2_FW_SINCE(2, 3, 0, 24, 0x59fu, G2_FW_SINCE(2, 2, 9, 22, 0x599u, G2_FW_SINCE(2, 2, 7, 14, 0x5a2u, 0x59eu))));line_failed=G2_FW_SINCE(2, 3, 2, 14, 1472u, G2_FW_SINCE(2, 3, 0, 24, 0x5a2u, G2_FW_SINCE(2, 2, 9, 22, 0x59cu, G2_FW_SINCE(2, 2, 7, 14, 0x5a5u, 0x5a1u))));
        e_received=e_stop;c_received=c_stop;
    } else if(kind==17u) {
        line_missing=G2_FW_SINCE(2, 3, 2, 14, 1483u, G2_FW_SINCE(2, 3, 0, 24, 0x5adu, G2_FW_SINCE(2, 2, 9, 22, 0x5a7u, G2_FW_SINCE(2, 2, 7, 14, 0x5b0u, 0x5acu))));line_received=G2_FW_SINCE(2, 3, 2, 14, 1490u, G2_FW_SINCE(2, 3, 0, 24, 0x5b4u, G2_FW_SINCE(2, 2, 9, 22, 0x5aeu, G2_FW_SINCE(2, 2, 7, 14, 0x5b7u, 0x5b3u))));line_failed=G2_FW_SINCE(2, 3, 2, 14, 1493u, G2_FW_SINCE(2, 3, 0, 24, 0x5b7u, G2_FW_SINCE(2, 2, 9, 22, 0x5b1u, G2_FW_SINCE(2, 2, 7, 14, 0x5bau, 0x5b6u))));
        e_received=e_exit;c_received=c_exit;
    } else {
        log1(2u,G2_FW_SINCE(2, 3, 2, 14, 1503u, G2_FW_SINCE(2, 3, 0, 24, 0x5c1u, G2_FW_SINCE(2, 2, 9, 22, 0x5bbu, G2_FW_SINCE(2, 2, 7, 14, 0x5c4u, 0x5c0u)))),e_unknown,c_unknown,kind);
        if(node_word!=0u) release_node((void *)(uintptr_t)node_word);
        return 3u;
    }
    if(node_word==0u) {
        log0(2u,line_missing,e_userdata,c_userdata);
        return 3u;
    }
    void *node=(void *)(uintptr_t)node_word;
    const uint8_t *packet=(const uint8_t *)(uintptr_t)word(node,8u);
    uint16_t id=*(const uint16_t *)(const void *)(packet+2u);
    uint16_t size=*(const uint16_t *)(const void *)(packet+6u);
    if(kind==2u) audio_uart_slave_display_start(id,packet+8u,size);
    else if(kind==4u) audio_uart_slave_display_refresh(id,packet+8u,size);
    else if(kind==6u) audio_uart_slave_display_stop(id,packet+8u,size);
    else audio_uart_slave_display_control(packet+8u,size);
    log0(4u,line_received,e_received,c_received);
    uint32_t callback_word=word(message,20u);
    if(callback_word!=0u) {
        uart_timeout_callback callback=(uart_timeout_callback)(uintptr_t)callback_word;
        if(audio_uart_timeout_submit(audio_uart_timeout_dispatch,0u,
                                      (void *)callback,0u,0u)!=0u) {
            log0(1u,line_failed,e_submit,c_submit);
            callback(0u);
        }
    }
    release_node(node);
    return 3u;
}
