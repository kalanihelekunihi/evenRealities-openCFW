/* Native _bleSlaveSecReq 0x46df7e and connected Cordio 0x4b4684,
 * DmSecSlaveReq 0x52bb00. Live profile pointer cell is 0x20074358. */
#include <stdint.h>
#include "../../include/g2_fw_version.h"

extern const uint8_t *audio_ble_comm_profile_slot;
extern uint8_t DmConnSecLevel(uint8_t);
extern void *WsfMsgAlloc(uint16_t);
extern void SmpDmMsgSend(void *);
extern void Calc128Cpy(uint8_t *, const uint8_t *);
extern void WsfMsgSend(uint8_t, void *);
extern uint8_t audio_ble_dm_handler_state[]; /* dmCb RAM 0x20073b78 */
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);

static const char module[]="ble.Slave";
static const char source[]=G2_STOCK_ROOT "\\platform\\ble\\app_ble_peripheral.c";
static const char function[]="_bleSlaveSecReq";
static const char message[]="AppSlaveSecurityReq connId = %d";
static const char message_short[]="[ble.Slave]AppSlaveSecurityReq connId = %d";
#if G2_FW_AT_LEAST(2, 2, 9, 22)
extern volatile uint8_t audio_ble_enc_flag_2007731d; /* display_ble_slave_proc_callbacks.c */
static const char skip_message[]="SecReq skipped: SMP in progress, connId = %d";
static const char skip_short[]="[ble.Slave]SecReq skipped: SMP in progress, connId = %d";
#endif

void audio_ble_dm_sec_slave_req_body(uint32_t connection,uint32_t policy)
{
    uint8_t *packet=WsfMsgAlloc(6u);
    if (packet==0) return;
    packet[0]=(uint8_t)connection;
    packet[1]=0u;
    packet[2]=5u;
    packet[4]=(uint8_t)policy;
    SmpDmMsgSend(packet);
}


extern void audio_ble_slave_security_apply(uint8_t connection); /* 0x4b4684: bl 0x46dfca; opencfw U5 Cordio unit provides it */

/* Stock 0x46DF7E (_bleSlaveSecReq). The stock epilogue popped spilled
 * argument words (or their log-argument overwrites) into R0:R1; the only
 * caller (display_ble_slave_proc_msg.c) declares it void. */
/* 2.2.9.22 _bleSlaveSecReq 0x471EBC: skip (line 394) while the SMP/encryption flag 0x2007731d is set;
 * request log line 397. */
void audio_ble_slave_security_request(uint8_t id)
{
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    if (audio_ble_enc_flag_2007731d!=0u) {
        if (audio_log_flags()&2u)
            audio_log_extended(4u,module,source,function,G2_FW_SINCE(2, 2, 10, 10, 511u, 394u),skip_message,id);
        if ((audio_log_flags()&1u)||(audio_log_flags()&4u))
            (void)compressed_log_output(0x10400000u,skip_short,skip_short,id);
        return;
    }
#endif
    if (audio_log_flags()&2u) {
        audio_log_extended(4u,module,source,function,G2_FW_SINCE(2, 2, 10, 10, 514u, G2_FW_SINCE(2, 2, 9, 22, 397u, G2_FW_SINCE(2, 2, 7, 14, 0x139u, 0x138u))),message,id);
    }
    if ((audio_log_flags()&1u)||(audio_log_flags()&4u))
        (void)compressed_log_output(0x10400000u,message_short,message_short,id);
    audio_ble_slave_security_apply(id);
}

/* Stock 2.2.6.10 message at 0x52bacc. Byte 3 is left as allocated. */
void audio_ble_slave_set_features_52bacc(uint32_t conn, uint32_t profile,
                                          uint32_t mode, uint32_t flags,
                                          uint32_t supported)
{
    uint8_t *p = WsfMsgAlloc(8u);
    if (p != 0) {
        *(uint16_t *)(void *)p = (uint8_t)conn;
        p[2] = 2u;
        p[4] = (uint8_t)profile;
        p[5] = (uint8_t)mode;
        p[6] = (uint8_t)(flags & 7u);
        p[7] = (uint8_t)(supported & 7u);
        SmpDmMsgSend(p);
    }
}

/* Stock DmSecLtkRsp 0x52BB20: byte 3 and an absent key remain untouched. */
void audio_ble_dm_sec_resolve_52bb20(uint32_t conn, uint32_t found,
                                      uint32_t level, const uint8_t *key)
{
    uint8_t *p = WsfMsgAlloc(22u);
    if (p != 0) {
        *(uint16_t *)(void *)p = (uint8_t)conn;
        p[2] = 41u;
        p[20] = (uint8_t)found;
        p[21] = (uint8_t)level;
        if ((uint8_t)found != 0u)
            Calc128Cpy(p + 4u, key);
        WsfMsgSend(audio_ble_dm_handler_state[12], p);
    }
}
