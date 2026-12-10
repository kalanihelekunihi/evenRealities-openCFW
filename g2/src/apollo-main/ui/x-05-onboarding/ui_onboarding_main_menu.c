/* Stock D:\01_workspace\s200_ap510b_iar_git\app\gui\onboarding\ui_onboarding_main_page.c
 * (page create code; the welcome/main views 0x4AAB90 and 0x4AB08C are in
 * ui/a-19-onboarding-main-create, the layout helper 0x4AB004 in
 * ui/u-02-onboarding). Written from the 2.2.6.10 disassembly (no inventory
 * rows, no headless-decomp corpus entries):
 *   0x4AB6E4..0x4ABA49  ui_onboarding_menu_create_4ab6e4 (pad 0x4ABA4A, pool
 *                       0x4ABA4C..0x4ABA57 shared with a-19)
 *   0x4ABA58..0x4ABB99  ui_onboarding_main_create_4aba58
 *   0x4ABBA4..0x4ABBF3  ui_onboarding_main_destroy_4abba4
 * Literal pool words 0x4ABC6C..0x4ABCAF (and 0x4ABC00) belong to these
 * three functions. Compilation is not byte identity. */
#include <stdint.h>
#include <stddef.h>
#include "../../include/g2_fw_version.h"

#define LV_SIZE_CONTENT             0x3fffffff
#define LV_OBJ_FLAG_HIDDEN          0x1u
#define LV_OBJ_FLAG_CLICKABLE       0x2u
#define LV_OBJ_FLAG_SCROLLABLE      0x10u
#define LV_OBJ_FLAG_FLOATING        0x40000u
#define ONB_ALIGN_TOP_LEFT          1u
#define ONB_ALIGN_LEFT_MID          7u
#define ONB_ALIGN_OUT_BOTTOM_LEFT   13u
#define ONB_ALIGN_OUT_RIGHT_MID     20u
#define ONB_PAGE_WIDE               576 /* 0x240 */
#define ONB_PAGE_HEIGHT             288 /* 0x120 */
#define ONB_CARD_ICON_SIZE          24
#define ONB_CARD_ICON_PITCH         30
#define ONB_CARD_HIGHLIGHT_INDEX    4   /* Even AI card drawn at full opacity */
#define ONB_MENU_HINT_SPAN          547 /* 0x223: hint width = 547 - menu width */
#define ONB_ROLE_MASTER             1u

/* ROM 0x71aaac: feature cards of the onboarding side menu, 12 bytes each,
 * g2_onboarding_feature_card_count_200042b0 (= 5) entries. Defined in
 * onboarding_menu_data.c. */
typedef struct {
    const void *icon;      /* +0x00 lv_image_dsc_t */
    const char *text_key;  /* +0x04 i18n key */
    int32_t card_id;       /* +0x08 1..5 */
} g2_onboarding_feature_card_t;
_Static_assert(sizeof(g2_onboarding_feature_card_t) == 12u, "stock card stride");

extern const g2_onboarding_feature_card_t g2_onboarding_feature_cards_71aaac[]; /* ROM 0x71aaac */
extern int32_t g2_onboarding_feature_card_count_200042b0;  /* RAM 0x200042b0 (.data = 5) */

/* RAM state (defined in ui/S4-ui-a-data/onboarding_data.c unless noted). */
extern void *g2_onboarding_root_obj;                      /* RAM 0x20074834 */
extern void *g2_onboarding_event_fifo;                    /* RAM 0x20074cdc, ui_common byte FIFO */
extern int32_t g2_onboarding_feature_page_open;           /* RAM 0x20074ce4 */
extern void *g2_onboarding_main_obj_20074d60;             /* RAM 0x20074d60 onboarding_menu_container */
extern void *g2_onboarding_main_obj_20074d64;             /* RAM 0x20074d64 framed card list */
extern void *g2_onboarding_main_obj_20074d68;             /* RAM 0x20074d68 "access menu" hint label */
extern int32_t g2_onboarding_tile_index;                  /* RAM 0x20074d6c */
extern int32_t g2_onboarding_anim_busy;                   /* RAM 0x20074d7c */
extern int32_t g2_onboarding_main_flag_20074d88;          /* RAM 0x20074d88 */
extern uint8_t g2_onboarding_wait_peer_ack;               /* RAM 0x2007503d */
extern uint32_t audio_uart_ring_secondary_head_cell;      /* RAM 0x200746e0, current lv_font_t * */
/* Cells only this destroy path touches (defined in onboarding_menu_data.c). */
extern int32_t g2_onboarding_state_20074d74;              /* RAM 0x20074d74 */
extern int32_t g2_onboarding_state_20074d80;              /* RAM 0x20074d80 */
extern int32_t g2_onboarding_state_20074d84;              /* RAM 0x20074d84 */
extern int32_t g2_onboarding_state_20004290;              /* RAM 0x20004290 (.data = 200) */

/* LVGL 9.3 fork (names shared with ui/a-19-onboarding-main-create). */
extern void *audio_uart_page_43de82(void *parent);                      /* lv_obj_create */
extern void audio_uart_page_43ded4(void *obj, uint32_t flags);          /* lv_obj_add_flag */
extern void audio_uart_page_43dfa4(void *obj, uint32_t flags);          /* lv_obj_remove_flag */
extern void audio_uart_page_43f09a(void *obj, int32_t x, int32_t y);    /* lv_obj_set_pos */
extern void audio_uart_page_43f506(void *obj, int32_t width);           /* lv_obj_set_width */
extern void audio_uart_page_43f568(void *obj, int32_t height);          /* lv_obj_set_height */
extern void audio_uart_page_43f66c(void *obj);                          /* lv_obj_update_layout */
extern void lv_obj_align_43f6b8(void *obj, uint8_t align, int32_t x, int32_t y); /* lv_obj_align */
extern void audio_uart_page_43f6d6(void *obj, void *base, uint32_t align, int32_t x,
                                   int32_t y);                          /* lv_obj_align_to */
extern int32_t audio_uart_lv_obj_width_43fd9e(void *obj);               /* lv_obj_get_width */
extern uint32_t audio_uart_page_44104c(uint32_t rgb);                   /* lv_color_hex */
extern void lv_obj_set_style_pad_top(void *obj, int32_t v, uint32_t sel); /* pad_top */
extern void lv_obj_set_style_pad_bottom(void *obj, int32_t v, uint32_t sel); /* pad_bottom */
extern void lv_obj_set_style_pad_left(void *obj, int32_t v, uint32_t sel); /* pad_left */
extern void lv_obj_set_style_pad_right(void *obj, int32_t v, uint32_t sel); /* pad_right */
extern void audio_uart_page_44127e(void *obj, uint32_t color, uint32_t sel); /* bg_color */
extern void audio_uart_page_44129e(void *obj, uint32_t opa, uint32_t sel);   /* bg_opa */
extern void audio_uart_page_4412ec(void *obj, uint32_t color, uint32_t sel); /* border_color */
extern void lv_obj_set_style_border_width(void *obj, int32_t v, uint32_t sel);      /* border_width */
extern void lv_obj_set_style_outline_width(void *obj, int32_t v, uint32_t sel);      /* outline_width */
extern void lv_obj_set_style_outline_pad(void *obj, int32_t v, uint32_t sel);      /* outline_pad */
extern void lv_obj_set_style_shadow_width(void *obj, int32_t v, uint32_t sel);      /* shadow_width */
extern void lv_obj_set_style_shadow_offset_x(void *obj, int32_t v, uint32_t sel);      /* shadow_offset_x */
extern void lv_obj_set_style_shadow_offset_y(void *obj, int32_t v, uint32_t sel);      /* shadow_offset_y */
extern void lv_obj_set_style_shadow_spread(void *obj, int32_t v, uint32_t sel);      /* shadow_spread */
extern void audio_uart_page_4413ce(void *obj, uint32_t opa, uint32_t sel);   /* image_opa */
extern void audio_uart_page_44140e(void *obj, uint32_t color, uint32_t sel); /* text_color */
extern void audio_uart_page_44142e(void *obj, uint32_t opa, uint32_t sel);   /* text_opa */
extern void audio_uart_page_44143e(void *obj, uint32_t font, uint32_t sel);  /* text_font */
extern void lv_obj_set_style_radius(void *obj, int32_t v, uint32_t sel);      /* radius */
extern void ui_onboarding_main_sub_004A856C(void *obj, int32_t v, uint32_t sel); /* lv_obj_set_style_pad_all copy */
extern void *audio_uart_page_498668(void *parent);                      /* lv_image_create */
extern void audio_uart_page_498680(void *image, const void *src);       /* lv_image_set_src */
extern void *audio_uart_page_499416(void *parent);                      /* lv_label_create */
extern const char *audio_uart_page_49942e(void *label, const char *text); /* lv_label_set_text */

/* Product helpers. */
extern uint32_t display_driver_uled_mode_45a568(void);                 /* device role, 1 = master */
extern uint32_t audio_uart_page_460084(const char *key);                /* i18n index of key */
extern const char *audio_uart_page_45fffe(const char *key, uint32_t index); /* localized text */
extern void *heap_alloc_or_abort_51008a(uint32_t bytes);
extern void heap_free_51009c(void *block);
extern void *ui_common_api_fn_00509c1c(void);                           /* byte FIFO create */
extern void ui_common_api_fn_00509c96(void *fifo);                      /* byte FIFO destroy */
extern void onboarding_animation_deinit_50fbb6(void);

/* Page parts created by the other onboarding page units. */
extern void ui_onboarding_main_welcome_create_4aab90(void *parent);     /* a-19 */
extern void ui_onboarding_main_view_create_4ab08c(void *parent);        /* a-19 */
extern void ui_onboarding_main_touch_tips_create_4aae38(void *parent);  /* ui_onboarding_main_touch_tips.c */
extern void ui_onboarding_main_sub_004A9EDC(void);                      /* Onboarding_ProcessStart */
extern void ui_onboarding_main_sub_004A95E8(void *obj);

void ui_onboarding_menu_create_4ab6e4(void *parent);
void ui_onboarding_main_create_4aba58(void *display);
void ui_onboarding_main_destroy_4abba4(void);

static const char s_access_menu[] = "ID_ONBOARDING_ACCESS_MENU"; /* ROM 0x77418c */

#define ONB_TR(key) audio_uart_page_45fffe((key), audio_uart_page_460084(key))

/* Side menu shown during the feature step: a floating container holding a
 * white-framed list of icon + label rows (one per feature card, the Even AI
 * card at full opacity, the others dimmed) and, to its right, the hidden
 * "access menu" hint label. The left/right padding follows the device role
 * (master pads right). The per-card object arrays are scratch only. */
void ui_onboarding_menu_create_4ab6e4(void *parent)
{
    uint8_t role = (uint8_t)display_driver_uled_mode_45a568();
    void **icons;
    void **labels;
    int32_t hint_width;

    g2_onboarding_main_obj_20074d60 = audio_uart_page_43de82(parent);
    audio_uart_page_43f506(g2_onboarding_main_obj_20074d60, LV_SIZE_CONTENT);
    audio_uart_page_43f568(g2_onboarding_main_obj_20074d60, ONB_PAGE_HEIGHT);
    audio_uart_page_43f09a(g2_onboarding_main_obj_20074d60, 0, 0);
    audio_uart_page_44127e(g2_onboarding_main_obj_20074d60, audio_uart_page_44104c(0x000000u), 0u);
    audio_uart_page_44129e(g2_onboarding_main_obj_20074d60, 0xffu, 0u);
    lv_obj_set_style_border_width(g2_onboarding_main_obj_20074d60, 0, 0u);
    audio_uart_page_4412ec(g2_onboarding_main_obj_20074d60, audio_uart_page_44104c(0xffffffu), 0u);
    lv_obj_set_style_radius(g2_onboarding_main_obj_20074d60, 0, 0u);
    ui_onboarding_main_sub_004A856C(g2_onboarding_main_obj_20074d60, 0, 0u);
    if (role == ONB_ROLE_MASTER)
        lv_obj_set_style_pad_right(g2_onboarding_main_obj_20074d60, 16, 0u);
    else
        lv_obj_set_style_pad_left(g2_onboarding_main_obj_20074d60, 16, 0u);
    audio_uart_page_43dfa4(g2_onboarding_main_obj_20074d60, LV_OBJ_FLAG_CLICKABLE);
    audio_uart_page_43ded4(g2_onboarding_main_obj_20074d60, LV_OBJ_FLAG_FLOATING);

    g2_onboarding_main_obj_20074d64 = audio_uart_page_43de82(g2_onboarding_main_obj_20074d60);
    audio_uart_page_43f506(g2_onboarding_main_obj_20074d64, LV_SIZE_CONTENT);
    audio_uart_page_43f568(g2_onboarding_main_obj_20074d64, ONB_PAGE_HEIGHT);
    audio_uart_page_43f09a(g2_onboarding_main_obj_20074d64, 0, 0);
    audio_uart_page_44127e(g2_onboarding_main_obj_20074d64, audio_uart_page_44104c(0x000000u), 0u);
    audio_uart_page_44129e(g2_onboarding_main_obj_20074d64, 0xffu, 0u);
    lv_obj_set_style_border_width(g2_onboarding_main_obj_20074d64, 1, 0u);
    audio_uart_page_4412ec(g2_onboarding_main_obj_20074d64, audio_uart_page_44104c(0xffffffu), 0u);
    lv_obj_set_style_radius(g2_onboarding_main_obj_20074d64, 6, 0u);
    lv_obj_set_style_pad_top(g2_onboarding_main_obj_20074d64, 20, 0u);
    lv_obj_set_style_pad_bottom(g2_onboarding_main_obj_20074d64, 20, 0u);
    lv_obj_set_style_pad_right(g2_onboarding_main_obj_20074d64, 24, 0u);
    lv_obj_set_style_pad_left(g2_onboarding_main_obj_20074d64, 33, 0u);
    audio_uart_page_43dfa4(g2_onboarding_main_obj_20074d64, LV_OBJ_FLAG_CLICKABLE);

    icons = heap_alloc_or_abort_51008a((uint32_t)g2_onboarding_feature_card_count_200042b0 * 4u);
    labels = heap_alloc_or_abort_51008a((uint32_t)g2_onboarding_feature_card_count_200042b0 * 4u);

    for (int32_t i = 0; i < g2_onboarding_feature_card_count_200042b0; i++) {
        const g2_onboarding_feature_card_t *card = &g2_onboarding_feature_cards_71aaac[i];

        icons[i] = audio_uart_page_498668(g2_onboarding_main_obj_20074d64);
        audio_uart_page_498680(icons[i], card->icon);
        audio_uart_page_43f506(icons[i], ONB_CARD_ICON_SIZE);
        audio_uart_page_43f568(icons[i], ONB_CARD_ICON_SIZE);
        audio_uart_page_44127e(icons[i], audio_uart_page_44104c(0x000000u), 0u);
        if (i == 0)
            lv_obj_align_43f6b8(icons[i], ONB_ALIGN_TOP_LEFT, 0, 3);
        else
            audio_uart_page_43f6d6(icons[i], icons[i - 1], ONB_ALIGN_OUT_BOTTOM_LEFT, 0,
                                   ONB_CARD_ICON_PITCH);

        labels[i] = audio_uart_page_499416(g2_onboarding_main_obj_20074d64);
        audio_uart_page_43f506(labels[i], LV_SIZE_CONTENT);
        audio_uart_page_43f568(labels[i], LV_SIZE_CONTENT);
        audio_uart_page_49942e(labels[i], ONB_TR(card->text_key));
        audio_uart_page_44143e(labels[i], audio_uart_ring_secondary_head_cell, 0u);
        audio_uart_page_43f6d6(labels[i], icons[i], ONB_ALIGN_OUT_RIGHT_MID, 8, 0);

        if (i == ONB_CARD_HIGHLIGHT_INDEX) {
            audio_uart_page_4413ce(icons[i], 0xffu, 0u);
            audio_uart_page_44140e(labels[i], audio_uart_page_44104c(0xffffffu), 0u);
        } else {
            audio_uart_page_4413ce(icons[i], 0x40u, 0u);
            audio_uart_page_44140e(labels[i], audio_uart_page_44104c(0x444444u), 0u);
        }
    }

    audio_uart_page_43f66c(g2_onboarding_main_obj_20074d60);
    hint_width = ONB_MENU_HINT_SPAN - audio_uart_lv_obj_width_43fd9e(g2_onboarding_main_obj_20074d60);

    g2_onboarding_main_obj_20074d68 = audio_uart_page_499416(parent);
    audio_uart_page_43f506(g2_onboarding_main_obj_20074d68, hint_width);
    audio_uart_page_43f568(g2_onboarding_main_obj_20074d68, LV_SIZE_CONTENT);
    lv_obj_align_43f6b8(g2_onboarding_main_obj_20074d68, ONB_ALIGN_LEFT_MID,
                        audio_uart_lv_obj_width_43fd9e(g2_onboarding_main_obj_20074d60) + 21, 0);
    audio_uart_page_44127e(g2_onboarding_main_obj_20074d68, audio_uart_page_44104c(0x000000u), 0u);
    audio_uart_page_44129e(g2_onboarding_main_obj_20074d68, 0xffu, 0u);
    audio_uart_page_49942e(g2_onboarding_main_obj_20074d68, ONB_TR(s_access_menu));
    audio_uart_page_44140e(g2_onboarding_main_obj_20074d68, audio_uart_page_44104c(0xffffffu), 0u);
    audio_uart_page_44143e(g2_onboarding_main_obj_20074d68, audio_uart_ring_secondary_head_cell, 0u);
    ui_onboarding_main_sub_004A856C(g2_onboarding_main_obj_20074d68, 12, 0u);
    if (role == ONB_ROLE_MASTER)
        lv_obj_set_style_pad_right(g2_onboarding_main_obj_20074d68, 16, 0u);
    else
        lv_obj_set_style_pad_left(g2_onboarding_main_obj_20074d68, 16, 0u);
    audio_uart_page_43ded4(g2_onboarding_main_obj_20074d68, LV_OBJ_FLAG_HIDDEN);

    heap_free_51009c(labels);
    heap_free_51009c(icons);
}

