/* Exact stock route matrix at 0x686920; native handler bodies remain unresolved. */
#include <stdint.h>

typedef uint32_t (*audio_conversate_ui_action_handler)(uint32_t, uint32_t);
typedef struct {
    uint8_t next_state;
    uint8_t reserved[3];
    audio_conversate_ui_action_handler handler;
} audio_conversate_ui_route;

extern uint32_t audio_conversate_ui_route_5b1998(uint32_t, uint32_t);
extern uint32_t audio_conversate_ui_route_5b1a14(uint32_t, uint32_t);
extern uint32_t audio_conversate_ui_route_5b29bc(uint32_t, uint32_t);
extern uint32_t audio_conversate_ui_route_5b2a64(uint32_t, uint32_t);
extern uint32_t audio_conversate_ui_route_5b2b74(uint32_t, uint32_t);
extern uint32_t audio_conversate_ui_route_5b2c68(uint32_t, uint32_t);
extern uint32_t audio_conversate_ui_route_5b2d64(uint32_t, uint32_t);
extern uint32_t audio_conversate_ui_route_5b30c8(uint32_t, uint32_t);
extern uint32_t audio_conversate_ui_route_5b32b4(uint32_t, uint32_t);
extern uint32_t audio_conversate_ui_route_5b3398(uint32_t, uint32_t);
extern uint32_t audio_conversate_ui_route_5b34a0(uint32_t, uint32_t);
extern uint32_t audio_conversate_ui_route_5b34b4(uint32_t, uint32_t);
extern uint32_t audio_conversate_ui_route_5b58e8(uint32_t, uint32_t);
extern uint32_t audio_conversate_ui_route_5b59fa(uint32_t, uint32_t);
extern uint32_t audio_conversate_ui_route_5b5b96(uint32_t, uint32_t);
extern uint32_t audio_conversate_ui_route_5b5bf0(uint32_t, uint32_t);
extern uint32_t audio_conversate_ui_route_5b5ed2(uint32_t, uint32_t);
extern uint32_t audio_conversate_ui_route_5b5ef6(uint32_t, uint32_t);
extern uint32_t audio_conversate_ui_route_5b5f44(uint32_t, uint32_t);
extern uint32_t audio_conversate_ui_route_5b6426(uint32_t, uint32_t);
extern uint32_t audio_conversate_ui_route_5b6688(uint32_t, uint32_t);
extern uint32_t audio_conversate_ui_route_5b68d6(uint32_t, uint32_t);
extern uint32_t audio_conversate_ui_route_5b6f8e(uint32_t, uint32_t);
extern uint32_t audio_conversate_ui_route_5b7138(uint32_t, uint32_t);
extern uint32_t audio_conversate_ui_route_5b74ba(uint32_t, uint32_t);
extern uint32_t audio_conversate_ui_route_5b7556(uint32_t, uint32_t);

#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* 2.2.9.22 actions ((state, arg) -> 0 ok / -1 failed), cast to the table handler type. */
extern int32_t conversate_ui_action_end_session_5c6fd0(uint32_t state, uint32_t arg);
extern int32_t conversate_ui_action_end_session_empty_5c70f0(uint32_t state, uint32_t arg);
extern int32_t conversate_ui_action_lang_applied_5c7890(uint32_t state, uint32_t arg);
extern int32_t conversate_ui_action_lang_failed_5c7744(uint32_t state, uint32_t arg);
extern int32_t conversate_ui_action_interface_applied_5c7a34(uint32_t state, uint32_t arg);
extern int32_t conversate_ui_action_interface_failed_5c77dc(uint32_t state, uint32_t arg);
#define CONV_ACT(fn) ((audio_conversate_ui_action_handler)(fn))

/* Stock 2.2.9.22 route matrix at 0x69f4e0 (7 states x 27 events), generated from the stock image: old
 * events 0..18 unchanged, old 19/20 (MENU_EXIT/APP_EXIT) moved to 21/22. */
