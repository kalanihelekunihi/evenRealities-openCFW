/* Main menu navigation, stock D:\01_workspace\s200_ap510b_iar_git\app\gui\menu\menu_page.c.
 * Native 0x461620..0x462ea7 (menu_inject_event, menu_inject_event_absolute,
 * menu_find_item_by_name, menu_jump_to_item_instant and the focus-style refresh);
 * literal pools 0x461b10, 0x461e8c, 0x461fb8, 0x46236c..0x462590, 0x462878..0x4628c0,
 * 0x462a28..0x462a78, 0x462da8..0x462db0 and 0x462e94..0x462ea4.
 *
 * The menu shows five rows of 50 px; selected_index - scroll_offset is the focus
 * position inside the visible window (0..4). Moving past row 2 scrolls the content
 * container instead of the focus, except at the ends of the list. */
#include "menu_page_private.h"

#define MENU_EVENT_UP 0u
#define MENU_EVENT_DOWN 1u
#define MENU_EVENT_SELECT 2u
#define MENU_EVENT_CANCEL 3u

#define MENU_ACTION_NOTIFICATIONS 1u
#define MENU_ACTION_CONVERSATE 2u
#define MENU_ACTION_TELEPROMPT 3u
#define MENU_ACTION_TRANSLATE 4u
#define MENU_ACTION_NAVIGATE 5u
#define MENU_ACTION_EVEN_AI 6u
#define MENU_ACTION_DASHBOARD 7u
#define MENU_ACTION_SILENT_MODE 8u
#define MENU_ACTION_TERMINAL 9u /* 2.3.0.24 */
#define MENU_ACTION_EXT_APP 0xffeu

#define APP_DASHBOARD 1u
#define APP_TRANSLATE 5u
#define APP_TELEPROMPT 6u
#define APP_NAVIGATION 8u
#define APP_CONVERSATE 0xbu
#define APP_TERMINAL 0x30u /* 2.3.0.24 */
#define APP_EVENHUB_MAIN 0xe0u
#define APP_EVENHUB_LOADING 0xffeu
#define APP_MENU_CLOSE_REQ 7u
#define DEVICE_ROLE_MASTER 1u
#define LAUNCH_RECORD_KEY 0x40101u
#define SILENT_MODE_SERVICE 0x10au

extern void *audio_uart_lv_child_get_44dce2(void *obj, int32_t index);
extern uint32_t audio_uart_page_44104c(uint32_t rgb);                             /* lv_color_hex */
extern void audio_uart_page_44129e(void *obj, uint32_t opa, uint32_t selector);    /* bg_opa */
extern void audio_uart_page_4413ce(void *obj, uint32_t opa, uint32_t selector);    /* image_opa */
extern void audio_uart_page_44140e(void *obj, uint32_t color, uint32_t selector);  /* text_color */
extern void audio_uart_display_audio_reset_441488(void *obj, uint32_t opa, uint32_t selector); /* opa */
extern void audio_uart_lv_scroll_to_y_44ea04(void *obj, int32_t y, uint32_t animated);
extern void audio_uart_lv_anim_init_4503d6(void *anim);
extern void *audio_uart_lv_anim_start_450408(void *anim);
extern void audio_uart_lv_anim_values_4506ce(void *anim, int32_t start, int32_t end);
extern int32_t lv_anim_path_ease_in_out(void *anim);
extern uint32_t display_driver_uled_mode_45a568(void);                            /* device role */
extern uint32_t audio_system_alert_command_45a8ee(uint32_t app, const void *payload, uint32_t len,
                                                  uint32_t timeout_ms);           /* start app */
extern const int32_t *page_stack_current_45f6b4(uint32_t stack);                  /* NULL or app id record */
extern void audio_system_alert_close_464c36(uint32_t app, uint32_t payload, uint32_t len,
                                            uint32_t context);
extern uint32_t audio_sync_send_to_both_ext_464f76(uint32_t app, const void *bytes, uint32_t len,
                                                   uint32_t id, uint32_t event);
extern int32_t audio_uart_master_input_event(uint32_t device, uint32_t event, uint32_t value,
                                             uint32_t context);                   /* 0x465748 */
extern uint8_t audio_silent_mode_status_get(void);                               /* 0x46919e */
extern void audio_uart_ring_wear_persist_48eb32(uint32_t key, uint32_t length, const void *payload);
extern uint32_t evenhub_loading_widget_id_492ce6(void);
extern uint32_t evenhub_main_widget_id_4935fe(void);
extern void audio_even_ai_ancc_state_sync_497cf0(uint32_t state, uint32_t delay);
extern void service_even_ai_fn_0049832e(uint32_t event, uint32_t arg);

static const char menu_module_tag[] = "menu.page"; /* ROM 0x78b5b8 */
static const char menu_source_file[] =
    G2_STOCK_ROOT "\\app\\gui\\menu\\menu_page.c"; /* ROM 0x70ca64 */
static const char inject_fn[] = "menu_inject_event"; /* ROM 0x781264 */
static const char absolute_fn[] = "menu_inject_event_absolute"; /* ROM 0x76e0f8 */
static const char find_fn[] = "menu_find_item_by_name"; /* ROM 0x7796f4 */
static const char jump_fn[] = "menu_jump_to_item_instant"; /* ROM 0x76e114 */

static const char not_init[] = "Menu page not initialized"; /* ROM 0x76e0a4 */
static const char not_init_s[] = "[menu.page]Menu page not initialized"; /* ROM 0x74b324 */
static const char busy[] = "Animation in progress, ignoring input"; /* ROM 0x74b34c */
static const char busy_s[] = "[menu.page]Animation in progress, ignoring input"; /* ROM 0x72abe4 */
static const char up_msg[] = "MENU_EVENT_UP: current index=%d, focus_pos=%d, scroll_offset=%d"; /* ROM 0x70cb24 */
static const char up_msg_s[] =
    "[menu.page]MENU_EVENT_UP: current index=%d, focus_pos=%d, scroll_offset=%d"; /* ROM 0x6f4488 */
static const char focus_msg[] = "  -> Move focus only: new index=%d"; /* ROM 0x756a2c */
static const char focus_msg_s[] = "[menu.page]  -> Move focus only: new index=%d"; /* ROM 0x735624 */
static const char scroll_msg[] =
    "  -> Scroll content: new index=%d, scroll_offset=%d, target_scroll=%d"; /* ROM 0x6fb5c4 */
static const char scroll_msg_s[] =
    "[menu.page]  -> Scroll content: new index=%d, scroll_offset=%d, target_scroll=%d"; /* ROM 0x6e8b30 */
static const char top_msg[] = "  -> At top, move focus: new index=%d"; /* ROM 0x74b374 */
static const char top_msg_s[] = "[menu.page]  -> At top, move focus: new index=%d"; /* ROM 0x72ac18 */
#if !G2_FW_AT_LEAST(2, 2, 9, 22) /* 922 wraps instead of the rubber band */
static const char first_msg[] = "MENU_EVENT_UP: At first item, trigger rubber band"; /* ROM 0x72ac4c */
static const char first_msg_s[] =
    "[menu.page]MENU_EVENT_UP: At first item, trigger rubber band"; /* ROM 0x70cb64 */
#endif
static const char down_msg[] =
    "MENU_EVENT_DOWN: current index=%d, focus_pos=%d, scroll_offset=%d"; /* ROM 0x703b10 */
static const char down_msg_s[] =
    "[menu.page]MENU_EVENT_DOWN: current index=%d, focus_pos=%d, scroll_offset=%d"; /* ROM 0x6ee4b8 */
static const char bottom_msg[] = "  -> At bottom, move focus: new index=%d"; /* ROM 0x740080 */
static const char bottom_msg_s[] = "[menu.page]  -> At bottom, move focus: new index=%d"; /* ROM 0x72ac80 */
#if !G2_FW_AT_LEAST(2, 2, 9, 22) /* 922 wraps instead of the rubber band */
static const char last_msg[] = "MENU_EVENT_DOWN: At last item, trigger rubber band"; /* ROM 0x72acb4 */
static const char last_msg_s[] =
    "[menu.page]MENU_EVENT_DOWN: At last item, trigger rubber band"; /* ROM 0x70cba4 */