/* Onboarding page create (called by the onboarding app with the display
 * root): event FIFO, plain 576x288 black page root, then the welcome, main,
 * menu and touch-tips views, a layout pass and Onboarding_ProcessStart. */
void ui_onboarding_main_create_4aba58(void *display)
{
    if (g2_onboarding_event_fifo == NULL)
        g2_onboarding_event_fifo = ui_common_api_fn_00509c1c();
    g2_onboarding_anim_busy = 0;

    g2_onboarding_root_obj = audio_uart_page_43de82(display);
    audio_uart_page_43dfa4(g2_onboarding_root_obj, LV_OBJ_FLAG_SCROLLABLE);
    audio_uart_page_43f506(g2_onboarding_root_obj, ONB_PAGE_WIDE);
    audio_uart_page_43f568(g2_onboarding_root_obj, ONB_PAGE_HEIGHT);
    audio_uart_page_43f09a(g2_onboarding_root_obj, 0, 0);
    audio_uart_page_43dfa4(g2_onboarding_root_obj, LV_OBJ_FLAG_SCROLLABLE);
    audio_uart_page_44127e(g2_onboarding_root_obj, audio_uart_page_44104c(0x000000u), 0u);
    audio_uart_page_44129e(g2_onboarding_root_obj, 0xffu, 0u);
    audio_uart_page_44140e(g2_onboarding_root_obj, audio_uart_page_44104c(0xffffffu), 0u);
    audio_uart_page_44142e(g2_onboarding_root_obj, 0xffu, 0u);
    audio_uart_page_4412ec(g2_onboarding_root_obj, audio_uart_page_44104c(0x000000u), 0u);
    lv_obj_set_style_border_width(g2_onboarding_root_obj, 0, 0u);
    lv_obj_set_style_outline_width(g2_onboarding_root_obj, 0, 0u);
    lv_obj_set_style_outline_pad(g2_onboarding_root_obj, 0, 0u);
    lv_obj_set_style_shadow_width(g2_onboarding_root_obj, 0, 0u);
    lv_obj_set_style_shadow_spread(g2_onboarding_root_obj, 0, 0u);
    lv_obj_set_style_shadow_offset_x(g2_onboarding_root_obj, 0, 0u);
    lv_obj_set_style_shadow_offset_y(g2_onboarding_root_obj, 0, 0u);
    lv_obj_set_style_radius(g2_onboarding_root_obj, 0, 0u);
    ui_onboarding_main_sub_004A856C(g2_onboarding_root_obj, 0, 0u);
    lv_obj_set_style_pad_top(g2_onboarding_root_obj, 0, 0u);
    lv_obj_set_style_pad_bottom(g2_onboarding_root_obj, 0, 0u);
    lv_obj_set_style_pad_left(g2_onboarding_root_obj, 0, 0u);
    lv_obj_set_style_pad_right(g2_onboarding_root_obj, 0, 0u);

    ui_onboarding_main_welcome_create_4aab90(g2_onboarding_root_obj);
    ui_onboarding_main_view_create_4ab08c(g2_onboarding_root_obj);
    ui_onboarding_menu_create_4ab6e4(g2_onboarding_root_obj);
    ui_onboarding_main_touch_tips_create_4aae38(g2_onboarding_root_obj);
    audio_uart_page_43f66c(g2_onboarding_root_obj);
    ui_onboarding_main_sub_004A9EDC();
    ui_onboarding_main_sub_004A95E8(g2_onboarding_root_obj);
}

/* Onboarding page destroy: resets the page state cells (0x20004290 back to
 * its .data value 200), tears down the tutorial animation and frees the
 * event FIFO (UI registry exit event 5, ui/a-10-onboarding). It deletes no
 * LVGL object itself. */
void ui_onboarding_main_destroy_4abba4(void)
{
    g2_onboarding_tile_index = 0;
    g2_onboarding_state_20074d74 = 0;
    g2_onboarding_anim_busy = 0;
    g2_onboarding_feature_page_open = 0;
    g2_onboarding_main_flag_20074d88 = 0;
    g2_onboarding_state_20074d80 = 0;
    g2_onboarding_state_20074d84 = 0;
    g2_onboarding_state_20004290 = 200;
    g2_onboarding_wait_peer_ack = 0u;
    onboarding_animation_deinit_50fbb6();
    if (g2_onboarding_event_fifo != NULL) {
        ui_common_api_fn_00509c96(g2_onboarding_event_fifo);
        g2_onboarding_event_fifo = NULL;
    }
}

#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* ---- 2.2.9.22: new onboarding side-menu module, span 0x51EC16..0x51F557 (no own strings; the stock
 * build replaced ui_onboarding_menu_create 8.4 0x4AD41C and onboarding_menu_show/hide_with_animation with
 * it). Context = RAM 0x20004a58 (0x9c bytes). Written from v22922/d1/onbmenu922.dis. Wired: ui_Onboarding_menu_init 0x4bcb44
 * (onboarding_menu_init_4bcb44) and the onboarding main-page callers. ---- */
#define ONB2_ITEMS        8
#define ONB2_ROW_HEIGHT   50
#define ONB2_MODE_NONE    2u
typedef struct {
    void *root;                 /* +0x00 */
    void *panel;                /* +0x04 bordered list */
    void *item[ONB2_ITEMS];     /* +0x08 rows */
    void *icon[ONB2_ITEMS];     /* +0x28 */
    void *label[ONB2_ITEMS];    /* +0x48 */
    void *badge[ONB2_ITEMS];    /* +0x68 submenu arrow */
    uint8_t mode;               /* +0x88 0 = feature list, 1 = settings list, 2 = none */
    uint8_t pad_89[3];
    int32_t sel[2];             /* +0x8c per mode */
    int32_t count;              /* +0x94 */
    uint8_t inited;             /* +0x98 */
    uint8_t pad_99[3];
} g2_onboarding_menu2_t;
_Static_assert(sizeof(g2_onboarding_menu2_t) == 0x9cu, "stock ctx 0x9c");

typedef struct {
    const void *icon;           /* +0 */
    const char *key;            /* +4 i18n key */
    uint8_t flag;               /* +8 */
    uint8_t has_arrow;          /* +9 */
    uint8_t pad_a[2];
} g2_onboarding_menu2_row_t;
_Static_assert(sizeof(g2_onboarding_menu2_row_t) == 12u, "stock row stride");

typedef struct {
    void *var; void *exec_cb; void *custom_exec_cb; void *start_cb; void *completed_cb; void *deleted_cb;
    void *get_value_cb; void *user_data; void *path_cb;
    int32_t start_value, current_value, end_value, duration, act_time;
    uint32_t playback_delay, playback_duration;
    uint8_t rest[0x20];
} g2_onb2_anim_t; /* LVGL 9 lv_anim_t, 0x60 bytes */

struct g2_icon_descriptor;
extern const struct g2_icon_descriptor g2_img_dsc_76e7dc, g2_img_dsc_76a24c, g2_img_dsc_772960,
    g2_img_dsc_773a00, g2_img_dsc_76e638, g2_img_dsc_76b6f8, g2_img_dsc_76a94c, g2_img_dsc_771dac;
extern const struct g2_icon_descriptor g2_img_dsc_922_79acbc; /* submenu arrow, 24x24 */
extern void *aeabi_memset_43c0e4(void *dst, uint32_t len, int32_t value);
extern void audio_uart_page_43f4c0(void *obj, int32_t w, int32_t h);   /* lv_obj_set_size */
extern void audio_uart_page_43f0e0(void *obj, int32_t x);              /* lv_obj_set_x */
extern void audio_uart_page_43f142(void *obj, int32_t y);              /* lv_obj_set_y */
extern int32_t audio_uart_lv_obj_x_43fc70(void *obj);                  /* lv_obj_get_x */
extern void audio_uart_display_audio_reset_441488(void *obj, uint32_t opa, uint32_t sel); /* opa */
extern void style_prop_2d_441478(void *obj, uint32_t v, uint32_t sel); /* clip_corner */
extern void audio_uart_page_layout_499678(void *label, uint32_t mode); /* lv_label_set_long_mode */
extern int32_t audio_uart_text_line_width_489934(const char *text, uint32_t length,
                                                 const void *font, int32_t letter_spacing);
extern uint32_t g2_log_module_length(const char *);                    /* strlen */
extern void audio_uart_lv_anim_init_4503d6(g2_onb2_anim_t *anim);
extern void *audio_uart_lv_anim_start_450408(const g2_onb2_anim_t *anim);
extern void audio_uart_lv_anim_values_4506ce(g2_onb2_anim_t *anim, int32_t start, int32_t end);
extern int32_t lv_anim_path_linear(const g2_onb2_anim_t *anim);
extern int32_t lv_anim_path_ease_out(const g2_onb2_anim_t *anim);
extern int32_t lv_anim_path_ease_in(const g2_onb2_anim_t *anim);

g2_onboarding_menu2_t g2_onboarding_menu2_20004a58; /* RAM 0x20004a58 */

/* ROM 0x6f9d4c: feature rows (same icons/keys as the main menu built-ins). */
static const g2_onboarding_menu2_row_t onb2_rows_a_6f9d4c[ONB2_ITEMS] = {
    {&g2_img_dsc_76e7dc, "ID_MENU_NOTIFICATIONS", 1u, 0u, {0u, 0u}},
    {&g2_img_dsc_76a24c, "ID_MENU_CONVERSATE", 1u, 0u, {0u, 0u}},
    {&g2_img_dsc_772960, "ID_MENU_TELEPROMPT", 1u, 0u, {0u, 0u}},
    {&g2_img_dsc_773a00, "ID_MENU_TRANSLATE", 1u, 0u, {0u, 0u}},
    {&g2_img_dsc_76e638, "ID_MENU_NAVIGATE", 1u, 0u, {0u, 0u}},
    {&g2_img_dsc_76b6f8, "ID_MENU_EVEN_AI", 1u, 0u, {0u, 0u}},
    {&g2_img_dsc_76a94c, "ID_MENU_DASHBOARD", 1u, 0u, {0u, 0u}},
    {&g2_img_dsc_771dac, "ID_MENU_SILENT_MODE", 1u, 0u, {0u, 0u}},
};
/* ROM 0x73cbe4: settings rows (no icons; +9 = submenu arrow). */
static const g2_onboarding_menu2_row_t onb2_rows_b_73cbe4[5] = {
    {NULL, "ID_GENERAL_DISPLAY_OFF", 0u, 0u, {0u, 0u}},
    {NULL, "ID_TRANSLATE_FROM", 0u, 1u, {0u, 0u}},
    {NULL, "ID_GENERAL_BRIGHTNESS", 0u, 1u, {0u, 0u}},
    {NULL, "ID_NAVIGATE_END_SESSION", 0u, 0u, {0u, 0u}},
    {NULL, "ID_GENERAL_CLOSE", 0u, 0u, {0u, 0u}},
};

static const char *onb2_tr(const char *key)
{
    return audio_uart_page_45fffe(key, audio_uart_page_460084(key));
}

/* 0x51ebe4 */
static void onb2_pad_all_51ebe4(void *obj, int32_t v, uint32_t sel)
{
    lv_obj_set_style_pad_left(obj, v, sel);
    lv_obj_set_style_pad_right(obj, v, sel);
    lv_obj_set_style_pad_top(obj, v, sel);
    lv_obj_set_style_pad_bottom(obj, v, sel);
}

/* 0x51ec16: widest translated row text, clamped to [min, max]. */
static int32_t onb2_text_width_51ec16(const g2_onboarding_menu2_row_t *rows, int32_t count, int32_t min, int32_t max)
{
    int32_t width = 0;
    for (int32_t i = 0; i < count; i++) {
        const char *text = onb2_tr(rows[i].key);
        const int32_t w = audio_uart_text_line_width_489934(
            text, g2_log_module_length(text), (const void *)(uintptr_t)audio_uart_ring_secondary_head_cell, 0);
        if (width < w)
            width = w;
    }
    if (width < min)
        width = min;
    if (max < width)
        width = max;
    return width;
}

/* 0x51ec84: size root / panel / rows from the text width; returns the text width. */
static int32_t onb2_layout_51ec84(const g2_onboarding_menu2_row_t *rows, int32_t count, int32_t min, int32_t max)
{
    g2_onboarding_menu2_t *m = &g2_onboarding_menu2_20004a58;
    const int32_t text_w = onb2_text_width_51ec16(rows, count, min, max);
    const int32_t row_w = (text_w + 84 + 1) & ~1;
    const int32_t panel_w = row_w + 2;
    audio_uart_page_43f4c0(m->root, panel_w + 16, ONB_PAGE_HEIGHT);
    onb2_pad_all_51ebe4(m->root, 0, 0);
    audio_uart_page_43f4c0(m->panel, panel_w, ONB_PAGE_HEIGHT);
    audio_uart_page_43f0e0(m->panel, display_driver_uled_mode_45a568() == 2u ? 16 : 0);
    audio_uart_page_43f142(m->panel, 0);
    lv_obj_set_style_pad_top(m->panel, 19, 0);
    lv_obj_set_style_pad_bottom(m->panel, 19, 0);
    lv_obj_set_style_pad_left(m->panel, 0, 0);
    lv_obj_set_style_pad_right(m->panel, 0, 0);
    for (int32_t i = 0; i < ONB2_ITEMS; i++) {
        audio_uart_page_43f4c0(m->item[i], row_w, ONB2_ROW_HEIGHT);
        audio_uart_page_43f09a(m->item[i], 0, ONB2_ROW_HEIGHT * i);
    }
    return text_w;
}

/* 0x51ed32: highlight the selected row of the current mode. */
static void onb2_refresh_51ed32(void)
{
    g2_onboarding_menu2_t *m = &g2_onboarding_menu2_20004a58;
    const int32_t sel = m->sel[m->mode]; /* stock reads +0x8c + 4 * mode, also for mode 2 */
    for (int32_t i = 0; i < m->count; i++) {
        const uint8_t active = (i == sel) ? 1u : 0u;
        const uint32_t color = audio_uart_page_44104c(active ? 0xffffffu : 0x555555u);
        audio_uart_page_44129e(m->item[i], active ? 50u : 0u, 0);
        audio_uart_page_44140e(m->label[i], color, 0);
        audio_uart_page_4413ce(m->icon[i], active ? 255u : 64u, 0);
        audio_uart_page_4413ce(m->badge[i], active ? 255u : 80u, 0);
    }
}

