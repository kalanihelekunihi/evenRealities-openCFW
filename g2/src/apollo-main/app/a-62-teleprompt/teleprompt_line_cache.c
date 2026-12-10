/* Teleprompt line cache (new in 2.2.7.14), stock
 * D:\01_workspace\s200_ap510b_iar_git\app\gui\teleprompt\teleprompt_line_cache.c (ROM 0x6F7328).
 * 2.2.7.14 native 0x59123c..0x5926dc; literal pools 0x591b94..0x591ba3, 0x591d68..0x591d8b,
 * 0x591f44..0x591f97, 0x592378..0x59237f, 0x592424..0x592427, 0x592468..0x59248f, 0x5926e0..0x59279f.
 *
 * Replaces 2.2.6.10 teleprompt_page_data.c (0x58a8e0..0x58bc06). Pages still arrive one at a time
 * (PageData) into a 20-slot ring (slot = page % 20), but each page is now split into up to 10 lines at
 * '\n' and the UI addresses global lines (gline = page * 10 + line). The focus is the top global line
 * of the view: the view covers pages [top / 10, (top + display - 1) / 10] and the cache preloads five
 * pages either side. Once the pages of the ready band given at init are all loaded the controller gets
 * loading-done (event 5), and every time the whole ensure range is loaded the phone gets a LoadDone
 * message with that range (once per distinct range). Only the master (right) arm talks to the phone.
 *
 * Addresses are 2.2.7.14 (no 2.2.6.10 counterpart). RAM: ctx 0x2010a328 (0x52fc bytes), mutex
 * 0x20075304, preload timer 0x20075308, timer control block 0x20073de8; timer attr ROM 0x791ccc. */
#include <stddef.h>
#include <stdint.h>
#include "../../include/g2_fw_version.h"

#if G2_FW_AT_LEAST(2, 2, 7, 14)
#include "g2_teleprompt_page_data.h"

#define LINES_PER_PAGE 10u
#define PRELOAD_PAGES 5u
#define PRELOAD_TIMER_TICKS 2500u     /* 0x9c4 */
#define REQUEST_DEBOUNCE_TICKS 500u
#define LOADING_TIMEOUT_TICKS 5000u
#define TEXT_MAX 0x400u
#define DEVICE_ROLE_MASTER 1
#define TELEPROMPT_EVT_LOADING_DONE 5u

enum {
    SLOT_EMPTY = 0u,
    SLOT_REQUESTED = 1u,
    SLOT_LOADED = 2u,
};

typedef struct {
    uint32_t page_id;          /* +0x000 */
    uint8_t state;             /* +0x004 SLOT_* */
    uint8_t line_count;        /* +0x005 */
    uint16_t line_off[LINES_PER_PAGE]; /* +0x006 offset of each line in text */
    uint32_t request_tick;     /* +0x01c tick of the last request, 0 none */
    char text[TEXT_MAX + 4u];  /* +0x020 lines NUL-separated */
} teleprompt_line_slot_t;
_Static_assert(offsetof(teleprompt_line_slot_t, request_tick) == 0x1c, "request_tick at +0x1c");
_Static_assert(sizeof(teleprompt_line_slot_t) == 0x424, "stock slot stride is 0x424");

typedef struct {
    teleprompt_line_slot_t slot[G2_TELEPROMPT_PAGE_SLOTS]; /* +0x0000 */
    uint32_t total_pages;      /* +0x52d0 */
    uint32_t total_lines;      /* +0x52d4 */
    uint32_t display_lines;    /* +0x52d8 lines visible at once */
    uint32_t top_gline;        /* +0x52dc focus */
    uint32_t ready_start;      /* +0x52e0 ready band, global lines */
    uint32_t ready_end;        /* +0x52e4 */
    uint32_t focus_tick;       /* +0x52e8 */
    uint32_t ready_done;       /* +0x52ec loading-done posted */
    uint32_t notified_first;   /* +0x52f0 last range sent to the phone */
    uint32_t notified_last;    /* +0x52f4 */
    uint8_t notified;          /* +0x52f8 */
    uint8_t initialized;       /* +0x52f9 */
    uint8_t focus_set;         /* +0x52fa */
    uint8_t reserved_52fb;
} teleprompt_line_ctx_t;
_Static_assert(offsetof(teleprompt_line_ctx_t, total_pages) == 0x52d0, "total_pages at +0x52d0");
_Static_assert(offsetof(teleprompt_line_ctx_t, focus_set) == 0x52fa, "focus_set at +0x52fa");
_Static_assert(sizeof(teleprompt_line_ctx_t) == 0x52fc, "stock memset size");

typedef struct {
    const char *name;
    uint32_t attr_bits;
    void *cb_mem;
    uint32_t cb_size;
} os_timer_attr_t;

#if G2_FW_AT_LEAST(2, 3, 2, 14)
/* 2.3.2.14: the context lives on the file heap while the app runs (teleprompt_line_cache_alloc 0x5b6d70,
 * freed by 0x5b6e7c); pointer RAM 0x20078038, mutex 0x2007803c, timer 0x20078040. Every access goes
 * through the pointer and the public entry points read it under the lock. */
static teleprompt_line_ctx_t *g2_teleprompt_line_ctx_ptr;
#define LINE_CTX g2_teleprompt_line_ctx_ptr
#define LINE_CTX_MISSING(ctx) ((ctx) == NULL)
#define LINE_CTX_RELOAD(ctx) ((ctx) = LINE_CTX)
#else
static teleprompt_line_ctx_t g2_teleprompt_line_ctx;     /* RAM 0x2010a328 */
#define LINE_CTX (&g2_teleprompt_line_ctx)
#define LINE_CTX_MISSING(ctx) 0
#define LINE_CTX_RELOAD(ctx) ((void)0)
#endif
static void *g2_teleprompt_line_mutex;                   /* RAM 0x20075304 */
static void *g2_teleprompt_line_timer;                   /* RAM 0x20075308 */
static uint32_t g2_teleprompt_line_timer_cb[11];         /* RAM 0x20073de8, 0x2c-byte timer CB */

