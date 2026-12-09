/* Stock 2.3.0.24 APP_PbTerminalTxEncodeThinkingWordSync 0x5ec3a4: send the current thinking
 * word (cmd 0xae, type 33) as {u32 session, u16 length, text[length]} in a 40-byte payload. */
#include <stdint.h>
#include "g2_fw_version.h"

#if G2_FW_AT_LEAST(2, 3, 0, 24)
extern uint8_t audio_terminal_message_sequence; /* stock 2.3.0.24 RAM 0x200784b5 */
extern void audio_uart_buffer_zero(void *, uint32_t, uint32_t);
extern uint32_t strlen(const char *);
extern void *memcpy(void *, const void *, uint32_t);
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t, const char *, const char *, const char *,
                               uint32_t, const char *, ...);
extern uint32_t compressed_log_output(uint32_t, const char *, const char *, ...);
extern uint32_t audio_terminal_send_message_5ce7c4(uint32_t, uint32_t,
                                                    const void *, uint32_t,
                                                    uint32_t);

static const char module[] = "pb.terminal";
static const char path[] = G2_STOCK_ROOT "\\platform\\protocols\\pb_service_terminal\\pb_service_terminal.c";
static const char function[] = "APP_PbTerminalTxEncodeThinkingWordSync";
static const char null_message[] = "terminal thinking word sync text is null";
static const char null_short[] = "[pb.terminal]terminal thinking word sync text is null";
static const char length_message[] = "terminal thinking word sync invalid text length=%u";
static const char length_short[] = "[pb.terminal]terminal thinking word sync invalid text length=%u";
static const char message[] = "terminal thinking word sync: magic=%d session=%lu text=\"%.*s\"";
static const char short_message[] =
    "[pb.terminal]terminal thinking word sync: magic=%d session=%lu text=\"%.*s\"";

uint32_t audio_terminal_thinking_word_sync_5ec3a4(uint32_t session, const char *text) {
    uint8_t payload[40];
    audio_uart_buffer_zero(payload, sizeof payload, 0u);
    if (text == 0) {
        if (audio_log_flags() & 2u)
            audio_log_extended(1u, module, path, function, 0x167u, null_message);
        if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
            (void)compressed_log_output(0x04000000u, null_short, null_short);
        return 6u;
    }
    uint32_t length = strlen(text);
    if (length == 0u || length > 32u) {
        if (audio_log_flags() & 2u)
            audio_log_extended(1u, module, path, function, 0x16du, length_message, length);
        if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
            (void)compressed_log_output(0x04400000u, length_short, length_short, length);
        return 11u;
    }
    *(uint32_t *)(void *)payload = session;
    *(uint16_t *)(void *)(payload + 4) = (uint16_t)length;
    memcpy(payload + 6, text, length);
    if (audio_log_flags() & 2u)
        audio_log_extended(3u, module, path, function, 0x175u, message,
                           (uint32_t)audio_terminal_message_sequence + 1u, session,
                           length, text);
    if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
        (void)compressed_log_output(0x0d000000u, short_message, short_message,
                                    (uint32_t)audio_terminal_message_sequence + 1u, session,
                                    length, text);
    return audio_terminal_send_message_5ce7c4(
        0xaeu, 33u, payload, ((uint32_t)audio_terminal_message_sequence + 1u) & 0xffu, 1u);
}
#endif
