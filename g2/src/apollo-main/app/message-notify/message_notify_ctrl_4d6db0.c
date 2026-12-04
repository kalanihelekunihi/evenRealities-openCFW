/* Stock Apollo PB_RxNotifCtrl 0x4d6db0 and ANCC state getter 0x49729c. */
#include <stdint.h>
#include "../../include/g2_fw_version.h"

struct audio_message_notify_fault_4d6db0 {
    uint32_t type;
    uint32_t detail;
    const char *path;
    const char *function;
    uint32_t line;
};
_Static_assert(sizeof(struct audio_message_notify_fault_4d6db0) == 20u,
               "fault record ABI");

extern uint8_t audio_ble_ancc_service_state[]; /* native base 0x200036c8 */
extern void audio_uart_checksum_copy(void *, const void *, uint32_t);
extern void audio_ring_pb_assert_509b48(const void *);
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t, const char *, const char *, const char *,
                               uint32_t, const char *, ...);
extern uint32_t compressed_log_output(uint32_t, const char *, const char *, ...);
#if G2_FW_AT_LEAST(2, 2, 7, 14)
extern uint32_t audio_message_notify_cached_crc_get_4d6a20(uint32_t *out); /* 2.2.7.14 0x4db3b0 */
extern uint8_t audio_uart_device_role_get(void);                         /* 2.2.7.14 0x45a878 */
extern void audio_uart_ring_wear_persist_48eb32(uint32_t key, uint32_t length,
                                                const void *payload);    /* 2.2.7.14 0x475012 */
void pb_notif_settings_trace_4db538(uint8_t reason);
#endif

static const char module[] = "pb.notif";
static const char path[] =
    "D:\\01_workspace\\s200_ap510b_iar_git\\platform\\protocols\\pb_service_notification\\pb_service_notification.c";
static const char function[] = "PB_RxNotifCtrl";
static const char null_message[] = "PORINT NULL";
static const char null_compact[] = "[pb.notif]PORINT NULL";
static const char state_message[] =
    "notif_enable = %d, auto_disp_enable = %d, disp_time = %d, avoid_disturb_enable = %d";
static const char state_compact[] =
    "[pb.notif]notif_enable = %d, auto_disp_enable = %d, disp_time = %d, avoid_disturb_enable = %d";
static const struct audio_message_notify_fault_4d6db0 fault_template = {
    0u, 0u, path, function, G2_FW_SINCE(2, 2, 7, 14, 0x85u, 0x67u)
};

uint8_t *audio_message_notify_ancc_state_get_49729c(void) {
    return audio_ble_ancc_service_state;
}

#if G2_FW_AT_LEAST(2, 2, 7, 14)
/* Added in 2.2.7.14 at 0x4db538: notification-settings tracepoint 0x40205
 * {flags, whitelist CRC, 0, reason}. flags: bit0 notif_enable (+0), bit1
 * auto_disp_enable (+1), bit2 avoid_disturb_enable (+3), bit3 whitelist
 * disable (+4). Reasons: 1 PB_RxNotifCtrl change, 2 PB_RxNotifWhitelistCtrl
 * change, 3 whitelist reload with a new CRC. Only role 1 emits it. */
void pb_notif_settings_trace_4db538(uint8_t reason) {
    const uint8_t *state = audio_message_notify_ancc_state_get_49729c();
    uint32_t flags = 0u;
    uint32_t crc = 0u;

    if (state[0] != 0u)
        flags |= 1u;
    if (state[1] != 0u)
        flags |= 2u;
    if (state[3] != 0u)
        flags |= 4u;
    if (state[4] != 0u)
        flags |= 8u;
    (void)audio_message_notify_cached_crc_get_4d6a20(&crc);
    if (audio_uart_device_role_get() == 1u) {
        uint32_t payload[4] = {flags, crc, 0u, reason};
        audio_uart_ring_wear_persist_48eb32(0x40205u, 4u, payload);
    }
}
#endif

uint32_t audio_message_notify_rx_ctrl_4d6db0(uint32_t id,
                                               const uint8_t *body) {
    (void)id;
    if (body == 0) {
        struct audio_message_notify_fault_4d6db0 fault;
        audio_uart_checksum_copy(&fault, &fault_template, sizeof fault);
        fault.detail = (fault.detail & 0xffff0000u) | 1u;
        audio_ring_pb_assert_509b48(&fault);
        if (audio_log_flags() & 2u)
            audio_log_extended(1u, module, path, function, G2_FW_SINCE(2, 2, 7, 14, 0x87u, 0x69u),
                               null_message);
        if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
            (void)compressed_log_output(0x04000000u, null_compact,
                                        null_compact);
        return 2u;
    }
    if (audio_log_flags() & 2u)
        audio_log_extended(3u, module, path, function, G2_FW_SINCE(2, 2, 7, 14, 0x8cu, 0x6eu), state_message,
                           body[0], body[1], body[2], body[4]);
    if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
        (void)compressed_log_output(0x0d000000u, state_compact, state_compact,
                                    body[0], body[1], body[2], body[4]);
#if G2_FW_AT_LEAST(2, 2, 7, 14)
    /* 2.2.7.14 0x4db7aa: trace reason 1 when any of the four bytes changed. */
    {
        uint8_t *state = audio_message_notify_ancc_state_get_49729c();
        uint8_t changed = (uint8_t)(state[0] != body[0] || state[1] != body[1] ||
                                    state[2] != body[2] || state[3] != body[4]);

        state[0] = body[0];
        state[1] = body[1];
        state[2] = body[2];
        state[3] = body[4];
        if (changed != 0u)
            pb_notif_settings_trace_4db538(1u);
    }
#else
    audio_message_notify_ancc_state_get_49729c()[0] = body[0];
    audio_message_notify_ancc_state_get_49729c()[1] = body[1];
    audio_message_notify_ancc_state_get_49729c()[2] = body[2];
    audio_message_notify_ancc_state_get_49729c()[3] = body[4];
#endif
    return 0u;
}