static const char preload_timer_name[] = "teleprompt_preload_timer"; /* ROM 0x77ac64 */
static const os_timer_attr_t preload_timer_attr = {      /* ROM 0x791ccc */
    preload_timer_name, 0u, g2_teleprompt_line_timer_cb, sizeof g2_teleprompt_line_timer_cb,
};

extern void *osMutexNew(const void *attr);                                       /* 0x449a2c */
extern int32_t osMutexAcquire(void *mutex, uint32_t timeout);                    /* 0x449ac6 */
extern int32_t osMutexRelease(void *mutex);                                      /* 0x449b2c */
extern int32_t osMutexDelete(void *mutex);                                       /* 0x449b7e */
extern void *osTimerNew(void (*func)(void *), uint32_t type, void *argument, const void *attr); /* 0x4496c0 */
extern int32_t osTimerStart(void *timer, uint32_t ticks);                        /* 0x4497a8 */
extern int32_t osTimerStop(void *timer);                                         /* 0x4497e8 */
extern int32_t osTimerDelete(void *timer);                                       /* 0x44984e */
extern uint32_t osKernelGetTickCount(void);                                      /* 0x4493dc */
extern uint32_t APP_PbTxEncodePageDataRequest(const uint32_t *request);          /* 0x58e2b2 */
extern uint32_t APP_PbTxEncodePageLoadDone(const uint32_t *range);               /* 0x58e472 */
extern uint32_t teleprompt_controller_post_589b68(uint8_t event, uint32_t arg);  /* teleprompt_request_display 0x58f3d4 */
extern uint32_t display_driver_uled_mode_45a568(void);        /* device role, 1 = master; 0x45a878 */
extern void *aeabi_memset_43c0e4(void *dst, uint32_t len, int32_t value);        /* 0x43c0e4 */
extern void *audio_queue_copy_bytes(void *dst, const void *src, uint32_t len);   /* memcpy 0x439be4 */
extern void *audio_settings_copy_text(void *dst, const void *src, uint32_t len); /* strncpy 0x44b8b0 */
extern uint32_t audio_log_flags(void);                                           /* 0x43d0ce */
extern void audio_log_extended(uint8_t, const char *, const char *, const char *, uint32_t, const char *, ...); /* 0x43d574 */
extern uint32_t compress_log_output(uint32_t, const char *, const char *, ...);  /* 0x43ce9e */
#if G2_FW_AT_LEAST(2, 3, 2, 14)
extern void *file_heap_allocate(uint32_t size); /* 2.3.2.14 0x47ec6a */
extern void file_heap_free(void *buffer);       /* 2.3.2.14 0x47ecae */
extern uint32_t ulSetInterruptMask(void);       /* 2.3.2.14 0x63322c */
#endif

void line_cache_preload_timer_callback(void *argument);
int32_t teleprompt_request_page_data(uint32_t page, uint8_t start_timer);

static const char module_tag[] = "teleprompt.lcache"; /* ROM 0x78c2e4 */
static const char source_file[] = G2_STOCK_ROOT "\\app\\gui\\teleprompt\\teleprompt_line_cache.c"; /* ROM 0x6f7328 */

static const char fn_lock[] = "line_cache_lock"; /* ROM 0x791cac */
static const char lock_failed[] = "line_cache_lock failed"; /* ROM 0x78464c */
static const char lock_failed_c[] = "[teleprompt.lcache]line_cache_lock failed"; /* ROM 0x74c338 */

static const char fn_timer_create[] = "line_cache_preload_timer_ensure_created"; /* ROM 0x756d50 */
static const char timer_create_failed[] = "create preload timer failed"; /* ROM 0x77ac80 */
static const char timer_create_failed_c[] = "[teleprompt.lcache]create preload timer failed"; /* ROM 0x740d78 */
static const char timer_created[] = "preload timer created"; /* ROM 0x784664 */
static const char timer_created_c[] = "[teleprompt.lcache]preload timer created"; /* ROM 0x74c364 */

static const char fn_request_locked[] = "request_page_data_locked"; /* ROM 0x77ac9c */
static const char invalid_page[] = "Invalid page_id: %d, max: %d"; /* ROM 0x76dc2c */
static const char invalid_page_c[] = "[teleprompt.lcache]Invalid page_id: %d, max: %d"; /* ROM 0x740da8 */
static const char req_loaded[] = "request skip: page=%u already loaded (slot=%u)"; /* ROM 0x740dd8 */
static const char req_loaded_c[] = "[teleprompt.lcache]request skip: page=%u already loaded (slot=%u)"; /* ROM 0x70db84 */
static const char req_debounce[] = "request debounce: page=%u slot=%u delta=%u"; /* ROM 0x74c390 */
static const char req_debounce_c[] = "[teleprompt.lcache]request debounce: page=%u slot=%u delta=%u"; /* ROM 0x717234 */
static const char req_loading[] = "request skip: page=%u still loading (slot=%u), waiting timeout"; /* ROM 0x717274 */
static const char req_loading_c[] = "[teleprompt.lcache]request skip: page=%u still loading (slot=%u), waiting timeout"; /* ROM 0x6f13e4 */
static const char req_retry[] = "request retry: page=%u loading timeout (slot=%u elapsed=%u)"; /* ROM 0x720dc0 */
static const char req_retry_c[] = "[teleprompt.lcache]request retry: page=%u loading timeout (slot=%u elapsed=%u)"; /* ROM 0x6f7378 */
static const char req_bad_flag[] = "Invalid page %d slot %d preload flag: %d"; /* ROM 0x74c3bc */
static const char req_bad_flag_c[] = "[teleprompt.lcache]Invalid page %d slot %d preload flag: %d"; /* ROM 0x720dfc */
static const char req_sent[] = "request sent: page=%u slot=%u"; /* ROM 0x76dc4c */
static const char req_sent_c[] = "[teleprompt.lcache]request sent: page=%u slot=%u"; /* ROM 0x736038 */
static const char req_timer_failed[] = "timer start failed after request: page=%u"; /* ROM 0x74c3e8 */
static const char req_timer_failed_c[] = "[teleprompt.lcache]timer start failed after request: page=%u"; /* ROM 0x7172b4 */

