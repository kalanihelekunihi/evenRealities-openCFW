/* Stock APP_MasterOnDominantHandChangedEx, 0x4a2948..0x4a2c6a. */
#include <stdint.h>
#include "../../include/g2_fw_version.h"

extern uint32_t audio_uart_ring_active(void);
extern uint32_t audio_ble_peer_ring_status_47d8f0(void);
extern const char *audio_ble_ring_link_state_name(uint8_t);
extern volatile uint8_t audio_ble_ring_link_state;
extern volatile uint8_t audio_ble_master_open_connection;
extern uint8_t *audio_ble_master_context;
extern uint8_t *audio_setting_unit_record_get_466010(void);
extern void *audio_queue_copy_bytes(void *, const void *, uint32_t);
extern uint32_t audio_ring_address_is_unset_4a26e8(const uint8_t *);
extern uint32_t audio_ble_master_link_matches_target(const uint8_t *);
extern void audio_ble_master_set_target_hand_4a2068(const void *, const void *, uint32_t);
extern uint32_t audio_ble_master_auth_mode_set(uint8_t);
extern void audio_ble_master_reset_retry_count(void);
extern void audio_ble_master_clear_failure_notify(void);
extern void audio_ble_master_begin_failure_notify_4a1546(void);
extern void audio_ble_master_reset_scene_pending_4a2658(void);
extern void audio_ble_master_schedule_connect(uint32_t, uint8_t);
extern void audio_ble_master_disconnect_delayed(uint32_t);
extern void audio_ble_master_connect_event(void);
extern void audio_ble_master_start_try_connect_ring(void);
extern void audio_ble_ring_policy_schedule_connect_timeout_49f4a8(void);
extern void audio_ble_ring_policy_schedule_reconnect_timeout_49f552(void);
extern void audio_ble_ring_policy_cancel_connect_timeout_49f5f8(void);
extern void audio_ble_ring_policy_notify_success_49f646(void);
#include "../ble-ring/ble_ring_link_reason.h"
extern void audio_event_loop_remove_delayed(void (*)(void));
extern void audio_event_loop_push_delayed(void (*)(void), uint32_t, uint32_t);
#if G2_FW_AT_LEAST(2, 2, 10, 10)
extern volatile uint8_t ble_master_retarget_pending;     /* RAM 0x20077375 */
extern void ble_master_retarget_fallback_4ae50a(void);  /* 2.2.10.10 0x4ae50a */
#endif
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t, const char *, const char *, const char *,
                               uint32_t, const char *, ...);
extern uint32_t compressed_log_output(uint32_t, const char *, const char *, ...);

static const char module[] = "ble.master";
static const char path[] = G2_STOCK_ROOT "\\platform\\ble\\app_ble_central.c";
static const char function[] = "APP_MasterOnDominantHandChangedEx";
static const char status_message[] = "[RingSwitch] dominant_hand=%u owner=%d state=%s peerRing=%u connectDelay=%lu";
static const char status_short[] = "[ble.master][RingSwitch] dominant_hand=%u owner=%d state=%s peerRing=%u connectDelay=%lu";
static const char no_mac[] = "[RingSwitch] owner no stored ring mac, skip connect";
static const char no_mac_short[] = "[ble.master][RingSwitch] owner no stored ring mac, skip connect";
static const char already[] = "[RingSwitch] owner already connected";
static const char already_short[] = "[ble.master][RingSwitch] owner already connected";
static const char start[] = "[RingSwitch] owner start connect by dominant_hand%s";
static const char start_short[] = "[ble.master][RingSwitch] owner start connect by dominant_hand%s";
static const char silent_suffix[] = " (silent, 20s timeout report)";
static const char cancel[] = "[RingSwitch] non-owner cancel opening connId=%d";
static const char cancel_short[] = "[ble.master][RingSwitch] non-owner cancel opening connId=%d";
static const char disconnect[] = "[RingSwitch] non-owner silent disconnect local ring";
static const char disconnect_short[] = "[ble.master][RingSwitch] non-owner silent disconnect local ring";
#if !G2_FW_AT_LEAST(2, 2, 9, 22)
static const char disconnect_reason[] = "dominant_hand non-owner disconnect";
static const char idle_reason[] = "dominant_hand non-owner idle";
#endif
#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* 2.2.9.22 ring switch handoff (0x4b3020..0x4b3284 + the hand-change rework). The new owner waits up to
 * 2 s for the old owner's "old leg disconnected" receipt (UX peer id 8) before connecting; the old owner
 * records txId/ring id (0x20077304/0x2007727a/0x200762e8, events.c) and sends the receipt on the switch
 * close (0x4b0278). */
