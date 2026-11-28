#ifndef CODEC_UART_LIFECYCLE_OFFLINE_H
#define CODEC_UART_LIFECYCLE_OFFLINE_H
#include <stdint.h>
#include "../../../hal/uart/uart-rx/uart-rx-consumer/ring.h"
/* Fixed ARM addresses, log-disabled, power-of-two ring initialization only.
 * Peripheral/config/GPIO operations remain external providers. */
/* Upstream ring_buffer_init (third-party/upstream/ring-buffer/ringbuffer.c) is stock
 * 0x598160; uart3_ring_t has the ring_buffer_t layout {buffer, mask, tail, head}. */
void ring_buffer_init(void *buffer,char *buf,uint32_t buf_size);
void codec_channel_callback(uint32_t,uint32_t);
uint32_t codec_channel_enable(uint32_t); /* 0x55e5bc: bl 0x58fbb8 in uart_init */
uint32_t codec_channel_disable(uint32_t);
uint32_t codec_channel_baud(uint32_t,uint32_t);
int32_t codec_uart_initialize(void);
int32_t codec_uart_close(void);
int32_t codec_uart_baud(uint32_t); /* 0x58fab6: movs r0,#3; bl 0x55e898; called with 115200 at 0x57bae2 in gx8002_host_init */
int32_t codec_host_initialize(void);
void codec_rx_callback(const uint8_t *,uint32_t); /* 0x58fb1c: pool 0x58fcb8, ring_buffer_queue_arr 0x5981c4 on ring 0x20073ed4 */
#endif
