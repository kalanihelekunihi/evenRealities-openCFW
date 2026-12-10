/* Apollo S200 Hongshi bank read with three-attempt retry at 0x5bbe80. */
#include <stdint.h>
#include "g2_fw_version.h"

extern uint32_t display_driver_uled_type1_read_register_5bbe3e(uint32_t,
                                                                 uint32_t *,uint32_t,uint32_t);
extern uint32_t display_driver_uled_delay_449376(uint32_t);
extern uint32_t g2_flashdb_candidate_flags(void);
extern void g2_flashdb_candidate_log(uint8_t,const char *,const char *,
                                     const char *,uint32_t,const char *,...);
extern uint32_t audio_log_simple(uint32_t,const char *,const char *,...);
#if G2_FW_AT_LEAST(2, 3, 0, 24)
extern void audio_uart_ring_wear_persist_48eb32(uint32_t key, uint32_t length, const void *payload); /* 2.3.0.24 ring_wear_persist 0x47ddde */
/* 2.3.0.24: driver failures emit tracepoint 0x20305 with five words copied from a ROM template
 * {kind, value, expected, 0 or status, site} (sites 1..11 in drv_mspi_a6ng.c). */
static void a6ng_trace(uint32_t w0, uint32_t w1, uint32_t w2, uint32_t w3, uint32_t w4) {
    const uint32_t trace[5] = { w0, w1, w2, w3, w4 };
    audio_uart_ring_wear_persist_48eb32(0x20305u, 5u, trace);
}
#endif

/* 2.3.0.24 stock am_devices_mspi_hongshi_read_bank 0x5d8f6a. */
uint32_t display_driver_uled_type1_read_bank_5bbe80(uint32_t bank,
                                                      uint32_t mode) {
    uint32_t word=0u,attempts=0u,result;
    do {
        result=display_driver_uled_type1_read_register_5bbe3e(
            (uint8_t)bank,&word,1u,(uint8_t)mode);
        if (result==0u) break;
        attempts=(uint8_t)(attempts+1u);
        if ((g2_flashdb_candidate_flags()&2u)!=0u)
            g2_flashdb_candidate_log(2u,"driver.a6n-g" /* stock 0x785c80 */,
                G2_STOCK_ROOT "\\driver\\uled\\hongshi_a6ng\\drv_mspi_a6ng.c" /* stock 0x6ecca8 */,
                "am_devices_mspi_hongshi_read_bank" /* stock 0x753b34 */,G2_FW_SINCE(2, 3, 0, 24, 378u, 0x140u),
                "Error - Failed to read bank, resend times %d  ui32Status %d \r\n" /* stock 0x70af64 */,attempts,result);
        if ((g2_flashdb_candidate_flags()&1u)!=0u ||
            (g2_flashdb_candidate_flags()&4u)!=0u)
            (void)audio_log_simple(0x08800000u,
                "[driver.a6n-g]Error - Failed to read bank, resend times %d  ui32Status %d \r\n" /* stock 0x6eccf8 */,
                "[driver.a6n-g]Error - Failed to read bank, resend times %d  ui32Status %d \r\n" /* stock 0x6eccf8 */,attempts,result);
        (void)display_driver_uled_delay_449376(2u);
    } while (attempts<3u);
    if (attempts==3u) {
        if ((g2_flashdb_candidate_flags()&2u)!=0u)
            g2_flashdb_candidate_log(1u,"driver.a6n-g" /* stock 0x785c80 */,
                G2_STOCK_ROOT "\\driver\\uled\\hongshi_a6ng\\drv_mspi_a6ng.c" /* stock 0x6ecca8 */,
                "am_devices_mspi_hongshi_read_bank" /* stock 0x753b34 */,G2_FW_SINCE(2, 3, 0, 24, 386u, 0x148u),
                "Error - Failed to read bank resending exceeds %d times \r\n" /* stock 0x71465c */,attempts);
        if ((g2_flashdb_candidate_flags()&1u)!=0u ||
            (g2_flashdb_candidate_flags()&4u)!=0u)
            (void)audio_log_simple(0x04400000u,
                "[driver.a6n-g]Error - Failed to read bank resending exceeds %d times \r\n" /* stock 0x6f9d94 */,
                "[driver.a6n-g]Error - Failed to read bank resending exceeds %d times \r\n" /* stock 0x6f9d94 */,attempts);
#if G2_FW_AT_LEAST(2, 3, 0, 24)
        a6ng_trace(3u,(uint8_t)bank,(uint8_t)mode,result,2u); /* ROM 0x7b63fc */
#endif
        return 0xffu;
    }
    if ((g2_flashdb_candidate_flags()&2u)!=0u)
        g2_flashdb_candidate_log(4u,"driver.a6n-g" /* stock 0x785c80 */,
            G2_STOCK_ROOT "\\driver\\uled\\hongshi_a6ng\\drv_mspi_a6ng.c" /* stock 0x6ecca8 */,
            "am_devices_mspi_hongshi_read_bank" /* stock 0x753b34 */,G2_FW_SINCE(2, 3, 0, 24, 395u, 0x150u),
            "am_devices_mspi_hongshi_read ui32Status: 0x%04x  %02x %02x %02x %02x \r\n" /* stock 0x6f9ddc */,result,
            (word>>24)&0xffu,(word>>16)&0xffu,(word>>8)&0xffu,word&0xffu);
    if ((g2_flashdb_candidate_flags()&1u)!=0u ||
        (g2_flashdb_candidate_flags()&4u)!=0u)
        (void)audio_log_simple(0x11400000u,
            "[driver.a6n-g]am_devices_mspi_hongshi_read ui32Status: 0x%04x  %02x %02x %02x %02x \r\n" /* stock 0x6e2fe8 */,
            "[driver.a6n-g]am_devices_mspi_hongshi_read ui32Status: 0x%04x  %02x %02x %02x %02x \r\n" /* stock 0x6e2fe8 */,result,
            (word>>24)&0xffu,(word>>16)&0xffu,(word>>8)&0xffu,word&0xffu);
    return word&0xffu;
}