#endif
static const char selected_msg[] = "Menu item selected: %s (ID: %d)"; /* ROM 0x762310 */
static const char selected_msg_s[] = "[menu.page]Menu item selected: %s (ID: %d)"; /* ROM 0x7400ac */
static const char ext_msg[] = "EXT_APP_ID_ACTION_ID: %d"; /* ROM 0x76e0c0 */
static const char ext_msg_s[] = "[menu.page]EXT_APP_ID_ACTION_ID: %d"; /* ROM 0x756a50 */
static const char hub_loading_msg[] = "Evenhub loading page is already running"; /* ROM 0x74b39c */
static const char hub_loading_msg_s[] =
    "[menu.page]Evenhub loading page is already running"; /* ROM 0x72ace8 */
static const char hub_loading_same[] =
    "Evenhub loading page is already running, startup widget id is %d"; /* ROM 0x703b54 */
static const char hub_loading_same_s[] =
    "[menu.page]Evenhub loading page is already running, startup widget id is %d"; /* ROM 0x6f44d4 */
static const char hub_loading_restart[] =
    "Evenhub loading page is not running, startup widget id is %d, ext_app_id is %d.restart evenhub loading page"; /* ROM 0x6d7ab0 */
static const char hub_loading_restart_s[] =
    "[menu.page]Evenhub loading page is not running, startup widget id is %d, ext_app_id is %d.restart evenhub loading page"; /* ROM 0x6d6560 */
static const char hub_main_msg[] = "Evenhub main page is already running"; /* ROM 0x74b3c4 */
static const char hub_main_msg_s[] = "[menu.page]Evenhub main page is already running"; /* ROM 0x735654 */
static const char hub_main_same[] =
    "Evenhub main page is already running, startup widget id is %d"; /* ROM 0x70cbe4 */
static const char hub_main_same_s[] =
    "[menu.page]Evenhub main page is already running, startup widget id is %d"; /* ROM 0x6f4520 */
static const char hub_main_restart[] =
    "Evenhub main page is not running, startup widget id is %d, ext_app_id is %d"; /* ROM 0x6f456c */
static const char hub_main_restart_s[] =
    "[menu.page]Evenhub main page is not running, startup widget id is %d, ext_app_id is %d"; /* ROM 0x6e4278 */
static const char conversate_running[] = "Conversate is already running"; /* ROM 0x762330 */
static const char conversate_running_s[] = "[menu.page]Conversate is already running"; /* ROM 0x7400d8 */
static const char teleprompt_running[] = "Teleprompt is already running"; /* ROM 0x762350 */
static const char teleprompt_running_s[] = "[menu.page]Teleprompt is already running"; /* ROM 0x740104 */
static const char translate_running[] = "Translate is already running"; /* ROM 0x762370 */
static const char translate_running_s[] = "[menu.page]Translate is already running"; /* ROM 0x74b3ec */
static const char navigation_running[] = "NAVIGATION is already running"; /* ROM 0x762390 */
static const char navigation_running_s[] = "[menu.page]NAVIGATION is already running"; /* ROM 0x740130 */
static const char dashboard_running[] = "Dashboard is already running"; /* ROM 0x7623b0 */
static const char dashboard_running_s[] = "[menu.page]Dashboard is already running"; /* ROM 0x74b414 */
#if G2_FW_AT_LEAST(2, 3, 0, 24)
static const char terminal_running[] = "Terminal is already running"; /* 2.3.0.24 ROM 0x7a3c0c */
static const char terminal_running_s[] = "[menu.page]Terminal is already running"; /* 2.3.0.24 ROM 0x77e5d4 */
#endif
static const char cancel_msg[] = "Menu cancel event"; /* ROM 0x781278 */
static const char cancel_msg_s[] = "[menu.page]Menu cancel event"; /* ROM 0x7623d0 */
static const char unknown_msg[] = "unknown menu event code: %d"; /* ROM 0x76e0dc */
static const char unknown_msg_s[] = "[menu.page]unknown menu event code: %d"; /* ROM 0x74b43c */
static const char abs_busy[] = "Animation in progress, ignoring absolute positioning input"; /* ROM 0x71645c */
static const char abs_busy_s[] =
    "[menu.page]Animation in progress, ignoring absolute positioning input"; /* ROM 0x6fb60c */
static const char abs_invalid[] = "Invalid target index: %d (valid range: 0-%d)"; /* ROM 0x735684 */
static const char abs_invalid_s[] =
    "[menu.page]Invalid target index: %d (valid range: 0-%d)"; /* ROM 0x720398 */
static const char abs_same[] = "Already at target index %d (%s)"; /* ROM 0x7623f0 */
static const char abs_same_s[] = "[menu.page]Already at target index %d (%s)"; /* ROM 0x74015c */
static const char abs_jump[] =
    "menu_inject_event_absolute: jump from %d (%s) to %d (%s), scroll_offset=%d, scroll=%d"; /* ROM 0x6e42d0 */
static const char abs_jump_s[] =
    "[menu.page]menu_inject_event_absolute: jump from %d (%s) to %d (%s), scroll_offset=%d, scroll=%d"; /* ROM 0x6db164 */
static const char find_null[] = "menu_find_item_by_name: item_name is NULL"; /* ROM 0x740188 */
static const char find_null_s[] = "[menu.page]menu_find_item_by_name: item_name is NULL"; /* ROM 0x7203d0 */
static const char find_hit[] = "Found item '%s' with action_id=%d at index=%d"; /* ROM 0x7356b4 */
static const char find_hit_s[] = "[menu.page]Found item '%s' with action_id=%d at index=%d"; /* ROM 0x716498 */
static const char find_miss[] = "Item not found: '%s'"; /* ROM 0x77970c */
static const char find_miss_s[] = "[menu.page]Item not found: '%s'"; /* ROM 0x762410 */
static const char jump_invalid[] = "Invalid index: %d"; /* ROM 0x78128c */
static const char jump_invalid_s[] = "[menu.page]Invalid index: %d"; /* ROM 0x762430 */
static const char jump_same[] = "Already at target item: %s (index=%d)"; /* ROM 0x74b464 */
static const char jump_same_s[] = "[menu.page]Already at target item: %s (index=%d)"; /* ROM 0x72ad1c */
static const char jump_msg[] =
    "menu_jump_to_item_instant: jump from %d (%s) to %d (%s,), scroll_offset=%d, scroll=%d"; /* ROM 0x6e4328 */
static const char jump_msg_s[] =
    "[menu.page]menu_jump_to_item_instant: jump from %d (%s) to %d (%s,), scroll_offset=%d, scroll=%d"; /* ROM 0x6db1c8 */
static const char jump_done[] = "Jump complete: now at %s (index=%d)"; /* ROM 0x756a74 */
static const char jump_done_s[] = "[menu.page]Jump complete: now at %s (index=%d)"; /* ROM 0x7356e4 */

/* Launch records copied from ROM 0x78dcc4..0x78dd18 (two words each). */
#define LAUNCH_SOURCE_MENU 1u
#define LAUNCH_CONVERSATE 1u
#define LAUNCH_TELEPROMPT 3u
#define LAUNCH_TRANSLATE 2u
#define LAUNCH_NAVIGATION 4u
#define LAUNCH_TERMINAL 5u /* 2.3.0.24 ROM 0x7c6894 {5, 1} */

static void menu_scroll_window_for(int32_t index)
{
    if (index < 2) {
        g2_menu_scroll_offset = 0;
    } else if (index < g2_menu_item_count - 2) {
        g2_menu_scroll_offset = index - 2;
    } else {
        g2_menu_scroll_offset = g2_menu_item_count - G2_MENU_VISIBLE_ROWS;
        if (g2_menu_scroll_offset < 0)
            g2_menu_scroll_offset = 0;
    }
}

/* Focus-only move: restyle rows and animate the focus frame. */
static void menu_move_focus(void)
{
    menu_item_styles_hook_462db4();
    menu_update_item_styles_462db6();
    menu_focus_change_anim_start_4612f8();
}

