/* System hint app 0x113 (app\gui\SystemHint\system_hint.c), added in 2.3.0.24: a one-line toast
 * (optional 24x24 const MRAM icon plus a label) shown on both sides.  system_hint_show() packs
 * {1, has_icon, icon addr, w, h, cf, data_size, fnv1a(data), text} and sends it to both sides as
 * app 0x113 data; each side keeps the text/icon, bumps a sequence and (master only) asks the
 * display thread to start the app.  The hint auto-exits 4 s after the enter animation; a newer
 * hint arriving while visible replays exit/enter.  Registry row 0x113 (stock table 0x6c60f8) and
 * page context 0x200049cc (registry_context_data.c).  Empty below 2.3.0.24. */
#include <stdint.h>
#include "g2_fw_version.h"

#if G2_FW_AT_LEAST(2, 3, 0, 24)
extern void *lv_obj_create(void *parent);
extern void lv_obj_set_width(void *obj, int32_t w);
extern void lv_obj_set_height(void *obj, int32_t h);
extern void lv_obj_set_size(void *obj, int32_t w, int32_t h);
extern void lv_obj_set_pos(void *obj, int32_t x, int32_t y);
extern void lv_obj_align(void *obj, uint32_t align, int32_t x, int32_t y);
extern void lv_obj_remove_flag(void *obj, uint32_t flag);
extern void lv_obj_set_scrollbar_mode(void *obj, uint32_t mode);
extern void lv_obj_clean(void *obj);
extern void lv_obj_update_layout(const void *obj);
extern uint32_t lv_color_hex(uint32_t c);
extern void lv_obj_set_style_bg_color(void *obj, uint32_t c, uint32_t sel);
extern void lv_obj_set_style_bg_opa(void *obj, uint32_t v, uint32_t sel);
extern void lv_obj_set_style_border_color(void *obj, uint32_t c, uint32_t sel);
extern void lv_obj_set_style_border_width(void *obj, int32_t v, uint32_t sel);
extern void lv_obj_set_style_radius(void *obj, int32_t v, uint32_t sel);
extern void lv_obj_set_style_pad_left(void *obj, int32_t v, uint32_t sel);
extern void lv_obj_set_style_pad_right(void *obj, int32_t v, uint32_t sel);
extern void lv_obj_set_style_pad_top(void *obj, int32_t v, uint32_t sel);
extern void lv_obj_set_style_pad_bottom(void *obj, int32_t v, uint32_t sel);
extern void lv_obj_set_style_text_font(void *obj, const void *font, uint32_t sel);
extern void lv_obj_set_style_text_color(void *obj, uint32_t c, uint32_t sel);
extern void *lv_image_create(void *parent);
extern void lv_image_set_src(void *obj, const void *src);
extern void *lv_label_create(void *parent);
extern void lv_label_set_text(void *obj, const char *text);
extern void lv_label_set_long_mode(void *obj, uint32_t mode);
extern void lv_text_get_size(int32_t *size, const char *text, const void *font, int32_t letter_space,
                             int32_t line_space, int32_t max_width, uint32_t flag);
extern const unsigned char lv_font_montserrat_14[];      /* 2.3.0.24 ROM 0x78900c, identical glyph tables */
extern uint32_t audio_uart_ring_secondary_head_cell;     /* 2.3.0.24 RAM 0x20077a58: current lv_font_t * */
extern void vPortEnterCritical(void);
extern void vPortExitCritical(void);
extern uint32_t osKernelGetTickCount(void);
extern uint32_t audio_uart_device_role_get(void);
extern uint32_t audio_log_wake_allowed(void);            /* 2.3.0.24 0x44518e display thread running */
extern uint32_t audio_quicklist_refresh_enabled_4434d0(uint32_t id); /* 2.3.0.24 0x4451ca */
extern uint32_t audio_system_alert_command_45a8ee(uint32_t, uint32_t, uint32_t, uint32_t); /* 2.3.0.24 AsyncRequestDisplayStartUp 0x4660f0 */
extern void audio_uart_master_display_stop(uint32_t app, const void *payload, uint16_t length, uint32_t extra); /* 2.3.0.24 RequestDisplayStop 0x46a77a */
extern int32_t audio_uart_input_event_send_464d1c(uint16_t type, const void *payload, uint32_t length, uint32_t context); /* 2.3.0.24 SendDataToBoth 0x46a860 */
extern void *audio_queue_copy_bytes(void *, const void *, uint32_t);
extern void audio_uart_buffer_zero(void *, uint32_t, uint32_t);
extern uint8_t audio_uart_registry_context_200049cc[];   /* 2.3.0.24 page context of app 0x113 */
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t, const char *, const char *, const char *, uint32_t, const char *, ...);
extern uint32_t compressed_log_output(uint32_t, const char *, const char *, ...);

