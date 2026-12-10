/* Native WearDetect_HandleStatusChange 0x49ebb6..0x49ed04. */
#include <stdint.h>
#include "g2_fw_version.h"
extern uint32_t audio_wear_detect_get_enable_49ead8(void);
extern void audio_ble_master_emit_ring_event(uint8_t);
extern uint32_t audio_wear_child_46b0ec(void);
extern void audio_wear_child_502bf0(uint32_t);
extern void audio_wear_child_474100(void);
extern void audio_wear_child_47432c(void);
extern void audio_wear_child_46805a(uint32_t);
extern void audio_wear_child_47e320(uint32_t);
extern uint8_t audio_uart_device_role_get(void);
extern void audio_uart_display_housekeep(void);
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);
#if G2_FW_AT_LEAST(2, 2, 9, 22)
extern void ble_ring_cparam_on_wear_4b285c(uint8_t state); /* 922 0x4b285c: 0 -> ring track now, 1 -> idle in 30 s */
extern void menu_display_off_clear_468cac(void);           /* 922 0x468cac */
#endif
static const char module[]="wear.detect";
static const char path[]=G2_STOCK_ROOT "\\app\\ux\\ux_wear_detect\\ux_wear_detect.c";
static const char function[]="WearDetect_HandleStatusChange";
static const char wear[]="WEAR!!!";
static const char wear_short[]="[wear.detect]WEAR!!!";
static const char unwear[]="UNWEAR!!!";
static const char unwear_short[]="[wear.detect]UNWEAR!!!";
static const char invalid[]="wear detect state is invalid, state=%d";
static const char invalid_short[]="[wear.detect]wear detect state is invalid, state=%d";
/* 2.2.9.22 WearDetect_HandleStatusChange 0x4AC35A: ring cparam hooks, menu display-off clear and lines
 * 101/124/134, all gated below. */
uint32_t audio_wear_detect_handle_status_change_49ebb6(uint32_t requested) {
    uint32_t state=(uint8_t)requested;
    if(state==2u) {
        if((audio_log_flags()&2u)!=0u)
            audio_log_extended(3u,module,path,function,G2_FW_SINCE(2,2,9,22,101u,0x63u),wear);
        if((audio_log_flags()&1u)!=0u||(audio_log_flags()&4u)!=0u)
            (void)compressed_log_output(0x0c000000u,wear_short,wear_short);
        audio_ble_master_emit_ring_event(2u);
#if G2_FW_AT_LEAST(2, 2, 9, 22)
        ble_ring_cparam_on_wear_4b285c(0u);
#endif
        if(audio_wear_child_46b0ec()==1u) {
            if(audio_wear_detect_get_enable_49ead8()==1u)
                audio_wear_child_502bf0(3u);
            audio_wear_child_474100();
#if G2_FW_AT_LEAST(2, 2, 9, 22)
            menu_display_off_clear_468cac();
#endif
        }
        if(audio_uart_device_role_get()==1u)
            audio_wear_child_46805a(0u);
        if(audio_wear_detect_get_enable_49ead8()==1u)
            audio_wear_child_47e320(1u);
    } else if(state==1u) {
        if((audio_log_flags()&2u)!=0u)
            audio_log_extended(3u,module,path,function,G2_FW_SINCE(2,2,9,22,124u,0x76u),unwear);
        if((audio_log_flags()&1u)!=0u||(audio_log_flags()&4u)!=0u)
            (void)compressed_log_output(0x0c000000u,unwear_short,unwear_short);
#if G2_FW_AT_LEAST(2, 2, 9, 22)
        ble_ring_cparam_on_wear_4b285c(1u);
#endif
        if(audio_wear_detect_get_enable_49ead8()==1u) {
            audio_wear_child_47432c();
            audio_wear_child_47e320(0u);
        } else if(audio_wear_child_46b0ec()==1u)
            audio_wear_child_474100();
    } else {
        if((audio_log_flags()&2u)!=0u)
            audio_log_extended(2u,module,path,function,G2_FW_SINCE(2, 3, 2, 14, 133u, G2_FW_SINCE(2,2,9,22,134u,0x7fu)),invalid,state);
        if((audio_log_flags()&1u)!=0u||(audio_log_flags()&4u)!=0u)
            (void)compressed_log_output(0x08400000u,invalid_short,invalid_short,state);
    }
    audio_uart_display_housekeep();
    return 0u;
}
