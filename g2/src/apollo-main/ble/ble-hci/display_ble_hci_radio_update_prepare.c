/* Native 0x52ed34 conditional PMIC pump register rewrite. */
#include <stdint.h>
extern int32_t audio_ble_radio_read_command_52ea28(void *,uint32_t,void *,uint32_t);
extern int32_t audio_ble_radio_write_command_52eaf8(void *,uint32_t,const void *,uint32_t);
extern void audio_ble_hci_boot_log_4733ee(const char *,...);
const char audio_ble_radio_pump_success_log_784bd0[]="Pump TO 1.9V\r\n";
const char audio_ble_radio_pump_write_second_fail_log_73b87c[]="write register 0xF0041C failed, status:%d\r\n";
const char audio_ble_radio_pump_read_second_fail_log_73b8a8[]="read register 0xF0041C failed, status:%d\r\n";
const char audio_ble_radio_pump_write_first_fail_log_73b8d4[]="write register 0xF0040C failed, status:%d\r\n";
const char audio_ble_radio_pump_read_first_fail_log_73b900[]="read register 0xF0040C failed, status:%d\r\n";
int32_t audio_ble_radio_update_prepare_52ed34(void *context) {
    uint32_t value=0u;
    int32_t result=audio_ble_radio_read_command_52ea28(context,0x00f0040cu,&value,4u);
    if(result!=0) {audio_ble_hci_boot_log_4733ee(audio_ble_radio_pump_read_first_fail_log_73b900,result);return result;}
    value &=0xffffe0ffu;
    result=audio_ble_radio_write_command_52eaf8(context,0x00f0040cu,&value,4u);
    if(result!=0) {audio_ble_hci_boot_log_4733ee(audio_ble_radio_pump_write_first_fail_log_73b8d4,result);return result;}
    result=audio_ble_radio_read_command_52ea28(context,0x00f0041cu,&value,4u);
    if(result!=0) {audio_ble_hci_boot_log_4733ee(audio_ble_radio_pump_read_second_fail_log_73b8a8,result);return result;}
    value=0x000f0b02u;
    result=audio_ble_radio_write_command_52eaf8(context,0x00f0041cu,&value,4u);
    if(result!=0) audio_ble_hci_boot_log_4733ee(audio_ble_radio_pump_write_second_fail_log_73b87c,result);
    else audio_ble_hci_boot_log_4733ee(audio_ble_radio_pump_success_log_784bd0);
    return result;
}
