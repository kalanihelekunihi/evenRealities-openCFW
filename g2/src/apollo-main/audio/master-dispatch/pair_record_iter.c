#include <stdint.h>
#include "../../include/g2_fw_version.h"

extern uint8_t audio_ble_dm_conn_state_table_20067a30[];

/* Native 0x47a630. The native continuation checks up to nine following
 * rows from the supplied pointer; it does not clamp to the table end.
 * 2.2.7.14 0x47bee0 also skips rows whose byte +0x30 is 0. */
/* 2.2.9.22 0x482444: current is first resolved to its slot (a pointer outside the table returns 0), then only the
 * slots after it are scanned, so the walk no longer runs past the 10-slot table. */
uint32_t audio_ble_pair_record_next_47a630(uint32_t current)
{
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    const uintptr_t table = (uintptr_t)audio_ble_dm_conn_state_table_20067a30;
    uint8_t index = 0u;
    if (current != 0u) {
        for (index = 0u; index < 10u; index++) {
            if (table + (uint32_t)index * 200u == (uintptr_t)current)
                break;
        }
        if (index >= 10u)
            return 0u;
        index++;
    }
    for (; index < 10u; index++) {
        const uintptr_t row = table + (uint32_t)index * 200u;
        if (*(const volatile uint8_t *)(row + 0x2fu) != 0u && *(const volatile uint8_t *)(row + 0x30u) != 0u)
            return (uint32_t)row;
    }
    return 0u;
#else
    uintptr_t row = current == 0u
                  ? (uintptr_t)audio_ble_dm_conn_state_table_20067a30
                  : (uintptr_t)current + 200u;
    uint32_t remaining = current == 0u ? 10u : 9u;
    while (remaining-- != 0u) {
        if (*(const volatile uint8_t *)(row + 0x2fu) != 0u
#if G2_FW_AT_LEAST(2, 2, 7, 14)
            && *(const volatile uint8_t *)(row + 0x30u) != 0u
#endif
            )
            return (uint32_t)row;
        row += 200u;
    }
    return 0u;
#endif
}
