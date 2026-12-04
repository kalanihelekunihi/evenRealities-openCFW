/* Compact-log output switches, stock
 * D:\01_workspace\s200_ap510b_iar_git\platform\service\compress_log\core\compress_log.c.
 * Native 0x43d0c8..0x43d0cd and 0x43d0d4..0x43d0d9 (shared literal pool
 * 0x43d13c..0x43d143 with compress_log_core.c).
 *
 * Byte RAM 0x20004543 is the log output mask read by audio_log_flags 0x43d0ce:
 * bit 1 = extended elog line, bit 0 / bit 2 = compact record. Factory mode
 * (0x4c953e) sets it to 3. Byte RAM 0x20004544 is the compact-log level
 * threshold read by audio_log_level 0x43d0da; the UART log-level command
 * (0x4592dc) writes it together with elog_set_filter_lvl. */
#include <stdint.h>

extern volatile uint8_t g2_log_output_flags; /* RAM 0x20004543 */
extern volatile uint8_t audio_log_policy_byte; /* RAM 0x20004544 */

void compress_log_set_output_flags_43d0c8(uint8_t flags)
{
    g2_log_output_flags = flags;
}

void compress_log_set_level_43d0d4(uint8_t level)
{
    audio_log_policy_byte = level;
}

#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* 2.2.9.22 0x43d760 (new): rate limit for the compact WARN records the cordio trace macros
 * now emit (127 call sites). Not in an ISR; at most 2 records per 30 s sliding window, the
 * rest are counted in `dropped` (saturating). State RAM 0x20075f74 {ts[2], count @8,
 * dropped @12}. Returns 1 when the caller may emit the record. */
extern void vPortEnterCritical(void);         /* 2.2.9.22 0x443ce0 */
extern void vPortExitCritical(void);          /* 2.2.9.22 0x443cf8 */
extern uint32_t osKernelGetTickCount(void);   /* 2.2.9.22 0x442880 */

#define LOG_RATE_WINDOW_MS 30000u
#define LOG_RATE_MAX 2u

static struct {
    uint32_t ts[LOG_RATE_MAX];
    uint8_t count;
    uint32_t dropped;
} g2_log_rate_20075f74;

uint8_t compress_log_rate_allow_43d760(void)
{
    uint32_t ipsr;
    __asm volatile("mrs %0, ipsr" : "=r"(ipsr));
    if (ipsr != 0u)
        return 0u;
    vPortEnterCritical();
    uint32_t now = osKernelGetTickCount();
    uint8_t kept = 0u;
    for (uint8_t i = 0u; i < g2_log_rate_20075f74.count; i++) {
        if (now - g2_log_rate_20075f74.ts[i] < LOG_RATE_WINDOW_MS)
            g2_log_rate_20075f74.ts[kept++] = g2_log_rate_20075f74.ts[i];
    }
    g2_log_rate_20075f74.count = kept;
    uint8_t ok;
    if (kept < LOG_RATE_MAX) {
        if (g2_log_rate_20075f74.count < LOG_RATE_MAX) {
            g2_log_rate_20075f74.ts[g2_log_rate_20075f74.count] = now;
            g2_log_rate_20075f74.count++;
        } else {
            g2_log_rate_20075f74.ts[0] = g2_log_rate_20075f74.ts[1];
            g2_log_rate_20075f74.ts[1] = now;
        }
        ok = 1u;
    } else {
        if (g2_log_rate_20075f74.dropped != 0xffffffffu)
            g2_log_rate_20075f74.dropped++;
        ok = 0u;
    }
    vPortExitCritical();
    return ok;
}
#endif
