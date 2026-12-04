#include <stdint.h>
#include "g2_fw_version.h"
/* Cordio appConnCb_t row size: 0x30, 0x44 from 2.2.7.14 (array 0x200717b0 -> 0x20071680;
 * 20 bytes appended, the 0x00..0x2f fields keep their offsets). */
#ifndef APP_CONN_CB_STRIDE
#define APP_CONN_CB_STRIDE G2_FW_SINCE(2, 2, 7, 14, 0x44u, 0x30u)
#endif

extern uint8_t audio_ble_discovery_connection_records_200717b0[];
extern uint8_t audio_ble_slave_open_flag_20074f93;
extern uint8_t audio_ble_slave_ccc_count_52c664(void);
extern void audio_ble_slave_ccc_set_52c60e(uint8_t, uint8_t, uint16_t);

#if G2_FW_AT_LEAST(2, 2, 7, 14)
extern void app_slave_dle_flush_4b5828(uint8_t conn_id, uint8_t *conn_cb); /* appSlaveDleFlush */
#endif

/* Native 0x4b3aec (appSecEncryptInd). CCC values start at offset 0x6c in the linked record.
 * 2.2.7.14 0x4b5d40: a successful encryption (status byte +3 == 0) first sends a DLE request
 * deferred by AppSlaveProcDmMsg. */
void audio_ble_slave_finish_4b3aec(const void *message, void *record)
{
    const uint8_t *bytes = (const uint8_t *)message;
    volatile uint8_t *row = (volatile uint8_t *)record;
#if G2_FW_AT_LEAST(2, 2, 7, 14)
    if (bytes[3] == 0u)
        app_slave_dle_flush_4b5828((uint8_t)*(const uint16_t *)message, (uint8_t *)record);
#endif
    if (row[6] != 0u && bytes[4] != 0u) {
        row[5] = 1u;
        row[6] = 0u;
    }
    if (audio_ble_slave_open_flag_20074f93 == 0u)
        return;
    uint8_t connection = bytes[0];
    const uint8_t *slot = audio_ble_discovery_connection_records_200717b0 +
                          ((uint32_t)connection - 1u) * APP_CONN_CB_STRIDE;
    uint32_t handle = *(const uint32_t *)(const void *)slot;
    const uint16_t *ccc = (const uint16_t *)(uintptr_t)(handle + 0x6cu);
    for (uint32_t i = 0u; (uint8_t)i < audio_ble_slave_ccc_count_52c664(); ++i) {
        uint16_t value = ccc[i];
        if (value != 0u)
            audio_ble_slave_ccc_set_52c60e(connection, (uint8_t)i, value);
    }
}
