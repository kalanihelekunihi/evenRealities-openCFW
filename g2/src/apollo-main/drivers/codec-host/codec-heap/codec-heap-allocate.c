#include <stdint.h>
#include "g2_fw_version.h"
/* 2.2.9.22 file_heap_allocate 0x458382: line 1074 -> 1082 */

/* Native 0x474cd2..0x474d15. The mutex and TLSF pool cells at
 * 0x200748f8 and 0x20074abc are product RAM contracts. */
extern void *g2_codec_heap_mutex;
extern void *g2_codec_heap_pool;
extern int32_t audio_file_mutex_acquire(void *mutex, uint32_t ticks);
extern int32_t audio_file_mutex_release(void *mutex);
extern void *g2_file_pool_allocate(void *pool, uint32_t bytes); /* 0x4d0722 */
extern void g2_file_heap_error_log(const char *message);       /* 0x4733ee */
extern void g2_file_close_error(const char *message,
                                const char *file, uint32_t line); /* 0x4d09b4 */

void *codec_allocate(uint32_t bytes) {
    void *allocated = 0;
    if (audio_file_mutex_acquire(g2_codec_heap_mutex, 1000u) == 0) {
        allocated = g2_file_pool_allocate(g2_codec_heap_pool, bytes);
        (void)audio_file_mutex_release(g2_codec_heap_mutex);
    } else {
        g2_file_heap_error_log("get malloc semaphore failed.\r\n" /* stock 0x7646f0 */);
        g2_file_close_error("0" /* stock 0x474e40 */,
                            G2_STOCK_ROOT "\\product\\s200\\app\\config\\redirect.c" /* stock 0x6fc7c4 */, G2_FW_SINCE(2, 2, 9, 22, 1082u, 1074u));
    }
    return allocated;
}
/* Stock file_heap_allocate entry: single implementation. */
__typeof__(codec_allocate) file_heap_allocate __attribute__((alias("codec_allocate")));
