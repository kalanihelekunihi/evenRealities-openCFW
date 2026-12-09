#include <stdint.h>
#include "g2_fw_version.h"
/* Cordio appConnCb_t row size: 0x30, 0x44 from 2.2.7.14 (array 0x200717b0 -> 0x20071680;
 * 20 bytes appended, the 0x00..0x2f fields keep their offsets). */
#ifndef APP_CONN_CB_STRIDE
#define APP_CONN_CB_STRIDE G2_FW_SINCE(2, 2, 7, 14, 0x44u, 0x30u)
#endif

/* Apollo Main 0x503c32. The connection rows begin at native RAM
 * 0x200717b0 and are 0x30 bytes each. Storage ownership remains external. */
extern uint8_t audio_ble_discovery_connection_records_200717b0[];
extern void audio_ble_master_event_5037ea(const void *, void *);
extern void audio_ble_master_event_503810(const void *, void *);
extern void audio_ble_master_event_5038da(const void *, void *);
extern void audio_ble_master_event_50390c(const void *, void *);
extern void audio_ble_master_event_50391c(const void *, void *);
extern void audio_ble_master_event_5038b8(const void *, void *);
extern void audio_ble_master_event_503820(const void *, void *);
extern void audio_ble_master_event_503880(const void *, void *);
extern void audio_ble_master_event_50389e(const void *, void *);
extern void audio_ble_slave_disconnect_event(uint8_t);
extern uint32_t audio_ble_hci_driver_radio_boot(uint8_t);
extern void audio_ble_dm_device_reset(void);

/* Stock 0x00503C32 (AppMasterSecProcDmMsg; investigation-required-mixed row); 2.2.7.14 0x508880:
 * same dispatch, only the row stride above changes. */
void audio_ble_comm_master_dispatch_b(void *message)
{
    const uint8_t *bytes = (const uint8_t *)message;
    uint16_t connection = (uint16_t)bytes[0] | (uint16_t)((uint16_t)bytes[1] << 8);
    uint8_t event = bytes[2];
    void *row = 0;
    if (event != 0x3fu && event != 0x79u && connection >= 1u && connection <= 3u)
        row = &audio_ble_discovery_connection_records_200717b0[(connection - 1u) * APP_CONN_CB_STRIDE];

    switch (event) {
    case 0x27u: if (row) audio_ble_master_event_5037ea(message, row); break;
    case 0x28u: if (row) audio_ble_master_event_503810(message, row); break;
    case 0x2au: if (row) audio_ble_master_event_5038da(message, row); break;
    case 0x2bu: if (row) audio_ble_master_event_50390c(message, row); break;
    case 0x2cu: if (row) audio_ble_master_event_50391c(message, row); break;
    case 0x2du: audio_ble_slave_disconnect_event((uint8_t)connection); break;
    case 0x2fu: if (row) audio_ble_master_event_5038b8(message, row); break;
    case 0x32u: if (row) audio_ble_master_event_503820(message, row); break;
    case 0x3au: if (row) audio_ble_master_event_503880(message, row); break;
    case 0x3bu: if (row) audio_ble_master_event_50389e(message, row); break;
    case 0x3fu: break; /* Native initializes row to null for this event. */
    case 0x79u:
#if !G2_FW_AT_LEAST(2, 2, 10, 10) /* 2.2.10.10 0x51ad22: the event no longer reboots the radio / resets DM */
        (void)audio_ble_hci_driver_radio_boot(0u);
        audio_ble_dm_device_reset();
#endif
        break;
    default: break;
    }
}
