/* Native MasterInputEventDataCmd listener 0x45dd68. Event byte 8;
 * packet fields at +2/+4/+8 feed actual input-event child0x4445a4. */
#include <stdint.h>
#include "g2_fw_version.h"

typedef void (*uart_timeout_callback)(uint32_t);
typedef void (*uart_timeout_dispatch)(uint32_t,void *,uint32_t,uint32_t);
extern void audio_uart_timeout_dispatch(uint32_t,void *,uint32_t,uint32_t);
extern uint32_t audio_uart_timeout_submit(uart_timeout_dispatch,uint32_t,
                                           void *,uint32_t,uint32_t);
extern void audio_uart_input_event(uint32_t,uint32_t,uint32_t); /* 0x4445a4 */
extern void audio_file_heap_free(void *);
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,
                               uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);
extern const char audio_uart_begin3_module[]; /* 0x77c07c */
extern const char audio_uart_begin3_source[]; /* 0x705fb8 */
extern const char audio_uart_begin3_function[]; /* 0x75a7a0 */
extern const char audio_uart_begin_e_null[]; /* 0x7440f4 */
extern const char audio_uart_begin_c_null[]; /* 0x706370 */
extern const char audio_uart_begin_e_event[]; /* 0x783be0 */
extern const char audio_uart_begin_c_event[]; /* 0x743f94 */
extern const char audio_uart_begin_e_userdata[]; /* 0x783c58 */
extern const char audio_uart_begin_c_userdata[]; /* 0x74ecf4 */
extern const char audio_uart_begin_e_submit[]; /* 0x783c6c */
extern const char audio_uart_begin_c_submit[]; /* 0x744120 */
extern const char audio_uart_begin3_e_received[]; /* 0x7658d0 */
extern const char audio_uart_begin3_c_received[]; /* 0x7238c0 */

static uint32_t word(const void *p,uint32_t offset) {
    return *(const uint32_t *)(const void *)((const uint8_t *)p+offset);
}
static void log0(uint8_t level,uint32_t line,uint32_t compact,
                 const char *extended,const char *short_text) {
    if(audio_log_flags()&2u)
        audio_log_extended(level,audio_uart_begin3_module,
                           audio_uart_begin3_source,audio_uart_begin3_function,
                           line,extended);
    if((audio_log_flags()&1u)||(audio_log_flags()&4u))
        (void)compressed_log_output(compact,short_text,short_text);
}
static void log_event(uint32_t line,uint32_t event) {
    if(audio_log_flags()&2u)
        audio_log_extended(4u,audio_uart_begin3_module,
                           audio_uart_begin3_source,audio_uart_begin3_function,
                           line,audio_uart_begin_e_event,event);
    if((audio_log_flags()&1u)||(audio_log_flags()&4u))
        (void)compressed_log_output(0x10400000u,audio_uart_begin_c_event,
                                    audio_uart_begin_c_event,event);
}

/* 2.3.0.24 _MasterInputEventDataCmd_Listener 0x4692e0: same code, log lines +6. */
/* Stock 0x45DD68 (MasterInputEventDataCmd listener) */
uint32_t audio_uart_send_begin3(uint32_t unused,void *message,
                                 uint32_t unused2,uint32_t unused3) {
    (void)unused;(void)unused2;(void)unused3;
    uint32_t data_word=word(message,8u);
    if(data_word==0u) {
        log0(4u,G2_FW_SINCE(2, 3, 2, 14, 1351u, G2_FW_SINCE(2, 3, 0, 24, 1321u, G2_FW_SINCE(2, 2, 9, 22, 1315u, G2_FW_SINCE(2, 2, 7, 14, 1324u, 1320u)))),0x10000000u,audio_uart_begin_e_null,
             audio_uart_begin_c_null);
        uint32_t node_word=word(message,16u);
        if(node_word!=0u) {
            void *node=(void *)(uintptr_t)node_word;
            log_event(G2_FW_SINCE(2, 3, 2, 14, 1354u, G2_FW_SINCE(2, 3, 0, 24, 1324u, G2_FW_SINCE(2, 2, 9, 22, 1318u, G2_FW_SINCE(2, 2, 7, 14, 1327u, 1323u)))),*(uint16_t *)(void *)((uint8_t *)node+4u));
            audio_file_heap_free((void *)(uintptr_t)word(node,8u));
            audio_file_heap_free(node);
        }
        return 3u;
    }
    if(*(const uint8_t *)(uintptr_t)data_word!=8u) return 3u;
    uint32_t node_word=word(message,16u);
    if(node_word==0u) {
        log0(2u,G2_FW_SINCE(2, 3, 2, 14, 1365u, G2_FW_SINCE(2, 3, 0, 24, 1335u, G2_FW_SINCE(2, 2, 9, 22, 1329u, G2_FW_SINCE(2, 2, 7, 14, 1338u, 1334u)))),0x8000000u,audio_uart_begin_e_userdata,
             audio_uart_begin_c_userdata);
        return 3u;
    }
    void *node=(void *)(uintptr_t)node_word;
    const uint8_t *packet=(const uint8_t *)(uintptr_t)word(node,8u);
    uint16_t id=*(const uint16_t *)(const void *)(packet+2u);
    uint32_t field4=word(packet,4u),field8=word(packet,8u);
    audio_uart_input_event(id,field4,field8);
    uint32_t callback_word=word(message,20u);
    if(callback_word!=0u) {
        uart_timeout_callback callback=(uart_timeout_callback)(uintptr_t)callback_word;
        if(audio_uart_timeout_submit(audio_uart_timeout_dispatch,0u,(void *)callback,
                                      0u,0u)!=0u) {
            log0(1u,G2_FW_SINCE(2, 3, 2, 14, 1373u, G2_FW_SINCE(2, 3, 0, 24, 1343u, G2_FW_SINCE(2, 2, 9, 22, 1337u, G2_FW_SINCE(2, 2, 7, 14, 1346u, 1342u)))),0x4000000u,audio_uart_begin_e_submit,
                 audio_uart_begin_c_submit);
            callback(0u);
        }
    }
    log0(4u,G2_FW_SINCE(2, 3, 2, 14, 1377u, G2_FW_SINCE(2, 3, 0, 24, 1347u, G2_FW_SINCE(2, 2, 9, 22, 1341u, G2_FW_SINCE(2, 2, 7, 14, 1350u, 1346u)))),0x10000000u,audio_uart_begin3_e_received,
         audio_uart_begin3_c_received);
    audio_file_heap_free((void *)(uintptr_t)word(node,8u));
    audio_file_heap_free(node);
    return 3u;
}
