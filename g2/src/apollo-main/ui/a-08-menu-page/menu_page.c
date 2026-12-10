/* Menu page data, event FIFO, BLE configuration and scroll/rubber-band animation callbacks,
 * stock D:\01_workspace\s200_ap510b_iar_git\app\gui\menu\menu_page.c (log tag "menu.page").
 * Native 0x46015a..0x46155a (literal pools 0x46061c, 0x460d5c, 0x460e00, 0x460fac,
 * 0x461028, 0x4611b0, 0x4612f0, 0x461348, 0x46155c). The lock initialiser 0x460178 is in
 * rtos/rtos-glue-gaps/menu_page_mutex.c; menu_inject_event 0x461620, the absolute jump
 * 0x462594, the focus-style refresh 0x462db6 and the page event handler 0x46327e follow
 * this range.
 *
 * Menu_common_data_handler (0x460638) is registry entry 12 of the UI registry (ROM 0x6a4570,
 * system/ui-registry/ui_registry_table.c) with context RAM 0x20002ca8, whose +0x0c word is
 * the page animation time. Source 0 is the phone (BLE protobuf, nanopb descriptor ROM
 * 0x779694), source 4 is the peer/UI two-byte form {0, anim_time} sent by 0x460424. */
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

/* 2.2.9.22: 40 display / configured rows; the phone message still carries 20 (pb 0x7aa790). */
#define MENU_ITEM_MAX        G2_FW_SINCE(2, 2, 9, 22, 40u, 20u)
#define MENU_PB_ITEM_MAX     20u
#define MENU_BUILTIN_COUNT   G2_FW_SINCE(2, 3, 0, 24, 9u, 8u) /* 2.3.0.24 0x45f758: loop bound 9 */
#define MENU_VISIBLE_ITEMS   5
#define MENU_ANIM_TIME_RESUME 250u
#define MENU_RUBBER_BAND_PX  30
#define MENU_PAGE_ID         3u    /* page id passed to 0x45f840 and to the sync channel */
#define CUSTOM_TEXT_RES      0xffeu
#define CUSTOM_APP_TYPE      1u
#define MENU_CTX_SEND_DATA   3u    /* which_Msg_Ctx sendData_tag */
#define MENU_CTX_RESPONSE    4u
#define MENU_SRC_BLE         0
#define MENU_SRC_UI          4

/* Menu page item (displayed table RAM 0x2006a8fc, external table RAM 0x2006ad0c,
 * built-in table ROM 0x6c2198); same layout as service_kvdb_module_configure.c. */
typedef struct {
    const void *icon;      /* +0x00 lv_image_dsc_t */
    char text[32];         /* +0x04 i18n key or custom name */
    uint32_t text_res;     /* +0x24 0xffe for custom apps */
    uint8_t app_type;      /* +0x28 */
    uint8_t reserved[3];
    int32_t icon_num;      /* +0x2c */
    int32_t app_id;        /* +0x30 */
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    /* 2.2.9.22 (menu_fill_items_from_nodes 0x46347c): rows built from a custom node keep it. */
    uint32_t node_word16;  /* +0x34 node +16 */
    uint32_t node_word20;  /* +0x38 node +20 */
    const void *children;  /* +0x3c node +8 */
    uint8_t child_count;   /* +0x40 node +12 */
    uint8_t reserved_41[3];
    const void *node;      /* +0x44 */
#endif
} g2_menu_page_item_t;
_Static_assert(sizeof(g2_menu_page_item_t) == G2_FW_SINCE(2, 2, 9, 22, 0x48, 0x34), "menu page item");

/* Decoded phone item (nanopb), 44 bytes like the kvMenuConfigureValue record item. */
typedef struct {
    uint32_t app_type;     /* +0x00 0 = built-in */
    int32_t icon_num;      /* +0x04 */
    char text_name[32];    /* +0x08 */
    int32_t app_id;        /* +0x28 */
} g2_menu_pb_item_t;
_Static_assert(sizeof(g2_menu_pb_item_t) == 44, "menu pb item");

/* Menu protobuf message (decode target RAM 0x2037a9a0, response RAM 0x2037ad1c; 0x37c bytes). */
typedef struct {
    uint8_t cmd;              /* +0x00 0 = configure */
    uint8_t magic_random;     /* +0x01 echoed in the response */
    uint16_t which_msg_ctx;   /* +0x02 3 = sendData, 4 = response */
    union {
        struct {
            uint32_t item_total_num;              /* +0x04 */
            uint16_t item_count;                  /* +0x08 */
            uint8_t pad_0a[2];
            g2_menu_pb_item_t items[MENU_PB_ITEM_MAX]; /* +0x0c */
        } send_data;
        uint32_t response_status;                 /* +0x04 0 ok, 1 failed */
    } ctx;
} g2_menu_pb_msg_t;
_Static_assert(sizeof(g2_menu_pb_msg_t) == 0x37c, "menu pb message");
_Static_assert(offsetof(g2_menu_pb_msg_t, ctx.send_data.items) == 0x0c, "items at +0x0c");

/* Event FIFO (RAM 0x2006ffd8): 256-byte ring with byte indices. */
typedef struct {
    uint8_t data[256];     /* +0x000 */
    uint16_t head;         /* +0x100 write index */
    uint16_t tail;         /* +0x102 read index */
    uint16_t count;        /* +0x104 */
} g2_menu_event_fifo_t;
_Static_assert(offsetof(g2_menu_event_fifo_t, count) == 0x104, "fifo count at +0x104");

/* UI registry context of the menu page (RAM 0x20002ca8). */
typedef struct {
    uint8_t reserved_00[0x0c];
    uint32_t anim_time;    /* +0x0c */
} g2_menu_registry_context_t;

/* Registered page-stack entry returned by 0x45f840. */
typedef struct {
    uint8_t reserved_00[0x0c];
    uint32_t anim_time;    /* +0x0c */
} g2_page_entry_t;

/* LVGL 9.3 lv_anim_t as laid out on the stack by this unit (0x60 bytes). */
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
    uint32_t reverse_delay;                     /* +0x38 */
    uint32_t reverse_duration;                  /* +0x3c */
    uint8_t reserved_40[0x20];
} g2_lv_anim_t;
_Static_assert(sizeof(g2_lv_anim_t) == 0x60, "lv_anim_t frame");

/* nanopb pb_istream_t / pb_ostream_t */
typedef struct {
    void *callback;
    void *state;
    uint32_t bytes_left;
    const char *errmsg;    /* +0x0c */
} g2_pb_istream_t;
typedef struct {
    void *callback;
    void *state;
    uint32_t max_size;
    uint32_t bytes_written; /* +0x0c */
    const char *errmsg;
} g2_pb_ostream_t;

/* RAM / ROM */
extern void *g2_menu_page_mutex;                                  /* RAM 0x200746e4 */
extern int32_t g2_menu_configure_dirty;                           /* RAM 0x200746e8, saved by 0x460580 */
extern void *g2_menu_focus_anim_obj;                              /* RAM 0x200746ec */
extern void *g2_menu_list_obj;                                    /* RAM 0x200746f4 scrolled list */
extern void *g2_menu_content_container;                           /* RAM 0x200746f8 */
extern int32_t g2_menu_use_ext_items;                             /* RAM 0x200746fc */
extern int32_t g2_menu_ext_item_count;                            /* RAM 0x20074700 */
extern int32_t g2_menu_item_count;                                /* RAM 0x20074704 */
extern int32_t g2_menu_current_index;                             /* RAM 0x20074708 */
extern int32_t g2_menu_scroll_offset;                             /* RAM 0x2007470c, in items */
extern volatile uint8_t g2_menu_anim_in_progress;                 /* RAM 0x20074fe4 */
extern g2_menu_page_item_t g2_menu_display_items[MENU_ITEM_MAX];  /* RAM 0x2006a8fc */
extern g2_menu_page_item_t g2_menu_page_items[MENU_ITEM_MAX];     /* RAM 0x2006ad0c */
extern g2_menu_event_fifo_t g2_menu_event_fifo;                   /* RAM 0x2006ffd8 */
extern g2_menu_pb_msg_t g2_menu_decode_msg;                       /* RAM 0x2037a9a0 */
extern g2_menu_pb_msg_t g2_menu_response_msg;                     /* RAM 0x2037ad1c */
extern uint8_t g2_menu_encode_buffer[0x432];                      /* RAM 0x20378540 */
extern g2_menu_registry_context_t audio_uart_registry_context_20002ca8; /* RAM 0x20002ca8 */
extern uint32_t audio_uart_display_audio_handle;                  /* RAM 0x200744d0 page manager */
extern uint32_t g2_audio_log_event_handle;                        /* RAM 0x20074570 osEventFlagsId_t */
extern const int32_t g2_menu_item_height;                         /* ROM 0x78f2c8 = 50 */
extern const g2_menu_page_item_t g2_menu_builtin_apps[MENU_BUILTIN_COUNT]; /* ROM 0x6c2198 */
extern const uint8_t g2_menu_custom_app_icon[];                   /* ROM 0x76b7bc */
extern const uint8_t g2_menu_pb_msgdesc[];                        /* ROM 0x779694 nanopb descriptor */

/* Callees */
extern uint32_t audio_log_flags(void);                            /* 0x43d0ce */
extern void audio_log_extended(uint8_t, const char *, const char *, const char *, uint32_t,
                               const char *, ...);                /* 0x43d574 */
extern uint32_t compress_log_output(uint32_t, const char *, const char *, ...); /* 0x43ce9e */
extern void audio_uart_buffer_zero(void *dst, uint32_t len, uint32_t value); /* memset 0x43c0e4 */
extern void *audio_queue_copy_bytes(void *dst, const void *src, uint32_t len); /* memcpy 0x439be4 */
extern void *audio_uart_display_area_copy_439c04(void *dst, const void *src, uint32_t len); /* 0x439c04 */
extern uint32_t g2_log_module_length(const char *text);           /* strlen 0x44a43c */
extern int32_t osMutexAcquire(void *mutex, uint32_t timeout);     /* 0x4497b6 */
extern int32_t osMutexRelease(void *mutex);                       /* 0x44981c */
extern uint32_t osEventFlagsSet(void *ef_id, uint32_t flags);     /* 0x4495e4 */
extern void menu_page_mutex_init_460178(void);
extern uint32_t audio_uart_page_460084(const char *key);          /* i18n index of key */
extern const char *audio_uart_page_45fffe(const char *key, uint32_t index); /* localized text */
extern void *audio_uart_display_audio_find_45f840(void *state, uint32_t id);
extern void audio_uart_pb_stream_init(g2_pb_istream_t *out, const void *buf, uint32_t len); /* pb_istream_from_buffer 0x48f49c */
extern uint32_t audio_uart_pb_decode(void *stream, const void *fields, void *dst); /* pb_decode 0x490120 */
extern void audio_pb_ostream_from_buffer(g2_pb_ostream_t *out, void *buf, uint32_t size); /* 0x4905f4 */
extern uint32_t audio_pb_encode(void *stream, const void *fields, const void *src); /* pb_encode 0x490c32 */
extern uint32_t Thread_MsgPbTxByBle(uint8_t type, uint8_t command, const void *payload, uint16_t length); /* 0x475b14 */
extern int32_t SVC_KvdbWriteMenuConfigureValue(void);             /* 0x49292e */
extern uint32_t audio_sync_send_to_both_ext_464f76(uint32_t app, const void *bytes, uint32_t length,
                                                   uint32_t id, uint32_t event);
extern uint8_t audio_uart_device_role_get(void);                  /* 0x45a568 */
extern void audio_system_alert_close_464c36(uint32_t application_id, uint32_t payload,
                                            uint32_t length, uint32_t context);
extern void lv_obj_set_style_transform_scale_x_4411f2(void *obj, int32_t value, uint32_t selector);
extern void lv_obj_set_style_transform_scale_y_441200(void *obj, int32_t value, uint32_t selector);
extern void audio_uart_lv_anim_init_4503d6(void *anim);
extern void audio_uart_lv_anim_values_4506ce(void *anim, int32_t start, int32_t end);
extern void *audio_uart_lv_anim_start_450408(void *anim);
extern int32_t lv_anim_path_linear(void *anim); /* lv_anim_path_linear */
extern int32_t lv_anim_path_ease_out(void *anim);        /* lv_anim_path_ease_out */
extern int32_t lv_anim_path_ease_in_out(void *anim);        /* lv_anim_path_ease_in_out */
extern int32_t audio_uart_lv_obj_y_43fce0(void *obj);             /* lv_obj_get_y */
extern void audio_uart_page_43f142(void *obj, int32_t y);         /* lv_obj_set_y */
extern int32_t audio_uart_lv_obj_y_44e498(void *obj);             /* lv_obj_get_scroll_y */
extern int32_t audio_uart_lv_scroll_top_44e4aa(void *obj);        /* lv_obj_get_scroll_top */
extern void audio_uart_lv_scroll_to_y_44ea04(void *obj, int32_t y, uint32_t animated);
extern void menu_inject_event_461620(uint32_t event);             /* 0 up, 1 down, 2 select */
extern void menu_inject_event_absolute_462594(uint8_t index);
extern void menu_update_item_styles_462db6(void);
extern void menu_item_styles_hook_462db4(void);                   /* empty body in stock */

/* Strings */
static const char menu_module[] = "menu.page"; /* ROM 0x78b5b8 */
static const char menu_source[] =
    G2_STOCK_ROOT "\\app\\gui\\menu\\menu_page.c"; /* ROM 0x70ca64 */
static const char fn_lock[] = "menu_lock_data";                         /* ROM 0x787a80 */
static const char fn_unlock[] = "menu_unlock_data";                     /* ROM 0x781250 */
static const char fn_resume[] = "resume_menu_anim_time";                /* ROM 0x7796ac */
static const char fn_response[] = "menu_response_info_cmd";             /* ROM 0x7796c4 */
static const char fn_save[] = "MenuConfigureValueSaveToFlash";          /* ROM 0x762250 */
static const char fn_handler[] = "Menu_common_data_handler";            /* ROM 0x76e034 */
static const char fn_calc[] = "calculate_scroll_position_for_item";     /* ROM 0x756a08 */
static const char fn_scroll_done[] = "scroll_anim_complete_cb";         /* ROM 0x7796dc */
static const char fn_rubber_done[] = "rubber_band_anim_complete_cb";    /* ROM 0x7622b0 */
static const char fn_focus_done[] = "focus_change_anim_ready_cb";       /* ROM 0x76e06c */
static const char fn_rubber[] = "trigger_rubber_band_effect";           /* ROM 0x76e088 */
static const char str_none[] = "(none)";                                /* ROM 0x78dcbc */

/* Each message goes to the extended log (plain string) and the compressed log
 * ("[menu.page]" copy). ROM comments give plain / compact addresses. */
#define MENU_LOG(fn, level, line, mask, fmt, ...) do { \
    if ((audio_log_flags() & 2u) != 0u) \
        audio_log_extended((level), menu_module, menu_source, (fn), (line), fmt, ##__VA_ARGS__); \
    if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u) \
        (void)compress_log_output((mask), "[menu.page]" fmt, "[menu.page]" fmt, ##__VA_ARGS__); \
} while (0)

#define ITEM_TEXT(item) \
    (audio_uart_page_45fffe((item)->text, audio_uart_page_460084((item)->text)))

