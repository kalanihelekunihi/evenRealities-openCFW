/* Stock Main APP_MasterTryReconnectRingByScene, 0x4a316c. */
#include <stdint.h>
#include "../../include/g2_fw_version.h"

extern uint32_t audio_uart_ring_active(void); /* 0x4a2914 */
extern uint8_t *audio_setting_unit_record_get_466010(void);
extern void *audio_queue_copy_bytes(void *,const void *,uint32_t);
extern uint32_t audio_ble_master_is_connected_4a22c6(void);
extern volatile uint8_t audio_ble_master_connect_state; /* 0x20074f87 */
extern volatile uint8_t audio_ble_ring_link_state; /* 0x20074f85 */
extern volatile uint16_t audio_ble_master_connect_wait; /* 0x20074f18 */
#if G2_FW_AT_LEAST(2, 2, 9, 22)
extern volatile uint8_t g2_ble_scene_connect_pending; /* 922 RAM 0x200772fa */
#endif
extern const char *audio_ble_ring_link_state_name(uint8_t);
extern void audio_ble_master_cancel_retry(void);
extern void audio_ble_master_set_target_hand_4a2068(const void *,const void *,uint32_t);
extern uint32_t audio_ble_master_auth_mode_set(uint8_t);
extern void audio_event_loop_push_delayed(void (*)(void),uint32_t,uint32_t);
extern void audio_ble_master_connect_event(void);
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,...);

static const char module[]="ble.master";
static const char path[]=G2_STOCK_ROOT "\\platform\\ble\\app_ble_central.c";
static const char function_name[]="APP_MasterTryReconnectRingByScene";
static const char name_seed[14]={'E','V','E','N',' ','R','1','\0','r','i','n','g','M','a'};

static void log_plain(uint32_t line,const char *message,const char *compact)
{
    if (audio_log_flags() & 2u)
        audio_log_extended(3u,module,path,function_name,line,message);
    if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
        (void)compressed_log_output(0x0c000000u,compact,compact);
}
static void log_scene(uint32_t line,const char *message,const char *compact,uint8_t scene)
{
    if (audio_log_flags() & 2u)
        audio_log_extended(3u,module,path,function_name,line,message,scene);
    if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
        (void)compressed_log_output(0x0c400000u,compact,compact,scene);
}

/* APP_MasterTryReconnectRingByScene. 2.2.9.22 0x4b3cfc..0x4b4134 (ndiff vs 8.4 0x4a4d98, 2026-12-05 09:38 CST):
 * log lines 3787..3858 and the connect-pending flag (0x4b3f9e) replacing the retry-count reset; all below. */
