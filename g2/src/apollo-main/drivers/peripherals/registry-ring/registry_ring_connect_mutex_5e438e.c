/* Apollo ring-connect mutex wrappers 0x5e438e and 0x5e43be (terminal_action_lock / terminal_action_unlock).
 * 2.3.0.24 0x601e12 / 0x601ecc (2.3.2.14 0x6193fe / 0x6194b8): failures are logged (lines 168 / 175 / 186,
 * 2.3.2.14 171 / 178 / 189); the return values are unchanged. */
#include <stdint.h>
#include "g2_fw_version.h"

extern uint32_t audio_registry_ring_connect_mutex_handle; /* native 0x20074a84 */
extern uint32_t audio_registry_ring_connect_mutex_init_5e4326(void);
extern int32_t audio_file_mutex_acquire(void *,uint32_t); /* selected 0x4497b6 */
extern int32_t audio_file_mutex_release(void *);        /* selected 0x44981c */

#if G2_FW_AT_LEAST(2, 3, 0, 24)
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);
static const char module[]="terminal";
static const char path[]=G2_STOCK_ROOT "\\app\\gui\\terminal\\terminal.c";
static const char lock_fn[]="terminal_action_lock";
static const char unlock_fn[]="terminal_action_unlock";
static const char init_failed[]="terminal action mutex init failed";
static const char init_failed_c[]="[terminal]terminal action mutex init failed";
static const char acquire_failed[]="terminal action mutex acquire failed: %d";
static const char acquire_failed_c[]="[terminal]terminal action mutex acquire failed: %d";
static const char release_failed[]="terminal action mutex release failed: %d";
static const char release_failed_c[]="[terminal]terminal action mutex release failed: %d";

uint32_t audio_registry_ring_connect_enter_5e438e(uint32_t unused) {
    (void)unused;
    if(audio_registry_ring_connect_mutex_handle==0u &&
       audio_registry_ring_connect_mutex_init_5e4326()!=0u) {
        if((audio_log_flags()&2u)!=0u)
            audio_log_extended(1u,module,path,lock_fn,G2_FW_SINCE(2, 3, 2, 14, 171u, 168u),init_failed);
        if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
            (void)compressed_log_output(0x04000000u,init_failed_c,init_failed_c);
        return 0u;
    }
    const int32_t rc=audio_file_mutex_acquire(
        (void *)(uintptr_t)audio_registry_ring_connect_mutex_handle,UINT32_MAX);
    if(rc==0) return 1u;
    if((audio_log_flags()&2u)!=0u)
        audio_log_extended(1u,module,path,lock_fn,G2_FW_SINCE(2, 3, 2, 14, 178u, 175u),acquire_failed,rc);
    if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
        (void)compressed_log_output(0x04400000u,acquire_failed_c,acquire_failed_c,rc);
    return 0u;
}

void audio_registry_ring_connect_leave_5e43be(void) {
    if(audio_registry_ring_connect_mutex_handle==0u) return;
    const int32_t rc=audio_file_mutex_release(
        (void *)(uintptr_t)audio_registry_ring_connect_mutex_handle);
    if(rc==0) return;
    if((audio_log_flags()&2u)!=0u)
        audio_log_extended(1u,module,path,unlock_fn,G2_FW_SINCE(2, 3, 2, 14, 189u, 186u),release_failed,rc);
    if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
        (void)compressed_log_output(0x04400000u,release_failed_c,release_failed_c,rc);
}
#else
uint32_t audio_registry_ring_connect_enter_5e438e(uint32_t unused) {
    (void)unused;
    if(audio_registry_ring_connect_mutex_handle==0u &&
       audio_registry_ring_connect_mutex_init_5e4326()!=0u) return 0u;
    return (uint32_t)(audio_file_mutex_acquire(
        (void *)(uintptr_t)audio_registry_ring_connect_mutex_handle,UINT32_MAX)==0);
}

void audio_registry_ring_connect_leave_5e43be(void) {
    if(audio_registry_ring_connect_mutex_handle!=0u)
        (void)audio_file_mutex_release(
            (void *)(uintptr_t)audio_registry_ring_connect_mutex_handle);
}
#endif
