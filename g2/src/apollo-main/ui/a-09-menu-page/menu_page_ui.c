/* Main menu page construction and event entry points, stock
 * D:\01_workspace\s200_ap510b_iar_git\app\gui\menu\menu_page.c.
 * Native 0x462ea8..0x46300d, 0x46302c..0x4631a9, 0x463204..0x46327d and 0x46327e..0x463b8d (Menu_ui_event_handler,
 * registry row 12 at ROM 0x6a4570, context RAM 0x20002ca8); literal pools 0x462f20..0x462f34,
 * 0x463010..0x463028, 0x4631ac..0x463200 and 0x463b90..0x463c64.
 *
 * Layout: root (W x 288, black) > list frame (W-16 x 288, 1 px white border, radius 6,
 * 19 px top/bottom padding) > scroll viewport (W-16 x 250, vertical scroll) > content
 * (W-16 x count*50+30) > rows (content-sized x 50, at y = 50*i) holding an icon at
 * (16,12) and a label at (52,10). W = widest label + 96, capped at 272 (211 is bumped to 212). */
#include "menu_page_private.h"
#include "../../include/g2_fw_version.h"

#define UI_EVENT_TYPE_INIT 2u
#define UI_EVENT_TYPE_DATA 3u
#define UI_EVENT_TYPE_KEY 4u
#define UI_EVENT_TYPE_EXIT 5u

#define MENU_KEY_SELECT 0x0au
#define MENU_KEY_DOWN 0x44u
#define MENU_KEY_UP 0x45u
#define MENU_KEY_ABSOLUTE 0x46u
#define MENU_KEY_EXIT 0x48u
#define MENU_INDEX_JUMP_EVENT 0xf0u

#define MENU_PAGE_ID 3u
#define DEVICE_ROLE_MASTER 1u
#define DEVICE_ROLE_SLAVE 2u

#define LV_SIZE_CONTENT 0x3fffffff
#define LV_OBJ_FLAG_SCROLLABLE 0x10u
#define LV_DIR_VER 0x0cu
#define LV_SCROLLBAR_MODE_OFF 0u
#define LV_LABEL_LONG_DOT 1u

extern void *audio_uart_page_43de82(void *parent);                          /* lv_obj_create */
extern void audio_uart_page_43ded4(void *obj, uint32_t flags);              /* add_flag */
extern void audio_uart_page_43dfa4(void *obj, uint32_t flags);              /* remove_flag */
extern void audio_uart_page_43f09a(void *obj, int32_t x, int32_t y);        /* set_pos */
extern void audio_uart_page_43f0e0(void *obj, int32_t x);                   /* set_x */
extern void audio_uart_page_43f142(void *obj, int32_t y);                   /* set_y */
extern void audio_uart_page_43f4c0(void *obj, int32_t w, int32_t h);        /* set_size */
extern void audio_uart_page_43f506(void *obj, int32_t w);                   /* set_width */
extern void audio_uart_page_43f568(void *obj, int32_t h);                   /* set_height */
extern void audio_uart_page_43f66c(void *obj);                              /* update_layout */
extern uint32_t audio_uart_page_44104c(uint32_t rgb);                       /* lv_color_hex */
extern void lv_obj_set_style_pad_top(void *obj, int32_t v, uint32_t selector); /* pad_top */
extern void lv_obj_set_style_pad_bottom(void *obj, int32_t v, uint32_t selector); /* pad_bottom */
extern void lv_obj_set_style_pad_left(void *obj, int32_t v, uint32_t selector); /* pad_left */
extern void lv_obj_set_style_pad_right(void *obj, int32_t v, uint32_t selector); /* pad_right */
extern void audio_uart_page_44127e(void *obj, uint32_t color, uint32_t selector); /* bg_color */
extern void audio_uart_page_44129e(void *obj, uint32_t opa, uint32_t selector);   /* bg_opa */
extern void audio_uart_page_4412ec(void *obj, uint32_t color, uint32_t selector); /* border_color */
extern void audio_uart_page_44130c(void *obj, uint32_t opa, uint32_t selector);   /* border_opa */
extern void lv_obj_set_style_border_width(void *obj, int32_t w, uint32_t selector);      /* border_width */
extern void audio_uart_page_4413ce(void *obj, uint32_t opa, uint32_t selector);   /* image_opa */
extern void audio_uart_page_44140e(void *obj, uint32_t color, uint32_t selector); /* text_color */
extern void audio_uart_page_44143e(void *obj, uint32_t font, uint32_t selector);  /* text_font */
extern void lv_obj_set_style_radius(void *obj, int32_t r, uint32_t selector);      /* radius */
extern void style_prop_2d_441478(void *obj, uint32_t value, uint32_t selector);   /* style prop 0x2d */
extern uint32_t audio_uart_page_44e368(void *obj, uint32_t mode);           /* scrollbar_mode */
extern uint32_t audio_uart_page_44e3ca(void *obj, uint32_t dir);            /* scroll_dir */
extern void audio_uart_lv_scroll_to_y_44ea04(void *obj, int32_t y, uint32_t animated);
extern uint32_t audio_uart_lv_style_unlink_450500(void *obj, void *arg);    /* anim/style detach */
extern int32_t locale_language_index_44368e(void);
extern int32_t audio_uart_text_line_width_489934(const char *text, uint32_t length,
                                                 const void *font, int32_t letter_spacing);
extern void *audio_uart_page_498668(void *parent);                          /* lv_image_create */
extern void audio_uart_page_498680(void *obj, const void *src);             /* image_set_src */
extern void *audio_uart_page_499416(void *parent);                          /* lv_label_create */
extern const char *audio_uart_page_49942e(void *obj, const char *text);     /* label_set_text */
extern void *audio_uart_page_layout_499678(void *obj, uint32_t mode);       /* label_set_long_mode */
extern uint32_t display_driver_uled_mode_45a568(void);                      /* device role */
extern void audio_uart_master_display_refresh(uint32_t id, const void *payload, uint16_t length,
                                              uint32_t extra);              /* 0x464bb2 */
extern void audio_system_alert_close_464c36(uint32_t app, uint32_t payload, uint32_t len,
                                            uint32_t context);

static const char menu_module_tag[] = "menu.page"; /* ROM 0x78b5b8 */
static const char menu_source_file[] =
    G2_STOCK_ROOT "\\app\\gui\\menu\\menu_page.c"; /* ROM 0x70ca64 */
static const char reflash_fn[] = "Menu_ReflashEventHandler"; /* ROM 0x76e130 */
static const char ui_fn[] = "Menu_ui_event_handler"; /* ROM 0x779724 */

static const char animating_msg[] = "menu_is_animating ,push event to fifo,code = %d"; /* ROM 0x735714 */
static const char animating_msg_s[] =
    "[menu.page]menu_is_animating ,push event to fifo,code = %d"; /* ROM 0x7164d4 */
static const char unknown_msg[] = "unknown menu event code: %d"; /* ROM 0x76e0dc */
static const char unknown_msg_s[] = "[menu.page]unknown menu event code: %d"; /* ROM 0x74b43c */
static const char jump_msg[] =
    "MENU_INDEX_JUMP_EVENT, jump to the corresponding page, index = %d"; /* ROM 0x703b98 */
static const char jump_msg_s[] =
    "[menu.page]MENU_INDEX_JUMP_EVENT, jump to the corresponding page, index = %d"; /* ROM 0x6ee508 */
static const char init_msg[] = "menu_page UI_EVENT_TYPE_INIT"; /* ROM 0x762450 */
static const char init_msg_s[] = "[menu.page]menu_page UI_EVENT_TYPE_INIT"; /* ROM 0x74b48c */
static const char default_msg[] = "use default menu items"; /* ROM 0x77973c */
static const char default_msg_s[] = "[menu.page]use default menu items"; /* ROM 0x756a98 */
static const char ext_msg[] = "use ext menu items"; /* ROM 0x7812a0 */
static const char ext_msg_s[] = "[menu.page]use ext menu items"; /* ROM 0x762470 */
#if !G2_FW_AT_LEAST(2, 2, 9, 22) /* 8.4 init-only logs; the 922 handler builds rows in 0x4673ca */
static const char width_msg[] = "container_width == 211"; /* ROM 0x779754 */
static const char width_msg_s[] = "[menu.page]container_width == 211"; /* ROM 0x756abc */
static const char content_msg[] = "menu_content_container initialized: Y=0, height=%d"; /* ROM 0x72ad50 */
static const char content_msg_s[] =
    "[menu.page]menu_content_container initialized: Y=0, height=%d"; /* ROM 0x70cc24 */
static const char height_msg[] = "Content height set to: %d pixels (items: %d * %d)"; /* ROM 0x72ad84 */
static const char height_msg_s[] =
    "[menu.page]Content height set to: %d pixels (items: %d * %d)"; /* ROM 0x70cc64 */
static const char state_msg[] =
    "Initial state: selected_index=%d (%s), scroll_offset=%d, scroll=%d"; /* ROM 0x703bdc */
static const char state_msg_s[] =
    "[menu.page]Initial state: selected_index=%d (%s), scroll_offset=%d, scroll=%d"; /* ROM 0x6ee558 */