static const char fn_request[] = "teleprompt_request_page_data"; /* ROM 0x76dc6c */
static const char req_not_master[] = "request skip: not master role, page=%u"; /* ROM 0x756d78 */
static const char req_not_master_c[] = "[teleprompt.lcache]request skip: not master role, page=%u"; /* ROM 0x720e38 */
static const char req_lock_failed[] = "request failed: lock failed, page=%u"; /* ROM 0x756da0 */
static const char req_lock_failed_c[] = "[teleprompt.lcache]request failed: lock failed, page=%u"; /* ROM 0x72b500 */

static const char fn_notify[] = "ready_range_notify_app"; /* ROM 0x78467c */
static const char notify_msg[] = "ready range: notify app [%u,%u]"; /* ROM 0x76dc8c */
static const char notify_msg_c[] = "[teleprompt.lcache]ready range: notify app [%u,%u]"; /* ROM 0x73606c */

static const char fn_timer_cb[] = "line_cache_preload_timer_callback"; /* ROM 0x762b9c */
static const char cb_lock_failed[] = "timer callback abort: lock failed"; /* ROM 0x762bc0 */
static const char cb_lock_failed_c[] = "[teleprompt.lcache]timer callback abort: lock failed"; /* ROM 0x72b538 */
static const char cb_complete[] = "timer callback: ensure range already complete"; /* ROM 0x740e08 */
static const char cb_complete_c[] = "[teleprompt.lcache]timer callback: ensure range already complete"; /* ROM 0x70dbc8 */
static const char cb_retry[] = "timer retry page=%u"; /* ROM 0x78c2f8 */
static const char cb_retry_c[] = "[teleprompt.lcache]timer retry page=%u"; /* ROM 0x756dc8 */
static const char cb_restart_failed[] = "timer restart failed on waiting-loading state"; /* ROM 0x740e38 */
static const char cb_restart_failed_c[] = "[teleprompt.lcache]timer restart failed on waiting-loading state"; /* ROM 0x70dc0c */

static const char fn_init[] = "teleprompt_line_cache_init"; /* ROM 0x77acb8 */
static const char init_invalid[] = "invalid init: pages=%u lines=%u display=%u"; /* ROM 0x74c414 */
static const char init_invalid_c[] = "[teleprompt.lcache]invalid init: pages=%u lines=%u display=%u"; /* ROM 0x7172f4 */
static const char init_mutex_failed[] = "line cache mutex create failed"; /* ROM 0x76dcac */
static const char init_mutex_failed_c[] = "[teleprompt.lcache]line cache mutex create failed"; /* ROM 0x7360a0 */
static const char init_lock_failed[] = "init failed: lock failed"; /* ROM 0x77acd4 */
static const char init_lock_failed_c[] = "[teleprompt.lcache]init failed: lock failed"; /* ROM 0x74c440 */
static const char init_ok[] = "init ok: pages=%u lines=%u display=%u ready=[%u,%u]"; /* ROM 0x7360d4 */
static const char init_ok_c[] = "[teleprompt.lcache]init ok: pages=%u lines=%u display=%u ready=[%u,%u]"; /* ROM 0x704bb4 */
#if G2_FW_AT_LEAST(2, 3, 2, 14)
static const char init_no_ctx[] = "line cache not allocated at startup"; /* 2.3.2.14 ROM 0x7b2c9c */
static const char init_no_ctx_c[] = "[teleprompt.lcache]line cache not allocated at startup"; /* 2.3.2.14 ROM 0x772a40 */

static const char fn_alloc[] = "teleprompt_line_cache_alloc"; /* 2.3.2.14 ROM 0x7ce4b4 */
static const char alloc_failed[] = "line cache allocation failed: bytes=%u"; /* 2.3.2.14 ROM 0x7a5914 */
static const char alloc_failed_c[] = "[teleprompt.lcache]line cache allocation failed: bytes=%u"; /* 2.3.2.14 ROM 0x765d9c */
#endif

static const char fn_deinit[] = "teleprompt_line_cache_deinit"; /* ROM 0x76dccc */
static const char deinit_skip[] = "deinit skip: not initialized"; /* ROM 0x76dcec */
static const char deinit_skip_c[] = "[teleprompt.lcache]deinit skip: not initialized"; /* ROM 0x740e68 */
static const char deinit_lock_failed[] = "deinit failed: lock failed"; /* ROM 0x77acf0 */
static const char deinit_lock_failed_c[] = "[teleprompt.lcache]deinit failed: lock failed"; /* ROM 0x740e98 */
static const char deinit_begin[] = "deinit begin"; /* ROM 0x791cbc */
static const char deinit_begin_c[] = "[teleprompt.lcache]deinit begin"; /* ROM 0x76dd0c */
static const char deinit_done[] = "deinit done"; /* ROM 0x794a58 */
static const char deinit_done_c[] = "[teleprompt.lcache]deinit done"; /* ROM 0x76dd2c */

static const char fn_update[] = "teleprompt_line_cache_on_page_data"; /* ROM 0x762be4 */
static const char update_null[] = "page_data is NULL"; /* ROM 0x78c30c */
static const char update_null_c[] = "[teleprompt.lcache]page_data is NULL"; /* ROM 0x756df0 */
static const char update_lock_failed[] = "update failed: lock failed"; /* ROM 0x77ad0c */
static const char update_lock_failed_c[] = "[teleprompt.lcache]update failed: lock failed"; /* ROM 0x740ec8 */
static const char update_invalid[] = "Invalid page_id: %u, max: %u"; /* ROM 0x76dd4c */
static const char update_invalid_c[] = "[teleprompt.lcache]Invalid page_id: %u, max: %u"; /* ROM 0x740ef8 */
static const char update_loaded[] = "update skip: page=%u already loaded (slot=%u)"; /* ROM 0x740f28 */
static const char update_loaded_c[] = "[teleprompt.lcache]update skip: page=%u already loaded (slot=%u)"; /* ROM 0x70dc50 */
static const char update_mismatch[] = "page %u line_count mismatch: split=%u proto=%u"; /* ROM 0x740f58 */
static const char update_mismatch_c[] = "[teleprompt.lcache]page %u line_count mismatch: split=%u proto=%u"; /* ROM 0x70dc94 */
static const char update_ok[] = "update ok: page=%u slot=%u lines=%u size=%u"; /* ROM 0x74c46c */
static const char update_ok_c[] = "[teleprompt.lcache]update ok: page=%u slot=%u lines=%u size=%u"; /* ROM 0x717334 */
static const char update_ready[] = "ready band complete, trigger loading done"; /* ROM 0x74c498 */
static const char update_ready_c[] = "[teleprompt.lcache]ready band complete, trigger loading done"; /* ROM 0x717374 */

