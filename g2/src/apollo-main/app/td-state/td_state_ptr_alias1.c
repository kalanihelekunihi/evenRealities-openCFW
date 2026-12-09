/* Apollo pointer alias at native 0x597344. */
#include <stdint.h>
#include "g2_fw_version.h"

#if !G2_FW_AT_LEAST(2, 3, 0, 24)
extern uint8_t audio_td_state[0xa1dc];
/* Stock 0x597344 (td_state_ptr_alias1) */
uint8_t *audio_td_state_ptr_alias1(void) {return audio_td_state;}
#endif /* !2.3.0.24 */
