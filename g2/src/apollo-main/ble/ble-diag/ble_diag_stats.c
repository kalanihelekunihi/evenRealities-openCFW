/* BLE link diagnostics and statistics (new in 2.2.7.14, platform/ble, one IAR unit 0x4b9938-0x4bb226).
 *
 * Per-link connection state, per-role counters (role 0 = link 1, role 1 = link 2), HCI transport
 * recovery sessions, WSF buffer/TX-wait stall tracking, and an hourly flush that writes the
 * counters as 8-word records through the persistent event ring (ring_wear_persist 0x48eb32,
 * 2.2.7.14 0x475012). Event ids are 0x0001ggnn; every record word 0 packs (link & 3) |
 * (kind << 2 & 0x1c) | (flags << 21), word 4 is the tick count at emission.
 *
 * Addresses are 2.2.7.14 (this unit has no 2.2.6.10 counterpart). RAM objects keep the stock
 * 2.2.7.14 addresses in their comments. */
#include <stdint.h>
#include <stddef.h>
#include "../../include/g2_fw_version.h"

#if G2_FW_AT_LEAST(2, 2, 7, 14)

extern void *memcpy(void *dst, const void *src, size_t n);
extern void *memset(void *dst, int c, size_t n);
extern uint32_t g2_irq_save_47dce4(void);           /* 2.2.6.10 0x47dce4; 2.2.7.14 0x47ea64 */
extern uint32_t xTaskGetTickCount(void);           /* 2.2.7.14 0x45520e */
extern uint32_t xTaskGetTickCountFromISR(void);    /* 2.2.7.14 0x455216 */
extern void audio_uart_ring_wear_persist_48eb32(uint32_t key, uint32_t length, const void *payload); /* 2.2.7.14 0x475012 */
extern void ring_persist_flush_request(void);      /* 2.2.7.14 0x475070 */
extern uint8_t DmConnRole(uint8_t connId);         /* 2.2.7.14 0x4b9884 */
extern void fw_event_loop_push_delayed(void (*fn)(uint32_t), uint32_t param, uint32_t delay); /* 2.2.7.14 0x47773e */
extern void fw_event_loop_remove_delayed(void (*fn)(uint32_t));                               /* 2.2.7.14 0x47788e */
#if G2_FW_AT_LEAST(2, 2, 9, 22)
extern uint32_t compressed_log_output_urgent_43d090(uint32_t mask, const char *format, const char *copy, ...); /* 0x43d090 */
extern uint8_t compress_log_flush_wait_43d2de(uint32_t seq, uint32_t timeout_ms);                             /* 0x43d2de */
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t, const char *, const char *, const char *, uint32_t, const char *, ...);
extern uint32_t compress_log_output(uint32_t, const char *, const char *, ...);
static const char tp_module[] = "bt.recov";
void ble_diag_connect_fail_state(uint8_t link, uint8_t stage, uint8_t status, uint16_t reason, uint8_t state);
static const char tp_source_file[] = G2_STOCK_ROOT "\\platform\\service\\tracepoint\\port\\tp_bt_diag.c";
#endif

static inline void irq_restore(uint32_t primask)
{
    __asm__ volatile("msr primask, %0" :: "r"(primask) : "memory");
}

/* Per-link state, 4 x 32 bytes, RAM 0x200722d8 (indexed by link & 3). */
typedef struct {
    uint32_t open_count;   /* +0x00 */
    uint32_t conn_count;   /* +0x04 connect attempts */
    uint32_t open_tick;    /* +0x08 */
    uint32_t conn_tick;    /* +0x0c */
    uint8_t opened;        /* +0x10 */
    uint8_t connecting;    /* +0x11 */
    uint8_t conn_kind;     /* +0x12 */
    uint8_t ready;         /* +0x13 */
    uint8_t state;         /* +0x14 */
    int8_t rssi;           /* +0x15 */
    uint8_t pad16[2];
    uint32_t rssi_tick;    /* +0x18 */
    uint8_t rssi_valid;    /* +0x1c */
    uint8_t no_timeout;    /* +0x1d */
    uint16_t reason;       /* +0x1e */
#if G2_FW_AT_LEAST(2, 2, 10, 10)
    uint16_t peer_hash;    /* +0x20 (2.2.10.10, 36-byte rows at RAM 0x20073650): addr type | salted peer hash << 4 */
    uint16_t pad22;
#endif
} ble_diag_link_t;

/* Per-role connection counters, 2 x 24 bytes, RAM 0x20073b44. */
typedef struct {
    uint16_t conn[4];      /* +0 attempts, +2 ok, +4 attempts (kind), +6 ok (kind) */
    uint8_t fail_class[4]; /* +8 */
    uint8_t close_class[4];/* +12 */
    uint32_t up_ms;        /* +16 */
    uint32_t seq;          /* +20 */
} ble_diag_role_t;

/* Per-role RSSI buckets, 2 x 16 bytes, RAM 0x20074150. */
typedef struct {
    uint16_t bucket[4];
    uint32_t samples;
    uint32_t seq;
} ble_diag_rssi_t;

/* Per-role security counters, 2 x 20 bytes, RAM 0x20073ee8. */
typedef struct {
    uint16_t h[6];
    uint32_t cleared;
    uint32_t seq;
} ble_diag_sec_t;

/* Per-role GATT counters, 2 x 24 bytes, RAM 0x20073b74. */
typedef struct {
    uint16_t h[4];
    uint32_t rx;
    uint32_t tx;
    uint16_t last_handle;
    uint16_t pad;
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    uint32_t stall;        /* +20 (922, RAM 0x20075264, 28 B per role): ring link stall rounds */
#endif
    uint32_t seq;
} ble_diag_gatt_t;

/* HCI recovery session, RAM 0x20004190. */
typedef struct {
    uint8_t active;
    uint8_t reported;
    uint8_t marked;
    uint8_t pad;
    uint32_t id;
    uint32_t next_id;
    uint32_t tick;
    uint8_t kind;
} ble_diag_session_t;

/* Stall tracker, 4 x 16 bytes, RAM 0x20073878 (kinds 1..3). */
typedef struct {
    uint8_t active;
    uint8_t again;
    uint16_t pad;
    uint32_t start;
    uint32_t count;
    uint16_t arg;
    uint8_t sub;
    uint8_t pad2;
} ble_diag_stall_t;

/* Connection-timeout watchdog, RAM 0x200746fc. */
typedef struct {
    uint8_t armed;
    uint8_t link;
    uint16_t pad;
    uint32_t open_count;
    uint32_t seq;
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    uint8_t conn_id;       /* +12 (922) */
    uint8_t pad13;
#endif
    uint16_t a;
    uint16_t b;
} ble_diag_watch_t;

ble_diag_link_t ble_diag_link[4];          /* RAM 0x200722d8 */
ble_diag_role_t ble_diag_role[2];          /* RAM 0x20073b44 */
ble_diag_gatt_t ble_diag_gatt[2];          /* RAM 0x20073b74 */
ble_diag_sec_t ble_diag_sec[2];            /* RAM 0x20073ee8 */
ble_diag_rssi_t ble_diag_rssi[2];          /* RAM 0x20074150 */
ble_diag_session_t ble_diag_session;       /* RAM 0x20004190 */
ble_diag_stall_t ble_diag_stall[4];        /* RAM 0x20073878 */
uint16_t ble_diag_hci[8];                  /* RAM 0x200746cc: +0 timeouts, +2 recover, +4 errors, +6 resets,
                                              +8 u8 update fail, +9 u8 update ok, +12 u32 seq */
uint16_t ble_diag_buf[8];                  /* RAM 0x200746dc: +0 buf stalls, +2 stall 1/10 s, +4/+6 tx stalls,
                                              +8..+11 u8 classes, +12 u32 seq */
uint32_t ble_diag_conn_params[4];          /* RAM 0x200746ec */
ble_diag_watch_t ble_diag_watch;           /* RAM 0x200746fc */
uint32_t ble_diag_last_flush;              /* RAM 0x20075358 */
uint16_t ble_diag_scan_empty;              /* RAM 0x200757ee */
#if G2_FW_AT_LEAST(2, 2, 10, 10)
uint16_t ble_diag_ring_fail_streak;        /* 2.2.10.10 RAM 0x20077324: consecutive stage-2 connect fails, link 2 */
#endif
uint8_t ble_diag_started;                  /* RAM 0x200758e9 */
uint8_t ble_diag_stall_mask;               /* RAM 0x200758ea */

static const uint8_t ble_diag_role_link[2] = { 1u, 2u };                  /* ROM 0x797d5a */
static const uint16_t ble_diag_scan_report_at[4] = { 1u, 10u, 50u, 190u }; /* ROM 0x797264 */

