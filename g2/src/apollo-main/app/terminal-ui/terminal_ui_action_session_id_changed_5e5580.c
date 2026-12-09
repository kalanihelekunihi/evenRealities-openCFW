/* Terminal FSM session-id-change action, stock 0x5e5580..0x5e5767. */
#include <stdint.h>
#include "g2_fw_version.h"

#if G2_FW_AT_LEAST(2, 3, 0, 24)
/* 2.3.0.24 terminal_ui_action_session_id_changed 0x603d58: no blocked-UI early return and
 * no BLE event mapping.  It restores a menu display-off (fades the mask out), stops the
 * voice/ASR timers, releases the audio app when leaving state 4, rebuilds the system menu,
 * stops services a..e, resets the content trigger and clears +0x276.  A notification activate (state 10, flag +0x277,
 * saved session == payload) shows the thinking view; otherwise 0x603b98 restores the
 * view without the candidate lookup. */
#include "terminal_ui_state_layout.h"

extern uint8_t audio_terminal_ui_state_base[TUI_SIZE]; /* stock 2.3.0.24 0x2006fa18 */
extern uint8_t menu_display_off_get_468c8a(void); /* menu_page.c, 2.3.0.24 0x464826 */
extern void menu_display_restore_468c92(void);   /* menu_page.c, 2.3.0.24 0x46484c */
extern void audio_terminal_reset_preclear_5e7f26(void);  /* voice_timeout_stop 0x606884 */
extern void audio_terminal_asr_timeout_stop_5e7fc0(void); /* 0x606936 */
extern void audio_conversate_page_hide_54f50e(uint32_t); /* AUDM_appRelease 0x56e2e6 */
extern void audio_terminal_system_menu_build_601bd8(uint32_t);
extern int32_t audio_terminal_runtime_event_from_ble(uint8_t, uint8_t, uint32_t);
extern void audio_terminal_ui_stop_service_a_5eceb2(void);
extern void audio_terminal_ui_stop_service_b_5ec268(void);
extern void audio_terminal_ui_stop_service_c_5ebbc6(void);
extern void audio_terminal_ui_stop_service_d_5ec770(void);
extern void audio_terminal_ui_stop_service_e_5ec9c0(void);
extern void audio_terminal_reset_mode_5eae2c(uint32_t);
extern void audio_terminal_ui_content_trigger_clear_6032f0(void);
extern void audio_terminal_reset_ancillary_5e65f8(void);
extern void audio_terminal_pb_encode_display_state_5ceffa(uint32_t, uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e583c(uint32_t,uint32_t);
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);

static const char module[]="terminal.ui";
static const char path[]=G2_STOCK_ROOT "\\app\\gui\\terminal\\terminal_ui.c";
static const char function[]="terminal_ui_action_session_id_changed";
static const char activated[]="session id changed from notification activate: session=%lu";
static const char activated_short[]="[terminal.ui]session id changed from notification activate: session=%lu";
static const char reset[]="session id changed, visible content reset";
static const char reset_short[]="[terminal.ui]session id changed, visible content reset";

