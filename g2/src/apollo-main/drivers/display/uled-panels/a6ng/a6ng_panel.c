/* Hongshi A6N-G micro-LED panel over MSPI0, stock
 * D:\01_workspace\s200_ap510b_iar_git\driver\uled\hongshi_a6ng\drv_mspi_a6ng.c.
 * Native 0x5bcc18..0x5bcd29, 0x5bce00..0x5bcf27, 0x5bcf68..0x5bd2b7;
 * literal pool 0x5bd2f0..0x5bd398.
 *
 * Register access (0x5bbdf0 / 0x5bbe3e): a 3-byte serial frame
 * {0x78 (bank 0) | 0x7a (bank 1), reg, value} for writes and instruction
 * 0x79 / 0x7b with the register as address for reads; read_bank retries three
 * times. Health check: an 8-byte raw QSPI frame {02 00 2a 00 00 00 01 df}
 * (DCS 0x2a column window 0..0x1df) must go out, bank-0 register 0xbe must
 * read 0x84 (ASIC), register 0x62 must read 0x77 or 0x57 (panel), and the
 * mirror register sampled by hongshi_read_panel_mirror (bank 0 reg 0xd8 after a
 * 0xd0/0x0b/0x7e/0xd2/0xd4/0x7d test-mode sequence) must have bit 5 set.
 * Recovery = power-off sequence, 1 ms, power-on sequence, re-init. */
#include <stdint.h>
#include <stddef.h>
#include "../uled_mspi_request.h"
#include "g2_fw_version.h"

/* 2.2.7.14 status_check_and_recovery 0x5c3390: the four value logs drop from
 * level 3 (mask 0x0c400000) to level 4 (mask 0x10400000). */
#define HONGSHI_CHECK_LEVEL G2_FW_SINCE(2, 2, 7, 14, 4u, 3u)
#define HONGSHI_CHECK_MASK G2_FW_SINCE(2, 2, 7, 14, 272629760u, 205520896u)

extern uint8_t g2_a6ng_status_frame[8]; /* RAM 0x20074130, DMA-able copy of the column-window frame */

extern void *audio_uart_display_area_copy_439c04(void *dst, const void *src, uint32_t len); /* memcpy */
extern void *audio_queue_copy_bytes(void *dst, const void *src, uint32_t len);              /* 0x439be4 memcpy */
extern uint32_t display_driver_uled_type1_write_register_5bbdf0(uint32_t reg, uint32_t value, uint32_t bank); /* driver_a6ng_write_register */
extern uint32_t display_driver_uled_type1_read_bank_5bbe80(uint32_t reg, uint32_t bank); /* am_devices_mspi_hongshi_read_bank */
extern uint32_t display_driver_uled_type1_finish_5bcbb4(void); /* hongshi_power_off_sequence */
extern uint32_t display_driver_uled_type1_pre_5bcb6c(void);    /* hongshi_power_on_sequence */
extern uint32_t display_driver_uled_option_type1_enable_5bbda4(uint32_t power_cycle); /* am_devices_mspi_hongshi_init */
extern void g2_delay_ms_4910f4(uint32_t ms);
extern void g2_norflash_delay_us_491102(uint32_t us);
extern uint32_t audio_log_flags(void); /* 0x43d0ce */
extern void audio_log_extended(uint8_t, const char *, const char *, const char *, uint32_t, const char *, ...); /* 0x43d574 */
extern uint32_t compress_log_output(uint32_t, const char *, const char *, ...);
#if G2_FW_AT_LEAST(2, 3, 0, 24)
extern void audio_uart_ring_wear_persist_48eb32(uint32_t key, uint32_t length, const void *payload); /* 2.3.0.24 ring_wear_persist 0x47ddde */
/* 2.3.0.24: driver failures emit tracepoint 0x20305 with five words copied from a ROM template
 * {kind, value, expected, 0 or status, site} (sites 1..11 in drv_mspi_a6ng.c). */
static void a6ng_trace(uint32_t w0, uint32_t w1, uint32_t w2, uint32_t w3, uint32_t w4) {
    const uint32_t trace[5] = { w0, w1, w2, w3, w4 };
    audio_uart_ring_wear_persist_48eb32(0x20305u, 5u, trace);
}
#endif

#define A6NG_ASIC_ID_REG   0xbeu
#define A6NG_ASIC_ID       0x84u
#define A6NG_PANEL_ID_REG  0x62u
#define A6NG_PANEL_ID_A    0x77u
#define A6NG_PANEL_ID_B    0x57u
#define A6NG_MIRROR_REG    0xd8u
#define A6NG_MIRROR_OK_BIT 0x20u