/* LVGL lv_obj_set_style_transform_scale (static inline, emitted out of line here). */
void menu_obj_set_style_transform_scale_46015a(void *obj, int32_t value, uint32_t selector)
{
    lv_obj_set_style_transform_scale_x_4411f2(obj, value, selector);
    lv_obj_set_style_transform_scale_y_441200(obj, value, selector);
}

/* menu_lock_data */
void menu_page_mutex_lock_46018e(void)
{
    if (g2_menu_page_mutex == NULL) {
        /* "menu_lock_data: mutex is NULL" ROM 0x762210 / 0x73ff20 */
        MENU_LOG(fn_lock, 1u, G2_FW_SINCE(2, 3, 2, 14, 82u, G2_FW_SINCE(2, 2, 10, 10, 79u, G2_FW_SINCE(2, 2, 9, 22, 0x50u, 0x4du))), 0x04000000u, "menu_lock_data: mutex is NULL");
        return;
    }
    (void)osMutexAcquire(g2_menu_page_mutex, 0xffffffffu);
}

/* menu_unlock_data */
void menu_page_mutex_unlock_4601ea(void)
{
    if (g2_menu_page_mutex == NULL) {
        /* ROM 0x762230 / 0x73ff4c */
        MENU_LOG(fn_unlock, 1u, G2_FW_SINCE(2, 3, 2, 14, 91u, G2_FW_SINCE(2, 2, 10, 10, 88u, G2_FW_SINCE(2, 2, 9, 22, 0x59u, 0x56u))), 0x04000000u, "menu_unlock_data: mutex is NULL");
        return;
    }
    (void)osMutexRelease(g2_menu_page_mutex);
}

/* Append len bytes: -3 bad argument, -1 not enough room (nothing written), 0 ok. */
int32_t menu_event_fifo_push_460242(const uint8_t *data, uint16_t len)
{
    g2_menu_event_fifo_t *fifo = &g2_menu_event_fifo;
    if (data == NULL || len == 0u)
        return -3;
    if ((uint16_t)(256u - fifo->count) < len)
        return -1;
    for (uint16_t i = 0u; i < len; i++) {
        fifo->data[fifo->head] = data[i];
        fifo->head = (uint16_t)((fifo->head + 1) % 256);
        fifo->count++;
    }
    return 0;
}

bool menu_event_fifo_is_empty_4602b6(void)
{
    return g2_menu_event_fifo.count == 0u;
}

/* Remove up to len bytes: -3 bad argument, 0 when empty, otherwise bytes copied. */
int32_t menu_event_fifo_pop_4602ca(uint8_t *out, uint16_t len)
{
    g2_menu_event_fifo_t *fifo = &g2_menu_event_fifo;
    if (out == NULL || len == 0u)
        return -3;
    if (fifo->count == 0u)
        return 0;
    if (len >= fifo->count)
        len = fifo->count;
    for (uint16_t i = 0u; i < len; i++) {
        out[i] = fifo->data[fifo->tail];
        fifo->tail = (uint16_t)((fifo->tail + 1) % 256);
        fifo->count--;
    }
    return len;
}

void menu_event_fifo_reset_460344(void)
{
    g2_menu_event_fifo_t *fifo = &g2_menu_event_fifo;
    fifo->head = 0u;
    fifo->tail = 0u;
    fifo->count = 0u;
    audio_uart_buffer_zero(fifo, sizeof(fifo->data), 0u);
}

void menu_set_anim_time_46036a(uint8_t anim_time)
{
    audio_uart_registry_context_20002ca8.anim_time = anim_time;
}

/* Restore the 250 ms page animation in the registry and in the registered menu page. */
/* 2.3.0.24 0x45f698: same code, lines 939/947. */
void resume_menu_anim_time_460374(void)
{
    /* ROM 0x76e018 / 0x74b234 */
    MENU_LOG(fn_resume, 3u, G2_FW_SINCE(2, 3, 2, 14, 954u, G2_FW_SINCE(2, 3, 0, 24, 939u, G2_FW_SINCE(2, 2, 10, 10, 938u, G2_FW_SINCE(2, 2, 9, 22, 0x3abu, 0x117u)))), 0x0c400000u, "resume menu anim time to %d", MENU_ANIM_TIME_RESUME);
    audio_uart_registry_context_20002ca8.anim_time = MENU_ANIM_TIME_RESUME;
    if (audio_uart_display_audio_handle != 0u) {
        g2_page_entry_t *entry = (g2_page_entry_t *)audio_uart_display_audio_find_45f840(
            (void *)(uintptr_t)audio_uart_display_audio_handle, MENU_PAGE_ID);
        if (entry != NULL) {
            entry->anim_time = MENU_ANIM_TIME_RESUME;
            /* ROM 0x74b25c / 0x72ab14 */
            MENU_LOG(fn_resume, 4u, G2_FW_SINCE(2, 3, 2, 14, 962u, G2_FW_SINCE(2, 3, 0, 24, 947u, G2_FW_SINCE(2, 2, 10, 10, 946u, G2_FW_SINCE(2, 2, 9, 22, 0x3b3u, 0x11fu)))), 0x10000000u, "update registered page anim_time to 250");
        }
    }
}

/* Send {0, anim_time} to the peer menu handler (source 4 of 0x460638). Caller 0x45c8ba. */
void menu_anim_time_sync_send_460424(uint8_t anim_time)
{
    uint8_t frame[2];
    audio_uart_buffer_zero(frame, sizeof frame, 0u);
    frame[0] = 0u;
    frame[1] = anim_time;
    (void)audio_sync_send_to_both_ext_464f76(MENU_PAGE_ID, frame, sizeof frame, 0u, 4u);
}

/* Fill icon/text/text_res/app_type of a built-in app; 0 found, -1 unknown id. The text
 * copy is strlen bytes without the terminator (callers clear the table first). */
/* 2.3.0.24 0x45f758: same code over nine rows (ROM 0x6cbb64). */
int32_t menu_builtin_app_info_get_460450(int32_t app_id, const void **icon, char *text,
                                         uint32_t *text_res, uint8_t *app_type)
{
    for (uint32_t i = 0u; i < MENU_BUILTIN_COUNT; i++) {
        const g2_menu_page_item_t *app = &g2_menu_builtin_apps[i];
        if (app->app_id != app_id)
            continue;
        *icon = app->icon;
        (void)audio_queue_copy_bytes(text, app->text, g2_log_module_length(app->text));
        *text_res = app->text_res;
        *app_type = app->app_type;
        return 0;
    }
    return -1;
}

/* Encode the response {cmd 1, magicRandom, which 4, status} and send it as PB type 1 / cmd 3. */
/* 2.2.9.22 menu_response_info_cmd 0x463bfc: same body, encode-fail line 987. */
/* 2.3.0.24 0x45f7f0: same body, encode-fail line 987. */
uint32_t menu_response_info_cmd_4604c2(uint8_t magic_random, uint8_t status)
{
    g2_menu_pb_msg_t *msg = &g2_menu_response_msg;
    g2_pb_ostream_t tmp;
    g2_pb_ostream_t stream;

    audio_uart_buffer_zero(msg, sizeof *msg, 0u);
    audio_uart_buffer_zero(g2_menu_encode_buffer, sizeof g2_menu_encode_buffer, 0u);
    msg->cmd = 1u;
    msg->magic_random = magic_random;
    msg->which_msg_ctx = MENU_CTX_RESPONSE;
    msg->ctx.response_status = status;
    audio_pb_ostream_from_buffer(&tmp, g2_menu_encode_buffer, sizeof g2_menu_encode_buffer);
    (void)audio_uart_display_area_copy_439c04(&stream, &tmp, sizeof stream);
    if (audio_pb_encode(&stream, g2_menu_pb_msgdesc, msg) == 0u) {
        /* ROM 0x73ff78 / 0x720360 */
        MENU_LOG(fn_response, 1u, G2_FW_SINCE(2, 3, 2, 14, 1002u, G2_FW_SINCE(2, 3, 0, 24, 987u, G2_FW_SINCE(2, 2, 10, 10, 986u, G2_FW_SINCE(2, 2, 9, 22, 0x3dbu, 0x147u)))), 0x04000000u, "menu page response info cmd encode failed");
        return 0u;
    }
    return Thread_MsgPbTxByBle(1u, 3u, g2_menu_encode_buffer, (uint16_t)stream.bytes_written);
}

/* Persist the phone-supplied menu once it changed (caller 0x448f2e). */
/* 2.3.0.24 0x45f8c4: same code, lines 1005/1008. */
void menu_configure_value_save_to_flash_460580(void)
{
    if (g2_menu_configure_dirty != 1)
        return;
    /* ROM 0x762270 / 0x73ffa4 */
    MENU_LOG(fn_save, 3u, G2_FW_SINCE(2, 3, 2, 14, 1020u, G2_FW_SINCE(2, 3, 0, 24, 1005u, G2_FW_SINCE(2, 2, 10, 10, 1004u, G2_FW_SINCE(2, 2, 9, 22, 0x3edu, 0x158u)))), 0x0c000000u, "MenuConfigureValueSaveToFlash");
    if (SVC_KvdbWriteMenuConfigureValue() != 0) {
        /* ROM 0x74b284 / 0x735594 */
        MENU_LOG(fn_save, 1u, G2_FW_SINCE(2, 3, 2, 14, 1023u, G2_FW_SINCE(2, 3, 0, 24, 1008u, G2_FW_SINCE(2, 2, 10, 10, 1007u, G2_FW_SINCE(2, 2, 9, 22, 0x3f0u, 0x15bu)))), 0x04000000u, "MenuConfigureValueSaveToFlash failed");
    }
    g2_menu_configure_dirty = 0;
}

/* Menu_common_data_handler: returns 0, or 0xffffffff (-1) when a phone request is rejected. */
/* 2.2.9.22 0x463e04: log lines +672/+678, item_count == 0 reject, 40 x 0x48 rows (stage M3c). */
/* 2.2.10.10 0x464184: same code as 2.2.9.22 0x463e04, lines 1057/1060 only. */
/* 2.3.0.24 0x45f9f4: lines moved; the item loop skips builtin apps that are not
 * registered instead of rejecting the request, counts only kept rows and rejects an empty result. */
