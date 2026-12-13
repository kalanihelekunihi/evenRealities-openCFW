/* Native 0x52f3a0 mode strings and 0x52f3f8 seek/tell size helper. */
#include <stdint.h>
extern int32_t audio_file_tell(void *);
extern int32_t audio_file_seek(void *,int32_t,uint32_t);
__attribute__((weak)) const char audio_ble_radio_file_mode_wplus[]="w+",audio_ble_radio_file_mode_aplus[]="a+",audio_ble_radio_file_mode_rplus[]="r+";
__attribute__((weak)) const char audio_ble_radio_file_mode_a[]="a",audio_ble_radio_file_mode_w[]="w",audio_ble_radio_file_mode_r[]="r";
const char *audio_ble_radio_file_mode_52f3a0(uint32_t flags) {
    if((flags&3u)==0u) {
        if((flags<<30u)&0x80000000u) {
            if((flags<<20u)&0x80000000u) return audio_ble_radio_file_mode_a;
            if((flags<<23u)&0x80000000u)
                return ((flags<<21u)&0x80000000u)?audio_ble_radio_file_mode_w:audio_ble_radio_file_mode_a;
            return audio_ble_radio_file_mode_w;
        }
        return audio_ble_radio_file_mode_r;
    }
    if((flags<<23u)&0x80000000u)
        return ((flags<<21u)&0x80000000u)?audio_ble_radio_file_mode_wplus:audio_ble_radio_file_mode_aplus;
    return audio_ble_radio_file_mode_rplus;
}
int32_t audio_ble_radio_file_size_52f3f8(void *file) {
    if(file==0) return -1;
    int32_t at=audio_file_tell(file);
    if(at<0) return -1;
    if(audio_file_seek(file,0,2u)!=0) return -1;
    int32_t size=audio_file_tell(file);
    (void)audio_file_seek(file,at,0u);
    return size;
}
