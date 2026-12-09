/* Native _AppDbUpdateNVM 0x479b74: ten-row update and role-aware LRU. */
#include <stdint.h>
#include "../../include/g2_fw_version.h"
extern uint8_t audio_ble_privacy_nvm_records[10u*256u];
extern void audio_ble_privacy_cache_maintenance(const void *,uint8_t);
extern uint32_t audio_ble_privacy_compare_address(const uint8_t *,const uint8_t *);
#if G2_FW_AT_LEAST(2, 2, 7, 14)
extern uint8_t audio_ble_privacy_nvm_write_record(const uint8_t *,uint8_t); /* _updateOneRecordToNVM 0x47a9f0 */
#else
extern void audio_ble_privacy_nvm_write_record(const uint8_t *,uint8_t); /* _updateOneRecordToNVM 0x4799a8 */
#endif
extern void audio_ble_privacy_dump_row(uint8_t *,uint8_t);
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);
static const char module[]="ble.smpdb";
static const char source[]=G2_STOCK_ROOT "\\third_party\\cordio\\ble-profiles\\sources\\apps\\app\\common\\app_db.c";
static const char function[]="_AppDbUpdateNVM";
#define E0(level,line,msg) do { if(audio_log_flags()&2u) audio_log_extended(level,module,source,function,line,msg); } while(0)
#define E(level,line,msg,...) do { if(audio_log_flags()&2u) audio_log_extended(level,module,source,function,line,msg,__VA_ARGS__); } while(0)
#define C0(flags,msg) do { if((audio_log_flags()&1u)||(audio_log_flags()&4u)) (void)compressed_log_output(flags,msg,msg); } while(0)
#define C(flags,msg,...) do { if((audio_log_flags()&1u)||(audio_log_flags()&4u)) (void)compressed_log_output(flags,msg,msg,__VA_ARGS__); } while(0)
static uint32_t timestamp(const uint8_t *row) { return *(const uint32_t *)(const void *)(row+0xc4u); }
static int empty_address(const uint8_t *row) {
    uint8_t zero=1u,erased=1u;
    for(uint32_t j=0;j<6u;j++) { if(row[j]!=0u) zero=0u; if(row[j]!=0xffu) erased=0u; }
    return zero||erased;
}
#if G2_FW_AT_LEAST(2, 2, 7, 14)
/* 2.2.7.14 0x47b164: _AppDbUpdateNVM reports the NVM write status instead of always 1. */
static uint8_t write_and_dump(const uint8_t *new_row,uint8_t index) {
    uint8_t written=audio_ble_privacy_nvm_write_record(new_row,index);
    audio_ble_privacy_dump_row((uint8_t *)new_row,index);
    return written;
}
#define WRITE_SLOT(r,i) (written=write_and_dump((r),(i)))
#define WRITE_LRU(r,i) (written=audio_ble_privacy_nvm_write_record((r),(i)))
#define WRITTEN written
#else
static void write_and_dump(const uint8_t *new_row,uint8_t index) {
    audio_ble_privacy_nvm_write_record(new_row,index);
    audio_ble_privacy_dump_row((uint8_t *)new_row,index);
}
#define WRITE_SLOT(r,i) write_and_dump((r),(i))
#define WRITE_LRU(r,i) audio_ble_privacy_nvm_write_record((r),(i))
#define WRITTEN 1u
#endif
#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* 2.2.9.22 record classifiers (helper span 0x480d00..0x480eb8, also used by the
 * not yet ported 0x4803e0/0x4804fa/0x480c18/0x483f54 callers). */
