/* Apollo terminal_action_session_list, native 0x5e9c78. */
#include <stdint.h>
#include "g2_fw_version.h"

#if G2_FW_AT_LEAST(2, 3, 0, 24)
/* 2.3.0.24 0x607d54 (terminal_action_session_list): the store applies the list; the action
 * dismisses finished query notifications in the selector, rebinds the current session and moves
 * the response timer of a temporary session to the bound one. */
extern uint8_t audio_td_state[];
extern uint8_t audio_terminal_ui_mode;                /* UI state +0x26d */
extern uint32_t audio_terminal_request_display(uint8_t, uint32_t);
extern uint8_t audio_uart_device_role_get(void);
extern void audio_uart_buffer_zero(void *, uint32_t, uint32_t);
extern void audio_td_flag_set_with_reset(uint8_t);
extern void audio_terminal_output_reset_607098(void);
extern void audio_terminal_timer_switch_clear_6069c2(void);
extern const char *audio_terminal_result_name_606e10(uint32_t);
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t, const char *, const char *, const char *, uint32_t, const char *, ...);
extern uint32_t compressed_log_output(uint32_t, const char *, const char *, ...);

static const char module[] = "terminal.pb";
static const char path[] = G2_STOCK_ROOT "\\app\\gui\\terminal\\terminal_pb_msg_handler.c";

#define LOG_EXT() ((audio_log_flags() & 2u) != 0u)
#define LOG_CMP() ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
extern void audio_terminal_log_session_list_606e56(const char *, const void *);
extern int32_t audio_terminal_data_update_session_list_602dec(const void *);
extern uint8_t *audio_td_active_session(void);
extern void audio_td_dismiss_query_notification(uint32_t);
extern uint8_t audio_td_record_status_for_session(uint32_t);
extern uint32_t audio_terminal_runtime_saved_session; /* UI state +0x284 */
extern uint8_t audio_terminal_timer_switch_pending_6069e0(uint8_t);
extern uint32_t audio_td_bind_temp_session_response_timer(uint32_t);
extern uint32_t audio_terminal_session_list_refresh_6070aa(void);
extern void audio_terminal_session_activate_6070ea(uint32_t, uint8_t);

static const char function[] = "terminal_action_session_list";
static const char bound[] = "new session bound after prompt submission, keep session list visible: session=%lu";
static const char bound_short[] =
    "[terminal.pb]new session bound after prompt submission, keep session list visible: session=%lu";

#define TD_U32(off) (*(uint32_t *)(void *)(audio_td_state + (off)))

uint32_t audio_terminal_command_5e9c78(const void *payload, uint32_t length) {
    (void)length;
    uint32_t previous = TD_U32(0x9534u);
    uint8_t temporary = audio_td_state[0xa256u];
    uint8_t keep_list = temporary != 0u && audio_td_state[0xa257u] != 0u && audio_terminal_ui_mode == 11u;
    if (payload != 0)
        audio_terminal_log_session_list_606e56("session list update", payload);
    if (payload == 0 || audio_terminal_data_update_session_list_602dec(payload) != 0)
        return UINT32_MAX;
    if (audio_terminal_ui_mode == 11u) {
        uint8_t *list = audio_td_active_session();
        for (uint32_t i = 0u; list != 0 && i < *(uint32_t *)(void *)(list + 4u); i++) {
            if (list[0x12cu + i * 0x98u] == 5u)
                audio_td_dismiss_query_notification(*(uint32_t *)(void *)(list + 0xa0u + i * 0x98u));
        }
    }
    if (audio_terminal_ui_mode == 10u && audio_td_record_status_for_session(audio_terminal_runtime_saved_session) != 5u)
        (void)audio_terminal_request_display(21u, 1u);
    uint32_t current = TD_U32(0x9534u);
    if (current == previous) {
        (void)audio_terminal_session_list_refresh_6070aa();
        return 0u;
    }
    if (audio_terminal_timer_switch_pending_6069e0(2u) != 0u)
        audio_terminal_timer_switch_clear_6069c2();
    if (temporary == 0u) {
        audio_terminal_session_activate_6070ea(current, 1u);
        return 0u;
    }
    (void)audio_td_bind_temp_session_response_timer(current);
    if (keep_list == 0u) {
        audio_terminal_session_activate_6070ea(current, 0u);
        return 0u;
    }
    audio_td_flag_set_with_reset(0u);
    audio_terminal_output_reset_607098();
    audio_uart_buffer_zero(audio_td_state, 0x804u, 0u);
    audio_uart_buffer_zero(audio_td_state + 0x804u, 0x84cu, 0u);
    (void)audio_terminal_session_list_refresh_6070aa();
    if (LOG_EXT())
        audio_log_extended(3u, module, path, function, 545u, bound, current);
    if (LOG_CMP())
        (void)compressed_log_output(0x0c400000u, bound_short, bound_short, current);
    return 0u;
}