static const uint8_t status_frame_rom[8] = { 0x02, 0x00, 0x2a, 0x00, 0x00, 0x00, 0x01, 0xdf }; /* ROM 0x78d484 */
static const g2_uled_mspi_request_t status_write_template = {                                /* ROM 0x76b180 */
    .num_bytes = sizeof status_frame_rom, .buffer = g2_a6ng_status_frame,
};

static const char module_tag[] = "driver.a6n-g"; /* ROM 0x785c80 */
static const char source_file[] = G2_STOCK_ROOT "\\driver\\uled\\hongshi_a6ng\\drv_mspi_a6ng.c"; /* ROM 0x6ecca8 */
static const char reflash_fn[] = "am_devices_hongshi_QSPI_PartialReflash"; /* ROM 0x74977c */
static const char null_handle[] = "Error - pMspiHandle is NULL\r\n"; /* ROM 0x75f7d0 */
static const char null_handle_short[] = "[driver.a6n-g]Error - pMspiHandle is NULL\r\n"; /* ROM 0x73e424 */
static const char recovery_fn[] = "am_devices_hongshi_status_recovery"; /* ROM 0x753be8 */
static const char recovery_start[] = "hongshi status abnormal, do power recovery\r\n"; /* ROM 0x733644 */
static const char recovery_start_short[] = "[driver.a6n-g]hongshi status abnormal, do power recovery\r\n"; /* ROM 0x714788 */
static const char power_down_done[] = "hongshi power down done"; /* ROM 0x776cf4 */
static const char power_down_done_short[] = "[driver.a6n-g]hongshi power down done"; /* ROM 0x7497a4 */
static const char power_up_done[] = "hongshi power up done"; /* ROM 0x776d0c */
static const char power_up_done_short[] = "[driver.a6n-g]hongshi power up done"; /* ROM 0x753c0c */
static const char init_done[] = "hongshi driver init done"; /* ROM 0x76b110 */
static const char init_done_short[] = "[driver.a6n-g]hongshi driver init done"; /* ROM 0x7497cc */
static const char check_fn[] = "am_devices_hongshi_status_check_and_recovery"; /* ROM 0x733674 */
static const char write_failed[] = "status_check_and_recovery spi write failed, status: 0x%08X\r\n"; /* ROM 0x70afa4 */
static const char write_failed_short[] = "[driver.a6n-g]status_check_and_recovery spi write failed, status: 0x%08X\r\n"; /* ROM 0x6f30f0 */
static const char asic_value[] = "status_check bank0 0xBE = 0x%02X\r\n"; /* ROM 0x753c30 */
static const char asic_value_short[] = "[driver.a6n-g]status_check bank0 0xBE = 0x%02X\r\n"; /* ROM 0x728e70 */
static const char asic_bad[] = "hongshi ASIC abnormal: bank0 0xBE = 0x%02X (expect 0x84), recovery\r\n"; /* ROM 0x6f9efc */
static const char asic_bad_short[] = "[driver.a6n-g]hongshi ASIC abnormal: bank0 0xBE = 0x%02X (expect 0x84), recovery\r\n"; /* ROM 0x6e7684 */
static const char panel_value[] = "status_check bank0 0x62 = 0x%02X\r\n"; /* ROM 0x753c54 */
static const char panel_value_short[] = "[driver.a6n-g]status_check bank0 0x62 = 0x%02X\r\n"; /* ROM 0x728ea4 */
static const char panel_bad[] = "hongshi panel abnormal: bank0 0x62 = 0x%02X (expect 0x77 or 0x57), recovery\r\n"; /* ROM 0x6ecd48 */
static const char panel_bad_short[] = "[driver.a6n-g]hongshi panel abnormal: bank0 0x62 = 0x%02X (expect 0x77 or 0x57), recovery\r\n"; /* ROM 0x6e00c8 */
static const char mirror_value[] = "status_check panel mirror reg = 0x%02X \r\n"; /* ROM 0x73e450 */
static const char mirror_value_short[] = "[driver.a6n-g]status_check panel mirror reg = 0x%02X \r\n"; /* ROM 0x71e258 */
static const char mirror_bad[] = "hongshi panel abnormal: mirror = 0x%02X , recovery\r\n"; /* ROM 0x71e290 */
static const char mirror_bad_short[] = "[driver.a6n-g]hongshi panel abnormal: mirror = 0x%02X , recovery\r\n"; /* ROM 0x7023b0 */
static const char mirror_ok[] = "hongshi panel normal: mirror = 0x%02X\r\n"; /* ROM 0x7497f4 */
static const char mirror_ok_short[] = "[driver.a6n-g]hongshi panel normal: mirror = 0x%02X\r\n"; /* ROM 0x71e2c8 */

