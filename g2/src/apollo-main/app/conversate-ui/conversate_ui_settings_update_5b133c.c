/* Native conversate_ui_settings_update 0x5b133c..0x5b13fd. */
#include <stdint.h>

extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint32_t, const char *, const char *, const char *,
                               uint32_t, const char *, ...);
extern void audio_log_simple(uint32_t, const char *, const char *, ...);

/* The machine cell ends at the separately owned tag-storage cell. */
__attribute__((used, section(".g2_conversate_machine_context_200e3aec")))
/* 2.2.9.22 (stock 0x200e3e6c) is 16 bytes: +6 current language key[8] with [14] = 0, [15] set by end
 * session (app_close clears all 16). */
uint8_t audio_conversate_machine_context_200e3aec[G2_FW_SINCE(2, 2, 9, 22, 16u, 8u)];

/* UI-state byte at 0x20071368 is owned by conversate_ui_state_ram_20071368.c. */
/* UI ctx = state byte (+0) + this extension (+0x01..+0x94) + deinit tail (+0x95..), contiguous and
 * word-aligned as in stock: g2-apollo-main.ld places the three sections in order; aligned(1) and
 * tools/build/sources.py _KEEP_PACKED keep this array unpadded (intended correction 2026-12-04, PROGRESS "conversate UI ctx
 * layout"). 2.2.9.22 (stock 0x20072e2c) is 0xbc bytes: the tail grows; ctx +0xac lang req, +0xb0 s8
 * pending lang, +0xb4 interface req, +0xb8 s8 pending interface. */
__attribute__((used, aligned(1), section(".g2_conversate_ui_settings_extension_20071369")))
uint8_t audio_conversate_ui_settings_extension_20071369[0x94u];

static const char module[] = "conversate.ui";
static const char path[] =
    G2_STOCK_ROOT "\\app\\gui\\conversate\\conversate_ui.c";
static const char function[] = "conversate_ui_settings_update";
static const char message[] =
    "ai_cue_display:%d, transcribe_display:%d, tag_display_height:%d, auto_pop_en:%d, cue_duration:%d";
static const char short_message[] =
    "[conversate.ui]ai_cue_display:%d, transcribe_display:%d, tag_display_height:%d, auto_pop_en:%d, cue_duration:%d";

void audio_conversate_apply_config_5b133c(void) {
    const uint8_t *const settings = audio_conversate_machine_context_200e3aec + 1u;
    uint8_t *const ui = audio_conversate_ui_settings_extension_20071369;
    ui[0x8b] = settings[0];
    ui[0x8c] = settings[1];
    const uint32_t height = settings[1] != 0u ? 204u : 288u;
    ui[0x8f] = (uint8_t)height;
    ui[0x90] = (uint8_t)(height >> 8);
    ui[0x91] = 0u;
    ui[0x92] = 0u;
    ui[0x8d] = (settings[2] != 0u && settings[0] != 0u) ? 1u : 0u;
    ui[0x93] = settings[4];
    if (audio_log_flags() & 2u)
        audio_log_extended(3u, module, path, function, G2_FW_SINCE(2, 2, 9, 22, 390u, 388u), message,
                           ui[0x8b], ui[0x8c], height, ui[0x8d], ui[0x93]);
    if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
        audio_log_simple(0x0d400000u, short_message, short_message,
                         ui[0x8b], ui[0x8c], height, ui[0x8d], ui[0x93]);
}
