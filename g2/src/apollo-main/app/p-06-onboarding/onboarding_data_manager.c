/* Stock source: D:\01_workspace\s200_ap510b_iar_git\app\gui\onboarding\onboarding_data_manager.c
 * Native 0x47e2d0..0x47e60a (rows 0x47e2d0, 0x47e3e6, 0x47e470, 0x47e51c, 0x47e58e).
 * onboarding_notify_wear_status_to_app 0x47e320 and RPC_OnboardingFlagSendToPeer 0x47e4a6
 * are implemented elsewhere (onboarding_wear_notify_47e320.c, service_prepare5.c). */
#include <stdint.h>
#include "g2_kvdb.h"

/* Onboarding process record shared with the peer sync path (RAM 0x200f4800). */
typedef struct {
    uint8_t process_id; /* +0 */
    uint8_t substep;    /* +1 */
    uint8_t status;     /* +2: cleared on every handler call, 2 after a type-1 update */
} g2_onboarding_process_t;
_Static_assert(sizeof(g2_onboarding_process_t) == 3u, "stock byte record");

extern g2_onboarding_process_t g2_onboarding_process;  /* RAM 0x200f4800 */
extern void *g2_onboarding_mutex;                       /* RAM 0x20074830, osMutexId_t */
extern volatile uint32_t g2_onboarding_flag_dirty;      /* RAM 0x20074840 */
extern uint32_t g2_audio_log_event_handle;              /* RAM 0x20074570, osEventFlagsId_t */

extern int32_t osMutexAcquire(void *mutex, uint32_t timeout);
extern int32_t osMutexRelease(void *mutex);
extern uint32_t osEventFlagsSet(void *ef_id, uint32_t flags);
extern void audio_uart_buffer_zero(void *dst, uint32_t len, uint32_t fill); /* 0x43c0e4 */
extern uint32_t audio_uart_handshake_send(uint32_t channel, const void *bytes, uint32_t size,
                                          uint32_t flags, uint32_t timeout); /* 0x465480 */
extern uint32_t audio_log_flags(void);                                       /* 0x43d0ce */
extern void audio_log_extended(uint8_t level, const char *module, const char *path,
                               const char *function, uint32_t line, const char *format, ...); /* 0x43d574 */
extern uint32_t compress_log_output(uint32_t mask, const char *message,
                                    const char *message_copy, ...);          /* 0x43ce9e */

static const char module[] = "onboarding.data_mgr"; /* ROM 0x781570 */
static const char path[] =
    G2_STOCK_ROOT "\\app\\gui\\onboarding\\onboarding_data_manager.c"; /* ROM 0x6e8ecc */
static const char save_function[] = "OnboardingFlagSaveToFlash";        /* ROM 0x76e964 */
static const char save_message[] = "OnboardingFlagSaveToFlash";         /* ROM 0x76e980 */
static const char save_short[] = "[onboarding.data_mgr]OnboardingFlagSaveToFlash"; /* ROM 0x7361c4 */
static const char save_failed[] = "OnboardingFlagSaveToFlash failed";   /* ROM 0x75732c */
static const char save_failed_short[] =
    "[onboarding.data_mgr]OnboardingFlagSaveToFlash failed";            /* ROM 0x720de0 */
static const char reply_function[] = "RPC_OnboardingFlagReplyToPeer";   /* ROM 0x762b90 */
static const char reply_message[] = "reply flag=%d to peer";            /* ROM 0x779d24 */
static const char reply_short[] = "[onboarding.data_mgr]reply flag=%d to peer"; /* ROM 0x740cb4 */
static const char sync_function[] = "RPC_OnboardingProcessSyncToPeer";  /* ROM 0x762bb0 */
static const char sync_message[] = "send process_id=%d, substep=%d to peer"; /* ROM 0x74bd74 */
static const char sync_short[] =
    "[onboarding.data_mgr]send process_id=%d, substep=%d to peer";      /* ROM 0x716f9c */

/* Peer RPC opcodes on handshake channel 0x10. */
#define ONBOARDING_RPC_PROCESS_SYNC 0x09u
#define ONBOARDING_RPC_FLAG_REPLY   0x0eu
#define ONBOARDING_RPC_CHANNEL      0x10u
#define ONBOARDING_RPC_TIMEOUT      5u

/* Types 2 and 3 are accepted without effect; 0 and >3 are rejected with 1.
 * A process-id change resets the substep before the new id is stored. */
uint32_t onboarding_common_data_handler(uint8_t type, const uint8_t *data)
{
    g2_onboarding_process.status = 0u;
    if (type == 1u) {
        (void)osMutexAcquire(g2_onboarding_mutex, 0xffffffffu);
        if (g2_onboarding_process.process_id != data[0])
            g2_onboarding_process.substep = 0u;
        g2_onboarding_process.process_id = data[0];
        g2_onboarding_process.status = 2u;
        (void)osMutexRelease(g2_onboarding_mutex);
    } else if (type == 0u || type > 3u) {
        return 1u;
    }
    return 0u;
}

