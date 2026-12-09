/* Apollo terminal_data.c store as rewritten in 2.3.0.24 (stock 0x602744..0x603096).
 *
 * 2.3.0.24 replaced the single-host terminal-data block of 2.2.6.10..2.2.10.10 (app/td-*, 0xa1dc bytes)
 * with an "open context" model: a list of agents (hosts) and a session list whose records carry the
 * owning agent id. Layout of the 0xa264-byte cluster (stock RAM 0x20108fac):
 *   0x0000 text buffer [0x800], +0x800 u16 published length, +0x802 u16 cached length
 *   0x0804 session struct [0x84c]
 *   0x1050 content ring: 64 entries of 0x208 (+0 kind, +1 text[0x201], +0x202 u16 length,
 *          +0x204 u32 content id); +0x8200 u16 count, +0x8202 u16 head, +0x8204 u32 ring session,
 *          +0x8208 u8 dirty
 *   0x925c agents: 10 entries of 0x48 (+0 u32 agent id); 0x952c u32 agent count; 0x9530 u32 selected agent
 *   0x9534 session list: +0 u32 current session, +4 u32 count, +8 temporary record,
 *          +0xa0 records (10 of 0x98: +0 u32 session id, +0x88 u32 agent id, +0x8c u8 status,
 *          +0x90 u32 response timer start, +0x94 u8 query dismissed)
 *   0x9bc4 scratch copy of the session list [0x690]
 *   0xa254 u8 session list valid, 0xa255 u8 open context applied, 0xa256 u8 temporary session,
 *   0xa257 u8, 0xa258 u8 ring armed, 0xa25c u32 armed session, 0xa260 u32 armed tick
 * Functions that have a 2.2.10.10 counterpart keep its C name; the 2.3.0.24 address is given for each.
 * The 2.2.10.10 store (app/td-*, rtos/td-*) is built only below 2.3.0.24. */
#include <stdint.h>
#include "g2_fw_version.h"

#if G2_FW_AT_LEAST(2, 3, 0, 24)

uint8_t audio_td_state[0xa264];

extern void audio_uart_buffer_zero(void *dst, uint32_t len, uint32_t fill);  /* 0x43c0e4 memset */
extern void *audio_queue_copy_bytes(void *dst, const void *src, uint32_t len); /* 0x439be4 memcpy */
extern void *aeabi_memcpy4_439c04(void *dst, const void *src, uint32_t len); /* 0x439c04 */
extern uint32_t service_time_rtc_refresh(void);                             /* 0x44b9d2 */
extern uint32_t osKernelGetTickCount(void);                                 /* 0x442880 */
extern uint32_t audio_td_bounded_string_copy(uint8_t *dest, uint32_t capacity,
                                             const uint8_t *source);        /* 0x60275c */
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t, const char *, const char *, const char *,
                               uint32_t, const char *, ...);
extern uint32_t compressed_log_output(uint32_t, const char *, const char *, ...);

#define TD (audio_td_state)
#define TD_RING (audio_td_state + 0x1050u)
#define TD_LIST (audio_td_state + 0x9534u)
#define TD_TEMP (audio_td_state + 0x953cu)
#define TD_RECORDS (audio_td_state + 0x95d4u)
#define TD_SCRATCH (audio_td_state + 0x9bc4u)
#define REC_SIZE 0x98u
#define RING_ENTRY 0x208u

static uint16_t u16(const uint8_t *p) { return *(const uint16_t *)(const void *)p; }
static uint32_t u32(const uint8_t *p) { return *(const uint32_t *)(const void *)p; }
static void set16(uint8_t *p, uint32_t v) { *(uint16_t *)(void *)p = (uint16_t)v; }
static void set32(uint8_t *p, uint32_t v) { *(uint32_t *)(void *)p = v; }

static const char module[] = "terminal.data";
static const char path[] = G2_STOCK_ROOT "\\app\\gui\\terminal\\terminal_data.c";

/* Stock 0x602744 (td_ring_index_wrap) */
uint32_t audio_td_ring_index_wrap(uint8_t *ring, uint16_t logical_index) {
    return (uint16_t)((int32_t)(logical_index + u16(ring + 0x8202u)) % 64);
}

/* 2.3.0.24 0x60279e: agent id present in a list of 0x48-byte agent entries. */
static uint32_t agent_list_contains(const uint8_t *list, uint32_t count, uint32_t agent) {
    for (uint32_t i = 0u; i < count; ++i)
        if (u32(list + i * 0x48u) == agent)
            return 1u;
    return 0u;
}