static void log0(uint8_t level, const char *fn, uint32_t line, uint32_t compact,
                 const char *text, const char *text_short)
{
    if (audio_log_flags() & 2u)
        audio_log_extended(level, module_tag, source_file, fn, line, text);
    if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
        (void)compress_log_output(compact, text_short, text_short);
}

static void log1(uint8_t level, const char *fn, uint32_t line, uint32_t compact,
                 const char *text, const char *text_short, uint32_t arg)
{
    if (audio_log_flags() & 2u)
        audio_log_extended(level, module_tag, source_file, fn, line, text, arg);
    if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
        (void)compress_log_output(compact, text_short, text_short, arg);
}

/* Evidence (wave11 recheck): stock am_devices_hongshi_QSPI_PartialReflash @0x5bcc18..0x5bcd43
 * (corpus decomp 005bcc18.c). The null check reads *0x20074510 (handle) and logs line 0x30b with
 * strings 0x74977c/0x75f7d0. It clamps x1<=0x27f and y1<=0x1df. The row base is *0x20074514 (fb) +
 * y*0x280/2 + x0/2, and the address mask is 0x7fc00 (literal 0x5bd31c). It saves, zeroes and restores
 * 2 bytes past the span. The only call in the body is bl 0x4910f4(1) at 0x5bcd20, so stock has no QSPI
 * payload write either; the computed address is dead in stock too. */
/* 2.3.0.24 stock am_devices_hongshi_QSPI_PartialReflash 0x5d9ed0. */
uint32_t am_devices_hongshi_QSPI_PartialReflash(int32_t x_off, int32_t y_off, int32_t x0,
                                                int32_t y0, int32_t x1, int32_t y1)
{
    int32_t y;

    if (g2_a6ng_mspi_handle == NULL) {
        log0(1u, reflash_fn, G2_FW_SINCE(2, 3, 0, 24, 885u, 0x30bu), 0x04000000u, null_handle, null_handle_short);
#if G2_FW_AT_LEAST(2, 3, 0, 24)
        a6ng_trace(3u, 0u, 0u, UINT32_MAX, 3u); /* ROM 0x7b6460 */
#endif
        return UINT32_MAX;
    }
    if (x1 >= G2_ULED_WIDTH)
        x1 = G2_ULED_WIDTH - 1;
    if (y1 >= G2_ULED_HEIGHT)
        y1 = G2_ULED_HEIGHT - 1;
    for (y = y0; y <= y1; y++) {
        volatile uint8_t *row = g2_a6ng_framebuffer + (y * G2_ULED_WIDTH) / 2 + x0 / 2;
        uint32_t address = (((uint32_t)(y + y_off) << 10) & 0x7fc00u) | ((uint32_t)(x0 + x_off) & 0x3ffu);
        int32_t span = x1 / 2 - x0 / 2;
        uint8_t save0, save1;

        (void)address;
        if (x1 & 1)
            span++;
        save0 = row[span];
        row[span] = 0u;
        save1 = row[span + 1];
        row[span + 1] = 0u;
        row[span] = save0;
        row[span + 1] = save1;
    }
    g2_delay_ms_4910f4(1u);
    return 0u;
}

/* 2.3.0.24 stock am_devices_hongshi_status_recovery 0x5da154. */
void am_devices_hongshi_status_recovery(void)
{
    log0(1u, recovery_fn, G2_FW_SINCE(2, 3, 0, 24, 1019u, 0x38bu), 0x04000000u, recovery_start, recovery_start_short);
    (void)display_driver_uled_type1_finish_5bcbb4();
    log0(3u, recovery_fn, G2_FW_SINCE(2, 3, 0, 24, 1022u, 0x38eu), 0x0c000000u, power_down_done, power_down_done_short);
    g2_delay_ms_4910f4(1u);
    (void)display_driver_uled_type1_pre_5bcb6c();
    log0(3u, recovery_fn, G2_FW_SINCE(2, 3, 0, 24, 1026u, 0x392u), 0x0c000000u, power_up_done, power_up_done_short);
    (void)display_driver_uled_option_type1_enable_5bbda4(0u);
    log0(3u, recovery_fn, G2_FW_SINCE(2, 3, 0, 24, 1029u, 0x395u), 0x0c000000u, init_done, init_done_short);
}

