/* Apollo terminal session selector rebuild, stock 0x5ecef6..0x5ed0b0. */
#include <stdint.h>
#include "g2_fw_version.h"

#if G2_FW_AT_LEAST(2, 3, 0, 24)
/* 2.3.0.24 terminal_session_list_rebuild 0x60a79c: the "New Session" row sits in its own 40 px
 * header row; when sessions of several agents are listed (td+0x9530 agent filter) the header
 * shows "[All sessions]" or "[<agent>]" on the right, and in the unfiltered view each row gets
 * " - <agent>" appended (0x60a488, which also flattens CR/LF/TAB and shortens the session name
 * with "..." so the row text stays under 501 px). Rows come from the visible (filtered) records;
 * the view scrolls to the row after the selected one. */
#include "terminal_i18n.h"
extern uint8_t audio_terminal_ui_state_base[0x298]; /* stock 0x2006fa18 */
extern uint8_t audio_td_state[];                     /* stock 0x20108fac */
extern uint32_t audio_terminal_display_queue_handle;
extern const void *audio_uart_ring_primary_head_cell; /* active lv_font_t *, 2.3.0.24 0x20077a54 */
extern uint8_t *audio_td_active_session(void);
extern uint32_t audio_terminal_session_count_5eca48(void);       /* 0x60a140 */
extern uint8_t audio_td_agent_filter_active_60a0dc(void);
extern uint8_t *audio_td_agent_find_60a0b2(uint32_t agent);
extern uint8_t *audio_td_visible_record_60a18c(int32_t index);
extern void audio_terminal_ui_stop_service_a_5eceb2(void);
extern void audio_terminal_session_four_margins_5eca00(void *,uint32_t,uint32_t);
extern void *audio_terminal_session_row_factory_5ecd06(void *,const char *,uint32_t,uint32_t);
extern void audio_terminal_session_row_text_5ecc74(char *,uint32_t,const uint8_t *);
extern uint32_t audio_terminal_session_valid_5eca64(int32_t);
extern int32_t audio_td_current_session_index_signed(void);
extern void audio_terminal_session_apply_5ecb88(int32_t);
extern uint32_t audio_terminal_session_object_5ecb52(int32_t);
extern void *lv_obj_create(void *);
extern void lv_obj_set_size(void *,int32_t,int32_t);
extern void lv_obj_set_pos(void *,int32_t,int32_t);
extern void lv_obj_align(void *,uint32_t,int32_t,int32_t);
extern void lv_obj_add_flag(void *,uint32_t);
extern void lv_obj_remove_flag(void *,uint32_t);
extern uint32_t lv_color_hex(uint32_t);
extern void lv_obj_set_style_bg_color(void *,uint32_t,uint32_t);
extern void lv_obj_set_style_bg_opa(void *,uint32_t,uint32_t);
extern void lv_obj_set_style_border_width(void *,uint32_t,uint32_t);
extern void lv_obj_set_style_radius(void *,uint32_t,uint32_t);
extern void lv_obj_set_style_pad_row(void *,uint32_t,uint32_t);
extern void lv_obj_set_style_max_width(void *,uint32_t,uint32_t);
extern void lv_obj_set_style_text_color(void *,uint32_t,uint32_t);
extern void lv_obj_set_style_text_font(void *,const void *,uint32_t);
extern void lv_obj_set_style_text_align(void *,uint32_t,uint32_t);
extern void lv_obj_set_flex_flow(void *,uint32_t);
extern void lv_obj_set_flex_align(void *,uint32_t,uint32_t,uint32_t);
extern void lv_obj_set_scrollbar_mode(void *,uint32_t);
extern void *lv_label_create(void *);
extern void lv_label_set_text(void *,const char *);
extern void lv_label_set_long_mode(void *,uint32_t);
extern uint32_t lv_obj_get_child_count(const void *);
extern int32_t lv_obj_get_index(const void *);
extern void *lv_obj_get_child(const void *,int32_t);
extern void lv_obj_scroll_to_view(void *,uint32_t);
extern int32_t lv_text_get_width(const char *,uint32_t,const void *,int32_t);
extern int snprintf(char *,unsigned int,const char *,...);
extern unsigned int strlen(const char *);

