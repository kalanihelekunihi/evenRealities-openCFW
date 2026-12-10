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
uint32_t ota_watchdog_epoch_922;           /* RAM 0x20076b7c */
volatile uint8_t ota_watchdog_ticks_922;   /* RAM 0x200773b2 */
extern uint32_t ota_last_frame_tick_922;   /* RAM 0x20076b78, ota_service_export.c */
extern uint32_t audio_event_loop_remove_delayed(void (*)(void));            /* 0x458b52 */
extern void audio_event_loop_push_delayed(void (*)(void),uint32_t,uint32_t); /* 0x458a02 */
extern int32_t Thread_MsgRxLocalPost(uint32_t id,const void *data,uint16_t len); /* 0x485af8 */
extern uint32_t audio_ota_self_status(void);                                 /* 0x47ee84 */
extern void UX_SetSelfOtaStatusLocal(uint8_t state);                         /* 0x47dcb4 */
extern void audio_ble_param_reset_delayed_event(uint32_t delay);             /* 0x47c2fc */
void ota_watchdog_check_44a9ca(uint32_t epoch);
void ota_watchdog_disarm_44650e(const char *by);
void ota_rx_disarm_4463b2(void);
#define WATCHDOG_CHECK ((void (*)(void))ota_watchdog_check_44a9ca)
static const char wd_disarm_fn[]="_otaWatchdogDisarm";
static const char wd_disarmed[]="OTA watchdog disarmed by %s (epoch now %u)";
static const char wd_disarmed_short[]="[ota.service]OTA watchdog disarmed by %s (epoch now %u)";
static const char wd_check_fn[]="_otaWatchdogCheck";
static const char wd_tick[]="OTA watchdog tick: epoch=%u idle=%ums limit=%ums localProc=%d recv=%u/%u";
static const char wd_tick_short[]="[ota.service]OTA watchdog tick: epoch=%u idle=%ums limit=%ums localProc=%d recv=%u/%u";
static const char wd_abort[]="OTA watchdog: idle %ums > %ums, post abort req (epoch=%u)";
static const char wd_abort_short[]="[ota.service]OTA watchdog: idle %ums > %ums, post abort req (epoch=%u)";
static const char abort_fn[]="OTA_InactivityAbortIfStillValid";
static const char abort_epoch[]="OTA abort req rejected: epoch %u/%u self=%d if=%d";
static const char abort_epoch_short[]="[ota.service]OTA abort req rejected: epoch %u/%u self=%d if=%d";
static const char abort_fresh[]="OTA abort req rejected: fresh activity, idle=%ums <= %ums";
static const char abort_fresh_short[]="[ota.service]OTA abort req rejected: fresh activity, idle=%ums <= %ums";
static const char abort_stale[]="OTA watchdog: link alive but ota rx idle %u ms (localProc=%d, recv=%u/%u), abort stale session";
static const char abort_stale_short[]="[ota.service]OTA watchdog: link alive but ota rx idle %u ms (localProc=%d, recv=%u/%u), abort stale session";
static const char reset_inactivity[]="inactivity reset";
static const char reset_conn_close[]="conn close reset";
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

/* Stock 0x0044650E (_otaWatchdogDisarm): clears the local-processing arm, bumps the epoch so a
 * pending check or abort is stale, and cancels the 10 s check timer. */