__attribute__((used, section(".g2_conversate_ui_action_matrix_686920")))
const audio_conversate_ui_route audio_conversate_ui_action_matrix_686920[7][27] = {
    { /* state 0 */
        {0u, {0u, 0u, 0u}, 0}, /* event 0 NONE */
        {3u, {0u, 0u, 0u}, audio_conversate_ui_route_5b58e8}, /* event 1 MENU_START */
        {3u, {0u, 0u, 0u}, audio_conversate_ui_route_5b59fa}, /* event 2 PREP_NOTE_LIST */
        {1u, {0u, 0u, 0u}, audio_conversate_ui_route_5b30c8}, /* event 3 APP_START */
        {0u, {0u, 0u, 0u}, 0}, /* event 4 LOADING_DONE */
        {0u, {0u, 0u, 0u}, 0}, /* event 5 TAG_UPDATE */
        {0u, {0u, 0u, 0u}, 0}, /* event 6 PREP_NOTE_SHOW */
        {0u, {0u, 0u, 0u}, 0}, /* event 7 PREP_NOTE_CONTENT_READY */
        {0u, {0u, 0u, 0u}, 0}, /* event 8 TAG_SHOW */
        {0u, {0u, 0u, 0u}, 0}, /* event 9 TAG_COUNTDOWN_REFLASH */
        {0u, {0u, 0u, 0u}, 0}, /* event 10 MAIN_SHOW */
        {0u, {0u, 0u, 0u}, 0}, /* event 11 TRANSCRIBE_RESULT */
        {0u, {0u, 0u, 0u}, 0}, /* event 12 SELECTED */
        {0u, {0u, 0u, 0u}, 0}, /* event 13 UNSELECTED */
        {0u, {0u, 0u, 0u}, 0}, /* event 14 SCROLL_UP */
        {0u, {0u, 0u, 0u}, 0}, /* event 15 SCROLL_DOWN */
        {0u, {0u, 0u, 0u}, 0}, /* event 16 DISPLAY_CONFIG */
        {0u, {0u, 0u, 0u}, 0}, /* event 17 UPDATE_REAL_TIME */
        {0u, {0u, 0u, 0u}, 0}, /* event 18 GIF_COMPLETE */
        {0u, {0u, 0u, 0u}, 0}, /* event 19 END_SESSION */
        {0u, {0u, 0u, 0u}, 0}, /* event 20 END_SESSION_EMPTY_LIST */
        {0u, {0u, 0u, 0u}, 0}, /* event 21 MENU_EXIT */
        {0u, {0u, 0u, 0u}, 0}, /* event 22 APP_EXIT */
        {0u, {0u, 0u, 0u}, 0}, /* event 23 LANG_APPLIED */
        {0u, {0u, 0u, 0u}, 0}, /* event 24 LANG_FAILED */
        {0u, {0u, 0u, 0u}, 0}, /* event 25 INTERFACE_APPLIED */
        {0u, {0u, 0u, 0u}, 0}, /* event 26 INTERFACE_FAILED */
    },
    { /* state 1 */
        {0u, {0u, 0u, 0u}, 0}, /* event 0 NONE */
        {0u, {0u, 0u, 0u}, 0}, /* event 1 MENU_START */
        {0u, {0u, 0u, 0u}, 0}, /* event 2 PREP_NOTE_LIST */
        {1u, {0u, 0u, 0u}, audio_conversate_ui_route_5b30c8}, /* event 3 APP_START */
        {2u, {0u, 0u, 0u}, audio_conversate_ui_route_5b2d64}, /* event 4 LOADING_DONE */
        {0u, {0u, 0u, 0u}, 0}, /* event 5 TAG_UPDATE */
        {0u, {0u, 0u, 0u}, 0}, /* event 6 PREP_NOTE_SHOW */
        {0u, {0u, 0u, 0u}, 0}, /* event 7 PREP_NOTE_CONTENT_READY */
        {0u, {0u, 0u, 0u}, 0}, /* event 8 TAG_SHOW */
        {0u, {0u, 0u, 0u}, 0}, /* event 9 TAG_COUNTDOWN_REFLASH */
        {0u, {0u, 0u, 0u}, 0}, /* event 10 MAIN_SHOW */
        {0u, {0u, 0u, 0u}, 0}, /* event 11 TRANSCRIBE_RESULT */
        {0u, {0u, 0u, 0u}, 0}, /* event 12 SELECTED */
        {0u, {0u, 0u, 0u}, 0}, /* event 13 UNSELECTED */
        {0u, {0u, 0u, 0u}, 0}, /* event 14 SCROLL_UP */
        {0u, {0u, 0u, 0u}, 0}, /* event 15 SCROLL_DOWN */
        {0u, {0u, 0u, 0u}, 0}, /* event 16 DISPLAY_CONFIG */
        {0u, {0u, 0u, 0u}, 0}, /* event 17 UPDATE_REAL_TIME */
        {0u, {0u, 0u, 0u}, 0}, /* event 18 GIF_COMPLETE */
        {0u, {0u, 0u, 0u}, 0}, /* event 19 END_SESSION */
        {0u, {0u, 0u, 0u}, 0}, /* event 20 END_SESSION_EMPTY_LIST */
        {6u, {0u, 0u, 0u}, audio_conversate_ui_route_5b1998}, /* event 21 MENU_EXIT */
        {6u, {0u, 0u, 0u}, audio_conversate_ui_route_5b1a14}, /* event 22 APP_EXIT */
        {1u, {0u, 0u, 0u}, CONV_ACT(conversate_ui_action_lang_applied_5c7890)}, /* event 23 LANG_APPLIED */
        {1u, {0u, 0u, 0u}, CONV_ACT(conversate_ui_action_lang_failed_5c7744)}, /* event 24 LANG_FAILED */
        {0u, {0u, 0u, 0u}, 0}, /* event 25 INTERFACE_APPLIED */
        {0u, {0u, 0u, 0u}, 0}, /* event 26 INTERFACE_FAILED */
    },
    { /* state 2 */
        {0u, {0u, 0u, 0u}, 0}, /* event 0 NONE */
        {0u, {0u, 0u, 0u}, 0}, /* event 1 MENU_START */
        {0u, {0u, 0u, 0u}, 0}, /* event 2 PREP_NOTE_LIST */
        {0u, {0u, 0u, 0u}, 0}, /* event 3 APP_START */
        {0u, {0u, 0u, 0u}, 0}, /* event 4 LOADING_DONE */
        {2u, {0u, 0u, 0u}, audio_conversate_ui_route_5b6426}, /* event 5 TAG_UPDATE */
        {5u, {0u, 0u, 0u}, audio_conversate_ui_route_5b7138}, /* event 6 PREP_NOTE_SHOW */
        {0u, {0u, 0u, 0u}, 0}, /* event 7 PREP_NOTE_CONTENT_READY */
        {4u, {0u, 0u, 0u}, audio_conversate_ui_route_5b5f44}, /* event 8 TAG_SHOW */
        {0u, {0u, 0u, 0u}, 0}, /* event 9 TAG_COUNTDOWN_REFLASH */
        {0u, {0u, 0u, 0u}, 0}, /* event 10 MAIN_SHOW */
        {2u, {0u, 0u, 0u}, audio_conversate_ui_route_5b32b4}, /* event 11 TRANSCRIBE_RESULT */
        {2u, {0u, 0u, 0u}, audio_conversate_ui_route_5b2b74}, /* event 12 SELECTED */
        {2u, {0u, 0u, 0u}, audio_conversate_ui_route_5b2c68}, /* event 13 UNSELECTED */
        {2u, {0u, 0u, 0u}, audio_conversate_ui_route_5b29bc}, /* event 14 SCROLL_UP */
        {2u, {0u, 0u, 0u}, audio_conversate_ui_route_5b2a64}, /* event 15 SCROLL_DOWN */
        {2u, {0u, 0u, 0u}, audio_conversate_ui_route_5b3398}, /* event 16 DISPLAY_CONFIG */
        {2u, {0u, 0u, 0u}, audio_conversate_ui_route_5b34a0}, /* event 17 UPDATE_REAL_TIME */
        {2u, {0u, 0u, 0u}, audio_conversate_ui_route_5b34b4}, /* event 18 GIF_COMPLETE */
        {3u, {0u, 0u, 0u}, CONV_ACT(conversate_ui_action_end_session_5c6fd0)}, /* event 19 END_SESSION */
        {0u, {0u, 0u, 0u}, 0}, /* event 20 END_SESSION_EMPTY_LIST */
        {6u, {0u, 0u, 0u}, audio_conversate_ui_route_5b1998}, /* event 21 MENU_EXIT */
        {6u, {0u, 0u, 0u}, audio_conversate_ui_route_5b1a14}, /* event 22 APP_EXIT */
        {2u, {0u, 0u, 0u}, CONV_ACT(conversate_ui_action_lang_applied_5c7890)}, /* event 23 LANG_APPLIED */
        {2u, {0u, 0u, 0u}, CONV_ACT(conversate_ui_action_lang_failed_5c7744)}, /* event 24 LANG_FAILED */
        {2u, {0u, 0u, 0u}, CONV_ACT(conversate_ui_action_interface_applied_5c7a34)}, /* event 25 INTERFACE_APPLIED */
        {2u, {0u, 0u, 0u}, CONV_ACT(conversate_ui_action_interface_failed_5c77dc)}, /* event 26 INTERFACE_FAILED */
    },
    { /* state 3 */
        {0u, {0u, 0u, 0u}, 0}, /* event 0 NONE */
        {0u, {0u, 0u, 0u}, 0}, /* event 1 MENU_START */
        {3u, {0u, 0u, 0u}, audio_conversate_ui_route_5b59fa}, /* event 2 PREP_NOTE_LIST */
        {1u, {0u, 0u, 0u}, audio_conversate_ui_route_5b30c8}, /* event 3 APP_START */
        {0u, {0u, 0u, 0u}, 0}, /* event 4 LOADING_DONE */
        {0u, {0u, 0u, 0u}, 0}, /* event 5 TAG_UPDATE */
        {0u, {0u, 0u, 0u}, 0}, /* event 6 PREP_NOTE_SHOW */
        {0u, {0u, 0u, 0u}, 0}, /* event 7 PREP_NOTE_CONTENT_READY */
        {0u, {0u, 0u, 0u}, 0}, /* event 8 TAG_SHOW */
        {0u, {0u, 0u, 0u}, 0}, /* event 9 TAG_COUNTDOWN_REFLASH */
        {0u, {0u, 0u, 0u}, 0}, /* event 10 MAIN_SHOW */
        {0u, {0u, 0u, 0u}, 0}, /* event 11 TRANSCRIBE_RESULT */
        {1u, {0u, 0u, 0u}, audio_conversate_ui_route_5b30c8}, /* event 12 SELECTED */
        {0u, {0u, 0u, 0u}, 0}, /* event 13 UNSELECTED */
        {3u, {0u, 0u, 0u}, audio_conversate_ui_route_5b5b96}, /* event 14 SCROLL_UP */
        {3u, {0u, 0u, 0u}, audio_conversate_ui_route_5b5bf0}, /* event 15 SCROLL_DOWN */
        {0u, {0u, 0u, 0u}, 0}, /* event 16 DISPLAY_CONFIG */
        {0u, {0u, 0u, 0u}, 0}, /* event 17 UPDATE_REAL_TIME */
        {0u, {0u, 0u, 0u}, 0}, /* event 18 GIF_COMPLETE */
        {0u, {0u, 0u, 0u}, 0}, /* event 19 END_SESSION */
        {6u, {0u, 0u, 0u}, CONV_ACT(conversate_ui_action_end_session_empty_5c70f0)}, /* event 20 END_SESSION_EMPTY_LIST */
        {6u, {0u, 0u, 0u}, audio_conversate_ui_route_5b1998}, /* event 21 MENU_EXIT */
        {6u, {0u, 0u, 0u}, audio_conversate_ui_route_5b1a14}, /* event 22 APP_EXIT */
        {3u, {0u, 0u, 0u}, CONV_ACT(conversate_ui_action_lang_applied_5c7890)}, /* event 23 LANG_APPLIED */
        {3u, {0u, 0u, 0u}, CONV_ACT(conversate_ui_action_lang_failed_5c7744)}, /* event 24 LANG_FAILED */
        {3u, {0u, 0u, 0u}, CONV_ACT(conversate_ui_action_interface_applied_5c7a34)}, /* event 25 INTERFACE_APPLIED */
        {3u, {0u, 0u, 0u}, CONV_ACT(conversate_ui_action_interface_failed_5c77dc)}, /* event 26 INTERFACE_FAILED */
    },
    { /* state 4 */
        {0u, {0u, 0u, 0u}, 0}, /* event 0 NONE */
        {0u, {0u, 0u, 0u}, 0}, /* event 1 MENU_START */
        {0u, {0u, 0u, 0u}, 0}, /* event 2 PREP_NOTE_LIST */
        {0u, {0u, 0u, 0u}, 0}, /* event 3 APP_START */
        {0u, {0u, 0u, 0u}, 0}, /* event 4 LOADING_DONE */
        {4u, {0u, 0u, 0u}, audio_conversate_ui_route_5b6426}, /* event 5 TAG_UPDATE */
        {0u, {0u, 0u, 0u}, 0}, /* event 6 PREP_NOTE_SHOW */
        {0u, {0u, 0u, 0u}, 0}, /* event 7 PREP_NOTE_CONTENT_READY */
        {0u, {0u, 0u, 0u}, 0}, /* event 8 TAG_SHOW */
        {4u, {0u, 0u, 0u}, audio_conversate_ui_route_5b68d6}, /* event 9 TAG_COUNTDOWN_REFLASH */
        {2u, {0u, 0u, 0u}, audio_conversate_ui_route_5b6688}, /* event 10 MAIN_SHOW */
        {4u, {0u, 0u, 0u}, audio_conversate_ui_route_5b32b4}, /* event 11 TRANSCRIBE_RESULT */
        {0u, {0u, 0u, 0u}, 0}, /* event 12 SELECTED */
        {0u, {0u, 0u, 0u}, 0}, /* event 13 UNSELECTED */
        {4u, {0u, 0u, 0u}, audio_conversate_ui_route_5b5ed2}, /* event 14 SCROLL_UP */
        {4u, {0u, 0u, 0u}, audio_conversate_ui_route_5b5ef6}, /* event 15 SCROLL_DOWN */
        {2u, {0u, 0u, 0u}, audio_conversate_ui_route_5b3398}, /* event 16 DISPLAY_CONFIG */
        {4u, {0u, 0u, 0u}, audio_conversate_ui_route_5b34a0}, /* event 17 UPDATE_REAL_TIME */
        {4u, {0u, 0u, 0u}, audio_conversate_ui_route_5b34b4}, /* event 18 GIF_COMPLETE */
        {3u, {0u, 0u, 0u}, CONV_ACT(conversate_ui_action_end_session_5c6fd0)}, /* event 19 END_SESSION */
        {0u, {0u, 0u, 0u}, 0}, /* event 20 END_SESSION_EMPTY_LIST */
        {6u, {0u, 0u, 0u}, audio_conversate_ui_route_5b1998}, /* event 21 MENU_EXIT */
        {6u, {0u, 0u, 0u}, audio_conversate_ui_route_5b1a14}, /* event 22 APP_EXIT */
        {4u, {0u, 0u, 0u}, CONV_ACT(conversate_ui_action_lang_applied_5c7890)}, /* event 23 LANG_APPLIED */
        {4u, {0u, 0u, 0u}, CONV_ACT(conversate_ui_action_lang_failed_5c7744)}, /* event 24 LANG_FAILED */
        {2u, {0u, 0u, 0u}, CONV_ACT(conversate_ui_action_interface_applied_5c7a34)}, /* event 25 INTERFACE_APPLIED */
        {4u, {0u, 0u, 0u}, CONV_ACT(conversate_ui_action_interface_failed_5c77dc)}, /* event 26 INTERFACE_FAILED */
    },
    { /* state 5 */
        {0u, {0u, 0u, 0u}, 0}, /* event 0 NONE */
        {0u, {0u, 0u, 0u}, 0}, /* event 1 MENU_START */
        {0u, {0u, 0u, 0u}, 0}, /* event 2 PREP_NOTE_LIST */
        {0u, {0u, 0u, 0u}, 0}, /* event 3 APP_START */
        {0u, {0u, 0u, 0u}, 0}, /* event 4 LOADING_DONE */
        {5u, {0u, 0u, 0u}, audio_conversate_ui_route_5b6426}, /* event 5 TAG_UPDATE */
        {5u, {0u, 0u, 0u}, audio_conversate_ui_route_5b7138}, /* event 6 PREP_NOTE_SHOW */
        {5u, {0u, 0u, 0u}, audio_conversate_ui_route_5b74ba}, /* event 7 PREP_NOTE_CONTENT_READY */
        {0u, {0u, 0u, 0u}, 0}, /* event 8 TAG_SHOW */
        {0u, {0u, 0u, 0u}, 0}, /* event 9 TAG_COUNTDOWN_REFLASH */
        {2u, {0u, 0u, 0u}, audio_conversate_ui_route_5b7556}, /* event 10 MAIN_SHOW */
        {5u, {0u, 0u, 0u}, audio_conversate_ui_route_5b32b4}, /* event 11 TRANSCRIBE_RESULT */
        {0u, {0u, 0u, 0u}, 0}, /* event 12 SELECTED */
        {0u, {0u, 0u, 0u}, 0}, /* event 13 UNSELECTED */
        {5u, {0u, 0u, 0u}, audio_conversate_ui_route_5b6f8e}, /* event 14 SCROLL_UP */
        {5u, {0u, 0u, 0u}, audio_conversate_ui_route_5b6f8e}, /* event 15 SCROLL_DOWN */
        {2u, {0u, 0u, 0u}, audio_conversate_ui_route_5b3398}, /* event 16 DISPLAY_CONFIG */
        {5u, {0u, 0u, 0u}, audio_conversate_ui_route_5b34a0}, /* event 17 UPDATE_REAL_TIME */
        {5u, {0u, 0u, 0u}, audio_conversate_ui_route_5b34b4}, /* event 18 GIF_COMPLETE */
        {3u, {0u, 0u, 0u}, CONV_ACT(conversate_ui_action_end_session_5c6fd0)}, /* event 19 END_SESSION */
        {0u, {0u, 0u, 0u}, 0}, /* event 20 END_SESSION_EMPTY_LIST */
        {6u, {0u, 0u, 0u}, audio_conversate_ui_route_5b1998}, /* event 21 MENU_EXIT */
        {6u, {0u, 0u, 0u}, audio_conversate_ui_route_5b1a14}, /* event 22 APP_EXIT */
        {5u, {0u, 0u, 0u}, CONV_ACT(conversate_ui_action_lang_applied_5c7890)}, /* event 23 LANG_APPLIED */
        {5u, {0u, 0u, 0u}, CONV_ACT(conversate_ui_action_lang_failed_5c7744)}, /* event 24 LANG_FAILED */
        {2u, {0u, 0u, 0u}, CONV_ACT(conversate_ui_action_interface_applied_5c7a34)}, /* event 25 INTERFACE_APPLIED */
        {5u, {0u, 0u, 0u}, CONV_ACT(conversate_ui_action_interface_failed_5c77dc)}, /* event 26 INTERFACE_FAILED */
    },
    { /* state 6 */
        {0u, {0u, 0u, 0u}, 0}, /* event 0 NONE */
        {0u, {0u, 0u, 0u}, 0}, /* event 1 MENU_START */
        {0u, {0u, 0u, 0u}, 0}, /* event 2 PREP_NOTE_LIST */
        {0u, {0u, 0u, 0u}, 0}, /* event 3 APP_START */
        {0u, {0u, 0u, 0u}, 0}, /* event 4 LOADING_DONE */
        {0u, {0u, 0u, 0u}, 0}, /* event 5 TAG_UPDATE */
        {0u, {0u, 0u, 0u}, 0}, /* event 6 PREP_NOTE_SHOW */
        {0u, {0u, 0u, 0u}, 0}, /* event 7 PREP_NOTE_CONTENT_READY */
        {0u, {0u, 0u, 0u}, 0}, /* event 8 TAG_SHOW */
        {0u, {0u, 0u, 0u}, 0}, /* event 9 TAG_COUNTDOWN_REFLASH */
        {0u, {0u, 0u, 0u}, 0}, /* event 10 MAIN_SHOW */
        {0u, {0u, 0u, 0u}, 0}, /* event 11 TRANSCRIBE_RESULT */
        {0u, {0u, 0u, 0u}, 0}, /* event 12 SELECTED */
        {0u, {0u, 0u, 0u}, 0}, /* event 13 UNSELECTED */
        {0u, {0u, 0u, 0u}, 0}, /* event 14 SCROLL_UP */
        {0u, {0u, 0u, 0u}, 0}, /* event 15 SCROLL_DOWN */
        {0u, {0u, 0u, 0u}, 0}, /* event 16 DISPLAY_CONFIG */
        {0u, {0u, 0u, 0u}, 0}, /* event 17 UPDATE_REAL_TIME */
        {0u, {0u, 0u, 0u}, 0}, /* event 18 GIF_COMPLETE */
        {0u, {0u, 0u, 0u}, 0}, /* event 19 END_SESSION */
        {0u, {0u, 0u, 0u}, 0}, /* event 20 END_SESSION_EMPTY_LIST */
        {0u, {0u, 0u, 0u}, 0}, /* event 21 MENU_EXIT */
        {0u, {0u, 0u, 0u}, 0}, /* event 22 APP_EXIT */
        {0u, {0u, 0u, 0u}, 0}, /* event 23 LANG_APPLIED */
        {0u, {0u, 0u, 0u}, 0}, /* event 24 LANG_FAILED */
        {0u, {0u, 0u, 0u}, 0}, /* event 25 INTERFACE_APPLIED */
        {0u, {0u, 0u, 0u}, 0}, /* event 26 INTERFACE_FAILED */
    },
};

