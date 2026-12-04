/* Teleprompt line view (new in 2.2.7.14), stock
 * D:\01_workspace\s200_ap510b_iar_git\app\gui\teleprompt\teleprompt_line_view.c (ROM 0x6f7418).
 * 2.2.7.14 native 0x59014c..0x590727; literal pool 0x590728..0x590757 (empty string 0x5904e4).
 *
 * Replaces the 2.2.6.10 four-page label window: the scroll container now holds one line box as
 * tall as the whole document (28 px per global line) and a pool of 32 one-line labels that are
 * positioned on demand. Rebalance keeps the labels on the lines around the view (top - 10 ..
 * top + display + 9), fills them from teleprompt_line_cache and moves the cache focus and the
 * scroll bar to the top line. In AI mode the lines before the last synced line are shown
 * selected, the synced line up to the synced character.
 *
 * Addresses are 2.2.7.14 (no 2.2.6.10 counterpart). RAM: page state 0x2006fb1c (0x1bc bytes in
 * 2.2.7.14, of which this file uses +0x18..+0x1a7), line buffer 0x20378efc (0x401 bytes), font
 * pointer 0x20074f5c; the FSM control block stays at 0x20109390. */
#include <stddef.h>
#include <stdint.h>
#include "../../include/g2_fw_version.h"

#if G2_FW_AT_LEAST(2, 2, 7, 14)

#define LINE_VIEW_POOL 32u
#define LINE_HEIGHT 28
#define LINES_PER_PAGE 10u
#define LINE_MARGIN 10u               /* lines kept above the top line */
#define LINE_BUF_SIZE 0x401u
#define SELECTION_OFF 0xffffu         /* LV_LABEL_TEXT_SELECTION_OFF */

enum {
    LV_OBJ_FLAG_HIDDEN = 0x1u,
    LV_LINE_BOX_CLEAR_FLAGS = 0x310u, /* CLICKABLE | SCROLLABLE | ... as stock */
    LV_SIZE_CONTENT = 0x3fffffff,
    LV_PART_SELECTED = 0x40000u,
    LV_TEXT_ALIGN_LEFT = 1u,
};

typedef struct {
    void *obj;          /* +0x0 label */
    uint32_t gline;     /* +0x4 global line shown */
    uint8_t used;       /* +0x8 positioned on gline */
    uint8_t loaded;     /* +0x9 text came from the cache */
    uint8_t reserved_a[2];
} teleprompt_line_item_t;
_Static_assert(sizeof(teleprompt_line_item_t) == 12, "stock item stride is 12");

/* 2.2.7.14 page state (RAM 0x2006fb1c), the part this file uses; the full layout belongs to
 * ui/a-53/a-54 teleprompt_ui (state +0x1ac, busy +0x1ad, start_timestamp +0x1b0, paused +0x1b4,
 * pause_hint +0x1b8, queued step +0x1b9, size 0x1bc). */
typedef struct {
    void *menu_page;            /* +0x00 */
    void *menu_list;            /* +0x04 */
    void *menu_selected;        /* +0x08 */
    int32_t menu_index;         /* +0x0c */
    void *root;                 /* +0x10 */
    void *title_bar;            /* +0x14 */
    void *content;              /* +0x18 scroll container */
    void *scroll_bar;           /* +0x1c */
    void *line_box;             /* +0x20 document-tall child of content */
    teleprompt_line_item_t pool[LINE_VIEW_POOL]; /* +0x24 */
    uint32_t top_gline;         /* +0x1a4 last rebalanced top line */
} g2_teleprompt_ui_t;
_Static_assert(offsetof(g2_teleprompt_ui_t, pool) == 0x24, "pool at +0x24");
_Static_assert(offsetof(g2_teleprompt_ui_t, top_gline) == 0x1a4, "top at +0x1a4");

