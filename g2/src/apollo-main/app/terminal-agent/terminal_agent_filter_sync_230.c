/* APP_PbTerminalTxEncodeAgentFilterSync, added in 2.3.0.24 (stock 0x5ec01a..0x5ec09b).
 * Tells the host which agent the session list is filtered to (4-byte agent id, 0 = all),
 * message type 29, when an entry of the terminal system menu is picked.  Empty below
 * 2.3.0.24. */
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
static const char function[] = "APP_PbTerminalTxEncodeAgentFilterSync";
static const char message[] = "terminal agent filter sync: magic=%d agent=%lu";
static const char short_message[] = "[pb.terminal]terminal agent filter sync: magic=%d agent=%lu";

/* 2.3.0.24 0x5ec01a (APP_PbTerminalTxEncodeAgentFilterSync, row APP_PbTerminalTxEncodeNewSessionRequest): line 270, type 29 */
uint32_t audio_terminal_agent_filter_sync_5ec01a(uint32_t agent) {
    uint32_t payload;
    audio_uart_buffer_zero(&payload, sizeof payload, 0u);
    payload = agent;
    if (audio_log_flags() & 2u)
        audio_log_extended(3u, module, path, function, 0x10eu, message,
                           (uint32_t)audio_terminal_message_sequence + 1u, agent);
    if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
        (void)compressed_log_output(0x0c800000u, short_message, short_message,
                                    (uint32_t)audio_terminal_message_sequence + 1u, agent);
    return audio_terminal_send_message_5ce7c4(
        0xacu, 29u, &payload, ((uint32_t)audio_terminal_message_sequence + 1u) & 0xffu, 1u);
}
#endif
