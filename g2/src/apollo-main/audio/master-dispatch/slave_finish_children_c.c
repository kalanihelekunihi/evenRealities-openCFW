#include <stdint.h>
#include "../../include/g2_fw_version.h"

extern uint8_t audio_ble_subsystem_link_state_200719c8[];
extern void audio_ble_master_child_47a5c0(uint32_t);
extern int32_t g2_lfs_memcmp(const void *, const void *, uint32_t);
extern uint32_t audio_ble_pair_record_find_47add4(uint32_t, const void *);
extern void audio_ble_slave_resolve_4b36b2(void *);
#if G2_FW_AT_LEAST(2, 2, 7, 14)
extern uint32_t audio_log_flags(void); /* 0x43d0ce */
extern void audio_log_extended(uint8_t, const char *, const char *, const char *, uint32_t, const char *, ...);
extern uint32_t compress_log_output(uint32_t, const char *, const char *, ...);
#define SLAVE_LOG(level, line, fn, fmt, cflags, ...) do { \
    if (audio_log_flags() & 2u) \
        audio_log_extended(level, "app_slave", \
            G2_STOCK_ROOT "\\third_party\\cordio\\ble-profiles\\sources\\apps\\app\\app_slave.c", \
            fn, line, fmt, __VA_ARGS__); \
    if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u)) \
        (void)compress_log_output(cflags, "[app_slave]" fmt, "[app_slave]" fmt, __VA_ARGS__); \
} while (0)
#endif

static const uint8_t empty_address[8] = {0};
extern uint8_t audio_ble_slave_open_flag_20074f93; /* opencfw U5: now provided by the Cordio unit */

/* Native 0x4b39de. */
void audio_ble_slave_finish_4b39de(const void *message, void *record)
{
    (void)message;
    uint32_t handle = *(const uint32_t *)record;
    if (handle != 0u)
        audio_ble_master_child_47a5c0(handle);
    audio_ble_slave_open_flag_20074f93 = 0u;
}

/* Native 0x4b3b4c. 0x20071a34 aliases subsystem offset 0x6c. */
void audio_ble_slave_finish_4b3b4c(const void *message, void *record)
{
    const uint8_t *bytes = (const uint8_t *)message;
    uint32_t *handle = (uint32_t *)record;
#if G2_FW_AT_LEAST(2, 2, 7, 14)
    /* 2.2.7.14 appSecFindLtk 0x4b5db2 */
    SLAVE_LOG(3u, G2_FW_SINCE(2, 2, 10, 10, 1357u, G2_FW_SINCE(2, 2, 9, 22, 1270u, 1163u)), "appSecFindLtk", "appSecFindLtk: LTK request received, connId=%d, ediv=0x%04x",
              0x0c800000u, ((const uint8_t *)record)[4], (uint16_t)bytes[14] | ((uint16_t)bytes[15] << 8));
#endif
    if (*handle == 0u) {
        uint16_t address_type = (uint16_t)bytes[14] | ((uint16_t)bytes[15] << 8);
        if (address_type == 0u &&
            g2_lfs_memcmp(bytes + 6u, empty_address, 8u) == 0) {
#if G2_FW_AT_LEAST(2, 2, 9, 22)
            /* 2.2.9.22 appSecFindLtk 0x4c55e2: defer only when the resolution in progress
             * (appSlaveCb.inProgress +0x74) is for this connection (+0x76), and remember it (+0x79). */
            if (audio_ble_subsystem_link_state_200719c8[0x74u] != 0u &&
                (uint8_t)*(const uint16_t *)(const void *)(audio_ble_subsystem_link_state_200719c8 + 0x76u) ==
                    ((const uint8_t *)record)[4]) {
                audio_ble_subsystem_link_state_200719c8[0x6cu] = 1u;
                audio_ble_subsystem_link_state_200719c8[0x79u] = ((const uint8_t *)record)[4];
                return;
            }
#else
            if (audio_ble_subsystem_link_state_200719c8[0x74u] != 0u) {
                audio_ble_subsystem_link_state_200719c8[0x6cu] = 1u;
                return;
            }
#endif
        } else {
            *handle = audio_ble_pair_record_find_47add4(address_type, bytes + 6u);
#if G2_FW_AT_LEAST(2, 2, 9, 22)
            /* 2.2.9.22 0x4c55b0: clear the resolution only if it belongs to this connection. */
            if (*handle != 0u && audio_ble_subsystem_link_state_200719c8[0x74u] != 0u &&
                (uint8_t)*(const uint16_t *)(const void *)(audio_ble_subsystem_link_state_200719c8 + 0x76u) ==
                    ((const uint8_t *)record)[4]) {
                audio_ble_subsystem_link_state_200719c8[0x74u] = 0u;
                *(uint16_t *)(void *)(audio_ble_subsystem_link_state_200719c8 + 0x76u) = 0u;
            }
#else
            if (*handle != 0u)
                audio_ble_subsystem_link_state_200719c8[0x74u] = 0u;
#endif
        }
    }
    audio_ble_slave_resolve_4b36b2(record);
}
