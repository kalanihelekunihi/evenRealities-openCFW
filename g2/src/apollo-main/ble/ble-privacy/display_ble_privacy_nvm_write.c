/* Native _updateOneRecordToNVM 0x4799a8, two 0x80-byte flash halves. */
#include <stdint.h>
#include "../../include/g2_fw_version.h"
extern uint8_t audio_ble_privacy_nvm_records[10u*256u]; /* NVM 0x7ff000 */
extern void audio_ble_privacy_cache_maintenance(const uint32_t *,uint8_t);
extern uint32_t audio_ble_nvm_write_words(uint32_t,const uint8_t *,uint8_t *,uint32_t); /* 0x4d0a2c am_hal_mram_main_program (defsym) */
/* Stock reads IPSR inline (mrs r0, IPSR at 0x4799e0); no call. */
static inline uint32_t privacy_nvm_ipsr(void){uint32_t v;__asm__ volatile("mrs %0, ipsr":"=r"(v));return v;}
extern int32_t audio_ble_thread_yield(void); /* native osThreadYield */
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);
static const char module[]="ble.smpdb";
static const char source[]=G2_STOCK_ROOT "\\third_party\\cordio\\ble-profiles\\sources\\apps\\app\\common\\app_db.c";
static const char function[]="_updateOneRecordToNVM";
static const char fail[]="_updateOneRecordToNVM: Flash program failed: rc1=0x%x rc2=0x%x";
static const char fail_short[]="[ble.smpdb]_updateOneRecordToNVM: Flash program failed: rc1=0x%x rc2=0x%x";
static const char success[]="_updateOneRecordToNVM: Flash program success, wrote %d words (2x%lu) at index %d";
static const char success_short[]="[ble.smpdb]_updateOneRecordToNVM: Flash program success, wrote %d words (2x%lu) at index %d";
static int ext(void) { return (audio_log_flags()&2u)!=0u; }
static int compact(void) {
    uint32_t p=audio_log_flags();
    return (p&1u)!=0u || (audio_log_flags()&4u)!=0u;
}
#if G2_FW_AT_LEAST(2, 2, 7, 14)
#include "../ble-diag/ble_diag_stats.h"
extern uint32_t audio_uart_ring_kernel_state(void); /* osKernelGetState */
/* 2.2.7.14 0x47a9f0 _updateOneRecordToNVM: yields between the halves only while the kernel runs,
 * reports the write to the BLE diagnostics and returns 1 on success, 0 on a flash error.
 * 2.2.9.22 0x480eb8: log lines only (865/874). */
uint8_t audio_ble_privacy_nvm_write_record(const uint8_t *record,uint8_t index) {
    uint8_t *slot=audio_ble_privacy_nvm_records+(uint32_t)index*256u;
    audio_ble_privacy_cache_maintenance(0,1u);
    uint32_t first=audio_ble_nvm_write_words(0x12344321u,record,slot,0x20u);
    if(privacy_nvm_ipsr()==0u && audio_uart_ring_kernel_state()==2u)
        (void)audio_ble_thread_yield();
    uint32_t second=audio_ble_nvm_write_words(0x12344321u,record+0x80u,slot+0x80u,0x20u);
    if(first!=0u || second!=0u) {
        if(ext()) audio_log_extended(1u,module,source,function,G2_FW_SINCE(2, 2, 10, 10, 867u, G2_FW_SINCE(2, 2, 9, 22, 865u, 521u)),fail,first,second);
        if(compact()) (void)compressed_log_output(0x04800000u,fail_short,fail_short,first,second);
        ble_diag_bond_nvm_fail(first,second,index);
        return 0u;
    }
    if(ext()) audio_log_extended(4u,module,source,function,G2_FW_SINCE(2, 2, 10, 10, 876u, G2_FW_SINCE(2, 2, 9, 22, 874u, 530u)),success,0x40u,0x20u,index);
    if(compact()) (void)compressed_log_output(0x10c00000u,success_short,success_short,0x40u,0x20u,index);
    ble_diag_bond_nvm_write();
    return 1u;
}
/* 2.2.7.14 0x47ab68 _verifyRecordAtSlot: compare NVM slot `slot` with the RAM record: header
 * (valid, inUse, keyMask, addrType, address), then each key present in keyMask. 1 = identical.
 * 2.2.9.22 0x48101c: log lines only (907/922/933/941/949). */
