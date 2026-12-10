/* Navigation UI page message handler, stock
 * D:\01_workspace\s200_ap510b_iar_git\app\gui\navigation\navigation_ui.c
 * (log tag "navigation.ui", stock function navigation_ui_reflash_page_handler,
 * source lines 0x845..0xb5c). Native 0x549c24..0x54c245 including its
 * interleaved literal pools, trailing pool 0x54c248..0x54c267. headless-decomp splits the "unknown navigation_ui_state"
 * tail (0x54c1f2) and the shared epilogue (0x54c240) into separate rows, both
 * are part of this function.
 *
 * Every page message is [cmd u8][input u8][value int32 LE]. The handler first
 * re-arms the heartbeat counter, answers heartbeats, then dispatches on the
 * page state at RAM 0x20074fed. Within a state the stock code is a chain of
 * independent `if (cmd == ...)` tests (not else-if) and that chain is kept:
 * in state 1 every command other than 0xf4 also reaches the final
 * "unknown cmd" log. */
#include <stdint.h>
#include <stddef.h>
#include "g2_ui_common_api.h"

/* ---- page messages ---- */
#define NAV_CMD_HEARTBEAT            0x00u
#define NAV_CMD_LOCATION_LIST        0x02u
#define NAV_CMD_NONE_LOCATION_LIST   0x03u
#define NAV_CMD_ERROR_INFO           0x06u
#define NAV_CMD_BASIC_INFO           0x07u
#define NAV_CMD_MINI_MAP_FILE        0x08u
#define NAV_CMD_MAX_MAP_FILE         0x09u
#define NAV_CMD_RECALCULATING        0x0au
#define NAV_CMD_COMPLETE             0x0bu
#define NAV_CMD_EXIT                 0x0cu
#define NAV_CMD_HEARTBEAT_TIMEOUT    0xf0u
#define NAV_CMD_INPUT                0xf2u
#define NAV_CMD_COMMON_TIMEOUT       0xf3u
#define NAV_CMD_SYSTEM_EXIT          0xf4u
#define NAV_CMD_FORCE_CALIBRATION    0xf5u
#define NAV_CMD_BMP_FORCE_SYNC       0xf6u
#define NAV_CMD_CALIBRATION_COMPLETE 0xf7u

/* input byte of NAV_CMD_INPUT */
#define NAV_INPUT_CLICK       0x0au
#define NAV_INPUT_COMPASS     0x41u
#define NAV_INPUT_SCROLL_UP   0x44u
#define NAV_INPUT_SCROLL_DOWN 0x45u
#define NAV_INPUT_DOUBLE_CLICK 0x48u

/* navigation_ui_state (RAM 0x20074fed) */
#define NAV_STATE_IDLE          0u
#define NAV_STATE_ROUTE_LOADING 1u
#define NAV_STATE_LOCATION_LIST 2u
#define NAV_STATE_EXIT_PAGE     4u
#define NAV_STATE_MAP           5u
#define NAV_STATE_7             7u  /* never entered from this handler */
#define NAV_STATE_BREAK_EXIT    8u
#define NAV_STATE_MODE_SELECT   9u
#define NAV_STATE_CALIBRATE     10u

#define NAV_APP_ID            8u        /* fade-out / system close / display reflash id */
#define NAV_EXIT_RECORD_KEY   0x40102u  /* usage record key, shared with EvenHub */
#define NAV_HEARTBEAT_RELOAD  20u
#define NAV_EXIT_COUNTDOWN    0xf0u
#define NAV_MODE_WALK         1u
#define NAV_MODE_BIKE         2u
#define LV_OBJ_FLAG_HIDDEN    1u
#define LV_SIZE_CONTENT       0x3fffffff
#define LV_ALIGN_CENTER       9u
#define LV_LABEL_LONG_WRAP    0u
#define LV_TEXT_ALIGN_CENTER  2u

/* Usage record {app, reason}: reason 1 system exit, 2 normal/error exit,
 * 3 heartbeat timeout. Stock keeps one 8-byte ROM initialiser per call site
 * (0x78dd64..0x78de13). */
typedef struct {
    uint32_t app;    /* +0x0 always 4 */
    uint32_t reason; /* +0x4 */
} g2_nav_exit_record_t;
_Static_assert(sizeof(g2_nav_exit_record_t) == 8u, "stock record is 8 bytes");

#define NAV_MAX_LOCATIONS 20
#define NAV_MINI_MAP_SIZE 18000u     /* 0x4650 */
#define NAV_MAX_MAP_SIZE 60000u      /* 0xea60 */

/* The three record types below are copied from ui/a-49-navigation-ui
 * (same TU, same RAM objects). */
typedef struct {
    uint32_t count;                               /* +0x000 */
    uint8_t header_04[2];                         /* +0x004 */
    char name[NAV_MAX_LOCATIONS][0x40];           /* +0x006 */
    uint8_t reserved_506[2];                      /* +0x506 */
    uint32_t icon_type[NAV_MAX_LOCATIONS];        /* +0x508 1 / 2 / other */
    uint8_t reserved_558[4];                      /* +0x558 (stock clears 0x55c bytes) */
} g2_navigation_location_list_t;
_Static_assert(sizeof(g2_navigation_location_list_t) == 0x55c, "location list");

typedef struct {
    uint8_t valid;                 /* +0x000 */
    uint8_t reserved_01[3];
    uint32_t field_04;             /* +0x004 */
    char distance[0x40];           /* +0x008 */
    char road_name[0x40];          /* +0x048 */
    char spend_time[0x40];         /* +0x088 */
    char remain_distance[0x40];    /* +0x0c8 */
    char eta_time[0x40];           /* +0x108 */
    char speed[0x40];              /* +0x148 */
    uint32_t navigate_work_method; /* +0x188 */
} g2_navigation_info_t;
_Static_assert(sizeof(g2_navigation_info_t) == 0x18c, "navigation info record");
#if G2_FW_AT_LEAST(2, 2, 10, 10)
/* 2.2.10.10 staging record at RAM 0x2037bdd0 (0x194 bytes; stock memsets at 0x5606c2, 0x56402e, 0x56776e and
 * 0x5a2874): the basic info record plus the pb tag 10 map reflash index (data handler 0x5a2928). */
typedef struct {
    g2_navigation_info_t base;     /* +0x000 */
    uint8_t has_index;             /* +0x18c */
    uint8_t reserved_18d[3];
    uint32_t index;                /* +0x190 */
} g2_navigation_info_staging_t;
_Static_assert(sizeof(g2_navigation_info_staging_t) == 0x194, "navigation info staging record");
#else
typedef g2_navigation_info_t g2_navigation_info_staging_t;
#endif

typedef struct {
    g2_navigation_info_t info;                 /* +0x0000 */
    uint8_t mini_map_ready;                    /* +0x018c */
    uint8_t reserved_18d[3];
    uint32_t mini_map_size;                    /* +0x0190 */
    uint32_t mini_map_compress_mode;           /* +0x0194 */
    uint8_t reserved_198[4];
    uint8_t mini_map_data[NAV_MINI_MAP_SIZE];  /* +0x019c */
    uint8_t reserved_47ec;                     /* +0x47ec */
    uint8_t max_map_ready;                     /* +0x47ed */
    uint8_t reserved_47ee[2];
    uint32_t max_map_size;                     /* +0x47f0 */
    uint32_t max_map_compress_mode;            /* +0x47f4 */
    uint8_t max_map_data[NAV_MAX_MAP_SIZE];    /* +0x47f8 */
#if G2_FW_AT_LEAST(2, 2, 10, 10)
    /* 2.2.10.10: basic info pb tag 10 (map reflash index), copied in by
     * navigation_ui_sync_navigation_info 0x56401a; the record memset is 0x13260 (0x5606f2). */
    uint8_t basic_info_has_index;              /* +0x13258 */
    uint8_t reserved_13259[3];
    uint32_t basic_info_index;                 /* +0x1325c */
#endif
} g2_navigation_ui_data_t;
_Static_assert(offsetof(g2_navigation_ui_data_t, mini_map_ready) == 0x18c, "mini map flag");
_Static_assert(offsetof(g2_navigation_ui_data_t, max_map_ready) == 0x47ed, "max map flag");
_Static_assert(sizeof(g2_navigation_ui_data_t) == G2_FW_SINCE(2, 2, 10, 10, 0x13260, 0x13258), "navigation ui record");

/* generic_animation handle (ui/a-10-generic-animation); only the image is read. */
typedef struct {
    void *image; /* +0x00 lv_image */
} g2_generic_animation_t;

/* ---- logging ---- */
extern uint32_t audio_log_flags(void);                                       /* 0x43d0ce */
extern void audio_log_extended(uint8_t, const char *, const char *, const char *, uint32_t,
                               const char *, ...);                           /* 0x43d574 */
extern uint32_t compress_log_output(uint32_t, const char *, const char *, ...); /* 0x43ce9e */

/* ---- runtime / RTOS ---- */
extern void *aeabi_memset_43c0e4(void *dst, uint32_t len, int32_t value);
extern uint32_t g2_log_module_length(const char *text);                      /* 0x44a43c strlen */
extern int32_t g2_audio_dump_snprintf(char *dst, uint32_t size, const char *format, ...); /* 0x44b728 */
extern int32_t osMutexAcquire(void *mutex, uint32_t timeout);                /* 0x4497b6 */
extern int32_t osMutexRelease(void *mutex);                                  /* 0x44981c */

/* ---- LVGL ---- */
extern void audio_uart_page_43ded4(void *obj, uint32_t flag);                /* lv_obj_add_flag */
extern void audio_uart_page_43dfa4(void *obj, uint32_t flag);                /* lv_obj_remove_flag */
extern uint32_t audio_uart_lv_obj_has_flag_43e0e0(void *obj, uint32_t flag); /* lv_obj_has_flag */
extern uint32_t audio_terminal_ui_object_valid_43e2ea(void *obj);            /* lv_obj_is_valid */
extern void audio_uart_page_43f506(void *obj, int32_t w);                    /* lv_obj_set_width */
extern void audio_uart_page_43f568(void *obj, int32_t h);                    /* lv_obj_set_height */
extern void audio_uart_page_43f6ac(void *obj, uint32_t align);               /* lv_obj_set_align */
extern void audio_uart_page_invalidate_440656(void *obj);                    /* lv_obj_invalidate */
extern void audio_uart_page_44143e(void *obj, const void *font, uint32_t sel); /* text_font */
extern void audio_uart_page_44145a(void *obj, uint32_t align, uint32_t sel); /* text_align */
extern void audio_uart_page_44d878(void *obj);                               /* lv_obj_clean */
extern void audio_uart_page_498680(void *image, const void *src);            /* lv_image_set_src */
extern void *audio_uart_page_499416(void *parent);                           /* lv_label_create */
extern void audio_uart_page_49942e(void *label, const char *text);           /* lv_label_set_text */
extern void audio_uart_page_layout_499678(void *label, uint32_t mode);       /* lv_label_set_long_mode */

/* ---- product UI services ---- */
extern uint32_t audio_uart_page_460084(const char *key);                     /* i18n index of key */
extern const char *audio_uart_page_45fffe(const char *key, uint32_t index);  /* localized text */
extern void generic_animation_destroy_463e1c(g2_generic_animation_t *anim, uint8_t delete_image);
extern void generic_animation_set_frame_463f5c(g2_generic_animation_t *anim, uint32_t frame);
extern uint32_t generic_animation_get_frame_463fa4(const g2_generic_animation_t *anim);
extern void Common_Fadeout_Anim_Start_4641b6(void *object, uint32_t app);
extern uint32_t audio_uart_master_display_refresh(uint32_t app, const void *data, uint16_t len,
                                                  uint32_t flags);           /* 0x464bb2 */
extern void system_close_page_factory_0046ae9c(uint32_t style, int32_t app_id);
extern void audio_uart_ring_wear_persist_48eb32(uint32_t key, uint32_t length, const void *payload);
extern uint32_t audio_uart_service_mode(void);                               /* 0x45a570, 1 = master */
extern uint32_t semantic_get_flag_20074fdc(void);                            /* compass calibrated */

/* ---- navigation_data_handler.c senders (TSV names) ---- */
extern void navigation_send_type_0_shared(uint8_t input);                    /* 0x586938 */
extern void navigation_send_type_1_shared(uint8_t input, uint32_t arg);      /* 0x587240 */
extern void navigation_send_type_4_allocating(uint32_t kind, const char *name, uint32_t name_len,
                                              uint32_t location_index, uint8_t mode); /* 0x586d64 */
extern void navigation_send_type_6_shared(uint8_t input, uint32_t arg);      /* 0x586a30 */
extern void navigation_send_type_7_shared(uint8_t input, uint32_t arg);      /* 0x586c20 */
extern void navigation_send_type_10_shared(uint8_t input, uint32_t arg);     /* 0x586aac */
extern void navigation_send_type_11_shared(uint8_t input, uint32_t arg);     /* 0x586b28 */
extern void navigation_send_type_12_shared(uint8_t input, uint32_t arg);     /* 0x586ba4 */
extern void navigation_send_type_14_allocating(uint32_t container_b);        /* 0x586f14 2 show, 1 hide */
extern void navigation_send_type_15_allocating(int32_t heading);             /* 0x58705c */
extern int32_t navigation_send_type_16_allocating(void);                     /* 0x5867fc */
extern void navigation_send_type_17_allocating(void);                        /* 0x5866c0 */

/* ---- navigation_ui.c rows defined in ui/a-48-navigation-ui and ui/a-49-navigation-ui ---- */
extern int32_t StartIMUCompassFunc_5455e4(void);
extern int32_t navigation_set_max_map_data_5458a2(void *img, const uint8_t *bmp);
extern void navigation_ui_update_map_texts_5464b8(void);
extern int32_t navigation_ui_create_calibrate_compass_page_546620(void);
extern int32_t navigation_ui_create_map_page_54692c(void);
extern void navigation_ui_create_break_exit_page_5476e4(void);
extern void navigation_ui_create_method_switch_exit_page_55f704(void); /* 2.2.9.22 */
extern void navigation_ui_create_none_location_list_page_5477ac(void);
extern void navigation_ui_startup_failed_exit_page_54787c(uint32_t reason);
extern void navigation_ui_completed_exit_page_5479c8(void);
extern void navigation_show_container_B_thunk_54853a(void);
extern void navigation_hide_container_B_thunk_548542(void);
extern int32_t navigation_ui_create_location_list_page_5485c4(void);
extern int32_t navigation_ui_create_mode_list_page_548b98(void);
extern void navigation_ui_sync_navigation_info_5495a8(void);
extern void store_mini_map_data_549708(void);
extern void store_max_map_data_549994(void);
/* navigation_ui.c rows not yet reconstructed (stock names from their log records). */
extern void navigation_inject_event_54cfd0(uint8_t event);
extern void mode_inject_event_54e1a8(uint8_t event);
extern int32_t navigation_update_rotated_img_54e660(void *img, const uint8_t *bmp, int32_t w,
                                                    int32_t h, int32_t angle, uint32_t bpp);

