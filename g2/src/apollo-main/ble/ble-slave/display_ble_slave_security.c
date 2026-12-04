/* Native _bleSlaveSecReq 0x46df7e and connected Cordio 0x4b4684,
 * DmSecSlaveReq 0x52bb00. Live profile pointer cell is 0x20074358. */
#include <stdint.h>
#include "../../include/g2_fw_version.h"

extern const uint8_t *audio_ble_comm_profile_slot;
extern uint8_t DmConnSecLevel(uint8_t);
extern void *WsfMsgAlloc(uint16_t);
extern void SmpDmMsgSend(void *);
extern uint32_t audio_log_level(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);

static const char module[]="ble.Slave";
static const char source[]="D:\\01_workspace\\s200_ap510b_iar_git\\platform\\ble\\app_ble_peripheral.c";
static const char function[]="_bleSlaveSecReq";
static const char message[]="AppSlaveSecurityReq connId = %d";
static const char message_short[]="[ble.Slave]AppSlaveSecurityReq connId = %d";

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
void audio_ble_slave_security_request(uint8_t id)
{
    if (audio_log_level()&2u) {
        audio_log_extended(4u,module,source,function,G2_FW_SINCE(2, 2, 7, 14, 0x139u, 0x138u),message,id);
    }
    if ((audio_log_level()&1u)||(audio_log_level()&4u))
        (void)compressed_log_output(0x10400000u,message_short,message_short,id);
    audio_ble_slave_security_apply(id);
}