static const char sh_module[] = "system_hint";
static const char sh_path[] = G2_STOCK_ROOT "\\app\\gui\\SystemHint\\system_hint.c";
#define SH_LOG(level, fn, line, cflags, text, ...) do {                                        \
    if (audio_log_flags() & 2u)                                                                \
        audio_log_extended((level), sh_module, sh_path, (fn), (line), (text), ##__VA_ARGS__);  \
    if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))                                  \
        (void)compressed_log_output((cflags), "[system_hint]" text, "[system_hint]" text,      \
                                    ##__VA_ARGS__);                                            \
} while (0)

#define SH_APP_ID 0x113u
#define SH_TEXT_MAX 128u
#define SH_HDR_LEN 19u

/* lv_image_dsc_t: header {magic 0x19, cf, flags, w, h, stride, reserved}, data_size, data. */
struct sh_image_dsc {
    uint32_t header;     /* +0 magic (byte 0), cf (byte 1) */
    uint32_t dimensions; /* +4 w (low half), h (high half) */
    uint32_t stride;
    uint32_t data_size;  /* +12 */
    const uint8_t *data; /* +16 */
    uint32_t reserved0, reserved1;
};

static void *sh_root;                    /* 2.3.0.24 RAM 0x20077de8 */
static void *sh_box;                     /* 2.3.0.24 RAM 0x20077dec */
static char sh_text[SH_TEXT_MAX];        /* 2.3.0.24 RAM 0x20074a34 */
static const struct sh_image_dsc *sh_icon; /* 2.3.0.24 RAM 0x20077df0 */
static uint32_t sh_seq;                  /* 2.3.0.24 RAM 0x20077df4 */
static uint32_t sh_rendered_seq;         /* 2.3.0.24 RAM 0x20077df8 */
static uint32_t sh_show_tick;            /* 2.3.0.24 RAM 0x20077dfc */
static uint32_t sh_deadline;             /* 2.3.0.24 RAM 0x20077e00 */
static uint8_t sh_pending;               /* 2.3.0.24 RAM 0x200784dc */
static uint8_t sh_visible;               /* 2.3.0.24 RAM 0x200784dd */
static uint8_t sh_exit_requested;        /* 2.3.0.24 RAM 0x200784de */

/* 2.3.0.24 0x4fe814: lv_obj_set_style_pad_all (inline LVGL helper, left/right/top/bottom). */
static void sh_pad_all(void *obj, int32_t v, uint32_t sel)
{
    lv_obj_set_style_pad_left(obj, v, sel);
    lv_obj_set_style_pad_right(obj, v, sel);
    lv_obj_set_style_pad_top(obj, v, sel);
    lv_obj_set_style_pad_bottom(obj, v, sel);
}

/* 2.3.0.24 0x4fe846: little-endian u16 store. */
static void sh_put16(uint8_t *p, uint16_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }

/* 2.3.0.24 0x4fe850: little-endian u32 store. */
static void sh_put32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24);
}

/* 2.3.0.24 0x4fe864: little-endian u16 load. */
static uint16_t sh_get16(const uint8_t *p) { return (uint16_t)(p[0] | (p[1] << 8)); }

/* 2.3.0.24 0x4fe872: little-endian u32 load. */
static uint32_t sh_get32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

/* 2.3.0.24 0x4fe88a: [addr, addr+len) lies in the app image (0x438000..0x7fe000). */
static uint8_t sh_in_mram(uint32_t addr, uint32_t len)
{
    return (uint8_t)(addr >= 0x438000u && 0x7fe000u - addr >= len);
}