static const char fn_set_focus[] = "teleprompt_line_cache_set_focus"; /* ROM 0x76dd6c */
static const char focus_lock_failed[] = "set_focus failed: lock failed"; /* ROM 0x76dd8c */
static const char focus_lock_failed_c[] = "[teleprompt.lcache]set_focus failed: lock failed"; /* ROM 0x736108 */
static const char focus_set[] = "set_focus: top_gline=%u view_pages=[%u,%u] ensure=[%u,%u]"; /* ROM 0x720e74 */
static const char focus_set_c[] = "[teleprompt.lcache]set_focus: top_gline=%u view_pages=[%u,%u] ensure=[%u,%u]"; /* ROM 0x6f73c8 */
static const char focus_timer_failed[] = "set_focus timer start failed"; /* ROM 0x76ddac */
static const char focus_timer_failed_c[] = "[teleprompt.lcache]set_focus timer start failed"; /* ROM 0x740f88 */
static const char focus_done[] = "set_focus done: view_req=%u preload_req=%u"; /* ROM 0x74c4c4 */
static const char focus_done_c[] = "[teleprompt.lcache]set_focus done: view_req=%u preload_req=%u"; /* ROM 0x7173b4 */

/* Extended log (flag bit 1) then compressed log (bit 0 or 2); cflags is
 * level << 26 | argument count << 22. */
#define TP_LOG(level, fn, line, msg, cflags, cmsg, ...)                                      \
    do {                                                                                     \
        if (audio_log_flags() & 2u)                                                          \
            audio_log_extended((level), module_tag, source_file, (fn), (line), (msg), ##__VA_ARGS__); \
        if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))                            \
            (void)compress_log_output((cflags), (cmsg), (cmsg), ##__VA_ARGS__);              \
    } while (0)

/* 0x59123c: 1 when locked or when no mutex exists yet, 0 on acquire failure.
 * 2.3.2.14 0x5b63b0: 0 when no mutex exists (teleprompt_line_cache_alloc creates it). */
uint8_t line_cache_lock(void)
{
    if (g2_teleprompt_line_mutex == NULL)
        return G2_FW_SINCE(2, 3, 2, 14, 0u, 1u);
    if (osMutexAcquire(g2_teleprompt_line_mutex, 0xffffffffu) == 0)
        return 1u;
    TP_LOG(1u, fn_lock, G2_FW_SINCE(2, 3, 2, 14, 100u, 0x62u), lock_failed, 0x04000000u, lock_failed_c);
    return 0u;
}

/* 0x5912a4 */
void line_cache_unlock(void)
{
    if (g2_teleprompt_line_mutex != NULL)
        (void)osMutexRelease(g2_teleprompt_line_mutex);
}

/* 0x5912b8 */
int32_t line_cache_preload_timer_ensure_created(void)
{
    if (g2_teleprompt_line_timer != NULL)
        return 0;
    g2_teleprompt_line_timer = osTimerNew(line_cache_preload_timer_callback, 0u, NULL, &preload_timer_attr);
    if (g2_teleprompt_line_timer == NULL) {
        TP_LOG(1u, fn_timer_create, G2_FW_SINCE(2, 3, 2, 14, 122u, 0x78u), timer_create_failed, 0x04000000u, timer_create_failed_c);
        return -1;
    }
    TP_LOG(3u, fn_timer_create, G2_FW_SINCE(2, 3, 2, 14, 125u, 0x7bu), timer_created, 0x0c000000u, timer_created_c);
    return 0;
}

/* 0x59136e */
uint32_t line_cache_page_to_slot(uint32_t page)
{
    return page % G2_TELEPROMPT_PAGE_SLOTS;
}

/* 0x59137a */
uint8_t line_cache_slot_loaded(uint32_t slot, uint32_t page)
{
    const teleprompt_line_slot_t *s = &LINE_CTX->slot[slot];
    return (s->state == SLOT_LOADED && s->page_id == page) ? 1u : 0u;
}

/* 0x5913a4: pages under the view and the preload range around them. */
void line_cache_ensure_range(uint32_t *start, uint32_t *end, uint32_t *view_first, uint32_t *view_last)
{
    const teleprompt_line_ctx_t *ctx = LINE_CTX;
    uint32_t top = ctx->top_gline;
    uint32_t last = top + ctx->display_lines - 1u;
    if (last >= ctx->total_lines)
        last = ctx->total_lines - 1u;
    uint32_t first_page = top / LINES_PER_PAGE;
    uint32_t last_page = last / LINES_PER_PAGE;
    *view_first = first_page;
    *view_last = last_page;
    *start = first_page >= PRELOAD_PAGES ? first_page - PRELOAD_PAGES : 0u;
    *end = last_page + PRELOAD_PAGES;
    if (*end >= ctx->total_pages)
        *end = ctx->total_pages != 0u ? ctx->total_pages - 1u : 0u;
}

uint8_t line_cache_loading_timed_out(uint32_t slot, uint32_t page, uint32_t now);

/* 0x59140a: caller holds the lock. 0 when sent or skipped, -1 on a bad page id or an
 * inconsistent slot. */
