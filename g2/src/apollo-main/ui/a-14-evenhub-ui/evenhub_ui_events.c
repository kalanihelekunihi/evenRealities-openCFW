/* EvenHub page input path, stock D:\01_workspace\s200_ap510b_iar_git\app\gui\EvenHub\evenhub_ui.c.
 * Native 0x494610..0x494b38 (evenhub_inject_event_to_container, common_list_event_callback,
 * common_text_event_callback) and 0x495f9a..0x496430 (evenhub_list/text_event_inject_adapter);
 * literal pools 0x494b38..0x494bec, 0x4954c4..0x4954ec and 0x4964cc..0x49652c.
 *
 * Input from the touch bar reaches the one container bound with Is_event_capture=1 through
 * evenhub_inject_event_to_container -> adapter; the adapters forward the raw event to the phone
 * app (only on the master side). The common containers report selections back through
 * common_list/text_event_callback. */
#include "evenhub_ui_private.h"

#define EVENHUB_ROLE_SLAVE 2u
#define EVENHUB_EVENT_CLICK 10      /* list only */
#define EVENHUB_EVENT_SCROLL_UP 0x44
#define EVENHUB_EVENT_SCROLL_DOWN 0x45

static const char evenhub_ui_tag[] = "evenhub.ui"; /* ROM 0x78aa24 */
static const char evenhub_ui_file[] =
    G2_STOCK_ROOT "\\app\\gui\\EvenHub\\evenhub_ui.c"; /* ROM 0x702a54 */

static const char inject_fn[] = "evenhub_inject_event_to_container"; /* ROM 0x754674 */
static const char inject_null[] = "evenhub_inject_event_to_container: manager_ctx is NULL"; /* ROM 0x71ef40 */
static const char inject_null_s[] =
    "[evenhub.ui]evenhub_inject_event_to_container: manager_ctx is NULL"; /* ROM 0x702bec */
static const char inject_unbound[] =
    "evenhub_inject_event_to_container: no event binding, event_code=%d"; /* ROM 0x702c30 */
static const char inject_unbound_s[] =
    "[evenhub.ui]evenhub_inject_event_to_container: no event binding, event_code=%d"; /* ROM 0x6ed3d8 */
static const char inject_no_cb[] = "evenhub_inject_event_to_container: callback is NULL"; /* ROM 0x7298cc */
static const char inject_no_cb_s[] =
    "[evenhub.ui]evenhub_inject_event_to_container: callback is NULL"; /* ROM 0x70b9a4 */
static const char inject_no_handle[] =
    "evenhub_inject_event_to_container: container_handle is NULL"; /* ROM 0x7152c8 */
static const char inject_no_handle_s[] =
    "[evenhub.ui]evenhub_inject_event_to_container: container_handle is NULL"; /* ROM 0x6fa88c */
static const char inject_msg[] =
    "evenhub_inject_event_to_container: injecting event_code=%d to container (id=%u, name=%s, type=%d)"; /* ROM 0x6da868 */
static const char inject_msg_s[] =
    "[evenhub.ui]evenhub_inject_event_to_container: injecting event_code=%d to container (id=%u, name=%s, type=%d)"; /* ROM 0x6d7040 */
static const char inject_ret[] = "evenhub_inject_event_to_container: callback returned %d"; /* ROM 0x71ef78 */
static const char inject_ret_s[] =
    "[evenhub.ui]evenhub_inject_event_to_container: callback returned %d"; /* ROM 0x702c74 */

static const char list_cb_fn[] = "common_list_event_callback"; /* ROM 0x76b880 */
static const char list_cb_msg[] = "common_list_event_callback: selected_index=%d, item_name=%s"; /* ROM 0x715340 */
static const char list_cb_msg_s[] =
    "[evenhub.ui]common_list_event_callback: selected_index=%d, item_name=%s"; /* ROM 0x6fa91c */
static const char list_cb_null[] = "common_list_event_callback: manager_ctx is NULL"; /* ROM 0x734124 */
static const char list_cb_null_s[] = "[evenhub.ui]common_list_event_callback: manager_ctx is NULL"; /* ROM 0x71537c */

static const char text_cb_fn[] = "common_text_event_callback"; /* ROM 0x76b89c */
static const char text_cb_msg[] = "common_text_event_callback: is_top=%d"; /* ROM 0x74a0dc */
static const char text_cb_msg_s[] = "[evenhub.ui]common_text_event_callback: is_top=%d"; /* ROM 0x729900 */
static const char text_cb_null[] = "common_text_event_callback: manager_ctx is NULL"; /* ROM 0x734154 */
static const char text_cb_null_s[] = "[evenhub.ui]common_text_event_callback: manager_ctx is NULL"; /* ROM 0x7153b8 */

static const char list_ad_fn[] = "evenhub_list_event_inject_adapter"; /* ROM 0x754704 */
static const char text_ad_fn[] = "evenhub_text_event_inject_adapter"; /* ROM 0x754728 */
/* The text adapter reuses the list adapter's messages except for the two below. */
static const char ad_slave[] = "evenhub_list_event_inject_adapter: slave role, return 0"; /* ROM 0x71f100 */
static const char ad_slave_s[] =
    "[evenhub.ui]evenhub_list_event_inject_adapter: slave role, return 0"; /* ROM 0x702ed8 */
