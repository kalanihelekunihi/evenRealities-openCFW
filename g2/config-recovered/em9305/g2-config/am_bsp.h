//*****************************************************************************
//
//! @file am_bsp.h
//!
//! Recovered G2 board-support definitions that AmbiqSuite R5.1 am_devices_em9305.c/.h need.
//! The board's own am_bsp.c/am_bsp.h is not in the tree (TSV rows 0x004C2B68 am_bsp_iom_pins_enable and
//! 0x004C2E30 am_bsp_iom_pins_disable). Pin numbers below are read from stock apollo_main code:
//!   EM9305 INT 117:  0x52dd5a movs r0,#0x75 (IntNum for am_hal_gpio_interrupt_control, enable/disable_interrupt)
//!   IOM6 SCK 61:     0x52dd2c movs r0,#0x3d (am_devices_em9305_reconfig_pins 0x52dd24; MISO 62 / MOSI 63 are
//!                    the file's own SPI_MISO/SPI_MOSI and match 0x52dd38/0x52dd40)
//!   EM9305 CS 149, EN 93, 32K_CLK 138 match the file's built-in defaults (0x52df6c #0x95, 0x52dd80 #0x5d, 0x52dd8c #0x8a).
//!   IOM0 CS channel 0: 0x52e00a/0x52e00c store 0 to Transaction.uPeerInfo (sp+8, the struct's first word) in tx_starts.
//
//*****************************************************************************
#ifndef AM_BSP_H
#define AM_BSP_H

#include <stdint.h>
#include <stdbool.h>
#include "am_mcu_apollo.h"

#define AM_BSP_EM9305_SPI_MODULE            6
#define AM_BSP_GPIO_EM9305_INT              117
#define AM_BSP_EM9305_RADIO_INT_CHNL        0
// Required by am_devices_em9305.h's #error guard only; am_devices_em9305.c never uses them, so their values
// carry no stock evidence; the 0x60-0x7F GPIO0 bank line is the one pin 117 belongs to.
#define AM_BSP_EM9305_RADIO_INT_IRQ         GPIO0_607F_IRQn
#define AM_BSP_EM9305_RADIO_INT_ISR         am_gpio0_607f_isr

#define AM_BSP_IOM0_CS_CHNL                 0
#define AM_BSP_GPIO_IOM6_SCK                61
#define AM_BSP_GPIO_IOM6_MISO               62
#define AM_BSP_GPIO_IOM6_MOSI               63

// The remaining EM9305 pins come from am_devices_em9305_pins_enable at 0x52dc40 (order: CS 0x95 out, INT 0x75 in,
// EN 0x5d out, CM 0x0f in, 12M_CLKREQ 0x88 out, 32K_CLK 0x8a). Defining them here skips the file's built-in block,
// whose const g_AM_BSP_GPIO_EM9305_32K_CLK stock does not have: 0x52dc72 loads the 32K_CLK config from RAM
// 0x200001b0 (literal 0x52e84c), i.e. a writable board pin config (am_bsp_pins.c in the G2 build).
#define AM_BSP_GPIO_EM9305_CS               149
#define AM_BSP_GPIO_AP5_12M_CLKREQ          136
#define AM_BSP_GPIO_EM9305_32K_CLK          138
#define AM_BSP_GPIO_EM9305_CM               15
#define AM_BSP_GPIO_EM9305_EN               93
extern am_hal_gpio_pincfg_t g_AM_BSP_GPIO_EM9305_32K_CLK; /* RAM 0x200001b0 */

// Board pin configurations (am_bsp_pins.c). Only am_devices_em9305_config_iom6_default() names these, and that
// function is not present in the stock image.
extern const am_hal_gpio_pincfg_t g_AM_BSP_GPIO_IOM6_SCK;
extern const am_hal_gpio_pincfg_t g_AM_BSP_GPIO_IOM6_MISO;
extern const am_hal_gpio_pincfg_t g_AM_BSP_GPIO_IOM6_MOSI;

extern void am_bsp_iom_pins_enable(uint32_t ui32Module, am_hal_iom_mode_e eIOMMode);
extern void am_bsp_iom_pins_disable(uint32_t ui32Module, am_hal_iom_mode_e eIOMMode);

#endif // AM_BSP_H
