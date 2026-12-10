/* Native conversate_action_prep_note_list_update 0x5b5150..0x5b52c9. */
#include <stdint.h>

extern void audio_conversate_prep_note_list_update_5b4378(const void *);
extern uint32_t audio_conversate_ui_state_get_5b16d0(void);
extern uint32_t audio_uart_device_role_get(void);
extern uint32_t audio_system_alert_command_45a8ee(uint32_t, uint32_t,
                                                   uint32_t, uint32_t);
extern void audio_conversate_enter_loading_5b57ac(void);
extern void audio_conversate_report_5b02e4(uint32_t, uint32_t);
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint32_t, const char *, const char *, const char *,
                               uint32_t, const char *, ...);
extern void audio_log_simple(uint32_t, const char *, const char *, ...);

static const char module[] = "conversate";
static const char path[] =
    G2_STOCK_ROOT "\\app\\gui\\conversate\\conversate_pb_msg_handler.c";
static const char function[] = "conversate_action_prep_note_list_update";
static const char null_message[] = "conversate prep note list data is NULL";
static const char null_short[] = "[conversate]conversate prep note list data is NULL";
static const char received[] = "prep note list data received(count: %d, first: %s)";
static const char received_short[] =
    "[conversate]prep note list data received(count: %d, first: %s)";
static const char empty[] = "prep note list data received(count: 0)";
static const char empty_short[] = "[conversate]prep note list data received(count: 0)";
static const char skip[] = "prep note list empty, skip & start and enter loading directly";
static const char skip_short[] =
    "[conversate]prep note list empty, skip & start and enter loading directly";

#define PNL_L(l922, lold) G2_FW_SINCE(2, 2, 9, 22, l922, lold)
#if G2_FW_AT_LEAST(2, 2, 9, 22)
extern void conversate_ui_lang_items_from_list_5c73dc(const uint8_t *list);
extern void *aeabi_memset_43c0e4(void *dst, uint32_t len, int32_t value);
extern void *audio_queue_copy_bytes(void *, const void *, uint32_t);
static const char menu_cfg[] = "prep note menu config: transcribe=%d, ai_cue=%d, lang_count=%d, cur_lang=%s";
static const char menu_cfg_short[] =
    "[conversate]prep note menu config: transcribe=%d, ai_cue=%d, lang_count=%d, cur_lang=%s";
static const char no_cfg[] = "prep note list has no menu config, keep legacy fixed menu";
static const char no_cfg_short[] = "[conversate]prep note list has no menu config, keep legacy fixed menu";
static const char running[] = "ignore prep note menu config while conversate is running";
static const char running_short[] = "[conversate]ignore prep note menu config while conversate is running";
static const char end_empty[] = "end session list empty, show prompt and exit conversate";
static const char end_empty_short[] = "[conversate]end session list empty, show prompt and exit conversate";

/* stock 0x5cbb8c: zero dst[cap], copy min(len, cap - 1) bytes. */
static void pnl_copy_bounded_5cbb8c(uint8_t *dst, uint32_t cap, const uint8_t *src, uint32_t len)
{
    if (len >= cap - 1u)
        len = cap - 1u;
    (void)aeabi_memset_43c0e4(dst, cap, 0);
    if (len != 0u)
        (void)audio_queue_copy_bytes(dst, src, len);
}
#endif

/* 2.2.9.22 list message adds a menu config at +0xaa8: has_config, +0xaaa transcribe, +0xaab ai_cue,
 * +0xaac language count, +0xaae 20 language items, +0xe1e current key length, +0xe20 current key. */
