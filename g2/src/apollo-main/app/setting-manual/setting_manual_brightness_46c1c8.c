/* Native manual brightness path 0x46c1c8..0x46c212; ALS getter 0x4ae946.
 * 2.3.0.24 settings_set_brightness_level 0x470212: ALS scale +0x20, ALS-dirty +0x28. */
#include <stdint.h>
#include "g2_settings_live.h"
extern uint8_t audio_settings_config_live[]; /* stock RAM 0x20072da8 */
extern uint32_t audio_quicklist_tick_now(void); /* native 0x44a1c6 */
extern uint32_t audio_als_manual_set_brightness_4ae81c(uint32_t);
extern uint32_t audio_als_scale_active; /* stock RAM 0x20000064 */
extern void audio_uart_hand_mismatch_448e34(void);
extern uint32_t audio_setting_brightness_refresh_46c18c(void);
__attribute__((noinline)) uint32_t audio_setting_als_scale_get_4ae946(void) {
    return audio_als_scale_active;
}
#if G2_FW_AT_LEAST(2, 2, 9, 22)
extern uint32_t audio_settings_notify_device_status(void); /* 2.2.9.22 0x4a9380 */
/* 2.2.9.22 0x47001c settings_set_brightness_level: new notify argument; when set, the device
 * status goes to the app after the refresh (callers: brightness setting 0, eAT 0, 0x5c0db4 1). */
