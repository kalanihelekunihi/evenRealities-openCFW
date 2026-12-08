/* SPDX-License-Identifier: MIT
 * Main 0x540ed4 FAL read callback. The physical read lower at 0x4709c8 is
 * deliberately a separate source body; this owns the product adapter.
 */
#include <stdint.h>
#include "g2_fw_version.h"

extern int g2_norflash_read_lower_4709c8(int32_t, uint8_t *, uint32_t);
#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* _flashDBRead 922 0x5582be: 2.2.9.22 dropped mx25u25643g_read_data (no string, no callers); its callers now use norflash_quad_read (922 0x476c14). */
extern uint32_t norflash_quad_read_471020(uint32_t address, uint8_t *buffer, uint32_t size);
#define FAL_NOR_READ(a, b, n) ((int)norflash_quad_read_471020((uint32_t)(a), (b), (n)))
#else
#define FAL_NOR_READ(a, b, n) g2_norflash_read_lower_4709c8((a), (b), (n))
#endif
extern uint32_t g2_flashdb_candidate_flags(void);
extern void g2_flashdb_candidate_log(uint8_t, const char *, const char *,
                                      const char *, uint32_t, const char *, ...);
extern uint32_t audio_log_simple(uint32_t, const char *, const char *, ...);

static const char module[] = "db.api";
static const char file[] = G2_STOCK_ROOT "\\platform\\service\\flashDB\\db_api\\service_db_api.c";
static const char function[] = "_flashDBRead";
static const char message[] = "read failed";
static const char short_message[] = "[db.api]read failed";

#if G2_FW_AT_LEAST(2, 2, 7, 14)
/* 2.2.7.14 0x5469f8..0x546aa5: rate-limited flashDB error tracepoints. Each
 * window lets one report through per 60 clock units (ring persist clock
 * 0x47e9f4) and counts the suppressed ones; the next report carries that
 * count plus one. Tracepoint 0x405: {3, 0, op, error, count} for FAL
 * read/write/erase (op 1/2/3, windows RAM 0x20073fc8), {4, 0, 0, error, count}
 * for a failed KV blob write (window RAM 0x200748c4). */
typedef struct {
    uint32_t start;
    uint32_t suppressed;
    uint8_t armed;
} flashdb_trace_window_t;
_Static_assert(sizeof(flashdb_trace_window_t) == 12u, "stock window stride");

#define FLASHDB_TRACE_EVENT 0x405u
#define FLASHDB_TRACE_PERIOD 60u

extern uint32_t audio_uart_ring_persist_clock_snapshot_47dc74(void); /* 2.2.7.14 0x47e9f4 */
extern void audio_uart_ring_wear_persist_48eb32(uint32_t key, uint32_t length, const void *payload); /* 0x475012 */

static flashdb_trace_window_t flashdb_op_windows[3];
static flashdb_trace_window_t flashdb_kv_window;

static uint32_t flashdb_trace_window_take_5469f8(flashdb_trace_window_t *window, uint32_t period)
{
    uint32_t now = audio_uart_ring_persist_clock_snapshot_47dc74();

    if (window->armed != 0u && now - window->start < period) {
        window->suppressed++;
        return 0u;
    }
    uint32_t count = window->suppressed + 1u;
    window->suppressed = 0u;
    window->start = now;
    window->armed = 1u;
    return count;
}

void flashdb_trace_op_error_546a2c(uint32_t op, uint32_t error)
{
    uint32_t count = flashdb_trace_window_take_5469f8(&flashdb_op_windows[op - 1u], FLASHDB_TRACE_PERIOD);
    if (count != 0u) {
        uint32_t trace[5] = { 3u, 0u, 0u, 0u, 0u }; /* ROM 0x78b510 */
        trace[2] = op;
        trace[3] = error;
        trace[4] = count;
        audio_uart_ring_wear_persist_48eb32(FLASHDB_TRACE_EVENT, 5u, trace);
    }
}

void flashdb_trace_kv_error_546a70(uint32_t error)
{
    uint32_t count = flashdb_trace_window_take_5469f8(&flashdb_kv_window, FLASHDB_TRACE_PERIOD);
    if (count != 0u) {
        uint32_t trace[5] = { 4u, 0u, 0u, 0u, 0u }; /* ROM 0x78b524 */
        trace[3] = error;
        trace[4] = count;
        audio_uart_ring_wear_persist_48eb32(FLASHDB_TRACE_EVENT, 5u, trace);
    }
}
#endif

int g2_norflash_read_540ed4(int32_t offset, uint8_t *buffer, uint32_t size)
{
    int status = FAL_NOR_READ(offset, buffer, size);
    if (status == 0)
        return (int)size;
    if (g2_flashdb_candidate_flags() & 2u)
        g2_flashdb_candidate_log(1u, module, file, function, G2_FW_SINCE(2, 2, 7, 14, 99u, 75u), message);
    if (g2_flashdb_candidate_flags() & 1u ||
        (g2_flashdb_candidate_flags() & 4u))
        (void)audio_log_simple(0x04000000u, short_message, short_message);
#if G2_FW_AT_LEAST(2, 2, 7, 14)
    flashdb_trace_op_error_546a2c(1u, (uint32_t)status); /* 2.2.7.14 row 0x546aaa */
#else
    (void)status;
#endif
    return 0;
}
