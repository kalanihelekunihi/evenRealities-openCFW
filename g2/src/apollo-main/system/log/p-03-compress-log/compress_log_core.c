/* Compact-log ring core, stock D:\01_workspace\s200_ap510b_iar_git\platform\service\compress_log\core\compress_log.c.
 * Native 0x43c7cc..0x43c8d1 and 0x43cf02..0x43d0c7 (shared literal pool 0x43d0e0..0x43d13b).
 *
 * The ring descriptor at RAM 0x200004c8 is {base, capacity, read, write}. Writers
 * (compress_log_ring_write 0x43ca50, owned by system/log/audio-log/audio-log-format/emit.c)
 * advance `write`; the readers here advance `read` and hand 4096-byte blocks to the
 * file port (compress_log_sync_to_files 0x44a798, /log/compress_log_N.bin rotation).
 * Thread-mode readers take the recursive mutex at RAM 0x20074388; _log_get_all_buffer
 * instead masks interrupts so it also works from an exception (fault dump path). */
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "../../../include/g2_fw_version.h"

typedef struct {
    uint32_t base;     /* +0x0 ring storage address */
    uint32_t capacity; /* +0x4 */
    uint32_t read;     /* +0x8 */
    uint32_t write;    /* +0xc */
} g2_compress_log_ring_t;
_Static_assert(sizeof(g2_compress_log_ring_t) == 16u, "ring descriptor is four words");

#define CLOG_BLOCK_BYTES 0x1000u
#define CLOG_MAX_BATCH 9u
#define CLOG_SYNC_PERIOD_TICKS 10000u
#define CLOG_LOCK_TIMEOUT 500u
#define QUEUE_TYPE_RECURSIVE_MUTEX 4u

extern volatile uint32_t g2_audio_log_ring_state[4]; /* RAM 0x200004c8, g2_compress_log_ring_t */
extern void *audio_log_lock_state;                   /* RAM 0x20074388 recursive mutex handle */
extern uint8_t g2_compress_log_mutex_storage[];      /* RAM 0x20072998 StaticSemaphore_t */
extern volatile uint32_t g2_compress_log_last_sync_tick; /* RAM 0x2007438c */
extern uint8_t g2_compress_log_sync_block[CLOG_BLOCK_BYTES]; /* RAM 0x200d4bd8 */

extern uint64_t audio_os_mutex_alloc_static_4416f0(uint32_t kind, uint32_t memory); /* xQueueCreateMutexStatic */
extern int32_t audio_log_lock(void *mutex, uint32_t timeout);   /* 0x441750 xSemaphoreTakeRecursive */
extern void audio_log_unlock(void *mutex);                     /* 0x441710 xSemaphoreGiveRecursive */
extern uint32_t ulSetInterruptMask(void);                      /* 0x5fa0a4 */
extern void vClearInterruptMask(uint32_t mask);                /* 0x5fa0ba */
extern void stock_enter_critical(void);                        /* 0x4420d0 vPortEnterCritical */
extern void stock_exit_critical(void);                         /* 0x4420e8 vPortExitCritical */
extern void *audio_uart_checksum_copy(void *dst, const void *src, uint32_t len); /* 0x439be4 memcpy */
extern uint32_t osKernelGetTickCount(void);                    /* 0x4490cc */
#if G2_FW_AT_LEAST(2, 2, 9, 22)
extern uint32_t compress_log_sync_to_files(const uint8_t *data, uint32_t len); /* 0x4439e4: bytes committed */
#else
extern void compress_log_sync_to_files(const uint8_t *data, uint32_t len); /* 0x44a798 */
#endif
extern uint32_t audio_log_flags(void);                         /* 0x43d0ce */
extern void audio_log_extended(uint8_t, const char *, const char *, const char *, uint32_t, const char *, ...); /* 0x43d574 */
extern uint32_t compress_log_output(uint32_t, const char *, const char *, ...); /* 0x43ce9e */

static const char module_tag[] = "S200"; /* ROM 0x78d1ec */
static const char source_file[] =
    G2_STOCK_ROOT "\\platform\\service\\compress_log\\core\\compress_log.c"; /* ROM 0x6e2b18 */
#if !G2_FW_AT_LEAST(2, 2, 9, 22)
static const char get_all_fn[] = "_log_get_all_buffer"; /* ROM 0x77e988 */
#endif
#if !G2_FW_AT_LEAST(2, 2, 9, 22)
static const char get_all_state[] =
    "_log get all buffer: read=%u, write=%u, capacity=%u, length=%u"; /* ROM 0x709f64 */
#endif
#if !G2_FW_AT_LEAST(2, 2, 9, 22)
static const char get_all_state_short[] =
    "[S200]_log get all buffer: read=%u, write=%u, capacity=%u, length=%u"; /* ROM 0x6f92e4 */
