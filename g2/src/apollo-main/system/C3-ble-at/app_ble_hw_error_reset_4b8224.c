/* APP_BleHwErrorReset, stock
 * D:\01_workspace\s200_ap510b_iar_git\platform\ble\app_ble.c (module "ble.comm").
 * Stock range 0x4b8224..0x4b82d3 (literal pool entries 0x4b8488, 0x4b87c0..0x4b87db).
 *
 * Posts EVEN_HW_ERROR_IND_EVT (0xa6) to the BLE comm WSF handler, whose id is
 * the byte at +0x56 of the comm state (RAM 0x200727f0). Called from the
 * "AT+BLE" CLI command (system/x-02-cli-commands/prvCommand_ble_at.c). */
#include <stdint.h>
#include "g2_fw_version.h"

#define EVEN_HW_ERROR_IND_EVT 0xa6u

/* Cordio wsfMsgHdr_t. */
typedef struct {
    uint16_t param;  /* +0 */
    uint8_t event;   /* +2 */
    uint8_t status;  /* +3 */
} wsf_msg_hdr_t;

extern uint8_t audio_ble_comm_state[0x57];   /* RAM 0x200727f0, +0x56 WSF handler id */

extern void *WsfMsgAlloc(uint16_t len);       /* 0x4bf99e */
extern void WsfMsgSend(uint8_t handler_id, void *msg); /* 0x4bf9ba */
extern uint32_t audio_log_flags(void);        /* 0x43d0ce */
extern void elog_output(uint8_t level, const char *tag, const char *file, const char *func, const long line, const char *format, ...); /* 0x43d574 */
extern uint32_t compressed_log_output(uint32_t code, const char *fmt, const char *text,
                                      ...);   /* 0x43ce9e */

static const char module_tag[] = "ble.comm"; /* ROM 0x789ff8 */
static const char source_file[] =
    G2_STOCK_ROOT "\\platform\\ble\\app_ble.c"; /* ROM 0x711d94 */
static const char function_name[] = "APP_BleHwErrorReset"; /* ROM 0x77d948 */
static const char sent_msg[] = "APP_BleHwErrorReset: EVEN_HW_ERROR_IND_EVT sent"; /* ROM 0x731094 */
static const char sent_short[] =
    "[ble.comm]APP_BleHwErrorReset: EVEN_HW_ERROR_IND_EVT sent"; /* ROM 0x711e84 */
static const char alloc_msg[] = "APP_BleHwErrorReset: Failed to allocate message"; /* ROM 0x7310c4 */
static const char alloc_short[] =
    "[ble.comm]APP_BleHwErrorReset: Failed to allocate message"; /* ROM 0x711ec0 */

#if G2_FW_AT_LEAST(2, 2, 10, 10)
/* 2.2.10.10 app_ble.c radio recovery bookkeeping (added 0x4cb868..0x4cb922). A manual request
 * (APP_BleHwErrorReset) stamps in_flight + tick and carries the generation in the 0xa6 param; the
 * 0xa6 handler claims that generation, and the DM hardware-error reset marks a reset executed, so a
 * manual request queued before an executed reset is dropped. */
extern void vPortEnterCritical(void);          /* 0x443ce0 */
extern void vPortExitCritical(void);           /* 0x443cf8 */
extern uint32_t osKernelGetTickCount(void);    /* 0x442880 */
volatile uint8_t app_ble_recov_in_flight;      /* 2.2.10.10 RAM 0x20077368 */
volatile uint8_t app_ble_recov_executed;       /* 2.2.10.10 RAM 0x20077369 */
volatile uint16_t app_ble_recov_gen;           /* 2.2.10.10 RAM 0x200772cc */
volatile uint32_t app_ble_recov_tick;          /* 2.2.10.10 RAM 0x20076548 */

static const char merge_msg[] = "APP_BleHwErrorReset: recovery in flight, merge request";
static const char merge_short[] = "[ble.comm]APP_BleHwErrorReset: recovery in flight, merge request";

/* 2.2.10.10 0x4cb868: a reset was executed less than 8 s ago. */
uint8_t app_ble_recov_recent_4cb868(void)
{
    uint8_t recent = 0u;
    vPortEnterCritical();
    if (app_ble_recov_executed != 0u && osKernelGetTickCount() - app_ble_recov_tick < 8000u)
        recent = 1u;
    vPortExitCritical();
    return recent;
}