#define HCI16(off) (*(uint16_t *)((uint8_t *)ble_diag_hci + (off)))
#define HCI8(off)  (*((uint8_t *)ble_diag_hci + (off)))
#define BUF16(off) (*(uint16_t *)((uint8_t *)ble_diag_buf + (off)))
#define BUF8(off)  ((uint8_t *)ble_diag_buf + (off))

/* 0x4b9938 */
uint32_t ble_diag_now(void)
{
    return xTaskGetTickCount();
}

/* 0x4b9940 */
void ble_diag_inc8(uint8_t *p)
{
    if (*p != 0xffu) *p = (uint8_t)(*p + 1u);
}

/* 0x4b994e */
void ble_diag_inc16(uint16_t *p)
{
    if (*p != 0xffffu) *p = (uint16_t)(*p + 1u);
}

/* 0x4b9960 */
void ble_diag_add16(uint16_t *p, uint32_t add)
{
    uint32_t v = add + (uint32_t)*p;
    if (v >= 0x10000u) v = 0xffffu;
    *p = (uint16_t)v;
}

/* 0x4b9976 */
void ble_diag_inc32(uint32_t *p)
{
    if (*p != 0xffffffffu) *p = *p + 1u;
}

#if G2_FW_AT_LEAST(2, 2, 10, 10)
extern void SecRand(uint8_t *rand, uint8_t len);   /* 2.2.10.10 0x54ee9a */
static uint32_t ble_diag_peer_salt;                 /* 2.2.10.10 RAM 0x20076e6c */

/* 2.2.10.10 0x4cef2e (new): 16-bit peer tag, addr type in the low nibble and a 12-bit fold of a
 * per-boot salted FNV-1a hash of the 6-byte address above it (the address itself is not kept). */
static uint16_t ble_diag_peer_hash(uint8_t type, const uint8_t *addr)
{
    uint32_t h;
    int32_t i;
    if (ble_diag_peer_salt == 0u) {
        uint32_t salt = 0u;
        SecRand((uint8_t *)&salt, 4u);
        if (salt == 0u)
            salt = 0x9e3779b9u;
        ble_diag_peer_salt = salt;
    }
    h = ble_diag_peer_salt ^ 0x811c9dc5u;
    for (i = 0; i < 6; i++)
        h = (h ^ addr[i]) * 0x01000193u;
    return (uint16_t)((type & 15u) | ((((h << 20) >> 20) ^ (h >> 20)) << 4));
}

/* 2.2.10.10 0x4cef92 (new): tag the link with its peer (slave DM_CONN_OPEN_IND, master connect). */
void ble_diag_link_peer_set(uint8_t link, uint8_t type, const uint8_t *addr)
{
    uint16_t hash;
    uint32_t primask;
    if (addr == NULL)
        return;
    hash = ble_diag_peer_hash(type, addr);
    primask = g2_irq_save_47dce4();
    ble_diag_link[link & 3u].peer_hash = hash;
    irq_restore(primask);
}
#endif

/* 0x4b9986: link 1 -> role 0, link 2 -> role 1, otherwise -1. */
int32_t ble_diag_role_of(uint8_t link)
{
    if (link == 1u) return 0;
    if (link == 2u) return 1;
    return -1;
}

/* 0x4b99a2 */
void ble_diag_emit(uint32_t id, uint8_t link, uint8_t kind, uint8_t flags,
                   uint32_t w1, uint32_t w2, uint32_t w3, uint32_t w5, uint32_t w6, uint32_t w7)
{
    uint32_t rec[8];
    rec[0] = ((uint32_t)link & 3u) | (((uint32_t)kind << 2) & 0x1cu) | ((uint32_t)flags << 21);
    rec[1] = w1;
    rec[2] = w2;
    rec[3] = w3;
    rec[4] = ble_diag_now();
    rec[5] = w5;
    rec[6] = w6;
    rec[7] = w7;
    audio_uart_ring_wear_persist_48eb32(id, 8u, rec);
}

/* 0x4b99fc */
void ble_diag_emit_link(uint32_t id, uint8_t link, uint8_t kind, uint8_t flags,
                        uint32_t w3, uint32_t w5, uint32_t w6, uint32_t w7)
{
    const ble_diag_link_t *l = &ble_diag_link[link & 3u];
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    /* 922 0x4cbacc: both counters are read under the IRQ lock. */
    uint32_t primask = g2_irq_save_47dce4();
    uint32_t open_count = l->open_count;
    uint32_t conn_count = l->conn_count;
    irq_restore(primask);
    ble_diag_emit(id, link, kind, flags, open_count, conn_count, w3, w5, w6, w7);
#else
    ble_diag_emit(id, link, kind, flags, l->open_count, l->conn_count, w3, w5, w6, w7);
#endif
}

/* 0x4b9a40 (2.2.10.10 0x4cf09c, same code) */
uint8_t ble_diag_link_state(uint8_t link)
{
    return ble_diag_link[link & 3u].state;
}

#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* 2.2.9.22 BT recovery urgent-log rate limit, RAM 0x200762b4: at most 2 urgent logs in flight or
 * within 30 s; dropped ones are counted and reported as drop=%d by the next one that goes out. */
typedef struct {
    uint32_t ts[2];   /* +0 ticks of the last completed logs */
    uint8_t n;        /* +8 */
    uint8_t inflight; /* +9 */
    uint16_t dropped; /* +10 */
} ble_diag_recov_rl_t;
ble_diag_recov_rl_t ble_diag_recov_rl;   /* RAM 0x200762b4 */
uint32_t ble_diag_recov_seq;             /* RAM 0x20076e10: newest urgent-log flush seq */

/* 0x4cbb3e: returns the drop count to report (and clears it), or -1 when rate limited. */
int32_t ble_diag_recov_rl_begin(void)
{
    uint32_t primask = g2_irq_save_47dce4();
    uint32_t now = ble_diag_now();
    uint32_t recent = 0u;
    ble_diag_recov_rl_t *rl = &ble_diag_recov_rl;
    for (uint8_t i = 0u; i < rl->n; i++)
        if (now - rl->ts[i] < 30000u)
            recent++;
    int32_t r;
    if ((uint32_t)rl->inflight + (uint8_t)recent < 2u) {
        rl->inflight = (uint8_t)(rl->inflight + 1u);
        r = rl->dropped;
        rl->dropped = 0u;
    } else {
        ble_diag_inc16(&rl->dropped);
        r = -1;
    }
    irq_restore(primask);
    return r;
}

/* 0x4cbbaa: the urgent log went out. */
void ble_diag_recov_rl_done(void)
{
    uint32_t primask = g2_irq_save_47dce4();
    uint32_t now = ble_diag_now();
    ble_diag_recov_rl_t *rl = &ble_diag_recov_rl;
    if (rl->inflight != 0u)
        rl->inflight = (uint8_t)(rl->inflight - 1u);
    if (rl->n < 2u) {
        rl->ts[rl->n] = now;
        rl->n = (uint8_t)(rl->n + 1u);
    } else {
        rl->ts[0] = rl->ts[1];
        rl->ts[1] = now;
    }
    irq_restore(primask);
}

/* 0x4cbbe8: the urgent log was not queued; give the drops back (plus this one). */
void ble_diag_recov_rl_abort(uint16_t drop)
{
    uint32_t primask = g2_irq_save_47dce4();
    ble_diag_recov_rl_t *rl = &ble_diag_recov_rl;
    if (rl->inflight != 0u)
        rl->inflight = (uint8_t)(rl->inflight - 1u);
    uint32_t v = (uint32_t)drop + rl->dropped + 1u;
    if (v >= 0x10000u)
        v = 0xffffu;
    rl->dropped = (uint16_t)v;
    irq_restore(primask);
}

/* 0x4cbc1c */
void ble_diag_recov_seq_note(uint32_t seq)
{
    if (seq == 0u)
        return;
    uint32_t primask = g2_irq_save_47dce4();
    if (ble_diag_recov_seq < seq)
        ble_diag_recov_seq = seq;
    irq_restore(primask);
}

/* 0x4cbc3a: wait (up to timeout_ms) until the newest urgent recovery log is synced; 1 when it is. */
uint8_t ble_diag_recov_wait(uint32_t timeout_ms)
{
    uint32_t start = ble_diag_now();
    for (;;) {
        uint32_t seq = ble_diag_recov_seq;
        if (seq == 0u)
            return 0u;
        uint32_t elapsed = ble_diag_now() - start;
        if (elapsed >= timeout_ms)
            return 0u;
        if (compress_log_flush_wait_43d2de(seq, timeout_ms - elapsed) == 0u)
            return 0u;
        if (ble_diag_recov_seq == seq)
            return 1u;
    }
}

