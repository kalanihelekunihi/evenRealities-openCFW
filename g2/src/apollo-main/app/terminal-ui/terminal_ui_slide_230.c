/* Terminal panel slide animation, added in 2.3.0.24 (stock 0x6039c4..0x603ae9).
 * The voice, query, session-list and processing panels slide their parent in from below
 * (or above, dir 1) and slide it back out before deleting it.  Empty below 2.3.0.24. */
#include <stdint.h>

#if G2_FW_AT_LEAST(2, 3, 0, 24)
/* LVGL 9.3 lv_anim_t as laid out on the stack (0x60 bytes, lv_anim_init 2.3.0.24 0x45338e). */
typedef struct {
    void *var;                                  /* +0x00 */
    void (*exec_cb)(void *var, int32_t value);  /* +0x04 */
    void *custom_exec_cb;                       /* +0x08 */
    void *start_cb;                             /* +0x0c */
    void (*completed_cb)(void *anim);           /* +0x10 */
    void *deleted_cb;                           /* +0x14 */
    void *get_value_cb;                         /* +0x18 */
    void *user_data;                            /* +0x1c */
    int32_t (*path_cb)(void *anim);             /* +0x20 */
    int32_t start_value;                        /* +0x24 */
    int32_t current_value;                      /* +0x28 */
    int32_t end_value;                          /* +0x2c */
    int32_t duration;                           /* +0x30 */
    int32_t act_time;                           /* +0x34 */
    uint8_t reserved_38[0x28];
} g2_lv_anim_t;
_Static_assert(sizeof(g2_lv_anim_t) == 0x60, "lv_anim_t frame");

extern void *audio_uart_lv_obj_parent_44dca2(void *object);                  /* lv_obj_get_parent */
extern void audio_uart_page_43f66c(void *object);                            /* lv_obj_update_layout */
extern void audio_uart_page_4411e4(void *object, int32_t value, uint32_t selector); /* set_style_translate_y */
extern int32_t audio_uart_lv_obj_height_43fdda(void *object);                /* lv_obj_get_height */
extern void audio_lv_delete_44d7b8(void *object);                            /* lv_obj_delete */
extern int32_t audio_uart_lv_style_property_44bdea(void *object, uint32_t part, uint32_t prop); /* get_style_prop */
extern void audio_uart_lv_anim_init_4503d6(g2_lv_anim_t *anim);
extern void *audio_uart_lv_anim_start_450408(const g2_lv_anim_t *anim);
extern uint32_t audio_uart_lv_style_unlink_450500(void *var, void *exec_cb); /* lv_anim_delete */
extern void audio_uart_lv_anim_values_4506ce(g2_lv_anim_t *anim, int32_t start, int32_t end);
extern int32_t lv_anim_path_ease_out(void *anim);
extern int32_t lv_anim_path_ease_in(void *anim);

/* 0x6039c4: anim exec callback. */
void audio_terminal_slide_exec_6039c4(void *object, int32_t value) {
    audio_uart_page_4411e4(object, value, 0u);
}

/* 2.3.0.24 0x6039ce: off-screen offset of the panel, above it (dir 1) or below it. */
int32_t audio_terminal_slide_offset_6039ce(void *object, uint32_t dir) {
    int32_t height = audio_uart_lv_obj_height_43fdda(object);
    if ((uint8_t)dir == 1u)
        return -height;
    return height + 10;
}

/* 0x6039e4: completed callback of the slide-out, deletes the panel. */
void audio_terminal_slide_deleted_6039e4(g2_lv_anim_t *anim) {
    audio_lv_delete_44d7b8(anim->var);
}

/* 2.3.0.24 0x6039ee: slide the parent of object in over 200 ms. */
void audio_terminal_slide_in_6039ee(void *object, uint32_t dir) {
    if (object == 0)
        return;
    void *panel = audio_uart_lv_obj_parent_44dca2(object);
    if (panel == 0)
        return;
    audio_uart_page_43f66c(panel);
    int32_t offset = audio_terminal_slide_offset_6039ce(panel, (uint8_t)dir);
    audio_uart_page_4411e4(panel, offset, 0u);
    g2_lv_anim_t anim;
    audio_uart_lv_anim_init_4503d6(&anim);
    anim.var = panel;
    audio_uart_lv_anim_values_4506ce(&anim, offset, 0);
    anim.duration = 200;
    anim.path_cb = lv_anim_path_ease_out;
    anim.exec_cb = audio_terminal_slide_exec_6039c4;
    (void)audio_uart_lv_anim_start_450408(&anim);
}

/* 2.3.0.24 0x603a5c: slide the parent of object out over 200 ms, then delete it; deletes object
 * directly when it has no parent. */
void audio_terminal_slide_out_603a5c(void *object, uint32_t dir) {
    if (object == 0)
        return;
    void *panel = audio_uart_lv_obj_parent_44dca2(object);
    if (panel == 0) {
        audio_lv_delete_44d7b8(object);
        return;
    }
    audio_uart_page_43f66c(panel);
    int32_t from = audio_uart_lv_style_property_44bdea(panel, 0u, 0x6du); /* translate_y, 0x6030e4 */
    int32_t to = audio_terminal_slide_offset_6039ce(panel, (uint8_t)dir);
    (void)audio_uart_lv_style_unlink_450500(panel, (void *)audio_terminal_slide_exec_6039c4);
    g2_lv_anim_t anim;
    audio_uart_lv_anim_init_4503d6(&anim);
    anim.var = panel;
    audio_uart_lv_anim_values_4506ce(&anim, from, to);
    anim.duration = 200;
    anim.path_cb = lv_anim_path_ease_in;
    anim.exec_cb = audio_terminal_slide_exec_6039c4;
    anim.completed_cb = (void (*)(void *))audio_terminal_slide_deleted_6039e4;
    (void)audio_uart_lv_anim_start_450408(&anim);
}
#endif
