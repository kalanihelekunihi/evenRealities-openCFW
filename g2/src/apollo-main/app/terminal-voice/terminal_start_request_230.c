/* APP_PbTerminalTxEncodeStartRequest, added in 2.3.0.24 (stock 0x5ebbce..0x5ebc4b).
 * Sends the one-byte (zero) terminal start request, message type 20, when the menu start
 * opens the connecting page.  Empty below 2.3.0.24. */
#include <stdint.h>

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
static const char function[] = "APP_PbTerminalTxEncodeStartRequest";
static const char message[] = "terminal start request: magic=%d";
static const char short_message[] = "[pb.terminal]terminal start request: magic=%d";

void audio_terminal_encode_start_request_5ebbce(void) {
    uint8_t payload[1];
    audio_uart_buffer_zero(payload, sizeof payload, 0u);
    if (audio_log_flags() & 2u)
        audio_log_extended(3u, module, path, function, 0xa7u, message,
                           (uint32_t)audio_terminal_message_sequence + 1u);
    if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
        (void)compressed_log_output(0x0c400000u, short_message, short_message,
                                    (uint32_t)audio_terminal_message_sequence + 1u);
    (void)audio_terminal_send_message_5ce7c4(
        0xa1u, 20u, payload, ((uint32_t)audio_terminal_message_sequence + 1u) & 0xffu, 1u);
}
#endif
