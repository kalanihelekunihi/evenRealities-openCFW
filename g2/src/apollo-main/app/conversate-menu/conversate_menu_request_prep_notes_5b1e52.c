/* Native APP_PbConversateTxEncodePrepNoteListRequest, 0x5b1e52..0x5b1f2d. */
#include <stdint.h>

struct conversate_menu_ostream {
    void *callback;
    void *state;
    uint32_t max_size;
    uint32_t bytes_written;
    const char *errmsg;
};
_Static_assert(sizeof(struct conversate_menu_ostream) == 20u,
               "nanopb ostream ABI");

extern uint8_t audio_conversate_response_frame_200f4808[4012];
extern uint8_t audio_conversate_response_encoded_2037c2a0[256];
extern uint8_t audio_conversate_last_magic_20074ff8;
extern const uint8_t audio_conversate_response_descriptor_775b24[];
extern void audio_uart_buffer_zero(void *, uint32_t, uint32_t);
extern void audio_pb_ostream_from_buffer(struct conversate_menu_ostream *,
                                         void *, uint32_t);
extern void *audio_uart_display_area_copy_439c04(void *, const void *, uint32_t);
extern uint32_t audio_pb_encode(struct conversate_menu_ostream *, const void *,
                                const void *);
extern uint8_t audio_uart_device_role_get(void);
extern uint32_t audio_ring_pb_tx_ble_475c1a(uint32_t, uint32_t, const void *,
                                             uint32_t);
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint32_t, const char *, const char *, const char *,
                               uint32_t, const char *, ...);
extern uint32_t compressed_log_output(uint32_t, const char *, const char *, ...);

static const char module[] = "pb.conversate";
static const char path[] =
    G2_STOCK_ROOT "\\platform\\protocols\\pb_service_conversate\\pb_service_conversate.c";
static const char function[] = "APP_PbConversateTxEncodePrepNoteListRequest";
static const char none[] = "(none)";
static const char encode_message[] = "Encoding failed: %s";
static const char encode_short[] = "[pb.conversate]Encoding failed: %s";

uint32_t audio_conversate_menu_request_prep_notes_5b1e52(void) {
    uint8_t *const frame = audio_conversate_response_frame_200f4808;
    uint8_t *const encoded = audio_conversate_response_encoded_2037c2a0;
    audio_uart_buffer_zero(frame, 4012u, 0u);
    frame[0] = 2u;
    frame[1] = (uint8_t)(audio_conversate_last_magic_20074ff8 + 1u);
    *(uint16_t *)(void *)(frame + 2u) = 4u;
    frame[4] = 0u;
    struct conversate_menu_ostream initial, stream;
    audio_pb_ostream_from_buffer(&initial, encoded, 256u);
    (void)audio_uart_display_area_copy_439c04(&stream, &initial, 20u);
    if (!(uint8_t)audio_pb_encode(&stream,
                                  audio_conversate_response_descriptor_775b24,
                                  frame)) {
        const char *const error = stream.errmsg ? stream.errmsg : none;
        if (audio_log_flags() & 2u)
            audio_log_extended(1u, module, path, function, 0x87u,
                               encode_message, error);
        if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
            (void)compressed_log_output(0x04400000u, encode_short,
                                        encode_short, error);
        return 5u;
    }
    const uint32_t length = stream.bytes_written;
    if (audio_uart_device_role_get() == 1u)
        (void)audio_ring_pb_tx_ble_475c1a(1u, 11u, encoded,
                                           (uint16_t)length);
    return 0u;
}

#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* 2.2.9.22 conversate menu requests (same frame/encode/notify path as above; descriptor root 0x79e5d0).
 * Frame: command id, magic+1, u16 which_payload at +2, payload at +4. */
extern void *audio_queue_copy_bytes(void *, const void *, uint32_t); /* memcpy 0x439be4 */
extern void audio_dump_hex(const char *, uint32_t, const uint8_t *, uint32_t); /* 0x43e1f4 */

