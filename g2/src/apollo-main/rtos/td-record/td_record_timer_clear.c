/* Apollo record timer clear, native 0x597652. */
#include <stdint.h>
#include "g2_fw_version.h"

#if !G2_FW_AT_LEAST(2, 3, 0, 24)
extern uint8_t *audio_td_current_record(uint32_t);

/* Stock 0x597652 (td_record_timer_clear) */
void audio_td_record_timer_clear(uint32_t session) {
    uint8_t *record=audio_td_current_record(session);
    if(record==0) return;
    for(uint32_t i=0;i<4u;++i) record[0x88u+i]=0u;
}
#endif /* !2.3.0.24 */
