/* Translate app state machine, stock
 * D:\01_workspace\s200_ap510b_iar_git\app\gui\translate\translate_fsm.c (module
 * tag "translate.fsm"). Native 0x596b00..0x597017; literal pool
 * 0x597018..0x5970a7; action table ROM 0x773b88 (7 entries, [0] empty).
 *
 * Same shape as conversate_machine_handler: the phone's translate protobuf
 * events (0..6) dispatch to actions that receive the 16-byte machine context
 * (RAM 0x2011df24: +0 active flag, +1 language pair text[8], +0xc audio flag).
 * Actions post UI events to the translate app (id 5) through 0x59ec28; on the
 * master side (device role 1) open/close also notify the peer with persist
 * keys 0x40101/0x40102 and descriptor {2, 2}.
 *
 * 2.2.9.22 (translate_fsm.c at 0x608d18..0x6093c8, action table ROM 0x78f208, 8 entries): language
 * switch. The context grows to 0x2c (source key +1, target key +0xa, "src>dst" label +0x13, use_audio
 * +0x28), the open payload is the 0x398-byte ctrl message (language list @0x14, keys @0x384/@0x38e),
 * close reports the payload error code, and event 7 (lang switch response, 0x60931c) posts UI event
 * 10 (applied) or 11 (failed). app_open loads the language menu (translate_ui_lang_list_load) after
 * the pair log. */
#include <stdint.h>
#include <stddef.h>

#if G2_FW_AT_LEAST(2, 2, 9, 22)
#define TRANSLATE_EVENT_COUNT 8u
#else
#define TRANSLATE_EVENT_COUNT 7u
#endif
#define TRANSLATE_APP_ID 5u
#define DEVICE_ROLE_MASTER 1u
#define LANGUAGE_PAIR_UNSUPPORTED 8u
#if G2_FW_AT_LEAST(2, 2, 9, 22)
#undef LANGUAGE_PAIR_UNSUPPORTED
#define LANGUAGE_PAIR_UNSUPPORTED 3u /* 0x6090e0 */
#define TRANSLATE_CONTEXT_SIZE 0x2cu
#define LANGUAGE_KEY_SIZE 9u
#define LANGUAGE_LABEL_SIZE 18u
#else
#define TRANSLATE_CONTEXT_SIZE 0x10u
#endif
#define LANGUAGE_PAIR_SIZE 8u

enum {
    TRANSLATE_UI_CLOSED = 0u,
    TRANSLATE_UI_OPEN = 1u,
    TRANSLATE_UI_CLOSING = 2u,
};

/* UI events posted to the translate page (0x59ec28). */
enum {
    TRANSLATE_UI_EVT_RESULT = 2u,
    TRANSLATE_UI_EVT_START = 4u,
    TRANSLATE_UI_EVT_5 = 5u,
    TRANSLATE_UI_EVT_6 = 6u,
    TRANSLATE_UI_EVT_STOP = 8u,
};

#if G2_FW_AT_LEAST(2, 2, 9, 22)
typedef struct {
    uint8_t active;                   /* +0x00 */
    char src_key[LANGUAGE_KEY_SIZE];  /* +0x01 */
    char dst_key[LANGUAGE_KEY_SIZE];  /* +0x0a */
    char label[LANGUAGE_LABEL_SIZE];  /* +0x13 "src>dst" */
    uint8_t reserved[3];              /* +0x25 */
    uint32_t use_audio;               /* +0x28 */
} g2_translate_context_t;
#else
typedef struct {
    uint8_t active;                       /* +0x0 */
    char language_pair[LANGUAGE_PAIR_SIZE]; /* +0x1 */
    uint8_t reserved[3];                  /* +0x9 */
    uint32_t use_audio;                   /* +0xc */
} g2_translate_context_t;
#endif
_Static_assert(sizeof(g2_translate_context_t) == TRANSLATE_CONTEXT_SIZE, "stock translate context");

