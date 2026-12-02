/* LVGL image descriptor initializer, native 0x488918. */
#include <stdint.h>

extern void lv_memzero_48890c(void *dst, uint32_t len); /* 0x48890c */
extern uint32_t lv_color_black_4410a6(void); /* 0x4410a6 */
extern void *audio_queue_copy_bytes(void *dst, const void *src, uint32_t len); /* memcpy 0x439be4 */

void audio_uart_ambiq_image_options_init_488918(void *descriptor) {
    uint8_t *d=(uint8_t *)descriptor;
    uint32_t black;
    lv_memzero_48890c(d, 0x6cu); /* stock 0x488920 */
    black = lv_color_black_4410a6(); /* stock 0x488924..0x488932: 3-byte color to d+0x4c */
    audio_queue_copy_bytes(d + 0x4cu, &black, 3u);
    d[0x50u]=0xffu;
    *(uint32_t *)(void *)(d+0x34u)=0x100u;
    *(uint32_t *)(void *)(d+0x38u)=0x100u;
    *(uint16_t *)(void *)(d+0x50u)&=0xf7ffu;
    *(uint32_t *)(void *)(d+0x60u)=0xe0000001u;
    *(uint32_t *)(void *)(d+0x14u)=0x6cu;
}
