/* Native _bleSlaveProcMsg, 0x46e098 (2.2.7.14 0x46e748: BLE link diagnostics on connect,
 * disconnect and advertising status, all log lines move). Product RAM and descendants are explicit. */
#include <stdint.h>
#include "../../include/g2_fw_version.h"
#if G2_FW_AT_LEAST(2, 2, 7, 14)
#include "../ble-diag/ble_diag_stats.h"
#endif

extern uint8_t *audio_ble_profile_connection_context; /* 0x2007432c */
extern uint8_t *audio_ble_slave_mode_context; /* 0x20074330 */
extern uint8_t *audio_ble_dm_conn_cell; /* 0x20074328 */
extern uint8_t audio_ble_subsystem_link_state_200719c8[];
extern uint8_t audio_ble_slave_unpair_flag_20074f8b;
extern uint8_t audio_ble_slave_adv_stop_flag_20074f8d;
extern uint8_t audio_ble_slave_link_flags_20074f8c;
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);
extern uint8_t DmConnRole(uint8_t);
extern void dmSlaveAdvStopOnDisconnect(void *);
extern void audio_ble_adv_init(void *); /* _bleAdvInit */
extern void appSlaveConnOpen(void *);
extern void audio_ble_slave_request_mtu(void *); /* _bleSlaveRequestMtuExchange */
#if G2_FW_AT_LEAST(2, 2, 9, 22)
extern void audio_ble_slave_open_followup(uint32_t generation); /* 2.2.9.22 0x474688, delayed callback with arg */
#define SLAVE_WAIT_SEC_CB ((void (*)(void))audio_ble_slave_open_followup)
#else
extern void audio_ble_slave_open_followup(void); /* 0x46f098 */
#define SLAVE_WAIT_SEC_CB audio_ble_slave_open_followup
#endif
extern void audio_ble_slave_open_watchdog(uint32_t); /* 0x46f350 */
extern void audio_ble_slave_disconnect_followup(uint32_t); /* 0x46effc */
extern void audio_ble_phone_advertising_restart(void); /* 0x46ee70 */
extern void audio_event_loop_remove_delayed(void (*)(void));
extern void audio_event_loop_push_delayed(void (*)(void),uint32_t,uint32_t);
extern uint32_t audio_uart_command_pending(void); /* productModeGet */
extern uint8_t audio_ble_pair_count(uint8_t); /* 0x47a676 */
extern void audio_ble_slave_security_state(uint8_t); /* 0x4b82e8 */
extern void tpl_reset_receive_contexts_004b9984(void);
extern int32_t Thread_BleMsgtxQueueClear(void);
extern int32_t Thread_BleMsgrxQueueClear(void);
extern const uint8_t *audio_ble_dm_conn_peer_address(const uint8_t *); /* 0x47aec0 */
extern uint8_t audio_ble_dm_conn_address_type(const uint8_t *); /* 0x47aec8 */
extern uint8_t audio_ble_remove_pair(uint8_t,const uint8_t *); /* 0x47b59c AppDbClearRecordByMacAddr, nonzero = cleared */
extern void audio_ble_slave_event_state(uint8_t); /* 0x4bd054 */
extern void audio_ble_slave_disconnect_event(uint8_t); /* 0x4bb04a */
extern void audio_ble_slave_security_request(uint8_t); /* _bleSlaveSecReq 0x46df7e */
extern uint8_t audio_ble_app_adv_state(void); /* 0x4b46a8 */
extern uint8_t audio_ble_dm_adv_state(uint8_t); /* 0x4bac4e */
extern void audio_ble_app_adv_set_state(uint8_t); /* 0x4b467c */
extern void AppSetAdvType(uint8_t);
extern void AppAdvStart(uint8_t);
extern void AppAdvStop(void);
extern void TPL_RxPacketTimeoutHandler(void *);
extern void PB_TxEncodeNotifySecAuthImpl(uint8_t);
extern void PB_TxEncodeNotifyRingConnectInfoImpl(uint8_t);
#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* E1c: encryption grace state (display_ble_slave_proc_callbacks.c) and 922 leaves. */
extern volatile uint16_t audio_ble_enc_timeout_gen_20077286;
extern volatile uint8_t audio_ble_enc_grace_20077318;
extern volatile uint8_t audio_ble_enc_bonded_20077319;
extern volatile uint8_t audio_ble_enc_state_2007731a;
extern volatile uint8_t audio_ble_enc_state_2007731b;
extern volatile uint8_t audio_ble_enc_close_pending_2007731c;
extern volatile uint8_t audio_ble_enc_flag_2007731d;
extern uint8_t audio_ble_enc_addr_200762f8[6];
extern uint8_t audio_ble_enc_peer_200762f0[6];
volatile uint8_t ble_slave_flag_20077316; /* 922 RAM, cleared on slave DM_CONN_OPEN_IND */
volatile uint8_t ble_slave_flag_20077317; /* 922 RAM, cleared on slave DM_CONN_OPEN_IND */
volatile uint8_t ble_slave_adv_tier_20077315; /* 922 RAM: 1 after the ADV moved to the slow tier */
extern uint8_t audio_ble_subsystem_link_state_200719c8[]; /* 922 0x200736d8, +0x57 advState */
extern uint8_t ble_att_agg_enabled(void);                                    /* 922 0x4c846e */
extern void ble_att_agg_track(uint8_t,uint8_t,uint8_t,uint16_t,uint8_t);     /* 922 0x4c831e */
extern void ble_att_agg_close(uint8_t,uint8_t,uint8_t,uint16_t);             /* 922 0x4c842e */
typedef struct { uint8_t active; uint8_t pad[3]; uint32_t deadline; } g2_ble_adv_suppress_slot_t;
extern g2_ble_adv_suppress_slot_t g2_ble_adv_suppress[G2_FW_SINCE(2, 2, 10, 10, 7, 6)]; /* 922 0x20075304, 2.2.10.10 0x2007523c */
extern uint8_t g2_ble_adv_wd_timer[16];                                         /* 922 0x20075f34 wsfTimer_t */
extern void APP_BleAdvWatchdogCheck(void);                                      /* 922 0x474180 */
extern void WsfTimerStartMs(void *,uint32_t);                                   /* 922 0x4d05e8 */
extern void ble_slave_post_evt_bd_474518(uint16_t param);                       /* 922 0x474518 */
extern uint32_t osKernelGetTickCount(void);                                     /* 922 0x442880 */
extern void audio_uart_ring_wear_persist_48eb32(uint32_t,uint32_t,const void *); /* 922 0x47c8ca */
volatile uint16_t ble_slave_adv_confirm_gen_20077284; /* 922 RAM: ADV start-confirm generation (0xbd) */
volatile uint32_t ble_slave_kick_tick_20076560;       /* 922 RAM: last accepted ADV kick tick */
/* 2.2.9.22 0x4719d6: arm the 1 s ADV start confirmation (event 0xbd) with a new generation. */
void ble_slave_adv_confirm_arm_4719d6(void)
{
 ble_slave_adv_confirm_gen_20077284++;
 audio_event_loop_remove_delayed((void (*)(void))ble_slave_post_evt_bd_474518);
 audio_event_loop_push_delayed((void (*)(void))ble_slave_post_evt_bd_474518,ble_slave_adv_confirm_gen_20077284,1000u);
}
extern int32_t APP_BleAdvSuppress(uint8_t reason, uint32_t max_ms);     /* 0x473fd8 */
extern int32_t APP_BleAdvUnsuppress(uint8_t reason);                   /* 0x47408c */
extern void ble_slave_post_evt_bd_474518(uint16_t param);               /* 0x474518 */
extern void ble_adv_watchdog_post_473f82(uint32_t unused);              /* 0x473f82 */
extern const uint8_t *DmConnPeerAddr(uint8_t conn_id);                  /* 0x4cb3d2 */
extern uint8_t DmConnPeerAddrType(uint8_t conn_id);                     /* 0x4cb3c0 */
extern void *audio_ble_pair_record_find_47ad74(uint8_t addr_type, const uint8_t *addr); /* AppDbFindByAddr 0x482c04 */
extern void DmConnReadRssi(uint8_t conn_id);                            /* 0x4cb2da */
extern void AppConnClose(uint8_t conn_id);                              /* 0x4d0132 */
extern int memcmp(const void *, const void *, unsigned int);            /* 0x47cebc */
extern void __aeabi_memcpy(void *, const void *, uint32_t);             /* 0x439be4 */
extern void __aeabi_memset(void *, uint32_t, int);                      /* 0x43c0e4 */
extern int32_t APP_RingConnResultNotify(uint8_t *record);              /* 2.2.9.22 0x47dfe4 */
extern void audio_uart_ring_target_addr_copy_4a2190(uint8_t *,uint32_t); /* 2.2.9.22 0x4b1fe4 */
/* 2.2.9.22 0x4b27d6 (2.2.10.10 0x4b46ae): returns the master connect / scene-connect pending state
 * (2.2.9.22 RAM 0x20077301, 2.2.10.10 0x20077376), the byte _masterScheduleConnectWithRetryFlag sets
 * to 2 (922 0x4b2cc4) and APP_MasterResetSceneConnectPending tests: audio_ble_master_connect_state. */
extern volatile uint8_t audio_ble_master_connect_state;
static uint8_t audio_ble_master_ring_link_state_4b27d6(void) {return audio_ble_master_connect_state;}
#endif
#if G2_FW_AT_LEAST(2, 2, 10, 10)
/* 2.2.10.10 [ZOMBIE] phone-link recovery and enc-storm advertising backoff. The storm count is the
 * 922 audio_ble_enc_state_2007731a byte (RAM 0x20077392), now counted per 10 min window instead of
 * per peer; audio_ble_enc_state_2007731b (0x20077394) is the backoff-armed flag. */
