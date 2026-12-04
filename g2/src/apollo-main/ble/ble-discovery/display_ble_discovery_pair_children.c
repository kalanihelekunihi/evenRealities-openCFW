/* Native DmConnSecLevel 0x4b71b2 and pair-name update 0x47b3ae. */
#include <stdint.h>
#include "../../include/g2_fw_version.h"
extern uint8_t app_db_persist_record(uint8_t *); /* _AppDbPersistRecord 0x47ba70 (2.2.7.14) */
extern uint8_t audio_dm_connection_records[]; /* RAM 0x200712a4 */
extern void *audio_queue_copy_bytes(void *,const void *,uint32_t);
extern uint32_t audio_ble_privacy_rewrite_record(uint8_t *);
extern uint8_t audio_ble_pair_record_validate(uint8_t *);
void audio_ble_pair_record_update_name_47b3ae(uint8_t *record,const uint8_t *name){
    (void)audio_queue_copy_bytes(record+0x87u,name,16u);
#if G2_FW_AT_LEAST(2, 2, 7, 14)
    (void)app_db_persist_record(record); /* 2.2.7.14 0x47ccf4 */
#else
    (void)audio_ble_privacy_rewrite_record(record);
    (void)audio_ble_pair_record_validate(record);
#endif
}
