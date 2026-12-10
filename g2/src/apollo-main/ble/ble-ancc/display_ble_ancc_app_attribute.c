/* Native AncsGetAppAttribute 0x4bebc4 and _rxSyncEventCallback 0x4bed0e. */
#include <stdint.h>
#include "../../include/g2_fw_version.h"
extern uint8_t audio_ble_ancc_state[]; /* live 0x200695c8 */
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,...);
extern void *audio_queue_copy_bytes(void *,const void *,uint32_t);
extern void audio_ble_attc_write_request(uint8_t,uint16_t,uint16_t,const uint8_t *); /* native 0x4b579c */
static const char module[]="ble.ancc";
static const char path[]=G2_STOCK_ROOT "\\platform\\ble\\profiles\\ancc\\profile_ancc.c";
static uint16_t rd16(const uint8_t *p){return (uint16_t)p[0]|((uint16_t)p[1]<<8);}

/* Stock 0x4BEBC4 (AncsGetAppAttribute): command byte, NUL-terminated app ID
 * and a trailing zero attribute ID, sent with AttcWriteReq (which copies it).
 * Stock uses a 64-byte stack frame (0x4bebc6); for an ID length (u8, counting
 * the NUL) of 63 or more it skips the copy (0x4bebe8 bge) but still stores
 * the trailing zero at packet[length+1] (0x4bec04) and sends length+2 bytes
 * (0x4bec0a). The same control flow is kept here, with a frame large enough
 * for any u8 length so the store stays in bounds. */
#if G2_FW_AT_LEAST(2, 2, 7, 14)
/* 2.2.7.14 0x4c2d78 _ancsGetAppAttribute: the app ID must be NUL-terminated
 * within 64 bytes, otherwise the request is dropped. */
/* 2.3.0.24 0x4d76a2 (AncsGetAppAttribute): profile_ancc.c log lines only */
void audio_ble_ancc_get_app_attribute_4bebc4(uint32_t handle_list,const char *app_id){
    const uint8_t *handles=(const uint8_t *)(uintptr_t)handle_list;
    uint8_t packet[67];
    uint16_t length=0u;
    if(app_id==0||rd16(handles+4u)==0u)return;
    packet[0]=1u;
    while(length<64u&&app_id[length]!='\0')length++;
    if(length>=64u){
        static const char msg[]="ANCS app identifier missing terminator";
        static const char msg_short[]="[ble.ancc]ANCS app identifier missing terminator";
        if(audio_log_flags()&2u)
            audio_log_extended(2u,module,path,"_ancsGetAppAttribute",G2_FW_SINCE(2, 3, 0, 24, 334u, G2_FW_SINCE(2, 2, 9, 22, 326u, 322u)),msg);
        if((audio_log_flags()&1u)||(audio_log_flags()&4u))
            (void)compressed_log_output(0x08000000u,msg_short,msg_short);
        return;
    }
    length++;
    (void)audio_queue_copy_bytes(packet+1u,app_id,length);
    packet[length+1u]=0u;
    audio_ble_attc_write_request(audio_ble_ancc_state[0],rd16(handles+4u),(uint16_t)(length+2u),packet);
}

#else
void audio_ble_ancc_get_app_attribute_4bebc4(uint32_t handle_list,const char *app_id){
    const uint8_t *handles=(const uint8_t *)(uintptr_t)handle_list;
    uint8_t packet[258];
    uint16_t control=rd16(handles+4u);
    if(control==0u)return;
    uint8_t length=0u;
    packet[0]=1u;
    do {length=(uint8_t)(length+1u);} while(app_id[(uint8_t)(length-1u)]!='\0');
    if(length<63u)
        (void)audio_queue_copy_bytes(packet+1u,app_id,length);
    packet[(uint32_t)length+1u]=0u;
    audio_ble_attc_write_request(audio_ble_ancc_state[0],rd16(handles+4u),(uint16_t)(length+2u),packet);
}

#endif
/* 2.3.0.24 0x4d7840 (_rxSyncEventCallback): profile_ancc.c log lines only */
uint32_t audio_ble_ancc_rx_sync_callback_4bed0e(uint32_t status){
    static const char status_msg[]="SyncStatus = %d";
    static const char status_short[]="[ble.ancc]SyncStatus = %d";
    if(audio_log_flags()&2u)
        audio_log_extended(4u,module,path,"_rxSyncEventCallback",G2_FW_SINCE(2, 3, 0, 24, 0x188u, G2_FW_SINCE(2, 2, 9, 22, 0x180u, G2_FW_SINCE(2, 2, 7, 14, 0x17cu, 0x174u))),status_msg,status);
    if((audio_log_flags()&1u)||(audio_log_flags()&4u))
        (void)compressed_log_output(0x10400000u,status_short,status_short,status);
    if(status!=0u){
        static const char error[]="!!!!!!!!!!!!!!!Dual-Glasses Communication ERROR = %d!!!!!!!!!!!!!!!";
        static const char error_short[]="[ble.ancc]!!!!!!!!!!!!!!!Dual-Glasses Communication ERROR = %d!!!!!!!!!!!!!!!";
        if(audio_log_flags()&2u)
            audio_log_extended(1u,module,path,"_rxSyncEventCallback",G2_FW_SINCE(2, 3, 0, 24, 0x18au, G2_FW_SINCE(2, 2, 9, 22, 0x182u, G2_FW_SINCE(2, 2, 7, 14, 0x17eu, 0x176u))),error,status);
        if((audio_log_flags()&1u)||(audio_log_flags()&4u))
            (void)compressed_log_output(0x04400000u,error_short,error_short,status);
    }
    return status;
}