/* 2.3.0.24 0x6027c0 (td_find_record_index) */
uint32_t audio_td_find_record_index(uint32_t session, uint32_t *index) {
    if (session == 0u || index == 0 || TD[0xa254u] == 0u)
        return 0u;
    for (uint32_t i = 0u; i < u32(TD + 0x9538u); ++i) {
        if (u32(TD_RECORDS + i * REC_SIZE) == session) {
            *index = i;
            return 1u;
        }
    }
    return 0u;
}

/* 2.3.0.24 0x60280a (td_current_record) */
uint8_t *audio_td_current_record(uint32_t session) {
    if (session == UINT32_MAX)
        return u32(TD_TEMP) == UINT32_MAX ? TD_TEMP : (uint8_t *)0;
    uint32_t index;
    if (audio_td_find_record_index(session, &index) == 0u)
        return (uint8_t *)0;
    return TD_RECORDS + index * REC_SIZE;
}

/* 2.3.0.24 0x60284e (td_active_session) */
uint8_t *audio_td_active_session(void) {
    return TD[0xa254u] != 0u ? TD_LIST : (uint8_t *)0;
}

/* Stock 0x602868 (td_last_session_record) is audio_terminal_last_record_597350
 * (app/terminal-type2/terminal_type2_children_20261016.c). */

/* 2.3.0.24 0x602892 (td_session_record_at): content ring entry at a logical index. */
uint32_t audio_terminal_item_59737c(uint32_t logical_index) {
    uint8_t *ring = TD_RING;
    if ((uint16_t)logical_index >= u16(ring + 0x8200u))
        return 0u;
    return (uint32_t)(uintptr_t)(ring + audio_td_ring_index_wrap(ring, (uint16_t)logical_index) * RING_ENTRY);
}

/* Stock 0x6028be: agent id is in the open context. */
uint8_t audio_td_agent_valid_6028be(uint32_t agent) {
    return (uint8_t)(agent != 0u && agent_list_contains(TD + 0x925cu, u32(TD + 0x952cu), agent) != 0u);
}

/* 2.3.0.24 0x6028e8: agent entry by position. */
uint8_t *audio_td_agent_at_6028e8(uint32_t index) {
    if (index >= u32(TD + 0x952cu))
        return (uint8_t *)0;
    return TD + 0x925cu + index * 0x48u;
}

/* 2.3.0.24 0x602908: select the agent whose sessions are listed (0 = all). */
int32_t audio_td_agent_select_602908(uint32_t agent) {
    if (agent != 0u && audio_td_agent_valid_6028be(agent) == 0u)
        return -1;
    set32(TD + 0x9530u, agent);
    return 0;
}

/* 2.3.0.24 0x60292a (td_record_status_get) */
uint8_t audio_td_record_status_for_session(uint32_t session) {
    const uint8_t *record = audio_td_current_record(session);
    return record != 0 ? record[0x8cu] : 0u;
}

/* Stock 0x602940 (td_record_status_read): status of the current session. */
uint8_t audio_td_record_status_read(void) {
    return audio_td_record_status_for_session(u32(TD + 0x9534u));
}

/* 2.3.0.24 0x60294e (td_record_status_set). *entered is set when the status becomes 5 (query pending). */
int32_t audio_td_record_status_set_60294e(uint32_t session, uint32_t status, uint8_t *entered) {
    uint8_t *record = audio_td_current_record(session);
    if (record == 0)
        return -1;
    uint8_t previous = record[0x8cu];
    if (entered != 0)
        *entered = (uint8_t)((uint8_t)status == 5u && previous != 5u);
    record[0x8cu] = (uint8_t)status;
    if ((uint8_t)status != 5u)
        record[0x94u] = 0u;
    return 0;
}

/* Stock 0x602994 (terminal_data_dismiss_query_notification; the 2.3.0.24 body has no log). */
void audio_td_dismiss_query_notification(uint32_t session) {
    uint8_t *record = audio_td_current_record(session);
    if (record != 0)
        record[0x94u] = 1u;
}

/* 2.3.0.24 0x6029a6 (td_record_in_use_get) */
uint8_t audio_td_session_marked(uint32_t session) {
    const uint8_t *record = audio_td_current_record(session);
    return (uint8_t)(record != 0 && record[0x94u] != 0u);
}