static const char list_ad_no_handle[] = "evenhub_list_event_inject_adapter: NULL handle"; /* ROM 0x7341e4 */
static const char list_ad_no_handle_s[] =
    "[evenhub.ui]evenhub_list_event_inject_adapter: NULL handle"; /* ROM 0x71546c */
static const char ad_busy[] = "evenhub_list_event_inject_adapter: list is animating, return 0"; /* ROM 0x70bb64 */
static const char ad_busy_s[] =
    "[evenhub.ui]evenhub_list_event_inject_adapter: list is animating, return 0"; /* ROM 0x6f38a8 */
static const char ad_null[] = "evenhub_list_event_inject_adapter: manager_ctx is NULL"; /* ROM 0x71f138 */
static const char ad_null_s[] =
    "[evenhub.ui]evenhub_list_event_inject_adapter: manager_ctx is NULL"; /* ROM 0x702f1c */
static const char list_ad_unknown[] = "common_list_inject_event: unknown event type %d"; /* ROM 0x734214 */
static const char list_ad_unknown_s[] = "[evenhub.ui]common_list_inject_event: unknown event type %d"; /* ROM 0x7154a8 */
static const char ad_event[] = "evenhub_list_event_inject_adapter: event_code=%d, data=%d"; /* ROM 0x7154e4 */
static const char ad_event_s[] =
    "[evenhub.ui]evenhub_list_event_inject_adapter: event_code=%d, data=%d"; /* ROM 0x6faa84 */
static const char text_ad_no_handle[] = "evenhub_text_event_inject_adapter: NULL handle"; /* ROM 0x734244 */
static const char text_ad_no_handle_s[] =
    "[evenhub.ui]evenhub_text_event_inject_adapter: NULL handle"; /* ROM 0x715520 */
static const char text_ad_unknown[] = "common_text_inject_event: unknown event type %d"; /* ROM 0x734274 */
static const char text_ad_unknown_s[] = "[evenhub.ui]common_text_inject_event: unknown event type %d"; /* ROM 0x71555c */

/* LVGL event: +0x10 param -> {lo, hi} payload words (lv_event_get_param inlined in stock). */
#define EVENHUB_EVENT_PAYLOAD(e)                                                              \
    ((*(const uint32_t *const *)((const uint8_t *)(e) + 0x10))[0] |                           \
     ((*(const uint32_t *const *)((const uint8_t *)(e) + 0x10))[1] << 16))

int32_t evenhub_inject_event_to_container_494610(evenhub_manager_t *mgr, int32_t event_code,
                                                 void *data)
{
    int32_t ret;

    if (mgr == NULL) {
        EH_LOG(1, inject_fn, G2_FW_SINCE(2, 3, 2, 14, 724u, G2_FW_SINCE(2, 3, 0, 24, 722u, G2_FW_SINCE(2, 2, 9, 22, 0x2c0u, 0x2bb))), 0x4000000u, inject_null, inject_null_s);
        return -1;
    }
    if (mgr->bound == 0u) {
        EH_LOG(4, inject_fn, G2_FW_SINCE(2, 3, 2, 14, 730u, G2_FW_SINCE(2, 3, 0, 24, 728u, G2_FW_SINCE(2, 2, 9, 22, 0x2c6u, 0x2c1))), 0x10400000u, inject_unbound, inject_unbound_s, event_code);
        return -1;
    }
    if (mgr->bound_cb == NULL) {
        EH_LOG(1, inject_fn, G2_FW_SINCE(2, 3, 2, 14, 736u, G2_FW_SINCE(2, 3, 0, 24, 734u, G2_FW_SINCE(2, 2, 9, 22, 0x2ccu, 0x2c7))), 0x4000000u, inject_no_cb, inject_no_cb_s);
        return -1;
    }
    if (mgr->bound_handle == NULL) {
        EH_LOG(1, inject_fn, G2_FW_SINCE(2, 3, 2, 14, 742u, G2_FW_SINCE(2, 3, 0, 24, 740u, G2_FW_SINCE(2, 2, 9, 22, 0x2d2u, 0x2cd))), 0x4000000u, inject_no_handle, inject_no_handle_s);
        return -1;
    }
    EH_LOG(4, inject_fn, G2_FW_SINCE(2, 3, 2, 14, 750u, G2_FW_SINCE(2, 3, 0, 24, 748u, G2_FW_SINCE(2, 2, 9, 22, 0x2dau, 0x2d5))), 0x11000000u, inject_msg, inject_msg_s, event_code, mgr->bound_id,
           mgr->bound_name, mgr->bound_type);
    ret = mgr->bound_cb(mgr->bound_handle, event_code, data, mgr->bound_user);
    if (ret != 0)
        EH_LOG(4, inject_fn, G2_FW_SINCE(2, 3, 2, 14, 761u, G2_FW_SINCE(2, 3, 0, 24, 759u, G2_FW_SINCE(2, 2, 9, 22, 0x2e5u, 0x2e0))), 0x10400000u, inject_ret, inject_ret_s, ret);
    return ret;
}