uint32_t audio_uart_registry_callback_460638(int32_t source, const uint8_t *data, uint32_t len)
{
    /* ROM 0x762290 / 0x74b2ac */
    MENU_LOG(fn_handler, 4u, G2_FW_SINCE(2, 3, 2, 14, 1073u, G2_FW_SINCE(2, 3, 0, 24, 1058u, G2_FW_SINCE(2, 2, 10, 10, 1057u, G2_FW_SINCE(2, 2, 9, 22, 0x422u, 0x182u)))), 0x10400000u, "menu page recv data len = %d", len);
    menu_page_mutex_init_460178();

    if (source == MENU_SRC_UI) {
        /* ROM 0x74b2d4 / 0x72ab48 */
        MENU_LOG(fn_handler, 4u, G2_FW_SINCE(2, 3, 2, 14, 1076u, G2_FW_SINCE(2, 3, 0, 24, 1061u, G2_FW_SINCE(2, 2, 10, 10, 1060u, G2_FW_SINCE(2, 2, 9, 22, 0x425u, 0x185u)))), 0x10400000u, "menu page recv data from UI, len = %d", len);
        if (len == 2u) {
            uint8_t anim_time = data[1];
            if (data[0] == 0u) {
                /* ROM 0x76e050 / 0x75699c */
                MENU_LOG(fn_handler, 4u, G2_FW_SINCE(2, 3, 2, 14, 1082u, G2_FW_SINCE(2, 3, 0, 24, 1067u, G2_FW_SINCE(2, 2, 10, 10, 1066u, G2_FW_SINCE(2, 2, 9, 22, 0x42bu, 0x18bu)))), 0x10400000u, "set menu anim time to %d", anim_time);
                menu_set_anim_time_46036a(anim_time);
            }
        }
        return 0u;
    }
    if (source != MENU_SRC_BLE)
        return 0u;

    /* ROM 0x74b2fc / 0x72ab7c */
    MENU_LOG(fn_handler, 4u, G2_FW_SINCE(2, 3, 2, 14, 1090u, G2_FW_SINCE(2, 3, 0, 24, 1075u, G2_FW_SINCE(2, 2, 10, 10, 1074u, G2_FW_SINCE(2, 2, 9, 22, 0x433u, 0x193u)))), 0x10400000u, "menu page recv data from BLE, len = %d", len);
    g2_menu_pb_msg_t *msg = &g2_menu_decode_msg;
    g2_pb_istream_t tmp;
    g2_pb_istream_t stream;
    audio_uart_buffer_zero(msg, sizeof *msg, 0u);
    audio_uart_pb_stream_init(&tmp, data, len);
    (void)audio_uart_display_area_copy_439c04(&stream, &tmp, sizeof stream);
    if ((uint8_t)audio_uart_pb_decode(&stream, g2_menu_pb_msgdesc, msg) == 0u) {
        /* ROM 0x7569c0 / 0x73ffd0 */
        MENU_LOG(fn_handler, 1u, G2_FW_SINCE(2, 3, 2, 14, 1095u, G2_FW_SINCE(2, 3, 0, 24, 1080u, G2_FW_SINCE(2, 2, 10, 10, 1079u, G2_FW_SINCE(2, 2, 9, 22, 0x438u, 0x198u)))), 0x04400000u, "menu protobuf decode failed: %s\n",
                 stream.errmsg != NULL ? stream.errmsg : str_none);
        return 0xffffffffu;
    }

    uint8_t cmd = msg->cmd;
    uint8_t magic = msg->magic_random;
    uint16_t which = msg->which_msg_ctx;
    /* ROM 0x6ee418 / 0x6e4220 */
    MENU_LOG(fn_handler, 4u, G2_FW_SINCE(2, 3, 2, 14, 1101u, G2_FW_SINCE(2, 3, 0, 24, 1086u, G2_FW_SINCE(2, 2, 10, 10, 1085u, G2_FW_SINCE(2, 2, 9, 22, 0x43eu, 0x19eu)))), 0x10c00000u,
             "menu page recv data from BLE, cmd = %d, magicRandom = %d, which_Msg_Ctx = %d",
             cmd, magic, which);
    if (cmd != 0u) {
        /* ROM 0x7355f4 / 0x7163a8 */
        MENU_LOG(fn_handler, 1u, G2_FW_SINCE(2, 3, 2, 14, 1164u, G2_FW_SINCE(2, 3, 0, 24, 1149u, G2_FW_SINCE(2, 2, 10, 10, 1140u, G2_FW_SINCE(2, 2, 9, 22, 0x475u, 0x1cfu)))), 0x04400000u, "menu page recv data from BLE, unknown cmd = %d", cmd);
        return 0u;
    }
    if (which != MENU_CTX_SEND_DATA) {
        (void)menu_response_info_cmd_4604c2(magic, 1u);
        /* ROM 0x6e8a88 / 0x6ddc54 */
        MENU_LOG(fn_handler, 1u, G2_FW_SINCE(2, 3, 2, 14, 1158u, G2_FW_SINCE(2, 3, 0, 24, 1143u, G2_FW_SINCE(2, 2, 10, 10, 1134u, G2_FW_SINCE(2, 2, 9, 22, 0x46fu, 0x1c9u)))), 0x04400000u,
                 "menu page recv data from BLE, which_Msg_Ctx is not sendData_tag, which_Msg_Ctx = %d",
                 which);
        return 0xffffffffu;
    }

    if (msg->ctx.send_data.item_count != msg->ctx.send_data.item_total_num) {
        /* ROM 0x6db100 / 0x6d7a44 */
        MENU_LOG(fn_handler, 1u, G2_FW_SINCE(2, 3, 2, 14, 1109u, G2_FW_SINCE(2, 3, 0, 24, 1094u, G2_FW_SINCE(2, 2, 10, 10, 1093u, G2_FW_SINCE(2, 2, 9, 22, 0x446u, 0x1a6u)))), 0x04800000u,
                 "menu page recv data from BLE, item_count != item_total_num, item_count = %d, item_total_num = %d",
                 msg->ctx.send_data.item_count, msg->ctx.send_data.item_total_num);
        (void)menu_response_info_cmd_4604c2(magic, 1u);
        return 0xffffffffu;
    }
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    if (msg->ctx.send_data.item_count == 0u) {
        /* 2.2.9.22 0x4640ec: ROM 'menu page recv data from BLE, item_count == 0, reject' */
        MENU_LOG(fn_handler, 1u, G2_FW_SINCE(2, 3, 2, 14, 1115u, G2_FW_SINCE(2, 3, 0, 24, 1100u, G2_FW_SINCE(2, 2, 10, 10, 1099u, 1100u))), 0x04000000u, "menu page recv data from BLE, item_count == 0, reject");
        (void)menu_response_info_cmd_4604c2(magic, 1u);
        return 0xffffffffu;
    }
#endif

    menu_page_mutex_lock_46018e();
    audio_uart_buffer_zero(g2_menu_page_items, sizeof g2_menu_page_items, 0u);
#if G2_FW_AT_LEAST(2, 3, 0, 24)
    int32_t kept = 0;
    for (int32_t i = 0; i < (int32_t)msg->ctx.send_data.item_count; i++) {
        const g2_menu_pb_item_t *src = &msg->ctx.send_data.items[i];
        g2_menu_page_item_t *dst = &g2_menu_page_items[kept];
        if (src->app_type != 0u) {
            dst->app_id = src->app_id;
            dst->text_res = CUSTOM_TEXT_RES;
            dst->app_type = CUSTOM_APP_TYPE;
            dst->icon = g2_menu_custom_app_icon;
            (void)audio_queue_copy_bytes(dst->text, src->text_name, g2_log_module_length(src->text_name));
        } else if (menu_builtin_app_info_get_460450(src->app_id, &dst->icon, dst->text,
                                                    &dst->text_res, &dst->app_type) != 0) {
            MENU_LOG(fn_handler, 2u, G2_FW_SINCE(2, 3, 2, 14, 1128u, 1113u), 0x08400000u,
                     "menu page recv data from BLE, builtin app not registered, skip app_id = %d", src->app_id);
            continue;
        } else {
            MENU_LOG(fn_handler, 4u, G2_FW_SINCE(2, 3, 2, 14, 1131u, 1116u), 0x10400000u, "builtin app registered, app_id = %d", src->app_id);
            dst->app_id = src->app_id;
        }
        MENU_LOG(fn_handler, 3u, G2_FW_SINCE(2, 3, 2, 14, 1140u, 1125u), 0x0cc00000u, "text = %s,app_id = %d,app_type = %d",
                 ITEM_TEXT(dst), dst->app_id, dst->app_type);
        kept++;
    }
    if (kept == 0) {
        MENU_LOG(fn_handler, 1u, G2_FW_SINCE(2, 3, 2, 14, 1145u, 1130u), 0x04000000u,
                 "menu page recv data from BLE, no valid item after filtering, reject");
        menu_page_mutex_unlock_4601ea();
        (void)menu_response_info_cmd_4604c2(magic, 1u);
        return 0xffffffffu;
    }
    g2_menu_use_ext_items = 1;
    g2_menu_ext_item_count = kept;
#else
    for (int32_t i = 0; i < (int32_t)msg->ctx.send_data.item_count; i++) {
        const g2_menu_pb_item_t *src = &msg->ctx.send_data.items[i];
        g2_menu_page_item_t *dst = &g2_menu_page_items[i];
        /* ROM 0x7569e4 / 0x7355c4 (lines 0x1ad, 0x1b7, 0x1be) */
        MENU_LOG(fn_handler, 3u, G2_FW_SINCE(2, 2, 10, 10, 1106u, G2_FW_SINCE(2, 2, 9, 22, 0x453u, 0x1adu)), 0x0cc00000u, "text = %s,app_id = %d,app_type = %d",
                 ITEM_TEXT(dst), dst->app_id, dst->app_type);
        if (src->app_type == 0u) {
            if (menu_builtin_app_info_get_460450(src->app_id, &dst->icon, dst->text,
                                                 &dst->text_res, &dst->app_type) != 0) {
                /* ROM 0x6fb4a4 / 0x6e8a34 */
                MENU_LOG(fn_handler, 1u, G2_FW_SINCE(2, 2, 10, 10, 1110u, G2_FW_SINCE(2, 2, 9, 22, 0x457u, 0x1b1u)), 0x04400000u,
                         "menu page recv data from BLE, get builtin app info failed, app_id = %d",
                         src->app_id);
                (void)menu_response_info_cmd_4604c2(magic, 1u);
                menu_page_mutex_unlock_4601ea();
                return 0xffffffffu;
            }
            dst->app_id = src->app_id;
            MENU_LOG(fn_handler, 3u, G2_FW_SINCE(2, 2, 10, 10, 1116u, G2_FW_SINCE(2, 2, 9, 22, 0x45du, 0x1b7u)), 0x0cc00000u, "text = %s,app_id = %d,app_type = %d",
                     ITEM_TEXT(dst), dst->app_id, dst->app_type);
        } else {
            dst->app_id = src->app_id;
            dst->text_res = CUSTOM_TEXT_RES;
            dst->app_type = CUSTOM_APP_TYPE;
            dst->icon = g2_menu_custom_app_icon;
            (void)audio_queue_copy_bytes(dst->text, src->text_name, g2_log_module_length(src->text_name));
            MENU_LOG(fn_handler, 3u, G2_FW_SINCE(2, 2, 10, 10, 1123u, G2_FW_SINCE(2, 2, 9, 22, 0x464u, 0x1beu)), 0x0cc00000u, "text = %s,app_id = %d,app_type = %d",
                     ITEM_TEXT(dst), dst->app_id, dst->app_type);
        }
    }
    g2_menu_use_ext_items = 1;
    g2_menu_ext_item_count = msg->ctx.send_data.item_count;
#endif
    g2_menu_configure_dirty = 1;
    (void)osEventFlagsSet((void *)(uintptr_t)g2_audio_log_event_handle, 4u);
    menu_page_mutex_unlock_4601ea();
    (void)menu_response_info_cmd_4604c2(magic, 0u);
    return 0u;
}

/* Scroll position (px) that brings item_index into view, clamped to [0, max_scroll];
 * max_scroll = item_height * (item_count - 5 visible). Only the log uses item_index. */
int32_t menu_calculate_scroll_position_for_item_460d6c(int32_t item_index)
{
    int32_t target = g2_menu_item_height * g2_menu_scroll_offset;
    int32_t max_scroll = g2_menu_item_height * (g2_menu_item_count - MENU_VISIBLE_ITEMS);
    if (max_scroll < 0)
        max_scroll = 0;
    if (max_scroll < target)
        target = max_scroll;
    if (target < 0)
        target = 0;
    /* ROM 0x6e8adc / 0x6ddcb4 */
    MENU_LOG(fn_calc, 4u, G2_FW_SINCE(2, 3, 2, 14, 1206u, G2_FW_SINCE(2, 3, 0, 24, 1191u, G2_FW_SINCE(2, 2, 10, 10, 1182u, G2_FW_SINCE(2, 2, 9, 22, 0x49fu, 0x1f9u)))), 0x11000000u,
             "Calculate scroll: item_index=%d, scroll_offset=%d, target_scroll=%d, max_scroll=%d",
             item_index, g2_menu_scroll_offset, target, max_scroll);
    return target;
}

/* Replay one input queued while an animation ran (5-byte records: code, argument). */
static void menu_execute_fifo_event(const uint8_t *event)
{
    uint8_t argument = event[1];
    switch (event[0]) {
    case 0x0au:
        menu_inject_event_461620(2u);
        break;
    case 0x44u:
        menu_inject_event_461620(1u);
        break;
    case 0x45u:
        menu_inject_event_461620(0u);
        break;
    case 0x46u:
        menu_inject_event_absolute_462594(argument);
        break;
    case 0x48u:
        if (audio_uart_device_role_get() == 1u)
            audio_system_alert_close_464c36(3u, 0u, 0u, 0u);
        break;
    default:
        break;
    }
}

/* ROM 0x73fffc / 0x72abb0 */
#define MENU_POP_AND_EXECUTE(fn, line, event) do { \
    (void)menu_event_fifo_pop_4602ca((event), 5u); \
    MENU_LOG((fn), 4u, (line), 0x10400000u, "Pop event from fifo and execute, code=%d", (event)[0]); \
    menu_execute_fifo_event(event); \
} while (0)

/* 2.2.9.22 scroll_anim_complete_cb 0x46464e: lines 1194/1202, 0x48-byte item stride via the struct. */
void menu_scroll_anim_complete_cb_460e24(void)
{
    int32_t scroll = audio_uart_lv_scroll_top_44e4aa(g2_menu_list_obj);
    int32_t expected = menu_calculate_scroll_position_for_item_460d6c(g2_menu_current_index);
    /* ROM 0x7163e4 / 0x6fb4ec */
    MENU_LOG(fn_scroll_done, 4u, G2_FW_SINCE(2, 3, 2, 14, 1217u, G2_FW_SINCE(2, 3, 0, 24, 1202u, G2_FW_SINCE(2, 2, 10, 10, 1193u, G2_FW_SINCE(2, 2, 9, 22, 0x4aau, 0x204u)))), 0x11000000u,
             "Animation complete: index=%d (%s), scroll=%d, expected=%d",
             g2_menu_current_index, ITEM_TEXT(&g2_menu_display_items[g2_menu_current_index]),
             scroll, expected);
    menu_update_item_styles_462db6();
    menu_item_styles_hook_462db4();
    g2_menu_anim_in_progress = 0u;
    if (!menu_event_fifo_is_empty_4602b6()) {
        uint8_t event[10];
        audio_uart_buffer_zero(event, sizeof event, 0u);
        MENU_POP_AND_EXECUTE(fn_scroll_done, G2_FW_SINCE(2, 3, 0, 24, 1210u, G2_FW_SINCE(2, 2, 10, 10, 1201u, G2_FW_SINCE(2, 2, 9, 22, 0x4b2u, 0x20cu))), event);
    }
}

/* lv_anim exec callback: lv_obj_scroll_to_y(obj, y, LV_ANIM_OFF). */
void menu_scroll_anim_exec_cb_460fb4(void *obj, int32_t y)
{
    audio_uart_lv_scroll_to_y_44ea04(obj, y, 0u);
}

/* lv_anim completed callback wrapper. */
void menu_scroll_anim_completed_460fbe(void *anim)
{
    (void)anim;
    menu_scroll_anim_complete_cb_460e24();
}

/* Animate obj's scroll position to target_y over duration ms (ease-in-out). */
void menu_scroll_anim_start_460fc6(void *obj, int32_t target_y, int32_t duration)
{
    g2_lv_anim_t anim;
    audio_uart_lv_anim_init_4503d6(&anim);
    anim.var = obj;
    audio_uart_lv_anim_values_4506ce(&anim, audio_uart_lv_obj_y_44e498(obj), target_y);
    anim.duration = duration;
    anim.exec_cb = menu_scroll_anim_exec_cb_460fb4;
    anim.path_cb = lv_anim_path_ease_in_out;
    anim.completed_cb = menu_scroll_anim_completed_460fbe;
    g2_menu_anim_in_progress = 1u;
    (void)audio_uart_lv_anim_start_450408(&anim);
}

void menu_rubber_band_anim_complete_cb_461044(void *anim)
{
    (void)anim;
    /* ROM 0x7622d0 / 0x740028 */
    MENU_LOG(fn_rubber_done, 4u, 0x243u, 0x10000000u, "Rubber band animation complete");
    if (g2_menu_content_container != NULL) {
        int32_t y = audio_uart_lv_obj_y_43fce0(g2_menu_content_container);
        if (y != 0) {
            /* ROM 0x716420 / 0x6fb534 */
            MENU_LOG(fn_rubber_done, 2u, 0x249u, 0x08400000u,
                     "Content container Y not zero after animation: %d, resetting", y);
            audio_uart_page_43f142(g2_menu_content_container, 0);
        }
    }
    g2_menu_anim_in_progress = 0u;
    if (!menu_event_fifo_is_empty_4602b6()) {
        uint8_t event[10];
        audio_uart_buffer_zero(event, sizeof event, 0u);
        MENU_POP_AND_EXECUTE(fn_rubber_done, 0x252u, event);
    }
}

/* Exec callback of the focus-change timing animation: nothing to animate. */
void menu_focus_anim_exec_noop_4611d4(void *var, int32_t value)
{
    (void)var;
    (void)value;
}

void menu_focus_change_anim_ready_cb_4611d6(void *anim)
{
    (void)anim;
    /* ROM 0x7622f0 / 0x740054 */
    MENU_LOG(fn_focus_done, 4u, G2_FW_SINCE(2, 3, 2, 14, 1287u, G2_FW_SINCE(2, 3, 0, 24, 1271u, G2_FW_SINCE(2, 2, 10, 10, 1262u, G2_FW_SINCE(2, 2, 9, 22, 0x4efu, 0x272u)))), 0x10000000u, "Focus change animation complete");
    g2_menu_anim_in_progress = 0u;
    if (!menu_event_fifo_is_empty_4602b6()) {
        uint8_t event[10];
        audio_uart_buffer_zero(event, sizeof event, 0u);
        audio_uart_buffer_zero(event, sizeof event, 0u); /* stock clears twice */
        MENU_POP_AND_EXECUTE(fn_focus_done, G2_FW_SINCE(2, 3, 0, 24, 1278u, G2_FW_SINCE(2, 2, 10, 10, 1269u, G2_FW_SINCE(2, 2, 9, 22, 0x4f6u, 0x279u))), event);
    }
}

/* 200 ms no-op animation that marks the menu busy while the focus restyles. */
void menu_focus_change_anim_start_4612f8(void)
{
    g2_lv_anim_t anim;
    audio_uart_lv_anim_init_4503d6(&anim);
    anim.var = g2_menu_focus_anim_obj;
    anim.exec_cb = menu_focus_anim_exec_noop_4611d4;
    audio_uart_lv_anim_values_4506ce(&anim, 0, 0);
    anim.duration = 200;
    anim.path_cb = lv_anim_path_linear;
    anim.completed_cb = menu_focus_change_anim_ready_cb_4611d6;
    g2_menu_anim_in_progress = 1u;
    (void)audio_uart_lv_anim_start_450408(&anim);
}

/* lv_anim exec callback: lv_obj_set_y. */
void menu_rubber_band_anim_exec_cb_461374(void *obj, int32_t y)
{
    audio_uart_page_43f142(obj, y);
}

/* Overscroll bounce: at_top stretches the content container down by 30 px and back;
 * otherwise the list scrolls 30 px past its current position and back. */
