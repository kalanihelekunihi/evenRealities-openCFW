/* Stock flag-B setter entry, 0x597572..0x59758d, through the C-owned TD provider. */
#include <stdint.h>
#include "g2_fw_version.h"

#if !G2_FW_AT_LEAST(2, 3, 0, 24)
extern void audio_td_flag_set_with_reset(uint8_t);
void audio_td_flag_b_set_597572(uint32_t enabled) {
    audio_td_flag_set_with_reset((uint8_t)enabled);
}
#endif /* !2.3.0.24 */
