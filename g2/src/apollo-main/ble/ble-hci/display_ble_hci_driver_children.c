/* Native HCI driver children: WsfSetEvent 0x52b91e,
 * error_check 0x4b47ae, and architectural IRQ pair 0x473940/0x5300d8. */
#include <stdint.h>
#include "../../include/g2_fw_version.h"
#if G2_FW_AT_LEAST(2, 2, 7, 14)
#include "../ble-diag/ble_diag_stats.h"
#endif
extern uint8_t audio_wsf_task_state[]; /* live 0x20073230, ROM slot 0x52bac4 */
extern volatile uint32_t audio_ble_hci_error_value_20074648; /* 0x4b4d3c */
extern uint32_t audio_ble_hci_error_callback_20074644; /* 0x4b4d40 */
extern void audio_wsf_cs_enter(void); /* 0x52b8a4: bl 0x52b924 */
extern void audio_wsf_cs_exit(void); /* 0x52b8b6: bl 0x52b954 */
extern void audio_wsf_set_os_event(void); /* 0x52b8d8: bl 0x52b958 */

__attribute__((noinline)) uint32_t g2_power_critical_save(void) {
    uint32_t primask;
    __asm__ volatile("mrs %0, primask\n\tcpsid i" : "=r"(primask) :: "memory");
    return primask;
}
__attribute__((noinline)) void g2_power_critical_restore(uint32_t primask) {
    __asm__ volatile("msr primask, %0" :: "r"(primask) : "memory");
}

/* 0x530084 is am_hal_queue_item_add (AmbiqSuite 5.1.0 hal/am_hal_queue.c);
 * audio_ble_hci_ring_commit_530084 is a payload defsym alias of it. */

uint32_t audio_ble_wsf_set_event_body(uint32_t handler,uint32_t mask,
                                      uint32_t scratch,uint32_t high) {
    (void)scratch;
    audio_wsf_cs_enter();
    audio_wsf_task_state[0x28u+(handler&0xfu)]|=(uint8_t)mask;
    audio_wsf_task_state[0x3cu]|=4u;
    audio_wsf_cs_exit();
    audio_wsf_set_os_event();
    return high;
}
uint32_t audio_ble_wsf_set_event(uint32_t handler,uint32_t mask) __attribute__((alias("audio_ble_wsf_set_event_body")));

#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* 2.2.9.22 error_check 0x4c63f2 takes the transfer direction and packet length for the diag record. */
void audio_ble_hci_error_check_body(uint32_t code, uint8_t dir, uint32_t pkt_len) {
    if(code!=0u) {
        audio_ble_hci_error_value_20074648=code;
        ble_diag_hci_spi_err(code, dir, pkt_len); /* 0x4c6400 */
        uint32_t callback=audio_ble_hci_error_callback_20074644;
        if(callback!=0u)((void (*)(uint32_t))(uintptr_t)callback)(code);
    }
}
uint32_t audio_ble_hci_error_check_4b47ae(uint32_t code, uint8_t dir, uint32_t pkt_len) {
    audio_ble_hci_error_check_body(code, dir, pkt_len);
    return 0u;
}
#else
void audio_ble_hci_error_check_body(uint32_t code) {
    if(code!=0u) {
        audio_ble_hci_error_value_20074648=code;
#if G2_FW_AT_LEAST(2, 2, 7, 14)
        ble_diag_hci_error(code); /* 2.2.7.14 error_check 0x4b6bf2 */
#endif
        uint32_t callback=audio_ble_hci_error_callback_20074644;
        if(callback!=0u)((void (*)(uint32_t))(uintptr_t)callback)(code);
    }
}
/* Stock returns a stale register here (its body is void upstream); no caller reads it. */
uint32_t audio_ble_hci_error_check_4b47ae(uint32_t code) {
    audio_ble_hci_error_check_body(code);
    return 0u;
}
#endif