static const char done_msg[] = "Menu initialization complete:"; /* ROM 0x762490 */
static const char done_msg_s[] = "[menu.page]Menu initialization complete:"; /* ROM 0x7401b4 */
static const char container_msg[] = "- Container: 225x260, Content height: %d"; /* ROM 0x7401e0 */
static const char container_msg_s[] = "[menu.page]- Container: 225x260, Content height: %d"; /* ROM 0x72adb8 */
static const char items_msg[] = "- Items: %d, Height: %d each"; /* ROM 0x7624b0 */
static const char items_msg_s[] = "[menu.page]- Items: %d, Height: %d each"; /* ROM 0x74b4b4 */
static const char initial_msg[] = "- Initial: selected=%d, scroll_offset=%d"; /* ROM 0x74020c */
static const char initial_msg_s[] = "[menu.page]- Initial: selected=%d, scroll_offset=%d"; /* ROM 0x72adec */
#endif
static const char exit_msg[] = "menu DISPLAY_EXIT"; /* ROM 0x7812b4 */
static const char exit_msg_s[] = "[menu.page]menu DISPLAY_EXIT"; /* ROM 0x7624d0 */
static const char reset_msg[] = "Reset menu_content_container Y to 0"; /* ROM 0x756ae0 */
static const char reset_msg_s[] = "[menu.page]Reset menu_content_container Y to 0"; /* ROM 0x735744 */

static const char *menu_item_text(int32_t i)
{
    if (g2_menu_display_items[i].app_type == 0u)
        return MENU_ITEM_TR(i);
    return g2_menu_display_items[i].text;
}

/* Row icon (child 0): the item image, or a 20x20 grey rounded default.
 * 2.2.9.22 0x466868: same code with 0x48-byte rows (sizeof g2_menu_page_item_t). */
void *menu_item_icon_create_462ea8(void *parent, int32_t index)
{
    void *img = audio_uart_page_498668(parent);
    if (g2_menu_display_items[index].icon == NULL) {
        audio_uart_page_43f506(img, 20);
        audio_uart_page_43f568(img, 20);
        audio_uart_page_44127e(img, audio_uart_page_44104c(0x444444u), 0u);
        audio_uart_page_44129e(img, 0xffu, 0u);
        lv_obj_set_style_radius(img, 4, 0u);
    } else {
        audio_uart_page_498680(img, g2_menu_display_items[index].icon);
        audio_uart_page_43f0e0(img, 16);
        audio_uart_page_43f142(img, 12);
        audio_uart_page_4413ce(img, 0x20u, 0u);
    }
    return img;
}

/* Turns a navigation key into a 6-byte menu event for page 3 (delivered back through
 * UI_EVENT_TYPE_DATA). Byte 2 carries +1/-1 for down/up. Stock also loads
 * context->+0x10 at 0x462f80 and discards it. */
#if G2_FW_AT_LEAST(2, 2, 9, 22)
extern uint8_t menu_sub_state_loading_466e1a(void);
static const char key_fn[] = "MenuEventHandler"; /* 2.2.9.22 ROM 0x7aa830 */
#endif

/* 2.3.0.24 0x4629f4: same code, line 2360. */
int32_t menu_key_event_send_462f38(uint32_t key, const void *context)
{
    uint8_t event[6];

    if (g2_menu_anim_in_progress != 0u)
        return 0;
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    /* 2.2.9.22 0x466e58: navigation keys are dropped while the open sub-menu row is loading,
     * and down/up/unknown keys return 0. */
    if (menu_sub_state_loading_466e1a() != 0u &&
        (key == MENU_KEY_DOWN || key == MENU_KEY_UP || key == MENU_KEY_ABSOLUTE || key == MENU_KEY_SELECT)) {
        /* 2.2.9.22 ROM 0x74ef78 / 0x737f7c */
        MENU_LOG(4u, key_fn, G2_FW_SINCE(2, 3, 2, 14, 2395u, G2_FW_SINCE(2, 3, 0, 24, 2360u, G2_FW_SINCE(2, 2, 10, 10, 2338u, 2339u))), 0x10400000u, "menu input dropped: loading in progress, code=%d",
                 "[menu.page]menu input dropped: loading in progress, code=%d", key);
        return 0;
    }
#endif
    if (key == MENU_KEY_DOWN) {
        event[0] = 0u;
        event[1] = MENU_KEY_DOWN;
        event[2] = 1u;
        event[3] = 0u;
        event[4] = 0u;
        event[5] = 0u;
        audio_uart_master_display_refresh(MENU_PAGE_ID, event, sizeof event, 0u);
        return G2_FW_SINCE(2, 2, 9, 22, 0, (int32_t)key); /* before 922: the callee's undefined r0 */
    }
    if (key == MENU_KEY_UP) {
        (void)*(const volatile uint32_t *)(const void *)((const uint8_t *)context + 0x10u);
        event[0] = 0u;
        event[1] = MENU_KEY_UP;
        event[2] = 0xffu;
        event[3] = 0u;
        event[4] = 0u;
        event[5] = 0u;
        audio_uart_master_display_refresh(MENU_PAGE_ID, event, sizeof event, 0u);
        return G2_FW_SINCE(2, 2, 9, 22, 0, (int32_t)key);
    }
    if (key == MENU_KEY_SELECT) {
        event[0] = 0u;
        event[1] = MENU_KEY_SELECT;
        event[2] = 0u;
        event[3] = 0u;
        event[4] = 0u;
        event[5] = 0u;
        audio_uart_master_display_refresh(MENU_PAGE_ID, event, sizeof event, 0u);
        return 1;
    }
    if (key == MENU_KEY_EXIT) {
        event[0] = 0u;
        event[1] = MENU_KEY_EXIT;
        event[2] = 0u;
        event[3] = 0u;
        event[4] = 0u;
        event[5] = 0u;
        audio_uart_master_display_refresh(MENU_PAGE_ID, event, sizeof event, 0u);
        return 1;
    }
    return G2_FW_SINCE(2, 2, 9, 22, 0, (int32_t)key);
}

/* Native 0x463204..0x46327d: key callback with no TSV row and no direct reference found
 * (no BL and no 0x463205 literal in the image). Only the master forwards menu keys. */
uint32_t menu_key_handler_463204(uint32_t unused0, uint32_t unused1, uint32_t key,
                                 const void *context)
{
    (void)unused0;
    (void)unused1;
    if (key == MENU_KEY_DOWN || key == MENU_KEY_UP || key == MENU_KEY_SELECT || key == MENU_KEY_EXIT) {
        if (display_driver_uled_mode_45a568() == DEVICE_ROLE_SLAVE)
            return 1u;
        (void)menu_key_event_send_462f38(key, context);
    }
    return 1u;
}

#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* ---- 2.2.9.22 Menu_ReflashEventHandler 0x466fcc..0x467318 ---- */
typedef struct {
    void *image; /* +0x00 lv_image (generic_animation) */
} g2_menu_generic_anim_922_t;
extern g2_menu_generic_anim_922_t *g2_menu_loading_anim_922; /* RAM 0x200769fc */
extern uint8_t g2_menu_view_flag_922;                        /* RAM 0x20077391 */
extern uint32_t g2_menu_view_mode_922;                       /* RAM 0x20076a04 */
extern uint32_t generic_animation_get_frame_463fa4(const void *anim);       /* 922 0x4697e0 */
extern void generic_animation_set_frame_463f5c(void *anim, uint32_t frame); /* 922 0x469798 */
extern void menu_apply_result_4682bc(uint32_t req, uint8_t done, uint8_t err_index, uint8_t on,
                                     uint8_t parent, uint8_t child);
extern void menu_leave_submenu_468cc0(void);
extern void menu_refresh_custom_468d8c(void);
extern uint32_t audio_terminal_ui_object_valid_43e2ea(void *obj); /* lv_obj_is_valid */

static const char result_len_msg[] = "MENU_PKT_ITEM_RESULT: bad len %d"; /* 922 ROM 0x77e194 */
static const char result_len_msg_s[] = "[menu.page]MENU_PKT_ITEM_RESULT: bad len %d"; /* 922 ROM 0x765f34 */
static const char case0_len_msg[] = "menu reflash case0: bad len %d"; /* 922 ROM 0x78a2c8 */
static const char case0_len_msg_s[] = "[menu.page]menu reflash case0: bad len %d"; /* 922 ROM 0x765f60 */
static const char case1_len_msg[] = "menu reflash case1: bad len %d"; /* 922 ROM 0x78a2e8 */
static const char case1_len_msg_s[] = "[menu.page]menu reflash case1: bad len %d"; /* 922 ROM 0x765f8c */

/* Packet types: 0 = key {0, code, arg, ...} (6+ bytes), 1 = jump {1, 0xf0, le32 index},
 * 2 = sub-menu item result {2, le32 req, done, err_index, [on], [parent, child]} (7+ bytes),
 * 3 = loading-animation frame sync {3, frame} from the master.
 * 2.3.0.24 0x462b68: same code, lines 2499..2587. */
