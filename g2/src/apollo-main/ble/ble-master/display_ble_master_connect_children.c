/* Native target setter 0x4a2068, auth-mode setter 0x4a2168, scheduler 0x4a2618. */
#include <stdint.h>
#include "g2_fw_version.h"
extern uint8_t audio_ble_master_target_address[6]; /* RAM 0x200003c0 */
extern char audio_ble_master_target_name[15]; /* RAM 0x200003c8 */
extern volatile uint8_t audio_ble_master_auth_mode; /* RAM 0x20074f80 */
extern volatile uint8_t audio_ble_master_connect_state; /* RAM 0x20074f87 */
extern void audio_ble_master_connect_event(void); /* 0x4a1b60 */
extern void audio_ble_master_cancel_retry(void); /* 0x4a17f4 */
extern void audio_event_loop_push_delayed(void (*)(void),uint32_t,uint32_t); /* 0x47697e */
extern void *audio_queue_copy_bytes(void *,const void *,uint32_t); /* 0x439be4 */
extern void audio_uart_buffer_zero(void *,uint32_t,uint32_t); /* 0x43c0e4 */
extern uint32_t audio_log_level(void);
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);
#if G2_FW_AT_LEAST(2, 2, 9, 22)
extern void ble_master_target_addr_store_922(const uint8_t *address); /* app_ble_central_events.c */
#endif
static const char module[]="ble.master";
static const char source[]=G2_STOCK_ROOT "\\platform\\ble\\app_ble_central.c";
static const char function[]="APP_MasterSetTargetAddrName";
/* Stock APP_MasterSetTargetAddrName 0x4a2068 (single implementation; gates
 * on the 0x43d0ce log flags as stock). name_length arrives as a word and is
 * narrowed here. */
void audio_ble_master_set_target(const uint8_t *address,const char *name,uint32_t name_length_word) {
    uint8_t name_length=(uint8_t)name_length_word;
    if(address!=0) {
#if G2_FW_AT_LEAST(2, 2, 9, 22)
        ble_master_target_addr_store_922(address); /* 922 0x4b1e6c..0x4b1ecc */
#else
        (void)audio_queue_copy_bytes(audio_ble_master_target_address,address,6u);
#endif
        if(audio_log_flags()&2u)
            audio_log_extended(4u,module,source,function,G2_FW_SINCE(2, 3, 2, 14, 3354u, G2_FW_SINCE(2, 3, 0, 24, 3357u, G2_FW_SINCE(2, 2, 10, 10, 3277u, G2_FW_SINCE(2, 2, 9, 22, 2885u, G2_FW_SINCE(2, 2, 7, 14, 0x51au, 0x478u))))),
                "_g_targetAddr = %02x:%02x:%02x:%02x:%02x:%02x",
                audio_ble_master_target_address[5],audio_ble_master_target_address[4],
                audio_ble_master_target_address[3],audio_ble_master_target_address[2],
                audio_ble_master_target_address[1],audio_ble_master_target_address[0]);
        if((audio_log_flags()&1u)||(audio_log_flags()&4u))
            (void)compressed_log_output(0x11800000u,
                "[ble.master]_g_targetAddr = %02x:%02x:%02x:%02x:%02x:%02x",
                "[ble.master]_g_targetAddr = %02x:%02x:%02x:%02x:%02x:%02x",
                audio_ble_master_target_address[5],audio_ble_master_target_address[4],
                audio_ble_master_target_address[3],audio_ble_master_target_address[2],
                audio_ble_master_target_address[1],audio_ble_master_target_address[0]);
    }
    if(name!=0) {
        audio_uart_buffer_zero(audio_ble_master_target_name,15u,0u);
        (void)audio_queue_copy_bytes(audio_ble_master_target_name,name,name_length);
        if(audio_log_flags()&2u)
            audio_log_extended(4u,module,source,function,G2_FW_SINCE(2, 3, 2, 14, 3360u, G2_FW_SINCE(2, 3, 0, 24, 3363u, G2_FW_SINCE(2, 2, 10, 10, 3283u, G2_FW_SINCE(2, 2, 9, 22, 2891u, G2_FW_SINCE(2, 2, 7, 14, 0x520u, 0x47eu))))),
                "_g_targetName : %s",audio_ble_master_target_name);
        if((audio_log_flags()&1u)||(audio_log_flags()&4u))
            (void)compressed_log_output(0x10400000u,
                "[ble.master]_g_targetName : %s",
                "[ble.master]_g_targetName : %s",audio_ble_master_target_name);
    }
}
__typeof__(audio_ble_master_set_target) audio_ble_master_set_target_hand_4a2068
    __attribute__((alias("audio_ble_master_set_target")));
/* Stock 0x004A2168 (auth_mode_set) */
uint32_t audio_ble_master_auth_mode_set(uint8_t mode) {
    if(mode<0x5au) audio_ble_master_auth_mode=mode;
    return audio_ble_master_auth_mode!=0u;
}
#if G2_FW_AT_LEAST(2, 2, 9, 22)
extern int32_t g2_lfs_memcmp(const void *, const void *, uint32_t); /* 922 0x47cebc */
static const uint8_t schedule_cleared_target[6]={0xffu,0xffu,0xffu,0xffu,0xffu,0xffu}; /* 922 ROM 0x7b6928 */
static const char schedule_function[]="_masterScheduleConnectWithRetryFlag";
#endif
/* Stock 0x004A2618 (central_schedule_master_connect_004a2618) */
/* 2.3.0.24 0x4b554c (central_schedule_master_connect_004a2618): only the app_ble_central.c log lines move. */
void audio_ble_master_schedule_connect(uint32_t delay,uint8_t use_alternate_event) {
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    /* 2.2.9.22 0x4b2c60 / 2.2.10.10 0x4b4b30: an unpaired (all-0xff) target is never scheduled. */
    if(g2_lfs_memcmp(audio_ble_master_target_address,schedule_cleared_target,6u)==0) {
        if(audio_log_flags()&2u)
            audio_log_extended(2u,module,source,schedule_function,G2_FW_SINCE(2, 3, 2, 14, 3962u, G2_FW_SINCE(2, 3, 0, 24, 3941u, G2_FW_SINCE(2, 2, 10, 10, 3858u, 3300u))),
                "[RECONN] schedule skipped: target cleared (unpaired)");
        if((audio_log_flags()&1u)||(audio_log_flags()&4u))
            (void)compressed_log_output(0x08000000u,
                "[ble.master][RECONN] schedule skipped: target cleared (unpaired)",
                "[ble.master][RECONN] schedule skipped: target cleared (unpaired)");
        return;
    }
#endif
    audio_ble_master_cancel_retry();
    audio_ble_master_connect_state=2u;
    uint32_t event=use_alternate_event?0x81u:1u;
    audio_event_loop_push_delayed(audio_ble_master_connect_event,event,delay);
}
