/* Cordio attcWriteCmdCallback, stock 0x530de6..0x530e30.
 * This image uses one simultaneous pending write command slot. */
#include <stdint.h>

extern void audio_ble_attc_exec_callback_531ad6(uint32_t, uint32_t,
                                                  uint32_t, uint32_t);

void audio_ble_attc_write_cmd_callback_530de6(uint32_t connection_raw,
                                                void *ccb_arg, uint32_t status_raw)
{
    uint8_t *const ccb = (uint8_t *)ccb_arg;
    uint16_t *const pending = (uint16_t *)(void *)(ccb + 0x2au);
    if (*pending != 0u) {
        audio_ble_attc_exec_callback_531ad6((uint8_t)connection_raw, 0x0au,
                                             *pending, (uint8_t)status_raw);
        *pending = 0u;
    }
}
