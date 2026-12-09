/* Native AppDbClearRecordByMacAddr 0x47b59c and its RAM lookup/clear children. */
#include <stdint.h>
#include "../../include/g2_fw_version.h"
#include "../ble-diag/ble_diag_stats.h"
extern uint8_t app_db_delete_record(uint8_t *); /* AppDbDeleteRecord 0x47bb48 (2.2.7.14) */
extern uint8_t audio_ble_privacy_rows[10u*200u];
extern uint32_t audio_ble_pair_timestamp_counter_20074344;
extern uint8_t DmHostAddrType(uint8_t);
extern uint32_t audio_ble_privacy_compare_address(const uint8_t *,const uint8_t *);
extern uint32_t audio_ble_privacy_rewrite_record(uint8_t *);
extern uint8_t audio_ble_pair_record_validate(uint8_t *);
extern void DmPrivRemDevFromResList(uint8_t,const uint8_t *,uint8_t);
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);
static const char module[]="ble.smpdb";
static const char path[]=G2_STOCK_ROOT "\\third_party\\cordio\\ble-profiles\\sources\\apps\\app\\common\\app_db.c";
static const char function[]="AppDbClearRecordByMacAddr";
#define LOG(level,line,plain,compact) do { \
 if(audio_log_flags()&2u)audio_log_extended(level,module,path,function,line,plain); \
 if((audio_log_flags()&1u)||(audio_log_flags()&4u)) \
  (void)compressed_log_output((level)==1u?0x04000000u:0x10000000u,compact,compact); \
} while(0)
uint8_t *audio_ble_pair_record_by_mac(uint8_t type,const uint8_t *address) {
    uint8_t host_type=DmHostAddrType(type);
    for(uint32_t i=0;i<10u;i++) {
        uint8_t *row=audio_ble_privacy_rows+i*200u;
        if(row[0x2fu]&&
#if G2_FW_AT_LEAST(2, 2, 9, 22)
           row[0x30u]&& /* 922 AppDbFindByAddr 0x482c04 also requires the valid byte */
#endif
           row[6u]==host_type&&audio_ble_privacy_compare_address(row,address)) {
            uint32_t timestamp=++audio_ble_pair_timestamp_counter_20074344;
            for(uint32_t j=0;j<4u;j++)row[0xc4u+j]=(uint8_t)(timestamp>>(8u*j));
            return row;
        }
    }
    return 0;
}
__attribute__((noinline)) void audio_ble_pair_record_clear_full(uint8_t *record) {
    record[0x2fu]=0u;record[0x30u]=0u;
    (void)audio_ble_privacy_rewrite_record(record);
    (void)audio_ble_pair_record_validate(record);
}
/* Stock 0x47B59C (FUN_0047b59c, AppDbClearRecordByMacAddr) */
#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* 2.2.9.22 0x48341c: delete from a stack copy of the address (record is wiped first), a
 * same-address/other-type row is refused with a WARN, and no match is idempotent success. */