/* List selection -> phone app event type 1 (index of the selected item). */
/* 2.3.0.24 common_list_event_callback 0x4a28a8: log lines +18 only. */
int32_t common_list_event_callback_4949c0(int32_t selected_index, const char *item_name,
                                          evenhub_manager_t *mgr)
{
    EH_LOG(4, list_cb_fn, G2_FW_SINCE(2, 3, 2, 14, 811u, G2_FW_SINCE(2, 3, 0, 24, 809u, G2_FW_SINCE(2, 2, 9, 22, 0x317u, 0x312))), 0x10800000u, list_cb_msg, list_cb_msg_s, selected_index, item_name);
    if (mgr == NULL) {
        EH_LOG(1, list_cb_fn, G2_FW_SINCE(2, 3, 2, 14, 814u, G2_FW_SINCE(2, 3, 0, 24, 812u, G2_FW_SINCE(2, 2, 9, 22, 0x31au, 0x315))), 0x4000000u, list_cb_null, list_cb_null_s);
        return -1;
    }
    (void)evenhub_send_container_event_4da16a(1u, mgr->bound_id, mgr->bound_name, 0u,
                                              selected_index, 0);
    return 0;
}

/* Text scrolled to an edge -> phone app event type 2 (1 = top, 2 = bottom). */
/* 2.3.0.24 common_text_event_callback 0x4a2958: log lines +18 only. */
int32_t common_text_event_callback_494a78(uint8_t is_top, evenhub_manager_t *mgr)
{
    EH_LOG(4, text_cb_fn, G2_FW_SINCE(2, 3, 2, 14, 823u, G2_FW_SINCE(2, 3, 0, 24, 821u, G2_FW_SINCE(2, 2, 9, 22, 0x323u, 0x31e))), 0x10400000u, text_cb_msg, text_cb_msg_s, is_top);
    if (mgr == NULL) {
        EH_LOG(1, text_cb_fn, G2_FW_SINCE(2, 3, 2, 14, 826u, G2_FW_SINCE(2, 3, 0, 24, 824u, G2_FW_SINCE(2, 2, 9, 22, 0x326u, 0x321))), 0x4000000u, text_cb_null, text_cb_null_s);
        return -1;
    }
    (void)evenhub_send_container_event_4da16a(2u, mgr->bound_id, mgr->bound_name,
                                              (is_top != 0u) ? 1u : 2u, 0, 0);
    return 0;
}

/* Returns 0 when handled or ignored, -1 on bad arguments, 1 for an unknown event. */
/* 2.3.0.24 evenhub_list_event_inject_adapter 0x4a3f48: log lines +25 only. */
int32_t evenhub_list_event_inject_adapter_495f9a(void *handle, int32_t event_code, void *data,
                                                 void *user)
{
    evenhub_manager_t *mgr = (evenhub_manager_t *)user;
    uint32_t payload;

    if (audio_uart_service_mode() == EVENHUB_ROLE_SLAVE) {
        EH_LOG(4, list_ad_fn, G2_FW_SINCE(2, 3, 2, 14, 1379u, G2_FW_SINCE(2, 3, 0, 24, 1364u, G2_FW_SINCE(2, 2, 9, 22, 0x53bu, 0x527))), 0x10000000u, ad_slave, ad_slave_s);
        return 0;
    }
    if (handle == NULL) {
        EH_LOG(1, list_ad_fn, G2_FW_SINCE(2, 3, 2, 14, 1385u, G2_FW_SINCE(2, 3, 0, 24, 1370u, G2_FW_SINCE(2, 2, 9, 22, 0x541u, 0x52d))), 0x4000000u, list_ad_no_handle, list_ad_no_handle_s);
        return -1;
    }
    if (*((const uint8_t *)handle + 0x57c) == 1u) { /* list scroll animation running */
        EH_LOG(4, list_ad_fn, G2_FW_SINCE(2, 3, 2, 14, 1390u, G2_FW_SINCE(2, 3, 0, 24, 1375u, G2_FW_SINCE(2, 2, 9, 22, 0x546u, 0x532))), 0x10000000u, ad_busy, ad_busy_s);
        return 0;
    }
    if (mgr == NULL) {
        EH_LOG(1, list_ad_fn, G2_FW_SINCE(2, 3, 2, 14, 1396u, G2_FW_SINCE(2, 3, 0, 24, 1381u, G2_FW_SINCE(2, 2, 9, 22, 0x54cu, 0x538))), 0x4000000u, ad_null, ad_null_s);
        return -1;
    }
    if (event_code != EVENHUB_EVENT_SCROLL_UP && event_code != EVENHUB_EVENT_SCROLL_DOWN &&
        event_code != EVENHUB_EVENT_CLICK) {
        EH_LOG(2, list_ad_fn, G2_FW_SINCE(2, 3, 2, 14, 1401u, G2_FW_SINCE(2, 3, 0, 24, 1386u, G2_FW_SINCE(2, 2, 9, 22, 0x551u, 0x53d))), 0x8400000u, list_ad_unknown, list_ad_unknown_s, event_code);
        return 1;
    }
    payload = EVENHUB_EVENT_PAYLOAD(data);
    (void)evenhub_send_input_event_4da382(mgr->bound_id, mgr->bound_name, event_code, payload);
    EH_LOG(4, list_ad_fn, G2_FW_SINCE(2, 3, 2, 14, 1411u, G2_FW_SINCE(2, 3, 0, 24, 1396u, G2_FW_SINCE(2, 2, 9, 22, 0x55bu, 0x547))), 0x10800000u, ad_event, ad_event_s, event_code, payload);
    return 0;
}

