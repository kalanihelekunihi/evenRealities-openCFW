/* Apollo appMasterResolvedAddrInd, native 0x50393e. */
#include <stdint.h>
#include "../../include/g2_fw_version.h"

extern volatile uint8_t audio_ble_subsystem_state_20071670[];
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,
                               uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);
extern uint32_t audio_ble_master_resolution_check_47ab6c(const uint8_t *,uint16_t);

static const char module[]="ble.master";
static const char source[]=
    G2_STOCK_ROOT "\\third_party\\cordio\\ble-profiles\\sources\\apps\\app\\app_master.c";
static const char function[]="appMasterResolvedAddrInd";
static const char idle[]="appMasterResolvedAddrInd: Address resolution not in progress, ignoring result";
static const char idle_short[]="[ble.master]appMasterResolvedAddrInd: Address resolution not in progress, ignoring result";
static const char result[]="appMasterResolvedAddrInd: Address resolution result, status: 0x%02X";
static const char result_short[]="[ble.master]appMasterResolvedAddrInd: Address resolution result, status: 0x%02X";
static const char resolved[]="appMasterResolvedAddrInd: RPA resolved successfully, record index: %d";
static const char resolved_short[]="[ble.master]appMasterResolvedAddrInd: RPA resolved successfully, record index: %d";
static const char connected[]="appMasterResolvedAddrInd: Connection established successfully";
static const char connected_short[]="[ble.master]appMasterResolvedAddrInd: Connection established successfully";
static const char failed[]="appMasterResolvedAddrInd: Failed to establish connection";
static const char failed_short[]="[ble.master]appMasterResolvedAddrInd: Failed to establish connection";
static const char unresolved[]="appMasterResolvedAddrInd: RPA resolution failed, status: 0x%02X";
static const char unresolved_short[]="[ble.master]appMasterResolvedAddrInd: RPA resolution failed, status: 0x%02X";
#if G2_FW_AT_LEAST(2, 2, 9, 22)
static const char token[]="appMasterResolvedAddrInd: param=%04x is a slave resolve token, dropped";
static const char token_short[]="[ble.master]appMasterResolvedAddrInd: param=%04x is a slave resolve token, dropped";
#endif
#define RA_L(l922, lold) G2_FW_SINCE(2, 2, 9, 22, l922, lold)

#define LOG(level,line,plain,compact,mask,...) do {                       \
    if (audio_log_flags()&2u)                                             \
        audio_log_extended(level,module,source,function,line,plain,      \
                           ##__VA_ARGS__);                               \
    if ((audio_log_flags()&1u)||(audio_log_flags()&4u))                   \
        (void)compressed_log_output(mask,compact,compact,##__VA_ARGS__); \
} while (0)

void audio_ble_master_event_50393e(void *event,void *record)
{
    (void)record;
    const uint8_t *message=(const uint8_t *)event;
    uint16_t handle=(uint16_t)message[0]|((uint16_t)message[1]<<8u);
    uint8_t status=message[3];
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    /* 2.2.9.22 0x518056: a param of 0x100 or more is a slave resolve token; log and drop it. */
    if (handle>=0x100u) {
        LOG(2u,602u,token,token_short,0x08400000u,(uint32_t)handle);
        return;
    }
#endif
    if (audio_ble_subsystem_state_20071670[0x9cu]==0u) {
        LOG(2u,RA_L(609u,G2_FW_SINCE(2, 2, 7, 14, 0x252u, 0x24au)),idle,idle_short,0x08000000u);
        return;
    }
    LOG(4u,RA_L(613u,G2_FW_SINCE(2, 2, 7, 14, 0x256u, 0x24eu)),result,result_short,0x10400000u,status);
    uint8_t index=audio_ble_subsystem_state_20071670[0x97u];
    if (status==0u) {
        LOG(4u,RA_L(621u,G2_FW_SINCE(2, 2, 7, 14, 0x25eu, 0x256u)),resolved,resolved_short,0x10400000u,handle);
        if (audio_ble_master_resolution_check_47ab6c(
              (const uint8_t *)audio_ble_subsystem_state_20071670+
              (uint32_t)index*15u,handle)!=0u) {
            LOG(4u,RA_L(626u,G2_FW_SINCE(2, 2, 7, 14, 0x263u, 0x25bu)),connected,connected_short,0x10000000u);
        } else {
            LOG(2u,RA_L(630u,G2_FW_SINCE(2, 2, 7, 14, 0x267u, 0x25fu)),failed,failed_short,0x08000000u);
        }
    } else {
        LOG(2u,RA_L(635u,G2_FW_SINCE(2, 2, 7, 14, 0x26cu, 0x264u)),unresolved,unresolved_short,0x08400000u,status);
    }
    audio_ble_subsystem_state_20071670[0x9cu]=0u;
}
