/* v22714-d vs stock 2.2.7.14: teleprompt_line_cache.c 0x59123c..0x5926dc (ctx 0x2010a328, mutex 0x20075304,
 * timer 0x20075308). State is randomised identically on both sides; the whole ctx is recorded as a hash
 * plus its 0x2c-byte header, so any differing byte splits the runs. */
#include "hrt.h"
#include "gen_mutants.h"
void hrt_install(void);
typedef uint32_t (*fn_t)(uint32_t, uint32_t, uint32_t, uint32_t, uint32_t);
extern char line_cache_slot_loaded[], line_cache_ensure_range[], request_page_data_locked[], teleprompt_request_page_data[],
    line_cache_range_ready[], line_cache_take_ready_range[], ready_range_notify_app[], line_cache_loading_timed_out[],
    line_cache_find_requestable[], line_cache_find_next_request[], line_cache_preload_timer_callback[], line_cache_preload_timer_stop[],
    teleprompt_line_cache_init[], teleprompt_line_cache_deinit[], teleprompt_line_cache_on_page_data[], teleprompt_line_cache_get_line[],
    teleprompt_line_cache_page_loaded[], teleprompt_line_cache_set_focus[], line_cache_lock[], line_cache_unlock[],
    line_cache_preload_timer_ensure_created[], line_cache_page_to_slot[];
