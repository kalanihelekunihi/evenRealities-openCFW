/* Native _CopyRecListFromNvmToRam 0x4795dc; 10 flash records, 256B stride. */
#include <stdint.h>
#include "../../include/g2_fw_version.h"
extern const uint8_t audio_ble_privacy_nvm_records[10u*256u]; /* NVM 0x7ff000 */
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);
extern void audio_ble_privacy_cache_maintenance(const void *,uint8_t); /* 0x475014 */
extern void *audio_queue_copy_bytes(void *,const void *,uint32_t); /* 0x439be4 */
extern uint32_t audio_ble_privacy_rewrite_record(uint8_t *); /* 0x479b74 */
extern void audio_dump_hex(const char *,uint32_t,const uint8_t *,uint32_t);
static const uint8_t zero_irk[16]={0}; /* ROM 0x784fa0 */
static const char module[]="ble.smpdb";
static const char source[]=G2_STOCK_ROOT "\\third_party\\cordio\\ble-profiles\\sources\\apps\\app\\common\\app_db.c";
static const char function[]="_CopyRecListFromNvmToRam";
static const char start[]="_CopyRecListFromNvmToRam: Starting to load records from Flash";
static const char start_short[]="[ble.smpdb]_CopyRecListFromNvmToRam: Starting to load records from Flash";
#if G2_FW_AT_LEAST(2, 2, 9, 22)
static const char empty[]="_CopyRecListFromNvmToRam: EMPTY nvm[%d] (addr all-0/all-F), stopping load";
static const char empty_short[]="[ble.smpdb]_CopyRecListFromNvmToRam: EMPTY nvm[%d] (addr all-0/all-F), stopping load";
static const char skip[]="_CopyRecListFromNvmToRam: SKIP nvm[%d] %02X:%02X:%02X:%02X:%02X:%02X t=%d v=%d k=0x%02x";
static const char skip_short[]="[ble.smpdb]_CopyRecListFromNvmToRam: SKIP nvm[%d] %02X:%02X:%02X:%02X:%02X:%02X t=%d v=%d k=0x%02x";
#else
static const char empty[]="_CopyRecListFromNvmToRam: Found empty record[%d], stopping load";
static const char empty_short[]="[ble.smpdb]_CopyRecListFromNvmToRam: Found empty record[%d], stopping load";
static const char skip[]="_CopyRecListFromNvmToRam: Skipping invalid record[%d] - valid=%d, keyMask=0x%02x";
static const char skip_short[]="[ble.smpdb]_CopyRecListFromNvmToRam: Skipping invalid record[%d] - valid=%d, keyMask=0x%02x";
#endif
static const char mismatch[]="_CopyRecListFromNvmToRam: Fixing keyValidMask mismatch for record - stored=0x%02x, actual=0x%02x";
static const char mismatch_short[]="[ble.smpdb]_CopyRecListFromNvmToRam: Fixing keyValidMask mismatch for record - stored=0x%02x, actual=0x%02x";
static const char irk[]="_CopyRecListFromNvmToRam: Record[%d] has IRK - KeyMask=0x%02x";
static const char irk_short[]="[ble.smpdb]_CopyRecListFromNvmToRam: Record[%d] has IRK - KeyMask=0x%02x";
#if G2_FW_AT_LEAST(2, 2, 9, 22)
static const char loaded[]="_CopyRecListFromNvmToRam: LOAD nvm[%d] %02X:%02X:%02X:%02X:%02X:%02X t=%d k=0x%02x ts=%lu";
static const char loaded_short[]="[ble.smpdb]_CopyRecListFromNvmToRam: LOAD nvm[%d] %02X:%02X:%02X:%02X:%02X:%02X t=%d k=0x%02x ts=%lu";
static const char summary[]="_CopyRecListFromNvmToRam: loaded %d record(s) from NVM (scanned %d slot(s) of %d)";
static const char summary_short[]="[ble.smpdb]_CopyRecListFromNvmToRam: loaded %d record(s) from NVM (scanned %d slot(s) of %d)";
static const char lru[]="_CopyRecListFromNvmToRam: LRU counter restored to %lu (max persisted ts)";
static const char lru_short[]="[ble.smpdb]_CopyRecListFromNvmToRam: LRU counter restored to %lu (max persisted ts)";
static const char near_overflow[]="_CopyRecListFromNvmToRam: restored counter %lu near overflow, renumbering loaded records";
static const char near_overflow_short[]="[ble.smpdb]_CopyRecListFromNvmToRam: restored counter %lu near overflow, renumbering loaded records";
extern uint32_t audio_ble_pair_timestamp_counter_20074344; /* 2.2.9.22 RAM 0x20076580 */
extern void audio_ble_pair_timestamp_reset_all(void); /* AppDbResetAllTimestamps 2.2.9.22 0x484168 */
extern uint8_t app_db_record_slot_free(const uint8_t *); /* 2.2.9.22 0x480e48 */
extern uint8_t app_db_record_fields_sane(const uint8_t *); /* 2.2.9.22 0x480d00 */
#else
static const char loaded[]="_CopyRecListFromNvmToRam: Loaded record[%d] with keys=0x%02x, valid=%d, addr=%02X:%02X:%02X:%02X:%02X:%02X";
static const char loaded_short[]="[ble.smpdb]_CopyRecListFromNvmToRam: Loaded record[%d] with keys=0x%02x, valid=%d, addr=%02X:%02X:%02X:%02X:%02X:%02X";
static const char summary[]="_CopyRecListFromNvmToRam: Loaded %d valid records from Flash";
static const char summary_short[]="[ble.smpdb]_CopyRecListFromNvmToRam: Loaded %d valid records from Flash";
#endif
static const char peer_irk[]="Peer IRK";
static int has_bytes(const uint8_t *p) {
    for(uint32_t i=0;i<16u;i++) if(p[i]!=zero_irk[i]) return 1;
    return 0;
}
static void clear_row(uint8_t *p) { for(uint32_t i=0;i<200u;i++) p[i]=0u; }
static int extended(void) { return (audio_log_flags()&2u)!=0u; }
static int compact(void) {
    uint32_t p=audio_log_flags();
    return (p&1u)!=0u || (audio_log_flags()&4u)!=0u;
}
#if G2_FW_AT_LEAST(2, 2, 7, 14)
extern uint8_t app_db_persist_record_at_slot(const uint8_t *,uint8_t,const char *); /* 0x47af08 */
extern uint32_t audio_ble_privacy_compare_address(const uint8_t *,const uint8_t *); /* BdaCmp */
static const char dup[]="_CopyRecListFromNvmToRam: Duplicate identity %02X:%02X:%02X:%02X:%02X:%02X at NVM index %d and %d, invalidating index %d";
static const char dup_short[]="[ble.smpdb]_CopyRecListFromNvmToRam: Duplicate identity %02X:%02X:%02X:%02X:%02X:%02X at NVM index %d and %d, invalidating index %d";
/* 2.2.7.14 0x47a4d0 _CopyRecListFromNvmToRam: key-mask fixes go through the slot writer, and a second
 * NVM record with the same identity invalidates the older one (by timestamp +0xc4) in RAM and NVM.
 * 2.2.9.22 0x480694: new SKIP/LOAD/EMPTY/summary logs, then the LRU counter is restored from the
 * newest timestamp among sane, non-free NVM slots and renumbered when it is near overflow. */
