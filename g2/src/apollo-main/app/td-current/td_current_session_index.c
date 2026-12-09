/* Apollo current-session index helpers 0x5eca48/5ecaac/5ecafa. */
#include <stdint.h>
#include "g2_fw_version.h"

#if G2_FW_AT_LEAST(2, 3, 0, 24)
/* 2.3.0.24 terminal session index helpers 0x60a0b2..0x60a2a2. When the open context lists more
 * than one agent and the sessions belong to different agents, the list is filtered to the
 * selected agent (td+0x9530); counts and indices are over the visible (filtered) records. */
extern uint8_t audio_td_state[];
extern uint8_t *audio_td_active_session(void);
extern uint8_t *audio_td_agent_at_6028e8(uint32_t);

#define TD_U32(off) (*(const uint32_t *)(const void *)(audio_td_state + (off)))
#define LIST_U32(list, off) (*(const uint32_t *)(const void *)((list) + (off)))

/* Stock 0x60a0b2: agent entry with this id. */
uint8_t *audio_td_agent_find_60a0b2(uint32_t agent) {
    for (uint32_t i = 0u; i < TD_U32(0x952cu); ++i) {
        uint8_t *entry = audio_td_agent_at_6028e8(i);
        if (entry != 0 && *(const uint32_t *)(const void *)entry == agent)
            return entry;
    }
    return (uint8_t *)0;
}

/* 2.3.0.24 0x60a0dc: several agents and the sessions are not all of one agent. */
uint8_t audio_td_agent_filter_active_60a0dc(void) {
    const uint8_t *list = audio_td_active_session();
    if (TD_U32(0x952cu) < 2u)
        return 0u;
    if (list == 0 || LIST_U32(list, 4u) == 0u)
        return 1u;
    uint32_t first = LIST_U32(list, 0x128u);
    for (uint32_t i = 1u; i < LIST_U32(list, 4u) && i < 10u; ++i)
        if (LIST_U32(list, 0x128u + i * 0x98u) != first)
            return 1u;
    return 0u;
}

/* 2.3.0.24 0x60a18c: visible record at a filtered index. */
uint8_t *audio_td_visible_record_60a18c(int32_t index) {
    uint8_t *list = audio_td_active_session();
    uint32_t agent = audio_td_agent_filter_active_60a0dc() != 0u ? TD_U32(0x9530u) : 0u;
    int16_t wanted = (int16_t)index;
    if (list == 0 || wanted < 0)
        return (uint8_t *)0;
    int16_t seen = 0;
    for (uint32_t i = 0u; i < LIST_U32(list, 4u) && i < 10u; ++i) {
        if (agent != 0u && LIST_U32(list, 0x128u + i * 0x98u) != agent)
            continue;
        if (seen == wanted)
            return list + 0xa0u + i * 0x98u;
        seen++;
    }
    return (uint8_t *)0;
}

/* Stock 0x60a1fc: session id at a filtered index. */
uint32_t audio_td_visible_session_id_60a1fc(int32_t index) {
    const uint8_t *record = audio_td_visible_record_60a18c((int16_t)index);
    return record != 0 ? *(const uint32_t *)(const void *)record : 0u;
}

/* 2.3.0.24 0x60a230: the open context was applied (replaces td_has_active_session). */
uint8_t audio_td_has_active_session(void) {
    return audio_td_state[0xa255u];
}

extern uint32_t audio_terminal_session_count_5eca48(void); /* 0x60a140 */

/* Stock 0x60a238 (current_session_index_signed) */
int32_t audio_td_current_session_index_signed(void) {
    const uint8_t *list = audio_td_active_session();
    if (list == 0)
        return -1;
    uint32_t count = audio_terminal_session_count_5eca48();
    for (uint32_t i = 0u; i < count; ++i) {
        const uint8_t *record = audio_td_visible_record_60a18c((int16_t)i);
        if (record != 0 && *(const uint32_t *)(const void *)record == LIST_U32(list, 0u))
            return (int16_t)i;
    }
    if (count != 0u)
        return 0;
    return audio_td_state[0xa255u] != 0u ? -1 : -2;
}

/* Stock 0x60a294 (current_session_index_u16) */
uint16_t audio_td_current_session_index(void) {
    return (uint16_t)(int16_t)audio_td_current_session_index_signed();
}
__typeof__(audio_td_current_session_index) audio_terminal_display_fallback_5ecafa
    __attribute__((alias("audio_td_current_session_index")));

#else
extern uint8_t *audio_td_active_session(void);
extern uint8_t audio_td_has_active_session(void);

static uint32_t load_u32(const uint8_t *p) {
    return (uint32_t)p[0]|((uint32_t)p[1]<<8)|
           ((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);
}

/* Stock 0x5ECA48 (active record count, capped at 10): single body
 * audio_terminal_session_count_5eca48 in
 * app/terminal-session/terminal_session_select_5ecc1a.c, aliased there. */
extern uint32_t audio_td_active_record_count(void); /* 0x5eca48 */

/* Stock 0x5ECAAC (current_session_index_signed) */
int32_t audio_td_current_session_index_signed(void) {
    const uint8_t *active=audio_td_active_session();
    if(active==0) return -1;
    uint32_t count=audio_td_active_record_count();
    uint32_t current=load_u32(active+4u);
    for(uint32_t i=0;i<count;++i) {
        if(load_u32(active+0x9cu+i*0x90u)==current)
            return (int16_t)i;
    }
    return audio_td_has_active_session()!=0u?-1:-2;
}

/* Stock 0x5ECAFA (current_session_index, unsigned) */
uint16_t audio_td_current_session_index(void) {
    return (uint16_t)(int16_t)audio_td_current_session_index_signed();
}
/* The terminal display fallback name is the same 0x5ecafa entry (the uint16_t
 * result is zero-extended in r0 by the callee, as the former wrapper did). */
__typeof__(audio_td_current_session_index) audio_terminal_display_fallback_5ecafa
    __attribute__((alias("audio_td_current_session_index")));
#endif /* 2.3.0.24 */
