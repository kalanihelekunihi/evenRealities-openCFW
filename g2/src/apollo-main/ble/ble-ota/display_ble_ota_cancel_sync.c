/* Native OTA cancel 0x448784 and RPC status sync 0x444e90. */
#include <stdint.h>
#include "../../include/g2_fw_version.h"
extern unsigned char g2ref_g2_ota_cache_buffer[] __asm__("g2_ota_cache_buffer"); /* Fix 45: stock owner (owner.py) */

extern uint8_t audio_ble_ota_export_state[]; /* live 0x20072730 */
extern volatile uint8_t audio_ble_ota_sync_enabled; /* live 0x20074ff3 */
extern volatile uint8_t audio_ble_ota_sync_status; /* live 0x20075024 */
extern void audio_uart_buffer_zero(void *,uint32_t,uint32_t); /* selected 0x43c0e4 */
extern uint32_t audio_log_flags(void); /* selected 0x43d0ce */
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);
extern int32_t audio_ble_send_status_message(uint32_t,const uint8_t *,uint32_t,uint32_t); /* selected 0x464d1c */
#if G2_FW_AT_LEAST(2, 2, 7, 14)
/* OTA transfer object (2.2.7.14 RAM 0x20072680): +0x58 file size, +0x64 offset. */
extern uint32_t g2ref_ota_transfer_words[] __asm__("g2_ota_transfer");
extern uint8_t ota_trace_once_mask[3];  /* 2.2.7.14 RAM 0x200750d8 */
extern uint8_t ota_trace_fail_reported; /* 2.2.7.14 RAM 0x200758a9 */
extern void audio_uart_ring_wear_persist_48eb32(uint32_t,uint32_t,const void *); /* 2.2.7.14 0x475012 */
#endif

static const char module[]="ota.service";
static const char path[]=G2_STOCK_ROOT "\\platform\\protocols\\ota_service\\ota_service.c";
static const char name[]="_RPC_SystemOtaStatusSync";
static const char format[]="RPC_SystemOtaStatusSync state = %d";
static const char compact[]="[ota.service]RPC_SystemOtaStatusSync state = %d";

#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* 2.2.9.22 ota_service.c OTA accepted-rx / keep-fast helpers (new body 0x44639c..0x44650e).
 * audio_ble_ota_sync_enabled (RAM 0x200773ad) is the OTA interface, 0 = BLE. */
extern uint32_t osKernelGetTickCount(void);              /* 0x442880 */
extern uint8_t app_connect_param_link_is_fast(void);     /* 0x47c362 */
extern uint8_t conn_param_set_mode_a3_47c378(void);      /* 0x47c378 */
uint32_t ota_rx_armed_tick_922;      /* RAM 0x20076b80 */
uint32_t ota_accepted_rx_tick_922;   /* RAM 0x20076b84 */
uint32_t ota_keepfast_tick_922;      /* RAM 0x20076b88 */
volatile uint8_t ota_rx_armed_922;   /* RAM 0x200773af */
volatile uint8_t ota_accepted_rx_922;    /* RAM 0x200773b0 */
volatile uint8_t ota_keepfast_sent_922;  /* RAM 0x200773b1 */
static const char accepted_fn[]="_otaAcceptedRxMark";
static const char accepted_skip[]="[ota] accepted-rx mark skipped: session reset during block processing";
static const char accepted_skip_short[]="[ota.service][ota] accepted-rx mark skipped: session reset during block processing";
static const char keepfast_msg[]="[ota] non-fast during transfer, keepfast=%s";
static const char keepfast_short[]="[ota.service][ota] non-fast during transfer, keepfast=%s";
static const char keepfast_queued[]="queued";
static const char keepfast_in_progress[]="deferred:in-progress";
static const char keepfast_reject[]="deferred:reject-backoff";

/* Stock 0x0044639C: arm, called from _fileCmdParse (cmd 3) and semantic_OtaFrameDispatch. */
void ota_rx_arm_44639c(void) {
    ota_rx_armed_tick_922=osKernelGetTickCount();
    ota_rx_armed_922=1u;
}

/* Stock 0x004463B2 */
void ota_rx_disarm_4463b2(void) {
    ota_rx_armed_922=0u;
}

/* Stock 0x004463BC (_otaAcceptedRxMark). in_session != 0: the block came from a live session;
 * marks the accepted-rx time, and on a BLE transfer over a non-fast link asks for the fast
 * profile at most once per 5 s (APP_ConnectParamOTAKeepFast 0x47c378). */
