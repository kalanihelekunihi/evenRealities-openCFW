#include <stdint.h>
#include "../../include/g2_fw_version.h"

extern uint32_t audio_ble_link_mask_select_47ae78(uint32_t, uint8_t, uint8_t *);
extern void audio_ble_dm_sec_resolve_52bb20(uint32_t, uint32_t, uint32_t, const uint8_t *);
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

/* Native 0x4b36b2 (2.2.9.22 appSecRspLtk 0x4c4c10..0x4c4d00: same body as 8.4 0x4b569e, lines +18). The selected byte and link pointer are passed to
 * the downstream security request as separate arguments. */
#if G2_FW_AT_LEAST(2, 2, 10, 10)
/* 2.2.10.10 appSecRspLtk 0x4c6b38: tag diag link 1 with the peer, type 1 (LTK found) or 2 (not found). */
extern const uint8_t *DmConnPeerAddr(uint8_t conn_id);
extern void ble_diag_link_peer_set(uint8_t link, uint8_t type, const uint8_t *addr);
#endif
void audio_ble_slave_resolve_4b36b2(void *record)
{
    uint8_t *row = (uint8_t *)record;
    uint32_t handle = *(uint32_t *)record;
    uint8_t selected = 0u;
    uint32_t link = handle == 0u ? 0u :
        audio_ble_link_mask_select_47ae78(handle, 1u, &selected);
    if (link == 0u) {
        row[6] = 0u;
#if G2_FW_AT_LEAST(2, 2, 7, 14)
        /* 2.2.7.14 appSecRspLtk 0x4b567a */
        SLAVE_LOG(2u, G2_FW_SINCE(2, 2, 10, 10, 462u, G2_FW_SINCE(2, 2, 9, 22, 458u, 440u)), "appSecRspLtk", "appSecRspLtk: connId=%d LTK NOT FOUND, negative reply",
                  0x08400000u, row[4]);
#endif
#if G2_FW_AT_LEAST(2, 2, 10, 10)
        ble_diag_link_peer_set(1u, 2u, DmConnPeerAddr(row[4])); /* 2.2.10.10 0x4c6be6 */
#endif
        audio_ble_dm_sec_resolve_52bb20(row[4], 0u, 0u, 0u);
    } else {
        row[6] = row[5] == 0u ? 1u : 0u;
#if G2_FW_AT_LEAST(2, 2, 7, 14)
        SLAVE_LOG(3u, G2_FW_SINCE(2, 2, 9, 22, 449u, 431u), "appSecRspLtk", "appSecRspLtk: connId=%d LTK FOUND, secLevel=%d, reply to controller",
                  0x0c800000u, row[4], selected);
#endif
#if G2_FW_AT_LEAST(2, 2, 10, 10)
        ble_diag_link_peer_set(1u, 1u, DmConnPeerAddr(row[4])); /* 2.2.10.10 0x4c6b78 */
#endif
        audio_ble_dm_sec_resolve_52bb20(row[4], 1u, selected, (const uint8_t *)(uintptr_t)link);
    }
}