/* 0x51ede0: mode 0, the eight feature rows (icon + label), five shown. */
static void onb2_build_features_51ede0(void)
{
    g2_onboarding_menu2_t *m = &g2_onboarding_menu2_20004a58;
    const g2_onboarding_menu2_row_t *rows = onb2_rows_a_6f9d4c;
    m->count = ONB2_ITEMS;
    const int32_t text_w = onb2_layout_51ec84(rows, m->count, 0, 176);
    for (int32_t i = 0; i < ONB2_ITEMS; i++) {
        audio_uart_page_43dfa4(m->item[i], LV_OBJ_FLAG_HIDDEN);
        audio_uart_page_498680(m->icon[i], rows[i].icon);
        audio_uart_page_43f4c0(m->icon[i], 24, 24);
        audio_uart_page_43dfa4(m->icon[i], LV_OBJ_FLAG_HIDDEN);
        audio_uart_page_43f09a(m->icon[i], 24, 12);
        audio_uart_page_49942e(m->label[i], onb2_tr(rows[i].key));
        audio_uart_page_43f506(m->label[i], text_w);
        audio_uart_page_43f568(m->label[i],
                               ((const int32_t *)(uintptr_t)audio_uart_ring_secondary_head_cell)[3]); /* line_height */
        audio_uart_page_layout_499678(m->label[i], 1u);
        audio_uart_page_43dfa4(m->label[i], LV_OBJ_FLAG_HIDDEN);
        audio_uart_page_43f09a(m->label[i], 60, 10);
        audio_uart_page_43ded4(m->badge[i], LV_OBJ_FLAG_HIDDEN);
    }
    for (int32_t i = 5; i < ONB2_ITEMS; i++)
        audio_uart_page_43ded4(m->item[i], LV_OBJ_FLAG_HIDDEN);
}

/* 0x51eeea: mode 1, the five settings rows (label + optional arrow). */
static void onb2_build_settings_51eeea(void)
{
    g2_onboarding_menu2_t *m = &g2_onboarding_menu2_20004a58;
    const g2_onboarding_menu2_row_t *rows = onb2_rows_b_73cbe4;
    const uint32_t dims = ((const uint32_t *)(const void *)&g2_img_dsc_922_79acbc)[1];
    m->count = 5;
    const int32_t text_w = onb2_layout_51ec84(rows, m->count, 142, 205);
    const int32_t arrow_h = (int32_t)(dims >> 16);
    const int32_t arrow_x = ((text_w + 84 + 1) & ~1) - 24 - (int32_t)(uint16_t)dims;
    for (int32_t i = 0; i < 5; i++) {
        audio_uart_page_43dfa4(m->item[i], LV_OBJ_FLAG_HIDDEN);
        audio_uart_page_43ded4(m->icon[i], LV_OBJ_FLAG_HIDDEN);
        audio_uart_page_49942e(m->label[i], onb2_tr(rows[i].key));
        audio_uart_page_43f506(m->label[i], text_w);
        audio_uart_page_43f568(m->label[i],
                               ((const int32_t *)(uintptr_t)audio_uart_ring_secondary_head_cell)[3]); /* line_height */
        audio_uart_page_layout_499678(m->label[i], 1u);
        audio_uart_page_43dfa4(m->label[i], LV_OBJ_FLAG_HIDDEN);
        audio_uart_page_43f09a(m->label[i], 24, 10);
        if (rows[i].has_arrow != 0u) {
            audio_uart_page_498680(m->badge[i], &g2_img_dsc_922_79acbc);
            audio_uart_page_43f4c0(m->badge[i], LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            audio_uart_page_43dfa4(m->badge[i], LV_OBJ_FLAG_HIDDEN);
            audio_uart_page_43f09a(m->badge[i], arrow_x, (ONB2_ROW_HEIGHT - arrow_h) / 2);
        } else {
            audio_uart_page_43ded4(m->badge[i], LV_OBJ_FLAG_HIDDEN);
        }
    }
    for (int32_t i = 5; i < ONB2_ITEMS; i++)
        audio_uart_page_43ded4(m->item[i], LV_OBJ_FLAG_HIDDEN);
}

/* 0x51f03e */
void onboarding_menu2_set_mode_51f03e(uint8_t mode)
{
    g2_onboarding_menu2_t *m = &g2_onboarding_menu2_20004a58;
    if (m->inited == 0u || mode >= 2u || m->mode == mode)
        return;
    m->mode = mode;
    if (mode == 1u)
        onb2_build_settings_51eeea();
    else
        onb2_build_features_51ede0();
    onb2_refresh_51ed32();
    audio_uart_page_43f66c(m->root);
}

/* 0x51f082 / 0x51f08a: anim exec callbacks. */
static void onb2_anim_set_x_51f082(void *obj, int32_t v)
{
    audio_uart_page_43f0e0(obj, v);
}
static void onb2_anim_nop_51f08a(void *obj, int32_t v)
{
    (void)obj;
    (void)v;
}

/* 0x51f08c: 200 ms no-op anim on the root, used as a delay before completed_cb. */
static int32_t onb2_delay_51f08c(void *completed_cb)
{
    g2_onboarding_menu2_t *m = &g2_onboarding_menu2_20004a58;
    g2_onb2_anim_t a;
    if (m->inited == 0u || m->root == NULL)
        return 0;
    audio_uart_lv_anim_init_4503d6(&a);
    a.var = m->root;
    audio_uart_lv_anim_values_4506ce(&a, 0, 0);
    a.duration = 200;
    a.exec_cb = (void *)onb2_anim_nop_51f08a;
    a.path_cb = (void *)lv_anim_path_linear;
    if (completed_cb != NULL)
        a.completed_cb = completed_cb;
    audio_uart_lv_anim_start_450408(&a);
    return 1;
}

/* 0x51f0f6: 250 ms x slide of the root. */
static int32_t onb2_slide_51f0f6(int32_t from, int32_t to, void *path_cb, void *completed_cb)
{
    g2_onboarding_menu2_t *m = &g2_onboarding_menu2_20004a58;
    g2_onb2_anim_t a;
    if (m->inited == 0u || m->root == NULL)
        return 0;
    audio_uart_page_43dfa4(m->root, LV_OBJ_FLAG_HIDDEN);
    audio_uart_page_43f0e0(m->root, from);
    audio_uart_lv_anim_init_4503d6(&a);
    a.var = m->root;
    audio_uart_lv_anim_values_4506ce(&a, from, to);
    a.duration = 250;
    a.exec_cb = (void *)onb2_anim_set_x_51f082;
    a.path_cb = path_cb;
    if (completed_cb != NULL)
        a.completed_cb = completed_cb;
    audio_uart_lv_anim_start_450408(&a);
    return 1;
}

int32_t onboarding_menu2_width_51f504(void);
void onboarding_menu2_hide_51f3d8(void);

/* 0x51f180: build the module on parent (entry; called by ui_Onboarding_menu_init 0x4bcb44). */
int32_t onboarding_menu2_init_51f180(void *parent)
{
    g2_onboarding_menu2_t *m = &g2_onboarding_menu2_20004a58;
    if (parent == NULL)
        return -1;
    aeabi_memset_43c0e4(m, sizeof(*m), 0);
    m->mode = ONB2_MODE_NONE;
    m->sel[0] = 3;
    m->sel[1] = 0;
    m->root = audio_uart_page_43de82(parent);
    audio_uart_page_44127e(m->root, audio_uart_page_44104c(0), 0);
    audio_uart_page_44129e(m->root, 255u, 0);
    lv_obj_set_style_border_width(m->root, 0, 0);
    lv_obj_set_style_radius(m->root, 0, 0);
    onb2_pad_all_51ebe4(m->root, 0, 0);
    audio_uart_page_43dfa4(m->root, LV_OBJ_FLAG_CLICKABLE);
    audio_uart_page_43dfa4(m->root, LV_OBJ_FLAG_SCROLLABLE);
    audio_uart_page_43ded4(m->root, LV_OBJ_FLAG_FLOATING);
    m->panel = audio_uart_page_43de82(m->root);
    audio_uart_page_43f09a(m->panel, 0, 0);
    audio_uart_page_44127e(m->panel, audio_uart_page_44104c(0), 0);
    audio_uart_page_44129e(m->panel, 255u, 0);
    lv_obj_set_style_border_width(m->panel, 1, 0);
    audio_uart_page_4412ec(m->panel, audio_uart_page_44104c(0xffffffu), 0);
    lv_obj_set_style_radius(m->panel, 6, 0);
    style_prop_2d_441478(m->panel, 0u, 0);
    audio_uart_page_43dfa4(m->panel, LV_OBJ_FLAG_CLICKABLE);
    audio_uart_page_43dfa4(m->panel, LV_OBJ_FLAG_SCROLLABLE);
    for (int32_t i = 0; i < ONB2_ITEMS; i++) {
        m->item[i] = audio_uart_page_43de82(m->panel);
        audio_uart_page_44127e(m->item[i], audio_uart_page_44104c(0), 0);
        audio_uart_page_44129e(m->item[i], 0u, 0);
        lv_obj_set_style_border_width(m->item[i], 0, 0);
        onb2_pad_all_51ebe4(m->item[i], 0, 0);
        audio_uart_page_43dfa4(m->item[i], LV_OBJ_FLAG_CLICKABLE);
        audio_uart_page_43dfa4(m->item[i], LV_OBJ_FLAG_SCROLLABLE);
        m->icon[i] = audio_uart_page_498668(m->item[i]);
        audio_uart_page_44127e(m->icon[i], audio_uart_page_44104c(0), 0);
        m->label[i] = audio_uart_page_499416(m->item[i]);
        audio_uart_page_43f568(m->label[i], LV_SIZE_CONTENT);
        audio_uart_page_44143e(m->label[i], audio_uart_ring_secondary_head_cell, 0);
        m->badge[i] = audio_uart_page_498668(m->item[i]);
        audio_uart_page_43ded4(m->badge[i], LV_OBJ_FLAG_HIDDEN);
    }
    m->inited = 1u;
    onboarding_menu2_set_mode_51f03e(0u);
    onboarding_menu2_hide_51f3d8();
    return 0;
}

/* 0x51f364 */
void onboarding_menu2_reset_51f364(void)
{
    aeabi_memset_43c0e4(&g2_onboarding_menu2_20004a58, sizeof(g2_onboarding_menu2_20004a58), 0);
    g2_onboarding_menu2_20004a58.mode = ONB2_MODE_NONE;
}

/* 0x51f37c: switch mode and show (no slide); offscreen unless at_origin. */
void onboarding_menu2_show_51f37c(uint8_t mode, uint8_t visible, uint8_t panel_opa, uint8_t at_origin)
{
    g2_onboarding_menu2_t *m = &g2_onboarding_menu2_20004a58;
    if (m->inited == 0u)
        return;
    onboarding_menu2_set_mode_51f03e(mode);
    if (visible == 0u) {
        onboarding_menu2_hide_51f3d8();
        return;
    }
    audio_uart_page_43dfa4(m->root, LV_OBJ_FLAG_HIDDEN);
    audio_uart_display_audio_reset_441488(m->root, 255u, 0);
    audio_uart_display_audio_reset_441488(m->panel, panel_opa, 0);
    audio_uart_page_43f0e0(m->root, at_origin != 0u ? 0 : -onboarding_menu2_width_51f504());
}

/* 0x51f3d8 */
void onboarding_menu2_hide_51f3d8(void)
{
    g2_onboarding_menu2_t *m = &g2_onboarding_menu2_20004a58;
    if (m->inited == 0u || m->root == NULL)
        return;
    audio_uart_page_43f0e0(m->root, -onboarding_menu2_width_51f504());
    audio_uart_page_43ded4(m->root, LV_OBJ_FLAG_HIDDEN);
}

/* 0x51f404 */
int32_t onboarding_menu2_slide_in_51f404(void *completed_cb)
{
    return onb2_slide_51f0f6(-onboarding_menu2_width_51f504(), 0, (void *)lv_anim_path_ease_out, completed_cb);
}

/* 0x51f41a */
int32_t onboarding_menu2_slide_out_51f41a(void *completed_cb)
{
    const int32_t w = onboarding_menu2_width_51f504();
    return onb2_slide_51f0f6(audio_uart_lv_obj_x_43fc70(g2_onboarding_menu2_20004a58.root), -w,
                             (void *)lv_anim_path_ease_in, completed_cb);
}

/* 0x51f43a */
void onboarding_menu2_select_51f43a(int32_t index)
{
    g2_onboarding_menu2_t *m = &g2_onboarding_menu2_20004a58;
    if (m->inited == 0u || index < -1 || index >= m->count)
        return;
    m->sel[m->mode] = index;
    onb2_refresh_51ed32();
}

/* 0x51f468 */
int32_t onboarding_menu2_selected_51f468(void)
{
    const g2_onboarding_menu2_t *m = &g2_onboarding_menu2_20004a58;
    if (m->inited == 0u || m->mode >= 2u)
        return -1;
    return m->sel[m->mode];
}

/* 0x51f48e: step the selection (wraps; from none: first/last), then the 200 ms delay anim. */
int32_t onboarding_menu2_step_51f48e(int32_t dir, void *completed_cb)
{
    g2_onboarding_menu2_t *m = &g2_onboarding_menu2_20004a58;
    int32_t sel;
    if (m->inited == 0u || m->mode >= 2u || dir == 0)
        return 0;
    sel = m->sel[m->mode];
    if (sel < 0)
        sel = (dir >= 1) ? 0 : m->count - 1;
    else
        sel = (sel + ((dir >= 1) ? 1 : -1) + m->count) % m->count;
    m->sel[m->mode] = sel;
    onb2_refresh_51ed32();
    return onb2_delay_51f08c(completed_cb);
}

/* 0x51f504 */
int32_t onboarding_menu2_width_51f504(void)
{
    g2_onboarding_menu2_t *m = &g2_onboarding_menu2_20004a58;
    if (m->inited == 0u || m->root == NULL)
        return 0;
    audio_uart_page_43f66c(m->root);
    return audio_uart_lv_obj_width_43fd9e(m->root);
}

/* ---- 2.2.9.22: new onboarding translate demo page, stock D:\...\app\gui\onboarding\ui_onboarding_translate_page.c,
 * span 0x51F558..0x51F927 (v22922/d1/onbtr922.dis). Ctx RAM 0x20075d68 (24 B). Reuses the conversate prep-notes
 * frame animation (0x576aac create, 0x576b42 stop, 0x576b5a restart). Wired: init from page create 0x4bcb94, deinit/
 * show/hide/replay/visible/root at their stock call sites (checked at bar iu). ---- */
typedef struct {
    void *root;       /* +0x00 */
    void *anim_box;   /* +0x04 */
    void *anim;       /* +0x08 */
    void *pair_label; /* +0x0c */
    void *text_box;   /* +0x10 */
    void *text_label; /* +0x14 */
} g2_onboarding_translate_t;
_Static_assert(sizeof(g2_onboarding_translate_t) == 24u, "stock ctx 24");
g2_onboarding_translate_t g2_onboarding_translate_20075d68; /* RAM 0x20075d68 */

#define ONBT_LV_PCT_100 0x20000064 /* LV_PCT(100) */
extern const uint8_t g2_translate_lang_pair_font[];          /* ROM 0x7547b8 (922 0x77bb9c) lv_font_t */
extern uint32_t audio_uart_ring_primary_head_cell;           /* RAM 0x200746dc (922 0x200769ac): active lv_font_t * */
extern int32_t ui_common_api_fn_00509f7a(int32_t *x, int32_t *y);
extern int32_t audio_uart_lv_obj_height_43fdda(void *obj);
extern void audio_uart_page_4411aa(void *obj, int32_t v, uint32_t sel);           /* max_height */
extern void lv_obj_set_scrollbar_mode(void *obj, uint32_t mode);
extern void audio_uart_page_44144c(void *obj, int32_t v, uint32_t sel);           /* text_line_space */
extern void audio_uart_page_44145a(void *obj, uint32_t align, uint32_t sel);      /* text_align */
extern void lv_obj_delete(void *obj);
extern uint32_t audio_terminal_ui_object_valid_43e2ea(void *object);              /* lv_obj_is_valid */
extern uint32_t audio_uart_lv_obj_has_flag_43e0e0(void *obj, uint32_t flag);
extern uint32_t audio_conversate_pre_notes_anim_create_58c7a0(uint32_t parent, uint32_t complete);
extern void audio_conversate_route_before_release_58c836(uint32_t handle);        /* stops the frame anim */
extern uint32_t audio_conversate_route_release_58c84e(uint32_t handle);           /* restarts it */
extern int32_t audio_uart_master_display_refresh(uint32_t app, const void *data, uint16_t len, uint32_t flags);
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t, const char *, const char *, const char *, uint32_t, const char *, ...);
extern uint32_t compress_log_output(uint32_t, const char *, const char *, ...);

static const char onbt_tag[] = "onboarding.translate"; /* 2.2.9.22 ROM 0x7a6670 */
static const char onbt_file[] =
    "D:\\01_workspace\\s200_ap510b_iar_git\\app\\gui\\onboarding\\ui_onboarding_translate_page.c"; /* ROM 0x7018e4 */
