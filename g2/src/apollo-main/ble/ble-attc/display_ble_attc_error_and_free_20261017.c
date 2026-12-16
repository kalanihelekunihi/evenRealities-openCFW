/* Cordio attcProcErrRsp 0x4b5230 and attcFreePkt 0x531ac0. */
#include <stdint.h>

extern void WsfMsgFree(void *);

typedef struct {
    uint16_t param;
    uint8_t event;
    uint8_t status;
    const uint8_t *value;
    uint16_t value_length;
    uint16_t handle;
    uint8_t continuing;
} audio_attc_error_event_t;


void audio_ble_attc_free_pkt_531ac0(uint8_t *message)
{
    void *packet = *(void **)(message + 4u);
    if (packet != 0) {
        WsfMsgFree(packet);
        *(void **)(message + 4u) = 0;
    }
}

void audio_ble_attc_proc_err_rsp_4b5230(const uint8_t *ccb, uint32_t unused,
                                        const uint8_t *packet, audio_attc_error_event_t *event)
{
    (void)unused;
    const uint8_t opcode = ccb[6];
    event->event = opcode;
    if (opcode != 5 && opcode != 6 && opcode != 9 && opcode != 11) {
        const volatile uint8_t *handle = packet + 10;
        event->handle = (uint16_t)handle[0] | ((uint16_t)handle[1] << 8);
    }
    const uint8_t status = packet[12];
    event->status = status == 0 ? 0x75 : status;
    event->value_length = 0;
}

extern uint8_t audio_ble_att_cfg_ptr_200004b4[4];
extern uint16_t HciGetMaxRxAclLen(void);
extern void attSetMtu(uint8_t *, uint8_t, uint16_t, uint16_t);

void audio_ble_attc_proc_mtu_rsp_4b527a(uint8_t *ccb, uint32_t unused,
                                        const uint8_t *packet)
{
    (void)unused;
    uint16_t peer = (uint16_t)packet[9] | ((uint16_t)packet[10] << 8);
    if (peer < 247) peer = 247;
    const uint16_t max_acl = HciGetMaxRxAclLen();
    const uint8_t *config = *(const uint8_t *const *)(const void *)audio_ble_att_cfg_ptr_200004b4;
    const uint16_t configured = (uint16_t)config[4] | ((uint16_t)config[5] << 8);
    const uint16_t local = (int32_t)configured < (int32_t)max_acl - 4
        ? configured : (uint16_t)(HciGetMaxRxAclLen() - 4);
    attSetMtu(*(uint8_t **)ccb, ccb[0x28], peer, local);
}
