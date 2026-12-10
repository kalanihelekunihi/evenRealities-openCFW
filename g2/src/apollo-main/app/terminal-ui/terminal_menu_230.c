/* Terminal system-menu entry, added in 2.3.0.24 (stock terminal.c 0x601af8..0x601d01).
 * While the terminal runs with more than one agent it registers a custom menu tree with
 * the menu page (owner app 0x30): a "view options" node whose children are "all sessions"
 * followed by one entry per agent.  Picking an entry selects that agent as the session
 * filter, syncs the filter to the host and refreshes the session list.  Empty below
 * 2.3.0.24. */
#include <stdint.h>

#if G2_FW_AT_LEAST(2, 3, 0, 24)
#include "terminal_i18n.h"

#define TERMINAL_APP_ID 0x30u
#define TERMINAL_MENU_ENTRIES 11u /* "all sessions" + 10 agents */
#define TERMINAL_MENU_NAME 32u

/* Menu node as read by the menu page (g2_menu_node_922_t, 32 bytes). */
typedef struct {
    const void *icon;          /* +0 */
    const char *name;          /* +4 */
    const void *children;      /* +8 */
    uint8_t child_count;       /* +12 */
    uint8_t pad_13[3];
    void (*select_cb)(const uint32_t *agent); /* +16 */
    const uint32_t *agent;     /* +20 */
    uint8_t rest[8];           /* +24 */
} terminal_menu_node_t;
_Static_assert(sizeof(terminal_menu_node_t) == 32u, "menu node 32 bytes");

extern uint8_t audio_td_state[];
extern uint8_t *audio_td_agent_at_6028e8(uint32_t index);
extern int32_t audio_td_agent_select_602908(uint32_t agent);
extern uint32_t audio_terminal_agent_filter_sync_5ec01a(uint32_t agent);
extern uint32_t audio_terminal_request_display(uint8_t event, uint32_t value);
extern void menu_set_custom_46319e(const void *nodes, uint8_t count, uint32_t owner_sid,
                                   uint8_t hide);              /* 2.3.0.24 0x45ed92 */
extern void menu_submenu_set_selected_4688ba(const void *node, int8_t value); /* 0x464456 */
extern void audio_uart_buffer_zero(void *dst, uint32_t len, uint32_t fill);
extern void *audio_queue_copy_bytes(void *dst, const void *src, uint32_t len);
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t, const char *, const char *, const char *,
                               uint32_t, const char *, ...);
extern uint32_t compressed_log_output(uint32_t, const char *, const char *, ...);

static terminal_menu_node_t terminal_menu_entries[TERMINAL_MENU_ENTRIES]; /* RAM 0x20071dbc */
static terminal_menu_node_t terminal_menu_root;                           /* RAM 0x20076ab4 */
static char terminal_menu_names[TERMINAL_MENU_ENTRIES][TERMINAL_MENU_NAME]; /* RAM 0x20071f1c */
static uint32_t terminal_menu_agents[TERMINAL_MENU_ENTRIES];               /* RAM 0x200766a8, 0 = all */

static const char module[] = "terminal";
static const char path[] = G2_STOCK_ROOT "\\app\\gui\\terminal\\terminal.c";
static const char select_function[] = "terminal_menu_agent_select";
static const char rejected[] = "reject terminal agent filter: %lu";
static const char rejected_short[] = "[terminal]reject terminal agent filter: %lu";

static uint32_t td_word(uint32_t offset) {
    return *(const uint32_t *)(const void *)(audio_td_state + offset);
}

/* Stock 0x601af8: menu callback; the user word points at the agent id (0 = all). */
static void terminal_menu_agent_select(const uint32_t *user) {
    uint32_t agent = user != 0 ? *user : 0u;
    uint32_t count = td_word(0x952cu);
    int32_t selected = -1;
    if (audio_td_agent_select_602908(agent) != 0) {
        if ((audio_log_flags() & 2u) != 0u)
            audio_log_extended(1u, module, path, select_function, G2_FW_SINCE(2, 3, 2, 14, 62u, 0x3bu), rejected, agent);
        if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
            (void)compressed_log_output(0x04400000u, rejected_short, rejected_short, agent);
        return;
    }
    for (uint32_t i = 0u; i <= count; ++i) {
        if (terminal_menu_agents[i] == agent) {
            selected = (int32_t)i;
            break;
        }
    }
    menu_submenu_set_selected_4688ba(&terminal_menu_root, (int8_t)selected);
    (void)audio_terminal_agent_filter_sync_5ec01a(agent);
    (void)audio_terminal_request_display(25u, 0u); /* SL_UPDATE */
}

/* 2.3.0.24 0x601b92: copy a length-prefixed agent name (u16 length at +4, text at +6),
 * cut at a UTF-8 character boundary to fit `capacity` with its terminator. */
static void terminal_menu_copy_name(char *dst, uint32_t capacity, const uint8_t *agent) {
    if (dst == 0 || capacity == 0u || agent == 0)
        return;
    uint32_t len = *(const uint16_t *)(const void *)(agent + 4u);
    if (len >= capacity) {
        len = capacity - 1u;
        while (len != 0u && (agent[6u + len] & 0xc0u) == 0x80u)
            --len;
    }
    (void)audio_queue_copy_bytes(dst, agent + 6u, len);
    dst[len] = '\0';
}

/* Stock 0x601bd8: register (show != 0 and two or more agents) or clear the menu tree. */
void audio_terminal_system_menu_build_601bd8(uint32_t show) {
    uint32_t count = td_word(0x952cu);
    uint8_t selected = 0u;
    if ((uint8_t)show == 0u || count < 2u) {
        menu_set_custom_46319e(0, 0u, TERMINAL_APP_ID, 0u);
        return;
    }
    audio_uart_buffer_zero(terminal_menu_entries, sizeof(terminal_menu_entries), 0u);
    audio_uart_buffer_zero(&terminal_menu_root, sizeof(terminal_menu_root), 0u);
    audio_uart_buffer_zero(terminal_menu_names, sizeof(terminal_menu_names), 0u);
    terminal_menu_agents[0] = 0u;
    terminal_menu_entries[0].name = TUI_TEXT(0, "ID_TERMINAL_ALL_SESSIONS");
    terminal_menu_entries[0].agent = &terminal_menu_agents[0];
    terminal_menu_entries[0].select_cb = terminal_menu_agent_select;
    for (uint32_t i = 0u; i < count; ++i) {
        const uint8_t *agent = audio_td_agent_at_6028e8(i);
        terminal_menu_agents[i + 1u] = agent != 0 ? *(const uint32_t *)(const void *)agent : 0u;
        terminal_menu_copy_name(terminal_menu_names[i + 1u], TERMINAL_MENU_NAME, agent);
        terminal_menu_entries[i + 1u].name = terminal_menu_names[i + 1u];
        terminal_menu_entries[i + 1u].agent = &terminal_menu_agents[i + 1u];
        terminal_menu_entries[i + 1u].select_cb = terminal_menu_agent_select;
        if (terminal_menu_agents[i + 1u] == td_word(0x9530u))
            selected = (uint8_t)(i + 1u);
    }
    terminal_menu_root.name = TUI_TEXT(0, "ID_TERMINAL_VIEW_OPTIONS");
    terminal_menu_root.children = terminal_menu_entries;
    terminal_menu_root.child_count = (uint8_t)(count + 1u);
    menu_set_custom_46319e(&terminal_menu_root, 1u, TERMINAL_APP_ID, 0u);
    menu_submenu_set_selected_4688ba(&terminal_menu_root, (int8_t)selected);
}
#endif
