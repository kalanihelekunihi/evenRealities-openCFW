/* Stock Async_GraphicsDev_Deinit_Force, 0x47432c..0x474474. */
#include <stdint.h>
#include "../../include/g2_fw_version.h"

/* audio_display_hw_initialized_200744ec: stock 0x200744ec is one cell; defined as an alias of display_driver_enabled (Fix 31). */
extern uint32_t audio_display_hw_initialized_200744ec;
/* Fix 59: stock reads the display-manager queue as [0x20000658,#12]
 * (0x473b74, 0x473bea, 0x4740a8, 0x4741fc, 0x4743ce ...); it is the .queue field
 * written by display_driver_callbacks.c (audio_queue_new), not a separate cell. */
extern unsigned char g2ref_audio_display_driver_manager[] __asm__("audio_display_driver_manager"); /* RAM 0x20000658 */
#define audio_uart_display_manager_queue_cell \
    (*(volatile uint32_t *)(void *)(g2ref_audio_display_driver_manager + 0xcu)) /* RAM 0x20000664 */
extern void audio_uart_buffer_zero(void *, uint32_t, uint32_t);
extern int32_t audio_cmsis_queue_put(void *, const void *, uint8_t, uint32_t);
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t, const char *, const char *, const char *,
                               uint32_t, const char *, ...);
extern uint32_t compressed_log_output(uint32_t, const char *, const char *, ...);

static const char module[] = "task.displaydrvmgr";
static const char path[] = G2_STOCK_ROOT "\\platform\\display_mgr\\displaydrv_manager.c";
static const char function[] = "Async_GraphicsDev_Deinit_Force";
static const char idle_message[] = "hardware is not initialized, no need to deinitialize";
static const char start_message[] = "Async_GraphicsDev_Deinit_Force";
#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* Stock loads the text without the period (the period text belongs to the display-manager state table, line 305).
 * 2.2.9.22: 0x47a130 / 0x47a156
 * 2.2.10.10: 0x47b3cc / 0x47b3f2
 * 2.3.0.24: 0x47afd4 / 0x47affa
 * 2.3.2.14: 0x47ac14 / 0x47ac3a
 * Older builds keep the period text (old-version list for Kalani; stock 6.10/7.14/8.4 also have no period). */
static const char clear_error[] = "Error - Failed to send ASYNC_DISPLAY_DEVICE_CLEAR_SCREEN_COMMAND\r\n";
#else
static const char clear_error[] = "Error - Failed to send ASYNC_DISPLAY_DEVICE_CLEAR_SCREEN_COMMAND.\r\n";
#endif
static const char power_error[] = "Error - Failed to send ASYNC_DISPLAY_DEVICE_POWER_DOWN_COMMAND\r\n";
static const char idle_short[] = "[task.displaydrvmgr]hardware is not initialized, no need to deinitialize";
static const char start_short[] = "[task.displaydrvmgr]Async_GraphicsDev_Deinit_Force";
#if G2_FW_AT_LEAST(2, 2, 9, 22)
static const char clear_short[] = "[task.displaydrvmgr]Error - Failed to send ASYNC_DISPLAY_DEVICE_CLEAR_SCREEN_COMMAND\r\n";
#else
static const char clear_short[] = "[task.displaydrvmgr]Error - Failed to send ASYNC_DISPLAY_DEVICE_CLEAR_SCREEN_COMMAND.\r\n";
#endif
static const char power_short[] = "[task.displaydrvmgr]Error - Failed to send ASYNC_DISPLAY_DEVICE_POWER_DOWN_COMMAND\r\n";

static void log_branch(uint8_t severity, uint32_t line, const char *message,
                       uint32_t compressed_level, const char *short_message)
{
    if ((audio_log_flags() & 2u) != 0u)
        audio_log_extended(severity, module, path, function, line, message);
    if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
        (void)compressed_log_output(compressed_level, short_message, short_message);
}

uint32_t audio_wear_child_47432c(void)
{
    if (audio_display_hw_initialized_200744ec == 0u) {
        log_branch(4u, G2_FW_SINCE(2, 3, 2, 14, 429u, G2_FW_SINCE(2, 2, 10, 10, 421u, G2_FW_SINCE(2, 2, 7, 14, 0x1a1u, 0x191u))), idle_message, 0x10000000u, idle_short);
        return 0u;
    }
    log_branch(3u, G2_FW_SINCE(2, 3, 2, 14, 432u, G2_FW_SINCE(2, 2, 10, 10, 424u, G2_FW_SINCE(2, 2, 7, 14, 0x1a4u, 0x194u))), start_message, 0x0c000000u, start_short);
    uint32_t packet[9];
    audio_uart_buffer_zero(packet, sizeof packet, 0u);
    packet[8] = 1u;
    packet[0] = 2u;
    void *queue = (void *)(uintptr_t)audio_uart_display_manager_queue_cell;
    if (audio_cmsis_queue_put(queue, packet, 0u, 1000u) != 0) {
        log_branch(2u, G2_FW_SINCE(2, 3, 2, 14, 439u, G2_FW_SINCE(2, 2, 10, 10, 431u, G2_FW_SINCE(2, 2, 7, 14, 0x1abu, 0x19bu))), clear_error, 0x08000000u, clear_short);
        return UINT32_MAX;
    }
    packet[0] = 5u;
    if (audio_cmsis_queue_put(queue, packet, 0u, 1000u) != 0) {
        log_branch(2u, G2_FW_SINCE(2, 3, 2, 14, 445u, G2_FW_SINCE(2, 2, 10, 10, 437u, G2_FW_SINCE(2, 2, 7, 14, 0x1b1u, 0x1a1u))), power_error, 0x08000000u, power_short);
        return UINT32_MAX;
    }
    return 0u;
}

#if G2_FW_AT_LEAST(2, 2, 10, 10)
/* 2.2.10.10 0x47b2ec (new, displaydrv_manager.c): the hardware-initialized flag (RAM 0x200767d0) that
 * Init_Force / Deinit_Force test; read by the display fade mask (generic_animation.c). */
uint32_t displaydrv_hw_initialized_47b2ec(void)
{
    return audio_display_hw_initialized_200744ec;
}
#endif
