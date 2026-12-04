/* v22714-e vs stock 2.2.7.14: teleprompt_line_view.c 0x59014c..0x590727 (page state 0x2006fb1c,
 * FSM ctrl 0x20109390, line buffer 0x20378efc). Page state and ctrl are randomised identically on
 * both sides and recorded after each call; LVGL and line-cache callees are stubs. */
#include "hrt.h"
#include "gen_mutants.h"
void hrt_install(void);
typedef uint32_t (*fn_t)(uint32_t, uint32_t, uint32_t, uint32_t, uint32_t);
extern char line_view_set_style_pad_all[], line_view_top_gline[], line_view_find[], line_view_alloc[], line_view_apply_highlight[],
    line_view_load[], teleprompt_line_view_create[], teleprompt_line_view_set_total[], teleprompt_line_view_rebalance[],
    teleprompt_line_view_on_page_loaded[], teleprompt_line_view_refresh_highlight[], teleprompt_line_view_is_near[];
#define NOP 12
static const uint32_t stock[NOP] = { 0x59014c, 0x59017e, 0x590198, 0x5901d4, 0x590200, 0x590282, 0x5902b0, 0x590454, 0x5904e8, 0x59068e, 0x5906d4, 0x590708 };
/* return kind: 0 none, 1 byte, 2 word */
static const uint8_t rk[NOP] = { 0, 2, 2, 2, 0, 0, 0, 0, 0, 0, 0, 1 };
#define UI 0x2006fb1cu
#define UIN 0x1a8u
#define CTRL 0x20109390u
static char gtext[40];
static uint32_t labels[40];
static uint32_t TL;
static void fill(void) {
    volatile uint32_t *u = (volatile uint32_t *)UI;
    volatile uint8_t *c = (volatile uint8_t *)CTRL;
    for (uint32_t k = 0; k < 6u; k++) u[k] = 0x20001000u + 0x40u * k;
    u[6] = (hrt_rand() & 7u) ? 0x20001200u : 0u;             /* content */
    u[7] = 0x20001240u;
    u[8] = (hrt_rand() & 7u) ? 0x20001280u : 0u;             /* line box */
    for (uint32_t k = 0; k < 0x3cu; k++) c[k] = (uint8_t)hrt_rand();
    c[4] = (hrt_rand() & 1u) ? 0u : (hrt_rand() & 1u) ? 1u : 2u;
    TL = (hrt_rand() & 15u) ? 1u + hrt_rand() % 300u : (hrt_rand() & 1u) ? 0u : hrt_rand() % 3u;
    *(volatile uint32_t *)(CTRL + 0x14u) = TL;
    *(volatile uint32_t *)(CTRL + 0x18u) = 400u + (hrt_rand() & 0xffu);
    *(volatile uint32_t *)(CTRL + 0x28u) = (hrt_rand() & 7u) ? 1u + hrt_rand() % 12u : 0u;
    c[0x2c] = (uint8_t)(hrt_rand() % 3u);
    *(volatile uint32_t *)(CTRL + 0x30u) = (hrt_rand() & 3u) ? hrt_rand() % (TL / 10u + 2u) : hrt_rand();
    *(volatile uint32_t *)(CTRL + 0x34u) = (hrt_rand() & 3u) ? hrt_rand() % 10u : hrt_rand() % 40u;
    *(volatile uint32_t *)(CTRL + 0x38u) = hrt_rand() % 60u;
    uint32_t top = TL ? hrt_rand() % (TL + 2u) : hrt_rand() % 4u;
    uint32_t dense = hrt_rand() & 3u;
    for (uint32_t i = 0; i < 32u; i++) {
        volatile uint32_t *e = (volatile uint32_t *)(UI + 0x24u + 12u * i);
        e[0] = 0x20002000u + 0x10u * i;
        uint32_t r = hrt_rand() & 7u;
        e[1] = r < 5u ? (top + hrt_rand() % 40u) - 15u : r == 5u ? hrt_rand() % (TL + 5u) : hrt_rand();
        ((volatile uint8_t *)e)[8] = (hrt_rand() % 4u) < dense + 1u ? 1u : 0u;
        ((volatile uint8_t *)e)[9] = (hrt_rand() & 1u) ? 1u : 0u;
        ((volatile uint8_t *)e)[10] = 0u; ((volatile uint8_t *)e)[11] = 0u;
    }
    u[0x1a4u / 4u] = (hrt_rand() & 3u) ? top : hrt_rand();
    *(volatile uint32_t *)0x20074f5cu = 0x0075c518u;
    for (uint32_t k = 0; k < 39u; k++) gtext[k] = (char)('a' + hrt_rand() % 26u);
    gtext[hrt_rand() % 39u] = 0; gtext[39] = 0;
}
static uint32_t hash(uint32_t base, uint32_t n) { const volatile uint8_t *c = (const volatile uint8_t *)base; uint32_t x = 2166136261u; for (uint32_t i = 0; i < n; i++) x = (x ^ c[i]) * 16777619u; return x; }
static void one(uint32_t id, uint32_t op, uint32_t fn, uint32_t side) {
    hrt_srand(id * 2654435761u + 0x2271eu + op); hrt_reset_script();
    hrt_set_default(0x43d0ce, hrt_rand() & 7u);
    fill();
    uint32_t y = (hrt_rand() & 7u) ? hrt_rand() % (28u * TL + 200u) : (uint32_t)-(int32_t)(hrt_rand() % 100u);
    hrt_set_default(0x44e7a8, y);
    hrt_set_default(0x592380, (hrt_rand() & 3u) ? 1u : 0u);
    hrt_set_default(0x49af48, (uint32_t)gtext);
    hrt_set_default(0x44a74c, hrt_rand() % 50u);
    hrt_set_default(0x44104c, 0x00a5a5a5u);
    hrt_set_default(0x43de82, (hrt_rand() & 7u) ? 0x20001300u : 0u);
    for (uint32_t k = 0; k < 40u; k++) labels[k] = 0x20003000u + 0x20u * k;
    hrt_script(0x49ab66, labels, 40u);
    uint32_t a[5] = { hrt_rand(), hrt_rand(), hrt_rand(), hrt_rand(), hrt_rand() };
    switch (op) {
    case 0: a[0] = 0x20001400u; a[1] = hrt_rand() & 0xffu; a[2] = (hrt_rand() & 1u) ? 0u : 0x40000u; break;
    case 11: { uint32_t top = *(volatile uint32_t *)(UI + 0x1a4u), d = hrt_rand() % 14u; a[0] = (hrt_rand() & 7u) ? ((hrt_rand() & 1u) ? top + d : top - d) : hrt_rand(); break; }
    case 2: a[0] = (hrt_rand() & 7u) ? *(volatile uint32_t *)(UI + 0x24u + 12u * (hrt_rand() & 31u) + 4u) + (hrt_rand() % 25u) - 12u : hrt_rand(); break;
    case 4: case 5: a[0] = UI + 0x24u + 12u * (hrt_rand() & 31u);
        if ((hrt_rand() & 1u) != 0u) *(volatile uint32_t *)(a[0] + 4u) = *(volatile uint32_t *)(CTRL + 0x30u) * 10u + *(volatile uint32_t *)(CTRL + 0x34u) + (hrt_rand() % 3u) - 1u;
        break;
    case 9: a[0] = (hrt_rand() & 7u) ? *(volatile uint32_t *)(UI + 0x24u + 12u * (hrt_rand() & 31u) + 4u) / 10u : hrt_rand() % 40u; break;
    default: break;
    }
    hrt_begin(id, side);
    uint32_t r = ((fn_t)fn)(a[0], a[1], a[2], a[3], a[4]);
    if (rk[op] == 1u) hrt_rec(r & 0xffu); else if (rk[op] == 2u) hrt_rec(r);
    hrt_rec(hash(UI, UIN));
    hrt_rec_mem((const void *)(UI + 0x1a4u), 4u);
    hrt_rec_mem((const void *)(UI + 0x20u), 4u);
    hrt_rec(hash(CTRL, 0x3cu));
    hrt_end();
}
void hrt_main(void) {
    hrt_init(); hrt_install();
    uint32_t cf[NOP] = { (uint32_t)line_view_set_style_pad_all, (uint32_t)line_view_top_gline, (uint32_t)line_view_find, (uint32_t)line_view_alloc,
        (uint32_t)line_view_apply_highlight, (uint32_t)line_view_load, (uint32_t)teleprompt_line_view_create, (uint32_t)teleprompt_line_view_set_total,
        (uint32_t)teleprompt_line_view_rebalance, (uint32_t)teleprompt_line_view_on_page_loaded, (uint32_t)teleprompt_line_view_refresh_highlight,
        (uint32_t)teleprompt_line_view_is_near };
    for (uint32_t op = 0; op < NOP; op++) {
        uint32_t n = (op == 8u || op == 4u) ? 200u : (op == 6u) ? 40u : 100u;
        for (uint32_t i = 0; i < n; i++) { uint32_t id = (op << 16) | i; one(id, op, stock[op] | 1u, 0); one(id, op, cf[op], 1); }
    }
    uint32_t mf[HRT_NMUT] = { (uint32_t)HRT_MUT_0, (uint32_t)HRT_MUT_1, (uint32_t)HRT_MUT_2, (uint32_t)HRT_MUT_3, (uint32_t)HRT_MUT_4 };
    uint32_t mop[HRT_NMUT] = { 4u, 8u, 7u, 11u, 9u };
    for (uint32_t m = 0; m < HRT_NMUT; m++) for (uint32_t i = 0; i < 60u; i++) { uint32_t id = 0x7F000000u | (m << 16) | i; one(id, mop[m], stock[mop[m]] | 1u, 0); one(id, mop[m], mf[m], 1); }
    hrt_done();
}
