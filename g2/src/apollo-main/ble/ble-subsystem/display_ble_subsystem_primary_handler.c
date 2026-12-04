/* Native Apollo Main callback 0x4b3bec. The selected caller passes a
 * three-byte event and ignores the returned event class. The stock body
 * reads the 16-bit event ID and returns event[2], without writing state. */
#include <stdint.h>
#include "../../include/g2_fw_version.h"

#if G2_FW_AT_LEAST(2, 2, 7, 14)
/* 2.2.7.14 appSlaveProcMsg 0x4b5eb0 handles the deferred-DLE timer (body in
 * a-19-app-ble/app_slave_product.c). */
extern void app_slave_proc_msg_4b5eb0(const uint8_t *event);
uint32_t audio_ble_subsystem_primary_handler_4b3bec(const uint8_t *event)
{
    app_slave_proc_msg_4b5eb0(event);
    return 0u;
}
#else

uint32_t audio_ble_subsystem_primary_handler_4b3bec(const uint8_t *event)
{
    volatile const uint16_t *event_id = (volatile const uint16_t *)(const void *)event;
    (void)*event_id;
    return ((volatile const uint8_t *)event)[2];
}
#endif