void menu_trigger_rubber_band_effect_46137c(bool at_top)
{
    if (g2_menu_list_obj == NULL)
        return;

    if (!at_top) {
        int32_t current = audio_uart_lv_scroll_top_44e4aa(g2_menu_list_obj);
        int32_t max_scroll = g2_menu_item_height * (g2_menu_item_count - MENU_VISIBLE_ITEMS);
        if (max_scroll < 0)
            max_scroll = 0;
        int32_t overshoot = current + MENU_RUBBER_BAND_PX;
        /* ROM 0x70cae4 / 0x6f443c */
        MENU_LOG(fn_rubber, 4u, 0x2d2u, 0x11000000u,
                 "Rubber band BOTTOM: current=%d, overshoot=%d, target=%d, max=%d",
                 current, overshoot, max_scroll, max_scroll);
        g2_lv_anim_t anim;
        audio_uart_lv_anim_init_4503d6(&anim);
        anim.var = g2_menu_list_obj;
        audio_uart_lv_anim_values_4506ce(&anim, current, overshoot);
        anim.duration = 200;
        anim.exec_cb = menu_scroll_anim_exec_cb_460fb4;
        anim.path_cb = lv_anim_path_ease_out;
        anim.reverse_duration = 200u;
        anim.reverse_delay = 0u;
        anim.completed_cb = menu_rubber_band_anim_complete_cb_461044;
        g2_menu_anim_in_progress = 1u;
        (void)audio_uart_lv_anim_start_450408(&anim);
        return;
    }

    if (g2_menu_content_container == NULL)
        return;
    int32_t y = audio_uart_lv_obj_y_43fce0(g2_menu_content_container);
    if (y != 0) {
        /* ROM 0x6fb57c / 0x6ee468 */
        MENU_LOG(fn_rubber, 2u, 0x2b2u, 0x08400000u,
                 "Content container Y not zero before rubber band: %d, resetting first", y);
        audio_uart_page_43f142(g2_menu_content_container, 0);
    }
    /* ROM 0x70caa4 / 0x6f43f0 */
    MENU_LOG(fn_rubber, 4u, 0x2bau, 0x10800000u,
             "Rubber band TOP: normal_y=%d, stretch_y=%d (content_container)", 0, MENU_RUBBER_BAND_PX);
    g2_lv_anim_t anim;
    audio_uart_lv_anim_init_4503d6(&anim);
    anim.var = g2_menu_content_container;
    audio_uart_lv_anim_values_4506ce(&anim, 0, MENU_RUBBER_BAND_PX);
    anim.duration = 200;
    anim.exec_cb = menu_rubber_band_anim_exec_cb_461374;
    anim.path_cb = lv_anim_path_ease_out;
    anim.reverse_duration = 200u;
    anim.reverse_delay = 0u;
    anim.completed_cb = menu_rubber_band_anim_complete_cb_461044;
    g2_menu_anim_in_progress = 1u;
    (void)audio_uart_lv_anim_start_450408(&anim);
}

#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* ---- 2.2.9.22 custom menu tree state (added span 0x462D52..0x463104), stage M1 ----
 * Not called yet: the callers (menu_set_custom 0x46319e, menu_apply_pending_custom 0x463104,
 * Menu_ui_event_handler, the translate / conversate / evenhub menus) are ported in later stages.
 * Node: 32-byte entries; +8 children, +12 child count, +30 kind (1 = switch group),
 * +31 switch on. Sub-state table: 15 x 20 bytes at RAM 0x200712f4. */
typedef struct g2_menu_option_922 {
    const char *key;   /* +0 i18n key */
    const void *icon;  /* +4 image, NULL = default icon */
} g2_menu_option_922_t;
_Static_assert(sizeof(g2_menu_option_922_t) == 8u, "menu option 8 bytes");

typedef struct g2_menu_node_922 {
    const void *icon;                  /* +0 (copied to item +0x00 by 0x46347c) */
    const char *name;                  /* +4 (strncpy 31 to item +0x04) */
    struct g2_menu_node_922 *children; /* +8 */
    uint8_t  child_count;              /* +12 */
    uint8_t  pad_13[3];
    uint32_t word16;                   /* +16 (item +0x34) */
    uint32_t word20;                   /* +20 (item +0x38) */
    const struct g2_menu_option_922 *options; /* +24 option list, 8-byte entries (0x466ac4) */
    uint8_t  option_count;             /* +28 */
    uint8_t  position;                 /* +29 1-based top-level slot, 0 = default order (0x4635ec) */
    uint8_t  kind;                     /* +30 */
    uint8_t  switch_on;                /* +31 */
} g2_menu_node_922_t;
_Static_assert(sizeof(g2_menu_node_922_t) == 32u, "menu node 32 bytes");
_Static_assert(offsetof(g2_menu_node_922_t, kind) == 30u, "node kind at +30");

typedef struct {
    const g2_menu_node_922_t *node; /* +0 */
    int8_t  sel[3];                 /* +4..+6, -1 = none */
    uint8_t loading;                /* +7: 1 = switch request in flight */
    uint8_t option_index;           /* +8 option shown on a failed row (0x466ac4) */
    uint8_t switch_mask;            /* +9 */
    uint8_t switch_mask_orig;       /* +10 */
    uint8_t pad11;                  /* +11 */
    uint32_t req_id;                /* +12 request id from menu_cb_begin_loading 0x4685ce */
    uint32_t deadline;              /* +16 lv_tick_get() + g2_menu_timeout_ms_922 */
} g2_menu_sub_state_922_t;
_Static_assert(sizeof(g2_menu_sub_state_922_t) == 20u, "sub state 20 bytes");

#define G2_MENU_SUB_STATES_922 15
g2_menu_sub_state_922_t g2_menu_sub_states_922[G2_MENU_SUB_STATES_922]; /* RAM 0x200712f4 */
uint32_t g2_menu_sub_state_aux_922;           /* RAM 0x200769f8 */
const g2_menu_node_922_t *g2_menu_custom_nodes_922; /* RAM 0x200769ec */
uint8_t g2_menu_custom_count_922;             /* RAM 0x2007738b */
uint32_t g2_menu_custom_owner_922;            /* RAM 0x200769f0 owner_sid */
uint8_t g2_menu_custom_hide_922;              /* RAM 0x2007738d fixed_hide (bit 0) */
uint32_t g2_menu_custom_aux2_922;             /* RAM 0x200769f4 */
/* Deferred menu_set_custom while a switch request is loading. */
uint8_t g2_menu_pending_set_922;              /* RAM 0x20077394 */
const g2_menu_node_922_t *g2_menu_pending_nodes_922; /* RAM 0x20076a10 */
uint8_t g2_menu_pending_count_922;            /* RAM 0x20077392 */
uint32_t g2_menu_pending_owner_922;           /* RAM 0x20076a14 */
uint8_t g2_menu_pending_hide_922;             /* RAM 0x20077393 */
/* RAM 0x200032dc (.data): set to 6000 by menu_clear_custom; initial value 0x1770 = 6000 (stock
 * .data init image). */
uint32_t g2_menu_timeout_ms_922 = 6000u;
uint8_t g2_menu_custom_active_922;            /* RAM 0x2007738c */
uint32_t g2_menu_custom_pending_922;          /* RAM 0x20076a00 */
volatile uint8_t g2_menu_mode_922;            /* RAM 0x2007738e */
/* RAM 0x200032d8 (.data), initial value 1 (stock .data init image, decoded with
 * v22922/iarinit922.py from the __iar_data_init3 table 0x784CE0). */
volatile uint32_t g2_menu_req_922 = 1u;

static const char fn_sub_state_get[] = "menu_sub_state_get";     /* 2.2.9.22 ROM 0x7aa7b8 */
static const char fn_session_realign[] = "menu_session_realign"; /* 2.2.9.22 ROM 0x7a24a0 */

/* 2.2.9.22 0x462D52 / 0x462D5C */
void menu_mode_set1_462d52(void) { g2_menu_mode_922 = 1u; }
/* 2.2.9.22 0x468a48: set the deadline callback that menu_check_deadlines calls with the timed-out req. */
void menu_set_deadline_cb_468a48(void (*cb)(uint32_t)) { g2_menu_custom_aux2_922 = (uint32_t)(uintptr_t)cb; }
void menu_mode_set2_462d5c(void) { g2_menu_mode_922 = 2u; }

/* 2.2.9.22 0x462D66: node is a switch group. */
uint8_t menu_node_is_switch_group_462d66(const g2_menu_node_922_t *node)
{
    return (node != NULL && node->kind == 1u) ? 1u : 0u;
}

/* 2.2.9.22 0x462D7A: seed the switch bitmask (first 8 children) from the node. */
static void menu_sub_state_seed_462d7a(g2_menu_sub_state_922_t *st, const g2_menu_node_922_t *node)
{
    st->switch_mask = 0u;
    if (menu_node_is_switch_group_462d66(node) != 0u && node->children != NULL) {
        uint8_t n = node->child_count;
        if (n >= 9u)
            n = 8u;
        for (uint8_t i = 0u; i < n; i++) {
            if (node->children[i].switch_on != 0u)
                st->switch_mask |= (uint8_t)(1u << i);
        }
    }
    st->switch_mask_orig = st->switch_mask;
}

static void menu_sub_state_fresh(g2_menu_sub_state_922_t *st, const g2_menu_node_922_t *node)
{
    audio_uart_buffer_zero(st, sizeof *st, 0u);
    st->node = node;
    st->sel[0] = -1;
    st->sel[1] = -1;
    st->sel[2] = -1;
    menu_sub_state_seed_462d7a(st, node);
}

/* 2.2.9.22 0x462DD2 (menu_sub_state_get): find the node's entry; with create != 0 take a free
 * slot, or slot 0 when the table is full (line 456). */
/* 2.3.0.24 menu_sub_state_get 0x45e9c6: same body, line 456. */
g2_menu_sub_state_922_t *menu_sub_state_get_462dd2(const g2_menu_node_922_t *node, uint8_t create)
{
    if (node == NULL)
        return NULL;
    for (int32_t i = 0; i < G2_MENU_SUB_STATES_922; i++) {
        if (g2_menu_sub_states_922[i].node == node)
            return &g2_menu_sub_states_922[i];
    }
    if (create == 0u)
        return NULL;
    for (int32_t i = 0; i < G2_MENU_SUB_STATES_922; i++) {
        if (g2_menu_sub_states_922[i].node == NULL) {
            menu_sub_state_fresh(&g2_menu_sub_states_922[i], node);
            return &g2_menu_sub_states_922[i];
        }
    }
    MENU_LOG(fn_sub_state_get, 2u, G2_FW_SINCE(2, 3, 2, 14, 470u, G2_FW_SINCE(2, 3, 0, 24, 456u, G2_FW_SINCE(2, 2, 10, 10, 455u, 456u))), 0x08000000u, "menu_sub_state_get: table full, reuse slot 0");
    menu_sub_state_fresh(&g2_menu_sub_states_922[0], node);
    return &g2_menu_sub_states_922[0];
}

/* 2.2.9.22 0x462EDC */
void menu_sub_states_reset_462edc(void)
{
    audio_uart_buffer_zero(g2_menu_sub_states_922, sizeof g2_menu_sub_states_922, 0u);
    g2_menu_sub_state_aux_922 = 0u;
}

/* 2.2.9.22 0x462EF8: any switch request state set. */
uint8_t menu_sub_states_any_busy_462ef8(void)
{
    for (int32_t i = 0; i < G2_MENU_SUB_STATES_922; i++) {
        if (g2_menu_sub_states_922[i].node != NULL && g2_menu_sub_states_922[i].loading != 0u)
            return 1u;
    }
    return 0u;
}

/* 2.2.9.22 0x462F28: any switch request in flight (state 1). */
uint8_t menu_sub_states_any_loading_462f28(void)
{
    for (int32_t i = 0; i < G2_MENU_SUB_STATES_922; i++) {
        if (g2_menu_sub_states_922[i].node != NULL && g2_menu_sub_states_922[i].loading == 1u)
            return 1u;
    }
    return 0u;
}

/* 2.2.9.22 0x462F58: index of a top-level custom node, 0xff if not one. */
uint8_t menu_custom_index_of_462f58(const g2_menu_node_922_t *node)
{
    if (g2_menu_custom_nodes_922 == NULL || node == NULL)
        return 0xffu;
    if (node < g2_menu_custom_nodes_922 ||
        node >= g2_menu_custom_nodes_922 + g2_menu_custom_count_922)
        return 0xffu;
    return (uint8_t)(node - g2_menu_custom_nodes_922);
}

/* 2.2.9.22 0x462F8E */
const g2_menu_node_922_t *menu_custom_node_at_462f8e(uint8_t index)
{
    if (g2_menu_custom_nodes_922 == NULL || index >= g2_menu_custom_count_922)
        return NULL;
    return &g2_menu_custom_nodes_922[index];
}

/* 2.2.9.22 0x462FB4 (menu_session_realign): reset the event FIFO; unless a switch request is in
 * flight (line 600), move the menu request id back to 1 (line 604). */
/* 2.3.0.24 menu_session_realign 0x45eba8: same body, lines 600/604. */
void menu_session_realign_462fb4(void)
{
    menu_event_fifo_reset_460344();
    if (menu_sub_states_any_loading_462f28() != 0u) {
        MENU_LOG(fn_session_realign, 2u, G2_FW_SINCE(2, 3, 2, 14, 614u, G2_FW_SINCE(2, 3, 0, 24, 600u, G2_FW_SINCE(2, 2, 10, 10, 599u, 600u))), 0x08400000u,
                 "menu req realign skipped: loading in flight (req=%u)", g2_menu_req_922);
        return;
    }
    if (g2_menu_req_922 != 1u)
        MENU_LOG(fn_session_realign, 3u, G2_FW_SINCE(2, 3, 2, 14, 618u, G2_FW_SINCE(2, 3, 0, 24, 604u, G2_FW_SINCE(2, 2, 10, 10, 603u, 604u))), 0x0c400000u, "menu req realign: %u -> 1", g2_menu_req_922);
    g2_menu_req_922 = 1u;
}

/* 2.2.9.22 0x463070: install a custom top level; drops sub states of nodes that are not in it. */
void menu_custom_install_463070(const g2_menu_node_922_t *nodes, uint8_t count, uint32_t owner_sid,
                                uint8_t hide)
{
    for (int32_t i = 0; i < G2_MENU_SUB_STATES_922; i++) {
        const g2_menu_node_922_t *node = g2_menu_sub_states_922[i].node;
        if (node == NULL)
            continue;
        uint8_t keep = 0u;
        if (nodes != NULL) {
            for (int32_t j = 0; j < count; j++) {
                if (node == &nodes[j]) {
                    keep = 1u;
                    break;
                }
            }
        }
        if (keep == 0u)
            audio_uart_buffer_zero(&g2_menu_sub_states_922[i], sizeof g2_menu_sub_states_922[i], 0u);
    }
    g2_menu_custom_pending_922 = 0u;
    g2_menu_custom_active_922 = 1u;
    g2_menu_custom_nodes_922 = nodes;
    g2_menu_custom_count_922 = count;
    g2_menu_custom_owner_922 = owner_sid;
    g2_menu_custom_hide_922 = hide;
}

static const char fn_apply_pending[] = "menu_apply_pending_custom"; /* 2.2.9.22 ROM 0x7966a0 */
static const char fn_set_custom[] = "menu_set_custom";              /* 2.2.9.22 ROM 0x7b1804 */
static const char fn_clear_custom[] = "menu_clear_custom";          /* 2.2.9.22 ROM 0x7aa7cc */

/* 2.2.9.22 0x463104 (2.2.10.10 0x463484) (menu_apply_pending_custom): install a deferred tree once no switch request
 * is pending (line 656). */