int32_t menu_reflash_event_handler_46302c(const uint8_t *data, uint32_t len)
{
    if (data == NULL || len == 0u)
        return 0;
    switch (data[0]) {
    case 2u: {
        if (len < 7u) {
            MENU_LOG(1u, reflash_fn, G2_FW_SINCE(2, 3, 2, 14, 2534u, G2_FW_SINCE(2, 3, 0, 24, 2499u, G2_FW_SINCE(2, 2, 10, 10, 2477u, 2478u))), 0x4400000u, result_len_msg, result_len_msg_s, len);
            return 0;
        }
        const uint32_t req = (uint32_t)data[1] | ((uint32_t)data[2] << 8) | ((uint32_t)data[3] << 16) |
                             ((uint32_t)data[4] << 24);
        const uint8_t on = (len >= 8u && data[7] != 0u) ? 1u : 0u;
        const uint8_t parent = len >= 10u ? data[8] : 0xffu;
        const uint8_t child = len >= 10u ? data[9] : 0xffu;
        const uint8_t done = data[5] != 0u ? 1u : 0u;
        menu_apply_result_4682bc(req, done, data[6], on, parent, child);
        return 0;
    }
    case 3u:
        if (len < 2u)
            return 0;
        if (display_driver_uled_mode_45a568() != DEVICE_ROLE_MASTER && g2_menu_loading_anim_922 != NULL &&
            audio_terminal_ui_object_valid_43e2ea(g2_menu_loading_anim_922->image) != 0u) {
            const uint8_t frame = data[1];
            if (generic_animation_get_frame_463fa4(g2_menu_loading_anim_922) != frame)
                generic_animation_set_frame_463f5c(g2_menu_loading_anim_922, frame);
        }
        return 0;
    case 0u: {
        if (len < 6u) {
            MENU_LOG(2u, reflash_fn, G2_FW_SINCE(2, 3, 2, 14, 2566u, G2_FW_SINCE(2, 3, 0, 24, 2531u, G2_FW_SINCE(2, 2, 10, 10, 2509u, 2510u))), 0x8400000u, case0_len_msg, case0_len_msg_s, len);
            return 0;
        }
        const uint8_t code = data[1];
        const uint8_t arg = data[2];
        if (g2_menu_anim_in_progress != 0u) {
            MENU_LOG(3u, reflash_fn, G2_FW_SINCE(2, 3, 2, 14, 2572u, G2_FW_SINCE(2, 3, 0, 24, 2537u, G2_FW_SINCE(2, 2, 10, 10, 2515u, 2516u))), 0xc400000u, animating_msg, animating_msg_s, code);
            (void)menu_event_fifo_push_460242(data + 1, 5u);
            return 0;
        }
        switch (code) {
        case MENU_KEY_SELECT:
            menu_inject_event_461620(2u);
            break;
        case MENU_KEY_DOWN:
            menu_inject_event_461620(1u);
            break;
        case MENU_KEY_UP:
            menu_inject_event_461620(0u);
            break;
        case MENU_KEY_ABSOLUTE:
            menu_inject_event_absolute_462594(arg);
            break;
        case MENU_KEY_EXIT:
            if (g2_menu_view_flag_922 != 0u && g2_menu_view_mode_922 == 1u)
                menu_leave_submenu_468cc0();
            else if (display_driver_uled_mode_45a568() == DEVICE_ROLE_MASTER)
                audio_system_alert_close_464c36(MENU_PAGE_ID, 0u, 0u, 0u);
            break;
        default:
            MENU_LOG(2u, reflash_fn, G2_FW_SINCE(2, 3, 2, 14, 2604u, G2_FW_SINCE(2, 3, 0, 24, 2569u, G2_FW_SINCE(2, 2, 10, 10, 2547u, 2548u))), 0x8400000u, unknown_msg, unknown_msg_s, code);
            break;
        }
        break;
    }
    case 1u: {
        if (len < 6u) {
            MENU_LOG(2u, reflash_fn, G2_FW_SINCE(2, 3, 2, 14, 2611u, G2_FW_SINCE(2, 3, 0, 24, 2576u, G2_FW_SINCE(2, 2, 10, 10, 2554u, 2555u))), 0x8400000u, case1_len_msg, case1_len_msg_s, len);
            return 0;
        }
        const uint32_t index = (uint32_t)data[2] | ((uint32_t)data[3] << 8) | ((uint32_t)data[4] << 16) |
                               ((uint32_t)data[5] << 24);
        if (data[1] == MENU_INDEX_JUMP_EVENT) {
            MENU_LOG(4u, reflash_fn, G2_FW_SINCE(2, 3, 2, 14, 2622u, G2_FW_SINCE(2, 3, 0, 24, 2587u, G2_FW_SINCE(2, 2, 10, 10, 2565u, 2566u))), 0x10400000u, jump_msg, jump_msg_s, index);
            menu_refresh_custom_468d8c();
            if (g2_menu_view_flag_922 == 0u)
                menu_jump_to_item_instant_462a7c((int32_t)index);
        }
        break;
    }
    default:
        break;
    }
    return 0;
}
#else
/* Data event: {0, code, arg, ...} key codes, or {1, 0xf0, index} jump requests. While an
 * animation runs the 5 bytes after the type byte are queued in the menu FIFO. */
int32_t menu_reflash_event_handler_46302c(const uint8_t *data, uint32_t len)
{
    if (len == 0u)
        return 0;
    if (data[0] == 0u) {
        const uint8_t code = data[1];
        const uint8_t arg = data[2];
        if (g2_menu_anim_in_progress != 0u) {
            MENU_LOG(3u, reflash_fn, 0x60du, 0xc400000u, animating_msg, animating_msg_s, code);
            (void)menu_event_fifo_push_460242(data + 1, 5u);
            return 0;
        }
        switch (code) {
        case MENU_KEY_SELECT:
            menu_inject_event_461620(2u);
            break;
        case MENU_KEY_DOWN:
            menu_inject_event_461620(1u);
            break;
        case MENU_KEY_UP:
            menu_inject_event_461620(0u);
            break;
        case MENU_KEY_ABSOLUTE:
            menu_inject_event_absolute_462594(arg);
            break;
        case MENU_KEY_EXIT:
            if (display_driver_uled_mode_45a568() == DEVICE_ROLE_MASTER)
                audio_system_alert_close_464c36(MENU_PAGE_ID, 0u, 0u, 0u);
            break;
        default:
            MENU_LOG(2u, reflash_fn, 0x629u, 0x8400000u, unknown_msg, unknown_msg_s, code);
            break;
        }
    } else if (data[0] == 1u) {
        const uint8_t index = data[2];
        if (data[1] == MENU_INDEX_JUMP_EVENT) {
            MENU_LOG(4u, reflash_fn, 0x633u, 0x10400000u, jump_msg, jump_msg_s, index);
            menu_jump_to_item_instant_462a7c(index);
        }
    }
    return 0;
}
#endif