/* 2.3.0.24 0x6029c2 (td_flag_set_with_reset): enter or leave the temporary (new) session. */
void audio_td_flag_set_with_reset(uint8_t enabled) {
    TD[0xa257u] = 0u;
    if (enabled != 0u) {
        audio_uart_buffer_zero(TD_TEMP, REC_SIZE, 0u);
        set32(TD_TEMP, UINT32_MAX);
        TD_TEMP[0x8cu] = 1u;
        set32(TD + 0x9534u, UINT32_MAX);
        TD[0xa256u] = 1u;
        audio_uart_buffer_zero(TD_RING, 0x820cu, 0u);
        set32(TD + 0x9254u, UINT32_MAX);
    } else {
        TD[0xa256u] = 0u;
        audio_uart_buffer_zero(TD_TEMP, REC_SIZE, 0u);
        if (u32(TD + 0x9534u) == UINT32_MAX)
            set32(TD + 0x9534u, 0u);
    }
}

/* Stock 0x602a4c (terminal_data_start_response_timer; the 2.3.0.24 body has no log). */
void audio_td_session_activate_597596(uint32_t session) {
    uint8_t *record = audio_td_current_record(session);
    if (record != 0)
        set32(record + 0x90u, service_time_rtc_refresh());
}

/* 2.3.0.24 0x602a62 (td_record_timer_clear) */
void audio_td_record_timer_clear(uint32_t session) {
    uint8_t *record = audio_td_current_record(session);
    if (record != 0)
        set32(record + 0x90u, 0u);
}

/* 2.3.0.24 0x602a74 (td_record_elapsed_get) */
uint32_t audio_td_record_elapsed_get_59769c(uint32_t session, uint32_t *elapsed) {
    if (elapsed == 0)
        return 0u;
    *elapsed = 0u;
    const uint8_t *record = audio_td_current_record(session);
    if (record == 0 || u32(record + 0x90u) == 0u)
        return 0u;
    uint32_t now = service_time_rtc_refresh();
    if (now < u32(record + 0x90u))
        return 0u;
    *elapsed = now - u32(record + 0x90u);
    return 1u;
}

/* 2.3.0.24 0x602ab6 (td_ring_write): append agent text to the text buffer. Stock returns nothing; this
 * returns 0 so the ASR action keeps one declaration for both stores. */
uint32_t audio_td_ring_write(const void *payload) {
    const uint8_t *packet = payload;
    uint8_t *text = TD;
    uint32_t end = u16(text + 0x800u);
    if (u16(text + 0x802u) < end)
        end = u16(text + 0x802u);
    if (end > 0x7ffu)
        end = 0x7ffu;
    if (packet[0x203u] != 0u && u16(packet) == 0u) {
        if (u16(text + 0x802u) > 0x7ffu)
            set16(text + 0x802u, 0x7ffu);
        text[u16(text + 0x802u)] = 0u;
        if (packet[0x202u] != 0u)
            set16(text + 0x800u, u16(text + 0x802u));
        return 0u;
    }
    uint32_t length = u16(packet);
    if (0x7ffu - end < length)
        length = 0x7ffu - end;
    if (length != 0u)
        (void)audio_queue_copy_bytes(text + end, packet + 2u, length);
    set16(text + 0x802u, length + end);
    text[u16(text + 0x802u)] = 0u;
    if (packet[0x202u] != 0u)
        set16(text + 0x800u, u16(text + 0x802u));
    return 0u;
}

/* Stock 0x602b4e (terminal_data_validate_session_list): every session needs a title. */
static int32_t validate_session_list(const uint8_t *list) {
    static const char function[] = "terminal_data_validate_session_list";
    static const char rejected[] = "session list rejected: empty title index=%u session=%lu";
    static const char rejected_short[] = "[terminal.data]session list rejected: empty title index=%u session=%lu";
    for (uint32_t i = 0u; i < u16(list + 4u); ++i) {
        const uint8_t *entry = list + i * 0x90u + 8u;
        if (u16(entry + 4u) != 0u)
            continue;
        if ((audio_log_flags() & 2u) != 0u)
            audio_log_extended(1u, module, path, function, 0x10du, rejected, i, u32(entry));
        if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
            (void)compressed_log_output(0x04800000u, rejected_short, rejected_short, i, u32(entry));
        return -1;
    }
    return 0;
}

/* 2.3.0.24 0x602bce (td_state_sync): install a session list, keeping the response timer of sessions that
 * are still waiting (status 2..5) and the dismissed flag of a pending query (status 5). */
