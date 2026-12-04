#include <stddef.h>
#include <stdint.h>
#include "../../include/g2_fw_version.h"

/* Native ring handler state 0x20074074, shared by init and send paths. */
struct audio_ble_ring_handler_state {
    uint8_t active;
    uint8_t handler;
    uint16_t reserved;
    uint16_t *service_handles;
    uint16_t initialized;
#if G2_FW_AT_LEAST(2, 2, 7, 14)
    /* 2.2.7.14 (RAM 0x2007467c): ring CCCD write retry state, _ringEnableCccd 0x4c8b6c. */
    uint8_t cccd_pending;    /* +10 write request outstanding */
    uint8_t cccd_enabled;    /* +11 write confirmed */
    uint8_t cccd_attempts;   /* +12 writes sent this connection (max 3) */
    uint8_t cccd_reserved;
    uint16_t cccd_epoch;     /* +14 epoch of the outstanding write */
#endif
};
_Static_assert(sizeof(struct audio_ble_ring_handler_state) == G2_FW_SINCE(2, 2, 7, 14, 16, 12), "ring state size");
_Static_assert(offsetof(struct audio_ble_ring_handler_state, service_handles) == 4,
               "ring handle pointer offset");
_Static_assert(offsetof(struct audio_ble_ring_handler_state, initialized) == 8,
               "ring initialized offset");
struct audio_ble_ring_handler_state audio_ble_ring_handler_state;

/* Native AppUi callbacks 0x20073f60..0x20073f6b; reset uses cell +8. */
uintptr_t audio_ble_ui_callback_cells[3];
