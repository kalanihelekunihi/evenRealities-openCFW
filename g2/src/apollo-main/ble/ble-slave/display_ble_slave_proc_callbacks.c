/* Native callbacks 0x46f098, 0x46f350 and 0x46effc. */
#include <stdint.h>
#include "../../include/g2_fw_version.h"
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);
extern uint8_t *audio_ble_slave_mode_context; /* pointer cell 0x20074330 */
extern uint8_t *audio_ble_profile_connection_context; /* pointer cell 0x2007432c */
extern void audio_ble_slave_security_state(uint8_t); /* 0x4b82e8 */
extern void *audio_wsf_msg_alloc(uint16_t);
extern void audio_wsf_msg_send(uint8_t,void *);
static const char module[]="ble.Slave";
static const char path[]=G2_STOCK_ROOT "\\platform\\ble\\app_ble_peripheral.c";
#define LOG(level,function,line,mask,plain,short_text,...) do { \
 if(audio_log_flags()&2u) audio_log_extended(level,module,path,function,line,plain,##__VA_ARGS__); \
 if((audio_log_flags()&1u)||(audio_log_flags()&4u)) \
  (void)compressed_log_output(mask,short_text,short_text,##__VA_ARGS__); \
} while(0)
#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* 2.2.9.22 encryption grace (app_ble_peripheral.c new bodies 0x474688..0x4747cc, 0x47483c..0x4748c0).
 * APP_BleSlaveWaitSecurityRequestEvt is now a delayed callback taking the timeout generation as its
 * argument; it posts event 0xc2 {param = generation} to the slave handler, which drops a stale one. */
extern uint8_t productModeGet(void);
extern void audio_event_loop_remove_delayed(void (*)(void));
extern void audio_event_loop_push_delayed(void (*)(void),uint32_t,uint32_t);
extern void __aeabi_memset(void *,uint32_t,int); /* 0x43c0e4 */
volatile uint16_t audio_ble_enc_timeout_gen_20077286; /* bumped by APP_BleEncTimeoutCancel */
volatile uint8_t audio_ble_enc_grace_20077318;        /* SMP started, 60 s grace armed */
volatile uint8_t audio_ble_enc_state_2007731a;        /* cleared on encryption */
volatile uint8_t audio_ble_enc_state_2007731b;        /* cleared on encryption */
volatile uint8_t audio_ble_enc_flag_2007731d;         /* written by 0x474702 */
uint8_t audio_ble_enc_addr_200762f8[6];               /* zeroed on encryption */
volatile uint8_t audio_ble_enc_bonded_20077319;       /* peer has a bond record (set on DM_CONN_OPEN_IND) */
volatile uint8_t audio_ble_enc_close_pending_2007731c; /* timeout close issued, waiting for CLOSE_IND */
uint8_t audio_ble_enc_peer_200762f0[6];               /* peer address of the current slave link */
void audio_ble_slave_open_followup(uint32_t generation);
#if G2_FW_AT_LEAST(2, 2, 10, 10)
/* 2.2.10.10 enc-storm accounting and backoff (display_ble_slave_proc_msg.c, app_ble_peripheral_a12.c). */
extern void enc_storm_account_471fba(const char *reason);              /* 2.2.10.10 0x471fba _encStormAccount */
extern volatile uint32_t ble_slave_storm_tick_200765a8;
extern volatile uint32_t ble_slave_backoff_ms_200765ac;
extern int32_t APP_BleAdvUnsuppress(uint8_t reason);                    /* 2.2.10.10 0x475284 */
extern void APP_BleEncStormBackoffExpiry(uint32_t param);               /* 2.2.10.10 0x474fac */
extern void ble_slave_backoff_stop_post_475100(uint32_t param);         /* 2.2.10.10 0x475100 */
#endif
#define WAIT_SEC_CB ((void (*)(void))audio_ble_slave_open_followup)
/* 0x474688 APP_BleSlaveWaitSecurityRequestEvt */
void audio_ble_slave_open_followup(uint32_t generation) {
    if(audio_ble_profile_connection_context==0) return;
    uint8_t *message=(uint8_t *)audio_wsf_msg_alloc(12u);
    if(message) {
        message[2u]=G2_FW_SINCE(2, 3, 0, 24, 0xc3u, 0xc2u);
        message[0u]=(uint8_t)generation;
        message[1u]=(uint8_t)(generation>>8);
        audio_wsf_msg_send(audio_ble_profile_connection_context[0x56u],message);
        return;
    }
    LOG(2u,"APP_BleSlaveWaitSecurityRequestEvt",G2_FW_SINCE(2, 2, 10, 10, 1885u, 1496u),0x08000000u,
        "[ENC] timeout msg alloc failed, re-arm 1s",
        "[ble.Slave][ENC] timeout msg alloc failed, re-arm 1s");
    audio_event_loop_push_delayed(WAIT_SEC_CB,generation,1000u);
}
/* 0x474702 */
void app_ble_enc_flag_set_474702(uint8_t value) { audio_ble_enc_flag_2007731d=value; } /* 2.2.10.10 0x475988 (RAM 0x20077397) */
/* 0x474720 */
void APP_BleEncOnSmpStart(void) {
    if(productModeGet()!=0u || audio_ble_enc_grace_20077318!=0u) return;
    audio_ble_enc_grace_20077318=1u;
    LOG(3u,"APP_BleEncOnSmpStart",G2_FW_SINCE(2, 2, 10, 10, 1910u, 1521u),0x0c400000u,
        "[ENC] smp started, switch to grace %dms",
        "[ble.Slave][ENC] smp started, switch to grace %dms",60000);
    audio_event_loop_remove_delayed(WAIT_SEC_CB);
    audio_event_loop_push_delayed(WAIT_SEC_CB,audio_ble_enc_timeout_gen_20077286,60000u);
}
/* 0x4747cc */
void APP_BleEncOnSmpFail(void) {
    if(productModeGet()!=0u) return;
    LOG(2u,"APP_BleEncOnSmpFail",G2_FW_SINCE(2, 2, 10, 10, 1924u, 1533u),0x08000000u,
        "[ENC] smp failed, immediate timeout handling",
        "[ble.Slave][ENC] smp failed, immediate timeout handling");
#if G2_FW_AT_LEAST(2, 2, 10, 10)
    enc_storm_account_471fba("smp_fail");
#endif
    audio_event_loop_remove_delayed(WAIT_SEC_CB);
    audio_event_loop_push_delayed(WAIT_SEC_CB,audio_ble_enc_timeout_gen_20077286,100u);
}
/* 0x47483c */
void APP_BleEncTimeoutCancel(void) {
    audio_event_loop_remove_delayed(WAIT_SEC_CB);
    audio_ble_enc_timeout_gen_20077286++;
    audio_ble_enc_state_2007731a=0u;
#if G2_FW_AT_LEAST(2, 2, 10, 10)
    /* 2.2.10.10 0x475aac: encryption ends the storm and any armed backoff. */
    ble_slave_storm_tick_200765a8=0u;
    audio_ble_enc_state_2007731b=0u;
    ble_slave_backoff_ms_200765ac=0u;
    (void)APP_BleAdvUnsuppress(6u);
    audio_event_loop_remove_delayed((void (*)(void))APP_BleEncStormBackoffExpiry);
    audio_event_loop_remove_delayed((void (*)(void))ble_slave_backoff_stop_post_475100);
#else
    __aeabi_memset(audio_ble_enc_addr_200762f8,6u,0);
    audio_ble_enc_state_2007731b=0u;
#endif
    LOG(4u,"APP_BleEncTimeoutCancel",G2_FW_SINCE(2, 2, 10, 10, 1945u, 1547u),0x10000000u,
        "[ENC] encrypted, timeout cancelled",
        "[ble.Slave][ENC] encrypted, timeout cancelled");
}
#else
/* Stock 0x0046F098 (slave_disconnect_restart_adv_work_0046f098) */
void audio_ble_slave_open_followup(void) {
    LOG(2u,"APP_BleSlaveWaitSecurityRequestEvt",G2_FW_SINCE(2, 2, 7, 14, 0x32fu, 0x2f9u),0x08000000u,
        "WaitSecurityRequestCmd failed disconnect",
        "[ble.Slave]WaitSecurityRequestCmd failed disconnect");
}
#endif
/* Stock 0x0046F350 (_bleSlaveSyncConnectEvt; 2.2.7.14 0x46fab0, only the log line moves) */
void audio_ble_slave_open_watchdog(uint32_t event) {
    LOG(4u,"_bleSlaveSyncConnectEvt",G2_FW_SINCE(2, 2, 10, 10, 2001u, G2_FW_SINCE(2, 2, 9, 22, 1603u, G2_FW_SINCE(2, 2, 7, 14, 0x368u, 0x332u))),0x10400000u,
        "_bleSlaveSyncConnectEvt event = %d",
        "[ble.Slave]_bleSlaveSyncConnectEvt event = %d",event&0xffu);
    audio_ble_slave_security_state((uint8_t)event);
}
/* Stock 0x0046EFFC (slave_post_unpair_event_0046effc); 2.2.9.22 APP_SlaveStartSecurityRequestEvent 0x4745F0:
 * unchanged body, line 794 -> 1463. */
void audio_ble_slave_disconnect_followup(uint32_t trusted) {
    audio_ble_slave_mode_context[0x20u]=(trusted!=0u);
    LOG(4u,"APP_SlaveStartSecurityRequestEvent",G2_FW_SINCE(2, 2, 10, 10, 1852u, G2_FW_SINCE(2, 2, 9, 22, 1463u, G2_FW_SINCE(2, 2, 7, 14, 0x31au, 0x2e4u))),0x10400000u,
        "STrustedDevices = %d","[ble.Slave]STrustedDevices = %d",
        audio_ble_slave_mode_context[0x20u]);
    uint8_t *message=(uint8_t *)audio_wsf_msg_alloc(12u);
    if(message) {
        message[2u]=0xb5u;
        uint16_t id=audio_ble_profile_connection_context[0x54u];
        message[0u]=(uint8_t)id;
        message[1u]=(uint8_t)(id>>8);
        message[8u]=1u;
        message[9u]=0u;
        audio_wsf_msg_send(audio_ble_profile_connection_context[0x56u],message);
    }
}