/* 2.2.10.10 0x4cb89a: stack reset complete. */
void app_ble_recov_executed_clear_4cb89a(void)
{
    app_ble_recov_executed = 0u;
}

/* 2.2.10.10 0x4cb8a8: a reset is being executed now (DM hardware-error path). */
void app_ble_recov_mark_4cb8a8(void)
{
    vPortEnterCritical();
    app_ble_recov_gen = (uint16_t)(app_ble_recov_gen + 1u);
    app_ble_recov_in_flight = 1u;
    app_ble_recov_executed = 1u;
    app_ble_recov_tick = osKernelGetTickCount();
    vPortExitCritical();
}

/* 2.2.10.10 0x4cb8e0: claim the reset for a manual request of generation gen; 0 when a reset was
 * executed since the request. */
uint8_t app_ble_recov_claim_4cb8e0(uint16_t gen)
{
    uint8_t claimed = 0u;
    vPortEnterCritical();
    if (gen == app_ble_recov_gen) {
        app_ble_recov_gen = (uint16_t)(app_ble_recov_gen + 1u);
        app_ble_recov_in_flight = 1u;
        app_ble_recov_executed = 1u;
        app_ble_recov_tick = osKernelGetTickCount();
        claimed = 1u;
    }
    vPortExitCritical();
    return claimed;
}
#endif

/* Stock 0x004B8224 (APP_BleHwErrorReset; 2.2.7.14 0x4bc40c, log lines only; 2.2.9.22 0x4c9658, lines 0x663/0x667) */
void app_ble_hw_error_reset_4b8224(void)
{
#if G2_FW_AT_LEAST(2, 2, 10, 10)
    /* 2.2.10.10 0x4cb93c: merge into a recovery still in flight (< 8 s), else stamp it and send the
     * generation as the 0xa6 param. */
    vPortEnterCritical();
    if (app_ble_recov_in_flight != 0u && osKernelGetTickCount() - app_ble_recov_tick < 8000u) {
        vPortExitCritical();
        if ((audio_log_flags() & 2u) != 0u)
            elog_output(2u, module_tag, source_file, function_name, G2_FW_SINCE(2, 3, 0, 24, 1874u, 1835u), merge_msg);
        if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
            (void)compressed_log_output(0x08000000u, merge_short, merge_short);
        return;
    }
    uint16_t gen = app_ble_recov_gen;
    app_ble_recov_in_flight = 1u;
    app_ble_recov_tick = osKernelGetTickCount();
    vPortExitCritical();
#endif
    wsf_msg_hdr_t *msg = (wsf_msg_hdr_t *)WsfMsgAlloc(12u);

    if (msg != 0) {
        msg->event = EVEN_HW_ERROR_IND_EVT;
#if G2_FW_AT_LEAST(2, 2, 10, 10)
        msg->param = gen;
#else
        msg->param = 0u;
#endif
        msg->status = 0u;
        WsfMsgSend(audio_ble_comm_state[0x56u], msg);
        if ((audio_log_flags() & 2u) != 0u)
            elog_output(3u, module_tag, source_file, function_name, G2_FW_SINCE(2, 3, 0, 24, 0x760u, G2_FW_SINCE(2, 2, 10, 10, 1849u, G2_FW_SINCE(2, 2, 9, 22, 0x663u, G2_FW_SINCE(2, 2, 7, 14, 0x454u, 0x3aeu)))), sent_msg);
        if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
            (void)compressed_log_output(0x0c000000u, sent_short, sent_short);
    } else {
#if G2_FW_AT_LEAST(2, 2, 10, 10)
        vPortEnterCritical();
        if (app_ble_recov_gen == gen) app_ble_recov_in_flight = 0u;
        vPortExitCritical();
#endif
        if ((audio_log_flags() & 2u) != 0u)
            elog_output(1u, module_tag, source_file, function_name, G2_FW_SINCE(2, 3, 0, 24, 0x76fu, G2_FW_SINCE(2, 2, 10, 10, 1864u, G2_FW_SINCE(2, 2, 9, 22, 0x667u, G2_FW_SINCE(2, 2, 7, 14, 0x458u, 0x3b2u)))), alloc_msg);
        if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
            (void)compressed_log_output(0x04000000u, alloc_short, alloc_short);
    }
}
