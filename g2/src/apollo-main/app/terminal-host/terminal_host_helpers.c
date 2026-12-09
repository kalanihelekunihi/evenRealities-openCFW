/* Apollo host-status and terminal-data getters 0x5e8294/2e6,0x59734a/3dc. */
#include <stdint.h>
#include "g2_fw_version.h"

extern uint8_t audio_td_state[0xa1dc]; /* native RAM 0x2010fd20 */

#if !G2_FW_AT_LEAST(2, 3, 0, 24) /* 2.3.0.24 has no HOST_STATUS_* strings, is_processing or alias2 */
static const char no_host[]="HOST_STATUS_NO_HOST";
static const char offline[]="HOST_STATUS_OFFLINE";
static const char streaming[]="HOST_STATUS_STREAMING";
static const char unknown[]="HOST_STATUS_UNKNOWN";

/* Stock 0x5E82E6 (semantic_terminal_host_status_name) */
const char *audio_terminal_host_status_name(uint32_t status) {
    switch((uint8_t)status) {
    case 0:return no_host;
    case 1:return offline;
    case 2:return streaming;
    default:return unknown;
    }
}

/* Stock 0x5E8294 (semantic_terminal_state_is_processing) */
uint8_t audio_terminal_state_is_processing(uint32_t state) {
    uint8_t value=(uint8_t)state;
    return (uint8_t)(value>=1u && value<=3u);
}

/* Stock 0x59734A (td_state_ptr_alias2) */
uint8_t *audio_td_state_ptr_alias2(void) {return audio_td_state;}
#endif

/* Stock 0x5973DC (td_counter_b_get); 2.3.0.24 inlines it as a load of store +0x9534 (0x603248). */
uint32_t audio_td_counter_b_get(void) {
    const uint8_t *p=audio_td_state+G2_FW_SINCE(2, 3, 0, 24, 0x9534u, 0x9564u);
    return (uint32_t)p[0]|((uint32_t)p[1]<<8)|
           ((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);
}
__typeof__(audio_td_counter_b_get) audio_terminal_counter_b_get_5973dc
    __attribute__((alias("audio_td_counter_b_get")));
