/* Native Conversate display-menu-page action, 0x5b58e8..0x5b59f9. */
#include <stdint.h>

extern uint8_t audio_ux_get_system_ble_status(void);
extern uint8_t audio_conversate_ui_settings_extension_20071369[];
extern uint32_t audio_conversate_ui_app_id_200743a0;
extern uint32_t audio_uart_page_460084(const char *);
extern const char *audio_uart_page_45fffe(const char *, uint32_t);
extern uint32_t audio_conversate_ui_message_send_58bfb2(void *parent, const char *text,
                                                          uint32_t app_id, uint32_t animated,
                                                          uint32_t hold_ms); /* common_exit_prompt_show */
extern uint32_t audio_uart_page_43de82(uint32_t);
extern void audio_uart_page_43f4c0(uint32_t, uint32_t, uint32_t);
extern void audio_uart_page_43f09a(uint32_t, uint32_t, uint32_t);
extern void audio_uart_page_44129e(uint32_t, uint32_t, uint32_t);
extern void lv_obj_set_style_border_width(uint32_t, uint32_t, uint32_t);
extern void lv_obj_set_style_radius(uint32_t, uint32_t, uint32_t);
extern void audio_conversate_menu_style_5b5720(uint32_t, uint32_t, uint32_t);
extern void audio_uart_page_43dfa4(uint32_t, uint32_t);
extern void audio_conversate_menu_request_prep_notes_5b1e52(void);
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint32_t, const char *, const char *, const char *,
                               uint32_t, const char *, ...);
extern uint32_t compressed_log_output(uint32_t, const char *, const char *, ...);

static const char module[] = "conversate.ui";
static const char source[] =
    G2_STOCK_ROOT "\\app\\gui\\conversate\\conversate_ui_menu_page.c";
static const char function[] = "conversate_ui_action_display_menu_page";
static const char disconnected[] = "BLE disconnected, show exit prompt";
static const char disconnected_short[] =
    "[conversate.ui]BLE disconnected, show exit prompt";
static const char request[] = "request prep note list";
static const char request_short[] = "[conversate.ui]request prep note list";
static const char disconnect_key[] = "ID_GENERAL_BLUETOOTH_DISCONNECT";

uint32_t audio_conversate_ui_route_5b58e8(uint32_t state, uint32_t value) {
    (void)state;
    (void)value;
    if (audio_ux_get_system_ble_status() == 0u) {
        if (audio_log_flags() & 2u)
            audio_log_extended(1u, module, source, function, 0x62u,
                               disconnected);
        if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
            (void)compressed_log_output(0x04000000u, disconnected_short,
                                        disconnected_short);
        const uint32_t length = audio_uart_page_460084(disconnect_key);
        const char *const text = audio_uart_page_45fffe(disconnect_key, length);
        (void)audio_conversate_ui_message_send_58bfb2(
            (void *)(uintptr_t)audio_conversate_ui_app_id_200743a0, text, 11u, 0u, 0x1388u);
        return UINT32_MAX;
    }

    volatile uint8_t *const ui = (volatile uint8_t *)(uintptr_t)
        ((uintptr_t)audio_conversate_ui_settings_extension_20071369 - 1u);
    const uint32_t root = audio_uart_page_43de82(audio_conversate_ui_app_id_200743a0);
    *(volatile uint32_t *)(void *)(ui + 4u) = root;
    audio_uart_page_43f4c0(root, 0x240u, 0x120u);
    audio_uart_page_43f09a(root, 0u, 0u);
    audio_uart_page_44129e(root, 0u, 0u);
    lv_obj_set_style_border_width(root, 0u, 0u);
    lv_obj_set_style_radius(root, 0u, 0u);
    audio_conversate_menu_style_5b5720(root, 0u, 0u);
    audio_uart_page_43dfa4(root, 0x10u);
    audio_conversate_menu_request_prep_notes_5b1e52();
    if (audio_log_flags() & 2u)
        audio_log_extended(3u, module, source, function, 0x71u, request);
    if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
        (void)compressed_log_output(0x0c000000u, request_short, request_short);
    return 0u;
}

#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* ---- 2.2.9.22 conversate menu: language list, interface switches, end session -------------
 * Stock span 0x5c71b0..0x5c7eeb (conversate_ui.c). Same shape as the translate T2 menu. Stock keeps
 * the four request cells in the UI ctx (0x20072e2c +0xac/+0xb0/+0xb4/+0xb8); here they are separate
 * cells. Callers (app_open, prep_note_list_update, display_main_page, menu_page_create,
 * list_view_refresh, FSM events) are wired in stage C3. */