/* Enters the bank-0 test window, pulses 0x7d, restores it and returns the
 * mirror status byte (reg 0xd8; 0xff after three failed reads). */
uint32_t hongshi_read_panel_mirror(void)
{
    (void)display_driver_uled_type1_write_register_5bbdf0(0xd0u, 0x05u, 0u);
    g2_norflash_delay_us_491102(1u);
    (void)display_driver_uled_type1_write_register_5bbdf0(0x0bu, 0xffu, 0u);
    g2_norflash_delay_us_491102(1u);
    (void)display_driver_uled_type1_write_register_5bbdf0(0x7eu, 0x88u, 0u);
    g2_norflash_delay_us_491102(1u);
    (void)display_driver_uled_type1_write_register_5bbdf0(0x7eu, 0x08u, 0u);
    g2_norflash_delay_us_491102(1u);
    (void)display_driver_uled_type1_write_register_5bbdf0(0xd2u, 0x01u, 0u);
    g2_norflash_delay_us_491102(1u);
    (void)display_driver_uled_type1_write_register_5bbdf0(0xd4u, 0x18u, 0u);
    g2_norflash_delay_us_491102(1u);
    (void)display_driver_uled_type1_write_register_5bbdf0(0x7du, 0x04u, 0u);
    g2_norflash_delay_us_491102(100u);
    (void)display_driver_uled_type1_write_register_5bbdf0(0x7du, 0x00u, 0u);
    g2_norflash_delay_us_491102(1u);
    (void)display_driver_uled_type1_write_register_5bbdf0(0xd4u, 0x00u, 0u);
    g2_norflash_delay_us_491102(1u);
    (void)display_driver_uled_type1_write_register_5bbdf0(0x0bu, 0x0au, 0u);
    g2_norflash_delay_us_491102(1u);
    return display_driver_uled_type1_read_bank_5bbe80(A6NG_MIRROR_REG, 0u);
}

/* Returns 1 when the panel is healthy, 0 when the probe write failed or a
 * recovery was performed. */
/* 2.3.0.24 stock am_devices_hongshi_status_check_and_recovery 0x5da380. */
uint32_t am_devices_hongshi_status_check_and_recovery(void)
{
    g2_uled_mspi_request_t request;
    uint32_t status;
    uint8_t value;

    audio_queue_copy_bytes(g2_a6ng_status_frame, status_frame_rom, sizeof status_frame_rom);
    audio_uart_display_area_copy_439c04(&request, &status_write_template, sizeof request);
    request.handle = g2_a6ng_mspi_handle;
    status = display_driver_uled_type0_packet_write_59ccdc(&request);
    if (status != 0u) {
        log1(1u, check_fn, G2_FW_SINCE(2, 3, 0, 24, 1155u, 0x413u), 0x04400000u, write_failed, write_failed_short, status);
#if G2_FW_AT_LEAST(2, 3, 0, 24)
        a6ng_trace(3u, 0u, 0u, status, 4u); /* ROM 0x7b649c */
#endif
        return 0u;
    }

    value = (uint8_t)display_driver_uled_type1_read_bank_5bbe80(A6NG_ASIC_ID_REG, 0u);
    log1(HONGSHI_CHECK_LEVEL, check_fn, G2_FW_SINCE(2, 3, 0, 24, 1163u, 0x41au), HONGSHI_CHECK_MASK, asic_value, asic_value_short, value);
    if (value != A6NG_ASIC_ID) {
        log1(1u, check_fn, G2_FW_SINCE(2, 3, 0, 24, 1165u, 0x41cu), 0x04400000u, asic_bad, asic_bad_short, value);
#if G2_FW_AT_LEAST(2, 3, 0, 24)
        a6ng_trace(1u, value, A6NG_ASIC_ID, 0u, 9u); /* ROM 0x7b64b0 */
#endif
        am_devices_hongshi_status_recovery();
        return 0u;
    }

    value = (uint8_t)display_driver_uled_type1_read_bank_5bbe80(A6NG_PANEL_ID_REG, 0u);
    log1(HONGSHI_CHECK_LEVEL, check_fn, G2_FW_SINCE(2, 3, 0, 24, 1173u, 0x423u), HONGSHI_CHECK_MASK, panel_value, panel_value_short, value);
    if (value != A6NG_PANEL_ID_A && value != A6NG_PANEL_ID_B) {
        log1(1u, check_fn, G2_FW_SINCE(2, 3, 0, 24, 1175u, 0x425u), 0x04400000u, panel_bad, panel_bad_short, value);
#if G2_FW_AT_LEAST(2, 3, 0, 24)
        a6ng_trace(2u, value, 0x7757u, 0u, 10u); /* ROM 0x7b64c4 */
#endif
        am_devices_hongshi_status_recovery();
        return 0u;
    }

    value = (uint8_t)hongshi_read_panel_mirror();
    log1(HONGSHI_CHECK_LEVEL, check_fn, G2_FW_SINCE(2, 3, 0, 24, 1186u, 0x42fu), HONGSHI_CHECK_MASK, mirror_value, mirror_value_short, value);
    if ((value & A6NG_MIRROR_OK_BIT) == 0u) {
        log1(1u, check_fn, G2_FW_SINCE(2, 3, 0, 24, 1189u, 0x432u), 0x04400000u, mirror_bad, mirror_bad_short, value);
#if G2_FW_AT_LEAST(2, 3, 0, 24)
        a6ng_trace(2u, value, A6NG_MIRROR_OK_BIT, 0u, 11u); /* ROM 0x7b64d8 */
#endif
        am_devices_hongshi_status_recovery();
        return 0u;
    }
    log1(HONGSHI_CHECK_LEVEL, check_fn, G2_FW_SINCE(2, 3, 0, 24, 1195u, 0x436u), HONGSHI_CHECK_MASK, mirror_ok, mirror_ok_short, value);
    return 1u;
}

