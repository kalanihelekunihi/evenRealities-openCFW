#include <stdint.h>
#include "../../include/g2_fw_version.h"

extern uint32_t audio_ble_pair_timestamp_counter_20074344;
#if G2_FW_AT_LEAST(2, 2, 9, 22)
extern uint32_t app_db_next_timestamp(void); /* _dbNextTimestamp 2.2.9.22 0x47f518 */
#define APP_DB_NEXT_STAMP() app_db_next_timestamp()
#else
#define APP_DB_NEXT_STAMP() (++audio_ble_pair_timestamp_counter_20074344)
#endif
extern uint32_t audio_ble_privacy_rewrite_record(uint8_t *);
extern uint8_t audio_ble_pair_record_validate(uint8_t *);
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t, const char *, const char *, const char *,
                               uint32_t, const char *, ...);
extern uint32_t compressed_log_output(uint32_t, const char *, const char *, ...);

static const char module[] = "ble.smpdb";
static const char path[] =
    G2_STOCK_ROOT "\\third_party\\cordio\\ble-profiles\\sources\\apps\\app\\common\\app_db.c";
static const char function[] = "AppDbValidateRecord";
static const char validating[] =
    "AppDbValidateRecord: Validating record with keyMask=0x%02x";
static const char validating_compact[] =
    "[ble.smpdb]AppDbValidateRecord: Validating record with keyMask=0x%02x";
static const char validated[] =
    "AppDbValidateRecord: Record validated successfully, valid=TRUE, keyMask=0x%02x";
static const char validated_compact[] =
    "[ble.smpdb]AppDbValidateRecord: Record validated successfully, valid=TRUE, keyMask=0x%02x";
#if !G2_FW_AT_LEAST(2, 2, 7, 14)
static const char saved[] = "AppDbValidateRecord: Record successfully saved to Flash";
static const char saved_compact[] =
    "[ble.smpdb]AppDbValidateRecord: Record successfully saved to Flash";
#endif

static uint32_t compact_enabled(void)
{
    if ((audio_log_flags() & 1u) != 0u)
        return 1u;
    return (audio_log_flags() & 4u) != 0u;
}

#if G2_FW_AT_LEAST(2, 2, 7, 14)
extern uint8_t audio_ble_dm_conn_state_table_20067a30[];
extern uint32_t app_db_persist_failures;                    /* RAM 0x20074b98 */
extern uint8_t app_db_persist_record(uint8_t *);            /* _AppDbPersistRecord 0x47ba70 */
extern uint32_t audio_ble_privacy_compare_address(const uint8_t *, const uint8_t *); /* BdaCmp */
extern void DmPrivRemDevFromResList(uint8_t addr_type, const uint8_t *identity_addr, uint16_t param);
/* 2.2.7.14 0x47bc04 AppDbValidateRecord: the new bond is only kept when it reaches NVM (else it is
 * discarded and the old record and resolving list are left alone); once persisted, other in-use
 * rows with the same identity address are dropped from the resolving list and freed.
 * 2.2.9.22 0x482164: stamp from _dbNextTimestamp, lines +349. */
