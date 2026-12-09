/* Native BLE ring client entries 0x4c46c0, 0x4c46d0, 0x4c48ac,
 * and APP_BleRingProcMsg 0x4c4910.
 * 2.2.7.14 (_ringEnableCccd 0x4c8b6c, APP_BleRingProcMsg 0x4c8e3c): the CCCD write is sent at most
 * once at a time and at most 3 times per connection; the ATT write response (event 9) marks it
 * enabled, or retries after 200 ms while the link is up, else gives up. */
#include <stdint.h>
#include "../../include/g2_fw_version.h"
#include <stddef.h>

struct audio_ble_ring_handler_state {
    uint8_t active;
    uint8_t handler;
    uint16_t reserved;
    uint16_t *service_handles;
    uint16_t initialized;
#if G2_FW_AT_LEAST(2, 2, 7, 14)
    uint8_t cccd_pending;    /* +10 */
    uint8_t cccd_enabled;    /* +11 */
    uint8_t cccd_attempts;   /* +12 */
    uint8_t cccd_reserved;
    uint16_t cccd_epoch;     /* +14 */
#endif
};
_Static_assert(sizeof(struct audio_ble_ring_handler_state) == G2_FW_SINCE(2, 2, 7, 14, 16u, 12u),
               "ring state ABI");
_Static_assert(offsetof(struct audio_ble_ring_handler_state, initialized) == 8u,
               "ring epoch ABI");
extern struct audio_ble_ring_handler_state audio_ble_ring_handler_state;
extern uint8_t DmConnRole(uint8_t);
extern uint8_t DmConnInUse(uint8_t);
extern void audio_ble_attc_write_request(uint8_t, uint16_t, uint16_t,
                                         const uint8_t *);
extern uint32_t audio_ble_attc_write_command_539dea(uint8_t, uint16_t,
                                                     uint16_t, const uint8_t *);
extern void audio_event_loop_push_delayed(void (*)(uint32_t), uint32_t, uint32_t);
extern uint32_t audio_event_loop_remove_delayed(void (*)(uint32_t));
extern uint32_t Thread_SendEvtToRingTask(uint32_t);
extern void audio_uart_registry_child_4c548c(uint32_t, uint16_t);
extern void audio_ble_tx_complete_notify(void);
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t, const char *, const char *,
                               const char *, uint32_t, const char *, ...);
extern uint32_t compressed_log_output(uint32_t, const char *, const char *, ...);

static const char module[] = "ble.ring";
static const char path[] =
    G2_STOCK_ROOT "\\platform\\ble\\profiles\\ring\\profile_ring.c";
static const char enable_fn[] = "_ringEnableCccd";
static const char proc_fn[] = "APP_BleRingProcMsg";
static const char receive_fn[] = "_bleRingReceiveData";
static const char skipped[] = "_ringEnableCccd skipped: stale connId=%d epoch=%u cur=%d/%u";
static const char skipped_short[] =
    "[ble.ring]_ringEnableCccd skipped: stale connId=%d epoch=%u cur=%d/%u";
static const char enabling[] =
    "_ringEnableCccd: connId=%d, CCCD handle=0x%04X, value=0x0001 (NOTIFY), flag=%d";
static const char enabling_short[] =
    "[ble.ring]_ringEnableCccd: connId=%d, CCCD handle=0x%04X, value=0x0001 (NOTIFY), flag=%d";
static const char receive_text[] = "ring rx data:";
static const char receive_short[] = "[ble.ring]ring rx data:";
static const char cccd_text[] = "ringCb.pRingHdlList[RING_RX_CH_CCC_HDL_IDX] = 0x%04X";
static const char cccd_short[] =
    "[ble.ring]ringCb.pRingHdlList[RING_RX_CH_CCC_HDL_IDX] = 0x%04X";
