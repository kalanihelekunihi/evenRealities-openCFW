/* Native pair-record clear helpers 0x47b488 and 0x47b3cc. */
#include <stdint.h>
#include "../../include/g2_fw_version.h"
void audio_ble_pair_record_clear_a(uint8_t *record,uint8_t value) {
    record[0xc2u]=value;
}
#if G2_FW_AT_LEAST(2, 2, 7, 14)
#if !G2_FW_AT_LEAST(2, 2, 9, 22)
extern uint8_t g2_appdb_conn_flags_nvm_skip;          /* RAM 0x2007583a, AppDbConnFlagsNvmSkipSet */
#endif
extern uint8_t app_db_persist_record(uint8_t *);      /* _AppDbPersistRecord 0x47ba70 */
/* 2.2.7.14 AppDbSetCacheByHash 0x47cd0c: stores +0x86, then persists through _AppDbPersistRecord
 * unless the AT^BTDBG DBNVM test switch has turned conn-flags NVM writes off. */
void audio_ble_pair_record_clear_b(uint8_t *record,uint8_t value) {
    record[0x86u]=value;
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    (void)app_db_persist_record(record); /* 2.2.9.22 0x48326c: unconditional (AT^BTDBG DBNVM switch removed) */
#else
    if(g2_appdb_conn_flags_nvm_skip==0u) (void)app_db_persist_record(record);
#endif
}
#else
extern uint32_t audio_ble_privacy_rewrite_record(uint8_t *); /* selected 0x479b74 */
extern uint8_t audio_ble_pair_record_validate(uint8_t *); /* 0x47b730 */
void audio_ble_pair_record_clear_b(uint8_t *record,uint8_t value) {
    record[0x86u]=value;
    (void)audio_ble_privacy_rewrite_record(record);
    (void)audio_ble_pair_record_validate(record);
}
#endif
