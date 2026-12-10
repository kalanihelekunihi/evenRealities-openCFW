/*
 * Navigation session buffers.
 *
 * 2.3.2.14 moves the seven navigation buffers from static RAM to the file heap. The startup page
 * allocates them (navigation_session_buffers_alloc_locked 0x567f9a, one navigation_session_malloc
 * 0x567f26 call each, 292296 bytes in total) and the exit page frees them
 * (navigation_session_buffers_free_locked 0x5680de). Every user loads the pointer from its cell.
 * Older versions keep the static buffers; the NAV_SESSION_* names expand to them there.
 *
 * Include after the file's g2_navigation_ui_data_t typedef.
 */
#ifndef G2_NAVIGATION_SESSION_BUFFERS_H
#define G2_NAVIGATION_SESSION_BUFFERS_H

#include <stdint.h>
#include "../../include/g2_fw_version.h"

#if G2_FW_AT_LEAST(2, 3, 2, 14)
extern uint8_t *g2_nav_mini_map_data_20077c54;                    /* 18036 B "mini_map_data" (mini map cache) */
extern uint8_t *g2_nav_max_map_data_20077c58;                     /* 60028 B "max_map_data" (max map cache) */
extern g2_navigation_ui_data_t *g2_nav_disp_origin_data_20077c5c; /* 0x13260 B "disp_origin_data" (UI record) */
extern uint8_t *g2_nav_mini_map_decode_20077c60;                  /* 18000 B "mini_map_decode" */
extern uint8_t *g2_nav_max_map_decode_20077c64;                   /* 60000 B "max_map_decode" */
extern uint8_t *g2_nav_img_input_20077c68;                        /* 28900 B "img_input" */
extern uint8_t *g2_nav_img_rotated_20077c6c;                      /* 28900 B "img_rotated" */
extern uint8_t g2_nav_session_buffers_allocated_20078677;

#define NAV_SESSION_MINI_MAP_DATA g2_nav_mini_map_data_20077c54
#define NAV_SESSION_MAX_MAP_DATA g2_nav_max_map_data_20077c58
#define NAV_SESSION_UI_DATA g2_nav_disp_origin_data_20077c5c
#define NAV_SESSION_MINI_MAP_DECODE g2_nav_mini_map_decode_20077c60
#define NAV_SESSION_MAX_MAP_DECODE g2_nav_max_map_decode_20077c64

uint8_t navigation_session_buffers_allocated(void);   /* 2.3.2.14 0x567f1e */
void *navigation_session_malloc(uint32_t size, const char *name); /* 2.3.2.14 0x567f26 */
void navigation_session_buffers_alloc_locked(void);   /* 2.3.2.14 0x567f9a */
void navigation_session_buffers_free_locked(void);    /* 2.3.2.14 0x5680de */
#else
extern g2_navigation_ui_data_t g2_navigation_ui_data_202c0d70;     /* RAM 0x202c0d70 */
extern uint8_t g2_nav_buf_202e4fc8[0xea7c];                        /* RAM 0x202e4fc8 max map cache */
extern uint8_t g2_navigation_max_map_decode_202f3a44[60000u];      /* RAM 0x202f3a44 BMP */
extern uint8_t g2_nav_buf_20329600[0x4674];                        /* RAM 0x20329600 mini map cache */
extern uint8_t g2_navigation_mini_map_decode_2032dc74[18000u];     /* RAM 0x2032dc74 BMP */

#define NAV_SESSION_MINI_MAP_DATA g2_nav_buf_20329600
#define NAV_SESSION_MAX_MAP_DATA g2_nav_buf_202e4fc8
#define NAV_SESSION_UI_DATA (&g2_navigation_ui_data_202c0d70)
#define NAV_SESSION_MINI_MAP_DECODE g2_navigation_mini_map_decode_2032dc74
#define NAV_SESSION_MAX_MAP_DECODE g2_navigation_max_map_decode_202f3a44
#endif

#endif /* G2_NAVIGATION_SESSION_BUFFERS_H */
