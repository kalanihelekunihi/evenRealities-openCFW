/* Stock Terminal elapsed-label refresh 0x5e4902. */
#include <stdint.h>
#include "g2_fw_version.h"

#if G2_FW_AT_LEAST(2, 3, 0, 24)
extern uint8_t audio_td_state[];
#else
extern uint32_t audio_td_counter_b_get(void); /* C-owned stock 0x5973dc */
#endif
extern uint32_t audio_td_record_elapsed_get_59769c(uint32_t record,
                                                    uint32_t *seconds);
extern void audio_terminal_elapsed_text_5e48b8(uint32_t seconds);
extern void audio_terminal_elapsed_clear_5e4894(void);

void audio_terminal_elapsed_refresh_5e4902(void) {
    uint32_t seconds;
#if G2_FW_AT_LEAST(2, 3, 0, 24)
    /* 2.3.0.24 0x603244 (terminal_elapsed_refresh): current session loaded inline from the store (+0x9534) */
    uint32_t record = *(const uint32_t *)(const void *)(audio_td_state + 0x9534u);
#else
    uint32_t record = audio_td_counter_b_get();
#endif
    if (audio_td_record_elapsed_get_59769c(record, &seconds) != 0u)
        audio_terminal_elapsed_text_5e48b8(seconds);
    else
        audio_terminal_elapsed_clear_5e4894();
}