#include <stddef.h>
#define CONV_MENU_OWNER 11u
#define CONV_LANG_MAX 20u
#define CONV_LANG_KEY 9u
#define CONV_LANG_LABEL 32u
typedef struct conv_menu_node {    /* g2_menu_node_922_t layout (menu_page.c) */
    const void *icon;              /* +0 */
    const char *name;              /* +4 */
    struct conv_menu_node *children; /* +8 */
    uint8_t child_count;           /* +12 */
    uint8_t pad13[3];
    uint32_t cb;                   /* +16 select callback (thumb address) */
    uint32_t arg;                  /* +20 */
    const void *options;           /* +24 */
    uint8_t option_count;          /* +28 */
    uint8_t position;              /* +29 */
    uint8_t kind;                  /* +30 */
    uint8_t switch_on;             /* +31 */
} conv_menu_node_t;
_Static_assert(sizeof(conv_menu_node_t) == 32u, "menu node 32 bytes");
typedef struct { const char *name; const void *icon; } conv_menu_option_t;

extern void menu_set_custom_46319e(const void *nodes, uint8_t count, uint32_t owner_sid, uint8_t hide);
extern void menu_submenu_set_selected_4688ba(const void *node, int8_t value);
extern void menu_submenu_set_switch_4688ee(const void *node, int32_t idx, uint8_t on);
extern uint8_t menu_submenu_get_switch_4689bc(const void *node, int32_t idx);
extern uint32_t menu_cb_begin_loading_4685ce(void);
extern void menu_item_report_done_46888c(uint32_t req);
extern void menu_item_report_value_46889a(uint32_t req, uint8_t value);
extern void menu_item_report_failed_4688aa(uint32_t req, uint8_t failed);
extern void menu_mode_set1_462d52(void);
extern void menu_mode_set2_462d5c(void);
extern void menu_set_deadline_cb_468a48(void (*cb)(uint32_t));
extern void *lv_timer_create(void (*cb)(void *), uint32_t period, void *user);
extern void lv_timer_set_repeat_count(void *timer, int32_t count);
extern void lv_timer_delete(void *timer);
extern int strncmp(const char *, const char *, unsigned int);
extern char *strncpy(char *, const char *, unsigned int);
extern uint32_t strlen(const char *);
extern void *audio_queue_copy_bytes(void *, const void *, uint32_t); /* memcpy 0x439be4 */
extern void *aeabi_memset_43c0e4(void *dst, uint32_t len, int32_t value);
extern uint32_t display_driver_uled_mode_45a568(void);       /* 1 = master role */
extern uint8_t audio_conversate_machine_context_200e3aec[];  /* stock 0x200e3e6c: [1] ai_cue, [2] transcribe */
extern void audio_conversate_apply_config_5b133c(void);      /* conversate_ui_settings_update 0x5c687c */
extern uint32_t audio_conversate_ui_route_5b3398(uint32_t state, uint32_t value); /* list_view_refresh 0x5c9a74 */
extern void audio_conversate_report_5b02e4(uint32_t event, uint32_t value); /* conversate_request_display 0x5c5730 */
extern uint32_t APP_PbConversateTxEncodeLangSwitchReq_5c84e0(const char *key, uint32_t len);
extern uint32_t APP_PbConversateTxEncodeInterfaceSwitchReq_5c8620(uint8_t transcribe, uint8_t ai_cue);
extern uint32_t APP_PbConversateTxEncodeEndSessionRequest_5c86fa(void);

static void conversate_menu_cb_5c7c30(int32_t index, void *slot);
static void conversate_end_session_cb_5c7d18(int32_t index, void *slot);
static void conversate_interface_menu_cb_5c7d34(int32_t index, void *slot);

static const char id_switch_failed[] = "ID_GENERAL_SWITCH_FAILED";             /* ROM 0x792a5c */
static const conv_menu_option_t conv_switch_option = { id_switch_failed, NULL }; /* ROM 0x7b71b8 */

conv_menu_node_t g2_conversate_lang_nodes[CONV_LANG_MAX];          /* RAM 0x2006f0a8 (0x280) */
char g2_conversate_lang_labels[CONV_LANG_MAX][CONV_LANG_LABEL];    /* RAM 0x2006f328 */
char g2_conversate_lang_keys[CONV_LANG_MAX][CONV_LANG_KEY];        /* RAM 0x20072ee8 */
uint8_t g2_conversate_lang_count;                                  /* RAM 0x20077340 */
int8_t g2_conversate_lang_cur = -1;                                /* RAM 0x20004d86 (.data 0xff) */
/* Current language key: machine context +6 (stock 0x200e3e72), terminated at [14]. */
#define g2_conversate_cur_lang_key ((char *)(audio_conversate_machine_context_200e3aec + 6))
/* RAM 0x2000060c (.data): interface switch rows. */
conv_menu_node_t g2_conversate_iface_nodes[2] = {
    { .cb = (uint32_t)(uintptr_t)conversate_interface_menu_cb_5c7d34, .arg = 0u,
      .options = &conv_switch_option, .option_count = 1u },
    { .cb = (uint32_t)(uintptr_t)conversate_interface_menu_cb_5c7d34, .arg = 1u,
      .options = &conv_switch_option, .option_count = 1u },
};
/* RAM 0x2000064c (.data): top-level custom menu {translation, interface, end session}. */
conv_menu_node_t g2_conversate_menu[3] = {
    { .children = g2_conversate_lang_nodes },
    { .children = g2_conversate_iface_nodes, .child_count = 2u, .kind = 1u },
    { .cb = (uint32_t)(uintptr_t)conversate_end_session_cb_5c7d18, .position = 5u },
};
/* Request cells in the UI ctx (stock 0x20072e2c +0xac/+0xb0/+0xb4/+0xb8; ext = ctx + 1, byte access
 * because the composed link does not keep the stock alignment). */
