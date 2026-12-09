/* Native HciDrvHandler 0x4b4ab2.  Drains serial receive and the transmit ring
 * under the actual WSF timer/radio recovery state machine.  RAM/MMIO cells
 * below are native literals, not fabricated initial configuration. */
#include <stdint.h>
#include "../../include/g2_fw_version.h"
#if G2_FW_AT_LEAST(2, 2, 7, 14)
#include "../ble-diag/ble_diag_stats.h"
/* 2.2.7.14 HciDrvHandler 0x4b6f3e brackets the fatal error_check with diagnostics. */
#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* 2.2.9.22 (0x4c6a58/0x4c6af2): error_check gets dir/pkt_len 0, then waits up to 200 ms for the
 * urgent recovery log to sync before the radio restart. */
#define HCI_DRV_FATAL(code) do { uint32_t c_ = (code); ble_diag_hci_recover(c_); \
    audio_ble_hci_error_check_4b47ae(c_, 0u, 0u); ble_diag_session_report(3u, (uint8_t)c_); \
    (void)ble_diag_recov_wait(200u); } while (0)
#else
#define HCI_DRV_FATAL(code) do { uint32_t c_ = (code); ble_diag_hci_recover(c_); \
    audio_ble_hci_error_check_4b47ae(c_); ble_diag_session_report(3u, (uint8_t)c_); } while (0)
#endif
#else
#define HCI_DRV_FATAL(code) audio_ble_hci_error_check_4b47ae(code)
#endif
/* Stock-RAM literals rewritten to named objects (sim-test wave 2026-10-26,
 * .waves/sim-fix/apply.py): g2ref_X is the linker symbol X. */
#include <stdint.h>
extern unsigned char g2ref_audio_ble_hci_driver_handler_id[] __asm__("audio_ble_hci_driver_handler_id");
extern unsigned char g2ref_audio_ble_hci_radio_active[] __asm__("audio_ble_hci_radio_active");
extern unsigned char g2ref_audio_ble_hci_radio_command_cell[] __asm__("audio_ble_hci_radio_command_cell");
extern unsigned char g2ref_audio_ble_hci_radio_context_ptr[] __asm__("audio_ble_hci_radio_context_ptr");
extern unsigned char g2ref_audio_ble_hci_radio_pending[] __asm__("audio_ble_hci_radio_pending");
extern unsigned char g2ref_audio_ble_hci_radio_scheduler_state[] __asm__("audio_ble_hci_radio_scheduler_state");
extern unsigned char g2ref_audio_ble_hci_radio_timer[] __asm__("audio_ble_hci_radio_timer");
extern unsigned char g2ref_g2_stock_ram_20000da8[] __asm__("g2_stock_ram_20000da8");
extern unsigned char g2ref_g2_stock_ram_200704e8[] __asm__("g2_stock_ram_200704e8");
extern void *hciCmdAlloc(uint16_t opcode,uint16_t len); /* native 0x52ae38 */
extern void hciCmdSend(void *pkt); /* native 0x52ae5e */
/* Native 0x52b620 (tsv-labelled HciReadBufSizeCmd) sends opcode 0x1001, not
 * Cordio's 0x1005: stock `movs r1,#0; movw r0,#4097; bl 0x52ae38; ...bl 0x52ae5e`
 * at 0x52b620..0x52b638.  Stock sim log sends 01011000 here; we sent 01051000. */
