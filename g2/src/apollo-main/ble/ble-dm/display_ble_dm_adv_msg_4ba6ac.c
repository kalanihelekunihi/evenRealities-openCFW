#include <stdint.h>
#include "g2_trace_compact.h"

/* Cordio legacy advertising action order, stock table at 0x75f550. */
typedef void (*audio_dm_adv_action_t)(void *message);

extern uint8_t audio_ble_dm_adv_control[];
extern void HciLeSetAdvEnableCmd(uint8_t enable);
extern void g2_recovery_disarm_on_advertising(void);
extern void audio_ble_dm_adv_config_lower_4b9a80(uint8_t type,
                                                  uint8_t peer_type,
                                                  const uint8_t *peer_address);
extern void HciLeSetAdvDataCmd(uint8_t length, const uint8_t *data);
extern void HciLeSetScanRespDataCmd(uint8_t length, const uint8_t *data);

static uint16_t audio_dm_adv_load16(const uint8_t *bytes)
{
    return (uint16_t)((uint16_t)bytes[0] | ((uint16_t)bytes[1] << 8));
}

static void audio_dm_adv_store16(uint8_t *bytes, uint16_t value)
{
    bytes[0] = (uint8_t)value;
    bytes[1] = (uint8_t)(value >> 8);
}

void audio_ble_dm_adv_remove_set_4ba33c(void *message) { (void)message; }
void audio_ble_dm_adv_clear_sets_4ba33e(void *message) { (void)message; }
void audio_ble_dm_adv_set_rand_addr_4ba340(void *message) { (void)message; }

#if G2_FW_AT_LEAST(2, 2, 9, 22)
extern uint32_t audio_ble_hci_vendor_log_enabled_4c9c50(void);
extern int32_t audio_ble_hci_vendor_compare_44b610(const void *, const void *, uint32_t);
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t, const char *, const char *, const char *, uint32_t, const char *, ...);
extern void audio_ble_hci_wsf_trace(const char *, const char *, ...);

/* dmAdvActConfig traces: DM_TRACE_INFO1 "state" at entry (line 111) and DM_TRACE_WARN0 on the
 * directed-advertising reject (line 119). Present in stock 2.2.6.10 0x4b9ac0, 2.2.7.14 0x4bdc98,
 * 2.2.8.4 0x4bdcbc and 2.2.9.22 0x4cd7c4 but missing in our C for every version; added for
 * 2.2.9.22 only (old-version list, PROGRESS). 2.2.9.22 0x4cd7c4..0x4cda6f: the level-1 arm also
 * writes the rate-limited compact record (INFO 0x04400000, WARN 0x04000000). */
static const char cfg_error_tag[] = "ERR";
static const char cfg_warning_tag[] = "WARN";
static const char cfg_info_tag[] = "INFO";
static const char cfg_module[] = "DM";
static const char cfg_hci_tag[] = "HCI";
static const char cfg_source[] =
    G2_STOCK_ROOT "\\third_party\\cordio\\ble-host\\sources\\stack\\dm\\dm_adv_leg.c";
static const char cfg_function[] = "dmAdvActConfig";
static const char cfg_state_msg[] = "dmAdvActConfig: state: %d";            /* ROM 0x7933a8 */
static const char cfg_directed_msg[] = "DmAdvConfig during directed advertising!"; /* ROM 0x7638e0 */

/* Level from the tag as the stock DM_TRACE macros do; 0 means "WSF trace fallback". */
static uint8_t cfg_trace_level(const char *tag)
{
    if (audio_ble_hci_vendor_log_enabled_4c9c50() != 0u &&
        audio_ble_hci_vendor_compare_44b610(tag, cfg_error_tag, 3u) == 0)
        return 1u;
    if (audio_ble_hci_vendor_log_enabled_4c9c50() != 0u &&
        audio_ble_hci_vendor_compare_44b610(tag, cfg_warning_tag, 4u) == 0)
        return 2u;
    if (audio_ble_hci_vendor_log_enabled_4c9c50() != 0u &&
        audio_ble_hci_vendor_compare_44b610(tag, cfg_info_tag, 4u) == 0)
        return 3u;
    if (audio_ble_hci_vendor_log_enabled_4c9c50() != 0u)
        return 4u;
    return 0u;
}