extern uint8_t audio_conversate_ui_settings_extension_20071369[];
#define CM_CTX(off) (audio_conversate_ui_settings_extension_20071369 + (off) - 1u)
static uint32_t cm_get_req(uint32_t off)
{
    const volatile uint8_t *p = CM_CTX(off);
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}
static void cm_set_req(uint32_t off, uint32_t v)
{
    volatile uint8_t *p = CM_CTX(off);
    p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24);
}
#define CM_PEND(off) (*(volatile int8_t *)CM_CTX(off))
#define CM_LREQ 0xacu
#define CM_LPEND 0xb0u
#define CM_IREQ 0xb4u
#define CM_IPEND 0xb8u
void *g2_conversate_menu_timers[2];   /* RAM 0x20076630 lang, 0x20076634 interface */

static const char cm_path[] = G2_STOCK_ROOT "\\app\\gui\\conversate\\conversate_ui.c"; /* ROM 0x7179fc */
#define CM_LOG(level, fn, line, flags, msg, short_msg, ...)                                         \
    do {                                                                                          \
        if (audio_log_flags() & 2u)                                                               \
            audio_log_extended((level), module, cm_path, (fn), (line), (msg), ##__VA_ARGS__);     \
        if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))                                 \
            (void)compressed_log_output((flags), (short_msg), (short_msg), ##__VA_ARGS__);        \
    } while (0)

static const char fn_load[] = "conversate_ui_lang_items_load";
static const char m_load[] = "conversate lang list loaded: count=%d, cur_index=%d";
static const char s_load[] = "[conversate.ui]conversate lang list loaded: count=%d, cur_index=%d";
static const char fn_conv[] = "conversate_menu_timeout_converge";
static const char m_conv[] = "conversate switch timeout, req=%u";
static const char s_conv[] = "[conversate.ui]conversate switch timeout, req=%u";
static const char fn_lfail[] = "conversate_ui_action_lang_failed";
static const char m_lfail[] = "lang switch failure arrived but no pending request, ignore";
static const char s_lfail[] = "[conversate.ui]lang switch failure arrived but no pending request, ignore";
static const char fn_ifail[] = "conversate_ui_action_interface_failed";
static const char m_ifail[] = "interface switch failure arrived but no pending request, ignore";
static const char s_ifail[] = "[conversate.ui]interface switch failure arrived but no pending request, ignore";
static const char fn_lapp[] = "conversate_ui_action_lang_applied";
static const char m_lapp_none[] = "lang switch success arrived but no pending request, ignore";
static const char s_lapp_none[] = "[conversate.ui]lang switch success arrived but no pending request, ignore";
static const char m_lapp_bad[] = "lang applied with invalid pending index=%d";
static const char s_lapp_bad[] = "[conversate.ui]lang applied with invalid pending index=%d";
static const char m_lapp[] = "conversate lang applied: index=%d key=%s";
static const char s_lapp[] = "[conversate.ui]conversate lang applied: index=%d key=%s";
static const char fn_iapp[] = "conversate_ui_action_interface_applied";
static const char m_iapp_none[] = "interface switch success arrived but no pending request, ignore";
static const char s_iapp_none[] = "[conversate.ui]interface switch success arrived but no pending request, ignore";
static const char m_iapp_bad[] = "interface applied with invalid pending index=%d";
static const char s_iapp_bad[] = "[conversate.ui]interface applied with invalid pending index=%d";
static const char m_iapp[] = "conversate interface applied: transcribe=%d ai_cue=%d";
static const char s_iapp[] = "[conversate.ui]conversate interface applied: transcribe=%d ai_cue=%d";
static const char fn_mcb[] = "conversate_menu_cb";
static const char m_mcb[] = "conversate request lang switch: index=%d key=%s";
static const char s_mcb[] = "[conversate.ui]conversate request lang switch: index=%d key=%s";
static const char fn_icb[] = "conversate_interface_menu_cb";
static const char m_icb[] = "conversate request interface switch: idx=%d transcribe=%d ai_cue=%d";
static const char s_icb[] = "[conversate.ui]conversate request interface switch: idx=%d transcribe=%d ai_cue=%d";
static const char id_translation[] = "ID_CONVERSATE_TRANSLATION";
static const char id_interface[] = "ID_CONVERSATE_INTERFACE";
static const char id_end_session[] = "ID_NAVIGATE_END_SESSION";
static const char id_transcription[] = "ID_CONVERSATE_TRANSCRIPTION";
static const char id_ai_cues[] = "ID_CONVERSATE_AI_CUES";

