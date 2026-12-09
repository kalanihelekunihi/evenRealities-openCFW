/* Apollo terminal candidate-session selector, native 0x5e505a. */
#include <stdint.h>
#include "g2_fw_version.h"

#if G2_FW_AT_LEAST(2, 3, 0, 24)
/* 2.3.0.24 0x603b0a: same selection order as 1010, with the 2.3.0.24 store: the candidate
 * status is 5, the session list comes from td_active_session 0x60284e (count at +4,
 * rows of 0x98 bytes, status byte at +0x12c, session id at +0xa0) and the current
 * session is the store word at +0x9534. */
extern uint8_t audio_td_state[];
extern uint8_t *audio_td_active_session(void);         /* 0x60284e */
extern uint32_t audio_terminal_runtime_saved_session;  /* UI +0x284 */
extern uint8_t audio_td_record_status_for_session(uint32_t); /* 0x60292a */
extern uint8_t audio_td_session_marked(uint32_t);      /* 0x6029a6 */

static uint32_t load_u32(const uint8_t *p) {
    return (uint32_t)p[0]|((uint32_t)p[1]<<8)|
           ((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);
}

uint32_t audio_terminal_candidate_session_for_runtime(void) {
    uint8_t *records=audio_td_active_session();
    uint32_t saved=audio_terminal_runtime_saved_session;
    uint32_t current=load_u32(audio_td_state+0x9534u);
    if(saved!=0u && audio_td_record_status_for_session(saved)==5u &&
       audio_td_session_marked(saved)==0u) return saved;
    if(current!=0u && audio_td_record_status_for_session(current)==5u &&
       audio_td_session_marked(current)==0u) return current;
    if(records==0) return 0u;
    for(uint32_t i=0;i<load_u32(records+4u);++i) {
        const uint8_t *row=records+i*0x98u;
        if(row[0x12cu]!=5u) continue;
        uint32_t session=load_u32(row+0xa0u);
        if(audio_td_session_marked(session)==0u) return session;
    }
    return 0u;
}

#else
extern uint8_t *audio_td_active_records_ptr(void); /* 0x59732a (bl 0x5e505c) */
extern uint32_t audio_terminal_runtime_saved_session;
extern uint32_t audio_td_counter_b_get(void);
extern uint8_t audio_td_record_status_for_session(uint32_t);
extern uint8_t audio_td_session_marked(uint32_t);

static uint32_t load_u32(const uint8_t *p) {
    return (uint32_t)p[0]|((uint32_t)p[1]<<8)|
           ((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);
}

/* Stock 0x5E505A (terminal_candidate_session_for_runtime) */
uint32_t audio_terminal_candidate_session_for_runtime(void) {
    uint8_t *records=audio_td_active_records_ptr();
    uint32_t saved=audio_terminal_runtime_saved_session;
    uint32_t current=audio_td_counter_b_get();
    if(saved!=0u && audio_td_record_status_for_session(saved)==2u &&
       audio_td_session_marked(saved)==0u) return saved;
    if(current!=0u && audio_td_record_status_for_session(current)==2u &&
       audio_td_session_marked(current)==0u) return current;
    if(records==0) return 0u;
    uint32_t count=load_u32(records+8u);
    for(uint32_t i=0;i<count;++i) {
        const uint8_t *row=records+i*0x90u;
        if(row[0x122u]!=2u) continue;
        uint32_t session=load_u32(row+0x9cu);
        if(audio_td_session_marked(session)==0u) return session;
    }
    return 0u;
}
#endif /* 2.3.0.24 */
