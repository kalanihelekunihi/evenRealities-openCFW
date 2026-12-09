/* Apollo session structure copy-out, native 0x597be4. */
#include <stdint.h>
#include "g2_fw_version.h"

#if !G2_FW_AT_LEAST(2, 3, 0, 24)
extern uint8_t audio_td_state[0xa1dc];

/* Stock 0x597BE4 (td_session_struct_copy_out) */
uint32_t audio_td_session_struct_copy_out(const void *source) {
    if(source==0) return UINT32_MAX;
    const uint8_t *p=source;
    for(uint32_t i=0;i<0x84cu;++i) audio_td_state[0x808u+i]=p[i];
    return 0u;
}
#endif /* !2.3.0.24 */