#define UI_WORD(off) (*(uint32_t *)(void *)(audio_terminal_ui_state_base + (off)))
#define TD_U32(off) (*(const uint32_t *)(const void *)(audio_td_state + (off)))
#define FONT_HEIGHT() (*(const int32_t *)(const void *)((const uint8_t *)audio_uart_ring_primary_head_cell + 12u))

/* 2.3.0.24 0x60a488: "<name>[ - <agent>]" with CR/LF/TAB flattened; when the font is set and the
 * text is 501 px or wider, the name is cut on a UTF-8 boundary and "..." goes before the suffix. */
static void session_row_label_60a488(char *out, uint32_t capacity, const char *name,
                                     const uint8_t *agent) {
    char suffix[72];
    char tail[76];
    if (out == 0 || capacity == 0u)
        return;
    out[0] = 0;
    if (name == 0)
        return;
    suffix[0] = 0;
    if (agent != 0)
        (void)snprintf(suffix, sizeof suffix, " - %.*s",
                       (int)*(const uint16_t *)(const void *)(agent + 4u), (const char *)(agent + 6u));
    (void)snprintf(out, capacity, "%s%s", name, suffix);
    for (uint32_t i = 0u; out[i] != 0; ++i)
        if (out[i] == '\r' || out[i] == '\n' || out[i] == '\t')
            out[i] = ' ';
    if (audio_uart_ring_primary_head_cell == 0)
        return;
    if (lv_text_get_width(out, strlen(out), audio_uart_ring_primary_head_cell, 0) < 501)
        return;
    uint32_t name_len = strlen(name);
    if (name_len >= capacity)
        name_len = capacity - 1u;
    (void)snprintf(tail, sizeof tail, "...%s", out + name_len);
    int32_t tail_width = lv_text_get_width(tail, strlen(tail), audio_uart_ring_primary_head_cell, 0);
    uint32_t cut = 0u;
    while (cut < name_len) {
        uint32_t next = cut + 1u;
        while (next < name_len && ((uint8_t)out[next] & 0xc0u) == 0x80u)
            ++next;
        if (lv_text_get_width(out, next, audio_uart_ring_primary_head_cell, 0) + tail_width >= 501)
            break;
        cut = next;
    }
    (void)snprintf(out + cut, capacity - cut, "%s", tail);
}