#endif
#if !G2_FW_AT_LEAST(2, 2, 9, 22)
static const char get_all_ok[] = "_log get all buffer: success, read %u bytes, ret=1"; /* ROM 0x727950 */
#endif
#if !G2_FW_AT_LEAST(2, 2, 9, 22)
static const char get_all_ok_short[] =
    "[S200]_log get all buffer: success, read %u bytes, ret=1"; /* ROM 0x713360 */
#endif
static const char sync_fn[] = "svc_compress_log_sync_to_files"; /* ROM 0x75e7f0 */
#if !G2_FW_AT_LEAST(2, 2, 9, 22)
static const char sync_done[] = "[CLOG] svc_compress_log_sync_to_files: synced %u blocks to flash"; /* ROM 0x700f80 */
#endif
#if !G2_FW_AT_LEAST(2, 2, 9, 22)
static const char sync_done_short[] =
    "[S200][CLOG] svc_compress_log_sync_to_files: synced %u blocks to flash"; /* ROM 0x6f932c */
#endif
static const char force_fn[] = "svc_compress_log_force_sync_to_files"; /* ROM 0x74841c */
static const char force_start[] = "svc compress log force sync to files: start force sync"; /* ROM 0x71cd90 */
static const char force_start_short[] =
    "[S200]svc compress log force sync to files: start force sync"; /* ROM 0x709fa4 */
#if !G2_FW_AT_LEAST(2, 2, 9, 22)
static const char force_max[] = "svc compress log force sync to files: max batch reached, count=%u"; /* ROM 0x700fc4 */
#endif
#if !G2_FW_AT_LEAST(2, 2, 9, 22)
static const char force_max_short[] =
    "[S200]svc compress log force sync to files: max batch reached, count=%u"; /* ROM 0x6f9374 */
#endif
#if !G2_FW_AT_LEAST(2, 2, 9, 22)
static const char force_done[] =
    "svc compress log force sync: done, blocks=%u, remaining=%u, total=%u bytes"; /* ROM 0x6f25a8 */
#endif
#if !G2_FW_AT_LEAST(2, 2, 9, 22)
static const char force_done_short[] =
    "[S200]svc compress log force sync: done, blocks=%u, remaining=%u, total=%u bytes"; /* ROM 0x6e6dfc */
#endif

static inline uint32_t current_ipsr(void)
{
    uint32_t ipsr;
    __asm volatile("mrs %0, ipsr" : "=r"(ipsr));
    return ipsr;
}

static inline g2_compress_log_ring_t *ring(void)
{
    return (g2_compress_log_ring_t *)(uintptr_t)g2_audio_log_ring_state;
}

/* Copy `len` bytes out of the ring at `read`, wrapping once; returns the new read index. */
static uint32_t ring_copy_out(uint8_t *dst, uint32_t base, uint32_t capacity, uint32_t read, uint32_t len)
{
    uint32_t until_end = capacity - read;
    if (until_end >= len) {
        (void)audio_uart_checksum_copy(dst, (const void *)(uintptr_t)(base + read), len);
    } else {
        (void)audio_uart_checksum_copy(dst, (const void *)(uintptr_t)(base + read), until_end);
        (void)audio_uart_checksum_copy(dst + until_end, (const void *)(uintptr_t)base, len - until_end);
    }
    return (len >= until_end) ? len - until_end : read + len;
}

#if !G2_FW_AT_LEAST(2, 2, 9, 22)
/* Lazily creates the static recursive mutex; a creation failure masks interrupts and traps. */
void compress_log_mutex_init(void)
{
    if (audio_log_lock_state != NULL)
        return;
    audio_log_lock_state = (void *)(uintptr_t)(uint32_t)audio_os_mutex_alloc_static_4416f0(
        QUEUE_TYPE_RECURSIVE_MUTEX, (uint32_t)(uintptr_t)g2_compress_log_mutex_storage);
    if (audio_log_lock_state == NULL) {
        (void)ulSetInterruptMask();
        *(volatile uint32_t *)(uintptr_t)UINT32_MAX = 0u;
        for (;;) {
        }
    }
}
#endif

#if !G2_FW_AT_LEAST(2, 2, 9, 22)
/* Thread-mode exact read; succeeds only when strictly more than len+1 bytes are queued. */
uint32_t compress_log_ring_read_locked(uint8_t *dst, uint16_t len)
{
    g2_compress_log_ring_t *r = ring();
    uint32_t base = r->base;
    uint32_t capacity = r->capacity;

    if (current_ipsr() != 0u || audio_log_lock_state == NULL)
        return 0u;
    if (audio_log_lock(audio_log_lock_state, CLOG_LOCK_TIMEOUT) != 1)
        return 0u;

    uint32_t read = r->read;
    uint32_t write = r->write;
    if (capacity < read || capacity < write) {
        audio_log_unlock(audio_log_lock_state);
        return 0u;
    }
    uint32_t used = (read < write) ? write - read - 1u : write + (capacity - read) - 1u;
    if ((uint32_t)len >= used) {
        audio_log_unlock(audio_log_lock_state);
        return 0u;
    }
    r->read = ring_copy_out(dst, base, capacity, read, len);
    audio_log_unlock(audio_log_lock_state);
    return 1u;
}
#endif