volatile uint8_t ble_slave_storm_guard_20077393;        /* storm already counted for this link */
volatile uint32_t ble_slave_storm_tick_200765a8;        /* tick of the last counted failure */
volatile uint32_t ble_slave_backoff_ms_200765ac;        /* armed backoff, 30 s doubling to 120 s */
volatile uint8_t ble_slave_backoff_gen_20077395;        /* backoff generation (posts carry gen | 0x100) */
volatile uint16_t ble_slave_zombie_rssi_cnt_200772f0;   /* consecutive identical RSSI polls */
volatile int8_t ble_slave_zombie_rssi_2007739a;         /* last RSSI */
volatile uint8_t ble_slave_zombie_closing_2007739b;     /* frozen link close in flight */
volatile uint8_t ble_slave_zombie_retry_2007739c;       /* close attempts */
volatile uint16_t ble_slave_zombie_gen_200772f2;        /* enc timeout generation at the close */
volatile uint8_t ble_slave_unpair_retry_pending_2007739d;
volatile uint8_t ble_slave_unpair_retry_type_2007739e;
volatile uint8_t ble_slave_unpair_retry_tries_2007739f;
uint8_t ble_slave_unpair_retry_addr_20076330[6];
extern uint8_t DmConnInUse(uint8_t conn_id);                            /* 2.2.10.10 0x4cd712 */
extern void AppSlaveConnForceClose_4c6db6(uint8_t conn_id);             /* 2.2.10.10 0x4c6db6 */
extern void app_ble_phone_link_flag_clear_4c9cba(void);                 /* 2.2.10.10 0x4c9cba */
extern void APP_BleEncStormBackoffExpiry(uint32_t param);               /* 2.2.10.10 0x474fac */
extern void ble_slave_backoff_stop_post_475100(uint32_t param);         /* 2.2.10.10 0x475100 */
extern void ble_slave_zombie_check_post_47517c(uint32_t unused);        /* 2.2.10.10 0x47517c */
extern void app_ble_hw_error_reset_4b8224(void);                        /* APP_BleHwErrorReset, 2.2.10.10 0x4cb93c */
#endif

