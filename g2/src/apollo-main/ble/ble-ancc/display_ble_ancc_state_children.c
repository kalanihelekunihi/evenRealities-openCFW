/* Native ANCC state children 0x4bea04/14/24/36, matched to the pinned
 * Ambiq ANCC list algorithm. The control block is live product RAM. */
#include <stdint.h>
extern uint8_t audio_ble_ancc_state[]; /* 0x200695c8 */
extern void audio_ble_ancc_reset_state_machine(void); /* 0x4bf6c4 */
#include "../../include/g2_fw_version.h"
#if G2_FW_AT_LEAST(2, 2, 9, 22)
extern uint8_t audio_ble_ancc_cache[]; /* ANCS notification cache, 0x2fc bytes */
extern void audio_uart_buffer_zero(void *,uint32_t,uint32_t); /* 0x43c0e4 */
extern uint32_t audio_event_loop_remove_delayed(void (*)(void)); /* 922 0x458b52 */
extern void audio_ble_ancc_get_next_delayed_4bea7a(uint32_t event); /* 922 0x4d3eb4 */
#endif

void audio_ble_ancc_conn_open_4bea04(uint8_t conn_id, uint32_t context) {
    audio_ble_ancc_state[0] = conn_id;
    audio_ble_ancc_state[4] = (uint8_t)context;
    audio_ble_ancc_state[5] = (uint8_t)(context >> 8);
    audio_ble_ancc_state[6] = (uint8_t)(context >> 16);
    audio_ble_ancc_state[7] = (uint8_t)(context >> 24);
    audio_ble_ancc_reset_state_machine();
}

/* 2.2.9.22 0x4d3e28: after clearing the connection id, the close adapter also cancels the delayed
 * next-notification handler and zeroes the action list (state+0x1c, 0x300) and the ANCS cache. */
void audio_ble_ancc_conn_close_4bea14(void) {
    audio_ble_ancc_state[0] = 0;
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    (void)audio_event_loop_remove_delayed((void (*)(void))audio_ble_ancc_get_next_delayed_4bea7a);
    audio_uart_buffer_zero(audio_ble_ancc_state + 0x1cu, 0x300u, 0u);
    audio_uart_buffer_zero(audio_ble_ancc_cache, 0x2fcu, 0u);
#endif
    audio_ble_ancc_reset_state_machine();
}

uint32_t audio_ble_ancc_no_connection_active_4bea24(void) {
    return audio_ble_ancc_state[0] == 0u;
}

uint32_t audio_ble_ancc_action_pop_4bea36(void) {
    for (uint32_t i = 0; i < 64u; ++i) {
        uint32_t off = 0x318u - 12u * i;
        if (audio_ble_ancc_state[off] == 1u) {
            audio_ble_ancc_state[off] = 0u;
            uint32_t index = 63u - i;
            audio_ble_ancc_state[8] = (uint8_t)index;
            audio_ble_ancc_state[9] = (uint8_t)(index >> 8);
            return 1u;
        }
    }
    return 0u;
}