extern void vPortEnterCritical(void);                                    /* 922 0x443ce0 */
extern void vPortExitCritical(void);                                     /* 922 0x443cf8 */
extern volatile uint8_t g2_switch_pending;                               /* 922 0x20077304 */
extern volatile uint16_t g2_switch_tx_id;                                /* 922 0x2007727a */
extern uint8_t g2_switch_ring_id[6];                                     /* 922 0x200762e8 */
extern uint8_t audio_ble_master_target_address[6];                       /* 922 0x200003c4 */
extern void audio_uart_ring_target_addr_copy_4a2190(uint8_t *, uint32_t); /* 922 0x4b1fe4 */
extern int32_t g2_lfs_memcmp(const void *, const void *, uint32_t);      /* 922 0x47cebc */
volatile uint16_t g2_switch_generation;     /* RAM 0x20077276: bumped on every dominant-hand change */
volatile uint8_t g2_handoff_pending;        /* RAM 0x20077302: new owner waits for the receipt */
volatile uint16_t g2_handoff_tx_id;         /* RAM 0x20077278 */
volatile uint32_t g2_handoff_delay;         /* RAM 0x200003dc: deferred connect delay */
volatile uint8_t g2_handoff_silent;         /* RAM 0x20077303: deferred connect silent flag */
static const char fn_handoff_timeout[] = "_switchHandoffTimeoutEvt";        /* ROM 0x7912f4 */
static const char fn_old_leg_disc[] = "APP_MasterSwitchOnOldLegDisc";       /* ROM 0x785488 */

/* 0x4B3020: take the pending handoff (optionally only for tx_id) under the critical section. */
static uint8_t switch_handoff_take(uint8_t check_tx, uint16_t tx_id, uint32_t *delay, uint8_t *silent)
{
    uint8_t taken = 0u;
    vPortEnterCritical();
    if (g2_handoff_pending != 0u && (check_tx == 0u || tx_id == g2_handoff_tx_id)) {
        g2_handoff_pending = 0u;
        *delay = g2_handoff_delay;
        *silent = g2_handoff_silent;
        taken = 1u;
    }
    vPortExitCritical();
    return taken;
}

/* 0x4B3078 (_switchHandoffTimeoutEvt, delayed with the txId): no receipt in 2 s, connect anyway. */
void _switchHandoffTimeoutEvt(uint32_t tx_id)
{
    uint32_t delay;
    uint8_t silent;
    if (switch_handoff_take(1u, (uint16_t)tx_id, &delay, &silent) == 0u)
        return;
    if ((audio_log_flags() & 2u) != 0u)
        audio_log_extended(2u, module, path, fn_handoff_timeout, G2_FW_SINCE(2, 3, 2, 14, 4148u, G2_FW_SINCE(2, 3, 0, 24, 4127u, G2_FW_SINCE(2, 2, 10, 10, 4044u, 3480u))),
                           "[SWITCH] handoff timeout->soft path (txId=%u, delay=%lu)", (uint16_t)tx_id, delay);
    if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
        (void)compressed_log_output(0x08800000u,
                                    "[ble.master][SWITCH] handoff timeout->soft path (txId=%u, delay=%lu)",
                                    "[ble.master][SWITCH] handoff timeout->soft path (txId=%u, delay=%lu)",
                                    (uint16_t)tx_id, delay);
    audio_ble_master_schedule_connect(delay, silent);
}

