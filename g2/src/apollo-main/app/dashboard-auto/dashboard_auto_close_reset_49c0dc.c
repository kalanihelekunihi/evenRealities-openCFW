/* Native dashboard auto-close reset 0x49c0dc..0x49c146, RAM 0x200743d0/d4. */
#include <stdint.h>
extern uint32_t audio_log_wake_allowed(void); /* 0x443484 */
extern uint32_t audio_quicklist_refresh_enabled_4434d0(uint32_t);
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);
/* Bounded neighboring cells; final linker placement and complete allocation extent remain open. */
/* Fix 43 (RAM-init, 2026-11-01): native 0x200743d0/d4 are inside the stock DTCM
 * startup zero range [0x20004558,0x20075048), so stock cstartup clears them at
 * boot. .noinit left them uninitialised: zero in the Renode simulator, random
 * on hardware. Plain zero-init (.bss) so the region table clears them, as stock
 * does; the gap zero row in g2c_gnu_init.c also covers these DTCM literals. */
__attribute__((aligned(4)))
volatile uint32_t audio_dashboard_auto_close_current_200743d0;
__attribute__((aligned(4)))
volatile uint32_t audio_dashboard_auto_close_default_200743d4;
static const char module[]="dashboard";
static const char path[]=G2_STOCK_ROOT "\\app\\gui\\dashboard\\dashboard.c";
static const char function[]="dashboard_reset_auto_close_timeout";
static const char message[]="dashboard reset auto close timeout to %d";
static const char compact[]="[dashboard]dashboard reset auto close timeout to %d";
void audio_dashboard_auto_close_reset_49c0dc(void) {
    if(audio_log_wake_allowed()!=1u || audio_quicklist_refresh_enabled_4434d0(1u)!=1u)
        return;
    audio_dashboard_auto_close_current_200743d0=audio_dashboard_auto_close_default_200743d4;
    if((audio_log_flags()&2u)!=0u)
        audio_log_extended(4u,module,path,function,G2_FW_SINCE(2, 3, 2, 14, 216u, G2_FW_SINCE(2, 3, 0, 24, 210u, G2_FW_SINCE(2, 2, 9, 22, 0x9fu, 0x7eu))),message,
                           audio_dashboard_auto_close_default_200743d4);
    if((audio_log_flags()&1u)!=0u||(audio_log_flags()&4u)!=0u)
        (void)compressed_log_output(0x10400000u,compact,compact,
                                    audio_dashboard_auto_close_default_200743d4);
}
