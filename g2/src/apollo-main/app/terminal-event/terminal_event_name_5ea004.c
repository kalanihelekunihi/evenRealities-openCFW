/* Apollo terminal event-name lookup 0x5ea004. */
#include <stdint.h>
#include "g2_fw_version.h"

/* 2.3.0.24 0x6086a4: sixteen events. */
#define TERMINAL_EVENT_COUNT G2_FW_SINCE(2, 3, 0, 24, 16u, 13u)

extern const char *audio_terminal_event_names[TERMINAL_EVENT_COUNT]; /* native RAM 0x20003e6c */
static const char invalid[]="TERMINAL_EVENT_INVALID"; /* native ROM 0x77c97c */

const char *audio_terminal_event_name_5ea004(uint32_t event) {
    uint32_t id=(uint8_t)event;
    return id<TERMINAL_EVENT_COUNT?audio_terminal_event_names[id]:invalid;
}
