/* Cordio attcCcbByHandle at stock Main 0x531a7c. */
#include <stdint.h>

extern uint8_t audio_ble_attc_state[];
extern uint32_t DmConnIdByHandle(uint32_t);

uint8_t *audio_ble_attc_ccb_by_handle_531a7c(uint32_t handle_raw,
                                               uint32_t slot_raw)
{
    uint8_t connection = (uint8_t)DmConnIdByHandle((uint16_t)handle_raw);
    if (connection == 0u)
        return 0;
    return audio_ble_attc_state + ((uint32_t)connection - 1u) * 0x84u +
           (uint32_t)(uint8_t)slot_raw * 0x2cu;
}
