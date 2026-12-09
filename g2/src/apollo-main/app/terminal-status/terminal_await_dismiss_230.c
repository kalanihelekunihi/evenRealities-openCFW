/* APP_PbTerminalTxEncodeAwaitUserDismiss, added in 2.3.0.24 (stock 0x5ec30c..0x5ec385). Tells the
 * app the user dismissed a pending query notification: a 4-byte payload holding the session id,
 * message type 32 on command 0xad.  Empty below 2.3.0.24. */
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
static const char function[] = "APP_PbTerminalTxEncodeAwaitUserDismiss";
static const char message[] = "terminal await user dismiss: magic=%d session=%lu";
static const char short_message[] = "[pb.terminal]terminal await user dismiss: magic=%d session=%lu";

uint32_t audio_terminal_await_user_dismiss_5ec30c(uint32_t session) {
    uint32_t payload;
    audio_uart_buffer_zero(&payload, sizeof payload, 0u);
    payload = session;
    if (audio_log_flags() & 2u)
        audio_log_extended(3u, module, path, function, 0x158u, message,
                           (uint32_t)audio_terminal_message_sequence + 1u, session);
    if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
        (void)compressed_log_output(0x0c800000u, short_message, short_message,
                                    (uint32_t)audio_terminal_message_sequence + 1u, session);
    return audio_terminal_send_message_5ce7c4(
        0xadu, 32u, &payload, ((uint32_t)audio_terminal_message_sequence + 1u) & 0xffu, 1u);
}
#endif