void menu_apply_pending_custom_463104(void)
{
    if (g2_menu_pending_set_922 == 0u || menu_sub_states_any_busy_462ef8() != 0u)
        return;
    menu_page_mutex_init_460178();
    menu_page_mutex_lock_46018e();
    g2_menu_pending_set_922 = 0u;
    menu_custom_install_463070(g2_menu_pending_nodes_922, g2_menu_pending_count_922,
                               g2_menu_pending_owner_922, g2_menu_pending_hide_922);
    menu_page_mutex_unlock_4601ea();
    MENU_LOG(fn_apply_pending, 3u, G2_FW_SINCE(2, 3, 2, 14, 670u, G2_FW_SINCE(2, 3, 0, 24, 656u, G2_FW_SINCE(2, 2, 10, 10, 655u, 656u))), 0x0c800000u,
             "menu_set_custom: pending tree applied (owner_sid=%d, count=%d)",
             g2_menu_pending_owner_922, g2_menu_pending_count_922);
}

/* 2.2.9.22 0x46319E (2.2.10.10 0x46351e) (menu_set_custom): register an app's custom top level. Only fixed_hide bit 0 is
 * known (line 665). Same tree: refresh owner/hide (line 684); a switch request pending: defer
 * (line 696); else install (line 702). */
void menu_set_custom_46319e(const g2_menu_node_922_t *nodes, uint8_t count, uint32_t owner_sid,
                            uint8_t hide)
{
    if ((hide & 0xfeu) != 0u) {
        MENU_LOG(fn_set_custom, 2u, G2_FW_SINCE(2, 3, 2, 14, 679u, G2_FW_SINCE(2, 3, 0, 24, 665u, G2_FW_SINCE(2, 2, 10, 10, 664u, 665u))), 0x08400000u,
                 "menu_set_custom: unknown fixed_hide bits 0x%02X ignored", hide);
        hide &= 1u;
    }
    menu_page_mutex_init_460178();
    menu_page_mutex_lock_46018e();
    if (g2_menu_custom_nodes_922 == nodes && g2_menu_custom_count_922 == count) {
        g2_menu_custom_owner_922 = owner_sid;
        g2_menu_pending_set_922 = 0u;
        g2_menu_custom_active_922 = 1u;
        g2_menu_custom_hide_922 = hide;
        menu_page_mutex_unlock_4601ea();
        MENU_LOG(fn_set_custom, 3u, G2_FW_SINCE(2, 3, 2, 14, 698u, G2_FW_SINCE(2, 3, 0, 24, 684u, G2_FW_SINCE(2, 2, 10, 10, 683u, 684u))), 0x0cc00000u,
                 "menu_set_custom: same tree re-register, owner_sid=%d, count=%d, hide=0x%02X",
                 owner_sid, count, hide);
        return;
    }
    if (menu_sub_states_any_busy_462ef8() != 0u) {
        g2_menu_pending_nodes_922 = nodes;
        g2_menu_pending_count_922 = count;
        g2_menu_pending_owner_922 = owner_sid;
        g2_menu_pending_hide_922 = hide;
        g2_menu_pending_set_922 = 1u;
        menu_page_mutex_unlock_4601ea();
        MENU_LOG(fn_set_custom, 3u, G2_FW_SINCE(2, 3, 2, 14, 710u, G2_FW_SINCE(2, 3, 0, 24, 696u, G2_FW_SINCE(2, 2, 10, 10, 695u, 696u))), 0x0c800000u,
                 "menu_set_custom: deferred until loading done (owner_sid=%d, count=%d)", owner_sid, count);
        return;
    }
    menu_custom_install_463070(nodes, count, owner_sid, hide);
    menu_page_mutex_unlock_4601ea();
    MENU_LOG(fn_set_custom, 3u, G2_FW_SINCE(2, 3, 2, 14, 716u, G2_FW_SINCE(2, 3, 0, 24, 702u, G2_FW_SINCE(2, 2, 10, 10, 701u, 702u))), 0x0cc00000u,
             "menu_set_custom: owner_sid=%d, count=%d, hide=0x%02X", owner_sid, count, hide);
}

/* 2.2.9.22 0x463388 (2.2.10.10 0x463708) (menu_clear_custom): only the owning app clears (line 724), others are
 * ignored (line 726). */
void menu_clear_custom_463388(uint32_t owner_sid)
{
    menu_page_mutex_init_460178();
    menu_page_mutex_lock_46018e();
    if (g2_menu_custom_owner_922 == owner_sid) {
        g2_menu_custom_nodes_922 = NULL;
        g2_menu_custom_count_922 = 0u;
        g2_menu_custom_owner_922 = 0u;
        g2_menu_custom_hide_922 = 0u;
        g2_menu_custom_pending_922 = 0u;
        g2_menu_pending_set_922 = 0u;
        g2_menu_custom_aux2_922 = 0u;
        g2_menu_timeout_ms_922 = 6000u;
        menu_sub_states_reset_462edc();
        MENU_LOG(fn_clear_custom, 3u, G2_FW_SINCE(2, 3, 2, 14, 738u, G2_FW_SINCE(2, 3, 0, 24, 724u, G2_FW_SINCE(2, 2, 10, 10, 723u, 724u))), 0x0c400000u, "menu_clear_custom: owner_sid=%d cleared", owner_sid);
    } else {
        MENU_LOG(fn_clear_custom, 2u, G2_FW_SINCE(2, 3, 2, 14, 740u, G2_FW_SINCE(2, 3, 0, 24, 726u, G2_FW_SINCE(2, 2, 10, 10, 725u, 726u))), 0x08800000u,
                 "menu_clear_custom: owner_sid=%d mismatch (cur owner=%d), ignored",
                 owner_sid, g2_menu_custom_owner_922);
    }
    menu_page_mutex_unlock_4601ea();
}

/* ---- 2.2.9.22 stage M3b: menu_fill_items_from_nodes 0x46347c (2.2.10.10 0x4637fc) ----
 * Rebuilds the 40-row display table from a node list, with an optional "back"
 * row first (icon ROM 0x792260, text_res 0xff1, app_type 3). Node rows get
 * app_type 2 / text_res 0xff0 and keep the node pointer and fields at +0x34..+0x44.
 * The row count goes to g2_menu_item_count (922 RAM 0x200769e0). */
extern char *strncpy(char *, const char *, size_t); /* IAR strncpy, 2.2.9.22 0x44deac */
extern const struct g2_icon_descriptor g2_img_dsc_922_792260; /* 2.2.9.22 ROM 0x792260 */
static const char fn_fill_items[] = "menu_fill_items_from_nodes"; /* 2.2.9.22 ROM 0x7966bc */

void menu_fill_items_from_nodes_46347c(const g2_menu_node_922_t *nodes, int32_t count, uint8_t with_back)
{
    int32_t n = 0;
    audio_uart_buffer_zero(g2_menu_display_items, sizeof g2_menu_display_items, 0u);
    if (with_back != 0u) {
        g2_menu_display_items[0].icon = &g2_img_dsc_922_792260;
        g2_menu_display_items[0].text[0] = '\0';
        g2_menu_display_items[0].app_type = 3u;
        g2_menu_display_items[0].text_res = 0xff1u;
        n = 1;
    }
    if ((int32_t)MENU_ITEM_MAX - n < count) {
        /* 2.2.9.22 ROM 0x719a0c / 0x704e2c */
        MENU_LOG(fn_fill_items, 1u, G2_FW_SINCE(2, 3, 2, 14, 764u, G2_FW_SINCE(2, 3, 0, 24, 750u, G2_FW_SINCE(2, 2, 10, 10, 749u, 750u))), 0x04800000u,
                 "menu_fill_items_from_nodes: count %d exceeds capacity, truncate to %d",
                 count, (int32_t)MENU_ITEM_MAX - n);
        count = (int32_t)MENU_ITEM_MAX - n;
    }
    for (int32_t i = 0; i < count; i++) {
        const g2_menu_node_922_t *node = &nodes[i];
        g2_menu_page_item_t *item = &g2_menu_display_items[n];
        item->icon = node->icon;
        if (node->name != NULL)
            (void)strncpy(item->text, node->name, 31u);
        item->app_type = 2u;
        item->text_res = 0xff0u;
        item->node_word16 = node->word16;
        item->node_word20 = node->word20;
        item->children = node->children;
        item->child_count = node->child_count;
        item->node = node;
        n++;
    }
    g2_menu_item_count = n;
}

/* ---- 2.2.9.22 stage M3b: menu_fill_custom_top_level 0x4635ec (2.2.10.10 0x46396c) ----
 * Custom top level: the nodes (placed at their 1-based +29 position when every
 * position is valid and unique, otherwise in order), plus fixed rows
 * "display off" (kind 1, text_res 0xff2, omitted when bit 0 of flags is set),
 * "brightness" (kind 2, 0xff4) and "close" (kind 3, 0xff3), filled into free slots. */
static const char fn_fill_top[] = "menu_fill_custom_top_level"; /* 2.2.9.22 ROM 0x7966d8 */

static void menu_fill_node_item_922(g2_menu_page_item_t *item, const g2_menu_node_922_t *node)
{
    item->icon = node->icon;
    if (node->name != NULL)
        (void)strncpy(item->text, node->name, 31u);
    item->app_type = 2u;
    item->text_res = 0xff0u;
    item->node_word16 = node->word16;
    item->node_word20 = node->word20;
    item->children = node->children;
    item->child_count = node->child_count;
    item->node = node;
}

static void menu_fill_fixed_item_922(g2_menu_page_item_t *item, const char *key, uint32_t text_res)
{
    item->icon = NULL;
    (void)strncpy(item->text, audio_uart_page_45fffe(key, audio_uart_page_460084(key)), 31u);
    item->app_type = 3u;
    item->text_res = text_res;
}

/* 2.3.0.24 0x45f1e0 (menu_fill_custom_top_level, row FUN_00463484): lines 795/811 */
void menu_fill_custom_top_level_4635ec(const g2_menu_node_922_t *nodes, int32_t count, uint32_t flags)
{
    uint8_t used[40];
    const g2_menu_node_922_t *slots[40];
    uint8_t kinds[40];
    bool no_display_off;
    int32_t fixed;
    int32_t n;
    int32_t total;
    bool use_pos = false;
    bool bad = false;
    int32_t cur;

    audio_uart_buffer_zero(g2_menu_display_items, sizeof g2_menu_display_items, 0u);
    no_display_off = (flags & 1u) != 0u;
    fixed = no_display_off ? 2 : 3;
    n = (nodes != NULL) ? count : 0;
    if ((int32_t)MENU_ITEM_MAX - fixed < n) {
        /* 2.2.9.22 ROM 0x723068 / 0x711ec4 */
        MENU_LOG(fn_fill_top, 1u, G2_FW_SINCE(2, 3, 2, 14, 809u, G2_FW_SINCE(2, 3, 0, 24, 795u, G2_FW_SINCE(2, 2, 10, 10, 794u, 795u))), 0x04800000u,
                 "menu_fill_custom_top_level: middle count %d exceeds %d, truncate",
                 count, (int32_t)MENU_ITEM_MAX - fixed);
        n = (int32_t)MENU_ITEM_MAX - fixed;
    }
    total = n + fixed;

    audio_uart_buffer_zero(used, sizeof used, 0u);
    for (int32_t i = 0; i < n; i++) {
        uint8_t pos = nodes[i].position;
        if (pos == 0u)
            continue;
        if (total < (int32_t)pos || used[pos - 1u] != 0u) {
            bad = true;
            /* 2.2.9.22 ROM 0x6f1a60 / 0x6eff8c */
            MENU_LOG(fn_fill_top, 1u, G2_FW_SINCE(2, 3, 2, 14, 825u, G2_FW_SINCE(2, 3, 0, 24, 811u, G2_FW_SINCE(2, 2, 10, 10, 810u, 811u))), 0x04800000u,
                     "menu_fill_custom_top_level: bad position %d on item %d (conflict/out-of-range), fallback to default order",
                     pos, i);
            break;
        }
        used[pos - 1u] = 1u;
        use_pos = true;
    }
    if (bad)
        use_pos = false;

    for (int32_t i = 0; i < 40; i++)
        slots[i] = NULL;
    audio_uart_buffer_zero(kinds, sizeof kinds, 0u);
    if (use_pos) {
        for (int32_t i = 0; i < n; i++) {
            if (nodes[i].position != 0u)
                slots[nodes[i].position - 1u] = &nodes[i];
        }
    }
    cur = 0;
    if (!no_display_off) {
        while (slots[cur] != NULL)
            cur++;
        kinds[cur++] = 1u;
    }
    for (int32_t i = 0; i < n; i++) {
        if (use_pos && nodes[i].position != 0u)
            continue;
        while (slots[cur] != NULL)
            cur++;
        slots[cur++] = &nodes[i];
    }
    while (slots[cur] != NULL)
        cur++;
    kinds[cur++] = 2u;
    while (slots[cur] != NULL)
        cur++;
    kinds[cur] = 3u;

    for (int32_t j = 0; j < total; j++) {
        g2_menu_page_item_t *item = &g2_menu_display_items[j];
        if (kinds[j] == 1u)
            menu_fill_fixed_item_922(item, "ID_GENERAL_DISPLAY_OFF", 0xff2u); /* 2.2.9.22 ROM 0x7a24b8 */
        else if (kinds[j] == 2u)
            menu_fill_fixed_item_922(item, "ID_GENERAL_BRIGHTNESS", 0xff4u);  /* 2.2.9.22 ROM 0x7a24d0 */
        else if (kinds[j] == 3u)
            menu_fill_fixed_item_922(item, "ID_GENERAL_CLOSE", 0xff3u);       /* 2.2.9.22 ROM 0x7aa7e0 */
        else if (slots[j] != NULL)
            menu_fill_node_item_922(item, slots[j]);
    }
    g2_menu_item_count = total;
}

/* ---- 2.2.9.22 stage M3b: menu_process_pending_fifo 0x4639bc (2.2.10.10 0x463d3c) ----
 * 922 factors the "pop one queued event and run it" step out of the anim
 * callbacks (log line 895). Only caller: the new anim-done handler 0x467f8c
 * (later stage), which deletes the timer 0x20076a0c and clears 0x2007738a first. */
static const char fn_pending_fifo[] = "menu_process_pending_fifo"; /* 2.2.9.22 ROM 0x7966f4 */

void menu_process_pending_fifo_4639bc(void)
{
    if (!menu_event_fifo_is_empty_4602b6()) {
        uint8_t event[10];
        audio_uart_buffer_zero(event, sizeof event, 0u);
        /* 2.2.9.22 ROM 0x765ca0 / 0x74eda4 */
        MENU_POP_AND_EXECUTE(fn_pending_fifo, G2_FW_SINCE(2, 3, 0, 24, 895u, G2_FW_SINCE(2, 2, 10, 10, 894u, 895u)), event); /* 2.2.10.10 0x463d70 */
    }
}

/* ---- 2.2.9.22 stage M4a: sub-menu loading animation helpers (gated, not called yet) ----
 * 0x466970 anim-ready cb, 0x4669a0 stop, 0x466e1a "current switch request loading".
 * Callers come later: menu_render_sub_states 0x466ac4 and the Menu_ui_event_handler 0x4673ca region. */
typedef struct {
    void *image; /* +0x00 lv_image (generic_animation) */
} g2_menu_generic_anim_922_t;
extern void generic_animation_destroy_463e1c(void *anim, uint8_t delete_image);
extern uint32_t audio_terminal_ui_object_valid_43e2ea(void *obj); /* lv_obj_is_valid */