#if !G2_FW_AT_LEAST(2, 2, 9, 22)
/* Exact read usable from thread or exception context (critical section or BASEPRI mask). */
uint32_t _log_get_all_buffer(uint8_t *dst, uint16_t len)
{
    g2_compress_log_ring_t *r = ring();
    uint32_t base = r->base;
    uint32_t capacity = r->capacity;
    uint32_t read = r->read;
    uint32_t write = r->write;
    uint32_t mask = 0u;

    if (audio_log_flags() & 2u)
        audio_log_extended(3u, module_tag, source_file, get_all_fn, 0x7au, get_all_state,
                           read, write, capacity, (uint32_t)len);
    if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
        (void)compress_log_output(0x0d000000u, get_all_state_short, get_all_state_short,
                                  read, write, capacity, (uint32_t)len);

    if (capacity < read || capacity < write)
        return 0u;
    uint32_t used = (write < read) ? write + (capacity - read) : write - read;
    if (used < (uint32_t)len)
        return 0u;

    if (current_ipsr() == 0u)
        stock_enter_critical();
    else
        mask = ulSetInterruptMask();
    r->read = ring_copy_out(dst, base, capacity, read, len);
    if (current_ipsr() == 0u)
        stock_exit_critical();
    else
        vClearInterruptMask(mask);

    if (audio_log_flags() & 2u)
        audio_log_extended(4u, module_tag, source_file, get_all_fn, 0x97u, get_all_ok, (uint32_t)len);
    if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
        (void)compress_log_output(0x10400000u, get_all_ok_short, get_all_ok_short, (uint32_t)len);
    return 1u;
}
#endif

#if !G2_FW_AT_LEAST(2, 2, 9, 22)
/* Every 10000 ticks, drains at most nine full 4096-byte blocks to flash. */
void svc_compress_log_sync_to_files(void)
{
    uint32_t now = osKernelGetTickCount();
    if (g2_compress_log_last_sync_tick + CLOG_SYNC_PERIOD_TICKS >= now)
        return;
    g2_compress_log_last_sync_tick = now;

    uint8_t blocks = 0u;
    do {
        if (compress_log_ring_read_locked(g2_compress_log_sync_block, CLOG_BLOCK_BYTES) == 0u)
            break;
        blocks++;
        compress_log_sync_to_files(g2_compress_log_sync_block, CLOG_BLOCK_BYTES);
    } while (blocks < CLOG_MAX_BATCH);

    if (blocks != 0u) {
        if (audio_log_flags() & 2u)
            audio_log_extended(4u, module_tag, source_file, sync_fn, 0x1e8u, sync_done, (uint32_t)blocks);
        if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
            (void)compress_log_output(0x10400000u, sync_done_short, sync_done_short, (uint32_t)blocks);
    }
}
#endif

#if !G2_FW_AT_LEAST(2, 2, 9, 22)
/* Drains full blocks (at most nine), then whatever remainder the ring still holds. */
void svc_compress_log_force_sync_to_files(void)
{
    uint8_t blocks = 0u;

    if (audio_log_flags() & 2u)
        audio_log_extended(3u, module_tag, source_file, force_fn, 0x1f2u, force_start);
    if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
        (void)compress_log_output(0x0c000000u, force_start_short, force_start_short);

    for (;;) {
        if (compress_log_ring_read_locked(g2_compress_log_sync_block, CLOG_BLOCK_BYTES) == 0u)
            break;
        blocks++;
        compress_log_sync_to_files(g2_compress_log_sync_block, CLOG_BLOCK_BYTES);
        if (blocks >= CLOG_MAX_BATCH) {
            if (audio_log_flags() & 2u)
                audio_log_extended(4u, module_tag, source_file, force_fn, 0x1f8u, force_max, (uint32_t)blocks);
            if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
                (void)compress_log_output(0x10400000u, force_max_short, force_max_short, (uint32_t)blocks);
            break;
        }
    }

    g2_compress_log_ring_t *r = ring();
    uint32_t total = (uint32_t)blocks * CLOG_BLOCK_BYTES;
    uint32_t read = r->read;
    uint32_t remaining = (r->write < read) ? r->write + (r->capacity - read) : r->write - read;
    if (remaining != 0u &&
        _log_get_all_buffer(g2_compress_log_sync_block, (uint16_t)remaining) != 0u) {
        compress_log_sync_to_files(g2_compress_log_sync_block, remaining & 0xffffu);
        total += remaining & 0xffffu;
    }

    if (audio_log_flags() & 2u)
        audio_log_extended(3u, module_tag, source_file, force_fn, 0x20cu, force_done,
                           (uint32_t)blocks, remaining, total);
    if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
        (void)compress_log_output(0x0cc00000u, force_done_short, force_done_short,
                                  (uint32_t)blocks, remaining, total);
}
#endif