/* 0x4B3108 (APP_MasterSwitchOnOldLegDisc, UX peer id 8): the old owner dropped the ring; connect now. */
void APP_MasterSwitchOnOldLegDisc(uint16_t tx_id, const uint8_t *ring_id)
{
    uint8_t target[8];
    uint32_t delay;
    uint8_t silent;
    if (ring_id == 0)
        return;
    audio_uart_ring_target_addr_copy_4a2190(target, 0u);
    if (g2_lfs_memcmp(target, ring_id, 6u) != 0) {
        if ((audio_log_flags() & 2u) != 0u)
            audio_log_extended(2u, module, path, fn_old_leg_disc, G2_FW_SINCE(2, 3, 2, 14, 4162u, G2_FW_SINCE(2, 3, 0, 24, 4141u, G2_FW_SINCE(2, 2, 10, 10, 4058u, 3494u))), "[SWITCH] disc receipt ringId mismatch, ignore");
        if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
            (void)compressed_log_output(0x08000000u, "[ble.master][SWITCH] disc receipt ringId mismatch, ignore",
                                        "[ble.master][SWITCH] disc receipt ringId mismatch, ignore");
        return;
    }
    if (switch_handoff_take(1u, tx_id, &delay, &silent) == 0u) {
        if ((audio_log_flags() & 2u) != 0u)
            audio_log_extended(4u, module, path, fn_old_leg_disc, G2_FW_SINCE(2, 3, 2, 14, 4166u, G2_FW_SINCE(2, 3, 0, 24, 4145u, G2_FW_SINCE(2, 2, 10, 10, 4062u, 3498u))),
                               "[SWITCH] disc receipt not taken (txId=%u), ignore", tx_id);
        if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
            (void)compressed_log_output(0x10400000u, "[ble.master][SWITCH] disc receipt not taken (txId=%u), ignore",
                                        "[ble.master][SWITCH] disc receipt not taken (txId=%u), ignore", tx_id);
        return;
    }
    if ((audio_log_flags() & 2u) != 0u)
        audio_log_extended(3u, module, path, fn_old_leg_disc, G2_FW_SINCE(2, 3, 2, 14, 4171u, G2_FW_SINCE(2, 3, 0, 24, 4150u, G2_FW_SINCE(2, 2, 10, 10, 4067u, 3503u))),
                           "[SWITCH] old-leg disc confirmed->new connect (txId=%u)", tx_id);
    if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
        (void)compressed_log_output(0x0c400000u, "[ble.master][SWITCH] old-leg disc confirmed->new connect (txId=%u)",
                                    "[ble.master][SWITCH] old-leg disc confirmed->new connect (txId=%u)", tx_id);
    audio_ble_master_schedule_connect(0u, silent);
}

/* Old owner: remember txId and ring id for the disc receipt (first change wins). */
static void switch_record_old_leg(void)
{
    vPortEnterCritical();
    if (g2_switch_pending == 0u) {
        g2_switch_pending = 1u;
        g2_switch_tx_id = g2_switch_generation;
        (void)audio_queue_copy_bytes(g2_switch_ring_id, audio_ble_master_target_address, 6u);
    }
    vPortExitCritical();
}
#endif
static const uint8_t target_name_prefix[14] = {
    'E', 'V', 'E', 'N', ' ', 'R', '1', 0, 'r', 'i', 'n', 'g', 'M', 'a'
};

static void log0(uint8_t severity, uint32_t line, const char *message,
                 uint32_t level, const char *compact)
{
    if ((audio_log_flags() & 2u) != 0u)
        audio_log_extended(severity, module, path, function, line, message);
    if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
        (void)compressed_log_output(level, compact, compact);
}
static void log1(uint8_t severity, uint32_t line, const char *message,
                 uint32_t level, const char *compact, uint32_t value)
{
    if ((audio_log_flags() & 2u) != 0u)
        audio_log_extended(severity, module, path, function, line, message, value);
    if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
        (void)compressed_log_output(level, compact, compact, value);
}