static uint8_t cfg_trace_fallback(void)
{
    return audio_ble_hci_vendor_log_enabled_4c9c50() == 0u ||
           audio_ble_hci_vendor_compare_44b610(cfg_module, cfg_hci_tag, 3u) != 0;
}

/* DM_TRACE_INFO1(msg, state) as the dmAdvAct* handlers expand it. */
static void adv_trace_state(const char *function, uint32_t line, const char *msg)
{
    const uint8_t level = cfg_trace_level(cfg_info_tag);
    if (level == 0u) {
        if (cfg_trace_fallback())
            audio_ble_hci_wsf_trace(cfg_info_tag, msg, audio_ble_dm_adv_control[0x1du]);
        return;
    }
    if ((audio_log_flags() & 2u) != 0u)
        audio_log_extended(level, cfg_module, cfg_source, function, line, msg,
                           audio_ble_dm_adv_control[0x1du]);
    if (level == 1u)
        G2_TRACE_COMPACT_L1(msg, audio_ble_dm_adv_control[0x1du]);
}

/* DM_TRACE_WARN0(msg) for the directed-advertising rejects. */
static void adv_trace_directed(const char *function, uint32_t line, const char *msg)
{
    const uint8_t level = cfg_trace_level(cfg_warning_tag);
    if (level == 0u) {
        if (cfg_trace_fallback())
            audio_ble_hci_wsf_trace(cfg_warning_tag, msg);
        return;
    }
    if ((audio_log_flags() & 2u) != 0u)
        audio_log_extended(level, cfg_module, cfg_source, function, line, msg);
    if (level == 1u)
        G2_TRACE_COMPACT_L1(msg);
}

static void cfg_trace_state(void) { adv_trace_state(cfg_function, 111u, cfg_state_msg); }
static void cfg_trace_directed(void) { adv_trace_directed(cfg_function, 119u, cfg_directed_msg); }

/* 2.2.9.22 dmAdvActSetData 0x4cda7c (INFO state, line 143), dmAdvActStart 0x4cdc0c (INFO state
 * line 170, WARN directed line 178) and dmAdvActStop 0x4cdec8 (INFO state line 200, WARN directed
 * line 208), each with the level-1 compact arm. Same traces as stock 2.2.8.4 0x4bdf20 / 0x4be084 /
 * 0x4be2f0 apart from the compact arm; missing in our C for old versions, added for 2.2.9.22 only
 * (same policy as dmAdvActConfig above). */
static const char sd_function[] = "dmAdvActSetData";
static const char sd_state_msg[] = "dmAdvActSetData: state: %d";                    /* ROM 0x7933c4 */
static const char st_function[] = "dmAdvActStart";
static const char st_state_msg[] = "dmAdvActStart: state: %d";                      /* ROM 0x7933e0 */
static const char st_directed_msg[] = "dmAdvActStart during directed advertising!"; /* ROM 0x76390c */
static const char sp_function[] = "dmAdvActStop";
static const char sp_state_msg[] = "dmAdvActStop: state: %d";                       /* ROM 0x79f620 */
static const char sp_directed_msg[] = "DmAdvStop during directed advertising!";     /* ROM 0x76fba8 */

/* 2.2.9.22 dmAdvActTimeout 0x4CE172: DM_TRACE_INFO0 "dmAdvActTimeout!" (line 271) at entry, same
 * level cascade, level-1 compact record 0x04000000. The trace is also in stock 2.2.8.4 0x4be53e
 * (no compact arm) but missing in our C for old versions; added for 2.2.9.22 only. */
static const char to_function[] = "dmAdvActTimeout";
static const char to_msg[] = "dmAdvActTimeout!"; /* ROM 0x7a8210 */

static void to_trace(void)
{
    const uint8_t level = cfg_trace_level(cfg_info_tag);
    if (level == 0u) {
        if (cfg_trace_fallback())
            audio_ble_hci_wsf_trace(cfg_info_tag, to_msg);
        return;
    }
    if ((audio_log_flags() & 2u) != 0u)
        audio_log_extended(level, cfg_module, cfg_source, to_function, 271u, to_msg);
    if (level == 1u)
        G2_TRACE_COMPACT_L1(to_msg);
}
#endif

