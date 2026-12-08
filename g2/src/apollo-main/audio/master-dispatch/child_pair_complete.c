#include <stdint.h>
#include "g2_trace_compact.h"
#include "g2_fw_version.h"

extern void audio_ble_master_pair_event_4bb098(const void *, uint8_t);

#if G2_FW_AT_LEAST(2, 2, 7, 14)
/* 2.2.7.14 AppDbValidateRecord 0x47bc04 reports whether the bond reached NVM. */
extern uint8_t audio_ble_master_pair_state_47a49c(uint32_t, uint8_t);
extern uint32_t audio_ble_hci_vendor_log_enabled_4c9c50(void);  /* 2.2.7.14 0x4ce384 */
extern int32_t audio_l2c_strncmp(const char *, const char *, uint32_t); /* 2.2.7.14 0x44b920 */
extern uint32_t audio_log_flags(void);                          /* 0x43d0ce */
extern void audio_log_extended(uint8_t, const char *, const char *, const char *,
                               uint32_t, const char *, ...);    /* elog_output 0x43d574 */
extern void audio_ble_wsf_trace(const char *, ...);             /* WsfTrace 2.2.7.14 0x52fb78 */

static const char error_label[] = "ERR";   /* 2.2.7.14 0x508554 */
static const char info_label[] = "INFO";   /* ROM 0x795094 */
static const char warn_label[] = "WARN";   /* ROM 0x79509c */
static const char app_label[] = "APP";     /* 2.2.7.14 0x508558 */
static const char hci_label[] = "HCI";     /* 2.2.7.14 0x508550 */
static const char not_persisted_msg[] =
    "appMasterSecPairCmpl: bond NOT persisted to NVM - bonding rolled back"; /* ROM 0x6ff82c */
static const char function_name[] = "appMasterSecPairCmpl"; /* ROM 0x77d53c */
static const char source_path[] =                            /* ROM 0x6e0fe8 */
    G2_STOCK_ROOT "\\third_party\\cordio\\ble-profiles\\sources\\apps\\app\\app_master.c";

static void log_not_persisted(void)
{
    uint8_t level = 0u;
    if (audio_ble_hci_vendor_log_enabled_4c9c50() != 0u &&
        audio_l2c_strncmp(warn_label, error_label, 3u) == 0)
        level = 1u;
    else if (audio_ble_hci_vendor_log_enabled_4c9c50() != 0u &&
             audio_l2c_strncmp(warn_label, warn_label, 4u) == 0)
        level = 2u;
    else if (audio_ble_hci_vendor_log_enabled_4c9c50() != 0u &&
             audio_l2c_strncmp(warn_label, info_label, 4u) == 0)
        level = 3u;
    else if (audio_ble_hci_vendor_log_enabled_4c9c50() != 0u)
        level = 4u;

    if (level != 0u) {
        if ((audio_log_flags() & 2u) != 0u)
            audio_log_extended(level, app_label, source_path, function_name, 0x1f5u,
                               not_persisted_msg);
        if (level == 1u)
            G2_TRACE_COMPACT_L1(not_persisted_msg);
    } else if (audio_ble_hci_vendor_log_enabled_4c9c50() == 0u ||
               audio_l2c_strncmp(app_label, hci_label, 3u) != 0) {
        audio_ble_wsf_trace(warn_label, not_persisted_msg);
    }
}

/* Stock 0x5038da appMasterSecPairCmpl, 2.2.7.14 0x5083ee: when the bond is not persisted the
 * connection's database record is dropped (row+0 and row+5 cleared, 0x50852c) and the
 * pair-event callback is skipped. The pending flag is cleared on every path. */
void audio_ble_master_event_5038da(const void *message, void *record)
{
    const uint8_t *bytes = (const uint8_t *)message;
    volatile uint8_t *row = (volatile uint8_t *)record;
    volatile uint32_t *db_rec = (volatile uint32_t *)record;
    if ((bytes[4] & 1u) != 0u) {
        row[5] = (*db_rec != 0u) ? 1u : 0u;
        if (*db_rec != 0u &&
            audio_ble_master_pair_state_47a49c(*db_rec, row[11]) == 0u) {
            log_not_persisted();
            *db_rec = 0u;
            row[5] = 0u;
        }
        if (row[5] != 0u && *db_rec != 0u)
            audio_ble_master_pair_event_4bb098(message, row[4]);
    }
    row[8] = 0u;
}
#else
extern void audio_ble_master_pair_state_47a49c(uint32_t, uint8_t);

/* 2.2.9.22 appMasterSecPairCmpl 0x517E92: compact ERR record (G2_TRACE_COMPACT_L1) only. */
/* Native 0x5038da. The pending flag is cleared on every path. */
void audio_ble_master_event_5038da(const void *message, void *record)
{
    const uint8_t *bytes = (const uint8_t *)message;
    volatile uint8_t *row = (volatile uint8_t *)record;
    if ((bytes[4] & 1u) != 0u) {
        row[5] = 1u;
        uint32_t handle = *(volatile uint32_t *)record;
        if (handle != 0u)
            audio_ble_master_pair_state_47a49c(handle, row[11]);
        handle = *(volatile uint32_t *)record;
        if (handle != 0u)
            audio_ble_master_pair_event_4bb098(message, row[4]);
    }
    row[8] = 0u;
}
#endif