void audio_terminal_session_list_rebuild_5ecef6(int32_t requested) {
    int32_t selected = (int16_t)requested;
    char header[96];
    char name[129];
    char label[200];
    (void)audio_td_active_session();
    uint32_t count = audio_terminal_session_count_5eca48();
    uint8_t filtered = audio_td_agent_filter_active_60a0dc();
    const uint8_t *agent = audio_td_agent_find_60a0b2(TD_U32(0x9530u));
    audio_terminal_ui_stop_service_a_5eceb2();

    void *root = lv_obj_create((void *)(uintptr_t)audio_terminal_display_queue_handle);
    UI_WORD(0x238u) = (uint32_t)(uintptr_t)root;
    lv_obj_set_size(root, 576, 288);
    lv_obj_set_pos(root, 0, 0);
    lv_obj_remove_flag(root, 0x10u);
    lv_obj_set_style_bg_color(root, lv_color_hex(0u), 0u);
    lv_obj_set_style_bg_opa(root, 0xffu, 0u);
    lv_obj_set_style_border_width(root, 0u, 0u);
    audio_terminal_session_four_margins_5eca00(root, 0u, 0u);
    lv_obj_set_style_radius(root, 0u, 0u);

    void *list = lv_obj_create(root);
    UI_WORD(0x23cu) = (uint32_t)(uintptr_t)list;
    lv_obj_set_size(list, 576, 200);
    lv_obj_set_pos(list, 0, 0);
    lv_obj_set_style_bg_opa(list, 0u, 0u);
    lv_obj_set_style_border_width(list, 0u, 0u);
    audio_terminal_session_four_margins_5eca00(list, 0u, 0u);
    lv_obj_set_flex_flow(list, 1u);
    lv_obj_set_flex_align(list, 0u, 0u, 0u);
    lv_obj_set_style_pad_row(list, 0u, 0u);
    lv_obj_add_flag(list, 0x10u);
    lv_obj_remove_flag(list, 0x60u);
    lv_obj_set_scrollbar_mode(list, 0u);

    if (filtered == 0u)
        header[0] = 0;
    else if (TD_U32(0x9530u) == 0u)
        (void)snprintf(header, sizeof header, "[%s]", TUI_TEXT(0, "ID_TERMINAL_ALL_SESSIONS"));
    else if (agent != 0)
        (void)snprintf(header, sizeof header, "[%.*s]",
                       (int)*(const uint16_t *)(const void *)(agent + 4u), (const char *)(agent + 6u));
    else
        header[0] = 0;

    void *head = lv_obj_create(list);
    lv_obj_set_size(head, 576, 40);
    lv_obj_remove_flag(head, 0x10u);
    lv_obj_set_style_bg_opa(head, 0u, 0u);
    lv_obj_set_style_border_width(head, 0u, 0u);
    audio_terminal_session_four_margins_5eca00(head, 0u, 0u);
    lv_obj_set_style_radius(head, 0u, 0u);
    UI_WORD(0x240u) = (uint32_t)(uintptr_t)audio_terminal_session_row_factory_5ecd06(
        head, TUI_TEXT(0, "ID_TERMINAL_NEW_SESSION"), 0u, 0u);
    lv_obj_set_pos((void *)(uintptr_t)UI_WORD(0x240u), 0, 0);
    if (filtered != 0u) {
        void *text = lv_label_create(head);
        lv_label_set_text(text, header);
        lv_obj_set_style_max_width(text, 500u, 0u);
        lv_label_set_long_mode(text, 1u);
        lv_obj_set_style_text_color(text, lv_color_hex(0x00333333u), 0u);
        lv_obj_set_style_text_font(text, audio_uart_ring_primary_head_cell, 0u);
        lv_obj_set_style_text_align(text, 3u, 0u);
        lv_obj_align(text, 3u, -12, (40 - FONT_HEIGHT()) / 2);
    }

    for (uint32_t i = 0u; i < count; ++i) {
        const uint8_t *record = audio_td_visible_record_60a18c((int16_t)i);
        if (record == 0)
            continue;
        const uint8_t *owner = 0;
        audio_terminal_session_row_text_5ecc74(name, sizeof name, record);
        if (filtered != 0u && TD_U32(0x9530u) == 0u)
            owner = audio_td_agent_find_60a0b2(*(const uint32_t *)(const void *)(record + 0x88u));
        session_row_label_60a488(label, sizeof label, name, owner);
        UI_WORD(0x244u + i * 4u) = (uint32_t)(uintptr_t)audio_terminal_session_row_factory_5ecd06(
            list, label, 1u, record[0x8cu]);
    }

    if (selected == -2 ||
        (selected != -1 && audio_terminal_session_valid_5eca64(selected) == 0u))
        selected = audio_td_current_session_index_signed();
    audio_terminal_session_apply_5ecb88((int16_t)selected);
    void *row = (void *)(uintptr_t)audio_terminal_session_object_5ecb52((int16_t)selected);
    if (row == 0)
        return;
    uint32_t children = lv_obj_get_child_count(list);
    int32_t index;
    if ((int16_t)selected == -1) {
        index = 0;
        row = head;
    } else {
        index = lv_obj_get_index(row);
    }
    if ((uint32_t)(index + 1) < children)
        row = lv_obj_get_child(list, index + 1);
    lv_obj_scroll_to_view(row, 0u);
}

#else
extern uint8_t audio_terminal_ui_state_base[0x2a0];
extern uint32_t audio_terminal_display_queue_handle;
extern uint8_t *audio_td_active_session(void);
extern uint32_t audio_terminal_session_count_5eca48(void);
extern void audio_terminal_ui_stop_service_a_5eceb2(void);
extern void *audio_uart_page_43de82(void *);
extern void audio_uart_page_43f4c0(void *,uint32_t,uint32_t);
extern void audio_uart_page_43f09a(void *,uint32_t,uint32_t);
extern void audio_uart_page_43dfa4(void *,uint32_t);
extern uint32_t audio_uart_page_44104c(uint32_t);
extern void audio_uart_page_44127e(void *,uint32_t,uint32_t);
extern void audio_uart_page_44129e(void *,uint32_t,uint32_t);
extern void lv_obj_set_style_border_width(void *,uint32_t,uint32_t);
extern void audio_terminal_session_four_margins_5eca00(void *,uint32_t,uint32_t);
extern void lv_obj_set_style_radius(void *,uint32_t,uint32_t);
extern void audio_uart_page_48ba78(void *,uint32_t);
extern void audio_uart_page_48ba92(void *,uint32_t,uint32_t,uint32_t);
extern void audio_uart_page_441246(void *,uint32_t,uint32_t);
extern void audio_uart_page_43ded4(void *,uint32_t);
extern void audio_uart_page_44e368(void *,uint32_t);
extern void *audio_terminal_session_row_factory_5ecd06(void *,const char *,
                                                        uint32_t,uint32_t);