/* ---- RAM state (names shared with a-48 / a-49 where they exist) ---- */
extern uint32_t g2_nav_var_20002cfc;                       /* RAM 0x20002cfc (.data) heartbeat counter */
extern char g2_nav_temp_buf_200705ec[0x100];               /* RAM 0x200705ec */
extern const void *audio_uart_ring_primary_head_cell;      /* RAM 0x200746dc: active lv_font_t * */
extern void *g2_navigation_page_root_20074718;             /* RAM 0x20074718 */
extern void *g2_navigation_mutex;                          /* RAM 0x2007471c */
extern uint32_t g2_nav_fadeout_pending_2007472c;           /* RAM 0x2007472c */
extern g2_ui_fifo_t *g2_nav_event_fifo_20074734;           /* RAM 0x20074734 map page events */
extern g2_ui_fifo_t *g2_nav_list_event_fifo_20074738;      /* RAM 0x20074738 list page events */
extern uint32_t g2_nav_container_b_shown_2007473c;         /* RAM 0x2007473c */
extern uint32_t g2_nav_var_20074748;                       /* RAM 0x20074748 exit countdown 0xf0 */
extern uint32_t g2_nav_var_2007474c;                       /* RAM 0x2007474c exit page active */
extern g2_generic_animation_t *g2_nav_calibrate_anim_20074750; /* RAM 0x20074750 */
extern uint32_t g2_nav_var_20074754;                       /* RAM 0x20074754 selected location index */
extern uint32_t g2_nav_var_20074758;                       /* RAM 0x20074758 */
extern void *g2_nav_max_map_img_2007477c;                  /* RAM 0x2007477c */
extern void *g2_nav_b_loading_label_20074780;              /* RAM 0x20074780 */
extern void *g2_nav_container_c_200747c8;                  /* RAM 0x200747c8 recalculating layer */
extern void *g2_nav_a_compass_img_200747e8;                /* RAM 0x200747e8 */
extern void *g2_nav_a_loading_label_200747ec;              /* RAM 0x200747ec */
extern uint32_t g2_nav_compass_enabled_20074808;           /* RAM 0x20074808 */
extern int32_t g2_nav_compass_heading_2007480c;            /* RAM 0x2007480c degrees */
extern int32_t g2_nav_compass_heading_last_20074810;       /* RAM 0x20074810 */
extern uint8_t g2_nav_flag_20074fe7;                       /* RAM 0x20074fe7 selected mode 1 walk / 2 bike */
extern uint8_t g2_navigation_location_animating_20074fe8;  /* RAM 0x20074fe8 */
extern uint8_t g2_navigation_mode_animating_20074fe9;      /* RAM 0x20074fe9 */
extern uint8_t g2_nav_animation_running_20074fec;          /* RAM 0x20074fec */
extern uint8_t g2_navigation_ui_state_20074fed;            /* RAM 0x20074fed */
extern uint8_t g2_nav_compass_shown_20074fee;              /* RAM 0x20074fee */
extern uint8_t g2_nav_buf_200f4784[0x40];                  /* RAM 0x200f4784 selected location name */
#include "../a-48-navigation-ui/navigation_session_buffers.h"
extern g2_navigation_location_list_t g2_navigation_location_list_20376c38; /* RAM 0x20376c38 (0x55c cleared) */
extern g2_navigation_info_staging_t g2_navigation_info_staging_2037bdd0;       /* RAM 0x2037bdd0 */

static const char module_tag[] = "navigation.ui"; /* ROM 0x787ab0 */
static const char fmt_two_lines[] = "%s\n%s"; /* ROM 0x78dd5c */
static const char fn_reflash[] = "navigation_ui_reflash_page_handler"; /* ROM 0x756ef4 */
static const char id_loading_bike[] = "ID_NAVIGATE_LOADING_BIKE_ROUTE_TO"; /* ROM 0x756f3c */
static const char id_loading_walk[] = "ID_NAVIGATE_LOADING_WALK_ROUTE_TO"; /* ROM 0x756f18 */
static const char msg_anim_running_push[] = "animation running,push event to fifo"; /* ROM 0x74b98c */
static const char msg_anim_running_push_s[] = "[navigation.ui]animation running,push event to fifo"; /* ROM 0x72b1c8 */
static const char msg_basic_info[] = "navigation_ui_reflash_page_handler: receive basic info"; /* ROM 0x720788 */
static const char msg_basic_info_clear_label[] = "navigation_ui_reflash_page_handler: receive basic info,clear redirection label"; /* ROM 0x6ee9b8 */
static const char msg_basic_info_clear_label_s[] = "[navigation.ui]navigation_ui_reflash_page_handler: receive basic info,clear redirection label"; /* ROM 0x6ddf54 */
static const char msg_basic_info_s[] = "[navigation.ui]navigation_ui_reflash_page_handler: receive basic info"; /* ROM 0x6fb924 */
static const char msg_bmp_force_sync_cmd[] = "navigation_ui_reflash_page_handler: receive bmp force sync cmd"; /* ROM 0x70d124 */
static const char msg_bmp_force_sync_cmd_s[] = "[navigation.ui]navigation_ui_reflash_page_handler: receive bmp force sync cmd"; /* ROM 0x6ee918 */
static const char msg_calibration_complete[] = "navigation_ui_reflash_page_handler: receive compass calibration complete"; /* ROM 0x6f4a2c */
static const char msg_calibration_complete_s[] = "[navigation.ui]navigation_ui_reflash_page_handler: receive compass calibration complete"; /* ROM 0x6e4590 */
static const char msg_clicked_event[] = "navigation_ui_reflash_page_handler: receive clicked event"; /* ROM 0x71681c */
static const char msg_clicked_event_s[] = "[navigation.ui]navigation_ui_reflash_page_handler: receive clicked event"; /* ROM 0x6f4948 */
static const char msg_cmd_input_value[] = "navigation_ui_reflash_page_handler: receive cmd: %d,input_value: %d"; /* ROM 0x7040a4 */
static const char msg_cmd_input_value_s[] = "[navigation.ui]navigation_ui_reflash_page_handler: receive cmd: %d,input_value: %d"; /* ROM 0x6e8d7c */
static const char msg_common_timeout_exit[] = "navigation_ui_reflash_page_handler: receive common timeout exit"; /* ROM 0x70d1a4 */
static const char msg_common_timeout_exit_s[] = "[navigation.ui]navigation_ui_reflash_page_handler: receive common timeout exit"; /* ROM 0x6eea58 */
static const char msg_compass_event[] = "navigation_ui_reflash_page_handler: receive compass event"; /* ROM 0x716984 */
static const char msg_compass_event_s[] = "[navigation.ui]navigation_ui_reflash_page_handler: receive compass event"; /* ROM 0x6f4b10 */
static const char msg_create_map_page[] = "navigation_ui_reflash_page_handler: create map page,jump to map disp page"; /* ROM 0x6f4ba8 */
static const char msg_create_map_page_s[] = "[navigation.ui]navigation_ui_reflash_page_handler: create map page,jump to map disp page"; /* ROM 0x6e0e14 */
static const char msg_error_info_msg[] = "navigation_ui_reflash_page_handler: receive error info msg"; /* ROM 0x716948 */
static const char msg_error_info_msg_s[] = "[navigation.ui]navigation_ui_reflash_page_handler: receive error info msg"; /* ROM 0x6f4ac4 */
static const char msg_fifo_create_failed[] = "navigation_ui_startup_page_create: Failed to create event FIFO"; /* ROM 0x70cee4 */
static const char msg_fifo_create_failed_s[] = "[navigation.ui]navigation_ui_startup_page_create: Failed to create event FIFO"; /* ROM 0x6ee648 */
static const char msg_force_calib_ret[] = "navigation_data_handler send force update compass calibration to UI: ret = %d\n"; /* ROM 0x6ee8c8 */
static const char msg_force_calib_ret_s[] = "[navigation.ui]navigation_data_handler send force update compass calibration to UI: ret = %d\n"; /* ROM 0x6ddef4 */
static const char msg_force_calibration[] = "navigation_ui_reflash_page_handler: receive force update compass calibration"; /* ROM 0x6ee968 */
static const char msg_force_calibration_s[] = "[navigation.ui]navigation_ui_reflash_page_handler: receive force update compass calibration"; /* ROM 0x6e0db8 */
static const char msg_heartbeat_cmd[] = "navigation_ui_reflash_page_handler: receive heartbeat cmd"; /* ROM 0x7167e0 */
static const char msg_heartbeat_cmd_s[] = "[navigation.ui]navigation_ui_reflash_page_handler: receive heartbeat cmd"; /* ROM 0x6f48fc */
static const char msg_heartbeat_timeout[] = "navigation_ui_reflash_page_handler: receive heartbeat timeout"; /* ROM 0x70d024 */
static const char msg_heartbeat_timeout_s[] = "[navigation.ui]navigation_ui_reflash_page_handler: receive heartbeat timeout"; /* ROM 0x6ee7d8 */
static const char msg_hide_container_b[] = "navigation_ui_reflash_page_handler: hide container B"; /* ROM 0x7205c8 */
static const char msg_hide_container_b_s[] = "[navigation.ui]navigation_ui_reflash_page_handler: hide container B"; /* ROM 0x703f94 */
static const char msg_input_event[] = "navigation_ui_reflash_page_handler: receive input event"; /* ROM 0x720750 */
static const char msg_input_event_s[] = "[navigation.ui]navigation_ui_reflash_page_handler: receive input event"; /* ROM 0x6fb894 */
#if !G2_FW_AT_LEAST(2, 2, 9, 22) /* 2.2.9.22 logs "bad packet (len=%d)" instead */
static const char msg_length_is_0[] = "navigation_ui_reflash_page_handler: length is 0"; /* ROM 0x735ad4 */
static const char msg_length_is_0_s[] = "[navigation.ui]navigation_ui_reflash_page_handler: length is 0"; /* ROM 0x70cfa4 */
#endif
static const char msg_location_select[] = "navigation_notify_location_select_index_cmd: navigation_select_location_name=%s, navigation_select_location_index=%d, navigation_select_mode_index=%d"; /* ROM 0x6d38e8 */
static const char msg_location_select_s[] = "[navigation.ui]navigation_notify_location_select_index_cmd: navigation_select_location_name=%s, navigation_select_location_index=%d, navigation_select_mode_index=%d"; /* ROM 0x6d2a78 */
static const char msg_max_map_file[] = "navigation_ui_reflash_page_handler: receive max map file"; /* ROM 0x71690c */
static const char msg_max_map_file_s[] = "[navigation.ui]navigation_ui_reflash_page_handler: receive max map file"; /* ROM 0x6fb8dc */
static const char msg_mini_map_file[] = "navigation_ui_reflash_page_handler: receive mini map file"; /* ROM 0x7168d0 */
static const char msg_mini_map_file_s[] = "[navigation.ui]navigation_ui_reflash_page_handler: receive mini map file"; /* ROM 0x6f4a78 */
static const char msg_mode_select_clicked_event[] = "NAVIGATION_MODE_SELECT_PAGE: receive clicked event"; /* ROM 0x72b230 */
static const char msg_mode_select_clicked_event_s[] = "[navigation.ui]NAVIGATION_MODE_SELECT_PAGE: receive clicked event"; /* ROM 0x7040e8 */
static const char msg_mode_select_input_event[] = "NAVIGATION_MODE_SELECT_PAGE: receive input event"; /* ROM 0x72b1fc */
static const char msg_mode_select_input_event_s[] = "[navigation.ui]NAVIGATION_MODE_SELECT_PAGE: receive input event"; /* ROM 0x70d0e4 */
static const char msg_navigation_complete[] = "navigation_ui_reflash_page_handler: receive navigation complete cmd"; /* ROM 0x70412c */
static const char msg_navigation_complete_s[] = "[navigation.ui]navigation_ui_reflash_page_handler: receive navigation complete cmd"; /* ROM 0x6e8dd0 */
static const char msg_none_location_list[] = "navigation_ui_reflash_page_handler: receive none location list"; /* ROM 0x70cfe4 */
static const char msg_none_location_list_s[] = "[navigation.ui]navigation_ui_reflash_page_handler: receive none location list"; /* ROM 0x6ee788 */
static const char msg_recalculating[] = "navigation_ui_reflash_page_handler: receive recalculating location start cmd"; /* ROM 0x6eea08 */
static const char msg_recalculating_s[] = "[navigation.ui]navigation_ui_reflash_page_handler: receive recalculating location start cmd"; /* ROM 0x6e0e70 */
static const char msg_scroll_down_event[] = "navigation_ui_reflash_page_handler: receive scroll down event"; /* ROM 0x70d0a4 */
static const char msg_scroll_down_event_s[] = "[navigation.ui]navigation_ui_reflash_page_handler: receive scroll down event"; /* ROM 0x6ee878 */
static const char msg_scroll_up_event[] = "navigation_ui_reflash_page_handler: receive scroll up event"; /* ROM 0x716858 */
static const char msg_scroll_up_event_s[] = "[navigation.ui]navigation_ui_reflash_page_handler: receive scroll up event"; /* ROM 0x6f4994 */
static const char msg_show_container_b[] = "navigation_ui_reflash_page_handler: show container B"; /* ROM 0x720590 */
static const char msg_show_container_b_s[] = "[navigation.ui]navigation_ui_reflash_page_handler: show container B"; /* ROM 0x703f50 */
static const char msg_system_exit_notify[] = "navigation_ui_reflash_page_handler: receive system exit notify"; /* ROM 0x70d064 */
static const char msg_system_exit_notify_s[] = "[navigation.ui]navigation_ui_reflash_page_handler: receive system exit notify"; /* ROM 0x6ee828 */
static const char msg_temp_buf_loading_string[] = "temp_buf_loading_string: %s"; /* ROM 0x76e788 */
static const char msg_temp_buf_loading_string_s[] = "[navigation.ui]temp_buf_loading_string: %s"; /* ROM 0x740600 */
static const char msg_ui_state[] = "navigation_ui_state: %d"; /* ROM 0x779994 */
static const char msg_ui_state_s[] = "[navigation.ui]navigation_ui_state: %d"; /* ROM 0x74b964 */
static const char msg_unknown_cmd[] = "navigation_ui_reflash_page_handler: receive unknown cmd: %d"; /* ROM 0x716894 */
static const char msg_unknown_cmd_s[] = "[navigation.ui]navigation_ui_reflash_page_handler: receive unknown cmd: %d"; /* ROM 0x6f49e0 */
static const char msg_unknown_state[] = "unknown navigation_ui_state: %d"; /* ROM 0x7626f0 */
static const char msg_unknown_state_s[] = "[navigation.ui]unknown navigation_ui_state: %d"; /* ROM 0x735b04 */
static const char msg_update_compass_value[] = "navigation_ui_reflash_page_handler: update compass value: %d"; /* ROM 0x70d164 */
static const char msg_update_compass_value_s[] = "[navigation.ui]navigation_ui_reflash_page_handler: update compass value: %d"; /* ROM 0x6f4b5c */
static const char msg_update_rotated_img[] = "navigation_ui_reflash_page_handler: update rotated img"; /* ROM 0x7207c0 */
static const char msg_update_rotated_img_s[] = "[navigation.ui]navigation_ui_reflash_page_handler: update rotated img"; /* ROM 0x6fb96c */
static const char source_file[] = G2_STOCK_ROOT "\\app\\gui\\navigation\\navigation_ui.c"; /* ROM 0x6fb6e4 */

/* Stock log macro expansion: full record when flag bit 1 is set, compressed
 * record (the "[navigation.ui]" twin, `name##_s`) when bit 0 or bit 2 is set. */
