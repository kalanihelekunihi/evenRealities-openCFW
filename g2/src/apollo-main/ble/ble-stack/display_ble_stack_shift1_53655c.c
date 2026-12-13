/* secCmacKeyShift from pinned Cordio sec_cmac_hci.c; 16-byte CMAC key. */
#include <stdint.h>

uint8_t audio_ble_stack_shift1_53655c(uint8_t *bytes,uint32_t bits)
{
    uint8_t overflow=(uint8_t)(bytes[0]>>(8u-bits));
    for(uint32_t i=0;i<16u;i++) {
        uint8_t next=i<15u?(uint8_t)(bytes[i+1u]>>(8u-bits)):0u;
        bytes[i]=(uint8_t)((bytes[i]<<bits)|next);
    }
    return overflow;
}