#if !G2_FW_AT_LEAST(2, 2, 9, 22) /* 922: Menu_ui_event_handler 0x468f2c below */
static void menu_page_init(void *parent)
{
    MENU_LOG(4u, ui_fn, 0x673u, 0x10000000u, init_msg, init_msg_s);
    menu_page_mutex_init_460178();
    menu_page_mutex_lock_46018e();
    if (g2_menu_use_ext_items == 0) {
        MENU_LOG(3u, ui_fn, 0x677u, 0xc000000u, default_msg, default_msg_s);
        g2_menu_item_count = G2_MENU_DEFAULT_ITEM_COUNT;
        (void)audio_queue_copy_bytes(g2_menu_display_items, g2_menu_builtin_apps,
                                     sizeof g2_menu_builtin_apps);
    } else {
        MENU_LOG(3u, ui_fn, 0x67bu, 0xc000000u, ext_msg, ext_msg_s);
        g2_menu_item_count = g2_menu_ext_item_count;
        (void)audio_queue_copy_bytes(g2_menu_display_items, g2_menu_page_items,
                                     (uint32_t)g2_menu_ext_item_count * sizeof(g2_menu_page_item_t));
    }
    menu_page_mutex_unlock_4601ea();
    (void)locale_language_index_44368e();

    const void *font = (const void *)(uintptr_t)audio_uart_ring_secondary_head_cell;
    int32_t width = 0;
    for (int32_t i = 0; i < g2_menu_item_count; i++) {
        const char *text = menu_item_text(i);
        const int32_t w = audio_uart_text_line_width_489934(text, g2_log_module_length(text), font, 0);
        if (width < w)
            width = w;
    }
    width += 0x60;
    if (width > 0x110)
        width = 0x110;
    if (width == 0xd3) {
        MENU_LOG(3u, ui_fn, 0x6a2u, 0xc000000u, width_msg, width_msg_s);
        width = 0xd4;
    }
    const int32_t label_width = width - 0x60;

    g2_menu_focus_anim_obj = audio_uart_page_43de82(parent);
    audio_uart_page_43f506(g2_menu_focus_anim_obj, width);
    audio_uart_page_43f568(g2_menu_focus_anim_obj, 0x120);
    audio_uart_page_43f0e0(g2_menu_focus_anim_obj, 0);
    audio_uart_page_43f142(g2_menu_focus_anim_obj, 0);
    audio_uart_page_43ded4(g2_menu_focus_anim_obj, 0x50000u);
    audio_uart_page_43dfa4(g2_menu_focus_anim_obj, 0x2004u);
    (void)audio_uart_page_44e368(g2_menu_focus_anim_obj, LV_SCROLLBAR_MODE_OFF);
    audio_uart_page_44127e(g2_menu_focus_anim_obj, audio_uart_page_44104c(0u), 0u);
    audio_uart_page_44129e(g2_menu_focus_anim_obj, 0xffu, 0u);
    audio_uart_page_4412ec(g2_menu_focus_anim_obj, audio_uart_page_44104c(0u), 0u);
    lv_obj_set_style_border_width(g2_menu_focus_anim_obj, 0, 0u);
    style_pad_all_460128(g2_menu_focus_anim_obj, 0, 0u);
#if G2_FW_AT_LEAST(2, 2, 7, 14)
    /* 2.2.7.14 Menu_ui_event_handler (0x463606): square corners on the
     * focus object (0x463892), and every log from here on moves down a line. */
    lv_obj_set_style_radius(g2_menu_focus_anim_obj, 0, 0u);
#endif

    g2_menu_frame_obj = audio_uart_page_43de82(g2_menu_focus_anim_obj);
    audio_uart_page_43f506(g2_menu_frame_obj, width - 0x10);
    audio_uart_page_43f568(g2_menu_frame_obj, 0x120);
    if (display_driver_uled_mode_45a568() == DEVICE_ROLE_MASTER)
        audio_uart_page_43f0e0(g2_menu_frame_obj, 0);
    else if (display_driver_uled_mode_45a568() == DEVICE_ROLE_SLAVE)
        audio_uart_page_43f0e0(g2_menu_frame_obj, 0x10);
    audio_uart_page_43f142(g2_menu_frame_obj, 0);
    (void)audio_uart_page_44e368(g2_menu_frame_obj, LV_SCROLLBAR_MODE_OFF);
    audio_uart_page_43dfa4(g2_menu_frame_obj, LV_OBJ_FLAG_SCROLLABLE);
    audio_uart_page_44129e(g2_menu_frame_obj, 0u, 0u);
    lv_obj_set_style_radius(g2_menu_frame_obj, 6, 0u);
    audio_uart_page_4412ec(g2_menu_frame_obj, audio_uart_page_44104c(0xffffffu), 0u);
    lv_obj_set_style_border_width(g2_menu_frame_obj, 1, 0u);
    audio_uart_page_44130c(g2_menu_frame_obj, 0xffu, 0u);
    style_prop_2d_441478(g2_menu_frame_obj, 1u, 0u);
    lv_obj_set_style_pad_top(g2_menu_frame_obj, 0x13, 0u);
    lv_obj_set_style_pad_bottom(g2_menu_frame_obj, 0x13, 0u);
    lv_obj_set_style_pad_left(g2_menu_frame_obj, 0, 0u);
    lv_obj_set_style_pad_right(g2_menu_frame_obj, 0, 0u);

    g2_menu_list_obj = audio_uart_page_43de82(g2_menu_frame_obj);
    audio_uart_page_43f506(g2_menu_list_obj, width - 0x10);
    audio_uart_page_43f568(g2_menu_list_obj, 0xfa);
    audio_uart_page_43f09a(g2_menu_list_obj, 0, 0);
    (void)audio_uart_page_44e3ca(g2_menu_list_obj, LV_DIR_VER);
    (void)audio_uart_page_44e368(g2_menu_list_obj, LV_SCROLLBAR_MODE_OFF);
    audio_uart_page_44129e(g2_menu_list_obj, 0u, 0u);
    lv_obj_set_style_border_width(g2_menu_list_obj, 0, 0u);
    style_pad_all_460128(g2_menu_list_obj, 0, 0u);
    style_prop_2d_441478(g2_menu_list_obj, 1u, 0u);

    g2_menu_content_container = audio_uart_page_43de82(g2_menu_list_obj);
    const int32_t content_height = g2_menu_item_height * g2_menu_item_count + 0x1e;
    audio_uart_page_43f506(g2_menu_content_container, width - 0x10);
    audio_uart_page_43f568(g2_menu_content_container, content_height);
    audio_uart_page_43f0e0(g2_menu_content_container, 0);
    audio_uart_page_43f142(g2_menu_content_container, 0);
    audio_uart_page_44129e(g2_menu_content_container, 0u, 0u);
    lv_obj_set_style_border_width(g2_menu_content_container, 0, 0u);
    style_pad_all_460128(g2_menu_content_container, 0, 0u);
    audio_uart_page_43dfa4(g2_menu_content_container, LV_OBJ_FLAG_SCROLLABLE);
    (void)audio_uart_lv_style_unlink_450500(g2_menu_content_container, NULL);
    MENU_LOG(4u, ui_fn, G2_FW_SINCE(2, 2, 7, 14, 0x6f1u, 0x6f0u), 0x10400000u, content_msg, content_msg_s, content_height);
    MENU_LOG(4u, ui_fn, G2_FW_SINCE(2, 2, 7, 14, 0x6f4u, 0x6f3u), 0x10c00000u, height_msg, height_msg_s, content_height,
             g2_menu_item_count, g2_menu_item_height);

    for (int32_t i = 0; i < g2_menu_item_count; i++) {
        g2_menu_item_objs[i] = audio_uart_page_43de82(g2_menu_content_container);
        style_pad_all_460128(g2_menu_item_objs[i], 0, 0u);
        audio_uart_page_43f4c0(g2_menu_item_objs[i], LV_SIZE_CONTENT, g2_menu_item_height);
        audio_uart_page_43f0e0(g2_menu_item_objs[i], 10);
        audio_uart_page_43f142(g2_menu_item_objs[i], g2_menu_item_height * i);
        audio_uart_page_44127e(g2_menu_item_objs[i], audio_uart_page_44104c(0u), 0u);
        audio_uart_page_44129e(g2_menu_item_objs[i], 0u, 0u);
        lv_obj_set_style_border_width(g2_menu_item_objs[i], 0, 0u);
        audio_uart_page_43dfa4(g2_menu_item_objs[i], LV_OBJ_FLAG_SCROLLABLE);

        void *row = g2_menu_item_objs[i];
        (void)menu_item_icon_create_462ea8(row, i);
        void *label = audio_uart_page_499416(row);
        audio_uart_page_43f506(label, label_width);
        audio_uart_page_43f568(label, *(const int32_t *)(const void *)((const uint8_t *)font + 0xc));
        audio_uart_page_43f0e0(label, 0x34);
        audio_uart_page_43f142(label, 10);
        if (g2_menu_display_items[i].app_type == 0u)
            (void)audio_uart_page_49942e(label, MENU_ITEM_TR(i));
        else
            (void)audio_uart_page_49942e(label, g2_menu_display_items[i].text);
        (void)audio_uart_page_layout_499678(label, LV_LABEL_LONG_DOT);
        audio_uart_page_44143e(label, audio_uart_ring_secondary_head_cell, 0u);
        audio_uart_page_44140e(label, audio_uart_page_44104c(0x444444u), 0u);
    }

    g2_menu_current_index = 0;
    g2_menu_scroll_offset = 0;
    audio_uart_page_43f66c(g2_menu_focus_anim_obj);
    const int32_t target = menu_calculate_scroll_position_for_item_460d6c(g2_menu_current_index);
    MENU_LOG(4u, ui_fn, G2_FW_SINCE(2, 2, 7, 14, 0x721u, 0x720u), 0x11000000u, state_msg, state_msg_s, g2_menu_current_index,
             MENU_ITEM_TR(g2_menu_current_index), g2_menu_scroll_offset, target);
    audio_uart_lv_scroll_to_y_44ea04(g2_menu_list_obj, target, 0u);
    menu_update_item_styles_462db6();
    menu_item_styles_hook_462db4();
    MENU_LOG(4u, ui_fn, G2_FW_SINCE(2, 2, 7, 14, 0x729u, 0x728u), 0x10000000u, done_msg, done_msg_s);
    MENU_LOG(4u, ui_fn, G2_FW_SINCE(2, 2, 7, 14, 0x72au, 0x729u), 0x10400000u, container_msg, container_msg_s, content_height);
    MENU_LOG(4u, ui_fn, G2_FW_SINCE(2, 2, 7, 14, 0x72bu, 0x72au), 0x10800000u, items_msg, items_msg_s, g2_menu_item_count,
             g2_menu_item_height);
    MENU_LOG(4u, ui_fn, G2_FW_SINCE(2, 2, 7, 14, 0x72cu, 0x72bu), 0x10800000u, initial_msg, initial_msg_s, g2_menu_current_index,
             g2_menu_scroll_offset);
    *(void **)(void *)(audio_uart_registry_context_20002ca8 + 4u) = g2_menu_focus_anim_obj;
}
#endif

#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* ---- 2.2.9.22 stage M5a: level builder (split out of Menu_ui_event_handler) ---- */
extern void lv_obj_set_style_outline_width(void *obj, int32_t v, uint32_t selector); /* 922 0x441a7e */
extern void lv_obj_set_style_shadow_width(void *obj, int32_t v, uint32_t selector);  /* 922 0x441aca */