#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* ---- 2.2.9.22 compress-log flush pipeline (L1a: ring peek/consume and flush requests) ----
 * 2.2.9.22 splits reading from consuming: the consumer copies blocks out (peek), writes them
 * to flash, and only then advances `read` by the bytes actually written. Producers ask for a
 * flush by sequence number (request 0x43d23a): urgent requests run at once, normal ones at
 * most every 5000 ms (re-armed by a one-shot timer); the consumer publishes the last synced
 * sequence and gives a binary semaphore that waiters (0x43d2de) block on. */
extern void audio_log_transport_wake(void);                                    /* 0x44b4b4 */
extern void *xTaskGetCurrentTaskHandle(void);                                     /* 0x44cb58 */
extern int32_t osTimerStart(void *timer, uint32_t ticks);                         /* 0x442c4c */
extern int32_t xQueueSemaphoreTake(void *queue, uint32_t ticks);                  /* 0x442388 */

#define CLOG_FLUSH_MIN_INTERVAL_MS 5000u

volatile uint32_t g2_clog_request_seq;      /* RAM 0x200765f4 last requested flush */
volatile uint32_t g2_clog_synced_seq;       /* RAM 0x200765f8 last flush the consumer finished */
volatile uint32_t g2_clog_urgent_seq;       /* RAM 0x200765fc last urgent request */
volatile uint32_t g2_clog_last_flush_tick;  /* RAM 0x20076600 (0 = never; a real 0 is stored as 1) */
volatile uint32_t g2_clog_failed_seq;       /* RAM 0x20076604 target when the tail write latched */
void *g2_clog_synced_sem;                   /* RAM 0x20076608 binary semaphore */
void *g2_clog_flush_timer;                  /* RAM 0x2007660c one-shot re-arm timer */
void *volatile g2_clog_owner_task;          /* RAM 0x20076610 task draining (its logs are dropped) */
void *volatile g2_clog_tail_log_task;       /* RAM 0x20076614 task logging the latch */
volatile uint32_t g2_clog_last_periodic_tick; /* RAM 0x20076618 */
volatile uint8_t g2_clog_flush_pending;     /* RAM 0x2007733a */
volatile uint8_t g2_clog_fail_count;        /* RAM 0x2007733b (saturates at 3) */
volatile uint8_t g2_clog_fail_latched;      /* RAM 0x2007733c */

/* 0x43C9A8: bytes queued from `read` to `write` in a ring of `capacity`. */
uint32_t compress_log_ring_distance_43c9a8(uint32_t read, uint32_t write, uint32_t capacity)
{
    if (write >= read)
        return write - read;
    return capacity - read + write;
}

/* 0x43C9B6: advance `read` by len after the bytes reached flash. */
uint8_t compress_log_ring_consume_43c9b6(uint16_t len)
{
    if (audio_log_lock_state == NULL)
        return 0u;
    if (audio_log_lock(audio_log_lock_state, CLOG_LOCK_TIMEOUT) != 1)
        return 0u;
    g2_compress_log_ring_t *r = ring();
    uint32_t read = r->read;
    uint32_t until_end = r->capacity - read;
    r->read = ((uint32_t)len >= until_end) ? (uint32_t)len - until_end : read + len;
    audio_log_unlock(audio_log_lock_state);
    return 1u;
}

/* 0x43CA02: thread-mode copy of len queued bytes without consuming them. */
uint8_t compress_log_ring_peek_43ca02(uint8_t *dst, uint16_t len)
{
    g2_compress_log_ring_t *r = ring();
    uint32_t base = r->base;
    uint32_t capacity = r->capacity;
    if (current_ipsr() != 0u || audio_log_lock_state == NULL)
        return 0u;
    if (audio_log_lock(audio_log_lock_state, CLOG_LOCK_TIMEOUT) != 1)
        return 0u;
    uint32_t read = r->read;
    uint32_t write = r->write;
    if (capacity < read || capacity < write ||
        compress_log_ring_distance_43c9a8(read, write, capacity) < (uint32_t)len) {
        audio_log_unlock(audio_log_lock_state);
        return 0u;
    }
    (void)ring_copy_out(dst, base, capacity, read, len);
    audio_log_unlock(audio_log_lock_state);
    return 1u;
}

/* 0x43CAC2: copy without consuming from thread or exception context (critical section or
 * BASEPRI mask); the 2.2.9.22 _log_get_all_buffer body. */