static const char module[]="ble.Slave";
static const char path[]=G2_STOCK_ROOT "\\platform\\ble\\app_ble_peripheral.c";
static const char function[]="_bleSlaveProcMsg";
#define LOG(level,line,mask,plain,short_text,...) do { \
 if (audio_log_flags()&2u) audio_log_extended(level,module,path,function,line,plain,##__VA_ARGS__); \
 if ((audio_log_flags()&1u)||(audio_log_flags()&4u)) \
  (void)compressed_log_output(mask,short_text,short_text,##__VA_ARGS__); \
} while (0)
static uint16_t half(const uint8_t *p) {return (uint16_t)(p[0]|((uint16_t)p[1]<<8));}
static uint32_t word(const uint8_t *p) {return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static void put_half(uint8_t *p,uint16_t n) {p[0]=(uint8_t)n;p[1]=(uint8_t)(n>>8);}
static void put_word(uint8_t *p,uint32_t n) {p[0]=(uint8_t)n;p[1]=(uint8_t)(n>>8);p[2]=(uint8_t)(n>>16);p[3]=(uint8_t)(n>>24);}
static uint8_t conn_id(void) {return audio_ble_profile_connection_context[0x54u];}
static void retry_adv(uint32_t ms) {
 audio_event_loop_remove_delayed(audio_ble_phone_advertising_restart);
 audio_event_loop_push_delayed(audio_ble_phone_advertising_restart,0u,ms);
}
#if G2_FW_AT_LEAST(2, 2, 10, 10)
#define LOGF(fn,level,line,mask,plain,short_text,...) do { \
 if (audio_log_flags()&2u) audio_log_extended(level,module,path,fn,line,plain,##__VA_ARGS__); \
 if ((audio_log_flags()&1u)||(audio_log_flags()&4u)) \
  (void)compressed_log_output(mask,short_text,short_text,##__VA_ARGS__); \
} while (0)
/* 2.2.10.10 0x471fba _encStormAccount: count an unencrypted link failure once per link ("timeout"
 * from event 0xc2, "smp_fail" from APP_BleSlaveWaitSecurityRequestEvt). Failures more than 600 s
 * apart restart the count; from the third the backoff is armed with 30 s doubling per further
 * failure up to 120 s. */
void enc_storm_account_471fba(const char *reason)
{
 uint32_t now=osKernelGetTickCount();
 uint32_t ms;
 uint8_t n;
 if(ble_slave_storm_guard_20077393!=0u) return;
 ble_slave_storm_guard_20077393=1u;
 if(audio_ble_enc_state_2007731a==0u || now-ble_slave_storm_tick_200765a8>=600001u)
  audio_ble_enc_state_2007731a=1u;
 else if(audio_ble_enc_state_2007731a!=0xffu)
  audio_ble_enc_state_2007731a++;
 ble_slave_storm_tick_200765a8=now;
 if(audio_ble_enc_state_2007731a<3u) return;
 n=(uint8_t)(audio_ble_enc_state_2007731a-3u);
 for(ms=30000u;n-- != 0u && ms<120000u;ms<<=1) ;
 if(ms>=120001u) ms=120000u;
 audio_ble_enc_state_2007731b=1u;
 ble_slave_backoff_ms_200765ac=ms;
 LOGF("_encStormAccount",1u,197u,0x04c00000u,
  "[ENC] storm: %d consecutive unencrypted fails (%s), backoff adv restart %ums",
  "[ble.Slave][ENC] storm: %d consecutive unencrypted fails (%s), backoff adv restart %ums",
  audio_ble_enc_state_2007731a,reason,ms);
}
/* 2.2.10.10 0x472098: drop the frozen-link tracking and its confirm timer. */
static void ble_slave_zombie_reset_472098(void)
{
 ble_slave_zombie_rssi_cnt_200772f0=0u;
 ble_slave_zombie_closing_2007739b=0u;
 ble_slave_zombie_retry_2007739c=0u;
 audio_event_loop_remove_delayed((void (*)(void))ble_slave_zombie_check_post_47517c);
}
/* 2.2.10.10 0x4720bc _phoneUnpairRetryArm: the bond clear of a pending unpair failed (NVM), keep
 * the peer for the 10 s watchdog tick. */
static void phone_unpair_retry_arm_4720bc(uint8_t type,const uint8_t *addr)
{
 ble_slave_unpair_retry_type_2007739e=type;
 __aeabi_memcpy(ble_slave_unpair_retry_addr_20076330,addr,6u);
 ble_slave_unpair_retry_pending_2007739d=1u;
 ble_slave_unpair_retry_tries_2007739f=0u;
 LOGF("_phoneUnpairRetryArm",1u,263u,0x04000000u,"[UNPAIR] bond clear failed (NVM), retry armed",
  "[ble.Slave][UNPAIR] bond clear failed (NVM), retry armed");
}
/* 2.2.10.10 0x472126: the same peer paired again (appSecPairCmpl), drop the pending retry. */
void APP_BleSlaveUnpairRetryCancel(uint8_t type,const uint8_t *addr)
{
 if(ble_slave_unpair_retry_pending_2007739d==0u || addr==0) return;
 if(type!=ble_slave_unpair_retry_type_2007739e) return;
 if(memcmp(addr,ble_slave_unpair_retry_addr_20076330,6u)!=0) return;
 ble_slave_unpair_retry_pending_2007739d=0u;
 LOGF("APP_BleSlaveUnpairRetryCancel",2u,278u,0x08000000u,
  "[UNPAIR] pending bond-clear retry cancelled by re-pairing of same peer",
  "[ble.Slave][UNPAIR] pending bond-clear retry cancelled by re-pairing of same peer");
}
/* 2.2.10.10 0x47219e _phoneUnpairRetryTick: retry the bond clear, give up after 6 failures. */
static void phone_unpair_retry_tick_47219e(void)
{
 if(ble_slave_unpair_retry_pending_2007739d==0u) return;
 if(audio_ble_remove_pair(ble_slave_unpair_retry_type_2007739e,ble_slave_unpair_retry_addr_20076330)!=0u) {
  ble_slave_unpair_retry_pending_2007739d=0u;
  LOGF("_phoneUnpairRetryTick",3u,289u,0x0c400000u,"[UNPAIR] bond clear retry succeeded (try=%u)",
   "[ble.Slave][UNPAIR] bond clear retry succeeded (try=%u)",ble_slave_unpair_retry_tries_2007739f+1);
 } else {
  ble_slave_unpair_retry_tries_2007739f++;
  if(ble_slave_unpair_retry_tries_2007739f>=6u) {
   ble_slave_unpair_retry_pending_2007739d=0u;
   LOGF("_phoneUnpairRetryTick",1u,294u,0x04000000u,"[UNPAIR] bond clear retry exhausted, bond may survive reboot",
    "[ble.Slave][UNPAIR] bond clear retry exhausted, bond may survive reboot");
  }
 }
}
#endif
#if G2_FW_AT_LEAST(2, 2, 7, 14)
/* 2.2.7.14 0x46e188 (new): close stage for the link diagnostics from the HCI reason:
 * 0x3e (failed to establish) 3; 0x3d (MIC failure), 5 (auth failure), 6 (key missing) 5; else 7. */
static uint8_t ble_slave_close_stage_46e188(uint8_t reason)
{
    if (reason == 0x3eu)
        return 3u;
    if (reason == 0x3du || reason == 5u || reason == 6u)
        return 5u;
    return 7u;
}
#endif
/* Stock 0x0046E098 (_bleSlaveProcMsg); 2.2.7.14 0x46e748 (functions.tsv lists it from 0x46eb06) */
/* 2.3.0.24 0x472590 (_bleSlaveProcMsg, row FUN_00472088): app events from 0xba up move by one (0xc7/0xcc etc.) */
void audio_ble_adv_message_preprocess(void *raw) {
 uint8_t *m=(uint8_t *)raw;
 uint8_t event=m[2u],emit=0u,dm,app,id;
 const uint8_t *peer;
 uint8_t type;
 switch(event) {
 case 5u:case 13u:case 14u:
  if(DmConnRole(m[0])==1u)dmSlaveAdvStopOnDisconnect(raw);
  break;
 case 9u:case 10u:
#if G2_FW_AT_LEAST(2, 2, 9, 22)
  /* 2.2.9.22 0x472146 */
  if(DmConnRole(m[0])==1u) {
   LOG(4u,G2_FW_SINCE(2, 2, 10, 10, 591u, 474u),0x10000000u,"DM_ROLE_SLAVE ATTC_WRITE_RSP","[ble.Slave]DM_ROLE_SLAVE ATTC_WRITE_RSP");
   if(m[2u]==9u && ble_att_agg_enabled()==0u) {
    if(m[3u]==0u) ble_att_agg_close(1u,(uint8_t)half(m),m[2u],half(m+10u));
    else ble_att_agg_track(1u,(uint8_t)half(m),m[2u],half(m+10u),m[3u]);
   }
  }
#else
  if(DmConnRole(m[0])==1u)LOG(4u,G2_FW_SINCE(2, 2, 7, 14, 0x171u, 0x170u),0x10000000u,
   "DM_ROLE_SLAVE ATTC_WRITE_RSP","[ble.Slave]DM_ROLE_SLAVE ATTC_WRITE_RSP");
#endif
  break;
 case 0x15u:audio_ble_adv_init(raw);break;
 case 0x16u:
  if(DmConnRole(m[0])==1u) {
   put_half(audio_ble_slave_mode_context+0x22u,half(m+14u));
   LOG(3u,G2_FW_SINCE(2, 2, 10, 10, 777u, G2_FW_SINCE(2, 2, 9, 22, 595u, G2_FW_SINCE(2, 2, 7, 14, 0x1acu, 0x193u))),0x0c400000u,"slave Negotiated MTU = %d",
       "[ble.Slave]slave Negotiated MTU = %d",half(audio_ble_slave_mode_context+0x22u));
  }
  break;
 case 0x21u:
  emit=3u;
  LOG(3u,G2_FW_SINCE(2, 2, 10, 10, 715u, G2_FW_SINCE(2, 2, 9, 22, 533u, G2_FW_SINCE(2, 2, 7, 14, 0x191u, 0x183u))),0x0c000000u,"DM_ADV_START_IND","[ble.Slave]DM_ADV_START_IND");
#if G2_FW_AT_LEAST(2, 2, 9, 22)
  /* 2.2.9.22 0x47230c */
  if(m[3u]) {
   LOG(2u,G2_FW_SINCE(2, 2, 10, 10, 720u, 538u),0x08800000u,"[ADV] START failed status=0x%02x advState=%d",
    "[ble.Slave][ADV] START failed status=0x%02x advState=%d",m[3u],audio_ble_subsystem_link_state_200719c8[0x57u]);
   ble_diag_slave_event(1u,m[3u],3u,0u);
  }
  {
   uint8_t slow=audio_ble_subsystem_link_state_200719c8[0x57u]!=0u?1u:0u;
   if(ble_slave_adv_tier_20077315==0u && slow==1u)
    LOG(3u,G2_FW_SINCE(2, 2, 10, 10, 729u, 547u),0x0c000000u,"[ADV] tier fast->slow","[ble.Slave][ADV] tier fast->slow");
   ble_slave_adv_tier_20077315=slow;
  }
  ble_slave_flag_20077316=0u;
  if(ble_slave_flag_20077317) {
   LOG(3u,G2_FW_SINCE(2, 2, 10, 10, 735u, 553u),0x0c000000u,"[ADV] kick pending, stop after start complete",
    "[ble.Slave][ADV] kick pending, stop after start complete");
   AppAdvStop();
  }
#elif G2_FW_AT_LEAST(2, 2, 7, 14)
  if(m[3u])ble_diag_slave_event(1u,m[3u],3u,0u);
#endif
  break;
 case 0x22u:
  emit=4u;
  LOG(3u,G2_FW_SINCE(2, 2, 10, 10, 743u, G2_FW_SINCE(2, 2, 9, 22, 561u, G2_FW_SINCE(2, 2, 7, 14, 0x19au, 0x188u))),0x0c000000u,"DM_ADV_STOP_IND","[ble.Slave]DM_ADV_STOP_IND");
#if G2_FW_AT_LEAST(2, 2, 9, 22)
  /* 2.2.9.22 0x472488 */
  if(m[3u]) {
   LOG(2u,G2_FW_SINCE(2, 2, 10, 10, 748u, 566u),0x08c00000u,"[ADV] STOP failed status=0x%02x advState=%d blockRestart=%d",
    "[ble.Slave][ADV] STOP failed status=0x%02x advState=%d blockRestart=%d",
    m[3u],audio_ble_subsystem_link_state_200719c8[0x57u],audio_ble_slave_adv_stop_flag_20074f8d);
   ble_diag_slave_event(2u,m[3u],1u,audio_ble_slave_adv_stop_flag_20074f8d?1u:0u);
  }
#elif G2_FW_AT_LEAST(2, 2, 7, 14)
  if(m[3u])ble_diag_slave_event(2u,m[3u],1u,audio_ble_slave_adv_stop_flag_20074f8d?1u:0u);
#endif
  if(audio_ble_slave_adv_stop_flag_20074f8d) {
   LOG(3u,G2_FW_SINCE(2, 2, 10, 10, 757u, G2_FW_SINCE(2, 2, 9, 22, 575u, G2_FW_SINCE(2, 2, 7, 14, 0x1a4u, 0x18bu))),0x0c000000u,
    "[Ring Connection] DM_ADV_STOP_IND received, flag was set, will restart after delay",
    "[ble.Slave][Ring Connection] DM_ADV_STOP_IND received, flag was set, will restart after delay");
   audio_ble_slave_adv_stop_flag_20074f8d=0u;
  }
#if G2_FW_AT_LEAST(2, 2, 9, 22)
  if(ble_slave_flag_20077317) {
   dm=audio_ble_dm_adv_state(0u);
   if(dm==0u) ((void (*)(uint32_t))audio_ble_phone_advertising_restart)(0u);
   else LOG(3u,G2_FW_SINCE(2, 2, 10, 10, 769u, 587u),0x0c400000u,"[ADV] kick pending, framework advancing (dmState=%d), defer",
    "[ble.Slave][ADV] kick pending, framework advancing (dmState=%d), defer",dm);
  }
#endif
  break;
#if G2_FW_AT_LEAST(2, 2, 10, 10)
 case 0x20u: /* 2.2.10.10 0x472afa DM_RESET_CMPL_IND: a phone connId the stack no longer knows */
  if(conn_id()!=0u && DmConnInUse(conn_id())==0u) {
   LOG(1u,623u,0x04400000u,"[ZOMBIE] stale SConnId=%d after stack reset, force local cleanup",
    "[ble.Slave][ZOMBIE] stale SConnId=%d after stack reset, force local cleanup",conn_id());
   AppSlaveConnForceClose_4c6db6(conn_id());
   audio_event_loop_remove_delayed(SLAVE_WAIT_SEC_CB);
   audio_ble_enc_timeout_gen_20077286++;
   audio_ble_enc_flag_2007731d=0u;
   audio_ble_enc_close_pending_2007731c=0u;
   audio_event_loop_remove_delayed((void (*)(void))audio_ble_slave_open_watchdog);
   audio_event_loop_remove_delayed((void (*)(void))audio_ble_slave_disconnect_followup);
   audio_event_loop_remove_delayed((void (*)(void))ble_adv_watchdog_post_473f82);
   ble_slave_zombie_reset_472098();
   audio_ble_slave_mode_context[0x20u]=0u;
   audio_ble_slave_link_flags_20074f8c&=0x80u;
   audio_ble_profile_connection_context[0x54u]=0u;
   audio_ble_slave_security_state(0u);
   app_ble_phone_link_flag_clear_4c9cba();
   (void)APP_BleAdvUnsuppress(0u);
   tpl_reset_receive_contexts_004b9984();
   Thread_BleMsgtxQueueClear();
   Thread_BleMsgrxQueueClear();
   if(audio_ble_slave_unpair_flag_20074f8b!=0u) {
    if(audio_ble_dm_conn_cell==0 || word(audio_ble_dm_conn_cell)==0u)
     LOG(1u,665u,0x04000000u,"[ZOMBIE] pending unpair: dbHdl invalid, bond may survive",
      "[ble.Slave][ZOMBIE] pending unpair: dbHdl invalid, bond may survive");
    else {
     peer=audio_ble_dm_conn_peer_address((const uint8_t *)(uintptr_t)word(audio_ble_dm_conn_cell));
     type=audio_ble_dm_conn_address_type((const uint8_t *)(uintptr_t)word(audio_ble_dm_conn_cell));
     if(peer==0)
      LOG(1u,662u,0x04000000u,"[ZOMBIE] pending unpair: peer addr unavailable, bond may survive",
       "[ble.Slave][ZOMBIE] pending unpair: peer addr unavailable, bond may survive");
     else if(audio_ble_remove_pair(type,peer)!=0u)
      LOG(3u,657u,0x0c000000u,"[ZOMBIE] pending unpair consumed, bond cleared",
       "[ble.Slave][ZOMBIE] pending unpair consumed, bond cleared");
     else
      phone_unpair_retry_arm_4720bc(type,peer);
    }
    audio_ble_slave_unpair_flag_20074f8b=0u;
    audio_ble_enc_state_2007731a=0u;
    ble_slave_storm_tick_200765a8=0u;
    audio_ble_enc_state_2007731b=0u;
    ble_slave_backoff_ms_200765ac=0u;
    (void)APP_BleAdvUnsuppress(6u);
    audio_event_loop_remove_delayed((void (*)(void))APP_BleEncStormBackoffExpiry);
    audio_event_loop_remove_delayed((void (*)(void))ble_slave_backoff_stop_post_475100);
   }
  }
  break;
#endif
 case 0x27u:
#if G2_FW_AT_LEAST(2, 2, 9, 22)
  /* 2.2.9.22 0x47268c */
  if(DmConnRole(m[0])==1u) {
   uint8_t bonded;
   audio_ble_slave_unpair_flag_20074f8b=0u; /* 922 0x20077312 */
   ble_slave_flag_20077317=0u;
   ble_slave_flag_20077316=0u;
   audio_event_loop_remove_delayed((void (*)(void))ble_slave_post_evt_bd_474518);
   (void)APP_BleAdvSuppress(0u,0u);
   audio_ble_slave_mode_context[0x20u]=0u;
   ble_diag_connect_start(1u,audio_ble_pair_count(0u)?1u:0u);
   ble_diag_link_open(1u);
#if G2_FW_AT_LEAST(2, 2, 10, 10)
   ble_diag_link_peer_set(1u,0u,m+10u);
#endif
   ble_diag_conn_params_set(1u,half(m+16u),half(m+18u),half(m+20u));
   appSlaveConnOpen(raw);
#if G2_FW_AT_LEAST(2, 2, 10, 10)
   app_ble_phone_link_flag_clear_4c9cba();
#endif
   audio_ble_slave_request_mtu(raw);
   audio_event_loop_remove_delayed(SLAVE_WAIT_SEC_CB);
   audio_ble_enc_timeout_gen_20077286++;
   audio_ble_enc_grace_20077318=0u;
#if G2_FW_AT_LEAST(2, 2, 10, 10)
   ble_slave_storm_guard_20077393=0u;
#endif
   audio_ble_enc_flag_2007731d=0u;
   if(audio_uart_command_pending()==0u)
    audio_event_loop_push_delayed(SLAVE_WAIT_SEC_CB,audio_ble_enc_timeout_gen_20077286,30000u);
   peer=DmConnPeerAddr(m[0]);
   if(peer) {
    __aeabi_memcpy(audio_ble_enc_peer_200762f0,peer,6u);
    audio_ble_enc_bonded_20077319=
     audio_ble_pair_record_find_47ad74(DmConnPeerAddrType(m[0]),peer)!=0?1u:0u;
   } else {
    __aeabi_memset(audio_ble_enc_peer_200762f0,6u,0);
    audio_ble_enc_bonded_20077319=0u;
   }
   /* _bleSlaveSyncConnectEvt, 922 0x474b1c */
   audio_event_loop_remove_delayed((void (*)(void))audio_ble_slave_open_watchdog);
   audio_event_loop_push_delayed((void (*)(void))audio_ble_slave_open_watchdog,1u,3000u);
   LOG(3u,G2_FW_SINCE(2, 2, 10, 10, 837u, 646u),0x0c400000u,"DM_CONN_OPEN_IND connect connId = %d",
    "[ble.Slave]DM_CONN_OPEN_IND connect connId = %d",half(m));
   peer=audio_ble_enc_peer_200762f0;
   bonded=audio_ble_enc_bonded_20077319!=0u?1u:0u;
   LOG(4u,G2_FW_SINCE(2, 2, 10, 10, 846u, 655u),0x12400000u,"[CONN] connId=%d peer=%02X:%02X:%02X:%02X:%02X:%02X type=%d bonded=%d",
    "[ble.Slave][CONN] connId=%d peer=%02X:%02X:%02X:%02X:%02X:%02X type=%d bonded=%d",
    half(m),peer[5],peer[4],peer[3],peer[2],peer[1],peer[0],DmConnPeerAddrType(m[0]),bonded);
   id=audio_ble_pair_count(0u);
   LOG(3u,G2_FW_SINCE(2, 2, 10, 10, 855u, 664u),0x0c400000u,"Current paired devices: Slaves=%d",
    "[ble.Slave]Current paired devices: Slaves=%d",id);
   DmConnReadRssi(m[0]);
   audio_event_loop_remove_delayed((void (*)(void))ble_adv_watchdog_post_473f82);
   audio_event_loop_push_delayed((void (*)(void))ble_adv_watchdog_post_473f82,0u,5000u);
#if G2_FW_AT_LEAST(2, 2, 10, 10)
   ble_slave_zombie_reset_472098();
#endif
  }
  break;
#else
  if(DmConnRole(m[0])==1u) {
   audio_ble_slave_unpair_flag_20074f8b=0u;
   audio_ble_slave_mode_context[0x20u]=0u;
#if G2_FW_AT_LEAST(2, 2, 7, 14)
   ble_diag_connect_start(1u,audio_ble_pair_count(0u)?1u:0u);
   ble_diag_link_open(1u);
   ble_diag_conn_params_set(1u,half(m+16u),half(m+18u),half(m+20u));
#endif
   appSlaveConnOpen(raw);
   audio_ble_slave_request_mtu(raw);
   audio_event_loop_remove_delayed(SLAVE_WAIT_SEC_CB);
   if(audio_uart_command_pending()==0u)
    audio_event_loop_push_delayed(SLAVE_WAIT_SEC_CB,0u,30000u);
   audio_event_loop_remove_delayed((void (*)(void))audio_ble_slave_open_watchdog);
   audio_event_loop_push_delayed((void (*)(void))audio_ble_slave_open_watchdog,1u,3000u);
   LOG(3u,G2_FW_SINCE(2, 2, 7, 14, 0x1cau, 0x1a2u),0x0c400000u,"DM_CONN_OPEN_IND connect connId = %d",
    "[ble.Slave]DM_CONN_OPEN_IND connect connId = %d",half(m));
   id=audio_ble_pair_count(0u);
   LOG(3u,G2_FW_SINCE(2, 2, 7, 14, 0x1d3u, 0x1abu),0x0c400000u,"Current paired devices: Slaves=%d",
    "[ble.Slave]Current paired devices: Slaves=%d",id);
  }
  break;
#endif
 case 0x28u:
#if G2_FW_AT_LEAST(2, 2, 9, 22)
  /* 2.2.9.22 0x472a04 */
  if(DmConnRole(m[0])==1u) {
   uint8_t was_close,stage;
   uint32_t params;
   audio_event_loop_remove_delayed(SLAVE_WAIT_SEC_CB);
   audio_ble_enc_timeout_gen_20077286++;
   audio_ble_enc_flag_2007731d=0u;
   was_close=audio_ble_enc_close_pending_2007731c;
#if G2_FW_AT_LEAST(2, 2, 10, 10)
   audio_ble_enc_close_pending_2007731c=0u;
#else
   if(audio_ble_enc_close_pending_2007731c!=0u) {
    audio_ble_enc_close_pending_2007731c=0u;
   } else {
    audio_ble_enc_state_2007731a=0u;
    __aeabi_memset(audio_ble_enc_addr_200762f8,6u,0);
   }
#endif
   /* _bleSlaveSyncConnectEvt, 922 0x474b1c */
   audio_event_loop_remove_delayed((void (*)(void))audio_ble_slave_open_watchdog);
   audio_ble_slave_mode_context[0x20u]=0u;
   audio_ble_slave_link_flags_20074f8c&=0x80u; /* 922 0x20077313 */
   LOG(3u,G2_FW_SINCE(2, 2, 10, 10, 900u, 712u),0x0c800000u,
    ">>> DM_ROLE_SLAVE disconnect connId = %d, Connection closed reason 0x%x <<<",
    "[ble.Slave]>>> DM_ROLE_SLAVE disconnect connId = %d, Connection closed reason 0x%x <<<",
    conn_id(),m[8u]);
   params=ble_diag_conn_params_get(1u);
   if(audio_ble_slave_unpair_flag_20074f8b!=0u) stage=4u;
   else if(was_close!=0u) stage=5u;
   else stage=ble_slave_close_stage_46e188(m[8u]);
   ble_diag_link_close(1u,m[8u],stage,params);
   audio_event_loop_remove_delayed((void (*)(void))audio_ble_slave_disconnect_followup);
   audio_event_loop_remove_delayed((void (*)(void))ble_adv_watchdog_post_473f82);
#if G2_FW_AT_LEAST(2, 2, 10, 10)
   ble_slave_zombie_reset_472098();
#endif
   audio_ble_slave_security_state(0u);
   audio_ble_profile_connection_context[0x54u]=0u;
#if G2_FW_AT_LEAST(2, 2, 10, 10)
   app_ble_phone_link_flag_clear_4c9cba();
#endif
   (void)APP_BleAdvUnsuppress(0u);
   tpl_reset_receive_contexts_004b9984();
   Thread_BleMsgtxQueueClear();
   Thread_BleMsgrxQueueClear();
   if(audio_ble_slave_unpair_flag_20074f8b!=0u) {
    peer=audio_ble_dm_conn_peer_address((const uint8_t *)(uintptr_t)word(audio_ble_dm_conn_cell));
    type=audio_ble_dm_conn_address_type((const uint8_t *)(uintptr_t)word(audio_ble_dm_conn_cell));
#if G2_FW_AT_LEAST(2, 2, 10, 10)
    if(peer!=0 && audio_ble_remove_pair(type,peer)==0u) phone_unpair_retry_arm_4720bc(type,peer);
#else
    audio_ble_remove_pair(type,peer);
#endif
    audio_ble_slave_unpair_flag_20074f8b=0u;
    LOG(3u,G2_FW_SINCE(2, 2, 10, 10, 942u, 745u),0x0dc00000u,
     "slave unpair, addrType = %d,  peerAddr = %02X:%02X:%02X:%02X:%02X:%02X",
     "[ble.Slave]slave unpair, addrType = %d,  peerAddr = %02X:%02X:%02X:%02X:%02X:%02X",
     type,peer[5],peer[4],peer[3],peer[2],peer[1],peer[0]);
    ble_slave_flag_20077316=0u;
#if G2_FW_AT_LEAST(2, 2, 10, 10)
    audio_ble_enc_state_2007731a=0u;
    ble_slave_storm_tick_200765a8=0u;
    audio_ble_enc_state_2007731b=0u;
    ble_slave_backoff_ms_200765ac=0u;
    (void)APP_BleAdvUnsuppress(6u);
    audio_event_loop_remove_delayed((void (*)(void))APP_BleEncStormBackoffExpiry);
    audio_event_loop_remove_delayed((void (*)(void))ble_slave_backoff_stop_post_475100);
#endif
    retry_adv(5000u);
   } else {
    audio_ble_slave_unpair_flag_20074f8b=0u;
    ble_slave_flag_20077316=0u;
    audio_event_loop_remove_delayed(audio_ble_phone_advertising_restart);
    if(audio_ble_enc_state_2007731b!=0u) {
     audio_ble_enc_state_2007731b=0u;
#if G2_FW_AT_LEAST(2, 2, 10, 10)
     /* 2.2.10.10: hold the ADV off for the backoff (+10 s suppress margin), stop it 500 ms in, and
      * restart through APP_BleEncStormBackoffExpiry; both posts carry gen | 0x100. */
     ble_slave_backoff_gen_20077395++;
     (void)APP_BleAdvSuppress(6u,ble_slave_backoff_ms_200765ac+10000u);
     audio_event_loop_push_delayed((void (*)(void))ble_slave_backoff_stop_post_475100,
      ble_slave_backoff_gen_20077395|0x100u,500u);
     audio_event_loop_push_delayed((void (*)(void))APP_BleEncStormBackoffExpiry,
      ble_slave_backoff_gen_20077395|0x100u,ble_slave_backoff_ms_200765ac);
     LOG(2u,982u,0x08800000u,"DM_ROLE_SLAVE disconnect, enc-storm backoff adv restart %ums (gen=%u)",
      "[ble.Slave]DM_ROLE_SLAVE disconnect, enc-storm backoff adv restart %ums (gen=%u)",
      ble_slave_backoff_ms_200765ac,ble_slave_backoff_gen_20077395);
#else
     audio_event_loop_push_delayed(audio_ble_phone_advertising_restart,0u,30000u);
     LOG(2u,760u,0x08400000u,"DM_ROLE_SLAVE disconnect, enc-storm backoff adv restart %dms",
      "[ble.Slave]DM_ROLE_SLAVE disconnect, enc-storm backoff adv restart %dms",30000);
#endif
    } else {
     audio_event_loop_push_delayed(audio_ble_phone_advertising_restart,0u,1000u);
     LOG(3u,G2_FW_SINCE(2, 2, 10, 10, 985u, 763u),0x0c400000u,
      "DM_ROLE_SLAVE disconnect start adv after 1s _g_unpairGlassesFlag = %d",
      "[ble.Slave]DM_ROLE_SLAVE disconnect start adv after 1s _g_unpairGlassesFlag = %d",
      audio_ble_slave_unpair_flag_20074f8b);
    }
   }
  }
  break;
#else
  if(DmConnRole(m[0])==1u) {
   audio_event_loop_remove_delayed(SLAVE_WAIT_SEC_CB);
   audio_event_loop_remove_delayed((void (*)(void))audio_ble_slave_open_watchdog);
   audio_ble_slave_mode_context[0x20u]=0u;
   audio_ble_slave_link_flags_20074f8c&=0x80u;
   LOG(3u,G2_FW_SINCE(2, 2, 7, 14, 0x1e8u, 0x1c0u),0x0c800000u,
    ">>> DM_ROLE_SLAVE disconnect connId = %d, Connection closed reason 0x%x <<<",
    "[ble.Slave]>>> DM_ROLE_SLAVE disconnect connId = %d, Connection closed reason 0x%x <<<",
    conn_id(),m[8u]);
#if G2_FW_AT_LEAST(2, 2, 7, 14)
   {
    uint32_t params=ble_diag_conn_params_get(1u);
    uint8_t stage=audio_ble_slave_unpair_flag_20074f8b?4u:ble_slave_close_stage_46e188(m[8u]);
    ble_diag_link_close(1u,m[8u],stage,params);
   }
#endif
   audio_event_loop_remove_delayed((void (*)(void))audio_ble_slave_disconnect_followup);
   audio_ble_slave_security_state(0u);
   audio_ble_profile_connection_context[0x54u]=0u;
   tpl_reset_receive_contexts_004b9984();
   Thread_BleMsgtxQueueClear();
   Thread_BleMsgrxQueueClear();
   if(audio_ble_slave_unpair_flag_20074f8b==0u) {
    audio_ble_slave_unpair_flag_20074f8b=0u;
    retry_adv(1000u);
    LOG(3u,G2_FW_SINCE(2, 2, 7, 14, 0x208u, 0x1d7u),0x0c400000u,
     "DM_ROLE_SLAVE disconnect start adv after 1s _g_unpairGlassesFlag = %d",
     "[ble.Slave]DM_ROLE_SLAVE disconnect start adv after 1s _g_unpairGlassesFlag = %d",
     audio_ble_slave_unpair_flag_20074f8b);
   } else {
    peer=audio_ble_dm_conn_peer_address((const uint8_t *)(uintptr_t)word(audio_ble_dm_conn_cell));
    type=audio_ble_dm_conn_address_type((const uint8_t *)(uintptr_t)word(audio_ble_dm_conn_cell));
    audio_ble_remove_pair(type,peer);
    audio_ble_slave_unpair_flag_20074f8b=0u;
    LOG(3u,G2_FW_SINCE(2, 2, 7, 14, 0x1feu, 0x1cdu),0x0dc00000u,
     "slave unpair, addrType = %d,  peerAddr = %02X:%02X:%02X:%02X:%02X:%02X",
     "[ble.Slave]slave unpair, addrType = %d,  peerAddr = %02X:%02X:%02X:%02X:%02X:%02X",
     type,peer[5],peer[4],peer[3],peer[2],peer[1],peer[0]);
    retry_adv(5000u);
   }
  }
  break;
#endif
 case 0x37u:
  LOG(4u,G2_FW_SINCE(2, 2, 10, 10, 866u, G2_FW_SINCE(2, 2, 9, 22, 674u, G2_FW_SINCE(2, 2, 7, 14, 0x1d8u, 0x1b0u))),0x10000000u,"DM_PRIV_RESOLVED_ADDR_IND",
   "[ble.Slave]DM_PRIV_RESOLVED_ADDR_IND");
  put_word(audio_ble_slave_mode_context+4u,word(audio_ble_dm_conn_cell));
  LOG(3u,G2_FW_SINCE(2, 2, 10, 10, 869u, G2_FW_SINCE(2, 2, 9, 22, 677u, G2_FW_SINCE(2, 2, 7, 14, 0x1dbu, 0x1b3u))),0x0c400000u,"Current paired devices dbHdl = %p",
   "[ble.Slave]Current paired devices dbHdl = %p",(void *)(uintptr_t)word(audio_ble_slave_mode_context+4u));
#if G2_FW_AT_LEAST(2, 2, 9, 22)
  /* 2.2.9.22 0x472934: a resolved bonded peer counts as bonded for the encryption grace. */
  if(word(audio_ble_dm_conn_cell)!=0u) {
   peer=audio_ble_dm_conn_peer_address((const uint8_t *)(uintptr_t)word(audio_ble_dm_conn_cell));
   if(peer) {
    __aeabi_memcpy(audio_ble_enc_peer_200762f0,peer,6u);
    audio_ble_enc_bonded_20077319=1u;
   }
  }
#endif
  break;
#if G2_FW_AT_LEAST(2, 2, 9, 22)
 case 0x39u: /* 2.2.9.22 0x472cd6 DM_CONN_READ_RSSI_IND */
  if(DmConnRole(m[0])==1u) {
#if G2_FW_AT_LEAST(2, 2, 10, 10)
   if(m[3u]==0u) {
    /* 2.2.10.10 [ZOMBIE]: 30 identical RSSI polls (127 = unknown resets) mean the controller kept a
     * dead phone link; close it and confirm within 5 s (event 0xcb). */
    int8_t rssi=(int8_t)m[8u];
    ble_diag_rssi_sample(1u,rssi);
    LOG(4u,997u,0x10400000u,"Slave connected to phone RSSI: %d dBm",
     "[ble.Slave]Slave connected to phone RSSI: %d dBm",(int32_t)rssi);
    if(rssi==127)
     ble_slave_zombie_rssi_cnt_200772f0=0u;
    else if(ble_slave_zombie_rssi_cnt_200772f0!=0u && rssi==ble_slave_zombie_rssi_2007739a) {
     if(ble_slave_zombie_rssi_cnt_200772f0!=0xffffu) ble_slave_zombie_rssi_cnt_200772f0++;
    } else {
     ble_slave_zombie_rssi_2007739a=rssi;
     ble_slave_zombie_rssi_cnt_200772f0=1u;
    }
    if(ble_slave_zombie_closing_2007739b==0u && (int32_t)ble_slave_zombie_rssi_cnt_200772f0>=30) {
     LOG(1u,1016u,0x04800000u,"[ZOMBIE] phone link frozen: rssi=%d x%u polls, force close",
      "[ble.Slave][ZOMBIE] phone link frozen: rssi=%d x%u polls, force close",(int32_t)rssi,ble_slave_zombie_rssi_cnt_200772f0);
     ble_diag_gatt_stall(1u);
     ble_slave_zombie_closing_2007739b=1u;
     ble_slave_zombie_retry_2007739c=1u;
     ble_slave_zombie_gen_200772f2=audio_ble_enc_timeout_gen_20077286;
     AppConnClose(conn_id());
     audio_event_loop_remove_delayed((void (*)(void))ble_slave_zombie_check_post_47517c);
     audio_event_loop_push_delayed((void (*)(void))ble_slave_zombie_check_post_47517c,0u,5000u);
    }
   } else {
    LOG(2u,1028u,0x08400000u,"slave read RSSI fail, status: 0x%02X",
     "[ble.Slave]slave read RSSI fail, status: 0x%02X",m[3u]);
    ble_slave_zombie_rssi_cnt_200772f0=0u;
   }
#else
   if(m[3u]==0u) {
    ble_diag_rssi_sample(1u,(int8_t)m[8u]);
    LOG(4u,774u,0x10400000u,"Slave connected to phone RSSI: %d dBm",
     "[ble.Slave]Slave connected to phone RSSI: %d dBm",(int32_t)(int8_t)m[8u]);
   } else
    LOG(2u,776u,0x08400000u,"slave read RSSI fail, status: 0x%02X",
     "[ble.Slave]slave read RSSI fail, status: 0x%02X",m[3u]);
#endif
  }
  break;
 case G2_FW_SINCE(2, 3, 0, 24, 0xc7u, 0xc6u): /* 2.2.9.22 0x472d84: periodic RSSI poll while the phone link is up */
  if(conn_id()!=0u && DmConnRole(conn_id())==1u) {
   DmConnReadRssi(conn_id());
   audio_event_loop_remove_delayed((void (*)(void))ble_adv_watchdog_post_473f82);
   audio_event_loop_push_delayed((void (*)(void))ble_adv_watchdog_post_473f82,0u,10000u);
  }
  break;
#endif
#if G2_FW_AT_LEAST(2, 2, 10, 10)
 case G2_FW_SINCE(2, 3, 0, 24, 0xccu, 0xcbu): /* 2.2.10.10 0x473b30: [ZOMBIE] no CLOSE_IND within the confirm window */
  if(ble_slave_zombie_closing_2007739b==0u || conn_id()==0u ||
     ble_slave_zombie_gen_200772f2!=audio_ble_enc_timeout_gen_20077286) break;
  if(ble_slave_zombie_retry_2007739c<2u) {
   ble_slave_zombie_retry_2007739c++;
   LOG(2u,1057u,0x08400000u,"[ZOMBIE] close retry %u (no CLOSE_IND within confirm window)",
    "[ble.Slave][ZOMBIE] close retry %u (no CLOSE_IND within confirm window)",ble_slave_zombie_retry_2007739c);
   AppConnClose(conn_id());
   audio_event_loop_push_delayed((void (*)(void))ble_slave_zombie_check_post_47517c,0u,5000u);
  } else {
   LOG(1u,1068u,0x04000000u,"[ZOMBIE] close ignored by controller, escalate recovery",
    "[ble.Slave][ZOMBIE] close ignored by controller, escalate recovery");
   (void)APP_BleAdvSuppress(5u,15000u);
   app_ble_hw_error_reset_4b8224();
   audio_event_loop_push_delayed((void (*)(void))ble_slave_zombie_check_post_47517c,0u,10000u);
  }
  break;
#endif
 case 0x47u:
  emit=0x15u;
#if G2_FW_AT_LEAST(2, 2, 9, 22)
  /* 2.2.9.22 0x4721dc */
  if(m[3u]) {
   LOG(2u,G2_FW_SINCE(2, 2, 10, 10, 694u, 512u),0x08800000u,"[ADV] SET_START failed status=0x%02x advState=%d",
    "[ble.Slave][ADV] SET_START failed status=0x%02x advState=%d",m[3u],audio_ble_subsystem_link_state_200719c8[0x57u]);
   ble_diag_slave_event(3u,m[3u],3u,0u);
  }
#elif G2_FW_AT_LEAST(2, 2, 7, 14)
  if(m[3u])ble_diag_slave_event(3u,m[3u],3u,0u);
#endif
  break;
 case 0x48u:
  emit=0x16u;
  LOG(3u,G2_FW_SINCE(2, 2, 10, 10, 702u, G2_FW_SINCE(2, 2, 9, 22, 520u, G2_FW_SINCE(2, 2, 7, 14, 0x187u, 0x17eu))),0x0c000000u,"DM_ADV_SET_STOP_IND","[ble.Slave]DM_ADV_SET_STOP_IND");
#if G2_FW_AT_LEAST(2, 2, 9, 22)
  /* 2.2.9.22 0x472252 */
  if(m[3u]) {
   LOG(2u,G2_FW_SINCE(2, 2, 10, 10, 706u, 524u),0x08800000u,"[ADV] SET_STOP failed status=0x%02x advState=%d",
    "[ble.Slave][ADV] SET_STOP failed status=0x%02x advState=%d",m[3u],audio_ble_subsystem_link_state_200719c8[0x57u]);
   ble_diag_slave_event(2u,m[3u],1u,0u);
  }
#elif G2_FW_AT_LEAST(2, 2, 7, 14)
  if(m[3u])ble_diag_slave_event(2u,m[3u],1u,0u);
#endif
  break;
 case 0xadu:
  LOG(4u,G2_FW_SINCE(2, 2, 10, 10, 1352u, G2_FW_SINCE(2, 2, 9, 22, 1027u, G2_FW_SINCE(2, 2, 7, 14, 0x24eu, 0x218u))),0x10000000u,"EVEN_SLAVE_DISCONNECT_EVT",
   "[ble.Slave]EVEN_SLAVE_DISCONNECT_EVT");
  if(!audio_ble_profile_connection_context || !conn_id())
   LOG(2u,G2_FW_SINCE(2, 2, 10, 10, 1354u, G2_FW_SINCE(2, 2, 9, 22, 1029u, G2_FW_SINCE(2, 2, 7, 14, 0x250u, 0x21au))),0x08000000u,"EVEN_SLAVE_DISCONNECT_EVT: connId is 0, return",
    "[ble.Slave]EVEN_SLAVE_DISCONNECT_EVT: connId is 0, return");
  else audio_ble_slave_disconnect_event(conn_id());
  break;
 case 0xb5u:
  if(!audio_ble_profile_connection_context || !conn_id())
   LOG(2u,G2_FW_SINCE(2, 2, 10, 10, 1338u, G2_FW_SINCE(2, 2, 9, 22, 1013u, G2_FW_SINCE(2, 2, 7, 14, 0x240u, 0x20au))),0x08000000u,"EVEN_SLAVE_SECURITY_REQUEST_EVT: connId is 0, return",
    "[ble.Slave]EVEN_SLAVE_SECURITY_REQUEST_EVT: connId is 0, return");
  else {
   id=m[8u];
   LOG(4u,G2_FW_SINCE(2, 2, 10, 10, 1342u, G2_FW_SINCE(2, 2, 9, 22, 1017u, G2_FW_SINCE(2, 2, 7, 14, 0x244u, 0x20eu))),0x10400000u,"EVEN_SLAVE_SECURITY_REQUEST_EVT state = %d",
    "[ble.Slave]EVEN_SLAVE_SECURITY_REQUEST_EVT state = %d",id);
   if(id) {audio_ble_slave_security_request(conn_id());audio_ble_slave_security_state(1u);}
  }
  break;
#if G2_FW_AT_LEAST(2, 2, 9, 22)
 case 0xb6u: /* 2.2.9.22 0x472dc4 EVEN_SLAVE_ADV_AGAIN_EVT */
  app=audio_ble_app_adv_state();dm=audio_ble_dm_adv_state(0u);
  audio_ble_slave_unpair_flag_20074f8b=0u;
  LOG(3u,G2_FW_SINCE(2, 2, 10, 10, 1081u, 798u),0x0c800000u,"EVEN_SLAVE_ADV_AGAIN_EVT, AppState=%d, DmState=%d",
   "[ble.Slave]EVEN_SLAVE_ADV_AGAIN_EVT, AppState=%d, DmState=%d",app,dm);
  if(conn_id()!=0u) {
   LOG(4u,G2_FW_SINCE(2, 2, 10, 10, 1086u, 803u),0x10000000u,"[ADV] restart dropped (phone connected)","[ble.Slave][ADV] restart dropped (phone connected)");
   break;
  }
#if G2_FW_AT_LEAST(2, 2, 10, 10)
  if(half(m)!=0xffu) {
   if(g2_ble_adv_suppress[6].active==0u || half(m)!=(ble_slave_backoff_gen_20077395|0x100u)) {
    LOG(4u,1096u,0x10400000u,"[ADV] backoff restart dropped (stale, param=0x%x)",
     "[ble.Slave][ADV] backoff restart dropped (stale, param=0x%x)",half(m));
    break;
   }
   (void)APP_BleAdvUnsuppress(6u);
   LOG(3u,1100u,0x0c400000u,"[ADV] enc-storm backoff expired (gen=%u), restart",
    "[ble.Slave][ADV] enc-storm backoff expired (gen=%u), restart",ble_slave_backoff_gen_20077395);
  } else if(g2_ble_adv_suppress[6].active!=0u) {
   LOG(4u,1104u,0x10000000u,"[ADV] restart dropped (enc-storm backoff)",
    "[ble.Slave][ADV] restart dropped (enc-storm backoff)");
   break;
  }
#endif
  if(g2_ble_adv_suppress[1].active || g2_ble_adv_suppress[5].active || g2_ble_adv_suppress[4].active) {
   LOG(3u,G2_FW_SINCE(2, 2, 10, 10, 1110u, 809u),0x0c000000u,"[ADV] restart dropped (suppressed)","[ble.Slave][ADV] restart dropped (suppressed)");
   break;
  }
  audio_ble_slave_adv_stop_flag_20074f8d=0u;
  if(dm==0u) {
   ble_diag_slave_event(4u,0u,3u,5u);
   if(audio_ble_subsystem_link_state_200719c8[0x57u]==0u ||
      audio_ble_subsystem_link_state_200719c8[0x57u]>2u) {
    audio_ble_subsystem_link_state_200719c8[0x57u]=0u;
    LOG(3u,G2_FW_SINCE(2, 2, 10, 10, 1127u, 826u),0x0c000000u,"[Auto Restart] Reset advState to APP_ADV_STATE1",
     "[ble.Slave][Auto Restart] Reset advState to APP_ADV_STATE1");
   }
   audio_ble_app_adv_set_state(1u);AppSetAdvType(0u);
   ble_slave_adv_tier_20077315=0u;
   ble_slave_flag_20077317=0u;
   (void)APP_BleAdvUnsuppress(3u);
   AppAdvStart(1u);
   ble_slave_adv_confirm_arm_4719d6();
   LOG(3u,G2_FW_SINCE(2, 2, 10, 10, 1136u, 835u),0x0c000000u,"[Auto Restart] Stack did not auto restart, manually starting advertising",
    "[ble.Slave][Auto Restart] Stack did not auto restart, manually starting advertising");
  } else if(dm==5u) {
   LOG(2u,G2_FW_SINCE(2, 2, 10, 10, 1138u, 837u),0x08400000u,"[Auto Restart] DM state is STOPPING (%d), will restart after stop complete",
    "[ble.Slave][Auto Restart] DM state is STOPPING (%d), will restart after stop complete",dm);
   retry_adv(200u);
  } else if(dm==1u || dm==3u) {
   if(ble_slave_flag_20077317 && dm==1u) {
    LOG(3u,G2_FW_SINCE(2, 2, 10, 10, 1144u, 843u),0x0c000000u,"[Auto Restart] kick pending, stop current tier first",
     "[ble.Slave][Auto Restart] kick pending, stop current tier first");
    AppAdvStop();
   } else if(ble_slave_flag_20077317) {
    LOG(3u,G2_FW_SINCE(2, 2, 10, 10, 1148u, 847u),0x0c000000u,"[Auto Restart] kick pending, wait start complete",
     "[ble.Slave][Auto Restart] kick pending, wait start complete");
   } else
    LOG(3u,G2_FW_SINCE(2, 2, 10, 10, 1150u, 849u),0x0c400000u,"[Auto Restart] Stack already restarted advertising (dmState=%d), skip manual start",
     "[ble.Slave][Auto Restart] Stack already restarted advertising (dmState=%d), skip manual start",dm);
  } else {
   LOG(2u,G2_FW_SINCE(2, 2, 10, 10, 1154u, 853u),0x08400000u,"[Auto Restart] Unknown DM state (%d), delay retry",
    "[ble.Slave][Auto Restart] Unknown DM state (%d), delay retry",dm);
   retry_adv(200u);
  }
  break;
 case 0xb7u: /* 2.2.9.22 0x473216 */
#if G2_FW_AT_LEAST(2, 2, 10, 10)
  /* 2.2.10.10 0x4741ce: a gen | 0x100 param is the enc-storm backoff stop, retried every 200 ms
   * until the DM adv state is idle. */
  if(half(m)!=0xffu) {
   if(g2_ble_adv_suppress[6].active==0u || half(m)!=(ble_slave_backoff_gen_20077395|0x100u)) {
    LOG(4u,1168u,0x10400000u,"[ADV] backoff stop dropped (stale, param=0x%x)",
     "[ble.Slave][ADV] backoff stop dropped (stale, param=0x%x)",half(m));
    break;
   }
   dm=audio_ble_dm_adv_state(0u);
   if(dm==1u) {
    LOG(3u,1173u,0x0c400000u,"[ADV] backoff stop adv (gen=%u)",
     "[ble.Slave][ADV] backoff stop adv (gen=%u)",ble_slave_backoff_gen_20077395);
    AppAdvStop();
   }
   if(dm!=0u)
    audio_event_loop_push_delayed((void (*)(void))ble_slave_backoff_stop_post_475100,half(m),200u);
   break;
  }
#endif
  app=audio_ble_app_adv_state();
  LOG(3u,G2_FW_SINCE(2, 2, 10, 10, 1187u, 862u),0x0c400000u,"EVEN_SLAVE_ADV_STOP_EVT, IsAdvertising %d",
   "[ble.Slave]EVEN_SLAVE_ADV_STOP_EVT, IsAdvertising %d",app);
  ble_slave_flag_20077317=0u;
  if(app) {
   LOG(4u,G2_FW_SINCE(2, 2, 10, 10, 1190u, 865u),0x10000000u,"AppAdvStop","[ble.Slave]AppAdvStop");
   AppAdvStop();
  }
  break;
 case G2_FW_SINCE(2, 3, 0, 24, 0xbdu, 0xbcu): /* 2.2.9.22 0x4732c4: ADV kick to the fast tier, param = reason */
 {
  static const char *const reason_name[4]={"wear","box","key","internal"}; /* ROM 0x7ae754 */
  uint8_t r=(uint8_t)half(m);
  const char *reason=r<4u?reason_name[r]:"unknown";
  uint32_t now;
  if(conn_id()!=0u) {
   LOG(4u,G2_FW_SINCE(2, 2, 10, 10, 1201u, 876u),0x10400000u,"[ADV] kick ignored (phone connected), reason=%s",
    "[ble.Slave][ADV] kick ignored (phone connected), reason=%s",reason);
   break;
  }
  if(audio_uart_command_pending()==1u) break; /* productModeGet 0x4bd014 */
  now=osKernelGetTickCount();
  if(ble_slave_kick_tick_20076560!=0u && now-ble_slave_kick_tick_20076560<500u) {
   LOG(4u,G2_FW_SINCE(2, 2, 10, 10, 1209u, 884u),0x10400000u,"[ADV] kick debounced, reason=%s","[ble.Slave][ADV] kick debounced, reason=%s",reason);
   break;
  }
  dm=audio_ble_dm_adv_state(0u);
#if G2_FW_AT_LEAST(2, 2, 10, 10)
  if(g2_ble_adv_suppress[6].active!=0u) {
   LOG(3u,1215u,0x0c400000u,"[ADV] kick breaks enc-storm backoff, reason=%s",
    "[ble.Slave][ADV] kick breaks enc-storm backoff, reason=%s",reason);
   ble_slave_kick_tick_20076560=now;
   (void)APP_BleAdvUnsuppress(6u);
   audio_event_loop_remove_delayed((void (*)(void))APP_BleEncStormBackoffExpiry);
   audio_event_loop_remove_delayed((void (*)(void))ble_slave_backoff_stop_post_475100);
   retry_adv(100u);
   break;
  }
#endif
  if((uint8_t)(dm|audio_ble_app_adv_state())==0u && ble_slave_flag_20077317==0u) {
   LOG(4u,G2_FW_SINCE(2, 2, 10, 10, 1226u, 890u),0x10400000u,"[ADV] kick ignored (not advertising), reason=%s",
    "[ble.Slave][ADV] kick ignored (not advertising), reason=%s",reason);
   break;
  }
  ble_slave_kick_tick_20076560=now;
  LOG(3u,G2_FW_SINCE(2, 2, 10, 10, 1230u, 894u),0x0cc00000u,"[ADV] kick->fast reason=%s (dmState=%d, tier=%d)",
   "[ble.Slave][ADV] kick->fast reason=%s (dmState=%d, tier=%d)",reason,dm,ble_slave_adv_tier_20077315);
  ble_slave_flag_20077316=0u;
  audio_event_loop_remove_delayed((void (*)(void))ble_slave_post_evt_bd_474518);
  ble_slave_adv_confirm_gen_20077284++;
  if(dm==1u) {
   ble_slave_flag_20077317=1u;
   AppAdvStop();
   retry_adv(2000u);
  } else if(dm==3u || dm==5u) {
   ble_slave_flag_20077317=1u;
  } else
   ((void (*)(uint32_t))audio_ble_phone_advertising_restart)(0u);
  break;
 }
 case G2_FW_SINCE(2, 3, 0, 24, 0xbfu, 0xbeu): /* 2.2.9.22 0x473766: ADV watchdog timer tick, re-armed every 10 s */
  APP_BleAdvWatchdogCheck();
#if G2_FW_AT_LEAST(2, 2, 10, 10)
  phone_unpair_retry_tick_47219e();
#endif
  WsfTimerStartMs(g2_ble_adv_wd_timer,10000u);
  break;
 case G2_FW_SINCE(2, 3, 0, 24, 0xbeu, 0xbdu): /* 2.2.9.22 0x473788: ADV start confirmation, param = generation */
  if(half(m)!=ble_slave_adv_confirm_gen_20077284) break;
  dm=audio_ble_dm_adv_state(0u);
  if(dm==1u || conn_id()!=0u) {
   ble_slave_flag_20077316=0u;
   break;
  }
  if(dm==3u) {
   audio_event_loop_remove_delayed((void (*)(void))ble_slave_post_evt_bd_474518);
   audio_event_loop_push_delayed((void (*)(void))ble_slave_post_evt_bd_474518,ble_slave_adv_confirm_gen_20077284,1000u);
   break;
  }
  if(ble_slave_flag_20077316<3u) {
   ble_slave_flag_20077316++;
   LOG(1u,G2_FW_SINCE(2, 2, 10, 10, 1322u, 997u),0x04c00000u,"[ADV] start confirm failed (dmState=%d), retry %d/%d",
    "[ble.Slave][ADV] start confirm failed (dmState=%d), retry %d/%d",dm,ble_slave_flag_20077316,3);
   ((void (*)(uint32_t))audio_ble_phone_advertising_restart)(0u);
  } else {
   uint32_t record[8]={0u,0u,0u,0u,0u,1u,1u,0u}; /* ROM template 0x785748 */
   LOG(1u,G2_FW_SINCE(2, 2, 10, 10, 1325u, 1000u),0x04400000u,"[ADV] start retry exhausted (dmState=%d), report bt.adv.abnormal",
    "[ble.Slave][ADV] start retry exhausted (dmState=%d), report bt.adv.abnormal",dm);
   record[7]=dm;
   audio_uart_ring_wear_persist_48eb32(0x10705u,8u,record);
   ble_slave_flag_20077316=0u;
  }
  break;
#else
 case 0xb6u:
  app=audio_ble_app_adv_state();dm=audio_ble_dm_adv_state(0u);
  audio_ble_slave_unpair_flag_20074f8b=0u;
  LOG(3u,G2_FW_SINCE(2, 2, 7, 14, 0x210u, 0x1dfu),0x0c800000u,"EVEN_SLAVE_ADV_AGAIN_EVT, AppState=%d, DmState=%d",
   "[ble.Slave]EVEN_SLAVE_ADV_AGAIN_EVT, AppState=%d, DmState=%d",app,dm);
  audio_ble_slave_adv_stop_flag_20074f8d=0u;
  if(dm==0u) {
#if G2_FW_AT_LEAST(2, 2, 7, 14)
   ble_diag_slave_event(4u,0u,3u,5u);
#endif
   if(audio_ble_subsystem_link_state_200719c8[0x57u]==0u ||
      audio_ble_subsystem_link_state_200719c8[0x57u]>2u) {
    audio_ble_subsystem_link_state_200719c8[0x57u]=0u;
    LOG(3u,G2_FW_SINCE(2, 2, 7, 14, 0x21fu, 0x1e9u),0x0c000000u,"[Auto Restart] Reset advState to APP_ADV_STATE1",
     "[ble.Slave][Auto Restart] Reset advState to APP_ADV_STATE1");
   }
   audio_ble_app_adv_set_state(1u);AppSetAdvType(0u);AppAdvStart(1u);
   LOG(3u,G2_FW_SINCE(2, 2, 7, 14, 0x224u, 0x1eeu),0x0c000000u,"[Auto Restart] Stack did not auto restart, manually starting advertising",
    "[ble.Slave][Auto Restart] Stack did not auto restart, manually starting advertising");
  } else if(dm==5u) {
   LOG(2u,G2_FW_SINCE(2, 2, 7, 14, 0x226u, 0x1f0u),0x08400000u,"[Auto Restart] DM state is STOPPING (%d), will restart after stop complete",
    "[ble.Slave][Auto Restart] DM state is STOPPING (%d), will restart after stop complete",5u);
   retry_adv(200u);
  } else if(dm==1u || dm==3u) {
   LOG(3u,G2_FW_SINCE(2, 2, 7, 14, 0x22au, 0x1f4u),0x0c400000u,"[Auto Restart] Stack already restarted advertising (dmState=%d), skip manual start",
    "[ble.Slave][Auto Restart] Stack already restarted advertising (dmState=%d), skip manual start",dm);
  } else {
   LOG(2u,G2_FW_SINCE(2, 2, 7, 14, 0x22du, 0x1f7u),0x08400000u,"[Auto Restart] Unknown DM state (%d), delay retry",
    "[ble.Slave][Auto Restart] Unknown DM state (%d), delay retry",dm);
   retry_adv(200u);
  }
  break;
 case 0xb7u:
  app=audio_ble_app_adv_state();
  LOG(3u,G2_FW_SINCE(2, 2, 7, 14, 0x236u, 0x200u),0x0c400000u,"EVEN_SLAVE_ADV_STOP_EVT, IsAdvertising %d",
   "[ble.Slave]EVEN_SLAVE_ADV_STOP_EVT, IsAdvertising %d",app);
  if(app) {
   LOG(4u,G2_FW_SINCE(2, 2, 7, 14, 0x238u, 0x202u),0x10000000u,"AppAdvStop","[ble.Slave]AppAdvStop");
   AppAdvStop();
  }
  break;
#endif
 case 0xb8u:
  if(word(m+4u)==0u || half(m+8u)!=3u)
   LOG(1u,G2_FW_SINCE(2, 2, 10, 10, 1370u, G2_FW_SINCE(2, 2, 9, 22, 1045u, G2_FW_SINCE(2, 2, 7, 14, 0x260u, 0x22au))),0x04800000u,
    "EVEN_SLAVE_TPL_RX_TIMEOUT: invalid message format, pValue=%p, valueLen=%d",
    "[ble.Slave]EVEN_SLAVE_TPL_RX_TIMEOUT: invalid message format, pValue=%p, valueLen=%d",
    (void *)(uintptr_t)word(m+4u),half(m+8u));
  else TPL_RxPacketTimeoutHandler((void *)(uintptr_t)word(m+4u));
  break;
 case G2_FW_SINCE(2, 3, 0, 24, 0xbbu, 0xbau):
#if !G2_FW_AT_LEAST(2, 2, 9, 22)
 case 0xbbu:
#endif
  if(!audio_ble_profile_connection_context || !conn_id()) {
#if !G2_FW_AT_LEAST(2, 2, 9, 22)
   if(event==0xbau)
#endif
    LOG(2u,G2_FW_SINCE(2, 2, 10, 10, 1377u, G2_FW_SINCE(2, 2, 9, 22, 1052u, G2_FW_SINCE(2, 2, 7, 14, 0x267u, 0x231u))),0x08000000u,"EVEN_SLAVE_NOTIFY_SEC_AUTH: connId is 0, return",
     "[ble.Slave]EVEN_SLAVE_NOTIFY_SEC_AUTH: connId is 0, return");
#if !G2_FW_AT_LEAST(2, 2, 9, 22)
   else
    LOG(2u,G2_FW_SINCE(2, 2, 7, 14, 0x273u, 0x23du),0x08000000u,"EVEN_SLAVE_NOTIFY_RING_CONNECT_INFO: connId is 0, return",
     "[ble.Slave]EVEN_SLAVE_NOTIFY_RING_CONNECT_INFO: connId is 0, return");
#endif
  } else {
   id=m[8u];
#if !G2_FW_AT_LEAST(2, 2, 9, 22)
   if(event==0xbau) {
#endif
    LOG(4u,G2_FW_SINCE(2, 2, 10, 10, 1381u, G2_FW_SINCE(2, 2, 9, 22, 1056u, G2_FW_SINCE(2, 2, 7, 14, 0x26bu, 0x235u))),0x10400000u,"EVEN_SLAVE_NOTIFY_SEC_AUTH pairRet = %d",
     "[ble.Slave]EVEN_SLAVE_NOTIFY_SEC_AUTH pairRet = %d",id);
    audio_ble_slave_security_state(1u);PB_TxEncodeNotifySecAuthImpl(id);
#if !G2_FW_AT_LEAST(2, 2, 9, 22)
   } else {
    LOG(4u,G2_FW_SINCE(2, 2, 7, 14, 0x277u, 0x241u),0x10400000u,"EVEN_SLAVE_NOTIFY_RING_CONNECT_INFO connRet = %d",
     "[ble.Slave]EVEN_SLAVE_NOTIFY_RING_CONNECT_INFO connRet = %d",id);
    PB_TxEncodeNotifyRingConnectInfoImpl(id);
   }
#endif
  }
  break;
#if G2_FW_AT_LEAST(2, 2, 9, 22)
 case G2_FW_SINCE(2, 3, 0, 24, 0xbcu, 0xbbu): /* 2.2.9.22 0x473b9c: no connId gate; hdr.param 1 = result relayed from the peer arm */
  id=m[8u];
  LOG(4u,G2_FW_SINCE(2, 2, 10, 10, 1391u, 1066u),0x10400000u,"EVEN_SLAVE_NOTIFY_RING_CONNECT_INFO connRet = %d",
   "[ble.Slave]EVEN_SLAVE_NOTIFY_RING_CONNECT_INFO connRet = %d",id);
  if(half(m)==1u) {
   if(conn_id()!=0u) {
    LOG(3u,G2_FW_SINCE(2, 2, 10, 10, 1395u, 1070u),0x0c400000u,"[RINGNOTI] relay via phone-leg deliver (code=%d)",
     "[ble.Slave][RINGNOTI] relay via phone-leg deliver (code=%d)",id);
    PB_TxEncodeNotifyRingConnectInfoImpl(id);
   } else
    LOG(2u,G2_FW_SINCE(2, 2, 10, 10, 1398u, 1073u),0x08400000u,"[RINGNOTI] relay but no phone on this leg, drop (code=%d)",
     "[ble.Slave][RINGNOTI] relay but no phone on this leg, drop (code=%d)",id);
  } else {
   /* Local result: record {type 0 ok / 2 code 90 / 1 other, code, ringId[6], link state, -, seq}. */
   uint8_t record[12]={0u};
   record[0]=id==0u?0u:(id==90u?2u:1u);
   record[1]=id;
   record[8]=audio_ble_master_ring_link_state_4b27d6();
   audio_uart_ring_target_addr_copy_4a2190(record+2u,0u);
   (void)APP_RingConnResultNotify(record);
  }
  break;
#endif
#if G2_FW_AT_LEAST(2, 2, 9, 22)
 case G2_FW_SINCE(2, 3, 0, 24, 0xc3u, 0xc2u): /* 2.2.9.22 0x47352c: encryption timeout (APP_BleSlaveWaitSecurityRequestEvt) */
 {
  uint16_t gen=half(m);
  uint8_t storm;
  if(gen!=audio_ble_enc_timeout_gen_20077286) {
   LOG(4u,G2_FW_SINCE(2, 2, 10, 10, 1256u, 920u),0x10800000u,"[ENC] stale timeout gen=%u (cur=%u), drop",
    "[ble.Slave][ENC] stale timeout gen=%u (cur=%u), drop",gen,audio_ble_enc_timeout_gen_20077286);
   break;
  }
  if(audio_ble_profile_connection_context[0x54u]==0u) break;
  if(audio_ble_enc_close_pending_2007731c!=0u) {
   LOG(2u,G2_FW_SINCE(2, 2, 10, 10, 1264u, 928u),0x08000000u,"[ENC] close retry (no CLOSE_IND within confirm window)",
    "[ble.Slave][ENC] close retry (no CLOSE_IND within confirm window)");
   AppConnClose(audio_ble_profile_connection_context[0x54u]);
   audio_event_loop_push_delayed(SLAVE_WAIT_SEC_CB,audio_ble_enc_timeout_gen_20077286,5000u);
   break;
  }
  LOG(1u,G2_FW_SINCE(2, 2, 10, 10, 1269u, 933u),0x04800000u,"[ENC] timeout disc (bonded=%d, smp=%d)",
   "[ble.Slave][ENC] timeout disc (bonded=%d, smp=%d)",audio_ble_enc_bonded_20077319,audio_ble_enc_grace_20077318);
#if G2_FW_AT_LEAST(2, 2, 10, 10)
  (void)storm;
  enc_storm_account_471fba("timeout");
  ble_diag_sec_mic_fail(1u,1u,0u); /* 2.2.10.10 0x4d0064, stock passes a fourth 0 */
#else
  if(memcmp(audio_ble_enc_addr_200762f8,audio_ble_enc_peer_200762f0,6u)==0) {
   if(audio_ble_enc_state_2007731a!=0xffu)audio_ble_enc_state_2007731a++;
  } else {
   __aeabi_memcpy(audio_ble_enc_addr_200762f8,audio_ble_enc_peer_200762f0,6u);
   audio_ble_enc_state_2007731a=1u;
  }
  ble_diag_sec_mic_fail(1u,1u,0u); /* 922 0x4cc9a4, stock passes a fourth 0 */
  storm=audio_ble_enc_state_2007731a;
  if(storm>=3u) {
   LOG(1u,953u,0x04800000u,"[ENC] storm: %d consecutive timeouts same peer, backoff adv restart %dms",
    "[ble.Slave][ENC] storm: %d consecutive timeouts same peer, backoff adv restart %dms",
    audio_ble_enc_state_2007731a,30000);
   audio_ble_enc_state_2007731b=1u;
  }
#endif
  audio_ble_enc_close_pending_2007731c=1u;
  AppConnClose(audio_ble_profile_connection_context[0x54u]);
  audio_event_loop_remove_delayed(SLAVE_WAIT_SEC_CB);
  audio_event_loop_push_delayed(SLAVE_WAIT_SEC_CB,audio_ble_enc_timeout_gen_20077286,5000u);
  break;
 }
#endif
 default:break;
 }
 if(emit)audio_ble_slave_event_state(emit);
}
