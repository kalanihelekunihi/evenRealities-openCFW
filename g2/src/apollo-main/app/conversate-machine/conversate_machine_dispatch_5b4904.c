/* Native conversate_machine_handler at 0x5b4904..0x5b4a8f. */
#include <stdint.h>

extern uint8_t audio_conversate_machine_context_200e3aec;
extern const char *audio_conversate_event_name_5b48f8(uint32_t);
extern uint32_t audio_conversate_action_5b4a90(void *, void *, void *);
extern uint32_t audio_conversate_action_5b4cc8(void *, void *, void *);
extern uint32_t audio_conversate_action_5b4d10(void *, void *, void *);
extern uint32_t audio_conversate_action_5b4e98(void *, void *, void *);
extern uint32_t audio_conversate_action_5b4dba(void *, void *, void *);
extern uint32_t audio_conversate_action_5b5150(void *, void *, void *);
extern uint32_t audio_conversate_action_5b52e0(void *, void *, void *);
extern uint32_t audio_conversate_action_5b4f72(void *, void *, void *);
extern uint32_t audio_conversate_action_5b5428(void *, void *, void *);
extern uint32_t audio_conversate_action_5b55b4(void *, void *, void *);
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint32_t, const char *, const char *, const char *,
                               uint32_t, const char *, ...);
extern void audio_log_simple(uint32_t, const char *, const char *, ...);

typedef uint32_t (*action_t)(void *, void *, void *);
#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* 922 adds LANG_SWITCH_RSP 13 (stock 0x5ccb14) and INTERFACE_SWITCH_RSP 14 (0x5ccbd8). */
extern uint32_t conversate_action_lang_switch_rsp_5ccb14(void *, void *, void *);
extern uint32_t conversate_action_interface_switch_rsp_5ccbd8(void *, void *, void *);
#define CONV_MACHINE_EVENTS 15u
#else
#define CONV_MACHINE_EVENTS 13u
#endif
#define MACH_L(l922, lold) G2_FW_SINCE(2, 2, 9, 22, l922, lold)
static const action_t actions[CONV_MACHINE_EVENTS] = {
    0, audio_conversate_action_5b4a90, audio_conversate_action_5b4cc8,
    audio_conversate_action_5b4d10, audio_conversate_action_5b4e98,
    audio_conversate_action_5b4dba, 0, 0, audio_conversate_action_5b5150,
    audio_conversate_action_5b52e0, audio_conversate_action_5b4f72,
    audio_conversate_action_5b5428, audio_conversate_action_5b55b4,
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    conversate_action_lang_switch_rsp_5ccb14, conversate_action_interface_switch_rsp_5ccbd8,
#endif
};

static const char module[] = "conversate";
static const char path[] =
    G2_STOCK_ROOT "\\app\\gui\\conversate\\conversate_pb_msg_handler.c";
static const char function[] = "conversate_machine_handler";
static const char invalid[] = "event is invalid";
static const char invalid_short[] = "[conversate]event is invalid";
static const char received[] = "recv event [%d|%s]";
static const char received_short[] = "[conversate]recv event [%d|%s]";
static const char no_action[] = "event[%d|%s] no match action";
static const char no_action_short[] = "[conversate]event[%d|%s] no match action";
static const char action_failed[] = "action execution failed";
static const char action_failed_short[] = "[conversate]action execution failed";

/* 2.2.9.22 0x5cbbc2: 15 events (+ LANG/INTERFACE_SWITCH_RSP), lines 103/107/114/121. */
uint32_t audio_conversate_dispatch_5b4904(uint8_t event, void *arg1,
                                           void *arg2, void *unused) {
    (void)unused;
    if (event >= CONV_MACHINE_EVENTS) {
        if (audio_log_flags() & 2u)
            audio_log_extended(1u, module, path, function, MACH_L(103u, 89u), invalid);
        if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
            audio_log_simple(0x04000000u, invalid_short, invalid_short);
        return UINT32_MAX;
    }
    if (audio_log_flags() & 2u)
        audio_log_extended(3u, module, path, function, MACH_L(107u, 93u), received,
                           event, audio_conversate_event_name_5b48f8(event));
    if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
        audio_log_simple(0x0c800000u, received_short, received_short,
                         event, audio_conversate_event_name_5b48f8(event));
    action_t action = actions[event];
    if (!action) {
        if (audio_log_flags() & 2u)
            audio_log_extended(2u, module, path, function, MACH_L(114u, 100u), no_action,
                               event, audio_conversate_event_name_5b48f8(event));
        if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
            audio_log_simple(0x08800000u, no_action_short, no_action_short,
                             event, audio_conversate_event_name_5b48f8(event));
        return UINT32_MAX;
    }
    uint32_t status = action(&audio_conversate_machine_context_200e3aec, arg1, arg2);
    if (status != 0u) {
        if (audio_log_flags() & 2u)
            audio_log_extended(2u, module, path, function, MACH_L(121u, 107u), action_failed);
        if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
            audio_log_simple(0x08000000u, action_failed_short, action_failed_short);
    }
    return status;
}

