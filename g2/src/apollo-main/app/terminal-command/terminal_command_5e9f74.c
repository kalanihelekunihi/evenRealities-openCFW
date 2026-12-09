/* Apollo terminal_action_session_id_changed, native 0x5e9f74. */
#include <stdint.h>
#include "g2_fw_version.h"

#if !G2_FW_AT_LEAST(2, 3, 0, 24)
extern uint32_t g2_flashdb_candidate_tick(void);
extern void audio_terminal_apply_session_id_changed(uint32_t,uint8_t);
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,
                               uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);

/* Native RAM 0x2006e36c; final linker placement remains open. */
extern uint32_t audio_terminal_session_switch_tick; /* state-base +0x29c (2.2.9.22 +0x2a0) */
#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* 2.2.9.22 0x601618: session 0 resets flag and tick through 0x5ff802; after the apply, a non-zero
 * session sets the switch flag (0x6016a4). Log line 807. */
extern uint8_t audio_terminal_session_switch_pending; /* state-base +0x29c */
extern void audio_terminal_reset_session_switch(void); /* 0x5ff802 */
#endif
static const char module[]="terminal.pb";
static const char path[]=G2_STOCK_ROOT "\\app\\gui\\terminal\\terminal_pb_msg_handler.c";
static const char function[]="terminal_action_session_id_changed";
static const char message[]="block input during session switch content sync: session=%lu tick=%lu";
static const char short_message[]="[terminal.pb]block input during session switch content sync: session=%lu tick=%lu";

uint32_t audio_terminal_command_5e9f74(const void *payload,uint32_t length) {
    (void)length;
    if(payload==0) return UINT32_MAX;
    uint32_t session=*(const uint32_t *)payload;
    if(session!=0u) {
        uint32_t tick=g2_flashdb_candidate_tick();
        audio_terminal_session_switch_tick=tick==0u?1u:tick;
        if((audio_log_flags()&2u)!=0u)
            audio_log_extended(3u,module,path,function,G2_FW_SINCE(2, 2, 9, 22, 807u, 795u),message,
                               session,audio_terminal_session_switch_tick);
        if((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
            (void)compressed_log_output(0x0c800000u,short_message,short_message,
                                        session,audio_terminal_session_switch_tick);
    } else {
#if G2_FW_AT_LEAST(2, 2, 9, 22)
        audio_terminal_reset_session_switch();
#else
        audio_terminal_session_switch_tick=0;
#endif
    }
    audio_terminal_apply_session_id_changed(session,1u);
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    if(*(const uint32_t *)payload!=0u) audio_terminal_session_switch_pending=1u;
#endif
    return 0;
}
#endif /* !2.3.0.24 */