extern int32_t g2_lfs_memcmp(const void *a, const void *b, uint32_t length); /* memcmp */
extern void audio_dump_hex(const char *label, uint32_t width, const uint8_t *data, uint32_t length); /* elog_hexdump */
static const char verify_function[]="_verifyRecordAtSlot";
#define VLOG(line,flags,fmt,...) do { \
    if(ext()) audio_log_extended(1u,module,source,verify_function,line,fmt,__VA_ARGS__); \
    if(compact()) (void)compressed_log_output(flags,"[ble.smpdb]" fmt,"[ble.smpdb]" fmt,__VA_ARGS__); } while(0)
static uint16_t u16at(const uint8_t *p) { return *(const uint16_t *)(const void *)p; }
uint8_t app_db_verify_record_at_slot(const uint8_t *record,uint8_t slot) {
    audio_ble_privacy_cache_maintenance(0,1u);
    const uint8_t *flash=audio_ble_privacy_nvm_records+(uint32_t)slot*256u;
    if(flash[0x30]!=record[0x30]||flash[0x2f]!=record[0x2f]||flash[0x2e]!=record[0x2e]||flash[6]!=record[6]||
       g2_lfs_memcmp(flash,record,6u)!=0) {
        VLOG(G2_FW_SINCE(2, 2, 10, 10, 909u, G2_FW_SINCE(2, 2, 9, 22, 907u, 563u)),0x06400000u,"_verifyRecordAtSlot[%d]: header mismatch (valid %d/%d, inUse %d/%d, mask 0x%02x/0x%02x, addrType %d/%d)",
            slot,record[0x30],flash[0x30],record[0x2f],flash[0x2f],record[0x2e],flash[0x2e],record[6],flash[6]);
        return 0u;
    }
    if((record[0x2e]&1u)!=0u && (g2_lfs_memcmp(flash+0x34,record+0x34,26u)!=0||flash[0x4e]!=record[0x4e])) {
        VLOG(G2_FW_SINCE(2, 2, 10, 10, 924u, G2_FW_SINCE(2, 2, 9, 22, 922u, 578u)),0x05400000u,"_verifyRecordAtSlot[%d]: LOCAL_LTK mismatch (secLevel %d/%d, ediv 0x%04X/0x%04X)",
            slot,record[0x4e],flash[0x4e],u16at(record+0x4c),u16at(flash+0x4c));
        audio_dump_hex("RAM LTK",16u,record+0x34,16u);
        audio_dump_hex("Flash LTK",16u,flash+0x34,16u);
        return 0u;
    }
    if((record[0x2e]&2u)!=0u && (g2_lfs_memcmp(flash+0x50,record+0x50,26u)!=0||flash[0x6a]!=record[0x6a])) {
        VLOG(G2_FW_SINCE(2, 2, 10, 10, 935u, G2_FW_SINCE(2, 2, 9, 22, 933u, 589u)),0x05400000u,"_verifyRecordAtSlot[%d]: PEER_LTK mismatch (secLevel %d/%d, ediv 0x%04X/0x%04X)",
            slot,record[0x6a],flash[0x6a],u16at(record+0x68),u16at(flash+0x68));
        audio_dump_hex("RAM PEER_LTK",16u,record+0x50,16u);
        audio_dump_hex("Flash PEER_LTK",16u,flash+0x50,16u);
        return 0u;
    }
    if((record[0x2e]&4u)!=0u && g2_lfs_memcmp(flash+7,record+7,23u)!=0) {
        VLOG(G2_FW_SINCE(2, 2, 10, 10, 943u, G2_FW_SINCE(2, 2, 9, 22, 941u, 597u)),0x04400000u,"_verifyRecordAtSlot[%d]: IRK mismatch",slot);
        audio_dump_hex("RAM IRK",16u,record+7,16u);
        audio_dump_hex("Flash IRK",16u,flash+7,16u);
        return 0u;
    }
    if((record[0x2e]&8u)!=0u && g2_lfs_memcmp(flash+30,record+30,16u)!=0) {
        VLOG(G2_FW_SINCE(2, 2, 10, 10, 951u, G2_FW_SINCE(2, 2, 9, 22, 949u, 605u)),0x04400000u,"_verifyRecordAtSlot[%d]: CSRK mismatch",slot);
        audio_dump_hex("RAM CSRK",16u,record+30,16u);
        audio_dump_hex("Flash CSRK",16u,flash+30,16u);
        return 0u;
    }
    return 1u;
}

