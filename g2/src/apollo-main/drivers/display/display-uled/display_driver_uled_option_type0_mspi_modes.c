/* Apollo S200 JBD4010 MSPI serial and quad transitions. */
#include <stdint.h>
#include "g2_fw_version.h"

extern uint32_t display_driver_uled_device_reconfigure_59c876(const void *,uint32_t);
extern uint32_t g2_norflash_config_transfer_4c0f78(uint32_t,uint32_t,const void *);
extern uint32_t g2_flashdb_candidate_flags(void);
extern void g2_flashdb_candidate_log(uint8_t,const char *,const char *,
                                     const char *,uint32_t,const char *,...);
extern uint32_t audio_log_simple(uint32_t,const char *,const char *,...);

static void error_log(uint32_t line,uint32_t detail,uint32_t short_detail,
                      uint32_t function) {
    if (g2_flashdb_candidate_flags() & 2u)
        g2_flashdb_candidate_log(1u,"driver.uled_common" /* stock 0x77f0a4 */,
            G2_STOCK_ROOT "\\driver\\uled\\drv_mspi_uled_common.c" /* stock 0x6f9fd4 */,
            (const char *)(uintptr_t)function,line,
            (const char *)(uintptr_t)detail);
    if ((g2_flashdb_candidate_flags() & 1u) ||
        (g2_flashdb_candidate_flags() & 4u))
        (void)audio_log_simple(0x04000000u,
            (const char *)(uintptr_t)short_detail,
            (const char *)(uintptr_t)short_detail);
}

/* 2.3.0.24 stock am_devices_mspi_set_serail_mode 0x5b9614. */
void display_driver_uled_serial_mode_59c980(const void *configuration,
                                              uint32_t handle) {
    if (display_driver_uled_device_reconfigure_59c876(configuration,handle)!=0u) {
        error_log(G2_FW_SINCE(2, 3, 0, 24, 94u, 0x5au),(uint32_t)(uintptr_t)"Failed to reconfigure serail mode\n" /* stock 0x753d74 */,(uint32_t)(uintptr_t)"[driver.uled_common]Failed to reconfigure serail mode\n" /* stock 0x71e568 */,(uint32_t)(uintptr_t)"am_devices_mspi_set_serail_mode" /* stock 0x75f870 */);
        return;
    }
    uint8_t mode=0u;
    if (g2_norflash_config_transfer_4c0f78(handle,0x18u,&mode)!=0u)
        error_log(G2_FW_SINCE(2, 3, 0, 24, 100u, 0x60u),(uint32_t)(uintptr_t)"Failed to control serail mode\n" /* stock 0x75f890 */,(uint32_t)(uintptr_t)"[driver.uled_common]Failed to control serail mode\n" /* stock 0x729010 */,(uint32_t)(uintptr_t)"am_devices_mspi_set_serail_mode" /* stock 0x75f870 */);
}

#if G2_FW_AT_LEAST(2, 3, 0, 24)
/* 2.3.0.24: a byte flag (stock RAM 0x20078447) makes set_quad_mode also set bit 24 of MSPI0 register
 * 0x40060084 after a successful quad switch. Only the Hongshi init path sets it. */
static volatile uint8_t g2_uled_mspi_quad_reg84_flag;
/* 2.3.0.24 stock uled_mspi_quad_reg84_enable_set 0x5b97a6 (unnamed in stock). */
void uled_mspi_quad_reg84_enable_set(uint8_t enable) { g2_uled_mspi_quad_reg84_flag = enable; }
#endif

/* 2.3.0.24 stock am_devices_mspi_set_quad_mode 0x5b96c0. */
void display_driver_uled_quad_mode_59ca2c(const void *configuration,
                                            uint32_t handle) {
    uint8_t changed[24];
    const uint8_t *original=(const uint8_t *)configuration;
    for (uint32_t i=0;i<24u;i++) changed[i]=original[i];
    changed[0]=1u;changed[8]=0x10u;changed[15]=1u;
    if (display_driver_uled_device_reconfigure_59c876(changed,handle)!=0u) {
        error_log(G2_FW_SINCE(2, 3, 0, 24, 115u, 0x6fu),(uint32_t)(uintptr_t)"Failed to reconfigure quad mode\n" /* stock 0x753d98 */,(uint32_t)(uintptr_t)"[driver.uled_common]Failed to reconfigure quad mode\n" /* stock 0x71e5a0 */,(uint32_t)(uintptr_t)"am_devices_mspi_set_quad_mode" /* stock 0x75f8b0 */);
        return;
    }
    uint8_t mode=0x10u;
    if (g2_norflash_config_transfer_4c0f78(handle,0x18u,&mode)!=0u)
        error_log(G2_FW_SINCE(2, 3, 0, 24, 121u, 0x75u),(uint32_t)(uintptr_t)"Failed to control quad mode\n" /* stock 0x75f8d0 */,(uint32_t)(uintptr_t)"[driver.uled_common]Failed to control quad mode\n" /* stock 0x729044 */,(uint32_t)(uintptr_t)"am_devices_mspi_set_quad_mode" /* stock 0x75f8b0 */);
#if G2_FW_AT_LEAST(2, 3, 0, 24)
    else if (g2_uled_mspi_quad_reg84_flag != 0u)
        *(volatile uint32_t *)(uintptr_t)0x40060084u |= 0x01000000u;
#endif
}