uint8_t compress_log_ring_peek_any_43cac2(uint8_t *dst, uint16_t len)
{
    g2_compress_log_ring_t *r = ring();
    uint32_t base = r->base;
    uint32_t capacity = r->capacity;
    uint32_t read = r->read;
    uint32_t write = r->write;
    uint32_t mask = 0u;
    if (capacity < read || capacity < write)
        return 0u;
    if (compress_log_ring_distance_43c9a8(read, write, capacity) < (uint32_t)len)
        return 0u;
    if (current_ipsr() != 0u)
        mask = ulSetInterruptMask();
    else
        stock_enter_critical();
    (void)ring_copy_out(dst, base, capacity, read, len);
    if (current_ipsr() != 0u)
        vClearInterruptMask(mask);
    else
        stock_exit_critical();
    return 1u;
}

/* 0x43D20C: (re)arm the one-shot flush timer; without a timer, or if it cannot start, flush now. */
void compress_log_flush_timer_kick_43d20c(uint32_t delay_ms)
{
    if (g2_clog_flush_timer != NULL && osTimerStart(g2_clog_flush_timer, delay_ms) == 0)
        return;
    audio_log_transport_wake();
}

/* 0x43D228: flush timer callback. */
void compress_log_flush_timer_cb_43d228(void *argument)
{
    (void)argument;
    if (g2_clog_flush_pending != 0u)
        audio_log_transport_wake();
}

/* 0x43D23A: request a flush; returns its sequence number (0 before the log mutex exists). */
uint32_t compress_log_flush_request_43d23a(uint8_t urgent)
{
    if (audio_log_lock_state == NULL)
        return 0u;
    uint32_t now = osKernelGetTickCount();
    uint8_t run_now;
    stock_enter_critical();
    uint32_t seq = ++g2_clog_request_seq;
    if (urgent != 0u) {
        g2_clog_urgent_seq = seq;
        run_now = 1u;
    } else {
        run_now = (g2_clog_last_flush_tick == 0u ||
                   now - g2_clog_last_flush_tick >= CLOG_FLUSH_MIN_INTERVAL_MS) ? 1u : 0u;
        if (run_now == 0u)
            g2_clog_flush_pending = 1u;
    }
    stock_exit_critical();
    if (run_now != 0u) {
        audio_log_transport_wake();
    } else {
        uint32_t since = now - g2_clog_last_flush_tick;
        compress_log_flush_timer_kick_43d20c(since < CLOG_FLUSH_MIN_INTERVAL_MS ?
                                             CLOG_FLUSH_MIN_INTERVAL_MS - since : 1u);
    }
    return seq;
}

/* 0x43D2CA / 0x43D2D4: normal and urgent flush kicks. */
uint32_t compress_log_flush_kick_43d2ca(void)
{
    return compress_log_flush_request_43d23a(0u);
}

uint32_t compress_log_flush_kick_urgent_43d2d4(void)
{
    return compress_log_flush_request_43d23a(1u);
}

/* 0x43D2DE: wait until flush `seq` is synced, polling the semaphore in slices of at most 5 ms.
 * 2.2.10.10 0x43d2de: byte-identical to 2.2.9.22 (same address). */
uint8_t compress_log_flush_wait_43d2de(uint32_t seq, uint32_t timeout_ms)
{
    if (seq == 0u || g2_clog_synced_sem == NULL)
        return 0u;
    if (current_ipsr() != 0u)
        return 0u;
    uint32_t start = osKernelGetTickCount();
    while (g2_clog_synced_seq < seq) {
        uint32_t elapsed = osKernelGetTickCount() - start;
        if (elapsed >= timeout_ms)
            return 0u;
        uint32_t slice = timeout_ms - elapsed;
        if (slice >= 6u)
            slice = 5u;
        (void)xQueueSemaphoreTake(g2_clog_synced_sem, slice * 1000u / 1000u);
    }
    return 1u;
}

/* 0x43D360: urgent flush and wait. */
uint8_t compress_log_flush_and_wait_43d360(uint32_t timeout_ms)
{
    uint32_t seq = compress_log_flush_kick_urgent_43d2d4();
    return compress_log_flush_wait_43d2de(seq, timeout_ms);
}

/* ---- 2.2.9.22 consumer (L1c) ---- */
extern void *xQueueGenericCreateStatic(uint32_t length, uint32_t item_size, uint8_t *storage,
                                       void *static_queue, uint8_t type);           /* 0x441d0e */
extern int32_t xQueueGenericSend(void *queue, const void *item, uint32_t ticks, uint32_t position); /* 0x441f32 */
extern void *osTimerNew(void (*func)(void *), uint32_t type, void *argument, const void *attr); /* 0x442b64 */

#define QUEUE_TYPE_BINARY_SEMAPHORE 3u
#define CLOG_PERIODIC_SYNC_MS 10000u

static uint8_t g2_clog_consumer_mutex_storage[0x50] __attribute__((aligned(4))); /* RAM 0x20074870 */
static uint8_t g2_clog_synced_sem_storage[0x50] __attribute__((aligned(4)));     /* RAM 0x200748c0 */
void *g2_clog_consumer_mutex;                                                    /* RAM 0x200765f0 */

