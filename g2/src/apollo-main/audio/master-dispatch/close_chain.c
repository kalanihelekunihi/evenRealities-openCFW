#include <stdint.h>
#include "../../include/g2_fw_version.h"

extern void audio_ble_master_close_child_479b74(uint32_t);
extern void audio_ble_master_close_child_47b730(uint32_t);

/* Native 0x47a47c. Preserve each byte write before the ordered calls. */
void audio_ble_master_child_47a47c(uint32_t handle)
{
    volatile uint8_t *record = (volatile uint8_t *)(uintptr_t)handle;
    record[0x2f] = 0u;
    record[0x30] = 0u;
    audio_ble_master_close_child_479b74(handle);
    audio_ble_master_close_child_47b730(handle);
}

#if G2_FW_AT_LEAST(2, 2, 7, 14)
extern uint8_t app_db_delete_record(uint8_t *);   /* AppDbDeleteRecord 0x47bb48 */
extern uint32_t audio_log_flags(void);            /* 0x43d0ce */
extern void audio_log_extended(uint8_t, const char *, const char *, const char *,
                               uint32_t, const char *, ...);  /* elog_output 0x43d574 */
extern uint32_t compressed_log_output(uint32_t, const char *, const char *, ...); /* 0x43ce9e */

static const char check_module[] = "ble.smpdb";                 /* ROM 0x7925ec */
static const char check_source[] =                              /* ROM 0x6df274 */
    G2_STOCK_ROOT "\\third_party\\cordio\\ble-profiles\\sources\\apps\\app\\common\\app_db.c";
static const char check_function[] = "AppDbCheckValidRecord";   /* ROM 0x77d194 */
static const char check_parked[] =                              /* ROM 0x6dd41c */
    "AppDbCheckValidRecord: NVM invalidation of unvalidated record not confirmed - slot parked for boot-time recycle";
static const char check_parked_short[] =                        /* ROM 0x65430c */
    "[ble.smpdb]AppDbCheckValidRecord: NVM invalidation of unvalidated record not confirmed - slot parked for boot-time recycle";

/* 2.2.7.14 AppDbCheckValidRecord 0x47be20 (was 0x47a5c0): an unvalidated record is deleted through
 * AppDbDeleteRecord; when its NVM invalidation is not confirmed, log line 0x444 (level 2).
 * 2.2.9.22 0x48237c: log line 1441 only. */
void audio_ble_master_child_47a5c0(uint32_t handle)
{
    uint8_t *record = (uint8_t *)(uintptr_t)handle;
    if (record[0x30] != 0u || app_db_delete_record(record) != 0u)
        return;
    if ((audio_log_flags() & 2u) != 0u)
        audio_log_extended(2u, check_module, check_source, check_function, G2_FW_SINCE(2, 2, 10, 10, 1460u, G2_FW_SINCE(2, 2, 9, 22, 0x5a1u, 0x444u)), check_parked);
    if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
        (void)compressed_log_output(0x08000000u, check_parked_short, check_parked_short);
}
#else
/* Native 0x47a5c0. */
void audio_ble_master_child_47a5c0(uint32_t handle)
{
    volatile uint8_t *record = (volatile uint8_t *)(uintptr_t)handle;
    if (record[0x30] == 0u)
        audio_ble_master_child_47a47c(handle);
}
#endif