int32_t request_page_data_locked(uint32_t page, uint8_t start_timer)
{
    teleprompt_line_ctx_t *ctx = LINE_CTX;

    if (page >= ctx->total_pages) {
        TP_LOG(1u, fn_request_locked, G2_FW_SINCE(2, 3, 2, 14, 165u, 0xa0u), invalid_page, 0x04800000u, invalid_page_c, page, ctx->total_pages - 1u);
        return -1;
    }

    uint32_t slot = line_cache_page_to_slot(page);
    if (line_cache_slot_loaded(slot, page)) {
        TP_LOG(3u, fn_request_locked, G2_FW_SINCE(2, 3, 2, 14, 171u, 0xa6u), req_loaded, 0x0c800000u, req_loaded_c, page, slot);
        return 0;
    }

    uint32_t now = osKernelGetTickCount();
    teleprompt_line_slot_t *s = &ctx->slot[slot];
    if (s->request_tick != 0u && s->page_id == page && now - s->request_tick < REQUEST_DEBOUNCE_TICKS) {
        TP_LOG(4u, fn_request_locked, G2_FW_SINCE(2, 3, 2, 14, 181u, 0xb0u), req_debounce, 0x10c00000u, req_debounce_c, page, slot,
               now - s->request_tick);
        return 0;
    }

    if (s->state == SLOT_REQUESTED && s->page_id == page) {
        if (!line_cache_loading_timed_out(slot, page, now)) {
            TP_LOG(3u, fn_request_locked, G2_FW_SINCE(2, 3, 2, 14, 187u, 0xb6u), req_loading, 0x0c800000u, req_loading_c, page, slot);
            return 0;
        }
        uint32_t elapsed = now - s->request_tick;
        TP_LOG(2u, fn_request_locked, G2_FW_SINCE(2, 3, 2, 14, 191u, 0xbau), req_retry, 0x08c00000u, req_retry_c, page, slot, elapsed);
    } else {
        if (s->state != SLOT_EMPTY && s->page_id == page) {
            TP_LOG(1u, fn_request_locked, G2_FW_SINCE(2, 3, 2, 14, 196u, 0xbfu), req_bad_flag, 0x04c00000u, req_bad_flag_c, page, slot, s->state);
            return -1;
        }
        s->state = SLOT_REQUESTED;
        s->page_id = page;
    }

    uint32_t request = page;
    (void)APP_PbTxEncodePageDataRequest(&request);
    s->request_tick = now;
    TP_LOG(3u, fn_request_locked, G2_FW_SINCE(2, 3, 2, 14, 203u, 0xc6u), req_sent, 0x0c800000u, req_sent_c, page, slot);

    if (start_timer != 0u && line_cache_preload_timer_ensure_created() == 0 &&
        osTimerStart(g2_teleprompt_line_timer, PRELOAD_TIMER_TICKS) != 0)
        TP_LOG(2u, fn_request_locked, G2_FW_SINCE(2, 3, 2, 14, 207u, 0xcau), req_timer_failed, 0x08400000u, req_timer_failed_c, page);
    return 0;
}

/* 0x59175a: master arm only, takes the cache lock. */
int32_t teleprompt_request_page_data(uint32_t page, uint8_t start_timer)
{
    if (display_driver_uled_mode_45a568() != DEVICE_ROLE_MASTER) {
        TP_LOG(4u, fn_request, G2_FW_SINCE(2, 3, 2, 14, 216u, 0xd3u), req_not_master, 0x10400000u, req_not_master_c, page);
        return 0;
    }
    if (!line_cache_lock()) {
        TP_LOG(1u, fn_request, G2_FW_SINCE(2, 3, 2, 14, 220u, 0xd7u), req_lock_failed, 0x04400000u, req_lock_failed_c, page);
        return -1;
    }
    int32_t ret = request_page_data_locked(page, start_timer);
    line_cache_unlock();
    return ret;
}

/* 0x59181a: every page of the ensure range is loaded. */
uint8_t line_cache_range_ready(void)
{
    uint32_t start, end, view_first, view_last;
    line_cache_ensure_range(&start, &end, &view_first, &view_last);
    for (uint32_t page = start; page <= end; page++) {
        if (!line_cache_slot_loaded(line_cache_page_to_slot(page), page))
            return 0u;
    }
    return 1u;
}

/* 0x59184e: the loaded ensure range when it differs from the one last sent to the phone. */
uint8_t line_cache_take_ready_range(uint32_t *first, uint32_t *last)
{
    teleprompt_line_ctx_t *ctx = LINE_CTX;
    uint32_t start, end, view_first, view_last;

    if (!line_cache_range_ready())
        return 0u;
    line_cache_ensure_range(&start, &end, &view_first, &view_last);
    if (ctx->notified != 0u && ctx->notified_first == start && ctx->notified_last == end)
        return 0u;
    ctx->notified = 1u;
    ctx->notified_first = start;
    ctx->notified_last = end;
    *first = start;
    *last = end;
    return 1u;
}

/* 0x5918ba */
void ready_range_notify_app(uint32_t first, uint32_t last)
{
    uint32_t range[2];
    range[0] = first;
    range[1] = last;
    TP_LOG(3u, fn_notify, G2_FW_SINCE(2, 3, 2, 14, 269u, 0x108u), notify_msg, 0x0c800000u, notify_msg_c, first, last);
    (void)APP_PbTxEncodePageLoadDone(range);
}

/* 0x59191a */
uint8_t line_cache_loading_timed_out(uint32_t slot, uint32_t page, uint32_t now)
{
    const teleprompt_line_slot_t *s = &LINE_CTX->slot[slot];
    if (s->state == SLOT_REQUESTED && s->page_id == page && s->request_tick != 0u)
        return (now - s->request_tick >= LOADING_TIMEOUT_TICKS) ? 1u : 0u;
    return 0u;
}

/* 0x591966: first page in [first, last] that is neither loaded nor still within its
 * loading timeout. */
uint8_t line_cache_find_requestable(uint32_t first, uint32_t last, uint32_t now, uint32_t *out)
{
    for (uint32_t page = first; page <= last; page++) {
        uint32_t slot = line_cache_page_to_slot(page);
        if (line_cache_slot_loaded(slot, page))
            continue;
        const teleprompt_line_slot_t *s = &LINE_CTX->slot[slot];
        if (s->state != SLOT_REQUESTED || s->page_id != page || line_cache_loading_timed_out(slot, page, now)) {
            *out = page;
            return 1u;
        }
    }
    return 0u;
}

