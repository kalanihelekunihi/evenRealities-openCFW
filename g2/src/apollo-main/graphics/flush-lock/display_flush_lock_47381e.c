/* Apollo Main display flush lock/unlock, native 0x47381e..0x4738a7.
 * Stock literal 0x47390c identifies the existing lock cell at 0x200746bc. */
#include <stdint.h>

extern void *audio_uart_display_lock;
extern int32_t xQueueSemaphoreTake(void *, uint32_t);
extern int32_t audio_uart_queue_send(void *, const void *, uint32_t, uint32_t);
extern int32_t xQueueGiveFromISR(void *, int32_t *);
extern uint32_t audio_uart_display_in_isr_442228(void);
extern void lv_log_add(uint32_t, const char *, uint32_t,
                                const char *, const char *, ...);

static const char source[]=G2_STOCK_ROOT "\\third_party\\lvgl_v9.3\\lvgl_ambiq_porting\\lv_ambiq_display.c";
static const char function[]="display_buffer_lock";
static const char missing[]="display buffer semaphore is not initialized!\n";
static const char timeout[]="display buffer transfer timer out!";

void audio_uart_display_flush_begin_47381e(void) {
    void *lock = audio_uart_display_lock;
    if (lock == 0) {
        lv_log_add(3u, source, 0x124u, function, missing);
        return;
    }
    if (xQueueSemaphoreTake(lock, 1000u) == 0)
        lv_log_add(3u, source, 0x12au, function, timeout);
}

/* display_buffer_unlock 0x47386a: audio_uart_display_flush_end_47386a is an
 * alias of display_driver_case3_sync in
 * drivers/display/display-driver/display_buffer_unlock.c (stock log strings). */