/* Persists the onboarding flag when onboarding_flag_update marked it dirty. */
void OnboardingFlagSaveToFlash(void)
{
    if (g2_onboarding_flag_dirty != 1u)
        return;
    if ((audio_log_flags() & 2u) != 0u)
        audio_log_extended(4u, module, path, save_function, G2_FW_SINCE(2, 2, 9, 22, 0x145u, 0x5cu), save_message);
    if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
        (void)compress_log_output(0x10000000u, save_short, save_short);
    if (SVC_KvdbBlobWriteOnboardingConfig() == 0) {
        g2_onboarding_flag_dirty = 0u;
        return;
    }
    if ((audio_log_flags() & 2u) != 0u)
        audio_log_extended(1u, module, path, save_function, G2_FW_SINCE(2, 2, 9, 22, 0x14au, 0x61u), save_failed);
    if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
        (void)compress_log_output(0x04000000u, save_failed_short, save_failed_short);
}

/* Stores a changed flag into the KVDB cache and wakes the log/persist
 * thread with event bit 4; the flash write happens later in
 * OnboardingFlagSaveToFlash. */
void onboarding_flag_update(uint32_t flag)
{
    uint32_t value = flag; /* stock passes the address of its spilled argument word */
    volatile uint8_t *current = kvdbOnboardingConfigPointer(0u);
    uint8_t stored = current != 0 ? *current : 0u;
    if (stored != (uint8_t)value) {
        (void)SVC_SetKvdbOnboardingConfig(0u, (const uint8_t *)&value);
        g2_onboarding_flag_dirty = 1u;
        (void)osEventFlagsSet((void *)(uintptr_t)g2_audio_log_event_handle, 4u);
    }
}

void RPC_OnboardingFlagReplyToPeer(uint8_t flag)
{
    uint8_t packet[2];
    audio_uart_buffer_zero(packet, sizeof packet, 0u);
    packet[0] = ONBOARDING_RPC_FLAG_REPLY;
    packet[1] = flag;
    (void)audio_uart_handshake_send(ONBOARDING_RPC_CHANNEL, packet, sizeof packet, 0u,
                                    ONBOARDING_RPC_TIMEOUT);
    if ((audio_log_flags() & 2u) != 0u)
        audio_log_extended(4u, module, path, reply_function, G2_FW_SINCE(2, 2, 9, 22, 0x175u, 0x8cu), reply_message,
                           (uint32_t)flag);
    if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
        (void)compress_log_output(0x10400000u, reply_short, reply_short, (uint32_t)flag);
}

void RPC_OnboardingProcessSyncToPeer(void)
{
    uint8_t packet[3];
    audio_uart_buffer_zero(packet, sizeof packet, 0u);
    packet[0] = ONBOARDING_RPC_PROCESS_SYNC;
    packet[1] = g2_onboarding_process.process_id;
    packet[2] = g2_onboarding_process.substep;
    (void)audio_uart_handshake_send(ONBOARDING_RPC_CHANNEL, packet, sizeof packet, 0u,
                                    ONBOARDING_RPC_TIMEOUT);
    if ((audio_log_flags() & 2u) != 0u)
        audio_log_extended(4u, module, path, sync_function, G2_FW_SINCE(2, 2, 9, 22, 0x183u, 0x9au), sync_message,
                           (uint32_t)g2_onboarding_process.process_id,
                           (uint32_t)g2_onboarding_process.substep);
    if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
        (void)compress_log_output(0x10800000u, sync_short, sync_short,
                                  (uint32_t)g2_onboarding_process.process_id,
                                  (uint32_t)g2_onboarding_process.substep);
}

#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* 2.2.9.22 app process routes (ROM 0x7a2ce0, 2 x 12 bytes): which tutorial substeps a phone route covers and which
 * onboarding page slot it opens. */
typedef struct {
    uint8_t touch_process;    /* +0 touch_sub_process_id sent by the phone */
    uint8_t route;            /* +1 */
    uint8_t flag;             /* +2 (0x486076) */
    uint8_t slot;             /* +3 */
    const uint8_t *substeps;  /* +4 */
    uint32_t substep_count;   /* +8 */
} g2_onboarding_route_t;
_Static_assert(sizeof(g2_onboarding_route_t) == 12u, "route record");
static const uint8_t onboarding_route2_substeps[20] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19}; /* ROM 0x7aabc8 */
static const uint8_t onboarding_route1_substeps[13] = {7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19};                   /* ROM 0x7b1924 */
static const g2_onboarding_route_t onboarding_routes[2] = {
    {9u, 2u, 1u, 0u, onboarding_route2_substeps, 20u},
    {5u, 1u, 1u, 1u, onboarding_route1_substeps, 13u},
};

