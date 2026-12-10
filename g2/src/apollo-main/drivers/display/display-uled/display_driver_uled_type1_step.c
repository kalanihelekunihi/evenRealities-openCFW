/* Apollo S200 Hongshi configure sequence at 0x5bbff2. */
#include <stdint.h>
#include "g2_fw_version.h"
/* Stock-RAM literals rewritten to named objects (sim-test wave 2026-10-26,
 * .waves/sim-fix/apply.py): g2ref_X is the linker symbol X. */
#include <stdint.h>
extern unsigned char g2ref_display_driver_ratio_cells_20003994[] __asm__("display_driver_ratio_cells_20003994");
extern unsigned char g2ref_g2_stock_ram_20074518[] __asm__("g2_stock_ram_20074518");

extern uint32_t display_driver_uled_type0_context_46bfe8(void);
extern void display_driver_uled_type0_context_snapshot_46c410(
    uint32_t, uint32_t *, uint32_t *);
extern uint32_t display_driver_uled_type1_write_register_5bbdf0(
    uint32_t, uint32_t, uint32_t);
extern uint32_t display_driver_uled_type1_read_bank_5bbe80(
    uint32_t, uint32_t);
extern void audio_ble_hci_boot_delay_491102(uint32_t);
extern void display_driver_uled_delay_449376(uint32_t);
extern void audio_ble_hci_radio_reset_4910f4(uint32_t);
extern uint32_t g2_flashdb_candidate_flags(void);
extern void g2_flashdb_candidate_log(uint32_t, const char *, const char *,
                                      const char *, uint32_t, const char *, ...);
extern uint32_t audio_log_simple(uint32_t, const char *, const char *, ...);
#if G2_FW_AT_LEAST(2, 3, 0, 24)
extern void audio_uart_ring_wear_persist_48eb32(uint32_t key, uint32_t length, const void *payload); /* 2.3.0.24 ring_wear_persist 0x47ddde */
/* 2.3.0.24: driver failures emit tracepoint 0x20305 with five words copied from a ROM template
 * {kind, value, expected, 0 or status, site} (sites 1..11 in drv_mspi_a6ng.c). */
static void a6ng_trace(uint32_t w0, uint32_t w1, uint32_t w2, uint32_t w3, uint32_t w4) {
    const uint32_t trace[5] = { w0, w1, w2, w3, w4 };
    audio_uart_ring_wear_persist_48eb32(0x20305u, 5u, trace);
}
#endif
extern uint32_t display_driver_uled_type1_frame_start_5bcb28(void);
#if G2_FW_AT_LEAST(2, 3, 0, 24)
extern uint32_t display_driver_uled_type1_set_brightness_5bc6ae(int32_t);
#else
extern uint32_t display_driver_uled_type1_set_brightness_5bc6ae(
    uint32_t, uint32_t, uint32_t);
#endif
extern uint32_t display_driver_uled_type1_set_offset_5bc4c0(uint32_t,
                                                                uint32_t);

static const uint8_t hongshi_register_sequence[51] = {
    0x00,0xbe,0x84,0xff,0x06, 0x01,0x7e,0x02,0xff,0x06,
    0x01,0xa5,0x40,0xff,0x06, 0x00,0xf1,0x3f,0xff,0x64,
    0x00,0xe2,0xff,0xff,0x64, 0x00,0xf7,0xfc,0xff,0x64,
    0x00,0x78,0x0a,0xff,0x64, 0x00,0x7c,0x12,0xff,0x64,
    0x00,0xb7,0x80,0xff,0x64, 0x00,0xb0,0x80,0xff,0x64,
    0x63 /* source byte immediately after the native 50-byte table */
};

static void log_bank(uint32_t value, uint32_t line, uint32_t detail,
                     uint32_t short_detail, uint32_t level,
                     uint32_t compact_level) {
    if (g2_flashdb_candidate_flags() & 2u)
        g2_flashdb_candidate_log(level,
            "driver.a6n-g" /* stock 0x785c80 */,
            G2_STOCK_ROOT "\\driver\\uled\\hongshi_a6ng\\drv_mspi_a6ng.c" /* stock 0x6ecca8 */,
            "am_devices_mspi_hongshi_configure" /* stock 0x753b58 */,line,
            (const char *)(uintptr_t)detail,value);
    if ((g2_flashdb_candidate_flags() & 1u) ||
        (g2_flashdb_candidate_flags() & 4u))
        (void)audio_log_simple(compact_level,
            (const char *)(uintptr_t)short_detail,
            (const char *)(uintptr_t)short_detail,value);
}

