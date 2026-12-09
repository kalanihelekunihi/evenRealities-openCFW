/* Native 0x4b4720 tail wrapper and AppDbReloadResolvingList 0x47b4d4. */
#include <stdint.h>
#include "../../include/g2_fw_version.h"
extern void DmPrivClearResList(void);
extern void audio_ble_subsystem_child_479418(void); /* selected AppLoadResList */
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);
static const char module[]="ble.smpdb";
static const char path[]=G2_STOCK_ROOT "\\third_party\\cordio\\ble-profiles\\sources\\apps\\app\\common\\app_db.c";
static const char function[]="AppDbReloadResolvingList";
#define LOG(line,plain,compact) do { \
 if(audio_log_flags()&2u)audio_log_extended(4u,module,path,function,line,plain); \
 if((audio_log_flags()&1u)||(audio_log_flags()&4u)) \
  (void)compressed_log_output(0x10000000u,compact,compact); \
} while(0)
/* Stock 0x47B4D4 (FUN_0047b4d4, AppDbReloadResolvingList). 2.2.9.22 0x483358: lines 2559/2567 only. */
void audio_ble_pair_storage_refresh(void) {
    LOG(G2_FW_SINCE(2, 2, 10, 10, 2594u, G2_FW_SINCE(2, 2, 9, 22, 2559u, G2_FW_SINCE(2, 2, 7, 14, 0x877u, 0x706u))),
        "AppDbReloadResolvingList: Forcing reload of resolving list",
        "[ble.smpdb]AppDbReloadResolvingList: Forcing reload of resolving list");
    DmPrivClearResList();
    audio_ble_subsystem_child_479418();
    LOG(G2_FW_SINCE(2, 2, 10, 10, 2602u, G2_FW_SINCE(2, 2, 9, 22, 2567u, G2_FW_SINCE(2, 2, 7, 14, 0x87fu, 0x70eu))),
        "AppDbReloadResolvingList: Resolving list reloaded",
        "[ble.smpdb]AppDbReloadResolvingList: Resolving list reloaded");
}
