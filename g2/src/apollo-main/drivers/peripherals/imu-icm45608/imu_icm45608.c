/* IMU glue, stock D:\01_workspace\s200_ap510b_iar_git\driver\sensor\imu\imu_icm45608.c.
 * Integer part of native 0x4a35b0..0x4a656e (the float functions are in
 * imu_icm45608_fp.c). Literal pools 0x4a37e0, 0x4a5374, 0x4a6584..0x4a6640.
 *
 * The TDK transport reaches the ICM-45608 through product I2C bus 4,
 * address 0x69. Bring-up (semantic_imu_init) power-cycles the rail on codec
 * GPIO channel 1, initialises the TDK device object, copies one row of the
 * work-mode table into the ODR cells and runs DRV_IMUSetSensorParameters.
 * DRV_IMUReadData is the sensor-hub tick: register data on DRDY, FIFO drain
 * and parse on FIFO threshold, EDMP events (TILT/B2S, AID, tap). */
#include <stdint.h>
#include "../../../include/g2_fw_version.h"
#include <stddef.h>
#include "g2_hal_i2c.h"
#include "g2_imu.h"
#include "imu_icm45608_private.h"

/* ---- TDK driver (vendored 1.1.2) ---- */
extern int inv_imu_adv_init_504784(g2_inv_imu_device_t *s);
extern int inv_imu_adv_get_data_from_fifo_505888(g2_inv_imu_device_t *s, uint8_t *fifo,
                                                 uint16_t *frame_count);
extern int inv_imu_adv_parse_fifo_data_5058b2(g2_inv_imu_device_t *s, const uint8_t *fifo,
                                              uint16_t frame_count);
extern int inv_imu_get_who_am_i_505fbe(g2_inv_imu_device_t *s, uint8_t *who_am_i);
extern int inv_imu_get_register_data_5061f8(g2_inv_imu_device_t *s,
                                            g2_inv_imu_sensor_data_t *data);
extern int inv_imu_flush_fifo_5062c8(g2_inv_imu_device_t *s);
extern int inv_imu_set_config_int_50637c(g2_inv_imu_device_t *s, uint8_t num,
                                         const g2_inv_imu_int_state_t *it);
extern int inv_imu_set_pin_config_int_50655c(g2_inv_imu_device_t *s, uint8_t num,
                                             const g2_inv_imu_int_pin_config_t *conf);
extern int inv_imu_get_int_status_5065cc(g2_inv_imu_device_t *s, uint8_t num,
                                         g2_inv_imu_int_state_t *it);
/* Stock variant: Q14 int16 matrix, products accumulated in int32, >> 14. */
extern void inv_imu_remap_data_5066ee(int16_t data[3], const int16_t matrix_q14[9]);
extern int inv_imu_edmp_get_int_apex_status_507b00(g2_inv_imu_device_t *s,
                                                   g2_inv_imu_edmp_int_state_t *it);
extern int inv_imu_edmp_get_tap_data_507ba2(g2_inv_imu_device_t *s,
                                            g2_inv_imu_edmp_tap_data_t *data);
extern int inv_imu_edmp_aid_get_data_human_50880a(g2_inv_imu_device_t *s, uint8_t usecase,
                                                  uint8_t *state);
extern int inv_imu_edmp_aid_get_data_device_508830(g2_inv_imu_device_t *s, uint8_t usecase,
                                                   uint8_t *state);
/* Even addition to invn_mag.c: WHO_AM_I cached by invn_mag_init (0x508954);
 * -1 for NULL, -2 when no magnetometer answered. */
extern int invn_mag_get_whoami_508a4e(uint8_t *who_am_i);

/* ---- product callees ---- */
extern uint32_t g2_codec_gpio_write(uint32_t channel, uint32_t value); /* 0x509024; stock callers set only r0/r1 */
extern void g2_delay_us_491102(uint32_t us);
extern uint16_t hub_role_get(void);                     /* 0x4a6d50 */
extern uint32_t audio_wear_child_46b0ec(void);          /* SVC_Settings_InputEventCheck */
extern int32_t audio_uart_master_input_event(uint32_t device, uint32_t event,
                                             uint32_t value, uint32_t context); /* 0x465748 */
extern int32_t audio_uart_display_housekeep(void);      /* 0x47243a */
extern void g2_log_datetime_now_44a19a(void *record);   /* calendar record */
extern int32_t g2_audio_dump_snprintf(char *, uint32_t, const char *, ...); /* 0x44b728 */
extern uint32_t g2_log_module_length(const char *);     /* 0x44a43c strlen */
extern void *file_open(const char *path, const char *mode);                   /* 0x474550 */
extern int32_t file_close(void *file);                                         /* 0x4745f4 */
extern uint32_t file_write(const void *buf, uint32_t size, uint32_t count, void *file); /* 0x474682 */

static const char imu_module[] = "sensor_imu"; /* ROM 0x78ab44 */
static const char imu_path[] = G2_STOCK_ROOT "\\driver\\sensor\\imu\\imu_icm45608.c"; /* ROM 0x6fade4 */
static const char imu_error_text[] = "IMU Error: At %s (line %d)"; /* ROM 0x76be14 */
static const char imu_error_short[] = "[sensor_imu]IMU Error: At %s (line %d)"; /* ROM 0x74a514 */

static const char fn_aid_print[] = "IMU_AIDStatePrint"; /* ROM 0x77f7ac */
static const char fn_aid_update[] = "IMU_AIDStateUpdate"; /* ROM 0x77f7c0 */
static const char fn_read_data[] = "DRV_IMUReadData"; /* ROM 0x7860e0 */
static const char fn_csv_header[] = "DRV_IMUWriteCSVHeader"; /* ROM 0x777b4c */
static const char fn_csv_start[] = "DRV_IMUStartRawDataCollection"; /* ROM 0x7603b0 */
static const char fn_csv_stop[] = "DRV_IMUStopRawDataCollection"; /* ROM 0x7603d0 */
static const char fn_csv_save[] = "DRV_IMUSaveRawDataToCSV"; /* ROM 0x777b94 */
static const char fn_imu_whoami[] = "DRV_IMUReadWhoAmI"; /* ROM 0x77f7e8 */
static const char fn_mag_whoami[] = "DRV_MAGReadWhoAmI"; /* ROM 0x77f7fc */

static const char aid_device[] = "device"; /* ROM 0x78d734 */
static const char aid_human[] = "human"; /* ROM 0x78d73c */
static const char aid_activity[] = "   %d ms   AID %s activity state detected"; /* ROM 0x73f108 */
static const char aid_activity_short[] = "[sensor_imu]   %d ms   AID %s activity state detected"; /* ROM 0x71f6b0 */
static const char aid_inactivity[] = "   %d ms   AID %s inactivity state detected"; /* ROM 0x73f134 */
static const char aid_inactivity_short[] = "[sensor_imu]   %d ms   AID %s inactivity state detected"; /* ROM 0x71f6e8 */
static const char aid_sedentary[] = "   %d ms   AID %s sedentary alert detected"; /* ROM 0x73f160 */
static const char aid_sedentary_short[] = "[sensor_imu]   %d ms   AID %s sedentary alert detected"; /* ROM 0x71f720 */
static const char ev_tilt[] = "IMU event: TILT"; /* ROM 0x7860f0 */
static const char ev_tilt_short[] = "[sensor_imu]IMU event: TILT"; /* ROM 0x76be30 */
static const char ev_tap_double[] = "IMU event: TAP_DOUBLE"; /* ROM 0x777b04 */
static const char ev_tap_double_short[] = "[sensor_imu]IMU event: TAP_DOUBLE"; /* ROM 0x754bcc */
static const char ev_tap_num[] = "IMU event: TAP num = %d"; /* ROM 0x777b1c */
static const char ev_tap_num_short[] = "[sensor_imu]IMU event: TAP num = %d"; /* ROM 0x754bf0 */