static const char sync_bytes[] = "[CLOG] svc_compress_log_sync_to_files: synced %u bytes to flash"; /* ROM 0x72a090 */
static const char sync_bytes_short[] =
    "[S200][CLOG] svc_compress_log_sync_to_files: synced %u bytes to flash";          /* ROM 0x7176e4 */
static const char tail_latched_short[] =
    "[CLOG] flush tail write failed, latched: target=%u flushed=%u";                  /* ROM 0x72a050 */
static const char force_busy[] = "svc compress log force sync: consumer busy, skip";  /* ROM 0x74b700 */
static const char force_busy_short[] =
    "[S200]svc compress log force sync: consumer busy, skip";                         /* ROM 0x73f60c */
static const char force_ok[] = "svc compress log force sync: done, ok=%u, total=%u bytes"; /* ROM 0x734598 */
static const char force_ok_short[] =
    "[S200]svc compress log force sync: done, ok=%u, total=%u bytes";                 /* ROM 0x72a110 */

static void clog_trap(void)
{
    (void)ulSetInterruptMask();
    *(volatile uint32_t *)(uintptr_t)UINT32_MAX = 0u;
    for (;;) {
    }
}

/* 2.2.9.22 0x43c7cc: log mutex, consumer mutex, synced semaphore and flush timer, created together. */
void compress_log_mutex_init(void)
{
    if (audio_log_lock_state != NULL)
        return;
    audio_log_lock_state = (void *)(uintptr_t)(uint32_t)audio_os_mutex_alloc_static_4416f0(
        QUEUE_TYPE_RECURSIVE_MUTEX, (uint32_t)(uintptr_t)g2_compress_log_mutex_storage);
    if (audio_log_lock_state == NULL)
        clog_trap();
    g2_clog_consumer_mutex = (void *)(uintptr_t)(uint32_t)audio_os_mutex_alloc_static_4416f0(
        QUEUE_TYPE_RECURSIVE_MUTEX, (uint32_t)(uintptr_t)g2_clog_consumer_mutex_storage);
    if (g2_clog_consumer_mutex == NULL)
        clog_trap();
    g2_clog_synced_sem = xQueueGenericCreateStatic(1u, 0u, NULL, g2_clog_synced_sem_storage,
                                                   QUEUE_TYPE_BINARY_SEMAPHORE);
    if (g2_clog_synced_sem == NULL)
        clog_trap();
    g2_clog_flush_timer = osTimerNew(compress_log_flush_timer_cb_43d228, 0u, NULL, NULL);
    if (g2_clog_flush_timer == NULL)
        clog_trap();
}

/* 0x43D0F6: write up to max_blocks full 4096-byte blocks, then (with_tail) one partial tail;
 * the ring is consumed only by what reached flash. Returns 1 when everything queued was
 * written; *out_bytes gets the total. */
static uint8_t compress_log_drain_43d0f6(uint8_t max_blocks, uint8_t with_tail, uint32_t *out_bytes)
{
    uint32_t total = 0u;
    for (uint32_t i = 0u; (uint8_t)i < max_blocks; i++) {
        if (compress_log_ring_peek_43ca02(g2_compress_log_sync_block, CLOG_BLOCK_BYTES) == 0u)
            break;
        uint32_t written = compress_log_sync_to_files(g2_compress_log_sync_block, CLOG_BLOCK_BYTES);
        if (written != 0u) {
            if (compress_log_ring_consume_43c9b6((uint16_t)written) == 0u)
                goto fail;
            total += written;
        }
        if (written != CLOG_BLOCK_BYTES)
            goto fail;
    }
    if (with_tail != 0u) {
        g2_compress_log_ring_t *r = ring();
        uint32_t len = compress_log_ring_distance_43c9a8(r->read, r->write, r->capacity);
        if (len >= CLOG_BLOCK_BYTES + 1u)
            len = CLOG_BLOCK_BYTES;
        if (len != 0u && compress_log_ring_peek_any_43cac2(g2_compress_log_sync_block, (uint16_t)len) != 0u) {
            uint32_t written = compress_log_sync_to_files(g2_compress_log_sync_block, len);
            if (written != 0u) {
                if (compress_log_ring_consume_43c9b6((uint16_t)written) == 0u)
                    goto fail;
                total += written;
            }
            if (written != len)
                goto fail;
        }
    }
    if (out_bytes != NULL)
        *out_bytes = total;
    return 1u;
fail:
    if (out_bytes != NULL)
        *out_bytes = total;
    return 0u;
}

/* 0x43D1DA: drain while marked as the owner task (its own logs are dropped meanwhile). */
static uint8_t compress_log_drain_owned_43d1da(uint8_t max_blocks, uint8_t with_tail, uint32_t *out_bytes)
{
    void *previous = g2_clog_owner_task;
    g2_clog_owner_task = xTaskGetCurrentTaskHandle();
    uint8_t ok = compress_log_drain_43d0f6(max_blocks, with_tail, out_bytes);
    g2_clog_owner_task = previous;
    return ok;
}

