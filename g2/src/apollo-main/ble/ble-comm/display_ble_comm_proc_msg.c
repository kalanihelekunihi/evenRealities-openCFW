/* Native bleProcMsg / _bleCommProcMsg 0x4b75ce, called by _bleCommHandler. */
#include <stdint.h>
#include "../../include/g2_fw_version.h"
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);
extern uint8_t DmConnRole(uint8_t);
extern void audio_ble_tx_complete_notify(void); /* thread_ble_wsf_tx_complete_notify */
#if G2_FW_AT_LEAST(2, 3, 0, 24)
extern void Thread_MsgEssTxDone(void);    /* 2.3.0.24 0x47e654 */
extern void Thread_MsgEssFifoReset(void); /* 2.3.0.24 0x47e684 */
#define ESS_VALUE_HANDLE 0x864u
#endif
extern void attsCsfSetHashUpdateStatus(uint8_t);
extern const uint8_t audio_ble_comm_profile_table[]; /* ROM 0x78c9a4 */
extern void DmSecGenerateEccKeyReq(void);
extern void AttsCalculateDbHash(void);
extern void pairMgrSecAuthFlagSet(uint8_t);
extern uint8_t pairMgrSecAuthFlagGet(void);
extern void PB_LastTxEncodeRingConnectInfoTimeSet(uint32_t);
extern uint8_t *audio_ble_pair_record(uint8_t); /* 0x4bb07c */
extern void audio_ble_pair_record_clear_a(uint8_t *,uint8_t); /* 0x47b488 */
extern void audio_ble_pair_record_clear_b(uint8_t *,uint8_t); /* 0x47b3cc */
extern void audio_event_loop_remove_delayed(void (*)(void));
extern void audio_event_loop_push_delayed(void (*)(void),uint32_t,uint32_t);
extern void audio_ble_comm_disconnect_delayed(uint8_t); /* 0x5354c2 */
extern void audio_ble_comm_link_delayed(void); /* 0x4b81b8 */
extern uint32_t audio_ble_comm_recovery_delayed(uint16_t); /* 0x4bb92c */
extern uint32_t audio_ble_comm_notify_ring_delayed(uint32_t); /* 0x4bc418 */
extern uint32_t audio_ble_comm_notify_followup(void); /* 0x4722cc */
extern const char *audio_ble_disconnect_reason(uint8_t); /* 0x4b848c */
extern const char *audio_ble_pair_failure_reason(uint8_t); /* 0x4b8390 */
extern void audio_ble_pair_complete_prepare(uint8_t *); /* 0x47c084 */
extern void audio_ble_pair_complete_commit(void); /* 0x47bc30 */
extern void audio_ble_pair_failure(uint8_t,uint8_t); /* 0x47c568 */
extern uint32_t g2_flashdb_candidate_tick(void); /* selected 0x4490cc */
extern uint32_t audio_ble_encrypt_tick_200742f4; /* live RAM */
extern void Thread_SendEvtToRingTask(uint32_t);
extern void audio_ble_pair_key_process(void *); /* 0x4bafda */
extern void DmSecSetEccKey(const void *);
extern uint8_t attsCsfGetHashUpdateStatus(void);
extern void audio_ble_pair_key_ready(void *); /* 0x4bb030 */
extern void audio_ble_service_discovery_start(uint8_t); /* 0x531d60 */
extern void HciDrvRadioBoot(uint8_t);
extern void DmDevReset(void);
extern uint8_t audio_ble_comm_state[]; /* 0x200727f0 */
extern void audio_uart_display_connected(void); /* same native0x46f32c */
extern uint32_t PB_TxEncodeNotifyRingConnectInfo(uint32_t);
extern void audio_ble_slave_event_state(uint8_t); /* 0x4bd054 */
extern void audio_ble_slave_security_state(uint8_t); /* 0x4b82e8 */
#if G2_FW_AT_LEAST(2, 2, 7, 14)
#include "../ble-diag/ble_diag_stats.h"
extern uint8_t ble_diag_stall_mask; /* RAM 0x200758ea */
extern uint8_t audio_ble_pair_failure_clear(uint8_t); /* AppDbClearRecordByConnId 0x47e424 */
typedef struct ble_comm_mic_fail ble_comm_mic_fail_t;
struct ble_comm_mic_fail {
 uint32_t db_hdl;
 uint8_t count;
 uint8_t pad[3];
};
uint8_t ble_comm_mic_fail_class(uint8_t reason);
ble_comm_mic_fail_t *ble_comm_mic_fail_slot(uint32_t db_hdl,uint8_t alloc);
void ble_comm_mic_fail_release(uint32_t db_hdl);
uint8_t ble_comm_link_of_conn(uint8_t conn);
void app_disc_watch_close_53adf0(uint8_t conn); /* app_ble_discovery.c */
#define MIC_FAIL_LIMIT 5u
#endif
#if G2_FW_AT_LEAST(2, 2, 9, 22)
extern void app_ble_enc_flag_set_474702(uint8_t value); /* 2.2.9.22 0x474702 */
extern void APP_BleEncOnSmpStart(void);                 /* 2.2.9.22 0x474720 */
extern void APP_BleEncOnSmpFail(void);                  /* 2.2.9.22 0x4747cc */
extern void APP_BleEncTimeoutCancel(void);              /* 2.2.9.22 0x47483c */
#endif
#if G2_FW_AT_LEAST(2, 2, 10, 10)
extern void app_ble_recov_executed_clear_4cb89a(void);
extern uint8_t app_ble_recov_claim_4cb8e0(uint16_t gen);
extern void APP_MasterAdvStarveEpisodeEnd(const char *why);  /* 0x4b421c */
extern void APP_BleSlaveSetBlockAutoAdvRestart(uint8_t flag); /* 0x475744 */
extern void audio_ble_hci_driver_radio_shutdown(void); /* HciDrvRadioShutdown 0x4c88f4 */
extern void codec_wrapper_delay(uint32_t);                   /* 0x49fd1e */
extern volatile uint8_t g2_ble_phone_link_flag_20077364;     /* 2.2.10.10 RAM 0x20077364 */
#endif
#if G2_FW_AT_LEAST(2, 2, 9, 22)
void ble_att_agg_tick(void); /* 0x4c7d7a */
void ble_att_agg_close_conn(uint8_t conn); /* 0x4c8482 */
extern uint8_t ble_storm_active_4ad1ee(void);
extern void APP_MasterRingTouchArmOnEncrypt(void); /* 0x4ade00 */
#define BLE_COMM_WSF_RUNNING_EVT G2_FW_SINCE(2, 3, 0, 24, 0xc4u, 0xc3u) /* 2.3.0.24 inserts event 0xba, so 0xba..0xcd move up by one */
#else
#define BLE_COMM_WSF_RUNNING_EVT 0xbcu
#endif
static const char module[]="ble.comm";
static const char path[]=G2_STOCK_ROOT "\\platform\\ble\\app_ble.c";
static const char function[]="_bleCommProcMsg";
#if G2_FW_AT_LEAST(2, 2, 7, 14)
static uint16_t half(const uint8_t *p) {return (uint16_t)(p[0]|((uint16_t)p[1]<<8));}
#endif
#define LOG(level,line,mask,plain,short_text,...) do { \
 if(audio_log_flags()&2u)audio_log_extended(level,module,path,function,line,plain,##__VA_ARGS__); \
 if((audio_log_flags()&1u)||(audio_log_flags()&4u)) \
  (void)compressed_log_output(mask,short_text,short_text,##__VA_ARGS__); \
} while(0)
/* Stock 0x4B75CE (bleProcMsg); 2.2.7.14 0x4bb4ac: link diagnostics, MIC-failure self-heal,
 * discovery watchdog close on disconnect, lines move. */
/* 2.3.0.24 0x4cb57c (FUN_004c8482, _bleCommProcMsg): ESS confirm / disconnect hooks for the msgtx ESS ring
 * (case 0x12, 0x28) and the app_ble.c log lines (wrapped with G2_FW_SINCE).
 * Its 2.2.10.10 body is 0x4ca688 (the functions.tsv old row 0x4ca5d0 spans several functions). */
void audio_ble_comm_message_release(void *raw) {
 uint8_t *m=(uint8_t *)raw;
 uint8_t event=m[2u],conn=m[0u],emit=0u;
 uint8_t *record;
#if G2_FW_AT_LEAST(2, 2, 9, 22)
 /* 0x4c853a: the ATT aggregation tick (timer event 0xbf) skips the slave state update. */
 if(m[2u]==G2_FW_SINCE(2, 3, 0, 24, 0xc0u, 0xbfu)) {
  ble_att_agg_tick();
  return;
 }
#endif
 switch(event) {
 case 0x12u:
#if G2_FW_AT_LEAST(2, 3, 0, 24)
  /* 2.3.0.24: a confirm for the ESS value handle releases the ESS ring, not the WSF semaphore. */
  if(half(m+10u)==ESS_VALUE_HANDLE)Thread_MsgEssTxDone();
  else
#endif
  audio_ble_tx_complete_notify();
#if G2_FW_AT_LEAST(2, 2, 7, 14)
  if(m[3u]==0u) {
   if(half(m+10u)==0x12u)ble_diag_gatt_rx(ble_comm_link_of_conn(conn),1u);
   if(ble_diag_stall_mask&2u)ble_diag_stall_end(2u);
  } else
#endif
  if(m[3u]==0x72u) {
   LOG(2u,G2_FW_SINCE(2, 3, 0, 24, 0x3bau, G2_FW_SINCE(2, 2, 10, 10, 929u, G2_FW_SINCE(2, 2, 9, 22, 890u, G2_FW_SINCE(2, 2, 7, 14, 0x1d2u, 0x187u)))),0x08400000u,"ATTS_HANDLE_VALUE_CNF status overflow connId %d",
    "[ble.comm]ATTS_HANDLE_VALUE_CNF status overflow connId %d",conn);
#if G2_FW_AT_LEAST(2, 2, 7, 14)
   ble_diag_stall_begin(2u,0u,0xffu);
#endif
  } else if(m[3u]) {
   LOG(1u,G2_FW_SINCE(2, 3, 0, 24, 0x3c1u, G2_FW_SINCE(2, 2, 10, 10, 936u, G2_FW_SINCE(2, 2, 9, 22, 897u, G2_FW_SINCE(2, 2, 7, 14, 0x1d9u, 0x18bu)))),0x04800000u,"!!!!ERROR: ATTS_HANDLE_VALUE_CNF status %d connId %d",
    "[ble.comm]!!!!ERROR: ATTS_HANDLE_VALUE_CNF status %d connId %d",m[3u],conn);
#if G2_FW_AT_LEAST(2, 2, 7, 14)
   if(half(m+10u)==0x12u)ble_diag_gatt_error(ble_comm_link_of_conn(conn),m[3u],0x12u,half(m+10u),0u);
#endif
  }
  break;
 case 0x15u:break;
 case 0x20u:
#if G2_FW_AT_LEAST(2, 2, 7, 14)
  ble_diag_session_end();
#endif
#if G2_FW_AT_LEAST(2, 2, 10, 10)
  /* 2.2.10.10 0x4ca824: the stack reset is complete. */
  app_ble_recov_executed_clear_4cb89a();
  APP_MasterAdvStarveEpisodeEnd("stack-reset");
#endif
  attsCsfSetHashUpdateStatus(1u);
  if(audio_ble_comm_profile_table[0]&8u)DmSecGenerateEccKeyReq();
  else AttsCalculateDbHash();
  emit=1u;
  break;
 case 0x27u:
  if(DmConnRole(conn)==1u) {
   pairMgrSecAuthFlagSet(0u);
   PB_LastTxEncodeRingConnectInfoTimeSet(0u);
#if G2_FW_AT_LEAST(2, 2, 10, 10)
   /* 2.2.10.10 0x4ca86c */
   APP_MasterAdvStarveEpisodeEnd("phone-connected");
   APP_BleSlaveSetBlockAutoAdvRestart(0u);
#endif
  }
  audio_ble_tx_complete_notify();
  record=audio_ble_pair_record(conn);
  if(record) {
   audio_ble_pair_record_clear_a(record,0u);
   audio_ble_pair_record_clear_b(record,0u);
   LOG(4u,G2_FW_SINCE(2, 3, 0, 24, 0x405u, G2_FW_SINCE(2, 2, 10, 10, 1004u, G2_FW_SINCE(2, 2, 9, 22, 948u, G2_FW_SINCE(2, 2, 7, 14, 0x20cu, 0x1b2u)))),0x10000000u,
    "[Service Discovery] Reset discovery status to force re-discovery on connection",
    "[ble.comm][Service Discovery] Reset discovery status to force re-discovery on connection");
  }
  emit=8u;
  break;
 case 0x28u:
  audio_ble_encrypt_tick_200742f4=0u;
  audio_ble_tx_complete_notify();
#if G2_FW_AT_LEAST(2, 3, 0, 24)
  /* 2.3.0.24: a phone (slave-role) disconnect empties the ESS ring. */
  if(DmConnRole(conn)==1u)Thread_MsgEssFifoReset();
#endif
  audio_event_loop_remove_delayed((void (*)(void))audio_ble_comm_disconnect_delayed);
  audio_event_loop_remove_delayed(audio_ble_comm_link_delayed);
#if G2_FW_AT_LEAST(2, 2, 7, 14)
  app_disc_watch_close_53adf0(conn);
#endif
#if G2_FW_AT_LEAST(2, 2, 9, 22)
  ble_att_agg_close_conn(conn);
#endif
  if(DmConnRole(conn)==1u)pairMgrSecAuthFlagSet(0u);
#if G2_FW_AT_LEAST(2, 2, 9, 22)
  /* 0x4c87b2: master-role closes stay quiet during a reconnect storm. */
  if(DmConnRole(conn)!=0u||ble_storm_active_4ad1ee()==0u)
#endif
  LOG(1u,G2_FW_SINCE(2, 3, 0, 24, 0x469u, G2_FW_SINCE(2, 2, 10, 10, 1094u, G2_FW_SINCE(2, 2, 9, 22, 1021u, G2_FW_SINCE(2, 2, 7, 14, 0x238u, 0x1dbu)))),0x04c00000u,
   "DM_CONN_CLOSE_IND disconnect connId = %d, Connection closed reason 0x%02x - %s",
   "[ble.comm]DM_CONN_CLOSE_IND disconnect connId = %d, Connection closed reason 0x%02x - %s",
   conn,m[8u],audio_ble_disconnect_reason(m[8u]));
#if G2_FW_AT_LEAST(2, 2, 7, 14)
  if(m[8u]==0x3du) {
   LOG(1u,G2_FW_SINCE(2, 3, 0, 24, 0x475u, G2_FW_SINCE(2, 2, 10, 10, 1106u, G2_FW_SINCE(2, 2, 9, 22, 1033u, G2_FW_SINCE(2, 2, 7, 14, 0x23cu, 0x1dfu)))),0x04400000u,
    "DM_CONN_CLOSE_IND connId = %d conn close reason HCI_ERR_MIC_FAILURE",
    "[ble.comm]DM_CONN_CLOSE_IND connId = %d conn close reason HCI_ERR_MIC_FAILURE",conn);
   /* MIC failure self-heal: five in a row on one bond clear the record. */
   uint8_t cleared=0u;
   record=audio_ble_pair_record(conn);
   if(record) {
    ble_comm_mic_fail_t *slot=ble_comm_mic_fail_slot((uint32_t)(uintptr_t)record,1u);
    if(slot->count<MIC_FAIL_LIMIT)slot->count++;
    LOG(2u,G2_FW_SINCE(2, 3, 0, 24, 0x482u, G2_FW_SINCE(2, 2, 10, 10, 1119u, G2_FW_SINCE(2, 2, 9, 22, 1046u, 0x249u))),0x08c00000u,"MIC failure streak %d/%d for dbHdl %p",
     "[ble.comm]MIC failure streak %d/%d for dbHdl %p",slot->count,MIC_FAIL_LIMIT,record);
    if(slot->count>=MIC_FAIL_LIMIT) {
     LOG(2u,G2_FW_SINCE(2, 3, 0, 24, 0x485u, G2_FW_SINCE(2, 2, 10, 10, 1122u, G2_FW_SINCE(2, 2, 9, 22, 1049u, 0x24cu))),0x08000000u,
      "MIC failure threshold reached - clearing bond record and reloading resolving list",
      "[ble.comm]MIC failure threshold reached - clearing bond record and reloading resolving list");
     cleared=audio_ble_pair_failure_clear(conn)?1u:0u;
     if(cleared)ble_comm_mic_fail_release((uint32_t)(uintptr_t)record);
     else
      LOG(1u,G2_FW_SINCE(2, 3, 0, 24, 0x48du, G2_FW_SINCE(2, 2, 10, 10, 1130u, G2_FW_SINCE(2, 2, 9, 22, 1057u, 0x254u))),0x04400000u,
       "MIC self-heal FAILED: record not cleared (connId=%d) - keeping streak for escalation",
       "[ble.comm]MIC self-heal FAILED: record not cleared (connId=%d) - keeping streak for escalation",conn);
    }
   }
   ble_diag_sec_mic_fail(ble_comm_link_of_conn(conn),3u,0x3du); /* stock also passes cleared in r3; 0x4ba4c0 ignores it */
   (void)cleared;
  } else {
   record=audio_ble_pair_record(conn);
   if(record)ble_comm_mic_fail_release((uint32_t)(uintptr_t)record);
  }
#else
  if(m[8u]==0x3du)
   LOG(1u,0x1dfu,0x04400000u,
    "DM_CONN_CLOSE_IND connId = %d conn close reason HCI_ERR_MIC_FAILURE",
    "[ble.comm]DM_CONN_CLOSE_IND connId = %d conn close reason HCI_ERR_MIC_FAILURE",conn);
#endif
  emit=9u;
  break;
 case 0x2au:
  DmSecGenerateEccKeyReq();
  LOG(4u,G2_FW_SINCE(2, 3, 0, 24, 0x4b2u, G2_FW_SINCE(2, 2, 10, 10, 1167u, G2_FW_SINCE(2, 2, 9, 22, 1094u, G2_FW_SINCE(2, 2, 7, 14, 0x279u, 0x1f1u)))),0x10400000u,"DM_SEC_PAIR_CMPL_IND connId = %d",
   "[ble.comm]DM_SEC_PAIR_CMPL_IND connId = %d",conn);
#if G2_FW_AT_LEAST(2, 2, 9, 22)
  if(conn && DmConnRole(conn)==1u)app_ble_enc_flag_set_474702(0u); /* 0x4c8ad2 */
#endif
#if G2_FW_AT_LEAST(2, 2, 7, 14)
  ble_diag_sec_start(ble_comm_link_of_conn(conn));
#endif
  record=audio_ble_pair_record(conn);
  if(record) {
   audio_ble_pair_complete_prepare(record);
   LOG(3u,G2_FW_SINCE(2, 3, 0, 24, 0x4beu, G2_FW_SINCE(2, 2, 10, 10, 1179u, G2_FW_SINCE(2, 2, 9, 22, 1104u, G2_FW_SINCE(2, 2, 7, 14, 0x280u, 0x1f7u)))),0x0c000000u,
    "Pairing completed - updated record timestamp for LRU management",
    "[ble.comm]Pairing completed - updated record timestamp for LRU management");
   audio_ble_pair_complete_commit();
  }
  emit=10u;
  break;
 case 0x2bu:
  audio_event_loop_remove_delayed((void (*)(void))audio_ble_comm_recovery_delayed);
  audio_event_loop_push_delayed((void (*)(void))audio_ble_comm_recovery_delayed,0u,10u);
  DmSecGenerateEccKeyReq();
#if G2_FW_AT_LEAST(2, 2, 9, 22)
  if(conn && DmConnRole(conn)==1u) { /* 0x4c8c58 */
   APP_BleEncOnSmpFail();
   app_ble_enc_flag_set_474702(0u);
  }
#endif
  LOG(1u,G2_FW_SINCE(2, 3, 0, 24, 0x500u, G2_FW_SINCE(2, 2, 10, 10, 1245u, G2_FW_SINCE(2, 2, 9, 22, 1153u, G2_FW_SINCE(2, 2, 7, 14, 0x2a0u, 0x212u)))),0x04800000u,
   "DM_SEC_PAIR_FAIL_IND: status = 0x%02x - %s",
   "[ble.comm]DM_SEC_PAIR_FAIL_IND: status = 0x%02x - %s",
   m[3u],audio_ble_pair_failure_reason(m[3u]));
#if G2_FW_AT_LEAST(2, 2, 7, 14)
  {
   uint8_t bonded=audio_ble_pair_record(conn)?1u:0u;
   ble_diag_sec_fail(ble_comm_link_of_conn(conn),m[3u],bonded,0u);
  }
#endif
  audio_ble_pair_failure(conn,m[3u]);
  emit=11u;
  break;
 case 0x2cu:
#if G2_FW_AT_LEAST(2, 2, 7, 14)
  LOG(3u,G2_FW_SINCE(2, 3, 0, 24, 0x510u, G2_FW_SINCE(2, 2, 10, 10, 1261u, G2_FW_SINCE(2, 2, 9, 22, 1169u, 0x2b0u))),0x0c800000u,"DM_SEC_ENCRYPT_IND: connId = %d, status = 0x%02x",
   "[ble.comm]DM_SEC_ENCRYPT_IND: connId = %d, status = 0x%02x",conn,m[3u]);
#if G2_FW_AT_LEAST(2, 2, 9, 22)
  if(m[3u]==0u && conn && DmConnRole(conn)==1u)APP_BleEncTimeoutCancel(); /* 0x4c8d66 */
#endif
  ble_diag_sec_encrypted(ble_comm_link_of_conn(conn),1u);
  ble_diag_link_state_set(ble_comm_link_of_conn(conn),4u);
#endif
  record=audio_ble_pair_record(conn);
#if G2_FW_AT_LEAST(2, 2, 7, 14)
  if(record)ble_comm_mic_fail_release((uint32_t)(uintptr_t)record);
#endif
  if(record) {
   audio_ble_pair_record_clear_a(record,0u);
   audio_ble_pair_record_clear_b(record,0u);
   LOG(4u,G2_FW_SINCE(2, 3, 0, 24, 0x524u, G2_FW_SINCE(2, 2, 10, 10, 1281u, G2_FW_SINCE(2, 2, 9, 22, 1189u, G2_FW_SINCE(2, 2, 7, 14, 0x2bfu, 0x222u)))),0x10000000u,
    "[Service Discovery] Reset discovery status after encryption to force re-discovery",
    "[ble.comm][Service Discovery] Reset discovery status after encryption to force re-discovery");
  }
  if(conn && DmConnRole(conn)==1u) {
   audio_event_loop_remove_delayed((void (*)(void))audio_ble_comm_disconnect_delayed);
   audio_event_loop_push_delayed((void (*)(void))audio_ble_comm_disconnect_delayed,conn,1000u);
  }
  audio_ble_slave_security_state(1u);
  if(pairMgrSecAuthFlagGet()==0u) {
   pairMgrSecAuthFlagSet(1u);
   LOG(4u,G2_FW_SINCE(2, 3, 0, 24, 0x534u, G2_FW_SINCE(2, 2, 10, 10, 1297u, G2_FW_SINCE(2, 2, 9, 22, 1205u, G2_FW_SINCE(2, 2, 7, 14, 0x2cfu, 0x232u)))),0x10400000u,
    "DM_SEC_ENCRYPT_IND connId = %d encrypted PB_TxEncodeNotifySecAuth not get sec auth flag wait",
    "[ble.comm]DM_SEC_ENCRYPT_IND connId = %d encrypted PB_TxEncodeNotifySecAuth not get sec auth flag wait",conn);
  } else {
   audio_event_loop_remove_delayed((void (*)(void))audio_ble_comm_recovery_delayed);
   audio_event_loop_push_delayed((void (*)(void))audio_ble_comm_recovery_delayed,1u,200u);
   audio_event_loop_push_delayed((void (*)(void))audio_ble_comm_recovery_delayed,1u,1000u);
   audio_event_loop_push_delayed((void (*)(void))audio_ble_comm_recovery_delayed,1u,2000u);
   LOG(4u,G2_FW_SINCE(2, 3, 0, 24, 0x531u, G2_FW_SINCE(2, 2, 10, 10, 1294u, G2_FW_SINCE(2, 2, 9, 22, 1202u, G2_FW_SINCE(2, 2, 7, 14, 0x2ccu, 0x22fu)))),0x10400000u,
    "DM_SEC_ENCRYPT_IND connId = %d encrypted PB_TxEncodeNotifySecAuth get sec auth flag will notify",
    "[ble.comm]DM_SEC_ENCRYPT_IND connId = %d encrypted PB_TxEncodeNotifySecAuth get sec auth flag will notify",conn);
  }
  audio_ble_encrypt_tick_200742f4=g2_flashdb_candidate_tick();
#if G2_FW_AT_LEAST(2, 2, 9, 22)
  if(DmConnRole(conn)==0u) {
   Thread_SendEvtToRingTask(0x10u);
   APP_MasterRingTouchArmOnEncrypt(); /* 0x4c8f1c -> 0x4ade00 -> _ringTouchArmOnBleTask 0x4ad664 */
  }
#else
  if(DmConnRole(conn)==0u)Thread_SendEvtToRingTask(0x10u);
#endif
  emit=12u;
  break;
 case 0x2du:
#if G2_FW_AT_LEAST(2, 2, 7, 14)
#if G2_FW_AT_LEAST(2, 2, 10, 10)
  /* 2.2.10.10 0x4cb0f0: encrypt-fail status 5 or 6 (HCI auth failure / key missing) reports kind 2 */
  ble_diag_sec_mic_fail(ble_comm_link_of_conn(conn),(m[3u]==5u||m[3u]==6u)?2u:1u,m[3u]);
#else
  ble_diag_sec_mic_fail(ble_comm_link_of_conn(conn),1u,m[3u]);
#endif
  /* stock passes DmConnRole(conn)==0 as a fourth argument, which 0x4ba4c0 / 0x4d0064 ignore */
#endif
#if G2_FW_AT_LEAST(2, 2, 9, 22)
  LOG(1u,G2_FW_SINCE(2, 3, 0, 24, 1368u, G2_FW_SINCE(2, 2, 10, 10, 1333u, 1236u)),0x04c00000u,"[SEC] encrypt fail connId=%d role=%d status=%x",
   "[ble.comm][SEC] encrypt fail connId=%d role=%d status=%x",conn,DmConnRole(conn),m[3u]);
#endif
  emit=13u;
  break;
 case 0x2eu:audio_ble_pair_key_process(raw);break;
#if G2_FW_AT_LEAST(2, 2, 9, 22)
 case 0x31u:
  LOG(3u,G2_FW_SINCE(2, 3, 0, 24, 1262u, G2_FW_SINCE(2, 2, 10, 10, 1227u, 1135u)),0x0c400000u,"DM_SEC_PAIR_IND connId = %d","[ble.comm]DM_SEC_PAIR_IND connId = %d",conn);
  if(conn && DmConnRole(conn)==1u) { /* 0x4c8c1c */
   APP_BleEncOnSmpStart();
   app_ble_enc_flag_set_474702(1u);
  }
  break;
#endif
 case 0x34u:
  DmSecSetEccKey(m+4u);
  if(attsCsfGetHashUpdateStatus())AttsCalculateDbHash();
  break;
 case 0x35u:audio_ble_pair_key_ready(raw);break;
 case 0x3cu:
  LOG(4u,G2_FW_SINCE(2, 3, 0, 24, 0x56eu, G2_FW_SINCE(2, 2, 10, 10, 1355u, G2_FW_SINCE(2, 2, 9, 22, 1258u, G2_FW_SINCE(2, 2, 7, 14, 0x2f4u, 0x251u)))),0x10400000u,"Clear resolving list status 0x%02x",
   "[ble.comm]Clear resolving list status 0x%02x",m[3u]);
  break;
 case 0x46u:
  LOG(3u,G2_FW_SINCE(2, 3, 0, 24, 0x4a6u, G2_FW_SINCE(2, 2, 10, 10, 1155u, G2_FW_SINCE(2, 2, 9, 22, 1082u, G2_FW_SINCE(2, 2, 7, 14, 0x26du, 0x1ecu)))),0x0cc00000u,"DM_PHY_UPDATE_IND status: %d, RX: %d, TX: %d",
   "[ble.comm]DM_PHY_UPDATE_IND status: %d, RX: %d, TX: %d",m[4u],m[9u],m[8u]);
#if G2_FW_AT_LEAST(2, 2, 7, 14)
  if(m[4u])ble_diag_link_event(ble_comm_link_of_conn(conn),1u,ble_comm_mic_fail_class(m[4u]),m[4u],0u);
#endif
  break;
 case 0x79u:emit=30u;break;
 case 0xa5u:
  LOG(4u,G2_FW_SINCE(2, 3, 0, 24, 0x4c8u, G2_FW_SINCE(2, 2, 10, 10, 1189u, G2_FW_SINCE(2, 2, 9, 22, 1114u, G2_FW_SINCE(2, 2, 7, 14, 0x28au, 0x201u)))),0x10400000u,"EVEN_START_SERVICE_DISCOVERY_EVT connId = %d",
   "[ble.comm]EVEN_START_SERVICE_DISCOVERY_EVT connId = %d",conn);
  if(conn)audio_ble_service_discovery_start(conn);
  break;
 case 0xa6u:
#if G2_FW_AT_LEAST(2, 2, 10, 10)
  /* 2.2.10.10 0x4cad12: a manual request whose generation is stale (a reset ran since) is dropped;
   * the restart now shuts the radio down and waits 100 ms before booting it. */
  if(!app_ble_recov_claim_4cb8e0(half(m))) {
   LOG(2u,G2_FW_SINCE(2, 3, 0, 24, 1239u, 1204u),0x08000000u,"manual recovery dropped: reset already executed since request",
    "[ble.comm]manual recovery dropped: reset already executed since request");
   break;
  }
#endif
#if G2_FW_AT_LEAST(2, 2, 7, 14)
  ble_diag_reset_report();
#endif
#if G2_FW_AT_LEAST(2, 2, 9, 22)
  (void)ble_diag_recov_wait(200u);
#endif
#if G2_FW_AT_LEAST(2, 2, 10, 10)
  audio_ble_hci_driver_radio_shutdown();
  codec_wrapper_delay(100u);
#endif
  HciDrvRadioBoot(0u);DmDevReset();break;
 case BLE_COMM_WSF_RUNNING_EVT:
  LOG(4u,G2_FW_SINCE(2, 3, 0, 24, 0x576u, G2_FW_SINCE(2, 2, 10, 10, 1363u, G2_FW_SINCE(2, 2, 9, 22, 1266u, G2_FW_SINCE(2, 2, 7, 14, 0x2fcu, 0x259u)))),0x10800000u,"BLE WSF is Running, SConnId = %d, MConnId = %d",
   "[ble.comm]BLE WSF is Running, SConnId = %d, MConnId = %d",
   audio_ble_comm_state[0x54u],audio_ble_comm_state[0x55u]);
  audio_uart_display_connected();
  if(audio_ble_comm_state[0x55u]) {
   audio_event_loop_remove_delayed((void (*)(void))audio_ble_comm_notify_ring_delayed);
#if G2_FW_AT_LEAST(2, 2, 10, 10)
   /* 2.2.10.10 0x4cb268: skip the ring-connect notify while the phone-link flag is set. */
   if(g2_ble_phone_link_flag_20077364==0u)
#endif
   PB_TxEncodeNotifyRingConnectInfo(0u);
   audio_event_loop_remove_delayed((void (*)(void))audio_ble_comm_notify_followup);
   audio_event_loop_push_delayed((void (*)(void))audio_ble_comm_notify_followup,0u,10000u);
  }
  break;
 default:break;
 }
 if(emit)audio_ble_slave_event_state(emit);
}

#if G2_FW_AT_LEAST(2, 2, 7, 14)
/* 2.2.7.14 app_ble.c additions (0x4bb228-0x4bb33e): MIC-failure tracking per bond record. */
ble_comm_mic_fail_t ble_comm_mic_fail_slots[4]; /* RAM 0x20074010 */
static const char mic_function[]="_micFailSlot";

/* 2.2.7.14 0x4bb228: HCI disconnect reason -> MIC-failure class (0x3d MIC failure is not one). */
uint8_t ble_comm_mic_fail_class(uint8_t reason) {
 if(reason==0x23u||reason==0x2au)return 3u;
 if(reason==0x0cu||reason==0x3bu)return 2u;
 return 0u;
}

/* 2.2.7.14 0x4bb252 _micFailSlot: the slot tracking db_hdl; with alloc, a free slot (or the one with
 * the lowest count, evicted) is claimed for it. 2.2.9.22 0x4c7926: evict line 160 (was 159). */
/* 2.3.0.24 0x4ca936 (FUN_004c7926): line 163 -> 164 (wrapped with G2_FW_SINCE). */
ble_comm_mic_fail_t *ble_comm_mic_fail_slot(uint32_t db_hdl,uint8_t alloc) {
 ble_comm_mic_fail_t *free_slot=0,*min_slot=&ble_comm_mic_fail_slots[0];
 for(uint8_t i=0u;i<4u;i++) {
  if(ble_comm_mic_fail_slots[i].db_hdl==db_hdl)return &ble_comm_mic_fail_slots[i];
  if(free_slot==0&&ble_comm_mic_fail_slots[i].db_hdl==0u)free_slot=&ble_comm_mic_fail_slots[i];
  if(ble_comm_mic_fail_slots[i].count<min_slot->count)min_slot=&ble_comm_mic_fail_slots[i];
 }
 if(alloc==0u)return 0;
 if(free_slot==0) {
  free_slot=min_slot;
  if(audio_log_flags()&2u)
   audio_log_extended(2u,module,path,mic_function,G2_FW_SINCE(2, 3, 0, 24, 0xa4u, G2_FW_SINCE(2, 2, 10, 10, 163u, G2_FW_SINCE(2, 2, 9, 22, 0xa0u, 0x9fu))),"MIC fail track full - evicting slot (dbHdl %p, cnt %d)",
    free_slot->db_hdl,free_slot->count);
  if((audio_log_flags()&1u)||(audio_log_flags()&4u))
   (void)compressed_log_output(0x08800000u,"[ble.comm]MIC fail track full - evicting slot (dbHdl %p, cnt %d)",
    "[ble.comm]MIC fail track full - evicting slot (dbHdl %p, cnt %d)",free_slot->db_hdl,free_slot->count);
 }
 free_slot->db_hdl=db_hdl;
 free_slot->count=0u;
 return free_slot;
}

/* 2.2.7.14 0x4bb314 */
void ble_comm_mic_fail_release(uint32_t db_hdl) {
 ble_comm_mic_fail_t *slot=ble_comm_mic_fail_slot(db_hdl,0u);
 if(slot!=0) {
  slot->db_hdl=0u;
  slot->count=0u;
 }
}

/* 2.2.7.14 0x4bb32a: diagnostics link of a connection (master role = ring link 1, else phone link 2). */
uint8_t ble_comm_link_of_conn(uint8_t conn) {
 return DmConnRole(conn)==1u ? 1u : 2u;
}
#endif

#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* 2.2.9.22 app_ble.c ATT aggregation diagnostics (0x4c7b74..0x4c8482). Up to four open
 * per-request buckets and four closed records are kept; each 30 s tick
 * (_attAggBucketTick, app event 0xbf) logs them as packed byte lanes and clears the records.
 * Field naming follows the log text: act = kind<<6 | min(connId,15), evt, hdl/hdlHi, fst
 * (first status), sta (last status), cnt (saturating). */
typedef struct att_agg_bucket att_agg_bucket_t;
struct att_agg_bucket {
 uint8_t used;   /* +0 */
 uint8_t kind;   /* +1 */
 uint8_t conn;   /* +2 */
 uint8_t evt;    /* +3 */
 uint16_t hdl;   /* +4 */
 uint8_t fst;    /* +6 */
 uint8_t sta;    /* +7 */
 uint16_t cnt;   /* +8 */
};
typedef struct att_agg_record att_agg_record_t;
struct att_agg_record {
 uint8_t kind;   /* +0 */
 uint8_t conn;   /* +1 */
 uint8_t evt;    /* +2 */
 uint8_t pad;
 uint16_t hdl;   /* +4 */
 uint8_t fst;    /* +6 */
 uint8_t sta;    /* +7 */
 uint8_t cnt;    /* +8 */
 uint8_t pad2;
};
extern void WsfTimerStartMs(void *,uint32_t);
extern uint32_t compress_log_flush_kick_43d2ca(void);
att_agg_bucket_t ble_att_agg_active[4];      /* RAM 0x20075740 */
att_agg_record_t ble_att_agg_records[4];     /* RAM 0x20075768 */
uint8_t ble_att_agg_timer[16] __attribute__((aligned(4))); /* RAM 0x20075f04 wsfTimer_t, event 0xbf */
uint16_t ble_att_agg_drop_active;            /* RAM 0x20077264 */
uint16_t ble_att_agg_drop_record;            /* RAM 0x20077266 */
uint8_t ble_att_agg_flag;                    /* RAM 0x200772f4, set by _bleCommHandler */
uint8_t ble_att_agg_tick_armed;              /* RAM 0x200772f5 */
uint8_t ble_att_agg_record_count;            /* RAM 0x200772f6 */
static const char agg_function[]="_attAggBucketTick";

static void agg_sat_inc(uint16_t *v) {if(*v!=0xffffu)(*v)++;}

/* 0x4c7b74 */
static uint8_t att_agg_active_count(void) {
 uint32_t n=0u;
 for(uint8_t i=0u;i<4u;i++)if(ble_att_agg_active[i].used)n++;
 return (uint8_t)n;
}

/* 0x4c7ba0: close into a record. Fresh records (not from a bucket) also count the open buckets
 * against the four slots. */
static void att_agg_record_add(uint8_t kind,uint8_t conn,uint8_t evt,uint16_t hdl,uint8_t fst,uint8_t sta,
 uint8_t cnt,uint8_t from_bucket) {
 if(from_bucket==0u&&(uint8_t)(att_agg_active_count()+ble_att_agg_record_count)>=4u) {
  agg_sat_inc(&ble_att_agg_drop_record);
  return;
 }
 if(ble_att_agg_record_count>=4u) {
  agg_sat_inc(&ble_att_agg_drop_record);
  return;
 }
 att_agg_record_t *r=&ble_att_agg_records[ble_att_agg_record_count];
 r->kind=kind;r->conn=conn;r->evt=evt;r->hdl=hdl;r->fst=fst;r->sta=sta;r->cnt=cnt;
 ble_att_agg_record_count++;
}

/* 0x4c7c5e */
static att_agg_bucket_t *att_agg_find(uint8_t kind,uint8_t conn,uint8_t evt,uint16_t hdl) {
 for(uint8_t i=0u;i<4u;i++) {
  att_agg_bucket_t *b=&ble_att_agg_active[i];
  if(b->used&&b->kind==kind&&b->conn==conn&&b->evt==evt&&b->hdl==hdl)return b;
 }
 return 0;
}

/* 0x4c7ce2 */
static uint32_t att_agg_pack(const uint8_t *v) {
 return (uint32_t)v[0]|((uint32_t)v[1]<<8)|((uint32_t)v[2]<<16)|((uint32_t)v[3]<<24);
}

/* 0x4c7cf8 */
static uint8_t att_agg_sat8(uint16_t v) {return v>=0x100u?0xffu:(uint8_t)v;}

/* 0x4c7d0a */
static uint8_t att_agg_pending(void) {
 if(ble_att_agg_drop_active||ble_att_agg_record_count||ble_att_agg_drop_record)return 1u;
 for(uint8_t i=0u;i<4u;i++)if(ble_att_agg_active[i].used)return 1u;
 return 0u;
}

/* 0x4c7d54 */
static void att_agg_arm(void) {
 if(ble_att_agg_tick_armed==0u&&att_agg_pending()) {
  ble_att_agg_tick_armed=1u;
  WsfTimerStartMs(ble_att_agg_timer,30000u);
 }
}

/* 0x4c7d7a _attAggBucketTick (app event 0xbf) */
void ble_att_agg_tick(void) {
 uint8_t r_act[4]={0},r_evt[4]={0},r_hdl[4]={0},r_hi[4]={0},r_fst[4]={0},r_sta[4]={0},r_cnt[4]={0};
 uint8_t a_act[4]={0},a_evt[4]={0},a_hdl[4]={0},a_hi[4]={0},a_fst[4]={0},a_sta[4]={0},a_cnt[4]={0};
 uint8_t nrec=0u,nact=0u;
 ble_att_agg_tick_armed=0u;
 for(uint8_t i=0u;i<ble_att_agg_record_count;i++,nrec++) {
  const att_agg_record_t *r=&ble_att_agg_records[i];
  r_act[nrec]=(uint8_t)((r->conn<16u?r->conn:15u)|(r->kind<<6));
  r_evt[nrec]=r->evt;
  r_hdl[nrec]=(uint8_t)r->hdl;
  r_hi[nrec]=(uint8_t)(r->hdl>>8);
  r_fst[nrec]=r->fst;
  r_sta[nrec]=r->sta;
  r_cnt[nrec]=r->cnt;
 }
 ble_att_agg_record_count=0u;
 for(uint8_t i=0u;i<4u;i++) {
  const att_agg_bucket_t *b=&ble_att_agg_active[i];
  if(b->used==0u)continue;
  a_act[nact]=(uint8_t)((b->conn<16u?b->conn:15u)|(b->kind<<6));
  a_evt[nact]=b->evt;
  a_hdl[nact]=(uint8_t)b->hdl;
  a_hi[nact]=(uint8_t)(b->hdl>>8);
  a_fst[nact]=b->fst;
  a_sta[nact]=b->sta;
  a_cnt[nact]=att_agg_sat8(b->cnt);
  nact++;
 }
 uint16_t dact=ble_att_agg_drop_active,drec=ble_att_agg_drop_record;
 ble_att_agg_drop_active=0u;
 ble_att_agg_drop_record=0u;
 if(nact||dact||drec) {
  uint32_t n=(uint32_t)nact|((uint32_t)(dact<0x1000u?dact:0xfffu)<<8)|((uint32_t)(drec<0x1000u?drec:0xfffu)<<20);
  if(audio_log_flags()&2u)
   audio_log_extended(2u,module,path,agg_function,G2_FW_SINCE(2, 3, 0, 24, 761u, G2_FW_SINCE(2, 2, 10, 10, 746u, 707u)),
    "[ATT] agg n=%08x act=%08x evt=%08x hdl=%08x hdlHi=%08x fst=%08x sta=%08x cnt=%08x",n,
    att_agg_pack(a_act),att_agg_pack(a_evt),att_agg_pack(a_hdl),att_agg_pack(a_hi),att_agg_pack(a_fst),
    att_agg_pack(a_sta),att_agg_pack(a_cnt));
  if((audio_log_flags()&1u)||(audio_log_flags()&4u))
   (void)compressed_log_output(0x0a000000u,
    "[ble.comm][ATT] agg n=%08x act=%08x evt=%08x hdl=%08x hdlHi=%08x fst=%08x sta=%08x cnt=%08x",
    "[ble.comm][ATT] agg n=%08x act=%08x evt=%08x hdl=%08x hdlHi=%08x fst=%08x sta=%08x cnt=%08x",n,
    att_agg_pack(a_act),att_agg_pack(a_evt),att_agg_pack(a_hdl),att_agg_pack(a_hi),att_agg_pack(a_fst),
    att_agg_pack(a_sta),att_agg_pack(a_cnt));
 }
 if(nrec) {
  if(audio_log_flags()&2u)
   audio_log_extended(3u,module,path,agg_function,G2_FW_SINCE(2, 3, 0, 24, 777u, G2_FW_SINCE(2, 2, 10, 10, 762u, 723u)),
    "[ATT] agg rec=%d act=%08x evt=%08x hdl=%08x hdlHi=%08x fst=%08x sta=%08x cnt=%08x",nrec,
    att_agg_pack(r_act),att_agg_pack(r_evt),att_agg_pack(r_hdl),att_agg_pack(r_hi),att_agg_pack(r_fst),
    att_agg_pack(r_sta),att_agg_pack(r_cnt));
  if((audio_log_flags()&1u)||(audio_log_flags()&4u))
   (void)compressed_log_output(0x0e000000u,
    "[ble.comm][ATT] agg rec=%d act=%08x evt=%08x hdl=%08x hdlHi=%08x fst=%08x sta=%08x cnt=%08x",
    "[ble.comm][ATT] agg rec=%d act=%08x evt=%08x hdl=%08x hdlHi=%08x fst=%08x sta=%08x cnt=%08x",nrec,
    att_agg_pack(r_act),att_agg_pack(r_evt),att_agg_pack(r_hdl),att_agg_pack(r_hi),att_agg_pack(r_fst),
    att_agg_pack(r_sta),att_agg_pack(r_cnt));
 }
 if(nact||(uint16_t)(dact|drec)||nrec)(void)compress_log_flush_kick_43d2ca();
 att_agg_arm();
}

/* 0x4c831e: count a request; a new bucket records status as both first and last. */
void ble_att_agg_track(uint8_t kind,uint8_t conn,uint8_t evt,uint16_t hdl,uint8_t status) {
 att_agg_bucket_t *b=att_agg_find(kind,conn,evt,hdl);
 if(b) {
  if(b->cnt!=0xffffu)b->cnt++;
  b->sta=status;
  att_agg_arm();
  return;
 }
 if((uint8_t)(att_agg_active_count()+ble_att_agg_record_count)<4u) {
  for(uint8_t i=0u;i<4u;i++) {
   b=&ble_att_agg_active[i];
   if(b->used)continue;
   b->used=1u;b->kind=kind;b->conn=conn;b->evt=evt;b->hdl=hdl;b->fst=status;b->sta=status;b->cnt=1u;
   att_agg_arm();
   return;
  }
 }
 agg_sat_inc(&ble_att_agg_drop_active);
 att_agg_arm();
}

/* 0x4c8404: one-shot record (app_disc failure report). */
void ble_att_agg_record(uint8_t kind,uint8_t conn,uint8_t evt,uint16_t hdl,uint8_t fst,uint8_t sta,uint8_t cnt) {
 att_agg_record_add(kind,conn,evt,hdl,fst,sta,cnt,0u);
 att_agg_arm();
}

static void att_agg_close_bucket(att_agg_bucket_t *b) {
 att_agg_record_add(b->kind,b->conn,b->evt,b->hdl,b->fst,b->sta,att_agg_sat8(b->cnt),1u);
 b->used=0u;
}

/* 0x4c842e: response seen, close the matching bucket. */
void ble_att_agg_close(uint8_t kind,uint8_t conn,uint8_t evt,uint16_t hdl) {
 att_agg_bucket_t *b=att_agg_find(kind,conn,evt,hdl);
 if(b==0)return;
 att_agg_close_bucket(b);
 att_agg_arm();
}

/* 0x4c846e */
uint8_t ble_att_agg_enabled(void) {return ble_att_agg_flag?1u:0u;} /* 922 0x4c846e; 2.2.10.10 0x4ca5be (RAM 0x20077365) */

/* 0x4c8482: DM_CONN_CLOSE_IND closes every bucket of the connection. */
void ble_att_agg_close_conn(uint8_t conn) {
 for(uint8_t i=0u;i<4u;i++) {
  att_agg_bucket_t *b=&ble_att_agg_active[i];
  if(b->used&&b->conn==conn)att_agg_close_bucket(b);
 }
 att_agg_arm();
}
#endif