static const char csv_path_format[] = "/log/imu_rawdata_%02d%02d%02d.csv"; /* ROM 0x754c38 */
static const char csv_header[] = "TIMESTAMP,ACC_X,ACC_Y,ACC_Z,GYR_X,GYR_Y,GYR_Z,MAG_X,MAG_Y,MAG_Z,Roll,Pitch,Yaw\n"; /* ROM 0x6ed798 */
static const char csv_mode[] = "w"; /* ROM 0x4a6364 */
static const char csv_header_fail[] = "[IMU] Failed to write CSV header"; /* ROM 0x754c5c */
static const char csv_header_fail_short[] = "[sensor_imu][IMU] Failed to write CSV header"; /* ROM 0x7346f4 */
static const char csv_already_open[] = "[IMU] CSV file already open, closing previous file"; /* ROM 0x72a050 */
static const char csv_already_open_short[] = "[sensor_imu][IMU] CSV file already open, closing previous file"; /* ROM 0x70c224 */
static const char csv_create_fail[] = "[IMU] Failed to create CSV file: %s"; /* ROM 0x754ca4 */
static const char csv_create_fail_short[] = "[sensor_imu][IMU] Failed to create CSV file: %s"; /* ROM 0x734754 */
static const char csv_started[] = "[IMU] Started raw data collection to file: %s"; /* ROM 0x734784 */
static const char csv_started_short[] = "[sensor_imu][IMU] Started raw data collection to file: %s"; /* ROM 0x715a84 */
static const char csv_not_open[] = "[IMU] No CSV file open"; /* ROM 0x777b7c */
static const char csv_not_open_short[] = "[sensor_imu][IMU] No CSV file open"; /* ROM 0x754cc8 */
static const char csv_close_fail[] = "[IMU] Failed to close CSV file"; /* ROM 0x7603f0 */
static const char csv_close_fail_short[] = "[sensor_imu][IMU] Failed to close CSV file"; /* ROM 0x73f1b8 */
static const char csv_stopped[] = "[IMU] Stopped raw data collection, saved %lu data points"; /* ROM 0x715ac0 */
static const char csv_stopped_short[] = "[sensor_imu][IMU] Stopped raw data collection, saved %lu data points"; /* ROM 0x6fae74 */
static const char csv_time_limit[] = "[IMU] Data collection time limit reached (2 minutes), auto-stopping"; /* ROM 0x70346c */
static const char csv_time_limit_short[] = "[sensor_imu][IMU] Data collection time limit reached (2 minutes), auto-stopping"; /* ROM 0x6ed7e8 */
static const char imu_whoami_fail[] = "[IMU] read WHO_AM_I failed, rc=%d"; /* ROM 0x754cec */
static const char imu_whoami_fail_short[] = "[sensor_imu][IMU] read WHO_AM_I failed, rc=%d"; /* ROM 0x7347b4 */
static const char mag_whoami_fail[] = "[MAG] read WHO_AM_I failed, rc=%d"; /* ROM 0x754d10 */
static const char mag_whoami_fail_short[] = "[sensor_imu][MAG] read WHO_AM_I failed, rc=%d"; /* ROM 0x7347e4 */

static const uint32_t imu_csv_time_limit_ms = 120000u; /* ROM 0x78f11c */

/* Stock error macro: level 1 "IMU Error: At <fn> (line <n>)". */
/* 2.2.9.22 line moves only: IMU_AIDStateUpdate 0x4B5472 (948/950), DRV_IMUWriteCSVHeader 0x4B6F64 (1658),
 * DRV_IMUStartRawDataCollection 0x4B71FC (1717/1728/1734/1743). */
#define IMU_ERROR(fn, line)                                                          \
    do {                                                                             \
        if (IMU_LOG_ON())                                                            \
            audio_log_extended(1u, imu_module, imu_path, fn, line, imu_error_text,   \
                               fn, line);                                            \
        if (IMU_CLOG_ON())                                                           \
            (void)compress_log_output(0x04800000u, imu_error_short, imu_error_short, \
                                      fn, line);                                     \
    } while (0)

/* AID states reported by the EDMP image. */
enum { AID_ACTIVITY = 1u, AID_INACTIVITY = 2u, AID_SEDENTARY = 6u };

#if G2_FW_AT_LEAST(2, 2, 7, 14)
extern void audio_uart_ring_wear_persist_48eb32(uint32_t key, uint32_t length, const void *payload); /* 2.2.7.14 0x475012 */
extern uint32_t audio_uart_ring_persist_clock_snapshot_47dc74(void); /* 2.2.7.14 0x47e9f4 */

/* Per-direction bus-error report window (0 read, 1 write), RAM 0x20074364. */
typedef struct {
    uint32_t start;      /* +0 clock of the last report */
    uint32_t suppressed; /* +4 errors swallowed since */
    uint8_t armed;       /* +8 */
} imu_err_window_t;
static imu_err_window_t imu_bus_err_window[2];
static imu_err_window_t imu_fifo_err_window; /* RAM 0x2007484c, FIFO parse failures */

/* 2.2.7.14 0x4a51b8 (new): 0 while inside the window, else the number of
 * errors this report stands for (suppressed + 1) and a new window starts. */
/* 2.3.0.24 0x4b6a34..0x4b6a68: unchanged. */
static uint32_t imu_err_window_hit_4a51b8(imu_err_window_t *w, uint32_t window)
{
    uint32_t now = audio_uart_ring_persist_clock_snapshot_47dc74();
    uint32_t n;
    if (w->armed != 0u && now - w->start < window) {
        w->suppressed++;
        return 0u;
    }
    n = w->suppressed + 1u;
    w->suppressed = 0u;
    w->start = now;
    w->armed = 1u;
    return n;
}

/* 2.2.7.14 0x4a51ec (new): tracepoint 0x60205 {2, 0, rc, count}, at most one
 * per 60 clock units per direction (template ROM 0x78e5dc). */
/* 2.3.0.24 0x4b6a94: unchanged (template ROM 0x7bdecc, windows RAM 0x20076cec). */
static void imu_bus_error_trace_4a51ec(uint32_t dir, uint32_t rc)
{
    uint32_t n = imu_err_window_hit_4a51b8(&imu_bus_err_window[dir], 60u);
    if (n != 0u) {
        uint32_t p[4] = {2u, 0u, 0u, 0u};
        p[2] = rc;
        p[3] = n;
        audio_uart_ring_wear_persist_48eb32(0x60205u, 4u, p);
    }
}
#endif

/* TDK transport read. Both length paths are the same call in stock (the
 * long-read branch never got its chunked variant). */
