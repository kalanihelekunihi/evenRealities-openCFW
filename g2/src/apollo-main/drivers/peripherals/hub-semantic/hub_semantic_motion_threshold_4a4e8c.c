/* Stock semantic_set_motion_threshold, 0x4a4e8c..0x4a4ec0.
 * 2.2.9.22: DRV_IMUHUDParameterConfig 0x4b5aec..0x4b5bd4 (imu_icm45608.c), same store and sine, plus the
 * head-up window reset flag, a config log (line 1079) and an out-of-range warning (line 1081). */
/* 2.3.0.24 DRV_IMUHUDParameterConfig 0x4b8760: lines 1210/1212. */
#include <stdint.h>
#include "../../../include/g2_fw_version.h"

uint32_t audio_hub_motion_threshold_cell = 25u; /* stock RAM 0x20000e64 (.data) = 25, power-on default head-up pitch threshold (deg) */
float audio_hub_motion_threshold_sine_cell; /* stock RAM 0x200731a8 */

extern __attribute__((pcs("aapcs-vfp"))) float
audio_uart_float_trig_mode1_50968c(float angle);

#if G2_FW_AT_LEAST(2, 2, 9, 22)
extern uint8_t g2_imu_headup_window_reset; /* 2.2.9.22 RAM 0x20004d90 (imu_data.c) */
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t, const char *, const char *, const char *,
                               uint32_t, const char *, ...);
extern uint32_t compress_log_output(uint32_t, const char *, const char *, ...);

static const char hud_module[] = "sensor_imu";
static const char hud_path[] = G2_STOCK_ROOT "\\driver\\sensor\\imu\\imu_icm45608.c";
static const char hud_fn[] = "DRV_IMUHUDParameterConfig"; /* ROM 0x794384 */
static const char hud_cfg[] = "[IMU] HUD param config: threshold=%d, acc_z_threshold=%.3f"; /* ROM 0x736fc8 */
static const char hud_cfg_short[] =
    "[sensor_imu][IMU] HUD param config: threshold=%d, acc_z_threshold=%.3f"; /* ROM 0x719394 */
static const char hud_range[] =
    "[IMU] HUD threshold %d out of normal range, check head_up_angle calibration"; /* ROM 0x711758 */
static const char hud_range_short[] =
    "[sensor_imu][IMU] HUD threshold %d out of normal range, check head_up_angle calibration"; /* ROM 0x6ff15c */
#endif

uint32_t audio_hub_semantic_motion_threshold_4a4e8c(uint32_t threshold)
{
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    g2_imu_headup_window_reset = 1u;
#endif
    audio_hub_motion_threshold_cell = threshold;
    double radians = ((double)(int32_t)threshold *
                      0x1.921fb54442eeap+1) / 180.0;
    float angle = (float)radians;
    audio_hub_motion_threshold_sine_cell =
        audio_uart_float_trig_mode1_50968c(angle);
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    if (audio_log_flags() & 2u)
        audio_log_extended(3u, hud_module, hud_path, hud_fn, G2_FW_SINCE(2, 3, 0, 24, 1210u, 1079u), hud_cfg, (int32_t)threshold,
                           (double)audio_hub_motion_threshold_sine_cell);
    if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
        (void)compress_log_output(0x0c800000u, hud_cfg_short, hud_cfg_short, (int32_t)threshold,
                                  (double)audio_hub_motion_threshold_sine_cell);
    if (threshold - 1u >= 90u) {
        if (audio_log_flags() & 2u)
            audio_log_extended(2u, hud_module, hud_path, hud_fn, G2_FW_SINCE(2, 3, 0, 24, 1212u, 1081u), hud_range, (int32_t)threshold);
        if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
            (void)compress_log_output(0x08400000u, hud_range_short, hud_range_short, (int32_t)threshold);
    }
#endif
    return 0u;
}
