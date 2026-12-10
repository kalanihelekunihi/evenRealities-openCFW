/* Native UserDataCmd listener 0x45d7e4, including received payload
 * dispatch, callback scheduling and ownership release. */
#include <stdint.h>
#include "g2_fw_version.h"

typedef void (*uart_timeout_callback)(uint32_t);
typedef void (*uart_timeout_dispatch)(uint32_t,void *,uint32_t,uint32_t);
extern void audio_uart_timeout_dispatch(uint32_t,void *,uint32_t,uint32_t);
extern uint32_t audio_uart_timeout_submit(uart_timeout_dispatch,uint32_t,
                                           void *,uint32_t,uint32_t);
extern uint32_t audio_uart_user_response(uint32_t,const void *,uint32_t,uint32_t); /* 0x45a72c */
extern void audio_file_heap_free(void *);
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,
                               uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);
extern const char audio_uart_begin1_module[]; /* 0x77c07c */
extern const char audio_uart_begin1_source[]; /* 0x705fb8 */
extern const char audio_uart_begin1_function[]; /* 0x77c13c */
extern const char audio_uart_begin_e_null[]; /* 0x7440f4 */
extern const char audio_uart_begin_c_null[]; /* 0x706370 */
extern const char audio_uart_begin_e_event[]; /* 0x783be0 */
extern const char audio_uart_begin_c_event[]; /* 0x743f94 */
extern const char audio_uart_begin_e_userdata[]; /* 0x783c58 */
extern const char audio_uart_begin_c_userdata[]; /* 0x74ecf4 */
extern const char audio_uart_begin_e_submit[]; /* 0x783c6c */
extern const char audio_uart_begin_c_submit[]; /* 0x744120 */
extern const char audio_uart_begin1_e_received[]; /* 0x772730 */
extern const char audio_uart_begin1_c_received[]; /* 0x72e1ec */

static uint32_t word(const void *p,uint32_t offset) {
    return *(const uint32_t *)(const void *)((const uint8_t *)p+offset);
}
static void log0(uint8_t level,uint32_t line,uint32_t compact,
                 const char *extended,const char *short_text) {
    if(audio_log_flags()&2u)
        audio_log_extended(level,audio_uart_begin1_module,
                           audio_uart_begin1_source,audio_uart_begin1_function,
                           line,extended);
    if((audio_log_flags()&1u)||(audio_log_flags()&4u))
        (void)compressed_log_output(compact,short_text,short_text);
}
static void log_event(uint32_t line,uint32_t event) {
    if(audio_log_flags()&2u)
        audio_log_extended(4u,audio_uart_begin1_module,
                           audio_uart_begin1_source,audio_uart_begin1_function,
                           line,audio_uart_begin_e_event,event);
    if((audio_log_flags()&1u)||(audio_log_flags()&4u))
        (void)compressed_log_output(0x10400000u,audio_uart_begin_c_event,
                                    audio_uart_begin_c_event,event);
}

/* 2.3.0.24 _UserDataCmd_Listener 0x468d68: same code, log lines +6. */
/* Stock 0x45D7E4 (UserDataCmd listener); 2.2.9.22 0x4601b4..0x460388 (functions.tsv row 0x46020c is mid-function): lines -9 only (1206/1209/1220/1227/1230) */
uint32_t audio_uart_send_begin_type1(uint32_t unused,void *message,
                                      uint32_t unused2,uint32_t unused3) {
    (void)unused;(void)unused2;(void)unused3;
    uint32_t data_word=word(message,8u);
    if(data_word==0u) {
        log0(4u,G2_FW_SINCE(2, 3, 2, 14, 1242u, G2_FW_SINCE(2, 3, 0, 24, 1212u, G2_FW_SINCE(2, 2, 9, 22, 1206u, G2_FW_SINCE(2, 2, 7, 14, 1215u, 1211u)))),0x10000000u,audio_uart_begin_e_null,
             audio_uart_begin_c_null);
        uint32_t node_word=word(message,16u);
        if(node_word!=0u) {
            void *node=(void *)(uintptr_t)node_word;
            log_event(G2_FW_SINCE(2, 3, 2, 14, 1245u, G2_FW_SINCE(2, 3, 0, 24, 1215u, G2_FW_SINCE(2, 2, 9, 22, 1209u, G2_FW_SINCE(2, 2, 7, 14, 1218u, 1214u)))),*(uint16_t *)(void *)((uint8_t *)node+4u));
            audio_file_heap_free((void *)(uintptr_t)word(node,8u));
            audio_file_heap_free(node);
        }
        return 3u;
    }
    if(*(const uint8_t *)(uintptr_t)data_word!=0x0au) return 3u;
    uint32_t node_word=word(message,16u);
    if(node_word==0u) {
        log0(2u,G2_FW_SINCE(2, 3, 2, 14, 1256u, G2_FW_SINCE(2, 3, 0, 24, 1226u, G2_FW_SINCE(2, 2, 9, 22, 1220u, G2_FW_SINCE(2, 2, 7, 14, 1229u, 1225u)))),0x8000000u,audio_uart_begin_e_userdata,
             audio_uart_begin_c_userdata);
        return 3u;
    }
    void *node=(void *)(uintptr_t)node_word;
    const uint8_t *packet=(const uint8_t *)(uintptr_t)word(node,8u);
    uint16_t id=*(const uint16_t *)(const void *)(packet+2u);
    uint16_t size=*(const uint16_t *)(const void *)(packet+6u);
    uint16_t flags=*(const uint16_t *)(const void *)(packet+4u);
    (void)audio_uart_user_response(id,packet+8u,size,flags);
    log0(4u,G2_FW_SINCE(2, 3, 2, 14, 1263u, G2_FW_SINCE(2, 3, 0, 24, 1233u, G2_FW_SINCE(2, 2, 9, 22, 1227u, G2_FW_SINCE(2, 2, 7, 14, 1236u, 1232u)))),0x10000000u,audio_uart_begin1_e_received,
         audio_uart_begin1_c_received);
    uint32_t callback_word=word(message,20u);
    if(callback_word!=0u) {
        uart_timeout_callback callback=(uart_timeout_callback)(uintptr_t)callback_word;
        if(audio_uart_timeout_submit(audio_uart_timeout_dispatch,0u,(void *)callback,
                                      0u,0u)!=0u) {
            log0(1u,G2_FW_SINCE(2, 3, 2, 14, 1266u, G2_FW_SINCE(2, 3, 0, 24, 1236u, G2_FW_SINCE(2, 2, 9, 22, 1230u, G2_FW_SINCE(2, 2, 7, 14, 1239u, 1235u)))),0x4000000u,audio_uart_begin_e_submit,
                 audio_uart_begin_c_submit);
            callback(0u);
        }
    }
    audio_file_heap_free((void *)(uintptr_t)word(node,8u));
    audio_file_heap_free(node);
    return 3u;
}
