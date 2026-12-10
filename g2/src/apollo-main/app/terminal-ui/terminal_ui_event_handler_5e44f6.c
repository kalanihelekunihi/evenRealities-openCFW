/* Stock terminal UI registry callback 0x5e44f6, row 0x30. */
#include <stdint.h>
#include "g2_fw_version.h"

#if G2_FW_AT_LEAST(2, 3, 0, 24)
/* 2.3.0.24 Terminal_ui_event_handler 0x6022f2 (row 0x30): the BLE-status callback, the fade-in
 * and the mode exit-sync are gone (terminal mode sync was removed).  Startup records the display
 * start tick, starts the heartbeat watch and opens the FSM in state 2 when the app already has the
 * terminal open (store +0xa255), else 1.  The tick event runs the heartbeat check; exit clears the
 * terminal custom menu (owner 0x30), releases the audio path, tells the app (ExitNotify) when it
 * had the terminal open, clears the whole store (0xa264 bytes) and records the wear time. */
extern uint8_t audio_td_state[];                          /* stock 2.3.0.24 0x20108fac */
extern uint32_t audio_terminal_heartbeat_tick;            /* stock 2.3.0.24 0x20108fa8 */
extern uint32_t audio_terminal_display_start_tick;        /* stock 2.3.0.24 0x20077e9c */
extern uint32_t audio_registry_ring_connect_enter_5e438e(uint32_t);
extern void audio_registry_ring_connect_leave_5e43be(void);
extern void audio_uart_buffer_zero(void *, uint32_t, uint32_t);
extern void audio_uart_checksum_copy(void *, const void *, uint32_t);
extern void audio_tracepoint_reset_pull_478110(uint8_t);
extern uint32_t osKernelGetTickCount(void);
extern void audio_terminal_heartbeat_touch_601d02(void);
extern void audio_terminal_heartbeat_check_601d18(void);
extern void audio_terminal_ui_start_5e716c(uint32_t parent);
extern void audio_terminal_ui_status_5e7b74(uint32_t, uint32_t);
extern void audio_terminal_ui_tick_5e8008(void);
extern void audio_terminal_ui_stop_5e720c(void);
extern void menu_clear_custom_463388(uint32_t owner_sid);
extern uint32_t audio_terminal_reset_mode_notice_54f50e(uint32_t); /* AUDM_appRelease */
extern void audio_ble_param_reset_delayed_event(uint32_t);
extern uint8_t audio_uart_device_role_get(void);
extern uint32_t audio_terminal_exit_notify_5ebc4c(void);
extern void audio_uart_ring_wear_persist_48eb32(uint32_t, uint32_t, const void *);
extern uint32_t audio_terminal_display_queue_handle;
extern uint8_t audio_uart_registry_context_20003e50[];
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t, const char *, const char *, const char *,
                               uint32_t, const char *, ...);
extern uint32_t compressed_log_output(uint32_t, const char *, const char *, ...);

static const char module[] = "terminal";
static const char path[] =
    G2_STOCK_ROOT "\\app\\gui\\terminal\\terminal.c";
static const char function[] = "Terminal_ui_event_handler";
static const char startup[] = "terminal display startup";
static const char startup_short[] = "[terminal]terminal display startup";
static const char shutdown[] = "terminal display exit";
static const char shutdown_short[] = "[terminal]terminal display exit";
static const char notify_exit[] = "terminal notify app to exit";
static const char notify_exit_short[] = "[terminal]terminal notify app to exit";
static const uint32_t wear_record[2] = {5u, 0u}; /* stock ROM 0x7c7734 */

static void log_event(uint32_t line, const char *message, const char *short_message) {
    if (audio_log_flags() & 2u)
        audio_log_extended(3u, module, path, function, line, message);
    if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
        (void)compressed_log_output(0x0c000000u, short_message, short_message);
}

uint32_t audio_uart_registry_callback_5e44f6(uint32_t event,
                                                const void *payload,
                                                uint32_t length,
                                                uint32_t context) {
    uint8_t incoming[8];
    audio_uart_buffer_zero(incoming, 8u, 0u);
    (void)audio_registry_ring_connect_enter_5e438e(0u);
    if (event == 2u) {
        log_event(G2_FW_SINCE(2, 3, 2, 14, 364u, 0x15au), startup, startup_short);
        audio_terminal_display_start_tick = osKernelGetTickCount();
        incoming[0] = audio_td_state[0xa255u] != 0u ? 2u : 1u;
        audio_tracepoint_reset_pull_478110(0u);
        audio_terminal_heartbeat_touch_601d02();
        audio_terminal_ui_start_5e716c(context);
        audio_terminal_ui_status_5e7b74(incoming[0],
                                        *(const uint32_t *)(const void *)(incoming + 4u));
        *(uint32_t *)(void *)(audio_uart_registry_context_20003e50 + 4u) =
            audio_terminal_display_queue_handle;
    } else if (event == 3u) {
        if (payload != 0 && length >= 8u) {
            audio_uart_checksum_copy(incoming, payload, 8u);
            audio_terminal_ui_status_5e7b74(incoming[0],
                                            *(const uint32_t *)(const void *)(incoming + 4u));
        }
    } else if (event == 4u) {
        audio_terminal_heartbeat_check_601d18();
        audio_terminal_ui_tick_5e8008();
    } else if (event == 5u) {
        log_event(G2_FW_SINCE(2, 3, 2, 14, 384u, 0x16eu), shutdown, shutdown_short);
        menu_clear_custom_463388(0x30u);
        audio_terminal_ui_stop_5e720c();
        (void)audio_terminal_reset_mode_notice_54f50e(6u);
        audio_ble_param_reset_delayed_event(10000u);
        if (audio_td_state[0xa255u] != 0u && audio_uart_device_role_get() == 1u) {
            log_event(G2_FW_SINCE(2, 3, 2, 14, 390u, 0x174u), notify_exit, notify_exit_short);
            (void)audio_terminal_exit_notify_5ebc4c();
        }
        audio_uart_buffer_zero(audio_td_state, 0xa264u, 0u);
        audio_terminal_heartbeat_tick = 0u;
        uint32_t elapsed = osKernelGetTickCount() - audio_terminal_display_start_tick;
        uint64_t scaled = (uint64_t)elapsed * 1000u;
        uint32_t duration = (uint32_t)(scaled / 1000u);
        if (audio_uart_device_role_get() == 1u) {
            uint32_t record[2] = {wear_record[0], wear_record[1]};
            record[1] = duration;
            audio_uart_ring_wear_persist_48eb32(0x40103u, 2u, record);
        }
    }
    audio_registry_ring_connect_leave_5e43be();
    return 0u;
}

