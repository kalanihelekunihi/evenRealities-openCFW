/* v22714-b vs stock 2.2.7.14: the BLE diagnostics unit 0x4b9938-0x4bb226 (59 functions), ble_diag_stats.c.
 * Stock literals checked (2.2.7.14 pools): 0x4ba720 = 0x200722d8 link table, 0x4ba724 = 0x20004190 session,
 * 0x4baae0 = 0x20073b44 role, 0x4bb1ac = 0x20073b74 gatt, 0x4bb198 = 0x20073ee8 sec, 0x4bac58 = 0x20074150 rssi,
 * 0x4bb1d0 = 0x20073878 stall, 0x4bb1f4 = 0x200746cc hci, 0x4bb1c4 = 0x200746dc buf, 0x4bac54 = 0x200746ec params,
 * 0x4bac60 = 0x200746fc watch, 0x4bb1e0 = 0x20075358, 0x4bb1bc = 0x200757ee, 0x4bb224 = 0x200758e9, 0x4bb1d4 = 0x200758ea.
 * Event ids, ROM tables 0x797d5a {1,2} and 0x797264 {1,10,50,190}, templates 0x76eccc/0x76ecec/0x76ed0c.
 * ring_wear_persist 0x475012 payloads are recorded by content (hook). Thread mode only: the IPSR != 0 paths of
 * 0x4ba968/0x4baae8 are not reachable here. */
#include "hrt.h"
#include "gen_mutants.h"
void hrt_install(void);
typedef uint32_t (*fn_t)(uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t);
#define X(n) extern char n[];
X(ble_diag_now) X(ble_diag_inc8) X(ble_diag_inc16) X(ble_diag_add16) X(ble_diag_inc32) X(ble_diag_role_of)
X(ble_diag_emit) X(ble_diag_emit_link) X(ble_diag_link_state) X(ble_diag_session_begin) X(ble_diag_session_mark)
X(ble_diag_session_report) X(ble_diag_hci_cmd_timeout) X(ble_diag_hci_recover) X(ble_diag_hci_error)
X(ble_diag_reset_begin) X(ble_diag_reset_report) X(ble_diag_session_end) X(ble_diag_radio_boot)
X(ble_diag_em9305_update) X(ble_diag_link_state_set) X(ble_diag_connect_start) X(ble_diag_link_open)
X(ble_diag_link_ready) X(ble_diag_count_fail) X(ble_diag_connect_fail_state) X(ble_diag_connect_fail)
X(ble_diag_close_class) X(ble_diag_link_close) X(ble_diag_conn_params_set) X(ble_diag_conn_params_get)
X(ble_diag_rssi_sample) X(ble_diag_link_event) X(ble_diag_watch_fire) X(ble_diag_watch_arm) X(ble_diag_watch_disarm)
X(ble_diag_sec_fail) X(ble_diag_sec_start) X(ble_diag_sec_mic_fail) X(ble_diag_sec_encrypted) X(ble_diag_bond_cleared)
X(ble_diag_bond_nvm_fail) X(ble_diag_bond_nvm_write) X(ble_diag_slave_event) X(ble_diag_gatt_disc_start)
X(ble_diag_gatt_disc_fail) X(ble_diag_gatt_cccd_write) X(ble_diag_gatt_rx) X(ble_diag_gatt_error)
X(ble_diag_ring_scan_start) X(ble_diag_ring_scan_stop) X(ble_diag_stall_pack) X(ble_diag_stall_tag)
X(ble_diag_stall_count) X(ble_diag_stall_begin) X(ble_diag_stall_end) X(ble_diag_buf_class) X(ble_diag_flush)
X(ble_diag_init)
#define NOP 59
static const uint32_t stock[NOP] = { 0x4b9938, 0x4b9940, 0x4b994e, 0x4b9960, 0x4b9976, 0x4b9986, 0x4b99a2, 0x4b99fc, 0x4b9a40, 0x4b9a52, 0x4b9a90, 0x4b9aba, 0x4b9b2a, 0x4b9b82, 0x4b9b8e, 0x4b9bf4, 0x4b9c52, 0x4b9c6a, 0x4b9ccc, 0x4b9cf2, 0x4b9d54, 0x4b9d74, 0x4b9db0, 0x4b9df0, 0x4b9ed0, 0x4b9f42, 0x4b9ffa, 0x4ba012, 0x4ba032, 0x4ba1b6, 0x4ba1ec, 0x4ba1fc, 0x4ba288, 0x4ba2c2, 0x4ba334, 0x4ba39a, 0x4ba3ec, 0x4ba494, 0x4ba4c0, 0x4ba534, 0x4ba57a, 0x4ba5a8, 0x4ba606, 0x4ba61e, 0x4ba642, 0x4ba66e, 0x4ba6e4, 0x4ba728, 0x4ba778, 0x4ba80a, 0x4ba840, 0x4ba900, 0x4ba910, 0x4ba91e, 0x4ba968, 0x4baae8, 0x4bac24, 0x4bac6c, 0x4bb172 };
/* argument kinds: b u8, h u16, w u32, s s8, p/q/r u8/u16/u32 pointer, e link entry, R role, S watch seq; ret v/b/w */
static const char *const kinds[NOP] = { "w", "pv", "qv", "qwv", "rv", "bw", "wbbbwwwwwwv", "wbbbwwwwv", "bb", "bww", "b",
    "bbv", "hv", "wv", "wv", "bv", "v", "v", "bwv", "wbwbv", "bbv", "bbv", "bv", "bv", "eRbv", "bbbhwbv", "bbbhwv", "bb",
    "bbbwv", "bhhhv", "bw", "bsv", "bbbbwv", "Sv", "bhhv", "bv", "bbbbv", "bv", "bbbv", "bbv", "bv", "wwbv", "v", "bbbbv",
    "bv", "bbhbbwv", "bhv", "bbv", "bbhhhv", "bv", "hhwbbbv", "bbhw", "bb", "bv", "bhbv", "bv", "bv", "wv", "v" };