int semantic_bus_read(uint8_t reg, uint8_t *buf, uint32_t len)
{
    uint32_t rc;
    if (len < IMU_BUS_MAX_READ + 1u)
        rc = hal_i2c_transfer_full(IMU_I2C_BUS, IMU_I2C_ADDR, &reg, 1u, buf, len);
    else
        rc = hal_i2c_transfer_full(IMU_I2C_BUS, IMU_I2C_ADDR, &reg, 1u, buf, len);
#if G2_FW_AT_LEAST(2, 2, 7, 14)
    if (rc != 0u) { /* 2.2.7.14 0x4a5222 */
        imu_bus_error_trace_4a51ec(0u, rc);
        return -1;
    }
    return 0;
#else
    return rc != 0u ? -1 : 0;
#endif
}

/* TDK transport write: register byte and payload joined in one transaction. */
int semantic_bus_write(uint8_t reg, const uint8_t *buf, uint32_t len)
{
    uint32_t rc = hal_i2c_transfer_joined(IMU_I2C_BUS, IMU_I2C_ADDR, &reg, 1u, buf, len);
#if G2_FW_AT_LEAST(2, 2, 7, 14)
    if (rc != 0u) { /* 2.2.7.14 0x4a5266 */
        imu_bus_error_trace_4a51ec(1u, rc);
        return -1;
    }
    return 0;
#else
    return rc != 0u ? -1 : 0;
#endif
}

/* Fills the TDK device object, runs inv_imu_adv_init (3 ms wait, WHO_AM_I
 * 0x81 check, soft reset), configures INT1 active-high/pulse/push-pull,
 * installs the FIFO event callback and resets the head-up filter. */
int semantic_device_context_init(void)
{
    g2_inv_imu_device_t *s = &g2_imu_device;
    g2_inv_imu_int_pin_config_t pin;
    int rc;

    s->transport.read_reg = semantic_bus_read;
    s->transport.write_reg = semantic_bus_write;
    s->transport.serif_type = 0u;
    s->transport.sleep_us = g2_delay_us_491102;
    rc = inv_imu_adv_init_504784(s);
    pin.int_polarity = 1u;
    pin.int_mode = 0u;
    pin.int_drive = 0u;
    rc |= inv_imu_set_pin_config_int_50655c(s, 0u, &pin);
    s->sensor_event_cb = DRV_IMUDataParserCallback;
    semantic_filter_init(&g2_imu_headup_filter);
#if G2_FW_AT_LEAST(2, 2, 7, 14)
    if (rc != 0) { /* 2.2.7.14 0x4a5332: init failure, 0x60205 {1, 0, rc, 0} (ROM 0x78e5ec) */
        uint32_t p[4] = {1u, 0u, 0u, 0u};
        p[2] = (uint32_t)rc;
        audio_uart_ring_wear_persist_48eb32(0x60205u, 4u, p);
    }
#endif
    return rc;
}

/* Maps a mode row's sample period (us) to the accel/gyro ODR codes and the
 * APEX ODR, and copies the gyro flag, GAF PDR and FIFO watermark. */
int32_t semantic_apply_odr_config(const g2_imu_mode_row_t *row)
{
    switch (row->period_us) {
    case 1000u: /* 800 Hz */
        g2_imu_accel_odr = 6u;
        g2_imu_gyro_odr = 6u;
        g2_imu_apex_odr = 5u;
        break;
    case 2500u: /* 400 Hz */
        g2_imu_accel_odr = 7u;
        g2_imu_gyro_odr = 7u;
        g2_imu_apex_odr = 4u;
        break;
    case 5000u: /* 200 Hz */
        g2_imu_accel_odr = 8u;
        g2_imu_gyro_odr = 8u;
        g2_imu_apex_odr = 3u;
        break;
    case 10000u: /* 100 Hz */
        g2_imu_accel_odr = 9u;
        g2_imu_gyro_odr = 9u;
        g2_imu_apex_odr = 2u;
        break;
    case 20000u: /* 50 Hz */
        g2_imu_accel_odr = 10u;
        g2_imu_gyro_odr = 10u;
        g2_imu_apex_odr = 1u;
        break;
    case 40000u: /* 25 Hz */
        g2_imu_accel_odr = 11u;
        g2_imu_gyro_odr = 11u;
        g2_imu_apex_odr = 0u;
        break;
    default:
        return -1;
    }
    g2_imu_gyro_enabled = (uint8_t)((row->flags >> 1) & 1u);
    g2_imu_gaf_pdr_us = row->gaf_pdr_us;
    g2_imu_fifo_watermark = (uint16_t)row->fifo_watermark;
    return 0;
}

/* IMU rail off for 100 ms, then on with 5 ms settle. */
void semantic_sensor_power_cycle(void)
{
    (void)g2_codec_gpio_write(IMU_POWER_CHANNEL, 0u);
    (void)osDelay(100u);
    (void)g2_codec_gpio_write(IMU_POWER_CHANNEL, 1u);
    (void)osDelay(5u);
}

#if G2_FW_AT_LEAST(2, 3, 0, 24)
/* 2.3.0.24 stationary confirmation: both AID instances must report a sedentary
 * alert for 30 s before the FIFO-threshold IRQ is dropped. */
static uint8_t imu_aid_seen_device;    /* RAM 0x2007846f: device state read since reset */
static uint8_t imu_aid_seen_human;     /* RAM 0x20078470: human state read since reset */
static uint8_t imu_aid_int_applied;    /* RAM 0x20078471: INT config written for the current cell */
static uint8_t imu_aid_confirm_pending; /* RAM 0x20078472 */
static uint32_t imu_aid_confirm_start; /* RAM 0x200779d0: tick the confirmation (re)started */

/* 2.3.0.24 0x4b6a68 (new): AID states back to activity, confirmation cleared. */
static void imu_aid_confirm_reset(void)
{
    g2_imu_aid_device_state = AID_ACTIVITY;
    g2_imu_aid_human_state = AID_ACTIVITY;
    imu_aid_seen_device = 0u;
    imu_aid_seen_human = 0u;
    imu_aid_int_applied = 0u;
    imu_aid_confirm_pending = 0u;
    imu_aid_confirm_start = 0u;
}
#endif

/* 2.3.0.24 semantic_sensor_reset_line 0x4b7b44: also resets the AID confirmation. */
void semantic_sensor_reset_line(void)
{
    (void)g2_codec_gpio_write(IMU_POWER_CHANNEL, 0u);
#if G2_FW_AT_LEAST(2, 3, 0, 24)
    imu_aid_confirm_reset();
#endif
}

/* 2.3.0.24 semantic_imu_init 0x4b7b54: AID confirmation reset after the sensor parameters. */
int32_t semantic_imu_init(uint8_t mode)
{
    if (mode >= G2_IMU_MODE_COUNT)
        return -1;
    semantic_sensor_power_cycle();
    (void)semantic_device_context_init();
    (void)semantic_apply_odr_config(&g2_imu_mode_table[mode]);
    (void)DRV_IMUSetSensorParameters(&g2_imu_mode_table[mode]);
#if G2_FW_AT_LEAST(2, 3, 0, 24)
    imu_aid_confirm_reset();
#endif
    g2_imu_mode_index = mode;
    return 0;
}

