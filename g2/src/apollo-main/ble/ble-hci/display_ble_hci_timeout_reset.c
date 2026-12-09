/* Native hciCmdTimeout 0x52aee6 and DmDevReset 0x4b3026. */
#include <stdint.h>
#include "../../include/g2_fw_version.h"
#if G2_FW_AT_LEAST(2, 2, 7, 14)
#include "../ble-diag/ble_diag_stats.h"
#endif
extern uint8_t audio_ble_dm_handler_state[]; /* live 0x20073b78 */
extern void *audio_wsf_msg_alloc(uint16_t); /* selected 0x4bf99e */
extern void audio_wsf_msg_send(uint8_t,void *); /* selected 0x4bf9ba */
extern void audio_ble_hci_driver_radio_shutdown(void); /* 0x4b49ce */
extern void audio_ble_hci_driver_radio_boot(uint8_t); /* 0x4b48a6 */

#if G2_FW_AT_LEAST(2, 2, 10, 10)
extern void app_ble_recov_mark_4cb8a8(void); /* 2.2.10.10 0x4cb8a8 */
#endif
extern void audio_ble_dm_device_reset(void); /* opencfw U5: now provided by the Cordio unit */
void audio_ble_hci_command_timeout(void *event) {
    (void)event;
#if G2_FW_AT_LEAST(2, 2, 7, 14)
    /* 2.2.7.14 hciCmdTimeout 0x530422: log the timed-out opcode (hciCmdCb.cmdOpcode +0x18). */
    extern uint8_t audio_ble_hci_cmd_state_20073a90[];
    ble_diag_hci_cmd_timeout(*(volatile uint16_t *)(void *)(audio_ble_hci_cmd_state_20073a90 + 0x18u));
#endif
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    (void)ble_diag_recov_wait(200u); /* 922 hciCmdTimeout 0x540e5a */
#endif
#if G2_FW_AT_LEAST(2, 2, 10, 10)
    app_ble_recov_mark_4cb8a8(); /* 2.2.10.10 hciCmdTimeout 0x543704 */
#endif
    audio_ble_hci_driver_radio_shutdown();
    audio_ble_hci_driver_radio_boot(0u);
    audio_ble_dm_device_reset();
}