/* App-open payload. */
typedef struct {
    uint16_t reserved;                      /* +0x0 */
    uint16_t language_pair_len;             /* +0x2 */
    char language_pair[LANGUAGE_PAIR_SIZE]; /* +0x4 */
    uint32_t use_audio;                     /* +0xc */
    uint8_t language_pair_status;           /* +0x10, 8 = unsupported (2.2.9.22: 3) */
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    uint8_t reserved11;                     /* +0x11 */
    uint16_t language_count;                /* +0x12 */
    uint8_t languages[20][0x2c];            /* +0x14 {key bytes(8), label bytes(32)} */
    uint16_t src_key_len;                   /* +0x384 */
    char src_key[8];                        /* +0x386 */
    uint16_t dst_key_len;                   /* +0x38e */
    char dst_key[8];                        /* +0x390 */
#endif
} g2_translate_open_t;
#if G2_FW_AT_LEAST(2, 2, 9, 22)
_Static_assert(sizeof(g2_translate_open_t) == 0x398u, "2.2.9.22 ctrl message (ROM 0x73c590)");
_Static_assert(offsetof(g2_translate_open_t, src_key_len) == 0x384u, "src key");
_Static_assert(offsetof(g2_translate_open_t, dst_key_len) == 0x38eu, "dst key");
#endif

typedef int32_t (*translate_action_t)(g2_translate_context_t *ctx, const void *data, uint32_t length);

extern g2_translate_context_t g2_translate_session; /* RAM 0x2011df24 (uint8_t[16] in p-14-translate) */
extern const char *g2_translate_event_names[TRANSLATE_EVENT_COUNT]; /* RAM 0x200041a8 */

extern uint8_t translate_ui_0059db5c(void);              /* UI state */
extern const char *translate_ui_0059db66(uint8_t state); /* UI state name */
extern void translate_ui_0059d9d4(void);                 /* force UI closed */
#if G2_FW_AT_LEAST(2, 2, 9, 22)
extern void translate_ui_lang_list_load_607ac6(const uint8_t *open); /* translate_ui.c */
#endif
extern void translate_ui_0059e6d0(const void *result);   /* show result */
extern uint32_t translate_request_display_59ec28(uint8_t event, uint32_t value); /* post UI event to app 5 */
extern void translate_buffers_reset_59e9e2(void);
extern uint32_t audio_system_close_active_app_get_443504(uint32_t *background, uint32_t *foreground);
extern uint8_t audio_uart_device_role_get(void); /* 0x45a568 */
extern void audio_uart_ring_wear_persist_48eb32(uint32_t key, uint32_t length, const void *payload);
extern uint32_t audio_system_alert_command_45a8ee(uint32_t, uint32_t, uint32_t, uint32_t);
extern int32_t AUDM_appAcquire(uint32_t user);  /* 0x54f380 */
extern int32_t AUDM_appRelease(uint32_t user);  /* 0x54f50e */
extern void audio_uart_buffer_zero(void *dst, uint32_t size, uint32_t value); /* 0x43c0e4 memset */
extern void *audio_queue_copy_bytes(void *dst, const void *src, uint32_t len); /* 0x439be4 memcpy */
extern uint32_t audio_log_flags(void); /* 0x43d0ce */
extern void audio_log_extended(uint8_t, const char *, const char *, const char *, uint32_t, const char *, ...); /* 0x43d574 */
extern uint32_t compress_log_output(uint32_t, const char *, const char *, ...); /* 0x43ce9e */

static const char module_tag[] = "translate.fsm"; /* ROM 0x789c50 */
static const char source_file[] =
    G2_STOCK_ROOT "\\app\\gui\\translate\\translate_fsm.c"; /* ROM 0x6fe5dc */
