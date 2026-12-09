/* HUB_IMUCalibParaInit, stock D:\01_workspace\s200_ap510b_iar_git\platform\sensor_hub\sensor_hub.c.
 * Native 0x4a6bce..0x4a6d26 (literals in pool 0x4a73a4..0x4a73af).
 * Split from sensor_hub.c because the float -> double log arguments need the
 * VFP profile (g2-apollo-main-3).
 *
 * Reads the 0x44-byte NVDB sensor calibration record (two 3-word vectors at
 * +4/+0x10, then the 3x3 mounting matrix at +0x1c) and installs the matrix in
 * the IMU driver as Q14/Q30 caches. Message 3 re-runs it. */
#include <stdint.h>
#include "sensor_hub.h"

extern void audio_uart_lv_memzero_48949c(void *dst, uint32_t len);
extern int32_t nvdbSensorCaldataAgRead(float accel[3], float gyro[3], float matrix[9]);
extern int32_t semantic_set_orientation_matrix(const float accel[3], const float gyro[3],
                                               const float matrix[9]);

static const char hub_module[] = "sensor_hub"; /* ROM 0x78bde0 */
static const char hub_path[] = G2_STOCK_ROOT "\\platform\\sensor_hub\\sensor_hub.c"; /* ROM 0x6fc974 */
static const char fn_calib[] = "HUB_IMUCalibParaInit"; /* ROM 0x77b224 */
static const char calib_text[] = "IMU Calib Para Init: calibMatrix = %f, %f, %f, %f, %f, %f, %f, %f, %f"; /* ROM 0x6fc9bc */
static const char calib_short[] = "[sensor_hub]IMU Calib Para Init: calibMatrix = %f, %f, %f, %f, %f, %f, %f, %f, %f"; /* ROM 0x6e9a48 */

#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* 2.2.9.22 0x4b7d72: the nine-value calibMatrix line is replaced by the NVDB read result plus one line
 * each for the accel/gyro vectors and the three matrix rows (lines 306..311). */
static const char ret_text[] = "IMU Calib Para Init: nvdb ret = %u"; /* 2.2.9.22 ROM 0x7806fc */
static const char ret_short[] = "[sensor_hub]IMU Calib Para Init: nvdb ret = %u"; /* 2.2.9.22 ROM 0x75cc78 */
static const char acc_text[] = "IMU Calib acc = %f, %f, %f"; /* 2.2.9.22 ROM 0x799180 */
static const char acc_short[] = "[sensor_hub]IMU Calib acc = %f, %f, %f"; /* 2.2.9.22 ROM 0x7745b8 */
static const char gyr_text[] = "IMU Calib gyr = %f, %f, %f"; /* 2.2.9.22 ROM 0x79919c */
static const char gyr_short[] = "[sensor_hub]IMU Calib gyr = %f, %f, %f"; /* 2.2.9.22 ROM 0x7745e0 */
static const char m0_text[] = "IMU Calib matrix[0] = %f, %f, %f"; /* 2.2.9.22 ROM 0x780720 */
static const char m0_short[] = "[sensor_hub]IMU Calib matrix[0] = %f, %f, %f"; /* 2.2.9.22 ROM 0x75cca8 */
static const char m1_text[] = "IMU Calib matrix[1] = %f, %f, %f"; /* 2.2.9.22 ROM 0x780744 */
static const char m1_short[] = "[sensor_hub]IMU Calib matrix[1] = %f, %f, %f"; /* 2.2.9.22 ROM 0x75ccd8 */
static const char m2_text[] = "IMU Calib matrix[2] = %f, %f, %f"; /* 2.2.9.22 ROM 0x780768 */
static const char m2_short[] = "[sensor_hub]IMU Calib matrix[2] = %f, %f, %f"; /* 2.2.9.22 ROM 0x75cd08 */

static void calib_log3(uint32_t line, const char *text, const char *short_text, const float *v) {
    if ((audio_log_flags() & 2u) != 0u)
        audio_log_extended(3u, hub_module, hub_path, fn_calib, line, text,
                           (double)v[0], (double)v[1], (double)v[2]);
    if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
        (void)compress_log_output(0x0cc00000u, short_text, short_text,
                                  (double)v[0], (double)v[1], (double)v[2]);
}

void HUB_IMUCalibParaInit(void) {
    float accel[3] = {0.0f, 0.0f, 0.0f};
    float gyro[3] = {0.0f, 0.0f, 0.0f};
    float m[9];
    uint32_t ret;
    audio_uart_lv_memzero_48949c(m, sizeof m);
    ret = (uint32_t)nvdbSensorCaldataAgRead(accel, gyro, m);
    (void)semantic_set_orientation_matrix(accel, gyro, m);
    if ((audio_log_flags() & 2u) != 0u)
        audio_log_extended(3u, hub_module, hub_path, fn_calib, G2_FW_SINCE(2, 3, 0, 24, 346u, 306u), ret_text, ret);
    if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
        (void)compress_log_output(0x0c400000u, ret_short, ret_short, ret);
    calib_log3(G2_FW_SINCE(2, 3, 0, 24, 347u, 307u), acc_text, acc_short, accel);
    calib_log3(G2_FW_SINCE(2, 3, 0, 24, 348u, 308u), gyr_text, gyr_short, gyro);
    calib_log3(G2_FW_SINCE(2, 3, 0, 24, 349u, 309u), m0_text, m0_short, &m[0]);
    calib_log3(G2_FW_SINCE(2, 3, 0, 24, 350u, 310u), m1_text, m1_short, &m[3]);
    calib_log3(G2_FW_SINCE(2, 3, 0, 24, 351u, 311u), m2_text, m2_short, &m[6]);
}
#else
void HUB_IMUCalibParaInit(void) {
    float accel[3] = {0.0f, 0.0f, 0.0f}; /* sp+0x5c */
    float gyro[3] = {0.0f, 0.0f, 0.0f};  /* sp+0x50 */
    float m[9];                          /* sp+0x68 */
    audio_uart_lv_memzero_48949c(m, sizeof m);
    (void)nvdbSensorCaldataAgRead(accel, gyro, m);
    (void)semantic_set_orientation_matrix(accel, gyro, m);
    if ((audio_log_flags() & 2u) != 0u)
        audio_log_extended(3u, hub_module, hub_path, fn_calib, 315u, calib_text,
                           (double)m[0], (double)m[1], (double)m[2], (double)m[3],
                           (double)m[4], (double)m[5], (double)m[6], (double)m[7],
                           (double)m[8]);
    if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
        (void)compress_log_output(0x0e400000u, calib_short, calib_short,
                                  (double)m[0], (double)m[1], (double)m[2], (double)m[3],
                                  (double)m[4], (double)m[5], (double)m[6], (double)m[7],
                                  (double)m[8]);
}
#endif