#else
extern uint32_t audio_td_counter_b_get(void);
extern uint8_t audio_td_flag_b_get(void);
extern uint32_t audio_td_state_sync(const void *); /* 0x5977ce: bl 0x5e9c98, between counter_b_get 0x5973dc calls */
extern uint8_t *audio_td_state_ptr_alias1(void);
extern uint8_t audio_ux_get_system_ble_status(void);
extern uint8_t audio_td_has_active_session(void);
extern uint8_t audio_terminal_state_is_processing(uint32_t);
extern uint8_t audio_terminal_ui_mode;
extern uint32_t audio_td_bind_temp_session_response_timer(uint32_t); /* 0x5978ee: bl 0x5e9d2e before apply_session_id_changed 0x5e8346 */
extern void audio_terminal_apply_session_id_changed(uint32_t,uint8_t);
extern uint8_t audio_terminal_refresh_session_list_if_visible(void);
extern uint16_t audio_td_current_session_index(void);
extern uint32_t audio_terminal_request_display(uint8_t,uint32_t);
extern void audio_terminal_log_session_list_items(const void *); /* 0x5e9b84: bl 0x5e9da0 after the bound-path log */
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,
                               uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);

static const char module[]="terminal.pb";
static const char path[]=G2_STOCK_ROOT "\\app\\gui\\terminal\\terminal_pb_msg_handler.c";
static const char function[]="terminal_action_session_list";
static const char changed[]="recv terminal session list: host=%lu current=%lu count=%u current_changed=1 new_session_bound=%d restore_current=0";
static const char changed_short[]="[terminal.pb]recv terminal session list: host=%lu current=%lu count=%u current_changed=1 new_session_bound=%d restore_current=0";
static const char stable[]="recv terminal session list: host=%lu current=%lu count=%u current_changed=0 show_selector=%d update_selector=%d";
static const char stable_short[]="[terminal.pb]recv terminal session list: host=%lu current=%lu count=%u current_changed=0 show_selector=%d update_selector=%d";

static uint16_t load_u16(const uint8_t *p) {
    return (uint16_t)((uint16_t)p[0]|((uint16_t)p[1]<<8));
}
static uint32_t load_u32(const uint8_t *p) {
    return (uint32_t)p[0]|((uint32_t)p[1]<<8)|
           ((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);
}

uint32_t audio_terminal_command_5e9c78(const void *payload,uint32_t length) {
    (void)length;
    if(payload==0) return UINT32_MAX;
    const uint8_t *p=payload;
    uint32_t previous=audio_td_counter_b_get();
    uint8_t previous_flag=audio_td_flag_b_get();
    (void)audio_td_state_sync(payload);
    uint32_t current=audio_td_counter_b_get();
    uint8_t *state=audio_td_state_ptr_alias1();
    uint8_t ble=audio_ux_get_system_ble_status();
    uint8_t connected=(uint8_t)(ble!=0u && state!=0 && state[0xa1d8u]==2u);
    uint8_t bound=(uint8_t)(current!=0u);
    uint8_t changed_bound=(uint8_t)(previous!=current && previous_flag!=0u);
    uint8_t may_show=0u;
    if(connected && audio_td_has_active_session()!=0u)
        may_show=audio_terminal_state_is_processing(audio_terminal_ui_mode)!=0u;
    uint32_t host=load_u32(p);
    uint32_t listed_current=load_u32(p+4u);
    uint32_t count=load_u16(p+8u);
    if(bound!=0u && previous!=current) {
        if(changed_bound!=0u) (void)audio_td_bind_temp_session_response_timer(current);
        audio_terminal_apply_session_id_changed(current,1u);
        if((audio_log_flags()&2u)!=0u)
            audio_log_extended(3u,module,path,function,G2_FW_SINCE(2, 2, 9, 22, 732u, 722u),changed,
                               host,listed_current,count,changed_bound);
        if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
            (void)compressed_log_output(0x0d000000u,changed_short,changed_short,
                                        host,listed_current,count,changed_bound);
        audio_terminal_log_session_list_items(payload);
        return 0u;
    }
    uint8_t show_selector=0u;
    uint8_t update_selector=0u;
    if(may_show!=0u && bound==0u) {
        (void)audio_terminal_request_display(27u,audio_td_current_session_index());
        show_selector=1u;
    } else {
        update_selector=audio_terminal_refresh_session_list_if_visible();
    }
    if((audio_log_flags()&2u)!=0u)
        audio_log_extended(3u,module,path,function,G2_FW_SINCE(2, 2, 9, 22, 746u, 736u),stable,
                           host,listed_current,count,show_selector,update_selector!=0u);
    if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
        (void)compressed_log_output(0x0d400000u,stable_short,stable_short,
                                    host,listed_current,count,show_selector,update_selector!=0u);
    audio_terminal_log_session_list_items(payload);
    return 0u;
}
#endif /* 2.3.0.24 */