int32_t audio_terminal_ui_action_5e5580(uint32_t old_state,uint32_t event_payload) {
    uint32_t old_byte=(uint8_t)old_state;
    if (menu_display_off_get_468c8a()!=0u)
        menu_display_restore_468c92();
    audio_terminal_reset_preclear_5e7f26();
    audio_terminal_asr_timeout_stop_5e7fc0();
    if (old_byte==4u)
        audio_conversate_page_hide_54f50e(6u);
    audio_terminal_system_menu_build_601bd8(0u);
    audio_terminal_ui_stop_service_a_5eceb2();
    audio_terminal_ui_stop_service_b_5ec268();
    audio_terminal_ui_stop_service_c_5ebbc6();
    audio_terminal_ui_stop_service_d_5ec770();
    audio_terminal_ui_stop_service_e_5ec9c0();
    audio_terminal_reset_mode_5eae2c(4u);
    audio_terminal_ui_content_trigger_clear_6032f0();
    audio_terminal_ui_state_base[0x276u]=0u;
    if (old_byte==10u && audio_terminal_ui_state_base[0x277u]!=0u &&
        *(const uint32_t *)(const void *)(audio_terminal_ui_state_base+0x284u)==event_payload) {
        (void)audio_terminal_ui_action_5e583c(old_byte,0xffffffffu);
        audio_terminal_pb_encode_display_state_5ceffa(3u,event_payload,0u);
        audio_terminal_reset_ancillary_5e65f8();
        if ((audio_log_flags()&2u)!=0u)
            audio_log_extended(3u,module,path,function,0x354u,activated,event_payload);
        if ((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
            (void)compressed_log_output(0x0c400000u,activated_short,
                                        activated_short,event_payload);
        return 8;
    }
    audio_terminal_pb_encode_display_state_5ceffa(3u,event_payload,0u);
    if ((audio_log_flags()&2u)!=0u)
        audio_log_extended(3u,module,path,function,0x35au,reset);
    if ((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
        (void)compressed_log_output(0x0c000000u,reset_short,reset_short);
    return audio_terminal_runtime_event_from_ble((uint8_t)old_byte,0u,0xffffffffu);
}

#else
extern uint8_t audio_terminal_ui_state_base[0x2a0];
extern uint8_t audio_ux_get_system_ble_status(void);
extern uint32_t audio_terminal_runtime_event_from_ble(uint32_t); /* 0x5e50ea: stock bl at 0x5e558c on get_system_ble_status result */
extern void audio_terminal_ui_stop_service_a_5eceb2(void);
extern void audio_terminal_ui_stop_service_b_5ec268(void);
extern void audio_terminal_ui_stop_service_c_5ebbc6(void);
extern void audio_terminal_ui_stop_service_d_5ec770(void);
extern void audio_terminal_ui_stop_service_e_5ec9c0(void);
extern void audio_terminal_reset_mode_5eae2c(uint32_t);
extern void audio_terminal_reset_ancillary_5e65f8(void);
extern void audio_terminal_ui_event_5e5484(uint32_t,uint32_t,uint32_t);
extern int32_t audio_terminal_ui_action_5e583c(uint32_t,uint32_t);
extern int32_t audio_terminal_ui_action_5e522e(uint32_t,uint32_t);
extern int32_t audio_terminal_ui_action_5e5290(uint32_t,uint32_t);
extern int32_t audio_terminal_ui_action_5e52c2(uint32_t,uint32_t);
extern int32_t audio_terminal_ui_action_5e6548(uint32_t,uint32_t);
extern int32_t audio_terminal_ui_action_5e641c(uint32_t,uint32_t);
extern int32_t audio_terminal_ui_action_5e57c6(uint32_t,uint32_t);
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);

static const char module[]="terminal.ui";
static const char path[]=G2_STOCK_ROOT "\\app\\gui\\terminal\\terminal_ui.c";
static const char function[]="terminal_ui_action_session_id_changed";
static const char blocked[]="session id changed while blocked, keep blocked UI";
static const char blocked_short[]="[terminal.ui]session id changed while blocked, keep blocked UI";
static const char activated[]="session id changed from notification activate: session=%lu";
static const char activated_short[]="[terminal.ui]session id changed from notification activate: session=%lu";
static const char restored[]="session id changed, visible content reset: restore=%d";
static const char restored_short[]="[terminal.ui]session id changed, visible content reset: restore=%d";

static uint32_t session_word(void) {
    const uint8_t *p=audio_terminal_ui_state_base+0x288u;
    return (uint32_t)p[0]|((uint32_t)p[1]<<8)|
           ((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);
}

int32_t audio_terminal_ui_action_5e5580(uint32_t old_state,uint32_t event_payload) {
    uint32_t old_byte=(uint8_t)old_state;
    uint32_t event=(uint8_t)audio_terminal_runtime_event_from_ble(
        audio_ux_get_system_ble_status());
    if (old_byte==3u && (event==2u || event==3u || event==4u)) {
        if ((audio_log_flags()&2u)!=0u)
            audio_log_extended(3u,module,path,function,0x3abu,blocked);
        if ((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
            (void)compressed_log_output(0x0c000000u,blocked_short,blocked_short);
        return 4;
    }
    audio_terminal_ui_stop_service_a_5eceb2();
    audio_terminal_ui_stop_service_b_5ec268();
    audio_terminal_ui_stop_service_c_5ebbc6();
    audio_terminal_ui_stop_service_d_5ec770();
    audio_terminal_ui_stop_service_e_5ec9c0();
    audio_terminal_reset_mode_5eae2c(4u);
    audio_terminal_ui_state_base[0x27eu]=0u;
    if (old_byte==10u && audio_terminal_ui_state_base[0x27fu]!=0u &&
        session_word()==event_payload) {
        (void)audio_terminal_ui_action_5e583c(old_byte,0u);
        audio_terminal_ui_event_5e5484(4u,event_payload,0u);
        audio_terminal_reset_ancillary_5e65f8();
        if ((audio_log_flags()&2u)!=0u)
            audio_log_extended(3u,module,path,function,0x3bbu,activated,event_payload);
        if ((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
            (void)compressed_log_output(0x0c400000u,activated_short,
                                        activated_short,event_payload);
        return 8;
    }
    if ((audio_log_flags()&2u)!=0u)
        audio_log_extended(3u,module,path,function,0x3bfu,restored,event);
    if ((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
        (void)compressed_log_output(0x0c400000u,restored_short,restored_short,event);
    switch (event) {
    case 2u:(void)audio_terminal_ui_action_5e522e(old_byte,0u);return 4;
    case 3u:(void)audio_terminal_ui_action_5e5290(old_byte,0u);return 4;
    case 4u:(void)audio_terminal_ui_action_5e52c2(old_byte,0u);return 4;
    case 22u:(void)audio_terminal_ui_action_5e6548(old_byte,session_word());return 11;
    case 6u:(void)audio_terminal_ui_action_5e583c(old_byte,0u);return 8;
    case 7u:(void)audio_terminal_ui_action_5e641c(old_byte,1u);return 10;
    default:(void)audio_terminal_ui_action_5e57c6(old_byte,0u);return 3;
    }
}
#endif /* 2.3.0.24 */
