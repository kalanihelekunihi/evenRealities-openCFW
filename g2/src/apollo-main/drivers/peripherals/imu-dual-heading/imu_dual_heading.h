/* Dual-side compass heading (2.3.0.24 imu_dual_heading.c), the interface DRV_IMUCheckCompassEvent uses. */
#ifndef G2_IMU_DUAL_HEADING_H
#define G2_IMU_DUAL_HEADING_H
#include <stdint.h>

/* Heading sample: the local one from DRV_IMUCheckCompassEvent, the peer one from a sample packet. */
typedef struct {
    uint32_t tick;      /* +0 sample time */
    int32_t heading;    /* +4 cdeg */
    uint8_t valid;      /* +8 */
    uint8_t mag_valid;  /* +9 */
    uint8_t calibrated; /* +10 */
    uint8_t accuracy;   /* +11 */
    uint8_t anomaly;    /* +12 */
} dual_heading_sample_t;
_Static_assert(sizeof(dual_heading_sample_t) == 16, "sample");

/* 2.3.0.24 0x523a6e: returns 1 with the fused heading (cdeg) in *out on the master. */
uint8_t IMU_DualHeadingProcessLocal(const dual_heading_sample_t *local, int32_t *out);

#endif
