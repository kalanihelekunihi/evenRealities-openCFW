/* Native svc_universal_setting_init 0x466660: producer of RAM 0x200736d4. */
#include <stdint.h>
#include "g2_fw_version.h"
#include "g2_kvdb.h"
/* 2.2.9.22: the body moved to 0x486c80 (listed as removed in functions.tsv, normalised similarity 0.95);
 * only the four log lines move down by one. */
#define L(line) G2_FW_SINCE(2, 2, 9, 22, (line) + 1u, (line))
/* Stock 2.3.2.14 svc_universal_setting_init 0x489032: 48-byte record (G2_US_HI), lines 356 361 368 375 383 with a
 * new shortcut line after the units line. */
#define L232(l232, line) G2_FW_SINCE(2, 3, 2, 14, l232, L(line))
extern uint8_t audio_uart_hand_record[0x30u]; /* RAM 0x200736d4 */
extern uint8_t audio_uart_hand_snapshot_context[]; /* RAM struct base 0x200036fc */
extern void audio_uart_buffer_zero(void *,uint32_t,uint32_t);
extern void *audio_queue_copy_bytes(void *,const void *,uint32_t);
extern void audio_uart_ring_unpair_publish_hand_4661a6(void);
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t,const char *,const char *,const char *,uint32_t,const char *,...);
extern uint32_t compressed_log_output(uint32_t,const char *,const char *,...);
static const char module[]="srv_universal_setting";
static const char path[]=G2_STOCK_ROOT "\\platform\\service\\service_universal_setting\\service_universal_setting.c";
static const char function[]="svc_universal_setting_init";
#define LOG(line,mask,plain,compact,...) do { \
 if(audio_log_flags()&2u)audio_log_extended(3u,module,path,function,line,plain,##__VA_ARGS__); \
 if((audio_log_flags()&1u)||(audio_log_flags()&4u)) \
  (void)compressed_log_output(mask,compact,compact,##__VA_ARGS__); \
} while(0)
uint32_t audio_uart_hand_initialize_466660(void) {
    uint8_t *record=audio_uart_hand_record;
    const uint8_t *snapshot=audio_uart_hand_snapshot_context;
    audio_uart_buffer_zero(record,G2_US_HI(0x2cu),0u);
    (void)audio_queue_copy_bytes(record,
         *(const uint8_t *const *)(const void *)(snapshot+0x14u),G2_US_HI(0x14u));
    (void)audio_queue_copy_bytes(record+G2_US_HI(0x14u),
         *(const uint8_t *const *)(const void *)(snapshot+0x0cu),0x0cu);
    (void)audio_queue_copy_bytes(record+G2_US_HI(0x20u),
         *(const uint8_t *const *)(const void *)(snapshot+0x10u),0x0cu);
    LOG(L232(356u,0x143u),0x0c000000u,"***default universal_setting***",
        "[srv_universal_setting]***default universal_setting***");
#if G2_FW_AT_LEAST(2, 3, 2, 14)
    LOG(361u,0x0d000000u,
        "shortcut: glasses_target=%u, glasses_application=%u, ring_application=%u, ring_display_off_enable=%u",
        "[srv_universal_setting]shortcut: glasses_target=%u, glasses_application=%u, ring_application=%u, ring_display_off_enable=%u",
        record[0x12u],record[0x13u],record[0x14u],record[0x15u]);
#endif
    LOG(L232(368u,0x14au),0x0d800000u,
        "metric_unit=%d, date_format=%d, distance_unit=%d, time_format=%d, temp_unit=%d, dominant_hand=%d",
        "[srv_universal_setting]metric_unit=%d, date_format=%d, distance_unit=%d, time_format=%d, temp_unit=%d, dominant_hand=%d",
        record[1],record[2],record[3],
        *(const uint32_t *)(const void *)(record+G2_US_HI(0x18u)),
        *(const uint32_t *)(const void *)(record+G2_US_HI(0x24u)),record[0x0bu]);
    LOG(L232(375u,0x151u),0x0d800000u,
        "ring_mac=%02X:%02X:%02X:%02X:%02X:%02X",
        "[srv_universal_setting]ring_mac=%02X:%02X:%02X:%02X:%02X:%02X",
        record[0x11u],record[0x10u],record[0x0fu],record[0x0eu],record[0x0du],record[0x0cu]);
    LOG(L232(383u,0x159u),0x0c000000u,"****************",
        "[srv_universal_setting]****************");
    audio_uart_ring_unpair_publish_hand_4661a6();
    return 0u;
}