uint8_t audio_ble_master_pair_state_47a49c(uint32_t address, uint8_t mode)
{
    uint8_t *record = (uint8_t *)(uintptr_t)address;
    uint8_t *row = audio_ble_dm_conn_state_table_20067a30;
    if ((audio_log_flags() & 2u) != 0u)
        audio_log_extended(4u, module, path, function, G2_FW_SINCE(2, 2, 10, 10, 1386u, G2_FW_SINCE(2, 2, 9, 22, 1367u, 1018u)), validating, mode);
    if (compact_enabled() != 0u)
        (void)compressed_log_output(0x10400000u, validating_compact, validating_compact, mode);
    record[0x30u] = 1u;
    record[0x2fu] = 1u;
    record[0x2eu] = mode;
    uint32_t stamp = APP_DB_NEXT_STAMP();
    *(volatile uint32_t *)(void *)(record + 0xc4u) = stamp;
    if (app_db_persist_record(record) == 0u) {
        record[0x30u] = 0u;
        record[0x2fu] = 0u;
        (void)app_db_persist_record(record);
        if ((audio_log_flags() & 2u) != 0u)
            audio_log_extended(1u, module, path, function, G2_FW_SINCE(2, 2, 10, 10, 1414u, G2_FW_SINCE(2, 2, 9, 22, 1395u, 1046u)),
                "AppDbValidateRecord: FAILED to persist new bond (keyMask=0x%02x) - record discarded, old record & resolving list untouched, total persist failures=%lu",
                mode, app_db_persist_failures);
        if (compact_enabled() != 0u)
            (void)compressed_log_output(0x04800000u,
                "[ble.smpdb]AppDbValidateRecord: FAILED to persist new bond (keyMask=0x%02x) - record discarded, old record & resolving list untouched, total persist failures=%lu",
                "[ble.smpdb]AppDbValidateRecord: FAILED to persist new bond (keyMask=0x%02x) - record discarded, old record & resolving list untouched, total persist failures=%lu",
                mode, app_db_persist_failures);
        return 0u;
    }
    for (uint8_t i = 0u; i < 10u; i++, row += 200u) {
        if (row == record || row[0x2fu] == 0u || row[6] != record[6] ||
            audio_ble_privacy_compare_address(row, record) == 0u)
            continue;
        if ((audio_log_flags() & 2u) != 0u)
            audio_log_extended(2u, module, path, function, G2_FW_SINCE(2, 2, 10, 10, 1430u, G2_FW_SINCE(2, 2, 9, 22, 1411u, 1062u)),
                "AppDbValidateRecord: Removing duplicate record for identity %02X:%02X:%02X:%02X:%02X:%02X (old keyMask=0x%02x)",
                row[5], row[4], row[3], row[2], row[1], row[0], row[0x2eu]);
        if (compact_enabled() != 0u)
            (void)compressed_log_output(0x09c00000u,
                "[ble.smpdb]AppDbValidateRecord: Removing duplicate record for identity %02X:%02X:%02X:%02X:%02X:%02X (old keyMask=0x%02x)",
                "[ble.smpdb]AppDbValidateRecord: Removing duplicate record for identity %02X:%02X:%02X:%02X:%02X:%02X (old keyMask=0x%02x)",
                row[5], row[4], row[3], row[2], row[1], row[0], row[0x2eu]);
        DmPrivRemDevFromResList(row[6], row, 0u);
        row[0x30u] = 0u;
        row[0x2fu] = 0u;
    }
    if ((audio_log_flags() & 2u) != 0u)
        audio_log_extended(4u, module, path, function, G2_FW_SINCE(2, 2, 10, 10, 1437u, G2_FW_SINCE(2, 2, 9, 22, 1418u, 1069u)), validated, mode);
    if (compact_enabled() != 0u)
        (void)compressed_log_output(0x10400000u, validated_compact, validated_compact, mode);
    return 1u;
}
#else
/* Native 0x47a49c, including its three diagnostic stages. */
void audio_ble_master_pair_state_47a49c(uint32_t address, uint8_t mode)
{
    volatile uint8_t *record = (volatile uint8_t *)(uintptr_t)address;
    if ((audio_log_flags() & 2u) != 0u)
        audio_log_extended(4u, module, path, function, 0x2c5u, validating, mode);
    if (compact_enabled() != 0u)
        (void)compressed_log_output(0x10400000u, validating_compact,
                                    validating_compact, mode);
    record[0x30u] = 1u;
    record[0x2fu] = 1u;
    record[0x2eu] = mode;
    uint32_t stamp = ++audio_ble_pair_timestamp_counter_20074344;
    *(volatile uint32_t *)(void *)(record + 0xc4u) = stamp;
    if ((audio_log_flags() & 2u) != 0u)
        audio_log_extended(4u, module, path, function, 0x2ccu, validated, mode);
    if (compact_enabled() != 0u)
        (void)compressed_log_output(0x10400000u, validated_compact,
                                    validated_compact, mode);
    uint32_t saved_to_flash = audio_ble_privacy_rewrite_record((uint8_t *)(uintptr_t)address);
    (void)audio_ble_pair_record_validate((uint8_t *)(uintptr_t)address);
    if (saved_to_flash == 1u) {
        if ((audio_log_flags() & 2u) != 0u)
            audio_log_extended(4u, module, path, function, 0x2d3u, saved);
        if (compact_enabled() != 0u)
            (void)compressed_log_output(0x10000000u, saved_compact, saved_compact);
    }
}
#endif
