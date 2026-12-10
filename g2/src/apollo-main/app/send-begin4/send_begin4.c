/* Native PeerData listener 0x45d554. Event byte 0x0d and message
 * offsets +8/+16/+20 are authenticated by the native callback body. */
#include <stdint.h>
#include "g2_fw_version.h"

typedef void (*uart_timeout_callback)(uint32_t);
typedef void (*uart_timeout_dispatch)(uint32_t,void *,uint32_t,uint32_t);
extern void audio_uart_timeout_dispatch(uint32_t,void *,uint32_t,uint32_t);
extern uint32_t audio_uart_timeout_submit(uart_timeout_dispatch,uint32_t,
                                           void *,uint32_t,uint32_t);
extern void audio_file_heap_free(void *);
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,
                               uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);
extern const char audio_uart_begin4_module[]; /* 0x77c07c */
extern const char audio_uart_begin4_source[]; /* 0x705fb8 */
extern const char audio_uart_begin4_function[]; /* 0x783c44 */
extern const char audio_uart_begin_e_null[]; /* 0x7440f4 */
extern const char audio_uart_begin_c_null[]; /* 0x706370 */
extern const char audio_uart_begin_e_event[]; /* 0x783be0 */
extern const char audio_uart_begin_c_event[]; /* 0x743f94 */
extern const char audio_uart_begin_e_userdata[]; /* 0x783c58 */
extern const char audio_uart_begin_c_userdata[]; /* 0x74ecf4 */
extern const char audio_uart_begin_e_submit[]; /* 0x783c6c */
extern const char audio_uart_begin_c_submit[]; /* 0x744120 */
extern const char audio_uart_begin4_e_received[]; /* 0x7726f8 */
extern const char audio_uart_begin4_c_received[]; /* 0x72e1b8 */

static uint32_t word(const void *p,uint32_t offset) {
    return *(const uint32_t *)(const void *)((const uint8_t *)p+offset);
}
static void log0(uint8_t level,uint32_t line,uint32_t compact,
                 const char *extended,const char *short_text) {
    if(audio_log_flags()&2u)
        audio_log_extended(level,audio_uart_begin4_module,
                           audio_uart_begin4_source,audio_uart_begin4_function,
                           line,extended);
    if((audio_log_flags()&1u)||(audio_log_flags()&4u))
        (void)compressed_log_output(compact,short_text,short_text);
}
static void log_event(uint32_t line,uint32_t event) {
    if(audio_log_flags()&2u)
        audio_log_extended(4u,audio_uart_begin4_module,
                           audio_uart_begin4_source,audio_uart_begin4_function,
                           line,audio_uart_begin_e_event,event);
    if((audio_log_flags()&1u)||(audio_log_flags()&4u))
        (void)compressed_log_output(0x10400000u,audio_uart_begin_c_event,
                                    audio_uart_begin_c_event,event);
}

/* 2.3.0.24 _PeerData_Listener 0x468acc: same code, log lines +6. */
/* Stock 0x45D554 (PeerData listener); 2.2.9.22 0x45ff24..0x4600d8: lines -9 only (1150/1153/1164/1170/1173) */
uint32_t audio_uart_send_begin4(uint32_t unused,void *message,
                                 uint32_t unused2,uint32_t unused3) {
    (void)unused;(void)unused2;(void)unused3;
    uint32_t data_word=word(message,8u);
    if(data_word==0u) {
        log0(4u,G2_FW_SINCE(2, 3, 2, 14, 1186u, G2_FW_SINCE(2, 3, 0, 24, 1156u, G2_FW_SINCE(2, 2, 9, 22, 1150u, G2_FW_SINCE(2, 2, 7, 14, 1159u, 1155u)))),0x10000000u,audio_uart_begin_e_null,
             audio_uart_begin_c_null);
        uint32_t node_word=word(message,16u);
        if(node_word!=0u) {
            void *node=(void *)(uintptr_t)node_word;
            log_event(G2_FW_SINCE(2, 3, 2, 14, 1189u, G2_FW_SINCE(2, 3, 0, 24, 1159u, G2_FW_SINCE(2, 2, 9, 22, 1153u, G2_FW_SINCE(2, 2, 7, 14, 1162u, 1158u)))),*(uint16_t *)(void *)((uint8_t *)node+4u));
            audio_file_heap_free((void *)(uintptr_t)word(node,8u));
            audio_file_heap_free(node);
        }
        return 3u;
    }
    if(*(const uint8_t *)(uintptr_t)data_word!=0x0du) return 3u;
    uint32_t node_word=word(message,16u);
    if(node_word==0u) {
        log0(2u,G2_FW_SINCE(2, 3, 2, 14, 1200u, G2_FW_SINCE(2, 3, 0, 24, 1170u, G2_FW_SINCE(2, 2, 9, 22, 1164u, G2_FW_SINCE(2, 2, 7, 14, 1173u, 1169u)))),0x8000000u,audio_uart_begin_e_userdata,
             audio_uart_begin_c_userdata);
        return 3u;
    }
    log0(4u,G2_FW_SINCE(2, 3, 2, 14, 1206u, G2_FW_SINCE(2, 3, 0, 24, 1176u, G2_FW_SINCE(2, 2, 9, 22, 1170u, G2_FW_SINCE(2, 2, 7, 14, 1179u, 1175u)))),0x10000000u,audio_uart_begin4_e_received,
         audio_uart_begin4_c_received);
    uint32_t callback_word=word(message,20u);
    if(callback_word!=0u) {
        uart_timeout_callback callback=(uart_timeout_callback)(uintptr_t)callback_word;
        if(audio_uart_timeout_submit(audio_uart_timeout_dispatch,0u,(void *)callback,
                                      0u,0u)!=0u) {
            log0(1u,G2_FW_SINCE(2, 3, 2, 14, 1209u, G2_FW_SINCE(2, 3, 0, 24, 1179u, G2_FW_SINCE(2, 2, 9, 22, 1173u, G2_FW_SINCE(2, 2, 7, 14, 1182u, 1178u)))),0x4000000u,audio_uart_begin_e_submit,
                 audio_uart_begin_c_submit);
            callback(0u);
        }
    }
    void *node=(void *)(uintptr_t)node_word;
    audio_file_heap_free((void *)(uintptr_t)word(node,8u));
    audio_file_heap_free(node);
    return 3u;
}
