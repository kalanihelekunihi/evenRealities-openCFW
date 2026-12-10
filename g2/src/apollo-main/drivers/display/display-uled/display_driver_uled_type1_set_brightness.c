/* Apollo S200 Hongshi brightness at 0x5bc6ae; the settings config getter
 * 0x46b44c is audio_settings_get_config_46b44c (app/silent-mode). */
#include <stdint.h>
#include "g2_fw_version.h"

extern uint32_t display_driver_brightness_ratio_cell_4af73a(uint32_t);
extern uint32_t display_driver_uled_mode_45a568(void);
extern uint32_t g2_flashdb_candidate_flags(void);
extern void g2_flashdb_candidate_log(uint32_t,const char *,const char *,
                                      const char *,uint32_t,const char *,...);
extern uint32_t audio_log_simple(uint32_t,const char *,const char *,...);
extern uint32_t display_driver_uled_type1_write_register_5bbdf0(
    uint32_t,uint32_t,uint32_t);
extern void audio_ble_hci_radio_reset_4910f4(uint32_t);
extern uint8_t *audio_settings_get_config_46b44c(void); /* 0x46b44c */

#if !G2_FW_AT_LEAST(2, 3, 0, 24)
void display_driver_uled_type1_set_brightness_5bc6ae(int32_t level,
                                                        uint32_t unused1,
                                                        uint32_t unused2) {
    (void)unused1;
    (void)unused2;
    int32_t mapped;
    if (level < 2) mapped = 5;
    else if (level < 101) mapped = (level * 250 - 451) / 98 + 5;
    else mapped = 255;
    const volatile uint8_t *const nvdb =
        (const volatile uint8_t *)(uintptr_t)
        display_driver_brightness_ratio_cell_4af73a(5u);
    const uint32_t base = *nvdb;
    const volatile uint8_t *const config =
        audio_settings_get_config_46b44c();
    uint32_t reduction = config[display_driver_uled_mode_45a568() == 1u ?
                                23u : 22u];
    if (reduction > 10u) reduction = 10u;
    const uint32_t current =
        (20u - reduction) * ((base * (uint32_t)mapped) / 100u) / 20u;
    if (g2_flashdb_candidate_flags() & 2u)
        g2_flashdb_candidate_log(4u,
            "driver.a6n-g" /* stock 0x785c80 */,
            G2_STOCK_ROOT "\\driver\\uled\\hongshi_a6ng\\drv_mspi_a6ng.c" /* stock 0x6ecca8 */,
            "am_devices_mspi_hongshi_setBrightness" /* stock 0x749754 */,0x271u,
            "hongshi Brightness level %d, reg val %d\r\n" /* stock 0x73e3cc */,level,current);
    if ((g2_flashdb_candidate_flags() & 1u) ||
        (g2_flashdb_candidate_flags() & 4u))
        (void)audio_log_simple(0x10800000u,
            "[driver.a6n-g]hongshi Brightness level %d, reg val %d\r\n" /* stock 0x71e220 */,
            "[driver.a6n-g]hongshi Brightness level %d, reg val %d\r\n" /* stock 0x71e220 */,level,current);
    (void)display_driver_uled_type1_write_register_5bbdf0(
        0xe2u,current & 0xffu,0u);
    audio_ble_hci_radio_reset_4910f4(1u);
}
#else
/* 2.3.0.24 am_devices_mspi_hongshi_setBrightness: the level goes through an 11-point curve, then sets a
 * fine current (reg E2) and a coarse current (reg E7, default read once from the panel, capped at 15 and
 * lowered by (25 - curve) / 3 at low levels). The NVDB calibration byte (sys data 5) scales the fine
 * value; values below 16 are JBD calibration values and fall back to 100. The settings reduction
 * (config[23] for role 1, else config[22], capped at 10) subtracts 10 per step. */
extern uint32_t display_driver_uled_type1_read_bank_5bbe80(uint32_t,uint32_t);
extern void audio_ble_hci_boot_delay_491102(uint32_t);

static const int8_t hongshi_brightness_curve[11] = { -5, 1, 10, 13, 28, 41, 53, 69, 80, 94, 100 }; /* 2.3.0.24 ROM 0x7c2ed4 */
static int32_t hongshi_coarse_default = -1; /* 2.3.0.24 RAM 0x20000854, read from reg E7 on first use */

/* 2.3.0.24 stock hongshi_brightness_curve_map 0x5d8d70 (unnamed in stock). */
static int32_t hongshi_brightness_curve_map(int32_t level) {
    if (level < 1) return hongshi_brightness_curve[0];
    if (level >= 100) return hongshi_brightness_curve[10];
    const int32_t index = level / 10, fraction = level % 10;
    const int32_t low = hongshi_brightness_curve[index];
    return low + (fraction * (hongshi_brightness_curve[index + 1] - low) + 5) / 10;
}