/* Shared tail of the 922 recovery loggers: account for the urgent log result. */
static void ble_diag_recov_log_result(uint32_t seq, int32_t drop)
{
    if (seq != 0u) {
        ble_diag_recov_rl_done();
        ble_diag_recov_seq_note(seq);
    } else {
        ble_diag_recov_rl_abort((uint16_t)drop);
    }
}
#endif

/* 0x4b9a52: open (or join) an HCI recovery session; returns its id. */
uint32_t ble_diag_session_begin(uint8_t kind, uint32_t unused)
{
    (void)unused;
    uint32_t primask = g2_irq_save_47dce4();
    ble_diag_session_t *s = &ble_diag_session;
    if (s->active == 0u) {
        s->active = 1u;
        s->reported = 0u;
        s->marked = 0u;
        s->id = s->next_id;
        s->next_id = s->next_id + 1u;
        s->tick = ble_diag_now();
        s->kind = kind;
    }
    uint32_t id = s->id;
    irq_restore(primask);
    return id;
}

/* 0x4b9a90: 0 the first time inside a session, 4 on repeats (and outside a session 0). */
uint8_t ble_diag_session_mark(void)
{
    uint32_t primask = g2_irq_save_47dce4();
    uint8_t r = 0u;
    if (ble_diag_session.active != 0u) {
        if (ble_diag_session.marked != 0u) r = 4u;
        else ble_diag_session.marked = 1u;
    }
    irq_restore(primask);
    return r;
}

/* 0x4b9aba */
void ble_diag_session_report(uint8_t kind, uint8_t arg)
{
    uint32_t primask = g2_irq_save_47dce4();
    uint8_t first = (ble_diag_session.active != 0u && ble_diag_session.reported == 0u) ? 1u : 0u;
    if (first != 0u) {
        ble_diag_session.reported = 1u;
        ble_diag_inc16(&HCI16(2));
    }
    uint32_t id = ble_diag_session.id;
    irq_restore(primask);
    if (first != 0u) {
        ble_diag_emit_link(0x10305u, 0u, 6u, 0u, arg, kind, id, 0u);
        ring_persist_flush_request();
    }
}

/* 0x4b9b2a: HCI command timeout (hciCmdTimeout). */
void ble_diag_hci_cmd_timeout(uint16_t opcode)
{
    uint32_t id = ble_diag_session_begin(1u, 0u);
    uint8_t mark = ble_diag_session_mark();
    uint32_t primask = g2_irq_save_47dce4();
    ble_diag_inc16(&HCI16(0));
    irq_restore(primask);
    ble_diag_emit_link(0x10205u, 0u, 6u, mark, 0u, opcode, id, 0u);
    ble_diag_session_report(1u, 0u);
    ring_persist_flush_request();
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    /* 2.2.9.22 0x4cbd56 (body 0x4cbda8..0x4cbe08): same counters/emit as old, then the rate-limited urgent begin/secondary log. */
    int32_t drop = ble_diag_recov_rl_begin();
    if (drop < 0)
        return;
    uint32_t seq;
    if (mark == 0u)
        seq = compressed_log_output_urgent_43d090(0x04c00000u,
            "[bt.recov][RECOV] begin src=cmd_timeout opcode=%x id=%u drop=%d",
            "[bt.recov][RECOV] begin src=cmd_timeout opcode=%x id=%u drop=%d", (uint32_t)opcode, id, drop);
    else
        seq = compressed_log_output_urgent_43d090(0x04c00000u,
            "[bt.recov][RECOV] secondary src=cmd_timeout opcode=%x id=%u drop=%d",
            "[bt.recov][RECOV] secondary src=cmd_timeout opcode=%x id=%u drop=%d", (uint32_t)opcode, id, drop);
    ble_diag_recov_log_result(seq, drop);
#endif
}

/* 0x4b9b82: HCI transport recovery started (HciDrvHandler / hci_drv_error_recover). 2.2.9.22 0x4cbe0a: unchanged. */
void ble_diag_hci_recover(uint32_t arg)
{
    (void)ble_diag_session_begin(3u, arg);
}

#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* 2.2.9.22 0x4cbe16..0x4cbf06: HCI driver error (error_check) with the transfer direction and packet length. */
void ble_diag_hci_spi_err(uint32_t status, uint8_t dir, uint32_t pkt_len)
{
    uint8_t mark = ble_diag_session_mark();
    uint32_t primask = g2_irq_save_47dce4();
    ble_diag_inc16(&HCI16(4));
    uint32_t id = ble_diag_session.active != 0u ? ble_diag_session.id : 0u;
    uint8_t kind = ble_diag_session.active != 0u ? 6u : 0u;
    irq_restore(primask);
    ble_diag_emit_link(0x10206u, 0u, kind, mark, status, dir, pkt_len, id);
    ring_persist_flush_request();
    int32_t drop = ble_diag_recov_rl_begin();
    if (drop < 0)
        return;
    uint32_t seq;
    if (id == 0u)
        seq = compressed_log_output_urgent_43d090(0x05000000u,
            "[bt.recov][HCIDRV] spi err (no recovery) status=%x dir=%u pkt_len=%u drop=%d",
            "[bt.recov][HCIDRV] spi err (no recovery) status=%x dir=%u pkt_len=%u drop=%d",
            status, (uint32_t)dir, pkt_len, drop);
    else if (mark == 0u)
        seq = compressed_log_output_urgent_43d090(0x05400000u,
            "[bt.recov][RECOV] begin src=spi_err status=%x dir=%u pkt_len=%u id=%u drop=%d",
            "[bt.recov][RECOV] begin src=spi_err status=%x dir=%u pkt_len=%u id=%u drop=%d",
            status, (uint32_t)dir, pkt_len, id, drop);
    else
        seq = compressed_log_output_urgent_43d090(0x05400000u,
            "[bt.recov][RECOV] secondary src=spi_err status=%x dir=%u pkt_len=%u id=%u drop=%d",
            "[bt.recov][RECOV] secondary src=spi_err status=%x dir=%u pkt_len=%u id=%u drop=%d",
            status, (uint32_t)dir, pkt_len, id, drop);
    ble_diag_recov_log_result(seq, drop);
}
#endif

/* 0x4b9b8e: HCI driver error (error_check). */
void ble_diag_hci_error(uint32_t err)
{
    uint8_t mark = ble_diag_session_mark();
    uint32_t primask = g2_irq_save_47dce4();
    ble_diag_inc16(&HCI16(4));
    uint32_t id = ble_diag_session.active != 0u ? ble_diag_session.id : 0u;
    uint8_t kind = ble_diag_session.active != 0u ? 6u : 0u;
    irq_restore(primask);
    ble_diag_emit_link(0x10206u, 0u, kind, mark, err, 0u, 0u, id);
    ring_persist_flush_request();
}

/* 0x4b9bf4: stack reset requested (AppSlaveProcDmMsg). */
void ble_diag_reset_begin(uint8_t reason)
{
    uint32_t id = ble_diag_session_begin(2u, reason);
    uint8_t mark = ble_diag_session_mark();
    uint32_t primask = g2_irq_save_47dce4();
    ble_diag_inc16(&HCI16(6));
    irq_restore(primask);
    ble_diag_emit_link(0x10308u, 0u, 6u, mark, reason, id, 0u, 0u);
    ble_diag_session_report(2u, reason);
    ring_persist_flush_request();
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    /* 2.2.9.22 0x4cbf08 (body 0x4cbf5e..0x4cbfbe): urgent hw_err begin/secondary log after the old body. */
    int32_t drop = ble_diag_recov_rl_begin();
    if (drop < 0)
        return;
    uint32_t seq;
    if (mark == 0u)
        seq = compressed_log_output_urgent_43d090(0x04c00000u,
            "[bt.recov][RECOV] begin src=hw_err code=%x id=%u drop=%d",
            "[bt.recov][RECOV] begin src=hw_err code=%x id=%u drop=%d", (uint32_t)reason, id, drop);
    else
        seq = compressed_log_output_urgent_43d090(0x04c00000u,
            "[bt.recov][RECOV] secondary src=hw_err code=%x id=%u drop=%d",
            "[bt.recov][RECOV] secondary src=hw_err code=%x id=%u drop=%d", (uint32_t)reason, id, drop);
    ble_diag_recov_log_result(seq, drop);
#endif
}

