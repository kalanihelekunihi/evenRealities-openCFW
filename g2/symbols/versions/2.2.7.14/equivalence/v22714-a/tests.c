/* v22714-a vs stock 2.2.7.14 (DIFFT_STOCK = the 2.2.7.14 app image, DIFFT_ADDRMAP = its 2.2.6.10->2.2.7.14 map):
 * task_deepsleep_disable_set 0x46DE36, task_deepsleep_disable_get 0x46DE96, am_freertos_sleep 0x46DE9C.
 * Stock literals checked: 0x46DEFC = 0x200758C3 (flag byte), 0x46DEE4 = 0x200704B4 (task-vote state). */
#include "hrt.h"
#include "gen_mutants.h"
void hrt_install(void);
typedef uint32_t (*fn_t)(uint32_t);
extern char task_deepsleep_disable_set[], task_deepsleep_disable_get[], am_freertos_sleep[];
#define NOP 3
static const uint32_t stock[NOP] = { 0x46de36 | 1, 0x46de96 | 1, 0x46de9c | 1 };
#define FLAG (*(volatile uint8_t *)0x200758c3u)
#define VOTE ((volatile uint8_t *)0x200704b4u)
static void one(uint32_t id, uint32_t op, uint32_t fn, uint32_t side) {
    hrt_srand(id * 2654435761u + 0x22714u + op); hrt_reset_script();
    hrt_set_default(0x43d0ce, hrt_rand() & 7u);
    uint32_t r = hrt_rand();
    FLAG = (r & 1u) ? (uint8_t)(hrt_rand() & 0xffu) : 0u;
    VOTE[0x104] = (uint8_t)((hrt_rand() & 3u) == 0u ? 0u : hrt_rand());
    *(volatile uint32_t *)(VOTE + 0x100) = (hrt_rand() & 1u) ? 0u : (hrt_rand() & 0xffu);
    uint32_t arg = (hrt_rand() & 3u) == 0u ? 0u : (hrt_rand() & 0xffu);
    hrt_begin(id, side);
    uint32_t r0 = ((fn_t)fn)(op == 0u ? arg : hrt_rand());
    if (op != 0u) hrt_rec(r0 & (op == 1u ? 0xffu : 0xffffffffu)); /* the setter is void: r0 is whatever its pop left */
    hrt_rec(FLAG);
    hrt_end();
}
void hrt_main(void) {
    hrt_init(); hrt_install();
    uint32_t cf[NOP] = { (uint32_t)task_deepsleep_disable_set, (uint32_t)task_deepsleep_disable_get, (uint32_t)am_freertos_sleep };
    for (uint32_t op = 0; op < NOP; op++)
        for (uint32_t i = 0; i < 120u; i++) { uint32_t id = (op << 16) | i; one(id, op, stock[op], 0); one(id, op, cf[op], 1); }
    uint32_t mf[3] = { (uint32_t)HRT_MUT_0, (uint32_t)HRT_MUT_1, (uint32_t)HRT_MUT_2 };
    uint32_t mop[3] = { 2u, 0u, 0u };
    for (uint32_t k = 0; k < 3u; k++) for (uint32_t i = 0; i < 40u; i++) { uint32_t id = 0x7F000000u | (k << 16) | i; one(id, mop[k], stock[mop[k]], 0); one(id, mop[k], mf[k], 1); }
    hrt_done();
}