static const char a6ng_module[] = "driver.a6n-g"; /* 2.3.0.24 ROM 0x7bd9ec */
static const char a6ng_path[] = G2_STOCK_ROOT "\\driver\\uled\\hongshi_a6ng\\drv_mspi_a6ng.c"; /* 2.3.0.24 ROM 0x7132a8 */
static const char brightness_fn[] = "am_devices_mspi_hongshi_setBrightness"; /* 2.3.0.24 ROM 0x77c11c */

/* 2.3.0.24 stock am_devices_mspi_hongshi_setBrightness 0x5d9830. */
uint32_t display_driver_uled_type1_set_brightness_5bc6ae(int32_t level) {
    int32_t coarse_step = 0;
    const int32_t mapped = hongshi_brightness_curve_map(level);
    if (hongshi_coarse_default < 0) {
        uint8_t coarse = (uint8_t)display_driver_uled_type1_read_bank_5bbe80(0xe7u, 0u);
        if (coarse >= 16u) coarse = 15u;
        hongshi_coarse_default = coarse;
        if (g2_flashdb_candidate_flags() & 2u)
            g2_flashdb_candidate_log(3u, a6ng_module, a6ng_path, brightness_fn, 673u,
                "hongshi coarse reg[E7] default = 0x%02X\r\n" /* 2.3.0.24 ROM 0x76fc1c */, coarse);
        if ((g2_flashdb_candidate_flags() & 1u) || (g2_flashdb_candidate_flags() & 4u))
            (void)audio_log_simple(0x0c400000u,
                "[driver.a6n-g]hongshi coarse reg[E7] default = 0x%02X\r\n" /* 2.3.0.24 ROM 0x74c00c */,
                "[driver.a6n-g]hongshi coarse reg[E7] default = 0x%02X\r\n", coarse);
    }
    int32_t fine;
    if (mapped < 26) {
        coarse_step = (25 - mapped) / 3;
        fine = mapped + 5;
    } else if (mapped >= 100) {
        fine = 255;
    } else {
        fine = (225 * mapped - 5588) / 75 + 30;
    }
    int32_t coarse = hongshi_coarse_default - coarse_step;
    if (coarse < 0) coarse = 0;
    uint8_t calibration = *(const volatile uint8_t *)(uintptr_t)display_driver_brightness_ratio_cell_4af73a(5u);
    if (calibration < 16u) {
        if (g2_flashdb_candidate_flags() & 2u)
            g2_flashdb_candidate_log(2u, a6ng_module, a6ng_path, brightness_fn, 704u,
                "hongshi panel current %d is in JBD calibration range, use default 100\r\n" /* 2.3.0.24 ROM 0x722724 */, calibration);
        if ((g2_flashdb_candidate_flags() & 1u) || (g2_flashdb_candidate_flags() & 4u))
            (void)audio_log_simple(0x08400000u,
                "[driver.a6n-g]hongshi panel current %d is in JBD calibration range, use default 100\r\n" /* 2.3.0.24 ROM 0x70802c */,
                "[driver.a6n-g]hongshi panel current %d is in JBD calibration range, use default 100\r\n", calibration);
        calibration = 100u;
    }
    int32_t current = ((int32_t)calibration * fine) / 100;
    const volatile uint8_t *const config = audio_settings_get_config_46b44c();
    uint32_t reduction = config[display_driver_uled_mode_45a568() == 1u ? 23u : 22u];
    if (reduction >= 11u) reduction = 10u;
    current -= (int32_t)((100u * reduction) / 10u);
    if (current < 0) current = 0;
    else if (current >= 256) current = 255;
    if (g2_flashdb_candidate_flags() & 2u)
        g2_flashdb_candidate_log(4u, a6ng_module, a6ng_path, brightness_fn, 726u,
            "hongshi Brightness level %d -> %d, fine(E2) %d, coarse(E7) %d, cal %d\r\n" /* 2.3.0.24 ROM 0x72276c */,
            level, mapped, current, coarse, reduction);
    if ((g2_flashdb_candidate_flags() & 1u) || (g2_flashdb_candidate_flags() & 4u))
        (void)audio_log_simple(0x11400000u,
            "[driver.a6n-g]hongshi Brightness level %d -> %d, fine(E2) %d, coarse(E7) %d, cal %d\r\n" /* 2.3.0.24 ROM 0x708084 */,
            "[driver.a6n-g]hongshi Brightness level %d -> %d, fine(E2) %d, coarse(E7) %d, cal %d\r\n",
            level, mapped, current, coarse, reduction);
    (void)display_driver_uled_type1_write_register_5bbdf0(0xe7u, (uint8_t)coarse, 0u);
    audio_ble_hci_boot_delay_491102(100u);
    (void)display_driver_uled_type1_write_register_5bbdf0(0xe2u, (uint8_t)current, 0u);
    audio_ble_hci_radio_reset_4910f4(1u);
    return 0u;
}
#endif