void audio_ble_privacy_load_rows(uint8_t *destination) {
    uint8_t *const base=destination;
    uint8_t record[200];
    uint32_t valid_count=0u;
    const uint8_t *flash=audio_ble_privacy_nvm_records;
    if(extended()) audio_log_extended(4u,module,source,function,G2_FW_SINCE(2, 2, 10, 10, 452u, G2_FW_SINCE(2, 2, 9, 22, 450u, 349u)),start);
    if(compact()) (void)compressed_log_output(0x10000000u,start_short,start_short);
    audio_ble_privacy_cache_maintenance(0,1u);
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    uint8_t index;
    for(index=0;index<10u;index++,flash+=256u,destination+=200u) {
#else
    for(uint8_t index=0;index<10u;index++,flash+=256u,destination+=200u) {
#endif
        (void)audio_queue_copy_bytes(record,flash,200u);
        uint32_t id=*(const uint32_t *)(const void *)record;
        if(id==UINT32_MAX || id==0u) {
            if(extended()) audio_log_extended(4u,module,source,function,G2_FW_SINCE(2, 2, 10, 10, 594u, G2_FW_SINCE(2, 2, 9, 22, 592u, 480u)),empty,index);
            if(compact()) (void)compressed_log_output(0x10400000u,empty_short,empty_short,index);
            break;
        }
        if(record[0x30u]==1u) {
            uint8_t mask=(uint8_t)((has_bytes(record+0x34u)?1u:0u)
                        |(has_bytes(record+0x50u)?2u:0u)
                        |(has_bytes(record+7u)?4u:0u)
                        |(has_bytes(record+0x1eu)?8u:0u));
            if(extended()) audio_log_extended(4u,module,source,function,G2_FW_SINCE(2, 2, 10, 10, 485u, G2_FW_SINCE(2, 2, 9, 22, 483u, 382u)),mismatch,record[0x2eu],mask);
            if(compact()) (void)compressed_log_output(0x10800000u,mismatch_short,mismatch_short,record[0x2eu],mask);
            if(record[0x2eu]!=mask) {
                record[0x2eu]=mask;
                (void)app_db_persist_record_at_slot(record,index,"_CopyRecListFromNvmToRam: keyValidMask fix");
            }
        }
        if(record[0x30u]!=1u || record[0x2eu]==0u) {
#if G2_FW_AT_LEAST(2, 2, 9, 22)
            if(extended()) audio_log_extended(4u,module,source,function,G2_FW_SINCE(2, 2, 10, 10, 582u, 580u),skip,index,
                record[5],record[4],record[3],record[2],record[1],record[0],record[6u],record[0x30u],record[0x2eu]);
            if(compact()) (void)compressed_log_output(0x12800000u,skip_short,skip_short,index,
                record[5],record[4],record[3],record[2],record[1],record[0],record[6u],record[0x30u],record[0x2eu]);
#else
            if(extended()) audio_log_extended(4u,module,source,function,470u,skip,index,record[0x30u],record[0x2eu]);
            if(compact()) (void)compressed_log_output(0x10c00000u,skip_short,skip_short,index,record[0x30u],record[0x2eu]);
#endif
            clear_row(destination);
            destination[0x2fu]=0u;
            destination[0x30u]=0u;
            continue;
        }
        (void)audio_queue_copy_bytes(destination,record,200u);
        destination[0x2fu]=1u;
        destination[0x30u]=1u;
        uint8_t *other=0;
        uint8_t other_index=0u;
        for(uint8_t j=0u;j<index;j++) {
            uint8_t *row=base+(uint32_t)j*200u;
            if(row[0x2fu]!=0u && row[0x30u]!=0u && row[6u]==destination[6u]
               && audio_ble_privacy_compare_address(row,destination)!=0u) {
                other=row; other_index=j; break;
            }
        }
        if(other!=0) {
            uint8_t *loser=other;
            uint8_t loser_index=other_index;
            if(*(const uint32_t *)(const void *)(destination+0xc4u)<*(const uint32_t *)(const void *)(other+0xc4u)) {
                loser=destination; loser_index=index;
            }
            if(extended()) audio_log_extended(2u,module,source,function,G2_FW_SINCE(2, 2, 10, 10, 536u, G2_FW_SINCE(2, 2, 9, 22, 534u, 433u)),dup,
                destination[5],destination[4],destination[3],destination[2],destination[1],destination[0],
                other_index,index,loser_index);
            if(compact()) (void)compressed_log_output(0x0a400000u,dup_short,dup_short,
                destination[5],destination[4],destination[3],destination[2],destination[1],destination[0],
                other_index,index,loser_index);
            loser[0x30u]=0u;
            loser[0x2fu]=0u;
            (void)app_db_persist_record_at_slot(loser,loser_index,"_CopyRecListFromNvmToRam: dedup invalidate");
            if(loser==destination) {
                clear_row(destination);
                continue;
            }
        }
        if(extended()) audio_log_extended(4u,module,source,function,G2_FW_SINCE(2, 2, 10, 10, 555u, G2_FW_SINCE(2, 2, 9, 22, 553u, 452u)),irk,index,record[0x2eu]);
        if(compact()) (void)compressed_log_output(0x10800000u,irk_short,irk_short,index,record[0x2eu]);
        if((record[0x2eu]&4u)!=0u) audio_dump_hex(peer_irk,16u,destination+7u,16u);
#if G2_FW_AT_LEAST(2, 2, 9, 22)
        {
            uint32_t stamp=*(const uint32_t *)(const void *)(record+0xc4u);
            if(extended()) audio_log_extended(4u,module,source,function,G2_FW_SINCE(2, 2, 10, 10, 568u, 566u),loaded,index,
                destination[5],destination[4],destination[3],destination[2],destination[1],destination[0],destination[6],record[0x2eu],stamp);
            if(compact()) (void)compressed_log_output(0x12800000u,loaded_short,loaded_short,index,
                destination[5],destination[4],destination[3],destination[2],destination[1],destination[0],destination[6],record[0x2eu],stamp);
        }
#else
        if(extended()) audio_log_extended(4u,module,source,function,462u,loaded,index,record[0x2eu],record[0x30u],destination[5],destination[4],destination[3],destination[2],destination[1],destination[0]);
        if(compact()) (void)compressed_log_output(0x12400000u,loaded_short,loaded_short,index,record[0x2eu],record[0x30u],destination[5],destination[4],destination[3],destination[2],destination[1],destination[0]);
#endif
        valid_count++;
    }
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    if(extended()) audio_log_extended(4u,module,source,function,G2_FW_SINCE(2, 2, 10, 10, 600u, 598u),summary,(uint8_t)valid_count,index,10);
    if(compact()) (void)compressed_log_output(0x10c00000u,summary_short,summary_short,(uint8_t)valid_count,index,10);
    {
        uint32_t newest=0u;
        audio_ble_privacy_cache_maintenance(0,1u);
        for(uint8_t i=0u;i<10u;i++) {
            const uint8_t *slot=audio_ble_privacy_nvm_records+(uint32_t)i*256u;
            if(app_db_record_slot_free(slot)) continue;
            if(!app_db_record_fields_sane(slot)) continue;
            uint32_t stamp=*(const uint32_t *)(const void *)(slot+0xc4u);
            if(newest<stamp) newest=stamp;
        }
        audio_ble_pair_timestamp_counter_20074344=newest;
        if(extended()) audio_log_extended(4u,module,source,function,G2_FW_SINCE(2, 2, 10, 10, 632u, 630u),lru,audio_ble_pair_timestamp_counter_20074344);
        if(compact()) (void)compressed_log_output(0x10400000u,lru_short,lru_short,audio_ble_pair_timestamp_counter_20074344);
        if(audio_ble_pair_timestamp_counter_20074344>=0xffffffebu) {
            if(extended()) audio_log_extended(2u,module,source,function,G2_FW_SINCE(2, 2, 10, 10, 643u, 641u),near_overflow,audio_ble_pair_timestamp_counter_20074344);
            if(compact()) (void)compressed_log_output(0x08400000u,near_overflow_short,near_overflow_short,audio_ble_pair_timestamp_counter_20074344);
            audio_ble_pair_timestamp_reset_all();
        }
    }
#else
    if(extended()) audio_log_extended(4u,module,source,function,485u,summary,(uint8_t)valid_count);
    if(compact()) (void)compressed_log_output(0x10400000u,summary_short,summary_short,(uint8_t)valid_count);
#endif
}
#else
/* Stock 0x4795DC (FUN_004795dc, _CopyRecListFromNvmToRam) */
void audio_ble_privacy_load_rows(uint8_t *destination) {
    uint8_t record[200];
    uint8_t valid_count=0u;
    if(extended()) audio_log_extended(4u,module,source,function,0x13au,start);
    if(compact()) (void)compressed_log_output(0x10000000u,start_short,start_short);
    audio_ble_privacy_cache_maintenance(0,1u);
    for(uint8_t index=0;index<10u;index++) {
        const uint8_t *flash=audio_ble_privacy_nvm_records+(uint32_t)index*256u;
        (void)audio_queue_copy_bytes(record,flash,200u);
        uint32_t id=*(const uint32_t *)(const void *)record;
        if(id==0u || id==UINT32_MAX) {
            if(extended()) audio_log_extended(4u,module,source,function,0x188u,empty,index);
            if(compact()) (void)compressed_log_output(0x10400000u,empty_short,empty_short,index);
            break;
        }
        if(record[0x30u]==1u) {
            uint8_t mask=(uint8_t)((has_bytes(record+0x34u)?1u:0u)
                        |(has_bytes(record+0x50u)?2u:0u)
                        |(has_bytes(record+7u)?4u:0u)
                        |(has_bytes(record+0x1eu)?8u:0u));
            if(extended()) audio_log_extended(4u,module,source,function,0x15bu,mismatch,record[0x2eu],mask);
            if(compact()) (void)compressed_log_output(0x10800000u,mismatch_short,mismatch_short,record[0x2eu],mask);
            if(record[0x2eu]!=mask) {
                record[0x2eu]=mask;
                (void)audio_ble_privacy_rewrite_record(record);
            }
        }
        if(record[0x30u]==1u && record[0x2eu]!=0u) {
            (void)audio_queue_copy_bytes(destination,record,200u);
            destination[0x2fu]=1u;
            destination[0x30u]=1u;
            if(extended()) audio_log_extended(4u,module,source,function,0x16cu,irk,index,record[0x2eu]);
            if(compact()) (void)compressed_log_output(0x10800000u,irk_short,irk_short,index,record[0x2eu]);
            if((record[0x2eu]&4u)!=0u) audio_dump_hex(peer_irk,16u,destination+7u,16u);
            if(extended()) audio_log_extended(4u,module,source,function,0x176u,loaded,index,record[0x2eu],record[0x30u],destination[5],destination[4],destination[3],destination[2],destination[1],destination[0]);
            if(compact()) (void)compressed_log_output(0x12400000u,loaded_short,loaded_short,index,record[0x2eu],record[0x30u],destination[5],destination[4],destination[3],destination[2],destination[1],destination[0]);
            valid_count=(uint8_t)(valid_count+1u);
        } else {
            if(extended()) audio_log_extended(4u,module,source,function,0x17eu,skip,index,record[0x30u],record[0x2eu]);
            if(compact()) (void)compressed_log_output(0x10c00000u,skip_short,skip_short,index,record[0x30u],record[0x2eu]);
            clear_row(destination);
            destination[0x2fu]=0u;
            destination[0x30u]=0u;
        }
        destination+=200u;
    }
    if(extended()) audio_log_extended(4u,module,source,function,0x18du,summary,valid_count);
    if(compact()) (void)compressed_log_output(0x10400000u,summary_short,summary_short,valid_count);
}
#endif