extern int32_t g2_lfs_memcmp(const void *,const void *,uint32_t); /* 922 0x47cebc */
static const uint8_t blank_key[16]; /* ROM 0x7ae8c4 */
/* 0x480d00: every flag byte is 0/1, address type < 4, no high bits in the key mask. */
uint8_t app_db_record_fields_sane(const uint8_t *row) {
    if(row[0x30u]>=2u||row[0x2fu]>=2u||row[0xc3u]>=2u||row[0x31u]>=2u||row[0x32u]>=2u||row[0x4fu]>=2u||row[0x86u]>=2u)
        return 0u;
    if(row[6u]>=4u) return 0u;
    if((row[0x2eu]&0xf0u)!=0u) return 0u;
    return 1u;
}
/* 0x480d58: valid / in-use / role bytes are 0 or 1. */
uint8_t app_db_record_flags_sane(const uint8_t *row) {
    return (uint8_t)(row[0x30u]<2u && row[0x2fu]<2u && row[0xc3u]<2u);
}
/* 0x480d7a: 1 when all 256 bytes equal the first one; else 0 and *first_diff = offset. */
uint8_t app_db_record_uniform(const uint8_t *row,uint16_t *first_diff) {
    uint8_t first=row[0];
    for(uint16_t i=1u;i<256u;i++) {
        if(row[i]!=first) {
            if(first_diff) *first_diff=i;
            return 0u;
        }
    }
    if(first_diff) *first_diff=256u;
    return 1u;
}
/* 0x480db6: in use, valid and bonded (key mask bit 0). */
uint8_t app_db_record_bonded_in_use(const uint8_t *row) {
    return (row[0x2fu]==1u && row[0x30u]==1u) ? (uint8_t)(row[0x2eu]&1u) : 0u;
}
/* 0x480dd6: all four 16-byte key fields are zero. */
uint8_t app_db_record_keys_blank(const uint8_t *row) {
    return (uint8_t)(g2_lfs_memcmp(row+0x34u,blank_key,16u)==0 && g2_lfs_memcmp(row+0x50u,blank_key,16u)==0 &&
                     g2_lfs_memcmp(row+7u,blank_key,16u)==0 && g2_lfs_memcmp(row+0x1eu,blank_key,16u)==0);
}
/* 0x480e48: 1 when the slot holds no usable bond and may be (re)written. */
uint8_t app_db_record_slot_free(const uint8_t *row) {
    if(app_db_record_uniform(row,0)) return 1u;
    if(empty_address(row) && !app_db_record_bonded_in_use(row)) return 1u;
    if(!app_db_record_fields_sane(row)) return 0u;
    if(row[0x30u]==0u) return 1u;
    return app_db_record_keys_blank(row) ? 1u : 0u;
}
/* 2.2.9.22 0x4803b8 _AppDbHealUninitSlots (AppDbInit, before the NVM->RAM copy): an NVM slot
 * filled with one non-zero byte (never initialised) is rewritten as zeros so it reads as free;
 * insane but non-uniform slots are only reported. Returns the number of slots reclaimed. */
