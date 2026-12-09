/* EM9305 forced-DFU reboot, native 0x4b4888..0x4b48a5 (literal pool
 * 0x4b4d68..0x4b4d6f), placed directly before HciDrvRadioBoot 0x4b48a6 in the
 * Ambiq Cordio HCI driver object. Only caller is 0x581552.
 *
 * Setting the boot-retry byte (RAM 0x20074fcc) makes HciDrvRadioBoot rerun its
 * controller recover/reconfigure (image download) sequence even when the
 * EM9305 firmware revision matches; it is cleared again afterwards. */
#include <stdint.h>
#include "../../include/g2_fw_version.h"

extern volatile uint8_t audio_ble_hci_radio_boot_retry;               /* RAM 0x20074fcc */
extern void audio_ble_hci_boot_log_4733ee(const char *format, ...);    /* am_util_stdio_printf */
extern void HciDrvRadioBoot(uint8_t cold_boot);                        /* 0x4b48a6 */

static const char s_force_dfu[] = "SVC_BleEm9305ForceDfu\r\n"; /* ROM 0x77799c */
#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* 2.2.9.22 0x4c661a: adds "[DFU] force dfu requested" (level 2, line 513, compact 0x08000000). */
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);
static const char s_module[] = "hci.drv";
static const char s_path[] = G2_STOCK_ROOT "\\third_party\\cordio\\ble-host\\sources\\hci\\ambiq\\em9305\\hci_drv_em9305.c";
static const char s_function[] = "SVC_BleEm9305ForceDfu";
#endif

void svc_ble_em9305_force_dfu_4b4888(void)
{
    audio_ble_hci_boot_log_4733ee(s_force_dfu);
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    if (audio_log_flags() & 2u)
        audio_log_extended(2u, s_module, s_path, s_function, G2_FW_SINCE(2, 2, 10, 10, 516u, 513u), "[DFU] force dfu requested");
    if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
        (void)compressed_log_output(0x08000000u, "[hci.drv][DFU] force dfu requested",
                                    "[hci.drv][DFU] force dfu requested");
#endif
    audio_ble_hci_radio_boot_retry = 1u;
    HciDrvRadioBoot(0u);
    audio_ble_hci_radio_boot_retry = 0u;
}
