/* v22714-c vs stock 2.2.7.14: ring_persist_flush_request 0x475070 (pool 0x4752c4 = 0x200758eb initialized,
 * 0x4752d0 = 0x200758f0 wake_pending, 0x4752d4 = 0x200758ef wake_blocked) and the app_ble.c MIC-failure helpers
 * 0x4bb228 / 0x4bb252 (_micFailSlot, slots 0x20074010 from pool 0x4bb498, log line 0x9f) / 0x4bb314 / 0x4bb32a. */
#include "hrt.h"
#include "gen_mutants.h"
void hrt_install(void);
typedef uint32_t (*fn_t)(uint32_t, uint32_t);
extern char ring_persist_flush_request[], ble_comm_mic_fail_class[], ble_comm_mic_fail_slot[], ble_comm_mic_fail_release[], ble_comm_link_of_conn[];
#define NOP 5
static const uint32_t stock[NOP] = { 0x475070, 0x4bb228, 0x4bb252, 0x4bb314, 0x4bb32a };
static const uint32_t dbs[6] = { 0u, 0x20012340u, 0x20012388u, 0x200123d0u, 0x20012418u, 0x20012460u };
static uint8_t rb(void) { static const uint8_t p[] = { 0, 1, 0x0c, 0x23, 0x2a, 0x3b, 0x3d, 0x13, 0xff }; uint32_t r = hrt_rand(); return (r & 1u) ? p[(r >> 1) % 9u] : (uint8_t)(r >> 8); }
static void one(uint32_t id, uint32_t op, uint32_t fn, uint32_t side) {
    hrt_srand(id * 2654435761u + 0x22714cu + op); hrt_reset_script();
    hrt_set_default(0x47ea64u, 0u);
    hrt_set_default(0x43d0ce, hrt_rand() & 7u);
    { uint32_t v[2] = { (hrt_rand() & 1u) ? 1u : (hrt_rand() & 3u) ? 0u : (hrt_rand() & 0xffu), 0u }; hrt_script(0x4b9884u, v, 1u); }
    volatile uint8_t *f = (volatile uint8_t *)0x200758ebu;
    for (uint32_t i = 0; i < 6u; i++) { uint32_t r = hrt_rand() & 3u; f[i] = r == 0u ? 0u : r == 1u ? 1u : (uint8_t)hrt_rand(); }
    volatile uint32_t *s = (volatile uint32_t *)0x20074010u;
    for (uint32_t i = 0; i < 4u; i++) { s[2u * i] = dbs[hrt_rand() % 6u]; s[2u * i + 1u] = (hrt_rand() & 1u) ? (hrt_rand() & 3u) : hrt_rand(); }
    uint32_t a0 = op == 1u || op == 4u ? rb() : (hrt_rand() & 7u) ? dbs[hrt_rand() % 6u] : hrt_rand();
    uint32_t a1 = (hrt_rand() & 1u) ? 0u : (hrt_rand() & 3u) ? 1u : (hrt_rand() & 0xffu);
    hrt_begin(id, side);
    uint32_t r = ((fn_t)fn)(a0, a1);
    if (op == 1u || op == 4u) hrt_rec(r & 0xffu); else if (op == 2u) hrt_rec(r);
    hrt_rec_mem((const void *)0x200758ebu, 6u);
    hrt_rec_mem((const void *)0x20074010u, 32u);
    hrt_end();
}
void hrt_main(void) {
    hrt_init(); hrt_install();
    uint32_t cf[NOP] = { (uint32_t)ring_persist_flush_request, (uint32_t)ble_comm_mic_fail_class, (uint32_t)ble_comm_mic_fail_slot, (uint32_t)ble_comm_mic_fail_release, (uint32_t)ble_comm_link_of_conn };
    for (uint32_t op = 0; op < NOP; op++)
        for (uint32_t i = 0; i < 150u; i++) { uint32_t id = (op << 16) | i; one(id, op, stock[op] | 1u, 0); one(id, op, cf[op], 1); }
    uint32_t mf[5] = { (uint32_t)HRT_MUT_0, (uint32_t)HRT_MUT_1, (uint32_t)HRT_MUT_2, (uint32_t)HRT_MUT_3, (uint32_t)HRT_MUT_4 };
    uint32_t mop[5] = { 1u, 2u, 0u, 4u, 3u };
    for (uint32_t m = 0; m < 5u; m++) for (uint32_t i = 0; i < 60u; i++) { uint32_t id = 0x7F000000u | (m << 16) | i; one(id, mop[m], stock[mop[m]] | 1u, 0); one(id, mop[m], mf[m], 1); }
    hrt_done();
}