/* Teleprompt FSM control block (RAM 0x20109390); document parameters from +0x04. */
typedef struct {
    uint8_t reserved_00[4];
    uint8_t mode;               /* +0x04 0 = AI-driven */
    uint8_t reserved_05[0x0f];
    uint32_t total_lines;       /* +0x14 */
    int32_t display_width;      /* +0x18 */
    uint8_t reserved_1c[G2_FW_SINCE(2, 2, 9, 22, 0x08, 0x0c)];
    uint32_t display_lines;     /* +0x28 (2.2.9.22 +0x24; fields below -4) */
    uint8_t scroll_mode;        /* +0x2c 1 = page step */
    uint8_t reserved_2d[3];
    uint32_t ai_page_id;        /* +0x30 */
    uint32_t ai_line_id;        /* +0x34 */
    uint32_t ai_char_id;        /* +0x38 */
} g2_teleprompt_fsm_ctrl_t;
_Static_assert(offsetof(g2_teleprompt_fsm_ctrl_t, total_lines) == 0x14, "total_lines at +0x14");
_Static_assert(offsetof(g2_teleprompt_fsm_ctrl_t, display_lines) == G2_FW_SINCE(2, 2, 9, 22, 0x24, 0x28), "display_lines at +0x28");
_Static_assert(offsetof(g2_teleprompt_fsm_ctrl_t, ai_char_id) == G2_FW_SINCE(2, 2, 9, 22, 0x34, 0x38), "ai_char_id at +0x38");

extern g2_teleprompt_ui_t g2_teleprompt_ui_window;       /* RAM 0x2006fb1c */
extern g2_teleprompt_fsm_ctrl_t g2_teleprompt_fsm_ctrl;  /* RAM 0x20109390 */
extern const void *audio_uart_ring_primary_head_cell;    /* RAM 0x20074f5c: active lv_font_t * */

static char g2_teleprompt_line_buf[LINE_BUF_SIZE];       /* RAM 0x20378efc */
const char teleprompt_line_view_empty_text[] = "";      /* ROM 0x5904e4 */

extern void *audio_uart_page_43de82(void *parent);                          /* lv_obj_create */
extern void audio_uart_page_43ded4(void *obj, uint32_t flag);               /* lv_obj_add_flag */
extern void audio_uart_page_43dfa4(void *obj, uint32_t flag);               /* lv_obj_remove_flag */
extern void audio_uart_page_43f09a(void *obj, int32_t x, int32_t y);        /* lv_obj_set_pos */
extern void audio_uart_page_43f4c0(void *obj, int32_t w, int32_t h);        /* lv_obj_set_size */
extern void audio_uart_page_43f66c(void *obj);                              /* lv_obj_update_layout */
extern int32_t audio_uart_lv_obj_y_44e498(void *obj);                       /* lv_obj_get_scroll_y */
extern uint32_t audio_uart_page_44104c(uint32_t rgb);                       /* lv_color_hex */
extern void lv_obj_set_style_pad_top(void *obj, int32_t v, uint32_t sel);
extern void lv_obj_set_style_pad_bottom(void *obj, int32_t v, uint32_t sel);
extern void lv_obj_set_style_pad_left(void *obj, int32_t v, uint32_t sel);
extern void lv_obj_set_style_pad_right(void *obj, int32_t v, uint32_t sel);
extern void audio_uart_page_44127e(void *obj, uint32_t color, uint32_t sel);   /* bg_color */
extern void audio_uart_page_44129e(void *obj, uint32_t opa, uint32_t sel);     /* bg_opa */
extern void lv_obj_set_style_border_width(void *obj, int32_t v, uint32_t sel);
extern void audio_uart_page_44140e(void *obj, uint32_t color, uint32_t sel);   /* text_color */
extern void audio_uart_page_44143e(void *obj, const void *font, uint32_t sel); /* text_font */
extern void audio_uart_page_44145a(void *obj, uint32_t align, uint32_t sel);   /* text_align */
extern void lv_obj_set_style_radius(void *obj, int32_t v, uint32_t sel);
extern void *audio_uart_page_499416(void *parent);                          /* lv_label_create */
extern void audio_uart_page_49942e(void *label, const char *text);          /* lv_label_set_text */
extern void lv_label_set_text_selection_start_499716(void *label, uint32_t index);
extern void lv_label_set_text_selection_end_499752(void *label, uint32_t index);
extern void lv_label_set_recolor_499790(void *label, uint8_t enable);
extern const char *audio_uart_page_text_pointer_4997f8(const void *label);  /* lv_label_get_text */
extern uint32_t g2_log_module_length(const char *text);                     /* strlen */
extern uint8_t teleprompt_line_cache_get_line(uint32_t gline, char *buf, uint32_t size); /* 0x592380 */
extern void teleprompt_line_cache_set_focus(uint32_t top_gline);            /* 0x592490 */
extern void teleprompt_ui_scroll_bar_set_value_55a734(int32_t top_gline);   /* 2.2.7.14 0x55a734, ui/a-53 */
extern uint32_t audio_log_flags(void);                                      /* 0x43d0ce */
extern void audio_log_extended(uint8_t, const char *, const char *, const char *, uint32_t, const char *, ...); /* 0x43d574 */
extern uint32_t compress_log_output(uint32_t, const char *, const char *, ...); /* 0x43ce9e */