/* 2.2.7.14 0x47af08 _persistRecordAtSlot: write + verify one slot, retried once; `caller` names the
 * requester in the logs. Failures that survive the retry count in app_db_persist_failures.
 * 2.2.9.22 0x4813b8: log lines only (976/985). */
extern uint32_t app_db_persist_failures; /* RAM 0x20074b98 */
static const char persist_slot_function[]="_persistRecordAtSlot";
uint8_t app_db_persist_record_at_slot(const uint8_t *record,uint8_t slot,const char *caller) {
    if(audio_ble_privacy_nvm_write_record(record,slot)!=0u && app_db_verify_record_at_slot(record,slot)!=0u) return 1u;
    if(ext()) audio_log_extended(2u,module,source,persist_slot_function,G2_FW_SINCE(2, 2, 10, 10, 978u, G2_FW_SINCE(2, 2, 9, 22, 976u, 632u)),"%s: slot %d write/verify failed, rewriting once",caller,slot);
    if(compact()) (void)compressed_log_output(0x08800000u,"[ble.smpdb]%s: slot %d write/verify failed, rewriting once",
        "[ble.smpdb]%s: slot %d write/verify failed, rewriting once",caller,slot);
    if(audio_ble_privacy_nvm_write_record(record,slot)!=0u && app_db_verify_record_at_slot(record,slot)!=0u) return 1u;
    app_db_persist_failures++;
    if(ext()) audio_log_extended(1u,module,source,persist_slot_function,G2_FW_SINCE(2, 2, 10, 10, 987u, G2_FW_SINCE(2, 2, 9, 22, 985u, 641u)),
        "%s: slot %d STILL failed after rewrite - NVM content unreliable, total persist failures=%lu",caller,slot,app_db_persist_failures);
    if(compact()) (void)compressed_log_output(0x04c00000u,
        "[ble.smpdb]%s: slot %d STILL failed after rewrite - NVM content unreliable, total persist failures=%lu",
        "[ble.smpdb]%s: slot %d STILL failed after rewrite - NVM content unreliable, total persist failures=%lu",caller,slot,app_db_persist_failures);
    return 0u;
}

/* 2.2.7.14 RAM 0x200706c0: one NVM slot image staged for invalidation. */
uint8_t app_db_slot_scratch[256] __attribute__((aligned(4)));
extern uint32_t audio_ble_privacy_compare_address(const uint8_t *,const uint8_t *); /* BdaCmp */
extern void *audio_queue_copy_bytes(void *,const void *,uint32_t); /* memcpy 0x439be4 */
/* 2.2.7.14 0x47b00c: mark every NVM slot holding (addr_type, addr) invalid (valid = inUse = 0),
 * each through _persistRecordAtSlot. 1 when all of them were confirmed.
 * 2.2.9.22 0x4814c0: unchanged. */