static const char handler_fn[] = "translate_machine_handler"; /* ROM 0x773b34 */
static const char invalid_event[] = "event is invalid"; /* ROM 0x784568 */
static const char invalid_event_short[] = "[translate.fsm]event is invalid"; /* ROM 0x766f10 */
static const char recv_event[] = "recv event [%d|%s]"; /* ROM 0x78457c */
static const char recv_event_short[] = "[translate.fsm]recv event [%d|%s]"; /* ROM 0x75bf64 */
static const char no_action[] = "event[%d|%s] no match action"; /* ROM 0x766f30 */
static const char no_action_short[] = "[translate.fsm]event[%d|%s] no match action"; /* ROM 0x745a38 */
static const char action_failed[] = "action execution failed"; /* ROM 0x77cff4 */
static const char action_failed_short[] = "[translate.fsm]action execution failed"; /* ROM 0x75043c */
static const char open_fn[] = "translate_action_app_open"; /* ROM 0x773b50 */
static const char null_data[] = "pData is NULL"; /* ROM 0x789c60 */
static const char null_data_short[] = "[translate.fsm]pData is NULL"; /* ROM 0x766f50 */
static const char stuck[] =
    "translate ui stuck in closing while app not running, reset to closed"; /* ROM 0x6fe624 */
static const char stuck_short[] =
    "[translate.fsm]translate ui stuck in closing while app not running, reset to closed"; /* ROM 0x6ea66c */
#if !G2_FW_AT_LEAST(2, 2, 9, 22)
static const char pair_log[] = "language pair: %s"; /* ROM 0x784590 */
static const char pair_log_short[] = "[translate.fsm]language pair: %s"; /* ROM 0x75bfac */
#endif
static const char pair_unsupported[] = "translate language pair not support"; /* ROM 0x75bf88 */
static const char pair_unsupported_short[] =
    "[translate.fsm]translate language pair not support"; /* ROM 0x72f8ac */
static const char bad_state[] = "translate ui state is invalid, no need to start: [%d|%s]"; /* ROM 0x71a5c0 */
static const char bad_state_short[] =
    "[translate.fsm]translate ui state is invalid, no need to start: [%d|%s]"; /* ROM 0x6fe66c */
static const char result_fn[] = "translate_action_result"; /* ROM 0x77d00c */
static const char null_result[] = "translate result data is NULL"; /* ROM 0x766f70 */
static const char null_result_short[] = "[translate.fsm]translate result data is NULL"; /* ROM 0x73a394 */
static const char heartbeat_fn[] = "translate_action_heartbeat"; /* ROM 0x773b6c */
static const char heartbeat_bad[] = "recv heartbeat, translate ui state is invalid: [%d|%s]"; /* ROM 0x724e30 */
static const char heartbeat_bad_short[] =
    "[translate.fsm]recv heartbeat, translate ui state is invalid: [%d|%s]"; /* ROM 0x6fe6b4 */
#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* 2.2.9.22 strings (ROM addresses in that image). */
static const char pair_log_922[] = "language pair: %s (src=%s dst=%s)"; /* ROM 0x783834 */
static const char pair_log_922_short[] = "[translate.fsm]language pair: %s (src=%s dst=%s)"; /* ROM 0x753ca8 */
static const char label_fmt[] = "%s>%s"; /* ROM 0x7b8ee8 */
static const char close_fn[] = "translate_action_app_close"; /* ROM 0x79c2f0 */
static const char close_log[] = "translate app close, errCode: %d"; /* ROM 0x783858 */
static const char close_log_short[] = "[translate.fsm]translate app close, errCode: %d"; /* ROM 0x75f678 */
static const char lang_fn[] = "translate_action_lang_switch_rsp"; /* ROM 0x78387c */
static const char lang_null[] = "lang switch rsp is NULL"; /* ROM 0x7a6148 */
static const char lang_null_short[] = "[translate.fsm]lang switch rsp is NULL"; /* ROM 0x7773f8 */
static const char lang_rsp[] = "lang switch response: err=%d"; /* ROM 0x78f1e8 */
static const char lang_rsp_short[] = "[translate.fsm]lang switch response: err=%d"; /* ROM 0x76bce0 */
extern int snprintf(char *dst, uint32_t size, const char *fmt, ...); /* 0x44e034 */
#endif