/* 0x485f7a */
const g2_onboarding_route_t *onboarding_route_find_485f7a(uint8_t route)
{
    for (uint32_t i = 0u; i < 2u; i++)
        if (onboarding_routes[i].route == route)
            return &onboarding_routes[i];
    return (const g2_onboarding_route_t *)0;
}

/* 0x48608a (onboarding consume request 0x4b9e1e): page slot for a route, 0 if unknown. */
uint8_t onboarding_route_slot_48608a(uint8_t route)
{
    const g2_onboarding_route_t *r = onboarding_route_find_485f7a(route);

    return r == (const g2_onboarding_route_t *)0 ? 0u : r->slot;
}

/* 0x486076: route flag byte. */
uint8_t onboarding_route_flag_486076(uint8_t route)
{
    const g2_onboarding_route_t *r = onboarding_route_find_485f7a(route);

    return r == (const g2_onboarding_route_t *)0 ? 0u : r->flag;
}

/* 0x485f4c: route record for a touch_sub_process_id. */
const g2_onboarding_route_t *onboarding_route_by_touch_485f4c(uint8_t touch_process)
{
    for (uint32_t i = 0u; i < 2u; i++)
        if (onboarding_routes[i].touch_process == touch_process)
            return &onboarding_routes[i];
    return (const g2_onboarding_route_t *)0;
}

/* 2.2.9.22 config submessage (pb 0x7a2c50, 6 bytes): oneof tag 3 = touch_process submessage {u8}. */
typedef struct {
    uint8_t process_id;         /* +0 */
    uint8_t substep;            /* +1 */
    uint16_t sub_process_type;  /* +2 which oneof (0 none, 3 touch_process) */
    uint8_t touch_process;      /* +4 */
    uint8_t pad5;
} g2_onboarding_config_922_t;
_Static_assert(sizeof(g2_onboarding_config_922_t) == 6u, "922 config submessage");

/* 2.2.9.22 RAM 0x20076b64: request for the UI {pending 1, process 2, first substep, route}. */
uint8_t g2_onboarding_touch_request_20076b64[4];

static const char rx_info_fn[] = "APP_DecodePbRxOnboardingInfo"; /* 2.2.9.22 ROM 0x78aac8 */
static const char rx_mismatch[] = "touch_process does not match process_id=%d"; /* ROM 0x766d20 */
static const char rx_mismatch_short[] = "[onboarding.data_mgr]touch_process does not match process_id=%d"; /* ROM 0x72dd50 */
static const char rx_unsupported[] = "Unsupported touch_process=%d"; /* ROM 0x78aae8 */
static const char rx_unsupported_short[] = "[onboarding.data_mgr]Unsupported touch_process=%d"; /* ROM 0x74fa70 */
static const char rx_bad_type[] = "Unsupported sub_process type=%d"; /* ROM 0x78ab08 */
static const char rx_bad_type_short[] = "[onboarding.data_mgr]Unsupported sub_process type=%d"; /* ROM 0x744344 */
static const char rx_config[] =
    "pConfig: process_id=%d, sub_process_type=%d, touch_sub_process_id=%d, custom_route=%d"; /* ROM 0x7004f4 */
static const char rx_config_short[] =
    "[onboarding.data_mgr]pConfig: process_id=%d, sub_process_type=%d, touch_sub_process_id=%d, custom_route=%d"; /* ROM 0x6f1c10 */

#define ONB_DM_LOG(level, line, mask, fmt, fmt_short, ...)                                         \
    do {                                                                                           \
        if ((audio_log_flags() & 2u) != 0u)                                                        \
            audio_log_extended((level), module, path, rx_info_fn, (line), (fmt), __VA_ARGS__);     \
        if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)                      \
            (void)compress_log_output((mask), (fmt_short), (fmt_short), __VA_ARGS__);              \
    } while (0)

/* 0x48609e (922 APP_DecodePbRxOnboardingInfo, replaces onboarding_common_data_handler). Stock callers:
 * PB_RxOnboardingConfig 0x4b8f82 (type 1, size 6) and PB_RxOnboardingEvent 0x4b957c (type 3, size 12); the size in
 * r2 is not read. Wired in pb_service_onboarding.c (bar ft); call sites rechecked Dec 8. Type 1 = config:
 * a touch_process for process 2 queues a UI request (custom route) instead of moving the process; otherwise the older
 * process update. Types 2 and 3 are accepted without effect, 0 and > 3 rejected with 1. */