void ota_watchdog_disarm_44650e(const char *by) {
    ota_rx_disarm_4463b2();
    ota_watchdog_epoch_922++;
    if(audio_event_loop_remove_delayed(WATCHDOG_CHECK)!=0u) {
        if((audio_log_flags()&2u)!=0u)
            audio_log_extended(3u,module,path,wd_disarm_fn,420u,wd_disarmed,by,ota_watchdog_epoch_922);
        if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
            (void)compressed_log_output(0x0c800000u,wd_disarmed_short,wd_disarmed_short,by,ota_watchdog_epoch_922);
    }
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
        audio_log_extended(4u,module,path,name,G2_FW_SINCE(2, 3, 2, 14, 996u, G2_FW_SINCE(2, 2, 9, 22, 1003u, G2_FW_SINCE(2, 2, 7, 14, 0x374u, 0x332u))),format,status&0xffu);
    uint32_t flags=audio_log_flags();
    if((flags&1u)!=0u || (audio_log_flags()&4u)!=0u)
        (void)compressed_log_output(0x10400000u,compact,compact,status&0xffu);
    if(audio_ble_ota_sync_enabled==0u) {
#if G2_FW_AT_LEAST(2, 2, 9, 22)
        UX_SetSelfOtaStatusLocal((uint8_t)status); /* 2.2.9.22 _RPC_SystemOtaStatusSync 0x446C84 */
#endif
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
#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* 2.2.9.22 0x44a8f8 semantic_OtaCancelExport(reason): reason 1 = watchdog inactivity (always
 * traces 0x70405 {offset, size} and re-arms the slow profile now), 0 = connection close (the
 * 0x70305 trace as before). Also clears the accepted-rx / keep-fast flags and disarms the watchdog. */
void audio_ble_ota_cancel_export_922(uint8_t reason) {
    if(reason==1u) {
        uint32_t payload[2];
        payload[0]=g2ref_ota_transfer_words[0x64u/4u];
        payload[1]=g2ref_ota_transfer_words[0x58u/4u];
        audio_uart_ring_wear_persist_48eb32(0x70405u,2u,payload);
    } else if(ota_trace_fail_reported==0u && audio_ble_ota_export_state[0]==1u &&
       g2ref_ota_transfer_words[0x58u/4u]!=0u &&
       g2ref_ota_transfer_words[0x64u/4u]<g2ref_ota_transfer_words[0x58u/4u]) {
        uint32_t payload[2];
        payload[0]=g2ref_ota_transfer_words[0x64u/4u];
        payload[1]=g2ref_ota_transfer_words[0x58u/4u];
        audio_uart_ring_wear_persist_48eb32(0x70305u,2u,payload);
    }
    ota_trace_fail_reported=0u;
    audio_uart_buffer_zero(ota_trace_once_mask,3u,0u);
    audio_uart_buffer_zero(audio_ble_ota_export_state,0x60u,0u);
    audio_ble_ota_export_state[0]=0u;
    uint32_t resume_pointer=((uint32_t)(uintptr_t)g2ref_g2_ota_cache_buffer+0x0u);
    __builtin_memcpy(audio_ble_ota_export_state+0x34u,&resume_pointer,4u);
    ota_accepted_rx_922=0u;
    ota_keepfast_sent_922=0u;
    ota_watchdog_disarm_44650e(reason==1u?reset_inactivity:reset_conn_close);
    if(reason==1u) audio_ble_param_reset_delayed_event(0u);
    audio_ble_rpc_ota_status_sync(0u);
}

/* 2.2.9.22 0x44a9c0: the old no-argument entry (evenOtaProcMsg) is a connection close. */
void audio_ble_ota_disconnect(void) {
    audio_ble_ota_cancel_export_922(0u);
}

/* Stock 0x0044A9CA (_otaWatchdogCheck): 10 s timer armed by _fileCmdParse with the watchdog epoch.
 * Idle is measured from the last accepted block while the local processing phase is armed (limit
 * 300 s) and from the last OTA frame otherwise (limit 90 s); over the limit it posts msgrx 0x800 so
 * the msgrx thread runs OTA_InactivityAbortIfStillValid. Logs a tick every 6th run. */
void ota_watchdog_check_44a9ca(uint32_t epoch) {
    if(epoch!=ota_watchdog_epoch_922 || audio_ble_ota_sync_enabled!=0u) return;
    uint32_t idle;
    if(ota_rx_armed_922!=0u) idle=osKernelGetTickCount()-ota_rx_armed_tick_922;
    else idle=osKernelGetTickCount()-ota_last_frame_tick_922;
    uint32_t limit=ota_rx_armed_922!=0u?300000u:90000u;
    ota_watchdog_ticks_922++;
    if(ota_watchdog_ticks_922%6u==0u) {
        if((audio_log_flags()&2u)!=0u)
            audio_log_extended(3u,module,path,wd_check_fn,G2_FW_SINCE(2, 3, 2, 14, 2333u, 0x924u),wd_tick,epoch,idle,limit,ota_rx_armed_922,
                               g2ref_ota_transfer_words[0x64u/4u],g2ref_ota_transfer_words[0x58u/4u]);
        if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
            (void)compressed_log_output(0x0d800000u,wd_tick_short,wd_tick_short,epoch,idle,limit,ota_rx_armed_922,
                                        g2ref_ota_transfer_words[0x64u/4u],g2ref_ota_transfer_words[0x58u/4u]);
    }
    if(limit<idle) {
        uint32_t post_epoch=epoch;
        if((audio_log_flags()&2u)!=0u)
            audio_log_extended(3u,module,path,wd_check_fn,G2_FW_SINCE(2, 3, 2, 14, 2339u, 0x92au),wd_abort,idle,limit,epoch);
        if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
            (void)compressed_log_output(0x0cc00000u,wd_abort_short,wd_abort_short,idle,limit,epoch);
        (void)Thread_MsgRxLocalPost(0x800u,&post_epoch,4u);
    }
    audio_event_loop_push_delayed(WATCHDOG_CHECK,epoch,10000u);
}

/* Stock 0x0044AB40 (OTA_InactivityAbortIfStillValid), msgrx 0x800: aborts the session with
 * reason 1 only if the epoch is current, the interface is BLE and the link is still idle. */
void OTA_InactivityAbortIfStillValid(uint32_t epoch) {
    if(epoch!=ota_watchdog_epoch_922 || audio_ble_ota_sync_enabled!=0u) {
        if((audio_log_flags()&2u)!=0u)
            audio_log_extended(3u,module,path,abort_fn,G2_FW_SINCE(2, 3, 2, 14, 2361u, 0x940u),abort_epoch,epoch,ota_watchdog_epoch_922,
                               (uint8_t)audio_ota_self_status(),audio_ble_ota_sync_enabled);
        if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
            (void)compressed_log_output(0x0d000000u,abort_epoch_short,abort_epoch_short,epoch,ota_watchdog_epoch_922,
                                        (uint8_t)audio_ota_self_status(),audio_ble_ota_sync_enabled);
        return;
    }
    uint32_t idle;
    if(ota_rx_armed_922!=0u) idle=osKernelGetTickCount()-ota_rx_armed_tick_922;
    else idle=osKernelGetTickCount()-ota_last_frame_tick_922;
    uint32_t limit=ota_rx_armed_922!=0u?300000u:90000u;
    if(idle<=limit) {
        if((audio_log_flags()&2u)!=0u)
            audio_log_extended(3u,module,path,abort_fn,G2_FW_SINCE(2, 3, 2, 14, 2370u, 0x949u),abort_fresh,idle,limit);
        if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
            (void)compressed_log_output(0x0c800000u,abort_fresh_short,abort_fresh_short,idle,limit);
        return;
    }
    if((audio_log_flags()&2u)!=0u)
        audio_log_extended(2u,module,path,abort_fn,G2_FW_SINCE(2, 3, 2, 14, 2375u, 0x94eu),abort_stale,idle,ota_rx_armed_922,
                           g2ref_ota_transfer_words[0x64u/4u],g2ref_ota_transfer_words[0x58u/4u]);
    if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
        (void)compressed_log_output(0x09000000u,abort_stale_short,abort_stale_short,idle,ota_rx_armed_922,
                                    g2ref_ota_transfer_words[0x64u/4u],g2ref_ota_transfer_words[0x58u/4u]);
    audio_ble_ota_cancel_export_922(1u);
}
#else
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
#endif /* G2_FW_AT_LEAST(2, 2, 9, 22) */
