/* ESS (echo/self-test GATT service) profile, stock
 * D:\01_workspace\s200_ap510b_iar_git\platform\ble\profiles\ess\profile_ess.c.
 * Native 0x4be2b4..0x4be2d6 (essWriteCallback) and 0x4be2f6..0x4be384
 * (APP_BleEssSendDataMsg); inline string "ESS" at 0x4be388, literal pool
 * 0x4be38c..0x4be3a4. The other ESS entries live in ble/ble-profile and
 * ble/ble-slave.
 *
 * A write is hex-dumped and echoed straight back as a notification. Every
 * path that does not post a message signals tx-complete so the BLE msgtx
 * thread is not left waiting. */
#include <stdint.h>
#include <stddef.h>

typedef struct {
    uint16_t param;      /* +0 connId */
    uint8_t event;       /* +2 0xa9 ESS send */
    uint8_t status;      /* +3 */
    const uint8_t *data; /* +4 */
    uint16_t length;     /* +8 */
} g2_profile_send_msg_t;
_Static_assert(sizeof(g2_profile_send_msg_t) == 12u, "WsfMsgAlloc(12)");

extern uint8_t audio_ble_ess_handler_state[4]; /* RAM 0x200748a8 essCb */

extern uint32_t audio_log_flags(void); /* 0x43d0ce */
extern void audio_log_extended(uint8_t, const char *, const char *, const char *, uint32_t, const char *, ...); /* 0x43d574 */
extern uint32_t compress_log_output(uint32_t, const char *, const char *, ...); /* 0x43ce9e */
extern void audio_dump_hex(const char *label, uint32_t width, const uint8_t *data, uint32_t length); /* 0x43dacc elog hexdump */
extern uint8_t profile_get_conn_state_byte(void); /* 0x46efd8 */
extern uint32_t semantic_OtaTransferActive(void); /* 0x4487ac */
#if G2_FW_AT_LEAST(2, 3, 0, 24)
/* 2.3.0.24: the ESS tx-complete goes to the msgtx ESS ring (0x47e654) instead of the WSF tx semaphore. */
extern void Thread_MsgEssTxDone(void); /* 0x47e654 */
extern uint32_t Thread_MsgEssSendDirect(const uint8_t *data, uint16_t length); /* 0x47e610 */
extern void *audio_queue_copy_bytes(void *dst, const void *src, uint32_t length); /* 0x439be4 */
#define ess_tx_complete() Thread_MsgEssTxDone()
#else
extern void thread_ble_wsf_tx_complete_notify(void); /* 0x4d0c36 */
#define ess_tx_complete() thread_ble_wsf_tx_complete_notify()
#endif
extern void *WsfMsgAlloc(uint16_t length); /* 0x4bf99e */
extern void WsfMsgSend(uint8_t handler, void *message); /* 0x4bf9ba */

static const char dump_label[] = "ESS"; /* ROM 0x4be388 */
static const char module_tag[] = "profile.ess"; /* ROM 0x78b7f8 */
static const char source_file[] =
    G2_STOCK_ROOT "\\platform\\ble\\profiles\\ess\\profile_ess.c"; /* ROM 0x6f5444 */
static const char send_fn[] = "APP_BleEssSendDataMsg"; /* ROM 0x77a7a4 */
static const char alloc_fail[] = "APP_BleEssSendDataMsg WsfMsgAlloc failed"; /* ROM 0x741998 */
static const char alloc_fail_short[] = "[profile.ess]APP_BleEssSendDataMsg WsfMsgAlloc failed"; /* ROM 0x721710 */
#if G2_FW_AT_LEAST(2, 3, 0, 24)
static const char write_fn[] = "APP_BleEssWriteCb";
static const char echo_busy[] = "ESS echo dropped: tx slot busy";
static const char echo_busy_short[] = "[profile.ess]ESS echo dropped: tx slot busy";
#endif

uint32_t APP_BleEssSendDataMsg(const uint8_t *data, uint16_t length);

/* 2.3.0.24 0x4d6d08 (essWriteCallback): the echo is sent only when no ESS notification is in flight;
 * otherwise it is dropped with a warning. */
uint8_t essWriteCallback(uint8_t conn_id, uint16_t handle, uint8_t operation,
                         uint16_t offset, uint16_t length, uint8_t *value, void *attr)
{
    (void)conn_id; (void)handle; (void)operation; (void)offset; (void)attr;
    audio_dump_hex(dump_label, 16u, value, length);
#if G2_FW_AT_LEAST(2, 3, 0, 24)
    if (Thread_MsgEssSendDirect(value, length) == 0u) {
        if ((audio_log_flags() & 2u) != 0u)
            audio_log_extended(2u, module_tag, source_file, write_fn, 0x99u, echo_busy);
        if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
            (void)compress_log_output(0x08000000u, echo_busy_short, echo_busy_short);
    }
#else
    (void)APP_BleEssSendDataMsg(value, length);
#endif
    return 0u;
}

#if G2_FW_AT_LEAST(2, 3, 0, 24)
/* 2.3.0.24 0x4d6d86 (new): clear the ESS connection id and notify-enabled flag (msgtx queue clear). */
void APP_BleEssStateReset(void)
{
    audio_ble_ess_handler_state[0] = 0u;
    audio_ble_ess_handler_state[2] = 0u;
}
#endif

/* 2.3.0.24 0x4d6d92 (APP_BleEssSendDataMsg): the frame is copied into the WSF message (the caller's buffer
 * is a stack copy of a ring slot) and every unposted path reports to the ESS ring. */
uint32_t APP_BleEssSendDataMsg(const uint8_t *data, uint16_t length)
{
    uint8_t *cb = audio_ble_ess_handler_state;
    (void)profile_get_conn_state_byte(); /* result unused in stock */
    if (semantic_OtaTransferActive() != 0u) {
        ess_tx_complete();
        return 0u;
    }
    if (cb[0] == 0u || cb[2] != 1u) {
        ess_tx_complete();
        return 0u;
    }
#if G2_FW_AT_LEAST(2, 3, 0, 24)
    g2_profile_send_msg_t *msg = (g2_profile_send_msg_t *)WsfMsgAlloc((uint16_t)(length + 12u));
#else
    g2_profile_send_msg_t *msg = (g2_profile_send_msg_t *)WsfMsgAlloc(12u);
#endif
    if (msg == NULL) {
        if ((audio_log_flags() & 2u) != 0u)
            audio_log_extended(1u, module_tag, source_file, send_fn, G2_FW_SINCE(2, 3, 0, 24, 0xf8u, 0xe2u), alloc_fail);
        if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
            (void)compress_log_output(0x04000000u, alloc_fail_short, alloc_fail_short);
        ess_tx_complete();
        return 0u;
    }
    msg->event = 0xa9u;
    msg->param = cb[0];
#if G2_FW_AT_LEAST(2, 3, 0, 24)
    msg->data = (const uint8_t *)(msg + 1);
    msg->length = length;
    (void)audio_queue_copy_bytes((void *)(msg + 1), data, length);
#else
    msg->data = data;
    msg->length = length;
#endif
    WsfMsgSend(cb[1], msg);
    return 0u;
}