static const uint32_t regions[][2] = { {0x200722d8u, 128u}, {0x20073878u, 64u}, {0x20073b44u, 96u}, {0x20073ee8u, 40u},
    {0x20074150u, 32u}, {0x20004190u, 20u}, {0x200746ccu, 64u}, {0x20075358u, 4u}, {0x200757eeu, 2u}, {0x200758e9u, 2u} };
#define NREG (sizeof regions / sizeof regions[0])
static uint32_t hook(uint32_t a, uint32_t *args, int *handled) {
    (void)handled;
    if (a == 0x475012u && args[1] <= 8u && args[2] >= 0x20000000u) hrt_rec_mem((const void *)args[2], args[1] * 4u);
    return 0;
}
static uint8_t rb(void) {
    static const uint8_t pick[] = { 0, 1, 2, 3, 4, 5, 8, 0x13, 0x3d, 0xff, 0xfe, 0x80 };
    uint32_t r = hrt_rand();
    return (r & 1u) ? pick[(r >> 1) % sizeof pick] : (uint8_t)(r >> 8);
}
static uint32_t rw(void) {
    uint32_t r = hrt_rand();
    switch (r & 7u) { case 0: return 0u; case 1: return 0xffffffffu; case 2: return 0xffffu; case 3: return r >> 20; default: return hrt_rand(); }
}
static uint16_t rh(void) {
    static const uint16_t pick[] = { 0, 1, 9, 10, 49, 50, 189, 190, 0xfffe, 0xffff };
    uint32_t r = hrt_rand();
    return (r & 1u) ? pick[(r >> 1) % 10u] : (uint16_t)(r >> 8);
}
static void seed_ram(void) {
    for (uint32_t k = 0; k < NREG; k++) {
        volatile uint8_t *p = (volatile uint8_t *)regions[k][0];
        for (uint32_t i = 0; i < regions[k][1]; i++) {
            uint32_t r = hrt_rand() & 7u;
            p[i] = r < 3u ? 0u : r == 3u ? 1u : r == 4u ? 0xffu : (uint8_t)hrt_rand();
        }
    }
    if (hrt_rand() & 1u) *(volatile uint16_t *)0x200757eeu = rh();
}
static void one(uint32_t id, uint32_t op, uint32_t fn, uint32_t side) {
    hrt_srand(id * 2654435761u + 0x22714bu + op); hrt_reset_script();
    hrt_set_default(0x47ea64u, 0u);
    uint32_t t[12]; for (uint32_t i = 0; i < 12u; i++) t[i] = rw();
    hrt_script(0x45520eu, t, 6u); hrt_script(0x455216u, t + 6, 6u);
    seed_ram();
    uint32_t a[10] = {0};
    const char *k = kinds[op];
    uint32_t n = 0;
    for (; k[n + 1] != 0; n++) {
        uint32_t v;
        switch (k[n]) {
        case 'b': v = rb(); break;
        case 'h': v = rh(); break;
        case 's': v = (uint32_t)(int32_t)(int8_t)rb(); break;
        case 'p': v = 0x200746ccu + (hrt_rand() % 48u); break;
        case 'q': v = 0x200746ccu + 2u * (hrt_rand() % 24u); break;
        case 'r': v = 0x200746ccu + 4u * (hrt_rand() % 12u); break;
        case 'e': v = 0x200722d8u + 32u * (hrt_rand() & 3u); break;
        case 'R': v = (uint32_t)((int32_t)(hrt_rand() % 3u) - 1); break;
        case 'S': v = (hrt_rand() & 1u) ? *(volatile uint32_t *)0x20074704u : rw(); break;
        default: v = rw(); break;
        }
        a[n] = v;
    }
    char rk = k[n];
    hrt_begin(id, side);
    uint32_t r = ((fn_t)fn)(a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7], a[8], a[9]);
    if (rk == 'b') hrt_rec(r & 0xffu); else if (rk == 'w') hrt_rec(r);
    for (uint32_t i = 0; i < NREG; i++) hrt_rec_mem((const void *)regions[i][0], regions[i][1]);
    hrt_end();
}
void hrt_main(void) {
    hrt_init(); hrt_install(); hrt_set_hook(hook);
    const uint32_t cf[NOP] = { (uint32_t)ble_diag_now, (uint32_t)ble_diag_inc8, (uint32_t)ble_diag_inc16, (uint32_t)ble_diag_add16, (uint32_t)ble_diag_inc32, (uint32_t)ble_diag_role_of, (uint32_t)ble_diag_emit, (uint32_t)ble_diag_emit_link, (uint32_t)ble_diag_link_state, (uint32_t)ble_diag_session_begin, (uint32_t)ble_diag_session_mark, (uint32_t)ble_diag_session_report, (uint32_t)ble_diag_hci_cmd_timeout, (uint32_t)ble_diag_hci_recover, (uint32_t)ble_diag_hci_error, (uint32_t)ble_diag_reset_begin, (uint32_t)ble_diag_reset_report, (uint32_t)ble_diag_session_end, (uint32_t)ble_diag_radio_boot, (uint32_t)ble_diag_em9305_update, (uint32_t)ble_diag_link_state_set, (uint32_t)ble_diag_connect_start, (uint32_t)ble_diag_link_open, (uint32_t)ble_diag_link_ready, (uint32_t)ble_diag_count_fail, (uint32_t)ble_diag_connect_fail_state, (uint32_t)ble_diag_connect_fail, (uint32_t)ble_diag_close_class, (uint32_t)ble_diag_link_close, (uint32_t)ble_diag_conn_params_set, (uint32_t)ble_diag_conn_params_get, (uint32_t)ble_diag_rssi_sample, (uint32_t)ble_diag_link_event, (uint32_t)ble_diag_watch_fire, (uint32_t)ble_diag_watch_arm, (uint32_t)ble_diag_watch_disarm, (uint32_t)ble_diag_sec_fail, (uint32_t)ble_diag_sec_start, (uint32_t)ble_diag_sec_mic_fail, (uint32_t)ble_diag_sec_encrypted, (uint32_t)ble_diag_bond_cleared, (uint32_t)ble_diag_bond_nvm_fail, (uint32_t)ble_diag_bond_nvm_write, (uint32_t)ble_diag_slave_event, (uint32_t)ble_diag_gatt_disc_start, (uint32_t)ble_diag_gatt_disc_fail, (uint32_t)ble_diag_gatt_cccd_write, (uint32_t)ble_diag_gatt_rx, (uint32_t)ble_diag_gatt_error, (uint32_t)ble_diag_ring_scan_start, (uint32_t)ble_diag_ring_scan_stop, (uint32_t)ble_diag_stall_pack, (uint32_t)ble_diag_stall_tag, (uint32_t)ble_diag_stall_count, (uint32_t)ble_diag_stall_begin, (uint32_t)ble_diag_stall_end, (uint32_t)ble_diag_buf_class, (uint32_t)ble_diag_flush, (uint32_t)ble_diag_init };
    for (uint32_t op = 0; op < NOP; op++)
        for (uint32_t i = 0; i < 60u; i++) { uint32_t id = (op << 16) | i; one(id, op, stock[op] | 1u, 0); one(id, op, cf[op], 1); }
    uint32_t mf[6] = { (uint32_t)HRT_MUT_0, (uint32_t)HRT_MUT_1, (uint32_t)HRT_MUT_2, (uint32_t)HRT_MUT_3, (uint32_t)HRT_MUT_4, (uint32_t)HRT_MUT_5 };
    uint32_t mop[6] = { 5u, 27u, 28u, 57u, 54u, 25u };
    for (uint32_t m = 0; m < 6u; m++) for (uint32_t i = 0; i < 40u; i++) { uint32_t id = 0x7F000000u | (m << 16) | i; one(id, mop[m], stock[mop[m]] | 1u, 0); one(id, mop[m], mf[m], 1); }
    hrt_done();
}