static const char sending[] = "EVEN_RING_SEND";
static const char sending_short[] = "[ble.ring]EVEN_RING_SEND";
static const char dropped[] = "EVEN_RING_SEND dropped: sendId=%d, curId=%d, txHdl=0x%04X";
static const char dropped_short[] =
    "[ble.ring]EVEN_RING_SEND dropped: sendId=%d, curId=%d, txHdl=0x%04X";
static const char handle_text[] = "ringCb.pRingHdlList[%d] = 0x%04X";
static const char handle_short[] = "[ble.ring]ringCb.pRingHdlList[%d] = 0x%04X";
#if G2_FW_AT_LEAST(2, 2, 7, 14)
#define RING_CCCD_MAX_ATTEMPTS 3u
extern uint8_t DmConnInUse(uint8_t);
extern void ble_diag_gatt_cccd_write(uint8_t link, uint16_t handle); /* 0x4ba6e4 */
static const char skip_write[] =
    "_ringEnableCccd skip write: enabled=%d pending=%d attempts=%u flag=%d";            /* ROM 0x703264 */
static const char skip_write_short[] =
    "[ble.ring]_ringEnableCccd skip write: enabled=%d pending=%d attempts=%u flag=%d";  /* ROM 0x6f62e8 */
static const char write_retry[] = "ring CCCD write failed: status=0x%02X, retry %u/%u";  /* ROM 0x733904 */
static const char write_retry_short[] =
    "[ble.ring]ring CCCD write failed: status=0x%02X, retry %u/%u";                     /* ROM 0x7153b4 */
static const char write_give_up[] =
    "ring CCCD write failed: status=0x%02X, give up (%u attempts)";                     /* ROM 0x7153f4 */
static const char write_give_up_short[] =
    "[ble.ring]ring CCCD write failed: status=0x%02X, give up (%u attempts)";           /* ROM 0x7032ac */
#endif

/* Stock 0x4C46C0 (ringPackCccdEpochValue) */
uint32_t audio_ble_ring_cccd_epoch_token(uint8_t connection, uint8_t final,
                                          uint16_t epoch)
{
    return ((uint32_t)epoch << 16) | ((uint32_t)final << 8) | connection;
}

/* Stock 0x4C46D0 (_ringEnableCccd) */
void audio_ble_ring_cccd_enable(uint32_t token)
{
    struct audio_ble_ring_handler_state *state = &audio_ble_ring_handler_state;
    uint8_t connection = (uint8_t)token;
    uint16_t epoch = (uint16_t)(token >> 16);
    uint16_t handle = 0u;
    if (connection != 0u && connection == state->active &&
        epoch == state->initialized && DmConnInUse(connection) != 0u &&
        state->service_handles != 0)
        handle = state->service_handles[2];
    if (handle == 0u) {
        if ((audio_log_flags() & 2u) != 0u)
            audio_log_extended(2u, module, path, enable_fn, G2_FW_SINCE(2, 2, 9, 22, 0x85u, G2_FW_SINCE(2, 2, 7, 14, 0x83u, 0x76u)), skipped,
                               connection, epoch, state->active,
                               state->initialized);
        if ((audio_log_flags() & 1u) != 0u ||
            (audio_log_flags() & 4u) != 0u)
            (void)compressed_log_output(0x09000000u, skipped_short,
                                        skipped_short, connection, epoch,
                                        state->active, state->initialized);
        return;
    }
#if G2_FW_AT_LEAST(2, 2, 7, 14)
    if (state->cccd_enabled != 0u || state->cccd_pending != 0u ||
        state->cccd_attempts >= RING_CCCD_MAX_ATTEMPTS) {
        if ((audio_log_flags() & 2u) != 0u)
            audio_log_extended(4u, module, path, enable_fn, G2_FW_SINCE(2, 2, 9, 22, 0x8eu, 0x8cu), skip_write, state->cccd_enabled,
                               state->cccd_pending, state->cccd_attempts, (token >> 8) & 0xffu);
        if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
            (void)compressed_log_output(0x11000000u, skip_write_short, skip_write_short,
                                        state->cccd_enabled, state->cccd_pending,
                                        state->cccd_attempts, (token >> 8) & 0xffu);
        if (((token >> 8) & 0xffu) == 1u)
            (void)Thread_SendEvtToRingTask(4u);
        return;
    }
#endif
    if ((audio_log_flags() & 2u) != 0u)
        audio_log_extended(3u, module, path, enable_fn, G2_FW_SINCE(2, 2, 9, 22, 0x94u, G2_FW_SINCE(2, 2, 7, 14, 0x92u, 0x7eu)), enabling,
                           connection, handle, (token >> 8) & 0xffu);
    if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
        (void)compressed_log_output(0x0cc00000u, enabling_short,
                                    enabling_short, connection, handle,
                                    (token >> 8) & 0xffu);
    uint16_t value = 1u;
#if G2_FW_AT_LEAST(2, 2, 7, 14)
    ble_diag_gatt_cccd_write(2u, handle);
    state->cccd_pending = 1u;
    state->cccd_attempts = (uint8_t)(state->cccd_attempts + 1u);
    state->cccd_epoch = state->initialized;
#endif
    audio_ble_attc_write_request(connection, handle, 2u,
                                  (const uint8_t *)(const void *)&value);
    if (((token >> 8) & 0xffu) == 1u)
        (void)Thread_SendEvtToRingTask(4u);
}