/* 0x4b9c52 (_bleCommProcMsg) */
void ble_diag_reset_report(void)
{
    (void)ble_diag_session_begin(2u, 0u);
    ble_diag_session_report(2u, 0u);
    ring_persist_flush_request();
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    /* 922 0x4cbfd6.. */
    int32_t drop = ble_diag_recov_rl_begin();
    if (drop < 0)
        return;
    uint32_t seq = compressed_log_output_urgent_43d090(0x08400000u,
        "[bt.recov][RECOV] begin src=manual drop=%d", "[bt.recov][RECOV] begin src=manual drop=%d", drop);
    ble_diag_recov_log_result(seq, drop);
#endif
}

/* 0x4b9c6a: session over (_bleCommProcMsg). */
void ble_diag_session_end(void)
{
    uint32_t primask = g2_irq_save_47dce4();
    ble_diag_session_t *s = &ble_diag_session;
    uint8_t reported = (s->active != 0u && s->reported != 0u) ? 1u : 0u;
    uint32_t id = s->id;
    uint32_t dt = ble_diag_now() - s->tick;
    s->active = 0u;
    irq_restore(primask);
    if (reported != 0u) {
        ble_diag_emit_link(0x10306u, 0u, 6u, 0u, 0u, 0u, id, dt);
#if G2_FW_AT_LEAST(2, 2, 9, 22)
        /* 922 0x4cc06a: urgent "done" log before the flush request. */
        int32_t drop = ble_diag_recov_rl_begin();
        if (drop >= 0) {
            uint32_t seq = compressed_log_output_urgent_43d090(0x0cc00000u,
                "[bt.recov][RECOV] done id=%u elapsed=%u ms drop=%d",
                "[bt.recov][RECOV] done id=%u elapsed=%u ms drop=%d", id, dt, drop);
            ble_diag_recov_log_result(seq, drop);
        }
#endif
        ring_persist_flush_request();
    }
}

/* 0x4b9ccc: radio boot result (HciDrvRadioBoot). */
void ble_diag_radio_boot(uint8_t stage, uint32_t status)
{
    ble_diag_emit_link(0x10405u, 0u, 0u, 0u, status, stage, 0u, 0u);
    ring_persist_flush_request();
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    /* 922 0x4cc0d2.. */
    int32_t drop = ble_diag_recov_rl_begin();
    if (drop < 0)
        return;
    uint32_t seq;
    if (ble_diag_session.active != 0u)
        seq = compressed_log_output_urgent_43d090(0x04c00000u,
            "[bt.recov][RECOV] secondary src=radio_boot stage=%u status=%x drop=%d",
            "[bt.recov][RECOV] secondary src=radio_boot stage=%u status=%x drop=%d", (uint32_t)stage, status, drop);
    else
        seq = compressed_log_output_urgent_43d090(0x04c00000u,
            "[bt.recov][RECOV] begin src=radio_boot stage=%u status=%x drop=%d",
            "[bt.recov][RECOV] begin src=radio_boot stage=%u status=%x drop=%d", (uint32_t)stage, status, drop);
    ble_diag_recov_log_result(seq, drop);
#endif
}

/* 0x4b9cf2: EM9305 image update result (em9305_update_image). */
void ble_diag_em9305_update(uint32_t status, uint8_t step, uint32_t detail, uint8_t extra)
{
    if (status == 0u) {
        if (step >= 2u) {
            uint32_t primask = g2_irq_save_47dce4();
            ble_diag_inc8(&HCI8(8));
            irq_restore(primask);
        }
        return;
    }
    uint32_t primask = g2_irq_save_47dce4();
    ble_diag_inc8(&HCI8(9));
    irq_restore(primask);
    ble_diag_emit_link(0x10307u, 0u, 0u, 0u, status, detail, step, extra);
    ring_persist_flush_request();
}

/* 0x4b9d54 (2.2.10.10 0x4cf712, same code) */
void ble_diag_link_state_set(uint8_t link, uint8_t state)
{
    uint32_t primask = g2_irq_save_47dce4();
    ble_diag_link[link & 3u].state = state;
    irq_restore(primask);
}

/* 0x4b9d74: connection attempt started (_masterConnect, _bleMasterScanStop, FUN_0046e748). */
void ble_diag_connect_start(uint8_t link, uint8_t kind)
{
    ble_diag_link_t *l = &ble_diag_link[link & 3u];
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    /* 922 0x4cc1d6: a still-pending attempt is closed first as a stage-7 failure. */
    if (l->connecting != 0u)
        ble_diag_connect_fail_state(link, 7u, 0u, l->reason, 0xffu);
#endif
    uint32_t primask = g2_irq_save_47dce4();
    l->conn_count = l->conn_count + 1u;
    l->connecting = 1u;
    l->conn_kind = kind;
    l->conn_tick = ble_diag_now();
    l->reason = 0u;
    l->state = 2u;
    irq_restore(primask);
}

/* 0x4b9db0: link opened. */
void ble_diag_link_open(uint8_t link)
{
    ble_diag_link_t *l = &ble_diag_link[link & 3u];
    uint32_t primask = g2_irq_save_47dce4();
    l->open_count = l->open_count + 1u;
#if G2_FW_AT_LEAST(2, 2, 10, 10)
    if (link == 2u) ble_diag_ring_fail_streak = 0u; /* 2.2.10.10 0x4cf7b2 */
#endif
    l->opened = 1u;
    l->open_tick = ble_diag_now();
    l->ready = 0u;
    l->rssi_valid = 0u;
    l->no_timeout = 0u;
    l->state = 3u;
    irq_restore(primask);
}

/* 0x4b9df0: link ready (APP_MasterPublishRingLinkReady, APP_BleServerDiscCback). */
void ble_diag_link_ready(uint8_t link)
{
    ble_diag_link_t *l = &ble_diag_link[link & 3u];
    int32_t role = ble_diag_role_of(link);
    uint32_t primask = g2_irq_save_47dce4();
    uint8_t was = l->connecting;
    l->connecting = 0u;
    l->ready = 1u;
    l->state = 5u;
    if (was != 0u && role >= 0) {
        if (l->conn_kind != 0u) {
            ble_diag_inc16(&ble_diag_role[role].conn[2]);
            ble_diag_inc16(&ble_diag_role[role].conn[3]);
        } else {
            ble_diag_inc16(&ble_diag_role[role].conn[0]);
            ble_diag_inc16(&ble_diag_role[role].conn[1]);
        }
    }
    uint32_t dt = ble_diag_now() - l->conn_tick;
    uint32_t open_count = l->open_count;
    uint32_t conn_count = l->conn_count;
    uint16_t reason = l->reason;
#if G2_FW_AT_LEAST(2, 2, 10, 10)
    if (was != 0u && link == 2u) ble_diag_ring_fail_streak = 0u; /* 2.2.10.10 0x4cf888 */
#endif
    irq_restore(primask);
    if (was != 0u)
        ble_diag_emit(0x10106u, link, 5u, 0u, open_count, conn_count, 0u, 0u, reason, dt);
}

/* 0x4b9ed0 */
void ble_diag_count_fail(const ble_diag_link_t *l, int32_t role, uint8_t state)
{
    if (role < 0 || state == 4u) return;
    uint32_t cls;
    switch (state) {
    case 1u: cls = 0u; break;
    case 2u:
    case 3u: cls = 1u; break;
    case 5u: cls = 2u; break;
    default: cls = 3u; break;
    }
    if (l->conn_kind != 0u) ble_diag_inc16(&ble_diag_role[role].conn[2]);
    else ble_diag_inc16(&ble_diag_role[role].conn[0]);
    ble_diag_inc8(&ble_diag_role[role].fail_class[cls]);
}

#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* 922 0x4cc3a6: the last record word is the time since the attempt started (no detail argument). */
void ble_diag_connect_fail_state(uint8_t link, uint8_t stage, uint8_t status, uint16_t reason, uint8_t state)
{
    ble_diag_link_t *l = &ble_diag_link[link & 3u];
    int32_t role = ble_diag_role_of(link);
    uint32_t now = ble_diag_now();
    uint32_t primask = g2_irq_save_47dce4();
    uint8_t was = l->connecting;
    if (state == 0xffu) state = l->state;
    l->connecting = 0u;
    l->reason = reason;
    l->state = 1u;
    if (was != 0u) ble_diag_count_fail(l, role, stage);
    uint32_t open_count = l->open_count;
    uint32_t conn_count = l->conn_count;
    uint32_t dt = now - l->conn_tick;
#if G2_FW_AT_LEAST(2, 2, 10, 10)
    /* 2.2.10.10 0x4cf9dc: link 2 counts consecutive stage-2 fails (saturating) and reports the streak at
     * 1/10/50/190; a stage-3 fail clears it, as do link_open and link_ready. */
    uint16_t streak = 0u;
    uint8_t report = 0u;
    if (was != 0u && link == 2u) {
        if (stage == 2u) {
            if (ble_diag_ring_fail_streak != 0xffffu)
                ble_diag_ring_fail_streak = (uint16_t)(ble_diag_ring_fail_streak + 1u);
            streak = ble_diag_ring_fail_streak;
            for (uint32_t i = 0u; i < 4u; i++) {
                if (streak == ble_diag_scan_report_at[i]) {
                    report = 1u;
                    break;
                }
            }
        } else if (stage == 3u) {
            ble_diag_ring_fail_streak = 0u;
        }
    }
#endif
    irq_restore(primask);
    if (was != 0u)
        ble_diag_emit(0x10106u, link, state, 0u, open_count, conn_count, status, stage, reason, dt);
#if G2_FW_AT_LEAST(2, 2, 10, 10)
    if (report != 0u) ble_diag_emit_link(0x10805u, 2u, 1u, 0u, 0u, 0u, 0u, ((uint32_t)streak << 8) | 5u);
#endif
}