/* 2.3.0.24 0x4fe8a4: FNV-1a 32. */
static uint32_t sh_fnv1a(const uint8_t *p, uint32_t n)
{
    uint32_t h = 0x811c9dc5u;
    for (uint32_t i = 0; i < n; i++) h = (h ^ p[i]) * 0x1000193u;
    return h;
}

/* 2.3.0.24 0x4fe8c8: hash/check at most the first 256 data bytes. */
static uint32_t sh_clamp256(uint32_t n) { return n < 0x100u ? n : 0x100u; }

/* 2.3.0.24 0x4fe8d4: a const lv_image_dsc_t in MRAM with its data in MRAM. */
static uint8_t sh_icon_valid(const struct sh_image_dsc *dsc)
{
    if (dsc == 0) return 0;
    if (!sh_in_mram((uint32_t)dsc, 28u)) return 0;
    if ((uint8_t)dsc->header != 0x19u || dsc->data == 0) return 0;
    return sh_in_mram((uint32_t)dsc->data, sh_clamp256(dsc->data_size));
}

/* 2.3.0.24 0x4fe914 system_hint_icon_resolve: the packet's icon address, checked against the
 * header copy and data hash the sender put in the packet (both sides run the same image). */
static const struct sh_image_dsc *sh_icon_resolve(const uint8_t *pkt)
{
    static const char fn[] = "system_hint_icon_resolve";
    if (pkt[1] == 0u) return 0;
    uint32_t addr = sh_get32(pkt + 2);
    if ((addr & 3u) != 0u || !sh_in_mram(addr, 28u)) {
        SH_LOG(2u, fn, 172u, 0x08400000u, "hint icon addr 0x%08lX out of MRAM, drop icon", addr);
        return 0;
    }
    const struct sh_image_dsc *dsc = (const struct sh_image_dsc *)addr;
    uint16_t w = sh_get16(pkt + 6), h = sh_get16(pkt + 8);
    uint8_t cf = pkt[10];
    uint32_t size = sh_get32(pkt + 11), hash = sh_get32(pkt + 15);
    if ((uint8_t)dsc->header != 0x19u || (uint16_t)dsc->dimensions != w ||
        (dsc->dimensions >> 16) != h || (uint8_t)(dsc->header >> 8) != cf || dsc->data_size != size) {
        SH_LOG(2u, fn, 184u, 0x08400000u, "hint icon header mismatch at 0x%08lX (firmware differs?), drop icon", addr);
        return 0;
    }
    uint32_t n = sh_clamp256(size);
    if (dsc->data == 0 || !sh_in_mram((uint32_t)dsc->data, n)) {
        SH_LOG(2u, fn, 189u, 0x08000000u, "hint icon data out of MRAM, drop icon");
        return 0;
    }
    if (sh_fnv1a(dsc->data, n) != hash) {
        SH_LOG(2u, fn, 193u, 0x08400000u, "hint icon data hash mismatch at 0x%08lX, drop icon", addr);
        return 0;
    }
    return dsc;
}