#if G2_FW_AT_LEAST(2, 2, 9, 22)
extern uint32_t osKernelGetTickCount(void);             /* 922 0x442880 */
extern void APP_MasterRingTouchAckOnBleTask(void);      /* 922 0x4ad808 */
static uint8_t ring_rx_seen;                            /* RAM 0x200773c1 */
static uint32_t ring_rx_count;                          /* RAM 0x20076bf4 */
static uint32_t ring_rx_since;                          /* RAM 0x20076bf8 */
static const char rx_first[] = "ring rx: first pkt after connect";                /* ROM 0x77fa0c */
static const char rx_first_short[] = "[ble.ring]ring rx: first pkt after connect"; /* ROM 0x767c6c */
static const char rx_sample[] = "ring rx sample: pkts=%u dt_s=%u";                 /* ROM 0x78bc08 */
static const char rx_sample_short[] = "[ble.ring]ring rx sample: pkts=%u dt_s=%u";  /* ROM 0x767c98 */
static void ring_rx_stats_reset(void);
#endif
void audio_ble_ring_receive_data_4c48ac(const uint8_t *message)
{
    struct audio_ble_ring_handler_state *state = &audio_ble_ring_handler_state;
    if (message[3] != 0u || state->service_handles == 0)
        return;
    uint16_t handle = (uint16_t)message[10] | ((uint16_t)message[11] << 8);
    if (handle != state->service_handles[1])
        return;
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    /* 2.2.9.22 0x4da06e: rx sampling (first packet after connect, then one summary per 60 s) instead of a
     * per-packet level 3 log; a 0x89 0x01 notification from the active ring acks the Ring Touch status. */
    uint32_t now = osKernelGetTickCount();
    if (ring_rx_seen == 0u) {
        ring_rx_seen = 1u;
        ring_rx_since = now;
        ring_rx_count = 0u;
        if ((audio_log_flags() & 2u) != 0u)
            audio_log_extended(3u, module, path, receive_fn, 254u, rx_first);
        if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
            (void)compressed_log_output(0x0c000000u, rx_first_short, rx_first_short);
    } else if (now - ring_rx_since >= 60u * 1000u) {
        if ((audio_log_flags() & 2u) != 0u)
            audio_log_extended(3u, module, path, receive_fn, 259u, rx_sample, ring_rx_count + 1u,
                               (now - ring_rx_since) / 1000u);
        if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
            (void)compressed_log_output(0x0c800000u, rx_sample_short, rx_sample_short, ring_rx_count + 1u,
                                        (now - ring_rx_since) / 1000u);
        ring_rx_count = 0u;
        ring_rx_since = now;
    } else {
        ring_rx_count++;
        if ((audio_log_flags() & 2u) != 0u)
            audio_log_extended(4u, module, path, receive_fn, 264u, receive_text);
        if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
            (void)compressed_log_output(0x10000000u, receive_short, receive_short);
    }
#else
    if ((audio_log_flags() & 2u) != 0u)
        audio_log_extended(3u, module, path, receive_fn, G2_FW_SINCE(2, 2, 7, 14, 0xe8u, 0xccu), receive_text);
    if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
        (void)compressed_log_output(0x0c000000u, receive_short, receive_short);
#endif
    uint32_t data = (uint32_t)message[4] | ((uint32_t)message[5] << 8) |
                    ((uint32_t)message[6] << 16) | ((uint32_t)message[7] << 24);
    uint16_t length = (uint16_t)message[8] | ((uint16_t)message[9] << 8);
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    {
        const uint8_t *payload = (const uint8_t *)(uintptr_t)data;
        uint16_t conn = (uint16_t)message[0] | ((uint16_t)message[1] << 8);
        if (conn == state->active && length >= 4u && payload[2] == 0x89u && payload[3] == 1u)
            APP_MasterRingTouchAckOnBleTask(); /* 0x4da1f2 */
    }
#endif
    audio_uart_registry_child_4c548c(data, length);
}
#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* 2.2.9.22 0x4da05c: new connection, restart the rx sampling. */
static void ring_rx_stats_reset(void)
{
    ring_rx_seen = 0u;
    ring_rx_count = 0u;
}
/* 0x4d9dd8: ring link epoch (bumped on each master connect/close). */
uint16_t ble_ring_epoch_4d9dd8(void)
{
    return audio_ble_ring_handler_state.initialized;
}
#endif