void *g2_menu_row_slot_objs_922[G2_MENU_ITEM_MAX];  /* RAM 0x20073330 */
void *g2_menu_row_extra_imgs_922[G2_MENU_ITEM_MAX]; /* RAM 0x200733d0 */
int32_t g2_menu_box_width_922;                      /* RAM 0x20076a18 */

static const char build_fn[] = "menu_build_level_objects"; /* 2.2.9.22 ROM 0x79687c */
static const char build_msg[] =
    "menu_build_level_objects: items=%d, box_w=%d, sel=%d, off=%d"; /* 2.2.9.22 ROM 0x72d1d0 */
static const char build_msg_s[] =
    "[menu.page]menu_build_level_objects: items=%d, box_w=%d, sel=%d, off=%d"; /* 2.2.9.22 ROM 0x719c04 */

/* 2.2.9.22 0x4668ec: a 40 x row-height slot at the row's right edge (x + width - 40). */
void *menu_row_slot_create_4668ec(void *row, int32_t x, int32_t width)
{
    void *obj = audio_uart_page_43de82(row);
    audio_uart_page_43f4c0(obj, 40, g2_menu_item_height);
    audio_uart_page_43f0e0(obj, width + x - 40);
    audio_uart_page_43f142(obj, 0);
    audio_uart_page_44129e(obj, 0u, 0u);
    lv_obj_set_style_border_width(obj, 0, 0u);
    lv_obj_set_style_outline_width(obj, 0, 0u);
    lv_obj_set_style_shadow_width(obj, 0, 0u);
    style_pad_all_460128(obj, 0, 0u);
    lv_obj_set_style_radius(obj, 0, 0u);
    audio_uart_page_43dfa4(obj, LV_OBJ_FLAG_SCROLLABLE);
    audio_uart_page_43dfa4(obj, 2u); /* LV_OBJ_FLAG_CLICKABLE */
    return obj;
}

/* 2.2.9.22 0x4673ca: frame, viewport, content and rows of the current level under parent
 * (the root 0x200769bc). Same layout as the 2.2.8.4 init, except:
 * - the box width is rounded up to even and kept in 0x20076a18;
 * - the frame has clip_corner 0;
 * - the content logs are gone;
 * - a row without an icon gets a hidden 0x0 placeholder (so the label stays child 1), and
 *   its label sits at x=16;
 * - every row gets a right-hand slot (0x4668ec).
 * The caller sets the current index and scroll offset.
 * 2.3.0.24 0x462f66: same code, line 2804. */
void menu_build_level_objects_4673ca(void *parent)
{
    int32_t width = 0;
    for (int32_t i = 0; i < g2_menu_item_count; i++) {
        const char *text = menu_item_text(i);
        const int32_t w = audio_uart_text_line_width_489934(
            text, g2_log_module_length(text),
            (const void *)(uintptr_t)audio_uart_ring_secondary_head_cell, 0);
        if (width < w)
            width = w;
    }
    width += 0x60;
    if (width >= 0x111)
        width = 0x110;
    width = (width + 1) & ~1;
    const int32_t label_width = width - 0x60;
    g2_menu_box_width_922 = width;

    g2_menu_frame_obj = audio_uart_page_43de82(parent);
    audio_uart_page_43f506(g2_menu_frame_obj, width - 0x10);
    audio_uart_page_43f568(g2_menu_frame_obj, 0x120);
    if (display_driver_uled_mode_45a568() == DEVICE_ROLE_MASTER)
        audio_uart_page_43f0e0(g2_menu_frame_obj, 0);
    else if (display_driver_uled_mode_45a568() == DEVICE_ROLE_SLAVE)
        audio_uart_page_43f0e0(g2_menu_frame_obj, 0x10);
    audio_uart_page_43f142(g2_menu_frame_obj, 0);
    (void)audio_uart_page_44e368(g2_menu_frame_obj, LV_SCROLLBAR_MODE_OFF);
    audio_uart_page_43dfa4(g2_menu_frame_obj, LV_OBJ_FLAG_SCROLLABLE);
    audio_uart_page_44129e(g2_menu_frame_obj, 0u, 0u);
    lv_obj_set_style_radius(g2_menu_frame_obj, 6, 0u);
    audio_uart_page_4412ec(g2_menu_frame_obj, audio_uart_page_44104c(0xffffffu), 0u);
    lv_obj_set_style_border_width(g2_menu_frame_obj, 1, 0u);
    audio_uart_page_44130c(g2_menu_frame_obj, 0xffu, 0u);
    style_prop_2d_441478(g2_menu_frame_obj, 0u, 0u);
    lv_obj_set_style_pad_top(g2_menu_frame_obj, 0x13, 0u);
    lv_obj_set_style_pad_bottom(g2_menu_frame_obj, 0x13, 0u);
    lv_obj_set_style_pad_left(g2_menu_frame_obj, 0, 0u);
    lv_obj_set_style_pad_right(g2_menu_frame_obj, 0, 0u);

    g2_menu_list_obj = audio_uart_page_43de82(g2_menu_frame_obj);
    audio_uart_page_43f506(g2_menu_list_obj, width - 0x10);
    audio_uart_page_43f568(g2_menu_list_obj, 0xfa);
    audio_uart_page_43f09a(g2_menu_list_obj, 0, 0);
    (void)audio_uart_page_44e3ca(g2_menu_list_obj, LV_DIR_VER);
    (void)audio_uart_page_44e368(g2_menu_list_obj, LV_SCROLLBAR_MODE_OFF);
    audio_uart_page_44129e(g2_menu_list_obj, 0u, 0u);
    lv_obj_set_style_border_width(g2_menu_list_obj, 0, 0u);
    style_pad_all_460128(g2_menu_list_obj, 0, 0u);
    style_prop_2d_441478(g2_menu_list_obj, G2_FW_SINCE(2, 2, 10, 10, 0u, 1u), 0u); /* 2.2.10.10 0x467900: clip_corner 0 */

    g2_menu_content_container = audio_uart_page_43de82(g2_menu_list_obj);
    const int32_t content_height = g2_menu_item_height * g2_menu_item_count + 0x1e;
    audio_uart_page_43f506(g2_menu_content_container, width - 0x10);
    audio_uart_page_43f568(g2_menu_content_container, content_height);
    audio_uart_page_43f0e0(g2_menu_content_container, 0);
    audio_uart_page_43f142(g2_menu_content_container, 0);
    audio_uart_page_44129e(g2_menu_content_container, 0u, 0u);
    lv_obj_set_style_border_width(g2_menu_content_container, 0, 0u);
    style_pad_all_460128(g2_menu_content_container, 0, 0u);
    audio_uart_page_43dfa4(g2_menu_content_container, LV_OBJ_FLAG_SCROLLABLE);
    (void)audio_uart_lv_style_unlink_450500(g2_menu_content_container, NULL);

    audio_uart_buffer_zero(g2_menu_row_slot_objs_922, sizeof g2_menu_row_slot_objs_922, 0u);
    audio_uart_buffer_zero(g2_menu_row_status_objs_922, sizeof g2_menu_row_status_objs_922, 0u);
    audio_uart_buffer_zero(g2_menu_row_status_imgs_922, sizeof g2_menu_row_status_imgs_922, 0u);
    audio_uart_buffer_zero(g2_menu_row_extra_imgs_922, sizeof g2_menu_row_extra_imgs_922, 0u);

    for (int32_t i = 0; i < g2_menu_item_count; i++) {
        g2_menu_item_objs[i] = audio_uart_page_43de82(g2_menu_content_container);
        style_pad_all_460128(g2_menu_item_objs[i], 0, 0u);
        audio_uart_page_43f4c0(g2_menu_item_objs[i], LV_SIZE_CONTENT, g2_menu_item_height);
        audio_uart_page_43f0e0(g2_menu_item_objs[i], 10);
        audio_uart_page_43f142(g2_menu_item_objs[i], g2_menu_item_height * i);
        audio_uart_page_44127e(g2_menu_item_objs[i], audio_uart_page_44104c(0u), 0u);
        audio_uart_page_44129e(g2_menu_item_objs[i], 0u, 0u);
        lv_obj_set_style_border_width(g2_menu_item_objs[i], 0, 0u);
        audio_uart_page_43dfa4(g2_menu_item_objs[i], LV_OBJ_FLAG_SCROLLABLE);

        void *row = g2_menu_item_objs[i];
        const bool has_icon = g2_menu_display_items[i].icon != NULL;
        if (has_icon) {
            (void)menu_item_icon_create_462ea8(row, i);
        } else {
            void *placeholder = audio_uart_page_43de82(row);
            audio_uart_page_43f4c0(placeholder, 0, 0);
            audio_uart_page_43ded4(placeholder, 1u); /* LV_OBJ_FLAG_HIDDEN */
            lv_obj_set_style_border_width(placeholder, 0, 0u);
            audio_uart_page_44129e(placeholder, 0u, 0u);
            style_pad_all_460128(placeholder, 0, 0u);
        }
        void *label = audio_uart_page_499416(row);
        audio_uart_page_43f506(label, label_width);
        audio_uart_page_43f568(label, *(const int32_t *)(const void *)((const uint8_t *)(uintptr_t)
                                                                       audio_uart_ring_secondary_head_cell + 0xc));
        audio_uart_page_43f0e0(label, has_icon ? 0x34 : 0x10);
        audio_uart_page_43f142(label, 10);
        if (g2_menu_display_items[i].app_type == 0u)
            (void)audio_uart_page_49942e(label, MENU_ITEM_TR(i));
        else
            (void)audio_uart_page_49942e(label, g2_menu_display_items[i].text);
        (void)audio_uart_page_layout_499678(label, LV_LABEL_LONG_DOT);
        audio_uart_page_44143e(label, audio_uart_ring_secondary_head_cell, 0u);
        audio_uart_page_44140e(label, audio_uart_page_44104c(0x444444u), 0u);
        g2_menu_row_slot_objs_922[i] = menu_row_slot_create_4668ec(row, has_icon ? 0x34 : 0x10, label_width);
    }

    audio_uart_page_43f66c(g2_menu_focus_anim_obj);
    audio_uart_lv_scroll_to_y_44ea04(g2_menu_list_obj,
                                     menu_calculate_scroll_position_for_item_460d6c(g2_menu_current_index), 0u);
    menu_update_item_styles_462db6();
    menu_item_styles_hook_462db4();
    MENU_LOG(4u, build_fn, G2_FW_SINCE(2, 3, 2, 14, 2945u, G2_FW_SINCE(2, 3, 0, 24, 2804u, G2_FW_SINCE(2, 2, 10, 10, 2782u, 2783u))), 0x11000000u, build_msg, build_msg_s, g2_menu_item_count, width,
             g2_menu_current_index, g2_menu_scroll_offset);
}
#endif /* G2_FW_AT_LEAST(2, 2, 9, 22) */