static void read_and_log(uint32_t address, uint32_t mode, uint32_t line,
                         uint32_t detail, uint32_t short_detail,
                         uint32_t mismatch_line,
                         uint32_t mismatch_detail,
                         uint32_t mismatch_short_detail,
                         uint32_t expected) {
    const uint32_t value = display_driver_uled_type1_read_bank_5bbe80(
        address,mode) & 0xffu;
    log_bank(value,line,detail,short_detail,
             address == 0xf0u ? 3u : 4u,
             address == 0xf0u ? 0x0c400000u : 0x10400000u);
    if (mismatch_line != 0u && value != expected) {
        log_bank(value,mismatch_line,mismatch_detail,mismatch_short_detail,
                 1u,0x04400000u);
#if G2_FW_AT_LEAST(2, 3, 0, 24)
        /* ROM 0x7b6410 / 0x7b6424 / 0x7b6438: sites 5, 6, 7 for reg 00, F1, bank-1 7E. */
        a6ng_trace(6u,value,expected,0u,address == 0u ? 5u : (address == 0xf1u ? 6u : 7u));
#endif
    }
}

/* 2.3.0.24 stock am_devices_mspi_hongshi_configure 0x5d9100. */
uint32_t display_driver_uled_type1_step_5bbff2(void) {
    uint32_t luminance = 0, current = 0;
    display_driver_uled_type0_context_snapshot_46c410(
        display_driver_uled_type0_context_46bfe8(),
        &luminance,&current);
    (void)display_driver_uled_type1_write_register_5bbdf0(0x55u,0u,1u);
    uint32_t offset = 0;
    while (offset < 50u) {
        const uint8_t *const p = hongshi_register_sequence + offset;
        (void)display_driver_uled_type1_write_register_5bbdf0(
            p[1],p[2],p[0] != 0u);
        offset += 3u;
        if (hongshi_register_sequence[offset] == 0xffu) {
            audio_ble_hci_boot_delay_491102(hongshi_register_sequence[offset+1]);
            offset += 2u;
        }
        if (hongshi_register_sequence[offset] == 0xeeu) {
            display_driver_uled_delay_449376(hongshi_register_sequence[offset+1]);
            offset += 2u;
        }
    }
    audio_ble_hci_boot_delay_491102(100u);
    (void)display_driver_uled_type1_write_register_5bbdf0(0xf0u,0x28u,0u);
    audio_ble_hci_boot_delay_491102(100u);
    read_and_log(0xf0u,0u,G2_FW_SINCE(2, 3, 0, 24, 485u, 0x1aau),(uint32_t)(uintptr_t)"bank0 0xF0 : %02X \r\n" /* stock 0x776c4c */,(uint32_t)(uintptr_t)"[driver.a6n-g]bank0 0xF0 : %02X \r\n" /* stock 0x753b7c */,0u,0u,0u,0u);
    audio_ble_hci_boot_delay_491102(100u);
    read_and_log(0xbeu,0u,G2_FW_SINCE(2, 3, 0, 24, 490u, 0x1afu),(uint32_t)(uintptr_t)"bank0 0xBE : %02X \r\n" /* stock 0x776c64 */,(uint32_t)(uintptr_t)"[driver.a6n-g]bank0 0xBE : %02X \r\n" /* stock 0x753ba0 */,0u,0u,0u,0u);
    audio_ble_hci_boot_delay_491102(100u);
    read_and_log(0u,0u,G2_FW_SINCE(2, 3, 0, 24, 494u, 0x1b3u),(uint32_t)(uintptr_t)"bank0 reg[00] : %02X \r\n" /* stock 0x776c7c */,(uint32_t)(uintptr_t)"[driver.a6n-g]bank0 reg[00] : %02X \r\n" /* stock 0x749614 */,
                 G2_FW_SINCE(2, 3, 0, 24, 497u, 0x1b6u),(uint32_t)(uintptr_t)"Error - Failed to read bank0 reg[00], Erro number = %d\r\n" /* stock 0x714698 */,(uint32_t)(uintptr_t)"[driver.a6n-g]Error - Failed to read bank0 reg[00], Erro number = %d\r\n" /* stock 0x6f9e24 */,0x36u);
    audio_ble_hci_boot_delay_491102(100u);
    read_and_log(0xf1u,0u,G2_FW_SINCE(2, 3, 0, 24, 503u, 0x1bbu),(uint32_t)(uintptr_t)"bank0 reg[F1] : %02X \r\n" /* stock 0x776c94 */,(uint32_t)(uintptr_t)"[driver.a6n-g]bank0 reg[F1] : %02X \r\n" /* stock 0x74963c */,
                 G2_FW_SINCE(2, 3, 0, 24, 506u, 0x1beu),(uint32_t)(uintptr_t)"Error - Failed to read bank0 reg[F1], Erro number = %d\r\n" /* stock 0x7146d4 */,(uint32_t)(uintptr_t)"[driver.a6n-g]Error - Failed to read bank0 reg[F1], Erro number = %d\r\n" /* stock 0x6f9e6c */,0x3fu);
    audio_ble_hci_boot_delay_491102(100u);
    read_and_log(0x7eu,1u,G2_FW_SINCE(2, 3, 0, 24, 512u, 0x1c3u),(uint32_t)(uintptr_t)"bank1 reg[7E] : %02X \r\n" /* stock 0x776cac */,(uint32_t)(uintptr_t)"[driver.a6n-g]bank1 reg[7E] : %02X \r\n" /* stock 0x749664 */,
                 G2_FW_SINCE(2, 3, 0, 24, 515u, 0x1c6u),(uint32_t)(uintptr_t)"Error - Failed to read bank1 reg[7E], Erro number = %d\r\n" /* stock 0x714710 */,(uint32_t)(uintptr_t)"[driver.a6n-g]Error - Failed to read bank1 reg[7E], Erro number = %d\r\n" /* stock 0x6f9eb4 */,2u);
    audio_ble_hci_boot_delay_491102(100u);
    read_and_log(0xa5u,1u,G2_FW_SINCE(2, 3, 0, 24, 522u, 0x1ccu),(uint32_t)(uintptr_t)"bank1 reg[A5] : %02X \r\n" /* stock 0x776cc4 */,(uint32_t)(uintptr_t)"[driver.a6n-g]bank1 reg[A5] : %02X \r\n" /* stock 0x74968c */,0u,0u,0u,0u);
    audio_ble_hci_boot_delay_491102(100u);
    read_and_log(0xe2u,0u,G2_FW_SINCE(2, 3, 0, 24, 527u, 0x1d1u),(uint32_t)(uintptr_t)"==bank0 reg[0xE2] bringtness: %02X \r\n" /* stock 0x7496b4 */,(uint32_t)(uintptr_t)"[driver.a6n-g]==bank0 reg[0xE2] bringtness: %02X \r\n" /* stock 0x728da0 */,0u,0u,0u,0u);
    audio_ble_hci_radio_reset_4910f4(1u);
    (void)display_driver_uled_type1_frame_start_5bcb28();
    if (g2_flashdb_candidate_flags() & 2u)
        g2_flashdb_candidate_log(3u,
            "driver.a6n-g" /* stock 0x785c80 */,
            G2_STOCK_ROOT "\\driver\\uled\\hongshi_a6ng\\drv_mspi_a6ng.c" /* stock 0x6ecca8 */,
            "am_devices_mspi_hongshi_configure" /* stock 0x753b58 */,G2_FW_SINCE(2, 3, 0, 24, 548u, 0x1e6u),
            "canvas_x = %d, canvas_y = %d" /* stock 0x75f750 */,8u,8u);
    if ((g2_flashdb_candidate_flags() & 1u) ||
        (g2_flashdb_candidate_flags() & 4u))
        (void)audio_log_simple(0x0c800000u,
            "[driver.a6n-g]canvas_x = %d, canvas_y = %d" /* stock 0x73e374 */,
            "[driver.a6n-g]canvas_x = %d, canvas_y = %d" /* stock 0x73e374 */,8u,8u);
    const uint32_t brightness = display_driver_uled_type0_context_46bfe8();
    *(volatile uint32_t *)(uintptr_t)((uint32_t)(uintptr_t)g2ref_g2_stock_ram_20074518+0x8u) = brightness;
#if G2_FW_AT_LEAST(2, 3, 0, 24)
    (void)display_driver_uled_type1_set_brightness_5bc6ae((int32_t)brightness);
#else
    (void)display_driver_uled_type1_set_brightness_5bc6ae(
        brightness,0u,0u);
#endif
    audio_ble_hci_radio_reset_4910f4(2u);
    const volatile uint8_t *const offsets =
        (const volatile uint8_t *)(uintptr_t)((uint32_t)(uintptr_t)g2ref_display_driver_ratio_cells_20003994);
    (void)display_driver_uled_type1_set_offset_5bc4c0(
        offsets[0x2c],offsets[0x2d]);
    return 0u;
}