#if G2_FW_AT_LEAST(2, 2, 10, 10)
/* 2.2.10.10: a ring write command is in flight (RAM 0x20077443): set after AttcWriteCmd in EVEN_RING_SEND, cleared
 * on the write-command complete (event 10) of the slave link and in the cleanup below. */
static uint8_t ring_tx_pending;
static const char stale_reset[] = "ring profile: stale connId=%d after stack reset, force cleanup"; /* ROM 0x731428 */
static const char stale_reset_short[] =
    "[ble.ring]ring profile: stale connId=%d after stack reset, force cleanup";                   /* ROM 0x715828 */
/* 2.2.10.10 0x4dc942: ring link cleanup, the 0x28 close body moved out (also used after a stack reset). */
static void ring_link_cleanup_4dc942(void)
{
    struct audio_ble_ring_handler_state *state = &audio_ble_ring_handler_state;
    state->active = 0u;
    state->initialized = (uint16_t)(state->initialized + 1u);
    uint16_t *handles = state->service_handles;
    if (handles != 0) {
        handles[0] = 0u;
        handles[1] = 0u;
        handles[2] = 0u;
    }
    (void)audio_event_loop_remove_delayed(audio_ble_ring_cccd_enable);
    state->cccd_pending = 0u;
    state->cccd_enabled = 0u;
    state->cccd_attempts = 0u;
    ring_tx_pending = 0u;
    (void)Thread_SendEvtToRingTask(8u);
}
#endif

/* Stock 0x4C4910 (APP_BleRingProcMsg)
 * 2.2.10.10 0x4dc98e: event 10 (write command complete) clears ring_tx_pending on the slave link; event 0x20
 * (DM reset complete) with a ring link still recorded logs and cleans it up, completing a pending tx first. */