/* 2.3.0.24 evenhub_text_event_inject_adapter 0x4a4194 (functions.tsv row 0x4a424e starts mid-function): log lines +25 only. */
int32_t evenhub_text_event_inject_adapter_4961e4(void *handle, int32_t event_code, void *data,
                                                 void *user)
{
    evenhub_manager_t *mgr = (evenhub_manager_t *)user;
    uint32_t payload;

    if (audio_uart_service_mode() == EVENHUB_ROLE_SLAVE) {
        EH_LOG(4, text_ad_fn, G2_FW_SINCE(2, 3, 2, 14, 1425u, G2_FW_SINCE(2, 3, 0, 24, 1410u, G2_FW_SINCE(2, 2, 9, 22, 0x569u, 0x555))), 0x10000000u, ad_slave, ad_slave_s);
        return 0;
    }
    if (handle == NULL) {
        EH_LOG(1, text_ad_fn, G2_FW_SINCE(2, 3, 2, 14, 1431u, G2_FW_SINCE(2, 3, 0, 24, 1416u, G2_FW_SINCE(2, 2, 9, 22, 0x56fu, 0x55b))), 0x4000000u, text_ad_no_handle, text_ad_no_handle_s);
        return -1;
    }
    if (*((const uint8_t *)handle + 0x13) == 1u) { /* text scroll animation running */
        EH_LOG(4, text_ad_fn, G2_FW_SINCE(2, 3, 2, 14, 1436u, G2_FW_SINCE(2, 3, 0, 24, 1421u, G2_FW_SINCE(2, 2, 9, 22, 0x574u, 0x560))), 0x10000000u, ad_busy, ad_busy_s);
        return 0;
    }
    if (mgr == NULL) {
        EH_LOG(1, text_ad_fn, G2_FW_SINCE(2, 3, 2, 14, 1443u, G2_FW_SINCE(2, 3, 0, 24, 1428u, G2_FW_SINCE(2, 2, 9, 22, 0x57bu, 0x567))), 0x4000000u, ad_null, ad_null_s);
        return -1;
    }
    if (event_code != EVENHUB_EVENT_SCROLL_UP && event_code != EVENHUB_EVENT_SCROLL_DOWN) {
        EH_LOG(4, text_ad_fn, G2_FW_SINCE(2, 3, 2, 14, 1449u, G2_FW_SINCE(2, 3, 0, 24, 1434u, G2_FW_SINCE(2, 2, 9, 22, 0x581u, 0x56d))), 0x10400000u, text_ad_unknown, text_ad_unknown_s, event_code);
        return 1;
    }
    payload = EVENHUB_EVENT_PAYLOAD(data);
    (void)evenhub_send_input_event_4da382(mgr->bound_id, mgr->bound_name, event_code, payload);
    EH_LOG(4, text_ad_fn, G2_FW_SINCE(2, 3, 2, 14, 1458u, G2_FW_SINCE(2, 3, 0, 24, 1443u, G2_FW_SINCE(2, 2, 9, 22, 0x58au, 0x576))), 0x10800000u, ad_event, ad_event_s, event_code, payload);
    return 0;
}

#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* ---- 2.2.9.22 evenhub_menu.c (native 0x4f2b78..0x4f3a39, pools 0x4f354c and 0x4f3a3a): the app's
 * custom top-level menu (up to 10 items, 5 sub-items each) on the shared menu framework (owner 0xe0).
 * Stage E1: the module only. Its callers (evenhub_data_parser validate, evenhub_ui_page_create/rebuild
 * apply, evenhub_ui_event_handler fallback tick / exit, switch response and timeout sites) and the
 * 2.2.9.22 evenhub tx layer come in E2/E3, so nothing calls this yet. */
typedef struct { char name[0x20]; uint32_t id; } ehm_rx_sub_t;
typedef struct {
    char name[0x20];        /* +0x00 */
    uint32_t id;            /* +0x20 */
    uint32_t position;      /* +0x24 1-based top-level slot */
    uint16_t sub_count;     /* +0x28 */
    uint16_t pad_2a;
    ehm_rx_sub_t sub[5];    /* +0x2c */
    uint32_t checked;       /* +0xe0 1-based, 0 = none */
} ehm_rx_item_t;
_Static_assert(sizeof(ehm_rx_item_t) == 0xe4u, "evenhub menu rx item");
typedef struct { uint16_t count; uint16_t pad; ehm_rx_item_t item[10]; } ehm_rx_menu_t;