static const char diff_type_msg[]="AppDbClearRecordByMacAddr: record exists with different addrType (req=%u rec=%u), NOT clearing - fix caller addr source";
static const char diff_type_compact[]="[ble.smpdb]AppDbClearRecordByMacAddr: record exists with different addrType (req=%u rec=%u), NOT clearing - fix caller addr source";
uint8_t audio_ble_remove_pair(uint8_t type,const uint8_t *address) {
    if(!address) {
        LOG(1u,G2_FW_SINCE(2, 2, 10, 10, 2640u, 2605u),"AppDbClearRecordByMacAddr: Invalid MAC address pointer",
            "[ble.smpdb]AppDbClearRecordByMacAddr: Invalid MAC address pointer");
        return 0u;
    }
    uint8_t *record=audio_ble_pair_record_by_mac(type,address);
    if(record) {
        LOG(4u,G2_FW_SINCE(2, 2, 10, 10, 2649u, 2614u),"AppDbClearRecordByMacAddr: Found matching record, clearing completely",
            "[ble.smpdb]AppDbClearRecordByMacAddr: Found matching record, clearing completely");
        uint8_t host_type=record[6u];
        uint8_t copy[6u];
        __builtin_memcpy(copy,record,6u);
        uint8_t cleared=app_db_delete_record(record);
        if(cleared!=0u) {
            ble_diag_bond_cleared(1u);
            DmPrivRemDevFromResList(host_type,copy,0u);
            LOG(4u,G2_FW_SINCE(2, 2, 10, 10, 2671u, 2638u),"AppDbClearRecordByMacAddr: Record completely cleared successfully",
                "[ble.smpdb]AppDbClearRecordByMacAddr: Record completely cleared successfully");
        } else {
            LOG(1u,G2_FW_SINCE(2, 2, 10, 10, 2673u, 2640u),"AppDbClearRecordByMacAddr: clear FAILED - NVM invalidation not confirmed, RAM state rolled back (record intact, retry possible next time)",
                "[ble.smpdb]AppDbClearRecordByMacAddr: clear FAILED - NVM invalidation not confirmed, RAM state rolled back (record intact, retry possible next time)");
        }
        return cleared;
    }
    for(uint32_t i=0;i<10u;i++) {
        uint8_t *row=audio_ble_privacy_rows+i*200u;
        if(row[0x2fu]&&row[0x30u]&&audio_ble_privacy_compare_address(row,address)) {
            if(audio_log_flags()&2u)audio_log_extended(1u,module,path,function,G2_FW_SINCE(2, 2, 10, 10, 2693u, 2660u),diff_type_msg,
                                                       (uint32_t)type,(uint32_t)row[6u]);
            if((audio_log_flags()&1u)||(audio_log_flags()&4u))
                (void)compressed_log_output(0x04800000u,diff_type_compact,diff_type_compact,
                                            (uint32_t)type,(uint32_t)row[6u]);
            return 0u;
        }
    }
    LOG(4u,G2_FW_SINCE(2, 2, 10, 10, 2703u, 2670u),"AppDbClearRecordByMacAddr: no matching record (idempotent success)",
        "[ble.smpdb]AppDbClearRecordByMacAddr: no matching record (idempotent success)");
    return 1u;
}
#else
uint8_t audio_ble_remove_pair(uint8_t type,const uint8_t *address) {
    if(!address) {
        LOG(1u,G2_FW_SINCE(2, 2, 7, 14, 2244u, 0x74cu),"AppDbClearRecordByMacAddr: Invalid MAC address pointer",
            "[ble.smpdb]AppDbClearRecordByMacAddr: Invalid MAC address pointer");
        return 0u;
    }
    uint8_t *record=audio_ble_pair_record_by_mac(type,address);
    if(!record) {
        LOG(4u,G2_FW_SINCE(2, 2, 7, 14, 2284u, 0x765u),"AppDbClearRecordByMacAddr: No matching record found",
            "[ble.smpdb]AppDbClearRecordByMacAddr: No matching record found");
        return 0u;
    }
    LOG(4u,G2_FW_SINCE(2, 2, 7, 14, 2253u, 0x755u),"AppDbClearRecordByMacAddr: Found matching record, clearing completely",
        "[ble.smpdb]AppDbClearRecordByMacAddr: Found matching record, clearing completely");
#if G2_FW_AT_LEAST(2, 2, 7, 14)
    /* 2.2.7.14 0x47ced8: AppDbDeleteRecord 0x47bb48 may fail (NVM not confirmed, RAM rolled back). */
    uint8_t cleared=app_db_delete_record(record);
    if(cleared!=0u) {
        ble_diag_bond_cleared(1u);
        DmPrivRemDevFromResList(record[6u],record,0u);
    }
    if(cleared==0u) {
        LOG(1u,2277u,"AppDbClearRecordByMacAddr: clear FAILED - NVM invalidation not confirmed, RAM state rolled back (record intact, retry possible next time)",
            "[ble.smpdb]AppDbClearRecordByMacAddr: clear FAILED - NVM invalidation not confirmed, RAM state rolled back (record intact, retry possible next time)");
        return cleared;
    }
    LOG(4u,2275u,"AppDbClearRecordByMacAddr: Record completely cleared successfully",
        "[ble.smpdb]AppDbClearRecordByMacAddr: Record completely cleared successfully");
    return cleared;
#else
    audio_ble_pair_record_clear_full(record);
    DmPrivRemDevFromResList(record[6u],record,0u);
    LOG(4u,0x760u,"AppDbClearRecordByMacAddr: Record completely cleared successfully",
        "[ble.smpdb]AppDbClearRecordByMacAddr: Record completely cleared successfully");
    return 1u;
#endif
}
#endif
