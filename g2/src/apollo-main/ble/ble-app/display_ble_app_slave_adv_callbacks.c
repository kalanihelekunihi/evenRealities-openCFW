/* Product Cordio legacy callbacks, native 0x4b2afe and 0x4b2b90.
 * The timeout flag/timer/handler are live product RAM with separate owners. */
#include <stdint.h>
#include "g2_trace_compact.h"
extern uint8_t audio_ble_subsystem_link_state_200719c8[];
extern uint8_t audio_ble_adv_transition_pending_20074f94;
extern uint8_t audio_ble_adv_timer_20073df4[];
extern uint8_t audio_ble_adv_handler_id_20074f92;
extern uint8_t audio_ble_dm_adv_state(uint8_t handle); /* selected native 0x4bac4e */
extern void WsfTimerStartMs(void *timer,uint32_t milliseconds);
extern void WsfTimerStop(void *timer);
extern void appSlaveLegAdvTypeChanged(void *event);
extern void appSlaveNextLegAdvState(void *event);
extern void appSlaveLegAdvStart(void);
extern void appSlaveLegAdvRestart(const uint8_t *pMsg); /* native 0x4b2b90 */
extern void WsfTrace(const char *level, const char *format, ...);      /* 0x52a63c */
extern uint32_t audio_ble_hci_vendor_log_enabled_4c9c50(void);
extern int32_t audio_l2c_strncmp(const char *a, const char *b, uint32_t n); /* strncmp 0x44b610 */
extern uint32_t audio_log_flags(void); /* 0x43d0ce */
extern void audio_log_extended(uint8_t, const char *, const char *, const char *, uint32_t, const char *, ...); /* 0x43d574 */

void appSlaveLegAdvStop(void *message)
{
    uint8_t *const event=(uint8_t *)message;
    if (event[2u]==0x48u && event[4u]==0u) return;
    if (event[2u]==0x22u) {
        uint8_t advertising=audio_ble_dm_adv_state(0u);
        if (!audio_ble_adv_transition_pending_20074f94) {
            if (advertising) audio_ble_adv_transition_pending_20074f94=1u;
        } else if (!advertising) {
            audio_ble_adv_transition_pending_20074f94=0u;
            WsfTimerStop(audio_ble_adv_timer_20073df4);
        }
        if (advertising) {
            audio_ble_adv_timer_20073df4[10u]=0x22u;
            audio_ble_adv_timer_20073df4[8u]=0u;
            audio_ble_adv_timer_20073df4[9u]=0u;
            audio_ble_adv_timer_20073df4[12u]=audio_ble_adv_handler_id_20074f92;
            WsfTimerStartMs(audio_ble_adv_timer_20073df4,100u);
            return;
        }
    }
    if (audio_ble_subsystem_link_state_200719c8[0x5bu])
        appSlaveLegAdvTypeChanged(message);
    else
        appSlaveNextLegAdvState(message);
}

/* Native 0x4b2bde appSlaveAdvMode (Cordio app_slave_leg.c). appSlaveCb is RAM
 * 0x200719c8 (pool 0x4b2dc8): advStopCback +0x78, advRestartCback +0x7c. */
static const char s_adv_err[] = "ERR";   /* ROM 0x4b2dbc */
static const char s_adv_app[] = "APP";   /* ROM 0x4b2dc0 */
static const char s_adv_hci[] = "HCI";   /* ROM 0x4b2dc4 */
static const char s_adv_warn[] = "WARN"; /* ROM 0x78cb64 (pool 0x4b2de4) */
static const char s_adv_info[] = "INFO"; /* ROM 0x78cb6c (pool 0x4b2df4) */
static const char s_adv_msg[] =
    "Invalid DM advertising mode; mode configured as extended"; /* ROM 0x712a00 (pool 0x4b2de8) */
static const char s_adv_func[] = "appSlaveAdvMode"; /* ROM 0x7850c0 (pool 0x4b2dec) */
static const char s_adv_path[] =
    G2_STOCK_ROOT "\\third_party\\cordio\\ble-profiles\\sources\\apps\\app\\app_slave_leg.c"; /* ROM 0x6d865c (pool 0x4b2df0) */

/* 2.2.9.22 0x4c40b4 appSlaveAdvMode: callbacks at appSlaveCb +0x7c/+0x80, rate-limited compact ERR record. */
uint32_t appSlaveAdvMode(void)
{
    void **const cb = (void **)(void *)(audio_ble_subsystem_link_state_200719c8 + G2_FW_SINCE(2, 2, 9, 22, 0x7cu, 0x78u)); /* advStopCback */
    uint8_t lvl = 0u;

    if (cb[0] == (void *)0) {
        cb[0] = (void *)appSlaveLegAdvStop;   /* pool 0x4b2ddc */
        cb[1] = (void *)appSlaveLegAdvRestart; /* pool 0x4b2de0 */
        return 1u;
    }
    if (cb[0] == (void *)appSlaveLegAdvStop)
        return 1u;

    /* APP_TRACE_WARN0 expansion, line 322 */
    if (audio_ble_hci_vendor_log_enabled_4c9c50() != 0u && audio_l2c_strncmp(s_adv_warn, s_adv_err, 3u) == 0)
        lvl = 1u;
    else if (audio_ble_hci_vendor_log_enabled_4c9c50() != 0u && audio_l2c_strncmp(s_adv_warn, s_adv_warn, 4u) == 0)
        lvl = 2u;
    else if (audio_ble_hci_vendor_log_enabled_4c9c50() != 0u && audio_l2c_strncmp(s_adv_warn, s_adv_info, 4u) == 0)
        lvl = 3u;
    else if (audio_ble_hci_vendor_log_enabled_4c9c50() != 0u)
        lvl = 4u;
    if (lvl != 0u) {
        if ((audio_log_flags() & 2u) != 0u)
            audio_log_extended(lvl, s_adv_app, s_adv_path, s_adv_func, 322u, s_adv_msg);
        if (lvl == 1u)
            G2_TRACE_COMPACT_L1(s_adv_msg);
    } else if (audio_ble_hci_vendor_log_enabled_4c9c50() == 0u ||
               audio_l2c_strncmp(s_adv_app, s_adv_hci, 3u) != 0) {
        WsfTrace(s_adv_warn, s_adv_msg);
    }
    return 0u;
}