static const char module_tag[] = "teleprompt.lview"; /* ROM 0x78c320 */
static const char source_file[] = G2_STOCK_ROOT "\\app\\gui\\teleprompt\\teleprompt_line_view.c"; /* ROM 0x6f7418 */

static const char fn_create[] = "teleprompt_line_view_create"; /* ROM 0x77ad28 */
static const char no_container[] = "scroll_container is NULL"; /* ROM 0x77ad44 */
static const char no_container_c[] = "[teleprompt.lview]scroll_container is NULL"; /* ROM 0x74c4f0 */
static const char created[] = "line view created: pool=%d"; /* ROM 0x77ad60 */
static const char created_c[] = "[teleprompt.lview]line view created: pool=%d"; /* ROM 0x740fb8 */
static const char fn_set_total[] = "teleprompt_line_view_set_total"; /* ROM 0x76ddcc */
static const char total[] = "line view total: lines=%u content_lines=%u"; /* ROM 0x74c51c */
static const char total_c[] = "[teleprompt.lview]line view total: lines=%u content_lines=%u"; /* ROM 0x7173f4 */
static const char fn_rebalance[] = "teleprompt_line_view_rebalance"; /* ROM 0x76ddec */
static const char exhausted[] = "line pool exhausted, gline=%u"; /* ROM 0x76de0c */
static const char exhausted_c[] = "[teleprompt.lview]line pool exhausted, gline=%u"; /* ROM 0x740fe8 */
static const char rebalanced[] = "rebalance: top=%u want=[%u,%u]"; /* ROM 0x76de2c */
static const char rebalanced_c[] = "[teleprompt.lview]rebalance: top=%u want=[%u,%u]"; /* ROM 0x73613c */

/* Extended log (flag bit 1) then compressed log (bit 0 or 2); cflags is
 * level << 26 | argument count << 22. */
#define TP_LOG(level, fn, line, msg, cflags, cmsg, ...)                                      \
    do {                                                                                     \
        if (audio_log_flags() & 2u)                                                          \
            audio_log_extended((level), module_tag, source_file, (fn), (line), (msg), ##__VA_ARGS__); \
        if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))                            \
            (void)compress_log_output((cflags), (cmsg), (cmsg), ##__VA_ARGS__);              \
    } while (0)

/* 0x59014c: this file's copy of lv_obj_set_style_pad_all. */
void line_view_set_style_pad_all(void *obj, int32_t value, uint32_t selector)
{
    lv_obj_set_style_pad_left(obj, value, selector);
    lv_obj_set_style_pad_right(obj, value, selector);
    lv_obj_set_style_pad_top(obj, value, selector);
    lv_obj_set_style_pad_bottom(obj, value, selector);
}

/* 0x59017e: global line at the top of the scroll container. */
uint32_t line_view_top_gline(void)
{
    int32_t y = audio_uart_lv_obj_y_44e498(g2_teleprompt_ui_window.content);
    if (y < 0)
        y = 0;
    return (uint32_t)(y / LINE_HEIGHT);
}

/* 0x590198 */
teleprompt_line_item_t *line_view_find(uint32_t gline)
{
    g2_teleprompt_ui_t *ui = &g2_teleprompt_ui_window;
    for (uint32_t i = 0u; i < LINE_VIEW_POOL; i++) {
        if (ui->pool[i].used != 0u && ui->pool[i].gline == gline)
            return &ui->pool[i];
    }
    return NULL;
}

/* 0x5901d4 */
teleprompt_line_item_t *line_view_alloc(void)
{
    g2_teleprompt_ui_t *ui = &g2_teleprompt_ui_window;
    for (uint32_t i = 0u; i < LINE_VIEW_POOL; i++) {
        if (ui->pool[i].used == 0u)
            return &ui->pool[i];
    }
    return NULL;
}

