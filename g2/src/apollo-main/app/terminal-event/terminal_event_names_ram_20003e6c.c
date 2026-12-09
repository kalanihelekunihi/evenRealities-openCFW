/* Stock terminal event-name lookup reads thirteen pointers at 0x20003e6c.
 * Stock .data initialises them with the ROM name strings (init image
 * 0x20003e6c..0x20003e9f); nothing writes the table at runtime. */
#include <stdint.h>
#include "g2_fw_version.h"

#if G2_FW_AT_LEAST(2, 3, 0, 24)
/* 2.3.0.24: sixteen names at RAM 0x20004d64, from the lz77 .data image (v230024/lz77init230.py). */
const char *audio_terminal_event_names[16]
    __attribute__((section(".data.opencfw.terminal.event_names"), aligned(4), used)) = {
    "TERMINAL_EVENT_NONE", /* ROM 0x7bbb68 */
    "TERMINAL_EVENT_OPEN", /* ROM 0x7bbb7c */
    "TERMINAL_EVENT_CLOSE", /* ROM 0x7b3928 */
    "TERMINAL_EVENT_ASR_RESULT", /* ROM 0x7a8dc0 */
    "TERMINAL_EVENT_SESSION_STATE_UPDATE", /* ROM 0x78f504 */
    "TERMINAL_EVENT_CONTENT_UPSERT", /* ROM 0x79b358 */
    "TERMINAL_EVENT_QUERY", /* ROM 0x7b3940 */
    "TERMINAL_EVENT_HEART_BEAT", /* ROM 0x7a8ddc */
    "TERMINAL_EVENT_ERROR_MSG", /* ROM 0x7a8df8 */
    "TERMINAL_EVENT_SESSION_LIST", /* ROM 0x7a8e14 */
    "TERMINAL_EVENT_SESSION_SWITCH_RESULT", /* ROM 0x7829cc */
    "TERMINAL_EVENT_NEW_SESSION_RESULT", /* ROM 0x78f528 */
    "TERMINAL_EVENT_NEW_SESSION_START", /* ROM 0x78f54c */
    "TERMINAL_EVENT_SESSION_CHANGE", /* ROM 0x79b378 */
    "TERMINAL_EVENT_CONTENT_SYNC", /* ROM 0x7a8e30 */
    "TERMINAL_EVENT_AGENT_FILTER_SYNC", /* ROM 0x78f570 */
};

_Static_assert(sizeof audio_terminal_event_names == 64u,
               "terminal event-name pointer extent");
#else
const char *audio_terminal_event_names[13]
    __attribute__((section(".data.opencfw.terminal.event_names"), aligned(4), used)) = {
    "TERMINAL_EVENT_NONE", /* ROM 0x784068 */
    "TERMINAL_EVENT_MODE_SYNC", /* ROM 0x77315c */
    "TERMINAL_EVENT_HOST_STATUS", /* ROM 0x773178 */
    "TERMINAL_EVENT_ASR_RESULT", /* ROM 0x773194 */
    "TERMINAL_EVENT_SESSION_STATUS", /* ROM 0x7662d0 */
    "TERMINAL_EVENT_AGENT_CONTENT", /* ROM 0x7662f0 */
    "TERMINAL_EVENT_QUERY", /* ROM 0x77c994 */
    "TERMINAL_EVENT_HEART_BEAT", /* ROM 0x7731b0 */
    "TERMINAL_EVENT_ERROR_MSG", /* ROM 0x7731cc */
    "TERMINAL_EVENT_SESSION_LIST", /* ROM 0x7731e8 */
    "TERMINAL_EVENT_SESSION_SWITCH_RESULT", /* ROM 0x74f5b4 */
    "TERMINAL_EVENT_NEW_SESSION_RESULT", /* ROM 0x75b4d8 */
    "TERMINAL_EVENT_SESSION_ID_CHANGED", /* ROM 0x75b4fc */
};

_Static_assert(sizeof audio_terminal_event_names == 52u,
               "terminal event-name pointer extent");
#endif
