/* Apollo registry callback 0x5e4488, row 0x30.
 * Native RAM locations 0x2010f4cc and 0x2010fd1c require final placement. */
#include <stdint.h>
#include "g2_fw_version.h"

#if G2_FW_AT_LEAST(2, 3, 0, 24)
/* 2.3.0.24 Terminal_common_data_handler 0x602162 (row 0x30 data callback; 2.2.10.10 0x5fe7f0,
 * functions.tsv calls it terminal_query_reply_handler): the same parse / dispatch / CommResp flow
 * under the terminal action lock, now logging the parse failure (line 0x133), every package
 * (0x13d) and a rejected command (0x144), and refreshing the heartbeat tick (0x601d02) when the
 * command is accepted. */
extern uint8_t audio_registry_ring_connect_buffer[]; /* stock 2.3.0.24 0x20108720 */
extern uint8_t audio_registry_ring_connect_state;    /* stock 2.3.0.24 0x20108fa4 */
extern uint32_t audio_registry_ring_connect_enter_5e438e(uint32_t event);
extern uint32_t audio_registry_ring_connect_parse_5ce990(const void *,uint16_t,uint8_t *);
extern uint32_t audio_registry_ring_connect_notify_5ceaec(uint8_t *,uint32_t);
extern uint32_t audio_registry_ring_connect_check_5e4604(const uint8_t *);
extern void audio_registry_ring_connect_leave_5e43be(void);
extern void audio_terminal_heartbeat_touch_601d02(void);
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);

static const char module[]="terminal";
static const char path[]=G2_STOCK_ROOT "\\app\\gui\\terminal\\terminal.c";
static const char function[]="Terminal_common_data_handler";
static const char parse_failed[]="terminal rx parse failed: status=%lu magic=%u";
static const char parse_failed_short[]="[terminal]terminal rx parse failed: status=%lu magic=%u";
static const char package[]="terminal rx package: command=%d magic=%u tag=%u frame_len=%u";
static const char package_short[]="[terminal]terminal rx package: command=%d magic=%u tag=%u frame_len=%u";
static const char rejected[]="terminal command rejected: command=%d magic=%u ret=%d";
static const char rejected_short[]="[terminal]terminal command rejected: command=%d magic=%u ret=%d";

uint32_t audio_uart_registry_callback_5e4488(uint32_t event,
                                               const void *payload,
                                               uint32_t length) {
    uint8_t *frame=audio_registry_ring_connect_buffer;
    (void)audio_registry_ring_connect_enter_5e438e(event);
    if (event==0u) {
        uint32_t status=audio_registry_ring_connect_parse_5ce990(payload,(uint16_t)length,frame);
        if (status==13u) {
            audio_registry_ring_connect_state=0u;
        } else if (status!=0u) {
            if ((audio_log_flags()&2u)!=0u)
                audio_log_extended(1u,module,path,function,G2_FW_SINCE(2, 3, 2, 14, 325u, 0x133u),parse_failed,status,(uint32_t)frame[1]);
            if ((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
                (void)compressed_log_output(0x04800000u,parse_failed_short,parse_failed_short,
                                            status,(uint32_t)frame[1]);
            audio_registry_ring_connect_state=1u;
        } else {
            uint16_t tag=*(const uint16_t *)(const void *)(frame+2u);
            if ((audio_log_flags()&2u)!=0u)
                audio_log_extended(3u,module,path,function,G2_FW_SINCE(2, 3, 2, 14, 335u, 0x13du),package,(uint32_t)frame[0],
                                   (uint32_t)frame[1],(uint32_t)tag,length);
            if ((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
                (void)compressed_log_output(0x0d000000u,package_short,package_short,(uint32_t)frame[0],
                                            (uint32_t)frame[1],(uint32_t)tag,length);
            uint32_t ret=audio_registry_ring_connect_check_5e4604(frame);
            if (ret==0u) {
                audio_terminal_heartbeat_touch_601d02();
            } else {
                if ((audio_log_flags()&2u)!=0u)
                    audio_log_extended(1u,module,path,function,G2_FW_SINCE(2, 3, 2, 14, 342u, 0x144u),rejected,(uint32_t)frame[0],
                                       (uint32_t)frame[1],ret);
                if ((audio_log_flags()&1u)!=0u || (audio_log_flags()&4u)!=0u)
                    (void)compressed_log_output(0x04c00000u,rejected_short,rejected_short,
                                                (uint32_t)frame[0],(uint32_t)frame[1],ret);
            }
            audio_registry_ring_connect_state=(uint8_t)(ret!=0u);
        }
        (void)audio_registry_ring_connect_notify_5ceaec(&audio_registry_ring_connect_state,frame[1]);
    }
    audio_registry_ring_connect_leave_5e43be();
    return 0u;
}

#else
extern uint8_t audio_registry_ring_connect_buffer[]; /* native 0x2010f4cc */
extern uint8_t audio_registry_ring_connect_state;    /* native 0x2010fd1c */
extern uint32_t audio_registry_ring_connect_enter_5e438e(uint32_t event);
extern uint32_t audio_registry_ring_connect_parse_5ce990(const void *,uint16_t,
                                                          uint8_t *);
extern uint32_t audio_registry_ring_connect_notify_5ceaec(uint8_t *,uint32_t);
extern uint32_t audio_registry_ring_connect_check_5e4604(const uint8_t *);
extern void audio_registry_ring_connect_leave_5e43be(void);

uint32_t audio_uart_registry_callback_5e4488(uint32_t event,
                                               const void *payload,
                                               uint32_t length) {
    (void)audio_registry_ring_connect_enter_5e438e(event);
    if(event==0u) {
        uint32_t status=audio_registry_ring_connect_parse_5ce990(
            payload,(uint16_t)length,audio_registry_ring_connect_buffer);
        if(status==13u) audio_registry_ring_connect_state=0u;
        else if(status!=0u) audio_registry_ring_connect_state=1u;
        else audio_registry_ring_connect_state=
            (uint8_t)(audio_registry_ring_connect_check_5e4604(
                audio_registry_ring_connect_buffer)!=0u);
        (void)audio_registry_ring_connect_notify_5ceaec(
            &audio_registry_ring_connect_state,audio_registry_ring_connect_buffer[1]);
    }
    audio_registry_ring_connect_leave_5e43be();
    return 0u;
}
#endif /* 2.3.0.24 */