#define FSM_LOG(level, fn, line, compact, msg, short_msg, ...)                              \
    do {                                                                                  \
        if (audio_log_flags() & 2u)                                                       \
            audio_log_extended((level), module_tag, source_file, (fn), (line), (msg)      \
                               __VA_OPT__(, ) __VA_ARGS__);                               \
        if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))                         \
            (void)compress_log_output((compact), (short_msg), (short_msg)                 \
                                      __VA_OPT__(, ) __VA_ARGS__);                        \
    } while (0)

/* 2.2.9.22 0x608d72: unchanged */
const char *translate_event_name_get_596b00(uint8_t event)
{
    return g2_translate_event_names[event];
}

#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* 2.2.9.22 0x608d48: copies at most cap - 1 bytes into a zeroed key buffer. */
static void translate_key_copy_608d48(char *dst, uint32_t cap, const char *src, uint32_t len)
{
    if (len >= cap - 1u)
        len = cap - 1u;
    audio_uart_buffer_zero(dst, cap, 0u);
    if (len != 0u)
        (void)audio_queue_copy_bytes(dst, src, len);
}

/* 2.2.9.22 0x608d18: session label "src>dst", empty unless both keys are set (also called by the UI). */
void translate_label_update_608d18(void)
{
    g2_translate_context_t *ctx = &g2_translate_session;
    if (ctx->src_key[0] == '\0' || ctx->dst_key[0] == '\0') {
        ctx->label[0] = '\0';
        return;
    }
    (void)snprintf(ctx->label, LANGUAGE_LABEL_SIZE, label_fmt, ctx->src_key, ctx->dst_key);
}
#endif

/* 2.2.9.22 0x608f0a: lines 143..193, lang list load */
int32_t translate_action_app_open_596c98(g2_translate_context_t *ctx, const void *data, uint32_t length)
{
    const g2_translate_open_t *open = (const g2_translate_open_t *)data;
    (void)length;
    if (open == NULL) {
        FSM_LOG(1u, open_fn, G2_FW_SINCE(2, 2, 9, 22, 143u, 119u), 0x04000000u, null_data, null_data_short);
        return -1;
    }
    uint8_t state = translate_ui_0059db5c();
    if (state == TRANSLATE_UI_CLOSING) {
        uint32_t background = 0u;
        uint32_t foreground = 0u;
        (void)audio_system_close_active_app_get_443504(&background, &foreground);
        if (foreground != TRANSLATE_APP_ID && background != TRANSLATE_APP_ID) {
            FSM_LOG(2u, open_fn, G2_FW_SINCE(2, 2, 9, 22, 157u, 133u), 0x08000000u, stuck, stuck_short);
            (void)AUDM_appRelease(1u);
            audio_uart_buffer_zero(&g2_translate_session, TRANSLATE_CONTEXT_SIZE, 0u);
            translate_ui_0059d9d4();
            state = translate_ui_0059db5c();
        }
    }
    if (state == TRANSLATE_UI_CLOSED) {
        if (audio_uart_device_role_get() == DEVICE_ROLE_MASTER) {
            uint32_t descriptor[2] = {2u, 2u}; /* ROM 0x78ec5c */
            audio_uart_ring_wear_persist_48eb32(0x40101u, 2u, descriptor);
        }
        if (audio_uart_device_role_get() == DEVICE_ROLE_MASTER)
            (void)audio_system_alert_command_45a8ee(TRANSLATE_APP_ID, 0u, 0u, 500u);
    } else if (state == TRANSLATE_UI_OPEN) {
        if (open->language_pair_status == LANGUAGE_PAIR_UNSUPPORTED) {
            FSM_LOG(1u, open_fn, G2_FW_SINCE(2, 2, 9, 22, 174u, 150u), 0x04000000u, pair_unsupported, pair_unsupported_short);
            if (audio_uart_device_role_get() == DEVICE_ROLE_MASTER) {
                uint32_t descriptor[2] = {2u, 2u}; /* ROM 0x78ec64 */
                audio_uart_ring_wear_persist_48eb32(0x40102u, 2u, descriptor);
            }
            /* 2.2.9.22 (0x60913e) passes the status byte itself (3) instead of 1. */
            (void)translate_request_display_59ec28(TRANSLATE_UI_EVT_STOP,
                                                   G2_FW_SINCE(2, 2, 9, 22, open->language_pair_status, 1u));
        } else {
            (void)translate_request_display_59ec28(TRANSLATE_UI_EVT_START, 0u);
        }
    } else {
        FSM_LOG(1u, open_fn, G2_FW_SINCE(2, 2, 9, 22, 181u, 157u), 0x04800000u, bad_state, bad_state_short, state,
                translate_ui_0059db66(state));
        return -1;
    }
    g2_translate_session.active = 1u;
    translate_buffers_reset_59e9e2();
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    /* 0x609034..0x6090bc: source/target keys, "src>dst" label, then the language list. */
    translate_key_copy_608d48(ctx->src_key, LANGUAGE_KEY_SIZE, open->src_key, open->src_key_len);
    translate_key_copy_608d48(ctx->dst_key, LANGUAGE_KEY_SIZE, open->dst_key, open->dst_key_len);
    translate_label_update_608d18();
    FSM_LOG(4u, open_fn, 193u, 0x10c00000u, pair_log_922, pair_log_922_short, ctx->label, ctx->src_key,
            ctx->dst_key);
    translate_ui_lang_list_load_607ac6((const uint8_t *)open); /* 0x6090bc */
#else
    audio_uart_buffer_zero(ctx->language_pair, LANGUAGE_PAIR_SIZE, 0u);
    (void)audio_queue_copy_bytes(ctx->language_pair, open->language_pair, open->language_pair_len);
    FSM_LOG(4u, open_fn, 167u, 0x10400000u, pair_log, pair_log_short, ctx->language_pair);
#endif
    ctx->use_audio = open->use_audio;
    if (ctx->use_audio != 0u)
        (void)AUDM_appAcquire(1u);
    return 0;
}