typedef struct {
    char name[0x20];        /* +0x00 */
    uint32_t id;            /* +0x20 */
    uint8_t sub_count;      /* +0x24 */
    int8_t checked;         /* +0x25 0-based, -1 = none */
    uint8_t pad[2];
    ehm_rx_sub_t sub[5];    /* +0x28 */
} ehm_item_t;
_Static_assert(sizeof(ehm_item_t) == 0xdcu, "evenhub menu item");

typedef struct ehm_node {
    const void *icon; const char *name; struct ehm_node *children; uint8_t child_count; uint8_t pad_13[3];
    uint32_t cb; uint32_t arg; const void *options; uint8_t option_count; uint8_t position; uint8_t kind;
    uint8_t switch_on;
} ehm_node_t;   /* g2_menu_node_922_t (menu_page.c) */
_Static_assert(sizeof(ehm_node_t) == 32u, "menu node");

uint32_t g2_evenhub_menu_req_20076868;          /* in-flight switch request id */
uint32_t g2_evenhub_menu_req_tick_2007686c;
uint8_t g2_evenhub_menu_count_20077366;
uint8_t g2_evenhub_menu_registered_20077367;
uint8_t g2_evenhub_menu_cur_item_20077368;
uint8_t g2_evenhub_menu_cur_sub_20077369;
ehm_item_t g2_evenhub_menu_items_2036fb98[10];
ehm_node_t g2_evenhub_menu_nodes_20378a5c[10];
ehm_node_t g2_evenhub_menu_children_203714c0[10][5];

extern void menu_set_custom_46319e(const void *nodes, uint8_t count, uint32_t owner_sid, uint8_t hide);
extern void menu_clear_custom_463388(uint32_t owner_sid);
extern void menu_set_deadline_cb_468a48(void (*cb)(uint32_t));
extern void menu_mode_set2_462d5c(void);
extern void menu_submenu_set_selected_4688ba(const void *node, int8_t value);
extern uint32_t menu_cb_begin_loading_4685ce(void);
extern void menu_item_report_done_46888c(uint32_t req);
extern void menu_item_report_value_46889a(uint32_t req, uint8_t value);
extern uint32_t osKernelGetTickCount(void);
extern int32_t evenhub_send_input_event_4da382(uint32_t id, const char *name, int32_t event_code, uint32_t data);
extern int32_t evenhub_send_menu_item_click_4eb6e4(uint32_t id);
extern int32_t evenhub_send_menu_sub_switch_req_4eb7ce(uint32_t parent_id, uint32_t sub_id, uint32_t value);

#define EHM_OWNER 0xe0u
static const char ehm_tag[] = "evenhub.menu";
static const char ehm_file[] = G2_STOCK_ROOT "\\app\\gui\\EvenHub\\evenhub_menu.c";
#define EHM_LOG(level, fn, line, mask, fmt, ...) do { \
    if ((audio_log_flags() & 2u) != 0u) \
        audio_log_extended((level), ehm_tag, ehm_file, (fn), (line), fmt, ##__VA_ARGS__); \
    if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u) \
        (void)compress_log_output((mask), "[evenhub.menu]" fmt, "[evenhub.menu]" fmt, ##__VA_ARGS__); \
} while (0)
static const char ehm_fn_validate[] = "evenhub_menu_validate";
static const char ehm_fn_l1[] = "eh_menu_l1_select_cb";
static const char ehm_fn_l2[] = "eh_menu_l2_select_cb";
static const char ehm_fn_timeout[] = "eh_menu_handle_timeout";
static const char ehm_fn_tick[] = "evenhub_menu_loading_fallback_tick";
static const char ehm_fn_rsp[] = "evenhub_menu_handle_switch_response";
static const char ehm_fn_apply[] = "evenhub_menu_apply";
static const char ehm_rebuild[] = "rebuild";
static const char ehm_create[] = "create";
static const char ehm_switch_failed[] = "Switch failed";
/* ROM 0x7b7558: the one option of every level-2 node (failure text, default icon). */
static const struct { const char *key; const void *icon; } ehm_options[1] = { { ehm_switch_failed, 0 } };
static const uint8_t ehm_zero_name[4];   /* ROM 0x4f354c */

/* 0x4f2b78 */
static void evenhub_menu_req_reset_4f2b78(void)
{
    g2_evenhub_menu_req_20076868 = 0u;
    g2_evenhub_menu_cur_item_20077368 = 0u;
    g2_evenhub_menu_cur_sub_20077369 = 0u;
}