void ota_accepted_rx_mark(uint8_t in_session) {
    if(in_session!=0u && audio_ble_ota_export_state[0]!=1u) {
        if((audio_log_flags()&2u)!=0u)
            audio_log_extended(2u,module,path,accepted_fn,376u,accepted_skip);
        if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
            (void)compressed_log_output(0x08000000u,accepted_skip_short,accepted_skip_short);
        return;
    }
    uint32_t now=osKernelGetTickCount();
    ota_accepted_rx_tick_922=now;
    ota_accepted_rx_922=1u;
    if(in_session==0u || audio_ble_ota_sync_enabled!=0u) return;
    if(app_connect_param_link_is_fast()!=0u) return;
    if(ota_keepfast_sent_922!=0u && now-ota_keepfast_tick_922<5000u) return;
    ota_keepfast_tick_922=now;
    ota_keepfast_sent_922=1u;
    uint8_t result=conn_param_set_mode_a3_47c378();
    if((audio_log_flags()&2u)!=0u)
        audio_log_extended(2u,module,path,accepted_fn,400u,keepfast_msg,
                           result==0u?keepfast_queued:(result==1u?keepfast_in_progress:keepfast_reject));
    if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
        (void)compressed_log_output(0x08400000u,keepfast_short,keepfast_short,
                                    result==0u?keepfast_queued:(result==1u?keepfast_in_progress:keepfast_reject));
}

/* Stock 0x004464E0: a BLE OTA transfer accepted a block within the last 15 s. */
uint8_t ota_ble_transfer_active_4464e0(void) {
    return audio_ble_ota_sync_enabled==0u && ota_accepted_rx_922!=0u &&
           osKernelGetTickCount()-ota_accepted_rx_tick_922<15000u;
}
#endif /* G2_FW_AT_LEAST(2, 2, 9, 22) */

/* Stock 0x444E90 (_RPC_SystemOtaStatusSync) */
void audio_ble_rpc_ota_status_sync(uint32_t status) {
    if((audio_log_flags()&2u)!=0u)
        audio_log_extended(4u,module,path,name,G2_FW_SINCE(2, 2, 7, 14, 0x374u, 0x332u),format,status&0xffu);
    uint32_t flags=audio_log_flags();
    if((flags&1u)!=0u || (audio_log_flags()&4u)!=0u)
        (void)compressed_log_output(0x10400000u,compact,compact,status&0xffu);
    if(audio_ble_ota_sync_enabled==0u) {
        uint8_t packet[8]={1u,0u,1u,0u,0u,0u,0u,0u};
        packet[4]=audio_ble_ota_sync_status;
        packet[5]=audio_ble_ota_sync_status==1u?2u:1u;
        packet[6]=(uint8_t)status;
        (void)audio_ble_send_status_message(0x103u,packet,8u,0u);
    }
}

/* Stock 0x00448784 (semantic_OtaCancelExport); 2.2.7.14 0x448a4c first
 * traces an unfinished transfer (0x70305 {offset, size}) unless a failure was
 * already reported, then clears the OTA trace state. */
void audio_ble_ota_disconnect(void) {
#if G2_FW_AT_LEAST(2, 2, 7, 14)
    if(ota_trace_fail_reported==0u && audio_ble_ota_export_state[0]==1u &&
       g2ref_ota_transfer_words[0x58u/4u]!=0u &&
       g2ref_ota_transfer_words[0x64u/4u]<g2ref_ota_transfer_words[0x58u/4u]) {
        uint32_t payload[2];
        payload[0]=g2ref_ota_transfer_words[0x64u/4u];
        payload[1]=g2ref_ota_transfer_words[0x58u/4u];
        audio_uart_ring_wear_persist_48eb32(0x70305u,2u,payload);
    }
    ota_trace_fail_reported=0u;
    audio_uart_buffer_zero(ota_trace_once_mask,3u,0u);
#endif
    audio_uart_buffer_zero(audio_ble_ota_export_state,0x60u,0u);
    audio_ble_ota_export_state[0]=0u;
    uint32_t resume_pointer=((uint32_t)(uintptr_t)g2ref_g2_ota_cache_buffer+0x0u); /* authenticated literal at 0x44887c */
    __builtin_memcpy(audio_ble_ota_export_state+0x34u,&resume_pointer,4u);
    audio_ble_rpc_ota_status_sync(0u);
}