uint32_t audio_conversate_action_5b5150(void *context, const void *arg1,
                                           void *arg2) {
#if !G2_FW_AT_LEAST(2, 2, 9, 22)
    (void)context;
#endif
    (void)arg2;
    if (!arg1) {
        if (audio_log_flags() & 2u)
            audio_log_extended(1u, module, path, function, G2_FW_SINCE(2, 3, 2, 14, 327u, PNL_L(322u, 300u)), null_message);
        if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
            audio_log_simple(0x04000000u, null_short, null_short);
        return UINT32_MAX;
    }
    const uint8_t *const packet = (const uint8_t *)arg1;
    const uint16_t count = (uint16_t)((uint16_t)packet[0] | ((uint16_t)packet[1] << 8));
    if (count != 0u) {
        if (audio_log_flags() & 2u)
            audio_log_extended(3u, module, path, function, G2_FW_SINCE(2, 3, 2, 14, 331u, PNL_L(326u, 304u)), received,
                               count, packet + 10);
        if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
            audio_log_simple(0x0c800000u, received_short, received_short,
                             count, packet + 10);
    } else {
        if (audio_log_flags() & 2u)
            audio_log_extended(3u, module, path, function, G2_FW_SINCE(2, 3, 2, 14, 333u, PNL_L(328u, 306u)), empty);
        if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
            audio_log_simple(0x0c000000u, empty_short, empty_short);
    }
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    uint8_t *const ctx = (uint8_t *)context;   /* machine context */
    const uint8_t state = (uint8_t)audio_conversate_ui_state_get_5b16d0();
    const uint8_t end_session = ctx[15];
    ctx[15] = 0u;
    if (ctx[0] == 0u) {
        if (packet[0xaa8] != 0u) {
            ctx[2] = packet[0xaaa] != 0u ? 1u : 0u;
            ctx[1] = packet[0xaab] != 0u ? 1u : 0u;
            pnl_copy_bounded_5cbb8c(ctx + 6, 9u, packet + 0xe20,
                                    (uint32_t)packet[0xe1e] | ((uint32_t)packet[0xe1f] << 8));
            conversate_ui_lang_items_from_list_5c73dc(packet + 0xaaa);
            const uint32_t lang_count = (uint32_t)packet[0xaac] | ((uint32_t)packet[0xaad] << 8);
            if (audio_log_flags() & 2u)
                audio_log_extended(3u, module, path, function, G2_FW_SINCE(2, 3, 2, 14, 349u, 344u), menu_cfg, ctx[2], ctx[1], lang_count,
                                   (const char *)(ctx + 6));
            if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
                audio_log_simple(0x0d000000u, menu_cfg_short, menu_cfg_short, ctx[2], ctx[1], lang_count,
                                 (const char *)(ctx + 6));
        } else {
            ctx[6] = 0u;
            conversate_ui_lang_items_from_list_5c73dc(0);
            if (audio_log_flags() & 2u)
                audio_log_extended(3u, module, path, function, G2_FW_SINCE(2, 3, 2, 14, 353u, 348u), no_cfg);
            if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
                audio_log_simple(0x0c000000u, no_cfg_short, no_cfg_short);
        }
    } else {
        if (audio_log_flags() & 2u)
            audio_log_extended(2u, module, path, function, G2_FW_SINCE(2, 3, 2, 14, 355u, 350u), running);
        if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
            audio_log_simple(0x08000000u, running_short, running_short);
    }
    audio_conversate_prep_note_list_update_5b4378(arg1);
    if (state != 0u && count == 0u && state == 3u && end_session != 0u) {
        /* Back from END_SESSION with nothing left: show "session ended" and exit. */
        if (audio_log_flags() & 2u)
            audio_log_extended(3u, module, path, function, G2_FW_SINCE(2, 3, 2, 14, 367u, 362u), end_empty);
        if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
            audio_log_simple(0x0c000000u, end_empty_short, end_empty_short);
        audio_conversate_report_5b02e4(20u, 0u);
        return 0u;
    }
#else
    audio_conversate_prep_note_list_update_5b4378(arg1);
    const uint8_t state = (uint8_t)audio_conversate_ui_state_get_5b16d0();
#endif
    if (state == 0u) {
        if (audio_uart_device_role_get() == 1u)
            (void)audio_system_alert_command_45a8ee(11u, 0u, 0u, 500u);
    } else if (count == 0u && state == 3u) {
        if (audio_log_flags() & 2u)
            audio_log_extended(3u, module, path, function, G2_FW_SINCE(2, 3, 2, 14, 371u, PNL_L(366u, 319u)), skip);
        if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
            audio_log_simple(0x0c000000u, skip_short, skip_short);
        audio_conversate_enter_loading_5b57ac();
        audio_conversate_report_5b02e4(12u, 0u);
    } else {
        audio_conversate_report_5b02e4(2u, 0u);
    }
    return 0u;
}
