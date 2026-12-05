#include <stdint.h>
#include "../../include/g2_fw_version.h"

extern uint8_t audio_ble_dm_privacy_state[];
extern uint8_t audio_ble_dm_conn_state_table_20067a30[];
extern uint32_t audio_ble_pair_timestamp_counter_20074344;
#if G2_FW_AT_LEAST(2, 2, 9, 22)
extern uint32_t app_db_next_timestamp(void); /* _dbNextTimestamp 2.2.9.22 0x47f518 */
#define APP_DB_NEXT_STAMP() app_db_next_timestamp()
#else
#define APP_DB_NEXT_STAMP() (++audio_ble_pair_timestamp_counter_20074344)
#endif
extern int32_t g2_lfs_memcmp(const void *, const void *, uint32_t);

extern uint32_t audio_ble_pair_address_type_4d2aa8(uint32_t type); /* opencfw U5: now provided by the Cordio unit */

extern uint32_t audio_ble_pair_address_equal_4d294a(const void *row, const void *address); /* opencfw U5: now provided by the Cordio unit */

/* Native 0x47ad74: ten 200-byte AppDb rows, first matching row wins.
 * 2.2.9.22 0x482c04: the touch stamp comes from _dbNextTimestamp. */
uint32_t audio_ble_pair_record_find_47ad74(uint32_t type, const void *address)
{
    uint8_t match_type = (uint8_t)audio_ble_pair_address_type_4d2aa8((uint8_t)type);
    for (uint32_t index = 0u; index < 10u; ++index) {
        uint8_t *row = audio_ble_dm_conn_state_table_20067a30 + index * 200u;
#if G2_FW_AT_LEAST(2, 2, 7, 14)
        /* 2.2.7.14 0x47c690: also skips rows whose record is not marked valid (+0x30). */
        if (row[0x2fu] != 0u && row[0x30u] != 0u && row[6] == match_type &&
#else
        if (row[0x2fu] != 0u && row[6] == match_type &&
#endif
            audio_ble_pair_address_equal_4d294a(row, address) != 0u) {
            uint32_t stamp = APP_DB_NEXT_STAMP();
            *(uint32_t *)(void *)(row + 0xc4u) = stamp;
            return (uint32_t)(uintptr_t)row;
        }
    }
    return 0u;
}
