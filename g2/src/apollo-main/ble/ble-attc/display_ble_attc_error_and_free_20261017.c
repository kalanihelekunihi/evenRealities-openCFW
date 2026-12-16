/* Reconstructed Cordio ATT client handlers. */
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

static uint16_t read16(const uint8_t *p) { return (uint16_t)p[0] | ((uint16_t)p[1] << 8); }
static void write16(uint8_t *p, uint16_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
void audio_ble_attc_proc_find_or_read_rsp_4b52c2(uint8_t *ccb, uint32_t payload_len,
                                                  const uint8_t *packet, uint8_t *event)
{
    const uint8_t *cursor = packet + 9;
    const uint8_t *end = packet + 8 + (uint16_t)payload_len;
    uint8_t param_len;
    if (ccb[6] == 2) param_len = *cursor++ == 1 ? 2 : 16;
    else if (ccb[6] == 4) param_len = (uint8_t)(*cursor++ - 2);
    else param_len = (uint8_t)(*cursor++ - 4);
    uint16_t next = read16(ccb + 18);
    while (cursor < end) {
        uint16_t handle = read16(cursor);
        cursor += 2;
        if (!handle || !next || handle < next || handle > read16(ccb + 20)) {
            event[3] = 0x73;
            break;
        }
        if (ccb[6] == 8) {
            uint16_t previous = handle;
            handle = read16(cursor);
            cursor += 2;
            if (!handle || handle < previous || handle < next || handle > read16(ccb + 20)) {
                event[3] = 0x73;
                break;
            }
        }
        next = handle == 0xffff ? 0 : (uint16_t)(handle + 1);
        cursor += param_len;
        if (cursor > end) {
            event[3] = 0x73;
            break;
        }
    }
    if (!event[3] && ccb[7] == 1) {
        if (!next || next == (uint16_t)(read16(ccb + 20) + 1)) ccb[7] = 0;
        else {
            write16(ccb + 18, next);
            write16(ccb + 12, next);
        }
    }
}

void audio_ble_attc_proc_prep_write_rsp_539dcc(uint8_t *ccb, uint32_t unused,
                                               const uint8_t *packet, uint8_t *event)
{
    (void)unused; (void)packet;
    if (ccb[7] == 1 && *(uint16_t *)(ccb + 16) == 0) ccb[7] = 0;
    uint8_t *value = *(uint8_t **)(event + 4);
    *(uint8_t **)(event + 4) = value + 4;
    uint16_t length = (uint16_t)event[8] | ((uint16_t)event[9] << 8);
    length -= 4;
    event[8] = (uint8_t)length;
    event[9] = (uint8_t)(length >> 8);
}

void audio_ble_attc_proc_read_long_rsp_56c454(uint8_t *ccb, uint32_t payload_len,
                                              const uint8_t *packet, const uint8_t *event)
{
    (void)packet;
    if (ccb[7] != 1) return;
    const uint8_t *main_ccb = *(uint8_t **)ccb;
    const uint16_t mtu = *(const uint16_t *)(main_ccb + (uint32_t)ccb[0x28] * 4);
    if ((uint16_t)payload_len < mtu) ccb[7] = 0;
    else *(uint16_t *)(ccb + 18) += *(const uint16_t *)(event + 8);
}

extern uint8_t audio_attc_cb_200610ac[100];

void audio_ble_attc_proc_multi_var_ntf_4b53e4(uint8_t *ccb, uint32_t payload_len,
                                              const uint8_t *packet)
{
    uint8_t *main_ccb = *(uint8_t **)ccb;
    audio_attc_error_event_t event;
    event.event = packet[8] >> 1;
    event.value = packet + 9;
    event.value_length = (uint16_t)(payload_len - 1);
    event.param = main_ccb[14];
    event.status = 0;
    event.continuing = 0;
    void (*callback)(audio_attc_error_event_t *) =
        *(void (**)(audio_attc_error_event_t *))(audio_attc_cb_200610ac + 88);
    if (callback) callback(&event);
    main_ccb[(uint32_t)ccb[0x28] * 4 + 2] |= 0x10;
}

extern uint8_t audio_attc_control_2006f904[];
extern void (*const audio_attc_proc_table_700964[])(uint8_t *, uint16_t, const uint8_t *, audio_attc_error_event_t *);
extern const uint8_t audio_attc_min_len_785270[];
extern void WsfTimerStop(void *);
extern void audio_ble_attc_free_pkt_531ac0(uint8_t *);
extern void audio_ble_attc_send_req_531144(uint8_t *);
extern void attcSetupReq(uint8_t *, uint8_t *);
void audio_ble_attc_proc_rsp_4b5448(uint8_t *ccb, uint32_t payload_len, const uint8_t *packet)
{
    if (!ccb[6]) return;
    uint8_t method = packet[8] >> 1;
    if (method >= 18 || (method && method != ccb[6])) return;
    WsfTimerStop(ccb + 24);
    audio_attc_error_event_t event;
    event.event = method;
    event.value = packet + 9;
    event.value_length = (uint16_t)(payload_len - 1);
    event.handle = *(uint16_t *)(ccb + 12);
    event.status = 0;
    if (audio_attc_proc_table_700964[method]) {
        if ((uint16_t)payload_len < audio_attc_min_len_785270[method]) return;
        audio_attc_proc_table_700964[method](ccb, (uint16_t)payload_len, packet, &event);
    }
    if (!ccb[7] || event.status) {
        ccb[6] = 0;
        audio_ble_attc_free_pkt_531ac0(ccb + 4);
    }
    void (*callback)(audio_attc_error_event_t *) = *(void (**)(audio_attc_error_event_t *))(audio_attc_cb_200610ac + 88);
    if (method != 1 && callback) {
        event.continuing = ccb[7];
        event.param = *(uint16_t *)(ccb + 4);
        callback(&event);
    }
    uint8_t *main_ccb = *(uint8_t **)ccb;
    if (!(main_ccb[(uint32_t)ccb[0x28] * 4 + 2] & 2)) {
        if (*(uint8_t **)(ccb + 8)) audio_ble_attc_send_req_531144(ccb);
        else if (!ccb[0x28]) {
            uint8_t *on_deck = audio_attc_control_2006f904 + 0x180 + (uint32_t)ccb[0x29] * 12;
            if (on_deck[2]) {
                attcSetupReq(ccb, on_deck);
                on_deck[2] = 0;
            }
        }
    }
}

extern uint8_t *attMsgAlloc(uint32_t);
extern void L2cDataReq(uint16_t, uint16_t, uint16_t, uint8_t *);
void audio_ble_attc_proc_ind_4b557a(uint8_t *ccb, uint32_t payload_len,
                                    const uint8_t *packet)
{
    if ((uint16_t)payload_len < 3) return;
    uint8_t *main_ccb = *(uint8_t **)ccb;
    audio_attc_error_event_t event;
    event.event = packet[8] >> 1;
    event.handle = (uint16_t)packet[9] | ((uint16_t)packet[10] << 8);
    event.value = packet + 11;
    event.value_length = (uint16_t)(payload_len - 3);
    event.param = main_ccb[14];
    event.status = 0;
    event.continuing = 0;
    void (*callback)(audio_attc_error_event_t *) = *(void (**)(audio_attc_error_event_t *))(audio_attc_cb_200610ac + 88);
    if (event.handle && callback) callback(&event);
    uint8_t *control = main_ccb + (uint32_t)ccb[0x28] * 4 + 2;
    if (audio_attc_control_2006f904[0x1b4] && event.event == 14) {
        if (!(*control & 2)) {
            uint8_t *confirm = attMsgAlloc(9);
            if (confirm) {
                confirm[8] = 30;
                L2cDataReq(4, *(uint16_t *)(main_ccb + 12), 1, confirm);
            }
        }
        return;
    }
    *control |= 0x10;
}

extern void WsfTaskLock(void);
extern void WsfTaskUnlock(void);
extern uint8_t *attcCcbByConnId(uint8_t, uint8_t);
extern void *WsfMsgAlloc(uint32_t);
extern void WsfMsgSend(uint8_t, void *);
extern void attcExecCallback(uint8_t, uint8_t, uint16_t, uint8_t);

void audio_ble_attc_send_msg_4b5640(uint32_t conn_id, uint32_t handle,
                                    uint32_t message_id, uint8_t *packet,
                                    uint32_t continuing)
{
    WsfTaskLock();
    uint8_t *ccb = attcCcbByConnId((uint8_t)conn_id, 0);
    uint16_t mtu = 0;
    uint8_t timed_out = 0;
    if (ccb) {
        const uint8_t *main_ccb = *(const uint8_t **)ccb;
        mtu = *(const uint16_t *)main_ccb;
        timed_out = (main_ccb[2] & 4) != 0;
    }
    WsfTaskUnlock();
    if (mtu) {
        if (!timed_out) {
            uint16_t data_len = 0;
            if (packet) {
                if ((uint8_t)message_id != 11) data_len = *(uint16_t *)packet;
                else if (!(uint8_t)continuing) data_len = (uint16_t)(**(uint16_t **)packet + 5);
            }
            if (data_len <= mtu) {
                uint8_t *msg = WsfMsgAlloc(12);
                if (msg) {
                    *(uint16_t *)msg = (uint8_t)conn_id;
                    msg[2] = (uint8_t)message_id;
                    msg[3] = (uint8_t)continuing;
                    *(uint8_t **)(msg + 4) = packet;
                    *(uint16_t *)(msg + 8) = (uint16_t)handle;
                    msg[10] = 0;
                    WsfMsgSend(audio_attc_cb_200610ac[96], msg);
                    return;
                }
            } else attcExecCallback((uint8_t)conn_id, (uint8_t)message_id, (uint16_t)handle, 0x77);
        } else attcExecCallback((uint8_t)conn_id, (uint8_t)message_id, (uint16_t)handle, 0x71);
    }
    if (packet) WsfMsgFree(packet);
}

extern void attcSendMsg(uint8_t, uint16_t, uint8_t, uint8_t *, uint8_t);
void audio_ble_attc_find_info_req_4b571e(uint32_t conn_id, uint32_t start_handle,
                                           uint32_t end_handle, uint32_t continuing)
{
    uint8_t *packet = attMsgAlloc(13);
    if (packet) {
        *(uint16_t *)packet = 5;
        *(uint16_t *)(packet + 2) = (uint16_t)start_handle;
        *(uint16_t *)(packet + 4) = (uint16_t)end_handle;
        packet[8] = 4;
        attcSendMsg((uint8_t)conn_id, (uint16_t)start_handle, 2, packet,
                    (uint8_t)continuing);
    }
}

void audio_ble_attc_read_req_4b575a(uint32_t conn_id, uint32_t handle)
{
    uint8_t *packet = attMsgAlloc(11);
    if (packet) {
        *(uint16_t *)packet = 3;
        packet[8] = 10;
        packet[9] = (uint8_t)handle;
        packet[10] = (uint8_t)(handle >> 8);
        attcSendMsg((uint8_t)conn_id, (uint16_t)handle, 5, packet, 0);
    }
}

extern void *memcpy(void *, const void *, unsigned long);
void audio_ble_attc_write_req_4b579c(uint32_t conn_id, uint32_t handle,
                                      uint32_t value_len, const uint8_t *value)
{
    uint8_t *packet = attMsgAlloc((uint16_t)(value_len + 11));
    if (packet) {
        *(uint16_t *)packet = (uint16_t)(value_len + 3);
        packet[8] = 18;
        packet[9] = (uint8_t)handle;
        packet[10] = (uint8_t)(handle >> 8);
        memcpy(packet + 11, value, (uint16_t)value_len);
        attcSendMsg((uint8_t)conn_id, (uint16_t)handle, 9, packet, 0);
    }
}

void audio_ble_attc_mtu_req_4b57fa(uint32_t conn_id, uint32_t mtu)
{
    uint8_t *packet = attMsgAlloc(11);
    if (packet) {
        *(uint16_t *)packet = 3;
        packet[8] = 2;
        packet[9] = (uint8_t)mtu;
        packet[10] = (uint8_t)(mtu >> 8);
        attcSendMsg((uint8_t)conn_id, 0, 1, packet, 0);
    }
}