/* 2.3.0.24 IMU_AIDStatePrint 0x4b7c54: level 3 -> 4, lines 937/939/941. */
#define AID_PRINT_LEVEL G2_FW_SINCE(2, 3, 0, 24, 4u, 3u)
#define AID_PRINT_CODE G2_FW_SINCE(2, 3, 0, 24, 0x10800000u, 0x0c800000u)
void IMU_AIDStatePrint(uint8_t state, uint8_t is_device)
{
    uint32_t tick = osKernelGetTickCount();
    if (state == AID_ACTIVITY) {
        if (IMU_LOG_ON())
            audio_log_extended(AID_PRINT_LEVEL, imu_module, imu_path, fn_aid_print, G2_FW_SINCE(2, 3, 0, 24, 937u, G2_FW_SINCE(2, 2, 9, 22, 0x390u, G2_FW_SINCE(2, 2, 7, 14, 0x38fu, 0x378u))), aid_activity,
                               tick, is_device != 0u ? aid_device : aid_human);
        if (IMU_CLOG_ON())
            (void)compress_log_output(AID_PRINT_CODE, aid_activity_short, aid_activity_short,
                                      tick, is_device != 0u ? aid_device : aid_human);
    } else if (state == AID_INACTIVITY) {
        if (IMU_LOG_ON())
            audio_log_extended(AID_PRINT_LEVEL, imu_module, imu_path, fn_aid_print, G2_FW_SINCE(2, 3, 0, 24, 939u, G2_FW_SINCE(2, 2, 9, 22, 0x392u, G2_FW_SINCE(2, 2, 7, 14, 0x391u, 0x37au))), aid_inactivity,
                               tick, is_device != 0u ? aid_device : aid_human);
        if (IMU_CLOG_ON())
            (void)compress_log_output(AID_PRINT_CODE, aid_inactivity_short, aid_inactivity_short,
                                      tick, is_device != 0u ? aid_device : aid_human);
    } else if (state == AID_SEDENTARY) {
        if (IMU_LOG_ON())
            audio_log_extended(AID_PRINT_LEVEL, imu_module, imu_path, fn_aid_print, G2_FW_SINCE(2, 3, 0, 24, 941u, G2_FW_SINCE(2, 2, 9, 22, 0x394u, G2_FW_SINCE(2, 2, 7, 14, 0x393u, 0x37cu))), aid_sedentary,
                               tick, is_device != 0u ? aid_device : aid_human);
        if (IMU_CLOG_ON())
            (void)compress_log_output(AID_PRINT_CODE, aid_sedentary_short, aid_sedentary_short,
                                      tick, is_device != 0u ? aid_device : aid_human);
    }
}

#if G2_FW_AT_LEAST(2, 3, 0, 24)
static const char fn_aid_apply[] = "IMU_AIDApplyInterruptConfig"; /* ROM 0x7a143c */
static const char aid_apply_fail[] = "[IMU] apply AID INT config failed, attempt=%u rc=%d"; /* ROM 0x759738 */
static const char aid_apply_fail_short[] = "[sensor_imu][IMU] apply AID INT config failed, attempt=%u rc=%d"; /* ROM 0x736fec */
static const char aid_fifo_ths[] = "[IMU] FIFO_THS interrupt %s"; /* ROM 0x7a1458 */
static const char aid_fifo_ths_short[] = "[sensor_imu][IMU] FIFO_THS interrupt %s"; /* ROM 0x77d1ac */
static const char aid_enabled_text[] = "enabled"; /* ROM 0x7c5ffc */
static const char aid_disabled_text[] = "disabled"; /* ROM 0x7c3174 */
static const char aid_cancel[] = "[IMU] stationary confirmation cancelled, device=%u human=%u"; /* ROM 0x7420d8 */
static const char aid_cancel_short[] = "[sensor_imu][IMU] stationary confirmation cancelled, device=%u human=%u"; /* ROM 0x723774 */
static const char aid_start[] = "[IMU] stationary confirmation started, duration=%u ms"; /* ROM 0x74d7ac */
static const char aid_start_short[] = "[sensor_imu][IMU] stationary confirmation started, duration=%u ms"; /* ROM 0x72cfd0 */
static const char fn_aid_confirm[] = "IMU_AIDStationaryConfirmCheck"; /* ROM 0x794a98 */
static const char aid_confirmed[] = "[IMU] stationary confirmed after %u ms"; /* ROM 0x77d1d4 */
static const char aid_confirmed_short[] = "[sensor_imu][IMU] stationary confirmed after %u ms"; /* ROM 0x75976c */
static const char aid_retry[] = "[IMU] stationary confirmation apply failed, retry after %u ms"; /* ROM 0x73702c */
static const char aid_retry_short[] = "[sensor_imu][IMU] stationary confirmation apply failed, retry after %u ms"; /* ROM 0x71b6f4 */

#define IMU_AID_CONFIRM_MS 30000u

/* 2.3.0.24 0x4b7ddc (new): ms to kernel ticks, rounded up (tick rate 1000 Hz). */
static uint32_t imu_ms_to_ticks(uint32_t ms)
{
    return (uint32_t)(((uint64_t)ms * 1000u + 999u) / 1000u);
}

/* 2.3.0.24 IMU_AIDApplyInterruptConfig 0x4b7e06 (new): EDMP events always; FIFO
 * threshold off while sedentary unless the compass is open. Flush + INT config
 * get three attempts 1 tick apart. A change of the "static" cell is sent to the
 * ring/display. Skipped when the cell already matches and was applied. */
static int IMU_AIDApplyInterruptConfig(uint8_t sedentary)
{
    g2_inv_imu_int_state_t it;
    int rc = 0;
    uint8_t attempt;

    audio_uart_buffer_zero(&it, sizeof it, 0u);
    if (sedentary == g2_imu_aid_enabled_cell && imu_aid_int_applied != 0u)
        return 0;
    it.edmp_event = 1u;
    it.ui_drdy = 0u;
    if (sedentary != 0u)
        it.fifo_ths = g2_imu_compass_open != 0u ? 1u : 0u;
    else
        it.fifo_ths = 1u;
    imu_aid_int_applied = 0u;
    for (attempt = 0u; attempt < 3u; attempt++) {
        rc = inv_imu_flush_fifo_5062c8(&g2_imu_device);
        if (rc == 0)
            rc = inv_imu_set_config_int_50637c(&g2_imu_device, 0u, &it);
        if (rc == 0)
            break;
        if (IMU_LOG_ON())
            audio_log_extended(2u, imu_module, imu_path, fn_aid_apply, 988u, aid_apply_fail,
                               (uint32_t)(uint8_t)(attempt + 1u), rc);
        if (IMU_CLOG_ON())
            (void)compress_log_output(0x08800000u, aid_apply_fail_short, aid_apply_fail_short,
                                      (uint32_t)(uint8_t)(attempt + 1u), rc);
        if ((uint8_t)(attempt + 1u) < 3u)
            (void)osDelay(1u);
    }
    if (rc != 0)
        return rc;
    imu_aid_int_applied = 1u;
    if (IMU_LOG_ON())
        audio_log_extended(3u, imu_module, imu_path, fn_aid_apply, 999u, aid_fifo_ths,
                           it.fifo_ths == 1u ? aid_enabled_text : aid_disabled_text);
    if (IMU_CLOG_ON())
        (void)compress_log_output(0x0c400000u, aid_fifo_ths_short, aid_fifo_ths_short,
                                  it.fifo_ths == 1u ? aid_enabled_text : aid_disabled_text);
    if (sedentary != g2_imu_aid_enabled_cell) {
        g2_imu_aid_enabled_cell = sedentary;
        (void)audio_uart_display_housekeep(); /* 2.3.0.24 RING_SendGlassesStatusEvt 0x478eb6 */
    }
    return 0;
}