static uint32_t apply_session_list(const uint8_t *list) {
    uint8_t *active = TD_LIST;
    uint8_t *next = TD_SCRATCH;
    audio_uart_buffer_zero(next, 0x690u, 0u);
    set32(next, u32(list));
    set32(next + 4u, u16(list + 4u));
    (void)aeabi_memcpy4_439c04(next + 8u, active + 8u, REC_SIZE);
    for (uint32_t i = 0u; i < u32(next + 4u); ++i) {
        uint8_t *record = next + 0xa0u + i * REC_SIZE;
        const uint8_t *old = 0;
        (void)aeabi_memcpy4_439c04(record, list + i * 0x90u + 8u, 0x90u);
        for (uint32_t j = 0u; j < u32(active + 4u); ++j) {
            if (u32(active + 0xa0u + j * REC_SIZE) == u32(record)) {
                old = active + 0xa0u + j * REC_SIZE;
                break;
            }
        }
        if (old == 0)
            continue;
        uint8_t status = record[0x8cu];
        if (status == 2u || status == 3u || status == 4u || status == 5u)
            set32(record + 0x90u, u32(old + 0x90u));
        if (record[0x8cu] == 5u)
            record[0x94u] = old[0x94u];
    }
    (void)aeabi_memcpy4_439c04(active, next, 0x690u);
    audio_uart_buffer_zero(next, 0x690u, 0u);
    TD[0xa254u] = 1u;
    return 0u;
}

/* 2.3.0.24 0x602cce (terminal_data_apply_open_context): agents at +4 (count u16 at +0), session list at
 * +0x2d8 (session id u32, count u16 at +0x2dc, 0x90-byte entries from +0x2e0). */
int32_t audio_terminal_data_apply_open_context_602cce(const void *payload) {
    static const char function[] = "terminal_data_apply_open_context";
    static const char null_payload[] = "open context rejected: null payload";
    static const char null_payload_short[] = "[terminal.data]open context rejected: null payload";
    static const char too_big[] = "open context exceeds local capacity: agents=%u sessions=%u";
    static const char too_big_short[] = "[terminal.data]open context exceeds local capacity: agents=%u sessions=%u";
    const uint8_t *context = payload;
    if (context == 0) {
        if ((audio_log_flags() & 2u) != 0u)
            audio_log_extended(1u, module, path, function, 0x13eu, null_payload);
        if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
            (void)compressed_log_output(0x04000000u, null_payload_short, null_payload_short);
        return -1;
    }
    if (u16(context) >= 11u || u16(context + 0x2dcu) >= 11u) {
        if ((audio_log_flags() & 2u) != 0u)
            audio_log_extended(1u, module, path, function, 0x144u, too_big,
                               u16(context), u16(context + 0x2dcu));
        if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
            (void)compressed_log_output(0x04800000u, too_big_short, too_big_short,
                                        u16(context), u16(context + 0x2dcu));
        return -1;
    }
    if (validate_session_list(context + 0x2d8u) != 0)
        return -1;
    audio_uart_buffer_zero(TD, 0xa264u, 0u);
    (void)apply_session_list(context + 0x2d8u);
    (void)audio_queue_copy_bytes(TD + 0x925cu, context + 4u, u16(context) * 0x48u);
    set32(TD + 0x952cu, u16(context));
    TD[0xa255u] = 1u;
    set32(TD + 0x9254u, u32(context + 0x2d8u));
    return 0;
}

/* 2.3.0.24 0x602dec (terminal_data_update_session_list) */
int32_t audio_terminal_data_update_session_list_602dec(const void *payload) {
    static const char function[] = "terminal_data_update_session_list";
    static const char too_big[] = "session list exceeds local capacity";
    static const char too_big_short[] = "[terminal.data]session list exceeds local capacity";
    const uint8_t *list = payload;
    if (list == 0 || u16(list + 4u) >= 11u) {
        if ((audio_log_flags() & 2u) != 0u)
            audio_log_extended(1u, module, path, function, 0x157u, too_big);
        if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
            (void)compressed_log_output(0x04000000u, too_big_short, too_big_short);
        return -1;
    }
    if (validate_session_list(list) != 0)
        return -1;
    return (int32_t)apply_session_list(list);
}

/* 2.3.0.24 0x602e52 (terminal_data_bind_temp_session_response_timer; no log and no preconditions in
 * 2.3.0.24, the caller checks them): give the new session the temporary record's timer. */
uint32_t audio_td_bind_temp_session_response_timer(uint32_t session) {
    uint8_t *record = audio_td_current_record(session);
    if (record == 0)
        return 0u;
    set32(record + 0x90u, u32(TD + 0x95ccu));
    set32(TD + 0x9254u, session);
    return 1u;
}

/* Stock 0x602e7a (td_session_bind_store): set the current session. */
void audio_td_session_bind_store(uint32_t session) {
    set32(TD + 0x9534u, session);
}


