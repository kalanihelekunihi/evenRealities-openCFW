/* Native AppDbResetAllTimestamps 0x47c164, called on LRU counter overflow. */
#include <stdint.h>
#include "../../include/g2_fw_version.h"
extern uint32_t audio_ble_pair_timestamp_counter_20074344; /* live RAM */
extern uint8_t audio_ble_privacy_rows[10u*200u]; /* live RAM 0x20067a30 */
extern uint32_t audio_ble_privacy_rewrite_record(uint8_t *); /* selected 0x479b74 */
#if G2_FW_AT_LEAST(2, 2, 9, 22)
extern uint8_t app_db_persist_record(uint8_t *); /* _AppDbPersistRecord 2.2.9.22 0x481fc8 */
#endif
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);
static const char module[]="ble.smpdb";
static const char path[]=G2_STOCK_ROOT "\\third_party\\cordio\\ble-profiles\\sources\\apps\\app\\common\\app_db.c";
static const char function[]="AppDbResetAllTimestamps";
#define LOG(level,line,mask,plain,compact,...) do { \
 if(audio_log_flags()&2u)audio_log_extended(level,module,path,function,line,plain,##__VA_ARGS__); \
 if((audio_log_flags()&1u)||(audio_log_flags()&4u)) \
  (void)compressed_log_output(mask,compact,compact,##__VA_ARGS__); \
} while(0)
/* Stock 0x47C164 (FUN_0047c164, AppDbResetAllTimestamps)
 * 2.2.9.22 0x484168: lines +412 and each renumbered record goes through _AppDbPersistRecord. */
void audio_ble_pair_timestamp_reset_all(void) {
    LOG(4u,G2_FW_SINCE(2, 2, 10, 10, 2958u, G2_FW_SINCE(2, 2, 9, 22, 2925u, G2_FW_SINCE(2, 2, 7, 14, 0x9d1u, 0x82bu))),0x10000000u,
        "AppDbResetAllTimestamps: Resetting all record timestamps",
        "[ble.smpdb]AppDbResetAllTimestamps: Resetting all record timestamps");
    audio_ble_pair_timestamp_counter_20074344=0u;
    for(uint32_t index=0u;index<10u;index++) {
        uint8_t *row=audio_ble_privacy_rows+index*200u;
        if(!row[0x2fu]||!row[0x30u])continue;
        uint32_t timestamp=++audio_ble_pair_timestamp_counter_20074344;
        for(uint32_t i=0u;i<4u;i++)row[0xc4u+i]=(uint8_t)(timestamp>>(8u*i));
        LOG(4u,G2_FW_SINCE(2, 2, 10, 10, 2968u, G2_FW_SINCE(2, 2, 9, 22, 2935u, G2_FW_SINCE(2, 2, 7, 14, 0x9dbu, 0x835u))),0x10800000u,
            "AppDbResetAllTimestamps: Reset record[%d] timestamp to %lu",
            "[ble.smpdb]AppDbResetAllTimestamps: Reset record[%d] timestamp to %lu",
            index,timestamp);
#if G2_FW_AT_LEAST(2, 2, 9, 22)
        (void)app_db_persist_record(row);
#else
        (void)audio_ble_privacy_rewrite_record(row);
#endif
    }
    LOG(4u,G2_FW_SINCE(2, 2, 10, 10, 2977u, G2_FW_SINCE(2, 2, 9, 22, 2944u, G2_FW_SINCE(2, 2, 7, 14, 0x9e4u, 0x83eu))),0x10000000u,
        "AppDbResetAllTimestamps: All timestamps reset successfully",
        "[ble.smpdb]AppDbResetAllTimestamps: All timestamps reset successfully");
}
