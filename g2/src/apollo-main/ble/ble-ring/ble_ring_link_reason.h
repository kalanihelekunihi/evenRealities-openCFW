/* Ring link-state change reasons. Up to 2.2.8.4 _SetRingLinkState takes a reason string;
 * 2.2.9.22 (_SetRingLinkState 0x4AD0A4) takes a reason code, printed through the name table
 * at ROM 0x71eb9c (_ringLinkReasonName 0x4AD080). RING_LINK_REASON(code, text) picks the
 * argument for the version being built. */
#ifndef G2_BLE_RING_LINK_REASON_H
#define G2_BLE_RING_LINK_REASON_H
#include <stdint.h>
#include "../../include/g2_fw_version.h"

enum {
    RING_LINK_REASON_CONNECT_OPEN = 0,
    RING_LINK_REASON_CONNECT_OPEN_FAIL = 1,
    RING_LINK_REASON_CONN_OPEN_IND = 2,
    RING_LINK_REASON_UNPAIR_CLOSE = 3,
    RING_LINK_REASON_LOCAL_DISCONNECT_CLOSE = 4,
    RING_LINK_REASON_SWITCH_DISCONNECT_CLOSE = 5,
    RING_LINK_REASON_CANCEL_CLOSE = 6,
    RING_LINK_REASON_ABNORMAL_CLOSE = 7,
    RING_LINK_REASON_EVT_UNPAIR = 8,
    RING_LINK_REASON_EVT_BY_LOCAL = 9,
    RING_LINK_REASON_EVT_CONNECT_CANCEL = 10,
    RING_LINK_REASON_HANDLER_INIT = 11,
    RING_LINK_REASON_DOMINANT_DISCONNECT = 12,
    RING_LINK_REASON_DOMINANT_IDLE = 13,
    RING_LINK_REASON_UNPAIR_CLEANUP_DISC = 14,
    RING_LINK_REASON_UNPAIR_CLEANUP_IDLE = 15,
    RING_LINK_REASON_RETARGET_CLOSE = 16,
#if G2_FW_AT_LEAST(2, 2, 10, 10)
    RING_LINK_REASON_CANCEL_GUARD_TMO = 17, /* 2.2.10.10 (table ROM 0x71883c, 18 entries) */
    RING_LINK_REASON_COUNT = 18
#else
    RING_LINK_REASON_COUNT = 17
#endif
};

#if G2_FW_AT_LEAST(2, 2, 9, 22)
typedef uint8_t g2_ring_link_reason_t;
#define RING_LINK_REASON(code, text) ((g2_ring_link_reason_t)(code))
#else
typedef const char *g2_ring_link_reason_t;
#define RING_LINK_REASON(code, text) (text)
#endif

void audio_ble_set_ring_link_state(uint8_t next, g2_ring_link_reason_t reason);
const char *audio_ble_ring_link_state_name(uint8_t state);
#endif
