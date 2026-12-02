//*****************************************************************************
//
//! @file am_bsp_pins.c
//!
//! Recovered G2 board pin configuration used by AmbiqSuite R5.1 am_devices_em9305.c.
//! Stock keeps g_AM_BSP_GPIO_EM9305_32K_CLK writable in RAM at 0x200001b0 (loaded via literal 0x52e84c in
//! am_devices_em9305_pins_enable 0x52dc40). Field values are the R5.1 file's own built-in defaults.
//
//*****************************************************************************
#include "am_bsp.h"

am_hal_gpio_pincfg_t g_AM_BSP_GPIO_EM9305_32K_CLK =
{
    .GP.cfg_b.uFuncSel             = 3,
    .GP.cfg_b.eGPOutCfg            = AM_HAL_GPIO_PIN_OUTCFG_DISABLE,
    .GP.cfg_b.eGPInput             = AM_HAL_GPIO_PIN_INPUT_ENABLE,
    .GP.cfg_b.eGPRdZero            = AM_HAL_GPIO_PIN_RDZERO_READPIN,
    .GP.cfg_b.eIntDir              = AM_HAL_GPIO_PIN_INTDIR_LO2HI
};