static uint8_t heal_zero_slot[256] __attribute__((aligned(4))); /* RAM 0x20071980 */
static const char heal_function[]="_AppDbHealUninitSlots";
uint8_t app_db_heal_uninit_slots(void) {
    uint8_t reclaimed=0u;
    for(uint32_t j=0;j<256u;j++) heal_zero_slot[j]=0u;
    audio_ble_privacy_cache_maintenance(0,1u);
    for(uint8_t i=0u;i<10u;i++) {
        const uint8_t *row=audio_ble_privacy_nvm_records+(uint32_t)i*256u;
        uint16_t diff=0u;
        uint8_t uniform=app_db_record_uniform(row,&diff);
        uint8_t fill=row[0];
        if(uniform && fill==0u) continue;
        if(!uniform) {
            if(app_db_record_fields_sane(row)) continue;
            if(audio_log_flags()&2u)
                audio_log_extended(2u,module,source,heal_function,G2_FW_SINCE(2, 2, 10, 10, 433u, 431u),
                    "keydb heal: slot[%d] fields insane but NOT uniform (fill=0x%02x diff@%u, v=%d u=%d role=%d t=%d k=0x%02x) -> kept",
                    i,fill,diff,row[0x30u],row[0x2fu],row[0xc3u],row[6u],row[0x2eu]);
            C(0x0a000000u,"[ble.smpdb]keydb heal: slot[%d] fields insane but NOT uniform (fill=0x%02x diff@%u, v=%d u=%d role=%d t=%d k=0x%02x) -> kept",
              i,fill,diff,row[0x30u],row[0x2fu],row[0xc3u],row[6u],row[0x2eu]);
            continue;
        }
        if(audio_log_flags()&2u)
            audio_log_extended(2u,module,source,heal_function,G2_FW_SINCE(2, 2, 10, 10, 412u, 410u),"keydb heal: slot[%d] uninit fill=0x%02x -> zeroing",i,fill);
        C(0x08800000u,"[ble.smpdb]keydb heal: slot[%d] uninit fill=0x%02x -> zeroing",i,fill);
        if(audio_ble_privacy_nvm_write_record(heal_zero_slot,i)!=0u) {
            reclaimed++;
        } else {
            if(audio_log_flags()&2u)
                audio_log_extended(1u,module,source,heal_function,G2_FW_SINCE(2, 2, 10, 10, 420u, 418u),"keydb heal: slot[%d] zeroing FAILED",i);
            C(0x04400000u,"[ble.smpdb]keydb heal: slot[%d] zeroing FAILED",i);
        }
    }
    if(reclaimed!=0u) {
        audio_ble_privacy_cache_maintenance(0,1u);
        if(audio_log_flags()&2u)
            audio_log_extended(2u,module,source,heal_function,G2_FW_SINCE(2, 2, 10, 10, 440u, 438u),"keydb heal: %d uninitialized slot(s) reclaimed as free",reclaimed);
        C(0x08400000u,"[ble.smpdb]keydb heal: %d uninitialized slot(s) reclaimed as free",reclaimed);
    }
    return reclaimed;
}
/* 2.2.9.22 0x48160c _AppDbUpdateNVM: slot classification via the helpers above,
 * no per-row dump in the LRU scan, EVICT logs replace "Replacing"/"Old device". */