/* 2.3.0.24 0x602e80 (td_session_find_by_id): newest ring entry with a content id. */
uint32_t audio_td_session_find_by_id(uint8_t *ring, uint32_t session, uint16_t *logical_index) {
    if (ring == 0 || logical_index == 0)
        return 0u;
    for (uint32_t remaining = u16(ring + 0x8200u); (uint16_t)remaining != 0u; --remaining) {
        uint16_t index = (uint16_t)(remaining - 1u);
        if (u32(ring + audio_td_ring_index_wrap(ring, index) * RING_ENTRY + 0x204u) == session) {
            *logical_index = index;
            return 1u;
        }
    }
    return 0u;
}

/* 2.3.0.24 0x602ed6 (terminal_data_append_agent_content): content event +4 u32 id, +8 u8 kind,
 * +10 u16-prefixed text. Replaces the entry with the same id (returns 3) or appends one,
 * dropping the oldest when the ring is full (returns 2). */
uint8_t audio_terminal_data_append_agent_content(const void *payload, uint16_t *out_index) {
    const uint8_t *event = payload;
    uint8_t *ring = TD_RING;
    uint16_t index;
    if (out_index != 0)
        *out_index = 0xffffu;
    if (event == 0)
        return 0u;
    if (audio_td_session_find_by_id(ring, u32(event + 4u), &index) != 0u) {
        uint8_t *entry = ring + audio_td_ring_index_wrap(ring, index) * RING_ENTRY;
        entry[0] = event[8];
        set16(entry + 0x202u, audio_td_bounded_string_copy(entry + 1u, 0x201u, event + 10u));
        if (out_index != 0)
            *out_index = index;
        if (TD[0xa258u] == 0u)
            ring[0x8208u] = 1u;
        return 3u;
    }
    uint32_t physical;
    if (u16(ring + 0x8200u) >= 64u) {
        physical = u16(ring + 0x8202u);
        set16(ring + 0x8202u, (u16(ring + 0x8202u) + 1u) & 63u);
        index = 63u;
    } else {
        index = u16(ring + 0x8200u);
        physical = audio_td_ring_index_wrap(ring, index);
        set16(ring + 0x8200u, u16(ring + 0x8200u) + 1u);
    }
    uint8_t *entry = ring + (uint16_t)physical * RING_ENTRY;
    audio_uart_buffer_zero(entry, RING_ENTRY, 0u);
    set32(entry + 0x204u, u32(event + 4u));
    entry[0] = event[8];
    set16(entry + 0x202u, audio_td_bounded_string_copy(entry + 1u, 0x201u, event + 10u));
    if (out_index != 0)
        *out_index = index;
    if (TD[0xa258u] == 0u)
        ring[0x8208u] = 1u;
    return 2u;
}

/* 2.3.0.24 0x602ff2 (td_session_struct_copy_out): copy the session struct in. Stock has no null check
 * and returns the copy's result; 0 is returned for the unported caller. */
uint32_t audio_td_session_struct_copy_out(const void *source) {
    (void)audio_queue_copy_bytes(TD + 0x804u, source, 0x84cu);
    return 0u;
}

/* 2.3.0.24 0x603004 (td_session_ring_reset): clear the content ring for a session and arm it. */
void audio_td_session_ring_reset_603004(uint32_t session) {
    audio_uart_buffer_zero(TD_RING, 0x820cu, 0u);
    set32(TD + 0x9254u, session);
    TD[0xa258u] = 1u;
    set32(TD + 0xa25cu, session);
    set32(TD + 0xa260u, osKernelGetTickCount());
    if (u32(TD + 0xa260u) == 0u)
        set32(TD + 0xa260u, 1u);
}

/* 2.3.0.24 0x603056: disarm the ring. */
void audio_td_ring_disarm_603056(void) {
    TD[0xa258u] = 0u;
    set32(TD + 0xa25cu, 0u);
    set32(TD + 0xa260u, 0u);
}

/* Stock 0x603048 (td_ring_reset_wrapper): disarm the ring and mark it dirty. */
void audio_td_ring_reset_wrapper(void) {
    audio_td_ring_disarm_603056();
    TD_RING[0x8208u] = 1u;
}

/* Stock 0x603072: refresh the armed tick. */
void audio_td_ring_touch_603072(void) {
    if (TD[0xa258u] == 0u)
        return;
    set32(TD + 0xa260u, osKernelGetTickCount());
    if (u32(TD + 0xa260u) == 0u)
        set32(TD + 0xa260u, 1u);
}

#endif