/* 2.3.0.24 0x4feaf0 system_hint_render: icon at (0,8) then a label, truncated to the 474 px box. */
static void sh_render(void)
{
    static const char fn[] = "system_hint_render";
    char buf[SH_TEXT_MAX];
    int32_t size[2];
    if (sh_root == 0 || sh_box == 0) {
        SH_LOG(2u, fn, 210u, 0x08000000u, "render before page created");
        return;
    }
    vPortEnterCritical();
    audio_queue_copy_bytes(buf, sh_text, SH_TEXT_MAX);
    const struct sh_image_dsc *icon = sh_icon;
    uint32_t seq = sh_seq;
    vPortExitCritical();
    buf[SH_TEXT_MAX - 1u] = 0;
    lv_obj_clean(sh_box);
    const void *font = audio_uart_ring_secondary_head_cell != 0u
                           ? (const void *)audio_uart_ring_secondary_head_cell
                           : (const void *)lv_font_montserrat_14;
    int32_t x = 0;
    if (icon != 0) {
        void *img = lv_image_create(sh_box);
        lv_image_set_src(img, icon);
        lv_obj_set_size(img, 24, 24);
        lv_obj_set_pos(img, 0, 8);
        lv_obj_remove_flag(img, 16u);
        x = 36;
    }
    int32_t avail = 474 - x;
    lv_text_get_size(size, buf, font, 0, 0, 0x1fffffff, 0u);
    int32_t w = size[0];
    uint8_t truncated = 0;
    if (avail < w) { w = avail; truncated = 1; }
    void *label = lv_label_create(sh_box);
    lv_obj_set_style_text_font(label, font, 0u);
    lv_obj_set_style_text_color(label, lv_color_hex(0xffffffu), 0u);
    lv_label_set_long_mode(label, truncated ? 1u : 4u);
    lv_label_set_text(label, buf);
    lv_obj_set_size(label, w, *(const int32_t *)((const uint8_t *)font + 12)); /* lv_font_t line_height */
    lv_obj_set_pos(label, x, 6);
    lv_obj_remove_flag(label, 16u);
    if (audio_uart_device_role_get() == 1u) lv_obj_align(sh_box, 9u, 0, 0);
    lv_obj_update_layout(sh_root);
    sh_rendered_seq = seq;
    SH_LOG(4u, fn, 267u, 0x11000000u, "render seq=%lu icon=%p label_w=%ld truncated=%d",
           seq, (const void *)icon, w, (int)truncated);
}

/* 2.3.0.24 0x4fece2: the 42 px black top bar and the rounded white-outlined box. */
static void sh_create(void *parent)
{
    sh_root = lv_obj_create(parent);
    lv_obj_set_width(sh_root, 0x3fffffff); /* LV_SIZE_CONTENT */
    lv_obj_set_height(sh_root, 42);
    lv_obj_align(sh_root, 2u, 0, 0);
    lv_obj_remove_flag(sh_root, 0x2014u);
    lv_obj_set_scrollbar_mode(sh_root, 0u);
    lv_obj_set_style_bg_color(sh_root, lv_color_hex(0u), 0u);
    lv_obj_set_style_bg_opa(sh_root, 255u, 0u);
    lv_obj_set_style_border_width(sh_root, 0, 0u);
    sh_pad_all(sh_root, 0, 0u);
    lv_obj_set_style_radius(sh_root, 0, 0u);
    sh_box = lv_obj_create(sh_root);
    lv_obj_set_width(sh_box, 0x3fffffff);
    lv_obj_set_height(sh_box, 42);
    lv_obj_set_pos(sh_box, audio_uart_device_role_get() == 1u ? 0 : 16, 0);
    lv_obj_remove_flag(sh_box, 16u);
    lv_obj_set_scrollbar_mode(sh_box, 0u);
    lv_obj_set_style_bg_opa(sh_box, 0u, 0u);
    lv_obj_set_style_radius(sh_box, 6, 0u);
    lv_obj_set_style_border_color(sh_box, lv_color_hex(0xffffffu), 0u);
    lv_obj_set_style_border_width(sh_box, 1, 0u);
    lv_obj_set_style_pad_top(sh_box, 0, 0u);
    lv_obj_set_style_pad_bottom(sh_box, 0, 0u);
    lv_obj_set_style_pad_left(sh_box, 12, 0u);
    lv_obj_set_style_pad_right(sh_box, 12, 0u);
}

/* 2.3.0.24 0x4fedf4: master asks once for the app stop (exit animation). */
static void sh_request_exit(void)
{
    if (audio_uart_device_role_get() == 1u && sh_exit_requested == 0u) {
        sh_exit_requested = 1u;
        audio_uart_master_display_stop(SH_APP_ID, 0, 0u, 0u);
    }
}

/* 2.3.0.24 0x4fee1c system_hint_request_show: master starts the app, at most once per 1.5 s
 * while a start is pending. */