static void menu_scroll_content(int32_t target)
{
    menu_item_styles_hook_462db4();
    menu_update_item_styles_462db6();
    menu_scroll_anim_start_460fc6(g2_menu_list_obj, target, 200);
}

/* Starts a built-in app unless it is already the top page. */
/* 2.2.9.22 passes 17 instead of 3 as the second argument of the menu-close input event. */
/* 2.2.10.10 menu_inject_event 0x464f1c: body unchanged, every menu_page.c log line in it -1. */
#define MENU_CLOSE_ARG G2_FW_SINCE(2, 2, 9, 22, 17u, 3u)

static void menu_launch_app(uint32_t app, uint32_t record_app, uint32_t line,
                            const char *running, const char *running_s)
{
    const int32_t *top = page_stack_current_45f6b4(audio_uart_display_audio_handle);
    if (top == NULL) {
        (void)audio_system_alert_command_45a8ee(app, NULL, 0u, 500u);
        g2_menu_launch_record_t record = { record_app, LAUNCH_SOURCE_MENU };
        audio_uart_ring_wear_persist_48eb32(LAUNCH_RECORD_KEY, 2u, &record);
    } else if ((uint32_t)*top == app) {
        MENU_LOG(3u, inject_fn, line, 0xc000000u, running, running_s);
    } else {
        (void)audio_system_alert_command_45a8ee(app, NULL, 0u, 500u);
        g2_menu_launch_record_t record = { record_app, LAUNCH_SOURCE_MENU };
        audio_uart_ring_wear_persist_48eb32(LAUNCH_RECORD_KEY, 2u, &record);
    }
}

static void menu_launch_ext_app(const g2_menu_page_item_t *item)
{
    const uint32_t app_id = (uint32_t)item->app_id;
    uint8_t payload[64];

    MENU_LOG(3u, inject_fn, G2_FW_SINCE(2, 3, 2, 14, 1504u, G2_FW_SINCE(2, 3, 0, 24, 1487u, G2_FW_SINCE(2, 2, 10, 10, 1478u, G2_FW_SINCE(2, 2, 9, 22, 1479u, 0x36fu)))), 0xc400000u, ext_msg, ext_msg_s, item->app_id);
    /* Stock clears the payload twice (initialiser plus memset). */
    audio_uart_buffer_zero(payload, sizeof payload, 0u);
    audio_uart_buffer_zero(payload, sizeof payload, 0u);
    payload[0] = 0u;
    payload[1] = (uint8_t)app_id;
    payload[2] = (uint8_t)(app_id >> 8);
    payload[3] = (uint8_t)(app_id >> 16);
    payload[4] = (uint8_t)(app_id >> 24);
    (void)audio_queue_copy_bytes(&payload[5], item->text, g2_log_module_length(item->text));

    if (display_driver_uled_mode_45a568() != DEVICE_ROLE_MASTER)
        return;
    (void)audio_uart_master_input_event(APP_MENU_CLOSE_REQ, MENU_CLOSE_ARG, 0u, 0u);
    const int32_t *top = page_stack_current_45f6b4(audio_uart_display_audio_handle);
    if (top == NULL) {
        (void)audio_system_alert_command_45a8ee(APP_EVENHUB_LOADING, payload, sizeof payload, 500u);
    } else if ((uint32_t)*top == APP_EVENHUB_LOADING) {
        MENU_LOG(4u, inject_fn, G2_FW_SINCE(2, 3, 2, 14, 1522u, G2_FW_SINCE(2, 3, 0, 24, 1505u, G2_FW_SINCE(2, 2, 10, 10, 1496u, G2_FW_SINCE(2, 2, 9, 22, 1497u, 0x381u)))), 0x10000000u, hub_loading_msg, hub_loading_msg_s);
        const uint32_t widget = evenhub_loading_widget_id_492ce6();
        if (widget == app_id) {
            MENU_LOG(3u, inject_fn, G2_FW_SINCE(2, 3, 2, 14, 1525u, G2_FW_SINCE(2, 3, 0, 24, 1508u, G2_FW_SINCE(2, 2, 10, 10, 1499u, G2_FW_SINCE(2, 2, 9, 22, 1500u, 0x384u)))), 0xc400000u, hub_loading_same, hub_loading_same_s, widget);
        } else {
            MENU_LOG(3u, inject_fn, G2_FW_SINCE(2, 3, 2, 14, 1527u, G2_FW_SINCE(2, 3, 0, 24, 1510u, G2_FW_SINCE(2, 2, 10, 10, 1501u, G2_FW_SINCE(2, 2, 9, 22, 1502u, 0x386u)))), 0xc800000u, hub_loading_restart, hub_loading_restart_s,
                     widget, app_id);
            audio_system_alert_close_464c36(APP_EVENHUB_LOADING, 0u, 0u, 0u);
            (void)audio_system_alert_command_45a8ee(APP_EVENHUB_LOADING, payload, sizeof payload, 500u);
            g2_menu_launch_record_t record = { app_id, LAUNCH_SOURCE_MENU };
            audio_uart_ring_wear_persist_48eb32(LAUNCH_RECORD_KEY, 2u, &record);
        }
    } else if ((uint32_t)*top == APP_EVENHUB_MAIN) {
        MENU_LOG(4u, inject_fn, G2_FW_SINCE(2, 3, 2, 14, 1533u, G2_FW_SINCE(2, 3, 0, 24, 1516u, G2_FW_SINCE(2, 2, 10, 10, 1507u, G2_FW_SINCE(2, 2, 9, 22, 1508u, 0x38cu)))), 0x10000000u, hub_main_msg, hub_main_msg_s);
        const uint32_t widget = evenhub_main_widget_id_4935fe();
        if (widget == app_id) {
            MENU_LOG(3u, inject_fn, G2_FW_SINCE(2, 3, 2, 14, 1536u, G2_FW_SINCE(2, 3, 0, 24, 1519u, G2_FW_SINCE(2, 2, 10, 10, 1510u, G2_FW_SINCE(2, 2, 9, 22, 1511u, 0x38fu)))), 0xc400000u, hub_main_same, hub_main_same_s, widget);
        } else {
            MENU_LOG(3u, inject_fn, G2_FW_SINCE(2, 3, 2, 14, 1538u, G2_FW_SINCE(2, 3, 0, 24, 1521u, G2_FW_SINCE(2, 2, 10, 10, 1512u, G2_FW_SINCE(2, 2, 9, 22, 1513u, 0x391u)))), 0xc800000u, hub_main_restart, hub_main_restart_s,
                     widget, app_id);
            audio_system_alert_close_464c36(APP_EVENHUB_MAIN, 0u, 0u, 0u);
            (void)audio_system_alert_command_45a8ee(APP_EVENHUB_LOADING, payload, sizeof payload, 500u);
            g2_menu_launch_record_t record = { app_id, LAUNCH_SOURCE_MENU };
            audio_uart_ring_wear_persist_48eb32(LAUNCH_RECORD_KEY, 2u, &record);
        }
    } else {
        (void)audio_system_alert_command_45a8ee(APP_EVENHUB_LOADING, payload, sizeof payload, 500u);
        g2_menu_launch_record_t record = { app_id, LAUNCH_SOURCE_MENU };
        audio_uart_ring_wear_persist_48eb32(LAUNCH_RECORD_KEY, 2u, &record);
    }
}

#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* ---- 2.2.9.22 custom-menu select actions (menu_inject_event 0x4655fa..0x465934) ---- */
#define MENU_ACTION_CUSTOM 0xff0u      /* custom node: open children or run on_select */
#define MENU_ACTION_BACK 0xff1u        /* leave the sub-menu */
#define MENU_ACTION_DISPLAY_OFF 0xff2u /* pending exit 1 */
#define MENU_ACTION_CLOSE_APP 0xff3u   /* pending exit 2 */
#define MENU_ACTION_BRIGHTNESS 0xff4u  /* pending exit 3 */

typedef struct {
    const void *node; /* +0 */
    int8_t sel[3];    /* +4..+6 */
    uint8_t loading;  /* +7 */
} g2_menu_sub_state_head_922_t; /* prefix of g2_menu_sub_state_922_t (menu_page.c) */
typedef void (*g2_menu_on_select_922_t)(uint32_t arg, void *slot);