/* 0x590200: AI mode marks the lines already read as selected. */
void line_view_apply_highlight(teleprompt_line_item_t *item)
{
    g2_teleprompt_fsm_ctrl_t *ctrl = &g2_teleprompt_fsm_ctrl;
    if (ctrl->mode != 0u) {
        lv_label_set_text_selection_start_499716(item->obj, SELECTION_OFF);
        lv_label_set_text_selection_end_499752(item->obj, SELECTION_OFF);
        return;
    }
    uint32_t synced = ctrl->ai_page_id * LINES_PER_PAGE + ctrl->ai_line_id;
    if (item->gline < synced) {
        lv_label_set_text_selection_start_499716(item->obj, 0u);
        lv_label_set_text_selection_end_499752(
            item->obj, g2_log_module_length(audio_uart_page_text_pointer_4997f8(item->obj)));
    } else if (item->gline == synced) {
        lv_label_set_text_selection_start_499716(item->obj, 0u);
        lv_label_set_text_selection_end_499752(item->obj, ctrl->ai_char_id);
    } else {
        lv_label_set_text_selection_start_499716(item->obj, SELECTION_OFF);
        lv_label_set_text_selection_end_499752(item->obj, SELECTION_OFF);
    }
}

/* 0x590282: text from the cache, empty until the page arrives. */
void line_view_load(teleprompt_line_item_t *item)
{
    const char *text = g2_teleprompt_line_buf;
    item->loaded = teleprompt_line_cache_get_line(item->gline, g2_teleprompt_line_buf, LINE_BUF_SIZE);
    if (item->loaded == 0u)
        text = teleprompt_line_view_empty_text;
    audio_uart_page_49942e(item->obj, text);
    line_view_apply_highlight(item);
}

/* 0x5902b0 */
void teleprompt_line_view_create(void)
{
    g2_teleprompt_ui_t *ui = &g2_teleprompt_ui_window;
    g2_teleprompt_fsm_ctrl_t *ctrl = &g2_teleprompt_fsm_ctrl;

    if (ui->content == NULL) {
        TP_LOG(1u, fn_create, 90u, no_container, 0x04000000u, no_container_c);
        return;
    }
    ui->line_box = audio_uart_page_43de82(ui->content);
    audio_uart_page_43f4c0(ui->line_box, ctrl->display_width, 0);
    audio_uart_page_43f09a(ui->line_box, 0, 0);
    audio_uart_page_44129e(ui->line_box, 0u, 0u);
    lv_obj_set_style_border_width(ui->line_box, 0, 0u);
    line_view_set_style_pad_all(ui->line_box, 0, 0u);
    lv_obj_set_style_radius(ui->line_box, 0, 0u);
    audio_uart_page_43dfa4(ui->line_box, LV_LINE_BOX_CLEAR_FLAGS);

    for (uint32_t i = 0u; i < LINE_VIEW_POOL; i++) {
        void *label = audio_uart_page_499416(ui->line_box);
        audio_uart_page_43f4c0(label, LV_SIZE_CONTENT, LINE_HEIGHT);
        lv_label_set_recolor_499790(label, 0u);
        audio_uart_page_44140e(label, audio_uart_page_44104c(0xffffffu), 0u);
        audio_uart_page_44140e(label, audio_uart_page_44104c(0x444444u), LV_PART_SELECTED);
        audio_uart_page_44127e(label, audio_uart_page_44104c(0u), LV_PART_SELECTED);
        audio_uart_page_44143e(label, audio_uart_ring_primary_head_cell, 0u);
        audio_uart_page_44145a(label, LV_TEXT_ALIGN_LEFT, 0u);
        audio_uart_page_49942e(label, teleprompt_line_view_empty_text);
        audio_uart_page_43ded4(label, LV_OBJ_FLAG_HIDDEN);
        ui->pool[i].obj = label;
        ui->pool[i].gline = 0u;
        ui->pool[i].used = 0u;
        ui->pool[i].loaded = 0u;
    }
    ui->top_gline = 0u;
    TP_LOG(3u, fn_create, 122u, created, 0x0c400000u, created_c, LINE_VIEW_POOL);
}