#define NOP 22
static const uint32_t stock[NOP] = { 0x59137a, 0x5913a4, 0x59140a, 0x59175a, 0x59181a, 0x59184e, 0x5918ba, 0x59191a, 0x591966, 0x5919cc, 0x591a08, 0x591b7e, 0x591ba4, 0x591d8c, 0x591f98, 0x592380, 0x592428, 0x592490, 0x59123c, 0x5912a4, 0x5912b8, 0x59136e };
/* return kind: 0 none, 1 byte, 2 word */
static const uint8_t rk[NOP] = { 1, 0, 2, 2, 1, 1, 0, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 0, 1, 0, 2, 2 };
#define CTX 0x2010a328u
#define CTXN 0x52fcu
static uint32_t outw[8];
static uint8_t pd[0x40c];
static char lbuf[72];
static uint32_t T;
static uint32_t pg(uint32_t tp) { uint32_t r = hrt_rand() & 15u; return r < 11u ? (tp ? hrt_rand() % tp : 0u) : r < 14u ? tp + (hrt_rand() & 3u) : hrt_rand(); }
static void fill(uint32_t op) {
    volatile uint8_t *c = (volatile uint8_t *)CTX;
    volatile uint32_t *h = (volatile uint32_t *)(CTX + 0x52d0u);
    uint32_t tp = (hrt_rand() & 7u) ? 1u + hrt_rand() % 30u : (hrt_rand() & 1u) ? 0u : hrt_rand() % 300u;
    uint32_t tl = (hrt_rand() & 7u) ? tp * 10u - (hrt_rand() % 10u) : hrt_rand() % 400u;
    h[0] = tp; h[1] = tl; h[2] = (hrt_rand() & 7u) ? 1u + hrt_rand() % 24u : hrt_rand() % 3u;
    h[3] = (hrt_rand() & 3u) ? (tl ? hrt_rand() % (tl + 2u) : 0u) : hrt_rand();
    h[4] = hrt_rand() % (tl + 20u); h[5] = h[4] + hrt_rand() % 40u; h[6] = T - (hrt_rand() & 0xfffu);
    h[7] = (hrt_rand() & 1u) ? 0u : (hrt_rand() & 1u) ? 1u : hrt_rand();
    uint32_t vs = h[3] / 10u;
    h[8] = (hrt_rand() & 1u) ? (vs > 5u ? vs - 5u : 0u) : hrt_rand() % 30u; h[9] = (hrt_rand() & 1u) ? h[8] + 10u : hrt_rand() % 30u;
    c[0x52f8] = (hrt_rand() & 1u) ? 0u : (hrt_rand() & 3u) ? 1u : (uint8_t)hrt_rand();
    c[0x52f9] = (hrt_rand() & 7u) ? 1u : (hrt_rand() & 1u) ? 0u : (uint8_t)hrt_rand();
    c[0x52fa] = (hrt_rand() & 1u) ? 1u : 0u; c[0x52fb] = 0;
    uint32_t loaded = hrt_rand() & 7u;
    for (uint32_t s = 0; s < 20u; s++) {
        volatile uint8_t *e = c + s * 0x424u;
        uint32_t r = hrt_rand() & 7u;
        *(volatile uint32_t *)e = r < 5u ? s + 20u * (hrt_rand() % 2u) : r == 5u ? s + 20u * (hrt_rand() & 3u) : hrt_rand() & 0xffu;
        uint32_t st = hrt_rand() % (loaded + 2u); e[4] = st > 2u ? 2u : (hrt_rand() & 31u) ? (uint8_t)st : (uint8_t)hrt_rand();
        e[5] = (hrt_rand() & 15u) ? (uint8_t)(hrt_rand() % 11u) : (uint8_t)hrt_rand();
        for (uint32_t k = 0; k < 10u; k++) *(volatile uint16_t *)(e + 6u + 2u * k) = (uint16_t)((hrt_rand() & 7u) ? (k * 12u + (hrt_rand() & 7u)) : (hrt_rand() & 0x7ffu));
        uint32_t q = hrt_rand() & 3u;
        *(volatile uint32_t *)(e + 0x1cu) = q == 0u ? 0u : q == 1u ? T - (hrt_rand() % 600u) : q == 2u ? T - 4990u - (hrt_rand() % 20u) : T - (hrt_rand() & 0xffffu);
        for (uint32_t k = 0; k < 0x404u; k++) e[0x20u + k] = (k < 160u) ? (uint8_t)((hrt_rand() & 7u) ? 'a' + (hrt_rand() % 26u) : (hrt_rand() & 1u) ? 0u : '\n') : 0u;
    }
    *(volatile uint32_t *)0x20075304u = (hrt_rand() & 3u) ? 0x20001000u : 0u;
    *(volatile uint32_t *)0x20075308u = (hrt_rand() & 3u) ? 0x20001100u : 0u;
    (void)op;
}
static uint32_t ctxhash(void) { const volatile uint8_t *c = (const volatile uint8_t *)CTX; uint32_t x = 2166136261u; for (uint32_t i = 0; i < CTXN; i++) x = (x ^ c[i]) * 16777619u; return x; }
static void one(uint32_t id, uint32_t op, uint32_t fn, uint32_t side) {
    hrt_srand(id * 2654435761u + 0x22714du + op); hrt_reset_script();
    T = 20000u + (hrt_rand() & 0xfffffu);
    hrt_set_default(0x43d0ce, hrt_rand() & 7u);
    hrt_set_default(0x4493dc, (hrt_rand() & 7u) ? T : T + 4000u + (hrt_rand() % 2000u));
    hrt_set_default(0x449ac6, (hrt_rand() & 7u) ? 0u : 0xfffffffeu);
    hrt_set_default(0x4497a8, (hrt_rand() & 3u) ? 0u : 0xfffffffdu);
    hrt_set_default(0x4496c0, (hrt_rand() & 3u) ? 0x20001200u : 0u);
    hrt_set_default(0x449a2c, (hrt_rand() & 3u) ? 0x20001300u : 0u);
    hrt_set_default(0x45a878, (hrt_rand() & 7u) ? 1u : hrt_rand() & 3u);
    fill(op);
    uint32_t tp = *(volatile uint32_t *)(CTX + 0x52d0u);
    for (uint32_t k = 0; k < 8u; k++) outw[k] = 0x11110000u + k;
    uint32_t a[5] = { hrt_rand(), hrt_rand(), hrt_rand(), hrt_rand(), hrt_rand() };
    switch (op) {
    case 0: case 7: a[0] = (hrt_rand() & 7u) ? hrt_rand() % 20u : 19u; a[1] = pg(tp) % 64u; a[2] = T - (hrt_rand() % 10000u); break;
    case 1: a[0] = (uint32_t)&outw[0]; a[1] = (uint32_t)&outw[1]; a[2] = (uint32_t)&outw[2]; a[3] = (uint32_t)&outw[3]; break;
    case 2: case 3: case 16: case 21: a[0] = pg(tp); a[1] = (hrt_rand() & 1u) ? (hrt_rand() & 1u) : (hrt_rand() & 0xffu); break;
    case 5: a[0] = (uint32_t)&outw[0]; a[1] = (uint32_t)&outw[1]; break;
    case 6: a[0] = hrt_rand() % 40u; a[1] = hrt_rand() % 40u; break;
    case 8: a[0] = hrt_rand() % (tp + 3u); a[1] = a[0] + hrt_rand() % 12u - 2u; a[2] = T - (hrt_rand() % 8000u); a[3] = (uint32_t)&outw[0]; break;
    case 9: a[0] = (uint32_t)&outw[0]; break;
    case 12: { uint32_t r = hrt_rand() & 7u; a[0] = r == 0u ? 0u : 1u + hrt_rand() % 40u; a[1] = r == 1u ? 0u : hrt_rand() % 400u; a[2] = r == 2u ? 0u : hrt_rand() % 30u; a[3] = hrt_rand() % 400u; a[4] = a[3] + hrt_rand() % 60u; break; }
    case 14: {
        uint32_t r = hrt_rand() & 15u;
        *(uint32_t *)&pd[0] = pg(tp); *(uint32_t *)&pd[4] = (hrt_rand() & 3u) ? hrt_rand() % 12u : hrt_rand();
        uint32_t n = (hrt_rand() & 7u) ? hrt_rand() % 200u : (hrt_rand() & 1u) ? 0x3f0u + hrt_rand() % 0x20u : hrt_rand() & 0xffffu;
        *(uint16_t *)&pd[8] = (uint16_t)n;
        for (uint32_t k = 10; k < 0x40cu; k++) pd[k] = (uint8_t)((hrt_rand() % 9u) ? 'A' + (hrt_rand() % 26u) : '\n');
        a[0] = r == 0u ? 0u : (uint32_t)pd; break; }
    case 15: a[0] = (hrt_rand() & 3u) ? hrt_rand() % (tp * 10u + 5u) : hrt_rand(); a[1] = (hrt_rand() & 15u) ? (uint32_t)lbuf : 0u;
        a[2] = (hrt_rand() & 15u) ? 1u + hrt_rand() % 64u : 0u; for (uint32_t k = 0; k < 72u; k++) lbuf[k] = 0x5a; break;
    case 17: a[0] = (hrt_rand() & 3u) ? hrt_rand() % (tp * 10u + 5u) : (hrt_rand() & 1u) ? *(volatile uint32_t *)(CTX + 0x52dcu) : hrt_rand(); break;
    default: break;
    }
    hrt_begin(id, side);
    uint32_t r = ((fn_t)fn)(a[0], a[1], a[2], a[3], a[4]);
    if (rk[op] == 1u) hrt_rec(r & 0xffu); else if (rk[op] == 2u) hrt_rec(r);
    hrt_rec(ctxhash());
    hrt_rec_mem((const void *)(CTX + 0x52d0u), 0x2cu);
    hrt_rec_mem((const void *)0x20075304u, 8u);
    hrt_rec_mem(outw, 32u);
    if (op == 15u) hrt_rec_mem(lbuf, 72u);
    hrt_end();
}
void hrt_main(void) {
    hrt_init(); hrt_install();
    uint32_t cf[NOP] = { (uint32_t)line_cache_slot_loaded, (uint32_t)line_cache_ensure_range, (uint32_t)request_page_data_locked, (uint32_t)teleprompt_request_page_data, (uint32_t)line_cache_range_ready, (uint32_t)line_cache_take_ready_range, (uint32_t)ready_range_notify_app, (uint32_t)line_cache_loading_timed_out, (uint32_t)line_cache_find_requestable, (uint32_t)line_cache_find_next_request, (uint32_t)line_cache_preload_timer_callback, (uint32_t)line_cache_preload_timer_stop, (uint32_t)teleprompt_line_cache_init, (uint32_t)teleprompt_line_cache_deinit, (uint32_t)teleprompt_line_cache_on_page_data, (uint32_t)teleprompt_line_cache_get_line, (uint32_t)teleprompt_line_cache_page_loaded, (uint32_t)teleprompt_line_cache_set_focus, (uint32_t)line_cache_lock, (uint32_t)line_cache_unlock, (uint32_t)line_cache_preload_timer_ensure_created, (uint32_t)line_cache_page_to_slot };
    for (uint32_t op = 0; op < NOP; op++) {
        uint32_t n = (op == 14u || op == 17u || op == 10u || op == 2u) ? 160u : 80u;
        for (uint32_t i = 0; i < n; i++) { uint32_t id = (op << 16) | i; one(id, op, stock[op] | 1u, 0); one(id, op, cf[op], 1); }
    }
    uint32_t mf[HRT_NMUT] = { (uint32_t)HRT_MUT_0, (uint32_t)HRT_MUT_1, (uint32_t)HRT_MUT_2, (uint32_t)HRT_MUT_3, (uint32_t)HRT_MUT_4 };
    uint32_t mop[HRT_NMUT] = { 14u, 17u, 1u, 15u, 10u };
    for (uint32_t m = 0; m < HRT_NMUT; m++) for (uint32_t i = 0; i < 60u; i++) { uint32_t id = 0x7F000000u | (m << 16) | i; one(id, mop[m], stock[mop[m]] | 1u, 0); one(id, mop[m], mf[m], 1); }
    hrt_done();
}