/* 0x43D370: flush everything for request `target`; three failures in a row latch. */
static void compress_log_flush_commit_43d370(uint32_t target)
{
    uint8_t ok = compress_log_drain_owned_43d1da(8u, 1u, NULL);
    g2_clog_last_flush_tick = osKernelGetTickCount();
    if (g2_clog_last_flush_tick == 0u)
        g2_clog_last_flush_tick = 1u;
    if (ok != 0u) {
        g2_clog_fail_count = 0u;
        g2_clog_fail_latched = 0u;
        g2_clog_synced_seq = target;
        if (g2_clog_synced_sem != NULL)
            (void)xQueueGenericSend(g2_clog_synced_sem, NULL, 0u, 0u);
        return;
    }
    if (g2_clog_fail_count < 3u)
        g2_clog_fail_count++;
    if (g2_clog_fail_count < 3u) {
        g2_clog_flush_pending = 1u;
        compress_log_flush_timer_kick_43d20c(CLOG_FLUSH_MIN_INTERVAL_MS);
    }
    if (g2_clog_fail_count >= 3u && g2_clog_fail_latched == 0u) {
        g2_clog_fail_latched = 1u;
        g2_clog_failed_seq = target;
        g2_clog_owner_task = NULL;
        g2_clog_tail_log_task = xTaskGetCurrentTaskHandle();
        (void)compress_log_output(0x04800000u, tail_latched_short, tail_latched_short, target, g2_clog_synced_seq);
        g2_clog_tail_log_task = NULL;
        g2_clog_owner_task = xTaskGetCurrentTaskHandle();
    }
}

/* 0x43D45C: serve the newest request: 0 nothing to do, 1 flushed, 2 deferred or latched. */
static uint8_t compress_log_flush_step_43d45c(void)
{
    uint32_t now = osKernelGetTickCount();
    stock_enter_critical();
    uint32_t requested = g2_clog_request_seq;
    uint8_t urgent = (g2_clog_synced_seq < g2_clog_urgent_seq) ? 1u : 0u;
    stock_exit_critical();
    if (requested == 0u || g2_clog_synced_seq >= requested)
        return 0u;
    if (g2_clog_fail_latched != 0u && g2_clog_failed_seq < requested) {
        g2_clog_fail_latched = 0u;
        g2_clog_fail_count = 0u;
    }
    if (g2_clog_fail_latched != 0u)
        return 2u;
    if (urgent == 0u && g2_clog_last_flush_tick != 0u &&
        now - g2_clog_last_flush_tick < CLOG_FLUSH_MIN_INTERVAL_MS) {
        g2_clog_flush_pending = 1u;
        compress_log_flush_timer_kick_43d20c(g2_clog_last_flush_tick + (CLOG_FLUSH_MIN_INTERVAL_MS - now));
        return 2u;
    }
    stock_enter_critical();
    g2_clog_flush_pending = 0u;
    stock_exit_critical();
    compress_log_flush_commit_43d370(requested);
    if (requested < g2_clog_request_seq && g2_clog_fail_latched == 0u)
        audio_log_transport_wake();
    return 1u;
}

/* 0x43D534: log-task flush handler (event flag 2). */
void svc_compress_log_sync_to_files(void)
{
    if (g2_clog_consumer_mutex == NULL)
        return;
    if (audio_log_lock(g2_clog_consumer_mutex, CLOG_LOCK_TIMEOUT) != 1) {
        if (g2_clog_fail_latched == 0u && g2_clog_synced_seq < g2_clog_request_seq) {
            g2_clog_flush_pending = 1u;
            compress_log_flush_timer_kick_43d20c(50u);
        }
        return;
    }
    uint8_t result = compress_log_flush_step_43d45c();
    uint8_t more = (result == 1u && g2_clog_synced_seq < g2_clog_request_seq) ? 1u : 0u;
    uint32_t now = osKernelGetTickCount();
    if (more == 0u && g2_clog_last_periodic_tick + CLOG_PERIODIC_SYNC_MS < now) {
        g2_clog_last_periodic_tick = now;
        if (result == 0u && g2_clog_fail_latched == 0u && g2_clog_synced_seq < g2_clog_request_seq) {
            compress_log_flush_commit_43d370(g2_clog_request_seq);
            more = (g2_clog_synced_seq < g2_clog_request_seq) ? 1u : 0u;
        }
        if (more == 0u) {
            uint32_t bytes = 0u;
            (void)compress_log_drain_owned_43d1da(8u, 0u, &bytes);
            if (bytes != 0u) {
                if (audio_log_flags() & 2u)
                    audio_log_extended(4u, module_tag, source_file, sync_fn, G2_FW_SINCE(2, 3, 2, 14, 1039u, 1056u), sync_bytes, bytes);
                if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
                    (void)compress_log_output(0x10400000u, sync_bytes_short, sync_bytes_short, bytes);
            }
        }
    }
    audio_log_unlock(g2_clog_consumer_mutex);
}