/* 0x5c71b0 */
static int8_t conversate_lang_find_5c71b0(const char *key)
{
    if (key == NULL || key[0] == '\0')
        return -1;
    for (uint8_t i = 0u; i < g2_conversate_lang_count; i++)
        if (strncmp(g2_conversate_lang_keys[i], key, 8u) == 0)
            return (int8_t)i;
    return -1;
}

/* 0x5c721c: copy at most cap-1 bytes without splitting a UTF-8 sequence, NUL-terminated. */
static void conversate_utf8_copy_5c721c(char *dst, uint32_t cap, const uint8_t *src, uint32_t len)
{
    uint32_t n = len < cap - 1u ? len : cap - 1u;
    while (n != 0u && (src[n] & 0xc0u) == 0x80u)
        n--;
    (void)audio_queue_copy_bytes(dst, src, n);
    dst[n] = '\0';
}

/* 0x5c7252: items are 0x2c bytes {u16 key_len, key[8], u16 label_len, label[32]}; count capped at 20. */
static void conversate_ui_lang_items_load_5c7252(const uint8_t *items, uint32_t count)
{
    if (items == NULL)
        count = 0u;
    g2_conversate_lang_count = (uint16_t)count < CONV_LANG_MAX ? (uint8_t)count : (uint8_t)CONV_LANG_MAX;
    aeabi_memset_43c0e4(g2_conversate_lang_nodes, sizeof g2_conversate_lang_nodes, 0);
    for (uint8_t i = 0u; i < g2_conversate_lang_count; i++) {
        const uint8_t *item = items + (uint32_t)i * 0x2cu;
        conversate_utf8_copy_5c721c(g2_conversate_lang_labels[i], CONV_LANG_LABEL, item + 12,
                                    *(const uint16_t *)(const void *)(item + 10));
        aeabi_memset_43c0e4(g2_conversate_lang_keys[i], CONV_LANG_KEY, 0);
        uint16_t key_len = *(const uint16_t *)(const void *)item;
        (void)audio_queue_copy_bytes(g2_conversate_lang_keys[i], item + 2, key_len >= 8u ? 8u : key_len);
        conv_menu_node_t *node = &g2_conversate_lang_nodes[i];
        node->name = g2_conversate_lang_labels[i];
        node->cb = (uint32_t)(uintptr_t)conversate_menu_cb_5c7c30;
        node->arg = i;
        node->options = &conv_switch_option;
        node->option_count = 1u;
    }
    g2_conversate_menu[0].child_count = g2_conversate_lang_count;
    g2_conversate_lang_cur = conversate_lang_find_5c71b0(g2_conversate_cur_lang_key);
    CM_LOG(3u, fn_load, 862u, 0x0c800000u, m_load, s_load, (uint32_t)g2_conversate_lang_count,
           (int32_t)g2_conversate_lang_cur);
}

/* 0x5c73c0: from the app-open payload (count u16 at +0x92, items at +0x94). */
void conversate_ui_lang_items_from_open_5c73c0(const uint8_t *open)
{
    if (open == NULL)
        conversate_ui_lang_items_load_5c7252(NULL, 0u);
    else
        conversate_ui_lang_items_load_5c7252(open + 0x94, *(const uint16_t *)(const void *)(open + 0x92));
}

/* 0x5c73dc: from a list message (count u16 at +2, items at +4). */
void conversate_ui_lang_items_from_list_5c73dc(const uint8_t *list)
{
    if (list == NULL)
        conversate_ui_lang_items_load_5c7252(NULL, 0u);
    else
        conversate_ui_lang_items_load_5c7252(list + 4, *(const uint16_t *)(const void *)(list + 2));
}

static const char *conv_text(const char *key)
{
    return audio_uart_page_45fffe(key, audio_uart_page_460084(key));
}

/* 0x5c73f6 */
static void conversate_menu_names_5c73f6(void)
{
    g2_conversate_menu[0].name = conv_text(id_translation);
    g2_conversate_menu[1].name = conv_text(id_interface);
    g2_conversate_menu[2].name = conv_text(id_end_session);
    g2_conversate_iface_nodes[0].name = conv_text(id_transcription);
    g2_conversate_iface_nodes[1].name = conv_text(id_ai_cues);
}

