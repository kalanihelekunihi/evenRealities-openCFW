/* Native 0x4b480a retry/reconfigure parent. Product cells are live RAM
 * authenticated by literals 0x4b4d4c..0x4b4d60; no seed is invented. */
#include <stdint.h>
#include "../../include/g2_fw_version.h"
#if G2_FW_AT_LEAST(2, 2, 7, 14)
#include "../ble-diag/ble_diag_stats.h"
#endif
/* Stock-RAM literals rewritten to named objects (sim-test wave 2026-10-26,
 * .waves/sim-fix/apply.py): g2ref_X is the linker symbol X. */
#include <stdint.h>
extern unsigned char g2ref_audio_ble_hci_radio_revision_cell[] __asm__("audio_ble_hci_radio_revision_cell");
extern unsigned char g2ref_g2_stock_ram_200036d8[] __asm__("g2_stock_ram_200036d8");
extern unsigned char g2ref_g2_stock_ram_20074948[] __asm__("g2_stock_ram_20074948");
extern uint32_t audio_ble_radio_configure_52e5ce(void *,uint32_t,uint32_t);
extern uint32_t audio_ble_radio_tune_52e5f2(uint32_t,uint32_t);
extern int32_t audio_ble_radio_attempt_52edf0(void *,uint32_t);
extern void audio_ble_radio_commit_52eefa(void *,uint32_t);
extern void audio_ble_radio_ready_44b0ae(void);
extern int32_t audio_ble_radio_context_check_52e4b4(void *);
extern void audio_ble_radio_dispatch_set_52edd8(uint32_t);
extern void audio_ble_hci_boot_log_4733ee(const char *,...);
/* NUL-terminated literals authenticated at stock 0x777984/0x7602d0. */
const char audio_ble_hci_radio_reconfigure_ok_log_777984[] =
    "Update image success \r\n";
const char audio_ble_hci_radio_reconfigure_fail_log_7602d0[] =
    "Update image fail, status:%d\r\n";