uint32_t audio_setting_manual_brightness_46c1c8(uint32_t value, uint8_t notify) {
#else
uint32_t audio_setting_manual_brightness_46c1c8(uint32_t value) {
#endif
    if(value>100u)value=100u;
    else if(value<2u)value=2u;
    value&=~1u;
    if(audio_settings_config_live[2]!=0u) {
        *(uint32_t *)(void *)(audio_settings_config_live+4u)=audio_quicklist_tick_now();
        if(audio_als_manual_set_brightness_4ae81c(value)==0u) {
            *(uint32_t *)(void *)(audio_settings_config_live+G2_LIVE_HI(0x24u))=
                audio_setting_als_scale_get_4ae946();
            audio_settings_config_live[G2_LIVE_HI(0x2cu)]=1u;
            audio_uart_hand_mismatch_448e34();
        }
    }
    audio_settings_config_live[1]=(uint8_t)value;
    (void)audio_setting_brightness_refresh_46c18c();
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    if (notify != 0u)
        (void)audio_settings_notify_device_status();
#endif
    return 0u;
}

#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* ---- 2.2.9.22 brightness app 0x111 (app\gui\brightness\brightness_page.c), stock 0x5c0cb8..0x5c12cd ----
 * Opened from the menu (menu_run_pending_exit_action 0x468c80). A 41x121 panel with a 24x119 bar of
 * 20 segments, a sun icon and a white step indicator; up/down (0x44/0x45) on the master step 0..9
 * and go out as DISPLAY_REFLASH {1, step}; REFLASH applies the level (notify=1) on every side. */
struct g2_brightness_icon_descriptor {
    uint32_t header, dimensions, stride, data_size;
    const uint8_t *data;
    uint32_t reserved0, reserved1;
};
static const uint8_t brightness_icon_pixels_922_6d4710[0x240] __attribute__((aligned(4))) = { /* 2.2.9.22 ROM 0x6d4710, 24x24 L8 */
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0xfd, 0xfd, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xfd, 0xfd, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xfd, 0xfd, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xfd, 0xfd, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0xfd, 0xfd, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0xfd, 0xfd, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0xfd, 0xfd, 0xfd, 0xfd, 0xfd, 0xfd, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xfd, 0xfd, 0xfd, 0xfd, 0xfd, 0xfd, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xfd,
    0xfd, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xfd, 0xfd, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xfd, 0xfd, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xfd,
    0xfd, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xfd, 0xfd, 0x00, 0x00, 0xfd,
    0xfd, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xfd, 0xfd, 0x00, 0x00, 0xfd, 0xfd, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0xfd, 0xfd, 0x00, 0x00, 0xfd, 0xfd, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xfd,
    0xfd, 0x00, 0x00, 0xfd, 0xfd, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xfd,
    0xfd, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xfd, 0xfd, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xfd, 0xfd, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xfd,
    0xfd, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0xfd, 0xfd, 0xfd, 0xfd, 0xfd, 0xfd, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xfd, 0xfd, 0xfd, 0xfd, 0xfd, 0xfd, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xfd, 0xfd, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xfd, 0xfd, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0xfd, 0xfd, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0xfd, 0xfd, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0xfd, 0xfd, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xfd, 0xfd, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};
static const struct g2_brightness_icon_descriptor brightness_icon_922_79d0b8 = { /* 2.2.9.22 ROM 0x79d0b8 */
    0x619u, 0x00180018u, 0x18u, 0x240u, brightness_icon_pixels_922_6d4710, 0u, 0u
};
static const uint8_t brightness_levels_922[10] = {10u, 20u, 30u, 40u, 50u, 60u, 70u, 80u, 90u, 100u}; /* ROM 0x7b431c */

extern void *lv_obj_create(void *parent);
extern void lv_obj_set_size(void *obj, int32_t w, int32_t h);
extern void lv_obj_set_pos(void *obj, int32_t x, int32_t y);
extern void lv_obj_set_x(void *obj, int32_t x);
extern void lv_obj_set_y(void *obj, int32_t y);
extern void lv_obj_add_flag(void *obj, uint32_t flag);
extern void lv_obj_remove_flag(void *obj, uint32_t flag);
extern uint8_t lv_obj_has_flag(const void *obj, uint32_t flag);
extern uint8_t lv_obj_is_valid(const void *obj);
extern void lv_obj_get_coords(const void *obj, int32_t *area);
extern void lv_obj_set_scrollbar_mode(void *obj, uint32_t mode);
extern uint32_t lv_color_hex(uint32_t c);
extern void lv_obj_set_style_bg_color(void *obj, uint32_t c, uint32_t sel);
extern void lv_obj_set_style_bg_opa(void *obj, uint32_t v, uint32_t sel);
extern void lv_obj_set_style_border_color(void *obj, uint32_t c, uint32_t sel);
extern void lv_obj_set_style_border_width(void *obj, int32_t v, uint32_t sel);
extern void lv_obj_set_style_radius(void *obj, int32_t v, uint32_t sel);
extern void lv_obj_set_style_clip_corner(void *obj, uint8_t v, uint32_t sel);
extern void lv_obj_set_style_pad_left(void *obj, int32_t v, uint32_t sel);
extern void lv_obj_set_style_pad_right(void *obj, int32_t v, uint32_t sel);
extern void lv_obj_set_style_pad_top(void *obj, int32_t v, uint32_t sel);
extern void lv_obj_set_style_pad_bottom(void *obj, int32_t v, uint32_t sel);
extern void *lv_image_create(void *parent);
extern void lv_image_set_src(void *obj, const void *src);
extern void *lv_display_get_default(void);
extern void lv_display_add_event_cb(void *disp, void (*cb)(void *), uint32_t filter, void *user);
extern void *lv_event_get_param(void *e);
extern int32_t ui_common_api_fn_00509f7a(int32_t *x, int32_t *y); /* 922 0x52456e */
extern uint32_t audio_uart_device_role_get(void);                 /* 922 0x45cfdc */
extern void audio_uart_master_display_refresh(uint32_t app, const void *data, uint16_t len, uint32_t flags); /* 922 0x46a422 */
extern void audio_uart_master_display_stop(uint32_t app, const void *payload, uint16_t length, uint32_t extra); /* 922 0x46a4a6 */
extern uint32_t SVC_Settings_SaveSettingConfigToKVCheck(void);    /* 922 0x46fcd0 */
extern uint8_t audio_uart_registry_context_200004b4[];            /* 922 page context of app 0x111 */
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t, const char *, const char *, const char *, uint32_t, const char *, ...);
extern uint32_t compressed_log_output(uint32_t, const char *, const char *, ...);

