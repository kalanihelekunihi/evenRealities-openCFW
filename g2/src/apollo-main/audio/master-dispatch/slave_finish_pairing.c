#include <stdint.h>
#include "g2_trace_compact.h"
#include "g2_fw_version.h"

extern uint8_t audio_ble_subsystem_link_state_200719c8[];
extern void audio_ble_master_pair_event_4bb098(const void *, uint8_t);
#if G2_FW_AT_LEAST(2, 2, 10, 10)
extern const uint8_t *audio_ble_dm_conn_peer_address(const uint8_t *);    /* AppDbGetPeerAddr? 2.2.10.10 0x4840a4 */
extern uint8_t audio_ble_dm_conn_address_type(const uint8_t *);           /* 2.2.10.10 0x4840ac */
extern void APP_BleSlaveUnpairRetryCancel(uint8_t type, const uint8_t *addr); /* 2.2.10.10 0x472126 */
#endif

#if G2_FW_AT_LEAST(2, 2, 7, 14)
/* 2.2.7.14 AppDbValidateRecord 0x47bc04 reports whether the bond reached NVM. */
extern uint8_t audio_ble_master_pair_state_47a49c(uint32_t, uint8_t);
extern uint32_t audio_ble_hci_vendor_log_enabled_4c9c50(void);  /* 2.2.7.14 0x4ce384 */
extern int32_t audio_l2c_strncmp(const char *, const char *, uint32_t); /* 2.2.7.14 0x44b920 */
extern uint32_t audio_log_flags(void);                          /* 0x43d0ce */
extern void audio_log_extended(uint8_t, const char *, const char *, const char *,
                               uint32_t, const char *, ...);    /* elog_output 0x43d574 */
extern void audio_ble_wsf_trace(const char *, ...);             /* WsfTrace 2.2.7.14 0x52fb78 */

static const char error_label[] = "ERR";   /* 2.2.7.14 0x4b5e58 */
static const char info_label[] = "INFO";   /* ROM 0x7950bc */
static const char warn_label[] = "WARN";   /* ROM 0x7950b4 */
static const char app_label[] = "APP";     /* 2.2.7.14 0x4b5e5c */
static const char hci_label[] = "HCI";     /* 2.2.7.14 0x4b5f6c */
static const char not_persisted_msg[] =
    "appSecPairCmpl: bond NOT persisted to NVM - bonding rolled back"; /* ROM 0x710af4 */
static const char function_name[] = "appSecPairCmpl"; /* ROM 0x78d56c */
static const char source_path[] =                      /* ROM 0x6e10b0 */
    G2_STOCK_ROOT "\\third_party\\cordio\\ble-profiles\\sources\\apps\\app\\app_slave.c";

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
            audio_log_extended(level, app_label, source_path, function_name, G2_FW_SINCE(2, 2, 10, 10, 1251u, G2_FW_SINCE(2, 2, 9, 22, 0x48cu, 0x421u)),
                               not_persisted_msg);
        if (level == 1u)
            G2_TRACE_COMPACT_L1(not_persisted_msg);
    } else if (audio_ble_hci_vendor_log_enabled_4c9c50() == 0u ||
               audio_l2c_strncmp(app_label, hci_label, 3u) != 0) {
        audio_ble_wsf_trace(warn_label, not_persisted_msg);
    }
}

/* 2.2.9.22 appSecPairCmpl 0x4C5320: compact ERR record (G2_TRACE_COMPACT_L1) and line 1164 only. */
/* Stock 0x4b3aa8 appSecPairCmpl, 2.2.7.14 0x4b5bc4: when the bond is not persisted the record
 * pointer, row+5 and row+7 are cleared (0x4b5d02); the 0x54 link-state reset (helper 0x4b6ac0)
 * and the pair-event callback then only run while row+5 is still set. */
void audio_ble_slave_finish_4b3aa8(const void *message, void *record)
{
    volatile uint8_t *row = (volatile uint8_t *)record;
    volatile uint32_t *db_rec = (volatile uint32_t *)record;
    if (row[7] == 0u)
        return;
    row[5] = (*db_rec != 0u) ? 1u : 0u;
#if G2_FW_AT_LEAST(2, 2, 10, 10)
    /* 2.2.10.10 0x4c7436: re-pairing the peer of a pending [UNPAIR] bond-clear retry cancels it. */
    if (*db_rec != 0u) {
        const uint8_t *peer = audio_ble_dm_conn_peer_address((const uint8_t *)(uintptr_t)*db_rec);
        APP_BleSlaveUnpairRetryCancel(audio_ble_dm_conn_address_type((const uint8_t *)(uintptr_t)*db_rec), peer);
        if (audio_ble_master_pair_state_47a49c(*db_rec, row[11]) == 0u) {
            log_not_persisted();
            *db_rec = 0u;
            row[5] = 0u;
            row[7] = 0u;
        }
    }
#else
    if (*db_rec != 0u &&
        audio_ble_master_pair_state_47a49c(*db_rec, row[11]) == 0u) {
        log_not_persisted();
        *db_rec = 0u;
        row[5] = 0u;
        row[7] = 0u;
    }
#endif
    if (row[5] != 0u)
        audio_ble_subsystem_link_state_200719c8[0x54u] = 0u;
    if (audio_ble_subsystem_link_state_200719c8[0x5du] == 1u)
        row[9] = 1u;
    if (row[5] != 0u && *db_rec != 0u)
        audio_ble_master_pair_event_4bb098(message, row[4]);
}
#else
extern void audio_ble_master_pair_state_47a49c(uint32_t, uint8_t);

/* Native 0x4b3aa8. Its 0x4b467c helper writes subsystem offset 0x54. */
void audio_ble_slave_finish_4b3aa8(const void *message, void *record)
{
    volatile uint8_t *row = (volatile uint8_t *)record;
    if (row[7] == 0u)
        return;
    row[5] = 1u;
    uint32_t handle = *(volatile uint32_t *)record;
    if (handle != 0u)
        audio_ble_master_pair_state_47a49c(handle, row[11]);
    audio_ble_subsystem_link_state_200719c8[0x54u] = 0u;
    if (audio_ble_subsystem_link_state_200719c8[0x5du] == 1u)
        row[9] = 1u;
    handle = *(volatile uint32_t *)record;
    if (handle != 0u)
        audio_ble_master_pair_event_4bb098(message, row[4]);
}
#endif
