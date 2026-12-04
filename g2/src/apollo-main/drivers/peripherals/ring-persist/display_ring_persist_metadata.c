/* Native 0x47dcec and 0x47dd08 persistence startup metadata readers. */
#include <stdint.h>
#include "g2_fw_version.h"
extern void audio_uart_buffer_zero(void *,uint32_t,uint32_t); /* selected 0x43c0e4 */
extern uint32_t audio_uart_ring_rtc_snapshot_4d3554(void *);
extern uint32_t audio_uart_ring_parse_uint_48d874(const char *,const char **,uint32_t);
static const char product_version[]=G2_FW_VERSION_STR; /* authenticated ROM 0x78c740 */
uint32_t audio_uart_ring_persist_read_clock_47dcec(void) {
    uint8_t snapshot[16];
    audio_uart_buffer_zero(snapshot,sizeof(snapshot),0u);
    (void)audio_uart_ring_rtc_snapshot_4d3554(snapshot);
    return *(const uint16_t *)(const void *)snapshot;
}
uint32_t audio_uart_ring_persist_read_version_47dd08(void) {
    const char *p=product_version;
#if G2_FW_AT_LEAST(2, 2, 7, 14)
    /* 2.2.7.14 0x47ea88: four components, each clamped to 255, packed one per
     * byte ("2.2.7.14" -> 0x0202070e). */
    uint32_t parts4[4]={0u,0u,0u,0u};
    uint32_t n=0u;
    while(*p!='\0' && n<4u) {
        if((uint8_t)(*p-'0')<10u) {
            uint32_t v=audio_uart_ring_parse_uint_48d874(p,&p,10u);
            parts4[n++]=v<256u ? v : 255u;
        } else p++;
    }
    return (parts4[0]<<24)|(parts4[1]<<16)|(parts4[2]<<8)|parts4[3];
#else
    uint32_t parts[3]={0u,0u,0u};
    uint32_t count=0u;
    while(*p!='\0' && count<3u) {
        if((uint8_t)(*p-'0')<10u)
            parts[count++]=audio_uart_ring_parse_uint_48d874(p,&p,10u);
        else p++;
    }
    return (parts[1]<<8)|(parts[0]<<16)|parts[2];
#endif
}