uint32_t audio_ble_privacy_rewrite_record(uint8_t *record) {
    uint8_t *const rows=audio_ble_privacy_nvm_records;
    uint8_t written;
    E0(4u,G2_FW_SINCE(2, 2, 10, 10, 1039u, 1037u),"------------------------_AppDbUpdateNVM--------------------");
    C0(0x10000000u,"[ble.smpdb]------------------------_AppDbUpdateNVM--------------------");
    audio_ble_privacy_cache_maintenance(0,1u);
    E(4u,G2_FW_SINCE(2, 2, 10, 10, 1055u, 1053u),"_AppDbUpdateNVM: Flash address: 0x%08x, Data size: %d bytes (%d words)",0x7ff000u,0x100u,0x40u);
    C(0x10c00000u,"[ble.smpdb]_AppDbUpdateNVM: Flash address: 0x%08x, Data size: %d bytes (%d words)",0x7ff000u,0x100u,0x40u);
    for(uint32_t i=0;i<10u;i++) {
        uint8_t *row=rows+i*256u;
        if(!app_db_record_slot_free(row) && audio_ble_privacy_compare_address(record,row)) {
            E(4u,G2_FW_SINCE(2, 2, 10, 10, 1070u, 1068u),"_AppDbUpdateNVM: Found existing record at index %d, updating",i);
            C(0x10400000u,"[ble.smpdb]_AppDbUpdateNVM: Found existing record at index %d, updating",i);
            WRITE_SLOT(record,(uint8_t)i);
            E(4u,G2_FW_SINCE(2, 2, 10, 10, 1075u, 1073u),"1 _AppDbUpdateNVM i = %d",i);
            C(0x10400000u,"[ble.smpdb]1 _AppDbUpdateNVM i = %d",i);
            return written;
        }
    }
    for(uint32_t i=0;i<10u;i++) {
        uint8_t *row=rows+i*256u;
        if(app_db_record_slot_free(row)) {
            E(4u,G2_FW_SINCE(2, 2, 10, 10, 1097u, 1095u),"_AppDbUpdateNVM: use free slot[%d] for new record",i);
            C(0x10400000u,"[ble.smpdb]_AppDbUpdateNVM: use free slot[%d] for new record",i);
            WRITE_SLOT(record,(uint8_t)i);
            E(4u,G2_FW_SINCE(2, 2, 10, 10, 1102u, 1100u),"2 _AppDbUpdateNVM i = %d ",i);
            C(0x10400000u,"[ble.smpdb]2 _AppDbUpdateNVM i = %d ",i);
            return written;
        }
    }
    uint8_t role=record[0xc3u];
    E(2u,G2_FW_SINCE(2, 2, 10, 10, 1117u, 1115u),"_AppDbUpdateNVM: NVM is full, using role-specific LRU strategy for %s role",role?"Master":"Slave");
    C(0x08400000u,"[ble.smpdb]_AppDbUpdateNVM: NVM is full, using role-specific LRU strategy for %s role",role?"Master":"Slave");
    uint8_t *victim=0;
    uint32_t index=0u,oldest=UINT32_MAX;
    uint8_t found=0u;
    for(uint32_t i=0;i<10u;i++) {
        uint8_t *row=rows+i*256u;
        if(app_db_record_flags_sane(row) && row[0x30u]==0u && row[0x2fu]==0u) {
            E(4u,G2_FW_SINCE(2, 2, 10, 10, 1141u, 1139u),"_AppDbUpdateNVM: Found invalid and unused record at index %d",i);
            C(0x10400000u,"[ble.smpdb]_AppDbUpdateNVM: Found invalid and unused record at index %d",i);
            victim=row;index=i;found=1u;break;
        }
    }
    if(!found) {
        for(uint32_t i=0;i<10u;i++) {
            uint8_t *row=rows+i*256u;
            if(app_db_record_flags_sane(row) && row[0x30u]==0u && row[0x2fu]==1u && timestamp(row)<oldest) {
                oldest=timestamp(row);victim=row;index=i;found=1u;
            }
        }
        if(found) {
            E(4u,G2_FW_SINCE(2, 2, 10, 10, 1167u, 1165u),"_AppDbUpdateNVM: Found oldest invalid but in-use record at index %d with timestamp %lu",index,oldest);
            C(0x10800000u,"[ble.smpdb]_AppDbUpdateNVM: Found oldest invalid but in-use record at index %d with timestamp %lu",index,oldest);
        }
    }
    if(!found) {
        for(uint32_t i=0;i<10u;i++) {
            uint8_t *row=rows+i*256u;
            if(app_db_record_flags_sane(row) && row[0x30u]!=0u && row[0x2fu]!=0u && row[0xc3u]==role && timestamp(row)<oldest) {
                oldest=timestamp(row);victim=row;index=i;
            }
        }
        if(!victim) for(uint32_t i=0;i<10u;i++) {
            uint8_t *row=rows+i*256u;
            if(app_db_record_flags_sane(row) && row[0x30u]!=0u && row[0x2fu]!=0u && timestamp(row)<oldest) {
                oldest=timestamp(row);victim=row;index=i;
            }
        }
        if(!victim) for(uint32_t i=0;i<10u;i++) {
            uint8_t *row=rows+i*256u;
            if(app_db_record_flags_sane(row) && row[0x30u]==0u && row[0x2fu]==1u && timestamp(row)<oldest) {
                oldest=timestamp(row);victim=row;index=i;
            }
        }
    }
    if(!victim) {
        E0(1u,G2_FW_SINCE(2, 2, 10, 10, 1267u, 1265u),"_AppDbUpdateNVM: No suitable records found for replacement");
        C0(0x04000000u,"[ble.smpdb]_AppDbUpdateNVM: No suitable records found for replacement");
        return 0u;
    }
    E(2u,G2_FW_SINCE(2, 2, 10, 10, 1229u, 1227u),"_AppDbUpdateNVM: EVICT slot[%d] ts=%lu v=%d u=%d k=0x%02x role=%s",
      index,timestamp(victim),victim[0x30u],victim[0x2fu],victim[0x2eu],victim[0xc3u]?"M":"S");
    C(0x09800000u,"[ble.smpdb]_AppDbUpdateNVM: EVICT slot[%d] ts=%lu v=%d u=%d k=0x%02x role=%s",
      index,timestamp(victim),victim[0x30u],victim[0x2fu],victim[0x2eu],victim[0xc3u]?"M":"S");
    E(2u,G2_FW_SINCE(2, 2, 10, 10, 1233u, 1231u),"_AppDbUpdateNVM: EVICT old %02X:%02X:%02X:%02X:%02X:%02X t=%d",
      victim[5],victim[4],victim[3],victim[2],victim[1],victim[0],victim[6]);
    C(0x09c00000u,"[ble.smpdb]_AppDbUpdateNVM: EVICT old %02X:%02X:%02X:%02X:%02X:%02X t=%d",
      victim[5],victim[4],victim[3],victim[2],victim[1],victim[0],victim[6]);
    E(2u,G2_FW_SINCE(2, 2, 10, 10, 1237u, 1235u),"_AppDbUpdateNVM: EVICT new %02X:%02X:%02X:%02X:%02X:%02X t=%d v=%d k=0x%02x",
      record[5],record[4],record[3],record[2],record[1],record[0],record[6],record[0x30u],record[0x2eu]);
    C(0x0a400000u,"[ble.smpdb]_AppDbUpdateNVM: EVICT new %02X:%02X:%02X:%02X:%02X:%02X t=%d v=%d k=0x%02x",
      record[5],record[4],record[3],record[2],record[1],record[0],record[6],record[0x30u],record[0x2eu]);
    E(4u,G2_FW_SINCE(2, 2, 10, 10, 1240u, 1238u),"_AppDbUpdateNVM: Debug - oldestIndex=%d",index);
    C(0x10400000u,"[ble.smpdb]_AppDbUpdateNVM: Debug - oldestIndex=%d",index);
    E(4u,G2_FW_SINCE(2, 2, 10, 10, 1242u, 1240u),"_AppDbUpdateNVM: Debug - RAM buffer offset: %d words (%d bytes)",index<<6,index<<8);
    C(0x10800000u,"[ble.smpdb]_AppDbUpdateNVM: Debug - RAM buffer offset: %d words (%d bytes)",index<<6,index<<8);
    E(4u,G2_FW_SINCE(2, 2, 10, 10, 1243u, 1241u),"_AppDbUpdateNVM: Debug - Flash address offset: %d words",index<<6);
    C(0x10400000u,"[ble.smpdb]_AppDbUpdateNVM: Debug - Flash address offset: %d words",index<<6);
    WRITE_LRU(record,(uint8_t)index);
    audio_ble_privacy_cache_maintenance(0,1u);
    victim=rows+index*256u;
    if(audio_ble_privacy_compare_address(victim,record)==0u) {
        E(1u,G2_FW_SINCE(2, 2, 10, 10, 1255u, 1253u),"_AppDbUpdateNVM: LRU replacement failed - verification mismatch at index %d",index);
        C(0x04400000u,"[ble.smpdb]_AppDbUpdateNVM: LRU replacement failed - verification mismatch at index %d",index);
        E(1u,G2_FW_SINCE(2, 2, 10, 10, 1258u, 1256u),"_AppDbUpdateNVM: Expected device: %02X:%02X:%02X:%02X:%02X:%02X",record[5],record[4],record[3],record[2],record[1],record[0]);
        C(0x05800000u,"[ble.smpdb]_AppDbUpdateNVM: Expected device: %02X:%02X:%02X:%02X:%02X:%02X",record[5],record[4],record[3],record[2],record[1],record[0]);
        E(1u,G2_FW_SINCE(2, 2, 10, 10, 1261u, 1259u),"_AppDbUpdateNVM: Found device: %02X:%02X:%02X:%02X:%02X:%02X",victim[5],victim[4],victim[3],victim[2],victim[1],victim[0]);
        C(0x05800000u,"[ble.smpdb]_AppDbUpdateNVM: Found device: %02X:%02X:%02X:%02X:%02X:%02X",victim[5],victim[4],victim[3],victim[2],victim[1],victim[0]);
        return 0u;
    }
    E(4u,G2_FW_SINCE(2, 2, 10, 10, 1253u, 1251u),"_AppDbUpdateNVM: LRU replacement successful for device %02X:%02X:%02X:%02X:%02X:%02X at index %d",victim[5],victim[4],victim[3],victim[2],victim[1],victim[0],index);
    C(0x11c00000u,"[ble.smpdb]_AppDbUpdateNVM: LRU replacement successful for device %02X:%02X:%02X:%02X:%02X:%02X at index %d",victim[5],victim[4],victim[3],victim[2],victim[1],victim[0],index);
    return written;
}
#else
uint32_t audio_ble_privacy_rewrite_record(uint8_t *record) {
    uint8_t *const rows=audio_ble_privacy_nvm_records;
#if G2_FW_AT_LEAST(2, 2, 7, 14)
    uint8_t written;
#endif
    E0(4u,G2_FW_SINCE(2, 2, 7, 14, 693u, 0x1beu),"------------------------_AppDbUpdateNVM--------------------");
    C0(0x10000000u,"[ble.smpdb]------------------------_AppDbUpdateNVM--------------------");
    audio_ble_privacy_cache_maintenance(0,1u);
    E(4u,G2_FW_SINCE(2, 2, 7, 14, 709u, 0x1ceu),"_AppDbUpdateNVM: Flash address: 0x%08x, Data size: %d bytes (%d words)",0x7ff000u,0x100u,0x40u);
    C(0x10c00000u,"[ble.smpdb]_AppDbUpdateNVM: Flash address: 0x%08x, Data size: %d bytes (%d words)",0x7ff000u,0x100u,0x40u);
    for(uint32_t i=0;i<10u;i++) {
        uint8_t *row=rows+i*256u;
        if(!empty_address(row) && audio_ble_privacy_compare_address(record,row)) {
            E(4u,G2_FW_SINCE(2, 2, 7, 14, 735u, 0x1e8u),"_AppDbUpdateNVM: Found existing record at index %d, updating",i);
            C(0x10400000u,"[ble.smpdb]_AppDbUpdateNVM: Found existing record at index %d, updating",i);
            WRITE_SLOT(record,(uint8_t)i);
            E(4u,G2_FW_SINCE(2, 2, 7, 14, 740u, 0x1edu),"1 _AppDbUpdateNVM i = %d",i);
            C(0x10400000u,"[ble.smpdb]1 _AppDbUpdateNVM i = %d",i);
            return WRITTEN;
        }
    }
    for(uint32_t i=0;i<10u;i++) {
        uint8_t *row=rows+i*256u;
        if(empty_address(row)) {
            E(4u,G2_FW_SINCE(2, 2, 7, 14, 773u, 0x20eu),"_AppDbUpdateNVM: Found empty slot at index %d, writing new record",i);
            C(0x10400000u,"[ble.smpdb]_AppDbUpdateNVM: Found empty slot at index %d, writing new record",i);
            WRITE_SLOT(record,(uint8_t)i);
            E(4u,G2_FW_SINCE(2, 2, 7, 14, 778u, 0x213u),"2 _AppDbUpdateNVM i = %d ",i);
            C(0x10400000u,"[ble.smpdb]2 _AppDbUpdateNVM i = %d ",i);
            return WRITTEN;
        }
    }
    const char *role=record[0xc3u]?"Master":"Slave";
    E(2u,G2_FW_SINCE(2, 2, 7, 14, 793u, 0x222u),"_AppDbUpdateNVM: NVM is full, using role-specific LRU strategy for %s role",role);
    C(0x08400000u,"[ble.smpdb]_AppDbUpdateNVM: NVM is full, using role-specific LRU strategy for %s role",role);
    uint8_t *victim=0;
    uint32_t index=0u,oldest=UINT32_MAX;
    for(uint32_t i=0;i<10u;i++) {
        uint8_t *row=rows+i*256u;
        audio_ble_privacy_dump_row(row,(uint8_t)i);
        if(row[0x30u]==0u && row[0x2fu]==0u) {
            E(4u,G2_FW_SINCE(2, 2, 7, 14, 808u, 0x231u),"_AppDbUpdateNVM: Found invalid and unused record at index %d",i);
            C(0x10400000u,"[ble.smpdb]_AppDbUpdateNVM: Found invalid and unused record at index %d",i);
            victim=row;index=i;break;
        }
    }
    if(!victim) for(uint32_t i=0;i<10u;i++) {
        uint8_t *row=rows+i*256u;
        if(row[0x30u]==0u && row[0x2fu]==1u && timestamp(row)<oldest) {
            oldest=timestamp(row);victim=row;index=i;
        }
    }
    if(victim && victim[0x2fu]==1u && victim[0x30u]==0u) {
        E(4u,G2_FW_SINCE(2, 2, 7, 14, 832u, 0x249u),"_AppDbUpdateNVM: Found oldest invalid but in-use record at index %d with timestamp %lu",index,oldest);
        C(0x10800000u,"[ble.smpdb]_AppDbUpdateNVM: Found oldest invalid but in-use record at index %d with timestamp %lu",index,oldest);
    }
    if(!victim) {
        for(uint32_t pass=0;pass<3u && !victim;pass++) {
            for(uint32_t i=0;i<10u;i++) {
                uint8_t *row=rows+i*256u;
                uint8_t eligible=(row[0x30u]!=0u && row[0x2fu]!=0u);
                if(pass==0u) eligible=(uint8_t)(eligible && row[0xc3u]==record[0xc3u]);
                if(pass==2u) eligible=(row[0x30u]==0u && row[0x2fu]==1u);
                if(eligible && timestamp(row)<oldest) {
                    oldest=timestamp(row);victim=row;index=i;
                }
            }
        }
    }
    if(!victim) {
        E0(1u,G2_FW_SINCE(2, 2, 7, 14, 916u, 0x29cu),"_AppDbUpdateNVM: No suitable records found for replacement");
        C0(0x04000000u,"[ble.smpdb]_AppDbUpdateNVM: No suitable records found for replacement");
        return 0u;
    }
    E(4u,G2_FW_SINCE(2, 2, 7, 14, 883u, 0x27cu),"_AppDbUpdateNVM: Replacing record[%d] with timestamp %lu",index,timestamp(victim));
    C(0x10800000u,"[ble.smpdb]_AppDbUpdateNVM: Replacing record[%d] with timestamp %lu",index,timestamp(victim));
    E(4u,G2_FW_SINCE(2, 2, 7, 14, 886u, 0x27fu),"_AppDbUpdateNVM: Old device: %02X:%02X:%02X:%02X:%02X:%02X",victim[5],victim[4],victim[3],victim[2],victim[1],victim[0]);
    C(0x11800000u,"[ble.smpdb]_AppDbUpdateNVM: Old device: %02X:%02X:%02X:%02X:%02X:%02X",victim[5],victim[4],victim[3],victim[2],victim[1],victim[0]);
    E(4u,G2_FW_SINCE(2, 2, 7, 14, 889u, 0x282u),"_AppDbUpdateNVM: Debug - oldestIndex=%d",index);
    C(0x10400000u,"[ble.smpdb]_AppDbUpdateNVM: Debug - oldestIndex=%d",index);
    E(4u,G2_FW_SINCE(2, 2, 7, 14, 891u, 0x284u),"_AppDbUpdateNVM: Debug - RAM buffer offset: %d words (%d bytes)",index<<6,index<<8);
    C(0x10800000u,"[ble.smpdb]_AppDbUpdateNVM: Debug - RAM buffer offset: %d words (%d bytes)",index<<6,index<<8);
    E(4u,G2_FW_SINCE(2, 2, 7, 14, 892u, 0x285u),"_AppDbUpdateNVM: Debug - Flash address offset: %d words",index<<6);
    C(0x10400000u,"[ble.smpdb]_AppDbUpdateNVM: Debug - Flash address offset: %d words",index<<6);
    WRITE_LRU(record,(uint8_t)index);
    audio_ble_privacy_cache_maintenance(0,1u);
    victim=rows+index*256u;
    if(audio_ble_privacy_compare_address(victim,record)==0u) {
        E(1u,G2_FW_SINCE(2, 2, 7, 14, 904u, 0x291u),"_AppDbUpdateNVM: LRU replacement failed - verification mismatch at index %d",index);
        C(0x04400000u,"[ble.smpdb]_AppDbUpdateNVM: LRU replacement failed - verification mismatch at index %d",index);
        E(1u,G2_FW_SINCE(2, 2, 7, 14, 907u, 0x294u),"_AppDbUpdateNVM: Expected device: %02X:%02X:%02X:%02X:%02X:%02X",record[5],record[4],record[3],record[2],record[1],record[0]);
        C(0x05800000u,"[ble.smpdb]_AppDbUpdateNVM: Expected device: %02X:%02X:%02X:%02X:%02X:%02X",record[5],record[4],record[3],record[2],record[1],record[0]);
        E(1u,G2_FW_SINCE(2, 2, 7, 14, 910u, 0x297u),"_AppDbUpdateNVM: Found device: %02X:%02X:%02X:%02X:%02X:%02X",victim[5],victim[4],victim[3],victim[2],victim[1],victim[0]);
        C(0x05800000u,"[ble.smpdb]_AppDbUpdateNVM: Found device: %02X:%02X:%02X:%02X:%02X:%02X",victim[5],victim[4],victim[3],victim[2],victim[1],victim[0]);
#if G2_FW_AT_LEAST(2, 2, 7, 14)
        return 0u;
#endif
    } else {
        E(4u,G2_FW_SINCE(2, 2, 7, 14, 902u, 0x28fu),"_AppDbUpdateNVM: LRU replacement successful for device %02X:%02X:%02X:%02X:%02X:%02X at index %d",victim[5],victim[4],victim[3],victim[2],victim[1],victim[0],index);
        C(0x11c00000u,"[ble.smpdb]_AppDbUpdateNVM: LRU replacement successful for device %02X:%02X:%02X:%02X:%02X:%02X at index %d",victim[5],victim[4],victim[3],victim[2],victim[1],victim[0],index);
    }
    return WRITTEN;
}
#endif
/* Single implementation of stock _AppDbUpdateNVM 0x479b74. */
__typeof__(audio_ble_privacy_rewrite_record) audio_ble_master_close_child_479b74
    __attribute__((alias("audio_ble_privacy_rewrite_record")));