/* 922 0x4cc46c */
void ble_diag_connect_fail(uint8_t link, uint8_t stage, uint8_t status, uint16_t reason)
{
    ble_diag_connect_fail_state(link, stage, status, reason, 0xffu);
}
#else
/* 0x4b9f42 */
void ble_diag_connect_fail_state(uint8_t link, uint8_t stage, uint8_t status, uint16_t reason,
                                 uint32_t detail, uint8_t state)
{
    ble_diag_link_t *l = &ble_diag_link[link & 3u];
    int32_t role = ble_diag_role_of(link);
    uint32_t primask = g2_irq_save_47dce4();
    uint8_t was = l->connecting;
    if (state == 0xffu) state = l->state;
    l->connecting = 0u;
    l->reason = reason;
    l->state = 1u;
    if (was != 0u) ble_diag_count_fail(l, role, stage);
    uint32_t open_count = l->open_count;
    uint32_t conn_count = l->conn_count;
    irq_restore(primask);
    if (was != 0u)
        ble_diag_emit(0x10106u, link, state, 0u, open_count, conn_count, status, stage, reason, detail);
}

/* 0x4b9ffa: connection attempt failed (_bleMasterScanStop, _masterConnect, _masterProcMsg). */
void ble_diag_connect_fail(uint8_t link, uint8_t stage, uint8_t status, uint16_t reason, uint32_t detail)
{
    ble_diag_connect_fail_state(link, stage, status, reason, detail, 0xffu);
}
#endif

/* 0x4ba012: HCI disconnect reason class. */
uint8_t ble_diag_close_class(uint8_t reason)
{
    switch (reason) {
    case 0x08u: return 0u;
    case 0x3du: return 1u;
    case 0x13u: return 2u;
    default: return 3u;
    }
}

#if G2_FW_AT_LEAST(2, 2, 10, 10)
static void ble_diag_stall3_end_unlinked(void);
#endif

/* 0x4ba032: link closed (_bleSlaveProcMsg, _masterProcMsg). 2.2.9.22 0x4cc4a0: connect_fail_state without detail. */
void ble_diag_link_close(uint8_t link, uint8_t reason, uint8_t stage, uint32_t detail)
{
    ble_diag_link_t *l = &ble_diag_link[link & 3u];
    int32_t role = ble_diag_role_of(link);
    uint32_t now = ble_diag_now();
    uint32_t primask = g2_irq_save_47dce4();
    if (l->opened == 0u) {
        irq_restore(primask);
        return;
    }
    l->opened = 0u;
    uint32_t up_s = (now - l->open_tick) / 1000u;
    uint32_t rssi_word;
    if (l->rssi_valid != 0u) {
        uint32_t age = (now - l->rssi_tick) / 1000u;
        if (age >= 0x10000u) age = 0xffffu;
        rssi_word = age | ((uint32_t)(uint16_t)(int16_t)l->rssi << 16);
    } else {
        rssi_word = 0xffffffffu;
    }
    uint8_t ready = l->ready;
    uint8_t connecting = l->connecting;
    uint8_t state = l->state;
#if !G2_FW_AT_LEAST(2, 2, 9, 22)
    uint32_t conn_dt = now - l->conn_tick;
#endif
    uint16_t conn_reason = l->reason;
    uint32_t open_count = l->open_count;
    uint32_t conn_count = l->conn_count;
#if G2_FW_AT_LEAST(2, 2, 10, 10)
    uint16_t addr_type = (uint16_t)(l->peer_hash & 3u); /* 2.2.10.10 0x4cfbb0: peer address type */
#endif
    l->ready = 0u;
    if (role >= 0) {
        ble_diag_role[role].up_ms = now + ble_diag_role[role].up_ms - l->open_tick;
        ble_diag_inc8(&ble_diag_role[role].close_class[ble_diag_close_class(reason)]);
    }
    irq_restore(primask);
#if G2_FW_AT_LEAST(2, 2, 10, 10)
    ble_diag_stall3_end_unlinked(); /* 2.2.10.10 0x4cfc10 */
    detail |= addr_type;            /* 2.2.10.10 0x4cfc18: 0x10105 detail word carries the address type */
#endif
    ble_diag_emit(0x10105u, link, state, 0u, open_count, conn_count, reason, rssi_word, up_s, detail);
    if (ready == 0u && connecting != 0u)
#if G2_FW_AT_LEAST(2, 2, 9, 22)
        ble_diag_connect_fail_state(link, stage, reason, conn_reason, state); /* 922 0x4cc5fe */
#else
        ble_diag_connect_fail_state(link, stage, reason, conn_reason, conn_dt, state);
#endif
    else
        ble_diag_link_state_set(link, 1u);
}

/* 0x4ba1b6: connection parameters (FUN_0046e748, _connUpdateFinishInd). */
void ble_diag_conn_params_set(uint8_t link, uint16_t interval, uint16_t latency, uint16_t timeout)
{
    ble_diag_conn_params[link & 3u] = (((uint32_t)latency << 11) & 0xff800u) | ((uint32_t)interval << 20) |
                                      (((uint32_t)(timeout / 10u) << 2) & 0x7fcu);
}

/* 0x4ba1ec (_bleSlaveProcMsg) */
uint32_t ble_diag_conn_params_get(uint8_t link)
{
    return ble_diag_conn_params[link & 3u];
}

/* 0x4ba1fc: RSSI sample (_masterProcMsg). */
void ble_diag_rssi_sample(uint8_t link, int8_t rssi)
{
    ble_diag_link_t *l = &ble_diag_link[link & 3u];
    int32_t role = ble_diag_role_of(link);
    if (rssi == 0) return;
    uint32_t primask = g2_irq_save_47dce4();
    l->rssi = rssi;
    l->rssi_tick = ble_diag_now();
    l->rssi_valid = 1u;
    if (role >= 0) {
        uint32_t b;
        if (rssi >= -59) b = 0u;
        else if (rssi >= -74) b = 1u;
        else if (rssi >= -89) b = 2u;
        else b = 3u;
        ble_diag_inc16(&ble_diag_rssi[role].bucket[b]);
        ble_diag_inc32(&ble_diag_rssi[role].samples);
    }
    irq_restore(primask);
}

/* 0x4ba288 (_connUpdateFinishInd, _masterProcMsg, _bleCommProcMsg) */
void ble_diag_link_event(uint8_t link, uint8_t a, uint8_t b, uint8_t c, uint32_t d)
{
    uint8_t state = ble_diag_link_state(link);
    ble_diag_emit_link(0x10107u, link, state, 0u, c, a, b, d);
}

/* 0x4ba2c2: watchdog fired, 3 s after ble_diag_watch_arm. */
void ble_diag_watch_fire(uint32_t seq)
{
    uint32_t primask = g2_irq_save_47dce4();
    ble_diag_watch_t *w = &ble_diag_watch;
    if (w->seq != seq) {
        irq_restore(primask);
        return;
    }
    uint8_t fire = (w->armed != 0u && ble_diag_link[w->link & 3u].opened != 0u &&
                    ble_diag_link[w->link & 3u].open_count == w->open_count) ? 1u : 0u;
    uint8_t link = w->link;
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    uint8_t conn_id = w->conn_id;
#endif
    uint32_t ab = (uint32_t)w->b | ((uint32_t)w->a << 16);
    w->armed = 0u;
    irq_restore(primask);
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    /* 922 dle_watch_timeout_evt 0x4cc724 (2.2.10.10 0x4cfd9c, line 1147) */
    if (fire == 0u)
        return;
    if (audio_log_flags() & 2u)
        audio_log_extended(2u, tp_module, tp_source_file, "dle_watch_timeout_evt",
                           G2_FW_SINCE(2, 2, 10, 10, 1147u, 1046u),
                           "[DLE] timeout connId=%d req=%08x elapsed=%ums", (uint32_t)conn_id, ab, 3000u);
    if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
        (void)compress_log_output(0x08c00000u, "[bt.recov][DLE] timeout connId=%d req=%08x elapsed=%ums",
                                  "[bt.recov][DLE] timeout connId=%d req=%08x elapsed=%ums",
                                  (uint32_t)conn_id, ab, 3000u);
    ble_diag_link_event(link, 0u, 1u, 0u, ab);
#else
    if (fire != 0u) ble_diag_link_event(link, 0u, 1u, 0u, ab);
#endif
}

