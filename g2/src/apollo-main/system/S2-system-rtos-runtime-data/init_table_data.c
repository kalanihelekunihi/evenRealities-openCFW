/* Prioritised init-function table, stock ROM 0x6d1e0c..0x6d1ec3: 23
 * {fn, priority} records collected by the IAR linker (__section_begin/
 * __section_end) and run by auto_init_table_run_5bf0bc (x-03-init). Here the
 * collected table is one const array; its end bound is an assembler alias at
 * +0xb8 so the runner's (end - start) >> 3 count stays 23.
 *
 * Records decoded from the stock image (VA = file offset + 0x437fe0); each
 * function is resolved by address to its linked g2/src definition. Three
 * functions (0x47ee60, 0x5bf9f6, 0x50af86) are linked through the manifest's
 * g2_init_entry_<addr> aliases to the RTC, logger, and news FIFO C providers.
 * 2.3.0.24 (ROM 0x6f418c..0x6f423b) has 22 records: no terminal-mode entry. */
#include <stdint.h>
#include "../../include/g2_fw_version.h"

typedef struct {
    int32_t (*fn)(void); /* +0x0: status is ignored by the runner */
    int32_t priority;   /* +0x4 */
} g2_init_entry_t;
_Static_assert(sizeof(g2_init_entry_t) == 8u, "init table record");

int32_t audio_file_redirect_init_474d9c(void); /* 0x474d9c */
int32_t audio_file_tlsf_pool_init_5eda64(void); /* 0x5eda64 */
int32_t board_init_5093ac(void); /* 0x5093ac */
int32_t board_init_5cdd14(void); /* 0x5cdd14 */
int32_t board_power_init_5093d4(void); /* 0x5093d4 */
int32_t g2_init_entry_47ee60(void); /* 0x47ee60 */
int32_t g2_init_entry_50af86(void); /* 0x50af86 */
int32_t g2_init_entry_5bf9f6(void); /* 0x5bf9f6 */
int32_t kvdbAlsScaleDefaultInitialize(void); /* 0x4aeca4 */
int32_t kvdbRingDefaultInitialize(void); /* 0x5d9b6c */
int32_t kvdbSettingDefaultInitialize(void); /* 0x4aeb20 */
int32_t kvdbTemperatureUnitDefaultInitialize(void); /* 0x49b014 */
#if !G2_FW_AT_LEAST(2, 3, 0, 24)
int32_t kvdbTerminalModeDefaultInitialize(void); /* 0x4b03e0 */
#endif
int32_t kvdbTimeDefaultInitialize(void); /* 0x585618 */
int32_t kvdbTimeFormatDefaultInitialize(void); /* 0x49ae90 */
int32_t kvdbUniversalSettingDefaultInitialize(void); /* 0x49ad0c */
int32_t nvdbAdvMagicDefaultCrcInitialize(void); /* 0x5d9ed0 */
int32_t nvdbBuzzerDefaultCrcInitialize(void); /* 0x58f9d4 */
int32_t nvdbMacDefaultInitialize(void); /* 0x5d9f48 */
int32_t nvdbSensorCaldataAgDefaultInitialize(void); /* 0x509984 */
int32_t nvdbSensorCaldataDefaultInitialize(void); /* 0x509764 */
int32_t nvdbSysDtDefaultInitialize(void); /* 0x4aee28 */
int32_t productModeDefaultCrcInitialize(void); /* 0x4abd90 */

#if G2_FW_AT_LEAST(2, 3, 0, 24)
#define INIT_TABLE_COUNT 22
#define INIT_TABLE_BYTES "0xb0"
#else
#define INIT_TABLE_COUNT 23
#define INIT_TABLE_BYTES "0xb8"
#endif

/* ROM 0x6d1e0c */
const g2_init_entry_t g2_init_table_start_6d1e0c[INIT_TABLE_COUNT] __attribute__((aligned(4))) = {
    {board_power_init_5093d4, 100}, /* ROM 0x6d1e0c */
    {board_init_5093ac, 1}, /* ROM 0x6d1e14 */
    {g2_init_entry_47ee60, 1}, /* ROM 0x6d1e1c */
    {g2_init_entry_5bf9f6, 1}, /* ROM 0x6d1e24 */
    {board_init_5cdd14, 0}, /* ROM 0x6d1e2c */
    {audio_file_redirect_init_474d9c, 25}, /* ROM 0x6d1e34 */
    {kvdbAlsScaleDefaultInitialize, 75}, /* ROM 0x6d1e3c */
    {kvdbRingDefaultInitialize, 75}, /* ROM 0x6d1e44 */
    {kvdbSettingDefaultInitialize, 75}, /* ROM 0x6d1e4c */
    {kvdbTemperatureUnitDefaultInitialize, 75}, /* ROM 0x6d1e54 */
#if !G2_FW_AT_LEAST(2, 3, 0, 24)
    {kvdbTerminalModeDefaultInitialize, 75}, /* ROM 0x6d1e5c */
#endif
    {kvdbTimeDefaultInitialize, 75}, /* ROM 0x6d1e64 */
    {kvdbTimeFormatDefaultInitialize, 75}, /* ROM 0x6d1e6c */
    {kvdbUniversalSettingDefaultInitialize, 75}, /* ROM 0x6d1e74 */
    {nvdbAdvMagicDefaultCrcInitialize, 75}, /* ROM 0x6d1e7c */
    {nvdbBuzzerDefaultCrcInitialize, 75}, /* ROM 0x6d1e84 */
    {nvdbMacDefaultInitialize, 75}, /* ROM 0x6d1e8c */
    {productModeDefaultCrcInitialize, 75}, /* ROM 0x6d1e94 */
    {nvdbSensorCaldataDefaultInitialize, 75}, /* ROM 0x6d1e9c */
    {nvdbSensorCaldataAgDefaultInitialize, 75}, /* ROM 0x6d1ea4 */
    {nvdbSysDtDefaultInitialize, 75}, /* ROM 0x6d1eac */
    {audio_file_tlsf_pool_init_5eda64, 26}, /* ROM 0x6d1eb4 */
    {g2_init_entry_50af86, 100}, /* ROM 0x6d1ebc */
};
_Static_assert(sizeof g2_init_table_start_6d1e0c == 8u * INIT_TABLE_COUNT, "init table size");

/* ROM 0x6d1ec4: end bound of the collected table. */
__asm__(".globl g2_init_table_end_6d1ec4\n"
        ".set g2_init_table_end_6d1ec4, g2_init_table_start_6d1e0c + " INIT_TABLE_BYTES "\n"
        ".type g2_init_table_end_6d1ec4, %object\n"
        ".size g2_init_table_end_6d1ec4, 0\n");

/* RAM 0x20066a30: sorted working copy (at most 256 records, 0x800 B). */
g2_init_entry_t g2_init_table_sorted_20066a30[256];