uint32_t onboarding_decode_rx_info_48609e(uint8_t type, const void *data, uint32_t size)
{
    (void)size;
    const g2_onboarding_config_922_t *cfg = (const g2_onboarding_config_922_t *)data;
    uint8_t queued = 0u;
    uint32_t touch = 0u;

    g2_onboarding_process.status = 0u;
    if (type != 1u)
        return (type == 0u || type > 3u) ? 1u : 0u;
    (void)osMutexAcquire(g2_onboarding_mutex, 0xffffffffu);
    audio_uart_buffer_zero(g2_onboarding_touch_request_20076b64, 4u, 0u);
    if (cfg->sub_process_type == 3u) {
        if (cfg->process_id != 2u) {
            ONB_DM_LOG(2u, 225u, 0x08400000u, rx_mismatch, rx_mismatch_short, (uint32_t)cfg->process_id);
        } else if (cfg->touch_process != 0u) {
            const g2_onboarding_route_t *r = onboarding_route_by_touch_485f4c(cfg->touch_process);

            if (r != (const g2_onboarding_route_t *)0) {
                g2_onboarding_touch_request_20076b64[0] = 1u;
                g2_onboarding_touch_request_20076b64[1] = 2u;
                g2_onboarding_touch_request_20076b64[2] = r->substeps[0];
                g2_onboarding_touch_request_20076b64[3] = r->route;
                queued = 1u;
            } else {
                ONB_DM_LOG(2u, 245u, 0x08400000u, rx_unsupported, rx_unsupported_short, (uint32_t)cfg->touch_process);
            }
        }
    } else if (cfg->sub_process_type != 0u) {
        ONB_DM_LOG(2u, 252u, 0x08400000u, rx_bad_type, rx_bad_type_short, (uint32_t)cfg->sub_process_type);
    }
    if (queued == 0u) {
        if (g2_onboarding_process.process_id != cfg->process_id)
            g2_onboarding_process.substep = 0u;
        g2_onboarding_process.process_id = cfg->process_id;
    }
    g2_onboarding_process.status = 2u;
    if (cfg->sub_process_type == 3u)
        touch = cfg->touch_process;
    if ((audio_log_flags() & 2u) != 0u)
        audio_log_extended(3u, module, path, rx_info_fn, 270u, rx_config, (uint32_t)cfg->process_id,
                           (uint32_t)cfg->sub_process_type, touch, (uint32_t)queued);
    if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
        (void)compress_log_output(0x0d000000u, rx_config_short, rx_config_short, (uint32_t)cfg->process_id,
                                  (uint32_t)cfg->sub_process_type, touch, (uint32_t)queued);
    (void)osMutexRelease(g2_onboarding_mutex);
    return 0u;
}

/* 0x485faa (922): hand the queued UI request to the caller and clear it. Returns 1 when one was queued. */
uint8_t onboarding_touch_request_take_485faa(uint8_t *out)
{
    uint8_t have;

    if (out == (uint8_t *)0)
        return 0u;
    (void)osMutexAcquire(g2_onboarding_mutex, 0xffffffffu);
    have = g2_onboarding_touch_request_20076b64[0] != 0u ? 1u : 0u;
    if (have != 0u) {
        out[0] = g2_onboarding_touch_request_20076b64[0];
        out[1] = g2_onboarding_touch_request_20076b64[1];
        out[2] = g2_onboarding_touch_request_20076b64[2];
        out[3] = g2_onboarding_touch_request_20076b64[3];
        audio_uart_buffer_zero(g2_onboarding_touch_request_20076b64, 4u, 0u);
    }
    (void)osMutexRelease(g2_onboarding_mutex);
    return have;
}

/* 0x485ff6 (2.2.9.22, called by onboarding_saved_color_state_reset 0x46d1b8): drop a queued UI request; the mutex is
 * taken only when it exists. */
void onboarding_touch_request_clear_485ff6(void)
{
    void *mutex = g2_onboarding_mutex;

    if (mutex != (void *)0)
        (void)osMutexAcquire(mutex, 0xffffffffu);
    audio_uart_buffer_zero(g2_onboarding_touch_request_20076b64, 4u, 0u);
    if (mutex != (void *)0)
        (void)osMutexRelease(mutex);
}

/* 0x486026 (922 Onboarding_ProcessNext): substep after `substep` on a route; 0 when the route or the step is unknown or
 * substep is the route's last one. */
uint8_t onboarding_route_next_substep_486026(uint8_t route, uint8_t substep, uint8_t *next)
{
    const g2_onboarding_route_t *r;

    if (next == (uint8_t *)0)
        return 0u;
    r = onboarding_route_find_485f7a(route);
    if (r == (const g2_onboarding_route_t *)0)
        return 0u;
    for (uint8_t i = 0u; (int32_t)i + 1 < (int32_t)(uint8_t)r->substep_count; i++) {
        if (r->substeps[i] == substep) {
            *next = r->substeps[i + 1u];
            return 1u;
        }
    }
    return 0u;
}
#endif