/* 0x43D63E: drain everything now; 0 ok, 1 skipped (no consumer mutex or busy), 2 write failed. */
uint8_t svc_compress_log_force_sync_to_files(void)
{
    uint32_t total = 0u;
    if (g2_clog_consumer_mutex == NULL)
        return 1u;
    if (audio_log_lock(g2_clog_consumer_mutex, CLOG_LOCK_TIMEOUT) != 1) {
        if (audio_log_flags() & 2u)
            audio_log_extended(2u, module_tag, source_file, force_fn, G2_FW_SINCE(2, 3, 2, 14, 1062u, 1079u), force_busy);
        if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
            (void)compress_log_output(0x08000000u, force_busy_short, force_busy_short);
        return 1u;
    }
    if (audio_log_flags() & 2u)
        audio_log_extended(3u, module_tag, source_file, force_fn, G2_FW_SINCE(2, 3, 2, 14, 1066u, 1083u), force_start);
    if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
        (void)compress_log_output(0x0c000000u, force_start_short, force_start_short);
    uint8_t ok = compress_log_drain_owned_43d1da(8u, 1u, &total);
    if (audio_log_flags() & 2u)
        audio_log_extended(3u, module_tag, source_file, force_fn, G2_FW_SINCE(2, 3, 2, 14, 1071u, 1088u), force_ok, (uint32_t)ok, total);
    if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
        (void)compress_log_output(0x0c800000u, force_ok_short, force_ok_short, (uint32_t)ok, total);
    audio_log_unlock(g2_clog_consumer_mutex);
    return ok != 0u ? 0u : 2u;
}

/* 2.2.9.22 0x43c872: OTA finished, rotate the compress log on next boot. Up to 3 attempts 50 ms apart;
 * 0 ok, -1 failed. */
extern int32_t compress_log_manager_mark_rotate_4439ae(void);
extern int32_t osDelay(uint32_t ticks);                      /* 0x442b2a */
static const char mark_rotate_fn[] = "svc_compress_log_mark_rotate_after_ota";             /* ROM 0x76eb90 */
static const char mark_not_ready[] = "mark ota log rotate failed: consumer mutex not ready"; /* ROM 0x73f5d4 */
static const char mark_not_ready_short[] =
    "[S200]mark ota log rotate failed: consumer mutex not ready";                         /* ROM 0x73455c */
static const char mark_timeout[] =
    "mark ota log rotate failed: consumer mutex timeout (attempt %d/%d)";                 /* ROM 0x71febc */
static const char mark_timeout_short[] =
    "[S200]mark ota log rotate failed: consumer mutex timeout (attempt %d/%d)";           /* ROM 0x70fcec */
static const char mark_save_failed[] =
    "mark ota log rotate failed: compress manager save failed (attempt %d/%d)";           /* ROM 0x70fd38 */
static const char mark_save_failed_short[] =
    "[S200]mark ota log rotate failed: compress manager save failed (attempt %d/%d)";     /* ROM 0x708dec */

int32_t svc_compress_log_mark_rotate_after_ota(void)
{
    const int32_t attempts = 3;
    if (g2_clog_consumer_mutex == NULL) {
        if (audio_log_flags() & 2u)
            audio_log_extended(1u, module_tag, source_file, mark_rotate_fn, 140u, mark_not_ready);
        if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
            (void)compress_log_output(0x04000000u, mark_not_ready_short, mark_not_ready_short);
        return -1;
    }
    for (int32_t attempt = 1; attempt <= attempts; attempt++) {
        if (audio_log_lock(g2_clog_consumer_mutex, CLOG_LOCK_TIMEOUT) != 1) {
            if (audio_log_flags() & 2u)
                audio_log_extended(1u, module_tag, source_file, mark_rotate_fn, 147u, mark_timeout,
                                   attempt, attempts);
            if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
                (void)compress_log_output(0x04800000u, mark_timeout_short, mark_timeout_short,
                                          attempt, attempts);
        } else {
            int32_t err = compress_log_manager_mark_rotate_4439ae();
            audio_log_unlock(g2_clog_consumer_mutex);
            if (err == 0)
                return 0;
            if (audio_log_flags() & 2u)
                audio_log_extended(1u, module_tag, source_file, mark_rotate_fn, 161u, mark_save_failed,
                                   attempt, attempts);
            if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
                (void)compress_log_output(0x04800000u, mark_save_failed_short, mark_save_failed_short,
                                          attempt, attempts);
        }
        if (attempt < attempts)
            (void)osDelay(50u);
    }
    return -1;
}
#endif
