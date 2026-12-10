/* Stock 2.3.0.24 terminal.c additions: the app heartbeat watchdog (0x601d02 / 0x601d18) and the
 * display start tick used for the wear-time record on exit (0x20077e9c), both new in 2.3.0.24.
 * Only the ring-connected role (device role 1) tracks the heartbeat. */
#include <stdint.h>
#include "g2_fw_version.h"

#if G2_FW_AT_LEAST(2, 3, 0, 24)
extern uint8_t audio_uart_device_role_get(void);
extern uint32_t osKernelGetTickCount(void);
extern void audio_uart_ring_wear_persist_48eb32(uint32_t, uint32_t, const void *);
extern uint32_t audio_terminal_request_display(uint8_t event, uint32_t value);
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);

/* Stock RAM 0x20108fa8: tick of the last accepted app command (cleared on display exit). */
uint32_t audio_terminal_heartbeat_tick;
/* Stock RAM 0x20077e9c: tick of the terminal display startup. */
uint32_t audio_terminal_display_start_tick;

static const char module[]="terminal";
static const char path[]=G2_STOCK_ROOT "\\app\\gui\\terminal\\terminal.c";
static const char function[]="terminal_heartbeat_check";
static const char timeout[]="terminal heartbeat timeout: elapsed=%lu ms";
static const char timeout_short[]="[terminal]terminal heartbeat timeout: elapsed=%lu ms";
static const uint32_t heartbeat_record[2]={5u,3u}; /* stock ROM 0x7c7724 */

/* Stock 0x601d02 */
void audio_terminal_heartbeat_touch_601d02(void) {
    if (audio_uart_device_role_get()==1u)
        audio_terminal_heartbeat_tick=osKernelGetTickCount();
}

/* Stock 0x601d18 (terminal_heartbeat_check, display tick event): after 20 s without an accepted
 * command, log, restart the watch, record the timeout and close the terminal (display event 5). */
void audio_terminal_heartbeat_check_601d18(void) {
    if (audio_uart_device_role_get()!=1u)
        return;
    uint32_t elapsed=osKernelGetTickCount()-audio_terminal_heartbeat_tick;
    if (elapsed<20001u)
        return;
    if ((audio_log_flags()&2u)!=0u)
        audio_log_extended(1u,module,path,function,G2_FW_SINCE(2, 3, 2, 14, 148u, 0x91u),timeout,elapsed);
    if ((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
        (void)compressed_log_output(0x04400000u,timeout_short,timeout_short,elapsed);
    audio_terminal_heartbeat_touch_601d02();
    uint32_t record[2]={heartbeat_record[0],heartbeat_record[1]};
    audio_uart_ring_wear_persist_48eb32(0x40102u,2u,record);
    (void)audio_terminal_request_display(5u,1u);
}
#endif
