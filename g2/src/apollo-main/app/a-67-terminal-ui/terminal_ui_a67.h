/* Private layout shared by the a-67 terminal UI units: the terminal UI state
 * record at RAM 0x2006e0d0 (0x2a0 bytes, declared elsewhere as
 * audio_terminal_ui_state_base) and the cross-unit helper prototypes. */
#ifndef G2_TERMINAL_UI_A67_H
#define G2_TERMINAL_UI_A67_H

#include <stddef.h>
#include <stdint.h>
#include "g2_fw_version.h"

#if G2_FW_AT_LEAST(2, 3, 0, 24)
/* 2.3.0.24 layout (RAM 0x2006fa18, 0x298 bytes; offsets = TUI_OFF of the fields below, read from
 * terminal_input_event_handler 0x605be6 and its helpers). */
typedef struct {
    uint8_t reserved_000[0x10];
    void *agent_text;           /* +0x010 agent output scroll container */
    uint8_t reserved_014[0x1d8];
    void *confirm_content;      /* +0x1ec interrupt-confirm scroll container */
    uint8_t reserved_1f0[0x1c];
    void *query_panel;          /* +0x20c query panel (scrolling) */
    uint8_t reserved_210[0x4];
    void *query_options;        /* +0x214 option list inside the panel */
    uint8_t reserved_218[0x55];
    uint8_t state;              /* +0x26d terminal UI page state */
    uint8_t reserved_26e;
    uint8_t confirm_sel;        /* +0x26f 0 = yes, 1 = cancel, 2 = content */
    uint8_t query_idx;          /* +0x270 selected query option */
    uint8_t reserved_271;
    int16_t session_idx;        /* +0x272 focused session-list row */
    uint8_t query_browsing;     /* +0x274 1 = free scrolling above the options */
    uint8_t list_locked;        /* +0x275 */
    uint8_t reserved_276[0x4];
    uint8_t output_active;      /* +0x27a query output mode active (was RAM 0x2007502c) */
    uint8_t output_mode;        /* +0x27b query output mode (was RAM 0x2007502d) */
    uint8_t reserved_27c[0x4];
    uint32_t interrupt_session; /* +0x280 session id of the shown interrupt confirm */
    uint8_t reserved_284[0xc];
    uint32_t scroll_tick;       /* +0x290 last accepted throttled scroll */
    uint32_t sync_pending;      /* +0x294 session-switch content sync (nonzero = ignore input) */
} g2_terminal_ui_t;
_Static_assert(offsetof(g2_terminal_ui_t, agent_text) == 0x10, "terminal ui +0x10");
_Static_assert(offsetof(g2_terminal_ui_t, confirm_content) == 0x1ec, "terminal ui +0x1ec");
_Static_assert(offsetof(g2_terminal_ui_t, query_panel) == 0x20c, "terminal ui +0x20c");
_Static_assert(offsetof(g2_terminal_ui_t, query_options) == 0x214, "terminal ui +0x214");
_Static_assert(offsetof(g2_terminal_ui_t, state) == 0x26d, "terminal ui +0x26d");
_Static_assert(offsetof(g2_terminal_ui_t, confirm_sel) == 0x26f, "terminal ui +0x26f");
_Static_assert(offsetof(g2_terminal_ui_t, session_idx) == 0x272, "terminal ui +0x272");
_Static_assert(offsetof(g2_terminal_ui_t, list_locked) == 0x275, "terminal ui +0x275");
_Static_assert(offsetof(g2_terminal_ui_t, output_active) == 0x27a, "terminal ui +0x27a");
_Static_assert(offsetof(g2_terminal_ui_t, interrupt_session) == 0x280, "terminal ui +0x280");
_Static_assert(offsetof(g2_terminal_ui_t, scroll_tick) == 0x290, "terminal ui +0x290");
_Static_assert(sizeof(g2_terminal_ui_t) == 0x298, "terminal ui state is 0x298 bytes (2.3.0.24)");
extern uint8_t audio_terminal_ui_state_base[0x298]; /* RAM 0x2006fa18 */
#else
typedef struct {
    uint8_t reserved_000[0x4];
    void *agent_text;           /* +0x004 agent output scroll container */
    uint8_t reserved_008[0x1ec];
    void *confirm_content;      /* +0x1f4 interrupt-confirm scroll container */
    uint8_t reserved_1f8[0x1c];
    void *query_panel;          /* +0x214 query panel (scrolling) */
    uint8_t reserved_218[0x4];
    void *query_options;        /* +0x21c option list inside the panel */
    uint8_t reserved_220[0x55];
    uint8_t state;              /* +0x275 terminal UI page state */
    uint8_t reserved_276[0x2];
    uint8_t confirm_sel;        /* +0x278 0 = yes, 1 = cancel, 2 = content */
    uint8_t query_idx;          /* +0x279 selected query option */
    int16_t session_idx;        /* +0x27a focused session-list row */
    uint8_t query_browsing;     /* +0x27c 1 = free scrolling above the options */
    uint8_t list_locked;        /* +0x27d */
    uint8_t reserved_27e[0x12];
    uint32_t scroll_tick;       /* +0x290 last accepted throttled scroll */
    uint8_t reserved_294[0x8];
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    uint8_t switch_pending;     /* +0x29c 2.2.9.22: set by session_id_changed 0x601618, cleared by 0x5ff802 */
    uint8_t reserved_29d[0x3];
    uint32_t sync_tick;         /* +0x2a0 session-switch content sync start (2.2.9.22 0x5fe96c) */
#else
    uint32_t sync_tick;         /* +0x29c session-switch content sync start */
#endif
} g2_terminal_ui_t;
_Static_assert(offsetof(g2_terminal_ui_t, confirm_content) == 0x1f4, "terminal ui +0x1f4");
_Static_assert(offsetof(g2_terminal_ui_t, query_panel) == 0x214, "terminal ui +0x214");
_Static_assert(offsetof(g2_terminal_ui_t, query_options) == 0x21c, "terminal ui +0x21c");
_Static_assert(offsetof(g2_terminal_ui_t, state) == 0x275, "terminal ui +0x275");
_Static_assert(offsetof(g2_terminal_ui_t, session_idx) == 0x27a, "terminal ui +0x27a");
_Static_assert(offsetof(g2_terminal_ui_t, scroll_tick) == 0x290, "terminal ui +0x290");
_Static_assert(sizeof(g2_terminal_ui_t) == G2_FW_SINCE(2, 2, 9, 22, 0x2a4, 0x2a0), "terminal ui state is 0x2a0 bytes (2.2.9.22: 0x2a4)");

extern uint8_t audio_terminal_ui_state_base[G2_FW_SINCE(2, 2, 9, 22, 0x2a4, 0x2a0)]; /* RAM 0x2006e0d0 */
#endif /* 2.3.0.24 */
#define G2_TERMINAL_UI ((g2_terminal_ui_t *)(void *)audio_terminal_ui_state_base)

/* Input codes delivered by the input manager. */
#define TERMINAL_KEY_LONG_PRESS 8
#define TERMINAL_KEY_CLICK 10
#define TERMINAL_KEY_SCROLL_UP 0x44
#define TERMINAL_KEY_SCROLL_DOWN 0x45
#define TERMINAL_KEY_DOUBLE_CLICK 0x48
#define TERMINAL_KEY_EXIT 0x4a

/* terminal_query_panel_ui.c (query_panel_align.c). */
uint8_t terminal_ui_query_item_visible_5eb47a(uint8_t idx, int32_t scroll_y);
int32_t terminal_ui_query_first_option_limit_5eb4f6(void);
int32_t terminal_ui_query_panel_get_selected_target_y_5eb646(uint8_t idx, uint8_t keep2);

#endif