extern void audio_terminal_session_row_text_5ecc74(char *,uint32_t,const uint8_t *);
extern uint32_t audio_terminal_session_valid_5eca64(int32_t);
extern int32_t audio_td_current_session_index_signed(void); /* 0x5ecaac */
extern void audio_terminal_session_apply_5ecb88(int32_t);
extern void audio_terminal_ui_scroll_to_view_44ea2e(void *,uint32_t);

static void store_word(uint32_t offset,uint32_t value) {
    uint8_t *p=audio_terminal_ui_state_base+offset;
    p[0]=(uint8_t)value;p[1]=(uint8_t)(value>>8);
    p[2]=(uint8_t)(value>>16);p[3]=(uint8_t)(value>>24);
}
static uint32_t word(uint32_t offset) {
    const uint8_t *p=audio_terminal_ui_state_base+offset;
    return (uint32_t)p[0]|((uint32_t)p[1]<<8)|
           ((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);
}

void audio_terminal_session_list_rebuild_5ecef6(int32_t requested) {
    int32_t selected=(int16_t)requested;
    uint8_t *active=audio_td_active_session();
    uint32_t count=audio_terminal_session_count_5eca48();
    audio_terminal_ui_stop_service_a_5eceb2();

    void *root=audio_uart_page_43de82(
        (void *)(uintptr_t)audio_terminal_display_queue_handle);
    store_word(0x240u,(uint32_t)(uintptr_t)root);
    audio_uart_page_43f4c0(root,0x240u,0x120u);
    audio_uart_page_43f09a(root,0u,0u);
    audio_uart_page_43dfa4(root,0x10u);
    audio_uart_page_44127e(root,audio_uart_page_44104c(0u),0u);
    audio_uart_page_44129e(root,0xffu,0u);
    lv_obj_set_style_border_width(root,0u,0u);
    audio_terminal_session_four_margins_5eca00(root,0u,0u);
    lv_obj_set_style_radius(root,0u,0u);

    void *list=audio_uart_page_43de82(root);
    store_word(0x244u,(uint32_t)(uintptr_t)list);
    audio_uart_page_43f4c0(list,0x240u,0xc8u);
    audio_uart_page_43f09a(list,0u,0u);
    audio_uart_page_44129e(list,0u,0u);
    lv_obj_set_style_border_width(list,0u,0u);
    audio_terminal_session_four_margins_5eca00(list,0u,0u);
    audio_uart_page_48ba78(list,1u);
    audio_uart_page_48ba92(list,0u,0u,0u);
    audio_uart_page_441246(list,0u,0u);
    audio_uart_page_43ded4(list,0x10u);
    audio_uart_page_43dfa4(list,0x60u);
    audio_uart_page_44e368(list,0u);

    void *row=audio_terminal_session_row_factory_5ecd06(
        list,"New Session",0u,0u);
    store_word(0x248u,(uint32_t)(uintptr_t)row);
    for (uint32_t i=0u;i<count;++i) {
        char label[64];
        uint8_t *record=active+i*0x90u;
        audio_terminal_session_row_text_5ecc74(label,sizeof(label),record+0x9cu);
        row=audio_terminal_session_row_factory_5ecd06(
            list,label,1u,(uint32_t)record[0x122u]);
        store_word(0x24cu+i*4u,(uint32_t)(uintptr_t)row);
    }

    if (selected==-2 ||
        (selected!=-1 && audio_terminal_session_valid_5eca64(selected)==0u))
        selected=audio_td_current_session_index_signed();
    audio_terminal_session_apply_5ecb88((int16_t)selected);
    row=(void *)(uintptr_t)word((uint32_t)((int32_t)0x24c+selected*4));
    audio_terminal_ui_scroll_to_view_44ea2e(row,0u);
}
#endif /* 2.3.0.24 */
