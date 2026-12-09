/* Native AppDbShowAllRecordsStatus 0x47bc30: MRAM census and diagnostics. */
#include <stdint.h>
#include "../../include/g2_fw_version.h"
extern const uint8_t audio_ble_mram_records_7ff000[10u*256u]; /* mapped product MRAM */
extern uint32_t audio_ble_pair_timestamp_counter_20074344;
extern void audio_ble_privacy_cache_maintenance(const void *,uint8_t); /* selected 0x475014 */
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);
static const char module[]="ble.smpdb";
static const char path[]=G2_STOCK_ROOT "\\third_party\\cordio\\ble-profiles\\sources\\apps\\app\\common\\app_db.c";
static const char function[]="AppDbShowAllRecordsStatus";
#define LOG(level,line,mask,plain,compact,...) do { \
 if(audio_log_flags()&2u)audio_log_extended(level,module,path,function,line,plain,##__VA_ARGS__); \
 if((audio_log_flags()&1u)||(audio_log_flags()&4u)) \
  (void)compressed_log_output(mask,compact,compact,##__VA_ARGS__); \
} while(0)
#if !G2_FW_AT_LEAST(2, 2, 9, 22) /* 2.2.9.22 reads the stamp word directly */
static uint32_t word(const uint8_t *p) {
    return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);
}
#endif
#if G2_FW_AT_LEAST(2, 2, 9, 22)
extern uint8_t app_db_record_slot_free(const uint8_t *); /* 2.2.9.22 0x480e48 */
extern uint8_t app_db_record_keys_blank(const uint8_t *); /* 2.2.9.22 0x480dd6 */
/* 2.2.9.22 0x483d68 AppDbShowAllRecordsStatus: per-slot keydb NVM dump with flags
 * f = occupied(8)|valid(4)|inUse(2)|+0xc3(1), then occupied/valid/zombie/free census and LRU ends.
 * 2.2.10.10 0x485098; tail 0x485340 (lru/dump-end logs) same code as 2.2.9.22 0x484010, lines 2919/2921 only. */