uint8_t app_db_invalidate_nvm_slots(uint8_t addr_type,const uint8_t *addr,const char *caller) {
    uint8_t ok=1u;
    audio_ble_privacy_cache_maintenance(0,1u);
    for(uint8_t i=0u;i<10u;i++) {
        const uint8_t *flash=audio_ble_privacy_nvm_records+(uint32_t)i*256u;
        if((flash[0x30]==0u&&flash[0x2f]==0u)||flash[6]!=addr_type||audio_ble_privacy_compare_address(flash,addr)==0u) continue;
        (void)audio_queue_copy_bytes(app_db_slot_scratch,flash,256u);
        app_db_slot_scratch[0x30]=0u;
        app_db_slot_scratch[0x2f]=0u;
        if(app_db_persist_record_at_slot(app_db_slot_scratch,i,caller)==0u) ok=0u;
    }
    return ok;
}

/* 2.2.7.14 0x47bb48 AppDbDeleteRecord: frees the RAM record and invalidates its NVM copies; if NVM
 * can not be confirmed the RAM flags are restored so a later retry still finds the record.
 * 2.2.9.22 0x482098: log line only (1339). */
static const char delete_function[]="AppDbDeleteRecord";
uint8_t app_db_delete_record(uint8_t *record) {
#if G2_FW_AT_LEAST(2, 2, 10, 10)
    /* 2.2.10.10 0x483368 (2.2.9.22 0x482098): a deleted bonded record counts as a cleared bond. */
    uint8_t bonded=(record[0x2f]!=0u && record[0x30]!=0u && (record[0x2e]&0x0fu)!=0u) ? 1u : 0u;
#endif
    uint8_t in_use=record[0x2f],valid=record[0x30];
    record[0x2f]=0u;
    record[0x30]=0u;
#if G2_FW_AT_LEAST(2, 2, 10, 10)
    if(app_db_invalidate_nvm_slots(record[6],record,"AppDbDeleteRecord")!=0u) {
        if(bonded!=0u) ble_diag_bond_cleared(1u); /* 2.2.10.10 0x4833ba */
        return 1u;
    }
#else
    if(app_db_invalidate_nvm_slots(record[6],record,"AppDbDeleteRecord")!=0u) return 1u;
#endif
    record[0x2f]=in_use;
    record[0x30]=valid;
    if(ext()) audio_log_extended(1u,module,source,delete_function,G2_FW_SINCE(2, 2, 10, 10, 1354u, G2_FW_SINCE(2, 2, 9, 22, 1339u, 990u)),
        "AppDbDeleteRecord: NVM invalidation failed - rolled back RAM state (valid=%d,inUse=%d) to keep retry path reachable",record[0x30],record[0x2f]);
    if(compact()) (void)compressed_log_output(0x04800000u,
        "[ble.smpdb]AppDbDeleteRecord: NVM invalidation failed - rolled back RAM state (valid=%d,inUse=%d) to keep retry path reachable",
        "[ble.smpdb]AppDbDeleteRecord: NVM invalidation failed - rolled back RAM state (valid=%d,inUse=%d) to keep retry path reachable",record[0x30],record[0x2f]);
    return 0u;
}
#else
/* Stock 0x4799A8 (FUN_004799a8, _updateOneRecordToNVM) */
void audio_ble_privacy_nvm_write_record(const uint8_t *record,uint8_t index) {
    uint8_t *slot=audio_ble_privacy_nvm_records+(uint32_t)index*256u;
    audio_ble_privacy_cache_maintenance(0,1u);
    uint32_t first=audio_ble_nvm_write_words(0x12344321u,record,slot,0x20u);
    if(privacy_nvm_ipsr()==0u)
        (void)audio_ble_thread_yield();
    uint32_t second=audio_ble_nvm_write_words(0x12344321u,record+0x80u,slot+0x80u,0x20u);
    if(first==0u && second==0u) {
        if(ext()) audio_log_extended(4u,module,source,function,0x1b3u,success,0x40u,0x20u,index);
        if(compact()) (void)compressed_log_output(0x10c00000u,success_short,success_short,0x40u,0x20u,index);
    } else {
        if(ext()) audio_log_extended(1u,module,source,function,0x1b0u,fail,first,second);
        if(compact()) (void)compressed_log_output(0x04800000u,fail_short,fail_short,first,second);
    }
}
#endif
