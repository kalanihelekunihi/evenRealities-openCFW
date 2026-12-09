/* APP_PbTerminalTxEncodeExitNotify, added in 2.3.0.24 (stock 0x5ebc4c..0x5ebcc9; functions.tsv
 * pairs it with the removed APP_PbTerminalTxEncodeStatusReply).  Tells the app the glasses left
 * the terminal: a 1-byte zero payload, message type 21.  Empty below 2.3.0.24. */
#include <stdint.h>
#include "g2_fw_version.h"

#if G2_FW_AT_LEAST(2, 3, 0, 24)
extern uint8_t audio_terminal_message_sequence; /* stock 2.3.0.24 RAM 0x200784b5 */
extern void audio_uart_buffer_zero(void *, uint32_t, uint32_t);
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t, const char *, const char *, const char *,
                               uint32_t, const char *, ...);
extern uint32_t compressed_log_output(uint32_t, const char *, const char *, ...);
extern uint32_t audio_terminal_send_message_5ce7c4(uint32_t, uint32_t,
                                                    const void *, uint32_t,
                                                    uint32_t);

static const char module[] = "pb.terminal";
static const char path[] = G2_STOCK_ROOT "\\platform\\protocols\\pb_service_terminal\\pb_service_terminal.c";
static const char function[] = "APP_PbTerminalTxEncodeExitNotify";
static const char message[] = "terminal exit notify: magic=%d";
static const char short_message[] = "[pb.terminal]terminal exit notify: magic=%d";

uint32_t audio_terminal_exit_notify_5ebc4c(void) {
    uint8_t payload;
    audio_uart_buffer_zero(&payload, sizeof payload, 0u);
    if (audio_log_flags() & 2u)
        audio_log_extended(3u, module, path, function, 0xb4u, message,
                           (uint32_t)audio_terminal_message_sequence + 1u);
    if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
        (void)compressed_log_output(0x0c400000u, short_message, short_message,
                                    (uint32_t)audio_terminal_message_sequence + 1u);
    return audio_terminal_send_message_5ce7c4(
        0xabu, 21u, &payload, ((uint32_t)audio_terminal_message_sequence + 1u) & 0xffu, 1u);
}
#endif
