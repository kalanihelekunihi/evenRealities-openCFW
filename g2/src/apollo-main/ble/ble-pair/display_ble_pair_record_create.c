/* Native AppDbNewRecord 0x47a71c and oldest-record lookup 0x47a6b4. */
#include <stdint.h>
#include "../../include/g2_fw_version.h"
extern uint8_t audio_ble_privacy_rows[10u*200u]; /* live RAM 0x20067a30 */
extern uint32_t audio_ble_pair_timestamp_counter_20074344;
#if G2_FW_AT_LEAST(2, 2, 9, 22)
extern uint32_t app_db_next_timestamp(void); /* _dbNextTimestamp 2.2.9.22 0x47f518 */
#define APP_DB_NEXT_STAMP() app_db_next_timestamp()
#else
#define APP_DB_NEXT_STAMP() (++audio_ble_pair_timestamp_counter_20074344)
#endif
extern uint8_t audio_ble_pair_count(uint8_t);
extern uint8_t DmHostAddrType(uint8_t);
extern void DmPrivRemDevFromResList(uint8_t,const uint8_t *,uint16_t);
extern void audio_ble_pair_record_clear_full(uint8_t *); /* 0x47a47c: bl at 0x47a7b2, after DmPrivRemDevFromResList 0x47a7ac and before the zero fill 0x47a7d6 */
extern uint8_t app_db_delete_record(uint8_t *); /* AppDbDeleteRecord 0x47bb48 (2.2.7.14) */
extern void audio_uart_buffer_zero(void *,uint32_t,uint32_t);
extern void *audio_queue_copy_bytes(void *,const void *,uint32_t);
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);
static uint32_t timestamp(const uint8_t *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static void put_timestamp(uint8_t *p,uint32_t x){p[0]=(uint8_t)x;p[1]=(uint8_t)(x>>8);p[2]=(uint8_t)(x>>16);p[3]=(uint8_t)(x>>24);}
uint8_t *audio_ble_pair_oldest_for_role_47a6b4(uint8_t role){
    uint8_t *oldest=0;
    uint32_t minimum=UINT32_MAX;
    for(uint32_t i=0;i<10u;i++){
        uint8_t *row=audio_ble_privacy_rows+i*200u;
        if(row[0x2fu]!=0u && row[0x30u]!=0u && row[0xc3u]==role){
            const uint32_t value=timestamp(row+0xc4u);
            if(value<minimum){minimum=value;oldest=row;}
        }
    }
    return oldest;
}
static const char module[]="ble.smpdb";
static const char path[]=G2_STOCK_ROOT "\\third_party\\cordio\\ble-profiles\\sources\\apps\\app\\common\\app_db.c";
static const char function_name[]="AppDbNewRecord";
static void full_log(uint8_t role){
    static const char plain[]="Database full for role: %s. Deleting the oldest record.";
    static const char compact[]="[ble.smpdb]Database full for role: %s. Deleting the oldest record.";
    const char *name=role?"Master":"Slave";
    if((audio_log_flags()&2u)!=0u)
        audio_log_extended(4u,module,path,function_name,G2_FW_SINCE(2, 2, 10, 10, 1648u, G2_FW_SINCE(2, 2, 9, 22, 1629u, G2_FW_SINCE(2, 2, 7, 14, 1270u, 0x396u))),plain,name);
    if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
        (void)compressed_log_output(0x10400000u,compact,compact,name);
}
static void no_slot_log(void){
    static const char plain[]="AppDbNewRecord: No free slots available in the entire database.";
    static const char compact[]="[ble.smpdb]AppDbNewRecord: No free slots available in the entire database.";
    /* 2.2.9.22: raised to an error (level 1). */
    if((audio_log_flags()&2u)!=0u)
        audio_log_extended(G2_FW_SINCE(2, 2, 9, 22, 1u, 4u),module,path,function_name,
                           G2_FW_SINCE(2, 2, 10, 10, 1694u, G2_FW_SINCE(2, 2, 9, 22, 1675u, G2_FW_SINCE(2, 2, 7, 14, 1311u, 0x3b3u))),plain);
    if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
        (void)compressed_log_output(G2_FW_SINCE(2, 2, 9, 22, 0x04000000u, 0x10000000u),compact,compact);
}
/* 2.2.9.22 0x482550: lines +359/+364, no-slot log is an error, stamp from _dbNextTimestamp. */
uint8_t *audio_ble_pair_record_create_47a71c(uint8_t type,const uint8_t *address,uint8_t role){
    if(audio_ble_pair_count(role)>4u){
        full_log(role);
        uint8_t *oldest=audio_ble_pair_oldest_for_role_47a6b4(role);
#if G2_FW_AT_LEAST(2, 2, 7, 14)
        /* 2.2.7.14 0x47bfe0: the victim leaves the resolving list only after AppDbDeleteRecord
         * 0x47bb48 confirmed NVM; otherwise no new record is handed out. */
        if(oldest!=0){
            if(app_db_delete_record(oldest)==0u){
                static const char plain[]="AppDbNewRecord: LRU eviction failed (NVM not confirmed) - aborting allocation, refusing new record";
                static const char compact[]="[ble.smpdb]AppDbNewRecord: LRU eviction failed (NVM not confirmed) - aborting allocation, refusing new record";
                if((audio_log_flags()&2u)!=0u)
                    audio_log_extended(1u,module,path,function_name,G2_FW_SINCE(2, 2, 10, 10, 1666u, G2_FW_SINCE(2, 2, 9, 22, 1647u, 1288u)),plain);
                if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
                    (void)compressed_log_output(0x04000000u,compact,compact);
                return 0;
            }
            DmPrivRemDevFromResList(oldest[6],oldest,0u);
        }
#else
        if(oldest!=0){
            DmPrivRemDevFromResList(oldest[6],oldest,0u);
            audio_ble_pair_record_clear_full(oldest);
        }
#endif
    }
    for(uint32_t i=0;i<10u;i++){
        uint8_t *row=audio_ble_privacy_rows+i*200u;
        if(row[0x2fu]!=0u)continue;
        audio_uart_buffer_zero(row,200u,0u);
        row[0x2fu]=1u;
        row[6]=DmHostAddrType(type);
        (void)audio_queue_copy_bytes(row,address,6u);
        row[0xc3u]=role;
        put_timestamp(row+0xc4u,APP_DB_NEXT_STAMP());
        return row;
    }
    no_slot_log();
    return 0;
}