static const char onbt_init_fn[] = "ui_onboarding_translate_page_init";       /* ROM 0x784230 */
static const char onbt_anim_fail[] = "failed to create translate animation";  /* ROM 0x777c18 */
static const char onbt_anim_fail_s[] = "[onboarding.translate]failed to create translate animation"; /* ROM 0x73ce00 */
static const char onbt_demo[] = "ID_ONBOARDING_TRANSLATE_DEMO";               /* ROM 0x78fc28 */
static const char onbt_demo_pair[] = "ID_ONBOARDING_TRANSLATE_DEMO_PAIR";     /* ROM 0x784254 */
static const uint8_t onbt_replay_cmd = 18u;                                   /* ROM 0x7b9aa2 */

uint8_t onboarding_translate_visible_51f8f8(void);

/* 0x51f58a: frame anim completed; the master asks the display to replay (refresh app 16, [18]). */
static void onbt_anim_done_51f58a(void *anim)
{
    uint8_t cmd;
    (void)anim;
    if (display_driver_uled_mode_45a568() == 1u && onboarding_translate_visible_51f8f8() != 0u) {
        cmd = onbt_replay_cmd;
        (void)audio_uart_master_display_refresh(16u, &cmd, 1u, 0u);
    }
}

/* 0x51f5b6: black, borderless, unpadded, not scrollable. (0x51f558 = second stock copy of pad_all.) */
static void onbt_plain_51f5b6(void *obj)
{
    audio_uart_page_44127e(obj, audio_uart_page_44104c(0), 0);
    audio_uart_page_44129e(obj, 255u, 0);
    lv_obj_set_style_border_width(obj, 0, 0);
    lv_obj_set_style_outline_width(obj, 0, 0);
    lv_obj_set_style_shadow_width(obj, 0, 0);
    lv_obj_set_style_radius(obj, 0, 0);
    onb2_pad_all_51ebe4(obj, 0, 0);
    audio_uart_page_43dfa4(obj, LV_OBJ_FLAG_SCROLLABLE);
}