static void sh_request_show(void)
{
    static const char fn[] = "system_hint_request_show";
    if (audio_uart_device_role_get() != 1u) return;
    if (audio_log_wake_allowed() != 1u) {
        SH_LOG(4u, fn, G2_FW_SINCE(2, 3, 2, 14, 345u, 322u), 0x10000000u, "display not running, drop hint");
        return;
    }
    if (audio_quicklist_refresh_enabled_4434d0(SH_APP_ID) == 1u) return;
    uint32_t now = osKernelGetTickCount();
    vPortEnterCritical();
    uint8_t busy = (uint8_t)(sh_pending != 0u && (int32_t)(now - sh_show_tick) < 1500);
    if (!busy) { sh_pending = 1u; sh_show_tick = now; }
    vPortExitCritical();
    if (busy) return;
    if (audio_system_alert_command_45a8ee(SH_APP_ID, 0u, 0u, 200u) != 0u) {
        sh_pending = 0u;
        SH_LOG(1u, fn, G2_FW_SINCE(2, 3, 2, 14, 367u, 344u), 0x04000000u, "request hint startup failed");
    }
}

/* 2.3.0.24 0x4fef22 system_hint_page_event_handler (page context 0x200049cc +0x18): keys and
 * back close the hint; enter animation done arms the 4 s timeout; exit animation done replays
 * a hint that arrived meanwhile. */
uint32_t system_hint_page_event_handler(uint32_t unused0, uint32_t unused1, uint32_t event, const void *data)
{
    static const char fn[] = "system_hint_page_event_handler";
    (void)unused0; (void)unused1; (void)data;
    switch (event) {
    case 10u: case 0x3fu: case 0x44u: case 0x45u: case 0x48u:
        sh_request_exit();
        return 1u;
    case 0x4du:
        sh_pending = 0u;
        sh_exit_requested = 0u;
        sh_deadline = osKernelGetTickCount() + 4000u;
        sh_visible = 1u;
        SH_LOG(3u, fn, G2_FW_SINCE(2, 3, 2, 14, 396u, 373u), 0x0c000000u, "hint enter anim complete");
        return 1u;
    case 0x4eu:
        SH_LOG(3u, fn, G2_FW_SINCE(2, 3, 2, 14, 401u, 378u), 0x0c000000u, "hint exit anim complete");
        if (sh_rendered_seq != sh_seq) {
            sh_render();
            sh_request_show();
        }
        return 1u;
    default:
        return 1u;
    }
}

/* 2.3.0.24 0x4ff01c system_hint_common_data_handler (registry row 0x113 data): every side keeps
 * the text and the resolved icon, then the master asks for the app. */
int32_t system_hint_common_data_handler(uint32_t unused, const uint8_t *pkt, uint32_t len)
{
    static const char fn[] = "system_hint_common_data_handler";
    (void)unused;
    if (pkt == 0 || len < SH_HDR_LEN + 1u) {
        SH_LOG(2u, fn, G2_FW_SINCE(2, 3, 2, 14, 420u, 397u), 0x08400000u, "bad hint packet len=%u", len);
        return -1;
    }
    if (pkt[0] != 1u) {
        SH_LOG(2u, fn, G2_FW_SINCE(2, 3, 2, 14, 424u, 401u), 0x08400000u, "unknown hint packet id=%u", pkt[0]);
        return -1;
    }
    const struct sh_image_dsc *icon = sh_icon_resolve(pkt);
    uint32_t n = len - SH_HDR_LEN;
    if (n > SH_TEXT_MAX) n = SH_TEXT_MAX;
    vPortEnterCritical();
    audio_queue_copy_bytes(sh_text, pkt + SH_HDR_LEN, n);
    sh_text[n - 1u] = 0;
    sh_icon = icon;
    sh_seq++;
    vPortExitCritical();
    sh_request_show();
    return 0;
}

/* 2.3.0.24 0x4ff11a system_hint_ui_event_handler (registry row 0x113 ui event): 2 startup,
 * 3 reflash (render), 4 tick (replay or timeout), 5 exit. */