#define NAV_LOG(level, line, cflags, name, ...)                                                   \
    do {                                                                                          \
        if ((audio_log_flags() & 2u) != 0u)                                                       \
            audio_log_extended((level), module_tag, source_file, fn_reflash, (line), name,        \
                               ##__VA_ARGS__);                                                    \
        if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)                     \
            (void)compress_log_output((cflags), name##_s, name##_s, ##__VA_ARGS__);              \
    } while (0)

static void nav_write_exit_record(uint32_t reason)
{
    const g2_nav_exit_record_t record = {4u, reason};
    audio_uart_ring_wear_persist_48eb32(NAV_EXIT_RECORD_KEY, 2u, &record);
}

#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* ---- 2.2.9.22 navigation_ui.c exit request (new, 0x55d338..0x55d4d6) ----
 * Every handler exit goes through navigation_ui_request_exit, which owns the fade-out-pending flag (a second
 * request is dropped) and, on the master, first stops a foreground app other than 4 / 7. The handler no longer
 * sets the flag itself. */
extern uint32_t audio_get_running_app_ids(uint32_t *background, uint32_t *foreground); /* 922 0x445074 */
extern int32_t audio_uart_master_display_stop(uint32_t app, uint32_t payload, uint32_t length,
                                              uint32_t context);                       /* 922 0x46a4a6 */
extern void audio_uart_display_audio_reset_441488(void *obj, uint32_t opa, uint32_t sel); /* style opa, 922 0x441bcc */
extern uint8_t audio_uart_device_role_get(void);                                       /* 922 0x45cfdc, 1 = master */
static const char fn_start_exit_fadeout[] = "navigation_ui_start_exit_fadeout"; /* ROM 0x77e3f8 */
static const char fn_request_exit[] = "navigation_ui_request_exit";             /* ROM 0x796e48 */
#define NAV_EXIT_LOG(level, fn, line, mask, fmt, ...)                                                 \
    do {                                                                                              \
        if ((audio_log_flags() & 2u) != 0u)                                                           \
            audio_log_extended((level), module_tag, source_file, (fn), (line), fmt, ##__VA_ARGS__);  \
        if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)                         \
            (void)compress_log_output((mask), "[navigation.ui]" fmt, "[navigation.ui]" fmt,           \
                                      ##__VA_ARGS__);                                                 \
    } while (0)

uint8_t navigation_app_is_4_or_7_55d338(uint32_t app);
void navigation_ui_start_exit_fadeout_55d34a(void);
void navigation_ui_request_exit_55d3ae(void);

/* 2.2.9.22 0x55d338: foreground apps that are left running on exit. */
uint8_t navigation_app_is_4_or_7_55d338(uint32_t app)
{
    return (app == 7u || app == 4u) ? 1u : 0u;
}

/* 2.2.9.22 0x55d34a navigation_ui_start_exit_fadeout */
void navigation_ui_start_exit_fadeout_55d34a(void)
{
    if (g2_navigation_page_root_20074718 == NULL) {
        NAV_EXIT_LOG(1u, fn_start_exit_fadeout, G2_FW_SINCE(2, 3, 2, 14, 94u, G2_FW_SINCE(2, 2, 10, 10, 93u, 90u)), 0x04000000u, "nav root obj is NULL, skip exit fadeout");
        return;
    }
    audio_uart_display_audio_reset_441488(g2_navigation_page_root_20074718, 0xffu, 0u);
    Common_Fadeout_Anim_Start_4641b6(g2_navigation_page_root_20074718, NAV_APP_ID);
}

/* 2.2.9.22 0x55d3ae navigation_ui_request_exit */
void navigation_ui_request_exit_55d3ae(void)
{
    if (g2_nav_fadeout_pending_2007472c == 1u) {
        NAV_EXIT_LOG(3u, fn_request_exit, G2_FW_SINCE(2, 3, 2, 14, 113u, G2_FW_SINCE(2, 2, 10, 10, 112u, 109u)), 0x0c000000u, "navigation exit already in progress, drop this request");
        return;
    }
    g2_nav_fadeout_pending_2007472c = 1u;
    uint32_t background = 0u;
    uint32_t foreground = 0u;
    (void)audio_get_running_app_ids(&background, &foreground);
    if (audio_uart_device_role_get() == 1u && foreground != 0u && navigation_app_is_4_or_7_55d338(foreground) == 0u) {
        NAV_EXIT_LOG(3u, fn_request_exit, G2_FW_SINCE(2, 3, 2, 14, 124u, G2_FW_SINCE(2, 2, 10, 10, 123u, 120u)), 0x0c400000u,
                     "foreground app(%d) exist, stop it before background fadeout", foreground);
        if (audio_uart_master_display_stop((uint16_t)foreground, 0u, 0u, 0u) != 0)
            NAV_EXIT_LOG(1u, fn_request_exit, G2_FW_SINCE(2, 3, 2, 14, 127u, G2_FW_SINCE(2, 2, 10, 10, 126u, 123u)), 0x04400000u, "stop foreground app(%d) failed", foreground);
    }
    navigation_ui_start_exit_fadeout_55d34a();
}
#endif

#if G2_FW_AT_LEAST(2, 3, 2, 14)
/* ---- 2.3.2.14 navigation_ui.c session buffers (new, 0x567f1e..0x5681ae) ----
 * The startup page allocates the seven buffers with the navigation mutex held, the exit page frees them.
 * A failed allocation is logged, then asserts. */
extern void *file_heap_allocate(uint32_t size); /* 2.3.2.14 0x47ec6a */
extern void file_heap_free(void *buffer);       /* 2.3.2.14 0x47ecae */
extern uint32_t ulSetInterruptMask(void);       /* 2.3.2.14 0x63322c */
static const char fn_session_malloc[] = "navigation_session_malloc";              /* 2.3.2.14 ROM 0x7c9664 */
static const char fn_session_alloc[] = "navigation_session_buffers_alloc_locked"; /* 2.3.2.14 ROM 0x7a15bc */
static const char fn_session_free[] = "navigation_session_buffers_free_locked";   /* 2.3.2.14 ROM 0x7a15e4 */

/* 2.3.2.14 0x567f1e (name ours): byte 0x20078677. */
uint8_t navigation_session_buffers_allocated(void)
{
    return g2_nav_session_buffers_allocated_20078677;
}

/* 2.3.2.14 0x567f26 navigation_session_malloc */
void *navigation_session_malloc(uint32_t size, const char *name)
{
    void *buffer = file_heap_allocate(size);

    if (buffer == NULL)
        NAV_EXIT_LOG(1u, fn_session_malloc, 180u, 0x04800000u, "nav session buffer %s malloc %u bytes failed", name, size);
    if (buffer == NULL) { /* configASSERT */
        (void)ulSetInterruptMask();
        *(volatile uint32_t *)(uintptr_t)0xffffffffu = 0u;
        for (;;) {
        }
    }
    return buffer;
}

/* 2.3.2.14 0x567f9a navigation_session_buffers_alloc_locked: only the two decode buffers are cleared here. */
void navigation_session_buffers_alloc_locked(void)
{
    if (g2_nav_session_buffers_allocated_20078677 != 0u) {
        NAV_EXIT_LOG(2u, fn_session_alloc, 190u, 0x08000000u, "nav session buffers already allocated, reuse");
        return;
    }
    g2_nav_mini_map_data_20077c54 = navigation_session_malloc(0x4674u, "mini_map_data");
    g2_nav_max_map_data_20077c58 = navigation_session_malloc(0xea7cu, "max_map_data");
    g2_nav_disp_origin_data_20077c5c = navigation_session_malloc(0x13260u, "disp_origin_data");
    g2_nav_mini_map_decode_20077c60 = navigation_session_malloc(18000u, "mini_map_decode");
    g2_nav_max_map_decode_20077c64 = navigation_session_malloc(60000u, "max_map_decode");
    g2_nav_img_input_20077c68 = navigation_session_malloc(28900u, "img_input");
    g2_nav_img_rotated_20077c6c = navigation_session_malloc(28900u, "img_rotated");
    g2_nav_session_buffers_allocated_20078677 = 1u;
    (void)aeabi_memset_43c0e4(g2_nav_mini_map_decode_20077c60, 18000u, 0);
    (void)aeabi_memset_43c0e4(g2_nav_max_map_decode_20077c64, 60000u, 0);
    NAV_EXIT_LOG(3u, fn_session_alloc, 208u, 0x0c400000u, "nav session buffers allocated, %u bytes total", 0x475c8u);
}

/* 2.3.2.14 0x5680de navigation_session_buffers_free_locked: the cells and the flag are cleared before the frees. */
void navigation_session_buffers_free_locked(void)
{
    void *buffers[7];

    if (g2_nav_session_buffers_allocated_20078677 == 0u)
        return;
    buffers[0] = g2_nav_mini_map_data_20077c54;
    buffers[1] = g2_nav_max_map_data_20077c58;
    buffers[2] = g2_nav_disp_origin_data_20077c5c;
    buffers[3] = g2_nav_mini_map_decode_20077c60;
    buffers[4] = g2_nav_max_map_decode_20077c64;
    buffers[5] = g2_nav_img_input_20077c68;
    buffers[6] = g2_nav_img_rotated_20077c6c;
    g2_nav_mini_map_data_20077c54 = NULL;
    g2_nav_max_map_data_20077c58 = NULL;
    g2_nav_disp_origin_data_20077c5c = NULL;
    g2_nav_mini_map_decode_20077c60 = NULL;
    g2_nav_max_map_decode_20077c64 = NULL;
    g2_nav_img_input_20077c68 = NULL;
    g2_nav_img_rotated_20077c6c = NULL;
    g2_nav_session_buffers_allocated_20078677 = 0u;
    for (uint32_t i = 0u; i < 7u; i++)
        file_heap_free(buffers[i]);
    NAV_EXIT_LOG(3u, fn_session_free, 233u, 0x0c000000u, "nav session buffers freed");
}
#endif

/* Exit fade-out: 2.2.9.22 goes through navigation_ui_request_exit, which also sets the pending flag. */
#if G2_FW_AT_LEAST(2, 2, 9, 22)
#define nav_fadeout() navigation_ui_request_exit_55d3ae()
#define NAV_FADEOUT_PENDING_SET() ((void)0)
#else
#define nav_fadeout() Common_Fadeout_Anim_Start_4641b6(g2_navigation_page_root_20074718, NAV_APP_ID)
#define NAV_FADEOUT_PENDING_SET() (g2_nav_fadeout_pending_2007472c = 1u)
#endif

/* NAV_CMD_EXIT (0x0c), common to every state that handles it. */
static void nav_exit_fadeout(uint8_t input)
{
    navigation_send_type_12_shared(input, 0u);
    nav_fadeout();
}

#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* 2.2.9.22 route-loading paths drop lv_obj_is_valid around the map labels / image (NULL check only) and
 * destroy the calibration animation (non-NULL check only) before leaving the state. */
#define NAV_VALID_BEFORE_922(obj) 1
static void nav_calibrate_anim_drop(void)
{
    if (g2_nav_calibrate_anim_20074750 != NULL) {
        generic_animation_destroy_463e1c(g2_nav_calibrate_anim_20074750, 1u);
        g2_nav_calibrate_anim_20074750 = NULL;
    }
}
#else
#define NAV_VALID_BEFORE_922(obj) (audio_terminal_ui_object_valid_43e2ea(obj) != 0u)
#endif

/* Switch to the "break" exit page (heartbeat timeout, 0xf0). */
static void nav_heartbeat_timeout(uint32_t line, int create_first)
{
    NAV_LOG(4u, line, 0x10000000u, msg_heartbeat_timeout);
    audio_uart_page_44d878(g2_navigation_page_root_20074718);
    g2_navigation_ui_state_20074fed = NAV_STATE_BREAK_EXIT;
    if (create_first) {
        navigation_ui_create_break_exit_page_5476e4();
        g2_nav_var_2007474c = 1u;
        nav_write_exit_record(3u);
    } else {
        nav_write_exit_record(3u);
        navigation_ui_create_break_exit_page_5476e4();
        g2_nav_var_2007474c = 1u;
    }
    g2_nav_var_20074748 = NAV_EXIT_COUNTDOWN;
}

/* NAV_CMD_SYSTEM_EXIT (0xf4) outside the exit pages. */
static void nav_system_exit(uint32_t line)
{
    NAV_LOG(4u, line, 0x10000000u, msg_system_exit_notify);
    nav_fadeout();
    NAV_FADEOUT_PENDING_SET();
    nav_write_exit_record(1u);
}

/* States 4, 7 and 8 (exit pages): only exit, common timeout and system exit. */
static void nav_exit_page_state(uint8_t cmd, uint8_t input, uint32_t timeout_line,
                                uint32_t exit_line)
{
    if (cmd == NAV_CMD_EXIT) {
        nav_exit_fadeout(input);
        NAV_FADEOUT_PENDING_SET();
    }
    if (cmd == NAV_CMD_COMMON_TIMEOUT) {
        NAV_LOG(4u, timeout_line, 0x10000000u, msg_common_timeout_exit);
        nav_fadeout();
        NAV_FADEOUT_PENDING_SET();
    }
    if (cmd == NAV_CMD_SYSTEM_EXIT) {
        NAV_LOG(4u, exit_line, 0x10000000u, msg_system_exit_notify);
        nav_fadeout();
        NAV_FADEOUT_PENDING_SET();
    }
}

#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* ---- 2.2.9.22: map-page menu (travel mode switch / end session), new in navigation_ui.c ----
 * Stock 0x561c0c..0x5622a8. The map page registers a custom menu (owner 8) with two top-level nodes:
 * "travel mode" (children walk / cycling, one "Switch failed" option each) and "end session". A child
 * select starts a menu request; the master forwards it to the phone, the slave to its own UI (0xf9),
 * and the phone's answer comes back as page message 0xfa. */
typedef struct nav_menu_node {
    const void *icon;                   /* +0 */
    const char *name;                   /* +4 localized text, set by the rebuild */
    struct nav_menu_node *children;     /* +8 */
    uint8_t child_count;                /* +12 */
    uint8_t pad_13[3];
    void (*cb)(int32_t arg);            /* +16 */
    int32_t arg;                        /* +20 */
    const void *options;                /* +24 */
    uint8_t option_count;               /* +28 */
    uint8_t position;                   /* +29 */
    uint8_t kind;                       /* +30 */
    uint8_t switch_on;                  /* +31 */
} nav_menu_node_t;                      /* g2_menu_node_922_t (menu_page.c) */
_Static_assert(sizeof(nav_menu_node_t) == 32u, "menu node");

typedef struct {
    const char *key;
    const void *icon;
} nav_menu_option_t;

#define NAV_MENU_OWNER            8u
#define NAV_MENU_FALLBACK_MS      7000u   /* NAV_MENU_LOADING_FALLBACK_MS */
#define NAV_CMD_END_SESSION       0xf8u   /* to own UI: end session */
#define NAV_CMD_MODE_CHANGE       0xf9u   /* to own UI: travel mode change */
#define NAV_CMD_SWITCH_RESPONSE   0xfau   /* phone's switch answer {status} */
#define NAV_CMD_SWITCH_FALLBACK   0xfbu   /* request timed out on the master */

extern void menu_set_custom_46319e(const void *nodes, uint8_t count, uint32_t owner_sid, uint8_t hide);
extern void menu_set_deadline_cb_468a48(void (*cb)(uint32_t));
extern void menu_mode_set2_462d5c(void);
extern uint32_t menu_cb_begin_loading_4685ce(void);
extern uint32_t osKernelGetTickCount(void);                                   /* 922 0x442880 */
extern uint8_t audio_uart_device_role_get(void);                              /* 922 0x45cfdc, 1 = master */
extern int32_t navigation_notify_request_end_session_59e8b0(void);
extern int32_t navigation_notify_request_switch_transport_method_59ea82(uint32_t method);
extern int32_t navigation_send_type_19_shared_59ed14(uint8_t input, uint8_t value);
extern void menu_item_report_done_46888c(uint32_t req);
extern void menu_item_report_value_46889a(uint32_t req, uint8_t value);
extern void menu_submenu_set_selected_4688ba(const void *node, int8_t value);
extern void *g2_navigation_location_container_2007479c;             /* 922 0x20076aa8 */
extern int32_t g2_navigation_location_selected_200747a4;            /* 922 0x20076ab0 */
extern int32_t g2_navigation_location_scroll_offset_200747a8;       /* 922 0x20076ab4 */
extern void audio_uart_page_43f66c(void *obj);                      /* lv_obj_update_layout, 922 0x43fdb0 */
extern void audio_uart_lv_scroll_to_y_44ea04(void *obj, int32_t y, uint32_t anim); /* 922 0x451310 */
extern int32_t navigation_calculate_scroll_position_for_item_54cc00(int32_t item_index); /* 922 0x565a14 */
extern void navigation_update_location_item_styles_54d9a4(void);   /* 922 0x5667b4 */
#if G2_FW_AT_LEAST(2, 2, 10, 10)
extern uint8_t g2_navigation_map_state_seen_1010;       /* 2.2.10.10 RAM 0x20077419 */
extern uint32_t g2_navigation_map_reflash_index_1010;   /* 2.2.10.10 RAM 0x20076ab8 */
#endif
extern uint8_t g2_navigation_map_cache_ready_922; /* 922 0x20077398: map cache ready (not the foreground flag 0x20077397) */

static const char nav_menu_switch_failed[] = "Switch failed";             /* ROM 0x7b1834 */
static const char nav_id_travel_mode[] = "ID_NAVIGATE_TRAVEL_MODE";       /* ROM 0x7a28a8 */
static const char nav_id_end_session[] = "ID_NAVIGATE_END_SESSION";       /* ROM 0x7a28c0 */
static const char nav_id_walk[] = "ID_NAVIGATE_WALK";                     /* ROM 0x7aa934 */
static const char nav_id_cycling[] = "ID_NAVIGATE_CYCLING";               /* ROM 0x7aa948 */
static const char nav_id_start[] = "ID_NAVIGATE_START";                   /* ROM 0x7aa998 */
static const char nav_id_switching_travel_mode[] = "ID_NAVIGATE_SWITCHING_TRAVEL_MODE"; /* ROM 0x77e6ec */
static const nav_menu_option_t nav_menu_options[1] = { { nav_menu_switch_failed, NULL } }; /* ROM 0x7b7f58 */

static void navigation_state_cb_561c24(int32_t which);
uint32_t navigation_menu_req_get_561c0c(void);
int32_t navigation_ui_rebuild_map_page_from_cache_561e60(void);
void nav_handle_menu_timeout_562014(uint32_t req);
void navigation_menu_req_reset_56217a(void);
void navigation_menu_loading_timeout_cb_562190(uint32_t req);
void navigation_menu_loading_fallback_tick_5621e8(void);

uint32_t g2_navigation_menu_req_20076b1c;         /* in-flight switch request id (0 = none) */
uint32_t g2_navigation_pending_method_20076b20;   /* g_navigation_pending_method: 0 none, 1 walk, 2 cycling */
uint32_t g2_navigation_menu_req_tick_20076b24;
/* RAM 0x200034b0 (.data): travel mode children; arg = which (2 walk, 3 cycling). */
nav_menu_node_t g2_navigation_menu_modes_200034b0[2] = {
    { NULL, NULL, NULL, 0u, {0u}, navigation_state_cb_561c24, 2, nav_menu_options, 1u, 0u, 0u, 0u },
    { NULL, NULL, NULL, 0u, {0u}, navigation_state_cb_561c24, 3, nav_menu_options, 1u, 0u, 0u, 0u },
};
/* RAM 0x200034f0 (.data): top level; "end session" is which 1, menu position 4. */
nav_menu_node_t g2_navigation_menu_nodes_200034f0[2] = {
    { NULL, NULL, g2_navigation_menu_modes_200034b0, 2u, {0u}, NULL, 0, NULL, 0u, 0u, 0u, 0u },
    { NULL, NULL, NULL, 0u, {0u}, navigation_state_cb_561c24, 1, NULL, 0u, 4u, 0u, 0u },
};

#define NAV_FN_LOG(level, fn, line, mask, fmt, ...)                                                   \
    do {                                                                                              \
        if ((audio_log_flags() & 2u) != 0u)                                                           \
            audio_log_extended((level), module_tag, source_file, (fn), (line), fmt, ##__VA_ARGS__);  \
        if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)                         \
            (void)compress_log_output((mask), "[navigation.ui]" fmt, "[navigation.ui]" fmt,           \
                                      ##__VA_ARGS__);                                                 \
    } while (0)
static const char fn_state_cb[] = "navigation_state_cb";                                   /* ROM 0x7aaa10 */
static const char fn_rebuild[] = "navigation_ui_rebuild_map_page_from_cache";              /* ROM 0x766538 */
static const char fn_menu_timeout[] = "nav_handle_menu_timeout";                           /* ROM 0x7a28d8 */
static const char fn_timeout_cb[] = "navigation_menu_loading_timeout_cb";                  /* ROM 0x77e65c */
static const char fn_fallback_tick[] = "navigation_menu_loading_fallback_tick";            /* ROM 0x772858 */

/* Map-page menu registration, inlined twice in stock (rebuild 0x561efe, basic info 0x563dc0): localized node
 * names, custom menu owner 8, deadline callback. */
static void nav_map_menu_register(void)
{
    g2_navigation_menu_nodes_200034f0[0].name =
        audio_uart_page_45fffe(nav_id_travel_mode, audio_uart_page_460084(nav_id_travel_mode));
    g2_navigation_menu_nodes_200034f0[1].name =
        audio_uart_page_45fffe(nav_id_end_session, audio_uart_page_460084(nav_id_end_session));
    g2_navigation_menu_modes_200034b0[0].name = audio_uart_page_45fffe(nav_id_walk, audio_uart_page_460084(nav_id_walk));
    g2_navigation_menu_modes_200034b0[1].name =
        audio_uart_page_45fffe(nav_id_cycling, audio_uart_page_460084(nav_id_cycling));
    menu_set_custom_46319e(g2_navigation_menu_nodes_200034f0, 2u, NAV_MENU_OWNER, 0u);
    menu_set_deadline_cb_468a48(navigation_menu_loading_timeout_cb_562190);
}

/* 2.2.9.22 0x561c0c */
uint32_t navigation_menu_req_get_561c0c(void)
{
    return g2_navigation_menu_req_20076b1c;
}

/* 2.2.9.22 0x561c24 navigation_state_cb: menu node callback. */
static void navigation_state_cb_561c24(int32_t which)
{
    switch (which) {
    case 1:
        menu_mode_set2_462d5c();
        if (audio_uart_device_role_get() == 1u) {
            (void)navigation_notify_request_end_session_59e8b0();
        } else {
            uint8_t msg[10];
            aeabi_memset_43c0e4(msg, sizeof msg, 0);
            msg[0] = NAV_CMD_END_SESSION;
            const uint32_t ret = audio_uart_master_display_refresh(NAV_APP_ID, msg, 6u, 0u);
            NAV_FN_LOG(4u, fn_state_cb, 0x8bcu, 0x10400000u,
                       "navigation_state_cb: send running end session to UI: ret = %d\n", ret);
        }
        break;
    case 2:
    case 3: {
        const uint32_t req = menu_cb_begin_loading_4685ce();
        if (req == 0u) {
            NAV_FN_LOG(2u, fn_state_cb, G2_FW_SINCE(2, 3, 2, 14, 2351u, G2_FW_SINCE(2, 2, 10, 10, 2261u, 0x8c9u)), 0x08000000u, "navigation_state_cb: begin_loading failed");
        } else {
            g2_navigation_menu_req_20076b1c = req;
            g2_navigation_pending_method_20076b20 = (uint32_t)which - 1u;
            NAV_FN_LOG(3u, fn_state_cb, G2_FW_SINCE(2, 3, 2, 14, 2357u, G2_FW_SINCE(2, 2, 10, 10, 2267u, 0x8cfu)), 0x0c400000u, "navigation_state_cb: g_navigation_pending_method = %d",
                       g2_navigation_pending_method_20076b20);
            g2_navigation_menu_req_tick_20076b24 = osKernelGetTickCount();
        }
        /* Stock falls through to the send even when begin_loading failed. */
        if (audio_uart_device_role_get() != 1u) {
            uint8_t msg[10];
            aeabi_memset_43c0e4(msg, sizeof msg, 0);
            msg[0] = NAV_CMD_MODE_CHANGE;
            const uint32_t ret = audio_uart_master_display_refresh(NAV_APP_ID, msg, 6u, 0u);
            NAV_FN_LOG(4u, fn_state_cb, G2_FW_SINCE(2, 3, 2, 14, 2371u, G2_FW_SINCE(2, 2, 10, 10, 2281u, 0x8ddu)), 0x10400000u,
                       "navigation_state_cb: send running mode change to UI: ret = %d\n", ret);
        } else if (g2_navigation_menu_req_20076b1c != 0u) {
            (void)navigation_notify_request_switch_transport_method_59ea82((uint32_t)which - 1u);
        }
        break;
    }
    default:
        NAV_FN_LOG(2u, fn_state_cb, G2_FW_SINCE(2, 3, 2, 14, 2381u, G2_FW_SINCE(2, 2, 10, 10, 2291u, 0x8e7u)), 0x08400000u, "navigation_state_cb: unknown which: %d", which);
        break;
    }
}

/* 2.2.9.22 0x561e60 navigation_ui_rebuild_map_page_from_cache: 1 when the map page was rebuilt. */
int32_t navigation_ui_rebuild_map_page_from_cache_561e60(void)
{
    g2_navigation_ui_data_t *const nav = NAV_SESSION_UI_DATA;
    if (g2_navigation_map_cache_ready_922 == 0u || nav->info.valid != 1u) {
        NAV_FN_LOG(2u, fn_rebuild, G2_FW_SINCE(2, 3, 2, 14, 2438u, G2_FW_SINCE(2, 2, 10, 10, 2348u, 0x920u)), 0x08800000u,
                   "rebuild map page: cache unavailable (ready=%d, basic_valid=%d)", g2_navigation_map_cache_ready_922,
                   nav->info.valid);
        return 0;
    }
    if (g2_nav_calibrate_anim_20074750 != NULL) {
        generic_animation_destroy_463e1c(g2_nav_calibrate_anim_20074750, 1u);
        g2_nav_calibrate_anim_20074750 = NULL;
    }
    (void)navigation_ui_create_map_page_54692c();
    g2_navigation_ui_state_20074fed = NAV_STATE_MAP;
    g2_nav_container_b_shown_2007473c = 0u;
    g2_nav_animation_running_20074fec = 0u;
    nav_map_menu_register();
    NAV_FN_LOG(3u, fn_rebuild, G2_FW_SINCE(2, 3, 2, 14, 2473u, G2_FW_SINCE(2, 2, 10, 10, 2383u, 0x943u)), 0x0cc00000u,
               "rebuild map page from cache: back to MAP_DISP (method=%u, mini=%d, max=%d)",
               nav->info.navigate_work_method, nav->mini_map_ready, nav->max_map_ready);
    return 1;
}

/* 2.2.9.22 0x562014 nav_handle_menu_timeout */
void nav_handle_menu_timeout_562014(uint32_t req)
{
    if (req == 0u || req != g2_navigation_menu_req_20076b1c) {
        NAV_FN_LOG(2u, fn_menu_timeout, G2_FW_SINCE(2, 3, 2, 14, 2488u, G2_FW_SINCE(2, 2, 10, 10, 2398u, 0x952u)), 0x08800000u,
                   "nav_handle_menu_timeout: already handled or stale (req=%u, cur=%u), skip", req,
                   g2_navigation_menu_req_20076b1c);
        return;
    }
    NAV_FN_LOG(2u, fn_menu_timeout, G2_FW_SINCE(2, 3, 2, 14, 2491u, G2_FW_SINCE(2, 2, 10, 10, 2401u, 0x955u)), 0x08400000u, "navigation: menu loading timeout, req=%u", req);
    g2_navigation_menu_req_20076b1c = 0u;
    g2_navigation_pending_method_20076b20 = 0u;
    NAV_FN_LOG(3u, fn_menu_timeout, G2_FW_SINCE(2, 3, 2, 14, 2494u, G2_FW_SINCE(2, 2, 10, 10, 2404u, 0x958u)), 0x0c400000u, "nav_handle_menu_timeout: g_navigation_pending_method = %d",
               g2_navigation_pending_method_20076b20);
    if (g2_navigation_ui_state_20074fed == NAV_STATE_ROUTE_LOADING) {
        NAV_FN_LOG(3u, fn_menu_timeout, G2_FW_SINCE(2, 3, 2, 14, 2496u, G2_FW_SINCE(2, 2, 10, 10, 2406u, 0x95au)), 0x0c000000u, "nav_handle_menu_timeout: jump to error page");
        audio_uart_page_44d878(g2_navigation_page_root_20074718);
        g2_navigation_ui_state_20074fed = NAV_STATE_BREAK_EXIT;
        navigation_ui_create_method_switch_exit_page_55f704(); /* stock bl 0x55f704 at 0x562150 */
        g2_nav_var_2007474c = 1u;
        nav_write_exit_record(3u);   /* ROM 0x7b7f60 {4, 3} */
        g2_nav_var_20074748 = NAV_EXIT_COUNTDOWN;
    }
}

/* 2.2.9.22 0x56217a: drop the in-flight request (navigation data handler). */
void navigation_menu_req_reset_56217a(void)
{
    g2_navigation_menu_req_20076b1c = 0u;
    g2_navigation_pending_method_20076b20 = 0u;
}

/* 2.2.9.22 0x562190 navigation_menu_loading_timeout_cb: menu-framework deadline callback. */
void navigation_menu_loading_timeout_cb_562190(uint32_t req)
{
    NAV_FN_LOG(3u, fn_timeout_cb, G2_FW_SINCE(2, 3, 2, 14, 2519u, G2_FW_SINCE(2, 2, 10, 10, 2429u, 0x971u)), 0x0c000000u, "navigation_menu_loading_timeout_cb: nav_handle_menu_timeout");
    nav_handle_menu_timeout_562014(req);
}

/* 2.2.9.22 0x5621e8 navigation_menu_loading_fallback_tick: after 7 s without a switch answer the master
 * sends 0xfb to its own UI. */
void navigation_menu_loading_fallback_tick_5621e8(void)
{
    if (g2_navigation_menu_req_20076b1c == 0u || audio_uart_device_role_get() != 1u)
        return;
    const uint32_t elapsed = osKernelGetTickCount() - g2_navigation_menu_req_tick_20076b24;
    if (elapsed < NAV_MENU_FALLBACK_MS) {
        NAV_FN_LOG(3u, fn_fallback_tick, G2_FW_SINCE(2, 3, 2, 14, 2534u, G2_FW_SINCE(2, 2, 10, 10, 2444u, 0x980u)), 0x0c000000u,
                   "navigation_menu_loading_fallback_tick: elapsed < NAV_MENU_LOADING_FALLBACK_MS");
        return;
    }
    NAV_FN_LOG(2u, fn_fallback_tick, G2_FW_SINCE(2, 3, 2, 14, 2537u, G2_FW_SINCE(2, 2, 10, 10, 2447u, 0x983u)), 0x08400000u,
               "navigation: menu loading fallback timeout fired (elapsed=%u ms)", elapsed);
    uint8_t msg[6];
    aeabi_memset_43c0e4(msg, sizeof msg, 0);
    msg[0] = NAV_CMD_SWITCH_FALLBACK;
    (void)audio_uart_master_display_refresh(NAV_APP_ID, msg, 6u, 0u);
}
#endif /* G2_FW_AT_LEAST(2, 2, 9, 22) */

int32_t navigation_ui_reflash_page_handler_549c24(const uint8_t *data, uint16_t length);

/* Returns -1 for an empty message. The stock function has no other return
 * value (r0 is whatever the last call left); 0 is returned here. */
/* 2.2.9.22 0x5623a0 navigation_ui_reflash_page_handler: fully ported (0xfa/0xfb menu responses, mode-select
 * double click, route-loading menu and NULL-only checks, map 0xf8/0xf9, exit via navigation_ui_request_exit). */
int32_t navigation_ui_reflash_page_handler_549c24(const uint8_t *data, uint16_t length)
{
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    /* 2.2.9.22 prologue (0x5623aa): NULL / short packets are rejected; the value word is read only when present. */
    if (data == NULL || length < 2u) {
        NAV_FN_LOG(1u, fn_reflash, G2_FW_SINCE(2, 3, 2, 14, 2551u, G2_FW_SINCE(2, 2, 10, 10, 2461u, 0x991u)), 0x04400000u, "navigation_ui_reflash_page_handler: bad packet (len=%d)",
                   (uint32_t)length);
        return -1;
    }
#if G2_FW_AT_LEAST(2, 3, 2, 14)
    /* 2.3.2.14 0x56d3ae: every command is dropped while the session buffers are not allocated. */
    if (navigation_session_buffers_allocated() == 0u) {
        NAV_FN_LOG(2u, fn_reflash, 2555u, 0x08400000u,
                   "navigation_ui_reflash_page_handler: session buffers not allocated, drop cmd %d", (uint32_t)data[0]);
        return -1;
    }
#endif

    const uint8_t cmd = data[0];
    uint8_t input = data[1]; /* address taken: queued in the list FIFO */
    int32_t value = 0;
    if (length >= 6u)
        value = (int32_t)((uint32_t)data[2] | ((uint32_t)data[3] << 8) | ((uint32_t)data[4] << 16) |
                          ((uint32_t)data[5] << 24));
#else
    if (length == 0u) {
        NAV_LOG(1u, 0x845u, 0x04000000u, msg_length_is_0);
        return -1;
    }

    const uint8_t cmd = data[0];
    uint8_t input = data[1]; /* address taken: queued in the list FIFO */
    const int32_t value = (int32_t)((uint32_t)data[2] | ((uint32_t)data[3] << 8) |
                                    ((uint32_t)data[4] << 16) | ((uint32_t)data[5] << 24));
#endif

    NAV_LOG(4u, G2_FW_SINCE(2, 3, 2, 14, 2573u, G2_FW_SINCE(2, 2, 10, 10, 2479u, G2_FW_SINCE(2, 2, 9, 22, 0x9a3u, 0x84eu))), 0x10800000u, msg_cmd_input_value, (uint32_t)cmd, value);

    if (cmd == NAV_CMD_HEARTBEAT || length != 0u) {
        g2_nav_var_20002cfc = NAV_HEARTBEAT_RELOAD;
        if (cmd == NAV_CMD_HEARTBEAT) {
            navigation_send_type_0_shared(input);
            NAV_LOG(4u, G2_FW_SINCE(2, 3, 2, 14, 2579u, G2_FW_SINCE(2, 2, 10, 10, 2485u, G2_FW_SINCE(2, 2, 9, 22, 0x9a9u, 0x854u))), 0x10000000u, msg_heartbeat_cmd);
        }
    }

#if G2_FW_AT_LEAST(2, 2, 9, 22)
    /* 2.2.9.22 0x5624f4: the phone's answer to a travel-mode switch request (data[2] = status), in any state. */
    if (cmd == NAV_CMD_SWITCH_RESPONSE) {
        const uint8_t status = data[2];
        const uint32_t method = g2_navigation_pending_method_20076b20;
        NAV_FN_LOG(3u, fn_reflash, G2_FW_SINCE(2, 3, 2, 14, 2591u, G2_FW_SINCE(2, 2, 10, 10, 2497u, 0x9b5u)), 0x0c800000u, "switch transport method response: status=%d, method=%d",
                   (uint32_t)status, method);
        if (status == 0u && method - 1u < 2u) {
            NAV_SESSION_UI_DATA->info.navigate_work_method = method;
            if (audio_uart_device_role_get() == 1u) {
                NAV_FN_LOG(3u, fn_reflash, G2_FW_SINCE(2, 3, 2, 14, 2595u, G2_FW_SINCE(2, 2, 10, 10, 2501u, 0x9b9u)), 0x0c000000u, "switch transport method response: success");
                menu_item_report_done_46888c(navigation_menu_req_get_561c0c());
            }
#if G2_FW_AT_LEAST(2, 3, 0, 24)
            /* 2.3.0.24 0x568290 */
            NAV_FN_LOG(3u, fn_reflash, G2_FW_SINCE(2, 3, 2, 14, 2598u, 2504u), 0x0c400000u, "switch transport method response: set checked index: %d",
                       method - 1u);
#endif
            menu_submenu_set_selected_4688ba(&g2_navigation_menu_nodes_200034f0[0], (int8_t)(method - 1u));
        } else {
            if (audio_uart_device_role_get() == 1u) {
                NAV_FN_LOG(3u, fn_reflash, G2_FW_SINCE(2, 3, 2, 14, 2602u, G2_FW_SINCE(2, 3, 0, 24, 2508u, G2_FW_SINCE(2, 2, 10, 10, 2507u, 0x9bfu))), 0x0c000000u, "switch transport method response: failed");
                menu_item_report_value_46889a(navigation_menu_req_get_561c0c(), 0u);
            }
            if (g2_navigation_ui_state_20074fed == NAV_STATE_ROUTE_LOADING) {
                if (navigation_ui_rebuild_map_page_from_cache_561e60() != 0) {
                    NAV_FN_LOG(3u, fn_reflash, G2_FW_SINCE(2, 3, 2, 14, 2609u, G2_FW_SINCE(2, 3, 0, 24, 2515u, G2_FW_SINCE(2, 2, 10, 10, 2514u, 0x9c6u))), 0x0c000000u,
                               "switch transport method response: rebuild map page from cache");
                    g2_nav_compass_shown_20074fee = NAV_SESSION_UI_DATA->mini_map_ready;
                } else {
                    NAV_FN_LOG(3u, fn_reflash, G2_FW_SINCE(2, 3, 2, 14, 2612u, G2_FW_SINCE(2, 3, 0, 24, 2518u, G2_FW_SINCE(2, 2, 10, 10, 2517u, 0x9c9u))), 0x0c000000u,
                               "switch transport method response: jump to error page");
                    audio_uart_page_44d878(g2_navigation_page_root_20074718);
                    g2_navigation_ui_state_20074fed = NAV_STATE_BREAK_EXIT;
                    navigation_ui_create_method_switch_exit_page_55f704(); /* stock bl 0x55f704 at 0x5626dc */
                    g2_nav_var_2007474c = 1u;
                    nav_write_exit_record(3u);   /* ROM 0x7b7f68 {4, 3} */
                    g2_nav_var_20074748 = NAV_EXIT_COUNTDOWN;
                }
            }
        }
        (void)navigation_send_type_19_shared_59ed14(input, 0u);
        g2_navigation_pending_method_20076b20 = 0u;
        NAV_FN_LOG(3u, fn_reflash, G2_FW_SINCE(2, 3, 2, 14, 2624u, G2_FW_SINCE(2, 3, 0, 24, 2530u, G2_FW_SINCE(2, 2, 10, 10, 2529u, 0x9d5u))), 0x0c400000u,
                   "navigation_ui_reflash_page_handler: g_navigation_pending_method = %d",
                   g2_navigation_pending_method_20076b20);
        g2_navigation_menu_req_20076b1c = 0u;
        return 0;
    }
    /* 2.2.9.22 0x562774: request fallback (0xfb from navigation_menu_loading_fallback_tick). */
    if (cmd == NAV_CMD_SWITCH_FALLBACK) {
        nav_handle_menu_timeout_562014(navigation_menu_req_get_561c0c());
        return 0;
    }
#endif

    NAV_LOG(4u, G2_FW_SINCE(2, 3, 2, 14, 2635u, G2_FW_SINCE(2, 3, 0, 24, 2541u, G2_FW_SINCE(2, 2, 10, 10, 2540u, G2_FW_SINCE(2, 2, 9, 22, 0x9e0u, 0x858u)))), 0x10400000u, msg_ui_state, (uint32_t)g2_navigation_ui_state_20074fed);

    switch (g2_navigation_ui_state_20074fed) {
    case NAV_STATE_IDLE:
        if (cmd == NAV_CMD_INPUT) {
            NAV_LOG(4u, G2_FW_SINCE(2, 3, 2, 14, 2641u, G2_FW_SINCE(2, 3, 0, 24, 2547u, G2_FW_SINCE(2, 2, 10, 10, 2546u, G2_FW_SINCE(2, 2, 9, 22, 0x9e6u, 0x85eu)))), 0x10000000u, msg_input_event);
            if (input == NAV_INPUT_DOUBLE_CLICK) {
                system_close_page_factory_0046ae9c(1u, NAV_APP_ID);
                return 0;
            }
        }
        if (cmd == NAV_CMD_LOCATION_LIST) {
            navigation_send_type_1_shared(input, 0u);
            (void)navigation_ui_create_location_list_page_5485c4(); /* stock r0 = page root */
            g2_navigation_ui_state_20074fed = NAV_STATE_LOCATION_LIST;
            g2_navigation_location_animating_20074fe8 = 0u;
            g2_navigation_mode_animating_20074fe9 = 0u;
            if (g2_nav_list_event_fifo_20074738 != NULL) {
                ui_common_api_fn_00509c96(g2_nav_list_event_fifo_20074738);
                g2_nav_list_event_fifo_20074738 = NULL;
            }
            if (g2_nav_list_event_fifo_20074738 == NULL) {
                g2_nav_list_event_fifo_20074738 = ui_common_api_fn_00509c1c();
                if (g2_nav_list_event_fifo_20074738 == NULL) {
                    NAV_LOG(1u, G2_FW_SINCE(2, 3, 2, 14, 2663u, G2_FW_SINCE(2, 3, 0, 24, 2569u, G2_FW_SINCE(2, 2, 10, 10, 2568u, G2_FW_SINCE(2, 2, 9, 22, 0x9fcu, 0x874u)))), 0x04000000u, msg_fifo_create_failed);
                    return 0;
                }
            }
        } else if (cmd == NAV_CMD_NONE_LOCATION_LIST) {
            NAV_LOG(3u, G2_FW_SINCE(2, 3, 2, 14, 2668u, G2_FW_SINCE(2, 3, 0, 24, 2574u, G2_FW_SINCE(2, 2, 10, 10, 2573u, G2_FW_SINCE(2, 2, 9, 22, 0xa01u, 0x879u)))), 0x0c000000u, msg_none_location_list);
            g2_navigation_ui_state_20074fed = NAV_STATE_BREAK_EXIT;
            nav_write_exit_record(2u);
            navigation_ui_create_none_location_list_page_5477ac();
            g2_nav_var_2007474c = 1u;
            g2_nav_var_20074748 = NAV_EXIT_COUNTDOWN;
        } else if (cmd == NAV_CMD_HEARTBEAT_TIMEOUT) {
            nav_heartbeat_timeout(G2_FW_SINCE(2, 3, 0, 24, 2581u, G2_FW_SINCE(2, 2, 10, 10, 2580u, G2_FW_SINCE(2, 2, 9, 22, 0xa08u, 0x880u))), 0);
        } else if (cmd == NAV_CMD_EXIT) {
            nav_exit_fadeout(input);
            nav_write_exit_record(2u);
            NAV_FADEOUT_PENDING_SET();
        } else if (cmd == NAV_CMD_SYSTEM_EXIT) {
            nav_system_exit(G2_FW_SINCE(2, 3, 0, 24, 2594u, G2_FW_SINCE(2, 2, 10, 10, 2593u, G2_FW_SINCE(2, 2, 9, 22, 0xa15u, 0x88eu))));
        }
        break;

    case NAV_STATE_LOCATION_LIST:
        if (cmd == NAV_CMD_INPUT) {
            NAV_LOG(4u, G2_FW_SINCE(2, 3, 2, 14, 2699u, G2_FW_SINCE(2, 3, 0, 24, 2605u, G2_FW_SINCE(2, 2, 10, 10, 2604u, G2_FW_SINCE(2, 2, 9, 22, 0xa20u, 0x89au)))), 0x10000000u, msg_input_event);
            if (input == NAV_INPUT_DOUBLE_CLICK) {
                system_close_page_factory_0046ae9c(1u, NAV_APP_ID);
                return 0;
            }
        }
        if (cmd == NAV_CMD_INPUT) {
            NAV_LOG(4u, G2_FW_SINCE(2, 3, 2, 14, 2708u, G2_FW_SINCE(2, 3, 0, 24, 2614u, G2_FW_SINCE(2, 2, 10, 10, 2613u, G2_FW_SINCE(2, 2, 9, 22, 0xa29u, 0x8a3u)))), 0x10000000u, msg_input_event);
            if (input == NAV_INPUT_CLICK) {
                NAV_LOG(4u, G2_FW_SINCE(2, 3, 2, 14, 2710u, G2_FW_SINCE(2, 3, 0, 24, 2616u, G2_FW_SINCE(2, 2, 10, 10, 2615u, G2_FW_SINCE(2, 2, 9, 22, 0xa2bu, 0x8a5u)))), 0x10000000u, msg_clicked_event);
                if (g2_navigation_location_animating_20074fe8 == 1u) {
                    NAV_LOG(4u, G2_FW_SINCE(2, 3, 2, 14, 2712u, G2_FW_SINCE(2, 3, 0, 24, 2618u, G2_FW_SINCE(2, 2, 10, 10, 2617u, G2_FW_SINCE(2, 2, 9, 22, 0xa2du, 0x8a7u)))), 0x10000000u, msg_anim_running_push);
                    (void)ui_common_api_fn_00509ca2(g2_nav_list_event_fifo_20074738, &input, 1u);
                } else {
                    navigation_inject_event_54cfd0(2u);
                    if (g2_navigation_page_root_20074718 != NULL)
                        audio_uart_page_44d878(g2_navigation_page_root_20074718);
                    g2_navigation_ui_state_20074fed = NAV_STATE_MODE_SELECT;
                    g2_navigation_mode_animating_20074fe9 = 0u;
                    g2_navigation_location_animating_20074fe8 = 0u;
                    ui_common_api_fn_00509f52(g2_nav_list_event_fifo_20074738);
                    (void)navigation_ui_create_mode_list_page_548b98();
                }
            } else if (input == NAV_INPUT_SCROLL_UP) {
                NAV_LOG(4u, G2_FW_SINCE(2, 3, 2, 14, 2728u, G2_FW_SINCE(2, 3, 0, 24, 2634u, G2_FW_SINCE(2, 2, 10, 10, 2633u, G2_FW_SINCE(2, 2, 9, 22, 0xa3du, 0x8b7u)))), 0x10000000u, msg_scroll_up_event);
                if (g2_navigation_location_animating_20074fe8 == 1u) {
                    NAV_LOG(4u, G2_FW_SINCE(2, 3, 2, 14, 2730u, G2_FW_SINCE(2, 3, 0, 24, 2636u, G2_FW_SINCE(2, 2, 10, 10, 2635u, G2_FW_SINCE(2, 2, 9, 22, 0xa3fu, 0x8b9u)))), 0x10000000u, msg_anim_running_push);
                    (void)ui_common_api_fn_00509ca2(g2_nav_list_event_fifo_20074738, &input, 1u);
                } else {
                    navigation_inject_event_54cfd0(1u);
                }
            } else if (input == NAV_INPUT_SCROLL_DOWN) {
                NAV_LOG(4u, G2_FW_SINCE(2, 3, 2, 14, 2736u, G2_FW_SINCE(2, 3, 0, 24, 2642u, G2_FW_SINCE(2, 2, 10, 10, 2641u, G2_FW_SINCE(2, 2, 9, 22, 0xa45u, 0x8bfu)))), 0x10000000u, msg_scroll_down_event);
                if (g2_navigation_location_animating_20074fe8 == 1u) {
                    NAV_LOG(4u, G2_FW_SINCE(2, 3, 2, 14, 2738u, G2_FW_SINCE(2, 3, 0, 24, 2644u, G2_FW_SINCE(2, 2, 10, 10, 2643u, G2_FW_SINCE(2, 2, 9, 22, 0xa47u, 0x8c1u)))), 0x10000000u, msg_anim_running_push);
                    (void)ui_common_api_fn_00509ca2(g2_nav_list_event_fifo_20074738, &input, 1u);
                } else {
                    navigation_inject_event_54cfd0(0u);
                }
            }
        } else if (cmd == NAV_CMD_HEARTBEAT_TIMEOUT) {
            nav_heartbeat_timeout(G2_FW_SINCE(2, 3, 0, 24, 2651u, G2_FW_SINCE(2, 2, 10, 10, 2650u, G2_FW_SINCE(2, 2, 9, 22, 0xa4eu, 0x8c8u))), 0);
        } else if (cmd == NAV_CMD_EXIT) {
            nav_exit_fadeout(input);
            nav_write_exit_record(2u);
            NAV_FADEOUT_PENDING_SET();
        } else if (cmd == NAV_CMD_SYSTEM_EXIT) {
            nav_system_exit(G2_FW_SINCE(2, 3, 0, 24, 2664u, G2_FW_SINCE(2, 2, 10, 10, 2663u, G2_FW_SINCE(2, 2, 9, 22, 0xa5bu, 0x8d6u))));
        } else {
            NAV_LOG(2u, G2_FW_SINCE(2, 3, 2, 14, 2762u, G2_FW_SINCE(2, 3, 0, 24, 2668u, G2_FW_SINCE(2, 2, 10, 10, 2667u, G2_FW_SINCE(2, 2, 9, 22, 0xa5fu, 0x8dbu)))), 0x08400000u, msg_unknown_cmd, (uint32_t)cmd);
        }
        break;

    case NAV_STATE_MODE_SELECT:
        if (cmd == NAV_CMD_INPUT) {
            NAV_LOG(4u, G2_FW_SINCE(2, 3, 2, 14, 2772u, G2_FW_SINCE(2, 3, 0, 24, 2678u, G2_FW_SINCE(2, 2, 10, 10, 2677u, G2_FW_SINCE(2, 2, 9, 22, 0xa69u, 0x8e5u)))), 0x10000000u, msg_input_event);
            if (input == NAV_INPUT_DOUBLE_CLICK) {
#if G2_FW_AT_LEAST(2, 2, 9, 22)
                /* 2.2.9.22 0x562f68: back to the location list, keeping the selected row in view. */
                NAV_FN_LOG(3u, fn_reflash, G2_FW_SINCE(2, 3, 2, 14, 2778u, G2_FW_SINCE(2, 3, 0, 24, 2684u, G2_FW_SINCE(2, 2, 10, 10, 2683u, 0xa6fu))), 0x0c000000u,
                           "NAVIGATION_MODE_SELECT_PAGE: double click, back to location list");
                g2_navigation_ui_state_20074fed = NAV_STATE_LOCATION_LIST;
                g2_navigation_mode_animating_20074fe9 = 0u;
                g2_navigation_location_animating_20074fe8 = 0u;
                ui_common_api_fn_00509f52(g2_nav_list_event_fifo_20074738);
                (void)navigation_ui_create_location_list_page_5485c4(); /* stock passes the page root, unused */
                const int32_t count = (int32_t)g2_navigation_location_list_20376c38.count;
                int32_t sel = (int32_t)g2_nav_var_20074754;
                if (sel < 0)
                    sel = 0;
                if (count >= 1 && sel >= count)
                    sel = count - 1;
                if (sel >= 1) {
                    g2_navigation_location_selected_200747a4 = sel;
                    if (sel < 2) {
                        g2_navigation_location_scroll_offset_200747a8 = 0;
                    } else if (sel >= count - 2) {
                        g2_navigation_location_scroll_offset_200747a8 = count - 5;
                        if (g2_navigation_location_scroll_offset_200747a8 < 0)
                            g2_navigation_location_scroll_offset_200747a8 = 0;
                    } else {
                        g2_navigation_location_scroll_offset_200747a8 = sel - 2;
                    }
                    audio_uart_page_43f66c(g2_navigation_page_root_20074718);
                    audio_uart_lv_scroll_to_y_44ea04(g2_navigation_location_container_2007479c,
                                                     navigation_calculate_scroll_position_for_item_54cc00(sel), 0u);
                    navigation_update_location_item_styles_54d9a4();
                }
#else
                system_close_page_factory_0046ae9c(1u, NAV_APP_ID);
#endif
                return 0;
            }
        }
        if (cmd == NAV_CMD_INPUT) {
            NAV_LOG(4u, G2_FW_SINCE(2, 3, 2, 14, 2813u, G2_FW_SINCE(2, 3, 0, 24, 2719u, G2_FW_SINCE(2, 2, 10, 10, 2718u, G2_FW_SINCE(2, 2, 9, 22, 0xa92u, 0x8efu)))), 0x10000000u, msg_mode_select_input_event);
            if (input == NAV_INPUT_CLICK) {
                NAV_LOG(4u, G2_FW_SINCE(2, 3, 2, 14, 2815u, G2_FW_SINCE(2, 3, 0, 24, 2721u, G2_FW_SINCE(2, 2, 10, 10, 2720u, G2_FW_SINCE(2, 2, 9, 22, 0xa94u, 0x8f1u)))), 0x10000000u, msg_mode_select_clicked_event);
                if (g2_navigation_mode_animating_20074fe9 == 1u) {
                    NAV_LOG(4u, G2_FW_SINCE(2, 3, 2, 14, 2817u, G2_FW_SINCE(2, 3, 0, 24, 2723u, G2_FW_SINCE(2, 2, 10, 10, 2722u, G2_FW_SINCE(2, 2, 9, 22, 0xa96u, 0x8f3u)))), 0x10000000u, msg_anim_running_push);
                    (void)ui_common_api_fn_00509ca2(g2_nav_list_event_fifo_20074738, &input, 1u);
                } else {
                    const char *name = (const char *)g2_nav_buf_200f4784;
                    mode_inject_event_54e1a8(2u);
                    NAV_LOG(3u, G2_FW_SINCE(2, 3, 2, 14, 2821u, G2_FW_SINCE(2, 3, 0, 24, 2727u, G2_FW_SINCE(2, 2, 10, 10, 2726u, G2_FW_SINCE(2, 2, 9, 22, 0xa9au, 0x8f7u)))), 0x0cc00000u, msg_location_select, name,
                            g2_nav_var_20074754, (uint32_t)g2_nav_flag_20074fe7);
                    if (g2_navigation_page_root_20074718 != NULL)
                        audio_uart_page_44d878(g2_navigation_page_root_20074718);
                    /* Centered "loading route to\n<name>" label on the page root. */
                    void *label = audio_uart_page_499416(g2_navigation_page_root_20074718);
                    audio_uart_page_43f506(label, 0x23a);
                    audio_uart_page_43f568(label, LV_SIZE_CONTENT);
                    audio_uart_page_43f6ac(label, LV_ALIGN_CENTER);
                    audio_uart_page_layout_499678(label, LV_LABEL_LONG_WRAP);
                    if (g2_nav_flag_20074fe7 == NAV_MODE_WALK) {
                        const char *text =
                            audio_uart_page_45fffe(id_loading_walk, audio_uart_page_460084(id_loading_walk));
                        (void)g2_audio_dump_snprintf(g2_nav_temp_buf_200705ec, 0x100u, fmt_two_lines,
                                                     text, name);
                        NAV_LOG(4u, G2_FW_SINCE(2, 3, 2, 14, 2835u, G2_FW_SINCE(2, 3, 0, 24, 2741u, G2_FW_SINCE(2, 2, 10, 10, 2740u, G2_FW_SINCE(2, 2, 9, 22, 0xaa8u, 0x905u)))), 0x10400000u, msg_temp_buf_loading_string,
                                g2_nav_temp_buf_200705ec);
                        audio_uart_page_49942e(label, g2_nav_temp_buf_200705ec);
                    } else if (g2_nav_flag_20074fe7 == NAV_MODE_BIKE) {
                        const char *text =
                            audio_uart_page_45fffe(id_loading_bike, audio_uart_page_460084(id_loading_bike));
                        (void)g2_audio_dump_snprintf(g2_nav_temp_buf_200705ec, 0x100u, fmt_two_lines,
                                                     text, name);
                        NAV_LOG(4u, G2_FW_SINCE(2, 3, 2, 14, 2840u, G2_FW_SINCE(2, 3, 0, 24, 2746u, G2_FW_SINCE(2, 2, 10, 10, 2745u, G2_FW_SINCE(2, 2, 9, 22, 0xaadu, 0x90au)))), 0x10400000u, msg_temp_buf_loading_string,
                                g2_nav_temp_buf_200705ec);
                        audio_uart_page_49942e(label, g2_nav_temp_buf_200705ec);
                    }
                    audio_uart_page_44143e(label, audio_uart_ring_primary_head_cell, 0u);
                    audio_uart_page_44145a(label, LV_TEXT_ALIGN_CENTER, 0u);
                    audio_uart_page_invalidate_440656(g2_navigation_page_root_20074718);
                    g2_navigation_ui_state_20074fed = NAV_STATE_ROUTE_LOADING;
                    navigation_send_type_4_allocating(0u, name, g2_log_module_length(name),
                                                      g2_nav_var_20074754, g2_nav_flag_20074fe7);
                    (void)StartIMUCompassFunc_5455e4();
                    /* Master side without a calibrated compass: ask the phone and
                     * inject a "force update compass calibration" message (cmd
                     * 0xf5) into this page through the display reflash path. */
                    if (audio_uart_service_mode() == 1u && semantic_get_flag_20074fdc() == 0u) {
                        uint8_t msg[10];
                        (void)navigation_send_type_16_allocating();
                        (void)aeabi_memset_43c0e4(msg, sizeof msg, 0);
                        msg[0] = NAV_CMD_FORCE_CALIBRATION;
                        msg[1] = 0u;
                        msg[2] = 0u;
                        msg[3] = 0u;
                        msg[4] = 0u;
                        msg[5] = 0u;
                        uint32_t ret = audio_uart_master_display_refresh(NAV_APP_ID, msg, 6u, 0u);
                        NAV_LOG(4u, G2_FW_SINCE(2, 3, 2, 14, 2866u, G2_FW_SINCE(2, 3, 0, 24, 2772u, G2_FW_SINCE(2, 2, 10, 10, 2771u, G2_FW_SINCE(2, 2, 9, 22, 0xac7u, 0x924u)))), 0x10400000u, msg_force_calib_ret, ret);
                    }
                }
            } else if (input == NAV_INPUT_SCROLL_UP) {
                NAV_LOG(4u, G2_FW_SINCE(2, 3, 2, 14, 2873u, G2_FW_SINCE(2, 3, 0, 24, 2779u, G2_FW_SINCE(2, 2, 10, 10, 2778u, G2_FW_SINCE(2, 2, 9, 22, 0xaceu, 0x92bu)))), 0x10000000u, msg_scroll_up_event);
                if (g2_navigation_mode_animating_20074fe9 == 1u) {
                    NAV_LOG(4u, G2_FW_SINCE(2, 3, 2, 14, 2875u, G2_FW_SINCE(2, 3, 0, 24, 2781u, G2_FW_SINCE(2, 2, 10, 10, 2780u, G2_FW_SINCE(2, 2, 9, 22, 0xad0u, 0x92du)))), 0x10000000u, msg_anim_running_push);
                    (void)ui_common_api_fn_00509ca2(g2_nav_list_event_fifo_20074738, &input, 1u);
                } else {
                    mode_inject_event_54e1a8(1u);
                }
            } else if (input == NAV_INPUT_SCROLL_DOWN) {
                NAV_LOG(4u, G2_FW_SINCE(2, 3, 2, 14, 2881u, G2_FW_SINCE(2, 3, 0, 24, 2787u, G2_FW_SINCE(2, 2, 10, 10, 2786u, G2_FW_SINCE(2, 2, 9, 22, 0xad6u, 0x933u)))), 0x10000000u, msg_scroll_down_event);
                if (g2_navigation_mode_animating_20074fe9 == 1u) {
                    NAV_LOG(4u, G2_FW_SINCE(2, 3, 2, 14, 2883u, G2_FW_SINCE(2, 3, 0, 24, 2789u, G2_FW_SINCE(2, 2, 10, 10, 2788u, G2_FW_SINCE(2, 2, 9, 22, 0xad8u, 0x935u)))), 0x10000000u, msg_anim_running_push);
                    (void)ui_common_api_fn_00509ca2(g2_nav_list_event_fifo_20074738, &input, 1u);
                } else {
                    mode_inject_event_54e1a8(0u);
                }
            }
        } else if (cmd == NAV_CMD_HEARTBEAT_TIMEOUT) {
            nav_heartbeat_timeout(G2_FW_SINCE(2, 3, 0, 24, 2796u, G2_FW_SINCE(2, 2, 10, 10, 2795u, G2_FW_SINCE(2, 2, 9, 22, 0xadfu, 0x93cu))), 0);
        } else if (cmd == NAV_CMD_EXIT) {
            nav_exit_fadeout(input);
            NAV_FADEOUT_PENDING_SET();
            nav_write_exit_record(2u);
        } else if (cmd == NAV_CMD_SYSTEM_EXIT) {
            nav_system_exit(G2_FW_SINCE(2, 3, 0, 24, 2814u, G2_FW_SINCE(2, 2, 10, 10, 2813u, G2_FW_SINCE(2, 2, 9, 22, 0xaf1u, 0x94fu))));
        } else {
            NAV_LOG(2u, G2_FW_SINCE(2, 3, 2, 14, 2912u, G2_FW_SINCE(2, 3, 0, 24, 2818u, G2_FW_SINCE(2, 2, 10, 10, 2817u, G2_FW_SINCE(2, 2, 9, 22, 0xaf5u, 0x954u)))), 0x08400000u, msg_unknown_cmd, (uint32_t)cmd);
        }
        break;

    case NAV_STATE_CALIBRATE:
        if (cmd == NAV_CMD_BMP_FORCE_SYNC) {
            NAV_LOG(4u, G2_FW_SINCE(2, 3, 2, 14, 2923u, G2_FW_SINCE(2, 3, 0, 24, 2829u, G2_FW_SINCE(2, 2, 10, 10, 2828u, G2_FW_SINCE(2, 2, 9, 22, 0xb00u, 0x95fu)))), 0x10000000u, msg_bmp_force_sync_cmd);
            g2_generic_animation_t *anim = g2_nav_calibrate_anim_20074750;
            if (anim != NULL && audio_terminal_ui_object_valid_43e2ea(anim->image) != 0u &&
                generic_animation_get_frame_463fa4(anim) != data[1])
                generic_animation_set_frame_463f5c(anim, data[1]);
        }
        if (cmd == NAV_CMD_CALIBRATION_COMPLETE) {
            NAV_LOG(4u, G2_FW_SINCE(2, 3, 2, 14, 2932u, G2_FW_SINCE(2, 3, 0, 24, 2838u, G2_FW_SINCE(2, 2, 10, 10, 2837u, G2_FW_SINCE(2, 2, 9, 22, 0xb09u, 0x968u)))), 0x10000000u, msg_calibration_complete);
            g2_navigation_ui_state_20074fed = NAV_STATE_ROUTE_LOADING;
            navigation_send_type_17_allocating();
            break;
        }
        if (cmd == NAV_CMD_INPUT) {
            NAV_LOG(4u, G2_FW_SINCE(2, 3, 2, 14, 2939u, G2_FW_SINCE(2, 3, 0, 24, 2845u, G2_FW_SINCE(2, 2, 10, 10, 2844u, G2_FW_SINCE(2, 2, 9, 22, 0xb10u, 0x96fu)))), 0x10000000u, msg_input_event);
            if (input == NAV_INPUT_DOUBLE_CLICK) {
                system_close_page_factory_0046ae9c(1u, NAV_APP_ID);
                return 0;
            }
        }
        if (cmd == NAV_CMD_MINI_MAP_FILE) {
            NAV_LOG(4u, G2_FW_SINCE(2, 3, 2, 14, 2958u, G2_FW_SINCE(2, 3, 0, 24, 2864u, G2_FW_SINCE(2, 2, 10, 10, 2863u, G2_FW_SINCE(2, 2, 9, 22, 0xb23u, 0x982u)))), 0x10000000u, msg_mini_map_file);
            store_mini_map_data_549708();
            g2_nav_compass_shown_20074fee = 1u;
        }
        if (cmd == NAV_CMD_MAX_MAP_FILE) {
            NAV_LOG(4u, G2_FW_SINCE(2, 3, 2, 14, 2966u, G2_FW_SINCE(2, 3, 0, 24, 2872u, G2_FW_SINCE(2, 2, 10, 10, 2871u, G2_FW_SINCE(2, 2, 9, 22, 0xb2bu, 0x98au)))), 0x10000000u, msg_max_map_file);
            store_max_map_data_549994();
        }
        if (cmd == NAV_CMD_ERROR_INFO) {
            NAV_LOG(4u, G2_FW_SINCE(2, 3, 2, 14, 2971u, G2_FW_SINCE(2, 3, 0, 24, 2877u, G2_FW_SINCE(2, 2, 10, 10, 2876u, G2_FW_SINCE(2, 2, 9, 22, 0xb30u, 0x98fu)))), 0x10000000u, msg_error_info_msg);
            g2_navigation_ui_state_20074fed = NAV_STATE_EXIT_PAGE;
            nav_write_exit_record(2u);
            generic_animation_destroy_463e1c(g2_nav_calibrate_anim_20074750, 1u);
            g2_nav_calibrate_anim_20074750 = NULL;
            g2_nav_var_2007474c = 1u;
            g2_nav_var_20074748 = NAV_EXIT_COUNTDOWN;
            navigation_send_type_6_shared(input, 0u);
            if (g2_navigation_page_root_20074718 != NULL)
                audio_uart_page_44d878(g2_navigation_page_root_20074718);
            navigation_ui_startup_failed_exit_page_54787c((uint32_t)value);
        }
        if (cmd == NAV_CMD_EXIT) {
            nav_exit_fadeout(input);
            NAV_FADEOUT_PENDING_SET();
            nav_write_exit_record(2u);
        }
        if (cmd == NAV_CMD_HEARTBEAT_TIMEOUT) {
            NAV_LOG(4u, G2_FW_SINCE(2, 3, 2, 14, 2992u, G2_FW_SINCE(2, 3, 0, 24, 2898u, G2_FW_SINCE(2, 2, 10, 10, 2897u, G2_FW_SINCE(2, 2, 9, 22, 0xb45u, 0x9a5u)))), 0x10000000u, msg_heartbeat_timeout);
            audio_uart_page_44d878(g2_navigation_page_root_20074718);
            g2_navigation_ui_state_20074fed = NAV_STATE_BREAK_EXIT;
            nav_write_exit_record(3u);
            generic_animation_destroy_463e1c(g2_nav_calibrate_anim_20074750, 1u);
            g2_nav_calibrate_anim_20074750 = NULL;
            navigation_ui_create_break_exit_page_5476e4();
            g2_nav_var_2007474c = 1u;
            g2_nav_var_20074748 = NAV_EXIT_COUNTDOWN;
        }
        if (cmd == NAV_CMD_SYSTEM_EXIT)
            nav_system_exit(G2_FW_SINCE(2, 3, 0, 24, 2910u, G2_FW_SINCE(2, 2, 10, 10, 2909u, G2_FW_SINCE(2, 2, 9, 22, 0xb51u, 0x9b1u))));
        break;

    case NAV_STATE_ROUTE_LOADING:
        if (cmd == NAV_CMD_FORCE_CALIBRATION) {
            NAV_LOG(3u, G2_FW_SINCE(2, 3, 2, 14, 3015u, G2_FW_SINCE(2, 3, 0, 24, 2921u, G2_FW_SINCE(2, 2, 10, 10, 2920u, G2_FW_SINCE(2, 2, 9, 22, 0xb5cu, 0x9bdu)))), 0x0c000000u, msg_force_calibration);
            g2_navigation_ui_state_20074fed = NAV_STATE_CALIBRATE;
            (void)navigation_ui_create_calibrate_compass_page_546620();
            return 0;
        }
        if (cmd == NAV_CMD_INPUT) {
            NAV_LOG(4u, G2_FW_SINCE(2, 3, 2, 14, 3022u, G2_FW_SINCE(2, 3, 0, 24, 2928u, G2_FW_SINCE(2, 2, 10, 10, 2927u, G2_FW_SINCE(2, 2, 9, 22, 0xb63u, 0x9c4u)))), 0x10000000u, msg_input_event);
            if (input == NAV_INPUT_COMPASS) {
                NAV_LOG(4u, G2_FW_SINCE(2, 3, 2, 14, 3025u, G2_FW_SINCE(2, 3, 0, 24, 2931u, G2_FW_SINCE(2, 2, 10, 10, 2930u, G2_FW_SINCE(2, 2, 9, 22, 0xb66u, 0x9c7u)))), 0x10000000u, msg_compass_event);
                if (g2_nav_compass_enabled_20074808 != 1u)
                    return 0;
                g2_nav_compass_heading_2007480c = value;
                navigation_send_type_15_allocating(g2_nav_compass_heading_2007480c);
                NAV_LOG(4u, G2_FW_SINCE(2, 3, 2, 14, 3029u, G2_FW_SINCE(2, 3, 0, 24, 2935u, G2_FW_SINCE(2, 2, 10, 10, 2934u, G2_FW_SINCE(2, 2, 9, 22, 0xb6au, 0x9cbu)))), 0x10400000u, msg_update_compass_value,
                        g2_nav_compass_heading_2007480c);
                return 0;
            }
            if (input == NAV_INPUT_DOUBLE_CLICK) {
                system_close_page_factory_0046ae9c(1u, NAV_APP_ID);
                return 0;
            }
        }
        if (cmd == NAV_CMD_BASIC_INFO) {
            NAV_LOG(4u, G2_FW_SINCE(2, 3, 2, 14, 3043u, G2_FW_SINCE(2, 3, 0, 24, 2949u, G2_FW_SINCE(2, 2, 10, 10, 2948u, G2_FW_SINCE(2, 2, 9, 22, 0xb78u, 0x9d9u)))), 0x10000000u, msg_basic_info);
            navigation_ui_sync_navigation_info_5495a8();
#if G2_FW_AT_LEAST(2, 2, 10, 10)
            /* 2.2.10.10 0x566662: once the map state has been entered, a basic info whose map reflash index is
             * ahead of the last index the map state took is dropped here (no map page is built for it). */
            if (NAV_SESSION_UI_DATA->basic_info_has_index == 1u && g2_navigation_map_state_seen_1010 == 1u) {
                NAV_FN_LOG(4u, fn_reflash, G2_FW_SINCE(2, 3, 2, 14, 3047u, G2_FW_SINCE(2, 3, 0, 24, 2953u, 0xb88u)), 0x10800000u,
                           "navigation_ui_reflash_page_handler: basic info index is %d, navigation_map_reflash_index is %d",
                           NAV_SESSION_UI_DATA->basic_info_index, g2_navigation_map_reflash_index_1010);
                if (g2_navigation_map_reflash_index_1010 < NAV_SESSION_UI_DATA->basic_info_index) {
                    NAV_FN_LOG(4u, fn_reflash, G2_FW_SINCE(2, 3, 2, 14, 3049u, G2_FW_SINCE(2, 3, 0, 24, 2955u, 0xb8au)), 0x10000000u,
                               "navigation_ui_reflash_page_handler: basic info index is greater than navigation_map_reflash_index, skip");
                    return 0;
                }
            }
#endif
            g2_generic_animation_t *anim = g2_nav_calibrate_anim_20074750;
            if (anim != NULL && audio_terminal_ui_object_valid_43e2ea(anim->image) != 0u) {
                generic_animation_destroy_463e1c(anim, 1u);
                g2_nav_calibrate_anim_20074750 = NULL;
            }
            navigation_send_type_7_shared(input, 0u);
            (void)navigation_ui_create_map_page_54692c();
            g2_navigation_ui_state_20074fed = NAV_STATE_MAP;
            g2_nav_container_b_shown_2007473c = 0u;
            g2_nav_compass_heading_last_20074810 = 0;
#if G2_FW_AT_LEAST(2, 2, 9, 22)
            /* 2.2.9.22 0x563db8: cache valid, map menu, and the travel mode the route came back with. */
            g2_navigation_map_cache_ready_922 = 1u;
            nav_map_menu_register();
            const uint32_t method = NAV_SESSION_UI_DATA->info.navigate_work_method;
            if (method == NAV_MODE_WALK || method == NAV_MODE_BIKE) {
#if G2_FW_AT_LEAST(2, 3, 0, 24)
                /* 2.3.0.24 0x569c42: the pending switch request (if any) must match the route's mode */
                const uint32_t record = g2_navigation_pending_method_20076b20;
                NAV_FN_LOG(3u, fn_reflash, G2_FW_SINCE(2, 3, 2, 14, 3086u, 2992u), 0x0c400000u, "navigation_pending_method_record: %d", record);
                NAV_FN_LOG(3u, fn_reflash, G2_FW_SINCE(2, 3, 2, 14, 3087u, 2993u), 0x0c400000u, "navigation_ui_reflash_page_handler: seed_method= %d", method);
                if (record == method || record == 0u) {
                    NAV_FN_LOG(3u, fn_reflash, G2_FW_SINCE(2, 3, 2, 14, 3089u, 2995u), 0x0c000000u, "navigation_pending_method_record == seed_method");
                    menu_submenu_set_selected_4688ba(&g2_navigation_menu_nodes_200034f0[0], (int8_t)(method - 1u));
                    g2_navigation_pending_method_20076b20 = 0u;
                    if (g2_navigation_menu_req_20076b1c != 0u) {
                        NAV_FN_LOG(2u, fn_reflash, G2_FW_SINCE(2, 3, 2, 14, 3093u, 2999u), 0x08400000u,
                                   "map entry: consume in-flight switch pairing (req=%u)", g2_navigation_menu_req_20076b1c);
                        g2_navigation_menu_req_20076b1c = 0u;
                    }
                }
#else
                if (g2_navigation_menu_req_20076b1c != 0u) {
                    NAV_FN_LOG(2u, fn_reflash, G2_FW_SINCE(2, 2, 10, 10, 2991u, 0xb9au), 0x08400000u,
                               "map entry: consume in-flight switch pairing (req=%u)", g2_navigation_menu_req_20076b1c);
                    g2_navigation_menu_req_20076b1c = 0u;
                    g2_navigation_pending_method_20076b20 = 0u;
                }
                menu_submenu_set_selected_4688ba(&g2_navigation_menu_nodes_200034f0[0], (int8_t)(method - 1u));
#endif
            }
#endif
            NAV_LOG(4u, G2_FW_SINCE(2, 3, 2, 14, 3100u, G2_FW_SINCE(2, 3, 0, 24, 3006u, G2_FW_SINCE(2, 2, 10, 10, 2999u, G2_FW_SINCE(2, 2, 9, 22, 0xba2u, 0x9e7u)))), 0x10000000u, msg_create_map_page);
        }
        if (cmd == NAV_CMD_MINI_MAP_FILE) {
            NAV_LOG(4u, G2_FW_SINCE(2, 3, 2, 14, 3104u, G2_FW_SINCE(2, 3, 0, 24, 3010u, G2_FW_SINCE(2, 2, 10, 10, 3003u, G2_FW_SINCE(2, 2, 9, 22, 0xba6u, 0x9ebu)))), 0x10000000u, msg_mini_map_file);
            store_mini_map_data_549708();
            if (NAV_SESSION_UI_DATA->mini_map_ready == 1u) {
                if (g2_nav_a_loading_label_200747ec != NULL &&
                    NAV_VALID_BEFORE_922(g2_nav_a_loading_label_200747ec))
                    audio_uart_page_43ded4(g2_nav_a_loading_label_200747ec, LV_OBJ_FLAG_HIDDEN);
                g2_nav_compass_shown_20074fee = 1u;
            }
        }
        if (cmd == NAV_CMD_MAX_MAP_FILE) {
            NAV_LOG(4u, G2_FW_SINCE(2, 3, 2, 14, 3117u, G2_FW_SINCE(2, 3, 0, 24, 3023u, G2_FW_SINCE(2, 2, 10, 10, 3016u, G2_FW_SINCE(2, 2, 9, 22, 0xbb3u, 0x9f7u)))), 0x10000000u, msg_max_map_file);
            store_max_map_data_549994();
            if (NAV_SESSION_UI_DATA->max_map_ready == 1u) {
                if (g2_nav_b_loading_label_20074780 != NULL &&
                    NAV_VALID_BEFORE_922(g2_nav_b_loading_label_20074780))
                    audio_uart_page_43ded4(g2_nav_b_loading_label_20074780, LV_OBJ_FLAG_HIDDEN);
                if (g2_nav_max_map_img_2007477c != NULL &&
                    NAV_VALID_BEFORE_922(g2_nav_max_map_img_2007477c))
                    (void)navigation_set_max_map_data_5458a2(g2_nav_max_map_img_2007477c,
                                                             NAV_SESSION_MAX_MAP_DECODE);
            }
        }
        if (cmd == NAV_CMD_ERROR_INFO) {
            NAV_LOG(4u, G2_FW_SINCE(2, 3, 2, 14, 3130u, G2_FW_SINCE(2, 3, 0, 24, 3036u, G2_FW_SINCE(2, 2, 10, 10, 3029u, G2_FW_SINCE(2, 2, 9, 22, 0xbc0u, 0xa04u)))), 0x10000000u, msg_error_info_msg);
            g2_navigation_ui_state_20074fed = NAV_STATE_EXIT_PAGE;
            nav_write_exit_record(2u);
            g2_nav_var_2007474c = 1u;
            g2_nav_var_20074748 = NAV_EXIT_COUNTDOWN;
            navigation_send_type_6_shared(input, 0u);
#if G2_FW_AT_LEAST(2, 2, 9, 22)
            nav_calibrate_anim_drop();   /* 2.2.9.22 0x564072 */
#endif
            if (g2_navigation_page_root_20074718 != NULL)
                audio_uart_page_44d878(g2_navigation_page_root_20074718);
            navigation_ui_startup_failed_exit_page_54787c((uint32_t)value);
        }
        if (cmd == NAV_CMD_EXIT) {
            nav_exit_fadeout(input);
            NAV_FADEOUT_PENDING_SET();
            nav_write_exit_record(2u);
        }
#if G2_FW_AT_LEAST(2, 2, 9, 22)
        if (cmd == NAV_CMD_HEARTBEAT_TIMEOUT) {
            /* 2.2.9.22 0x564116: the calibration animation is dropped before the root is cleaned. */
            NAV_LOG(4u, G2_FW_SINCE(2, 3, 2, 14, 3161u, G2_FW_SINCE(2, 3, 0, 24, 3067u, G2_FW_SINCE(2, 2, 10, 10, 3060u, 0xbdfu))), 0x10000000u, msg_heartbeat_timeout);
            nav_calibrate_anim_drop();
            audio_uart_page_44d878(g2_navigation_page_root_20074718);
            g2_navigation_ui_state_20074fed = NAV_STATE_BREAK_EXIT;
            navigation_ui_create_break_exit_page_5476e4();
            g2_nav_var_2007474c = 1u;
            nav_write_exit_record(3u);
            g2_nav_var_20074748 = NAV_EXIT_COUNTDOWN;
        }
#else
        if (cmd == NAV_CMD_HEARTBEAT_TIMEOUT)
            nav_heartbeat_timeout(0xa1eu, 1);
#endif
        if (cmd == NAV_CMD_SYSTEM_EXIT)
            nav_system_exit(G2_FW_SINCE(2, 3, 0, 24, 3082u, G2_FW_SINCE(2, 2, 10, 10, 3075u, G2_FW_SINCE(2, 2, 9, 22, 0xbeeu, 0xa28u))));
        else
            NAV_LOG(2u, G2_FW_SINCE(2, 3, 2, 14, 3180u, G2_FW_SINCE(2, 3, 0, 24, 3086u, G2_FW_SINCE(2, 2, 10, 10, 3079u, G2_FW_SINCE(2, 2, 9, 22, 0xbf2u, 0xa2du)))), 0x08400000u, msg_unknown_cmd, (uint32_t)cmd);
        break;

    case NAV_STATE_MAP:
#if G2_FW_AT_LEAST(2, 2, 10, 10)
        g2_navigation_map_state_seen_1010 = 1u; /* 2.2.10.10 0x566c54 */
#endif
#if G2_FW_AT_LEAST(2, 2, 9, 22)
        /* 2.2.9.22 0x564244: end session (0xf8) and travel mode change (0xf9) from the map menu. Both replace the
         * map with a centered status label and drop the map menu; end session goes back to idle (waiting for a
         * new route), mode change to route loading. */
        if (cmd == NAV_CMD_END_SESSION || cmd == NAV_CMD_MODE_CHANGE) {
            const char *key;
            if (cmd == NAV_CMD_END_SESSION) {
                NAV_FN_LOG(4u, fn_reflash, G2_FW_SINCE(2, 3, 2, 14, 3189u, G2_FW_SINCE(2, 3, 0, 24, 3095u, G2_FW_SINCE(2, 2, 10, 10, 3088u, 0xbfbu))), 0x10000000u,
                           "navigation_ui_reflash_page_handler: receive running end session");
                if (g2_navigation_menu_req_20076b1c != 0u) {
                    NAV_FN_LOG(2u, fn_reflash, G2_FW_SINCE(2, 3, 2, 14, 3193u, G2_FW_SINCE(2, 3, 0, 24, 3099u, G2_FW_SINCE(2, 2, 10, 10, 3092u, 0xbffu))), 0x08400000u,
                               "end session: cancel in-flight switch pairing (req=%u)", g2_navigation_menu_req_20076b1c);
                    g2_navigation_menu_req_20076b1c = 0u;
                    g2_navigation_pending_method_20076b20 = 0u;
                }
                key = nav_id_start;
            } else {
                NAV_FN_LOG(4u, fn_reflash, G2_FW_SINCE(2, 3, 2, 14, 3213u, G2_FW_SINCE(2, 3, 0, 24, 3119u, G2_FW_SINCE(2, 2, 10, 10, 3112u, 0xc13u))), 0x10000000u,
                           "navigation_ui_reflash_page_handler: receive running mode change");
                key = nav_id_switching_travel_mode;
            }
            audio_uart_page_44d878(g2_navigation_page_root_20074718);
            void *label = audio_uart_page_499416(g2_navigation_page_root_20074718);
            audio_uart_page_43f506(label, LV_SIZE_CONTENT);
            audio_uart_page_43f568(label, LV_SIZE_CONTENT);
            audio_uart_page_43f6ac(label, LV_ALIGN_CENTER);
            audio_uart_page_49942e(label, audio_uart_page_45fffe(key, audio_uart_page_460084(key)));
            audio_uart_page_44143e(label, audio_uart_ring_primary_head_cell, 0u);
            if (cmd == NAV_CMD_END_SESSION) {
                g2_navigation_ui_state_20074fed = NAV_STATE_IDLE;
                g2_navigation_map_cache_ready_922 = 0u; /* 2.2.9.22 0x564354 */
            } else {
                g2_navigation_ui_state_20074fed = NAV_STATE_ROUTE_LOADING;
            }
            menu_set_custom_46319e(NULL, 0u, NAV_MENU_OWNER, 1u);
            NAV_FN_LOG(4u, fn_reflash, cmd == NAV_CMD_END_SESSION ? G2_FW_SINCE(2, 3, 0, 24, 3114u, G2_FW_SINCE(2, 2, 10, 10, 3107u, 0xc0eu)) : G2_FW_SINCE(2, 3, 0, 24, 3130u, G2_FW_SINCE(2, 2, 10, 10, 3123u, 0xc1eu)), 0x10000000u,
                       "navigation_ui_reflash_page_handler: jump to wait map data page");
            return 0;
        }
#endif
        if (cmd == NAV_CMD_INPUT) {
            NAV_LOG(4u, G2_FW_SINCE(2, 3, 2, 14, 3229u, G2_FW_SINCE(2, 3, 0, 24, 3135u, G2_FW_SINCE(2, 2, 10, 10, 3128u, G2_FW_SINCE(2, 2, 9, 22, 0xc23u, 0xa36u)))), 0x10000000u, msg_input_event);
            if (input == NAV_INPUT_DOUBLE_CLICK) {
                system_close_page_factory_0046ae9c(1u, NAV_APP_ID);
                return 0;
            }
        }
        if (cmd == NAV_CMD_BASIC_INFO) {
            NAV_LOG(4u, G2_FW_SINCE(2, 3, 2, 14, 3239u, G2_FW_SINCE(2, 3, 0, 24, 3145u, G2_FW_SINCE(2, 2, 10, 10, 3138u, G2_FW_SINCE(2, 2, 9, 22, 0xc2du, 0xa40u)))), 0x10000000u, msg_basic_info);
            if ((uint8_t)audio_uart_lv_obj_has_flag_43e0e0(g2_nav_container_c_200747c8,
                                                           LV_OBJ_FLAG_HIDDEN) == 0u) {
                NAV_LOG(3u, G2_FW_SINCE(2, 3, 2, 14, 3242u, G2_FW_SINCE(2, 3, 0, 24, 3148u, G2_FW_SINCE(2, 2, 10, 10, 3141u, G2_FW_SINCE(2, 2, 9, 22, 0xc30u, 0xa43u)))), 0x0c000000u, msg_basic_info_clear_label);
                audio_uart_page_43ded4(g2_nav_container_c_200747c8, LV_OBJ_FLAG_HIDDEN);
            }
            navigation_ui_sync_navigation_info_5495a8();
#if G2_FW_AT_LEAST(2, 2, 10, 10)
            /* 2.2.10.10 0x566ffc: the map state takes the index of each basic info that carries one. */
            if (NAV_SESSION_UI_DATA->basic_info_has_index == 1u) {
                NAV_FN_LOG(4u, fn_reflash, G2_FW_SINCE(2, 3, 2, 14, 3247u, G2_FW_SINCE(2, 3, 0, 24, 3153u, 0xc4au)), 0x10400000u,
                           "navigation_ui_reflash_page_handler: basic info index is %d",
                           NAV_SESSION_UI_DATA->basic_info_index);
                g2_navigation_map_reflash_index_1010 = NAV_SESSION_UI_DATA->basic_info_index;
            }
#endif
            navigation_send_type_7_shared(input, 0u);
            navigation_ui_update_map_texts_5464b8();
        }
        if (cmd == NAV_CMD_MINI_MAP_FILE) {
            NAV_LOG(4u, G2_FW_SINCE(2, 3, 2, 14, 3255u, G2_FW_SINCE(2, 3, 0, 24, 3161u, G2_FW_SINCE(2, 2, 10, 10, 3154u, G2_FW_SINCE(2, 2, 9, 22, 0xc39u, 0xa4cu)))), 0x10000000u, msg_mini_map_file);
            store_mini_map_data_549708();
            if (NAV_SESSION_UI_DATA->mini_map_ready == 1u) {
                /* LVGL rotation is in 0.1 degree: 3600 - heading * 10. */
                (void)navigation_update_rotated_img_54e660(g2_nav_a_compass_img_200747e8,
                                                           NAV_SESSION_MINI_MAP_DECODE,
                                                           0xaa, 0xaa,
                                                           g2_nav_compass_heading_2007480c * -10 + 0xe10,
                                                           4u);
                g2_nav_compass_shown_20074fee = 1u;
                audio_uart_page_43ded4(g2_nav_a_loading_label_200747ec, LV_OBJ_FLAG_HIDDEN);
            } else {
                audio_uart_page_43dfa4(g2_nav_a_loading_label_200747ec, LV_OBJ_FLAG_HIDDEN);
            }
        }
        if (cmd == NAV_CMD_MAX_MAP_FILE) {
            NAV_LOG(4u, G2_FW_SINCE(2, 3, 2, 14, 3285u, G2_FW_SINCE(2, 3, 0, 24, 3191u, G2_FW_SINCE(2, 2, 10, 10, 3184u, G2_FW_SINCE(2, 2, 9, 22, 0xc57u, 0xa6au)))), 0x10000000u, msg_max_map_file);
            store_max_map_data_549994();
            if (NAV_SESSION_UI_DATA->max_map_ready == 1u) {
                (void)navigation_set_max_map_data_5458a2(g2_nav_max_map_img_2007477c,
                                                         NAV_SESSION_MAX_MAP_DECODE);
                audio_uart_page_43ded4(g2_nav_b_loading_label_20074780, LV_OBJ_FLAG_HIDDEN);
            }
        }
        if (cmd == NAV_CMD_INPUT) {
            NAV_LOG(4u, G2_FW_SINCE(2, 3, 2, 14, 3295u, G2_FW_SINCE(2, 3, 0, 24, 3201u, G2_FW_SINCE(2, 2, 10, 10, 3194u, G2_FW_SINCE(2, 2, 9, 22, 0xc61u, 0xa74u)))), 0x10000000u, msg_input_event);
            if (input == NAV_INPUT_CLICK) {
                NAV_LOG(4u, G2_FW_SINCE(2, 3, 2, 14, 3297u, G2_FW_SINCE(2, 3, 0, 24, 3203u, G2_FW_SINCE(2, 2, 10, 10, 3196u, G2_FW_SINCE(2, 2, 9, 22, 0xc63u, 0xa76u)))), 0x10000000u, msg_clicked_event);
                if (g2_nav_animation_running_20074fec == 1u) {
                    NAV_LOG(4u, G2_FW_SINCE(2, 3, 2, 14, 3299u, G2_FW_SINCE(2, 3, 0, 24, 3205u, G2_FW_SINCE(2, 2, 10, 10, 3198u, G2_FW_SINCE(2, 2, 9, 22, 0xc65u, 0xa78u)))), 0x10000000u, msg_anim_running_push);
                    (void)ui_common_api_fn_00509ca2(g2_nav_event_fifo_20074734, data + 1, 5u);
                } else if (g2_nav_container_b_shown_2007473c == 0u) {
                    g2_nav_container_b_shown_2007473c = 1u;
                    NAV_LOG(4u, G2_FW_SINCE(2, 3, 2, 14, 3304u, G2_FW_SINCE(2, 3, 0, 24, 3210u, G2_FW_SINCE(2, 2, 10, 10, 3203u, G2_FW_SINCE(2, 2, 9, 22, 0xc6au, 0xa7du)))), 0x10000000u, msg_show_container_b);
                    navigation_show_container_B_thunk_54853a();
                    navigation_send_type_14_allocating(2u);
                } else {
                    g2_nav_container_b_shown_2007473c = 0u;
                    NAV_LOG(4u, G2_FW_SINCE(2, 3, 2, 14, 3309u, G2_FW_SINCE(2, 3, 0, 24, 3215u, G2_FW_SINCE(2, 2, 10, 10, 3208u, G2_FW_SINCE(2, 2, 9, 22, 0xc6fu, 0xa82u)))), 0x10000000u, msg_hide_container_b);
                    navigation_hide_container_B_thunk_548542();
                    navigation_send_type_14_allocating(1u);
                }
            } else if (input == NAV_INPUT_COMPASS) {
                NAV_LOG(4u, G2_FW_SINCE(2, 3, 2, 14, 3315u, G2_FW_SINCE(2, 3, 0, 24, 3221u, G2_FW_SINCE(2, 2, 10, 10, 3214u, G2_FW_SINCE(2, 2, 9, 22, 0xc75u, 0xa88u)))), 0x10000000u, msg_compass_event);
                if (g2_nav_compass_enabled_20074808 == 1u) {
                    g2_nav_compass_heading_2007480c = value;
                    navigation_send_type_15_allocating(g2_nav_compass_heading_2007480c);
                    NAV_LOG(4u, G2_FW_SINCE(2, 3, 2, 14, 3320u, G2_FW_SINCE(2, 3, 0, 24, 3226u, G2_FW_SINCE(2, 2, 10, 10, 3219u, G2_FW_SINCE(2, 2, 9, 22, 0xc7au, 0xa8du)))), 0x10400000u, msg_update_compass_value,
                            g2_nav_compass_heading_2007480c);
                }
                if (NAV_SESSION_UI_DATA->mini_map_ready == 1u &&
                    g2_nav_compass_shown_20074fee == 1u && g2_nav_compass_enabled_20074808 == 1u) {
                    NAV_LOG(4u, G2_FW_SINCE(2, 3, 2, 14, 3324u, G2_FW_SINCE(2, 3, 0, 24, 3230u, G2_FW_SINCE(2, 2, 10, 10, 3223u, G2_FW_SINCE(2, 2, 9, 22, 0xc7eu, 0xa91u)))), 0x10000000u, msg_update_rotated_img);
                    (void)navigation_update_rotated_img_54e660(g2_nav_a_compass_img_200747e8,
                                                               NAV_SESSION_MINI_MAP_DECODE,
                                                               0xaa, 0xaa,
                                                               g2_nav_compass_heading_2007480c * -10 + 0xe10,
                                                               4u);
                    audio_uart_page_43ded4(g2_nav_a_loading_label_200747ec, LV_OBJ_FLAG_HIDDEN);
                }
                g2_nav_compass_heading_last_20074810 = value;
                NAV_LOG(3u, G2_FW_SINCE(2, 3, 2, 14, 3346u, G2_FW_SINCE(2, 3, 0, 24, 3252u, G2_FW_SINCE(2, 2, 10, 10, 3245u, G2_FW_SINCE(2, 2, 9, 22, 0xc94u, 0xaa7u)))), 0x0c400000u, msg_update_compass_value,
                        g2_nav_compass_heading_last_20074810);
            }
        }
        if (cmd == NAV_CMD_EXIT) {
            nav_exit_fadeout(input);
            NAV_FADEOUT_PENDING_SET();
            nav_write_exit_record(2u);
        }
        if (cmd == NAV_CMD_HEARTBEAT_TIMEOUT)
            nav_heartbeat_timeout(G2_FW_SINCE(2, 3, 0, 24, 3270u, G2_FW_SINCE(2, 2, 10, 10, 3263u, G2_FW_SINCE(2, 2, 9, 22, 0xca6u, 0xabau))), 1);
        if (cmd == NAV_CMD_COMPLETE) {
            NAV_LOG(4u, G2_FW_SINCE(2, 3, 2, 14, 3375u, G2_FW_SINCE(2, 3, 0, 24, 3281u, G2_FW_SINCE(2, 2, 10, 10, 3274u, G2_FW_SINCE(2, 2, 9, 22, 0xcb1u, 0xac5u)))), 0x10000000u, msg_navigation_complete);
            g2_navigation_ui_state_20074fed = NAV_STATE_EXIT_PAGE;
            g2_nav_var_2007474c = 1u;
            g2_nav_var_20074748 = NAV_EXIT_COUNTDOWN;
            navigation_send_type_11_shared(input, 0u);
            audio_uart_page_44d878(g2_navigation_page_root_20074718);
            navigation_ui_completed_exit_page_5479c8();
            nav_write_exit_record(2u);
        }
        if (cmd == NAV_CMD_RECALCULATING) {
            NAV_LOG(4u, G2_FW_SINCE(2, 3, 2, 14, 3387u, G2_FW_SINCE(2, 3, 0, 24, 3293u, G2_FW_SINCE(2, 2, 10, 10, 3286u, G2_FW_SINCE(2, 2, 9, 22, 0xcbdu, 0xad1u)))), 0x10000000u, msg_recalculating);
            navigation_send_type_10_shared(input, 0u);
            audio_uart_page_43dfa4(g2_nav_container_c_200747c8, LV_OBJ_FLAG_HIDDEN);
            g2_nav_compass_shown_20074fee = 0u;
            audio_uart_page_43dfa4(g2_nav_a_loading_label_200747ec, LV_OBJ_FLAG_HIDDEN);
            audio_uart_page_43dfa4(g2_nav_b_loading_label_20074780, LV_OBJ_FLAG_HIDDEN);
            audio_uart_page_498680(g2_nav_max_map_img_2007477c, NULL);
            audio_uart_page_498680(g2_nav_a_compass_img_200747e8, NULL);
            /* Drop every received record. */
            (void)osMutexAcquire(g2_navigation_mutex, 0xffffffffu);
            g2_nav_var_20074758 = 0u;
            (void)aeabi_memset_43c0e4(&g2_navigation_location_list_20376c38, 0x55c, 0);
            (void)aeabi_memset_43c0e4(&g2_navigation_info_staging_2037bdd0, G2_FW_SINCE(2, 2, 10, 10, 0x194, 0x18c), 0);
            (void)aeabi_memset_43c0e4(NAV_SESSION_MINI_MAP_DATA, 0x4674, 0);
            (void)aeabi_memset_43c0e4(NAV_SESSION_MAX_MAP_DATA, 0xea7c, 0);
            (void)osMutexRelease(g2_navigation_mutex);
        }
        if (cmd == NAV_CMD_SYSTEM_EXIT)
            nav_system_exit(G2_FW_SINCE(2, 3, 0, 24, 3314u, G2_FW_SINCE(2, 2, 10, 10, 3307u, G2_FW_SINCE(2, 2, 9, 22, 0xcd2u, 0xae6u))));
        break;

    case NAV_STATE_EXIT_PAGE:
        nav_exit_page_state(cmd, input, G2_FW_SINCE(2, 3, 0, 24, 3344u, G2_FW_SINCE(2, 2, 10, 10, 3337u, G2_FW_SINCE(2, 2, 9, 22, 0xcf0u, 0xb06u))), G2_FW_SINCE(2, 3, 0, 24, 3349u, G2_FW_SINCE(2, 2, 10, 10, 3342u, G2_FW_SINCE(2, 2, 9, 22, 0xcf5u, 0xb0cu))));
        break;
    case NAV_STATE_7:
        nav_exit_page_state(cmd, input, G2_FW_SINCE(2, 3, 0, 24, 3375u, G2_FW_SINCE(2, 2, 10, 10, 3368u, G2_FW_SINCE(2, 2, 9, 22, 0xd0fu, 0xb28u))), G2_FW_SINCE(2, 3, 0, 24, 3381u, G2_FW_SINCE(2, 2, 10, 10, 3374u, G2_FW_SINCE(2, 2, 9, 22, 0xd15u, 0xb2fu))));
        break;
    case NAV_STATE_BREAK_EXIT:
        nav_exit_page_state(cmd, input, G2_FW_SINCE(2, 3, 0, 24, 3408u, G2_FW_SINCE(2, 2, 10, 10, 3401u, G2_FW_SINCE(2, 2, 9, 22, 0xd30u, 0xb4cu))), G2_FW_SINCE(2, 3, 0, 24, 3413u, G2_FW_SINCE(2, 2, 10, 10, 3406u, G2_FW_SINCE(2, 2, 9, 22, 0xd35u, 0xb52u))));
        break;

    default:
        NAV_LOG(2u, G2_FW_SINCE(2, 3, 2, 14, 3516u, G2_FW_SINCE(2, 3, 0, 24, 3422u, G2_FW_SINCE(2, 2, 10, 10, 3415u, G2_FW_SINCE(2, 2, 9, 22, 0xd3eu, 0xb5cu)))), 0x08400000u, msg_unknown_state, (uint32_t)g2_navigation_ui_state_20074fed);
        break;
    }
    return 0;
}
