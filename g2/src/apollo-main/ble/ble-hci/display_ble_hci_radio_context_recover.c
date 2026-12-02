/* G2 (Even) variant of AmbiqSuite R5.1.0_rc27 devices/am_devices_em9305.c
 * am_devices_em9305_crystal_trim_set, stock 0x52f0f8..0x52f1f8.
 *
 * Upstream reference: third-party/upstream/ambiqsuite-r5.1.0rc27-em9305/am_devices_em9305.c.
 * Differences in stock:
 *   - logs "Normal update start" (string 0x774b64) before reading the trim register, and
 *     "Force update start" (0x774b7c) on the force path;
 *   - only the config-mode failure (status 1) and the reset failure (status 5,
 *     AM_DEVICES_EM9305_RESET_FAIL) change the status; the seq-dig read, info-page-2 erase
 *     and info-page-2 write failures log and return 0. */
#include <stdbool.h>
#include <stdint.h>

extern uint32_t am_util_stdio_printf(const char *fmt, ...);                  /* 0x4733ee */
extern void __aeabi_memset(void *dst, uint32_t n, int c);                     /* 0x43c0e4 */
extern uint32_t am_util_ble_read_trim_reg(void *pHandle, uint8_t *seq_dig);  /* 0x52f094 */
extern uint32_t enter_cm_mode(void *pHandle);                                 /* 0x52e8be */
extern uint32_t am_util_ble_read_seq_dig(void *pHandle, uint8_t *seq_dig);   /* 0x52ef74 */
extern uint32_t am_util_ble_erase_info_page_2(void *pHandle);                 /* 0x52efba */
extern uint32_t am_util_ble_update_info_page2_reg_rf_xo(void *pHandle, uint8_t *seq_dig); /* 0x52efec */
extern uint32_t am_devices_em9305_reset(void *pHandle);                       /* 0x52e4b4 */

uint32_t am_devices_em9305_crystal_trim_set(void *pHandle, uint8_t trimValue, bool force_update)
{
    uint32_t status = 0u;
    uint8_t seq_dig[8];

    __aeabi_memset(seq_dig, sizeof seq_dig, 0);
    do {
        if (!force_update) {
            am_util_stdio_printf("Normal update start\r\n");
            if (am_util_ble_read_trim_reg(pHandle, seq_dig) != 0u) {
                am_util_stdio_printf("read trim value from register fail\r\n");
                break;
            }
            uint8_t trim_value_orig = (uint8_t)((seq_dig[0] >> 7) | ((seq_dig[1] << 1) & 0x3Eu));
            am_util_stdio_printf("original trim value:0x%x, new trim value:0x%x\r\n", trim_value_orig, trimValue);
            if (trim_value_orig == trimValue) {
                am_util_stdio_printf("The trim value is already updated \r\n");
                status = 0u;
                break;
            }
        } else {
            am_util_stdio_printf("Force update start\r\n");
        }
        if (enter_cm_mode(pHandle) != 0u) {
            am_util_stdio_printf("Enter config mode fail\r\n");
            status = 1u;
            break;
        }
        if (am_util_ble_read_seq_dig(pHandle, seq_dig) != 0u) {
            am_util_stdio_printf("read seq dig from NVM info P3 fail\r\n");
            break;
        }
        seq_dig[4] &= (uint8_t)~(1u << 7);
        seq_dig[5] &= (uint8_t)~0x1Fu;
        seq_dig[4] |= (uint8_t)((trimValue & 0x01u) << 7);
        seq_dig[5] |= (uint8_t)((trimValue >> 1) & 0x1Fu);
        if (am_util_ble_erase_info_page_2(pHandle) != 0u) {
            am_util_stdio_printf("Erase NVM Info P2 fail\r\n");
            break;
        }
        if (am_util_ble_update_info_page2_reg_rf_xo(pHandle, seq_dig) != 0u) {
            am_util_stdio_printf("Write NVM Info P2 fail\r\n");
            break;
        }
        if (am_devices_em9305_reset(pHandle) != 0u) {
            am_util_stdio_printf("Reset fail\r\n");
            status = 5u;
            break;
        }
    } while (0);
    return status;
}
