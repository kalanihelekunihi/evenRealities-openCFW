/* Stock Terminal FSM event-34 action at 0x5e54a2. */
#include <stdint.h>
#include "g2_fw_version.h"

#if G2_FW_AT_LEAST(2, 3, 0, 24)
/* 2.3.0.24 0x603d34: rebuilds the system menu (0x601bd8, argument 0), resets the mode
 * with 1 and hands the restore to 0x603b98 with the candidate lookup enabled. */
extern void audio_terminal_system_menu_build_601bd8(uint32_t);
extern void audio_terminal_reset_mode_5eae2c(uint32_t);
extern int32_t audio_terminal_runtime_event_from_ble(uint8_t, uint8_t, uint32_t);

int32_t audio_terminal_ui_action_5e54a2(uint32_t old_state,
                                         uint32_t event_payload) {
    audio_terminal_system_menu_build_601bd8(0u);
    audio_terminal_reset_mode_5eae2c(1u);
    return audio_terminal_runtime_event_from_ble((uint8_t)old_state, 1u,
                                                 event_payload & 0x0fffffffu);
}

#else
extern uint8_t audio_terminal_ui_state_base[0x2a0];
extern uint8_t audio_ux_get_system_ble_status(void);
extern uint8_t audio_terminal_runtime_event_from_ble(uint8_t ble_status);
extern int32_t audio_terminal_ui_action_5e583c(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e522e(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e5290(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e52c2(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e6548(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e641c(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e57c6(uint32_t, uint32_t);

int32_t audio_terminal_ui_action_5e54a2(uint32_t old_state,
                                         uint32_t event_payload) {
    uint32_t old_byte = (uint8_t)old_state;
    if ((uint8_t)event_payload == 1u || (uint8_t)event_payload == 2u) {
        (void)audio_terminal_ui_action_5e583c(old_byte, 0u);
        return 8;
    }
    uint8_t event = audio_terminal_runtime_event_from_ble(
        audio_ux_get_system_ble_status());
    if (event == 2u) {
        (void)audio_terminal_ui_action_5e522e(old_byte, event_payload);
        return 4;
    }
    if (event == 3u) {
        (void)audio_terminal_ui_action_5e5290(old_byte, event_payload);
        return 4;
    }
    if (event == 4u) {
        (void)audio_terminal_ui_action_5e52c2(old_byte, event_payload);
        return 4;
    }
    if (event == 22u) {
        uint32_t session = *(const uint32_t *)(const void *)
            (audio_terminal_ui_state_base + 0x288u);
        (void)audio_terminal_ui_action_5e6548(old_byte, session);
        return 11;
    }
    if (event == 7u) {
        (void)audio_terminal_ui_action_5e641c(old_byte, 1u);
        return 10;
    }
    (void)audio_terminal_ui_action_5e57c6(old_byte, event_payload);
    return 3;
}
#endif /* 2.3.0.24 */
