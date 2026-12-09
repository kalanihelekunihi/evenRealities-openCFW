/* Native AppDbHandlePairingFailure 0x47c568. */
#include <stdint.h>
#include "../../include/g2_fw_version.h"
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);
extern void audio_ble_pair_failure_prepare(void); /* 0x47c2bc */
extern uint8_t *audio_ble_pair_record(uint8_t); /* 0x4bb07c */
#if G2_FW_AT_LEAST(2, 2, 7, 14)
extern uint8_t audio_ble_pair_failure_clear(uint8_t); /* AppDbClearRecordByConnId 0x47e424 */
#else
extern void audio_ble_pair_failure_clear(uint8_t); /* 0x47c8cc */
#endif
static const char module[]="ble.smpdb";
static const char path[]=G2_STOCK_ROOT "\\third_party\\cordio\\ble-profiles\\sources\\apps\\app\\common\\app_db.c";
static const char function[]="AppDbHandlePairingFailure";
#define LOG(level,line,mask,plain,compact,...) do { \
 if(audio_log_flags()&2u)audio_log_extended(level,module,path,function,line,plain,##__VA_ARGS__); \
 if((audio_log_flags()&1u)||(audio_log_flags()&4u)) \
  (void)compressed_log_output(mask,compact,compact,##__VA_ARGS__); \
} while(0)
#if G2_FW_AT_LEAST(2, 2, 7, 14)
/* 2.2.7.14 RAM 0x20074b9c: pairing failures that kept the bond (transient reasons). */
uint32_t app_db_transient_pair_failures;
/* 2.2.7.14 0x47e0b8 AppDbHandlePairingFailure: only DH-key-check (0x0b), confirm-value (0x04) and
 * auth-requirements (0x03) failures clear the bond; anything else (passkey entry included) is counted
 * as transient and the record is kept.
 * 2.2.9.22 0x48457c: log lines only (+412). */
void audio_ble_pair_failure(uint8_t conn,uint8_t status) {
    LOG(4u,G2_FW_SINCE(2, 2, 10, 10, 3032u, G2_FW_SINCE(2, 2, 9, 22, 2999u, 2587u)),0x10800000u,
        "AppDbHandlePairingFailure: Processing pairing failure for connId=%d, status=0x%02x",
        "[ble.smpdb]AppDbHandlePairingFailure: Processing pairing failure for connId=%d, status=0x%02x",
        conn,status);
    audio_ble_pair_failure_prepare();
    uint8_t *record=audio_ble_pair_record(conn);
    if(!record) {
        LOG(4u,G2_FW_SINCE(2, 2, 10, 10, 3093u, G2_FW_SINCE(2, 2, 9, 22, 3060u, 2648u)),0x10400000u,
            "AppDbHandlePairingFailure: No database handle found for connection %d - no action needed",
            "[ble.smpdb]AppDbHandlePairingFailure: No database handle found for connection %d - no action needed",conn);
        return;
    }
    if(!record[0x30u]||(record[0x2eu]&15u)==0u) {
        LOG(4u,G2_FW_SINCE(2, 2, 10, 10, 3086u, G2_FW_SINCE(2, 2, 9, 22, 3053u, 2641u)),0x10c00000u,
            "AppDbHandlePairingFailure: No valid pairing record to clear for connection %d (valid=%d, keyMask=0x%02x)",
            "[ble.smpdb]AppDbHandlePairingFailure: No valid pairing record to clear for connection %d (valid=%d, keyMask=0x%02x)",
            conn,record[0x30u],record[0x2eu]);
        record[0x30u]=0u;record[0x2fu]=0u;
        return;
    }
    uint8_t clear=0u;
    switch(status) {
    case 11u:
        LOG(1u,G2_FW_SINCE(2, 2, 10, 10, 3051u, G2_FW_SINCE(2, 2, 9, 22, 3018u, 2606u)),0x04000000u,
            "AppDbHandlePairingFailure: DH Key Check failed - clearing record",
            "[ble.smpdb]AppDbHandlePairingFailure: DH Key Check failed - clearing record");
        clear=1u;break;
    case 4u:
        LOG(2u,G2_FW_SINCE(2, 2, 10, 10, 3056u, G2_FW_SINCE(2, 2, 9, 22, 3023u, 2611u)),0x08000000u,
            "AppDbHandlePairingFailure: Confirm value failed - clearing record",
            "[ble.smpdb]AppDbHandlePairingFailure: Confirm value failed - clearing record");
        clear=1u;break;
    case 3u:
        LOG(2u,G2_FW_SINCE(2, 2, 10, 10, 3061u, G2_FW_SINCE(2, 2, 9, 22, 3028u, 2616u)),0x08000000u,
            "AppDbHandlePairingFailure: Authentication requirements not met - clearing record",
            "[ble.smpdb]AppDbHandlePairingFailure: Authentication requirements not met - clearing record");
        clear=1u;break;
    default:
        break;
    }
    if(clear) {
        LOG(2u,G2_FW_SINCE(2, 2, 10, 10, 3072u, G2_FW_SINCE(2, 2, 9, 22, 3039u, 2627u)),0x09800000u,
            "AppDbHandlePairingFailure: Clearing valid pairing record for device %02X:%02X:%02X:%02X:%02X:%02X",
            "[ble.smpdb]AppDbHandlePairingFailure: Clearing valid pairing record for device %02X:%02X:%02X:%02X:%02X:%02X",
            record[5],record[4],record[3],record[2],record[1],record[0]);
        (void)audio_ble_pair_failure_clear(conn);
        return;
    }
    app_db_transient_pair_failures++;
    LOG(2u,G2_FW_SINCE(2, 2, 10, 10, 3082u, G2_FW_SINCE(2, 2, 9, 22, 3049u, 2637u)),0x0a000000u,
        "AppDbHandlePairingFailure: Transient failure (0x%02x) - keeping bond record for device %02X:%02X:%02X:%02X:%02X:%02X, occurrence=%lu",
        "[ble.smpdb]AppDbHandlePairingFailure: Transient failure (0x%02x) - keeping bond record for device %02X:%02X:%02X:%02X:%02X:%02X, occurrence=%lu",
        status,record[5],record[4],record[3],record[2],record[1],record[0],app_db_transient_pair_failures);
}
#else
/* Stock 0x47C568 (FUN_0047c568, AppDbHandlePairingFailure) */
void audio_ble_pair_failure(uint8_t conn,uint8_t status) {
    LOG(4u,0x872u,0x10800000u,
        "AppDbHandlePairingFailure: Processing pairing failure for connId=%d, status=0x%02x",
        "[ble.smpdb]AppDbHandlePairingFailure: Processing pairing failure for connId=%d, status=0x%02x",
        conn,status);
    audio_ble_pair_failure_prepare();
    uint8_t *record=audio_ble_pair_record(conn);
    if(!record) {
        LOG(4u,0x8a6u,0x10400000u,
            "AppDbHandlePairingFailure: No database handle found for connection %d - no action needed",
            "[ble.smpdb]AppDbHandlePairingFailure: No database handle found for connection %d - no action needed",conn);
        return;
    }
    if(!record[0x30u]||(record[0x2eu]&5u)==0u) {
        LOG(4u,0x89fu,0x10c00000u,
            "AppDbHandlePairingFailure: No valid pairing record to clear for connection %d (valid=%d, keyMask=0x%02x)",
            "[ble.smpdb]AppDbHandlePairingFailure: No valid pairing record to clear for connection %d (valid=%d, keyMask=0x%02x)",
            conn,record[0x30u],record[0x2eu]);
        record[0x30u]=0u;record[0x2fu]=0u;
        return;
    }
    LOG(2u,0x880u,0x09800000u,
        "AppDbHandlePairingFailure: Clearing valid pairing record for device %02X:%02X:%02X:%02X:%02X:%02X",
        "[ble.smpdb]AppDbHandlePairingFailure: Clearing valid pairing record for device %02X:%02X:%02X:%02X:%02X:%02X",
        record[5],record[4],record[3],record[2],record[1],record[0]);
    switch(status) {
    case 1u:
        LOG(2u,0x88eu,0x08000000u,
            "AppDbHandlePairingFailure: Passkey entry failed - clearing record",
            "[ble.smpdb]AppDbHandlePairingFailure: Passkey entry failed - clearing record");break;
    case 3u:
        LOG(2u,0x892u,0x08000000u,
            "AppDbHandlePairingFailure: Authentication requirements not met - clearing record",
            "[ble.smpdb]AppDbHandlePairingFailure: Authentication requirements not met - clearing record");break;
    case 4u:
        LOG(2u,0x88au,0x08000000u,
            "AppDbHandlePairingFailure: Confirm value failed - clearing record",
            "[ble.smpdb]AppDbHandlePairingFailure: Confirm value failed - clearing record");break;
    case 11u:
        LOG(1u,0x885u,0x04000000u,
            "AppDbHandlePairingFailure: DH Key Check failed - this may indicate corrupted data",
            "[ble.smpdb]AppDbHandlePairingFailure: DH Key Check failed - this may indicate corrupted data");break;
    default:
        LOG(2u,0x896u,0x08400000u,
            "AppDbHandlePairingFailure: Unknown failure reason (0x%02x) - clearing record",
            "[ble.smpdb]AppDbHandlePairingFailure: Unknown failure reason (0x%02x) - clearing record",status);break;
    }
    audio_ble_pair_failure_clear(conn);
}
#endif