#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* ---- 2.2.9.22 stage M5b: custom-tree level builders ---- */
/* Same tags and members as ../a-08-menu-page/menu_page.c (compatible types). */
struct g2_menu_option_922 {
    const char *key;
    const void *icon;
};
struct g2_menu_node_922 {
    const void *icon;
    const char *name;
    struct g2_menu_node_922 *children;
    uint8_t child_count;
    uint8_t pad_13[3];
    uint32_t word16;
    uint32_t word20;
    const struct g2_menu_option_922 *options;
    uint8_t option_count;
    uint8_t position;
    uint8_t kind;
    uint8_t switch_on;
};
_Static_assert(sizeof(struct g2_menu_node_922) == 32u, "menu node 32 bytes");
struct g2_icon_descriptor {
    uint32_t header, dimensions, stride, data_size;
    const uint8_t *data;
    uint32_t reserved0, reserved1;
};
extern const struct g2_menu_node_922 *g2_menu_custom_nodes_922; /* RAM 0x200769ec */
extern uint8_t g2_menu_custom_count_922;                        /* RAM 0x2007738b */
extern int32_t g2_menu_row_width_922;                           /* RAM 0x200769c8 */
extern const struct g2_icon_descriptor g2_img_dsc_922_79acbc;   /* submenu arrow, 24x24 */
extern void menu_loading_anim_stop_4669a0(void);
extern void menu_render_sub_states_466ac4(void);

int32_t g2_menu_text_width_922; /* RAM 0x200769cc: widest text, 142..205 */
void *g2_menu_custom_frame_922; /* RAM 0x200769c4: bordered frame of the custom view */

static const char custom_fn[] = "menu_build_custom_level"; /* 2.2.9.22 ROM 0x7a2578 */
static const char custom_msg[] =
    "menu_build_custom_level: items=%d, inner_w=%d, text_w=%d, x=%d, sel=%d, off=%d"; /* 2.2.9.22 ROM 0x70b408 */
static const char custom_msg_s[] =
    "[menu.page]menu_build_custom_level: items=%d, inner_w=%d, text_w=%d, x=%d, sel=%d, off=%d"; /* 2.2.9.22 ROM 0x6fbff0 */

static int32_t menu_text_width_922(const char *text)
{
    return audio_uart_text_line_width_489934(text, g2_log_module_length(text),
                                             (const void *)(uintptr_t)audio_uart_ring_secondary_head_cell, 0);
}

/* 2.2.9.22 0x4678d4: size the custom view from the widest row text, child name and translated
 * option, then create the bordered frame 0x200769c4 on the root. */
void menu_build_custom_frame_4678d4(void)
{
    int32_t width = 0;
    for (int32_t i = 0; i < g2_menu_item_count; i++) {
        const int32_t w = menu_text_width_922(g2_menu_display_items[i].text);
        if (width < w)
            width = w;
    }
    menu_page_mutex_init_460178();
    menu_page_mutex_lock_46018e();
    if (g2_menu_custom_nodes_922 != NULL) {
        for (int32_t top = 0; top < (int32_t)g2_menu_custom_count_922; top++) {
            const struct g2_menu_node_922 *children = g2_menu_custom_nodes_922[top].children;
            for (int32_t c = 0; children != NULL && c < (int32_t)g2_menu_custom_nodes_922[top].child_count; c++) {
                if (children[c].name != NULL) {
                    const int32_t w = menu_text_width_922(children[c].name);
                    if (width < w)
                        width = w;
                }
                const struct g2_menu_option_922 *options = children[c].options;
                for (int32_t o = 0; options != NULL && o < (int32_t)children[c].option_count; o++) {
                    if (options[o].key != NULL) {
                        const int32_t w = menu_text_width_922(MENU_TR(options[o].key));
                        if (width < w)
                            width = w;
                    }
                }
            }
        }
    }
    menu_page_mutex_unlock_4601ea();
    if (width < 0x8e)
        width = 0x8e;
    if (width >= 0xce)
        width = 0xcd;
    g2_menu_text_width_922 = width;
    g2_menu_row_width_922 = (width + 0x54 + 1) & ~1;
    const int32_t frame_width = g2_menu_row_width_922 + 2;
    g2_menu_box_width_922 = frame_width + 0x10;
    audio_uart_page_43f506(g2_menu_focus_anim_obj, frame_width + 0x10);

    g2_menu_custom_frame_922 = audio_uart_page_43de82(g2_menu_focus_anim_obj);
    audio_uart_page_43f506(g2_menu_custom_frame_922, frame_width);
    audio_uart_page_43f568(g2_menu_custom_frame_922, 0x120);
    if (display_driver_uled_mode_45a568() == DEVICE_ROLE_SLAVE)
        audio_uart_page_43f0e0(g2_menu_custom_frame_922, 0x10);
    else
        audio_uart_page_43f0e0(g2_menu_custom_frame_922, 0);
    audio_uart_page_43f142(g2_menu_custom_frame_922, 0);
    (void)audio_uart_page_44e368(g2_menu_custom_frame_922, LV_SCROLLBAR_MODE_OFF);
    audio_uart_page_43dfa4(g2_menu_custom_frame_922, LV_OBJ_FLAG_SCROLLABLE);
    audio_uart_page_44129e(g2_menu_custom_frame_922, 0u, 0u);
    lv_obj_set_style_radius(g2_menu_custom_frame_922, 6, 0u);
    audio_uart_page_4412ec(g2_menu_custom_frame_922, audio_uart_page_44104c(0xffffffu), 0u);
    lv_obj_set_style_border_width(g2_menu_custom_frame_922, 1, 0u);
    audio_uart_page_44130c(g2_menu_custom_frame_922, 0xffu, 0u);
    style_prop_2d_441478(g2_menu_custom_frame_922, G2_FW_SINCE(2, 2, 10, 10, 0u, 1u), 0u); /* 2.2.10.10 0x467e46: clip_corner 0 */
    lv_obj_set_style_pad_top(g2_menu_custom_frame_922, 0x13, 0u);
    lv_obj_set_style_pad_bottom(g2_menu_custom_frame_922, 0x13, 0u);
    lv_obj_set_style_pad_left(g2_menu_custom_frame_922, 0, 0u);
    lv_obj_set_style_pad_right(g2_menu_custom_frame_922, 0, 0u);
}

/* 2.2.9.22 0x467b34: viewport, content and rows of the current custom level inside the
 * frame 0x200769c4. The viewport starts at x (the slide-in offset). Labels show the raw
 * row name. A row with children (or action 0xff4) gets the arrow image (opa 80) at its
 * right edge. */