/* 0x5c7688 */
static void **conversate_menu_timer_cell_5c7688(uint8_t kind)
{
    if (kind == 0u)
        return &g2_conversate_menu_timers[0];
    if (kind == 1u)
        return &g2_conversate_menu_timers[1];
    return NULL;
}

/* 0x5c76b8 */
static void conversate_menu_timer_stop_5c76b8(uint8_t kind)
{
    void **cell = conversate_menu_timer_cell_5c7688(kind);
    if (cell != NULL && *cell != NULL) {
        lv_timer_delete(*cell);
        *cell = NULL;
    }
}

/* 0x5c76d8 */
static void conversate_menu_timers_stop_5c76d8(void)
{
    conversate_menu_timer_stop_5c76b8(0u);
    conversate_menu_timer_stop_5c76b8(1u);
}

/* 0x5c7584: forget both requests. */
void conversate_ui_menu_reset_5c7584(void)
{
    cm_set_req(CM_LREQ, 0u);
    CM_PEND(CM_LPEND) = -1;
    cm_set_req(CM_IREQ, 0u);
    CM_PEND(CM_IPEND) = -1;
    conversate_menu_timers_stop_5c76d8();
}

/* 0x5c75b8 */
static void conversate_menu_timeout_converge_5c75b8(uint32_t req)
{
    if (req == 0u)
        return;
    if (req == cm_get_req(CM_LREQ)) {
        cm_set_req(CM_LREQ, 0u);
        CM_PEND(CM_LPEND) = -1;
        conversate_menu_timer_stop_5c76b8(0u);
    } else if (req == cm_get_req(CM_IREQ)) {
        cm_set_req(CM_IREQ, 0u);
        CM_PEND(CM_IPEND) = -1;
        conversate_menu_timer_stop_5c76b8(1u);
    } else {
        return;
    }
    CM_LOG(2u, fn_conv, 984u, 0x08400000u, m_conv, s_conv, req);
}

/* 0x5c7644: menu deadline callback. */
static void conversate_menu_deadline_5c7644(uint32_t req) { conversate_menu_timeout_converge_5c75b8(req); }

/* 0x5c764c / 0x5c7664: one-shot timer callbacks (the timer deletes itself). */
static void conversate_lang_timer_cb_5c764c(void *timer)
{
    (void)timer;
    g2_conversate_menu_timers[0] = NULL;
    conversate_menu_timeout_converge_5c75b8(cm_get_req(CM_LREQ));
}
static void conversate_iface_timer_cb_5c7664(void *timer)
{
    (void)timer;
    g2_conversate_menu_timers[1] = NULL;
    conversate_menu_timeout_converge_5c75b8(cm_get_req(CM_IREQ));
}

/* 0x5c76e8 */
static void conversate_menu_timer_start_5c76e8(uint8_t kind)
{
    void **cell = conversate_menu_timer_cell_5c7688(kind);
    void (*cb)(void *) = kind == 0u ? conversate_lang_timer_cb_5c764c : conversate_iface_timer_cb_5c7664;
    if (cell == NULL)
        return;
    conversate_menu_timer_stop_5c76b8(kind);
    *cell = lv_timer_create(cb, 6600u, NULL);
    if (*cell != NULL)
        lv_timer_set_repeat_count(*cell, 1);
}

/* 0x5c7478: publish the menu (with_end_session: 3 rows, else 2 and hidden). */
static void conversate_menu_publish_5c7478(uint8_t with_end_session)
{
    conversate_ui_menu_reset_5c7584();
    conversate_menu_names_5c73f6();
    g2_conversate_iface_nodes[0].switch_on = audio_conversate_machine_context_200e3aec[2] != 0u ? 1u : 0u;
    g2_conversate_iface_nodes[1].switch_on = audio_conversate_machine_context_200e3aec[1] != 0u ? 1u : 0u;
    menu_set_custom_46319e(g2_conversate_menu, with_end_session != 0u ? 3u : 2u, CONV_MENU_OWNER,
                           with_end_session != 0u ? 0u : 1u);
    if (g2_conversate_lang_cur >= 0)
        menu_submenu_set_selected_4688ba(&g2_conversate_menu[0], g2_conversate_lang_cur);
    menu_set_deadline_cb_468a48(conversate_menu_deadline_5c7644);
}

/* 0x5c74f8: display_main_page. */
void conversate_ui_menu_publish_main_5c74f8(void) { conversate_menu_publish_5c7478(1u); }