/* 2.2.9.22 0x6091ae: unchanged */
int32_t translate_action_ui_event5_596ef4(g2_translate_context_t *ctx, const void *data, uint32_t length)
{
    (void)ctx;
    (void)data;
    (void)length;
    (void)translate_request_display_59ec28(TRANSLATE_UI_EVT_5, 0u);
    return 0;
}

/* 2.2.9.22 0x6091bc: unchanged */
int32_t translate_action_ui_event6_596f02(g2_translate_context_t *ctx, const void *data, uint32_t length)
{
    (void)ctx;
    (void)data;
    (void)length;
    (void)translate_request_display_59ec28(TRANSLATE_UI_EVT_6, 0u);
    return 0;
}

/* 2.2.9.22 0x6091ca: line 250 */
int32_t translate_action_app_close_596f10(g2_translate_context_t *ctx, const void *data, uint32_t length)
{
    (void)ctx;
    (void)length;
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    /* 2.2.9.22 0x6091ca: logs the ctrl error code (+0x10) and passes it to the UI stop event. */
    uint8_t err = 0u;
    if (data != NULL)
        err = ((const g2_translate_open_t *)data)->language_pair_status;
    FSM_LOG(3u, close_fn, 250u, 0x0c400000u, close_log, close_log_short, err);
#else
    (void)data;
#endif
    audio_uart_buffer_zero(&g2_translate_session, TRANSLATE_CONTEXT_SIZE, 0u);
    if (audio_uart_device_role_get() == DEVICE_ROLE_MASTER) {
        uint32_t descriptor[2] = {2u, 2u}; /* ROM 0x78ec6c */
        audio_uart_ring_wear_persist_48eb32(0x40102u, 2u, descriptor);
    }
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    (void)translate_request_display_59ec28(TRANSLATE_UI_EVT_STOP, err);
#else
    (void)translate_request_display_59ec28(TRANSLATE_UI_EVT_STOP, 0u);
#endif
    return 0;
}