/* 2.3.0.24 IMU_AIDStateUpdate 0x4b7f9c: both sedentary starts a 30 s confirmation
 * (unless already applied); anything else cancels it and restores FIFO streaming. */
int IMU_AIDStateUpdate(uint8_t device_state, uint8_t human_state)
{
    if (!(device_state == AID_SEDENTARY && human_state == AID_SEDENTARY)) {
        if (imu_aid_confirm_pending != 0u) {
            if (IMU_LOG_ON())
                audio_log_extended(4u, imu_module, imu_path, fn_aid_update, 1014u, aid_cancel,
                                   (uint32_t)device_state, (uint32_t)human_state);
            if (IMU_CLOG_ON())
                (void)compress_log_output(0x10800000u, aid_cancel_short, aid_cancel_short,
                                          (uint32_t)device_state, (uint32_t)human_state);
        }
        imu_aid_confirm_pending = 0u;
        return IMU_AIDApplyInterruptConfig(0u);
    }
    if (g2_imu_aid_enabled_cell != 0u && imu_aid_int_applied != 0u)
        return 0;
    if (imu_aid_confirm_pending == 0u) {
        imu_aid_confirm_pending = 1u;
        imu_aid_confirm_start = osKernelGetTickCount();
        if (IMU_LOG_ON())
            audio_log_extended(4u, imu_module, imu_path, fn_aid_update, 1028u, aid_start,
                               IMU_AID_CONFIRM_MS);
        if (IMU_CLOG_ON())
            (void)compress_log_output(0x10400000u, aid_start_short, aid_start_short,
                                      IMU_AID_CONFIRM_MS);
    }
    return 0;
}

/* 2.3.0.24 IMU_AIDStationaryConfirmCheck 0x4b80c0 (new): after 30 s of both states
 * sedentary the sedentary INT config is applied; a failure restarts the wait. */
static int IMU_AIDStationaryConfirmCheck(void)
{
    uint32_t now;
    int rc;

    if (imu_aid_confirm_pending == 0u)
        return 0;
    if (imu_aid_seen_device == 0u || imu_aid_seen_human == 0u ||
        g2_imu_aid_device_state != AID_SEDENTARY || g2_imu_aid_human_state != AID_SEDENTARY) {
        imu_aid_confirm_pending = 0u;
        return 0;
    }
    now = osKernelGetTickCount();
    if (now - imu_aid_confirm_start < imu_ms_to_ticks(IMU_AID_CONFIRM_MS))
        return 0;
    rc = IMU_AIDApplyInterruptConfig(1u);
    if (rc == 0) {
        imu_aid_confirm_pending = 0u;
        if (IMU_LOG_ON())
            audio_log_extended(4u, imu_module, imu_path, fn_aid_confirm, 1058u, aid_confirmed,
                               IMU_AID_CONFIRM_MS);
        if (IMU_CLOG_ON())
            (void)compress_log_output(0x10400000u, aid_confirmed_short, aid_confirmed_short,
                                      IMU_AID_CONFIRM_MS);
    } else {
        imu_aid_confirm_start = now;
        if (IMU_LOG_ON())
            audio_log_extended(2u, imu_module, imu_path, fn_aid_confirm, 1063u, aid_retry,
                               IMU_AID_CONFIRM_MS);
        if (IMU_CLOG_ON())
            (void)compress_log_output(0x08400000u, aid_retry_short, aid_retry_short,
                                      IMU_AID_CONFIRM_MS);
    }
    return rc;
}
#else
/* When both AID instances report a sedentary alert the FIFO-threshold IRQ is
 * dropped (EDMP events only) and the "static" cell is raised for the display;
 * any other combination restores FIFO streaming. */
int IMU_AIDStateUpdate(uint8_t device_state, uint8_t human_state)
{
    g2_inv_imu_int_state_t it;
    int rc;

    audio_uart_buffer_zero(&it, sizeof it, 0u);
    if (device_state == AID_SEDENTARY && human_state == AID_SEDENTARY) {
        it.edmp_event = 1u;
        it.fifo_ths = 0u;
        it.ui_drdy = 0u;
        if (g2_imu_aid_enabled_cell == 0u) {
            g2_imu_aid_enabled_cell = 1u;
            (void)audio_uart_display_housekeep();
        }
    } else {
        it.edmp_event = 1u;
        it.fifo_ths = 1u;
        it.ui_drdy = 0u;
        if (g2_imu_aid_enabled_cell == 1u) {
            g2_imu_aid_enabled_cell = 0u;
            (void)audio_uart_display_housekeep();
        }
    }
    rc = inv_imu_flush_fifo_5062c8(&g2_imu_device);
    if (rc != 0) {
        IMU_ERROR(fn_aid_update, G2_FW_SINCE(2, 2, 9, 22, 948u, G2_FW_SINCE(2, 2, 7, 14, 0x3b3u, 0x39cu))); /* 2.2.7.14 row 0x4a6502 */
    } else {
        rc = inv_imu_set_config_int_50637c(&g2_imu_device, 0u, &it);
        if (rc != 0)
            IMU_ERROR(fn_aid_update, G2_FW_SINCE(2, 2, 9, 22, 950u, G2_FW_SINCE(2, 2, 7, 14, 0x3b5u, 0x39eu)));
    }
    return rc;
}
#endif

/* 2.2.7.14 0x4a6670: FIFO parse failures are traced; 9 log lines move. */
/* 2.2.9.22 DRV_IMUReadData 0x4b55e4..0x4b5ae8: same body as 8.4 0x4a6694, lines +1. */
/* 2.3.0.24 DRV_IMUReadData 0x4b81f4: an AID state is stored only when its read succeeds, the state
 * update runs once both states were seen, and the stationary confirmation is checked each tick. */
