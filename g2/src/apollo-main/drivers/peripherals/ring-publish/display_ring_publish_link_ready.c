/* Native APP_MasterPublishRingLinkReady 0x4a271e and its one-call event
 * bridge central_emit_ring_link_event 0x4a153c. Product RAM is externally
 * placed; no startup value is assigned here. */
#include <stdint.h>
#include "../../../include/g2_fw_version.h"
#if G2_FW_AT_LEAST(2, 2, 7, 14)
#include "../../../ble/ble-diag/ble_diag_stats.h"
#endif
extern volatile uint8_t audio_ble_ring_link_state; /* 0x20074f85 */
extern volatile uint8_t audio_ble_master_link_ready; /* 0x20074f89 */
extern volatile uint8_t audio_ble_master_connection_flag; /* 0x20074f84 */
extern volatile uint8_t audio_ble_master_publish_flag; /* 0x20074f88 */
extern uint8_t *audio_ble_master_context; /* pointer cell 0x200742fc */
extern void audio_ble_slave_security_state(uint8_t); /* selected 0x4b82e8 */
extern uint32_t audio_uart_ring_active(void); /* selected 0x4a2914 */
extern void audio_ble_ring_policy_notify_success_49f646(void);
extern void audio_ble_master_emit_ring_event(uint8_t); /* selected 0x4ac16c */
extern const char *audio_ble_ring_link_state_name(uint8_t); /* selected 0x49f828 */
extern uint32_t audio_log_flags(void);
#if G2_FW_AT_LEAST(2, 2, 9, 22)
extern void ble_master_post_evt_c5_4ad4d0(void); /* 2.2.9.22 0x4ad4d0: arm the stall watchdog */
#endif
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,...);
static const char module[]="ble.master";
static const char path[]=G2_STOCK_ROOT "\\platform\\ble\\app_ble_central.c";
static const char function[]="APP_MasterPublishRingLinkReady";
static const char state_skipped[]="PublishRingLinkReady skipped: state=%s";
static const char state_skipped_short[]="[ble.master]PublishRingLinkReady skipped: state=%s";
static const char no_connection[]="PublishRingLinkReady skipped: no active master conn";
static const char no_connection_short[]="[ble.master]PublishRingLinkReady skipped: no active master conn";
static const char published[]="Ring link published to UX/App after touch enabled";
static const char published_short[]="[ble.master]Ring link published to UX/App after touch enabled";
#if G2_FW_AT_LEAST(2, 2, 10, 10)
extern void vPortEnterCritical(void);  /* 0x443ce0 */
extern void vPortExitCritical(void);   /* 0x443cf8 */
volatile uint8_t ble_master_adv_starve_episode_20077386; /* 2.2.10.10 RAM 0x20077386: ADV-STARVE episode count */
static const char starve_fn[]="APP_MasterAdvStarveEpisodeEnd";
static const char starve_end[]="[ADV-STARVE] episode end (%s)";
static const char starve_end_short[]="[ble.master][ADV-STARVE] episode end (%s)";
/* 2.2.10.10 0x4b421c APP_MasterAdvStarveEpisodeEnd: close the current ADV-starve episode
 * ("stack-reset", "phone-connected", ...). */
void APP_MasterAdvStarveEpisodeEnd(const char *why) {
    vPortEnterCritical();
    ble_master_adv_starve_episode_20077386=(uint8_t)(ble_master_adv_starve_episode_20077386+1u);
    vPortExitCritical();
    if((audio_log_flags()&2u)!=0u)
        audio_log_extended(4u,module,path,starve_fn,G2_FW_SINCE(2, 3, 2, 14, 3647u, G2_FW_SINCE(2, 3, 0, 24, 3650u, 3570u)),starve_end,why);
    if((audio_log_flags()&1u)!=0u||(audio_log_flags()&4u)!=0u)
        (void)compressed_log_output(0x10400000u,starve_end_short,starve_end_short,why);
}
#endif
void audio_ble_central_emit_ring_link_event_4a153c(uint8_t event) {
    audio_ble_master_emit_ring_event(event);
}
/* 2.3.0.24 0x4b568e (APP_MasterPublishRingLinkReady): only the app_ble_central.c log lines move. */
void audio_uart_ring_publish_link_ready_4a271e(void) {
    if(audio_ble_master_link_ready!=0u)return;
    if(audio_ble_ring_link_state!=2u) {
        if((audio_log_flags()&2u)!=0u)
            audio_log_extended(2u,module,path,function,G2_FW_SINCE(2, 3, 2, 14, 4011u, G2_FW_SINCE(2, 3, 0, 24, 3990u, G2_FW_SINCE(2, 2, 10, 10, 3907u, G2_FW_SINCE(2, 2, 9, 22, 3349u, G2_FW_SINCE(2, 2, 7, 14, 0x5c3u, 0x521u))))),state_skipped,
                               audio_ble_ring_link_state_name(audio_ble_ring_link_state));
        if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
            (void)compressed_log_output(0x08400000u,state_skipped_short,state_skipped_short,
                                        audio_ble_ring_link_state_name(audio_ble_ring_link_state));
        return;
    }
    if(audio_ble_master_context==0 || audio_ble_master_context[0x55u]==0u) {
        if((audio_log_flags()&2u)!=0u)
            audio_log_extended(2u,module,path,function,G2_FW_SINCE(2, 3, 2, 14, 4015u, G2_FW_SINCE(2, 3, 0, 24, 3994u, G2_FW_SINCE(2, 2, 10, 10, 3911u, G2_FW_SINCE(2, 2, 9, 22, 3353u, G2_FW_SINCE(2, 2, 7, 14, 0x5c7u, 0x525u))))),no_connection);
        if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
            (void)compressed_log_output(0x08000000u,no_connection_short);
        return;
    }
    audio_ble_master_link_ready=1u;
    audio_ble_master_connection_flag=0u;
    audio_ble_master_publish_flag=1u;
#if G2_FW_AT_LEAST(2, 2, 10, 10)
    APP_MasterAdvStarveEpisodeEnd("ring-operational"); /* 2.2.10.10 0x4b4d56 */
#endif
#if G2_FW_AT_LEAST(2, 2, 7, 14)
    ble_diag_link_ready(2u); /* 2.2.7.14 0x4a42c6 */
#endif
    audio_ble_slave_security_state(3u);
    if(audio_uart_ring_active()!=0u)
        audio_ble_ring_policy_notify_success_49f646();
    audio_ble_central_emit_ring_link_event_4a153c(3u);
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    ble_master_post_evt_c5_4ad4d0(); /* 0x4b2ea6 */
#endif
    if((audio_log_flags()&2u)!=0u)
        audio_log_extended(3u,module,path,function,G2_FW_SINCE(2, 3, 2, 14, 4043u, G2_FW_SINCE(2, 3, 0, 24, 4022u, G2_FW_SINCE(2, 2, 10, 10, 3939u, G2_FW_SINCE(2, 2, 9, 22, 3375u, G2_FW_SINCE(2, 2, 7, 14, 0x5d6u, 0x531u))))),published);
    if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
        (void)compressed_log_output(0x0c000000u,published_short,published_short);
}