static const char br_module[] = "brightness.page";
static const char br_path[] = G2_STOCK_ROOT "\\app\\gui\\brightness\\brightness_page.c";
#define BR_LOG(level, fn, line, cflags, text, short_text, ...) do {                         \
    if (audio_log_flags() & 2u)                                                            \
        audio_log_extended((level), br_module, br_path, (fn), (line), (text), ##__VA_ARGS__); \
    if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))                               \
        (void)compressed_log_output((cflags), (short_text), (short_text), ##__VA_ARGS__);  \
} while (0)

static void *g2_brightness_root;        /* RAM 0x200765bc */
static void *g2_brightness_bar;         /* RAM 0x200765c0 */
static int32_t g2_brightness_seg_count; /* RAM 0x200765c4 */
static void *g2_brightness_indicator;   /* RAM 0x200765c8 */
static void *g2_brightness_display;     /* RAM 0x200765cc display holding the area callback */
static void *g2_brightness_segs[20];    /* RAM 0x200747d0 */
static int8_t g2_brightness_step;       /* RAM 0x2007732e applied step */
static int8_t g2_brightness_target;     /* RAM 0x2007732f requested step */

static uint32_t brightness_level_get_46fe40(void) { return audio_settings_config_live[1]; }

/* 0x5c0cb8 */
static void brightness_pad_all_5c0cb8(void *obj, int32_t v, uint32_t sel)
{
    lv_obj_set_style_pad_left(obj, v, sel);
    lv_obj_set_style_pad_right(obj, v, sel);
    lv_obj_set_style_pad_top(obj, v, sel);
    lv_obj_set_style_pad_bottom(obj, v, sel);
}

/* 0x5c0cea: nearest step for a level. */
static int8_t brightness_step_from_level_5c0cea(uint32_t level)
{
    int32_t best = 1000, idx = 0;
    for (int32_t i = 0; i < 10; i++) {
        int32_t d = (int32_t)level - (int32_t)brightness_levels_922[i];
        if (d < 0) d = -d;
        if (d < best) { best = d; idx = i; }
    }
    return (int8_t)idx;
}

/* 0x5c0d1a: segments below (step + 1) * 2 shown, indicator on top of them. */
static void brightness_update_bar_5c0d1a(void)
{
    if (g2_brightness_indicator == 0 || lv_obj_is_valid(g2_brightness_indicator) == 0u)
        return;
    int32_t lit = ((int32_t)g2_brightness_step + 1) * 2;
    for (int32_t i = 0; i < g2_brightness_seg_count; i++) {
        void *seg = g2_brightness_segs[i];
        if (seg == 0 || lv_obj_is_valid(seg) == 0u) continue;
        if (i < lit) lv_obj_remove_flag(seg, 1u);
        else lv_obj_add_flag(seg, 1u);
    }
    lv_obj_set_y(g2_brightness_indicator, 112 - lit * 4);
}

/* 0x5c0d92 brightness_apply_step: the only notify=1 caller of settings_set_brightness_level 0x47001c. */
static void brightness_apply_step_5c0d92(int32_t step)
{
    static const char fn[] = "brightness_apply_step";
    if (step < 0) step = 0;
    if (step >= 10) step = 9;
    g2_brightness_step = (int8_t)step;
    (void)audio_setting_manual_brightness_46c1c8(brightness_levels_922[g2_brightness_step], 1u); /* 0x5c0db4 */
    brightness_update_bar_5c0d1a();
    BR_LOG(4u, fn, 139u, 0x10800000u, "brightness: step=%d, level=%d",
           "[brightness.page]brightness: step=%d, level=%d",
           (int32_t)g2_brightness_step, (uint32_t)brightness_levels_922[g2_brightness_step]);
}