uint32_t system_hint_ui_event_handler(uint32_t event, const uint8_t *data, uint32_t length, void *parent)
{
    static const char fn[] = "system_hint_ui_event_handler";
    if (event == 2u) {
        SH_LOG(4u, fn, G2_FW_SINCE(2, 3, 2, 14, 449u, 426u), 0x10000000u, "hint DISPLAY_STARTUP");
        sh_pending = 0u;
        sh_exit_requested = 0u;
        sh_visible = 0u;
        sh_create(parent);
        *(void **)(void *)(audio_uart_registry_context_200049cc + 4u) = sh_root;
    } else if (event == 3u) {
        if (data == 0 || length == 0u)
            sh_render();
        else
            SH_LOG(2u, fn, G2_FW_SINCE(2, 3, 2, 14, 459u, 436u), 0x08400000u, "unexpected hint reflash packet id=%u", data[0]);
    } else if (event == 4u) {
        if (sh_visible == 0u) return 0u;
        uint32_t now = osKernelGetTickCount();
        if (sh_rendered_seq != sh_seq) {
            if (audio_uart_device_role_get() == 1u && sh_exit_requested == 0u) {
                SH_LOG(3u, fn, G2_FW_SINCE(2, 3, 2, 14, 470u, 447u), 0x0c000000u, "new hint arrived while visible, replay exit/enter anim");
                sh_request_exit();
            }
            return 0u;
        }
        /* 2.3.0.24 0x4ff27c: subs/cmp #0/bmi, the timeout fires once (int32_t)(now - deadline) >= 0. */
        if (audio_uart_device_role_get() == 1u && sh_exit_requested == 0u &&
            (int32_t)(now - sh_deadline) >= 0) {
            SH_LOG(3u, fn, G2_FW_SINCE(2, 3, 2, 14, 477u, 454u), 0x0c000000u, "hint timeout, auto exit");
            sh_request_exit();
        }
    } else if (event == 5u) {
        SH_LOG(3u, fn, G2_FW_SINCE(2, 3, 2, 14, 483u, 460u), 0x0c000000u, "hint DISPLAY_EXIT");
        sh_visible = 0u;
        sh_exit_requested = 0u;
    }
    return 0u;
}

/* 2.3.0.24 0x4ff330 system_hint_show: public entry; text up to 127 bytes, icon must be a const
 * lv_image_dsc_t in MRAM (otherwise text only).  0, -1 empty text, -2 send failed. */
int32_t system_hint_show(const char *text, const void *icon_src)
{
    static const char fn[] = "system_hint_show";
    uint8_t pkt[SH_HDR_LEN + SH_TEXT_MAX + 1u];
    const struct sh_image_dsc *icon = (const struct sh_image_dsc *)icon_src;
    if (text == 0 || text[0] == 0) {
        SH_LOG(2u, fn, G2_FW_SINCE(2, 3, 2, 14, 495u, 472u), 0x08000000u, "hint text empty");
        return -1;
    }
    audio_uart_buffer_zero(pkt, SH_HDR_LEN, 0u);
    pkt[0] = 1u;
    if (icon != 0) {
        if (sh_icon_valid(icon)) {
            pkt[1] = 1u;
            sh_put32(pkt + 2, (uint32_t)icon);
            sh_put16(pkt + 6, (uint16_t)icon->dimensions);
            sh_put16(pkt + 8, (uint16_t)(icon->dimensions >> 16));
            pkt[10] = (uint8_t)(icon->header >> 8);
            sh_put32(pkt + 11, icon->data_size);
            sh_put32(pkt + 15, sh_fnv1a(icon->data, sh_clamp256(icon->data_size)));
        } else {
            SH_LOG(2u, fn, G2_FW_SINCE(2, 3, 2, 14, 513u, 490u), 0x08400000u, "hint icon %p is not a const image in MRAM, show text only", icon_src);
        }
    }
    uint32_t n = 0;
    while (n < SH_TEXT_MAX - 1u && text[n] != 0) n++;
    audio_queue_copy_bytes(pkt + SH_HDR_LEN, text, n);
    pkt[SH_HDR_LEN + n] = 0;
    int32_t ret = audio_uart_input_event_send_464d1c((uint16_t)SH_APP_ID, pkt, (uint16_t)(n + SH_HDR_LEN + 1u), 0u);
    if (ret != 0) {
        SH_LOG(1u, fn, G2_FW_SINCE(2, 3, 2, 14, 527u, 504u), 0x04400000u, "hint send to both failed ret=%d", ret);
        return -2;
    }
    return 0;
}
#endif