uint8_t g2_menu_view_flag_922;                  /* RAM 0x20077391 (byte; must be set for sub-state views) */
uint32_t g2_menu_view_mode_922;                 /* RAM 0x20076a04 (word; 1 = sub-state view) */
g2_menu_generic_anim_922_t *g2_menu_loading_anim_922; /* RAM 0x200769fc */
uint8_t g2_menu_loading_anim_busy_922;          /* RAM 0x20077395 */

/* 2.2.9.22 0x466970: lv anim-ready callback; drop the loading animation, keep its image. */
void menu_loading_anim_ready_cb_466970(void *arg)
{
    (void)arg;
    if (g2_menu_loading_anim_busy_922 == 0u && g2_menu_loading_anim_922 != NULL) {
        g2_menu_loading_anim_busy_922 = 1u;
        generic_animation_destroy_463e1c(g2_menu_loading_anim_922, 0u);
        g2_menu_loading_anim_922 = NULL;
        g2_menu_loading_anim_busy_922 = 0u;
    }
}

/* 2.2.9.22 0x4669a0: stop the loading animation, deleting its image while it is still valid. */
void menu_loading_anim_stop_4669a0(void)
{
    if (g2_menu_loading_anim_922 != NULL) {
        uint8_t delete_image;
        g2_menu_loading_anim_busy_922 = 1u;
        delete_image = (g2_menu_loading_anim_922->image != NULL &&
                        audio_terminal_ui_object_valid_43e2ea(g2_menu_loading_anim_922->image) != 0u) ? 1u : 0u;
        generic_animation_destroy_463e1c(g2_menu_loading_anim_922, delete_image);
        g2_menu_loading_anim_922 = NULL;
        g2_menu_loading_anim_busy_922 = 0u;
    }
}

/* 2.2.9.22 0x466e1a: 1 when the sub-state view is up and its switch request is in flight. */
uint8_t menu_sub_state_loading_466e1a(void)
{
    const g2_menu_sub_state_922_t *st;
    if (g2_menu_view_flag_922 == 0u || g2_menu_view_mode_922 != 1u)
        return 0u;
    st = menu_sub_state_get_462dd2((const g2_menu_node_922_t *)(uintptr_t)g2_menu_sub_state_aux_922, 0u);
    return (st != NULL && st->loading == 1u) ? 1u : 0u;
}

/* ---- 2.2.9.22 stage M4b: row status objects + menu_render_sub_states 0x466ac4 (gated, not called yet) ----
 * Row 0 of a sub-state view is the back row; row i shows child i-1 of the open node
 * (g2_menu_sub_state_aux_922). Right-hand 24x24 status slot per row:
 * loading (state 1 on this child) = spinner, state 2 on this child = option icon,
 * switch groups = on/off icon from switch_mask, otherwise a mark on the selected child. */
extern const struct g2_icon_descriptor g2_img_dsc_922_79b004; /* 2.2.9.22 ROM 0x79b004 selected mark */
extern const struct g2_icon_descriptor g2_img_dsc_922_79d080; /* 2.2.9.22 ROM 0x79d080 option fallback */
extern const struct g2_icon_descriptor g2_img_dsc_922_79c0dc; /* 2.2.9.22 ROM 0x79c0dc switch on */
extern const struct g2_icon_descriptor g2_img_dsc_922_79c0c0; /* 2.2.9.22 ROM 0x79c0c0 switch off */
extern const struct g2_icon_descriptor g2_img_dsc_76c1e8, g2_img_dsc_76c31c, g2_img_dsc_76c3e0,
    g2_img_dsc_76c3fc, g2_img_dsc_76c418, g2_img_dsc_76c434, g2_img_dsc_76c450, g2_img_dsc_76c46c,
    g2_img_dsc_76c488, g2_img_dsc_76c204, g2_img_dsc_76c220, g2_img_dsc_76c23c, g2_img_dsc_76c258,
    g2_img_dsc_76c274, g2_img_dsc_76c290, g2_img_dsc_76c2ac, g2_img_dsc_76c2c8, g2_img_dsc_76c2e4,
    g2_img_dsc_76c300, g2_img_dsc_76c338, g2_img_dsc_76c354, g2_img_dsc_76c370, g2_img_dsc_76c38c,
    g2_img_dsc_76c3a8, g2_img_dsc_76c3c4;
/* 2.2.9.22 RAM 0x200032e0 (.data, decoded by v22922/iarinit922.py): the 25 spinner frames. */
static const void *const g2_menu_loading_frames_922[25] = {
    &g2_img_dsc_76c1e8, &g2_img_dsc_76c31c, &g2_img_dsc_76c3e0,
    &g2_img_dsc_76c3fc, &g2_img_dsc_76c418, &g2_img_dsc_76c434,
    &g2_img_dsc_76c450, &g2_img_dsc_76c46c, &g2_img_dsc_76c488,
    &g2_img_dsc_76c204, &g2_img_dsc_76c220, &g2_img_dsc_76c23c,
    &g2_img_dsc_76c258, &g2_img_dsc_76c274, &g2_img_dsc_76c290,
    &g2_img_dsc_76c2ac, &g2_img_dsc_76c2c8, &g2_img_dsc_76c2e4,
    &g2_img_dsc_76c300, &g2_img_dsc_76c338, &g2_img_dsc_76c354,
    &g2_img_dsc_76c370, &g2_img_dsc_76c38c, &g2_img_dsc_76c3a8,
    &g2_img_dsc_76c3c4,
};
typedef struct {
    const void *const *frames; /* +0x00 */
    uint32_t frame_count;      /* +0x04 */
    uint32_t period_ms;        /* +0x08 */
    uint8_t mode;              /* +0x0c 0 loop */
    uint8_t rest[19];          /* +0x0d..+0x1f zero */
} g2_menu_anim_config_922_t;   /* g2_generic_animation_config_t, 32 bytes */
_Static_assert(sizeof(g2_menu_anim_config_922_t) == 0x20u, "anim config 32 bytes");

extern void *audio_uart_page_43de82(void *parent);                        /* lv_obj_create */
extern void audio_uart_page_43dfa4(void *obj, uint32_t flag);             /* lv_obj_remove_flag */
extern void audio_uart_page_43f0e0(void *obj, int32_t x);                 /* lv_obj_set_x */
extern void audio_uart_page_43f4c0(void *obj, int32_t w, int32_t h);      /* lv_obj_set_size */
extern void audio_uart_page_44129e(void *obj, uint32_t opa, uint32_t sel); /* bg_opa */
extern void lv_obj_set_style_border_width(void *obj, int32_t v, uint32_t sel);
extern void lv_obj_set_style_outline_width(void *obj, int32_t v, uint32_t sel);
extern void lv_obj_set_style_shadow_width(void *obj, int32_t v, uint32_t sel);
extern void style_pad_all_460128(void *obj, int32_t value, uint32_t selector);
extern void *audio_uart_lv_child_get_44dce2(void *obj, int32_t index);    /* lv_obj_get_child */
extern void audio_uart_page_49942e(void *label, const char *text);       /* lv_label_set_text */
extern void audio_uart_page_44d878(void *obj);                            /* lv_obj_clean */
extern void *audio_uart_page_498668(void *parent);                        /* lv_image_create */
extern void audio_uart_page_498680(void *img, const void *src);          /* lv_image_set_src */
extern void lv_obj_center_4409fa(void *obj);                              /* lv_obj_center */
extern void audio_uart_page_4413ce(void *obj, uint32_t opa, uint32_t sel); /* image_opa */
extern void *audio_uart_page_451740(void *obj, void (*cb)(void *), uint32_t filter, void *user_data); /* lv_obj_add_event_cb */
extern void *generic_animation_create_463c68(void *parent, const g2_menu_anim_config_922_t *config);
extern void generic_animation_start_463ea6(void *anim);
extern const int32_t g2_menu_item_height; /* 50 (2.2.9.22 ROM 0x7b9644) */
extern void *g2_menu_item_objs[MENU_ITEM_MAX];

int32_t g2_menu_row_width_922;          /* RAM 0x200769c8: text width + 84, set by the level builder (later stage) */
void *g2_menu_row_status_objs_922[40];  /* RAM 0x20073470 */
void *g2_menu_row_status_imgs_922[40];  /* RAM 0x20073510 */
static const char fn_render_sub[] = "menu_render_sub_states"; /* 2.2.9.22 ROM 0x7a2560 */

/* 2.2.9.22 0x4669e4: the row's 24x24 status container, created on first use. */
void *menu_row_status_obj_4669e4(uint32_t row)
{
    void *obj;
    if (row >= 40u || g2_menu_item_objs[row] == NULL)
        return NULL;
    if (g2_menu_row_status_objs_922[row] != NULL &&
        audio_terminal_ui_object_valid_43e2ea(g2_menu_row_status_objs_922[row]) != 0u)
        return g2_menu_row_status_objs_922[row];
    obj = audio_uart_page_43de82(g2_menu_item_objs[row]);
    audio_uart_page_43f4c0(obj, 24, 24);
    audio_uart_page_43f0e0(obj, g2_menu_row_width_922 - 58);
    audio_uart_page_43f142(obj, (g2_menu_item_height - 24) / 2);
    audio_uart_page_44129e(obj, 0u, 0u);
    lv_obj_set_style_border_width(obj, 0, 0u);
    lv_obj_set_style_outline_width(obj, 0, 0u);
    lv_obj_set_style_shadow_width(obj, 0, 0u);
    style_pad_all_460128(obj, 0, 0u);
    audio_uart_page_43dfa4(obj, 16u);
    audio_uart_page_43dfa4(obj, 2u);
    g2_menu_row_status_objs_922[row] = obj;
    return obj;
}

static void menu_row_status_image_922(void *parent, int32_t row, const void *src)
{
    void *img = audio_uart_page_498668(parent);
    audio_uart_page_498680(img, src);
    lv_obj_center_4409fa(img);
    audio_uart_page_4413ce(img, (row == g2_menu_current_index) ? 0xffu : 0x20u, 0u);
    g2_menu_row_status_imgs_922[row] = img;
}

void menu_render_sub_states_466ac4(void)
{
    const g2_menu_node_922_t *open_node;
    g2_menu_sub_state_922_t *st;
    uint8_t is_switch;

    if (g2_menu_view_flag_922 == 0u || g2_menu_view_mode_922 != 1u)
        return;
    open_node = (const g2_menu_node_922_t *)(uintptr_t)g2_menu_sub_state_aux_922;
    st = menu_sub_state_get_462dd2(open_node, menu_node_is_switch_group_462d66(open_node));
    if (st == NULL)
        return;
    menu_loading_anim_stop_4669a0();
    is_switch = menu_node_is_switch_group_462d66(open_node);

    for (int32_t row = 0; row < g2_menu_item_count; row++) {
        int32_t child = row - 1;
        bool loading_here, state2_here, show_switch = false, show_mark = false;
        const g2_menu_node_922_t *row_node;
        const g2_menu_option_922_t *opt = NULL;
        void *label;
        void *slot;

        if (child < 0)
            continue;
        loading_here = st->loading == 1u && st->sel[1] == child;
        state2_here = st->loading == 2u && st->sel[1] == child;
        if (is_switch != 0u)
            show_switch = !(state2_here || loading_here);
        else
            show_mark = st->loading == 0u && st->sel[0] == child;

        row_node = (const g2_menu_node_922_t *)g2_menu_display_items[row].node;
        if (row_node != NULL && row_node->options != NULL && st->option_index < row_node->option_count)
            opt = &row_node->options[st->option_index];

        label = (g2_menu_item_objs[row] != NULL) ? audio_uart_lv_child_get_44dce2(g2_menu_item_objs[row], 1) : NULL;
        if (label != NULL) {
            const char *text = g2_menu_display_items[row].text;
            if (state2_here && opt != NULL && opt->key != NULL)
                text = audio_uart_page_45fffe(opt->key, audio_uart_page_460084(opt->key));
            audio_uart_page_49942e(label, text);
        }

        if (!(show_switch || show_mark || state2_here || loading_here)) {
            if (g2_menu_row_status_objs_922[row] != NULL &&
                audio_terminal_ui_object_valid_43e2ea(g2_menu_row_status_objs_922[row]) != 0u)
                audio_uart_page_44d878(g2_menu_row_status_objs_922[row]);
            g2_menu_row_status_imgs_922[row] = NULL;
            continue;
        }
        slot = menu_row_status_obj_4669e4((uint32_t)row);
        if (slot == NULL)
            continue;
        audio_uart_page_44d878(slot);
        g2_menu_row_status_imgs_922[row] = NULL;

        if (loading_here) {
            g2_menu_anim_config_922_t config;
            audio_uart_buffer_zero(&config, sizeof config, 0u);
            config.frames = g2_menu_loading_frames_922;
            config.frame_count = 25u;
            config.period_ms = 50u;
            config.mode = 0u;
            g2_menu_loading_anim_922 = generic_animation_create_463c68(slot, &config);
            if (g2_menu_loading_anim_922 != NULL) {
                (void)audio_uart_page_451740(g2_menu_loading_anim_922->image, menu_loading_anim_ready_cb_466970, 41u, NULL);
                generic_animation_start_463ea6(g2_menu_loading_anim_922);
            } else {
                /* 2.2.9.22 ROM 0x75a698 / 0x737f40 */
                MENU_LOG(fn_render_sub, 1u, G2_FW_SINCE(2, 3, 2, 14, 2338u, G2_FW_SINCE(2, 3, 0, 24, 2303u, G2_FW_SINCE(2, 2, 10, 10, 2281u, 2282u))), 0x04000000u, "menu: create loading animation failed (HEAP?)");
            }
        } else if (state2_here) {
            menu_row_status_image_922(slot, row, (opt != NULL && opt->icon != NULL) ? opt->icon : (const void *)&g2_img_dsc_922_79d080);
        } else if (show_switch) {
            bool on = ((st->switch_mask >> child) & 1u) != 0u;
            menu_row_status_image_922(slot, row, on ? (const void *)&g2_img_dsc_922_79c0dc : (const void *)&g2_img_dsc_922_79c0c0);
        } else {
            menu_row_status_image_922(slot, row, &g2_img_dsc_922_79b004);
        }
    }
}

/* ---- 2.2.9.22 stage M4c: sub-menu selection / switch setters ---- */
static const char fn_set_switch[] = "menu_submenu_set_switch"; /* 2.2.9.22 ROM 0x7a25c0 */
static const char fn_get_switch[] = "menu_submenu_get_switch"; /* 2.2.9.22 ROM 0x7a25d8 */

/* Drop an in-flight switch request on this sub-state (shared by 0x4688ba and 0x4688ee). */
static void menu_sub_state_drop_request_922(g2_menu_sub_state_922_t *st)
{
    if (st->loading != 0u) {
        st->loading = 0u;
        st->req_id = 0u;
        st->deadline = 0u;
        st->sel[1] = -1;
    }
}

/* 2.2.9.22 0x4688ba: select child `value` of node (sel[0] and sel[2]), then redraw. */
void menu_submenu_set_selected_4688ba(const g2_menu_node_922_t *node, int8_t value)
{
    g2_menu_sub_state_922_t *st = menu_sub_state_get_462dd2(node, 1u);
    if (st == NULL)
        return;
    menu_sub_state_drop_request_922(st);
    st->sel[0] = value;
    st->sel[2] = value;
    menu_render_sub_states_466ac4();
    menu_apply_pending_custom_463104();
}