extern uint32_t g2_menu_sub_state_aux_922;   /* RAM 0x200769f8: open node */
extern uint32_t g2_menu_view_mode_922;       /* RAM 0x20076a04 (also declared below) */
extern volatile uint8_t g2_menu_mode_922;    /* RAM 0x2007738e: nav intent */
extern uint8_t g2_menu_pending_exit_922;     /* RAM 0x2007738f */
extern uint8_t menu_node_is_switch_group_462d66(const void *node);
extern g2_menu_sub_state_head_922_t *menu_sub_state_get_462dd2(const void *node, uint8_t create);
extern void menu_enter_submenu_468094(int32_t index);
extern void menu_consume_nav_intent_4681f8(void);
extern void menu_leave_submenu_468cc0(void);

static const char cm_enter[] = "CUSTOM_MENU: enter submenu, parent_idx=%d, child_count=%d"; /* 922 ROM 0x737e14 */
static const char cm_enter_s[] =
    "[menu.page]CUSTOM_MENU: enter submenu, parent_idx=%d, child_count=%d"; /* 922 ROM 0x719b2c */
static const char cm_checked[] = "CUSTOM_MENU: item already checked, ignore single click"; /* 922 ROM 0x74349c */
static const char cm_checked_s[] =
    "[menu.page]CUSTOM_MENU: item already checked, ignore single click"; /* 922 ROM 0x723178 */
static const char cm_leaf[] = "CUSTOM_MENU: leaf select '%s'"; /* 922 ROM 0x78a168 */
static const char cm_leaf_s[] = "[menu.page]CUSTOM_MENU: leaf select '%s'"; /* 922 ROM 0x765e00 */
static const char cm_none[] = "CUSTOM_MENU: item '%s' has neither children nor on_select"; /* 922 ROM 0x737e50 */
static const char cm_none_s[] =
    "[menu.page]CUSTOM_MENU: item '%s' has neither children nor on_select"; /* 922 ROM 0x719b74 */
static const char cm_back[] = "MENU_BACK: return to top level"; /* 922 ROM 0x78a188 */
static const char cm_back_s[] = "[menu.page]MENU_BACK: return to top level"; /* 922 ROM 0x765e2c */
static const char cm_off[] = "MENU: Display off selected"; /* 922 ROM 0x7967d4 */
static const char cm_off_s[] = "[menu.page]MENU: Display off selected"; /* 922 ROM 0x7721f0 */
static const char cm_bright[] = "MENU: Brightness selected, open standalone app"; /* 922 ROM 0x75a5d8 */
static const char cm_bright_s[] = "[menu.page]MENU: Brightness selected, open standalone app"; /* 922 ROM 0x737e8c */
static const char cm_close[] = "MENU: Close app selected"; /* 922 ROM 0x7967f0 */
static const char cm_close_s[] = "[menu.page]MENU: Close app selected"; /* 922 ROM 0x77e14c */

static void menu_select_custom_922(const g2_menu_page_item_t *item)
{
    if (item->children != NULL && item->child_count != 0u) {
        MENU_LOG(3u, inject_fn, G2_FW_SINCE(2, 3, 2, 14, 1558u, G2_FW_SINCE(2, 3, 0, 24, 1541u, G2_FW_SINCE(2, 2, 10, 10, 1532u, 1533u))), 0xc800000u, cm_enter, cm_enter_s, g2_menu_current_index,
                 item->child_count);
        menu_enter_submenu_468094(g2_menu_current_index);
        return;
    }
    if (item->node_word16 == 0u) {
        MENU_LOG(2u, inject_fn, G2_FW_SINCE(2, 3, 2, 14, 1587u, G2_FW_SINCE(2, 3, 0, 24, 1565u, G2_FW_SINCE(2, 2, 10, 10, 1556u, 1557u))), 0x8400000u, cm_none, cm_none_s, item->text);
        return;
    }
    if (g2_menu_view_mode_922 == 1u) {
        const void *open = (const void *)(uintptr_t)g2_menu_sub_state_aux_922;
        if (menu_node_is_switch_group_462d66(open) == 0u) {
            const g2_menu_sub_state_head_922_t *st = menu_sub_state_get_462dd2(open, 0u);
            /* A single-choice row that is already the selected (and not loading) one. */
            if (st != NULL && st->loading == 0u && st->sel[0] == (int8_t)(g2_menu_current_index - 1)) {
                MENU_LOG(3u, inject_fn, G2_FW_SINCE(2, 3, 2, 14, 1570u, G2_FW_SINCE(2, 3, 0, 24, 1553u, G2_FW_SINCE(2, 2, 10, 10, 1544u, 1545u))), 0xc000000u, cm_checked, cm_checked_s);
                return;
            }
        }
    }
    MENU_LOG(3u, inject_fn, G2_FW_SINCE(2, 3, 2, 14, 1575u, G2_FW_SINCE(2, 3, 0, 24, 1558u, G2_FW_SINCE(2, 2, 10, 10, 1549u, 1550u))), 0xc400000u, cm_leaf, cm_leaf_s, item->text);
    g2_menu_mode_922 = 0u;
    ((g2_menu_on_select_922_t)(uintptr_t)item->node_word16)(item->node_word20,
                                                           g2_menu_row_slot_objs_922[g2_menu_current_index]);
    menu_consume_nav_intent_4681f8();
}

/* Display off / close app / brightness: remember the exit action and let the master close the menu. */
static void menu_select_exit_action_922(uint8_t action)
{
    g2_menu_pending_exit_922 = action;
    if (display_driver_uled_mode_45a568() == DEVICE_ROLE_MASTER)
        audio_system_alert_close_464c36(3u /* menu page */, 0u, 0u, 0u);
}
#endif