/* 0x4ba334: arm the 3 s watchdog for a link (FUN_004b5828, AppSlaveProcDmMsg). */
#if G2_FW_AT_LEAST(2, 2, 9, 22)
void ble_diag_watch_arm(uint8_t link, uint8_t conn_id, uint16_t a, uint16_t b) /* 922 0x4cc7fa */
#else
void ble_diag_watch_arm(uint8_t link, uint16_t a, uint16_t b)
#endif
{
    uint32_t primask = g2_irq_save_47dce4();
    if (ble_diag_link[link & 3u].no_timeout != 0u) {
        irq_restore(primask);
        return;
    }
    ble_diag_watch_t *w = &ble_diag_watch;
    w->armed = 1u;
    w->link = link;
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    w->conn_id = conn_id;
#endif
    w->open_count = ble_diag_link[link & 3u].open_count;
    w->seq = w->seq + 1u;
    w->a = a;
    w->b = b;
    uint32_t seq = w->seq;
    irq_restore(primask);
    fw_event_loop_remove_delayed(ble_diag_watch_fire);
    fw_event_loop_push_delayed(ble_diag_watch_fire, seq, 3000u);
}

/* 0x4ba39a: disarm (AppSlaveProcDmMsg). */
void ble_diag_watch_disarm(uint8_t link)
{
    uint32_t primask = g2_irq_save_47dce4();
    uint8_t hit = (ble_diag_watch.armed != 0u && ble_diag_watch.link == link) ? 1u : 0u;
    ble_diag_link[link & 3u].no_timeout = 1u;
    if (hit != 0u) ble_diag_watch.armed = 0u;
    irq_restore(primask);
    if (hit != 0u) fw_event_loop_remove_delayed(ble_diag_watch_fire);
}

/* 0x4ba3ec: pairing / encryption failure (_bleCommProcMsg). 2.2.10.10 0x4cff60. */
void ble_diag_sec_fail(uint8_t link, uint8_t status, uint8_t bonded, uint8_t ltk)
{
    int32_t role = ble_diag_role_of(link);
    uint32_t primask = g2_irq_save_47dce4();
    if (role >= 0) {
        ble_diag_inc16(&ble_diag_sec[role].h[0]);
        ble_diag_inc16(&ble_diag_sec[role].h[1]);
    }
    irq_restore(primask);
    uint32_t side = link == 2u ? 1u : 2u;
#if G2_FW_AT_LEAST(2, 2, 10, 10)
    /* 2.2.10.10 0x4cff60 (922 0x4cc8c4): the record carries the link's salted peer hash (+0x20), read under
     * PRIMASK (0x4cffb6..0x4cffd2). */
    primask = g2_irq_save_47dce4();
    uint16_t peer_hash = ble_diag_link[link & 3u].peer_hash;
    irq_restore(primask);
#endif
    uint32_t b = bonded != 0u ? 1u : 0u;
    uint32_t c = ltk != 0u ? 2u : 0u;
    uint8_t state = ble_diag_link_state(link);
#if G2_FW_AT_LEAST(2, 2, 10, 10)
    ble_diag_emit_link(0x10505u, link, state, 0u, status, side << 16, c | b, peer_hash);
#else
    ble_diag_emit_link(0x10505u, link, state, 0u, status, side << 16, c | b, 0u);
#endif
}

/* 0x4ba494 (_bleCommProcMsg) */
void ble_diag_sec_start(uint8_t link)
{
    int32_t role = ble_diag_role_of(link);
    if (role < 0) return;
    uint32_t primask = g2_irq_save_47dce4();
    ble_diag_inc16(&ble_diag_sec[role].h[0]);
    irq_restore(primask);
}

/* 0x4ba4c0 (_bleCommProcMsg) */
void ble_diag_sec_mic_fail(uint8_t link, uint8_t a, uint8_t b)
{
    int32_t role = ble_diag_role_of(link);
    uint32_t primask = g2_irq_save_47dce4();
    if (role >= 0) {
        ble_diag_inc16(&ble_diag_sec[role].h[2]);
        ble_diag_inc16(&ble_diag_sec[role].h[3]);
    }
    irq_restore(primask);
#if G2_FW_AT_LEAST(2, 2, 10, 10)
    /* 2.2.10.10 0x4d0064: the record carries the link's salted peer hash (+0x20) read under PRIMASK. */
    primask = g2_irq_save_47dce4();
    uint16_t peer_hash = ble_diag_link[link & 3u].peer_hash;
    irq_restore(primask);
    uint8_t state = ble_diag_link_state(link);
    ble_diag_emit_link(0x10506u, link, state, 0u, b, a, 0u, peer_hash);
#else
    uint8_t state = ble_diag_link_state(link);
    ble_diag_emit_link(0x10506u, link, state, 0u, b, a, 0u, 0u);
#endif
}

/* 0x4ba534 (_bleCommProcMsg) */
void ble_diag_sec_encrypted(uint8_t link, uint8_t ok)
{
    int32_t role = ble_diag_role_of(link);
    if (role < 0) return;
    uint32_t primask = g2_irq_save_47dce4();
    ble_diag_inc16(&ble_diag_sec[role].h[2]);
    if (ok == 0u) ble_diag_inc16(&ble_diag_sec[role].h[3]);
    irq_restore(primask);
}

/* 0x4ba57a (AppDbClearRecordByMacAddr) */
void ble_diag_bond_cleared(uint8_t link)
{
    int32_t role = ble_diag_role_of(link);
    if (role < 0) return;
    uint32_t primask = g2_irq_save_47dce4();
    ble_diag_inc32(&ble_diag_sec[role].cleared);
    irq_restore(primask);
}

/* 0x4ba5a8: bond NVM write failed (_updateOneRecordToNVM). */
void ble_diag_bond_nvm_fail(uint32_t err, uint32_t alt, uint8_t slot)
{
    uint32_t primask = g2_irq_save_47dce4();
    ble_diag_inc16(&ble_diag_sec[0].h[4]);
    ble_diag_inc16(&ble_diag_sec[0].h[5]);
    irq_restore(primask);
    uint32_t v = err;
    if (err == 0u) v = alt;
    ble_diag_emit_link(0x10507u, 0u, 0u, 0u, v, err != 0u ? 1u : 2u, slot, 1u);
    ring_persist_flush_request();
}

/* 0x4ba606: bond NVM write (_updateOneRecordToNVM). 2.2.10.10 0x4d01da (922 0x4ccb08), same code. */
void ble_diag_bond_nvm_write(void)
{
    uint32_t primask = g2_irq_save_47dce4();
    ble_diag_inc16(&ble_diag_sec[0].h[4]);
    irq_restore(primask);
}

/* 0x4ba61e (FUN_0046e748, _bleSlaveProcMsg); 2.2.10.10 0x4d01f2 (event 0x10705, args b,a,c,d). */
void ble_diag_slave_event(uint8_t a, uint8_t b, uint8_t c, uint8_t d)
{
    ble_diag_emit_link(0x10705u, 1u, 1u, 0u, b, a, c, d);
}

/* 0x4ba642 (FUN_0053aa7c) */
void ble_diag_gatt_disc_start(uint8_t link)
{
    int32_t role = ble_diag_role_of(link);
    if (role < 0) return;
    uint32_t primask = g2_irq_save_47dce4();
    ble_diag_inc16(&ble_diag_gatt[role].h[0]);
    irq_restore(primask);
}

#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* 922 0x4ccc38: count a ring link stall (_ringStallTick, ring touch watchdog). */
void ble_diag_gatt_stall(uint8_t link)
{
    int32_t role = ble_diag_role_of(link);
    if (role < 0) return;
    uint32_t primask = g2_irq_save_47dce4();
    ble_diag_inc32(&ble_diag_gatt[role].stall);
    irq_restore(primask);
}
#endif