/* 2.3.0.24 0x4b65fc (APP_MasterTryReconnectRingByScene): only the app_ble_central.c log lines move. */
int32_t audio_uart_box_reconnect_attempt_4a316c(uint32_t scene_arg)
{
    uint8_t scene=(uint8_t)scene_arg;
    if (!audio_uart_ring_active()) {
        log_plain(G2_FW_SINCE(2, 3, 2, 14, 4459u, G2_FW_SINCE(2, 3, 0, 24, 4438u, G2_FW_SINCE(2, 2, 10, 10, 4355u, G2_FW_SINCE(2, 2, 9, 22, 3787u, G2_FW_SINCE(2, 2, 7, 14, 0x6b9u, 0x60cu))))),"[Ring] TryReconnectByScene: not ring owner role, skip",
                  "[ble.master][Ring] TryReconnectByScene: not ring owner role, skip");
        return 0;
    }
    uint8_t address[6];
    (void)audio_queue_copy_bytes(address,audio_setting_unit_record_get_466010()+12u,6u);
    log_scene(G2_FW_SINCE(2, 3, 2, 14, 4466u, G2_FW_SINCE(2, 3, 0, 24, 4445u, G2_FW_SINCE(2, 2, 10, 10, 4362u, G2_FW_SINCE(2, 2, 9, 22, 3794u, G2_FW_SINCE(2, 2, 7, 14, 0x6c0u, 0x613u))))),"[Ring] TryReconnectByScene: scene=%d",
              "[ble.master][Ring] TryReconnectByScene: scene=%d",scene);
    uint8_t unset=1u;
    for (uint32_t i=0;i<6u;i++) if (address[i]!=0xffu) unset=0u;
    if (unset) {
        log_plain(G2_FW_SINCE(2, 3, 2, 14, 4470u, G2_FW_SINCE(2, 3, 0, 24, 4449u, G2_FW_SINCE(2, 2, 10, 10, 4366u, G2_FW_SINCE(2, 2, 9, 22, 3798u, G2_FW_SINCE(2, 2, 7, 14, 0x6c4u, 0x617u))))),"[Ring] Scene: ringMac not set, skip",
                  "[ble.master][Ring] Scene: ringMac not set, skip");
        return 0;
    }
    if (audio_ble_master_is_connected_4a22c6()) {
        log_plain(G2_FW_SINCE(2, 3, 2, 14, 4475u, G2_FW_SINCE(2, 3, 0, 24, 4454u, G2_FW_SINCE(2, 2, 10, 10, 4371u, G2_FW_SINCE(2, 2, 9, 22, 3803u, G2_FW_SINCE(2, 2, 7, 14, 0x6c9u, 0x61cu))))),"[Ring] Scene: already connected, skip",
                  "[ble.master][Ring] Scene: already connected, skip");
        return 0;
    }
    if (audio_ble_master_connect_state==3u) {
        log_plain(G2_FW_SINCE(2, 3, 2, 14, 4480u, G2_FW_SINCE(2, 3, 0, 24, 4459u, G2_FW_SINCE(2, 2, 10, 10, 4376u, G2_FW_SINCE(2, 2, 9, 22, 3808u, G2_FW_SINCE(2, 2, 7, 14, 0x6ceu, 0x621u))))),"[Ring] Scene: disconnect/unpair pending, skip",
                  "[ble.master][Ring] Scene: disconnect/unpair pending, skip");
        return 0;
    }
    uint8_t link=audio_ble_ring_link_state;
    if (link==1u) {
        log_plain(G2_FW_SINCE(2, 3, 2, 14, 4489u, G2_FW_SINCE(2, 3, 0, 24, 4468u, G2_FW_SINCE(2, 2, 10, 10, 4385u, G2_FW_SINCE(2, 2, 9, 22, 3817u, G2_FW_SINCE(2, 2, 7, 14, 0x6d7u, 0x62au))))),"[Ring] Scene: OPENING in progress, skip",
                  "[ble.master][Ring] Scene: OPENING in progress, skip");
        return 0;
    }
    if (link==6u) {
        log_plain(G2_FW_SINCE(2, 3, 2, 14, 4492u, G2_FW_SINCE(2, 3, 0, 24, 4471u, G2_FW_SINCE(2, 2, 10, 10, 4388u, G2_FW_SINCE(2, 2, 9, 22, 3820u, G2_FW_SINCE(2, 2, 7, 14, 0x6dau, 0x62du))))),"[Ring] Scene: UNPAIRING in progress, skip",
                  "[ble.master][Ring] Scene: UNPAIRING in progress, skip");
        return 0;
    }
    if (link>=3u && link<=5u) {
        if (audio_log_flags() & 2u)
            audio_log_extended(3u,module,path,function_name,G2_FW_SINCE(2, 3, 2, 14, 4497u, G2_FW_SINCE(2, 3, 0, 24, 4476u, G2_FW_SINCE(2, 2, 10, 10, 4393u, G2_FW_SINCE(2, 2, 9, 22, 3825u, G2_FW_SINCE(2, 2, 7, 14, 0x6dfu, 0x632u))))),
                               "[Ring] Scene: state=%s, skip",audio_ble_ring_link_state_name(link));
        if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
            (void)compressed_log_output(0x0c400000u,
                "[ble.master][Ring] Scene: state=%s, skip",
                "[ble.master][Ring] Scene: state=%s, skip",
                audio_ble_ring_link_state_name(link));
        return 0;
    }
    uint32_t delay=scene==0u?1000u:500u;
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    /* 922 0x4b3f9e: the retry-count reset moved into _masterConnect, which takes this flag. */
    g2_ble_scene_connect_pending=1u;
#else
    if (audio_ble_master_connect_wait>=11u) audio_ble_master_connect_wait=0u;
#endif
    audio_ble_master_cancel_retry();
    char name[15];
    (void)audio_queue_copy_bytes(name,name_seed,14u);
    name[14]='\0';
    audio_ble_master_set_target_hand_4a2068(address,name,15u);
    (void)audio_ble_master_auth_mode_set(1u);
    audio_ble_master_connect_state=1u;
    audio_event_loop_push_delayed(audio_ble_master_connect_event,1u,delay);
    if (audio_log_flags() & 2u)
        audio_log_extended(3u,module,path,function_name,G2_FW_SINCE(2, 3, 2, 14, 4530u, G2_FW_SINCE(2, 3, 0, 24, 4509u, G2_FW_SINCE(2, 2, 10, 10, 4426u, G2_FW_SINCE(2, 2, 9, 22, 3858u, G2_FW_SINCE(2, 2, 7, 14, 0x700u, 0x653u))))),
                           "[Ring] Scene %d: connect queued, delay=%lu ms state=%s",
                           scene,delay,audio_ble_ring_link_state_name(audio_ble_ring_link_state));
    if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
        (void)compressed_log_output(0x0cc00000u,
            "[ble.master][Ring] Scene %d: connect queued, delay=%lu ms state=%s",
            "[ble.master][Ring] Scene %d: connect queued, delay=%lu ms state=%s",
            scene,delay,audio_ble_ring_link_state_name(audio_ble_ring_link_state));
    return 1;
}
