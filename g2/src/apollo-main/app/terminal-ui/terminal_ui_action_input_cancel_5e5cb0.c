/* Terminal FSM input-cancel action, stock 0x5e5cb0..0x5e5dd7.
 * 2.3.0.24 (0x6046d4): UI-state offsets moved, the notify area is cleared inline and the
 * content-update trigger (0x6032f0) with it, the first-prompt flag is read from the store
 * (+0xa256), i18n texts, no processing-area prepare (0x5ea30c), and the action returns
 * 13 when the payload is negative, else 0 (meaning set by the 2.3.0.24 FSM dispatch). */
#include <stdint.h>
#include "terminal_ui_state_layout.h"
#include "terminal_i18n.h"
#include "terminal_reset_assets_20261016.h"

extern uint8_t audio_terminal_ui_state_base[TUI_SIZE];
extern void audio_terminal_reset_preclear_5e7f26(void);
extern void audio_terminal_asr_timeout_stop_5e7fc0(void);
extern uint32_t audio_terminal_reset_mode_notice_54f50e(uint32_t);
extern void audio_terminal_processing_hide_5e4878(uint32_t);
extern void audio_terminal_ui_stop_service_b_5ec268(void);
#if G2_FW_AT_LEAST(2, 3, 0, 24)
extern uint8_t audio_td_state[];
extern void audio_terminal_ui_content_trigger_clear_6032f0(void);
#else
extern void audio_td_notify_state_clear(void);
#endif
extern void audio_uart_buffer_zero(void *,uint32_t,uint32_t);
extern void audio_terminal_encode_voice_input_5cec72(const uint8_t *);
#if !G2_FW_AT_LEAST(2, 3, 0, 24)
extern uint8_t audio_td_flag_b_get(void);
#endif
extern void audio_uart_page_43dfa4(void *,uint32_t);
extern void audio_terminal_processing_prepare_5ea30c(void);
extern void audio_terminal_image_set_5e47fe(void *,const void *);
extern const char *audio_uart_page_49942e(uint8_t *,const char *);
extern void audio_terminal_elapsed_clear_5e4894(void);
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);

static const char module[]="terminal.ui";
static const char path[]=G2_STOCK_ROOT "\\app\\gui\\terminal\\terminal_ui.c";
static const char function[]="terminal_ui_action_input_cancel";
static const char first[]="new session first prompt input cancelled, waiting retry";
static const char first_short[]="[terminal.ui]new session first prompt input cancelled, waiting retry";
static const char idle[]="input cancelled, back to idle";
static const char idle_short[]="[terminal.ui]input cancelled, back to idle";
static const char waiting[]="Waiting input";
static const char hint[]="[Tap & hold to input]";
static uint32_t word(uint32_t offset) {
    const uint8_t *p=audio_terminal_ui_state_base+offset;
    return (uint32_t)p[0]|((uint32_t)p[1]<<8)|
           ((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);
}

uint32_t audio_terminal_ui_action_5e5cb0(uint32_t old_state,uint32_t event_payload) {
#if !G2_FW_AT_LEAST(2, 3, 0, 24)
    (void)event_payload;
#endif
    audio_terminal_reset_preclear_5e7f26();
    audio_terminal_asr_timeout_stop_5e7fc0();
    if ((uint8_t)old_state==4u) {
        (void)audio_terminal_reset_mode_notice_54f50e(6u);
        audio_terminal_processing_hide_5e4878(word(TUI_OFF(0x1f8u)));
    }
    audio_terminal_ui_stop_service_b_5ec268();
#if G2_FW_AT_LEAST(2, 3, 0, 24)
    audio_uart_buffer_zero(audio_td_state,0x804u,0u);
    audio_terminal_ui_content_trigger_clear_6032f0();
#else
    audio_td_notify_state_clear();
#endif
    uint8_t packet=0u;
    audio_uart_buffer_zero(&packet,1u,0u);
    packet=5u;
    audio_terminal_encode_voice_input_5cec72(&packet);
#if G2_FW_AT_LEAST(2, 3, 0, 24)
    if (audio_td_state[0xa256u]!=0u) {
#else
    if (audio_td_flag_b_get()!=0u) {
#endif
        if ((audio_log_flags()&2u)!=0u)
            audio_log_extended(3u,module,path,function,G2_FW_SINCE(2, 3, 0, 24, 0x4afu, 0x4ceu),first);
        if ((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
            (void)compressed_log_output(0x0c000000u,first_short,first_short);
    }
    uint32_t icon=word(TUI_OFF(0x1ccu)),title=word(TUI_OFF(0x1d0u));
    uint32_t label=word(TUI_OFF(0x1d4u)),sub=word(TUI_OFF(0x1dcu));
    if (icon!=0u && title!=0u && label!=0u && sub!=0u) {
        audio_uart_page_43dfa4((void *)(uintptr_t)icon,1u);
#if !G2_FW_AT_LEAST(2, 3, 0, 24)
        audio_terminal_processing_prepare_5ea30c();
#endif
        audio_terminal_image_set_5e47fe((void *)(uintptr_t)title,&audio_terminal_asset_7733a8);
        (void)audio_uart_page_49942e((uint8_t *)(uintptr_t)label,TUI_TEXT(waiting,"ID_TERMINAL_WAITING_INPUT"));
        (void)audio_uart_page_49942e((uint8_t *)(uintptr_t)sub,TUI_TEXT(hint,"ID_TERMINAL_TAP_HOLD_TO_INPUT"));
        audio_terminal_elapsed_clear_5e4894();
    }
    if ((audio_log_flags()&2u)!=0u)
        audio_log_extended(3u,module,path,function,G2_FW_SINCE(2, 3, 0, 24, 0x4b9u, 0x4d9u),idle);
    if ((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
        (void)compressed_log_output(0x0c000000u,idle_short,idle_short);
#if G2_FW_AT_LEAST(2, 3, 0, 24)
    return (int32_t)event_payload<0 ? 13u : 0u;
#else
    return 0u;
#endif
}