/* 0x5c7502: menu_page_create; x == 0 clears the custom menu. */
void conversate_ui_menu_publish_page_5c7502(uint8_t x)
{
    if (x == 0u) {
        conversate_ui_menu_reset_5c7584();
        menu_set_custom_46319e(NULL, 0u, CONV_MENU_OWNER, 1u);
    } else {
        conversate_menu_publish_5c7478(0u);
    }
}

/* 0x5c7524: list_view_refresh keeps the interface switches in sync with the data block. */
void conversate_ui_menu_sync_switches_5c7524(void)
{
    uint8_t transcribe = audio_conversate_machine_context_200e3aec[2] != 0u ? 1u : 0u;
    uint8_t ai_cue = audio_conversate_machine_context_200e3aec[1] != 0u ? 1u : 0u;
    if (menu_submenu_get_switch_4689bc(&g2_conversate_menu[1], 0) != transcribe)
        menu_submenu_set_switch_4688ee(&g2_conversate_menu[1], 0, transcribe);
    if (menu_submenu_get_switch_4689bc(&g2_conversate_menu[1], 1) != ai_cue)
        menu_submenu_set_switch_4688ee(&g2_conversate_menu[1], 1, ai_cue);
}

/* 0x5c7744 (FSM) */
int32_t conversate_ui_action_lang_failed_5c7744(uint32_t state, uint32_t arg)
{
    (void)state;
    (void)arg;
    if (cm_get_req(CM_LREQ) == 0u) {
        CM_LOG(2u, fn_lfail, 1058u, 0x08000000u, m_lfail, s_lfail);
        return -1;
    }
    if (display_driver_uled_mode_45a568() == 1u)
        menu_item_report_value_46889a(cm_get_req(CM_LREQ), 0u);
    cm_set_req(CM_LREQ, 0u);
    CM_PEND(CM_LPEND) = -1;
    conversate_menu_timer_stop_5c76b8(0u);
    return 0;
}

/* 0x5c77dc (FSM) */
int32_t conversate_ui_action_interface_failed_5c77dc(uint32_t state, uint32_t arg)
{
    (void)state;
    (void)arg;
    if (cm_get_req(CM_IREQ) == 0u) {
        CM_LOG(2u, fn_ifail, 1078u, 0x08000000u, m_ifail, s_ifail);
        return -1;
    }
    if (display_driver_uled_mode_45a568() == 1u)
        menu_item_report_value_46889a(cm_get_req(CM_IREQ), 0u);
    cm_set_req(CM_IREQ, 0u);
    CM_PEND(CM_IPEND) = -1;
    conversate_menu_timer_stop_5c76b8(1u);
    return 0;
}

/* 0x5c7890 (FSM) */
int32_t conversate_ui_action_lang_applied_5c7890(uint32_t state, uint32_t arg)
{
    (void)state;
    (void)arg;
    if (cm_get_req(CM_LREQ) == 0u) {
        CM_LOG(2u, fn_lapp, 1103u, 0x08000000u, m_lapp_none, s_lapp_none);
        return -1;
    }
    uint32_t req = cm_get_req(CM_LREQ);
    int8_t index = CM_PEND(CM_LPEND);
    if (index < 0 || index >= (int32_t)g2_conversate_lang_count) {
        CM_LOG(2u, fn_lapp, 1110u, 0x08400000u, m_lapp_bad, s_lapp_bad, (int32_t)index);
        if (display_driver_uled_mode_45a568() == 1u)
            menu_item_report_value_46889a(req, 0u);
        cm_set_req(CM_LREQ, 0u);
        CM_PEND(CM_LPEND) = -1;
        conversate_menu_timer_stop_5c76b8(0u);
        return -1;
    }
    if (display_driver_uled_mode_45a568() == 1u)
        menu_item_report_done_46888c(req);
    g2_conversate_lang_cur = index;
    (void)strncpy(g2_conversate_cur_lang_key, g2_conversate_lang_keys[index], 8u);
    g2_conversate_cur_lang_key[8] = '\0';
    menu_submenu_set_selected_4688ba(&g2_conversate_menu[0], index);
    cm_set_req(CM_LREQ, 0u);
    CM_PEND(CM_LPEND) = -1;
    conversate_menu_timer_stop_5c76b8(0u);
    CM_LOG(3u, fn_lapp, 1139u, 0x0c800000u, m_lapp, s_lapp, (int32_t)index, g2_conversate_cur_lang_key);
    return 0;
}