/* 2.2.9.22 0x4688ee */
void menu_submenu_set_switch_4688ee(const g2_menu_node_922_t *node, int32_t idx, uint8_t on)
{
    g2_menu_sub_state_922_t *st;
    if (menu_node_is_switch_group_462d66(node) == 0u || idx < 0 || idx >= (int32_t)node->child_count || idx >= 8) {
        /* 2.2.9.22 ROM 0x766068 / 0x7435b4 */
        MENU_LOG(fn_set_switch, 2u, G2_FW_SINCE(2, 3, 2, 14, 3486u, G2_FW_SINCE(2, 3, 0, 24, 3345u, G2_FW_SINCE(2, 2, 10, 10, 3323u, 3324u))), 0x08400000u, "menu_submenu_set_switch: bad args (idx=%d)", idx);
        return;
    }
    st = menu_sub_state_get_462dd2(node, 1u);
    if (st == NULL)
        return;
    menu_sub_state_drop_request_922(st);
    if (on != 0u)
        st->switch_mask = (uint8_t)(st->switch_mask | (1u << idx));
    else
        st->switch_mask = (uint8_t)(st->switch_mask & ~(1u << idx));
    st->switch_mask_orig = st->switch_mask;
    menu_render_sub_states_466ac4();
    menu_apply_pending_custom_463104();
}

/* 2.2.9.22 0x4689bc */
uint8_t menu_submenu_get_switch_4689bc(const g2_menu_node_922_t *node, int32_t idx)
{
    const g2_menu_sub_state_922_t *st;
    if (menu_node_is_switch_group_462d66(node) == 0u || idx < 0 || idx >= (int32_t)node->child_count || idx >= 8) {
        /* 2.2.9.22 ROM 0x766094 / 0x7435ec */
        MENU_LOG(fn_get_switch, 2u, G2_FW_SINCE(2, 3, 2, 14, 3516u, G2_FW_SINCE(2, 3, 0, 24, 3375u, G2_FW_SINCE(2, 2, 10, 10, 3353u, 3354u))), 0x08400000u, "menu_submenu_get_switch: bad args (idx=%d)", idx);
        return 0u;
    }
    st = menu_sub_state_get_462dd2(node, 1u);
    if (st == NULL)
        return 0u;
    return (uint8_t)((st->switch_mask >> idx) & 1u);
}

/* ---- 2.2.9.22 stage M4d: switch request begin / result report ---- */
extern uint32_t lv_tick_get(void); /* 2.2.9.22 0x4790e6 */
extern int32_t audio_uart_master_display_refresh(uint32_t app_id, const void *payload,
                                                 uint16_t length, uint32_t extra); /* RequestDisplayReflash, 2.2.9.22 0x46a422 */
static const char fn_begin_loading[] = "menu_cb_begin_loading"; /* 2.2.9.22 ROM 0x7a25a8 */
static const char fn_report_result[] = "menu_report_result";    /* 2.2.9.22 ROM 0x7aa86c */

/* 2.2.9.22 0x4685ce: start a request on the focused child of the open sub-menu; returns its id (0 = none). */
uint32_t menu_cb_begin_loading_4685ce(void)
{
    int32_t child;
    g2_menu_sub_state_922_t *st;
    uint32_t req;

    if (g2_menu_view_flag_922 == 0u || g2_menu_view_mode_922 != 1u) {
        /* 2.2.9.22 ROM 0x74357c / 0x723244 */
        MENU_LOG(fn_begin_loading, 2u, G2_FW_SINCE(2, 3, 2, 14, 3381u, G2_FW_SINCE(2, 3, 0, 24, 3240u, G2_FW_SINCE(2, 2, 10, 10, 3218u, 3219u))), 0x08000000u, "menu_cb_begin_loading ignored: not in a custom submenu");
        return 0u;
    }
    child = g2_menu_current_index - 1;
    if (child < 0) {
        /* 2.2.9.22 ROM 0x7722b8 / 0x74efe0 */
        MENU_LOG(fn_begin_loading, 2u, G2_FW_SINCE(2, 3, 2, 14, 3386u, G2_FW_SINCE(2, 3, 0, 24, 3245u, G2_FW_SINCE(2, 2, 10, 10, 3223u, 3224u))), 0x08000000u, "menu_cb_begin_loading ignored: Back row");
        return 0u;
    }
    st = menu_sub_state_get_462dd2((const g2_menu_node_922_t *)(uintptr_t)g2_menu_sub_state_aux_922, 1u);
    if (st == NULL)
        return 0u;
    req = g2_menu_req_922;
    g2_menu_req_922++;
    if (g2_menu_req_922 == 0u)
        g2_menu_req_922 = 1u;
    st->sel[2] = st->sel[0];
    st->switch_mask_orig = st->switch_mask;
    st->sel[1] = (int8_t)child;
    st->loading = 1u;
    st->req_id = req;
    st->deadline = lv_tick_get() + g2_menu_timeout_ms_922;
    /* 2.2.9.22 ROM 0x7722e0 / 0x75a728 */
    MENU_LOG(fn_begin_loading, 3u, G2_FW_SINCE(2, 3, 2, 14, 3404u, G2_FW_SINCE(2, 3, 0, 24, 3263u, G2_FW_SINCE(2, 2, 10, 10, 3241u, 3242u))), 0x0c800000u, "menu begin loading: child=%d, req=%u", child, req);
    menu_render_sub_states_466ac4();
    return req;
}

/* 2.2.9.22 0x468720: report the result of request `req` to the phone (master only).
 * Payload (10 bytes, app 3): {2, req LE32, done, value, failed, node index, child}. */
void menu_report_result_468720(uint32_t req, uint8_t done, uint8_t value, uint8_t failed)
{
    uint8_t node_index = 0xffu;
    uint8_t child = 0xffu;
    uint8_t msg[10];

    if (req == 0u) {
        /* 2.2.9.22 ROM 0x78a328 / 0x76603c */
        MENU_LOG(fn_report_result, 2u, G2_FW_SINCE(2, 3, 2, 14, 3414u, G2_FW_SINCE(2, 3, 0, 24, 3273u, G2_FW_SINCE(2, 2, 10, 10, 3251u, 3252u))), 0x08000000u, "menu_item_report_*: invalid req");
        return;
    }
    if (audio_uart_device_role_get() != 1u) {
        /* 2.2.9.22 ROM 0x723288 / 0x70b458 */
        MENU_LOG(fn_report_result, 2u, G2_FW_SINCE(2, 3, 2, 14, 3449u, G2_FW_SINCE(2, 3, 0, 24, 3308u, G2_FW_SINCE(2, 2, 10, 10, 3286u, 3287u))), 0x08000000u,
                 "menu_item_report_* called on slave; ignored. Master-gate the call.");
        return;
    }
    for (int32_t i = 0; i < G2_MENU_SUB_STATES_922; i++) {
        const g2_menu_sub_state_922_t *st = &g2_menu_sub_states_922[i];
        if (st->node != NULL && st->req_id == req && st->loading == 1u) {
            node_index = menu_custom_index_of_462f58(st->node);
            if (st->sel[1] >= 0)
                child = (uint8_t)st->sel[1];
            break;
        }
    }
    audio_uart_buffer_zero(msg, sizeof msg, 0u);
    msg[0] = 2u;
    msg[1] = (uint8_t)req;
    msg[2] = (uint8_t)(req >> 8);
    msg[3] = (uint8_t)(req >> 16);
    msg[4] = (uint8_t)(req >> 24);
    msg[5] = (done != 0u) ? 1u : 0u;
    msg[6] = value;
    msg[7] = (failed != 0u) ? 1u : 0u;
    msg[8] = node_index;
    msg[9] = child;
    (void)audio_uart_master_display_refresh(3u, msg, 10u, 0u);
}

/* 2.2.9.22 0x46888c / 0x46889a / 0x4688aa: report wrappers. */
void menu_item_report_done_46888c(uint32_t req) { menu_report_result_468720(req, 1u, 0u, 0u); }
void menu_item_report_value_46889a(uint32_t req, uint8_t value) { menu_report_result_468720(req, 0u, value, 0u); }
void menu_item_report_failed_4688aa(uint32_t req, uint8_t failed) { menu_report_result_468720(req, 1u, 0u, failed); }

/* ---- 2.2.9.22 stage M4e: request deadlines ---- */
static const char fn_check_deadlines[] = "menu_check_deadlines"; /* 2.2.9.22 ROM 0x7a25f0 */

/* 2.2.9.22 0x4685ac: revert a sub-state to its pre-request selection and redraw. */
void menu_sub_state_revert_4685ac(g2_menu_sub_state_922_t *st)
{
    st->loading = 0u;
    st->sel[0] = st->sel[2];
    st->switch_mask = st->switch_mask_orig;
    st->sel[1] = -1;
    st->deadline = 0u;
    menu_render_sub_states_466ac4();
    menu_apply_pending_custom_463104();
}

/* 2.2.9.22 0x468a68: time out loading requests. A timed-out request on the open sub-menu
 * shows state 2 for 1 s, then reverts. Elsewhere it reverts at once. The aux2 callback
 * (RAM 0x200769f4) gets the request id. */
void menu_check_deadlines_468a68(void)
{
    uint32_t now = lv_tick_get();
    for (int32_t i = 0; i < G2_MENU_SUB_STATES_922; i++) {
        g2_menu_sub_state_922_t *st = &g2_menu_sub_states_922[i];
        uint32_t req;
        if (st->node == NULL || st->deadline == 0u)
            continue;
        if ((int32_t)(now - st->deadline) < 0)
            continue;
        if (st->loading != 1u) {
            if (st->loading == 2u)
                menu_sub_state_revert_4685ac(st);
            continue;
        }
        req = st->req_id;
        /* 2.2.9.22 ROM 0x78a348 / 0x772308 */
        MENU_LOG(fn_check_deadlines, 2u, G2_FW_SINCE(2, 3, 2, 14, 3558u, G2_FW_SINCE(2, 3, 0, 24, 3417u, G2_FW_SINCE(2, 2, 10, 10, 3395u, 3396u))), 0x08400000u, "menu loading timeout: req=%u", req);
        st->req_id = 0u;
        if ((uint32_t)(uintptr_t)st->node == g2_menu_sub_state_aux_922 && g2_menu_view_mode_922 == 1u) {
            st->loading = 2u;
            st->deadline = now + 1000u;
            menu_render_sub_states_466ac4();
        } else {
            st->loading = 0u;
            st->sel[0] = st->sel[2];
            st->switch_mask = st->switch_mask_orig;
            st->sel[1] = -1;
            st->deadline = 0u;
        }
        if (g2_menu_custom_aux2_922 != 0u)
            ((void (*)(uint32_t))(uintptr_t)g2_menu_custom_aux2_922)(req);
    }
    menu_apply_pending_custom_463104();
}

/* ---- 2.2.9.22 stage M4f: deferred exit action and display-off flag ---- */
extern uint32_t audio_wear_child_47432c(void);                 /* Async_GraphicsDev_Deinit_Force, 922 0x47a07c */
extern uint32_t audio_wear_child_474100(void);                 /* Async_GraphicsDev_Init_Force, 922 0x479e54 */
extern int32_t async_send_input_event_to_peers_45accc(uint16_t event, uint32_t arg0,
                                                      uint32_t arg1, uint32_t delay); /* 922 0x45d786 */
extern uint32_t audio_system_alert_command_45a8ee(uint32_t target, uint32_t payload,
                                                  uint32_t length, uint32_t value); /* AsyncRequestDisplayStartUp, 922 0x45d380 */

#if G2_FW_AT_LEAST(2, 2, 10, 10)
extern void display_fade_out_start_469f6e(void); /* generic_animation.c */
extern void display_fade_in_start_469ff4(void);  /* generic_animation.c */
#endif

uint8_t g2_menu_pending_exit_922; /* RAM 0x2007738f: 1 display off, 2 system exit notify, 3 brightness app; set by menu_inject_event */
uint8_t g2_menu_display_off_922;  /* RAM 0x20077390 */

static const char fn_pending_exit[] = "menu_run_pending_exit_action"; /* 2.2.9.22 ROM 0x78a368 */

/* 2.2.9.22 0x468b64: take and clear the pending exit action, then run it. */
void menu_run_pending_exit_action_468b64(void)
{
    uint8_t action = g2_menu_pending_exit_922;
    g2_menu_pending_exit_922 = 0u;
    if (action == 1u) {
        /* 2.2.9.22 ROM 0x7a2608 / 0x77e1dc */
        MENU_LOG(fn_pending_exit, 3u, G2_FW_SINCE(2, 3, 2, 14, 3595u, G2_FW_SINCE(2, 3, 0, 24, 3454u, G2_FW_SINCE(2, 2, 10, 10, 3432u, 3431u))), 0x0c000000u, "MENU: display off now");
#if G2_FW_AT_LEAST(2, 2, 10, 10)
        display_fade_out_start_469f6e(); /* 2.2.10.10 0x468f3c: fade to black, then power down */
#else
        (void)audio_wear_child_47432c();
#endif
        g2_menu_display_off_922 = 1u;
    } else if (action == 2u) {
        /* 2.2.9.22 ROM 0x78a388 / 0x7660c0 */
        MENU_LOG(fn_pending_exit, 3u, G2_FW_SINCE(2, 3, 2, 14, 3615u, G2_FW_SINCE(2, 3, 0, 24, 3474u, G2_FW_SINCE(2, 2, 10, 10, 3452u, 3451u))), 0x0c000000u, "MENU: send system exit notify");
        if (audio_uart_device_role_get() == 1u)
            (void)async_send_input_event_to_peers_45accc(6u, 15u, 0u, 500u);
    } else if (action == 3u) {
        if (audio_uart_device_role_get() == 1u) {
            /* 2.2.9.22 ROM 0x796898 / 0x772330 */
            MENU_LOG(fn_pending_exit, 3u, G2_FW_SINCE(2, 3, 2, 14, 3623u, G2_FW_SINCE(2, 3, 0, 24, 3482u, G2_FW_SINCE(2, 2, 10, 10, 3460u, 3459u))), 0x0c000000u, "MENU: open brightness app");
            (void)audio_system_alert_command_45a8ee(0x111u, 0u, 0u, 300u);
        }
    }
}

/* 2.2.9.22 0x468c8a */
uint8_t menu_display_off_get_468c8a(void) { return g2_menu_display_off_922; }

#if G2_FW_AT_LEAST(2, 3, 0, 24)
/* 2.3.0.24 0x46482e (new entry point; the terminal calls it from 0x604f84): the "display off
 * now" step of menu_run_pending_exit_action (2.3.0.24 0x464758) as its own function. */
void menu_display_off_46482e(void)
{
    display_fade_out_start_469f6e();
    g2_menu_display_off_922 = 1u;
}
#endif

/* 2.2.9.22 0x468c92: power the display back up and clear the flag. */
void menu_display_restore_468c92(void)
{
#if G2_FW_AT_LEAST(2, 2, 10, 10)
    display_fade_in_start_469ff4(); /* 2.2.10.10 0x469012: power up, then fade the mask out */
#else
    (void)audio_wear_child_474100();
#endif
    g2_menu_display_off_922 = 0u;
}

/* 2.2.9.22 0x468cac
 * 2.3.0.24 0x46485c, same code */
void menu_display_off_clear_468cac(void) { g2_menu_display_off_922 = 0u; }

