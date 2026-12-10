/* Apollo Main display manager ASYNC_REFLASH_COMMAND 0x474066..0x4740ff.
 * Stock literal 0x4742f8 names RAM base 0x20000658; +0xc is queue handle.
 * The whole RAM layout and startup initializer remain a separate gate. */
#include <stdint.h>
#include "g2_fw_version.h"

extern void audio_uart_buffer_zero(void *, uint32_t, uint32_t);
extern int32_t audio_cmsis_queue_put(void *, const void *, uint8_t, uint32_t);
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t, const char *, const char *,
                               const char *, uint32_t, const char *, ...);
extern uint32_t compressed_log_output(uint32_t, const char *, const char *, ...);
#if G2_FW_AT_LEAST(2, 2, 7, 14)
extern void audio_uart_ring_wear_persist_48eb32(uint32_t key, uint32_t length, const void *payload); /* 0x475012 */
#endif
/* Fix 59: stock reads the display-manager queue as [0x20000658,#12]
 * (0x473b74, 0x473bea, 0x4740a8, 0x4741fc, 0x4743ce ...); it is the .queue field
 * written by display_driver_callbacks.c (audio_queue_new), not a separate cell. */
extern unsigned char g2ref_audio_display_driver_manager[] __asm__("audio_display_driver_manager"); /* RAM 0x20000658 */
#define audio_uart_display_manager_queue_cell \
    (*(volatile uint32_t *)(void *)(g2ref_audio_display_driver_manager + 0xcu)) /* RAM 0x20000664 */

static const char module[] = "task.displaydrvmgr";
static const char path[] = G2_STOCK_ROOT "\\platform\\display_mgr\\displaydrv_manager.c";
static const char name[] = "send_async_reflash_msg";
static const char plain[] = "Error - Failed to send ASYNC_REFLASH_COMMAND\r\n";
static const char compact[] = "[task.displaydrvmgr]Error - Failed to send ASYNC_REFLASH_COMMAND\r\n";

int32_t audio_uart_display_flush_view_474066(uint32_t a, uint32_t b,
                                               uint32_t c, uint32_t d,
                                               uint32_t e, uint32_t f) {
    uint32_t message[9];
    audio_uart_buffer_zero(message, sizeof(message), 0u);
    message[0] = 3u;
    message[1] = a;
    message[2] = b;
    message[3] = c;
    message[4] = d;
    message[5] = e;
    message[6] = f;
    uint32_t queue = audio_uart_display_manager_queue_cell;
    if (audio_cmsis_queue_put((void *)(uintptr_t)queue, message, 0u, 1000u) == 0)
        return 0;
    if ((audio_log_flags() & 2u) != 0u)
        audio_log_extended(2u, module, path, name, G2_FW_SINCE(2, 3, 2, 14, 376u, G2_FW_SINCE(2, 2, 7, 14, 0x170u, 0x161u)), plain);
    if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
        (void)compressed_log_output(0x08000000u, compact, compact);
#if G2_FW_AT_LEAST(2, 2, 7, 14)
    {
        /* 2.2.7.14 row 0x47487e: display-manager queue failure tracepoint 0x20405 {1} (ROM 0x79767c). */
        const uint32_t trace[1] = { 1u };
        audio_uart_ring_wear_persist_48eb32(0x20405u, 1u, trace);
    }
#endif
    return -1;
}