void audio_ble_master_hand_changed_4a2948(uint32_t desired,
                                            uint32_t delay,
                                            uint32_t silent,
                                            uint32_t detail)
{
    (void)detail;
    const uint8_t owner = (uint8_t)audio_uart_ring_active();
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    g2_switch_generation++;
    g2_handoff_pending = 0u;
    audio_event_loop_remove_delayed((void (*)(void))_switchHandoffTimeoutEvt);
#endif
    if ((audio_log_flags() & 2u) != 0u) {
        const uint32_t peer = audio_ble_peer_ring_status_47d8f0();
        const char *state = audio_ble_ring_link_state_name(audio_ble_ring_link_state);
        audio_log_extended(3u, module, path, function, G2_FW_SINCE(2, 3, 2, 14, 4190u, G2_FW_SINCE(2, 3, 0, 24, 4169u, G2_FW_SINCE(2, 2, 10, 10, 4086u, G2_FW_SINCE(2, 2, 9, 22, 3522u, G2_FW_SINCE(2, 2, 7, 14, 0x619u, 0x574u))))),
                           status_message, (uint8_t)desired, owner, state, peer, delay);
    }
    if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u) {
        const uint32_t peer = audio_ble_peer_ring_status_47d8f0();
        const char *state = audio_ble_ring_link_state_name(audio_ble_ring_link_state);
        (void)compressed_log_output(0x0d400000u, status_short, status_short,
                                    (uint8_t)desired, owner, state, peer, delay);
    }
    if (owner != 0u) {
        uint8_t address[8];
        (void)audio_queue_copy_bytes(address,
                                     audio_setting_unit_record_get_466010() + 12u, 6u);
        if (audio_ring_address_is_unset_4a26e8(address) != 0u) {
            log0(2u, G2_FW_SINCE(2, 3, 2, 14, 4195u, G2_FW_SINCE(2, 3, 0, 24, 4174u, G2_FW_SINCE(2, 2, 10, 10, 4091u, G2_FW_SINCE(2, 2, 9, 22, 3527u, G2_FW_SINCE(2, 2, 7, 14, 0x61eu, 0x579u))))), no_mac, 0x08000000u, no_mac_short);
            return;
        }
        if (audio_ble_master_link_matches_target(address) != 0u) {
            log0(3u, G2_FW_SINCE(2, 3, 2, 14, 4200u, G2_FW_SINCE(2, 3, 0, 24, 4179u, G2_FW_SINCE(2, 2, 10, 10, 4096u, G2_FW_SINCE(2, 2, 9, 22, 3532u, G2_FW_SINCE(2, 2, 7, 14, 0x623u, 0x57eu))))), already, 0x0c000000u, already_short);
            audio_ble_master_clear_failure_notify();
            audio_ble_ring_policy_notify_success_49f646();
            return;
        }
        uint8_t name[15];
        (void)audio_queue_copy_bytes(name, target_name_prefix, 14u);
        name[14] = 0u;
        audio_ble_master_set_target_hand_4a2068(address, name, 15u);
        (void)audio_ble_master_auth_mode_set(1u);
        audio_ble_master_reset_retry_count();
        if ((uint8_t)silent == 0u) {
            audio_ble_master_begin_failure_notify_4a1546();
            audio_ble_ring_policy_schedule_connect_timeout_49f4a8();
        } else {
            audio_ble_ring_policy_schedule_reconnect_timeout_49f552();
        }
#if G2_FW_AT_LEAST(2, 2, 9, 22)
        if ((uint8_t)silent == 0u && audio_ble_peer_ring_status_47d8f0() != 0u) {
            /* 0x4b3452: the peer still holds the ring: wait for its old-leg disc receipt. */
            vPortEnterCritical();
            g2_handoff_tx_id = g2_switch_generation;
            g2_handoff_delay = delay;
            g2_handoff_silent = (uint8_t)silent;
            g2_handoff_pending = 1u;
            vPortExitCritical();
            audio_event_loop_remove_delayed((void (*)(void))_switchHandoffTimeoutEvt);
            audio_event_loop_push_delayed((void (*)(void))_switchHandoffTimeoutEvt, g2_handoff_tx_id, 2000u);
            if ((audio_log_flags() & 2u) != 0u)
                audio_log_extended(3u, module, path, function, G2_FW_SINCE(2, 3, 2, 14, 4234u, G2_FW_SINCE(2, 3, 0, 24, 4213u, G2_FW_SINCE(2, 2, 10, 10, 4130u, 3566u))),
                                   "[SWITCH] wait old-leg disc receipt (txId=%u, timeout=%dms)", g2_handoff_tx_id, 2000);
            if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
                (void)compressed_log_output(0x0c800000u,
                                            "[ble.master][SWITCH] wait old-leg disc receipt (txId=%u, timeout=%dms)",
                                            "[ble.master][SWITCH] wait old-leg disc receipt (txId=%u, timeout=%dms)",
                                            g2_handoff_tx_id, 2000);
            return;
        }
#endif
        audio_ble_master_schedule_connect(delay, (uint8_t)silent);
        if ((audio_log_flags() & 2u) != 0u)
            audio_log_extended(3u, module, path, function, G2_FW_SINCE(2, 3, 2, 14, 4239u, G2_FW_SINCE(2, 3, 0, 24, 4218u, G2_FW_SINCE(2, 2, 10, 10, 4135u, G2_FW_SINCE(2, 2, 9, 22, 3571u, G2_FW_SINCE(2, 2, 7, 14, 0x63bu, 0x596u))))), start,
                               (uint8_t)silent == 0u ? "" : silent_suffix);
        if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
            (void)compressed_log_output(0x0c400000u, start_short, start_short,
                                        (uint8_t)silent == 0u ? "" : silent_suffix);
        return;
    }
    (void)audio_ble_master_auth_mode_set(0u);