/* ---- 2.2.9.22 stage M5c: sub-menu slide transition and enter_submenu ---- */
extern void lv_obj_delete(void *obj);
extern void audio_uart_page_43f66c(void *obj);           /* lv_obj_update_layout */
extern void menu_build_custom_level_467b34(int32_t x);

void *g2_menu_slide_old_list_922;  /* RAM 0x20076a0c: outgoing viewport, deleted when the slide ends */
/* 0x2007738a is g2_menu_anim_in_progress (shared with the focus-change animation). */
int32_t g2_menu_submenu_index_922; /* RAM 0x20076a08: top-level row of the open sub-menu */

static const char fn_enter_submenu[] = "menu_enter_submenu"; /* 2.2.9.22 ROM 0x7aa844 */

/* 2.2.9.22 0x467f84: slide anim exec cb. */
void menu_slide_exec_cb_467f84(void *obj, int32_t x)
{
    audio_uart_page_43f0e0(obj, x);
}

/* 2.2.9.22 0x467f8c: slide anim completed cb. */
void menu_slide_done_cb_467f8c(void *anim)
{
    (void)anim;
    if (g2_menu_slide_old_list_922 != NULL) {
        lv_obj_delete(g2_menu_slide_old_list_922);
        g2_menu_slide_old_list_922 = NULL;
    }
    g2_menu_anim_in_progress = 0u;
    menu_process_pending_fifo_4639bc();
}

/* 2.2.9.22 0x467fb4: rebuild the custom level and slide it in over 250 ms. Going forward the
 * new level comes in from the right and the old one leaves to the left. Going back, the
 * directions are swapped. */
void menu_slide_level_467fb4(uint8_t forward)
{
    int32_t distance = g2_menu_row_width_922;
    int32_t in_from = (forward != 0u) ? distance : -distance;
    int32_t out_to = (forward != 0u) ? -distance : distance;
    void *old_list = g2_menu_list_obj;
    void *new_list;
    g2_lv_anim_t anim_out;
    g2_lv_anim_t anim_in;

    menu_build_custom_level_467b34(in_from);
    new_list = g2_menu_list_obj;
    audio_uart_page_43f66c(g2_menu_focus_anim_obj);
    g2_menu_slide_old_list_922 = old_list;
    g2_menu_anim_in_progress = 1u;
    if (old_list != NULL) {
        audio_uart_lv_anim_init_4503d6(&anim_out);
        anim_out.var = old_list;
        audio_uart_lv_anim_values_4506ce(&anim_out, 0, out_to);
        anim_out.duration = 250;
        anim_out.exec_cb = menu_slide_exec_cb_467f84;
        anim_out.path_cb = lv_anim_path_ease_in_out;
        (void)audio_uart_lv_anim_start_450408(&anim_out);
    }
    audio_uart_lv_anim_init_4503d6(&anim_in);
    anim_in.var = new_list;
    audio_uart_lv_anim_values_4506ce(&anim_in, in_from, 0);
    anim_in.duration = 250;
    anim_in.exec_cb = menu_slide_exec_cb_467f84;
    anim_in.path_cb = lv_anim_path_ease_in_out;
    anim_in.completed_cb = menu_slide_done_cb_467f8c;
    (void)audio_uart_lv_anim_start_450408(&anim_in);
}

/* 2.2.9.22 0x468094: open the children of row index as the current custom level.
 * A switch group shows at most 8 children. */
void menu_enter_submenu_468094(int32_t index)
{
    const g2_menu_page_item_t *item;
    const g2_menu_node_922_t *children;
    int32_t count;

    if (g2_menu_view_flag_922 == 0u) {
        /* 2.2.9.22 ROM 0x75a6f8 / 0x737ff4 */
        MENU_LOG(fn_enter_submenu, 2u, G2_FW_SINCE(2, 3, 2, 14, 3228u, G2_FW_SINCE(2, 3, 0, 24, 3087u, G2_FW_SINCE(2, 2, 10, 10, 3065u, 3066u))), 0x08000000u, "menu_enter_submenu ignored: not in custom menu");
        return;
    }
    if (index < 0 || index >= g2_menu_item_count)
        return;
    item = &g2_menu_display_items[index];
    children = (const g2_menu_node_922_t *)item->children;
    count = (int32_t)item->child_count;
    if (children == NULL || count < 1)
        return;
    if (menu_node_is_switch_group_462d66((const g2_menu_node_922_t *)item->node) != 0u && count >= 9) {
        /* 2.2.9.22 ROM 0x723200 / 0x712040 */
        MENU_LOG(fn_enter_submenu, 1u, G2_FW_SINCE(2, 3, 2, 14, 3242u, G2_FW_SINCE(2, 3, 0, 24, 3101u, G2_FW_SINCE(2, 2, 10, 10, 3079u, 3080u))), 0x04800000u,
                 "menu: switch submenu %d children exceed capacity, truncate to %d", count, 8);
        count = 8;
    }
    g2_menu_submenu_index_922 = index;
    g2_menu_view_mode_922 = 1u;
    g2_menu_custom_pending_922 = (uint32_t)index; /* 0x20076a00: row to return to (0x468d8c) */
    g2_menu_sub_state_aux_922 = (uint32_t)(uintptr_t)g2_menu_display_items[index].node;
    menu_check_deadlines_468a68();
    menu_page_mutex_lock_46018e();
    menu_fill_items_from_nodes_46347c(children, count, 1u);
    menu_page_mutex_unlock_4601ea();
    g2_menu_current_index = (g2_menu_item_count >= 2) ? 1 : 0;
    g2_menu_scroll_offset = 0;
    menu_slide_level_467fb4(1u);
}

/* ---- 2.2.9.22 stage M5d: leave a sub-menu, rebuild the custom view ---- */
extern void menu_build_custom_frame_4678d4(void);
extern const int32_t *page_stack_current_45f6b4(uint32_t stack); /* NULL or app id record */
extern void *g2_menu_custom_frame_922;                           /* RAM 0x200769c4 */

/* Selected row index clamped to the list, and the first visible row for it (5 rows shown). */
static void menu_select_row_922(int32_t index)
{
    if (index < 0 || index >= g2_menu_item_count)
        index = 0;
    g2_menu_current_index = index;
    if (index < 2) {
        g2_menu_scroll_offset = 0;
    } else if (index >= g2_menu_item_count - 2) {
        g2_menu_scroll_offset = g2_menu_item_count - 5;
        if (g2_menu_scroll_offset < 0)
            g2_menu_scroll_offset = 0;
    } else {
        g2_menu_scroll_offset = index - 2;
    }
}

/* 2.3.0.24 0x46486c, same code as 2.2.10.10
 * (0x469040).
 * 2.2.9.22 0x468cc0: back from a sub-menu to the custom top level, reselect the row it was
 * opened from and slide back. */
void menu_leave_submenu_468cc0(void)
{
    if (g2_menu_view_flag_922 == 0u)
        return;
    g2_menu_view_mode_922 = 0u;
    menu_loading_anim_stop_4669a0();
    g2_menu_sub_state_aux_922 = 0u;
    menu_page_mutex_lock_46018e();
    menu_fill_custom_top_level_4635ec(g2_menu_custom_nodes_922, (int32_t)g2_menu_custom_count_922,
                                      g2_menu_custom_hide_922);
    menu_page_mutex_unlock_4601ea();
    menu_select_row_922(g2_menu_submenu_index_922);
    menu_slide_level_467fb4(0u);
}

/* 2.3.0.24 0x464938, same code as 2.2.10.10
 * (0x46910c).
 * 2.2.9.22 0x468d8c: show the custom tree if the owner's page is on top. The view is rebuilt
 * only when the menu was not already in the custom top level or a new tree was set. */
void menu_refresh_custom_468d8c(void)
{
    int32_t running = -1;
    uint8_t rebuild;

    menu_session_realign_462fb4();
    if (g2_menu_focus_anim_obj == NULL)
        return;
    if (g2_menu_pending_set_922 != 0u) {
        g2_menu_sub_state_aux_922 = 0u;
        menu_check_deadlines_468a68();
    }
    if (audio_uart_display_audio_handle != 0u) {
        const int32_t *top = page_stack_current_45f6b4(audio_uart_display_audio_handle);
        if (top != NULL)
            running = *top;
    }
    if (!(g2_menu_custom_owner_922 != 0u && g2_menu_custom_owner_922 == (uint32_t)running))
        return;
    rebuild = (g2_menu_view_flag_922 == 0u || g2_menu_view_mode_922 != 0u || g2_menu_custom_active_922 != 0u) ? 1u : 0u;
    g2_menu_view_flag_922 = 1u;
    if (rebuild == 0u)
        return;
    g2_menu_anim_in_progress = 0u;
    menu_loading_anim_stop_4669a0();
    audio_uart_page_44d878(g2_menu_focus_anim_obj);
    g2_menu_slide_old_list_922 = NULL;
    g2_menu_custom_frame_922 = NULL;
    g2_menu_view_mode_922 = 0u;
    g2_menu_submenu_index_922 = 0;
    menu_page_mutex_lock_46018e();
    menu_fill_custom_top_level_4635ec(g2_menu_custom_nodes_922, (int32_t)g2_menu_custom_count_922,
                                      g2_menu_custom_hide_922);
    menu_page_mutex_unlock_4601ea();
    g2_menu_custom_active_922 = 0u;
    menu_select_row_922((int32_t)g2_menu_custom_pending_922);
    menu_build_custom_frame_4678d4();
    menu_build_custom_level_467b34(0);
}

/* 2.2.9.22 0x468d84
 * 2.3.0.24 0x464930, same code */
void menu_refresh_custom_468d84(void)
{
    menu_refresh_custom_468d8c();
}

/* ---- 2.2.9.22 stage M5e: menu_consume_nav_intent ---- */
static const char fn_consume_nav[] = "menu_consume_nav_intent"; /* 2.2.9.22 ROM 0x7a2590 */

/* 2.2.9.22 0x4681f8: run the navigation intent left by menu_mode_set1/set2 (0x462d52/0x462d5c):
 * 1 = back out of the open sub-menu, 2 = close the menu page (master only). */
void menu_consume_nav_intent_4681f8(void)
{
    uint8_t mode = g2_menu_mode_922;
    g2_menu_mode_922 = 0u;
    if (mode == 1u) {
        if (g2_menu_view_mode_922 == 1u) {
            menu_leave_submenu_468cc0();
        } else {
            /* 2.2.9.22 ROM 0x74efac / 0x72d210 */
            MENU_LOG(fn_consume_nav, 2u, G2_FW_SINCE(2, 3, 2, 14, 3277u, G2_FW_SINCE(2, 3, 0, 24, 3136u, G2_FW_SINCE(2, 2, 10, 10, 3114u, 3115u))), 0x08000000u,
                     "menu_cb_request_back ignored: already at top level");
        }
    } else if (mode == 2u) {
        if (audio_uart_device_role_get() == 1u)
            audio_system_alert_close_464c36(3u, 0u, 0u, 0u);
    }
}

/* ---- 2.2.9.22 stage M6a: menu_apply_result ---- */
static const char fn_apply_result[] = "menu_apply_result"; /* 2.2.9.22 ROM 0x7aa858 */

/* 2.2.9.22 0x4682bc: apply a request result. The sub-state is found by req, or else by
 * (parent top-level index, child) when the ids are out of sync.
 * done != 0: a switch group sets or clears the child's bit; any other node selects the child.
 * done == 0: the row shows option err_index in state 2 for 1 s, then reverts. */
void menu_apply_result_4682bc(uint32_t req, uint8_t done, uint8_t err_index, uint8_t on,
                              uint8_t parent, uint8_t child)
{
    g2_menu_sub_state_922_t *st = NULL;

    if (req == 0u)
        return;
    for (int32_t i = 0; i < G2_MENU_SUB_STATES_922; i++) {
        if (g2_menu_sub_states_922[i].node != NULL && g2_menu_sub_states_922[i].req_id == req &&
            g2_menu_sub_states_922[i].loading == 1u) {
            st = &g2_menu_sub_states_922[i];
            break;
        }
    }
    if (st == NULL && parent != 0xffu && child != 0xffu) {
        const g2_menu_node_922_t *node = menu_custom_node_at_462f8e(parent);
        g2_menu_sub_state_922_t *cand = (node != NULL) ? menu_sub_state_get_462dd2(node, 0u) : NULL;
        if (cand != NULL && cand->loading == 1u && cand->sel[1] == (int8_t)child) {
            /* 2.2.9.22 ROM 0x6fffcc / 0x6f5b10 */
            MENU_LOG(fn_apply_result, 1u, G2_FW_SINCE(2, 3, 2, 14, 3327u, G2_FW_SINCE(2, 3, 0, 24, 3186u, G2_FW_SINCE(2, 2, 10, 10, 3164u, 3165u))), 0x05000000u,
                     "menu token desync: bcast req=%u, local req=%u (parent=%u child=%u), recovered by index",
                     req, cand->req_id, parent, child);
            st = cand;
        }
    }
    if (st == NULL) {
        /* 2.2.9.22 ROM 0x71208c / 0x700024 */
        MENU_LOG(fn_apply_result, 1u, G2_FW_SINCE(2, 3, 2, 14, 3333u, G2_FW_SINCE(2, 3, 0, 24, 3192u, G2_FW_SINCE(2, 2, 10, 10, 3170u, 3171u))), 0x04c00000u,
                 "menu result dropped: req=%u, no matching LOADING slot (parent=%u child=%u)", req, parent, child);
        return;
    }
    if (done != 0u) {
        if (menu_node_is_switch_group_462d66(st->node) != 0u) {
            if (on != 0u)
                st->switch_mask = (uint8_t)(st->switch_mask | (1u << st->sel[1]));
            else
                st->switch_mask = (uint8_t)(st->switch_mask & ~(1u << st->sel[1]));
            /* 2.2.9.22 ROM 0x765fb8 / 0x743544 */
            MENU_LOG(fn_apply_result, 3u, G2_FW_SINCE(2, 3, 2, 14, 3346u, G2_FW_SINCE(2, 3, 0, 24, 3205u, G2_FW_SINCE(2, 2, 10, 10, 3183u, 3184u))), 0x0c800000u, "menu result: switch success, child=%d on=%d",
                     st->sel[1], on);
        } else {
            st->sel[0] = st->sel[1];
            /* 2.2.9.22 ROM 0x77e1b8 / 0x765fe4 */
            MENU_LOG(fn_apply_result, 3u, G2_FW_SINCE(2, 3, 2, 14, 3349u, G2_FW_SINCE(2, 3, 0, 24, 3208u, G2_FW_SINCE(2, 2, 10, 10, 3186u, 3187u))), 0x0c400000u, "menu result: success, checked=%d", st->sel[0]);
        }
        st->loading = 0u;
        st->sel[1] = -1;
        st->req_id = 0u;
        st->deadline = 0u;
    } else {
        st->option_index = err_index;
        st->loading = 2u;
        st->deadline = lv_tick_get() + 1000u;
        st->req_id = 0u;
        /* 2.2.9.22 ROM 0x78a308 / 0x766010 */
        MENU_LOG(fn_apply_result, 3u, G2_FW_SINCE(2, 3, 2, 14, 3360u, G2_FW_SINCE(2, 3, 0, 24, 3219u, G2_FW_SINCE(2, 2, 10, 10, 3197u, 3198u))), 0x0c400000u, "menu result: fail, err_index=%d", err_index);
    }
    menu_render_sub_states_466ac4();
    menu_apply_pending_custom_463104();
}
#endif /* G2_FW_AT_LEAST(2, 2, 9, 22) */
