/* Stock Apollo 0x46636c: compare a ring hand record with the saved context.
 * Stock 2.3.2.14 registry_hand_compare 0x488c98: offsets from the CRC up move by 4 (G2_US_HI) and the four
 * shortcut bytes (packet +0x14, saved +0x12) are compared after the ring MAC. */
#include <stdint.h>
#include "g2_kvdb.h"

extern const volatile uint8_t *const audio_uart_hand_context; /* 0x4667ec */
extern int32_t g2_lfs_memcmp(const void *, const void *, uint32_t); /* 0x4751c8 */

static uint32_t same_le16(const uint8_t *record, uint32_t record_at,
                          const volatile uint8_t *saved, uint32_t saved_at) {
    return record[record_at] == saved[saved_at] &&
           record[record_at + 1u] == saved[saved_at + 1u];
}

static uint32_t same_le32(const uint8_t *record, uint32_t record_at,
                          const volatile uint8_t *saved, uint32_t saved_at) {
    for(uint32_t i = 0; i < 4u; ++i)
        if(record[record_at + i] != saved[saved_at + i]) return 0u;
    return 1u;
}

uint32_t audio_uart_registry_hand_compare_46636c(const uint8_t *record) {
    const volatile uint8_t *saved = audio_uart_hand_context;
    if(!same_le16(record, G2_US_HI(20u), saved, G2_US_HI(18u)) ||
       record[3] != saved[1] || record[4] != saved[2] ||
       record[5] != saved[3] || record[6] != saved[4] ||
       record[13] != saved[11]) return 0u;
    if(g2_lfs_memcmp(record + 7u, (const void *)(saved + 5u), 3u) != 0 ||
       g2_lfs_memcmp(record + 10u, (const void *)(saved + 8u), 3u) != 0 ||
       g2_lfs_memcmp(record + 14u, (const void *)(saved + 12u), 6u) != 0)
        return 0u;
#if G2_FW_AT_LEAST(2, 3, 2, 14)
    if(g2_lfs_memcmp(record + 20u, (const void *)(saved + 18u), 4u) != 0)
        return 0u;
#endif
    return same_le16(record, G2_US_HI(32u), saved, G2_US_HI(28u)) &&
           same_le32(record, G2_US_HI(28u), saved, G2_US_HI(24u)) &&
           same_le16(record, G2_US_HI(44u), saved, G2_US_HI(40u)) &&
           same_le32(record, G2_US_HI(40u), saved, G2_US_HI(36u));
}