static void menu_select_current(void)
{
    MENU_LOG(4u, inject_fn, G2_FW_SINCE(2, 3, 2, 14, 1486u, G2_FW_SINCE(2, 3, 0, 24, 1469u, G2_FW_SINCE(2, 2, 10, 10, 1460u, G2_FW_SINCE(2, 2, 9, 22, 1461u, 0x35du)))), 0x10800000u, selected_msg, selected_msg_s,
             MENU_ITEM_TR(g2_menu_current_index), g2_menu_display_items[g2_menu_current_index].text_res);

    /* Press feedback: scale the row 320 -> 360 (256 = 100 %) and back, 150 ms each way. */
    void *row = g2_menu_item_objs[g2_menu_current_index];
    g2_lv_anim_t anim;
    audio_uart_lv_anim_init_4503d6(&anim);
    anim.var = row;
    anim.exec_cb = (void *)menu_obj_set_style_transform_scale_46015a;
    audio_uart_lv_anim_values_4506ce(&anim, 0x140, 0x168);
    anim.duration = 150;
    anim.path_cb = (void *)lv_anim_path_ease_in_out;
    anim.playback_duration = 150u;
    (void)audio_uart_lv_anim_start_450408(&anim);

    const g2_menu_page_item_t *item = &g2_menu_display_items[g2_menu_current_index];
    switch (item->text_res) {
    case MENU_ACTION_NOTIFICATIONS:
        if (display_driver_uled_mode_45a568() == DEVICE_ROLE_MASTER) {
            (void)audio_uart_master_input_event(APP_MENU_CLOSE_REQ, MENU_CLOSE_ARG, 0u, 0u);
            audio_even_ai_ancc_state_sync_497cf0(2u, 500u);
        }
        break;
    case MENU_ACTION_CONVERSATE:
        if (display_driver_uled_mode_45a568() == DEVICE_ROLE_MASTER) {
            (void)audio_uart_master_input_event(APP_MENU_CLOSE_REQ, MENU_CLOSE_ARG, 0u, 0u);
            menu_launch_app(APP_CONVERSATE, LAUNCH_CONVERSATE, G2_FW_SINCE(2, 3, 2, 14, 1643u, G2_FW_SINCE(2, 3, 0, 24, 1618u, G2_FW_SINCE(2, 2, 10, 10, 1609u, G2_FW_SINCE(2, 2, 9, 22, 1610u, 0x3aau)))), conversate_running,
                            conversate_running_s);
        }
        break;
    case MENU_ACTION_TELEPROMPT:
        if (display_driver_uled_mode_45a568() == DEVICE_ROLE_MASTER) {
            (void)audio_uart_master_input_event(APP_MENU_CLOSE_REQ, MENU_CLOSE_ARG, 0u, 0u);
            menu_launch_app(APP_TELEPROMPT, LAUNCH_TELEPROMPT, G2_FW_SINCE(2, 3, 2, 14, 1664u, G2_FW_SINCE(2, 3, 0, 24, 1639u, G2_FW_SINCE(2, 2, 10, 10, 1630u, G2_FW_SINCE(2, 2, 9, 22, 1631u, 0x3bfu)))), teleprompt_running,
                            teleprompt_running_s);
        }
        break;
    case MENU_ACTION_TRANSLATE:
        if (display_driver_uled_mode_45a568() == DEVICE_ROLE_MASTER) {
            (void)audio_uart_master_input_event(APP_MENU_CLOSE_REQ, MENU_CLOSE_ARG, 0u, 0u);
            menu_launch_app(APP_TRANSLATE, LAUNCH_TRANSLATE, G2_FW_SINCE(2, 3, 2, 14, 1684u, G2_FW_SINCE(2, 3, 0, 24, 1659u, G2_FW_SINCE(2, 2, 10, 10, 1650u, G2_FW_SINCE(2, 2, 9, 22, 1651u, 0x3d3u)))), translate_running,
                            translate_running_s);
        }
        break;
    case MENU_ACTION_NAVIGATE:
        if (display_driver_uled_mode_45a568() == DEVICE_ROLE_MASTER) {
            (void)audio_uart_master_input_event(APP_MENU_CLOSE_REQ, MENU_CLOSE_ARG, 0u, 0u);
            menu_launch_app(APP_NAVIGATION, LAUNCH_NAVIGATION, G2_FW_SINCE(2, 3, 2, 14, 1705u, G2_FW_SINCE(2, 3, 0, 24, 1680u, G2_FW_SINCE(2, 2, 10, 10, 1671u, G2_FW_SINCE(2, 2, 9, 22, 1672u, 0x3e8u)))), navigation_running,
                            navigation_running_s);
        }
        break;
    case MENU_ACTION_EVEN_AI:
        if (display_driver_uled_mode_45a568() == DEVICE_ROLE_MASTER) {
            (void)audio_uart_master_input_event(APP_MENU_CLOSE_REQ, MENU_CLOSE_ARG, 0u, 0u);
            service_even_ai_fn_0049832e(1u, 500u);
        }
        break;
    case MENU_ACTION_DASHBOARD:
        if (display_driver_uled_mode_45a568() == DEVICE_ROLE_MASTER) {
            (void)audio_uart_master_input_event(APP_MENU_CLOSE_REQ, MENU_CLOSE_ARG, 0u, 0u);
            const int32_t *top = page_stack_current_45f6b4(audio_uart_display_audio_handle);
            if (top == NULL) {
                (void)audio_system_alert_command_45a8ee(APP_DASHBOARD, NULL, 0u, 500u);
            } else if ((uint32_t)*top == APP_DASHBOARD) {
                MENU_LOG(3u, inject_fn, G2_FW_SINCE(2, 3, 2, 14, 1747u, G2_FW_SINCE(2, 3, 0, 24, 1720u, G2_FW_SINCE(2, 2, 10, 10, 1711u, G2_FW_SINCE(2, 2, 9, 22, 1712u, 0x410u)))), 0xc000000u, dashboard_running, dashboard_running_s);
            } else {
                (void)audio_system_alert_command_45a8ee(APP_DASHBOARD, NULL, 0u, 500u);
            }
        }
        break;
    case MENU_ACTION_SILENT_MODE:
        if (display_driver_uled_mode_45a568() == DEVICE_ROLE_MASTER) {
            (void)audio_uart_master_input_event(APP_MENU_CLOSE_REQ, MENU_CLOSE_ARG, 0u, 0u);
            uint8_t enable = audio_silent_mode_status_get() == 0u ? 1u : 0u; /* toggle */
            (void)audio_sync_send_to_both_ext_464f76(SILENT_MODE_SERVICE, &enable, 1u, 0u, 4u);
        }
        break;
#if G2_FW_AT_LEAST(2, 3, 0, 24)
    case MENU_ACTION_TERMINAL:
        /* 2.3.0.24 0x461880: record the launch first, then start the terminal unless it is on top. */
        if (display_driver_uled_mode_45a568() == DEVICE_ROLE_MASTER) {
            (void)audio_uart_master_input_event(APP_MENU_CLOSE_REQ, MENU_CLOSE_ARG, 0u, 0u);
            const int32_t *top = page_stack_current_45f6b4(audio_uart_display_audio_handle);
            if (top == NULL || (uint32_t)*top != APP_TERMINAL) {
                g2_menu_launch_record_t record = { LAUNCH_TERMINAL, LAUNCH_SOURCE_MENU };
                audio_uart_ring_wear_persist_48eb32(LAUNCH_RECORD_KEY, 2u, &record);
                (void)audio_system_alert_command_45a8ee(APP_TERMINAL, NULL, 0u, 500u);
            } else {
                MENU_LOG(3u, inject_fn, G2_FW_SINCE(2, 3, 2, 14, 1784u, 1757u), 0xc000000u, terminal_running, terminal_running_s);
            }
        }
        break;
#endif
    case MENU_ACTION_EXT_APP:
        menu_launch_ext_app(item);
        break;
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    case MENU_ACTION_CUSTOM:
        menu_select_custom_922(item);
        break;
    case MENU_ACTION_BACK:
        MENU_LOG(3u, inject_fn, G2_FW_SINCE(2, 3, 2, 14, 1593u, G2_FW_SINCE(2, 3, 0, 24, 1571u, G2_FW_SINCE(2, 2, 10, 10, 1562u, 1563u))), 0xc000000u, cm_back, cm_back_s);
        menu_leave_submenu_468cc0();
        break;
    case MENU_ACTION_DISPLAY_OFF:
        MENU_LOG(3u, inject_fn, G2_FW_SINCE(2, 3, 2, 14, 1601u, G2_FW_SINCE(2, 3, 0, 24, 1579u, G2_FW_SINCE(2, 2, 10, 10, 1570u, 1571u))), 0xc000000u, cm_off, cm_off_s);
        menu_select_exit_action_922(1u);
        break;
    case MENU_ACTION_CLOSE_APP:
        MENU_LOG(3u, inject_fn, G2_FW_SINCE(2, 3, 2, 14, 1624u, G2_FW_SINCE(2, 3, 0, 24, 1600u, G2_FW_SINCE(2, 2, 10, 10, 1591u, 1592u))), 0xc000000u, cm_close, cm_close_s);
        menu_select_exit_action_922(2u);
        break;
    case MENU_ACTION_BRIGHTNESS:
        MENU_LOG(3u, inject_fn, G2_FW_SINCE(2, 3, 2, 14, 1613u, G2_FW_SINCE(2, 3, 0, 24, 1590u, G2_FW_SINCE(2, 2, 10, 10, 1581u, 1582u))), 0xc000000u, cm_bright, cm_bright_s);
        menu_select_exit_action_922(3u);
        break;
#endif
    default:
        break;
    }
}

#if G2_FW_AT_LEAST(2, 2, 9, 22)
extern uint8_t g2_menu_view_flag_922;      /* RAM 0x20077391 */
extern uint32_t g2_menu_view_mode_922;     /* RAM 0x20076a04 */
extern uint32_t g2_menu_custom_pending_922; /* RAM 0x20076a00: return row */
void menu_scroll_to_opposite_end_4649d0(uint8_t to_last);
static const char wrap_last_msg[] = "MENU_EVENT_UP: at first item, wrap to last"; /* 922 ROM 0x765d7c */
static const char wrap_last_msg_s[] =
    "[menu.page]MENU_EVENT_UP: at first item, wrap to last"; /* 922 ROM 0x74342c */
static const char wrap_first_msg[] = "MENU_EVENT_DOWN: at last item, wrap to first"; /* 922 ROM 0x75a578 */
static const char wrap_first_msg_s[] =
    "[menu.page]MENU_EVENT_DOWN: at last item, wrap to first"; /* 922 ROM 0x743464 */
