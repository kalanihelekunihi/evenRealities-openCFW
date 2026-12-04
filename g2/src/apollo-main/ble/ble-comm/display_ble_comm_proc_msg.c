/* Native bleProcMsg / _bleCommProcMsg 0x4b75ce, called by _bleCommHandler. */
#include <stdint.h>
#include "../../include/g2_fw_version.h"
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);
extern uint8_t DmConnRole(uint8_t);
extern void audio_ble_tx_complete_notify(void); /* thread_ble_wsf_tx_complete_notify */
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
static const char module[]="ble.comm";
static const char path[]="D:\\01_workspace\\s200_ap510b_iar_git\\platform\\ble\\app_ble.c";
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
void audio_ble_comm_message_release(void *raw) {
 uint8_t *m=(uint8_t *)raw;
 uint8_t event=m[2u],conn=m[0u],emit=0u;
 uint8_t *record;
 switch(event) {
 case 0x12u:
  audio_ble_tx_complete_notify();
#if G2_FW_AT_LEAST(2, 2, 7, 14)
  if(m[3u]==0u) {
   if(half(m+10u)==0x12u)ble_diag_gatt_rx(ble_comm_link_of_conn(conn),1u);
   if(ble_diag_stall_mask&2u)ble_diag_stall_end(2u);
  } else
#endif
  if(m[3u]==0x72u) {
   LOG(2u,G2_FW_SINCE(2, 2, 7, 14, 0x1d2u, 0x187u),0x08400000u,"ATTS_HANDLE_VALUE_CNF status overflow connId %d",
    "[ble.comm]ATTS_HANDLE_VALUE_CNF status overflow connId %d",conn);
#if G2_FW_AT_LEAST(2, 2, 7, 14)
   ble_diag_stall_begin(2u,0u,0xffu);
#endif
  } else if(m[3u]) {
   LOG(1u,G2_FW_SINCE(2, 2, 7, 14, 0x1d9u, 0x18bu),0x04800000u,"!!!!ERROR: ATTS_HANDLE_VALUE_CNF status %d connId %d",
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
  attsCsfSetHashUpdateStatus(1u);
  if(audio_ble_comm_profile_table[0]&8u)DmSecGenerateEccKeyReq();
  else AttsCalculateDbHash();
  emit=1u;
  break;
 case 0x27u:
  if(DmConnRole(conn)==1u) {
   pairMgrSecAuthFlagSet(0u);
   PB_LastTxEncodeRingConnectInfoTimeSet(0u);
  }
  audio_ble_tx_complete_notify();
  record=audio_ble_pair_record(conn);
  if(record) {
   audio_ble_pair_record_clear_a(record,0u);
   audio_ble_pair_record_clear_b(record,0u);
   LOG(4u,G2_FW_SINCE(2, 2, 7, 14, 0x20cu, 0x1b2u),0x10000000u,
    "[Service Discovery] Reset discovery status to force re-discovery on connection",
    "[ble.comm][Service Discovery] Reset discovery status to force re-discovery on connection");
  }
  emit=8u;
  break;
 case 0x28u:
  audio_ble_encrypt_tick_200742f4=0u;
  audio_ble_tx_complete_notify();
  audio_event_loop_remove_delayed((void (*)(void))audio_ble_comm_disconnect_delayed);
  audio_event_loop_remove_delayed(audio_ble_comm_link_delayed);
#if G2_FW_AT_LEAST(2, 2, 7, 14)
  app_disc_watch_close_53adf0(conn);
#endif
  if(DmConnRole(conn)==1u)pairMgrSecAuthFlagSet(0u);
  LOG(1u,G2_FW_SINCE(2, 2, 7, 14, 0x238u, 0x1dbu),0x04c00000u,
   "DM_CONN_CLOSE_IND disconnect connId = %d, Connection closed reason 0x%02x - %s",
   "[ble.comm]DM_CONN_CLOSE_IND disconnect connId = %d, Connection closed reason 0x%02x - %s",
   conn,m[8u],audio_ble_disconnect_reason(m[8u]));
#if G2_FW_AT_LEAST(2, 2, 7, 14)
  if(m[8u]==0x3du) {
   LOG(1u,G2_FW_SINCE(2, 2, 7, 14, 0x23cu, 0x1dfu),0x04400000u,
    "DM_CONN_CLOSE_IND connId = %d conn close reason HCI_ERR_MIC_FAILURE",
    "[ble.comm]DM_CONN_CLOSE_IND connId = %d conn close reason HCI_ERR_MIC_FAILURE",conn);
   /* MIC failure self-heal: five in a row on one bond clear the record. */
   uint8_t cleared=0u;
   record=audio_ble_pair_record(conn);
   if(record) {
    ble_comm_mic_fail_t *slot=ble_comm_mic_fail_slot((uint32_t)(uintptr_t)record,1u);
    if(slot->count<MIC_FAIL_LIMIT)slot->count++;
    LOG(2u,0x249u,0x08c00000u,"MIC failure streak %d/%d for dbHdl %p",
     "[ble.comm]MIC failure streak %d/%d for dbHdl %p",slot->count,MIC_FAIL_LIMIT,record);
    if(slot->count>=MIC_FAIL_LIMIT) {
     LOG(2u,0x24cu,0x08000000u,
      "MIC failure threshold reached - clearing bond record and reloading resolving list",
      "[ble.comm]MIC failure threshold reached - clearing bond record and reloading resolving list");
     cleared=audio_ble_pair_failure_clear(conn)?1u:0u;
     if(cleared)ble_comm_mic_fail_release((uint32_t)(uintptr_t)record);
     else
      LOG(1u,0x254u,0x04400000u,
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
  LOG(4u,G2_FW_SINCE(2, 2, 7, 14, 0x279u, 0x1f1u),0x10400000u,"DM_SEC_PAIR_CMPL_IND connId = %d",
   "[ble.comm]DM_SEC_PAIR_CMPL_IND connId = %d",conn);
#if G2_FW_AT_LEAST(2, 2, 7, 14)
  ble_diag_sec_start(ble_comm_link_of_conn(conn));
#endif
  record=audio_ble_pair_record(conn);
  if(record) {
   audio_ble_pair_complete_prepare(record);
   LOG(3u,G2_FW_SINCE(2, 2, 7, 14, 0x280u, 0x1f7u),0x0c000000u,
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
  LOG(1u,G2_FW_SINCE(2, 2, 7, 14, 0x2a0u, 0x212u),0x04800000u,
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
  LOG(3u,0x2b0u,0x0c800000u,"DM_SEC_ENCRYPT_IND: connId = %d, status = 0x%02x",
   "[ble.comm]DM_SEC_ENCRYPT_IND: connId = %d, status = 0x%02x",conn,m[3u]);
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
   LOG(4u,G2_FW_SINCE(2, 2, 7, 14, 0x2bfu, 0x222u),0x10000000u,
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
   LOG(4u,G2_FW_SINCE(2, 2, 7, 14, 0x2cfu, 0x232u),0x10400000u,
    "DM_SEC_ENCRYPT_IND connId = %d encrypted PB_TxEncodeNotifySecAuth not get sec auth flag wait",
    "[ble.comm]DM_SEC_ENCRYPT_IND connId = %d encrypted PB_TxEncodeNotifySecAuth not get sec auth flag wait",conn);
  } else {
   audio_event_loop_remove_delayed((void (*)(void))audio_ble_comm_recovery_delayed);
   audio_event_loop_push_delayed((void (*)(void))audio_ble_comm_recovery_delayed,1u,200u);
   audio_event_loop_push_delayed((void (*)(void))audio_ble_comm_recovery_delayed,1u,1000u);
   audio_event_loop_push_delayed((void (*)(void))audio_ble_comm_recovery_delayed,1u,2000u);
   LOG(4u,G2_FW_SINCE(2, 2, 7, 14, 0x2ccu, 0x22fu),0x10400000u,
    "DM_SEC_ENCRYPT_IND connId = %d encrypted PB_TxEncodeNotifySecAuth get sec auth flag will notify",
    "[ble.comm]DM_SEC_ENCRYPT_IND connId = %d encrypted PB_TxEncodeNotifySecAuth get sec auth flag will notify",conn);
  }
  audio_ble_encrypt_tick_200742f4=g2_flashdb_candidate_tick();
  if(DmConnRole(conn)==0u)Thread_SendEvtToRingTask(0x10u);
  emit=12u;
  break;
 case 0x2du:
#if G2_FW_AT_LEAST(2, 2, 7, 14)
  ble_diag_sec_mic_fail(ble_comm_link_of_conn(conn),1u,m[3u]);
  /* stock passes DmConnRole(conn)==0 as a fourth argument, which 0x4ba4c0 ignores */
#endif
  emit=13u;
  break;
 case 0x2eu:audio_ble_pair_key_process(raw);break;
 case 0x34u:
  DmSecSetEccKey(m+4u);
  if(attsCsfGetHashUpdateStatus())AttsCalculateDbHash();
  break;
 case 0x35u:audio_ble_pair_key_ready(raw);break;
 case 0x3cu:
  LOG(4u,G2_FW_SINCE(2, 2, 7, 14, 0x2f4u, 0x251u),0x10400000u,"Clear resolving list status 0x%02x",
   "[ble.comm]Clear resolving list status 0x%02x",m[3u]);
  break;
 case 0x46u:
  LOG(3u,G2_FW_SINCE(2, 2, 7, 14, 0x26du, 0x1ecu),0x0cc00000u,"DM_PHY_UPDATE_IND status: %d, RX: %d, TX: %d",
   "[ble.comm]DM_PHY_UPDATE_IND status: %d, RX: %d, TX: %d",m[4u],m[9u],m[8u]);
#if G2_FW_AT_LEAST(2, 2, 7, 14)
  if(m[4u])ble_diag_link_event(ble_comm_link_of_conn(conn),1u,ble_comm_mic_fail_class(m[4u]),m[4u],0u);
#endif
  break;
 case 0x79u:emit=30u;break;
 case 0xa5u:
  LOG(4u,G2_FW_SINCE(2, 2, 7, 14, 0x28au, 0x201u),0x10400000u,"EVEN_START_SERVICE_DISCOVERY_EVT connId = %d",
   "[ble.comm]EVEN_START_SERVICE_DISCOVERY_EVT connId = %d",conn);
  if(conn)audio_ble_service_discovery_start(conn);
  break;
 case 0xa6u:
#if G2_FW_AT_LEAST(2, 2, 7, 14)
  ble_diag_reset_report();
#endif
  HciDrvRadioBoot(0u);DmDevReset();break;
 case 0xbcu:
  LOG(4u,G2_FW_SINCE(2, 2, 7, 14, 0x2fcu, 0x259u),0x10800000u,"BLE WSF is Running, SConnId = %d, MConnId = %d",
   "[ble.comm]BLE WSF is Running, SConnId = %d, MConnId = %d",
   audio_ble_comm_state[0x54u],audio_ble_comm_state[0x55u]);
  audio_uart_display_connected();
  if(audio_ble_comm_state[0x55u]) {
   audio_event_loop_remove_delayed((void (*)(void))audio_ble_comm_notify_ring_delayed);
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
 * the lowest count, evicted) is claimed for it. */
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
   audio_log_extended(2u,module,path,mic_function,0x9fu,"MIC fail track full - evicting slot (dbHdl %p, cnt %d)",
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