/* 0x4f2b92 evenhub_menu_validate: 0 = ok (or nothing to check), else -1..-8. */
int32_t evenhub_menu_validate_4f2b92(const ehm_rx_menu_t *menu, uint8_t present)
{
    if (present == 0u || menu == 0 || menu->count == 0u)
        return 0;
    if (menu->count >= 11u) {
        EHM_LOG(1, ehm_fn_validate, 76u, 0x04800000u, "menu validate: item count %d > %d", menu->count, 10);
        return -1;
    }
    for (uint16_t i = 0u; i < menu->count; i++) {
        const ehm_rx_item_t *it = &menu->item[i];
        if (it->id == 0u || it->name[0] == '\0') {
            EHM_LOG(1, ehm_fn_validate, 82u, 0x04800000u, "menu validate: item[%d] bad id/name (id=%u)", i, it->id);
            return -2;
        }
        for (uint16_t j = 0u; j < i; j++) {
            if (menu->item[j].id == it->id) {
                EHM_LOG(1, ehm_fn_validate, 87u, 0x04400000u, "menu validate: duplicated level-1 id %u", it->id);
                return -3;
            }
        }
        if (it->sub_count >= 6u) {
            EHM_LOG(1, ehm_fn_validate, 92u, 0x04c00000u, "menu validate: item[%d] sub count %d > %d", i,
                    it->sub_count, 5);
            return -4;
        }
        if (it->sub_count < it->checked) {
            EHM_LOG(1, ehm_fn_validate, 97u, 0x04c00000u, "menu validate: item[%d] checked %u > sub_count %d", i,
                    it->checked, it->sub_count);
            return -5;
        }
        if (it->position > (uint32_t)menu->count + 3u) {
            EHM_LOG(1, ehm_fn_validate, 103u, 0x04800000u, "menu validate: item[%d] position %u out of range", i,
                    it->position);
            return -8;
        }
        for (uint16_t k = 0u; k < it->sub_count; k++) {
            if (it->sub[k].id == 0u || it->sub[k].name[0] == '\0') {
                EHM_LOG(1, ehm_fn_validate, 109u, 0x04800000u, "menu validate: item[%d].sub[%d] bad id/name", i, k);
                return -6;
            }
            for (uint16_t m = 0u; m < k; m++) {
                if (it->sub[m].id == it->sub[k].id) {
                    EHM_LOG(1, ehm_fn_validate, 114u, 0x04800000u, "menu validate: item[%d] duplicated sub id %u", i,
                            it->sub[k].id);
                    return -7;
                }
            }
        }
    }
    return 0;
}

/* 0x4f2f50 eh_menu_l1_select_cb: arg = item index + 1. */
static void eh_menu_l1_select_cb_4f2f50(int32_t arg)
{
    const int32_t idx = arg - 1;
    if (idx < 0 || idx >= (int32_t)g2_evenhub_menu_count_20077366) {
        EHM_LOG(1, ehm_fn_l1, 132u, 0x04400000u, "l1 select: bad idx %d", idx);
        return;
    }
    EHM_LOG(3, ehm_fn_l1, 135u, 0x0c800000u, "custom menu level-1 click: '%s' (id=%u)",
            g2_evenhub_menu_items_2036fb98[idx].name, g2_evenhub_menu_items_2036fb98[idx].id);
    if (audio_uart_device_role_get() == 1u)
        (void)evenhub_send_menu_item_click_4eb6e4(g2_evenhub_menu_items_2036fb98[idx].id);
    menu_mode_set2_462d5c();
}

/* 0x4f303e eh_menu_l2_select_cb: arg = (item + 1) << 8 | (sub + 1). */
static void eh_menu_l2_select_cb_4f303e(int32_t arg)
{
    const int32_t item = (arg >> 8) - 1;
    const int32_t sub = (arg & 0xff) - 1;
    if (item < 0 || item >= (int32_t)g2_evenhub_menu_count_20077366 || sub < 0 ||
        sub >= (int32_t)g2_evenhub_menu_items_2036fb98[item].sub_count) {
        EHM_LOG(1, ehm_fn_l2, 151u, 0x04800000u, "l2 select: bad idx %d/%d", item, sub);
        return;
    }
    const uint32_t req = menu_cb_begin_loading_4685ce();
    if (req == 0u) {
        EHM_LOG(2, ehm_fn_l2, 157u, 0x08000000u, "l2 select: begin_loading failed");
        return;
    }
    g2_evenhub_menu_req_20076868 = req;
    g2_evenhub_menu_cur_item_20077368 = (uint8_t)item;
    g2_evenhub_menu_cur_sub_20077369 = (uint8_t)sub;
    g2_evenhub_menu_req_tick_2007686c = osKernelGetTickCount();
    ehm_item_t *const it = &g2_evenhub_menu_items_2036fb98[item];
    EHM_LOG(3, ehm_fn_l2, 165u, 0x0cc00000u, "custom menu level-2 click: '%s'/'%s' req=%u", it->name,
            it->sub[sub].name, g2_evenhub_menu_req_20076868);
    if (audio_uart_device_role_get() == 1u)
        (void)evenhub_send_menu_sub_switch_req_4eb7ce(it->id, it->sub[sub].id, (uint32_t)sub + 1u);
}