#endif

/* 2.2.9.22 0x464e48 (tsv row; real body 0x464b9c..0x465eb0): up/down arms, select (anim, built-in apps, ext app,
 * custom menu, back/display off/close/brightness), cancel/unknown and the return-row tail checked; all changes gated. */
/* 2.3.0.24 0x460698: lines moved, new terminal case (0x461880). */
void menu_inject_event_461620(uint8_t event)
{
    if (g2_menu_focus_anim_obj == NULL) {
        MENU_LOG(2u, inject_fn, G2_FW_SINCE(2, 3, 2, 14, 1369u, G2_FW_SINCE(2, 3, 0, 24, 1352u, G2_FW_SINCE(2, 2, 10, 10, 1343u, G2_FW_SINCE(2, 2, 9, 22, 1344u, 0x2e8u)))), 0x8000000u, not_init, not_init_s);
        return;
    }
    if (g2_menu_anim_in_progress != 0u) {
        MENU_LOG(4u, inject_fn, G2_FW_SINCE(2, 3, 2, 14, 1375u, G2_FW_SINCE(2, 3, 0, 24, 1358u, G2_FW_SINCE(2, 2, 10, 10, 1349u, G2_FW_SINCE(2, 2, 9, 22, 1350u, 0x2eeu)))), 0x10000000u, busy, busy_s);
        return;
    }

    switch (event) {
    case MENU_EVENT_UP:
        if (g2_menu_current_index < 1) {
#if G2_FW_AT_LEAST(2, 2, 9, 22)
            /* 2.2.9.22 0x464e7a: wrap to the last row instead of the rubber band. */
            MENU_LOG(4u, inject_fn, G2_FW_SINCE(2, 3, 2, 14, 1425u, G2_FW_SINCE(2, 3, 0, 24, 1408u, G2_FW_SINCE(2, 2, 10, 10, 1399u, 1400u))), 0x10000000u, wrap_last_msg, wrap_last_msg_s);
            menu_scroll_to_opposite_end_4649d0(1u);
#else
            MENU_LOG(2u, inject_fn, 0x320u, 0x8000000u, first_msg, first_msg_s);
            menu_trigger_rubber_band_effect_46137c(true);
#endif
            break;
        }
        {
            const int32_t focus = g2_menu_current_index - g2_menu_scroll_offset;
            MENU_LOG(4u, inject_fn, G2_FW_SINCE(2, 3, 2, 14, 1386u, G2_FW_SINCE(2, 3, 0, 24, 1369u, G2_FW_SINCE(2, 2, 10, 10, 1360u, G2_FW_SINCE(2, 2, 9, 22, 1361u, 0x2f9u)))), 0x10c00000u, up_msg, up_msg_s, g2_menu_current_index,
                     focus, g2_menu_scroll_offset);
            if (focus >= 3) {
                g2_menu_current_index--;
                MENU_LOG(4u, inject_fn, G2_FW_SINCE(2, 3, 2, 14, 1391u, G2_FW_SINCE(2, 3, 0, 24, 1374u, G2_FW_SINCE(2, 2, 10, 10, 1365u, G2_FW_SINCE(2, 2, 9, 22, 1366u, 0x2feu)))), 0x10400000u, focus_msg, focus_msg_s,
                         g2_menu_current_index);
                menu_move_focus();
            } else if (focus == 2) {
                if (g2_menu_scroll_offset < 1) {
                    g2_menu_current_index--;
                    MENU_LOG(4u, inject_fn, G2_FW_SINCE(2, 3, 2, 14, 1410u, G2_FW_SINCE(2, 3, 0, 24, 1393u, G2_FW_SINCE(2, 2, 10, 10, 1384u, G2_FW_SINCE(2, 2, 9, 22, 1385u, 0x311u)))), 0x10400000u, top_msg, top_msg_s,
                             g2_menu_current_index);
                    menu_move_focus();
                } else {
                    g2_menu_scroll_offset--;
                    g2_menu_current_index--;
                    const int32_t target = menu_calculate_scroll_position_for_item_460d6c(g2_menu_current_index);
                    MENU_LOG(4u, inject_fn, G2_FW_SINCE(2, 3, 2, 14, 1403u, G2_FW_SINCE(2, 3, 0, 24, 1386u, G2_FW_SINCE(2, 2, 10, 10, 1377u, G2_FW_SINCE(2, 2, 9, 22, 1378u, 0x30au)))), 0x10c00000u, scroll_msg, scroll_msg_s,
                             g2_menu_current_index, g2_menu_scroll_offset, target);
                    menu_scroll_content(target);
                }
            } else {
                g2_menu_current_index--;
                MENU_LOG(4u, inject_fn, G2_FW_SINCE(2, 3, 2, 14, 1418u, G2_FW_SINCE(2, 3, 0, 24, 1401u, G2_FW_SINCE(2, 2, 10, 10, 1392u, G2_FW_SINCE(2, 2, 9, 22, 1393u, 0x319u)))), 0x10400000u, focus_msg, focus_msg_s,
                         g2_menu_current_index);
                menu_move_focus();
            }
        }
        break;

    case MENU_EVENT_DOWN:
        if (g2_menu_current_index >= g2_menu_item_count - 1) {
#if G2_FW_AT_LEAST(2, 2, 9, 22)
            /* 2.2.9.22 0x4650ee: wrap to the first row instead of the rubber band. */
            MENU_LOG(4u, inject_fn, G2_FW_SINCE(2, 3, 2, 14, 1478u, G2_FW_SINCE(2, 3, 0, 24, 1461u, G2_FW_SINCE(2, 2, 10, 10, 1452u, 1453u))), 0x10000000u, wrap_first_msg, wrap_first_msg_s);
            menu_scroll_to_opposite_end_4649d0(0u);
#else
            MENU_LOG(2u, inject_fn, 0x355u, 0x8000000u, last_msg, last_msg_s);
            menu_trigger_rubber_band_effect_46137c(false);
#endif
            break;
        }
        {
            const int32_t focus = g2_menu_current_index - g2_menu_scroll_offset;
            MENU_LOG(4u, inject_fn, G2_FW_SINCE(2, 3, 2, 14, 1436u, G2_FW_SINCE(2, 3, 0, 24, 1419u, G2_FW_SINCE(2, 2, 10, 10, 1410u, G2_FW_SINCE(2, 2, 9, 22, 1411u, 0x32bu)))), 0x10c00000u, down_msg, down_msg_s, g2_menu_current_index,
                     focus, g2_menu_scroll_offset);
            if (focus < 2) {
                g2_menu_current_index++;
                MENU_LOG(4u, inject_fn, G2_FW_SINCE(2, 3, 2, 14, 1441u, G2_FW_SINCE(2, 3, 0, 24, 1424u, G2_FW_SINCE(2, 2, 10, 10, 1415u, G2_FW_SINCE(2, 2, 9, 22, 1416u, 0x330u)))), 0x10400000u, focus_msg, focus_msg_s,
                         g2_menu_current_index);
                menu_move_focus();
            } else if (focus == 2) {
                int32_t max_offset = g2_menu_item_count - G2_MENU_VISIBLE_ROWS;
                if (max_offset < 0)
                    max_offset = 0;
                if (g2_menu_scroll_offset < max_offset) {
                    g2_menu_scroll_offset++;
                    g2_menu_current_index++;
                    const int32_t target = menu_calculate_scroll_position_for_item_460d6c(g2_menu_current_index);
                    MENU_LOG(4u, inject_fn, G2_FW_SINCE(2, 3, 2, 14, 1456u, G2_FW_SINCE(2, 3, 0, 24, 1439u, G2_FW_SINCE(2, 2, 10, 10, 1430u, G2_FW_SINCE(2, 2, 9, 22, 1431u, 0x33fu)))), 0x10c00000u, scroll_msg, scroll_msg_s,
                             g2_menu_current_index, g2_menu_scroll_offset, target);
                    menu_scroll_content(target);
                } else {
                    g2_menu_current_index++;
                    MENU_LOG(4u, inject_fn, G2_FW_SINCE(2, 3, 2, 14, 1463u, G2_FW_SINCE(2, 3, 0, 24, 1446u, G2_FW_SINCE(2, 2, 10, 10, 1437u, G2_FW_SINCE(2, 2, 9, 22, 1438u, 0x346u)))), 0x10400000u, bottom_msg, bottom_msg_s,
                             g2_menu_current_index);
                    menu_move_focus();
                }
            } else {
                g2_menu_current_index++;
                MENU_LOG(4u, inject_fn, G2_FW_SINCE(2, 3, 2, 14, 1471u, G2_FW_SINCE(2, 3, 0, 24, 1454u, G2_FW_SINCE(2, 2, 10, 10, 1445u, G2_FW_SINCE(2, 2, 9, 22, 1446u, 0x34eu)))), 0x10400000u, focus_msg, focus_msg_s,
                         g2_menu_current_index);
                menu_move_focus();
            }
        }
        break;

    case MENU_EVENT_SELECT:
        menu_select_current();
        break;

    case MENU_EVENT_CANCEL:
        MENU_LOG(4u, inject_fn, G2_FW_SINCE(2, 3, 2, 14, 1812u, G2_FW_SINCE(2, 3, 0, 24, 1777u, G2_FW_SINCE(2, 2, 10, 10, 1755u, G2_FW_SINCE(2, 2, 9, 22, 1756u, 0x43cu)))), 0x10000000u, cancel_msg, cancel_msg_s);
        break;

    default:
        MENU_LOG(2u, inject_fn, G2_FW_SINCE(2, 3, 2, 14, 1815u, G2_FW_SINCE(2, 3, 0, 24, 1780u, G2_FW_SINCE(2, 2, 10, 10, 1758u, G2_FW_SINCE(2, 2, 9, 22, 1759u, 0x43fu)))), 0x8400000u, unknown_msg, unknown_msg_s, event);
        break;
    }
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    /* 2.2.9.22 0x465e16: every handled event (not the two early returns) records the
     * return row while on the custom top level. */
    if (g2_menu_view_flag_922 != 0u && g2_menu_view_mode_922 == 0u)
        g2_menu_custom_pending_922 = (uint32_t)g2_menu_current_index;
#endif
}