/* 0x5919cc: view pages first, then the whole ensure range. */
uint8_t line_cache_find_next_request(uint32_t *out)
{
    uint32_t start, end, view_first, view_last;
    line_cache_ensure_range(&start, &end, &view_first, &view_last);
    uint32_t now = osKernelGetTickCount();
    if (line_cache_find_requestable(view_first, view_last, now, out))
        return 1u;
    return line_cache_find_requestable(start, end, now, out);
}

/* 0x591a08 */
void line_cache_preload_timer_callback(void *argument)
{
    (void)argument;
    if (!line_cache_lock()) {
        TP_LOG(1u, fn_timer_cb, G2_FW_SINCE(2, 3, 2, 14, 325u, 0x140u), cb_lock_failed, 0x04000000u, cb_lock_failed_c);
        return;
    }
#if G2_FW_AT_LEAST(2, 3, 2, 14)
    /* 2.3.2.14 0x5b6c1a: no context or not initialised -> unlock and stop. */
    if (LINE_CTX == NULL || LINE_CTX->initialized == 0u) {
        line_cache_unlock();
        return;
    }
#endif
    if (line_cache_range_ready()) {
        uint32_t first = 0u, last = 0u;
        uint8_t changed = line_cache_take_ready_range(&first, &last);
        TP_LOG(4u, fn_timer_cb, G2_FW_SINCE(2, 3, 2, 14, 337u, 0x147u), cb_complete, 0x10000000u, cb_complete_c);
        line_cache_unlock();
        if (changed)
            ready_range_notify_app(first, last);
        return;
    }
    uint32_t page = 0u;
    if (line_cache_find_next_request(&page)) {
        TP_LOG(3u, fn_timer_cb, G2_FW_SINCE(2, 3, 2, 14, 347u, 0x151u), cb_retry, 0x0c400000u, cb_retry_c, page);
        line_cache_unlock();
        (void)teleprompt_request_page_data(page, 1u);
        return;
    }
    if (osTimerStart(g2_teleprompt_line_timer, PRELOAD_TIMER_TICKS) != 0)
        TP_LOG(2u, fn_timer_cb, G2_FW_SINCE(2, 3, 2, 14, 355u, 0x159u), cb_restart_failed, 0x08000000u, cb_restart_failed_c);
    line_cache_unlock();
}

/* 0x591b7e */
void line_cache_preload_timer_stop(void)
{
    if (g2_teleprompt_line_timer != NULL)
        (void)osTimerStop(g2_teleprompt_line_timer);
}

#if G2_FW_AT_LEAST(2, 3, 2, 14)
/* 2.3.2.14 0x5b6d70 (new): create the cache mutex if needed (the 2.3.0.24 init did this) and the
 * 0x52fc-byte heap context (zeroed). Allocation failure is fatal: mask interrupts and fault on a
 * write to 0xffffffff (0x5b6e60..0x5b6e6c). 1 when the context exists, 0 on mutex or lock failure. */
uint8_t teleprompt_line_cache_alloc(void)
{
    if (g2_teleprompt_line_mutex == NULL) {
        g2_teleprompt_line_mutex = osMutexNew(NULL);
        if (g2_teleprompt_line_mutex == NULL) {
            TP_LOG(1u, fn_alloc, 377u, init_mutex_failed, 0x04000000u, init_mutex_failed_c);
            return 0u;
        }
    }
    if (!line_cache_lock())
        return 0u;
    if (g2_teleprompt_line_ctx_ptr == NULL) {
        g2_teleprompt_line_ctx_ptr = file_heap_allocate(sizeof(teleprompt_line_ctx_t));
        if (g2_teleprompt_line_ctx_ptr != NULL)
            (void)aeabi_memset_43c0e4(g2_teleprompt_line_ctx_ptr, sizeof(teleprompt_line_ctx_t), 0);
    }
    uint8_t ok = g2_teleprompt_line_ctx_ptr != NULL ? 1u : 0u;
    line_cache_unlock();
    if (!ok) {
        TP_LOG(1u, fn_alloc, 393u, alloc_failed, 0x04400000u, alloc_failed_c, (uint32_t)sizeof(teleprompt_line_ctx_t));
        (void)ulSetInterruptMask();
        *(volatile uint32_t *)(uintptr_t)0xffffffffu = 0u;
        for (;;) {
        }
    }
    return ok;
}

/* 2.3.2.14 0x5b6e7c (new, no name string; name ours): under the lock stop the preload timer and
 * free the heap context. The mutex and timer are kept. */
void teleprompt_line_cache_free(void)
{
    if (line_cache_lock()) {
        line_cache_preload_timer_stop();
        file_heap_free(g2_teleprompt_line_ctx_ptr);
        g2_teleprompt_line_ctx_ptr = NULL;
        line_cache_unlock();
    }
}
#endif

/* 0x591ba4: pages, global lines and lines on screen of the document, and the ready band
 * (global lines) whose pages must be loaded before loading-done is posted. */
void teleprompt_line_cache_init(uint32_t total_pages, uint32_t total_lines, uint32_t display_lines,
                                uint32_t ready_start, uint32_t ready_end)
{
    teleprompt_line_ctx_t *ctx = LINE_CTX;

    if (total_pages == 0u || total_lines == 0u || display_lines == 0u) {
        TP_LOG(1u, fn_init, G2_FW_SINCE(2, 3, 2, 14, 415u, 0x16eu), init_invalid, 0x04c00000u, init_invalid_c, total_pages, total_lines,
               display_lines);
        return;
    }
#if !G2_FW_AT_LEAST(2, 3, 2, 14)
    if (g2_teleprompt_line_mutex == NULL) {
        g2_teleprompt_line_mutex = osMutexNew(NULL);
        if (g2_teleprompt_line_mutex == NULL) {
            TP_LOG(1u, fn_init, 0x174u, init_mutex_failed, 0x04000000u, init_mutex_failed_c);
            return;
        }
    }
#endif
    if (!line_cache_lock()) {
        TP_LOG(1u, fn_init, G2_FW_SINCE(2, 3, 2, 14, 419u, 0x179u), init_lock_failed, 0x04000000u, init_lock_failed_c);
        return;
    }
#if G2_FW_AT_LEAST(2, 3, 2, 14)
    /* 2.3.2.14 0x5b6f86: the context must have been allocated at startup; stop the preload timer
     * before clearing it. */
    LINE_CTX_RELOAD(ctx);
    if (ctx == NULL) {
        line_cache_unlock();
        TP_LOG(1u, fn_init, 424u, init_no_ctx, 0x04000000u, init_no_ctx_c);
        return;
    }
    line_cache_preload_timer_stop();
#endif
    (void)aeabi_memset_43c0e4(ctx, sizeof *ctx, 0);
    ctx->total_pages = total_pages;
    ctx->total_lines = total_lines;
    ctx->display_lines = display_lines;
    ctx->ready_start = ready_start;
    ctx->ready_end = ready_end;
    ctx->initialized = 1u;
    line_cache_unlock();
    TP_LOG(3u, fn_init, G2_FW_SINCE(2, 3, 2, 14, 438u, 0x186u), init_ok, 0x0d400000u, init_ok_c, total_pages, total_lines, display_lines,
           ready_start, ready_end);
}