uint32_t DRV_IMUReadData(uint32_t tick)
{
    g2_inv_imu_device_t *s = &g2_imu_device;
    g2_inv_imu_int_state_t it;
    uint16_t frame_count;
#if !G2_FW_AT_LEAST(2, 3, 0, 24)
    uint8_t aid_state;
#endif
    int rc;

    audio_uart_buffer_zero(&it, sizeof it, 0u);
    frame_count = 0u;
#if !G2_FW_AT_LEAST(2, 3, 0, 24)
    aid_state = 0u;
#endif
    rc = inv_imu_get_int_status_5065cc(s, 0u, &it);
    if (rc != 0) {
        IMU_ERROR(fn_read_data, G2_FW_SINCE(2, 3, 0, 24, 1076u, G2_FW_SINCE(2, 2, 9, 22, 0x3c2u, G2_FW_SINCE(2, 2, 7, 14, 0x3c1u, 0x3aau))));
        return (uint32_t)rc;
    }

    if (it.ui_drdy != 0u) {
        g2_inv_imu_sensor_data_t *d = &g2_imu_register_data;
        uint32_t valid = 0u; /* computed by stock, never consumed */
        int32_t gyro[3];

        rc |= inv_imu_get_register_data_5061f8(s, d);
        if (rc != 0) {
            IMU_ERROR(fn_read_data, G2_FW_SINCE(2, 3, 0, 24, 1083u, G2_FW_SINCE(2, 2, 9, 22, 0x3c9u, G2_FW_SINCE(2, 2, 7, 14, 0x3c8u, 0x3b1u))));
            return (uint32_t)rc;
        }
        inv_imu_remap_data_5066ee(d->accel, g2_imu_mount_q14);
        inv_imu_remap_data_5066ee(d->gyro, g2_imu_mount_q14);
        gyro[0] = d->gyro[0];
        gyro[1] = d->gyro[1];
        gyro[2] = d->gyro[2];
        (void)gyro;
        if (g2_imu_accel_enabled != 0u || g2_imu_gyro_enabled != 0u) {
            if (g2_imu_accel_enabled != 0u && d->accel[0] != INT16_MIN &&
                d->accel[1] != INT16_MIN && d->accel[2] != INT16_MIN)
                valid |= 1u;
            if (g2_imu_gyro_enabled != 0u && d->gyro[0] != INT16_MIN &&
                d->gyro[1] != INT16_MIN && d->gyro[2] != INT16_MIN)
                valid |= 2u;
        }
        (void)valid;
    }

    if (it.fifo_ths != 0u) {
        audio_uart_buffer_zero(&g2_imu_samples, sizeof g2_imu_samples, 0u);
        g2_imu_samples.base_tick = tick;
        rc = inv_imu_adv_get_data_from_fifo_505888(s, g2_imu_fifo_mirror, &frame_count);
        if (rc != 0) {
            IMU_ERROR(fn_read_data, G2_FW_SINCE(2, 3, 0, 24, 1111u, G2_FW_SINCE(2, 2, 9, 22, 0x3e5u, G2_FW_SINCE(2, 2, 7, 14, 0x3e4u, 0x3cdu))));
            return (uint32_t)rc;
        }
        g2_imu_samples.frame_count = frame_count;
        rc = inv_imu_adv_parse_fifo_data_5058b2(s, g2_imu_fifo_mirror, frame_count);
        if (rc != 0) {
#if G2_FW_AT_LEAST(2, 2, 7, 14)
            /* 2.2.7.14 0x4a68a6: tracepoint 0x60205 {3, 0, rc, count} (template ROM 0x78e5fc), at
             * most one per 60 clock units (window RAM 0x2007484c). */
            uint32_t n = imu_err_window_hit_4a51b8(&imu_fifo_err_window, 60u);
            if (n != 0u) {
                uint32_t p[4] = {3u, 0u, 0u, 0u};
                p[2] = (uint32_t)rc;
                p[3] = n;
                audio_uart_ring_wear_persist_48eb32(0x60205u, 4u, p);
            }
#endif
            IMU_ERROR(fn_read_data, G2_FW_SINCE(2, 3, 0, 24, 1121u, G2_FW_SINCE(2, 2, 9, 22, 0x3efu, G2_FW_SINCE(2, 2, 7, 14, 0x3eeu, 0x3d0u))));
            return (uint32_t)rc;
        }
        (void)semantic_postprocess_samples();
    }

    rc = 0;
    if (it.edmp_event != 0u) {
        g2_inv_imu_edmp_int_state_t apex;
        g2_inv_imu_edmp_tap_data_t tap;

        audio_uart_buffer_zero(&apex, sizeof apex, 0u);
        rc = inv_imu_edmp_get_int_apex_status_507b00(s, &apex);
        if (rc != 0) {
            IMU_ERROR(fn_read_data, G2_FW_SINCE(2, 3, 0, 24, 1130u, G2_FW_SINCE(2, 2, 9, 22, 0x3f7u, G2_FW_SINCE(2, 2, 7, 14, 0x3f6u, 0x3d8u))));
            return (uint32_t)rc;
        }
        if (g2_imu_tilt_enabled != 0u && apex.b2s != 0u) {
            if (IMU_LOG_ON())
                audio_log_extended(2u, imu_module, imu_path, fn_read_data, G2_FW_SINCE(2, 3, 0, 24, 1132u, G2_FW_SINCE(2, 2, 9, 22, 0x3f9u, G2_FW_SINCE(2, 2, 7, 14, 0x3f8u, 0x3dau))), ev_tilt);
            if (IMU_CLOG_ON())
                (void)compress_log_output(0x08000000u, ev_tilt_short, ev_tilt_short);
        }
#if G2_FW_AT_LEAST(2, 3, 0, 24)
        uint8_t aid_new = 0u;
        if (g2_imu_aid_feature_enabled != 0u && apex.aid_device != 0u) {
            uint8_t st = 0u;
            int r = inv_imu_edmp_aid_get_data_device_508830(s, 0u, &st);
            rc |= r;
            if (r == 0) {
                g2_imu_aid_device_state = st;
                imu_aid_seen_device = 1u;
                aid_new = 1u;
                IMU_AIDStatePrint(g2_imu_aid_device_state, 1u);
            }
        }
        if (g2_imu_aid_feature_enabled != 0u && apex.aid_human != 0u) {
            uint8_t st = 0u;
            int r = inv_imu_edmp_aid_get_data_human_50880a(s, 0u, &st);
            rc |= r;
            if (r == 0) {
                g2_imu_aid_human_state = st;
                imu_aid_seen_human = 1u;
                aid_new = 1u;
                IMU_AIDStatePrint(g2_imu_aid_human_state, 0u);
            }
        }
        if (aid_new != 0u && imu_aid_seen_device != 0u && imu_aid_seen_human != 0u)
            rc |= IMU_AIDStateUpdate(g2_imu_aid_device_state, g2_imu_aid_human_state);
#else
        if (g2_imu_aid_feature_enabled != 0u && apex.aid_device != 0u) {
            rc |= inv_imu_edmp_aid_get_data_device_508830(s, 0u, &aid_state);
            g2_imu_aid_device_state = aid_state;
            IMU_AIDStatePrint(g2_imu_aid_device_state, 1u);
            (void)IMU_AIDStateUpdate(g2_imu_aid_device_state, g2_imu_aid_human_state);
        }
        if (g2_imu_aid_feature_enabled != 0u && apex.aid_human != 0u) {
            rc |= inv_imu_edmp_aid_get_data_human_50880a(s, 0u, &aid_state);
            g2_imu_aid_human_state = aid_state;
            IMU_AIDStatePrint(g2_imu_aid_human_state, 0u);
            (void)IMU_AIDStateUpdate(g2_imu_aid_device_state, g2_imu_aid_human_state);
        }
#endif
        if (g2_imu_tap_enabled != 0u && apex.tap != 0u) {
            rc |= inv_imu_edmp_get_tap_data_507ba2(s, &tap);
            if (rc != 0) {
                IMU_ERROR(fn_read_data, G2_FW_SINCE(2, 3, 0, 24, 1167u, G2_FW_SINCE(2, 2, 9, 22, 0x410u, G2_FW_SINCE(2, 2, 7, 14, 0x40fu, 0x3f1u))));
                return (uint32_t)rc;
            }
            if (tap.num == 2u) {
                if (IMU_LOG_ON())
                    audio_log_extended(2u, imu_module, imu_path, fn_read_data, G2_FW_SINCE(2, 3, 0, 24, 1169u, G2_FW_SINCE(2, 2, 9, 22, 0x412u, G2_FW_SINCE(2, 2, 7, 14, 0x411u, 0x3f3u))),
                                       ev_tap_double);
                if (IMU_CLOG_ON())
                    (void)compress_log_output(0x08000000u, ev_tap_double_short,
                                              ev_tap_double_short);
            } else {
                if (IMU_LOG_ON())
                    audio_log_extended(2u, imu_module, imu_path, fn_read_data, G2_FW_SINCE(2, 3, 0, 24, 1171u, G2_FW_SINCE(2, 2, 9, 22, 0x414u, G2_FW_SINCE(2, 2, 7, 14, 0x413u, 0x3f5u))),
                                       ev_tap_num, tap.num);
                if (IMU_CLOG_ON())
                    (void)compress_log_output(0x08400000u, ev_tap_num_short, ev_tap_num_short,
                                              tap.num);
            }
        }
    }
#if G2_FW_AT_LEAST(2, 3, 0, 24)
    if (g2_imu_aid_feature_enabled != 0u && rc == 0)
        rc = IMU_AIDStationaryConfirmCheck();
#endif
    return (uint32_t)rc;
}