/* 0x5c0e1c: display event 0x35 - grow the area to the whole panel when they overlap. */
static void brightness_area_cb_5c0e1c(void *e)
{
    if (g2_brightness_root == 0 || lv_obj_is_valid(g2_brightness_root) == 0u ||
        lv_obj_has_flag(g2_brightness_root, 1u) != 0u)
        return;
    int32_t *area = (int32_t *)lv_event_get_param(e);
    int32_t c[4];
    lv_obj_get_coords(g2_brightness_root, c);
    if (area[2] < c[0] || c[2] < area[0] || area[3] < c[1] || c[3] < area[1])
        return;
    if (c[0] < area[0]) area[0] = c[0];
    if (c[1] < area[1]) area[1] = c[1];
    if (area[2] < c[2]) area[2] = c[2];
    if (area[3] < c[3]) area[3] = c[3];
}

/* 0x5c0eaa */
static void brightness_create_5c0eaa(void *parent)
{
    int32_t x = 0, y = 0;
    (void)ui_common_api_fn_00509f7a(&x, &y);
    g2_brightness_root = lv_obj_create(parent);
    lv_obj_set_size(g2_brightness_root, 41, 121);
    lv_obj_set_pos(g2_brightness_root, x, y + 85);
    lv_obj_remove_flag(g2_brightness_root, 0x2004u);
    lv_obj_remove_flag(g2_brightness_root, 0x10u);
    lv_obj_set_scrollbar_mode(g2_brightness_root, 0u);
    lv_obj_set_style_bg_color(g2_brightness_root, lv_color_hex(0u), 0u);
    lv_obj_set_style_bg_opa(g2_brightness_root, 255u, 0u);
    lv_obj_set_style_border_width(g2_brightness_root, 0, 0u);
    brightness_pad_all_5c0cb8(g2_brightness_root, 0, 0u);
    lv_obj_set_style_radius(g2_brightness_root, 0, 0u);
    int32_t bar_x = 0;
    if (audio_uart_device_role_get() == 2u) bar_x += 16;
    g2_brightness_bar = lv_obj_create(g2_brightness_root);
    lv_obj_set_size(g2_brightness_bar, 24, 119);
    lv_obj_set_pos(g2_brightness_bar, bar_x, 1);
    lv_obj_remove_flag(g2_brightness_bar, 0x10u);
    lv_obj_set_scrollbar_mode(g2_brightness_bar, 0u);
    lv_obj_set_style_bg_color(g2_brightness_bar, lv_color_hex(0u), 0u);
    lv_obj_set_style_bg_opa(g2_brightness_bar, 255u, 0u);
    lv_obj_set_style_radius(g2_brightness_bar, 4, 0u);
    lv_obj_set_style_border_color(g2_brightness_bar, lv_color_hex(0xffffffu), 0u);
    lv_obj_set_style_border_width(g2_brightness_bar, 1, 0u);
    lv_obj_set_style_clip_corner(g2_brightness_bar, 0u, 0u);
    brightness_pad_all_5c0cb8(g2_brightness_bar, 0, 0u);
    void *icon = lv_image_create(g2_brightness_bar);
    lv_image_set_src(icon, &brightness_icon_922_79d0b8);
    lv_obj_set_pos(icon, -1, 4);
    g2_brightness_seg_count = 0;
    for (int32_t i = 0; i < 20; i++) {
        void *seg = lv_obj_create(g2_brightness_bar);
        lv_obj_set_size(seg, 14, 2);
        lv_obj_set_pos(seg, 4, 112 - i * 4);
        lv_obj_remove_flag(seg, 0x10u);
        lv_obj_set_style_bg_color(seg, lv_color_hex(0x777777u), 0u);
        lv_obj_set_style_bg_opa(seg, 255u, 0u);
        lv_obj_set_style_border_width(seg, 0, 0u);
        lv_obj_set_style_radius(seg, 0, 0u);
        brightness_pad_all_5c0cb8(seg, 0, 0u);
        g2_brightness_segs[i] = seg;
        g2_brightness_seg_count++;
    }
    g2_brightness_indicator = lv_obj_create(g2_brightness_bar);
    lv_obj_set_size(g2_brightness_indicator, 18, 2);
    lv_obj_set_x(g2_brightness_indicator, 2);
    lv_obj_remove_flag(g2_brightness_indicator, 0x10u);
    lv_obj_set_style_bg_color(g2_brightness_indicator, lv_color_hex(0xffffffu), 0u);
    lv_obj_set_style_bg_opa(g2_brightness_indicator, 255u, 0u);
    lv_obj_set_style_border_width(g2_brightness_indicator, 0, 0u);
    lv_obj_set_style_radius(g2_brightness_indicator, 0, 0u);
    brightness_pad_all_5c0cb8(g2_brightness_indicator, 0, 0u);
    brightness_update_bar_5c0d1a();
}