void audio_ble_pair_complete_commit(void) {
    LOG(4u,G2_FW_SINCE(2, 2, 10, 10, 2845u, 2812u),0x10800000u,"=== keydb NVM dump === slots=%d tsCounter=%lu",
        "[ble.smpdb]=== keydb NVM dump === slots=%d tsCounter=%lu",10,audio_ble_pair_timestamp_counter_20074344);
    const uint8_t *const base=audio_ble_mram_records_7ff000;
    int valid=0,occupied=0,zombie=0,free_slots=0;
    uint32_t oldest=UINT32_MAX,newest=0u;
    int oldest_index=0,newest_index=0;
    audio_ble_privacy_cache_maintenance(0,1u);
    for(int index=0;index<10;index++) {
        const uint8_t *row=base+((uint32_t)index<<8);
        uint8_t all_zero=1u,all_ff=1u;
        for(int j=0;j<6;j++) {
            if(row[j]!=0u) all_zero=0u;
            if(row[j]!=0xffu) all_ff=0u;
        }
        uint8_t used=(uint8_t)((all_zero|all_ff)==0u);
        if(used) occupied++;
        if(app_db_record_slot_free(row)) free_slots++;
        if(used && (row[0x30u]==0u || app_db_record_keys_blank(row))) zombie++;
        uint8_t flags=(uint8_t)((used?8u:0u)|(row[0x30u]?4u:0u)|(row[0x2fu]?2u:0u)|(row[0xc3u]?1u:0u));
        uint32_t timestamp=*(const uint32_t *)(const void *)(row+0xc4u);
        LOG(4u,G2_FW_SINCE(2, 2, 10, 10, 2893u, 2860u),0x12800000u,"slot[%d] f=0x%02x k=0x%02x ts=%lu %02X:%02X:%02X:%02X:%02X:%02X",
            "[ble.smpdb]slot[%d] f=0x%02x k=0x%02x ts=%lu %02X:%02X:%02X:%02X:%02X:%02X",
            index,flags,row[0x2eu],timestamp,row[5],row[4],row[3],row[2],row[1],row[0]);
        if(row[0x30u]==0u || row[0x2fu]==0u) continue;
        valid++;
        if(*(const uint32_t *)(const void *)(row+0xc4u)<oldest) {
            oldest=*(const uint32_t *)(const void *)(row+0xc4u); oldest_index=index;
        }
        if(newest<*(const uint32_t *)(const void *)(row+0xc4u)) {
            newest=*(const uint32_t *)(const void *)(row+0xc4u); newest_index=index;
        }
    }
    LOG(4u,G2_FW_SINCE(2, 2, 10, 10, 2913u, 2880u),0x11800000u,"keydb summary: occupied=%d/%d valid=%d zombie=%d free=%d %s",
        "[ble.smpdb]keydb summary: occupied=%d/%d valid=%d zombie=%d free=%d %s",
        occupied,10,valid,zombie,free_slots,free_slots==0?"-> NVM FULL, next new addr will EVICT":"");
    if(valid>=1)
        LOG(4u,G2_FW_SINCE(2, 2, 10, 10, 2919u, 2886u),0x11000000u,"keydb lru: oldest=slot[%d] ts=%lu newest=slot[%d] ts=%lu",
            "[ble.smpdb]keydb lru: oldest=slot[%d] ts=%lu newest=slot[%d] ts=%lu",
            oldest_index,oldest,newest_index,newest);
    LOG(4u,G2_FW_SINCE(2, 2, 10, 10, 2921u, 2888u),0x10000000u,"=== keydb NVM dump end ===","[ble.smpdb]=== keydb NVM dump end ===");
}
#else
/* Stock 0x47BC30 (FUN_0047bc30, AppDbShowAllRecordsStatus) */
void audio_ble_pair_complete_commit(void) {
    LOG(4u,G2_FW_SINCE(2, 2, 7, 14, 0x97au, 0x7d3u),0x10000000u,"=== AppDbShowAllRecordsStatus ===",
        "[ble.smpdb]=== AppDbShowAllRecordsStatus ===");
    LOG(4u,G2_FW_SINCE(2, 2, 7, 14, 0x97bu, 0x7d4u),0x10400000u,"Total records: %d",
        "[ble.smpdb]Total records: %d",10u);
    LOG(4u,G2_FW_SINCE(2, 2, 7, 14, 0x97cu, 0x7d5u),0x10400000u,"Global timestamp counter: %lu",
        "[ble.smpdb]Global timestamp counter: %lu",audio_ble_pair_timestamp_counter_20074344);
    uint32_t oldest=UINT32_MAX,newest=0u,count=0u,min_index=0u,max_index=0u;
    audio_ble_privacy_cache_maintenance(0,1u);
    for(uint32_t index=0u;index<10u;index++) {
        const uint8_t *row=audio_ble_mram_records_7ff000+index*256u;
        uint32_t timestamp=word(row+0xc4u);
        if(!row[0x30u]||!row[0x2fu]) {
            if(!row[0x2fu])
                LOG(4u,G2_FW_SINCE(2, 2, 7, 14, 0x99eu, 0x7f7u),0x10800000u,
                    "Record[%d]: Valid=FALSE, InUse=FALSE, Timestamp=%lu",
                    "[ble.smpdb]Record[%d]: Valid=FALSE, InUse=FALSE, Timestamp=%lu",index,timestamp);
            else
                LOG(4u,G2_FW_SINCE(2, 2, 7, 14, 0x99bu, 0x7f4u),0x10800000u,
                    "Record[%d]: Valid=FALSE, InUse=TRUE, Timestamp=%lu",
                    "[ble.smpdb]Record[%d]: Valid=FALSE, InUse=TRUE, Timestamp=%lu",index,timestamp);
            continue;
        }
        count++;
        LOG(4u,G2_FW_SINCE(2, 2, 7, 14, 0x98bu, 0x7e4u),0x10c00000u,
            "Record[%d]: Valid=TRUE, InUse=TRUE, Timestamp=%lu, KeyMask=0x%02x",
            "[ble.smpdb]Record[%d]: Valid=TRUE, InUse=TRUE, Timestamp=%lu, KeyMask=0x%02x",
            index,timestamp,row[0x2eu]);
        LOG(4u,G2_FW_SINCE(2, 2, 7, 14, 0x98eu, 0x7e7u),0x11c00000u,
            "  Device: %02X:%02X:%02X:%02X:%02X:%02X (Type=%d)",
            "[ble.smpdb]  Device: %02X:%02X:%02X:%02X:%02X:%02X (Type=%d)",
            row[5],row[4],row[3],row[2],row[1],row[0],row[6]);
        if(timestamp<oldest) {oldest=timestamp;min_index=index;}
        if(timestamp>newest) {newest=timestamp;max_index=index;}
    }
    LOG(4u,G2_FW_SINCE(2, 2, 7, 14, 0x9a2u, 0x7fbu),0x10800000u,"Valid records: %d/%d",
        "[ble.smpdb]Valid records: %d/%d",count,10u);
    if(count) {
        LOG(4u,G2_FW_SINCE(2, 2, 7, 14, 0x9a4u, 0x7fdu),0x10800000u,"Oldest record: [%d] with timestamp %lu",
            "[ble.smpdb]Oldest record: [%d] with timestamp %lu",min_index,oldest);
        LOG(4u,G2_FW_SINCE(2, 2, 7, 14, 0x9a5u, 0x7feu),0x10800000u,"Newest record: [%d] with timestamp %lu",
            "[ble.smpdb]Newest record: [%d] with timestamp %lu",max_index,newest);
    }
    LOG(4u,G2_FW_SINCE(2, 2, 7, 14, 0x9a7u, 0x800u),0x10000000u,"=== End AppDbShowAllRecordsStatus ===",
        "[ble.smpdb]=== End AppDbShowAllRecordsStatus ===");
}
#endif