/* 0x51f610 (ui_onboarding_translate_page_init): build the page hidden on parent; 0 or -1. */
int32_t onboarding_translate_page_init_51f610(void *parent)
{
    g2_onboarding_translate_t *t = &g2_onboarding_translate_20075d68;
    int32_t x, y;
    if (parent == NULL)
        return -1;
    aeabi_memset_43c0e4(t, sizeof(*t), 0);
    x = 0;
    y = 0;
    (void)ui_common_api_fn_00509f7a(&x, &y);
    t->root = audio_uart_page_43de82(parent);
    {
        const int32_t h = audio_uart_lv_obj_height_43fdda(parent);
        audio_uart_page_43f4c0(t->root, audio_uart_lv_obj_width_43fd9e(parent), h);
    }
    audio_uart_page_43f09a(t->root, x, y);
    onbt_plain_51f5b6(t->root);

    t->text_box = audio_uart_page_43de82(t->root);
    audio_uart_page_43f4c0(t->text_box, ONBT_LV_PCT_100, LV_SIZE_CONTENT);
    audio_uart_page_4411aa(t->text_box, 84, 0);
    lv_obj_align_43f6b8(t->text_box, 5u, 0, 0);
    onbt_plain_51f5b6(t->text_box);
    lv_obj_set_scrollbar_mode(t->text_box, 0u);
    t->text_label = audio_uart_page_499416(t->text_box);
    audio_uart_page_43f4c0(t->text_label, ONBT_LV_PCT_100, LV_SIZE_CONTENT);
    lv_obj_align_43f6b8(t->text_label, 5u, 0, 0);
    audio_uart_page_44140e(t->text_label, audio_uart_page_44104c(0xffffffu), 0);
    audio_uart_page_44143e(t->text_label, audio_uart_ring_primary_head_cell, 0);
    audio_uart_page_44144c(t->text_label, 28 - ((const int32_t *)(uintptr_t)audio_uart_ring_primary_head_cell)[3] /* line_height */, 0);
    audio_uart_page_44129e(t->text_label, 0u, 0);
    lv_obj_set_style_border_width(t->text_label, 0, 0);
    onb2_pad_all_51ebe4(t->text_label, 0, 0);
    audio_uart_page_layout_499678(t->text_label, 0u);
    audio_uart_page_44145a(t->text_label, 1u, 0);
    audio_uart_page_49942e(t->text_label, onb2_tr(onbt_demo));

    t->anim_box = audio_uart_page_43de82(t->root);
    audio_uart_page_43f4c0(t->anim_box, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    audio_uart_page_43f09a(t->anim_box, 0, 166);
    onbt_plain_51f5b6(t->anim_box);
    t->anim = (void *)(uintptr_t)audio_conversate_pre_notes_anim_create_58c7a0(
        (uint32_t)(uintptr_t)t->anim_box, (uint32_t)(uintptr_t)onbt_anim_done_51f58a);
    if (t->anim == NULL) {
        if ((audio_log_flags() & 2u) != 0u)
            audio_log_extended(1u, onbt_tag, onbt_file, onbt_init_fn, 113u, onbt_anim_fail);
        if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
            (void)compress_log_output(0x04000000u, onbt_anim_fail_s, onbt_anim_fail_s);
        lv_obj_delete(t->root);
        aeabi_memset_43c0e4(t, sizeof(*t), 0);
        return -1;
    }
    audio_uart_page_43f4c0(t->anim, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_align_43f6b8(t->anim, 7u, 0, 0);
    t->pair_label = audio_uart_page_499416(t->anim_box);
    audio_uart_page_43f4c0(t->pair_label, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    audio_uart_page_43f6d6(t->pair_label, t->anim, 20u, 16, 0);
    audio_uart_page_44140e(t->pair_label, audio_uart_page_44104c(0xffffffu), 0);
    audio_uart_page_44143e(t->pair_label, (uint32_t)(uintptr_t)g2_translate_lang_pair_font, 0);
    audio_uart_page_49942e(t->pair_label, onb2_tr(onbt_demo_pair));
    audio_conversate_route_before_release_58c836((uint32_t)(uintptr_t)t->anim);
    audio_uart_display_audio_reset_441488(t->root, 0u, 0);
    audio_uart_page_43ded4(t->root, LV_OBJ_FLAG_HIDDEN);
    return 0;
}

/* 0x51f84c: stop the anim and forget the objects (they go with the parent). */
void onboarding_translate_deinit_51f84c(void)
{
    g2_onboarding_translate_t *t = &g2_onboarding_translate_20075d68;
    if (t->anim != NULL && audio_terminal_ui_object_valid_43e2ea(t->anim) != 0u)
        audio_conversate_route_before_release_58c836((uint32_t)(uintptr_t)t->anim);
    aeabi_memset_43c0e4(t, sizeof(*t), 0);
}

/* 0x51f872: show and (re)start the anim. Stock sets style opa 0 here too (0x51f88e). */
void onboarding_translate_show_51f872(void)
{
    g2_onboarding_translate_t *t = &g2_onboarding_translate_20075d68;
    if (t->root == NULL || audio_terminal_ui_object_valid_43e2ea(t->root) == 0u)
        return;
    audio_uart_display_audio_reset_441488(t->root, 0u, 0);
    audio_uart_page_43dfa4(t->root, LV_OBJ_FLAG_HIDDEN);
    (void)audio_conversate_route_release_58c84e((uint32_t)(uintptr_t)t->anim);
}

/* 0x51f8a2 */
void onboarding_translate_hide_51f8a2(void)
{
    g2_onboarding_translate_t *t = &g2_onboarding_translate_20075d68;
    if (t->root == NULL || audio_terminal_ui_object_valid_43e2ea(t->root) == 0u)
        return;
    audio_conversate_route_before_release_58c836((uint32_t)(uintptr_t)t->anim);
    audio_uart_display_audio_reset_441488(t->root, 0u, 0);
    audio_uart_page_43ded4(t->root, LV_OBJ_FLAG_HIDDEN);
}

/* 0x51f8d2: replay the anim while shown (Onboarding_ReflashEventHandler 0x4bb34a). */
void onboarding_translate_replay_51f8d2(void)
{
    g2_onboarding_translate_t *t = &g2_onboarding_translate_20075d68;
    if (onboarding_translate_visible_51f8f8() == 0u || t->anim == NULL ||
        audio_terminal_ui_object_valid_43e2ea(t->anim) == 0u)
        return;
    (void)audio_conversate_route_release_58c84e((uint32_t)(uintptr_t)t->anim);
}

/* 0x51f8f8 */
uint8_t onboarding_translate_visible_51f8f8(void)
{
    void *root = g2_onboarding_translate_20075d68.root;
    if (root == NULL || audio_terminal_ui_object_valid_43e2ea(root) == 0u)
        return 0u;
    return audio_uart_lv_obj_has_flag_43e0e0(root, LV_OBJ_FLAG_HIDDEN) == 0u ? 1u : 0u;
}

/* 0x51f922 */
void *onboarding_translate_root_51f922(void)
{
    return g2_onboarding_translate_20075d68.root;
}

/* ---- 2.2.9.22 onboarding O2 piece H1: app process requests from the phone (handshake state), stock
 * ui_onboarding_main_page.c 0x4B9C20..0x4B9D8B (v22922/d1/onbhs922.dis). Wired through onboarding.c (922 block). ---- */
extern uint8_t g2_onboarding_process[8]; /* RAM 0x200f4800 (2.2.9.22 0x200f4bb0): +0 process_id, +1 substep */
/* 2.2.9.22 RAM 0x200770d0: request saved by Onboarding_SaveAppProcessRequest, consumed by 0x4b9dd4. */
typedef struct {
    uint8_t pending;  /* +0 */
    uint8_t process;  /* +1 */
    uint8_t substep;  /* +2 */
    uint8_t route;    /* +3 1..2 */
} g2_onb_app_request_t;
g2_onb_app_request_t g2_onboarding_app_request_200770d0;
/* 2.2.9.22 RAM 0x200770d4: request being shown (3 bytes). */
uint8_t g2_onboarding_app_current_200770d4[3];

#define ONB_APP_PROCESS_CMD 21u
static const char onbh_tag[] = "onboarding.ui"; /* 2.2.9.22 ROM 0x7b3ac4 */
static const char onbh_file[] =
    "D:\\01_workspace\\s200_ap510b_iar_git\\app\\gui\\onboarding\\ui_onboarding_main_page.c"; /* ROM 0x7070f4 */
static const char onbh_save_fn[] = "Onboarding_SaveAppProcessRequest"; /* ROM 0x783eac */
static const char onbh_invalid[] = "invalid app process request: process=%d, route=%d"; /* ROM 0x7543c4 */
static const char onbh_invalid_s[] = "[onboarding.ui]invalid app process request: process=%d, route=%d"; /* ROM 0x727688 */
static const char onbh_saved[] = "saved app process request: substep=%d, route=%d"; /* ROM 0x75fc18 */
static const char onbh_saved_s[] = "[onboarding.ui]saved app process request: substep=%d, route=%d"; /* ROM 0x731b90 */

/* 0x4b9c20 (Onboarding_ui_event_handler 0x46e1a8, Onboarding_ReflashEventHandler 0x4bb0f8): message
 * {21, process, substep, route}; only process 2 with route 1..2 is kept. Log lines 529 / 538. */
void Onboarding_SaveAppProcessRequest_4b9c20(const uint8_t *data, uint32_t len)
{
    uint8_t route;

    if (data == NULL || len < 4u || data[0] != ONB_APP_PROCESS_CMD)
        return;
    route = data[3];
    if (data[1] != 2u || route == 0u || route >= 3u) {
        if ((audio_log_flags() & 2u) != 0u)
            audio_log_extended(2u, onbh_tag, onbh_file, onbh_save_fn, G2_FW_SINCE(2, 3, 2, 14, 814u, 529u), onbh_invalid, data[1], route);
        if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
            (void)compress_log_output(0x08800000u, onbh_invalid_s, onbh_invalid_s, data[1], route);
        return;
    }
    g2_onboarding_app_request_200770d0.pending = 1u;
    g2_onboarding_app_request_200770d0.process = data[1];
    g2_onboarding_app_request_200770d0.substep = data[2];
    g2_onboarding_app_request_200770d0.route = route;
    if ((audio_log_flags() & 2u) != 0u)
        audio_log_extended(3u, onbh_tag, onbh_file, onbh_save_fn, G2_FW_SINCE(2, 3, 2, 14, 823u, 538u), onbh_saved,
                           g2_onboarding_app_request_200770d0.substep, route);
    if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
        (void)compress_log_output(0x0c800000u, onbh_saved_s, onbh_saved_s, g2_onboarding_app_request_200770d0.substep,
                                  route);
}

/* 0x4b9d44: forget the shown request. */
void onboarding_app_current_clear_4b9d44(void)
{
    aeabi_memset_43c0e4(g2_onboarding_app_current_200770d4, sizeof(g2_onboarding_app_current_200770d4), 0);
}

/* 0x4b9d56 (Onboarding_ProcessNext 0x4bb824): substep 19, slot 0. */
void onboarding_app_current_advance_4b9d56(void)
{
    g2_onboarding_app_current_200770d4[1] = 19u;
    g2_onboarding_app_current_200770d4[2] = 0u;
}

/* 0x4b9d64 (0x4bbc14): a request is shown for the current substep and this slot. */
uint8_t onboarding_app_current_is_4b9d64(uint8_t slot)
{
    if (g2_onboarding_app_current_200770d4[0] == 0u || g2_onboarding_app_current_200770d4[1] != g2_onboarding_process[1] ||
        g2_onboarding_app_current_200770d4[2] != slot)
        return 0u;
    return 1u;
}

/* 0x4b9e72: replay one key record queued while an animation ran (the older builds inline this as
 * ONB_REPLAY_QUEUED_KEY in every completed callback; 922 calls it from 0x4b9eba/0x4b9ee4/0x4b9f10 and 0x4b9f54..).
 * The record type is g2_onboarding_key_msg_t (8 bytes, ui/a-18-onboarding-main-page). */
extern int32_t ui_common_api_fn_00509dfa(void *fifo);                           /* 922 0x5243ee: 1 empty */
extern int32_t ui_common_api_fn_00509e14(void *fifo, void *data, uint32_t len); /* 922 0x524408 fifo_pop */
extern int32_t ui_onboarding_main_sub_004A979C(const uint8_t *raw, int32_t offset, void *out); /* 922 0x4baef8 */
uint32_t onboarding_key_apply_4baf46(const uint8_t *msg);                       /* 922 0x4baf46 (piece H10) */

void onboarding_replay_queued_key_4b9e72(void)
{
    uint32_t msg[2];
    uint8_t raw[12];

    if (g2_onboarding_event_fifo == NULL || ui_common_api_fn_00509dfa(g2_onboarding_event_fifo) != 0)
        return;
    aeabi_memset_43c0e4(raw, 10u, 0);
    (void)ui_common_api_fn_00509e14(g2_onboarding_event_fifo, raw, 7u);
    if (ui_onboarding_main_sub_004A979C(raw, 0, msg) == 0)
        (void)onboarding_key_apply_4baf46((const uint8_t *)msg);
}

/* 0x4b99e8 (callers in 0x4b9a04 apply_ui_config): show (remove HIDDEN) or hide (add HIDDEN) a non-NULL object.
 * 922 0x43e6cc / 0x43e5fc are the 6.10 0x43dfa4 / 0x43ded4 flag helpers. */
void onboarding_set_visible_4b99e8(void *obj, uint8_t show)
{
    if (obj == NULL)
        return;
    if (show != 0u)
        audio_uart_page_43dfa4(obj, LV_OBJ_FLAG_HIDDEN);
    else
        audio_uart_page_43ded4(obj, LV_OBJ_FLAG_HIDDEN);
}

/* ---- 2.2.9.22 O2 piece H3: busy check and request consume (0x4b9d0a, 0x4b9d8c, 0x4b9dd4). Try-start 0x4b9e52 and the
 * completed callbacks 0x4b9eba/0x4b9ee4/0x4b9f10 follow with the 922 Onboarding_ProcessStart. ---- */
extern int32_t g2_onboarding_opened_page;          /* RAM 0x20074d70 (922 0x200770c0) 0 news, 1 stock */
extern void *g2_onboarding_main_obj_20074ce0;      /* RAM 0x20074ce0 (922 0x2007703c) tile list */
extern void *g2_onboarding_mutex;                  /* RAM 0x20074830 (922 0x20076b50) */
extern int32_t osMutexAcquire(void *mutex, uint32_t timeout);
extern int32_t osMutexRelease(void *mutex);
extern void ui_common_api_fn_00509f52(void *fifo); /* 922 0x524546 reset */
extern void audio_uart_lv_scroll_to_y_44ea04(void *obj, int32_t y, uint32_t anim); /* 922 0x451310 */
extern void ui_onboarding_main_sub_004A859E(int32_t index, uint8_t alt_shade);      /* 922 0x4b9976 indicator */
extern void ui_onboarding_main_sub_004A9E48(void);  /* 922 0x4bb638 close the feature page */
extern uint8_t onboarding_news_is_busy_51f98e(void);
extern uint8_t onboarding_stock_is_busy_5222da(void);
extern uint8_t onboarding_route_slot_48608a(uint8_t route);

/* 0x4b9d0a: an animation runs on the main page or on the open news / stock page. */
uint8_t onboarding_is_busy_4b9d0a(void)
{
    if (g2_onboarding_anim_busy != 0)
        return 1u;
    if (g2_onboarding_feature_page_open == 1) {
        if (g2_onboarding_opened_page == 0)
            return onboarding_news_is_busy_51f98e();
        if (g2_onboarding_opened_page == 1)
            return onboarding_stock_is_busy_5222da();
    }
    return 0u;
}

/* 0x4b9d8c: slot 1 (route 1) opens on the stock tile: close the feature page, select tile 1 and scroll to it. */
void onboarding_app_apply_slot_4b9d8c(uint8_t slot)
{
    if (slot != 1u)
        return;
    if (g2_onboarding_feature_page_open == 1)
        ui_onboarding_main_sub_004A9E48();
    g2_onboarding_opened_page = 1;
    g2_onboarding_tile_index = 1;
    if (g2_onboarding_main_obj_20074ce0 != NULL)
        audio_uart_lv_scroll_to_y_44ea04(g2_onboarding_main_obj_20074ce0, 304, 0u);
    ui_onboarding_main_sub_004A859E(1, 0u);
}

/* 0x4b9dd4 (Onboarding_ProcessStart): take the saved request, drop queued keys, record it as current and move the
 * process to it under the onboarding mutex. Returns 1 when a request was applied. */
uint8_t onboarding_app_consume_request_4b9dd4(void)
{
    g2_onb_app_request_t req;

    if (g2_onboarding_app_request_200770d0.pending == 0u || onboarding_is_busy_4b9d0a() != 0u)
        return 0u;
    req = g2_onboarding_app_request_200770d0;
    aeabi_memset_43c0e4(&g2_onboarding_app_request_200770d0, 4u, 0);
    if (g2_onboarding_event_fifo != NULL)
        ui_common_api_fn_00509f52(g2_onboarding_event_fifo);
    g2_onboarding_app_current_200770d4[0] = req.route;
    g2_onboarding_app_current_200770d4[1] = req.substep;
    g2_onboarding_app_current_200770d4[2] = onboarding_route_slot_48608a(req.route);
    (void)osMutexAcquire(g2_onboarding_mutex, 0xffffffffu);
    g2_onboarding_process[0] = req.process;
    g2_onboarding_process[1] = req.substep;
    (void)osMutexRelease(g2_onboarding_mutex);
    onboarding_app_apply_slot_4b9d8c(g2_onboarding_app_current_200770d4[2]);
    return 1u;
}

/* ---- 2.2.9.22 O2 piece H4: screen layout records (0x4b9a04). ---- */
extern void *g2_onboarding_main_obj_20074ce8; /* RAM 0x20074ce8 (922 0x20077044) feature page container */
extern void *g2_onboarding_main_obj_20074cec; /* RAM 0x20074cec (922 0x20077048) welcome container */
extern void *g2_onboarding_main_obj_20074cfc; /* RAM 0x20074cfc (922 0x20077058) tip container */
extern void *g2_onboarding_main_obj_20074d0c; /* RAM 0x20074d0c (922 0x20077068) main view container */
extern void onboarding_animation_stop_all_51e9a6(void);

/* Per-screen layout (ROM tables such as 0x7b66bc for process 3): which parts are shown and at what opacity. */
typedef struct {
    uint32_t show;           /* +0 b0 tip, b1 main view + tile list, b2 feature page, b3 side menu, b4 translate */
    uint8_t main_opa;        /* +4 */
    uint8_t feature_opa;     /* +5 */
    uint8_t menu_panel_opa;  /* +6 */
    uint8_t translate_opa;   /* +7 */
    uint8_t menu_mode;       /* +8 */
    uint8_t menu_at_origin;  /* +9 */
    uint8_t indicator;       /* +10 refresh the page dots */
    uint8_t indicator_alt;   /* +11 */
} g2_onboarding_layout_t;
_Static_assert(sizeof(g2_onboarding_layout_t) == 12u, "layout record");

static void onboarding_layout_opa(void *obj, uint8_t show, uint8_t opa)
{
    if (obj != NULL)
        audio_uart_display_audio_reset_441488(obj, show != 0u ? opa : 0u, 0u);
}

/* 2.2.9.22 layout records, ROM 0x7b66bc..0x7b6787 (17 x 12 bytes, read from the stock image). */
static const g2_onboarding_layout_t onboarding_layouts_7b66bc[17] = {
    {0x00u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u}, /* [0] 0x7b66bc */
    {0x01u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u}, /* [1] 0x7b66c8 */
    {0x02u, 0u, 0u, 0u, 0u, 0u, 0u, 1u, 0u}, /* [2] 0x7b66d4 */
    {0x03u, 76u, 0u, 0u, 0u, 0u, 0u, 1u, 1u}, /* [3] 0x7b66e0 */
    {0x02u, 255u, 0u, 0u, 0u, 0u, 0u, 1u, 0u}, /* [4] 0x7b66ec */
    {0x04u, 0u, 255u, 0u, 0u, 0u, 0u, 1u, 0u}, /* [5] 0x7b66f8 */
    {0x05u, 0u, 127u, 0u, 0u, 0u, 0u, 0u, 0u}, /* [6] 0x7b6704 */
    {0x06u, 255u, 255u, 0u, 0u, 0u, 0u, 1u, 0u}, /* [7] 0x7b6710 */
    {0x0au, 76u, 0u, 255u, 0u, 0u, 0u, 1u, 1u}, /* [8] 0x7b671c */
    {0x0bu, 76u, 0u, 127u, 0u, 0u, 1u, 1u, 1u}, /* [9] 0x7b6728 */
    {0x0au, 76u, 0u, 127u, 0u, 0u, 1u, 1u, 1u}, /* [10] 0x7b6734 */
    {0x10u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u}, /* [11] 0x7b6740 */
    {0x10u, 0u, 0u, 0u, 255u, 0u, 0u, 0u, 0u}, /* [12] 0x7b674c */
    {0x11u, 0u, 0u, 0u, 76u, 0u, 0u, 0u, 0u}, /* [13] 0x7b6758 */
    {0x18u, 0u, 0u, 255u, 76u, 1u, 0u, 0u, 0u}, /* [14] 0x7b6764 */
    {0x18u, 0u, 0u, 255u, 76u, 1u, 1u, 0u, 0u}, /* [15] 0x7b6770 */
    {0x19u, 0u, 0u, 255u, 76u, 1u, 1u, 0u, 0u}, /* [16] 0x7b677c */
};

/* 0x4b9a04: apply a layout record (process screens 0x4bbab8, 0x4bbe2e, ...). */
void onboarding_apply_layout_4b9a04(const g2_onboarding_layout_t *cfg)
{
    uint8_t tip, main, feature, menu, translate;

    if (cfg == NULL)
        return;
    g2_onboarding_anim_busy = 0;
    tip = (uint8_t)(cfg->show & 1u);
    main = (uint8_t)((cfg->show >> 1) & 1u);
    feature = (uint8_t)((cfg->show >> 2) & 1u);
    menu = (uint8_t)((cfg->show >> 3) & 1u);
    translate = (uint8_t)((cfg->show >> 4) & 1u);
    if (feature == 0u && g2_onboarding_feature_page_open == 1)
        ui_onboarding_main_sub_004A9E48();
    onboarding_set_visible_4b99e8(g2_onboarding_main_obj_20074cec, 0u);
    onboarding_animation_stop_all_51e9a6();
    onboarding_set_visible_4b99e8(g2_onboarding_main_obj_20074cfc, tip);
    onboarding_layout_opa(g2_onboarding_main_obj_20074cfc, tip, 255u);
    onboarding_set_visible_4b99e8(g2_onboarding_main_obj_20074d0c, main);
    onboarding_set_visible_4b99e8(g2_onboarding_main_obj_20074ce0, main);
    onboarding_layout_opa(g2_onboarding_main_obj_20074d0c, main, cfg->main_opa);
    onboarding_layout_opa(g2_onboarding_main_obj_20074ce0, main, cfg->main_opa);
    onboarding_set_visible_4b99e8(g2_onboarding_main_obj_20074ce8, feature);
    onboarding_layout_opa(g2_onboarding_main_obj_20074ce8, feature, cfg->feature_opa);
    onboarding_menu2_show_51f37c(cfg->menu_mode, menu, cfg->menu_panel_opa, cfg->menu_at_origin);
    if (translate != 0u) {
        void *root;

        if (onboarding_translate_visible_51f8f8() == 0u)
            onboarding_translate_show_51f872();
        root = onboarding_translate_root_51f922();
        if (root != NULL && audio_terminal_ui_object_valid_43e2ea(root) != 0u)
            audio_uart_display_audio_reset_441488(root, cfg->translate_opa, 0u);
    } else {
        onboarding_translate_hide_51f8a2();
    }
    if (cfg->indicator != 0u)
        ui_onboarding_main_sub_004A859E(g2_onboarding_tile_index, cfg->indicator_alt);
}

/* ---- 2.2.9.22 O2 piece H5: process 0 / 1 screens (0x4bb914, 0x4bb988; older 004AA048 / 004AA0C8). 922 hides the
 * translate page first and hides the side menu through onboarding_menu2_hide_51f3d8 instead of 0x20074d60/0x20074d68. ---- */
extern void *g2_onboarding_main_obj_20074cf4; /* RAM 0x20074cf4 (922 0x20077050) welcome lv_roller */
extern void *g2_onboarding_main_obj_20074cf8; /* RAM 0x20074cf8 (922 0x20077054) status label */
extern void lv_roller_set_selected_50ebe2(void *roller, uint32_t index, uint32_t anim); /* 922 0x524822 */
static const char onbh_id_setting_up[] = "ID_ONBOARDING_SETTING_UP"; /* 2.2.9.22 ROM 0x79c910 */

static void onboarding_hide_main_parts_922(void)
{
    audio_uart_page_43ded4(g2_onboarding_main_obj_20074cfc, LV_OBJ_FLAG_HIDDEN);
    audio_uart_page_43ded4(g2_onboarding_main_obj_20074d0c, LV_OBJ_FLAG_HIDDEN);
    audio_uart_page_43ded4(g2_onboarding_main_obj_20074ce0, LV_OBJ_FLAG_HIDDEN);
    audio_uart_page_43ded4(g2_onboarding_main_obj_20074ce8, LV_OBJ_FLAG_HIDDEN);
    onboarding_menu2_hide_51f3d8();
}

/* 0x4bb914: process 0, welcome roller. */
void onboarding_process0_show_4bb914(void)
{
    onboarding_translate_hide_51f8a2();
    audio_uart_page_43dfa4(g2_onboarding_main_obj_20074cec, LV_OBJ_FLAG_HIDDEN);
    audio_uart_page_43dfa4(g2_onboarding_main_obj_20074cf4, LV_OBJ_FLAG_HIDDEN);
    lv_roller_set_selected_50ebe2(g2_onboarding_main_obj_20074cf4, 0u, 0u);
    audio_uart_page_43ded4(g2_onboarding_main_obj_20074cf8, LV_OBJ_FLAG_HIDDEN);
    onboarding_hide_main_parts_922();
}

/* 0x4bb988: process 1, "setting up" status text. */
void onboarding_process1_show_4bb988(void)
{
    onboarding_translate_hide_51f8a2();
    audio_uart_page_43dfa4(g2_onboarding_main_obj_20074cec, LV_OBJ_FLAG_HIDDEN);
    audio_uart_page_43ded4(g2_onboarding_main_obj_20074cf4, LV_OBJ_FLAG_HIDDEN);
    audio_uart_page_43dfa4(g2_onboarding_main_obj_20074cf8, LV_OBJ_FLAG_HIDDEN);
    (void)audio_uart_page_49942e(g2_onboarding_main_obj_20074cf8,
                                 audio_uart_page_45fffe(onbh_id_setting_up, audio_uart_page_460084(onbh_id_setting_up)));
    onboarding_hide_main_parts_922();
}

/* 0x4bbe2e: process 3, everything hidden (layout 0x7b66bc). */
void onboarding_process3_show_4bbe2e(void)
{
    onboarding_apply_layout_4b9a04(&onboarding_layouts_7b66bc[0]);
}

/* 0x4bbf3c: process 4 (new in 922): hide the translate page. */
void onboarding_process4_show_4bbf3c(void)
{
    onboarding_translate_hide_51f8a2();
}

/* ---- 2.2.9.22 O2 piece H6: touch-tip label layout (0x4bc3ec, 922 form of ui_onboarding_main_layout_4ab004), tip text
 * per substep (0x4b9b8e) and the closing "learned the basics" layout (0x4b9bb2). ---- */
extern void *g2_onboarding_tip_frame_20074d00; /* RAM 0x20074d00 (922 0x2007705c) framed tip box */
extern void *g2_onboarding_main_obj_20074d08;  /* RAM 0x20074d08 (922 0x20077064) tip label */
extern void audio_uart_page_441180(void *obj, int32_t v, uint32_t sel);     /* 922 0x4418c4 max_width */
extern void audio_lv_style_a_44145a(void *obj, uint32_t value, uint32_t sel); /* 922 0x441b9e text_align */
extern int32_t onboarding_animation_show_for_substep_51e7e4(uint8_t substep);
static const char onbh_id_learned_basics[] = "ID_ONBOARDING_LEARNED_BASICS"; /* 2.2.9.22 ROM 0x78fa48 */

/* 0x4bc3ec: substeps 10 and 16 leave room for the side menu and pin the tip bottom-right. */
void onboarding_tip_layout_4bc3ec(uint8_t substep)
{
    lv_obj_set_style_border_width(g2_onboarding_tip_frame_20074d00, 1, 0u);
    ui_onboarding_main_sub_004A856C(g2_onboarding_tip_frame_20074d00, 12, 0u);
    audio_uart_page_441180(g2_onboarding_main_obj_20074d08, 472, 0u);
    audio_lv_style_a_44145a(g2_onboarding_main_obj_20074d08, 1u, 0u); /* LV_TEXT_ALIGN_LEFT */
    lv_obj_align_43f6b8(g2_onboarding_main_obj_20074d08, 7u, 36, 0);
    if (substep == 10u || substep == 16u) {
        audio_uart_page_43f506(g2_onboarding_main_obj_20074d08, 471 - onboarding_menu2_width_51f504());
        lv_obj_align_43f6b8(g2_onboarding_main_obj_20074cfc, 6u, -8, -16); /* LV_ALIGN_BOTTOM_RIGHT */
    } else {
        audio_uart_page_43f506(g2_onboarding_main_obj_20074d08, 0x3fffffff); /* LV_SIZE_CONTENT */
        lv_obj_align_43f6b8(g2_onboarding_main_obj_20074cfc, 5u, 0, -16);   /* LV_ALIGN_BOTTOM_MID */
    }
}

/* 0x4b9b8e: animation, layout and text of a touch tip. */
void onboarding_tip_show_4b9b8e(uint8_t substep, const char *text)
{
    (void)onboarding_animation_show_for_substep_51e7e4(substep);
    onboarding_tip_layout_4bc3ec(substep);
    (void)audio_uart_page_49942e(g2_onboarding_main_obj_20074d08, text);
}

/* 0x4b9bb2: substep 19, centred "learned the basics" text without the frame. */
void onboarding_tip_learned_basics_4b9bb2(void)
{
    onboarding_animation_stop_all_51e9a6();
    lv_obj_set_style_border_width(g2_onboarding_tip_frame_20074d00, 0, 0u);
    ui_onboarding_main_sub_004A856C(g2_onboarding_tip_frame_20074d00, 0, 0u);
    audio_uart_page_43f506(g2_onboarding_main_obj_20074d08, 512);
    audio_lv_style_a_44145a(g2_onboarding_main_obj_20074d08, 2u, 0u); /* LV_TEXT_ALIGN_CENTER */
    lv_obj_align_43f6b8(g2_onboarding_main_obj_20074d08, 9u, 0, 0);   /* LV_ALIGN_CENTER */
    lv_obj_align_43f6b8(g2_onboarding_main_obj_20074cfc, 9u, 0, 0);
    (void)audio_uart_page_49942e(g2_onboarding_main_obj_20074d08,
                                 audio_uart_page_45fffe(onbh_id_learned_basics, audio_uart_page_460084(onbh_id_learned_basics)));
}

/* ---- 2.2.9.22 O2 piece H7: fade helpers with a caller-chosen completed callback (0x4bad18, 0x4bad82, 0x4bad90; older
 * 004A95E8 / 004A9648 had fixed callbacks) and their exec callbacks 0x4b9f04 / 0x4b9f28. 0x4bad82 follows with the
 * completed callbacks. ---- */
extern uint8_t ui_onboarding_main_sub_004A8560(void *obj, uint32_t part); /* 922 0x4b9938 lv_obj_get_style_opa */

/* 0x4b9f04 */
static void onboarding_fade_in_exec_4b9f04(void *obj, int32_t opa)
{
    audio_uart_display_audio_reset_441488(obj, (uint8_t)opa, 0u);
}

/* 0x4b9f28 */
static void onboarding_fade_exec_4b9f28(void *obj, int32_t opa)
{
    audio_uart_display_audio_reset_441488(obj, (uint8_t)opa, 0u);
}

/* 0x4bad18: fade obj in to 255 over 250 ms (ease in); completed_cb only when given. */
void onboarding_fade_in_4bad18(void *obj, void *completed_cb)
{
    g2_onb2_anim_t a;

    if (obj == NULL)
        return;
    g2_onboarding_anim_busy = 1;
    audio_uart_lv_anim_init_4503d6(&a);
    a.var = obj;
    audio_uart_lv_anim_values_4506ce(&a, ui_onboarding_main_sub_004A8560(obj, 0u), 255);
    a.duration = 250;
    a.exec_cb = (void *)onboarding_fade_in_exec_4b9f04;
    a.path_cb = (void *)lv_anim_path_ease_in;
    if (completed_cb != NULL)
        a.completed_cb = completed_cb;
    (void)audio_uart_lv_anim_start_450408(&a);
}

/* 0x4bad90: fade obj to target over 250 ms (ease out); completed_cb only when given. */
void onboarding_fade_to_4bad90(void *obj, uint8_t target, void *completed_cb)
{
    g2_onb2_anim_t a;

    if (obj == NULL)
        return;
    g2_onboarding_anim_busy = 1;
    audio_uart_lv_anim_init_4503d6(&a);
    a.var = obj;
    audio_uart_lv_anim_values_4506ce(&a, ui_onboarding_main_sub_004A8560(obj, 0u), target);
    a.duration = 250;
    a.exec_cb = (void *)onboarding_fade_exec_4b9f28;
    a.path_cb = (void *)lv_anim_path_ease_out;
    if (completed_cb != NULL)
        a.completed_cb = completed_cb;
    (void)audio_uart_lv_anim_start_450408(&a);
}

/* ---- 2.2.9.22 O2 piece H8: try-start, completed callbacks, Onboarding_ShowTouchTips 0x4bbab8 and
 * Onboarding_ProcessStart 0x4bb6e0 (wired for 922; the older 004A9EDC / 004AA270 stay in use before 922). ---- */
extern uint32_t osKernelGetTickCount(void);                                      /* 922 0x442880 */
extern void audio_uart_master_display_stop(uint32_t app, const void *payload, uint16_t length, uint32_t extra); /* 922 0x46a4a6 RequestDisplayStop */
extern int32_t APP_PbNotifyEncodeOnboardingConfig(uint32_t type, const uint8_t *config); /* 922 0x4b911c (6-byte config from wiring) */
extern void onboarding_flag_update(uint32_t flag);                               /* 922 0x4863f6 */
extern uint8_t onboarding_route_flag_486076(uint8_t route);
extern void audio_uart_lv_scroll_to_y_44ea04(void *obj, int32_t y, uint32_t anim);
void Onboarding_ProcessStart_4bb6e0(void);

static const uint8_t onbh_config_done_7b9000[8] = {4u, 0u, 0u, 0u, 0u, 0u, 0u, 0u};   /* ROM 0x7b9000 */
static const uint8_t onbh_config_basics_7b9008[8] = {3u, 0u, 0u, 0u, 0u, 0u, 0u, 0u}; /* ROM 0x7b9008 */
static const uint8_t onbh_menu_closed_7b9a74[2] = {0x0cu, 0x11u};                    /* ROM 0x7b9a74 */

/* 0x4b9e52: start a pending phone request once nothing animates. */
uint8_t onboarding_try_start_pending_4b9e52(void)
{
    if (g2_onboarding_app_request_200770d0.pending == 0u || onboarding_is_busy_4b9d0a() != 0u)
        return 0u;
    Onboarding_ProcessStart_4bb6e0();
    return 1u;
}

#define ONB_DONE_THEN_REPLAY()                                                                     \
    do {                                                                                           \
        if (onboarding_try_start_pending_4b9e52() == 0u)                                           \
            onboarding_replay_queued_key_4b9e72();                                                 \
    } while (0)

/* 0x4b9eba (older 004A8610): tile scroll finished. */
void onboarding_tile_scroll_done_4b9eba(void *anim)
{
    (void)anim;
    g2_onboarding_anim_busy = 0;
    ONB_DONE_THEN_REPLAY();
}

/* 0x4b9ee4 (older 004A8670): edge bounce finished. */
void onboarding_edge_bounce_done_4b9ee4(void *anim)
{
    (void)anim;
    g2_onboarding_anim_busy = 0;
    g2_onboarding_main_flag_20074d88 = 0;
    ONB_DONE_THEN_REPLAY();
}

/* 0x4b9f10 (older 004A86D2): fade-in finished. */
void onboarding_fade_in_done_4b9f10(void *anim)
{
    (void)anim;
    g2_onboarding_anim_busy = 0;
    ONB_DONE_THEN_REPLAY();
}

/* 0x4b9f34 (older 004A872C): timeout fade-out finished; the master stops app 0x10. */
void onboarding_timeout_fade_done_4b9f34(void *anim)
{
    (void)anim;
    g2_onboarding_anim_busy = 0;
    if (display_driver_uled_mode_45a568() == 1u)
        audio_uart_master_display_stop(16u, NULL, 0u, 0u);
}

/* 0x4bb8e8: onboarding finished (status 3, flag cleared). */
void onboarding_finish_4bb8e8(void)
{
    g2_onboarding_process[2] = 3u;
    onboarding_flag_update(0u);
}

/* 0x4b9f54 (older 004A874C): tutorial fade-out finished. After substep 19 a phone route with flag 1 ends onboarding
 * (process 4, config {4,0}, master stops the app); otherwise process 3 with config {3,0}. */
void onboarding_tutorial_fade_done_4b9f54(void *anim)
{
    (void)anim;
    g2_onboarding_anim_busy = 0;
    if (onboarding_try_start_pending_4b9e52() != 0u)
        return;
    if (g2_onboarding_process[0] == 2u && g2_onboarding_process[1] == 19u) {
        uint8_t config[8];
        uint8_t flag = onboarding_route_flag_486076(g2_onboarding_app_current_200770d4[0]);

        if (g2_onboarding_app_current_200770d4[0] != 0u && flag == 1u) {
            (void)osMutexAcquire(g2_onboarding_mutex, 0xffffffffu);
            g2_onboarding_process[0] = 4u;
            g2_onboarding_process[1] = 0u;
            (void)osMutexRelease(g2_onboarding_mutex);
            onboarding_app_current_clear_4b9d44();
            for (uint32_t i = 0u; i < 8u; i++)
                config[i] = onbh_config_done_7b9000[i];
            (void)APP_PbNotifyEncodeOnboardingConfig(0u, config);
            onboarding_finish_4bb8e8();
            if (display_driver_uled_mode_45a568() == 1u)
                audio_uart_master_display_stop(16u, NULL, 0u, 0u);
            return;
        }
        g2_onboarding_process[0] = 3u;
        g2_onboarding_process[1] = 0u;
        onboarding_app_current_clear_4b9d44();
        g2_onboarding_wait_peer_ack = 0u;
        for (uint32_t i = 0u; i < 8u; i++)
            config[i] = onbh_config_basics_7b9008[i];
        (void)APP_PbNotifyEncodeOnboardingConfig(0u, config);
        Onboarding_ProcessStart_4bb6e0();
    }
    onboarding_replay_queued_key_4b9e72();
}

/* 0x4ba010: menu slide-in finished. */
void onboarding_menu_in_done_4ba010(void *anim)
{
    (void)anim;
    g2_onboarding_anim_busy = 0;
    ONB_DONE_THEN_REPLAY();
}

/* 0x4ba040 (older 004A8826): menu slide-out finished, list restored. */
void onboarding_menu_out_done_4ba040(void *anim)
{
    (void)anim;
    g2_onboarding_anim_busy = 0;
    audio_uart_display_audio_reset_441488(g2_onboarding_main_obj_20074d0c, 255u, 0u);
    ui_onboarding_main_sub_004A859E(g2_onboarding_tile_index, 0u);
    audio_uart_display_audio_reset_441488(g2_onboarding_main_obj_20074ce0, 255u, 0u);
    audio_uart_display_audio_reset_441488(g2_onboarding_main_obj_20074ce8, 0u, 0u);
    ONB_DONE_THEN_REPLAY();
}

/* 0x4ba08e: feature menu closed at substep 17; the master tells the app (2 bytes {0x0c, 0x11}). No key replay. */
void onboarding_feature_menu_closed_4ba08e(void *anim)
{
    (void)anim;
    g2_onboarding_anim_busy = 0;
    if (onboarding_try_start_pending_4b9e52() != 0u)
        return;
    if (g2_onboarding_process[0] != 2u || g2_onboarding_process[1] != 17u)
        return;
    onboarding_menu2_hide_51f3d8();
    if (display_driver_uled_mode_45a568() == 1u) {
        uint8_t payload[2] = {onbh_menu_closed_7b9a74[0], onbh_menu_closed_7b9a74[1]};

        (void)audio_uart_master_display_refresh(16u, payload, 2u, 0u);
    }
}

/* 0x4bad82: fade in, then onboarding_fade_in_done_4b9f10. */
void onboarding_fade_in_default_4bad82(void *obj)
{
    onboarding_fade_in_4bad18(obj, (void *)onboarding_fade_in_done_4b9f10);
}

/* 0x4badfc: fade to target; mode 1 ends in the timeout callback, else the tutorial one. */
void onboarding_fade_out_4badfc(void *obj, uint8_t target, uint8_t mode)
{
    onboarding_fade_to_4bad90(obj, target,
                              mode != 0u ? (void *)onboarding_timeout_fade_done_4b9f34 : (void *)onboarding_tutorial_fade_done_4b9f54);
}

static const char onbh_tips_fn[] = "Onboarding_ShowTouchTips";                       /* ROM 0x79c92c */
static const char onbh_tips_unknown[] = "Unknown touch substep: %d";                /* ROM 0x79c948 */
static const char onbh_tips_unknown_s[] = "[onboarding.ui]Unknown touch substep: %d"; /* ROM 0x76c394 */
static const char onbh_id_double_tap_activate[] = "ID_ONBOARDING_DOUBLE_TAP_TO_ACTIVATE"; /* ROM 0x777998 */
static const char onbh_id_swipe_switch[] = "ID_ONBOARDING_SWIPE_TO_SWITCH";               /* ROM 0x78faa8 */
static const char onbh_id_single_tap_expand[] = "ID_ONBOARDING_SINGLE_TAP_TO_EXPAND";     /* ROM 0x783ef4 */
static const char onbh_id_double_tap_return[] = "ID_ONBOARDING_DOUBLE_TAP_TO_RETURN";     /* ROM 0x783f18 */
static const char onbh_id_long_press_access[] = "ID_ONBOARDING_TAP_LONG_PRESS_TO_ACCESS"; /* ROM 0x7779c0 */
static const char onbh_id_single_tap_select[] = "ID_ONBOARDING_SINGLE_TAP_TO_SELECT";     /* ROM 0x783f3c */
static const char onbh_id_long_press_menu[] = "ID_ONBOARDING_TAP_LONG_PRESS_FEATURE_MENU"; /* ROM 0x76c368 */
static const char onbh_id_scroll_close[] = "ID_ONBOARDING_SCROLL_TO_CLOSE";               /* ROM 0x78fac8 */

static void onboarding_tip_922(uint8_t substep, const char *key)
{
    onboarding_tip_show_4b9b8e(substep, audio_uart_page_45fffe(key, audio_uart_page_460084(key)));
}

#define ONB_L(i) (&onboarding_layouts_7b66bc[(i)])

/* 0x4bbab8 Onboarding_ShowTouchTips: the 20 tutorial substeps of process 2. */
void Onboarding_ShowTouchTips_4bbab8(uint8_t substep)
{
    switch (substep) {
    case 0u:
        onboarding_apply_layout_4b9a04(ONB_L(1));
        if (g2_onboarding_main_obj_20074ce0 != NULL) {
            audio_uart_lv_scroll_to_y_44ea04(g2_onboarding_main_obj_20074ce0, 0, 0u);
            g2_onboarding_tile_index = 0;
            ui_onboarding_main_sub_004A859E(0, 0u);
        }
        onboarding_tip_922(substep, onbh_id_double_tap_activate);
        break;
    case 1u:
        onboarding_apply_layout_4b9a04(ONB_L(2));
        onboarding_fade_in_4bad18(g2_onboarding_main_obj_20074ce0, NULL);
        onboarding_fade_in_4bad18(g2_onboarding_main_obj_20074d0c, (void *)onboarding_fade_in_done_4b9f10);
        break;
    case 2u:
        onboarding_apply_layout_4b9a04(ONB_L(3));
        onboarding_tip_922(substep, onbh_id_swipe_switch);
        break;
    case 3u:
        onboarding_apply_layout_4b9a04(ONB_L(4));
        break;
    case 4u:
        onboarding_apply_layout_4b9a04(ONB_L(3));
        onboarding_tip_922(substep, onbh_id_single_tap_expand);
        break;
    case 5u:
        onboarding_apply_layout_4b9a04(ONB_L(5));
        break;
    case 6u:
        onboarding_apply_layout_4b9a04(ONB_L(6));
        onboarding_tip_922(substep, onbh_id_double_tap_return);
        break;
    case 7u:
        if (onboarding_app_current_is_4b9d64(1u) != 0u)
            onboarding_apply_layout_4b9a04(ONB_L(4));
        else if (g2_onboarding_feature_page_open == 1)
            onboarding_apply_layout_4b9a04(ONB_L(7));
        else
            onboarding_apply_layout_4b9a04(ONB_L(4));
        break;
    case 8u:
        onboarding_apply_layout_4b9a04(ONB_L(3));
        onboarding_tip_922(substep, onbh_id_long_press_access);
        break;
    case 9u:
        onboarding_apply_layout_4b9a04(ONB_L(8));
        if (onboarding_menu2_slide_in_51f404((void *)onboarding_menu_in_done_4ba010) != 0)
            g2_onboarding_anim_busy = 1;
        break;
    case 10u:
        onboarding_apply_layout_4b9a04(ONB_L(9));
        onboarding_tip_922(substep, onbh_id_single_tap_select);
        break;
    case 11u:
        onboarding_apply_layout_4b9a04(ONB_L(10));
        if (onboarding_menu2_slide_out_51f41a((void *)onboarding_menu_out_done_4ba040) != 0)
            g2_onboarding_anim_busy = 1;
        break;
    case 12u:
        onboarding_apply_layout_4b9a04(ONB_L(4));
        onboarding_fade_to_4bad90(g2_onboarding_main_obj_20074ce0, 0u, NULL);
        onboarding_fade_to_4bad90(g2_onboarding_main_obj_20074d0c, 0u, (void *)onboarding_tutorial_fade_done_4b9f54);
        break;
    case 13u:
        onboarding_translate_hide_51f8a2();
        onboarding_apply_layout_4b9a04(ONB_L(11));
        onboarding_fade_in_default_4bad82(onboarding_translate_root_51f922());
        break;
    case 14u:
        onboarding_apply_layout_4b9a04(ONB_L(13));
        onboarding_tip_922(substep, onbh_id_long_press_menu);
        break;
    case 15u:
        onboarding_apply_layout_4b9a04(ONB_L(14));
        onboarding_menu2_select_51f43a(0);
        if (onboarding_menu2_slide_in_51f404((void *)onboarding_menu_in_done_4ba010) != 0)
            g2_onboarding_anim_busy = 1;
        break;
    case 16u:
        onboarding_apply_layout_4b9a04(ONB_L(16));
        onboarding_tip_922(substep, onbh_id_scroll_close);
        break;
    case 17u:
        onboarding_apply_layout_4b9a04(ONB_L(15));
        if (onboarding_menu2_slide_out_51f41a((void *)onboarding_feature_menu_closed_4ba08e) != 0)
            g2_onboarding_anim_busy = 1;
        else
            onboarding_feature_menu_closed_4ba08e(NULL);
        break;
    case 18u:
        onboarding_apply_layout_4b9a04(ONB_L(12));
        onboarding_fade_out_4badfc(onboarding_translate_root_51f922(), 0u, 0u);
        break;
    case 19u:
        onboarding_apply_layout_4b9a04(ONB_L(1));
        onboarding_tip_learned_basics_4b9bb2();
        audio_uart_display_audio_reset_441488(g2_onboarding_main_obj_20074cfc, 0u, 0u);
        onboarding_fade_in_default_4bad82(g2_onboarding_main_obj_20074cfc);
        break;
    default:
        onboarding_apply_layout_4b9a04(ONB_L(0));
        if ((audio_log_flags() & 2u) != 0u)
            audio_log_extended(2u, onbh_tag, onbh_file, onbh_tips_fn, G2_FW_SINCE(2, 3, 2, 14, 3392u, 2919u), onbh_tips_unknown, (uint32_t)substep);
        if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
            (void)compress_log_output(0x08400000u, onbh_tips_unknown_s, onbh_tips_unknown_s, (uint32_t)substep);
        break;
    }
}

static const char onbh_start_fn[] = "Onboarding_ProcessStart";                        /* ROM 0x7a6550 */
static const char onbh_start_unknown[] = "Unknown process_id: %d";                   /* ROM 0x7a6568 */
static const char onbh_start_unknown_s[] = "[onboarding.ui]Unknown process_id: %d";  /* ROM 0x777970 */

/* 0x4bb6e0 Onboarding_ProcessStart (922): nothing while busy; a saved phone request is applied first; the shown request is
 * forgotten outside process 2. */
void Onboarding_ProcessStart_4bb6e0(void)
{
    uint32_t tick;

    if (onboarding_is_busy_4b9d0a() != 0u)
        return;
    (void)onboarding_app_consume_request_4b9dd4();
    if (g2_onboarding_process[0] != 2u)
        onboarding_app_current_clear_4b9d44();
    tick = osKernelGetTickCount();
    g2_onboarding_process[4] = (uint8_t)tick;
    g2_onboarding_process[5] = (uint8_t)(tick >> 8);
    g2_onboarding_process[6] = (uint8_t)(tick >> 16);
    g2_onboarding_process[7] = (uint8_t)(tick >> 24);
    switch (g2_onboarding_process[0]) {
    case 0u:
        onboarding_process0_show_4bb914();
        break;
    case 1u:
        onboarding_process1_show_4bb988();
        break;
    case 2u:
        Onboarding_ShowTouchTips_4bbab8(g2_onboarding_process[1]);
        break;
    case 3u:
        onboarding_process3_show_4bbe2e();
        break;
    case 4u:
        onboarding_process4_show_4bbf3c();
        break;
    default:
        if ((audio_log_flags() & 2u) != 0u)
            audio_log_extended(2u, onbh_tag, onbh_file, onbh_start_fn, G2_FW_SINCE(2, 3, 2, 14, 3050u, 2578u), onbh_start_unknown,
                               (uint32_t)g2_onboarding_process[0]);
        if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
            (void)compress_log_output(0x08400000u, onbh_start_unknown_s, onbh_start_unknown_s,
                                      (uint32_t)g2_onboarding_process[0]);
        break;
    }
}

/* ---- 2.2.9.22 O2 piece H9: Onboarding_ProcessNext 0x4bb7a0 (wired for 922; older 004A9F84 in use before 922). In process 2 a shown
 * phone request follows its route's substep list instead of counting up. ---- */
extern uint8_t onboarding_route_next_substep_486026(uint8_t route, uint8_t substep, uint8_t *next);
static const char onbh_next_fn[] = "Onboarding_ProcessNext";                                          /* ROM 0x7a6580 */
static const char onbh_next_none[] = "route=%d has no next step after substep=%d";                   /* ROM 0x76c33c */
static const char onbh_next_none_s[] = "[onboarding.ui]route=%d has no next step after substep=%d";  /* ROM 0x73cba8 */

void Onboarding_ProcessNext_4bb7a0(void)
{
    (void)osMutexAcquire(g2_onboarding_mutex, 0xffffffffu);
    switch (g2_onboarding_process[0]) {
    case 0u:
        g2_onboarding_process[0] = 1u;
        g2_onboarding_process[1] = 0u;
        break;
    case 1u:
        g2_onboarding_process[0] = 2u;
        g2_onboarding_process[1] = 0u;
        break;
    case 2u:
        if (g2_onboarding_app_current_200770d4[0] != 0u) {
            uint8_t old = g2_onboarding_process[1];
            uint8_t next = 0u;

            if (onboarding_route_next_substep_486026(g2_onboarding_app_current_200770d4[0], g2_onboarding_process[1], &next) != 0u) {
                g2_onboarding_process[1] = next;
                if (old == g2_onboarding_app_current_200770d4[1] && next != old)
                    onboarding_app_current_advance_4b9d56();
            } else {
                if ((audio_log_flags() & 2u) != 0u)
                    audio_log_extended(2u, onbh_tag, onbh_file, onbh_next_fn, G2_FW_SINCE(2, 3, 2, 14, 3099u, 2627u), onbh_next_none,
                                       (uint32_t)g2_onboarding_app_current_200770d4[0], (uint32_t)g2_onboarding_process[1]);
                if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
                    (void)compress_log_output(0x08800000u, onbh_next_none_s, onbh_next_none_s,
                                              (uint32_t)g2_onboarding_app_current_200770d4[0], (uint32_t)g2_onboarding_process[1]);
            }
        } else {
            g2_onboarding_process[1]++;
        }
        break;
    case 3u:
        g2_onboarding_process[0] = 4u;
        g2_onboarding_process[1] = 0u;
        break;
    case 4u:
        break;
    default:
        if ((audio_log_flags() & 2u) != 0u)
            audio_log_extended(2u, onbh_tag, onbh_file, onbh_next_fn, G2_FW_SINCE(2, 3, 2, 14, 3115u, 2643u), onbh_start_unknown,
                               (uint32_t)g2_onboarding_process[0]);
        if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
            (void)compress_log_output(0x08400000u, onbh_start_unknown_s, onbh_start_unknown_s,
                                      (uint32_t)g2_onboarding_process[0]);
        (void)osMutexRelease(g2_onboarding_mutex);
        return;
    }
    (void)osMutexRelease(g2_onboarding_mutex);
    Onboarding_ProcessStart_4bb6e0();
}

/* ---- 2.2.9.22 O2 piece H10: key-record apply 0x4baf46 (older 004A97EA) and its two completed callbacks. In 922 the
 * expected gestures call Onboarding_ProcessNext (the route table picks the next substep) instead of writing the substep
 * and restarting; substeps 8/14 take key 0x11, 16 drives the side menu. Wired for 922. ---- */
extern void ui_onboarding_main_sub_004A8B90(int32_t direction);    /* 922 0x4ba238 (moved) */
extern void ui_onboarding_main_sub_004A908C(void *obj, int32_t w); /* 922 0x4ba7ac (moved) expand exec */
extern void ui_onboarding_main_sub_004A9198(int32_t page);         /* 922 0x4ba8bc (moved) open page */
extern void ui_onboarding_main_sub_004AAB4C(void);                 /* 922 0x4bbede (moved) */

/* 0x4ba028 (older 004A87D0 slot): side-menu step finished. */
void onboarding_menu2_step_done_4ba028(void *anim)
{
    (void)anim;
    g2_onboarding_anim_busy = 0;
    ONB_DONE_THEN_REPLAY();
}

/* 0x4ba838 (older 004A9118): expand finished, open the page, drop queued keys, then a pending request may start. */
void onboarding_expand_done_4ba838(void *anim)
{
    (void)anim;
    g2_onboarding_anim_busy = 0;
    g2_onboarding_feature_page_open = 1;
    ui_onboarding_main_sub_004A9198(g2_onboarding_opened_page);
    if (g2_onboarding_event_fifo != NULL && ui_common_api_fn_00509dfa(g2_onboarding_event_fifo) == 0)
        ui_common_api_fn_00509f52(g2_onboarding_event_fifo);
    (void)onboarding_try_start_pending_4b9e52();
}

/* 0x4baf46: apply one 8-byte key record {key, process_id, substep, -, value}. Returns 1 only when the expand is refused
 * because an animation runs. */
uint32_t onboarding_key_apply_4baf46(const uint8_t *msg)
{
    uint8_t key = msg[0];
    uint8_t substep = msg[2];
    g2_onb2_anim_t a;

    if (msg[1] == 2u) {
        switch (substep) {
        case 0u:
            if (key == 0x48u)
                Onboarding_ProcessNext_4bb7a0();
            break;
        case 2u:
            if (key == 0x44u) {
                Onboarding_ProcessNext_4bb7a0();
                ui_onboarding_main_sub_004A8B90(1);
            }
            break;
        case 4u:
            if (key == 0x0au) {
                Onboarding_ProcessNext_4bb7a0();
                if (g2_onboarding_feature_page_open == 0) {
                    if (g2_onboarding_anim_busy != 0)
                        return 1u;
                    audio_uart_page_43dfa4(g2_onboarding_main_obj_20074ce8, LV_OBJ_FLAG_HIDDEN);
                    audio_uart_lv_anim_init_4503d6(&a);
                    a.var = g2_onboarding_main_obj_20074ce8;
                    audio_uart_lv_anim_values_4506ce(&a, 352, 576);
                    a.duration = 250;
                    a.exec_cb = (void *)ui_onboarding_main_sub_004A908C;
                    a.path_cb = (void *)lv_anim_path_ease_out;
                    a.completed_cb = (void *)onboarding_expand_done_4ba838;
                    g2_onboarding_anim_busy = 1;
                    g2_onboarding_opened_page = g2_onboarding_tile_index;
                    (void)audio_uart_lv_anim_start_450408(&a);
                }
            }
            break;
        case 6u:
            break;
        case 8u:
        case 14u:
            if (key == 0x11u)
                Onboarding_ProcessNext_4bb7a0();
            break;
        case 10u:
            if (key == 0x0au)
                Onboarding_ProcessNext_4bb7a0();
            break;
        case 16u:
            if (key == 0x44u) {
                if (onboarding_menu2_step_51f48e(1, (void *)onboarding_menu2_step_done_4ba028) != 0)
                    g2_onboarding_anim_busy = 1;
            } else if (key == 0x45u) {
                if (onboarding_menu2_step_51f48e(-1, (void *)onboarding_menu2_step_done_4ba028) != 0)
                    g2_onboarding_anim_busy = 1;
            } else if (key == 0x0au) {
                if (onboarding_menu2_selected_51f468() == 4)
                    Onboarding_ProcessNext_4bb7a0();
            }
            break;
        default:
            break;
        }
    } else if (msg[1] == 3u) {
        if (key == 0x4bu) {
            g2_onboarding_wait_peer_ack = 1u;
            ((uint32_t *)(void *)g2_onboarding_process)[1] = osKernelGetTickCount();
            ui_onboarding_main_sub_004AAB4C();
        }
    }
    return 0u;
}

/* 0x4bba08 (older 004AA16C): reconnect reminder screen. 922 hides the translate overlay first, leaves the side menu
 * and its hint label alone and hides the side menu at the end (older: hid 20074d60 / 20074d68 directly). */
static const char onbh_id_reconnect[] = "ID_ONBOARDING_RECONNECT_REMINDER"; /* 2.2.9.22 ROM 0x783ed0 */
void onboarding_show_reconnect_4bba08(void)
{
    onboarding_translate_hide_51f8a2();
    audio_uart_page_43dfa4(g2_onboarding_main_obj_20074cec, LV_OBJ_FLAG_HIDDEN);
    audio_uart_page_43ded4(g2_onboarding_main_obj_20074cf4, LV_OBJ_FLAG_HIDDEN);
    audio_uart_page_43dfa4(g2_onboarding_main_obj_20074cf8, LV_OBJ_FLAG_HIDDEN);
    (void)audio_uart_page_49942e(g2_onboarding_main_obj_20074cf8,
                                 audio_uart_page_45fffe(onbh_id_reconnect, audio_uart_page_460084(onbh_id_reconnect)));
    audio_uart_page_43ded4(g2_onboarding_main_obj_20074cfc, LV_OBJ_FLAG_HIDDEN);
    audio_uart_page_43ded4(g2_onboarding_main_obj_20074d0c, LV_OBJ_FLAG_HIDDEN);
    audio_uart_page_43ded4(g2_onboarding_main_obj_20074ce0, LV_OBJ_FLAG_HIDDEN);
    audio_uart_page_43ded4(g2_onboarding_main_obj_20074ce8, LV_OBJ_FLAG_HIDDEN);
    onboarding_menu2_hide_51f3d8();
}

/* ---- 2.2.9.22 O2 piece H11: onboarding_tileview_ext_event_handler 0x4ba8fc and Onboarding_ReflashEventHandler
 * 0x4bb0d8 (older 004A91F4 / 004A99D0). 922 adds record 21 (phone process request -> save + ProcessStart), record 19
 * (animation sync), record 18 (translate replay), record 20 (close the tip at substep 19), returns -1 for bad
 * arguments, and record 10 without a reconnect flag clears the saved request when it is one byte long. Wired through onboarding.c (922 block). ---- */
extern void *g2_onboarding_main_obj_20074d10; /* RAM 0x20074d10 (922 0x2007706c) hour label */
extern void *g2_onboarding_main_obj_20074d14; /* RAM 0x20074d14 (922 0x20077070) minute label */
extern int32_t ui_common_api_fn_00509ca2(void *fifo, const void *data, uint32_t len);   /* 922 0x524296 fifo_push */
extern uint16_t lv_roller_get_option_count_50ecee(void *roller);                         /* 922 0x52492e */
extern void ui_onboarding_main_sub_004A93B0(const uint8_t *data, uint32_t len);          /* 922 0x4baac8 (gated C) */
extern void ui_onboarding_main_sub_004A96DC(uint8_t mode);                                /* 922 0x4bae34 (moved) */
extern int32_t audio_ble_format_to_buffer(char *dst, const char *format, ...);           /* 922 0x4c636c sprintf */
extern void onboarding_animation_sync_rx_51eb14(const uint8_t *data, uint32_t len);
extern int32_t onboarding_news_reflash_51fc14(void);
extern int32_t onboarding_news_ext_event_handler_5203ae(const uint8_t *data, uint32_t len);
extern int32_t onboarding_stock_ext_event_handler_522e24(const uint8_t *data, uint32_t len);
extern int32_t onboarding_stock_page_reflash_5233c0(const uint8_t *data, uint32_t len);

static const char onbh_tileview_fn[] = "onboarding_tileview_ext_event_handler";       /* ROM 0x7778f8 */
static const char onbh_bad_args[] = "len = %d, raw_data = %p";                        /* ROM 0x7a6538 */
static const char onbh_bad_args_s[] = "[onboarding.ui]len = %d, raw_data = %p";       /* ROM 0x777920 */
static const char onbh_timeout[] = "onboarding timeout exit event";                   /* ROM 0x78fa68 */
static const char onbh_timeout_s[] = "[onboarding.ui]onboarding timeout exit event";  /* ROM 0x75fc48 */
static const char onbh_reflash_fn[] = "Onboarding_ReflashEventHandler";               /* ROM 0x78fa88 */
static const char onbh_time[] = "update time display,hour = %d,min = %d";             /* ROM 0x777948 */
static const char onbh_time_s[] = "[onboarding.ui]update time display,hour = %d,min = %d"; /* ROM 0x748d34 */
static const char onbh_two_digits[] = "%1d %1d";                                      /* ROM 0x7b8fe8 */

/* 0x4ba8fc: records while a feature page is open (log lines 1670 / 1724). */
int32_t onboarding_tileview_ext_4ba8fc(const uint8_t *data, uint32_t len)
{
    if (len == 0u || data == NULL) {
        if ((audio_log_flags() & 2u) != 0u)
            audio_log_extended(1u, onbh_tag, onbh_file, onbh_tileview_fn, G2_FW_SINCE(2, 3, 2, 14, 2058u, 1670u), onbh_bad_args, len, data);
        if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
            (void)compress_log_output(0x04800000u, onbh_bad_args_s, onbh_bad_args_s, len, data);
        return 0;
    }
    switch (data[0]) {
    case 0u:
        if (g2_onboarding_opened_page == 0)
            return onboarding_news_ext_event_handler_5203ae(data, len);
        if (g2_onboarding_opened_page == 1)
            return onboarding_stock_ext_event_handler_522e24(data, len);
        return 0;
    case 1u:
        ui_onboarding_main_sub_004A93B0(data + 1, len - 1u);
        return 0;
    case 3u:
        if (g2_onboarding_opened_page != 0)
            return onboarding_news_reflash_51fc14();
        return 0;
    case 4u:
        return onboarding_stock_page_reflash_5233c0(data + 1, len - 1u);
    case 8u:
        if ((audio_log_flags() & 2u) != 0u)
            audio_log_extended(3u, onbh_tag, onbh_file, onbh_tileview_fn, G2_FW_SINCE(2, 3, 2, 14, 2112u, 1724u), onbh_timeout);
        if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
            (void)compress_log_output(0x0c000000u, onbh_timeout_s, onbh_timeout_s);
        ui_onboarding_main_sub_004A96DC(1u);
        return 0;
    case 10u:
        if (len >= 2u && data[1] == 1u)
            onboarding_show_reconnect_4bba08();
        else
            Onboarding_ProcessStart_4bb6e0();
        return 0;
    case 11u:
        if (len >= 2u && g2_onboarding_main_obj_20074cf4 != NULL) {
            uint8_t index = data[1];
            if (index < lv_roller_get_option_count_50ecee(g2_onboarding_main_obj_20074cf4))
                lv_roller_set_selected_50ebe2(g2_onboarding_main_obj_20074cf4, index, 1u);
        }
        return 0;
    case 12u:
        if (data[1] >= g2_onboarding_process[1]) {
            g2_onboarding_process[1] = data[1];
            Onboarding_ProcessNext_4bb7a0();
        }
        return 0;
    case 17u:
        ui_onboarding_main_sub_004A96DC(0u);
        return 0;
    case 19u:
        onboarding_animation_sync_rx_51eb14(data, len);
        return 0;
    default:
        return 0;
    }
}

/* 0x4bb0d8: Onboarding_ReflashEventHandler, app data records for the main page (log lines 2260 / 2274). */
int32_t Onboarding_ReflashEventHandler_4bb0d8(const uint8_t *data, uint32_t len)
{
    char hour_text[12];
    char minute_text[12];
    uint32_t msg[2];
    uint8_t hour;
    uint8_t minute;

    if (data == NULL || len == 0u)
        return -1;
    if (data[0] == 21u) {
        Onboarding_SaveAppProcessRequest_4b9c20(data, len);
        Onboarding_ProcessStart_4bb6e0();
        return 0;
    }
    if (g2_onboarding_feature_page_open == 1) {
        (void)onboarding_tileview_ext_4ba8fc(data, len);
        return 0;
    }
    switch (data[0]) {
    case 0u:
        if (g2_onboarding_anim_busy != 0) {
            (void)ui_common_api_fn_00509ca2(g2_onboarding_event_fifo, data + 1, 7u);
            return 0;
        }
        if (ui_onboarding_main_sub_004A979C(data, 1, msg) == 0)
            (void)onboarding_key_apply_4baf46((const uint8_t *)msg);
        break;
    case 1u:
        ui_onboarding_main_sub_004A93B0(data + 1, len - 1u);
        break;
    case 3u:
        (void)onboarding_news_reflash_51fc14();
        break;
    case 4u:
        (void)onboarding_stock_page_reflash_5233c0(data + 1, len - 1u);
        break;
    case 7u:
        if ((audio_log_flags() & 2u) != 0u)
            audio_log_extended(3u, onbh_tag, onbh_file, onbh_reflash_fn, G2_FW_SINCE(2, 3, 2, 14, 2685u, 2260u), onbh_time, (uint32_t)data[1],
                               (uint32_t)data[2]);
        if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
            (void)compress_log_output(0x0c800000u, onbh_time_s, onbh_time_s, (uint32_t)data[1], (uint32_t)data[2]);
        aeabi_memset_43c0e4(hour_text, 10u, 0);
        aeabi_memset_43c0e4(hour_text, 10u, 0); /* stock clears it twice */
        hour = data[1];
        minute = data[2];
        (void)audio_ble_format_to_buffer(hour_text, onbh_two_digits, hour / 10, hour % 10);
        (void)audio_uart_page_49942e(g2_onboarding_main_obj_20074d10, hour_text);
        aeabi_memset_43c0e4(minute_text, 10u, 0);
        aeabi_memset_43c0e4(minute_text, 10u, 0);
        (void)audio_ble_format_to_buffer(minute_text, onbh_two_digits, minute / 10, minute % 10);
        (void)audio_uart_page_49942e(g2_onboarding_main_obj_20074d14, minute_text);
        break;
    case 8u:
        if ((audio_log_flags() & 2u) != 0u)
            audio_log_extended(3u, onbh_tag, onbh_file, onbh_reflash_fn, G2_FW_SINCE(2, 3, 2, 14, 2699u, 2274u), onbh_timeout);
        if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
            (void)compress_log_output(0x0c000000u, onbh_timeout_s, onbh_timeout_s);
        ui_onboarding_main_sub_004A96DC(1u);
        break;
    case 10u:
        if (len >= 2u && data[1] == 1u) {
            onboarding_show_reconnect_4bba08();
        } else {
            if (len == 1u) {
                onboarding_app_current_clear_4b9d44();
                aeabi_memset_43c0e4(&g2_onboarding_app_request_200770d0, 4u, 0);
            }
            Onboarding_ProcessStart_4bb6e0();
        }
        break;
    case 11u:
        if (len >= 2u && g2_onboarding_main_obj_20074cf4 != NULL) {
            uint8_t index = data[1];
            if (index < lv_roller_get_option_count_50ecee(g2_onboarding_main_obj_20074cf4))
                lv_roller_set_selected_50ebe2(g2_onboarding_main_obj_20074cf4, index, 1u);
        }
        break;
    case 12u:
        if (data[1] >= g2_onboarding_process[1]) {
            g2_onboarding_process[1] = data[1];
            Onboarding_ProcessNext_4bb7a0();
        }
        break;
    case 17u:
        ui_onboarding_main_sub_004A96DC(0u);
        break;
    case 18u:
        onboarding_translate_replay_51f8d2();
        break;
    case 19u:
        onboarding_animation_sync_rx_51eb14(data, len);
        break;
    case 20u:
        if (g2_onboarding_process[0] == 2u && g2_onboarding_process[1] == 19u && g2_onboarding_anim_busy == 0)
            onboarding_fade_out_4badfc(g2_onboarding_main_obj_20074cfc, 0u, 0u);
        break;
    default:
        break;
    }
    return 0;
}

/* ---- 2.2.9.22 O2 piece H12: page create. ---- */
static const char onbh_menu_init_fn[] = "ui_Onboarding_menu_init";                              /* ROM 0x7a6598 */
static const char onbh_menu_init_fail[] = "failed to initialize onboarding menu";               /* ROM 0x7779e8 */
static const char onbh_menu_init_fail_s[] = "[onboarding.ui]failed to initialize onboarding menu"; /* ROM 0x7543f8 */

/* 0x4bcb44: ui_Onboarding_menu_init, builds the 922 side menu on parent (log line 3338 on failure). */
void onboarding_menu_init_4bcb44(void *parent)
{
    if (onboarding_menu2_init_51f180(parent) == 0)
        return;
    if ((audio_log_flags() & 2u) != 0u)
        audio_log_extended(1u, onbh_tag, onbh_file, onbh_menu_init_fn, G2_FW_SINCE(2, 3, 2, 14, 3818u, 3338u), onbh_menu_init_fail);
    if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
        (void)compress_log_output(0x04000000u, onbh_menu_init_fail_s, onbh_menu_init_fail_s);
}

/* ---- H13: 2.2.9.22 page create / destroy ---- */
extern void onboarding_animation_deinit_51e704(void); /* a-43-onboarding-animation */

static const char onbh_page_init_fn[] = "ui_Onboarding_page_init"; /* ROM 0x7a65b0 */
static const char onbh_translate_fail[] = "failed to initialize onboarding translate page"; /* ROM 0x75fca8 */
static const char onbh_translate_fail_s[] =
    "[onboarding.ui]failed to initialize onboarding translate page"; /* ROM 0x731bd0 */

/* 0x4bcb94 (ui_onboarding_main_create): as 6.10 0x4aba58 plus the shown
 * request clear, the translate page (log line 3381 on failure) and the 922
 * side menu; ProcessStart and the default fade-in replace 004A9EDC/004A95E8. */
void ui_onboarding_main_create_4bcb94(void *display)
{
    if (g2_onboarding_event_fifo == NULL)
        g2_onboarding_event_fifo = ui_common_api_fn_00509c1c();
    g2_onboarding_anim_busy = 0;
    onboarding_app_current_clear_4b9d44();

    g2_onboarding_root_obj = audio_uart_page_43de82(display);
    audio_uart_page_43dfa4(g2_onboarding_root_obj, LV_OBJ_FLAG_SCROLLABLE);
    audio_uart_page_43f506(g2_onboarding_root_obj, ONB_PAGE_WIDE);
    audio_uart_page_43f568(g2_onboarding_root_obj, ONB_PAGE_HEIGHT);
    audio_uart_page_43f09a(g2_onboarding_root_obj, 0, 0);
    audio_uart_page_43dfa4(g2_onboarding_root_obj, LV_OBJ_FLAG_SCROLLABLE);
    audio_uart_page_44127e(g2_onboarding_root_obj, audio_uart_page_44104c(0x000000u), 0u);
    audio_uart_page_44129e(g2_onboarding_root_obj, 0xffu, 0u);
    audio_uart_page_44140e(g2_onboarding_root_obj, audio_uart_page_44104c(0xffffffu), 0u);
    audio_uart_page_44142e(g2_onboarding_root_obj, 0xffu, 0u);
    audio_uart_page_4412ec(g2_onboarding_root_obj, audio_uart_page_44104c(0x000000u), 0u);
    lv_obj_set_style_border_width(g2_onboarding_root_obj, 0, 0u);
    lv_obj_set_style_outline_width(g2_onboarding_root_obj, 0, 0u);
    lv_obj_set_style_outline_pad(g2_onboarding_root_obj, 0, 0u);
    lv_obj_set_style_shadow_width(g2_onboarding_root_obj, 0, 0u);
    lv_obj_set_style_shadow_spread(g2_onboarding_root_obj, 0, 0u);
    lv_obj_set_style_shadow_offset_x(g2_onboarding_root_obj, 0, 0u);
    lv_obj_set_style_shadow_offset_y(g2_onboarding_root_obj, 0, 0u);
    lv_obj_set_style_radius(g2_onboarding_root_obj, 0, 0u);
    ui_onboarding_main_sub_004A856C(g2_onboarding_root_obj, 0, 0u);
    lv_obj_set_style_pad_top(g2_onboarding_root_obj, 0, 0u);
    lv_obj_set_style_pad_bottom(g2_onboarding_root_obj, 0, 0u);
    lv_obj_set_style_pad_left(g2_onboarding_root_obj, 0, 0u);
    lv_obj_set_style_pad_right(g2_onboarding_root_obj, 0, 0u);

    ui_onboarding_main_welcome_create_4aab90(g2_onboarding_root_obj);
    ui_onboarding_main_view_create_4ab08c(g2_onboarding_root_obj);
    if (onboarding_translate_page_init_51f610(g2_onboarding_root_obj) != 0) {
        if ((audio_log_flags() & 2u) != 0u)
            audio_log_extended(1u, onbh_tag, onbh_file, onbh_page_init_fn, G2_FW_SINCE(2, 3, 2, 14, 3866u, 3381u), onbh_translate_fail);
        if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
            (void)compress_log_output(0x04000000u, onbh_translate_fail_s, onbh_translate_fail_s);
    }
    onboarding_menu_init_4bcb44(g2_onboarding_root_obj);
    ui_onboarding_main_touch_tips_create_4aae38(g2_onboarding_root_obj);
    audio_uart_page_43f66c(g2_onboarding_root_obj);
    Onboarding_ProcessStart_4bb6e0();
    onboarding_fade_in_default_4bad82(g2_onboarding_root_obj);
}

/* 0x4bcd30 (ui_onboarding_main_destroy): as 6.10 0x4abba4 plus the request
 * clear and the 922 animation, side menu and translate page teardown. */
void ui_onboarding_main_destroy_4bcd30(void)
{
    g2_onboarding_tile_index = 0;
    g2_onboarding_state_20074d74 = 0;
    g2_onboarding_anim_busy = 0;
    g2_onboarding_feature_page_open = 0;
    g2_onboarding_main_flag_20074d88 = 0;
    g2_onboarding_state_20074d80 = 0;
    g2_onboarding_state_20074d84 = 0;
    g2_onboarding_state_20004290 = 200;
    g2_onboarding_wait_peer_ack = 0u;
    onboarding_app_current_clear_4b9d44();
    aeabi_memset_43c0e4(&g2_onboarding_app_request_200770d0, 4u, 0);
    onboarding_animation_deinit_51e704();
    onboarding_menu2_reset_51f364();
    onboarding_translate_deinit_51f84c();
    if (g2_onboarding_event_fifo != NULL) {
        ui_common_api_fn_00509c96(g2_onboarding_event_fifo);
        g2_onboarding_event_fifo = NULL;
    }
}

/* ---- 2.2.9.22 H13: main-page tick (0x4bb3ac, 922 form of 004A9C0C). A
 * pending app process request restarts the process first; process 2 now
 * nudges substeps 1/3/5/7/9/11/12/13/15/18 after 1.5 s and 19 after 3.5 s
 * (cmd 0x14), both only while no fade runs; substep 10 no longer does. ---- */
extern void onboarding_animation_tick_51e9ee(void);
extern uint16_t lv_roller_get_option_count_50ecee(void *roller); /* 922 0x52492e */
extern uint16_t lv_roller_get_selected_50ec94(void *roller);     /* 922 0x5248d4 */
#define ONB_TICK_STEP (((uint32_t *)(void *)g2_onboarding_process)[1])

int32_t onboarding_main_tick_4bb3ac(void)
{
    onboarding_animation_tick_51e9ee();
    if (g2_onboarding_app_request_200770d0.pending != 0u) {
        Onboarding_ProcessStart_4bb6e0();
        if (g2_onboarding_app_request_200770d0.pending != 0u)
            return 0;
    }
    if (ONB_TICK_STEP == 0u) {
        ONB_TICK_STEP = osKernelGetTickCount();
        return 0;
    }
    uint8_t role = (uint8_t)display_driver_uled_mode_45a568();
    uint32_t elapsed = osKernelGetTickCount() - ONB_TICK_STEP;
    switch (g2_onboarding_process[0]) {
    case 0u:
        if (g2_onboarding_main_obj_20074cf4 != NULL) {
            uint16_t count = lv_roller_get_option_count_50ecee(g2_onboarding_main_obj_20074cf4);
            if (count != 0u) {
                uint32_t index = (elapsed / 6000u) % count;
                if ((uint16_t)index != lv_roller_get_selected_50ec94(g2_onboarding_main_obj_20074cf4) &&
                    role == 1u) {
                    uint8_t pkt[2] = {0x0bu, 0x00u}; /* ROM 0x7b9a76 */
                    pkt[1] = (uint8_t)index;
                    (void)audio_uart_master_display_refresh(0x10u, pkt, 2u, 0u);
                }
            }
        }
        break;
    case 2u: {
        uint8_t substep = g2_onboarding_process[1];
        if (substep == 19u) {
            if (elapsed >= 3500u && g2_onboarding_anim_busy == 0 && role == 1u) {
                uint8_t pkt[1] = {0x14u}; /* ROM 0x7b9aa0 */
                (void)audio_uart_master_display_refresh(0x10u, pkt, 1u, 0u);
            }
        } else if (substep == 1u || substep == 3u || substep == 5u || substep == 7u || substep == 9u ||
                   substep == 11u || substep == 12u || substep == 13u || substep == 15u || substep == 18u) {
            if (elapsed >= 1500u && g2_onboarding_anim_busy == 0 && role == 1u) {
                uint8_t pkt[2] = {0x0cu, 0x00u}; /* ROM 0x7b9a78 */
                pkt[1] = substep;
                (void)audio_uart_master_display_refresh(0x10u, pkt, 2u, 0u);
            }
        }
        break;
    }
    case 3u:
        if (g2_onboarding_wait_peer_ack == 1u && elapsed >= 3000u) {
            g2_onboarding_wait_peer_ack = 0u;
            if (role == 1u) {
                uint8_t pkt[1] = {0x11u}; /* ROM 0x7b9aa1 */
                (void)audio_uart_master_display_refresh(0x10u, pkt, 1u, 0u);
            }
        }
        break;
    default:
        break;
    }
    return 0;
}
#endif /* G2_FW_AT_LEAST(2, 2, 9, 22) */
