/* Apollo semantic_terminal_reset_output_tracking, native 0x5e8178. */
#include <stdint.h>
#include "g2_fw_version.h"

/* 2.3.0.24 dropped both resets (no 2.3.0.24 counterpart of 2.2.10.10 0x6024e0 / 0x6024f0; the
 * session-switch state moved to the timer context). */
#if !G2_FW_AT_LEAST(2, 3, 0, 24)
/* Native RAM 0x2006e364 through 0x2006e36b. Final placement is open. */
struct audio_terminal_output_tracking {
    uint8_t active;
    uint8_t reserved[3];
    uint32_t count;
};
extern struct audio_terminal_output_tracking audio_terminal_output_tracking; /* state-base +0x294 */

/* Stock 0x5E8178 (semantic_terminal_reset_output_tracking) */
void audio_terminal_reset_output_tracking(void) {
    audio_terminal_output_tracking.active=0;
    audio_terminal_output_tracking.count=0;
}

#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* 2.2.9.22 0x5ff802 (new, follows the output-tracking reset at 0x5ff7f0): drops the session-switch
 * flag (+0x29c) and the content-sync tick (+0x2a0) together. */
extern uint8_t audio_terminal_session_switch_pending; /* state-base +0x29c */
extern uint32_t audio_terminal_session_switch_tick;   /* state-base +0x2a0 */
void audio_terminal_reset_session_switch(void) {
    audio_terminal_session_switch_pending=0;
    audio_terminal_session_switch_tick=0;
}
#endif
#endif /* !2.3.0.24 */