/* 0x4f31de eh_menu_handle_timeout */
static void eh_menu_handle_timeout_4f31de(uint32_t req)
{
    if (req == 0u || req != g2_evenhub_menu_req_20076868) {
        EHM_LOG(2, ehm_fn_timeout, 181u, 0x08800000u,
                "eh menu timeout: already handled or stale (req=%u, cur=%u), skip", req, g2_evenhub_menu_req_20076868);
        return;
    }
    EHM_LOG(2, ehm_fn_timeout, 184u, 0x08800000u, "eh menu loading timeout, req=%u (item '%s')", req,
            g2_evenhub_menu_items_2036fb98[g2_evenhub_menu_cur_item_20077368].name);
    evenhub_menu_req_reset_4f2b78();
}

/* 0x4f32b2: menu-framework deadline callback; 0x4f32ba: the same for the evenhub UI timer (0x4a4138). */
static void eh_menu_deadline_cb_4f32b2(uint32_t req) { eh_menu_handle_timeout_4f31de(req); }
void evenhub_menu_timeout_4f32ba(uint32_t req) { eh_menu_handle_timeout_4f31de(req); }

/* 0x4f32c2 evenhub_menu_loading_fallback_tick (from evenhub_ui_event_handler): after 6.5 s without a
 * switch response, the master sends private event 0x51 with the request id. */
void evenhub_menu_loading_fallback_tick_4f32c2(void)
{
    if (g2_evenhub_menu_req_20076868 == 0u || audio_uart_device_role_get() != 1u)
        return;
    const uint32_t elapsed = osKernelGetTickCount() - g2_evenhub_menu_req_tick_2007686c;
    if (elapsed < 6500u)
        return;
    EHM_LOG(2, ehm_fn_tick, 209u, 0x08400000u, "eh menu fallback timeout fired (elapsed=%u ms)", elapsed);
    (void)evenhub_send_input_event_4da382(0u, (const char *)ehm_zero_name, 0x51, g2_evenhub_menu_req_20076868);
}

/* 0x4f333c evenhub_menu_handle_switch_response: rsp {parent id, sub id, status}. */
void evenhub_menu_handle_switch_response_4f333c(const uint32_t *rsp)
{
    if (rsp == 0)
        return;
    if (g2_evenhub_menu_req_20076868 == 0u) {
        EHM_LOG(2, ehm_fn_rsp, 225u, 0x08800000u, "switch response: no pending request, drop (parent=%u sub=%u)",
                rsp[0], rsp[1]);
        return;
    }
    const uint8_t item = g2_evenhub_menu_cur_item_20077368;
    if (item >= g2_evenhub_menu_count_20077366 || g2_evenhub_menu_items_2036fb98[item].id != rsp[0] ||
        g2_evenhub_menu_items_2036fb98[item].sub[g2_evenhub_menu_cur_sub_20077369].id != rsp[1]) {
        EHM_LOG(2, ehm_fn_rsp, 232u, 0x08800000u, "switch response: id mismatch (got %u/%u), stale, drop",
                rsp[0], rsp[1]);
        return;
    }
    ehm_item_t *const it = &g2_evenhub_menu_items_2036fb98[item];
    EHM_LOG(3, ehm_fn_rsp, 236u, 0x0cc00000u, "switch response: status=%u for '%s'/'%s'", rsp[2], it->name,
            it->sub[g2_evenhub_menu_cur_sub_20077369].name);
    if (rsp[2] == 0u) {
        it->checked = (int8_t)g2_evenhub_menu_cur_sub_20077369;
        if (audio_uart_device_role_get() == 1u)
            menu_item_report_done_46888c(g2_evenhub_menu_req_20076868);
        menu_submenu_set_selected_4688ba(&g2_evenhub_menu_nodes_20378a5c[item],
                                         (int8_t)g2_evenhub_menu_cur_sub_20077369);
    } else if (audio_uart_device_role_get() == 1u) {
        menu_item_report_value_46889a(g2_evenhub_menu_req_20076868, 0u);
    }
    evenhub_menu_req_reset_4f2b78();
}

/* 0x4f34fe: re-select every item's checked sub-node. */
static void evenhub_menu_sync_checked_4f34fe(void)
{
    for (uint8_t i = 0u; i < g2_evenhub_menu_count_20077366; i++) {
        if (g2_evenhub_menu_items_2036fb98[i].sub_count != 0u)
            menu_submenu_set_selected_4688ba(&g2_evenhub_menu_nodes_20378a5c[i],
                                             g2_evenhub_menu_items_2036fb98[i].checked);
    }
}