/* 0x590454: line box height; page-step mode rounds up to whole screens. */
void teleprompt_line_view_set_total(void)
{
    g2_teleprompt_ui_t *ui = &g2_teleprompt_ui_window;
    g2_teleprompt_fsm_ctrl_t *ctrl = &g2_teleprompt_fsm_ctrl;

    if (ui->line_box == NULL || ctrl->total_lines == 0u)
        return;
    uint32_t lines = ctrl->total_lines;
    if (ctrl->scroll_mode == 1u && ctrl->display_lines != 0u)
        lines = ctrl->display_lines *
                ((ctrl->display_lines + ctrl->total_lines - 1u) / ctrl->display_lines);
    audio_uart_page_43f4c0(ui->line_box, ctrl->display_width, (int32_t)(LINE_HEIGHT * lines));
    audio_uart_page_43f66c(ui->content);
    TP_LOG(3u, fn_set_total, 143u, total, 0x0c800000u, total_c, ctrl->total_lines, lines);
}

/* 0x5904e8: move the pool to the lines around the current scroll position. */
void teleprompt_line_view_rebalance(void)
{
    g2_teleprompt_ui_t *ui = &g2_teleprompt_ui_window;
    g2_teleprompt_fsm_ctrl_t *ctrl = &g2_teleprompt_fsm_ctrl;

    if (ui->content == NULL || ui->line_box == NULL || ctrl->total_lines == 0u)
        return;
    uint32_t total = ctrl->total_lines;
    uint32_t top = line_view_top_gline();
    if (top >= total)
        top = total - 1u;
    uint32_t first = top > LINE_MARGIN ? top - LINE_MARGIN : 0u;
    uint32_t last = ctrl->display_lines + top + (LINE_MARGIN - 1u);
    if (last >= total)
        last = total - 1u;

    for (uint32_t i = 0u; i < LINE_VIEW_POOL; i++) {
        teleprompt_line_item_t *item = &ui->pool[i];
        if (item->used != 0u && (item->gline < first || item->gline > last)) {
            audio_uart_page_43ded4(item->obj, LV_OBJ_FLAG_HIDDEN);
            item->used = 0u;
            item->loaded = 0u;
        }
    }
    for (uint32_t g = first; g <= last; g++) {
        if (line_view_find(g) != NULL)
            continue;
        teleprompt_line_item_t *item = line_view_alloc();
        if (item == NULL) {
            TP_LOG(1u, fn_rebalance, 183u, exhausted, 0x04400000u, exhausted_c, g);
            break;
        }
        item->gline = g;
        item->used = 1u;
        audio_uart_page_43f09a(item->obj, 0, (int32_t)(LINE_HEIGHT * g));
        line_view_load(item);
        audio_uart_page_43dfa4(item->obj, LV_OBJ_FLAG_HIDDEN);
    }
    for (uint32_t i = 0u; i < LINE_VIEW_POOL; i++) {
        teleprompt_line_item_t *item = &ui->pool[i];
        if (item->used != 0u && item->loaded == 0u && item->gline >= first && item->gline <= last)
            line_view_load(item);
    }
    ui->top_gline = top;
    teleprompt_line_cache_set_focus(top);
    teleprompt_ui_scroll_bar_set_value_55a734(top);
    TP_LOG(4u, fn_rebalance, 211u, rebalanced, 0x10c00000u, rebalanced_c, top, first, last);
}

/* 0x59068e: fill the labels of a page that just arrived. */
void teleprompt_line_view_on_page_loaded(uint32_t page)
{
    g2_teleprompt_ui_t *ui = &g2_teleprompt_ui_window;
    if (ui->line_box == NULL)
        return;
    for (uint32_t i = 0u; i < LINE_VIEW_POOL; i++) {
        teleprompt_line_item_t *item = &ui->pool[i];
        if (item->used != 0u && item->loaded == 0u && item->gline / LINES_PER_PAGE == page)
            line_view_load(item);
    }
}

/* 0x5906d4: reapply the AI highlight after a sync. */
void teleprompt_line_view_refresh_highlight(void)
{
    g2_teleprompt_ui_t *ui = &g2_teleprompt_ui_window;
    if (ui->line_box == NULL)
        return;
    for (uint32_t i = 0u; i < LINE_VIEW_POOL; i++) {
        if (ui->pool[i].used != 0u)
            line_view_apply_highlight(&ui->pool[i]);
    }
}

/* 0x590708: 1 when gline is within 10 lines of the last rebalanced top. */
uint8_t teleprompt_line_view_is_near(uint32_t gline)
{
    uint32_t top = g2_teleprompt_ui_window.top_gline;
    uint32_t d = top < gline ? gline - top : top - gline;
    return d < (LINE_MARGIN + 1u) ? 1u : 0u;
}

#endif