#if G2_FW_AT_LEAST(2, 3, 0, 24)
/* 2.3.0.24 uLED option slot +60 (get_temp): enters the bank-0 test window like the mirror probe (with
 * reg 0xd4 = 0x00), reads bank-0 reg 0xd8 and converts it with temp = reg * 5 / 7 - 50 (degrees C). */
static const char temp_fn[] = "am_devices_mspi_hongshi_get_temp"; /* 2.3.0.24 ROM 0x787410 */
static const char temp_value[] = "a6n panel temp: reg[D8]=0x%02X, temp=%d C"; /* 2.3.0.24 ROM 0x76fccc */
static const char temp_value_short[] = "[driver.a6n-g]a6n panel temp: reg[D8]=0x%02X, temp=%d C"; /* 2.3.0.24 ROM 0x74c0ec */

/* 2.3.0.24 stock am_devices_mspi_hongshi_get_temp 0x5da6c4. */
uint8_t am_devices_mspi_hongshi_get_temp(void)
{
    uint8_t reg;
    int32_t temp;

    (void)display_driver_uled_type1_write_register_5bbdf0(0xd0u, 0x05u, 0u);
    g2_norflash_delay_us_491102(1u);
    (void)display_driver_uled_type1_write_register_5bbdf0(0x0bu, 0xffu, 0u);
    g2_norflash_delay_us_491102(1u);
    (void)display_driver_uled_type1_write_register_5bbdf0(0x7eu, 0x88u, 0u);
    g2_norflash_delay_us_491102(1u);
    (void)display_driver_uled_type1_write_register_5bbdf0(0x7eu, 0x08u, 0u);
    g2_norflash_delay_us_491102(1u);
    (void)display_driver_uled_type1_write_register_5bbdf0(0xd2u, 0x01u, 0u);
    g2_norflash_delay_us_491102(1u);
    (void)display_driver_uled_type1_write_register_5bbdf0(0xd4u, 0x00u, 0u);
    g2_norflash_delay_us_491102(1u);
    (void)display_driver_uled_type1_write_register_5bbdf0(0x7du, 0x04u, 0u);
    g2_norflash_delay_us_491102(100u);
    (void)display_driver_uled_type1_write_register_5bbdf0(0x7du, 0x00u, 0u);
    g2_norflash_delay_us_491102(1u);
    (void)display_driver_uled_type1_write_register_5bbdf0(0xd4u, 0x00u, 0u);
    g2_norflash_delay_us_491102(1u);
    (void)display_driver_uled_type1_write_register_5bbdf0(0x0bu, 0x0au, 0u);
    g2_norflash_delay_us_491102(1u);
    reg = (uint8_t)display_driver_uled_type1_read_bank_5bbe80(A6NG_MIRROR_REG, 0u);
    temp = ((int32_t)reg * 5) / 7 - 50;
    if (audio_log_flags() & 2u)
        audio_log_extended(3u, module_tag, source_file, temp_fn, 1244u, temp_value, reg, temp);
    if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
        (void)compress_log_output(0x0c800000u, temp_value_short, temp_value_short, reg, temp);
    return (uint8_t)temp;
}
#endif