/* 0x5c10c4 brightness_page_event_handler (registry page context 0x200004b4 +0x18). */
uint32_t brightness_page_event_handler_5c10c4(uint32_t unused0, uint32_t unused1, uint32_t event, const void *data)
{
    static const char fn[] = "brightness_page_event_handler";
    (void)unused0; (void)unused1; (void)data;
    if (event == 0x44u || event == 0x45u) {
        if (audio_uart_device_role_get() == 2u) return 1u;
        int32_t step = (event == 0x44u ? -1 : 1) + (int32_t)g2_brightness_target;
        if (step < 0) step = 0;
        if (step >= 10) step = 9;
        if (step != (int32_t)g2_brightness_target) {
            g2_brightness_target = (int8_t)step;
            uint8_t msg[2] = {1u, (uint8_t)step};   /* ROM 0x7b9900 {01 00} with the step in byte 1 */
            audio_uart_master_display_refresh(0x111u, msg, 2u, 0u);
        }
        return 1u;
    }
    if (event == 10u) return 1u;
    if (event == 0x48u) {
        if (audio_uart_device_role_get() == 1u) audio_uart_master_display_stop(0x111u, 0, 0u, 0u);
        return 1u;
    }
    if (event == 0x4du) {
        BR_LOG(3u, fn, 273u, 0x0c000000u, "brightness enter anim complete, sync step",
               "[brightness.page]brightness enter anim complete, sync step");
        g2_brightness_step = brightness_step_from_level_5c0cea(brightness_level_get_46fe40());
        g2_brightness_target = g2_brightness_step;
        brightness_update_bar_5c0d1a();
        return 1u;
    }
    if (event == 0x4eu) {
        BR_LOG(3u, fn, 279u, 0x0c000000u, "brightness exit anim complete",
               "[brightness.page]brightness exit anim complete");
        return 1u;
    }
    return 1u;
}

/* 0x5c11ea: registry init. */
uint32_t brightness_init_5c11ea(void) { return 0u; }

/* 0x5c11ee brightness_ui_event_handler: 2 startup, 3 reflash {1, step}, 5 exit (save settings). */
uint32_t brightness_ui_event_handler_5c11ee(uint32_t event, const uint8_t *data, uint32_t length, void *parent)
{
    static const char fn[] = "brightness_ui_event_handler";
    if (event == 2u) {
        BR_LOG(4u, fn, 295u, 0x10000000u, "brightness DISPLAY_STARTUP", "[brightness.page]brightness DISPLAY_STARTUP");
        g2_brightness_step = brightness_step_from_level_5c0cea(brightness_level_get_46fe40());
        g2_brightness_target = g2_brightness_step;
        brightness_create_5c0eaa(parent);
        *(void **)(void *)(audio_uart_registry_context_200004b4 + 4u) = g2_brightness_root;
        void *disp = lv_display_get_default();
        if (disp != g2_brightness_display) {
            lv_display_add_event_cb(disp, brightness_area_cb_5c0e1c, 0x35u, 0);
            g2_brightness_display = disp;
        }
    } else if (event == 3u) {
        if (data != 0 && length >= 2u && data[0] == 1u)
            brightness_apply_step_5c0d92((int32_t)data[1]);
    } else if (event == 5u) {
        BR_LOG(3u, fn, 314u, 0x0c000000u, "brightness DISPLAY_EXIT, save settings",
               "[brightness.page]brightness DISPLAY_EXIT, save settings");
        (void)SVC_Settings_SaveSettingConfigToKVCheck();
    }
    return 0u;
}
#endif