void audio_ble_master_message(uint8_t handler, void *raw)
{
    (void)handler;
    if (raw == 0)
        return;
    const uint8_t *message = (const uint8_t *)raw;
    struct audio_ble_ring_handler_state *state = &audio_ble_ring_handler_state;
    uint8_t connection = message[0];
    uint8_t event = message[2];
    if (event == 5u || event == 13u || event == 14u) {
        if (DmConnRole(state->active) == 0u)
            audio_ble_ring_receive_data_4c48ac(message);
#if G2_FW_AT_LEAST(2, 2, 7, 14)
    } else if (event == 9u) {
        /* ATT write response for the CCCD write (2.2.7.14 0x4c8fca). */
        uint16_t rsp_handle = (uint16_t)message[10] | ((uint16_t)message[11] << 8);
        if (state->cccd_pending == 0u || connection != state->active ||
            state->cccd_epoch != state->initialized || state->service_handles == 0 ||
            rsp_handle != state->service_handles[2])
            return;
        state->cccd_pending = 0u;
        if (message[3] == 0u) {
            state->cccd_enabled = 1u;
        } else if (state->cccd_attempts < RING_CCCD_MAX_ATTEMPTS &&
                   DmConnInUse(state->active) != 0u) {
            if ((audio_log_flags() & 2u) != 0u)
                audio_log_extended(2u, module, path, proc_fn, G2_FW_SINCE(2, 2, 10, 10, 411u, G2_FW_SINCE(2, 2, 9, 22, 364u, 0x136u)), write_retry, message[3],
                                   state->cccd_attempts, RING_CCCD_MAX_ATTEMPTS);
            if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
                (void)compressed_log_output(0x08c00000u, write_retry_short, write_retry_short,
                                            message[3], state->cccd_attempts, RING_CCCD_MAX_ATTEMPTS);
            audio_event_loop_push_delayed(audio_ble_ring_cccd_enable,
                audio_ble_ring_cccd_epoch_token(state->active, 0u, state->initialized), 200u);
        } else {
            if ((audio_log_flags() & 2u) != 0u)
                audio_log_extended(2u, module, path, proc_fn, G2_FW_SINCE(2, 2, 10, 10, 418u, G2_FW_SINCE(2, 2, 9, 22, 371u, 0x13du)), write_give_up, message[3],
                                   state->cccd_attempts);
            if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
                (void)compressed_log_output(0x08800000u, write_give_up_short, write_give_up_short,
                                            message[3], state->cccd_attempts);
        }
#endif
    } else if (event == 0x27u) {
        if (DmConnRole(connection) != 0u)
            return;
        state->active = connection;
        state->initialized = (uint16_t)(state->initialized + 1u);
#if G2_FW_AT_LEAST(2, 2, 9, 22)
        ring_rx_stats_reset(); /* 0x4da4a2 */
#endif
#if G2_FW_AT_LEAST(2, 2, 7, 14)
        state->cccd_pending = 0u;
        state->cccd_enabled = 0u;
        state->cccd_attempts = 0u;
#endif
        uint16_t *handles = state->service_handles;
        handles[0] = 0x10u;
        handles[1] = 0x12u;
        handles[2] = 0x13u;
        if ((audio_log_flags() & 2u) != 0u)
            audio_log_extended(3u, module, path, proc_fn, G2_FW_SINCE(2, 2, 10, 10, 438u, G2_FW_SINCE(2, 2, 9, 22, 391u, G2_FW_SINCE(2, 2, 7, 14, 0x150u, 0x110u))),
                               cccd_text, handles[2]);
        if ((audio_log_flags() & 1u) != 0u ||
            (audio_log_flags() & 4u) != 0u)
            (void)compressed_log_output(0x0c400000u, cccd_short,
                                        cccd_short, handles[2]);
        if (handles[2] != 0u) {
            (void)audio_event_loop_remove_delayed(audio_ble_ring_cccd_enable);
            uint32_t token = audio_ble_ring_cccd_epoch_token(
                state->active, 0u, state->initialized);
            audio_event_loop_push_delayed(audio_ble_ring_cccd_enable,
                                           token, 500u);
            audio_event_loop_push_delayed(audio_ble_ring_cccd_enable,
                                           token, 700u);
            token = audio_ble_ring_cccd_epoch_token(state->active, 1u,
                                                     state->initialized);
            audio_event_loop_push_delayed(audio_ble_ring_cccd_enable,
                                           token, 900u);
        }
#if G2_FW_AT_LEAST(2, 2, 10, 10)
    } else if (event == 10u) {
        if (DmConnRole(connection) == 0u)
            ring_tx_pending = 0u;
    } else if (event == 0x20u) {
        if (state->active != 0u) {
            if ((audio_log_flags() & 2u) != 0u)
                audio_log_extended(2u, module, path, proc_fn, 467u, stale_reset, state->active);
            if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
                (void)compressed_log_output(0x08400000u, stale_reset_short, stale_reset_short, state->active);
            if (ring_tx_pending != 0u)
                audio_ble_tx_complete_notify();
            ring_link_cleanup_4dc942();
        }
    } else if (event == 0x28u) {
        if (DmConnRole(connection) == 0u)
            ring_link_cleanup_4dc942();
#else
    } else if (event == 0x28u) {
        if (DmConnRole(connection) != 0u)
            return;
        state->active = 0u;
        state->initialized = (uint16_t)(state->initialized + 1u);
        uint16_t *handles = state->service_handles;
        if (handles != 0) {
            handles[0] = 0u;
            handles[1] = 0u;
            handles[2] = 0u;
        }
        (void)audio_event_loop_remove_delayed(audio_ble_ring_cccd_enable);
#if G2_FW_AT_LEAST(2, 2, 7, 14)
        state->cccd_pending = 0u;
        state->cccd_enabled = 0u;
        state->cccd_attempts = 0u;
#endif
        (void)Thread_SendEvtToRingTask(8u);
#endif
    } else if (event == 0xacu) {
        if ((audio_log_flags() & 2u) != 0u)
            audio_log_extended(4u, module, path, proc_fn, G2_FW_SINCE(2, 2, 10, 10, 351u, G2_FW_SINCE(2, 2, 9, 22, 313u, G2_FW_SINCE(2, 2, 7, 14, 0x103u, 0xe7u))), sending);
        if ((audio_log_flags() & 1u) != 0u ||
            (audio_log_flags() & 4u) != 0u)
            (void)compressed_log_output(0x10000000u, sending_short,
                                        sending_short);
        uint16_t handle = state->service_handles != 0 ?
                          state->service_handles[0] : 0u;
        if (connection == 0u || connection != state->active || handle == 0u) {
            if ((audio_log_flags() & 2u) != 0u)
                audio_log_extended(2u, module, path, proc_fn, G2_FW_SINCE(2, 2, 10, 10, 366u, G2_FW_SINCE(2, 2, 9, 22, 328u, G2_FW_SINCE(2, 2, 7, 14, 0x112u, 0xf6u))),
                                   dropped, connection, state->active, handle);
            if ((audio_log_flags() & 1u) != 0u ||
                (audio_log_flags() & 4u) != 0u)
                (void)compressed_log_output(0x08c00000u, dropped_short,
                                            dropped_short, connection,
                                            state->active, handle);
            audio_ble_tx_complete_notify();
        } else {
            if ((audio_log_flags() & 2u) != 0u)
                audio_log_extended(4u, module, path, proc_fn, G2_FW_SINCE(2, 2, 10, 10, 370u, G2_FW_SINCE(2, 2, 9, 22, 332u, G2_FW_SINCE(2, 2, 7, 14, 0x116u, 0xfau))),
                                   handle_text, 0u, handle);
            if ((audio_log_flags() & 1u) != 0u ||
                (audio_log_flags() & 4u) != 0u)
                (void)compressed_log_output(0x10800000u, handle_short,
                                            handle_short, 0u, handle);
            uint32_t data = (uint32_t)message[4] | ((uint32_t)message[5] << 8) |
                            ((uint32_t)message[6] << 16) |
                            ((uint32_t)message[7] << 24);
            uint16_t length = (uint16_t)message[8] |
                              ((uint16_t)message[9] << 8);
            (void)audio_ble_attc_write_command_539dea(connection, handle,
                                                        length,
                                                        (const uint8_t *)(uintptr_t)data);
#if G2_FW_AT_LEAST(2, 2, 10, 10)
            ring_tx_pending = 1u;
#endif
        }
    }
}