/* 0x591d8c */
void teleprompt_line_cache_deinit(void)
{
    teleprompt_line_ctx_t *ctx = LINE_CTX;

    if (g2_teleprompt_line_mutex == NULL) {
        TP_LOG(4u, fn_deinit, G2_FW_SINCE(2, 3, 2, 14, 444u, 0x18cu), deinit_skip, 0x10000000u, deinit_skip_c);
        return;
    }
    if (!line_cache_lock()) {
        TP_LOG(1u, fn_deinit, G2_FW_SINCE(2, 3, 2, 14, 448u, 0x190u), deinit_lock_failed, 0x04000000u, deinit_lock_failed_c);
        return;
    }
    LINE_CTX_RELOAD(ctx);
    if (LINE_CTX_MISSING(ctx) || ctx->initialized == 0u) {
        line_cache_unlock();
        TP_LOG(4u, fn_deinit, G2_FW_SINCE(2, 3, 2, 14, 453u, 0x195u), deinit_skip, 0x10000000u, deinit_skip_c);
        return;
    }
    TP_LOG(3u, fn_deinit, G2_FW_SINCE(2, 3, 2, 14, 456u, 0x198u), deinit_begin, 0x0c000000u, deinit_begin_c);
    line_cache_preload_timer_stop();
#if !G2_FW_AT_LEAST(2, 3, 2, 14)
    /* 2.3.2.14 0x5b720c..0x5b721e keeps the timer and the mutex (teleprompt_line_cache_alloc owns them). */
    if (g2_teleprompt_line_timer != NULL) {
        (void)osTimerDelete(g2_teleprompt_line_timer);
        g2_teleprompt_line_timer = NULL;
    }
#endif
    (void)aeabi_memset_43c0e4(ctx, sizeof *ctx, 0);
    line_cache_unlock();
#if !G2_FW_AT_LEAST(2, 3, 2, 14)
    if (g2_teleprompt_line_mutex != NULL) {
        (void)osMutexDelete(g2_teleprompt_line_mutex);
        g2_teleprompt_line_mutex = NULL;
    }
#endif
    TP_LOG(3u, fn_deinit, G2_FW_SINCE(2, 3, 2, 14, 461u, 0x1a4u), deinit_done, 0x0c000000u, deinit_done_c);
}

/* 0x591f98: store a received PageData, split into lines at '\n'. 1 when stored. */
uint8_t teleprompt_line_cache_on_page_data(const g2_teleprompt_page_t *page_data)
{
    teleprompt_line_ctx_t *ctx = LINE_CTX;
    uint8_t ready = 0u;
    uint32_t first = 0u, last = 0u;

    if (page_data == NULL) {
        TP_LOG(1u, fn_update, G2_FW_SINCE(2, 3, 2, 14, 471u, 0x1aeu), update_null, 0x04000000u, update_null_c);
        return 0u;
    }
    if (!line_cache_lock()) {
        TP_LOG(1u, fn_update, G2_FW_SINCE(2, 3, 2, 14, 475u, 0x1b2u), update_lock_failed, 0x04000000u, update_lock_failed_c);
        return 0u;
    }
    LINE_CTX_RELOAD(ctx);
    if (LINE_CTX_MISSING(ctx) || ctx->initialized == 0u) {
        line_cache_unlock();
        return 0u;
    }
    uint32_t page = page_data->page_id;
    if (page >= ctx->total_pages) {
        TP_LOG(1u, fn_update, G2_FW_SINCE(2, 3, 2, 14, 485u, 0x1bcu), update_invalid, 0x04800000u, update_invalid_c, page, ctx->total_pages - 1u);
        line_cache_unlock();
        return 0u;
    }
    uint32_t slot = line_cache_page_to_slot(page);
    teleprompt_line_slot_t *s = &ctx->slot[slot];
    if (line_cache_slot_loaded(slot, page)) {
        TP_LOG(4u, fn_update, G2_FW_SINCE(2, 3, 2, 14, 493u, 0x1c4u), update_loaded, 0x10800000u, update_loaded_c, page, slot);
        line_cache_unlock();
        return 0u;
    }

    uint32_t size = page_data->text_size;
    if (size > TEXT_MAX)
        size = TEXT_MAX;
    (void)audio_queue_copy_bytes(s->text, page_data->text, size);
    s->text[size] = '\0';
    s->line_count = 0u;
    uint16_t line_start = 0u;
    for (uint32_t i = 0u; i < size && (int)s->line_count < (int)LINES_PER_PAGE; i++) {
        if (s->text[i] == '\n') {
            s->text[i] = '\0';
            s->line_off[s->line_count++] = line_start;
            line_start = (uint16_t)(i + 1u);
        }
    }
    if (line_start < size && (int)s->line_count < (int)LINES_PER_PAGE)
        s->line_off[s->line_count++] = line_start;
    if (s->line_count != page_data->field_04)
        TP_LOG(2u, fn_update, G2_FW_SINCE(2, 3, 2, 14, 521u, 0x1e0u), update_mismatch, 0x08c00000u, update_mismatch_c, page, s->line_count,
               page_data->field_04);
    s->page_id = page;
    s->state = SLOT_LOADED;
    TP_LOG(3u, fn_update, G2_FW_SINCE(2, 3, 2, 14, 528u, 0x1e7u), update_ok, 0x0d000000u, update_ok_c, page, slot, s->line_count,
           page_data->text_size);

    if (ctx->ready_done == 0u) {
        uint32_t p = ctx->ready_start / LINES_PER_PAGE;
        uint32_t p_last = ctx->ready_end / LINES_PER_PAGE;
        ready = 1u;
        for (; p <= p_last && p < ctx->total_pages; p++) {
            if (!line_cache_slot_loaded(line_cache_page_to_slot(p), p)) {
                ready = 0u;
                break;
            }
        }
        if (ready)
            ctx->ready_done = 1u;
    }
    uint8_t changed = line_cache_take_ready_range(&first, &last);
    line_cache_unlock();
    if (ready) {
        TP_LOG(3u, fn_update, G2_FW_SINCE(2, 3, 2, 14, 549u, 0x1fcu), update_ready, 0x0c000000u, update_ready_c);
        (void)teleprompt_controller_post_589b68(TELEPROMPT_EVT_LOADING_DONE, 0u);
    }
    if (changed)
        ready_range_notify_app(first, last);
    return 1u;
}