void menu_build_custom_level_467b34(int32_t x)
{
    const int32_t row_width = g2_menu_row_width_922;

    g2_menu_list_obj = audio_uart_page_43de82(g2_menu_custom_frame_922);
    audio_uart_page_43f506(g2_menu_list_obj, row_width);
    audio_uart_page_43f568(g2_menu_list_obj, 0xfa);
    audio_uart_page_43f09a(g2_menu_list_obj, x, 0);
    (void)audio_uart_page_44e3ca(g2_menu_list_obj, LV_DIR_VER);
    (void)audio_uart_page_44e368(g2_menu_list_obj, LV_SCROLLBAR_MODE_OFF);
    audio_uart_page_44129e(g2_menu_list_obj, 0u, 0u);
    lv_obj_set_style_border_width(g2_menu_list_obj, 0, 0u);
    style_pad_all_460128(g2_menu_list_obj, 0, 0u);

    g2_menu_content_container = audio_uart_page_43de82(g2_menu_list_obj);
    const int32_t content_height = g2_menu_item_height * g2_menu_item_count + 0x1e;
    audio_uart_page_43f506(g2_menu_content_container, row_width);
    audio_uart_page_43f568(g2_menu_content_container, content_height);
    audio_uart_page_43f09a(g2_menu_content_container, 0, 0);
    audio_uart_page_44129e(g2_menu_content_container, 0u, 0u);
    lv_obj_set_style_border_width(g2_menu_content_container, 0, 0u);
    style_pad_all_460128(g2_menu_content_container, 0, 0u);
    audio_uart_page_43dfa4(g2_menu_content_container, LV_OBJ_FLAG_SCROLLABLE);
    (void)audio_uart_lv_style_unlink_450500(g2_menu_content_container, NULL);

    audio_uart_buffer_zero(g2_menu_row_slot_objs_922, sizeof g2_menu_row_slot_objs_922, 0u);
    audio_uart_buffer_zero(g2_menu_row_status_objs_922, sizeof g2_menu_row_status_objs_922, 0u);
    audio_uart_buffer_zero(g2_menu_row_status_imgs_922, sizeof g2_menu_row_status_imgs_922, 0u);
    audio_uart_buffer_zero(g2_menu_row_extra_imgs_922, sizeof g2_menu_row_extra_imgs_922, 0u);
    menu_loading_anim_stop_4669a0();

    for (int32_t i = 0; i < g2_menu_item_count; i++) {
        g2_menu_item_objs[i] = audio_uart_page_43de82(g2_menu_content_container);
        style_pad_all_460128(g2_menu_item_objs[i], 0, 0u);
        audio_uart_page_43f4c0(g2_menu_item_objs[i], LV_SIZE_CONTENT, g2_menu_item_height);
        audio_uart_page_43f0e0(g2_menu_item_objs[i], 10);
        audio_uart_page_43f142(g2_menu_item_objs[i], g2_menu_item_height * i);
        audio_uart_page_44127e(g2_menu_item_objs[i], audio_uart_page_44104c(0u), 0u);
        audio_uart_page_44129e(g2_menu_item_objs[i], 0u, 0u);
        lv_obj_set_style_border_width(g2_menu_item_objs[i], 0, 0u);
        audio_uart_page_43dfa4(g2_menu_item_objs[i], LV_OBJ_FLAG_SCROLLABLE);

        void *row = g2_menu_item_objs[i];
        const bool has_icon = g2_menu_display_items[i].icon != NULL;
        if (has_icon) {
            void *icon = menu_item_icon_create_462ea8(row, i);
            if (icon != NULL)
                audio_uart_page_43f0e0(icon, 14);
        } else {
            void *placeholder = audio_uart_page_43de82(row);
            audio_uart_page_43f4c0(placeholder, 0, 0);
            audio_uart_page_43ded4(placeholder, 1u); /* LV_OBJ_FLAG_HIDDEN */
            lv_obj_set_style_border_width(placeholder, 0, 0u);
            audio_uart_page_44129e(placeholder, 0u, 0u);
            style_pad_all_460128(placeholder, 0, 0u);
        }
        const bool has_arrow = (g2_menu_display_items[i].children != NULL &&
                                g2_menu_display_items[i].child_count != 0u) ||
                               g2_menu_display_items[i].text_res == 0xff4u;
        const int32_t lead = has_icon ? 60 : 24;
        const int32_t label_x = lead - 10;
        int32_t label_width = row_width - 60 - lead;
        if (label_width < 0)
            label_width = 0;
        int32_t arrow_x = 0;
        if (has_arrow)
            arrow_x = row_width - 24 - (int32_t)(uint16_t)g2_img_dsc_922_79acbc.dimensions - 10;

        void *label = audio_uart_page_499416(row);
        audio_uart_page_43f506(label, label_width);
        audio_uart_page_43f568(label, *(const int32_t *)(const void *)((const uint8_t *)(uintptr_t)
                                                                       audio_uart_ring_secondary_head_cell + 0xc));
        audio_uart_page_43f0e0(label, label_x);
        audio_uart_page_43f142(label, 10);
        (void)audio_uart_page_49942e(label, g2_menu_display_items[i].text);
        (void)audio_uart_page_layout_499678(label, LV_LABEL_LONG_DOT);
        audio_uart_page_44143e(label, audio_uart_ring_secondary_head_cell, 0u);
        audio_uart_page_44140e(label, audio_uart_page_44104c(0x444444u), 0u);
        if (has_arrow) {
            void *arrow = audio_uart_page_498668(row);
            audio_uart_page_498680(arrow, &g2_img_dsc_922_79acbc);
            audio_uart_page_43f0e0(arrow, arrow_x);
            audio_uart_page_43f142(arrow, (g2_menu_item_height - (int32_t)(g2_img_dsc_922_79acbc.dimensions >> 16)) / 2);
            audio_uart_page_4413ce(arrow, 0x50u, 0u);
            g2_menu_row_extra_imgs_922[i] = arrow;
        }
        g2_menu_row_slot_objs_922[i] = menu_row_slot_create_4668ec(row, label_x, label_width);
    }

    menu_render_sub_states_466ac4();
    audio_uart_page_43f66c(g2_menu_focus_anim_obj);
    audio_uart_lv_scroll_to_y_44ea04(g2_menu_list_obj,
                                     menu_calculate_scroll_position_for_item_460d6c(g2_menu_current_index), 0u);
    menu_update_item_styles_462db6();
    menu_item_styles_hook_462db4();
    MENU_LOG(4u, custom_fn, G2_FW_SINCE(2, 3, 2, 14, 3164u, G2_FW_SINCE(2, 3, 0, 24, 3023u, G2_FW_SINCE(2, 2, 10, 10, 3001u, 3002u))), 0x11800000u, custom_msg, custom_msg_s, g2_menu_item_count, row_width,
             g2_menu_text_width_922, x, g2_menu_current_index, g2_menu_scroll_offset);
}
#endif /* G2_FW_AT_LEAST(2, 2, 9, 22) */

#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* ---- 2.2.9.22 Menu_ui_event_handler 0x468f2c..0x4693aa ---- */
extern void menu_session_realign_462fb4(void);
extern void menu_fill_custom_top_level_4635ec(const void *nodes, int32_t count, uint32_t flags);
extern uint8_t menu_sub_states_any_loading_462f28(void);
extern void menu_check_deadlines_468a68(void);
extern void menu_run_pending_exit_action_468b64(void);
extern void generic_animation_update_463f34(void *anim); /* 922 0x469770 */
extern const int32_t *page_stack_current_45f6b4(uint32_t stack); /* NULL or app id record */
extern uint8_t g2_menu_custom_count_922;      /* RAM 0x2007738b */
extern uint32_t g2_menu_custom_owner_922;     /* RAM 0x200769f0 owner_sid */
extern uint8_t g2_menu_custom_hide_922;       /* RAM 0x2007738d */
extern uint8_t g2_menu_custom_active_922;     /* RAM 0x2007738c */
extern uint8_t g2_menu_display_off_922;       /* RAM 0x20077390 */
extern int32_t g2_menu_submenu_index_922;     /* RAM 0x20076a08 */
extern void *g2_menu_slide_old_list_922;      /* RAM 0x20076a0c */
extern uint32_t g2_menu_sub_state_aux_922;    /* RAM 0x200769f8 */

static const char custom_items_msg[] = "use custom menu items (owner_sid=%d, count=%d)"; /* 922 ROM 0x75a758 */
static const char custom_items_msg_s[] =
    "[menu.page]use custom menu items (owner_sid=%d, count=%d)"; /* 922 ROM 0x738030 */
static const char orphan_msg[] = "menu: orphan loading anim (no LOADING state), destroy"; /* 922 ROM 0x743624 */
static const char orphan_msg_s[] =
    "[menu.page]menu: orphan loading anim (no LOADING state), destroy"; /* 922 ROM 0x7232cc */