/* Forwards an IMU event to the master-input path when input events are
 * allowed (worn / settings gate). */
#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* 2.2.9.22 DRV_IMUSendUIEvent 0x4b5be4: a dropped event is logged (line 1105). */
static const char fn_send_ui_event[] = "DRV_IMUSendUIEvent"; /* ROM 0x7a8d00 */
static const char ev_dropped[] = "[IMU] event %d dropped by input event check"; /* ROM 0x764c20 */
static const char ev_dropped_short[] = "[sensor_imu][IMU] event %d dropped by input event check"; /* ROM 0x74231c */
#endif
/* 2.3.0.24 DRV_IMUSendUIEvent 0x4b8864: line 1236. */
uint32_t semantic_emit_imu_event(uint32_t event, uint32_t value)
{
    uint16_t role = hub_role_get();
    if (audio_wear_child_46b0ec() == 0u) {
#if G2_FW_AT_LEAST(2, 2, 9, 22)
        if (IMU_LOG_ON())
            audio_log_extended(2u, imu_module, imu_path, fn_send_ui_event, G2_FW_SINCE(2, 3, 0, 24, 1236u, 0x451u), ev_dropped, event);
        if (IMU_CLOG_ON())
            (void)compress_log_output(0x08400000u, ev_dropped_short, ev_dropped_short, event);
#endif
        return 0u;
    }
    (void)audio_uart_master_input_event(role, event, value, 0u);
    return 0u;
}

/* Compass heading from yaw: (yaw + 90) wrapped into 0..359. */
#if !G2_FW_AT_LEAST(2, 3, 0, 24) /* 2.3.0.24: replaced by the float heading 0x4b8e8c (imu_icm45608_fp.c) */
int32_t semantic_normalize_heading(int32_t yaw)
{
    int32_t h = yaw + 90;
    if (h < 0)
        h += 360;
    return h % 360;
}
#endif

/* Hook run for the "dis" IMU user; empty in stock. */
void semantic_noop_sample_callback(void)
{
}

/* Stores the latest {roll, pitch, yaw}. */
void semantic_set_magnetic_vector(const float euler[3])
{
    float *dst = g2_imu_euler;
    dst[0] = euler[0];
    dst[1] = euler[1];
    dst[2] = euler[2];
}

const float *semantic_get_magnetic_vector(void)
{
    return g2_imu_euler;
}

/* "/log/imu_rawdata_HHMMSS.csv" from calendar words 6..8 of the local time. */
void semantic_build_raw_csv_path(char *path, uint32_t size)
{
    uint32_t cal[10];
    g2_log_datetime_now_44a19a(cal);
    (void)g2_audio_dump_snprintf(path, size, csv_path_format, cal[6], cal[7], cal[8]);
}

/* 2.3.0.24 line moves only: DRV_IMUWriteCSVHeader 0x4b9d28, DRV_IMUStartRawDataCollection 0x4b9fc4,
 * DRV_IMUStopRawDataCollection 0x4ba14c, DRV_IMUSaveRawDataToCSV 0x4ba268, DRV_IMUReadWhoAmI 0x4ba33a,
 * DRV_MAGReadWhoAmI 0x4ba3ac, IMU_SetHudStatus 0x4ba434. */
int32_t DRV_IMUWriteCSVHeader(void)
{
    uint32_t written = file_write(csv_header, 1u, g2_log_module_length(csv_header),
                                  g2_imu_csv_file);
    if (written == g2_log_module_length(csv_header))
        return 0;
    if (IMU_LOG_ON())
        audio_log_extended(1u, imu_module, imu_path, fn_csv_header, G2_FW_SINCE(2, 3, 0, 24, 1813u, G2_FW_SINCE(2, 2, 9, 22, 1658u, G2_FW_SINCE(2, 2, 7, 14, 0x62du, 0x60fu))), csv_header_fail);
    if (IMU_CLOG_ON())
        (void)compress_log_output(0x04000000u, csv_header_fail_short, csv_header_fail_short);
    return -1;
}

void DRV_IMUStartRawDataCollection(void)
{
    char path[32];

    if (g2_imu_csv_active != 0u) {
        if (IMU_LOG_ON())
            audio_log_extended(2u, imu_module, imu_path, fn_csv_start, G2_FW_SINCE(2, 3, 0, 24, 1872u, G2_FW_SINCE(2, 2, 9, 22, 1717u, G2_FW_SINCE(2, 2, 7, 14, 0x668u, 0x64au))), csv_already_open);
        if (IMU_CLOG_ON())
            (void)compress_log_output(0x08000000u, csv_already_open_short,
                                      csv_already_open_short);
        DRV_IMUStopRawDataCollection();
    }
    audio_uart_buffer_zero(path, sizeof path, 0u);
    semantic_build_raw_csv_path(path, sizeof path);
    g2_imu_csv_file = file_open(path, csv_mode);
    if (g2_imu_csv_file == NULL) {
        if (IMU_LOG_ON())
            audio_log_extended(1u, imu_module, imu_path, fn_csv_start, G2_FW_SINCE(2, 3, 0, 24, 1883u, G2_FW_SINCE(2, 2, 9, 22, 1728u, G2_FW_SINCE(2, 2, 7, 14, 0x673u, 0x655u))), csv_create_fail,
                               path);
        if (IMU_CLOG_ON())
            (void)compress_log_output(0x04400000u, csv_create_fail_short, csv_create_fail_short,
                                      path);
        return;
    }
    if (DRV_IMUWriteCSVHeader() != 0) {
        if (IMU_LOG_ON())
            audio_log_extended(1u, imu_module, imu_path, fn_csv_start, G2_FW_SINCE(2, 3, 0, 24, 1889u, G2_FW_SINCE(2, 2, 9, 22, 1734u, G2_FW_SINCE(2, 2, 7, 14, 0x679u, 0x65bu))), csv_header_fail);
        if (IMU_CLOG_ON())
            (void)compress_log_output(0x04000000u, csv_header_fail_short, csv_header_fail_short);
        (void)file_close(g2_imu_csv_file);
        return;
    }
    g2_imu_csv_active = 1u;
    g2_imu_csv_lines = 0u;
    g2_imu_csv_start_tick = osKernelGetTickCount();
    if (IMU_LOG_ON())
        audio_log_extended(3u, imu_module, imu_path, fn_csv_start, G2_FW_SINCE(2, 3, 0, 24, 1898u, G2_FW_SINCE(2, 2, 9, 22, 1743u, G2_FW_SINCE(2, 2, 7, 14, 0x682u, 0x664u))), csv_started, path);
    if (IMU_CLOG_ON())
        (void)compress_log_output(0x0c400000u, csv_started_short, csv_started_short, path);
}