/* 0x592380: copy global line gline (NUL-terminated, at most size - 1 chars). 1 when the
 * page holding it is loaded. */
uint8_t teleprompt_line_cache_get_line(uint32_t gline, char *buf, uint32_t size)
{
    teleprompt_line_ctx_t *ctx = LINE_CTX;

    if (buf == NULL || size == 0u)
        return 0u;
    if (!line_cache_lock())
        return 0u;
    LINE_CTX_RELOAD(ctx);
    if (LINE_CTX_MISSING(ctx) || ctx->initialized == 0u || gline >= ctx->total_lines) {
        line_cache_unlock();
        return 0u;
    }
    uint32_t page = gline / LINES_PER_PAGE;
    uint32_t line = gline % LINES_PER_PAGE;
    uint32_t slot = line_cache_page_to_slot(page);
    const teleprompt_line_slot_t *s = &ctx->slot[slot];
    if (!line_cache_slot_loaded(slot, page) || line >= s->line_count) {
        line_cache_unlock();
        return 0u;
    }
    (void)audio_settings_copy_text(buf, &s->text[s->line_off[line]], size - 1u);
    buf[size - 1u] = '\0';
    line_cache_unlock();
    return 1u;
}

/* 0x592428 */
uint8_t teleprompt_line_cache_page_loaded(uint32_t page)
{
    teleprompt_line_ctx_t *ctx = LINE_CTX;
    uint8_t loaded = 0u;

    if (!line_cache_lock())
        return 0u;
    LINE_CTX_RELOAD(ctx);
    if (!LINE_CTX_MISSING(ctx) && ctx->initialized != 0u && page < ctx->total_pages)
        loaded = line_cache_slot_loaded(line_cache_page_to_slot(page), page);
    line_cache_unlock();
    return loaded;
}

/* 0x592490: move the view to top_gline and request the missing view and preload pages. */
void teleprompt_line_cache_set_focus(uint32_t top_gline)
{
    teleprompt_line_ctx_t *ctx = LINE_CTX;

    if (!line_cache_lock()) {
        TP_LOG(1u, fn_set_focus, G2_FW_SINCE(2, 3, 2, 14, 600u, 0x22fu), focus_lock_failed, 0x04000000u, focus_lock_failed_c);
        return;
    }
    LINE_CTX_RELOAD(ctx);
    if (LINE_CTX_MISSING(ctx) || ctx->initialized == 0u || ctx->total_pages == 0u) {
        line_cache_unlock();
        return;
    }
    if (top_gline >= ctx->total_lines)
        top_gline = ctx->total_lines - 1u;
    uint32_t now = osKernelGetTickCount();
    if (ctx->focus_set != 0u && ctx->top_gline == top_gline) {
        if (line_cache_preload_timer_ensure_created() == 0)
            (void)osTimerStart(g2_teleprompt_line_timer, PRELOAD_TIMER_TICKS);
        ctx->focus_tick = now;
        line_cache_unlock();
        return;
    }
    ctx->top_gline = top_gline;
    ctx->focus_set = 1u;
    ctx->focus_tick = now;

    uint32_t start, end, view_first, view_last;
    line_cache_ensure_range(&start, &end, &view_first, &view_last);
    TP_LOG(3u, fn_set_focus, G2_FW_SINCE(2, 3, 2, 14, 630u, 0x24du), focus_set, 0x0d400000u, focus_set_c, top_gline, view_first, view_last,
           start, end);

    uint32_t view_requests = 0u;
    for (uint32_t page = view_first; page <= view_last && page < ctx->total_pages; page++) {
        if (!line_cache_slot_loaded(line_cache_page_to_slot(page), page)) {
            (void)request_page_data_locked(page, 0u);
            view_requests++;
        }
    }
    uint32_t preload_requests = 0u;
    for (uint32_t page = start; page <= end; page++) {
        if (page < view_first || page > view_last) {
            if (!line_cache_slot_loaded(line_cache_page_to_slot(page), page)) {
                (void)request_page_data_locked(page, 0u);
                preload_requests++;
            }
        }
    }

    uint32_t first = 0u, last = 0u;
    uint8_t changed = line_cache_take_ready_range(&first, &last);
    if (line_cache_preload_timer_ensure_created() == 0 &&
        osTimerStart(g2_teleprompt_line_timer, PRELOAD_TIMER_TICKS) != 0)
        TP_LOG(2u, fn_set_focus, G2_FW_SINCE(2, 3, 2, 14, 657u, 0x268u), focus_timer_failed, 0x08000000u, focus_timer_failed_c);
    TP_LOG(3u, fn_set_focus, G2_FW_SINCE(2, 3, 2, 14, 660u, 0x26bu), focus_done, 0x0c800000u, focus_done_c, view_requests, preload_requests);
    line_cache_unlock();
    if (changed)
        ready_range_notify_app(first, last);
}

#endif