/* Animated jump to an absolute row (phone/ring "jump to index"). */
/* 2.2.9.22 0x465eb0 menu_inject_event_absolute: 0x48-byte rows, lines 0x6ec..0x716, custom return row at the end. */
/* 2.3.0.24 0x461a54: same code, lines 1793..1835. */
void menu_inject_event_absolute_462594(int32_t index)
{
    if (g2_menu_focus_anim_obj == NULL) {
        MENU_LOG(2u, absolute_fn, G2_FW_SINCE(2, 3, 2, 14, 1828u, G2_FW_SINCE(2, 3, 0, 24, 1793u, G2_FW_SINCE(2, 2, 10, 10, 1771u, G2_FW_SINCE(2, 2, 9, 22, 0x6ecu, 0x447u)))), 0x8000000u, not_init, not_init_s);
        return;
    }
    if (g2_menu_anim_in_progress != 0u) {
        MENU_LOG(4u, absolute_fn, G2_FW_SINCE(2, 3, 2, 14, 1834u, G2_FW_SINCE(2, 3, 0, 24, 1799u, G2_FW_SINCE(2, 2, 10, 10, 1777u, G2_FW_SINCE(2, 2, 9, 22, 0x6f2u, 0x44du)))), 0x10000000u, abs_busy, abs_busy_s);
        return;
    }
    if (index < 0 || index >= g2_menu_item_count) {
        MENU_LOG(2u, absolute_fn, G2_FW_SINCE(2, 3, 2, 14, 1840u, G2_FW_SINCE(2, 3, 0, 24, 1805u, G2_FW_SINCE(2, 2, 10, 10, 1783u, G2_FW_SINCE(2, 2, 9, 22, 0x6f8u, 0x453u)))), 0x8800000u, abs_invalid, abs_invalid_s, index,
                 g2_menu_item_count - 1);
        return;
    }
    if (index == g2_menu_current_index) {
        MENU_LOG(4u, absolute_fn, G2_FW_SINCE(2, 3, 2, 14, 1846u, G2_FW_SINCE(2, 3, 0, 24, 1811u, G2_FW_SINCE(2, 2, 10, 10, 1789u, G2_FW_SINCE(2, 2, 9, 22, 0x6feu, 0x459u)))), 0x10800000u, abs_same, abs_same_s, index,
                 MENU_ITEM_TR(index));
        return;
    }

    const int32_t old = g2_menu_current_index;
    g2_menu_current_index = index;
    menu_scroll_window_for(index);
    g2_menu_anim_in_progress = 1u;
    const int32_t target = menu_calculate_scroll_position_for_item_460d6c(index);
    MENU_LOG(4u, absolute_fn, G2_FW_SINCE(2, 3, 2, 14, 1870u, G2_FW_SINCE(2, 3, 0, 24, 1835u, G2_FW_SINCE(2, 2, 10, 10, 1813u, G2_FW_SINCE(2, 2, 9, 22, 0x716u, 0x471u)))), 0x11800000u, abs_jump, abs_jump_s, old, MENU_ITEM_TR(old),
             index, MENU_ITEM_TR(index), g2_menu_scroll_offset, target);
    menu_scroll_anim_start_460fc6(g2_menu_list_obj, target, 200);
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    /* 2.2.9.22 0x466196: on the custom top level, remember the row to come back to. */
    if (g2_menu_view_flag_922 != 0u && g2_menu_view_mode_922 == 0u)
        g2_menu_custom_pending_922 = (uint32_t)g2_menu_current_index;
#endif
}

#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* 2.2.9.22 menu_scroll_to_opposite_end 0x4649d0 (new): up on the first row / down on the last
 * row wraps to the other end with a 200 ms scroll. It does not set g2_menu_anim_in_progress. */
/* 2.3.0.24 menu_scroll_to_opposite_end 0x4604a8: same body, line 1340. */
static const char wrap_fn[] = "menu_scroll_to_opposite_end"; /* 922 ROM 0x796780 */
static const char wrap_msg[] = "menu boundary wrap: to %s, index=%d, scroll=%d"; /* 922 ROM 0x75a518 */
static const char wrap_msg_s[] =
    "[menu.page]menu boundary wrap: to %s, index=%d, scroll=%d"; /* 922 ROM 0x737dd8 */
static const char wrap_last[] = "last";   /* 922 ROM 0x7b7e98 */
static const char wrap_first[] = "first"; /* 922 ROM 0x7b7ea0 */

void menu_scroll_to_opposite_end_4649d0(uint8_t to_last)
{
    if (g2_menu_list_obj == NULL)
        return;
    const int32_t index = to_last != 0u ? g2_menu_item_count - 1 : 0;
    if (index == g2_menu_current_index)
        return;
    g2_menu_current_index = index;
    menu_scroll_window_for(index);
    const int32_t target = menu_calculate_scroll_position_for_item_460d6c(index);
    MENU_LOG(4u, wrap_fn, G2_FW_SINCE(2, 3, 2, 14, 1357u, G2_FW_SINCE(2, 3, 0, 24, 1340u, G2_FW_SINCE(2, 2, 10, 10, 1331u, 1332u))), 0x10c00000u, wrap_msg, wrap_msg_s, to_last != 0u ? wrap_last : wrap_first,
             index, target);
    menu_scroll_anim_start_460fc6(g2_menu_list_obj, target, 200);
    menu_update_item_styles_462db6();
    menu_item_styles_hook_462db4();
    if (g2_menu_view_flag_922 != 0u && g2_menu_view_mode_922 == 0u)
        g2_menu_custom_pending_922 = (uint32_t)index;
}
#endif

/* Returns the row whose localized text equals the localized item_name, or -1.
 * 2.2.9.22 0x46620c: 0x48-byte rows (sizeof g2_menu_page_item_t) and lines 0x748/0x74f/0x756.
 * 2.3.0.24 0x461dac: same code, lines 1885/1892/1899. */