#define U32(a) (*(volatile uint32_t *)(uintptr_t)(a))
#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* 2.2.9.22 _bleEm9305Dfu 0x4c6454 (hci_drv_em9305.c, replaces em9305_update_image): start log,
 * up to two attempts with per-attempt fail logs; success logs urgently ("-> mcu reset"), waits up to
 * 200 ms for the compact log to drain, then ble_radio_ready. The update diag record is written on
 * success inside the loop and again after it, as stock does. */
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);
extern uint32_t compressed_log_output_urgent_43d090(uint32_t mask, const char *format, const char *copy, ...);
extern uint8_t compress_log_flush_wait_43d2de(uint32_t seq, uint32_t timeout_ms);
extern uint8_t compress_log_flush_and_wait_43d360(uint32_t timeout_ms);
static const char dfu_module[]="hci.drv";
static const char dfu_path[]=G2_STOCK_ROOT "\\third_party\\cordio\\ble-host\\sources\\hci\\ambiq\\em9305\\hci_drv_em9305.c";
static const char dfu_function[]="_bleEm9305Dfu";
#define DFU_LOG(level,line,mask,plain,short_text,...) do { \
 if(audio_log_flags()&2u)audio_log_extended(level,dfu_module,dfu_path,dfu_function,line,plain,##__VA_ARGS__); \
 if((audio_log_flags()&1u)||(audio_log_flags()&4u)) \
  (void)compressed_log_output(mask,short_text,short_text,##__VA_ARGS__); \
} while(0)
#endif
uint32_t audio_ble_hci_radio_reconfigure_4b480a(void *context,uint32_t r1,
                                                uint32_t r2,uint32_t r3) {
    (void)r1;(void)r2;
    (void)audio_ble_radio_configure_52e5ce((void *)(uintptr_t)((uint32_t)(uintptr_t)g2ref_g2_stock_ram_200036d8+0x4u),4u,
                                            U32(((uint32_t)(uintptr_t)g2ref_g2_stock_ram_20074948+0x28u)));
    (void)audio_ble_radio_tune_52e5f2(U32(((uint32_t)(uintptr_t)g2ref_g2_stock_ram_20074948+0x24u)),U32(((uint32_t)(uintptr_t)g2ref_g2_stock_ram_20074948+0x20u))&0xffu);
    uint8_t attempts=0u;
    int32_t result;
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    {
        uint32_t target=U32(((uint32_t)(uintptr_t)g2ref_audio_ble_hci_radio_revision_cell));
        DFU_LOG(3u,G2_FW_SINCE(2, 2, 10, 10, 434u, 431u),0x0c800000u,"[DFU] start target_ver=%x retry_max=%u",
                "[hci.drv][DFU] start target_ver=%x retry_max=%u",target,2u);
        do {
            attempts++;
            result=audio_ble_radio_attempt_52edf0(context,1u);
            if(result==0) {
                audio_ble_hci_boot_log_4733ee(audio_ble_hci_radio_reconfigure_ok_log_777984);
                audio_ble_radio_commit_52eefa(context,U32(((uint32_t)(uintptr_t)g2ref_audio_ble_hci_radio_revision_cell)));
                ble_diag_em9305_update(0u,attempts,target,1u);
                uint32_t seq=compressed_log_output_urgent_43d090(0x0c800000u,
                    "[hci.drv][DFU] success ver=%x attempts=%u -> mcu reset",
                    "[hci.drv][DFU] success ver=%x attempts=%u -> mcu reset",target,attempts);
                if(seq!=0u)(void)compress_log_flush_wait_43d2de(seq,200u);
                else (void)compress_log_flush_and_wait_43d360(200u);
                audio_ble_radio_ready_44b0ae();
            } else {
                audio_ble_hci_boot_log_4733ee(audio_ble_hci_radio_reconfigure_fail_log_7602d0,result);
                DFU_LOG(2u,G2_FW_SINCE(2, 2, 10, 10, 489u, 486u),0x08800000u,"[DFU] attempt %u failed status=%d",
                        "[hci.drv][DFU] attempt %u failed status=%d",attempts,result);
                audio_ble_radio_dispatch_set_52edd8(1u);
            }
        } while(attempts<2u && result!=0);
        if(result!=0)
            DFU_LOG(1u,G2_FW_SINCE(2, 2, 10, 10, 500u, 497u),0x04c00000u,"[DFU] final fail attempts=%u status=%d ver=%x",
                    "[hci.drv][DFU] final fail attempts=%u status=%d ver=%x",attempts,result,target);
        ble_diag_em9305_update((uint32_t)result,attempts,target,1u);
        return r3;
    }
#endif
#if G2_FW_AT_LEAST(2, 2, 7, 14)
    /* 2.2.7.14 em9305_update_image 0x4b6c52 reads the revision once, before the loop. */
    uint32_t revision=U32(((uint32_t)(uintptr_t)g2ref_audio_ble_hci_radio_revision_cell));
#define RECONF_REVISION revision
#else
#define RECONF_REVISION U32(((uint32_t)(uintptr_t)g2ref_audio_ble_hci_radio_revision_cell))
#endif
    do {
        attempts++;
        result=audio_ble_radio_attempt_52edf0(context,1u);
        if(result==0) {
            audio_ble_hci_boot_log_4733ee(audio_ble_hci_radio_reconfigure_ok_log_777984);
            audio_ble_radio_commit_52eefa(context,RECONF_REVISION);
            audio_ble_radio_ready_44b0ae();
            (void)audio_ble_radio_context_check_52e4b4(context);
        } else {
            audio_ble_hci_boot_log_4733ee(audio_ble_hci_radio_reconfigure_fail_log_7602d0,result);
            audio_ble_radio_dispatch_set_52edd8(1u);
        }
    } while(attempts<2u && result!=0);
#if G2_FW_AT_LEAST(2, 2, 7, 14)
    ble_diag_em9305_update((uint32_t)result,attempts,revision,1u);
#endif
#undef RECONF_REVISION
    return r3;
}