/* 0x4f35ac evenhub_menu_apply (from evenhub_ui_page_create / _rebuild). */
void evenhub_menu_apply_4f35ac(const ehm_rx_menu_t *menu, uint8_t present, uint8_t rebuild)
{
    if (present == 0u || menu == 0 || menu->count == 0u) {
        if (g2_evenhub_menu_registered_20077367 != 0u) {
            evenhub_menu_sync_checked_4f34fe();
            if (g2_evenhub_menu_req_20076868 != 0u) {
                EHM_LOG(2, ehm_fn_apply, 281u, 0x08400000u, "apply w/o menu: cancel in-flight switch pairing (req=%u)",
                        g2_evenhub_menu_req_20076868);
                evenhub_menu_req_reset_4f2b78();
            }
        }
        g2_evenhub_menu_count_20077366 = 0u;
        g2_evenhub_menu_registered_20077367 = 0u;
        menu_set_custom_46319e(0, 0u, EHM_OWNER, 0u);
        EHM_LOG(3, ehm_fn_apply, 290u, 0x0c400000u, "no custom menu carried (%s), register default (fixed items only)",
                rebuild != 0u ? ehm_rebuild : ehm_create);
        return;
    }
    if (g2_evenhub_menu_req_20076868 != 0u) {
        EHM_LOG(2, ehm_fn_apply, 296u, 0x08400000u, "menu apply: cancel in-flight switch pairing (req=%u)",
                g2_evenhub_menu_req_20076868);
        evenhub_menu_req_reset_4f2b78();
    }
    evenhub_menu_sync_checked_4f34fe();
    audio_uart_buffer_zero(g2_evenhub_menu_items_2036fb98, 0x898u, 0u);
    audio_uart_buffer_zero(g2_evenhub_menu_nodes_20378a5c, 0x140u, 0u);
    audio_uart_buffer_zero(g2_evenhub_menu_children_203714c0, 0x640u, 0u);
    g2_evenhub_menu_count_20077366 = (uint8_t)menu->count;
    if (g2_evenhub_menu_count_20077366 >= 11u) {
        EHM_LOG(1, ehm_fn_apply, 309u, 0x04800000u, "menu apply: clamp item count %d -> %d",
                g2_evenhub_menu_count_20077366, 10);
        g2_evenhub_menu_count_20077366 = 10u;
    }
    for (uint8_t i = 0u; i < g2_evenhub_menu_count_20077366; i++) {
        const ehm_rx_item_t *src = &menu->item[i];
        ehm_item_t *dst = &g2_evenhub_menu_items_2036fb98[i];
        (void)audio_settings_copy_text(dst->name, src->name, 31u);
        dst->id = src->id;
        dst->sub_count = (uint8_t)src->sub_count;
        if (dst->sub_count >= 6u) {
            EHM_LOG(1, ehm_fn_apply, 320u, 0x04c00000u, "menu apply: item[%d] clamp sub count %d -> %d", i,
                    dst->sub_count, 5);
            dst->sub_count = 5u;
        }
        dst->checked = src->checked == 0u ? (int8_t)-1 : (int8_t)(src->checked - 1u);
        if (dst->checked >= (int8_t)dst->sub_count)
            dst->checked = -1;
        ehm_node_t *node = &g2_evenhub_menu_nodes_20378a5c[i];
        node->name = dst->name;
        node->position = (uint8_t)src->position;
        if (dst->sub_count == 0u) {
            node->cb = (uint32_t)(uintptr_t)eh_menu_l1_select_cb_4f2f50;
            node->arg = (uint32_t)i + 1u;
            continue;
        }
        for (uint8_t k = 0u; k < dst->sub_count; k++) {
            (void)audio_settings_copy_text(dst->sub[k].name, src->sub[k].name, 31u);
            dst->sub[k].id = src->sub[k].id;
            ehm_node_t *child = &g2_evenhub_menu_children_203714c0[i][k];
            child->name = dst->sub[k].name;
            child->cb = (uint32_t)(uintptr_t)eh_menu_l2_select_cb_4f303e;
            child->arg = (((uint32_t)i + 1u) << 8) | ((uint32_t)k + 1u);
            child->options = ehm_options;
            child->option_count = 1u;
        }
        node->children = g2_evenhub_menu_children_203714c0[i];
        node->child_count = dst->sub_count;
    }
    menu_set_custom_46319e(g2_evenhub_menu_nodes_20378a5c, g2_evenhub_menu_count_20077366, EHM_OWNER, 0u);
    menu_set_deadline_cb_468a48(eh_menu_deadline_cb_4f32b2);
    for (uint8_t i = 0u; i < g2_evenhub_menu_count_20077366; i++) {
        if (g2_evenhub_menu_items_2036fb98[i].sub_count != 0u)
            menu_submenu_set_selected_4688ba(&g2_evenhub_menu_nodes_20378a5c[i],
                                             g2_evenhub_menu_items_2036fb98[i].checked);
    }
    g2_evenhub_menu_registered_20077367 = 1u;
    EHM_LOG(3, ehm_fn_apply, 359u, 0x0c800000u, "custom menu registered: %d items (%s)",
            g2_evenhub_menu_count_20077366, rebuild != 0u ? ehm_rebuild : ehm_create);
}

/* 0x4f3a20 (from evenhub_ui_event_handler exit) */
void evenhub_menu_exit_4f3a20(void)
{
    menu_clear_custom_463388(EHM_OWNER);
    evenhub_menu_req_reset_4f2b78();
    g2_evenhub_menu_count_20077366 = 0u;
    g2_evenhub_menu_registered_20077367 = 0u;
}
#endif