static void audio_ble_hci_read_buf_size_cmd_52b620(void) {
    void *pkt=hciCmdAlloc(0x1001u,0u);
    if(pkt!=0)hciCmdSend(pkt);
}
extern void WsfTimerStartMs(void *,uint32_t); /* native 0x52a4c4 */
extern void WsfTimerStop(void *); /* selected 0x52a4d2 */
extern uint32_t audio_ble_hci_serial_rx_incoming_530186(void *,uint16_t);
extern void audio_ble_wsf_set_event(uint32_t,uint32_t);
extern int32_t audio_ble_radio_exchange_receive_52e1ea(void *,void *,uint32_t *);
extern int32_t audio_ble_radio_exchange_begin_52e0d2(void *,const void *,uint32_t);
extern uint32_t audio_ble_hci_ring_consume_5300e2(void *,void *,uint32_t);
#if G2_FW_AT_LEAST(2, 2, 9, 22)
extern void audio_ble_hci_error_check_4b47ae(uint32_t, uint8_t, uint32_t); /* 0x4c63f2 */
#else
extern void audio_ble_hci_error_check_4b47ae(uint32_t);
#endif
extern void audio_ble_hci_boot_delay_491102(uint32_t);
extern void audio_ble_hci_driver_radio_shutdown(void);
extern void audio_ble_hci_driver_radio_boot(uint8_t);
extern void audio_ble_hci_driver_empty_queue_4b4d18(void);
extern void audio_ble_dm_device_reset(void); /* 0x4b3026: stock bl at 0x4b4c24 after empty_queue */
#define W(a) (*(volatile uint32_t *)(uintptr_t)(a))
#define B(a) (*(volatile uint8_t *)(uintptr_t)(a))
static uint32_t get32(const volatile uint8_t *p) {
    return (uint32_t)p[0]|((uint32_t)p[1]<<8u)|((uint32_t)p[2]<<16u)|((uint32_t)p[3]<<24u);
}
#if G2_FW_AT_LEAST(2, 2, 10, 10)
extern void app_ble_recov_mark_4cb8a8(void); /* 2.2.10.10 0x4cb8a8 */
#endif
static void restart(void) {
#if G2_FW_AT_LEAST(2, 2, 10, 10)
    /* 2.2.10.10 HciDrvHandler 0x4c8b9a/0x4c8c38: mark the radio reset executed first. */
    app_ble_recov_mark_4cb8a8();
#endif
    audio_ble_hci_driver_radio_shutdown();
    audio_ble_hci_driver_radio_boot(0u);
    audio_ble_hci_driver_empty_queue_4b4d18();
    audio_ble_dm_device_reset();
}
uint32_t audio_ble_handler_4b4ab2(uint32_t ignored,const void *message,
                                    uint32_t ignored3,uint32_t high) {
    (void)ignored;(void)ignored3;
    if(message!=0 && ((const uint8_t *)message)[2u]==2u) {
        audio_ble_hci_read_buf_size_cmd_52b620();
        WsfTimerStartMs((void *)(uintptr_t)((uint32_t)(uintptr_t)g2ref_audio_ble_hci_radio_timer),10000u);
        return high;
    }
    uint32_t iterations=0u,received_blocks=0u,write_failures=0u,next=0u;
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    uint32_t fail_total=0u,last_fail=0u,last_fail_len=0u; /* 922 r5, [sp+4], r7 */
#endif
    uint32_t total=W(((uint32_t)(uintptr_t)g2ref_audio_ble_hci_radio_active)),done=W(((uint32_t)(uintptr_t)g2ref_audio_ble_hci_radio_pending));
    if(done<total) {
        uint32_t got=audio_ble_hci_serial_rx_incoming_530186(
            (void *)(uintptr_t)(W(((uint32_t)(uintptr_t)g2ref_g2_stock_ram_20000da8+0x4u))+done),(uint16_t)(total-done));
        done+=got;W(((uint32_t)(uintptr_t)g2ref_audio_ble_hci_radio_pending))=done;
        if(done!=total) {
            audio_ble_wsf_set_event(B(((uint32_t)(uintptr_t)g2ref_audio_ble_hci_driver_handler_id)),1u);
            return high;
        }
        W(((uint32_t)(uintptr_t)g2ref_audio_ble_hci_radio_active))=0u;W(((uint32_t)(uintptr_t)g2ref_audio_ble_hci_radio_pending))=0u;
    }
    for(;;) {
        next=iterations+1u;
        if(iterations>=1000u)break;
        iterations=next;
        if((W(0x40010410u)&0x00200000u)!=0u) {
            high=W(((uint32_t)(uintptr_t)g2ref_audio_ble_hci_radio_command_cell));
            WsfTimerStop((void *)(uintptr_t)((uint32_t)(uintptr_t)g2ref_audio_ble_hci_radio_timer));
            WsfTimerStartMs((void *)(uintptr_t)((uint32_t)(uintptr_t)g2ref_audio_ble_hci_radio_timer),10000u);
            W(((uint32_t)(uintptr_t)g2ref_audio_ble_hci_radio_active))=0u;
            int32_t result=audio_ble_radio_exchange_receive_52e1ea(
                (void *)(uintptr_t)W(((uint32_t)(uintptr_t)g2ref_audio_ble_hci_radio_context_ptr)),
                (void *)(uintptr_t)((uint32_t)(uintptr_t)g2ref_g2_stock_ram_200704e8+0x4u),
                (uint32_t *)(uintptr_t)((uint32_t)(uintptr_t)g2ref_audio_ble_hci_radio_active));
            if(W(((uint32_t)(uintptr_t)g2ref_audio_ble_hci_radio_active))>0x100u)
#if G2_FW_AT_LEAST(2, 2, 9, 22)
                audio_ble_hci_error_check_4b47ae(0x09000002u, 0u,
                    W(((uint32_t)(uintptr_t)g2ref_audio_ble_hci_radio_active))); /* 0x4c69dc */
#else
                audio_ble_hci_error_check_4b47ae(0x09000002u);
#endif
            if(result==0) {
                uint32_t tries=0u;
                while(tries<2000u && (W(0x40010410u)&0x00200000u)!=0u &&
                      W(((uint32_t)(uintptr_t)g2ref_audio_ble_hci_radio_command_cell))==high) {
                    audio_ble_hci_boot_delay_491102(1u);
                    tries++;
                }
                uint32_t got=audio_ble_hci_serial_rx_incoming_530186(
                    (void *)(uintptr_t)W(((uint32_t)(uintptr_t)g2ref_g2_stock_ram_20000da8+0x4u)),
                    (uint16_t)W(((uint32_t)(uintptr_t)g2ref_audio_ble_hci_radio_active)));
                W(((uint32_t)(uintptr_t)g2ref_audio_ble_hci_radio_pending))=got;
                if(got!=W(((uint32_t)(uintptr_t)g2ref_audio_ble_hci_radio_active))) {
                    audio_ble_wsf_set_event(B(((uint32_t)(uintptr_t)g2ref_audio_ble_hci_driver_handler_id)),1u);
                    break;
                }
                W(((uint32_t)(uintptr_t)g2ref_audio_ble_hci_radio_active))=0u;W(((uint32_t)(uintptr_t)g2ref_audio_ble_hci_radio_pending))=0u;
                received_blocks++;
            } else {
                HCI_DRV_FATAL((uint32_t)result);
                restart();
                return high;
            }
            if(received_blocks>3u) {
                audio_ble_wsf_set_event(B(((uint32_t)(uintptr_t)g2ref_audio_ble_hci_driver_handler_id)),1u);
                break;
            }
        } else {
            volatile uint8_t *ring=(volatile uint8_t *)(uintptr_t)((uint32_t)(uintptr_t)g2ref_audio_ble_hci_radio_scheduler_state);
            if(get32(ring+8u)==0u)break;
            uint32_t pointer=get32(ring+0x14u)+get32(ring+4u);
            uint32_t length=get32((volatile uint8_t *)(uintptr_t)pointer);
            int32_t result=audio_ble_radio_exchange_begin_52e0d2(
                (void *)(uintptr_t)W(((uint32_t)(uintptr_t)g2ref_audio_ble_hci_radio_context_ptr)),
                (const void *)(uintptr_t)(pointer+4u),length);
            if(result==0) {
                WsfTimerStop((void *)(uintptr_t)((uint32_t)(uintptr_t)g2ref_audio_ble_hci_radio_timer));
                WsfTimerStartMs((void *)(uintptr_t)((uint32_t)(uintptr_t)g2ref_audio_ble_hci_radio_timer),10000u);
                (void)audio_ble_hci_ring_consume_5300e2((void *)ring,0,1u);
                write_failures=0u;iterations=0u;
            } else {
                write_failures++;
#if G2_FW_AT_LEAST(2, 2, 9, 22)
                last_fail=(uint32_t)result;
                last_fail_len=get32((volatile uint8_t *)(uintptr_t)pointer);
                fail_total++;
                if(write_failures>=33u) { /* 922 0x4c6abc */
#else
                if(write_failures>=0x2711u) {
#endif
                    audio_ble_wsf_set_event(B(((uint32_t)(uintptr_t)g2ref_audio_ble_hci_driver_handler_id)),1u);
                    break;
                }
            }
        }
    }
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    if(fail_total!=0u) /* 922 0x4c6ad2: report the last failed write */
        audio_ble_hci_error_check_4b47ae(last_fail!=0u ? last_fail : 0x09000006u, 1u, last_fail_len);
#endif
    if(next==1000u) {
        HCI_DRV_FATAL(0x09000006u);
        restart();
    }
    return high;
}