/* 0x4ba66e (FUN_0053aa7c, FUN_0053adf0, APP_BleServerDiscCback) */
void ble_diag_gatt_disc_fail(uint8_t link, uint8_t status, uint16_t handle, uint8_t retry,
                             uint8_t step, uint32_t detail)
{
    int32_t role = ble_diag_role_of(link);
    uint32_t primask = g2_irq_save_47dce4();
    if (role >= 0) ble_diag_inc16(&ble_diag_gatt[role].h[1]);
    irq_restore(primask);
    uint32_t f = retry != 0u ? 0x10000u : 0u;
    ble_diag_emit_link(0x10905u, link, 4u, 0u, status, (uint32_t)handle | f, step, detail);
}

/* 0x4ba6e4 (_ringEnableCccd) */
void ble_diag_gatt_cccd_write(uint8_t link, uint16_t handle)
{
    int32_t role = ble_diag_role_of(link);
    if (role < 0) return;
    uint32_t primask = g2_irq_save_47dce4();
    ble_diag_inc16(&ble_diag_gatt[role].h[2]);
    ble_diag_gatt[role].last_handle = handle;
    irq_restore(primask);
}

/* 0x4ba728 (_masterProcMsg, _bleCommProcMsg) */
void ble_diag_gatt_rx(uint8_t link, uint8_t ok)
{
    int32_t role = ble_diag_role_of(link);
    if (role < 0) return;
    uint32_t primask = g2_irq_save_47dce4();
    ble_diag_inc32(&ble_diag_gatt[role].tx);
    if (ok == 0u) ble_diag_inc32(&ble_diag_gatt[role].rx);
    irq_restore(primask);
}

/* 0x4ba778 (FUN_004a1d9c, _masterProcMsg, _bleCommProcMsg) */
void ble_diag_gatt_error(uint8_t link, uint8_t status, uint16_t a, uint16_t handle, uint16_t d)
{
    int32_t role = ble_diag_role_of(link);
    ble_diag_gatt_rx(link, 0u);
    if (role >= 0 && handle != 0u) {
        uint32_t primask = g2_irq_save_47dce4();
        if (handle == ble_diag_gatt[role].last_handle) ble_diag_inc16(&ble_diag_gatt[role].h[3]);
        irq_restore(primask);
    }
    uint8_t state = ble_diag_link_state(link);
    ble_diag_emit_link(0x10906u, link, state, 0u, status, a, handle, d);
}

/* 0x4ba80a (ring_master_scan_start) */
void ble_diag_ring_scan_start(uint8_t reason)
{
    ble_diag_emit_link(0x10805u, 2u, 1u, 0u, reason, 0u, 0u, 1u);
}

/* 0x4ba840 (_bleMasterScanStop) */
void ble_diag_ring_scan_stop(uint16_t a, uint16_t found, uint32_t c, uint8_t d, uint8_t e, uint8_t f)
{
    if (found != 0u || f == 0u || e == 0u) {
        ble_diag_scan_empty = 0u;
        return;
    }
    uint32_t primask = g2_irq_save_47dce4();
    if (ble_diag_scan_empty != 0xffffu) ble_diag_scan_empty = (uint16_t)(ble_diag_scan_empty + 1u);
    uint16_t n = ble_diag_scan_empty;
    ble_diag_inc16(&ble_diag_role[1].conn[2]);
    ble_diag_inc8(&ble_diag_role[1].fail_class[0]);
    irq_restore(primask);
    uint8_t report = 0u;
    for (uint32_t i = 0u; i < 4u; i++) {
        if (n == ble_diag_scan_report_at[i]) {
            report = 1u;
            break;
        }
    }
    if (report != 0u)
        ble_diag_emit_link(0x10805u, 2u, 1u, 0u, 0u, (uint32_t)found | ((uint32_t)a << 16), c,
                           (uint32_t)d | ((uint32_t)n << 8));
}

/* 0x4ba900 */
uint32_t ble_diag_stall_pack(uint8_t kind, uint8_t sub, uint16_t arg)
{
    return (uint32_t)kind | ((uint32_t)sub << 8) | ((uint32_t)arg << 16);
}

/* 0x4ba910 */
uint8_t ble_diag_stall_tag(uint8_t kind)
{
    return kind == 2u ? 0x72u : 0u;
}

/* 0x4ba91e */
void ble_diag_stall_count(uint8_t kind)
{
    switch (kind) {
    case 1u: ble_diag_inc16(&BUF16(0)); break;
    case 2u: ble_diag_inc16(&BUF16(4)); break;
    case 3u: ble_diag_inc16(&BUF16(6)); break;
    default: break;
    }
}

static inline uint32_t ipsr(void)
{
    uint32_t v;
    __asm__ volatile("mrs %0, ipsr" : "=r"(v));
    return v;
}

/* 0x4ba968: stall began / continues (WsfBufAlloc, thread_ble_wsf_wait_tx_ready). */
void ble_diag_stall_begin(uint8_t kind, uint16_t arg, uint8_t sub)
{
    if (kind == 0u || kind >= 4u) return;
    uint8_t in_isr = ipsr() != 0u ? 1u : 0u;
    uint32_t now = in_isr != 0u ? xTaskGetTickCountFromISR() : ble_diag_now();
    uint32_t primask = g2_irq_save_47dce4();
    ble_diag_stall_t *s = &ble_diag_stall[kind];
    uint8_t fresh = s->active == 0u ? 1u : 0u;
    if (fresh != 0u) {
        s->active = 1u;
        s->start = now;
        s->count = 0u;
        s->arg = arg;
        s->sub = sub;
        ble_diag_stall_mask = (uint8_t)(ble_diag_stall_mask | (1u << (kind - 1u)));
    }
    ble_diag_inc32(&s->count);
    ble_diag_stall_count(kind);
    if (in_isr != 0u) {
        if (fresh != 0u) s->again = 1u;
        irq_restore(primask);
        return;
    }
    uint8_t again = s->again;
    if (fresh != 0u || again != 0u) s->again = 0u;
    irq_restore(primask);
    if (fresh != 0u || again != 0u) {
        uint32_t packed = ble_diag_stall_pack(kind, sub, arg);
        uint8_t tag = ble_diag_stall_tag(kind);
        ble_diag_emit_link(0x10605u, 0u, 0u, (uint8_t)((again != 0u ? 8u : 0u) | 1u), tag, packed, 0u, 1u);
    }
}

/* 0x4baae8: stall ended (WsfBufAlloc, thread_ble_wsf_wait_tx_ready, _bleCommProcMsg). */
void ble_diag_stall_end(uint8_t kind)
{
    if (kind == 0u || kind >= 4u) return;
    if (ipsr() != 0u) return;
    uint32_t primask = g2_irq_save_47dce4();
    ble_diag_stall_t *s = &ble_diag_stall[kind];
    if (s->active == 0u) {
        irq_restore(primask);
        return;
    }
    s->active = 0u;
    ble_diag_stall_mask = (uint8_t)(ble_diag_stall_mask & ~(1u << (kind - 1u)));
    uint32_t dt = ble_diag_now() - s->start;
    uint32_t count = s->count;
    uint16_t arg = s->arg;
    uint8_t sub = s->sub;
    uint8_t again = s->again;
    s->again = 0u;
    if (kind == 1u) ble_diag_add16(&BUF16(2), dt / 100u);
    irq_restore(primask);
    if (again != 0u) {
        uint32_t packed = ble_diag_stall_pack(kind, sub, arg);
        uint8_t tag = ble_diag_stall_tag(kind);
        ble_diag_emit_link(0x10605u, 0u, 0u, 9u, tag, packed, 0u, 1u);
    }
    uint32_t packed = ble_diag_stall_pack(kind, sub, arg);
    uint8_t tag = ble_diag_stall_tag(kind);
    ble_diag_emit_link(0x10605u, 0u, 0u, 2u, tag, packed, dt, count);
}

#if G2_FW_AT_LEAST(2, 2, 10, 10)
/* 2.2.10.10 0x4d0820 (new, from ble_diag_link_close): a kind-3 stall still active once neither link 1 nor
 * link 2 is open is ended without the again/kind-1 accounting and reported as sub-code 18. */
static void ble_diag_stall3_end_unlinked(void)
{
    const uint8_t kind = 3u;
    uint32_t primask = g2_irq_save_47dce4();
    ble_diag_stall_t *s = &ble_diag_stall[kind];
    if (s->active == 0u || ble_diag_link[1].opened != 0u || ble_diag_link[2].opened != 0u) {
        irq_restore(primask);
        return;
    }
    s->active = 0u;
    s->again = 0u;
    ble_diag_stall_mask = (uint8_t)(ble_diag_stall_mask & ~(1u << (kind - 1u)));
    uint32_t dt = ble_diag_now() - s->start;
    uint32_t count = s->count;
    uint16_t arg = s->arg;
    uint8_t sub = s->sub;
    irq_restore(primask);
    uint32_t packed = ble_diag_stall_pack(kind, sub, arg);
    uint8_t tag = ble_diag_stall_tag(kind);
    ble_diag_emit_link(0x10605u, 0u, 0u, 18u, tag, packed, dt, count);
}
#endif