#else
extern uint32_t audio_registry_ring_connect_enter_5e438e(uint32_t);
extern void audio_registry_ring_connect_leave_5e43be(void);
extern void audio_uart_buffer_zero(void *, uint32_t, uint32_t);
extern void audio_uart_checksum_copy(void *, const void *, uint32_t);
extern void audio_tracepoint_reset_pull_478110(uint8_t);
extern void audio_ble_status_register_callback(void (*)(uint32_t, const void *));
extern void audio_terminal_runtime_event_callback_1(uint32_t, const void *);
extern void audio_terminal_ui_start_5e716c(uint32_t);
extern void audio_terminal_ui_status_5e7b74(uint32_t, uint32_t);
extern void audio_terminal_ui_tick_5e8008(void);
extern void audio_terminal_ui_stop_5e720c(void);
extern void audio_terminal_ui_exit_sync_5e42ec(void);
extern void audio_uart_page_58c238(uint32_t object, uint32_t duration, void (*completed_cb)(void)); /* common_fade_in_animation */
extern uint32_t audio_terminal_display_queue_handle;
extern uint8_t audio_uart_registry_context_20003e50[];
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t, const char *, const char *, const char *,
                               uint32_t, const char *, ...);
extern uint32_t compressed_log_output(uint32_t, const char *, const char *, ...);

static const char module[] = "terminal";
static const char path[] =
    G2_STOCK_ROOT "\\app\\gui\\terminal\\terminal.c";
static const char function[] = "Terminal_ui_event_handler";
static const char startup[] = "terminal display startup";
static const char startup_short[] = "[terminal]terminal display startup";
static const char shutdown[] = "terminal display exit";
static const char shutdown_short[] = "[terminal]terminal display exit";

uint32_t audio_uart_registry_callback_5e44f6(uint32_t event,
                                                const void *payload,
                                                uint32_t length,
                                                uint32_t context) {
    uint8_t incoming[8];
    audio_uart_buffer_zero(incoming, 8u, 0u);
    (void)audio_registry_ring_connect_enter_5e438e(0u);
    if (event == 2u) {
        if (audio_log_flags() & 2u)
            audio_log_extended(3u, module, path, function, 0xb0u, startup);
        if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
            (void)compressed_log_output(0x0c000000u, startup_short, startup_short);
        audio_tracepoint_reset_pull_478110(0u);
        audio_ble_status_register_callback(audio_terminal_runtime_event_callback_1);
        audio_terminal_ui_start_5e716c(context);
        audio_terminal_ui_status_5e7b74(1u, 0u);
        *(uint32_t *)(void *)(audio_uart_registry_context_20003e50 + 4u) =
            audio_terminal_display_queue_handle;
        audio_uart_page_58c238(audio_terminal_display_queue_handle, 250u, 0);
        audio_terminal_ui_exit_sync_5e42ec();
    } else if (event == 3u) {
        if (payload != 0 && length >= 8u) {
            audio_uart_checksum_copy(incoming, payload, 8u);
            uint32_t word = (uint32_t)incoming[4] |
                            ((uint32_t)incoming[5] << 8u) |
                            ((uint32_t)incoming[6] << 16u) |
                            ((uint32_t)incoming[7] << 24u);
            audio_terminal_ui_status_5e7b74(incoming[0], word);
        }
    } else if (event == 4u) {
        audio_terminal_ui_tick_5e8008();
    } else if (event == 5u) {
        if (audio_log_flags() & 2u)
            audio_log_extended(3u, module, path, function, 0xc3u, shutdown);
        if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
            (void)compressed_log_output(0x0c000000u, shutdown_short, shutdown_short);
        audio_terminal_ui_exit_sync_5e42ec();
        audio_terminal_ui_stop_5e720c();
    }
    audio_registry_ring_connect_leave_5e43be();
    return 0u;
}
#endif /* 2.3.0.24 */
