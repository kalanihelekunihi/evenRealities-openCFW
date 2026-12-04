/* Authenticated Main ROM record at 0x78c9e4, ending before "ble.mgr". */
#include <stdint.h>

#include "../../include/g2_fw_version.h"

#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* 2.2.9.22 keeps appMasterCfg_t in RAM (.data 0x200003e0): the reconnect code rewrites the scan
 * interval/window (ble_scan_duty_set_4ae0f0: dense 0xa0/0x80, low duty 0x640/0x60). */
__attribute__((used))
uint8_t audio_ble_master_registration_table[8] = {
    0xa0, 0x00, 0x80, 0x00, 0x10, 0x27, 0x00, 0x01
};
#else
__attribute__((used, section(".g2_flash_0078c9e4")))
const uint8_t audio_ble_master_registration_table[8] = {
    0xa0, 0x00, 0x80, 0x00, 0x10, 0x27, 0x00, 0x01
};
#endif

_Static_assert(sizeof(audio_ble_master_registration_table) == 8,
               "stock BLE master registration extent");