#if G2_FW_AT_LEAST(2, 2, 7, 14)
extern uint8_t audio_ble_pair_record_validate(uint8_t *); /* AppDbVerifyMramWrite 0x47d0cc */
/* 2.2.7.14 RAM 0x20074b98: NVM persist failures that survived the single rewrite. */
uint32_t app_db_persist_failures;
static const char persist_function[]="_AppDbPersistRecord";
/* 2.2.7.14 0x47ba70 _AppDbPersistRecord: _AppDbUpdateNVM + AppDbVerifyMramWrite, retried once;
 * replaces the bare update+verify pairs of the AppDbSet* setters. Returns 1 when persisted.
 * 2.2.9.22 0x481fc8: log lines only (1286/1295). */
uint8_t app_db_persist_record(uint8_t *record) {
    if(audio_ble_privacy_rewrite_record(record)==1u && audio_ble_pair_record_validate(record)!=0u) return 1u;
    if(audio_log_flags()&2u)
        audio_log_extended(2u,module,source,persist_function,G2_FW_SINCE(2, 2, 10, 10, 1288u, G2_FW_SINCE(2, 2, 9, 22, 1286u, 937u)),"_AppDbPersistRecord: NVM write/verify failed, rewriting once");
    C0(0x08000000u,"[ble.smpdb]_AppDbPersistRecord: NVM write/verify failed, rewriting once");
    if(audio_ble_privacy_rewrite_record(record)==1u && audio_ble_pair_record_validate(record)!=0u) return 1u;
    app_db_persist_failures++;
    if(audio_log_flags()&2u)
        audio_log_extended(1u,module,source,persist_function,G2_FW_SINCE(2, 2, 10, 10, 1297u, G2_FW_SINCE(2, 2, 9, 22, 1295u, 946u)),
            "_AppDbPersistRecord: rewrite failed, record may be stale in NVM, total failures=%lu",app_db_persist_failures);
    C(0x04400000u,"[ble.smpdb]_AppDbPersistRecord: rewrite failed, record may be stale in NVM, total failures=%lu",app_db_persist_failures);
    return 0u;
}
#endif