/* 0x5c7a34 (FSM): arg bit0 transcribe, bit1 ai_cue. */
int32_t conversate_ui_action_interface_applied_5c7a34(uint32_t state, uint32_t arg)
{
    if (cm_get_req(CM_IREQ) == 0u) {
        CM_LOG(2u, fn_iapp, 1154u, 0x08000000u, m_iapp_none, s_iapp_none);
        return -1;
    }
    uint8_t transcribe = (uint8_t)(arg & 1u);
    uint8_t ai_cue = (uint8_t)((arg >> 1) & 1u);
    int8_t idx = CM_PEND(CM_IPEND);
    if ((uint8_t)idx >= 2u) {
        CM_LOG(2u, fn_iapp, 1163u, 0x08400000u, m_iapp_bad, s_iapp_bad, (int32_t)idx);
        if (display_driver_uled_mode_45a568() == 1u)
            menu_item_report_value_46889a(cm_get_req(CM_IREQ), 0u);
        cm_set_req(CM_IREQ, 0u);
        CM_PEND(CM_IPEND) = -1;
        conversate_menu_timer_stop_5c76b8(1u);
        return -1;
    }
    uint8_t on = (idx == 0 ? transcribe : ai_cue) != 0u ? 1u : 0u;
    if (display_driver_uled_mode_45a568() == 1u)
        menu_item_report_failed_4688aa(cm_get_req(CM_IREQ), on);
    menu_submenu_set_switch_4688ee(&g2_conversate_menu[1], idx, on);
    int32_t other = idx == 0 ? 1 : 0;
    uint8_t other_on = (other == 0 ? transcribe : ai_cue) != 0u ? 1u : 0u;
    if (menu_submenu_get_switch_4689bc(&g2_conversate_menu[1], other) != other_on)
        menu_submenu_set_switch_4688ee(&g2_conversate_menu[1], other, other_on);
    cm_set_req(CM_IREQ, 0u);
    CM_PEND(CM_IPEND) = -1;
    conversate_menu_timer_stop_5c76b8(1u);
    audio_conversate_machine_context_200e3aec[2] = transcribe;
    audio_conversate_machine_context_200e3aec[1] = ai_cue;
    CM_LOG(3u, fn_iapp, 1199u, 0x0c800000u, m_iapp, s_iapp,
           (uint32_t)audio_conversate_machine_context_200e3aec[2],
           (uint32_t)audio_conversate_machine_context_200e3aec[1]);
    if (state == 3u)
        return 0;
    audio_conversate_apply_config_5b133c();
    return (int32_t)audio_conversate_ui_route_5b3398(state, 0u);
}

/* 0x5c7c30: a language row was selected. menu on_select(arg = node +20, slot). */
static void conversate_menu_cb_5c7c30(int32_t index, void *slot)
{
    (void)slot;
    uint8_t master = display_driver_uled_mode_45a568() == 1u ? 1u : 0u;
    if (index < 0 || index >= (int32_t)g2_conversate_lang_count || index == g2_conversate_lang_cur) {
        menu_mode_set1_462d52();
        return;
    }
    cm_set_req(CM_LREQ, menu_cb_begin_loading_4685ce());
    if (cm_get_req(CM_LREQ) != 0u) {
        CM_PEND(CM_LPEND) = (int8_t)index;
        conversate_menu_timer_start_5c76e8(0u);
    }
    if (master != 0u && cm_get_req(CM_LREQ) != 0u) {
        const char *key = g2_conversate_lang_keys[index];
        (void)APP_PbConversateTxEncodeLangSwitchReq_5c84e0(key, strlen(key));
        CM_LOG(3u, fn_mcb, 1241u, 0x0c800000u, m_mcb, s_mcb, index, key);
    }
}

/* 0x5c7d18: END SESSION row. */
static void conversate_end_session_cb_5c7d18(int32_t index, void *slot)
{
    (void)index;
    (void)slot;
    menu_mode_set2_462d5c();
    if (display_driver_uled_mode_45a568() == 1u) {
        (void)APP_PbConversateTxEncodeEndSessionRequest_5c86fa();
        audio_conversate_report_5b02e4(19u, 0u);
    }
}

/* 0x5c7d34: an interface switch row was toggled. */
static void conversate_interface_menu_cb_5c7d34(int32_t index, void *slot)
{
    (void)slot;
    uint8_t master = display_driver_uled_mode_45a568() == 1u ? 1u : 0u;
    if ((uint32_t)index >= 2u) {
        menu_mode_set1_462d52();
        return;
    }
    uint8_t transcribe = menu_submenu_get_switch_4689bc(&g2_conversate_menu[1], 0);
    uint8_t ai_cue = menu_submenu_get_switch_4689bc(&g2_conversate_menu[1], 1);
    if (index == 0)
        transcribe = transcribe == 0u ? 1u : 0u;
    else
        ai_cue = ai_cue == 0u ? 1u : 0u;
    cm_set_req(CM_IREQ, menu_cb_begin_loading_4685ce());
    if (cm_get_req(CM_IREQ) == 0u)
        return;
    CM_PEND(CM_IPEND) = (int8_t)index;
    conversate_menu_timer_start_5c76e8(1u);
    if (master == 0u)
        return;
    (void)APP_PbConversateTxEncodeInterfaceSwitchReq_5c8620(transcribe != 0u ? 1u : 0u, ai_cue != 0u ? 1u : 0u);
    CM_LOG(3u, fn_icb, 1293u, 0x0cc00000u, m_icb, s_icb, index, (uint32_t)transcribe, (uint32_t)ai_cue);
}

