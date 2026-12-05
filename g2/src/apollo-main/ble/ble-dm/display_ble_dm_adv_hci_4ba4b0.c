/* Cordio legacy advertising HCI event handler, native Thumb 0x4ba4b0. */
#include <stdint.h>
#include "g2_trace_compact.h"

extern uint8_t audio_ble_dm_adv_control[];
extern uint8_t audio_ble_dm_handler_state[];
extern uint8_t audio_ble_dm_leg_adv_type_20074fb3;
extern void audio_ble_dm_adv_reset_4ba45c(void);
extern void audio_ble_dm_adv_msg_handler_4ba6ac(void *message);
extern void WsfTimerStartMs(void *timer, uint32_t milliseconds);
extern void WsfTimerStop(void *timer);
extern void dmDevPassEvtToDevPriv(uint8_t event, uint8_t parameter,
                                 uint8_t zero_a, uint8_t zero_b);
extern void audio_ble_dm_adv_gen_conn_complete_4b310a(uint8_t handle, uint8_t status);
#if G2_FW_AT_LEAST(2, 2, 9, 22)
extern uint32_t audio_ble_hci_vendor_log_enabled_4c9c50(void);
extern int32_t audio_ble_hci_vendor_compare_44b610(const void *, const void *, uint32_t);
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t, const char *, const char *, const char *, uint32_t, const char *, ...);
extern void audio_ble_hci_wsf_trace(const char *, const char *, ...);

/* DM_TRACE_INFO1 at entry (line 327 in 2.2.6.10 0x4ba4b0, 2.2.7.14 0x4be688, 2.2.8.4 0x4be6ac and
 * 2.2.9.22 0x4ce30c). It was missing in every version; added for 2.2.9.22 only so the older
 * builds stay byte-identical (adding it there is a candidate old-version correction, see PROGRESS).
 * 2.2.9.22 0x4ce30c..0x4ce53a (ndiff vs 8.4): the level-1 arm also writes the rate-limited compact
 * record (0x4ce35e, mask 0x04400000); nothing else changed. */
static const char error_tag[] = "ERR";
static const char warning_tag[] = "WARN";
static const char info_tag[] = "INFO";
static const char module[] = "DM";
static const char hci_tag[] = "HCI";
static const char source[] =
    G2_STOCK_ROOT "\\third_party\\cordio\\ble-host\\sources\\stack\\dm\\dm_adv_leg.c";
static const char function[] = "dmAdvHciHandler";
static const char message[] = "HCI_LE_ADV_ENABLE_CMD_CMPL_CBACK_EVT: state: %d";

static void adv_hci_trace(void)
{
    uint8_t level;
    if (audio_ble_hci_vendor_log_enabled_4c9c50() != 0u &&
        audio_ble_hci_vendor_compare_44b610(info_tag, error_tag, 3u) == 0)
        level = 1u;
    else if (audio_ble_hci_vendor_log_enabled_4c9c50() != 0u &&
             audio_ble_hci_vendor_compare_44b610(info_tag, warning_tag, 4u) == 0)
        level = 2u;
    else if (audio_ble_hci_vendor_log_enabled_4c9c50() != 0u &&
             audio_ble_hci_vendor_compare_44b610(info_tag, info_tag, 4u) == 0)
        level = 3u;
    else if (audio_ble_hci_vendor_log_enabled_4c9c50() != 0u)
        level = 4u;
    else {
        if (audio_ble_hci_vendor_log_enabled_4c9c50() == 0u ||
            audio_ble_hci_vendor_compare_44b610(module, hci_tag, 3u) != 0)
            audio_ble_hci_wsf_trace(info_tag, message, audio_ble_dm_adv_control[0x1du]);
        return;
    }
    if ((audio_log_flags() & 2u) != 0u)
        audio_log_extended(level, module, source, function, 327u, message,
                           audio_ble_dm_adv_control[0x1du]);
    if (level == 1u)
        G2_TRACE_COMPACT_L1(message, audio_ble_dm_adv_control[0x1du]);
}
#endif

static uint16_t audio_ble_dm_adv_duration(void)
{
    return (uint16_t)((uint16_t)audio_ble_dm_adv_control[0x20u] |
                      ((uint16_t)audio_ble_dm_adv_control[0x21u] << 8));
}

void audio_ble_dm_adv_hci_handler_4ba4b0(void *event)
{
    uint8_t *bytes = (uint8_t *)event;
    if (bytes[2u] != 0x35u) return;
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    adv_hci_trace();
#endif

    uint8_t callback_event = 0u;
    const uint8_t state = audio_ble_dm_adv_control[0x1du];
    const uint8_t status = bytes[3u];
    if (state == 2u || state == 3u) {
        if (status == 0u) {
            if (state == 3u) {
                const uint16_t duration = audio_ble_dm_adv_duration();
                if (duration != 0u) {
                    audio_ble_dm_adv_control[0x0au] = 7u;
                    WsfTimerStartMs(audio_ble_dm_adv_control, duration);
                }
                if (audio_ble_dm_leg_adv_type_20074fb3 != 4u) callback_event = 0x21u;
            }
            dmDevPassEvtToDevPriv(0x0cu, 0x21u, 0u, 0u);
            audio_ble_dm_adv_control[0x18u] = audio_ble_dm_leg_adv_type_20074fb3;
            audio_ble_dm_adv_control[0x1du] = 1u;
        } else {
            audio_ble_dm_adv_control[0x1du] = 0u;
        }
    } else if (state == 4u || state == 5u) {
        if (status == 0u) {
            if (state == 5u) {
                WsfTimerStop(audio_ble_dm_adv_control);
                callback_event = audio_ble_dm_leg_adv_type_20074fb3 == 4u ? 2u : 0x22u;
            }
            dmDevPassEvtToDevPriv(0x0du, 0x22u, 0u, 0u);
            audio_ble_dm_adv_control[0x18u] = 0xffu;
            audio_ble_dm_adv_control[0x1du] = 0u;
        } else {
            audio_ble_dm_adv_control[0x1du] = 1u;
        }
    }

    if (callback_event == 2u) {
        audio_ble_dm_adv_gen_conn_complete_4b310a(0u, 0x3cu);
    } else if (callback_event != 0u) {
        typedef void (*audio_dm_callback_t)(void *);
        bytes[2u] = callback_event;
        (*(audio_dm_callback_t *)(void *)(audio_ble_dm_handler_state + 8u))(event);
    }
}

typedef struct {
    void (*reset)(void);
    void (*hci)(void *);
    void (*message)(void *);
} audio_ble_dm_adv_interface_t;

#if UINTPTR_MAX == UINT32_MAX
_Static_assert(sizeof(audio_ble_dm_adv_interface_t) == 12u, "Thumb pointer ABI");
#endif
const audio_ble_dm_adv_interface_t audio_ble_dm_adv_table
    __attribute__((used, aligned(4))) = {
        audio_ble_dm_adv_reset_4ba45c,
        audio_ble_dm_adv_hci_handler_4ba4b0,
        audio_ble_dm_adv_msg_handler_4ba6ac,
    };
