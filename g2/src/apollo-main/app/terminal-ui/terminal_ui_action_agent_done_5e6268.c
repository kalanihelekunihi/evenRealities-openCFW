/* Terminal FSM agent-done action, stock 0x5e6268..0x5e638d. */
#include <stdint.h>
#include "terminal_reset_assets_20261016.h"
#include "g2_fw_version.h"

#if G2_FW_AT_LEAST(2, 3, 0, 24)
/* 2.3.0.24 terminal_ui_action_agent_done 0x604aec: same stop/reset sequence plus the
 * thinking-word clear; the "done while blocked" branch is gone; idle texts are i18n ids. */
#include "terminal_i18n.h"
extern uint8_t audio_terminal_ui_state_base[0x298]; /* stock 0x2006fa18 */
extern void audio_terminal_reset_preclear_5e7f26(void);
extern void audio_terminal_asr_timeout_stop_5e7fc0(void);
extern void audio_terminal_ui_stop_service_b_5ec268(void);
extern void audio_terminal_ui_stop_service_c_5ebbc6(void);
extern void audio_terminal_ui_stop_service_d_5ec770(void);
extern void audio_terminal_ui_stop_service_e_5ec9c0(void);
extern void audio_terminal_reset_ancillary_5e65f8(void);
extern void audio_terminal_ui_content_trigger_clear_6032f0(void);
extern void audio_uart_page_43dfa4(void *,uint32_t);
extern void audio_terminal_image_set_5e47fe(void *,const void *);
extern const char *audio_uart_page_49942e(uint8_t *,const char *);
extern void audio_terminal_elapsed_clear_5e4894(void);
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);

static const char module[]="terminal.ui";
static const char path[]=G2_STOCK_ROOT "\\app\\gui\\terminal\\terminal_ui.c";
static const char function[]="terminal_ui_action_agent_done";
static const char cleared[]="agent done, back to idle (from state=%d)";
static const char cleared_short[]="[terminal.ui]agent done, back to idle (from state=%d)";
static uint32_t word(uint32_t offset) {
    return *(const uint32_t *)(const void *)(audio_terminal_ui_state_base+offset);
}

uint32_t audio_terminal_ui_action_5e6268(uint32_t old_state,uint32_t event_payload) {
    (void)event_payload;
    audio_terminal_reset_preclear_5e7f26();
    audio_terminal_asr_timeout_stop_5e7fc0();
    audio_terminal_ui_stop_service_b_5ec268();
    audio_terminal_ui_stop_service_c_5ebbc6();
    audio_terminal_ui_stop_service_d_5ec770();
    audio_terminal_ui_stop_service_e_5ec9c0();
    audio_terminal_reset_ancillary_5e65f8();
    audio_terminal_ui_content_trigger_clear_6032f0();
    audio_terminal_ui_state_base[0x279u]=0u;
    *(uint32_t *)(void *)(audio_terminal_ui_state_base+0x27cu)=0u;
    uint32_t icon=word(0x1d8u),title=word(0x1dcu);
    uint32_t label=word(0x1e0u),sub=word(0x1e8u);
    if (icon!=0u && title!=0u && label!=0u && sub!=0u) {
        audio_uart_page_43dfa4((void *)(uintptr_t)icon,1u);
        audio_terminal_image_set_5e47fe((void *)(uintptr_t)title,&audio_terminal_asset_7733a8);
        (void)audio_uart_page_49942e((uint8_t *)(uintptr_t)label,
                                     TUI_TEXT(0,"ID_TERMINAL_WAITING_INPUT"));
        (void)audio_uart_page_49942e((uint8_t *)(uintptr_t)sub,
                                     TUI_TEXT(0,"ID_TERMINAL_TAP_HOLD_TO_INPUT"));
        audio_terminal_elapsed_clear_5e4894();
    }
    if ((audio_log_flags()&2u)!=0u)
        audio_log_extended(3u,module,path,function,0x518u,cleared,(uint32_t)(uint8_t)old_state);
    if ((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
        (void)compressed_log_output(0x0c400000u,cleared_short,cleared_short,
                                    (uint32_t)(uint8_t)old_state);
    return 0u;
}

#else
extern uint8_t audio_terminal_ui_state_base[0x2a0];
extern void audio_terminal_reset_preclear_5e7f26(void);
extern void audio_terminal_asr_timeout_stop_5e7fc0(void);
extern void audio_terminal_ui_stop_service_b_5ec268(void);
extern void audio_terminal_ui_stop_service_c_5ebbc6(void);
extern void audio_terminal_ui_stop_service_d_5ec770(void);
extern void audio_terminal_ui_stop_service_e_5ec9c0(void);
extern void audio_terminal_reset_ancillary_5e65f8(void);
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
static const char function[]="terminal_ui_action_agent_done";
static const char blocked[]="agent done while blocked, keep blocked UI";
static const char blocked_short[]="[terminal.ui]agent done while blocked, keep blocked UI";
static const char cleared[]="agent done, back to idle (from state=%d)";
static const char cleared_short[]="[terminal.ui]agent done, back to idle (from state=%d)";
static const char waiting[]="Waiting input";
static const char hint[]="[Tap & hold to input]";
static uint32_t word(uint32_t offset) {
    const uint8_t *p=audio_terminal_ui_state_base+offset;
    return (uint32_t)p[0]|((uint32_t)p[1]<<8)|
           ((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);
}
static void zero_word(uint32_t offset) {
    uint8_t *p=audio_terminal_ui_state_base+offset;
    p[0]=0u;p[1]=0u;p[2]=0u;p[3]=0u;
}

uint32_t audio_terminal_ui_action_5e6268(uint32_t old_state,uint32_t event_payload) {
    (void)event_payload;
    audio_terminal_reset_preclear_5e7f26();
    audio_terminal_asr_timeout_stop_5e7fc0();
    audio_terminal_ui_stop_service_b_5ec268();
    audio_terminal_ui_stop_service_c_5ebbc6();
    audio_terminal_ui_stop_service_d_5ec770();
    audio_terminal_ui_stop_service_e_5ec9c0();
    audio_terminal_reset_ancillary_5e65f8();
    audio_terminal_ui_state_base[0x280u]=0u;
    zero_word(0x284u);
    if ((uint8_t)old_state==3u) {
        if ((audio_log_flags()&2u)!=0u)
            audio_log_extended(3u,module,path,function,0x569u,blocked);
        if ((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
            (void)compressed_log_output(0x0c000000u,blocked_short,blocked_short);
        return 0u;
    }
    uint32_t icon=word(0x1ccu),title=word(0x1d0u);
    uint32_t label=word(0x1d4u),sub=word(0x1dcu);
    if (icon!=0u && title!=0u && label!=0u && sub!=0u) {
        audio_uart_page_43dfa4((void *)(uintptr_t)icon,1u);
        audio_terminal_processing_prepare_5ea30c();
        audio_terminal_image_set_5e47fe((void *)(uintptr_t)title,&audio_terminal_asset_7733a8);
        (void)audio_uart_page_49942e((uint8_t *)(uintptr_t)label,waiting);
        (void)audio_uart_page_49942e((uint8_t *)(uintptr_t)sub,hint);
        audio_terminal_elapsed_clear_5e4894();
    }
    if ((audio_log_flags()&2u)!=0u)
        audio_log_extended(3u,module,path,function,0x574u,cleared,(uint32_t)(uint8_t)old_state);
    if ((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
        (void)compressed_log_output(0x0c400000u,cleared_short,cleared_short,
                                    (uint32_t)(uint8_t)old_state);
    return 0u;
}
#endif /* 2.3.0.24 */