static void menu_page_init_922(void *parent)
{
    MENU_LOG(4u, ui_fn, G2_FW_SINCE(2, 3, 2, 14, 3797u, G2_FW_SINCE(2, 3, 0, 24, 3656u, G2_FW_SINCE(2, 2, 10, 10, 3627u, 3625u))), 0x10000000u, init_msg, init_msg_s);
    menu_session_realign_462fb4();
    g2_menu_display_off_922 = 0u;
    menu_page_mutex_init_460178();
    menu_page_mutex_lock_46018e();
    int32_t top_sid = -1;
    if (audio_uart_display_audio_handle != 0u) {
        const int32_t *top = page_stack_current_45f6b4(audio_uart_display_audio_handle);
        if (top != NULL)
            top_sid = *top;
    }
    /* Custom items apply only while their owner page is the top page. */
    g2_menu_view_flag_922 =
        (g2_menu_custom_owner_922 != 0u && g2_menu_custom_owner_922 == (uint32_t)top_sid) ? 1u : 0u;
    if (g2_menu_view_flag_922 != 0u) {
        MENU_LOG(3u, ui_fn, G2_FW_SINCE(2, 3, 2, 14, 3817u, G2_FW_SINCE(2, 3, 0, 24, 3676u, G2_FW_SINCE(2, 2, 10, 10, 3647u, 3645u))), 0xc800000u, custom_items_msg, custom_items_msg_s, g2_menu_custom_owner_922,
                 g2_menu_custom_count_922);
        menu_fill_custom_top_level_4635ec(g2_menu_custom_nodes_922, g2_menu_custom_count_922,
                                          g2_menu_custom_hide_922);
        g2_menu_custom_active_922 = 0u;
    } else if (g2_menu_use_ext_items == 0) {
        MENU_LOG(3u, ui_fn, G2_FW_SINCE(2, 3, 2, 14, 3821u, G2_FW_SINCE(2, 3, 0, 24, 3680u, G2_FW_SINCE(2, 2, 10, 10, 3651u, 3649u))), 0xc000000u, default_msg, default_msg_s);
        g2_menu_item_count = G2_MENU_DEFAULT_ITEM_COUNT;
        (void)audio_queue_copy_bytes(g2_menu_display_items, g2_menu_builtin_apps, sizeof g2_menu_builtin_apps);
    } else {
        MENU_LOG(3u, ui_fn, G2_FW_SINCE(2, 3, 2, 14, 3825u, G2_FW_SINCE(2, 3, 0, 24, 3684u, G2_FW_SINCE(2, 2, 10, 10, 3655u, 3653u))), 0xc000000u, ext_msg, ext_msg_s);
        g2_menu_item_count = g2_menu_ext_item_count;
        (void)audio_queue_copy_bytes(g2_menu_display_items, g2_menu_page_items,
                                     (uint32_t)g2_menu_ext_item_count * sizeof(g2_menu_page_item_t));
    }
    menu_page_mutex_unlock_4601ea();
    g2_menu_view_mode_922 = 0u;
    g2_menu_submenu_index_922 = 0;
    g2_menu_slide_old_list_922 = NULL;
    g2_menu_custom_frame_922 = NULL;
    g2_menu_anim_in_progress = 0u;

    g2_menu_focus_anim_obj = audio_uart_page_43de82(parent);
    audio_uart_page_43f506(g2_menu_focus_anim_obj, 0x110);
    audio_uart_page_43f568(g2_menu_focus_anim_obj, 0x120);
    audio_uart_page_43f0e0(g2_menu_focus_anim_obj, 0);
    audio_uart_page_43f142(g2_menu_focus_anim_obj, 0);
    audio_uart_page_43ded4(g2_menu_focus_anim_obj, 0x50000u);
    audio_uart_page_43dfa4(g2_menu_focus_anim_obj, 0x2004u);
    (void)audio_uart_page_44e368(g2_menu_focus_anim_obj, LV_SCROLLBAR_MODE_OFF);
    audio_uart_page_44127e(g2_menu_focus_anim_obj, audio_uart_page_44104c(0u), 0u);
    audio_uart_page_44129e(g2_menu_focus_anim_obj, 0xffu, 0u);
    audio_uart_page_4412ec(g2_menu_focus_anim_obj, audio_uart_page_44104c(0u), 0u);
    lv_obj_set_style_border_width(g2_menu_focus_anim_obj, 0, 0u);
    style_pad_all_460128(g2_menu_focus_anim_obj, 0, 0u);
    lv_obj_set_style_radius(g2_menu_focus_anim_obj, 0, 0u);
    g2_menu_current_index = 0;
    g2_menu_scroll_offset = 0;
    if (g2_menu_view_flag_922 != 0u) {
        menu_build_custom_frame_4678d4();
        menu_build_custom_level_467b34(0);
    } else {
        menu_build_level_objects_4673ca(g2_menu_focus_anim_obj);
        audio_uart_page_43f506(g2_menu_focus_anim_obj, g2_menu_box_width_922);
    }
    *(void **)(void *)(audio_uart_registry_context_20002ca8 + 4u) = g2_menu_focus_anim_obj;
}

/* UI_EVENT_TYPE_KEY (4) is the page tick in 922: drives the sub-menu loading animation. */
static void menu_page_tick_922(void)
{
    if (g2_menu_loading_anim_922 != NULL &&
        audio_terminal_ui_object_valid_43e2ea(g2_menu_loading_anim_922->image) != 0u) {
        if (menu_sub_states_any_loading_462f28() != 0u) {
            generic_animation_update_463f34(g2_menu_loading_anim_922);
            if (display_driver_uled_mode_45a568() == DEVICE_ROLE_MASTER) {
                const int32_t frame = (int32_t)generic_animation_get_frame_463fa4(g2_menu_loading_anim_922);
                /* Every 4th frame the master syncs the peer (reflash packet type 3). */
                if (frame >= 1 && ((uint32_t)(frame + 1) & 3u) == 0u) {
                    uint8_t sync[4];
                    audio_uart_buffer_zero(sync, sizeof sync, 0u);
                    sync[0] = 3u;
                    sync[1] = (uint8_t)frame;
                    audio_uart_master_display_refresh(MENU_PAGE_ID, sync, 2u, 0u);
                }
            }
        } else {
            MENU_LOG(2u, ui_fn, G2_FW_SINCE(2, 3, 2, 14, 3894u, G2_FW_SINCE(2, 3, 0, 24, 3753u, G2_FW_SINCE(2, 2, 10, 10, 3724u, 3722u))), 0x8000000u, orphan_msg, orphan_msg_s);
            menu_loading_anim_stop_4669a0();
        }
    }
    menu_check_deadlines_468a68();
}

static void menu_page_exit_922(void)
{
    MENU_LOG(4u, ui_fn, G2_FW_SINCE(2, 3, 2, 14, 3900u, G2_FW_SINCE(2, 3, 0, 24, 3759u, G2_FW_SINCE(2, 2, 10, 10, 3730u, 3728u))), 0x10000000u, exit_msg, exit_msg_s);
    menu_loading_anim_stop_4669a0();
    g2_menu_sub_state_aux_922 = 0u;
    g2_menu_anim_in_progress = 0u;
    if (g2_menu_content_container != NULL) {
        (void)audio_uart_lv_style_unlink_450500(g2_menu_content_container, NULL);
        audio_uart_page_43f142(g2_menu_content_container, 0);
        MENU_LOG(4u, ui_fn, G2_FW_SINCE(2, 3, 2, 14, 3914u, G2_FW_SINCE(2, 3, 0, 24, 3771u, G2_FW_SINCE(2, 2, 10, 10, 3742u, 3740u))), 0x10000000u, reset_msg, reset_msg_s);
    }
    if (g2_menu_list_obj != NULL) {
        (void)audio_uart_lv_style_unlink_450500(g2_menu_list_obj, NULL);
        audio_uart_page_43f142(g2_menu_list_obj, 0);
    }
    menu_event_fifo_reset_460344();
    resume_menu_anim_time_460374();
    g2_menu_view_mode_922 = 0u;
    g2_menu_submenu_index_922 = 0;
    g2_menu_view_flag_922 = 0u;
    g2_menu_custom_frame_922 = NULL;
    g2_menu_slide_old_list_922 = NULL;
    menu_run_pending_exit_action_468b64();
}

/* Menu_ui_event_handler: registry callback for page 3 (menu). */
uint32_t audio_uart_registry_callback_46327e(uint32_t event, const uint8_t *data, uint32_t len,
                                             void *parent)
{
    if (event == UI_EVENT_TYPE_INIT)
        menu_page_init_922(parent);
    else if (event == UI_EVENT_TYPE_DATA)
        (void)menu_reflash_event_handler_46302c(data, len);
    else if (event == UI_EVENT_TYPE_KEY)
        menu_page_tick_922();
    else if (event == UI_EVENT_TYPE_EXIT)
        menu_page_exit_922();
    return 0u;
}
#else
static void menu_page_exit(void)
{
    MENU_LOG(4u, ui_fn, G2_FW_SINCE(2, 2, 7, 14, 0x735u, 0x734u), 0x10000000u, exit_msg, exit_msg_s);
    g2_menu_anim_in_progress = 0u;
    if (g2_menu_content_container != NULL) {
        (void)audio_uart_lv_style_unlink_450500(g2_menu_content_container, NULL);
        audio_uart_page_43f142(g2_menu_content_container, 0);
        MENU_LOG(4u, ui_fn, G2_FW_SINCE(2, 2, 7, 14, 0x73cu, 0x73bu), 0x10000000u, reset_msg, reset_msg_s);
    }
    if (g2_menu_list_obj != NULL) {
        (void)audio_uart_lv_style_unlink_450500(g2_menu_list_obj, NULL);
        audio_uart_page_43f142(g2_menu_list_obj, 0);
    }
    menu_event_fifo_reset_460344();
    resume_menu_anim_time_460374();
}

/* Menu_ui_event_handler: registry callback for page 3 (menu). */
uint32_t audio_uart_registry_callback_46327e(uint32_t event, const uint8_t *data, uint32_t len,
                                             void *parent)
{
    if (event == UI_EVENT_TYPE_INIT)
        menu_page_init(parent);
    else if (event == UI_EVENT_TYPE_DATA)
        (void)menu_reflash_event_handler_46302c(data, len);
    else if (event != UI_EVENT_TYPE_KEY && event == UI_EVENT_TYPE_EXIT)
        menu_page_exit();
    return 0u;
}
#endif
