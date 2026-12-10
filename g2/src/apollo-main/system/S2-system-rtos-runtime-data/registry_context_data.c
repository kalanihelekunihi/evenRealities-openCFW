/* UI page registry contexts of the system-owned registry rows
 * (system/ui-registry/ui_registry_table.c, flash table 0x6a44b0). Each is a
 * 28-byte initialised .data page context: +0 page id, +4 page root object
 * (set at runtime), +0x08..+0x13 page words, +0x14..+0x17 page bytes, +0x18
 * page event handler. Values are from the decoded startup init image (RAM
 * 0x20000000..0x20004557); the size is the stride to the next stock object
 * (0x1c in every case). Handlers are resolved by address. */
#include <stdint.h>

typedef struct {
    uint32_t page_id;     /* +0x00 */
    void *root;           /* +0x04 page root object */
    uint32_t word_08;     /* +0x08 */
    uint32_t word_0c;     /* +0x0c (menu: animation time) */
    uint32_t word_10;     /* +0x10 */
    uint8_t byte_14;      /* +0x14 */
    uint8_t byte_15;      /* +0x15 */
    uint8_t byte_16;      /* +0x16 */
    uint8_t byte_17;      /* +0x17 */
    void (*handler)(void); /* +0x18 page event handler */
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    const char *name;     /* +0x1c 2.2.9.22: page name, set by the app on INIT (navigation 0x59e034) */
#endif
#if G2_FW_AT_LEAST(2, 3, 2, 14)
    void (*anim_hook)(void *, uint8_t, void *); /* +0x20 2.3.2.14: custom page animation (display_audio_start) */
#endif
} g2_ui_page_context_t;
#if G2_FW_AT_LEAST(2, 3, 2, 14)
#define CTX_NAME_INIT , 0, 0
_Static_assert(sizeof(g2_ui_page_context_t) == 0x24u, "registry page context");
#elif G2_FW_AT_LEAST(2, 2, 9, 22)
#define CTX_NAME_INIT , 0
_Static_assert(sizeof(g2_ui_page_context_t) == 0x20u, "registry page context");
#else
#define CTX_NAME_INIT
_Static_assert(sizeof(g2_ui_page_context_t) == 0x1cu, "registry page context");
#endif

void evenhub_loading_page_event_handler_492cee(void); /* 0x492cee */
void evenhub_page_event_handler_4e0d3a(void); /* 0x4e0d3a */
void menu_key_handler_463204(void); /* 0x463204 */
void navigation_page_event_handler_585ce0(void); /* 0x585ce0 */
void onboarding_page_event_handler(void); /* 0x468c68 */
void translate_page_event_handler_59efe0(void); /* 0x59efe0 */

/* RAM 0x20000b1c */
g2_ui_page_context_t audio_uart_registry_context_20000b1c = {
    0xffeu, 0, 0x00000000u, 0x0u, 0x0u, 0x00u, 0x00u, 0x64u, 0x01u, evenhub_loading_page_event_handler_492cee CTX_NAME_INIT};
/* RAM 0x20000b38 */
g2_ui_page_context_t audio_uart_registry_context_20000b38 = {
    0xe0u, 0, 0x00000000u, 0x0u, 0x0u, 0x00u, 0x00u, 0x64u, 0x01u, evenhub_page_event_handler_4e0d3a CTX_NAME_INIT};
/* RAM 0x20002ca8 */
g2_ui_page_context_t audio_uart_registry_context_20002ca8 = {
    0x3u, 0, 0x01000000u, 0xfau, 0x0u, 0x64u, 0x00u, 0xffu, 0x01u, menu_key_handler_463204 CTX_NAME_INIT};
/* RAM 0x20002ce0 */
g2_ui_page_context_t audio_uart_registry_context_20002ce0 = {
    0x8u, 0, 0x00000000u, 0x0u, 0x0u, 0x00u, 0x00u, 0x64u, 0x01u, navigation_page_event_handler_585ce0 CTX_NAME_INIT};
/* RAM 0x20002e34 */
g2_ui_page_context_t audio_uart_registry_context_20002e34 = {
    0x10u, 0, 0x00000000u, 0x0u, 0x0u, 0x00u, 0x00u, 0x64u, 0x01u, onboarding_page_event_handler CTX_NAME_INIT};
/* RAM 0x2000418c */
g2_ui_page_context_t audio_uart_registry_context_2000418c = {
    0x5u, 0, 0x00000000u, 0x0u, 0x0u, 0x00u, 0x00u, 0x00u, 0x01u, translate_page_event_handler_59efe0 CTX_NAME_INIT};
#if G2_FW_AT_LEAST(2, 2, 9, 22)
void brightness_page_event_handler_5c10c4(void); /* 2.2.9.22 0x5c10c4 */
/* 2.2.9.22 RAM 0x200004b4: brightness app 0x111 (registry row 0x6be470), init image values. */
g2_ui_page_context_t audio_uart_registry_context_200004b4 = {
    0x111u, 0, 0x01000000u, 0xfau, 0x0u, 0x64u, 0x00u, 0xc8u, 0x01u, brightness_page_event_handler_5c10c4 CTX_NAME_INIT};
#endif
#if G2_FW_AT_LEAST(2, 3, 0, 24)
void system_hint_page_event_handler(void); /* 2.3.0.24 0x4fef22 */
/* 2.3.0.24 RAM 0x200049cc: system hint app 0x113 (registry row 0x6c62d8), init image values. */
g2_ui_page_context_t audio_uart_registry_context_200049cc = {
    0x113u, 0, 0x01000002u, 0xfau, 0x0u, 0x64u, 0x00u, 0x5au, 0x01u, system_hint_page_event_handler CTX_NAME_INIT};
#endif