void DRV_IMUStopRawDataCollection(void)
{
    if (g2_imu_csv_active == 0u) {
        if (IMU_LOG_ON())
            audio_log_extended(2u, imu_module, imu_path, fn_csv_stop, G2_FW_SINCE(2, 3, 0, 24, 1907u, G2_FW_SINCE(2, 2, 9, 22, 0x6d8u, G2_FW_SINCE(2, 2, 7, 14, 0x68bu, 0x66du))), csv_not_open);
        if (IMU_CLOG_ON())
            (void)compress_log_output(0x08000000u, csv_not_open_short, csv_not_open_short);
        return;
    }
    g2_imu_csv_active = 0u;
    if (file_close(g2_imu_csv_file) != 0) {
        if (IMU_LOG_ON())
            audio_log_extended(1u, imu_module, imu_path, fn_csv_stop, G2_FW_SINCE(2, 3, 0, 24, 1914u, G2_FW_SINCE(2, 2, 9, 22, 0x6dfu, G2_FW_SINCE(2, 2, 7, 14, 0x692u, 0x674u))), csv_close_fail);
        if (IMU_CLOG_ON())
            (void)compress_log_output(0x04000000u, csv_close_fail_short, csv_close_fail_short);
    } else {
        if (IMU_LOG_ON())
            audio_log_extended(3u, imu_module, imu_path, fn_csv_stop, G2_FW_SINCE(2, 3, 0, 24, 1916u, G2_FW_SINCE(2, 2, 9, 22, 0x6e1u, G2_FW_SINCE(2, 2, 7, 14, 0x694u, 0x676u))), csv_stopped,
                               g2_imu_csv_lines);
        if (IMU_CLOG_ON())
            (void)compress_log_output(0x0c400000u, csv_stopped_short, csv_stopped_short,
                                      g2_imu_csv_lines);
    }
    g2_imu_csv_file = NULL;
    g2_imu_csv_start_tick = 0u;
    g2_imu_csv_lines = 0u;
}

/* Appends every parsed sample of the batch; stops after two minutes. */
void DRV_IMUSaveRawDataToCSV(void)
{
    uint32_t i;

    if (g2_imu_csv_active == 0u)
        return;
    if (osKernelGetTickCount() - g2_imu_csv_start_tick >= imu_csv_time_limit_ms) {
        if (IMU_LOG_ON())
            audio_log_extended(3u, imu_module, imu_path, fn_csv_save, G2_FW_SINCE(2, 3, 0, 24, 1939u, G2_FW_SINCE(2, 2, 9, 22, 0x6f8u, G2_FW_SINCE(2, 2, 7, 14, 0x6abu, 0x68du))), csv_time_limit);
        if (IMU_CLOG_ON())
            (void)compress_log_output(0x0c000000u, csv_time_limit_short, csv_time_limit_short);
        DRV_IMUStopRawDataCollection();
        return;
    }
    for (i = 0u; i < g2_imu_samples.count; i++) {
        const g2_imu_sample_t *r = &g2_imu_samples.sample[i];
        (void)DRV_IMUWriteCSVDataLine(r->tick, r->accel, r->gyro, r->mag, r->euler,
                                      (uint8_t)(r->flags & 1u),
                                      (uint8_t)((r->flags >> 1) & 1u),
                                      (uint8_t)((r->flags >> 3) & 1u));
    }
}

/* 2.2.9.22 0x4b757e: log line 1811 only. */
int32_t DRV_IMUReadWhoAmI(uint32_t *id)
{
    uint8_t who;
    int rc;

    if (id == NULL)
        return -1;
    who = 0u;
    rc = inv_imu_get_who_am_i_505fbe(&g2_imu_device, &who);
    if (rc != 0) {
        if (IMU_LOG_ON())
            audio_log_extended(1u, imu_module, imu_path, fn_imu_whoami, G2_FW_SINCE(2, 3, 0, 24, 1966u, G2_FW_SINCE(2, 2, 9, 22, 0x713u, G2_FW_SINCE(2, 2, 7, 14, 0x6c6u, 0x6a8u))), imu_whoami_fail,
                               rc);
        if (IMU_CLOG_ON())
            (void)compress_log_output(0x04400000u, imu_whoami_fail_short, imu_whoami_fail_short,
                                      rc);
        return rc;
    }
    *id = who;
    return 0;
}

/* 2.2.9.22 0x4b75f0: log line 1826 only. */
int32_t DRV_MAGReadWhoAmI(uint32_t *id)
{
    uint8_t who;
    int rc;

    if (id == NULL)
        return -1;
    who = 0u;
    rc = invn_mag_get_whoami_508a4e(&who);
    if (rc != 0) {
        if (IMU_LOG_ON())
            audio_log_extended(1u, imu_module, imu_path, fn_mag_whoami, G2_FW_SINCE(2, 3, 0, 24, 1981u, G2_FW_SINCE(2, 2, 9, 22, 0x722u, G2_FW_SINCE(2, 2, 7, 14, 0x6d5u, 0x6b7u))), mag_whoami_fail,
                               rc);
        if (IMU_CLOG_ON())
            (void)compress_log_output(0x04400000u, mag_whoami_fail_short, mag_whoami_fail_short,
                                      rc);
        return rc;
    }
    *id = who;
    return 0;
}

uint32_t semantic_get_state_20074674(void) { return g2_imu_headup_open; }
uint32_t semantic_get_state_20074678(void) { return g2_imu_compass_open; }
uint32_t semantic_get_state_2007467c(void) { return g2_imu_dis_open; }
uint32_t semantic_get_state_20074680(void) { return g2_imu_type5_open; }
#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* 2.2.9.22 IMU_SetHudStatus 0x4b7678: a change restarts the head-up diagnostic window; logs line 1857. */
static const char fn_set_hud[] = "IMU_SetHudStatus"; /* ROM 0x7a8d50 */
static const char hud_detect[] = "[IMU] HUD detect %s"; /* ROM 0x7a8d64 */
static const char hud_detect_short[] = "[sensor_imu][IMU] HUD detect %s"; /* ROM 0x788108 */
static const char hud_enabled[] = "enabled"; /* ROM 0x7b7710 */
static const char hud_disabled[] = "disabled"; /* ROM 0x7b4958 */
void semantic_set_state_20074674(uint32_t open)
{
    if (g2_imu_headup_open != open)
        g2_imu_headup_window_reset = 1u;
    g2_imu_headup_open = open;
    if (IMU_LOG_ON())
        audio_log_extended(3u, imu_module, imu_path, fn_set_hud, G2_FW_SINCE(2, 3, 0, 24, 2012u, 0x741u), hud_detect,
                           open != 0u ? hud_enabled : hud_disabled);
    if (IMU_CLOG_ON())
        (void)compress_log_output(0x0c400000u, hud_detect_short, hud_detect_short,
                                  open != 0u ? hud_enabled : hud_disabled);
}
#else
void semantic_set_state_20074674(uint32_t open) { g2_imu_headup_open = open; }
#endif
void semantic_set_state_20074678(uint32_t open) { g2_imu_compass_open = open; }
void semantic_set_state_2007467c(uint32_t open) { g2_imu_dis_open = open; }
uint32_t semantic_get_flag_20074fdc(void) { return g2_imu_compass_calibrated; }
void semantic_set_state_20074680(uint32_t open) { g2_imu_type5_open = open; }