int32_t menu_find_item_by_name_4628c4(const char *item_name)
{
    if (item_name == NULL) {
        MENU_LOG(2u, find_fn, G2_FW_SINCE(2, 3, 2, 14, 1920u, G2_FW_SINCE(2, 3, 0, 24, 1885u, G2_FW_SINCE(2, 2, 10, 10, 1863u, G2_FW_SINCE(2, 2, 9, 22, 0x748u, 0x49eu)))), 0x8000000u, find_null, find_null_s);
        return -1;
    }
    menu_page_mutex_lock_46018e();
    for (int32_t i = 0; i < g2_menu_item_count; i++) {
        const char *wanted = MENU_TR(item_name);
        const char *text = MENU_ITEM_TR(i);
        if (audio_uart_font_path_compare(text, wanted) == 0) {
            MENU_LOG(4u, find_fn, G2_FW_SINCE(2, 3, 2, 14, 1927u, G2_FW_SINCE(2, 3, 0, 24, 1892u, G2_FW_SINCE(2, 2, 10, 10, 1870u, G2_FW_SINCE(2, 2, 9, 22, 0x74fu, 0x4a5u)))), 0x10c00000u, find_hit, find_hit_s, item_name,
                     g2_menu_display_items[i].text_res, i);
            menu_page_mutex_unlock_4601ea();
            return i;
        }
    }
    menu_page_mutex_unlock_4601ea();
    MENU_LOG(2u, find_fn, G2_FW_SINCE(2, 3, 2, 14, 1934u, G2_FW_SINCE(2, 3, 0, 24, 1899u, G2_FW_SINCE(2, 2, 10, 10, 1877u, G2_FW_SINCE(2, 2, 9, 22, 0x756u, 0x4acu)))), 0x8400000u, find_miss, find_miss_s, item_name);
    return -1;
}

/* Unanimated jump; note the stock bound only rejects index > count. */
/* 2.2.9.22 0x4663c4 menu_jump_to_item_instant: 0x48-byte rows, signed bound check, lines 0x777..0x7a9. */
/* 2.3.0.24 0x461f60: same code, lines 1932..1982. */
void menu_jump_to_item_instant_462a7c(int32_t index)
{
    if (g2_menu_focus_anim_obj == NULL) {
        MENU_LOG(2u, jump_fn, G2_FW_SINCE(2, 3, 2, 14, 1967u, G2_FW_SINCE(2, 3, 0, 24, 1932u, G2_FW_SINCE(2, 2, 10, 10, 1910u, G2_FW_SINCE(2, 2, 9, 22, 0x777u, 0x4ccu)))), 0x8000000u, not_init, not_init_s);
        return;
    }
    /* 2.2.9.22 0x466416: the bound became index < 0 || index >= count. */
    if (G2_FW_SINCE(2, 2, 9, 22, index < 0 || index >= g2_menu_item_count, g2_menu_item_count < index)) {
        MENU_LOG(1u, jump_fn, G2_FW_SINCE(2, 3, 2, 14, 1972u, G2_FW_SINCE(2, 3, 0, 24, 1937u, G2_FW_SINCE(2, 2, 10, 10, 1915u, G2_FW_SINCE(2, 2, 9, 22, 0x77cu, 0x4d1u)))), 0x4400000u, jump_invalid, jump_invalid_s, index);
        return;
    }
    if (index == g2_menu_current_index) {
        MENU_LOG(4u, jump_fn, G2_FW_SINCE(2, 3, 2, 14, 1980u, G2_FW_SINCE(2, 3, 0, 24, 1945u, G2_FW_SINCE(2, 2, 10, 10, 1923u, G2_FW_SINCE(2, 2, 9, 22, 0x784u, 0x4d9u)))), 0x10800000u, jump_same, jump_same_s, MENU_ITEM_TR(index), index);
        menu_update_item_styles_462db6();
        menu_item_styles_hook_462db4();
        return;
    }

    const int32_t old = g2_menu_current_index;
    g2_menu_current_index = index;
    menu_scroll_window_for(index);
    const int32_t target = menu_calculate_scroll_position_for_item_460d6c(index);
    MENU_LOG(4u, jump_fn, G2_FW_SINCE(2, 3, 2, 14, 2006u, G2_FW_SINCE(2, 3, 0, 24, 1971u, G2_FW_SINCE(2, 2, 10, 10, 1949u, G2_FW_SINCE(2, 2, 9, 22, 0x79eu, 0x4f3u)))), 0x11800000u, jump_msg, jump_msg_s, old, MENU_ITEM_TR(old), index,
             MENU_ITEM_TR(index), g2_menu_scroll_offset, target);
    audio_uart_lv_scroll_to_y_44ea04(g2_menu_list_obj, target, 0u);
    menu_update_item_styles_462db6();
    menu_item_styles_hook_462db4();
    MENU_LOG(4u, jump_fn, G2_FW_SINCE(2, 3, 2, 14, 2017u, G2_FW_SINCE(2, 3, 0, 24, 1982u, G2_FW_SINCE(2, 2, 10, 10, 1960u, G2_FW_SINCE(2, 2, 9, 22, 0x7a9u, 0x4feu)))), 0x10800000u, jump_done, jump_done_s,
             MENU_ITEM_TR(g2_menu_current_index), g2_menu_current_index);
}

/* Empty in stock (0x462db4 is a bare BX LR); always paired with 0x462db6. */
void menu_item_styles_hook_462db4(void)
{
}

/* Focused row: 50/255 background opacity, white label, opaque icon; others:
 * transparent background, grey 0x444444 label, 32/255 icon. Scale reset to 100 %. */
void menu_update_item_styles_462db6(void)
{
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    /* 2.2.9.22 0x466716: guards on the content container (0x200769d4) and also fades the
     * row's extra image (0x200733d0, opa 255/80) and status image (0x20073510, 255/32). */
    if (g2_menu_content_container == NULL)
        return;
#else
    if (g2_menu_frame_obj == NULL)
        return;
#endif
    for (int32_t i = 0; i < g2_menu_item_count; i++) {
        if (g2_menu_item_objs[i] == NULL)
            continue;
        void *icon = audio_uart_lv_child_get_44dce2(g2_menu_item_objs[i], 0);
        void *label = audio_uart_lv_child_get_44dce2(g2_menu_item_objs[i], 1);
#if G2_FW_AT_LEAST(2, 2, 9, 22)
        void *extra = g2_menu_row_extra_imgs_922[i];
        void *status = g2_menu_row_status_imgs_922[i];
#endif
        if (i == g2_menu_current_index) {
            audio_uart_page_44129e(g2_menu_item_objs[i], 0x32u, 0u);
            if (label != NULL)
                audio_uart_page_44140e(label, audio_uart_page_44104c(0xffffffu), 0u);
#if G2_FW_AT_LEAST(2, 2, 9, 22)
            if (extra != NULL)
                audio_uart_page_4413ce(extra, 0xffu, 0u);
            if (status != NULL && audio_terminal_ui_object_valid_43e2ea(status) != 0u)
                audio_uart_page_4413ce(status, 0xffu, 0u);
#endif
            if (icon != NULL)
                audio_uart_page_4413ce(icon, 0xffu, 0u);
        } else {
            audio_uart_page_44129e(g2_menu_item_objs[i], 0u, 0u);
            if (label != NULL) {
                audio_uart_page_44140e(label, audio_uart_page_44104c(0x444444u), 0u);
                menu_obj_set_style_transform_scale_46015a(label, 0x100, 0u);
            }
#if G2_FW_AT_LEAST(2, 2, 9, 22)
            if (extra != NULL)
                audio_uart_page_4413ce(extra, 0x50u, 0u);
            if (status != NULL && audio_terminal_ui_object_valid_43e2ea(status) != 0u)
                audio_uart_page_4413ce(status, 0x20u, 0u);
#endif
            if (icon != NULL) {
                audio_uart_page_4413ce(icon, 0x20u, 0u);
                menu_obj_set_style_transform_scale_46015a(icon, 0x100, 0u);
            }
        }
        audio_uart_display_audio_reset_441488(g2_menu_item_objs[i], 0xffu, 0u);
        menu_obj_set_style_transform_scale_46015a(g2_menu_item_objs[i], 0x100, 0u);
    }
}