/* 2.2.9.22 0x609248: line 270 */
int32_t translate_action_result_596f48(g2_translate_context_t *ctx, const void *data, uint32_t length)
{
    (void)ctx;
    (void)length;
    if (data == NULL) {
        FSM_LOG(1u, result_fn, G2_FW_SINCE(2, 2, 9, 22, 270u, 231u), 0x04000000u, null_result, null_result_short);
        return -1;
    }
    translate_ui_0059e6d0(data);
    (void)translate_request_display_59ec28(TRANSLATE_UI_EVT_RESULT, 0u);
    return 0;
}

/* 2.2.9.22 0x6092a0: line 290 */
int32_t translate_action_heartbeat_596f9e(g2_translate_context_t *ctx, const void *data, uint32_t length)
{
    (void)ctx;
    (void)data;
    (void)length;
    uint8_t state = translate_ui_0059db5c();
    if (state == TRANSLATE_UI_CLOSED || state == TRANSLATE_UI_CLOSING) {
        FSM_LOG(2u, heartbeat_fn, G2_FW_SINCE(2, 2, 9, 22, 290u, 251u), 0x08800000u, heartbeat_bad, heartbeat_bad_short, state,
                translate_ui_0059db66(state));
        return -1;
    }
    return 0;
}

#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* 2.2.9.22 0x60931c: event 7, phone's answer to a language switch; UI event 10 applied / 11 failed. */
int32_t translate_action_lang_switch_rsp_60931c(g2_translate_context_t *ctx, const void *data, uint32_t length)
{
    (void)ctx;
    (void)length;
    const uint8_t *rsp = (const uint8_t *)data;
    if (rsp == NULL) {
        FSM_LOG(1u, lang_fn, 305u, 0x04000000u, lang_null, lang_null_short);
        return -1;
    }
    uint8_t applied = (rsp[0] == 0u) ? 1u : 0u;
    FSM_LOG(3u, lang_fn, 310u, 0x0c400000u, lang_rsp, lang_rsp_short, rsp[0]);
    (void)translate_request_display_59ec28(applied != 0u ? 10u : 11u, 0u);
    return 0;
}
#endif

/* ROM 0x773b88 (2.2.9.22 ROM 0x78f208). */
static const translate_action_t translate_actions[TRANSLATE_EVENT_COUNT] = {
    NULL,
    translate_action_app_open_596c98,
    translate_action_ui_event5_596ef4,
    translate_action_ui_event6_596f02,
    translate_action_app_close_596f10,
    translate_action_result_596f48,
    translate_action_heartbeat_596f9e,
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    translate_action_lang_switch_rsp_60931c,
#endif
};

/* 2.2.9.22 0x608d7e: lines 107/111/118/125 */
int32_t translate_machine_handler_596b0c(uint8_t event, const void *data, uint32_t length)
{
    if (event >= TRANSLATE_EVENT_COUNT) {
        FSM_LOG(1u, handler_fn, G2_FW_SINCE(2, 2, 9, 22, 107u, 83u), 0x04000000u, invalid_event, invalid_event_short);
        return -1;
    }
    FSM_LOG(3u, handler_fn, G2_FW_SINCE(2, 2, 9, 22, 111u, 87u), 0x0c800000u, recv_event, recv_event_short, event,
            translate_event_name_get_596b00(event));
    translate_action_t action = translate_actions[event];
    if (action == NULL) {
        FSM_LOG(2u, handler_fn, G2_FW_SINCE(2, 2, 9, 22, 118u, 94u), 0x08800000u, no_action, no_action_short, event,
                translate_event_name_get_596b00(event));
        return -1;
    }
    int32_t status = action(&g2_translate_session, data, length);
    if (status != 0)
        FSM_LOG(2u, handler_fn, G2_FW_SINCE(2, 2, 9, 22, 125u, 101u), 0x08000000u, action_failed, action_failed_short);
    return status;
}
