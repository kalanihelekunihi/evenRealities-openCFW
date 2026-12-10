/* Native 0x4a2300, 0x4a15c0, 0x4a2864; product cells remain imports. */
#include <stdint.h>
#include "../../include/g2_fw_version.h"
extern volatile uint16_t audio_ble_master_connect_wait; /* 0x20074f18 */
extern volatile uint8_t audio_ble_master_failure_notify; /* 0x20074f82 */
extern volatile uint8_t audio_ble_master_failure_count; /* 0x20074f83 */
extern volatile uint8_t audio_ble_ring_link_state; /* 0x20074f85 */
extern volatile uint8_t audio_ble_master_link_ready; /* 0x20074f89 */
extern uint8_t *audio_ble_master_context; /* 0x200742fc */
extern const uint8_t *audio_dm_conn_peer_address(uint8_t); /* 0x4b6eea: bl 0x4a28aa in 0x4a2864 */
/* Log flags getter (stock 0x43d0ce in 2.2.6.10..2.2.8.4, 0x43d74e in 2.2.9.22). Intended correction
 * 2026-12-04: these sites used audio_log_level() (policy byte getter 0x43d0da), but every stock version
 * tests the flags byte here; see 2.2.9.22 PROGRESS.md. */
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);
static const char module[]="ble.master";
static const char source[]=G2_STOCK_ROOT "\\platform\\ble\\app_ble_central.c";
#if G2_FW_AT_LEAST(2, 2, 9, 22)
extern uint8_t ble_storm_note_suppressed_4ad1c0(void); /* 2.2.9.22 0x4ad1c0 */
extern void APP_BleReconnRetryReset(void);             /* 2.2.9.22 0x4b2328 */
/* 2.2.9.22 0x4B21E0: log (unless a storm is active) and reset through APP_BleReconnRetryReset. */
void audio_ble_master_reset_retry_count(void) {
    if(ble_storm_note_suppressed_4ad1c0()==0u) {
        if(audio_log_flags()&2u) audio_log_extended(3u,module,source,"APP_MasterResetRetryConnectCnt",G2_FW_SINCE(2, 3, 2, 14, 3460u, G2_FW_SINCE(2, 3, 0, 24, 3463u, G2_FW_SINCE(2, 2, 10, 10, 3383u, 2991u))),
            "APP_MasterResetRetryConnectCnt: reset retry count from %d to 0",(uint32_t)audio_ble_master_connect_wait);
        if((audio_log_flags()&1u)||(audio_log_flags()&4u))
            (void)compressed_log_output(0x0c400000u,
              "[ble.master]APP_MasterResetRetryConnectCnt: reset retry count from %d to 0",
              "[ble.master]APP_MasterResetRetryConnectCnt: reset retry count from %d to 0",
              (uint32_t)audio_ble_master_connect_wait);
    }
    APP_BleReconnRetryReset();
}
#else
/* Stock 0x004A2300 (APP_MasterResetRetryConnectCnt) */
void audio_ble_master_reset_retry_count(void) {
    uint32_t previous=audio_ble_master_connect_wait;
    if(audio_log_flags()&2u) audio_log_extended(3u,module,source,"APP_MasterResetRetryConnectCnt",G2_FW_SINCE(2, 2, 7, 14, 0x572u, 0x4d0u),
        "APP_MasterResetRetryConnectCnt: reset retry count from %d to 0",previous);
    if((audio_log_flags()&1u)||(audio_log_flags()&4u))
        (void)compressed_log_output(0x0c400000u,
          "[ble.master]APP_MasterResetRetryConnectCnt: reset retry count from %d to 0",
          "[ble.master]APP_MasterResetRetryConnectCnt: reset retry count from %d to 0",previous);
    audio_ble_master_connect_wait=0u;
}
#endif
/* 2.3.0.24 0x4b3850 (APP_MasterClearRingConnectFailureNotifyAfterRetry): only the app_ble_central.c log lines move. */
/* Stock 0x004A15C0 (APP_MasterClearRingConnectFailureNotifyAfterRetry); 2.2.9.22 0x4B131C: line 1052 -> 2568 only. */
void audio_ble_master_clear_failure_notify(void) {
    if(audio_ble_master_failure_notify!=0u || audio_ble_master_failure_count!=0u) {
      uint32_t count=audio_ble_master_failure_count;
      if(audio_log_flags()&2u) audio_log_extended(3u,module,source,
        "APP_MasterClearRingConnectFailureNotifyAfterRetry",G2_FW_SINCE(2, 3, 2, 14, 3028u, G2_FW_SINCE(2, 3, 0, 24, 3031u, G2_FW_SINCE(2, 2, 10, 10, 2951u, G2_FW_SINCE(2, 2, 9, 22, 2568u, G2_FW_SINCE(2, 2, 7, 14, 0x41cu, 0x37au))))),
        "Ring connect failure notify cleared, failedCount=%d",count);
      if((audio_log_flags()&1u)||(audio_log_flags()&4u))
        (void)compressed_log_output(0x0c400000u,
          "[ble.master]Ring connect failure notify cleared, failedCount=%d",
          "[ble.master]Ring connect failure notify cleared, failedCount=%d",count);
    }
    audio_ble_master_failure_notify=0u;
    audio_ble_master_failure_count=0u;
}
/* Stock 0x004A2864 (central_master_link_matches_target_004a2864) */
uint32_t audio_ble_master_link_matches_target(const uint8_t *target) {
    if(audio_ble_ring_link_state!=2u || audio_ble_master_link_ready==0u ||
       audio_ble_master_context==0 || audio_ble_master_context[0x55u]==0u) return 0u;
    if(target==0) return 1u;
    const uint8_t *peer=audio_dm_conn_peer_address(audio_ble_master_context[0x55u]);
    if(peer==0) return 0u;
    for(uint32_t i=0;i<6u;i++) if(peer[i]!=target[i]) return 0u;
    return 1u;
}