/* 0x4bac24 (FUN_0047ee30) */
void ble_diag_buf_class(uint8_t cls)
{
    if (cls >= 4u) return;
    uint32_t primask = g2_irq_save_47dce4();
    ble_diag_inc8(BUF8(8u + cls));
    irq_restore(primask);
}

/* 0x4bac6c: hourly flush of every counter block as 0x10a0x records, then re-arm. */
void ble_diag_flush(uint32_t unused)
{
    (void)unused;
    ble_diag_role_t role[2];
    ble_diag_rssi_t rssi[2];
    ble_diag_sec_t sec[2];
    ble_diag_gatt_t gatt[2];
    uint32_t up_s[2];
    uint16_t hci[8];
    uint16_t buf[8];
    uint32_t now = ble_diag_now();
    uint32_t since = (now - ble_diag_last_flush) / 1000u;
    uint32_t primask = g2_irq_save_47dce4();
    for (int32_t i = 0; i < 2; i++) {
        ble_diag_link_t *l = &ble_diag_link[ble_diag_role_link[i]];
        if (l->opened != 0u) {
            ble_diag_role[i].up_ms = now + ble_diag_role[i].up_ms - l->open_tick;
            l->open_tick = now;
        }
        up_s[i] = ble_diag_role[i].up_ms / 1000u;
        memcpy(&role[i], &ble_diag_role[i], sizeof role[i]);
        memcpy(&rssi[i], &ble_diag_rssi[i], sizeof rssi[i]);
        memcpy(&sec[i], &ble_diag_sec[i], sizeof sec[i]);
        memcpy(&gatt[i], &ble_diag_gatt[i], sizeof gatt[i]);
        uint32_t role_seq = ble_diag_role[i].seq + 1u;
        uint32_t rssi_seq = ble_diag_rssi[i].seq + 1u;
        uint32_t sec_seq = ble_diag_sec[i].seq + 1u;
        uint32_t gatt_seq = ble_diag_gatt[i].seq + 1u;
        memset(&ble_diag_role[i], 0, sizeof ble_diag_role[i]);
        memset(&ble_diag_rssi[i], 0, sizeof ble_diag_rssi[i]);
        memset(&ble_diag_sec[i], 0, sizeof ble_diag_sec[i]);
        memset(&ble_diag_gatt[i], 0, sizeof ble_diag_gatt[i]);
        ble_diag_role[i].seq = role_seq;
        ble_diag_rssi[i].seq = rssi_seq;
        ble_diag_sec[i].seq = sec_seq;
        ble_diag_gatt[i].seq = gatt_seq;
    }
    if (ble_diag_stall[1].active != 0u) {
        ble_diag_add16(&BUF16(2), (now - ble_diag_stall[1].start) / 100u);
        ble_diag_stall[1].start = now;
    }
    memcpy(hci, ble_diag_hci, sizeof hci);
    memcpy(buf, ble_diag_buf, sizeof buf);
    uint32_t hci_seq = *(uint32_t *)(void *)&ble_diag_hci[6] + 1u;
    uint32_t buf_seq = *(uint32_t *)(void *)&ble_diag_buf[6] + 1u;
    memset(ble_diag_hci, 0, sizeof ble_diag_hci);
    memset(ble_diag_buf, 0, sizeof ble_diag_buf);
    *(uint32_t *)(void *)&ble_diag_hci[6] = hci_seq;
    *(uint32_t *)(void *)&ble_diag_buf[6] = buf_seq;
    ble_diag_last_flush = now;
    irq_restore(primask);

    for (int32_t i = 0; i < 2; i++) {
        uint8_t link = ble_diag_role_link[i];
        uint32_t rec[8];
        rec[0] = ((uint32_t)link & 3u) | 0x110u;
        rec[1] = role[i].seq + 1u;
        rec[2] = since;
        rec[3] = up_s[i];
        rec[4] = (uint32_t)role[i].conn[1] | ((uint32_t)role[i].conn[0] << 16);
        rec[5] = (uint32_t)role[i].conn[3] | ((uint32_t)role[i].conn[2] << 16);
        rec[6] = (uint32_t)role[i].fail_class[0] | ((uint32_t)role[i].fail_class[1] << 8) |
                 ((uint32_t)role[i].fail_class[2] << 16) | ((uint32_t)role[i].fail_class[3] << 24);
        rec[7] = (uint32_t)role[i].close_class[0] | ((uint32_t)role[i].close_class[1] << 8) |
                 ((uint32_t)role[i].close_class[2] << 16) | ((uint32_t)role[i].close_class[3] << 24);
        audio_uart_ring_wear_persist_48eb32(0x10a05u, 8u, rec);

        uint32_t rr[8];
        rr[0] = ((uint32_t)link & 3u) | 0x120u;
        rr[1] = rssi[i].seq + 1u;
        rr[2] = since;
        rr[3] = rssi[i].samples;
        rr[4] = rssi[i].bucket[0];
        rr[5] = rssi[i].bucket[1];
        rr[6] = rssi[i].bucket[2];
        rr[7] = rssi[i].bucket[3];
        audio_uart_ring_wear_persist_48eb32(0x10a06u, 8u, rr);

        uint32_t sr[8];
        sr[0] = ((uint32_t)link & 3u) | 0x140u;
        sr[1] = sec[i].seq + 1u;
        sr[2] = since;
        sr[3] = up_s[i];
        sr[4] = (uint32_t)sec[i].h[1] | ((uint32_t)sec[i].h[0] << 16);
        sr[5] = (uint32_t)sec[i].h[3] | ((uint32_t)sec[i].h[2] << 16);
        sr[6] = (uint32_t)sec[i].h[5] | ((uint32_t)sec[i].h[4] << 16);
        sr[7] = sec[i].cleared;
        audio_uart_ring_wear_persist_48eb32(0x10a08u, 8u, sr);

#if G2_FW_AT_LEAST(2, 2, 9, 22)
        uint32_t gr[8]; /* 922 0x4cd59a: no template; word 7 is the stall count */
        gr[7] = gatt[i].stall;
#else
        uint32_t gr[8] = { 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0xffffffffu }; /* ROM template 0x76eccc */
#endif
        gr[0] = ((uint32_t)link & 3u) | 0x160u;
        gr[1] = gatt[i].seq + 1u;
        gr[2] = since;
        gr[3] = gatt[i].tx;
        gr[4] = (uint32_t)gatt[i].h[1] | ((uint32_t)gatt[i].h[0] << 16);
        gr[5] = gatt[i].rx;
        gr[6] = (uint32_t)gatt[i].h[3] | ((uint32_t)gatt[i].h[2] << 16);
        audio_uart_ring_wear_persist_48eb32(0x10a0au, 8u, gr);
    }

    const uint8_t *h8 = (const uint8_t *)hci;
    uint32_t hr[8] = { 0x130u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }; /* ROM template 0x76ecec */
    hr[1] = *(const uint32_t *)(const void *)&hci[6] + 1u;
    hr[2] = since;
    hr[3] = since;
    hr[4] = hci[0];
    hr[5] = hci[1];
    hr[6] = hci[2];
    hr[7] = (uint32_t)h8[8] | ((uint32_t)h8[9] << 8) | ((uint32_t)hci[3] << 16);
    audio_uart_ring_wear_persist_48eb32(0x10a07u, 8u, hr);

    const uint8_t *b8 = (const uint8_t *)buf;
    uint32_t br[8] = { 0x150u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }; /* ROM template 0x76ed0c */
    br[1] = *(const uint32_t *)(const void *)&buf[6] + 1u;
    br[2] = since;
    br[4] = (uint32_t)buf[1] | ((uint32_t)buf[0] << 16);
    br[5] = (uint32_t)buf[3] | ((uint32_t)buf[2] << 16);
    br[7] = (uint32_t)b8[8] | ((uint32_t)b8[9] << 8) | ((uint32_t)b8[10] << 16) | ((uint32_t)b8[11] << 24);
    audio_uart_ring_wear_persist_48eb32(0x10a09u, 8u, br);

    fw_event_loop_push_delayed(ble_diag_flush, 0u, 3600000u);
}

/* 0x4bb172: start the hourly flush once (appBleStart). */
void ble_diag_init(void)
{
    if (ble_diag_started != 0u) return;
    ble_diag_started = 1u;
    ble_diag_last_flush = ble_diag_now();
    fw_event_loop_push_delayed(ble_diag_flush, 0u, 3600000u);
}

#endif /* G2_FW_AT_LEAST(2, 2, 7, 14) */