_Static_assert(sizeof(audio_conversate_ui_action_matrix_686920) == 1512u, "7 x 27 route rows");
#else
__attribute__((used, section(".g2_conversate_ui_action_matrix_686920")))
const audio_conversate_ui_route audio_conversate_ui_action_matrix_686920[7][21] = {
    { /* state 0 */
        {0u, {0u, 0u, 0u}, 0}, /* event 0 */
        {3u, {0u, 0u, 0u}, audio_conversate_ui_route_5b58e8}, /* event 1 */
        {3u, {0u, 0u, 0u}, audio_conversate_ui_route_5b59fa}, /* event 2 */
        {1u, {0u, 0u, 0u}, audio_conversate_ui_route_5b30c8}, /* event 3 */
        {0u, {0u, 0u, 0u}, 0}, /* event 4 */
        {0u, {0u, 0u, 0u}, 0}, /* event 5 */
        {0u, {0u, 0u, 0u}, 0}, /* event 6 */
        {0u, {0u, 0u, 0u}, 0}, /* event 7 */
        {0u, {0u, 0u, 0u}, 0}, /* event 8 */
        {0u, {0u, 0u, 0u}, 0}, /* event 9 */
        {0u, {0u, 0u, 0u}, 0}, /* event 10 */
        {0u, {0u, 0u, 0u}, 0}, /* event 11 */
        {0u, {0u, 0u, 0u}, 0}, /* event 12 */
        {0u, {0u, 0u, 0u}, 0}, /* event 13 */
        {0u, {0u, 0u, 0u}, 0}, /* event 14 */
        {0u, {0u, 0u, 0u}, 0}, /* event 15 */
        {0u, {0u, 0u, 0u}, 0}, /* event 16 */
        {0u, {0u, 0u, 0u}, 0}, /* event 17 */
        {0u, {0u, 0u, 0u}, 0}, /* event 18 */
        {0u, {0u, 0u, 0u}, 0}, /* event 19 */
        {0u, {0u, 0u, 0u}, 0}, /* event 20 */
    },
    { /* state 1 */
        {0u, {0u, 0u, 0u}, 0}, /* event 0 */
        {0u, {0u, 0u, 0u}, 0}, /* event 1 */
        {0u, {0u, 0u, 0u}, 0}, /* event 2 */
        {1u, {0u, 0u, 0u}, audio_conversate_ui_route_5b30c8}, /* event 3 */
        {2u, {0u, 0u, 0u}, audio_conversate_ui_route_5b2d64}, /* event 4 */
        {0u, {0u, 0u, 0u}, 0}, /* event 5 */
        {0u, {0u, 0u, 0u}, 0}, /* event 6 */
        {0u, {0u, 0u, 0u}, 0}, /* event 7 */
        {0u, {0u, 0u, 0u}, 0}, /* event 8 */
        {0u, {0u, 0u, 0u}, 0}, /* event 9 */
        {0u, {0u, 0u, 0u}, 0}, /* event 10 */
        {0u, {0u, 0u, 0u}, 0}, /* event 11 */
        {0u, {0u, 0u, 0u}, 0}, /* event 12 */
        {0u, {0u, 0u, 0u}, 0}, /* event 13 */
        {0u, {0u, 0u, 0u}, 0}, /* event 14 */
        {0u, {0u, 0u, 0u}, 0}, /* event 15 */
        {0u, {0u, 0u, 0u}, 0}, /* event 16 */
        {0u, {0u, 0u, 0u}, 0}, /* event 17 */
        {0u, {0u, 0u, 0u}, 0}, /* event 18 */
        {6u, {0u, 0u, 0u}, audio_conversate_ui_route_5b1998}, /* event 19 */
        {6u, {0u, 0u, 0u}, audio_conversate_ui_route_5b1a14}, /* event 20 */
    },
    { /* state 2 */
        {0u, {0u, 0u, 0u}, 0}, /* event 0 */
        {0u, {0u, 0u, 0u}, 0}, /* event 1 */
        {0u, {0u, 0u, 0u}, 0}, /* event 2 */
        {0u, {0u, 0u, 0u}, 0}, /* event 3 */
        {0u, {0u, 0u, 0u}, 0}, /* event 4 */
        {2u, {0u, 0u, 0u}, audio_conversate_ui_route_5b6426}, /* event 5 */
        {5u, {0u, 0u, 0u}, audio_conversate_ui_route_5b7138}, /* event 6 */
        {0u, {0u, 0u, 0u}, 0}, /* event 7 */
        {4u, {0u, 0u, 0u}, audio_conversate_ui_route_5b5f44}, /* event 8 */
        {0u, {0u, 0u, 0u}, 0}, /* event 9 */
        {0u, {0u, 0u, 0u}, 0}, /* event 10 */
        {2u, {0u, 0u, 0u}, audio_conversate_ui_route_5b32b4}, /* event 11 */
        {2u, {0u, 0u, 0u}, audio_conversate_ui_route_5b2b74}, /* event 12 */
        {2u, {0u, 0u, 0u}, audio_conversate_ui_route_5b2c68}, /* event 13 */
        {2u, {0u, 0u, 0u}, audio_conversate_ui_route_5b29bc}, /* event 14 */
        {2u, {0u, 0u, 0u}, audio_conversate_ui_route_5b2a64}, /* event 15 */
        {2u, {0u, 0u, 0u}, audio_conversate_ui_route_5b3398}, /* event 16 */
        {2u, {0u, 0u, 0u}, audio_conversate_ui_route_5b34a0}, /* event 17 */
        {2u, {0u, 0u, 0u}, audio_conversate_ui_route_5b34b4}, /* event 18 */
        {6u, {0u, 0u, 0u}, audio_conversate_ui_route_5b1998}, /* event 19 */
        {6u, {0u, 0u, 0u}, audio_conversate_ui_route_5b1a14}, /* event 20 */
    },
    { /* state 3 */
        {0u, {0u, 0u, 0u}, 0}, /* event 0 */
        {0u, {0u, 0u, 0u}, 0}, /* event 1 */
        {3u, {0u, 0u, 0u}, audio_conversate_ui_route_5b59fa}, /* event 2 */
        {1u, {0u, 0u, 0u}, audio_conversate_ui_route_5b30c8}, /* event 3 */
        {0u, {0u, 0u, 0u}, 0}, /* event 4 */
        {0u, {0u, 0u, 0u}, 0}, /* event 5 */
        {0u, {0u, 0u, 0u}, 0}, /* event 6 */
        {0u, {0u, 0u, 0u}, 0}, /* event 7 */
        {0u, {0u, 0u, 0u}, 0}, /* event 8 */
        {0u, {0u, 0u, 0u}, 0}, /* event 9 */
        {0u, {0u, 0u, 0u}, 0}, /* event 10 */
        {0u, {0u, 0u, 0u}, 0}, /* event 11 */
        {1u, {0u, 0u, 0u}, audio_conversate_ui_route_5b30c8}, /* event 12 */
        {0u, {0u, 0u, 0u}, 0}, /* event 13 */
        {3u, {0u, 0u, 0u}, audio_conversate_ui_route_5b5b96}, /* event 14 */
        {3u, {0u, 0u, 0u}, audio_conversate_ui_route_5b5bf0}, /* event 15 */
        {0u, {0u, 0u, 0u}, 0}, /* event 16 */
        {0u, {0u, 0u, 0u}, 0}, /* event 17 */
        {0u, {0u, 0u, 0u}, 0}, /* event 18 */
        {6u, {0u, 0u, 0u}, audio_conversate_ui_route_5b1998}, /* event 19 */
        {6u, {0u, 0u, 0u}, audio_conversate_ui_route_5b1a14}, /* event 20 */
    },
    { /* state 4 */
        {0u, {0u, 0u, 0u}, 0}, /* event 0 */
        {0u, {0u, 0u, 0u}, 0}, /* event 1 */
        {0u, {0u, 0u, 0u}, 0}, /* event 2 */
        {0u, {0u, 0u, 0u}, 0}, /* event 3 */
        {0u, {0u, 0u, 0u}, 0}, /* event 4 */
        {4u, {0u, 0u, 0u}, audio_conversate_ui_route_5b6426}, /* event 5 */
        {0u, {0u, 0u, 0u}, 0}, /* event 6 */
        {0u, {0u, 0u, 0u}, 0}, /* event 7 */
        {0u, {0u, 0u, 0u}, 0}, /* event 8 */
        {4u, {0u, 0u, 0u}, audio_conversate_ui_route_5b68d6}, /* event 9 */
        {2u, {0u, 0u, 0u}, audio_conversate_ui_route_5b6688}, /* event 10 */
        {4u, {0u, 0u, 0u}, audio_conversate_ui_route_5b32b4}, /* event 11 */
        {0u, {0u, 0u, 0u}, 0}, /* event 12 */
        {0u, {0u, 0u, 0u}, 0}, /* event 13 */
        {4u, {0u, 0u, 0u}, audio_conversate_ui_route_5b5ed2}, /* event 14 */
        {4u, {0u, 0u, 0u}, audio_conversate_ui_route_5b5ef6}, /* event 15 */
        {2u, {0u, 0u, 0u}, audio_conversate_ui_route_5b3398}, /* event 16 */
        {4u, {0u, 0u, 0u}, audio_conversate_ui_route_5b34a0}, /* event 17 */
        {4u, {0u, 0u, 0u}, audio_conversate_ui_route_5b34b4}, /* event 18 */
        {6u, {0u, 0u, 0u}, audio_conversate_ui_route_5b1998}, /* event 19 */
        {6u, {0u, 0u, 0u}, audio_conversate_ui_route_5b1a14}, /* event 20 */
    },
    { /* state 5 */
        {0u, {0u, 0u, 0u}, 0}, /* event 0 */
        {0u, {0u, 0u, 0u}, 0}, /* event 1 */
        {0u, {0u, 0u, 0u}, 0}, /* event 2 */
        {0u, {0u, 0u, 0u}, 0}, /* event 3 */
        {0u, {0u, 0u, 0u}, 0}, /* event 4 */
        {5u, {0u, 0u, 0u}, audio_conversate_ui_route_5b6426}, /* event 5 */
        {5u, {0u, 0u, 0u}, audio_conversate_ui_route_5b7138}, /* event 6 */
        {5u, {0u, 0u, 0u}, audio_conversate_ui_route_5b74ba}, /* event 7 */
        {0u, {0u, 0u, 0u}, 0}, /* event 8 */
        {0u, {0u, 0u, 0u}, 0}, /* event 9 */
        {2u, {0u, 0u, 0u}, audio_conversate_ui_route_5b7556}, /* event 10 */
        {5u, {0u, 0u, 0u}, audio_conversate_ui_route_5b32b4}, /* event 11 */
        {0u, {0u, 0u, 0u}, 0}, /* event 12 */
        {0u, {0u, 0u, 0u}, 0}, /* event 13 */
        {5u, {0u, 0u, 0u}, audio_conversate_ui_route_5b6f8e}, /* event 14 */
        {5u, {0u, 0u, 0u}, audio_conversate_ui_route_5b6f8e}, /* event 15 */
        {2u, {0u, 0u, 0u}, audio_conversate_ui_route_5b3398}, /* event 16 */
        {5u, {0u, 0u, 0u}, audio_conversate_ui_route_5b34a0}, /* event 17 */
        {5u, {0u, 0u, 0u}, audio_conversate_ui_route_5b34b4}, /* event 18 */
        {6u, {0u, 0u, 0u}, audio_conversate_ui_route_5b1998}, /* event 19 */
        {6u, {0u, 0u, 0u}, audio_conversate_ui_route_5b1a14}, /* event 20 */
    },
    { /* state 6 */
        {0u, {0u, 0u, 0u}, 0}, /* event 0 */
        {0u, {0u, 0u, 0u}, 0}, /* event 1 */
        {0u, {0u, 0u, 0u}, 0}, /* event 2 */
        {0u, {0u, 0u, 0u}, 0}, /* event 3 */
        {0u, {0u, 0u, 0u}, 0}, /* event 4 */
        {0u, {0u, 0u, 0u}, 0}, /* event 5 */
        {0u, {0u, 0u, 0u}, 0}, /* event 6 */
        {0u, {0u, 0u, 0u}, 0}, /* event 7 */
        {0u, {0u, 0u, 0u}, 0}, /* event 8 */
        {0u, {0u, 0u, 0u}, 0}, /* event 9 */
        {0u, {0u, 0u, 0u}, 0}, /* event 10 */
        {0u, {0u, 0u, 0u}, 0}, /* event 11 */
        {0u, {0u, 0u, 0u}, 0}, /* event 12 */
        {0u, {0u, 0u, 0u}, 0}, /* event 13 */
        {0u, {0u, 0u, 0u}, 0}, /* event 14 */
        {0u, {0u, 0u, 0u}, 0}, /* event 15 */
        {0u, {0u, 0u, 0u}, 0}, /* event 16 */
        {0u, {0u, 0u, 0u}, 0}, /* event 17 */
        {0u, {0u, 0u, 0u}, 0}, /* event 18 */
        {0u, {0u, 0u, 0u}, 0}, /* event 19 */
        {0u, {0u, 0u, 0u}, 0}, /* event 20 */
    },
};

_Static_assert(sizeof(audio_conversate_ui_action_matrix_686920) == 1176u,
               "seven native 21-event route rows");
#endif
