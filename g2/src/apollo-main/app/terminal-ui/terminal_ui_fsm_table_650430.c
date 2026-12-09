/* Stock Terminal UI FSM table 0x650430, 13 x 40 x 8 bytes (2.3.0.24: 0x676c68, 13 x 36).
 * Source slice SHA-256 f14e57748e2148f596d9db59a74661cea2c4f28839059aaf42010d17fdd1fad0; callbacks retain explicit C imports. */
#include <stdint.h>

struct audio_terminal_ui_fsm_cell {
    uint32_t next_state;
    int32_t (*action)(uint32_t old_state, uint32_t event_payload);
};
_Static_assert(sizeof(struct audio_terminal_ui_fsm_cell) == 8u, "stock FSM row ABI");

#if G2_FW_AT_LEAST(2, 3, 0, 24)
extern int32_t audio_terminal_ui_action_5e54a2(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e5580(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e58ba(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e598a(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e5a7e(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e5a94(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e5aae(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e5bc6(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e5cb0(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e5de0(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e6018(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e6268(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e63b4(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e6410(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e641c(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e6548(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e66d8(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e68b4(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e68dc(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e69a0(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e6b18(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e6ba0(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e6cb8(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e6d58(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e6dd0(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e6e30(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e6e88(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e6f60(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e7022(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e7068(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5ed208(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5ed318(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5ed492(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5ed4f8(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5ed758(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5ed870(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5ed8e0(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_603c5a(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_603cbc(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_603ea4(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_60400c(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_604072(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_6040ee(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_604138(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_604bec(uint32_t, uint32_t);

/* Stock 2.3.0.24 table 0x676c68, 13 x 36 x 8 bytes (read by terminal_ui_fsm_handler 0x606400).
 * Actions keep their 2.2.10.10-era names where the 2.3.0.24 cell holds the changed counterpart
 * (stock 2.3.0.24 address in the comment); actions added in 2.3.0.24 are named by their address. */
const struct audio_terminal_ui_fsm_cell audio_terminal_ui_fsm_table[13][36]
    __attribute__((section(".rodata.opencfw.terminal.ui_fsm"), used, aligned(4))) = {
    [0] = { /* CLOSED */
        [1] = {1u, audio_terminal_ui_action_603ea4}, /* MENU_START -> CONNECTING */
        [2] = {11u, audio_terminal_ui_action_604138}, /* APP_START -> SESSION_LIST */
    },
    [1] = { /* CONNECTING */
        [2] = {1u, audio_terminal_ui_action_60400c}, /* APP_START -> CONNECTING */
        [3] = {11u, audio_terminal_ui_action_6040ee}, /* CONNECTING_DONE -> SESSION_LIST */
        [4] = {1u, audio_terminal_ui_action_604072}, /* APP_EXIT -> CONNECTING */
        [5] = {3u, audio_terminal_ui_action_603cbc}, /* MENU_EXIT -> CLOSING */
    },
    [2] = { /* IDLE */
        [4] = {3u, audio_terminal_ui_action_603c5a}, /* APP_EXIT -> CLOSING */
        [5] = {3u, audio_terminal_ui_action_603cbc}, /* MENU_EXIT -> CLOSING */
        [6] = {4u, audio_terminal_ui_action_5e58ba}, /* VOICE_START -> VOICE_CAPTURING, 0x6042e4 */
        [13] = {7u, audio_terminal_ui_action_5e6018}, /* SESSION_STATE_UPDATE -> AGENT_PROCESSING, 0x604984 */
        [14] = {2u, audio_terminal_ui_action_5e6268}, /* AGENT_DONE -> IDLE, 0x604aec */
        [15] = {2u, audio_terminal_ui_action_5e63b4}, /* CONTENT_UPDATE -> IDLE, 0x604cb4 */
        [16] = {2u, audio_terminal_ui_action_604bec}, /* CONTENT_SYNC_COMPLETE -> IDLE */
        [19] = {10u, audio_terminal_ui_action_5e6548}, /* QUERY_NOTIFICATION_SHOW -> QUERY_NOTIFICATION, 0x604e50 */
        [24] = {11u, audio_terminal_ui_action_5ed208}, /* SESSION_LIST_SHOW -> SESSION_LIST, 0x60ac80 */
        [25] = {2u, audio_terminal_ui_action_5ed318}, /* SESSION_LIST_UPDATE -> IDLE, 0x60ae28 */
        [30] = {12u, audio_terminal_ui_action_5ed870}, /* NEW_SESSION_START -> NEW_SESSION_PENDING, 0x60b32c */
        [32] = {2u, audio_terminal_ui_action_5e5580}, /* SESSION_ID_CHANGED -> IDLE, 0x603d58 */
        [33] = {2u, audio_terminal_ui_action_5e7022}, /* SCROLL_UP -> IDLE, 0x6058e8 */
        [34] = {2u, audio_terminal_ui_action_5e7022}, /* SCROLL_DOWN -> IDLE, 0x6058e8 */
    },
    [3] = {0}, /* CLOSING */
    [4] = { /* VOICE_CAPTURING */
        [4] = {3u, audio_terminal_ui_action_603c5a}, /* APP_EXIT -> CLOSING */
        [5] = {3u, audio_terminal_ui_action_603cbc}, /* MENU_EXIT -> CLOSING */
        [7] = {5u, audio_terminal_ui_action_5e598a}, /* VOICE_STOP -> ASR_STREAMING, 0x6043be */
        [8] = {4u, audio_terminal_ui_action_5e5a7e}, /* ASR_UPDATE -> VOICE_CAPTURING, 0x6044a0 */
        [9] = {6u, audio_terminal_ui_action_5e5aae}, /* ASR_FINAL_RECEIVED -> ASR_FINAL, 0x6044e0 */
        [10] = {2u, audio_terminal_ui_action_5e5de0}, /* ASR_FAIL -> IDLE, 0x604850 */
        [14] = {2u, audio_terminal_ui_action_5e6268}, /* AGENT_DONE -> IDLE, 0x604aec */
        [15] = {4u, audio_terminal_ui_action_5e63b4}, /* CONTENT_UPDATE -> VOICE_CAPTURING, 0x604cb4 */
        [16] = {4u, audio_terminal_ui_action_604bec}, /* CONTENT_SYNC_COMPLETE -> VOICE_CAPTURING */
        [32] = {2u, audio_terminal_ui_action_5e5580}, /* SESSION_ID_CHANGED -> IDLE, 0x603d58 */
    },
    [5] = { /* ASR_STREAMING */
        [4] = {3u, audio_terminal_ui_action_603c5a}, /* APP_EXIT -> CLOSING */
        [5] = {3u, audio_terminal_ui_action_603cbc}, /* MENU_EXIT -> CLOSING */
        [8] = {5u, audio_terminal_ui_action_5e5a94}, /* ASR_UPDATE -> ASR_STREAMING, 0x6044b6 */
        [9] = {6u, audio_terminal_ui_action_5e5aae}, /* ASR_FINAL_RECEIVED -> ASR_FINAL, 0x6044e0 */
        [10] = {2u, audio_terminal_ui_action_5e5de0}, /* ASR_FAIL -> IDLE, 0x604850 */
        [12] = {2u, audio_terminal_ui_action_5e5cb0}, /* INPUT_CANCEL -> IDLE, 0x6046d4 */
        [14] = {2u, audio_terminal_ui_action_5e6268}, /* AGENT_DONE -> IDLE, 0x604aec */
        [15] = {5u, audio_terminal_ui_action_5e63b4}, /* CONTENT_UPDATE -> ASR_STREAMING, 0x604cb4 */
        [16] = {5u, audio_terminal_ui_action_604bec}, /* CONTENT_SYNC_COMPLETE -> ASR_STREAMING */
        [32] = {2u, audio_terminal_ui_action_5e5580}, /* SESSION_ID_CHANGED -> IDLE, 0x603d58 */
    },
    [6] = { /* ASR_FINAL */
        [4] = {3u, audio_terminal_ui_action_603c5a}, /* APP_EXIT -> CLOSING */
        [5] = {3u, audio_terminal_ui_action_603cbc}, /* MENU_EXIT -> CLOSING */
        [10] = {2u, audio_terminal_ui_action_5e5de0}, /* ASR_FAIL -> IDLE, 0x604850 */
        [11] = {7u, audio_terminal_ui_action_5e5bc6}, /* INPUT_CONFIRM -> AGENT_PROCESSING, 0x604614 */
        [12] = {2u, audio_terminal_ui_action_5e5cb0}, /* INPUT_CANCEL -> IDLE, 0x6046d4 */
        [14] = {2u, audio_terminal_ui_action_5e6268}, /* AGENT_DONE -> IDLE, 0x604aec */
        [15] = {6u, audio_terminal_ui_action_5e63b4}, /* CONTENT_UPDATE -> ASR_FINAL, 0x604cb4 */
        [16] = {6u, audio_terminal_ui_action_604bec}, /* CONTENT_SYNC_COMPLETE -> ASR_FINAL */
        [32] = {2u, audio_terminal_ui_action_5e5580}, /* SESSION_ID_CHANGED -> IDLE, 0x603d58 */
        [33] = {6u, audio_terminal_ui_action_5e6dd0}, /* SCROLL_UP -> ASR_FINAL, 0x60568c */
        [34] = {6u, audio_terminal_ui_action_5e6e30}, /* SCROLL_DOWN -> ASR_FINAL, 0x6056e8 */
    },
    [7] = { /* AGENT_PROCESSING */
        [4] = {3u, audio_terminal_ui_action_603c5a}, /* APP_EXIT -> CLOSING */
        [5] = {3u, audio_terminal_ui_action_603cbc}, /* MENU_EXIT -> CLOSING */
        [13] = {7u, audio_terminal_ui_action_5e6018}, /* SESSION_STATE_UPDATE -> AGENT_PROCESSING, 0x604984 */
        [14] = {2u, audio_terminal_ui_action_5e6268}, /* AGENT_DONE -> IDLE, 0x604aec */
        [15] = {7u, audio_terminal_ui_action_5e63b4}, /* CONTENT_UPDATE -> AGENT_PROCESSING, 0x604cb4 */
        [16] = {7u, audio_terminal_ui_action_604bec}, /* CONTENT_SYNC_COMPLETE -> AGENT_PROCESSING */
        [17] = {7u, audio_terminal_ui_action_5e6410}, /* UPDATE_RESPONSE_ELAPSED -> AGENT_PROCESSING, 0x604d00 */
        [18] = {9u, audio_terminal_ui_action_5e641c}, /* QUERY_SHOW -> QUERY_PENDING, 0x604d0c */
        [19] = {10u, audio_terminal_ui_action_5e6548}, /* QUERY_NOTIFICATION_SHOW -> QUERY_NOTIFICATION, 0x604e50 */
        [23] = {8u, audio_terminal_ui_action_5e6b18}, /* INTERRUPT_CONFIRM_SHOW -> AGENT_INTERRUPT_CONFIRM, 0x6053b8 */
        [24] = {11u, audio_terminal_ui_action_5ed208}, /* SESSION_LIST_SHOW -> SESSION_LIST, 0x60ac80 */
        [25] = {7u, audio_terminal_ui_action_5ed318}, /* SESSION_LIST_UPDATE -> AGENT_PROCESSING, 0x60ae28 */
        [30] = {12u, audio_terminal_ui_action_5ed870}, /* NEW_SESSION_START -> NEW_SESSION_PENDING, 0x60b32c */
        [32] = {2u, audio_terminal_ui_action_5e5580}, /* SESSION_ID_CHANGED -> IDLE, 0x603d58 */
        [33] = {7u, audio_terminal_ui_action_5e7022}, /* SCROLL_UP -> AGENT_PROCESSING, 0x6058e8 */
        [34] = {7u, audio_terminal_ui_action_5e7022}, /* SCROLL_DOWN -> AGENT_PROCESSING, 0x6058e8 */
        [35] = {2u, audio_terminal_ui_action_5e7068}, /* AGENT_INTERRUPT -> IDLE, 0x60592c */
    },
    [8] = { /* AGENT_INTERRUPT_CONFIRM */
        [4] = {3u, audio_terminal_ui_action_603c5a}, /* APP_EXIT -> CLOSING */
        [5] = {3u, audio_terminal_ui_action_603cbc}, /* MENU_EXIT -> CLOSING */
        [12] = {7u, audio_terminal_ui_action_5e6ba0}, /* INPUT_CANCEL -> AGENT_PROCESSING, 0x605460 */
        [13] = {8u, audio_terminal_ui_action_5e6018}, /* SESSION_STATE_UPDATE -> AGENT_INTERRUPT_CONFIRM, 0x604984 */
        [14] = {2u, audio_terminal_ui_action_5e6268}, /* AGENT_DONE -> IDLE, 0x604aec */
        [15] = {8u, audio_terminal_ui_action_5e63b4}, /* CONTENT_UPDATE -> AGENT_INTERRUPT_CONFIRM, 0x604cb4 */
        [16] = {8u, audio_terminal_ui_action_604bec}, /* CONTENT_SYNC_COMPLETE -> AGENT_INTERRUPT_CONFIRM */
        [18] = {8u, audio_terminal_ui_action_5e6d58}, /* QUERY_SHOW -> AGENT_INTERRUPT_CONFIRM, 0x605614 */
        [24] = {11u, audio_terminal_ui_action_5ed208}, /* SESSION_LIST_SHOW -> SESSION_LIST, 0x60ac80 */
        [25] = {8u, audio_terminal_ui_action_5ed318}, /* SESSION_LIST_UPDATE -> AGENT_INTERRUPT_CONFIRM, 0x60ae28 */
        [32] = {2u, audio_terminal_ui_action_5e5580}, /* SESSION_ID_CHANGED -> IDLE, 0x603d58 */
        [33] = {8u, audio_terminal_ui_action_5e6cb8}, /* SCROLL_UP -> AGENT_INTERRUPT_CONFIRM, 0x605578 */
        [34] = {8u, audio_terminal_ui_action_5e6cb8}, /* SCROLL_DOWN -> AGENT_INTERRUPT_CONFIRM, 0x605578 */
        [35] = {2u, audio_terminal_ui_action_5e7068}, /* AGENT_INTERRUPT -> IDLE, 0x60592c */
    },
    [9] = { /* QUERY_PENDING */
        [4] = {3u, audio_terminal_ui_action_603c5a}, /* APP_EXIT -> CLOSING */
        [5] = {3u, audio_terminal_ui_action_603cbc}, /* MENU_EXIT -> CLOSING */
        [13] = {7u, audio_terminal_ui_action_5e6018}, /* SESSION_STATE_UPDATE -> AGENT_PROCESSING, 0x604984 */
        [14] = {2u, audio_terminal_ui_action_5e6268}, /* AGENT_DONE -> IDLE, 0x604aec */
        [15] = {9u, audio_terminal_ui_action_5e63b4}, /* CONTENT_UPDATE -> QUERY_PENDING, 0x604cb4 */
        [16] = {9u, audio_terminal_ui_action_604bec}, /* CONTENT_SYNC_COMPLETE -> QUERY_PENDING */
        [22] = {7u, audio_terminal_ui_action_5e69a0}, /* QUERY_REPLY -> AGENT_PROCESSING, 0x60524c */
        [25] = {9u, audio_terminal_ui_action_5ed318}, /* SESSION_LIST_UPDATE -> QUERY_PENDING, 0x60ae28 */
        [32] = {2u, audio_terminal_ui_action_5e5580}, /* SESSION_ID_CHANGED -> IDLE, 0x603d58 */
        [33] = {9u, audio_terminal_ui_action_5e6e88}, /* SCROLL_UP -> QUERY_PENDING, 0x605748 */
        [34] = {9u, audio_terminal_ui_action_5e6f60}, /* SCROLL_DOWN -> QUERY_PENDING, 0x60581c */
    },
    [10] = { /* QUERY_NOTIFICATION */
        [4] = {3u, audio_terminal_ui_action_603c5a}, /* APP_EXIT -> CLOSING */
        [5] = {3u, audio_terminal_ui_action_603cbc}, /* MENU_EXIT -> CLOSING */
        [13] = {10u, audio_terminal_ui_action_5e6018}, /* SESSION_STATE_UPDATE -> QUERY_NOTIFICATION, 0x604984 */
        [14] = {2u, audio_terminal_ui_action_5e6268}, /* AGENT_DONE -> IDLE, 0x604aec */
        [15] = {10u, audio_terminal_ui_action_5e63b4}, /* CONTENT_UPDATE -> QUERY_NOTIFICATION, 0x604cb4 */
        [16] = {10u, audio_terminal_ui_action_604bec}, /* CONTENT_SYNC_COMPLETE -> QUERY_NOTIFICATION */
        [20] = {10u, audio_terminal_ui_action_5e66d8}, /* QUERY_NOTIFICATION_ACTIVATE -> QUERY_NOTIFICATION, 0x604ffc */
        [21] = {10u, audio_terminal_ui_action_5e68b4}, /* QUERY_NOTIFICATION_DISMISS -> QUERY_NOTIFICATION, 0x605158 */
        [25] = {10u, audio_terminal_ui_action_5ed318}, /* SESSION_LIST_UPDATE -> QUERY_NOTIFICATION, 0x60ae28 */
        [27] = {10u, audio_terminal_ui_action_5e68dc}, /* SESSION_SWITCH_RESULT -> QUERY_NOTIFICATION, 0x605188 */
        [32] = {10u, audio_terminal_ui_action_5e5580}, /* SESSION_ID_CHANGED -> QUERY_NOTIFICATION, 0x603d58 */
    },
    [11] = { /* SESSION_LIST */
        [2] = {11u, audio_terminal_ui_action_604138}, /* APP_START -> SESSION_LIST */
        [4] = {3u, audio_terminal_ui_action_603c5a}, /* APP_EXIT -> CLOSING */
        [5] = {3u, audio_terminal_ui_action_603cbc}, /* MENU_EXIT -> CLOSING */
        [15] = {11u, audio_terminal_ui_action_5e63b4}, /* CONTENT_UPDATE -> SESSION_LIST, 0x604cb4 */
        [16] = {11u, audio_terminal_ui_action_604bec}, /* CONTENT_SYNC_COMPLETE -> SESSION_LIST */
        [19] = {10u, audio_terminal_ui_action_5e6548}, /* QUERY_NOTIFICATION_SHOW -> QUERY_NOTIFICATION, 0x604e50 */
        [25] = {11u, audio_terminal_ui_action_5ed318}, /* SESSION_LIST_UPDATE -> SESSION_LIST, 0x60ae28 */
        [26] = {11u, audio_terminal_ui_action_5ed4f8}, /* SESSION_LIST_SELECT -> SESSION_LIST, 0x60b034 */
        [27] = {11u, audio_terminal_ui_action_5ed758}, /* SESSION_SWITCH_RESULT -> SESSION_LIST, 0x60b270 */
        [28] = {12u, audio_terminal_ui_action_5ed870}, /* NEW_SESSION_RESULT_SUCCESS -> NEW_SESSION_PENDING, 0x60b32c */
        [29] = {11u, audio_terminal_ui_action_5ed8e0}, /* NEW_SESSION_RESULT_FAILED -> SESSION_LIST, 0x60b3b8 */
        [30] = {12u, audio_terminal_ui_action_5ed870}, /* NEW_SESSION_START -> NEW_SESSION_PENDING, 0x60b32c */
        [31] = {2u, audio_terminal_ui_action_5e54a2}, /* SESSION_LIST_RETURN -> IDLE, 0x603d34 */
        [32] = {2u, audio_terminal_ui_action_5e5580}, /* SESSION_ID_CHANGED -> IDLE, 0x603d58 */
        [33] = {11u, audio_terminal_ui_action_5ed492}, /* SCROLL_UP -> SESSION_LIST, 0x60afac */
        [34] = {11u, audio_terminal_ui_action_5ed492}, /* SCROLL_DOWN -> SESSION_LIST, 0x60afac */
    },
    [12] = { /* NEW_SESSION_PENDING */
        [4] = {3u, audio_terminal_ui_action_603c5a}, /* APP_EXIT -> CLOSING */
        [5] = {3u, audio_terminal_ui_action_603cbc}, /* MENU_EXIT -> CLOSING */
        [6] = {4u, audio_terminal_ui_action_5e58ba}, /* VOICE_START -> VOICE_CAPTURING, 0x6042e4 */
        [16] = {12u, audio_terminal_ui_action_604bec}, /* CONTENT_SYNC_COMPLETE -> NEW_SESSION_PENDING */
        [19] = {10u, audio_terminal_ui_action_5e6548}, /* QUERY_NOTIFICATION_SHOW -> QUERY_NOTIFICATION, 0x604e50 */
        [24] = {11u, audio_terminal_ui_action_5ed208}, /* SESSION_LIST_SHOW -> SESSION_LIST, 0x60ac80 */
        [25] = {12u, audio_terminal_ui_action_5ed318}, /* SESSION_LIST_UPDATE -> NEW_SESSION_PENDING, 0x60ae28 */
        [32] = {2u, audio_terminal_ui_action_5e5580}, /* SESSION_ID_CHANGED -> IDLE, 0x603d58 */
    },
};

_Static_assert(sizeof audio_terminal_ui_fsm_table == 3744u, "stock FSM table extent");
#else

extern int32_t audio_terminal_ui_action_5e522e(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e5290(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e52c2(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e5320(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e5386(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e53b8(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e5442(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e54a2(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e5580(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e576c(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e57c6(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e583c(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e58ba(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e598a(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e5a7e(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e5a94(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e5aae(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e5bc6(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e5cb0(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e5de0(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e5ed4(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e6018(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e6268(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e63b4(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e6400(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e6410(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e641c(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e6548(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e66d8(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e68b4(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e68dc(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e69a0(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e6b18(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e6ba0(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e6cb8(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e6d58(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e6dd0(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e6e30(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e6e88(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e6f60(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e7022(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5e7068(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5ed208(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5ed318(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5ed492(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5ed4f8(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5ed748(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5ed758(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5ed870(uint32_t, uint32_t);
extern int32_t audio_terminal_ui_action_5ed8e0(uint32_t, uint32_t);

const struct audio_terminal_ui_fsm_cell audio_terminal_ui_fsm_table[13][40]
    __attribute__((section(".rodata.opencfw.terminal.ui_fsm"), used, aligned(4))) = {
    [0] = {
        [1] = {1u, audio_terminal_ui_action_5e576c},
    },
    [1] = {
        [2] = {3u, audio_terminal_ui_action_5e522e},
        [3] = {3u, audio_terminal_ui_action_5e5290},
        [4] = {3u, audio_terminal_ui_action_5e52c2},
        [22] = {10u, audio_terminal_ui_action_5e6548},
        [27] = {11u, audio_terminal_ui_action_5ed208},
        [28] = {1u, audio_terminal_ui_action_5ed318},
        [35] = {2u, audio_terminal_ui_action_5e5580},
    },
    [2] = {
        [2] = {3u, audio_terminal_ui_action_5e522e},
        [3] = {3u, audio_terminal_ui_action_5e5290},
        [4] = {3u, audio_terminal_ui_action_5e52c2},
        [8] = {4u, audio_terminal_ui_action_5e58ba},
        [15] = {7u, audio_terminal_ui_action_5e6018},
        [16] = {2u, audio_terminal_ui_action_5e6268},
        [17] = {2u, audio_terminal_ui_action_5e5ed4},
        [18] = {2u, audio_terminal_ui_action_5e63b4},
        [22] = {10u, audio_terminal_ui_action_5e6548},
        [27] = {11u, audio_terminal_ui_action_5ed208},
        [28] = {2u, audio_terminal_ui_action_5ed318},
        [35] = {2u, audio_terminal_ui_action_5e5580},
        [36] = {2u, audio_terminal_ui_action_5e7022},
        [37] = {2u, audio_terminal_ui_action_5e7022},
        [39] = {2u, audio_terminal_ui_action_5e5442},
    },
    [3] = {
        [2] = {3u, audio_terminal_ui_action_5e5320},
        [3] = {3u, audio_terminal_ui_action_5e5386},
        [4] = {3u, audio_terminal_ui_action_5e53b8},
        [5] = {2u, audio_terminal_ui_action_5e57c6},
        [6] = {7u, audio_terminal_ui_action_5e583c},
        [7] = {9u, audio_terminal_ui_action_5e641c},
        [16] = {3u, audio_terminal_ui_action_5e6268},
        [17] = {3u, audio_terminal_ui_action_5e5ed4},
        [18] = {3u, audio_terminal_ui_action_5e63b4},
        [27] = {11u, audio_terminal_ui_action_5ed208},
        [28] = {3u, audio_terminal_ui_action_5ed318},
        [35] = {3u, audio_terminal_ui_action_5e5580},
        [36] = {3u, audio_terminal_ui_action_5e7022},
        [37] = {3u, audio_terminal_ui_action_5e7022},
        [39] = {3u, audio_terminal_ui_action_5e5442},
    },
    [4] = {
        [2] = {3u, audio_terminal_ui_action_5e522e},
        [3] = {3u, audio_terminal_ui_action_5e5290},
        [4] = {3u, audio_terminal_ui_action_5e52c2},
        [9] = {5u, audio_terminal_ui_action_5e598a},
        [10] = {4u, audio_terminal_ui_action_5e5a7e},
        [11] = {6u, audio_terminal_ui_action_5e5aae},
        [12] = {2u, audio_terminal_ui_action_5e5de0},
        [16] = {2u, audio_terminal_ui_action_5e6268},
        [17] = {2u, audio_terminal_ui_action_5e5ed4},
        [18] = {4u, audio_terminal_ui_action_5e63b4},
        [35] = {2u, audio_terminal_ui_action_5e5580},
    },
    [5] = {
        [2] = {3u, audio_terminal_ui_action_5e522e},
        [3] = {3u, audio_terminal_ui_action_5e5290},
        [4] = {3u, audio_terminal_ui_action_5e52c2},
        [10] = {5u, audio_terminal_ui_action_5e5a94},
        [11] = {6u, audio_terminal_ui_action_5e5aae},
        [12] = {2u, audio_terminal_ui_action_5e5de0},
        [14] = {2u, audio_terminal_ui_action_5e5cb0},
        [16] = {2u, audio_terminal_ui_action_5e6268},
        [17] = {2u, audio_terminal_ui_action_5e5ed4},
        [18] = {5u, audio_terminal_ui_action_5e63b4},
        [35] = {2u, audio_terminal_ui_action_5e5580},
    },
    [6] = {
        [2] = {3u, audio_terminal_ui_action_5e522e},
        [3] = {3u, audio_terminal_ui_action_5e5290},
        [4] = {3u, audio_terminal_ui_action_5e52c2},
        [12] = {2u, audio_terminal_ui_action_5e5de0},
        [13] = {7u, audio_terminal_ui_action_5e5bc6},
        [14] = {2u, audio_terminal_ui_action_5e5cb0},
        [16] = {2u, audio_terminal_ui_action_5e6268},
        [17] = {2u, audio_terminal_ui_action_5e5ed4},
        [18] = {6u, audio_terminal_ui_action_5e63b4},
        [35] = {2u, audio_terminal_ui_action_5e5580},
        [36] = {6u, audio_terminal_ui_action_5e6dd0},
        [37] = {6u, audio_terminal_ui_action_5e6e30},
    },
    [7] = {
        [2] = {3u, audio_terminal_ui_action_5e522e},
        [3] = {3u, audio_terminal_ui_action_5e5290},
        [4] = {3u, audio_terminal_ui_action_5e52c2},
        [15] = {7u, audio_terminal_ui_action_5e6018},
        [16] = {2u, audio_terminal_ui_action_5e6268},
        [17] = {2u, audio_terminal_ui_action_5e5ed4},
        [18] = {7u, audio_terminal_ui_action_5e63b4},
        [19] = {7u, audio_terminal_ui_action_5e6400},
        [20] = {7u, audio_terminal_ui_action_5e6410},
        [21] = {9u, audio_terminal_ui_action_5e641c},
        [22] = {10u, audio_terminal_ui_action_5e6548},
        [26] = {8u, audio_terminal_ui_action_5e6b18},
        [27] = {11u, audio_terminal_ui_action_5ed208},
        [28] = {7u, audio_terminal_ui_action_5ed318},
        [35] = {2u, audio_terminal_ui_action_5e5580},
        [36] = {7u, audio_terminal_ui_action_5e7022},
        [37] = {7u, audio_terminal_ui_action_5e7022},
        [38] = {2u, audio_terminal_ui_action_5e7068},
        [39] = {7u, audio_terminal_ui_action_5e5442},
    },
    [8] = {
        [2] = {3u, audio_terminal_ui_action_5e522e},
        [3] = {3u, audio_terminal_ui_action_5e5290},
        [4] = {3u, audio_terminal_ui_action_5e52c2},
        [14] = {7u, audio_terminal_ui_action_5e6ba0},
        [15] = {8u, audio_terminal_ui_action_5e6018},
        [16] = {2u, audio_terminal_ui_action_5e6268},
        [17] = {2u, audio_terminal_ui_action_5e5ed4},
        [18] = {8u, audio_terminal_ui_action_5e63b4},
        [21] = {8u, audio_terminal_ui_action_5e6d58},
        [27] = {11u, audio_terminal_ui_action_5ed208},
        [28] = {8u, audio_terminal_ui_action_5ed318},
        [35] = {2u, audio_terminal_ui_action_5e5580},
        [36] = {8u, audio_terminal_ui_action_5e6cb8},
        [37] = {8u, audio_terminal_ui_action_5e6cb8},
        [38] = {2u, audio_terminal_ui_action_5e7068},
        [39] = {8u, audio_terminal_ui_action_5e5442},
    },
    [9] = {
        [2] = {3u, audio_terminal_ui_action_5e522e},
        [3] = {3u, audio_terminal_ui_action_5e5290},
        [4] = {3u, audio_terminal_ui_action_5e52c2},
        [15] = {7u, audio_terminal_ui_action_5e6018},
        [16] = {2u, audio_terminal_ui_action_5e6268},
        [17] = {2u, audio_terminal_ui_action_5e5ed4},
        [18] = {9u, audio_terminal_ui_action_5e63b4},
        [25] = {7u, audio_terminal_ui_action_5e69a0},
        [28] = {9u, audio_terminal_ui_action_5ed318},
        [35] = {2u, audio_terminal_ui_action_5e5580},
        [36] = {9u, audio_terminal_ui_action_5e6e88},
        [37] = {9u, audio_terminal_ui_action_5e6f60},
    },
    [10] = {
        [2] = {3u, audio_terminal_ui_action_5e522e},
        [3] = {3u, audio_terminal_ui_action_5e5290},
        [4] = {3u, audio_terminal_ui_action_5e52c2},
        [15] = {10u, audio_terminal_ui_action_5e6018},
        [16] = {2u, audio_terminal_ui_action_5e6268},
        [17] = {2u, audio_terminal_ui_action_5e5ed4},
        [18] = {10u, audio_terminal_ui_action_5e63b4},
        [19] = {10u, audio_terminal_ui_action_5e6400},
        [23] = {10u, audio_terminal_ui_action_5e66d8},
        [24] = {10u, audio_terminal_ui_action_5e68b4},
        [28] = {10u, audio_terminal_ui_action_5ed318},
        [31] = {10u, audio_terminal_ui_action_5e68dc},
        [35] = {10u, audio_terminal_ui_action_5e5580},
        [39] = {10u, audio_terminal_ui_action_5e5442},
    },
    [11] = {
        [2] = {3u, audio_terminal_ui_action_5e522e},
        [3] = {3u, audio_terminal_ui_action_5e5290},
        [4] = {3u, audio_terminal_ui_action_5e52c2},
        [5] = {11u, audio_terminal_ui_action_5ed318},
        [6] = {11u, audio_terminal_ui_action_5ed318},
        [7] = {11u, audio_terminal_ui_action_5ed318},
        [18] = {11u, audio_terminal_ui_action_5e63b4},
        [22] = {10u, audio_terminal_ui_action_5e6548},
        [28] = {11u, audio_terminal_ui_action_5ed318},
        [29] = {11u, audio_terminal_ui_action_5ed4f8},
        [30] = {11u, audio_terminal_ui_action_5ed748},
        [31] = {11u, audio_terminal_ui_action_5ed758},
        [32] = {12u, audio_terminal_ui_action_5ed870},
        [33] = {11u, audio_terminal_ui_action_5ed8e0},
        [34] = {2u, audio_terminal_ui_action_5e54a2},
        [35] = {2u, audio_terminal_ui_action_5e5580},
        [36] = {11u, audio_terminal_ui_action_5ed492},
        [37] = {11u, audio_terminal_ui_action_5ed492},
    },
    [12] = {
        [2] = {3u, audio_terminal_ui_action_5e522e},
        [3] = {3u, audio_terminal_ui_action_5e5290},
        [4] = {3u, audio_terminal_ui_action_5e52c2},
        [8] = {4u, audio_terminal_ui_action_5e58ba},
        [22] = {10u, audio_terminal_ui_action_5e6548},
        [27] = {11u, audio_terminal_ui_action_5ed208},
        [28] = {12u, audio_terminal_ui_action_5ed318},
        [35] = {2u, audio_terminal_ui_action_5e5580},
    },
};

_Static_assert(sizeof audio_terminal_ui_fsm_table == 4160u, "stock FSM table extent");
#endif