/* ---- 922 end-session actions (stock 0x5c6fd0, 0x5c70f0; FSM events 19/20) ---- */
extern uint32_t UX_GetSystemBLEStatus(void);
extern uint8_t lv_obj_is_valid(const void *object);
extern void lv_obj_clean(void *object);
extern uint8_t audio_conversate_ui_state_20071368;
extern void audio_conversate_ui_deinit_child_5b3d04(void);   /* conversate_timer_mgr_deinit */
extern void audio_terminal_ui_stop_voice_5896b4(void);       /* list_anim_deinit */
extern void audio_conversate_reply_list_clear_5b43d4(void);
extern void audio_conversate_prep_note_reset_5b473a(void);
extern void audio_conversate_transcribe_reset_5b430e(void);  /* conversate_transcribe_data_deinit */
extern void audio_conversate_ui_exit_child_59624e(void);     /* conversate_tag_storage_deinit */
extern int32_t AUDM_appRelease(uint32_t user);
extern void audio_conversate_timer_init_5b3cba(void);        /* conversate_timer_mgr_init */
extern void audio_terminal_list_anim_init_58966c(void);      /* list_anim_init */
extern uint32_t audio_conversate_ui_route_5b58e8(uint32_t, uint32_t); /* stock 0x5ccf84 */

static const char fn_end[] = "conversate_ui_action_end_session";
static const char m_end_ble[] = "end session ignored: BLE disconnected";
static const char s_end_ble[] = "[conversate.ui]end session ignored: BLE disconnected";
static const char m_end[] = "conversate end session -> back to prep-note list";
static const char s_end[] = "[conversate.ui]conversate end session -> back to prep-note list";
static const char session_ended[] = "ID_CONVERSATE_SESSION_ENDED";

/* END_SESSION (states 2/4/5 -> 3): tear the session down and go back to the prep-note list. */
int32_t conversate_ui_action_end_session_5c6fd0(uint32_t state, uint32_t arg)
{
    (void)arg;
    if (UX_GetSystemBLEStatus() == 0u) {
        CM_LOG(2u, fn_end, 682u, 0x08000000u, m_end_ble, s_end_ble);
        return -1;
    }
    CM_LOG(3u, fn_end, 686u, 0x0c000000u, m_end, s_end);
    conversate_ui_menu_reset_5c7584();
    audio_conversate_ui_deinit_child_5b3d04();
    audio_terminal_ui_stop_voice_5896b4();
    if (audio_conversate_ui_app_id_200743a0 != 0u &&
        lv_obj_is_valid((void *)(uintptr_t)audio_conversate_ui_app_id_200743a0) != 0u)
        lv_obj_clean((void *)(uintptr_t)audio_conversate_ui_app_id_200743a0);
    /* Stock clears the whole 0xbc UI ctx, then stores the state at +0. */
    (void)aeabi_memset_43c0e4(audio_conversate_ui_settings_extension_20071369, 0xbbu, 0);
    audio_conversate_ui_state_20071368 = (uint8_t)state;
    audio_conversate_reply_list_clear_5b43d4();
    audio_conversate_prep_note_reset_5b473a();
    audio_conversate_transcribe_reset_5b430e();
    audio_conversate_ui_exit_child_59624e();
    (void)AUDM_appRelease(4u);
    audio_conversate_machine_context_200e3aec[0] = 0u;
    audio_conversate_machine_context_200e3aec[6] = 0u;   /* current language key */
    audio_conversate_machine_context_200e3aec[15] = 1u;
    conversate_ui_lang_items_from_list_5c73dc(NULL);
    audio_conversate_timer_init_5b3cba();
    audio_terminal_list_anim_init_58966c();
    conversate_ui_menu_publish_page_5c7502(0u);
    return (int32_t)audio_conversate_ui_route_5b58e8((uint8_t)state, 0u);
}

/* END_SESSION_EMPTY_LIST (state 3 -> 6): nothing to go back to, show "session ended". */
int32_t conversate_ui_action_end_session_empty_5c70f0(uint32_t state, uint32_t arg)
{
    (void)state;
    (void)arg;
    conversate_ui_menu_reset_5c7584();
    const uint32_t index = audio_uart_page_460084(session_ended);
    const char *const text = audio_uart_page_45fffe(session_ended, index);
    return (int32_t)audio_conversate_ui_message_send_58bfb2(
        (void *)(uintptr_t)audio_conversate_ui_app_id_200743a0, text, 11u, 0u, 5000u);
}
#endif