#if G2_FW_AT_LEAST(2, 2, 10, 10)
    ble_master_retarget_pending = 0u; /* 2.2.10.10 0x4b540e: a hand change drops a deferred retarget connect */
    audio_event_loop_remove_delayed(ble_master_retarget_fallback_4ae50a);
#endif
    audio_event_loop_remove_delayed(audio_ble_master_connect_event);
    audio_event_loop_remove_delayed(audio_ble_master_start_try_connect_ring);
    audio_ble_master_reset_retry_count();
    audio_ble_master_clear_failure_notify();
    audio_ble_master_reset_scene_pending_4a2658();
    audio_ble_ring_policy_cancel_connect_timeout_49f5f8();
    if (audio_ble_ring_link_state == 1u && audio_ble_master_open_connection != 0u) {
        log1(3u, G2_FW_SINCE(2, 3, 2, 14, 4262u, G2_FW_SINCE(2, 3, 0, 24, 4241u, G2_FW_SINCE(2, 2, 10, 10, 4158u, G2_FW_SINCE(2, 2, 9, 22, 3590u, G2_FW_SINCE(2, 2, 7, 14, 0x649u, 0x5a4u))))), cancel, 0x0c400000u, cancel_short,
             audio_ble_master_open_connection);
#if G2_FW_AT_LEAST(2, 2, 9, 22)
        switch_record_old_leg();
        audio_ble_master_disconnect_delayed((uint32_t)audio_ble_master_open_connection | 0x200u); /* switch close */
#else
        audio_ble_master_disconnect_delayed(audio_ble_master_open_connection);
#endif
    } else if (audio_ble_master_context == 0 ||
               audio_ble_master_context[0x55u] == 0u) {
        audio_ble_set_ring_link_state(0u, RING_LINK_REASON(RING_LINK_REASON_DOMINANT_IDLE, idle_reason));
    } else {
        log0(3u, G2_FW_SINCE(2, 3, 2, 14, 4282u, G2_FW_SINCE(2, 3, 0, 24, 4261u, G2_FW_SINCE(2, 2, 10, 10, 4178u, G2_FW_SINCE(2, 2, 9, 22, 3610u, G2_FW_SINCE(2, 2, 7, 14, 0x64cu, 0x5a7u))))), disconnect, 0x0c000000u, disconnect_short);
#if G2_FW_AT_LEAST(2, 2, 9, 22)
        switch_record_old_leg();
#endif
        audio_ble_set_ring_link_state(4u, RING_LINK_REASON(RING_LINK_REASON_DOMINANT_DISCONNECT, disconnect_reason));
        audio_event_loop_push_delayed(audio_ble_master_connect_event, 0x102u, 0u);
    }
}