#if G2_FW_AT_LEAST(2, 2, 9, 22)
extern void audio_conversate_report_5b02e4(uint32_t event, uint32_t value); /* conversate_request_display */

static const char fn_lang_rsp[] = "conversate_action_lang_switch_rsp";
static const char fn_iface_rsp[] = "conversate_action_interface_switch_rsp";
static const char lang_null[] = "lang switch rsp is NULL";
static const char lang_null_short[] = "[conversate]lang switch rsp is NULL";
static const char lang_rsp[] = "lang switch response: err=%d";
static const char lang_rsp_short[] = "[conversate]lang switch response: err=%d";
static const char iface_null[] = "interface switch rsp is NULL";
static const char iface_null_short[] = "[conversate]interface switch rsp is NULL";
static const char iface_rsp[] = "interface switch response: err=%d, transcribe=%d, ai_cue=%d";
static const char iface_rsp_short[] =
    "[conversate]interface switch response: err=%d, transcribe=%d, ai_cue=%d";

/* LANG_SWITCH_RSP: rsp[0] = err; posts UI LANG_APPLIED 23 / LANG_FAILED 24. */
uint32_t conversate_action_lang_switch_rsp_5ccb14(void *context, void *arg1, void *arg2)
{
    (void)context;
    (void)arg2;
    const uint8_t *const rsp = (const uint8_t *)arg1;
    if (rsp == 0) {
        if (audio_log_flags() & 2u)
            audio_log_extended(1u, module, path, fn_lang_rsp, G2_FW_SINCE(2, 3, 2, 14, 478u, 473u), lang_null);
        if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
            audio_log_simple(0x04000000u, lang_null_short, lang_null_short);
        return UINT32_MAX;
    }
    const uint8_t ok = rsp[0] == 0u ? 1u : 0u;
    if (audio_log_flags() & 2u)
        audio_log_extended(3u, module, path, fn_lang_rsp, G2_FW_SINCE(2, 3, 2, 14, 483u, 478u), lang_rsp, rsp[0]);
    if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
        audio_log_simple(0x0c400000u, lang_rsp_short, lang_rsp_short, rsp[0]);
    audio_conversate_report_5b02e4(ok != 0u ? 23u : 24u, 0u);
    return 0u;
}

/* INTERFACE_SWITCH_RSP: rsp[0] = err, [1] transcribe, [2] ai_cue; posts INTERFACE_APPLIED 25 with
 * value transcribe | ai_cue << 1, or INTERFACE_FAILED 26 with 0. */
uint32_t conversate_action_interface_switch_rsp_5ccbd8(void *context, void *arg1, void *arg2)
{
    (void)context;
    (void)arg2;
    const uint8_t *const rsp = (const uint8_t *)arg1;
    if (rsp == 0) {
        if (audio_log_flags() & 2u)
            audio_log_extended(1u, module, path, fn_iface_rsp, G2_FW_SINCE(2, 3, 2, 14, 505u, 500u), iface_null);
        if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
            audio_log_simple(0x04000000u, iface_null_short, iface_null_short);
        return UINT32_MAX;
    }
    const uint8_t ok = rsp[0] == 0u ? 1u : 0u;
    const uint8_t transcribe = rsp[1] != 0u ? 1u : 0u;
    const uint8_t ai_cue = rsp[2] != 0u ? 1u : 0u;
    if (audio_log_flags() & 2u)
        audio_log_extended(3u, module, path, fn_iface_rsp, G2_FW_SINCE(2, 3, 2, 14, 512u, 507u), iface_rsp, rsp[0], rsp[1], rsp[2]);
    if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
        audio_log_simple(0x0cc00000u, iface_rsp_short, iface_rsp_short, rsp[0], rsp[1], rsp[2]);
    const uint32_t value = ok != 0u ? (uint32_t)transcribe | ((uint32_t)ai_cue << 1) : 0u;
    audio_conversate_report_5b02e4(ok != 0u ? 25u : 26u, value);
    return 0u;
}
#endif