void audio_ble_dm_adv_config_4b9ac0(void *message)
{
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    cfg_trace_state();
    if (audio_ble_dm_adv_control[0x1du] != 0u)
        return;
    if (audio_ble_dm_adv_control[0x18u] == 1u || audio_ble_dm_adv_control[0x18u] == 4u) {
        cfg_trace_directed();
        return;
    }
    const uint8_t *bytes = (const uint8_t *)message;
    audio_ble_dm_adv_config_lower_4b9a80(bytes[5u], bytes[6u], bytes + 7u);
#else
    if (audio_ble_dm_adv_control[0x1du] == 0u &&
        audio_ble_dm_adv_control[0x18u] != 1u &&
        audio_ble_dm_adv_control[0x18u] != 4u) {
        const uint8_t *bytes = (const uint8_t *)message;
        audio_ble_dm_adv_config_lower_4b9a80(bytes[5u], bytes[6u], bytes + 7u);
    }
#endif
}

void audio_ble_dm_adv_set_data_4b9d24(void *message)
{
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    adv_trace_state(sd_function, 143u, sd_state_msg);
#endif
    if (audio_ble_dm_adv_control[0x1du] == 0u) {
        const uint8_t *bytes = (const uint8_t *)message;
        if (bytes[6u] == 0u) {
            HciLeSetAdvDataCmd(bytes[7u], bytes + 8u);
        } else {
            HciLeSetScanRespDataCmd(bytes[7u], bytes + 8u);
        }
    }
}

void audio_ble_dm_adv_start_4b9e88(void *message)
{
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    adv_trace_state(st_function, 170u, st_state_msg);
    if (audio_ble_dm_adv_control[0x1du] != 0u)
        return;
    if (audio_ble_dm_adv_control[0x18u] == 1u || audio_ble_dm_adv_control[0x18u] == 4u) {
        adv_trace_directed(st_function, 178u, st_directed_msg);
        return;
    }
    {
#else
    if (audio_ble_dm_adv_control[0x1du] == 0u &&
        audio_ble_dm_adv_control[0x18u] != 1u &&
        audio_ble_dm_adv_control[0x18u] != 4u) {
#endif
        const uint8_t *bytes = (const uint8_t *)message;
        audio_ble_dm_adv_control[0x1du] = 3u;
        audio_dm_adv_store16(audio_ble_dm_adv_control + 0x20u,
                             audio_dm_adv_load16(bytes + 8u));
        HciLeSetAdvEnableCmd(1u);
        /* openCFW: disarm early SBL recovery arm now that advertising is on. */
        g2_recovery_disarm_on_advertising();
    }
}

void audio_ble_dm_adv_stop_4ba0f4(void *message)
{
    (void)message;
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    adv_trace_state(sp_function, 200u, sp_state_msg);
    if (audio_ble_dm_adv_control[0x1du] != 1u)
        return;
    if (audio_ble_dm_adv_control[0x18u] == 1u || audio_ble_dm_adv_control[0x18u] == 4u) {
        adv_trace_directed(sp_function, 208u, sp_directed_msg);
        return;
    }
    {
#else
    if (audio_ble_dm_adv_control[0x1du] == 1u &&
        audio_ble_dm_adv_control[0x18u] != 1u &&
        audio_ble_dm_adv_control[0x18u] != 4u) {
#endif
        audio_ble_dm_adv_control[0x1du] = 5u;
        HciLeSetAdvEnableCmd(0u);
    }
}

void audio_ble_dm_adv_timeout_4ba342(void *message)
{
    (void)message;
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    to_trace();
#endif
    if (audio_ble_dm_adv_control[0x1du] == 1u) {
        audio_ble_dm_adv_control[0x1du] = 5u;
        HciLeSetAdvEnableCmd(0u);
    }
}

const audio_dm_adv_action_t audio_ble_dm_adv_actions_75f550[8] = {
    audio_ble_dm_adv_config_4b9ac0,
    audio_ble_dm_adv_set_data_4b9d24,
    audio_ble_dm_adv_start_4b9e88,
    audio_ble_dm_adv_stop_4ba0f4,
    audio_ble_dm_adv_remove_set_4ba33c,
    audio_ble_dm_adv_clear_sets_4ba33e,
    audio_ble_dm_adv_set_rand_addr_4ba340,
    audio_ble_dm_adv_timeout_4ba342,
};

void audio_ble_dm_adv_msg_handler_4ba6ac(void *message)
{
    const uint8_t *bytes = (const uint8_t *)message;
    audio_ble_dm_adv_actions_75f550[bytes[2] & 7u](message);
}