static const char fn_lang[] = "APP_PbConversateTxEncodeLangSwitchReq";         /* ROM 0x7730c8 */
static const char fn_iface[] = "APP_PbConversateTxEncodeInterfaceSwitchReq";   /* ROM 0x7672cc */
static const char fn_end[] = "APP_PbConversateTxEncodeEndSessionRequest";      /* ROM 0x7672f8 */
static const char lang_null[] = "lang_key is NULL or empty";                  /* ROM 0x797ba0 */
static const char lang_null_short[] = "[pb.conversate]lang_key is NULL or empty"; /* ROM 0x7672a0 */
static const char hex_lang[] = "Conversate_pb_lang_switch_req";               /* ROM 0x78af88 */
static const char hex_iface[] = "Conversate_pb_interface_switch_req";         /* ROM 0x77eef0 */
static const char hex_end[] = "Conversate_pb_end_session_req";                /* ROM 0x78afa8 */

static uint8_t *conversate_req_frame(uint8_t command, uint16_t which)
{
    uint8_t *const frame = audio_conversate_response_frame_200f4808;
    audio_uart_buffer_zero(frame, 4012u, 0u);
    frame[0] = command;
    frame[1] = (uint8_t)(audio_conversate_last_magic_20074ff8 + 1u);
    *(uint16_t *)(void *)(frame + 2u) = which;
    return frame;
}

/* Encode the frame, hex dump it and notify the phone (master only). 0 ok, 5 encode failure. */
static uint32_t conversate_req_send(const char *fn, uint32_t line, const char *hex)
{
    uint8_t *const encoded = audio_conversate_response_encoded_2037c2a0;
    struct conversate_menu_ostream initial, stream;
    audio_pb_ostream_from_buffer(&initial, encoded, 256u);
    (void)audio_uart_display_area_copy_439c04(&stream, &initial, 20u);
    if (!(uint8_t)audio_pb_encode(&stream, audio_conversate_response_descriptor_775b24,
                                  audio_conversate_response_frame_200f4808)) {
        const char *const error = stream.errmsg ? stream.errmsg : none;
        if (audio_log_flags() & 2u)
            audio_log_extended(1u, module, path, fn, line, encode_message, error);
        if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
            (void)compressed_log_output(0x04400000u, encode_short, encode_short, error);
        return 5u;
    }
    const uint32_t length = stream.bytes_written;
    audio_dump_hex(hex, 16u, encoded, (uint16_t)length);
    if (audio_uart_device_role_get() == 1u)
        (void)audio_ring_pb_tx_ble_475c1a(1u, 11u, encoded, (uint16_t)length);
    return 0u;
}

/* 0x5c84e0: command 0xa6, field 16 bytes(8) language key (u16 size at +4, data at +6). */
uint32_t APP_PbConversateTxEncodeLangSwitchReq_5c84e0(const char *key, uint32_t len)
{
    if (key == 0 || len == 0u) {
        if (audio_log_flags() & 2u)
            audio_log_extended(1u, module, path, fn_lang, 240u, lang_null);
        if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
            (void)compressed_log_output(0x04000000u, lang_null_short, lang_null_short);
        return 6u;
    }
    if (len >= 9u)
        len = 8u;
    uint8_t *const frame = conversate_req_frame(0xa6u, 16u);
    (void)audio_queue_copy_bytes(frame + 6u, key, len);
    *(uint16_t *)(void *)(frame + 4u) = (uint16_t)len;
    return conversate_req_send(fn_lang, 257u, hex_lang);
}

/* 0x5c8620: command 0xa4, field 14 {transcribe, ai_cue}. */
uint32_t APP_PbConversateTxEncodeInterfaceSwitchReq_5c8620(uint8_t transcribe, uint8_t ai_cue)
{
    uint8_t *const frame = conversate_req_frame(0xa4u, 14u);
    frame[4] = transcribe;
    frame[5] = ai_cue;
    return conversate_req_send(fn_iface, 284u, hex_iface);
}

/* 0x5c86fa: command 0xa8, field 18 (empty). */
uint32_t APP_PbConversateTxEncodeEndSessionRequest_5c86fa(void)
{
    (void)conversate_req_frame(0xa8u, 18u);
    return conversate_req_send(fn_end, 308u, hex_end);
}
#endif
