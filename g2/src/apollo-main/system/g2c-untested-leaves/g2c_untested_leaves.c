/* Small leaf functions that had no name and no C (candq/untested_noc.txt, 2026-11-28).
 * Each body follows the stock disassembly at the address in its name; the RAM cells
 * are the literal-pool values read from stock.app.bin (pool address in each comment). */
#include <stdint.h>
#include "g2_fw_version.h"
/* Cordio appConnCb_t row size: 0x30, 0x44 from 2.2.7.14 (array 0x200717b0 -> 0x20071680;
 * 20 bytes appended, the 0x00..0x2f fields keep their offsets). */
#ifndef APP_CONN_CB_STRIDE
#define APP_CONN_CB_STRIDE G2_FW_SINCE(2, 2, 7, 14, 0x44u, 0x30u)
#endif

extern volatile uint8_t g2_log_output_flags;               /* RAM 0x20004543 (pool 0x43d13c) */
extern volatile uint8_t audio_log_policy_byte;             /* RAM 0x20004544 (pool 0x43d140) */
extern volatile uint8_t compress_log_export_active_flag;   /* RAM 0x20074fa1 (pool 0x44aa0c) */
extern volatile uint8_t g2_uart_product_mode_state[];      /* RAM 0x200038f0 (pool 0x4abea0) */
extern uint8_t audio_charger_state[];                      /* RAM 0x20073b30 (pool 0x4ad908) */
extern uint8_t audio_ble_dm_handler_state[];               /* RAM 0x20073b78 (pool 0x4d2ae8) */
extern uint8_t audio_ble_hci_stack_state_20073870[];       /* RAM 0x20073870 (pool 0x536810) */
extern uint8_t audio_uart_display_lv_state[];              /* RAM 0x2006f548 (pool 0x44d320) */
extern volatile uint8_t audio_uart_device_role_cell;       /* RAM 0x20075024 (pool 0x45b0f4) */

extern const char *elog_port_current_task_name(void);      /* 0x44aae0 */
extern void lv_obj_set_x(void *obj, int32_t x);            /* 0x43f0e0 */
extern void lv_obj_set_y(void *obj, int32_t y);            /* 0x43f142 */
extern void g2_norflash_delay_us_491102(uint32_t us);      /* 0x491102 */

uint8_t g2_log_output_flags_get_43d0ce(void) { return g2_log_output_flags; }
uint8_t audio_log_policy_get_43d0da(void) { return audio_log_policy_byte; }
uint8_t compress_log_export_active(void) { return compress_log_export_active_flag; }
uint8_t productModeGet(void) { return g2_uart_product_mode_state[1]; }

uint32_t CHG_GetSoc(void)
{
    uint32_t v;
    __builtin_memcpy(&v, audio_charger_state + 16, 4);     /* ldr r0,[r0,#16] */
    return v;
}

int8_t CHG_GetIsCharging(void) { return (int8_t)audio_charger_state[20]; } /* ldrsb */
uint8_t DmLlPrivEnabled(void) { return audio_ble_dm_handler_state[22]; }

/* Returns the address of the NemaGFX cell at RAM 0x200709ec (pool 0x522e94). */
void *nema_context_ptr_get(void) { return (void *)0x200709ecu; }

void HciSecRegister(uint32_t v)
{
    __builtin_memcpy(audio_ble_hci_stack_state_20073870 + 12, &v, 4);
}

void HciAclRegister(uint32_t a, uint32_t b)
{
    __builtin_memcpy(audio_ble_hci_stack_state_20073870 + 16, &a, 4);
    __builtin_memcpy(audio_ble_hci_stack_state_20073870 + 20, &b, 4);
}

/* Push item onto a singly linked list whose head is *head: item->next = *head; *head = item. */
void FreeBlock(void **head, void **item)
{
    *item = *head;
    *head = (void *)item;
}

const char *elog_port_get_p_info(void) { return elog_port_current_task_name(); }
const char *elog_port_get_t_info(void) { return elog_port_current_task_name(); }

/* lv_log print callback slot at lv state +0x16c. */
void lv_log_register_print_cb(void *cb)
{
    __builtin_memcpy(audio_uart_display_lv_state + 0x16c, &cb, 4);
}

uint8_t audio_device_role_get_45a570(void) { return audio_uart_device_role_cell; }

void page_manager_anim_set_x_cb(void *obj, int32_t x) { lv_obj_set_x(obj, x); }
void page_manager_anim_set_y_cb(void *obj, int32_t y) { lv_obj_set_y(obj, y); }

/* Identity (stock: cmp r0,#0; bne; movs r0,#0; bx lr). */
uint32_t cordio_identity_47aec0(uint32_t v) { return v; }

/* Bounded byte store: buf[idx] = c when idx < maxlen. */
void bounded_putc_483028(char c, char *buf, uint32_t idx, uint32_t maxlen)
{
    if (idx < maxlen)
        buf[idx] = c;
}

void nanopb_delay_us_55d63c(uint32_t us) { g2_norflash_delay_us_491102(us); }

/* ---- batch 2 ---- */
extern void WsfBufFree(void *pBuf);                                   /* 0x5304d4 */
extern void *WsfMsgAlloc(uint16_t len);                               /* 0x4bf99e */
extern void WsfQueueEnq(void *pQueue, void *pElem);                   /* 0x538c24 */
extern uint8_t dmInitPhyToIdx(uint8_t set, uint8_t phy);              /* 0x4d2b4c */
extern void audio_uart_efs_service_init_458c48(void);                 /* 0x458c48 */
extern void loggerSetting_cancel_ble_transmit(void);                  /* 0x458e48 */
extern void lv_obj_set_style_opa(void *obj, uint8_t v, uint32_t sel); /* 0x441488 */
extern void audio_uart_page_45fb7c(void *slot);                       /* 0x45fb7c */
extern void display_buffer_lock_init(void);                           /* 0x4738a8 */
extern void lv_disp_drv_setup(void);                                  /* 0x473782 */
extern void evenOtaProcMsg(const uint8_t *msg);                       /* 0x4bdc0c */
extern void eusProcMsg(void *pMsg);                                   /* 0x4bded6 */
extern void essProcMsg(void *pMsg);                                   /* 0x4be24e */
extern void efsProcMsg(void *pMsg);                                   /* 0x4be420 */
extern void nusProcMsg(void *pMsg);                                   /* 0x4be76c */
extern void ring_buffer_queue_arr(void *ring, const uint8_t *data, uint32_t len); /* 0x5981c4 */
extern uint8_t g2_gatt_svc_changed_cell[];                            /* RAM 0x20074f38 (pool 0x4b5ad8) */
extern uint32_t audio_settings_display_brightness_cell;               /* RAM 0x2000064c (pool 0x46cab4) */
extern uint32_t audio_settings_display_profile_cell;                  /* RAM 0x20000648 (pool 0x46cab8) */
extern void (*g2_uart_sync_callback_cell)(void);                      /* RAM 0x20074618 (pool 0x584e6c) */
extern uint8_t g2_audio_uart_ring_bytes[];                            /* RAM 0x20073ed4 (pool 0x58fcac) */

void WsfMsgFree(void *pMsg) { WsfBufFree((uint8_t *)pMsg - 8); }
void *WsfMsgDataAlloc(uint16_t len, uint8_t tailLen) { return WsfMsgAlloc((uint16_t)(len + tailLen)); }

void WsfMsgEnq(void *pQueue, uint8_t handlerId, void *pMsg)
{
    uint8_t *hdr = (uint8_t *)pMsg - 8;
    hdr[4] = handlerId;
    WsfQueueEnq(pQueue, hdr);
}

void *WsfMsgPeek(void **pQueue, uint8_t *pHandlerId)
{
    uint8_t *elem = (uint8_t *)*pQueue;
    if (elem == 0)
        return 0;
    *pHandlerId = elem[4];
    return elem + 8;
}

uint8_t DmInitPhyToIdx(uint8_t phy) { return dmInitPhyToIdx(2u, phy); }

void GattSetSvcChangedIdx(uint8_t idx)
{
    g2_gatt_svc_changed_cell[0] = 1u;
    g2_gatt_svc_changed_cell[1] = idx;
}

/* Flash lookup tables 0x784c40 / 0x784c50 / 0x784c60 (pools 0x539d78 / 0x539d7c / 0x539d84). */
uint8_t am_hal_syspll_muxsel_to_mux(uint32_t sel) { return ((const uint8_t *)0x784c40u)[(uint8_t)sel]; }
uint8_t am_hal_syspll_muxsel_to_muxctl(uint32_t sel) { return ((const uint8_t *)0x784c50u)[(uint8_t)sel]; }
uint8_t am_hal_syspll_muxsel_to_clkmuxrstclk(uint32_t sel) { return ((const uint8_t *)0x784c60u)[(uint8_t)sel]; }

void efs_service_init_and_cancel_44227e(void)
{
    audio_uart_efs_service_init_458c48();
    loggerSetting_cancel_ble_transmit();
}

typedef void (*g2c_sync_fn_u32_t)(uint32_t);
void sync_invoke_optional_45ade8(uint32_t unused, g2c_sync_fn_u32_t fn, uint32_t arg)
{
    (void)unused;
    if (fn != 0)
        fn(arg);
}

void page_manager_anim_set_opa_cb(void *obj, int32_t v) { lv_obj_set_style_opa(obj, (uint8_t)v, 0u); }

void page_manager_slot_clear_on_delete(void *slot)
{
    if (slot != 0)
        audio_uart_page_45fb7c(slot);
}

uint32_t display_settings_cells_set_46c9d0(uint32_t brightness, uint32_t profile)
{
    audio_settings_display_brightness_cell = brightness;
    audio_settings_display_profile_cell = profile;
    return 0u;
}

uint32_t sram_top_addr_46ca6e(void) { return 0x20080000u; }   /* pool 0x46cac4 */
uint32_t return_zero_5a0018(void) { return 0u; }

/* TIMER INTEN register 0x40008060 (pool 0x471edc). */
uint32_t am_hal_timer_interrupt_enable(uint32_t mask)
{
    *(volatile uint32_t *)0x40008060u |= mask;
    return 0u;
}

void lv_port_disp_init(void)
{
    display_buffer_lock_init();
    lv_disp_drv_setup();
}

uint8_t cordio_rec_byte6_or_ff_47aec8(const uint8_t *p) { return p != 0 ? p[6] : 0xffu; }

typedef void (*g2c_uart_rx_cb_t)(void);
void uart_sync_set_rx_callback(g2c_uart_rx_cb_t cb)
{
    if (cb != 0)
        g2_uart_sync_callback_cell = cb;
}

int lc3_hr(int sr) { return sr >= 5 ? 1 : 0; }

void APP_EvenOtaProcMsg(void *unused, void *pMsg) { (void)unused; if (pMsg != 0) evenOtaProcMsg(pMsg); }
void APP_BleEusProcMsg(void *unused, void *pMsg) { (void)unused; if (pMsg != 0) eusProcMsg(pMsg); }
void APP_BleEssProcMsg(void *unused, void *pMsg) { (void)unused; if (pMsg != 0) essProcMsg(pMsg); }
void APP_BleEfsProcMsg(void *unused, void *pMsg) { (void)unused; if (pMsg != 0) efsProcMsg(pMsg); }
void APP_BleNusProcMsg(void *unused, void *pMsg) { (void)unused; if (pMsg != 0) nusProcMsg(pMsg); }

void codec_uart_rx_enqueue(const uint8_t *data, uint32_t len) { ring_buffer_queue_arr(g2_audio_uart_ring_bytes, data, len); }

/* ---- batch 3 ---- */
extern void __aeabi_memset(void *p, uint32_t n, uint32_t c);          /* 0x43c0e4 */
extern uint32_t osMutexRelease(void *m);                               /* 0x44981c */
extern uint32_t osMutexAcquire(void *m, uint32_t timeout);             /* 0x4497b6 */
extern uint32_t osEventFlagsSet(uint32_t ef, uint32_t flags);          /* 0x4495e4 */
extern uint32_t osThreadTerminate(void *t);                            /* 0x4491fe */
extern void SVC_KvdbWriteTerminalMode(void *p);                        /* 0x4b04c4 */
extern void *WsfBufAlloc(uint16_t len);                                /* 0x530446 */
extern void *WsfQueueDeq(void *pQueue);                                /* 0x538c4a */
extern uint32_t SVC_FlashDBBlobWrite(uint32_t db, const char *key, const void *data, uint16_t len); /* 0x5411f2 */
extern void audio_time_snapshot(void *t);                              /* 0x47ef10 */
extern uint32_t service_time_calendar_to_epoch(const uint32_t *tm);    /* 0x44a108 */
extern void HciEvtRegister(void *cb);                                  /* 0x5367e4 */
extern void dmHciEvtCback(uint8_t *pEvent);                                /* 0x4d299d (pool 0x4d2af8) */
extern void *pvTimerGetTimerID(void *t);                               /* 0x47eb26 */
extern uint32_t elog_async_ext_output(const uint8_t *buf, uint32_t len, uint8_t level, uint8_t flag); /* 0x448d4e */
extern int32_t xTaskGetSchedulerState(void);                           /* 0x4558a4 */
extern void *xTaskGetCurrentTaskHandle(void);                          /* 0x45589c */
extern const char *pcTaskGetName(void *t);                             /* 0x454f16 */
extern void semantic_OtaResetExportState(void);                        /* 0x4486bc */
extern void *g2_elog_mutex;                                            /* RAM 0x20074578 (pool 0x44aafc) */
extern uint32_t g2_audio_log_event_handle;                             /* RAM 0x20074570 (pools 0x448fd8, 0x44ab04) */
extern uint8_t audio_settings_config_live[];                           /* RAM 0x20072da8 (pool 0x46c6a8) */
extern uint8_t audio_ble_atts_connection_rows[];                       /* RAM 0x200717b0 (pool 0x4bb3ac) */
extern uint8_t audio_ble_dm_adv_control[];                             /* RAM 0x20073394 (pool 0x4bac7c) */
extern uint8_t audio_ble_ota_handler_state[4];                         /* RAM 0x200748b4 (pool 0x4bde14) */
extern uint8_t g2_audio_dispatch_state[];                              /* RAM 0x20003f98 (pool 0x53cea4) */

void zero24_45a558(void *p) { __aeabi_memset(p, 24u, 0u); }
void zero24_4916b8(void *p) { __aeabi_memset(p, 24u, 0u); }

/* Timer task TCB 0x20071ea0, stack 0x2003fa98 (pools 0x4d3620 / 0x4d3624), 4096 words. */
void vApplicationGetTimerTaskMemory(void **ppTCB, void **ppStack, uint32_t *pSize)
{
    *ppTCB = (void *)0x20071ea0u;
    *ppStack = (void *)0x2003fa98u;
    *pSize = 0x1000u;
}

void *rec_payload_or_null_585c94(const uint8_t *rec)
{
    uint32_t p;
    if (rec[25] != 0u)
        return 0;
    __builtin_memcpy(&p, rec + 8, 4);
    return (void *)(p + 4u);
}

uint32_t terminal_ui_selection_flag_is_set(const uint8_t *ui) { return ui[0x278] == 1u ? 1u : 0u; }
uint32_t terminal_ui_selection_flag_is_clear(const uint8_t *ui) { return ui[0x278] == 1u ? 0u : 1u; }

void *AllocBlock(void **head)
{
    void **blk = 0;
    if (*head != 0) {
        blk = (void **)*head;
        *head = *blk;
    }
    return blk;
}

void elog_port_mutex_unlock(void)
{
    if (g2_elog_mutex != 0)
        osMutexRelease(g2_elog_mutex);
}

void elog_port_mutex_lock(void)
{
    if (g2_elog_mutex != 0)
        osMutexAcquire(g2_elog_mutex, 1000u);
}

uint32_t settings_set_terminal_mode(uint8_t mode)
{
    audio_settings_config_live[29] = mode;
    SVC_KvdbWriteTerminalMode(audio_settings_config_live + 28);
    return 0u;
}

uint32_t AppDbGetHdl(uint8_t connId)
{
    uint32_t v;
    __builtin_memcpy(&v, audio_ble_atts_connection_rows + (uint32_t)connId * APP_CONN_CB_STRIDE - APP_CONN_CB_STRIDE, 4);
    return v;
}

void *WsfMsgAlloc(uint16_t len)
{
    uint8_t *p = (uint8_t *)WsfBufAlloc((uint16_t)(len + 8u));
    return p != 0 ? p + 8 : 0;
}

uint32_t SVC_KvdbBlobWrite(const char *key, const void *data, uint32_t len)
{
    return SVC_FlashDBBlobWrite(0u, key, data, (uint16_t)len);
}

void compress_log_flush_event_set(void)
{
    if (g2_audio_log_event_handle != 0u)
        osEventFlagsSet(g2_audio_log_event_handle, 2u);
}

uint32_t service_time_rtc_refresh(void)
{
    uint32_t t[10];
    audio_time_snapshot(t);
    return service_time_calendar_to_epoch(t);
}

void *WsfMsgDeq(void *pQueue, uint8_t *pHandlerId)
{
    uint8_t *elem = (uint8_t *)WsfQueueDeq(pQueue);
    if (elem == 0)
        return 0;
    *pHandlerId = elem[4];
    return elem + 8;
}

uint8_t *BdaClr(uint8_t *pDst)
{
    __aeabi_memset(pDst, 6u, 0u);
    return pDst + 6;
}

/* SCB->CPACR 0xe000ed88 (pool 0x44b568): CP10/CP11 full access. */
void am_hal_sysctrl_fpu_enable(void)
{
    *(volatile uint32_t *)0xe000ed88u |= 0x00f00000u;
    __asm volatile("dsb sy\n\tisb sy" ::: "memory");
}

uint8_t dm_adv_byte29_get_4bac4e(uint8_t idx)
{
    return idx < 2u ? audio_ble_dm_adv_control[idx + 29u] : 0u;
}

void DmHandlerInit(uint8_t handlerId)
{
    audio_ble_dm_handler_state[12] = handlerId;
    audio_ble_dm_handler_state[22] = 0u;
    audio_ble_dm_handler_state[16] = 0u;
    HciEvtRegister((void *)dmHciEvtCback);
}

typedef struct { void (*fn)(void *); void *arg; } g2_os_timer_cb_t;
void TimerCallback(void *xTimer)
{
    g2_os_timer_cb_t *cb = (g2_os_timer_cb_t *)((uint32_t)pvTimerGetTimerID(xTimer) & ~1u);
    if (cb != 0)
        cb->fn(cb->arg);
}

void elog_port_ext_output(uint32_t a, uint32_t b, uint32_t level)
{
    (void)elog_async_ext_output((const uint8_t *)(uintptr_t)a, b, 0u, (uint8_t)level);
    osEventFlagsSet(g2_audio_log_event_handle, 1u);
}

/* "unknown" at 0x78d514 (pool 0x44ab10) before the scheduler starts. */
const char *elog_port_current_task_name(void)
{
    if (xTaskGetSchedulerState() == 1)
        return (const char *)0x78d514u;
    return pcTaskGetName(xTaskGetCurrentTaskHandle());
}

void APP_EvenOtaHandlerInit(uint8_t handlerId)
{
    audio_ble_ota_handler_state[1] = handlerId;
    audio_ble_ota_handler_state[0] = 0u;
    audio_ble_ota_handler_state[2] = 0u;
    audio_ble_ota_handler_state[3] = 0u;
    semantic_OtaResetExportState();
}

uint8_t bcd_to_dec(uint8_t bcd) { return (uint8_t)((bcd >> 4) * 10u + (bcd & 0x0fu)); }

void aud_thread_terminate(void)
{
    void *t;
    __builtin_memcpy(&t, g2_audio_dispatch_state + 8, 4);
    if (t != 0) {
        osThreadTerminate(t);
        __builtin_memset(g2_audio_dispatch_state + 8, 0, 4);
    }
}

/* ---- batch 4 ---- */
extern uint32_t appSlaveAdvMode(void);                                 /* 0x4b2bde */
extern void appAdvStop(uint8_t numSets, uint8_t *pAdvHandles);         /* 0x4b43fc */
extern uint32_t AUD_SendMessage(const void *msg);                      /* 0x53c638 */
extern uint32_t input_msg_send_record(const void *msg);                /* 0x51301c */
extern void _RPC_SystemOtaStatusSync(uint32_t v);                      /* 0x444e90 */
extern uint32_t osSemaphoreRelease(void *s);                           /* 0x4499b8 */
extern uint32_t osSemaphoreAcquire(void *s, uint32_t timeout);         /* 0x44994e */
extern void TF_Tick(void *tf);                                         /* 0x492288 */
extern void audio_ble_central_emit_ring_link_event_4a153c(uint32_t ev); /* 0x4a153c */
extern void fw_evt_loop_remove_delayed(void (*fn)(void));              /* 0x476ace */
extern void APP_MasterConnectEvent(void);                              /* 0x4a1b60 */
extern uint8_t audio_ble_ota_export_state[];                           /* RAM 0x20072730 (pool 0x448878) */
extern void *g2_uart_sync_semaphore;                                   /* RAM 0x200749d4 (pool 0x45dd38) */
extern void *g2_uart_thread_event;                                     /* RAM 0x20074b10 (pool 0x45df14) */
extern void *g2_uart_tinyframe;                                        /* RAM 0x200749c4 (pool 0x45dd64) */
extern volatile uint8_t audio_ble_master_connect_state;                /* RAM 0x20074f87 (pool 0x4a2364) */

void AppAdvStop(void)
{
    if (appSlaveAdvMode() != 0u) {
        uint8_t handle = 0u;
        appAdvStop(1u, &handle);
    }
}

uint32_t validate_otp_offset(uint32_t off)
{
    if ((off & 3u) != 0u)
        return 6u;
    if (off >= 0x3fdu)
        return 5u;
    return 0u;
}

void aud_send_cmd6_53c2a4(void)
{
    uint32_t msg[3] = { 6u, 0u, 0u };
    AUD_SendMessage(msg);
}

/* Event length table at flash 0x6d1904 (pool 0x4d2afc), indexed by event code - 32. */
uint16_t DmSizeOfEvt(const uint8_t *pDmEvt)
{
    if ((uint32_t)(pDmEvt[2] - 32u) < 92u)
        return ((const uint16_t *)0x6d1904u)[pDmEvt[2] - 32u];
    return 4u;
}

void input_msg_send_id4(uint32_t value)
{
    uint32_t msg[3] = { 4u, 0u, value };
    input_msg_send_record(msg);
}

uint32_t semantic_terminal_state_allows_runtime_event(uint8_t s)
{
    return (s == 0u || s == 2u || s == 7u || s == 11u || s == 12u) ? 1u : 0u;
}

void semantic_OtaCancelExport(void)
{
    uint32_t magic = 0x2034bc10u;                                     /* pool 0x44887c */
    __aeabi_memset(audio_ble_ota_export_state, 96u, 0u);
    audio_ble_ota_export_state[0] = 0u;
    __builtin_memcpy(audio_ble_ota_export_state + 52, &magic, 4);
    _RPC_SystemOtaStatusSync(0u);
}

typedef struct { uint32_t w[8]; } g2_block_pool_t;
void *CreateBlock(g2_block_pool_t *mp)
{
    void *p = 0;
    if (mp->w[7] < mp->w[6]) {
        p = (void *)(mp->w[2] + mp->w[5] * mp->w[7]);
        mp->w[7]++;
    }
    return p;
}

void uart_sync_sem_release_notify_45d302(void)
{
    if (g2_uart_sync_semaphore != 0) {
        osSemaphoreRelease(g2_uart_sync_semaphore);
        osEventFlagsSet((uint32_t)g2_uart_thread_event, 4u);
    }
}

void uart_tf_tick_while_rx_sem(void)
{
    /* stock 0x45d4b8: tick while osSemaphoreAcquire(sem,0) returns osOK (beq 0x45d4d4) */
    while (osSemaphoreAcquire(g2_uart_sync_semaphore, 0u) == 0u)
        TF_Tick(g2_uart_tinyframe);
}

void central_cancel_connect_retry_work_004a17f4(void)
{
    if (audio_ble_master_connect_state == 1u)
        audio_ble_central_emit_ring_link_event_4a153c(6u);
    audio_ble_master_connect_state = 0u;
    fw_evt_loop_remove_delayed(APP_MasterConnectEvent);
}

uint8_t dec_to_bcd(uint8_t v) { return (uint8_t)(((v / 10u) << 4) | (v % 10u)); }

/* ---- batch 5 ---- */
extern uint32_t xStreamBufferSendFromISR(void *sb, const void *data, uint32_t len, uint32_t *pWoken); /* 0x57e05e */
extern uint32_t npmx_backend_register_write(void *backend, uint16_t reg, const uint8_t *data, uint32_t len); /* 0x55fc2c */
extern uint8_t AttsCsfWriteFeatures(uint8_t connId, uint16_t offset, uint16_t len, const uint8_t *pValue); /* 0x52d508 */
extern void AttsCsfGetFeatures(uint8_t connId, uint8_t *pFeat, uint8_t len); /* 0x52d7c4 */
extern void *__aeabi_memcpy(void *d, const void *s, uint32_t n);        /* 0x439be4 */
extern void SecLeEncryptCmd(const uint8_t *pKey, uint8_t *pText, void *pCb, uint8_t type); /* 0x5363ae */
extern uint32_t am_hal_gpio_state_write(uint32_t pin, uint32_t state); /* 0x480fd6 */
extern void OTA_FileSystemSetBootloaderFlag(int32_t v);                /* 0x478860 */
extern void elog_atomic_store_ptr(void *cell, void *v);                /* 0x448930 */
extern void *WsfTaskMsgQueue(uint8_t handlerId);                       /* 0x52b97c */
extern void WsfTaskSetReady(uint8_t handlerId, uint32_t event);        /* 0x52b95e */
extern void file_heap_free(void *p);                                   /* 0x474d16 */
extern uint32_t UX_GetSelfOTAStatus(void);                             /* 0x47d8b8 */
extern uint32_t UX_GetPeerOTAStatus(void);                             /* 0x47d8c2 */
extern void *g2_uart_thread_transport;                                 /* RAM 0x20074b14 (pool 0x541a88) */
extern volatile uint8_t g2_uart_service_nonce[4];                      /* RAM 0x20074928 (pool 0x4acafc) */
extern uint8_t g2_elog_dummy_node[];                                   /* RAM 0x202e4eb8 (pool 0x448fb4) */
extern void *g2_elog_queue_cells[2];                                   /* RAM 0x20074138 (pool 0x448fb8) */
extern uint8_t *audio_uart_hand_snapshot_context_ptr;                  /* RAM 0x200036fc (pool 0x44a40c) */

void uart_sync_receive_callback(const uint8_t *data, uint32_t len)
{
    uint32_t woken = 0u;
    xStreamBufferSendFromISR(g2_uart_thread_transport, data, len, &woken);
    osEventFlagsSet((uint32_t)g2_uart_thread_event, 1u);
}

/* Register offsets: flash u16 table 0x78b60c (pool 0x55ee88), indexed by dev->instance. */
typedef struct { void *backend; uint8_t instance; } g2_npmx_inst_t;
uint32_t npmx_instance_reg_write_low4_55ee54(const g2_npmx_inst_t *dev, uint32_t val)
{
    uint8_t b = (uint8_t)(val & 15u);
    return npmx_backend_register_write(dev->backend, ((const uint16_t *)0x78b60cu)[dev->instance], &b, 1u);
}

/* Profile tables 0x78f3c8 (role 1) / 0x78f3cc (pools 0x46c730 / 0x46c734). */
uint8_t settings_role_head_up_profile(uint32_t idx)
{
    if (idx >= 3u)
        idx = 2u;
    if (audio_device_role_get_45a570() == 1u)
        return ((const uint8_t *)0x78f3c8u)[idx];
    return ((const uint8_t *)0x78f3ccu)[idx];
}

int32_t box_detect_case_info_copy(uint8_t *dst)
{
    if (dst == 0)
        return -1;
    dst[0] = g2_uart_service_nonce[0];
    dst[1] = g2_uart_service_nonce[1];
    dst[2] = g2_uart_service_nonce[2];
    dst[3] = g2_uart_service_nonce[3];
    return 0;
}

uint8_t GattWriteCback(uint8_t connId, uint16_t handle, uint8_t operation, uint16_t offset,
                       uint16_t len, const uint8_t *pValue, void *pAttr)
{
    (void)operation; (void)pAttr;
    if (handle != 21u)
        return 0u;
    return AttsCsfWriteFeatures(connId, offset, len, pValue);
}

uint8_t GattReadCback(uint8_t connId, uint16_t handle, uint8_t operation, uint16_t offset, uint8_t **pAttr)
{
    (void)operation; (void)offset;
    if (handle == 21u) {
        uint8_t feat[4];
        AttsCsfGetFeatures(connId, feat, 1u);
        __aeabi_memcpy(pAttr[1], feat, 1u);
    }
    return 0u;
}

void secCmacGenSubkey1(uint8_t *pCb)
{
    uint8_t buf[16];
    uint8_t *pCcb;
    __builtin_memcpy(&pCcb, pCb + 48, 4);
    __aeabi_memset(buf, 16u, 0u);
    SecLeEncryptCmd(pCcb + 4, buf, pCb, pCcb[40]);
}

int32_t hal_gpio_output_set(uint32_t pin, uint8_t level)
{
    return am_hal_gpio_state_write(pin, level == 1u ? 1u : 0u) != 0u ? -1 : 0;
}

/* PDM handle signature 0x01f956e2 (pool 0x592650); PDM0 base 0x40201000 (pool 0x592640), 4 KB per module. */
uint32_t am_hal_pdm_fifo_threshold_setup(const uint32_t *pHandle, uint32_t threshold)
{
    if (pHandle == 0 || (pHandle[0] & 0x01ffffffu) != 0x01f956e2u)
        return 2u;
    *(volatile uint32_t *)(0x40201000u + (pHandle[2] << 12) + 28u) = threshold;
    return 0u;
}

void semantic_OtaResetExportState(void)
{
    uint32_t magic = 0x2034bc10u;                                     /* pool 0x44887c */
    __aeabi_memset(audio_ble_ota_export_state, 96u, 0u);
    audio_ble_ota_export_state[0] = 0u;
    __builtin_memcpy(audio_ble_ota_export_state + 52, &magic, 4);
    OTA_FileSystemSetBootloaderFlag(-1);
}

void elog_async_queue_init(void)
{
    elog_atomic_store_ptr(g2_elog_dummy_node, 0);
    elog_atomic_store_ptr(&g2_elog_queue_cells[0], g2_elog_dummy_node);
    elog_atomic_store_ptr(&g2_elog_queue_cells[1], g2_elog_dummy_node);
}

/* Local epoch: UTC epoch plus the timezone in 15-minute steps (signed byte at ctx+8). */
int32_t service_time_current_epoch_get(void)
{
    uint32_t t[10];
    audio_time_snapshot(t);
    int32_t e = (int32_t)service_time_calendar_to_epoch(t);
    return e + (int16_t)(int8_t)audio_uart_hand_snapshot_context_ptr[8] * 900;
}

void WsfMsgSend(uint8_t handlerId, void *pMsg)
{
    WsfMsgEnq(WsfTaskMsgQueue(handlerId), handlerId, pMsg);
    WsfTaskSetReady(handlerId, 1u);
}

void semantic_gx8002_free_message(uint8_t *m)
{
    void *p;
    if (m == 0)
        return;
    __builtin_memcpy(&p, m + 14, 4);
    if (p != 0) {
        file_heap_free(p);
        __builtin_memset(m + 14, 0, 4);
        __builtin_memset(m + 18, 0, 2);
    }
}

uint32_t semantic_OtaTransferActive(void)
{
    if (UX_GetSelfOTAStatus() == 1u || UX_GetPeerOTAStatus() == 1u)
        return 1u;
    return audio_ble_ota_export_state[0] == 1u ? 1u : 0u;
}

typedef struct g2_cb_node { void *fn; struct g2_cb_node *next; } g2_cb_node_t;
uint32_t callback_mgr_is_registered(g2_cb_node_t **mgr, void *fn)
{
    if (mgr == 0 || fn == 0)
        return 0u;
    for (g2_cb_node_t *n = *mgr; n != 0; n = n->next)
        if (n->fn == fn)
            return 1u;
    return 0u;
}

/* ---- batch 6 ---- */
extern void fw_evt_loop_push_delayed(void (*fn)(void), uint16_t param, uint32_t delay); /* 0x47697e */
extern uint32_t ui_page_manager_ready_443484(void);                    /* 0x443484 */
extern void SVC_Settings_AutoBrightnessOpen(void);                     /* 0x46c01c */
extern void SVC_Settings_AutoBrightnessClose(void);                    /* 0x46c0e8 */
extern uint8_t svc_universal_setting_byte11_get_466518(void);          /* 0x466518 */
extern uint8_t display_driver_uled_mode_45a568(void);                  /* 0x45a568 */
extern void elog_async_node_pool_init(void);                           /* 0x44895e */
extern void service_time_current_calendar_get(uint32_t *t);            /* 0x44a19a */
extern uint32_t osKernelGetTickCount(void);                            /* 0x4490cc */
extern int snprintf(char *s, uint32_t n, const char *fmt, ...);        /* 0x44b728 */
extern uint16_t HciGetMaxRxAclLen(void);                               /* 0x530d4c */
extern uint8_t *audio_td_active_session(void);                         /* 0x59732a */
extern uint32_t am_hal_gpio_pinconfig(uint32_t pin, uint32_t cfg);     /* 0x480f0c */
extern uint32_t am_hal_uart_power_control(void *h, uint32_t state, uint32_t retain); /* 0x58dbb8 */
extern void appAdvSetData(uint8_t advHandle, uint8_t location, uint16_t len, uint8_t *pData, uint16_t bufLen, uint16_t maxLen); /* 0x4b4240 */
extern volatile uint8_t g2_elog_async_enabled;                         /* RAM 0x20074fc0 (pool 0x448fc4) */
extern uint8_t g2_elog_stats[];                                        /* RAM 0x2007342c (pool 0x448fbc) */
extern volatile uint8_t g2_elog_default_level;                         /* RAM 0x20004546 (pool 0x448fc8) */
extern char g2_elog_time_buf[];                                        /* RAM 0x20073a74 (pool 0x44ab08) */
extern uint8_t audio_ble_dm_config[];                                  /* RAM 0x20000694 (pool 0x4d2aec) */
extern void *g2_uart_sync_driver;                                      /* RAM 0x20074610 (pool 0x584e48) */
extern volatile uint8_t g2_uart_sync_started;                          /* RAM 0x20074fc9 (pool 0x584e4c) */

void central_schedule_master_connect_004a2618(uint32_t delay, uint8_t urgent)
{
    central_cancel_connect_retry_work_004a17f4();
    audio_ble_master_connect_state = 2u;
    fw_evt_loop_push_delayed(APP_MasterConnectEvent, (uint16_t)(urgent != 0u ? 0x81u : 1u), delay);
}

uint32_t settings_configure_auto_brightness(uint32_t on)
{
    if (on == 1u) {
        audio_settings_config_live[2] = 1u;
        if (ui_page_manager_ready_443484() == 1u)
            SVC_Settings_AutoBrightnessOpen();
    } else {
        audio_settings_config_live[2] = 0u;
        __builtin_memset(audio_settings_config_live + 4, 0, 4);
        SVC_Settings_AutoBrightnessClose();
    }
    return 0u;
}

uint32_t central_is_ring_owner_side_004a2914(void)
{
    uint8_t a = svc_universal_setting_byte11_get_466518();
    uint8_t role = display_driver_uled_mode_45a568();
    if (a == 1u && role == 1u)
        return 1u;
    if (a == 0u && role == 2u)
        return 1u;
    return 0u;
}

uint32_t elog_async_init(void)
{
    if (g2_elog_async_enabled != 0u)
        return 0u;
    elog_async_node_pool_init();
    elog_async_queue_init();
    __aeabi_memset(g2_elog_stats, 48u, 0u);
    g2_elog_default_level = 1u;
    g2_elog_async_enabled = 1u;
    return 0u;
}

void AppAdvSetData(uint8_t location, uint8_t len, uint8_t *pData)
{
    if (appSlaveAdvMode() == 0u)
        return;
    if (len >= 32u)
        len = 31u;
    appAdvSetData(0u, location, len, pData, 31u, 31u);
}

/* "%d/%d/%d %02d:%02d:%02d %d" at 0x76b66c (pool 0x44ab0c). */
const char *elog_port_get_time(void)
{
    uint32_t t[10];
    service_time_current_calendar_get(t);
    uint32_t tick = osKernelGetTickCount();
    snprintf(g2_elog_time_buf, 28u, (const char *)0x76b66cu, t[3], t[4], t[5], t[6], t[7], t[8], tick);
    return g2_elog_time_buf;
}

/* 0x78a850 (pool 0x4d2af4) is the stock dmConn callback set that skips the ACL length check. */
typedef void (*g2c_dm_cback_t)(void *);
void DmRegister(g2c_dm_cback_t cback)
{
    uint32_t sel;
    __builtin_memcpy(audio_ble_dm_handler_state + 8, &cback, 4);
    __builtin_memcpy(&sel, audio_ble_dm_config + 32, 4);
    if (sel != 0x78a850u && (int32_t)HciGetMaxRxAclLen() - 4 < 65) {
        uint8_t evt[136];
        evt[0] = 0u; evt[1] = 0u;
        evt[2] = 120u;
        evt[3] = 1u;
        void (*cb)(void *);
        __builtin_memcpy(&cb, audio_ble_dm_handler_state + 8, 4);
        cb(evt);
    }
}

uint8_t semantic_terminal_cached_session_status(uint32_t id)
{
    uint8_t *s = audio_td_active_session();
    uint32_t n;
    if (s == 0)
        return 0u;
    __builtin_memcpy(&n, s + 8, 4);
    for (uint32_t i = 0; i < n; i++) {
        uint32_t v;
        __builtin_memcpy(&v, s + 156 + i * 144u, 4);
        if (v == id)
            return s[290 + i * 144u];
    }
    return 0u;
}

/* PWRCTRL 0x40021008 bits 21/27, OTP power 0x400c0a7c bit 0, OTP busy 0x40014ac4 bit 0 (pools 0x513890..0x513898). */
uint32_t otp_access_ready_wait(void)
{
    uint8_t off;
    uint32_t pw = *(volatile uint32_t *)0x40021008u;
    if (((pw >> 21) & 1u) != 0u && ((*(volatile uint32_t *)0x40021008u >> 27) & 1u) != 0u)
        off = (uint8_t)((*(volatile uint32_t *)0x400c0a7cu & 1u) ^ 1u);
    else
        off = 1u;
    if (off != 0u)
        return 7u;
    while ((*(volatile uint32_t *)0x40014ac4u & 1u) != 0u) {
    }
    return 0u;
}

uint8_t dmScanPhyToIdx(uint8_t set, uint8_t phy)
{
    if (set == 1u)
        return 0u;
    if (set == 2u)
        return phy == 1u ? 0u : 1u;
    return phy == 1u ? 0u : (phy == 2u ? 1u : 2u);
}

uint8_t dmInitPhyToIdx(uint8_t set, uint8_t phy)
{
    if (set == 1u)
        return 0u;
    if (set == 2u)
        return phy == 1u ? 0u : 1u;
    return phy == 1u ? 0u : (phy == 2u ? 1u : 2u);
}

/* Pin configs 0x78ee48 / 0x78ee4c (pools 0x584e8c / 0x584e90) for pins 2 and 0. */
uint32_t uart_sync_power_off(void)
{
    uint32_t r = 0u;
    if (g2_uart_sync_driver == 0)
        return 1u;
    g2_uart_sync_started = 0u;
    r |= am_hal_gpio_pinconfig(2u, *(const uint32_t *)0x78ee48u);
    r |= am_hal_gpio_pinconfig(0u, *(const uint32_t *)0x78ee4cu);
    r |= am_hal_uart_power_control(g2_uart_sync_driver, 2u, 1u);
    return r;
}

/* ---- batch 7 ---- */
extern void appSlaveAdvStart(uint8_t numSets, uint8_t *pAdvHandles, const uint16_t *pDuration,
                             const uint8_t *pMaxEaEvents, uint8_t *pExt, uint32_t one, uint8_t mode); /* 0x4b446a */
extern void appSetAdvType(uint8_t advHandle, uint8_t advType, uint16_t interval, uint16_t duration,
                          uint32_t maxEa, uint32_t restart);                    /* 0x4b4510 */
extern void file_close(void *f);                                                /* 0x4745f4 */
extern uint8_t *audio_uart_display_audio_find_owner(void *obj);                 /* 0x45fcd2 */
extern void page_manager_refresh_45bbd2(void);                                  /* 0x45bbd2 */
extern void audio_uart_display_audio_dispatch(uint8_t *owner);                  /* 0x45fd06 */
extern void SendDataToBoth(uint32_t cmd, const uint8_t *data, uint32_t len, uint32_t flags); /* 0x464d1c */
extern void *osMessageQueueNew(uint32_t count, uint32_t size, const void *attr); /* 0x449a32 */
extern void *osMemoryPoolNew(uint32_t count, uint32_t size, const void *attr);   /* 0x449c14 */
extern uint32_t ulSetInterruptMask(void);                                       /* 0x5fa0a4 */
extern uint64_t codec_tick64(void);                                             /* 0x58fac8 */
extern uint32_t osDelay(uint32_t ticks);                                        /* 0x449376 */
extern int32_t xx_uart_try_read(void *port, uint32_t n);                        /* 0x58fb2a */
extern uint8_t audio_ble_subsystem_link_state_200719c8[];                       /* RAM 0x200719c8 (pool 0x4b2dc8) */
extern const uint8_t *audio_ble_slave_registration_slot;                        /* RAM 0x2007434c (pool 0x4b2dcc) */
extern uint8_t g2_audio_recording_rows_bytes[];                                 /* RAM 0x20073c08 (pool 0x57b40c) */
extern uint8_t g2_ble_production_context_bytes[];                               /* RAM 0x20004044 (pool 0x538b5c) */

void AppAdvStart(uint8_t mode)
{
    uint8_t ext, handle;
    if (appSlaveAdvMode() == 0u)
        return;
    handle = 0u;
    ext = 0u;
    audio_ble_subsystem_link_state_200719c8[87] = 0u;
    appSlaveAdvStart(1u, &handle, (const uint16_t *)(audio_ble_slave_registration_slot + 6),
                     audio_ble_slave_registration_slot, &ext, 1u, mode);
}

void AppSetAdvType(uint8_t advType)
{
    if (appSlaveAdvMode() == 0u)
        return;
    audio_ble_subsystem_link_state_200719c8[87] = 0u;
    const uint8_t *reg = audio_ble_slave_registration_slot;
    uint32_t i = audio_ble_subsystem_link_state_200719c8[87];
    uint16_t dur, intv;
    __builtin_memcpy(&dur, reg + i * 2u, 2);
    __builtin_memcpy(&intv, audio_ble_slave_registration_slot + audio_ble_subsystem_link_state_200719c8[87] * 2u + 6u, 2);
    appSetAdvType(0u, advType, intv, dur, 0u, 1u);
}

void service_audio_recording_stop(uint8_t src)
{
    void *f;
    if (src >= 2u)
        return;
    uint8_t *row = g2_audio_recording_rows_bytes + (uint32_t)src * 12u;
    __builtin_memcpy(&f, row, 4);
    if (f != 0) {
        file_close(f);
        __builtin_memset(row, 0, 4);
    }
    row[10] = 0u;
}

typedef void (*g2_page_ext_cb_t)(void *ext, void *owner, uint32_t code, uint32_t arg);
void page_manager_delete_event_45ed4e(void **e)
{
    uint8_t *obj = (uint8_t *)e[0];
    uint8_t *ext;
    __builtin_memcpy(&ext, obj + 16, 4);
    ext[28] = 1u;
    uint8_t *owner = audio_uart_display_audio_find_owner(obj);
    g2_page_ext_cb_t cb;
    __builtin_memcpy(&cb, ext + 24, 4);
    if (cb != 0)
        cb(ext, owner, 77u, 0u);
    page_manager_refresh_45bbd2();
    if (owner != 0) {
        owner[232] = 0u;
        audio_uart_display_audio_dispatch(owner);
    }
}

/* IAR scanf %[...] set: "a-b" ranges and single characters. */
uint32_t scan_set_contains(const uint8_t *set, uint8_t ch, uint32_t len)
{
    while (len >= 3u) {
        if (set[1] == '-') {
            if (ch >= set[0] && set[2] >= ch)
                return 1u;
            set += 3;
            len -= 3u;
            continue;
        }
        if (*set++ == ch)
            return 1u;
        len--;
    }
    while (len != 0u) {
        if (*set++ == ch)
            return 1u;
        len--;
    }
    return 0u;
}

/* 8-byte reply template at flash 0x78edf4 (pool 0x47d9c0). */
void UX_SendBLEStatusReply(uint8_t connected)
{
    uint8_t buf[8];
    __builtin_memcpy(buf, (const void *)0x78edf4u, 8);
    buf[4] = display_driver_uled_mode_45a568();
    buf[5] = display_driver_uled_mode_45a568() == 1u ? 2u : 1u;
    buf[6] = connected != 0u ? 1u : 0u;
    SendDataToBoth(0x103u, buf, 8u, 0u);
}

void _thread_resource_init(void)
{
    void *q = osMessageQueueNew(3u, 4u, 0);
    __builtin_memcpy(g2_ble_production_context_bytes + 12, &q, 4);
    __builtin_memcpy(&q, g2_ble_production_context_bytes + 12, 4);
    if (q == 0) {
        ulSetInterruptMask();
        *(volatile uint32_t *)0xffffffffu = 0u;
        for (;;) {
        }
    }
    void *mp = osMemoryPoolNew(3u, 260u, 0);
    __builtin_memcpy(g2_ble_production_context_bytes + 24, &mp, 4);
    __builtin_memcpy(&mp, g2_ble_production_context_bytes + 24, 4);
    if (mp == 0) {
        ulSetInterruptMask();
        *(volatile uint32_t *)0xffffffffu = 0u;
        for (;;) {
        }
    }
}

int32_t codec_uart_getc_timeout(void *port, int32_t timeout_ms)
{
    uint64_t start = codec_tick64();
    uint64_t end = start + (uint64_t)(int64_t)timeout_ms;
    for (uint64_t now = start; now < end; now = codec_tick64()) {
        if (xx_uart_try_read(port, 1u) == 1)
            return 1;
        osDelay(1u);
    }
    return -1;
}

/* ---- batch 8 ---- */
extern void appSlaveLegAdvStart(void);                                          /* 0x4b2a04 */
extern void APP_SlaveHanderInit(uint8_t h, uint8_t *ctrl, uint8_t *mode);       /* 0x46ed94 */
extern void ble_comm_handler_init_535488(uint8_t h, uint8_t *ctrl, uint8_t *mode); /* 0x535488 */
extern void APP_MasterHanderInit(uint8_t h, uint8_t *ctrl, uint8_t *mode);      /* 0x4a19f4 */
extern void bleSubsystemInit(void);                                             /* 0x4b7478 */
extern void elog_output(uint32_t level, const char *tag, const char *file, const char *func,
                        uint32_t line, const char *fmt, ...);                   /* 0x43d574 */
extern void compress_log_output(uint32_t id, const char *a, const char *b, ...);     /* 0x43ce9e */
extern uint32_t SendDataToPeerExt(uint32_t cmd, const uint8_t *data, uint32_t len, uint32_t flags, uint32_t retry); /* 0x465480 */
extern volatile uint32_t audio_uart_display_locale_index;                      /* RAM 0x20000030 (pool 0x471ac4) */
extern uint8_t audio_ble_controller[];                                          /* RAM 0x200727f0 (pool 0x4b81fc) */
extern const uint8_t *audio_ble_comm_registration_slot;                         /* RAM 0x200004b8 (pool 0x4b8728) */
extern const void *audio_ble_comm_profile_slot;                                 /* RAM 0x20074358 (pool 0x4b872c) */
extern uint8_t audio_ble_comm_mode[];                                           /* RAM 0x200737b0 (pool 0x4b8730) */
extern uint8_t audio_ble_eus_handler_state[4];                                  /* RAM 0x200748ac (pool 0x4be1e0) */
extern uint8_t audio_ble_efs_handler_state[4];                                  /* RAM 0x200748a4 (pool 0x4be6ac) */
extern uint8_t audio_ble_nus_handler_state[4];                                  /* RAM 0x200748b0 (pool 0x4be9cc) */

/* Codes: default 0x78d6a4 (pools 0x471ac8), "de" 0x471318, "fr" 0x47131c, "es" 0x471320,
 * "it" 0x471324, "ja" 0x471328 (inline in code), 0x78d6ac (pool 0x471acc), 0x78d6b4 (pool 0x471ad0). */
const char *general_configure_language_code_get(void)
{
    switch (audio_uart_display_locale_index) {
    case 0u: return (const char *)0x78d6a4u;
    case 1u: return (const char *)0x471318u;
    case 2u: return (const char *)0x47131cu;
    case 3u: return (const char *)0x471320u;
    case 4u: return (const char *)0x471324u;
    case 5u: return (const char *)0x471328u;
    case 6u: return (const char *)0x78d6acu;
    case 7u: return (const char *)0x78d6b4u;
#if G2_FW_AT_LEAST(2, 2, 8, 4)
    case 8u: return "ko"; /* 2.2.8.4 general_configure_language_code_get 0x4718e0: "ko" 0x471aac */
#endif
    default: return (const char *)0x78d6a4u;
    }
}

/* appSlaveCb.advDirected: +0x75, +0x7a from 2.2.9.22 (appSlaveLegAdvRestart 0x4c4070). */
#define G2_APP_SLAVE_ADV_DIRECTED G2_FW_SINCE(2, 2, 9, 22, 122u, 117u) /* 2.2.9.22 appSlaveLegAdvRestart 0x4c4066: +0x7a */
void appSlaveLegAdvRestart(const uint8_t *pMsg)
{
    uint8_t *cb = audio_ble_subsystem_link_state_200719c8;
    if (pMsg[2] == 40u) {
        if (cb[G2_APP_SLAVE_ADV_DIRECTED] != 0u) {
            cb[G2_APP_SLAVE_ADV_DIRECTED] = 0u;
            return;
        }
    } else if (pMsg[2] == 39u) {
        if (cb[G2_APP_SLAVE_ADV_DIRECTED] != 0u) {
            cb[G2_APP_SLAVE_ADV_DIRECTED] = 0u;
            return;
        }
        cb[87] = 3u;
    }
    if (cb[87] == 3u) {
        cb[87] = 0u;
        appSlaveLegAdvStart();
    }
}

/* Registration 0x774d44 (pool 0x4b8724), security config 0x78c9a4 (pool 0x4b81b4). */
void bleCommHandlerInit(uint8_t handlerId)
{
    audio_ble_controller[86] = handlerId;
    audio_ble_comm_registration_slot = (const uint8_t *)0x774d44u;
    audio_ble_comm_profile_slot = (const void *)0x78c9a4u;
    audio_ble_comm_mode[0] = 4u;
    APP_SlaveHanderInit(handlerId, audio_ble_controller, audio_ble_comm_mode);
    ble_comm_handler_init_535488(handlerId, audio_ble_controller, audio_ble_comm_mode);
    APP_MasterHanderInit(handlerId, audio_ble_controller, audio_ble_comm_mode);
    bleSubsystemInit();
}

static void g2c_handler_init_log(uint32_t line, uint32_t tag, uint32_t file, uint32_t func, uint32_t fmt, uint32_t clog)
{
    if ((g2_log_output_flags_get_43d0ce() & 2u) != 0u)
        elog_output(4u, (const char *)tag, (const char *)file, (const char *)func, line, (const char *)fmt);
    if ((g2_log_output_flags_get_43d0ce() & 1u) != 0u || (g2_log_output_flags_get_43d0ce() & 4u) != 0u)
        compress_log_output(0x10000000u, (const char *)clog, (const char *)clog);
}

/* EUS: tag 0x78b804, file 0x6f5490, func 0x77a7bc, line 167, fmt 0x788030, compact 0x76fc50 (pools 0x4be1d4..0x4be1fc). */
void APP_BleEusHandlerInit(uint8_t handlerId)
{
    g2c_handler_init_log(167u, 0x78b804u, 0x6f5490u, 0x77a7bcu, 0x788030u, 0x76fc50u);
    audio_ble_eus_handler_state[1] = handlerId;
    audio_ble_eus_handler_state[0] = 0u;
    audio_ble_eus_handler_state[2] = 0u;
    audio_ble_eus_handler_state[3] = 0u;
}

/* EFS: tag 0x78b7ec, file 0x6f53f8, func 0x77a774, line 173, fmt 0x788010, compact 0x76fc18 (pools 0x4be6a0..0x4be6d0). */
void APP_BleEfsHandlerInit(uint8_t handlerId)
{
    g2c_handler_init_log(173u, 0x78b7ecu, 0x6f53f8u, 0x77a774u, 0x788010u, 0x76fc18u);
    audio_ble_efs_handler_state[1] = handlerId;
    audio_ble_efs_handler_state[0] = 0u;
    audio_ble_efs_handler_state[2] = 0u;
    audio_ble_efs_handler_state[3] = 0u;
}

/* NUS: tag 0x78b81c, file 0x6f54dc, func 0x77a7ec, line 166, fmt 0x788060, compact 0x76fca4 (pools 0x4be9c0..0x4be9dc). */
void APP_BleNusHandlerInit(uint8_t handlerId)
{
    g2c_handler_init_log(166u, 0x78b81cu, 0x6f54dcu, 0x77a7ecu, 0x788060u, 0x76fca4u);
    audio_ble_nus_handler_state[1] = handlerId;
    audio_ble_nus_handler_state[0] = 0u;
    audio_ble_nus_handler_state[2] = 0u;
    audio_ble_nus_handler_state[3] = 0u;
}

uint32_t sync_peer_send_test_pattern(void)
{
    uint8_t buf[10];
    __aeabi_memset(buf, 10u, 0u);
    __aeabi_memset(buf, 10u, 0u);
    buf[0] = 0x55u; buf[1] = 0x04u; buf[2] = 0x12u; buf[3] = 0x34u; buf[4] = 0x56u; buf[5] = 0x78u;
    return SendDataToPeerExt(0xffu, buf, 6u, 0u, 5u);
}

/* ---- batch 9 ---- */
extern uint32_t am_hal_uart_configure(void *h, const void *cfg);                /* 0x58e09e */
extern void __aeabi_memcpy4(void *d, const void *s, uint32_t n);                /* 0x439c04 */
extern int32_t lv_strcmp(const char *a, const char *b);                         /* 0x4547be */
extern uint32_t als_function_19(uint32_t base);                                 /* 0x4add8c */
extern uint8_t g2_uart_channel_rows_bytes[];                                    /* RAM 0x20000d2c (pool 0x55e98c), 28-byte rows */
extern uint32_t audio_als_active_previous;                                      /* RAM 0x200741e0 (pool 0x4aea20) */
extern uint32_t audio_als_default_previous;                                     /* RAM 0x200741dc (pool 0x4aea34) */
extern uint32_t audio_als_scale_clamped;                                        /* RAM 0x20000060 (pool 0x4aea38) */
extern uint32_t audio_als_scale_active;                                         /* RAM 0x20000064 (pool 0x4aea24) */
extern uint32_t audio_als_scale_shadow;                                         /* RAM 0x20000068 (pool 0x4aea3c) */
extern uint32_t audio_als_recompute_pending;                                    /* RAM 0x20074200 (pool 0x4ae94c) */

static uint8_t *g2c_uart_row(uint8_t ch)
{
    return g2_uart_channel_rows_bytes + (uint32_t)ch * 28u;
}

static uint32_t g2c_load32(const uint8_t *p)
{
    uint32_t v;
    __builtin_memcpy(&v, p, 4);
    return v;
}

uint32_t uart_channel_set_baud(uint8_t ch, uint32_t baud)
{
    uint32_t cfg[4];
    if (ch >= 4u || g2c_uart_row(ch)[24] == 0u)
        return 1u;
    __aeabi_memcpy4(cfg, (const void *)g2c_load32(g2c_uart_row(ch) + 12), 16u);
    cfg[0] = baud;
    if (am_hal_uart_configure((void *)g2c_load32(g2c_uart_row(ch) + 4), cfg) != 0u)
        return 1u;
    return 0u;
}

/* Pin configs 0x78ee48 / 0x78ee4c (pools 0x55e994 / 0x55e998). */
uint32_t uart_channel_disable(uint8_t ch)
{
    if (ch >= 4u)
        return 1u;
    g2c_uart_row(ch)[24] = 0u;
    const uint8_t *pins = (const uint8_t *)g2c_load32(g2c_uart_row(ch) + 8);
    am_hal_gpio_pinconfig(g2c_load32(pins + 4), *(const uint32_t *)0x78ee48u);
    pins = (const uint8_t *)g2c_load32(g2c_uart_row(ch) + 8);
    am_hal_gpio_pinconfig(g2c_load32(pins), *(const uint32_t *)0x78ee4cu);
    return am_hal_uart_power_control((void *)g2c_load32(g2c_uart_row(ch) + 4), 2u, 1u);
}

/* Sort comparator: byte 5, then byte 4 (descending), then name via lv_strcmp. */
int32_t font_desc_compare_4b2342(const uint8_t *a, const uint8_t *b)
{
    if (a[5] != b[5])
        return b[5] < a[5] ? 1 : -1;
    if (a[4] != b[4])
        return b[4] < a[4] ? 1 : -1;
    int32_t r = lv_strcmp((const char *)g2c_load32(a), (const char *)g2c_load32(b));
    if (r == 0)
        return 0;
    return r >= 1 ? 1 : -1;
}

uint32_t als_function_37(uint32_t lux)
{
    uint32_t base = audio_als_active_previous != 0u ? audio_als_active_previous : audio_als_default_previous;
    uint32_t v = lux >= 615u ? lux : 614u;
    if (v < 1434u)
        audio_als_scale_clamped = lux >= 615u ? lux : 614u;
    else
        audio_als_scale_clamped = 1434u;
    audio_als_scale_active = audio_als_scale_clamped;
    audio_als_scale_shadow = audio_als_scale_active;
    audio_als_recompute_pending = 0u;
    return als_function_19(base);
}

/* ---- batch 10 ---- */
extern uint32_t lv_font_glyph_dsc(const void *font, void *dsc_out, uint32_t letter);    /* 0x4b26a4 */
extern void Calc128Cpy(uint8_t *dst, const uint8_t *src);                       /* 0x542a44 */
extern uint8_t secCmacKeyShift(uint8_t *buf, uint32_t shift);                   /* 0x53655c */
extern void secCmacProcessBlock(void *pCcb);                                    /* 0x5364a4 */
extern const uint8_t *DmConnPeerAddr(uint8_t connId);                           /* 0x4b6eea */
extern int32_t g2_memcmp_4751c8(const void *a, const void *b, uint32_t n);      /* 0x4751c8 */
extern uint8_t audio_uart_ring_config_idle;                                     /* RAM 0x20074fe3 (pool 0x46d60c) */
extern uint8_t audio_uart_ring_config_workspace[];                              /* RAM 0x20324600 (pool 0x46d610) */
extern volatile uint8_t audio_ble_ring_link_state;                              /* RAM 0x20074f85 (pool 0x4a3120) */
extern volatile uint8_t audio_ble_master_link_ready;                            /* RAM 0x20074f89 (pool 0x4a3124) */
extern uint8_t *audio_ble_master_context;                                       /* RAM 0x200742fc (pool 0x4a3134) */

/* 512 x 40-byte glyph cache: +0 letter, +4 result, +8 32-byte descriptor. */
uint32_t glyph_dsc_cache_get(const void *font, void *dsc_out, uint32_t letter)
{
    if (audio_uart_ring_config_idle == 0u || letter == 0u)
        return lv_font_glyph_dsc(font, dsc_out, letter);
    uint8_t *e = audio_uart_ring_config_workspace + (letter & 0x1ffu) * 40u;
    if (g2c_load32(e) == letter) {
        __aeabi_memcpy4(dsc_out, e + 8, 32u);
        return e[4];
    }
    uint32_t r = lv_font_glyph_dsc(font, dsc_out, letter);
    __builtin_memcpy(e, &letter, 4);
    __aeabi_memcpy4(e + 8, dsc_out, 32u);
    e[4] = (uint8_t)r;
    return (uint8_t)r;
}

void secCmacGenSubkey2(uint8_t *pCcb)
{
    uint8_t *s = (uint8_t *)g2c_load32(pCcb + 48);
    Calc128Cpy(s + 20, pCcb + 16);
    if (secCmacKeyShift(s + 20, 1u) != 0u)
        s[35] ^= 0x87u;
    if ((s[38] & 15u) != 0u) {
        if (secCmacKeyShift(s + 20, 1u) != 0u)
            s[35] ^= 0x87u;
    }
    s[41] = 1u;
    secCmacProcessBlock(pCcb);
}

uint8_t central_master_link_matches_target_004a2864(const uint8_t *addr)
{
    if (audio_ble_ring_link_state != 2u)
        return 0u;
    if (audio_ble_master_link_ready == 0u)
        return 0u;
    if (audio_ble_master_context == 0 || audio_ble_master_context[85] == 0u)
        return 0u;
    if (addr == 0)
        return 1u;
    const uint8_t *peer = DmConnPeerAddr(audio_ble_master_context[85]);
    if (peer == 0)
        return 0u;
    return g2_memcmp_4751c8(peer, addr, 6u) == 0 ? 1u : 0u;
}

/* Handle magic 0x01cdcdcd in bits 0..24 (pool 0x53924c); bit 25 = busy. */
uint32_t am_hal_cmdq_reset(uint32_t *h)
{
    if (h == 0 || (h[0] & 0x01ffffffu) != 0x01cdcdcdu)
        return 2u;
    if (((h[0] >> 25) & 1u) != 0u)
        return 7u;
    volatile uint32_t **regs = (volatile uint32_t **)h[9];
    *regs[0] = (*regs[0] >> 1) << 1;
    h[3] = h[1];
    h[5] = h[1];
    h[4] = h[1];
    h[7] = 0u;
    h[8] = 0u;
    *regs[2] = 0u;
    *regs[3] = 0u;
    *regs[1] = h[1];
    h[0] &= ~0x02000000u;
    return 0u;
}

uint64_t bytes_to_u64_le_58f182(const uint8_t *p)
{
    return (uint64_t)p[0] | ((uint64_t)p[1] << 8) | ((uint64_t)p[2] << 16) | ((uint64_t)p[3] << 24) |
           ((uint64_t)p[4] << 32) | ((uint64_t)p[5] << 40) | ((uint64_t)p[6] << 48) | ((uint64_t)p[7] << 56);
}

/* ---- batch 11 ---- */
void uart_channel_rx_deliver(uint32_t ch, uint32_t len, uint8_t flush);
extern uint32_t am_hal_uart_interrupt_status_get(void *h, uint32_t *status, uint32_t enabled_only); /* 0x58e80e */
extern uint32_t am_hal_uart_interrupt_clear(void *h, uint32_t status);          /* 0x58e7e4 */
extern uint32_t am_hal_uart_interrupt_service(void *h, uint32_t status);        /* 0x58e860 */
extern uint8_t *g2_log_transport_node_allocate(void);                           /* 0x448a0c */
extern uint32_t g2_log_transport_node_enqueue(uint8_t *node);                   /* 0x448af0 */
extern void g2_log_transport_node_free(uint8_t *node);                          /* 0x448a8e */
extern void am_util_stdio_printf(const char *fmt, ...);                         /* 0x4733ee */
extern void elog_atomic_store(void *cell, uint32_t v);                          /* 0x4488ec */
extern void elog_atomic_store_ptr(void *cell, void *v);                         /* 0x448930 */
extern uint8_t g2_elog_node_pool[];                                             /* RAM 0x202d3fc8 (pool 0x448f40), 256 x 272 bytes */
extern uint8_t g2_elog_free_list_head[];                                        /* RAM 0x20074574 (pool 0x448fb0) */

void uart_channel_irq_service(uint8_t ch)
{
    uint32_t st = 0u;
    am_hal_uart_interrupt_status_get((void *)g2c_load32(g2c_uart_row(ch) + 4), &st, 1u);
    am_hal_uart_interrupt_clear((void *)g2c_load32(g2c_uart_row(ch) + 4), st);
    am_hal_uart_interrupt_service((void *)g2c_load32(g2c_uart_row(ch) + 4), st);
    if ((st & 0x10u) != 0u)
        uart_channel_rx_deliver(ch, 15u, 0u);
    if ((st & 0x40u) != 0u)
        uart_channel_rx_deliver(ch, 16u, 1u);
    if ((st & 1u) != 0u)
        g2c_uart_row(ch)[25] = 1u;
}

/* Log: tag 0x78b828, file 0x6f5528, func 0x77a81c, line 94, fmt 0x74ca44; compact 0x721828
 * (pools 0x4bde0c, 0x4bde08, 0x4bde1c, 0x4bde18, 0x4bde20). */
void _evenOtaProcCccState(const uint8_t *msg)
{
    uint16_t h0, h4, h6;
    if (msg[8] != 1u)
        return;
    if ((g2_log_output_flags_get_43d0ce() & 2u) != 0u) {
        __builtin_memcpy(&h4, msg + 4, 2);
        __builtin_memcpy(&h6, msg + 6, 2);
        elog_output(4u, (const char *)0x78b828u, (const char *)0x6f5528u, (const char *)0x77a81cu, 94u,
                    (const char *)0x74ca44u, (uint32_t)h6, (uint32_t)h4, (uint32_t)msg[8]);
    }
    if ((g2_log_output_flags_get_43d0ce() & 1u) != 0u || (g2_log_output_flags_get_43d0ce() & 4u) != 0u) {
        __builtin_memcpy(&h4, msg + 4, 2);
        __builtin_memcpy(&h6, msg + 6, 2);
        compress_log_output(0x10c00000u, (const char *)0x721828u, (const char *)0x721828u,
                            (uint32_t)h6, (uint32_t)h4, (uint32_t)msg[8]);
    }
    __builtin_memcpy(&h6, msg + 6, 2);
    if (h6 == 1u) {
        __builtin_memcpy(&h0, msg, 2);
        audio_ble_ota_handler_state[0] = (uint8_t)h0;
        audio_ble_ota_handler_state[2] = 1u;
    } else {
        audio_ble_ota_handler_state[0] = 0u;
        audio_ble_ota_handler_state[2] = 0u;
    }
}

/* Failure message 0x71e990 (pool 0x448fd0). */
uint32_t elog_async_ext_output(const uint8_t *buf, uint32_t len, uint8_t level, uint8_t flag)
{
    if (g2_elog_async_enabled == 0u || buf == 0 || len == 0u)
        return 0u;
    if (level == 0u)
        level = g2_elog_default_level;
    if (len >= 256u)
        len = 255u;
    uint8_t *n = g2_log_transport_node_allocate();
    if (n == 0)
        return 0u;
    __aeabi_memcpy(n + 13, buf, len);
    n[13u + len] = 0u;
    uint16_t v = (uint16_t)len;
    __builtin_memcpy(n + 8, &v, 2);
    v = level;
    __builtin_memcpy(n + 10, &v, 2);
    n[12] = flag;
    if (g2_log_transport_node_enqueue(n) == 0u) {
        g2_log_transport_node_free(n);
        am_util_stdio_printf((const char *)0x71e990u);
        return 0u;
    }
    return 0u;
}

/* Offsets 0x10de4/0x10de0/0x10ef4/0x10ef0 (pools 0x448f78/0x448f90/0x448f94/0x448fac). */
void elog_async_node_pool_init(void)
{
    for (int32_t i = 0; i < 254; i++) {
        __aeabi_memset(g2_elog_node_pool + (uint32_t)i * 272u, 272u, 0u);
        elog_atomic_store(g2_elog_node_pool + (uint32_t)i * 272u + 4u, 0u);
        elog_atomic_store_ptr(g2_elog_node_pool + (uint32_t)i * 272u, g2_elog_node_pool + (uint32_t)i * 272u + 272u);
    }
    elog_atomic_store(g2_elog_node_pool + 0x10de4u, 0u);
    elog_atomic_store_ptr(g2_elog_node_pool + 0x10de0u, 0);
    elog_atomic_store(g2_elog_node_pool + 0x10ef4u, 0u);
    elog_atomic_store_ptr(g2_elog_node_pool + 0x10ef0u, 0);
    elog_atomic_store_ptr(g2_elog_free_list_head, g2_elog_node_pool);
}

/* ---- batch 12 ---- */
extern void am_hal_reset_control(uint32_t op, void *arg);                       /* 0x4d3534 */
extern void AttsHandleValueNtf(uint8_t connId, uint16_t handle, uint16_t len, const uint8_t *pValue); /* 0x533ed8 */
extern void AppConnClose(uint8_t connId);                                       /* 0x4bb04a */
extern uint8_t DmConnRole(uint8_t connId);                                      /* 0x4b73c4 */
extern void *lv_obj_get_parent(const void *obj);                                /* 0x44dca2 */
extern void display_audio_queue(uint8_t *owner, uint32_t arg);                  /* 0x45f58c */

/* Seconds per day 86400 (pool 0x44a3fc); epoch base 10957 days = 2000-01-01. */
uint32_t service_time_calendar_to_epoch(const uint32_t *tm)
{
    uint32_t y = (tm[3] + 2000u) % 100u;
    uint32_t days = 365u * (uint16_t)y + (uint32_t)(((int32_t)(uint16_t)y + 3) / 4) + 10957u;
    uint32_t adj;
    if (tm[4] < 3u)
        adj = 0u;
    else if ((y & 3u) == 0u)
        adj = 1u;
    else
        adj = 2u;
    days = (tm[4] * 367u - 362u) / 12u + days - adj + tm[5] - 1u;
    uint32_t secs = days * 86400u + 3600u * tm[6] + 60u * tm[7] + tm[8];
    if (tm[9] >= 50u)
        secs++;
    return secs;
}

/* Reset callback _evenOtaReset 0x4bdb38 (pool 0x4bde24 = 0x4bdb39). */
extern void _evenOtaReset(void);                                                /* 0x4bdb38 */
void evenOtaProcMsg(const uint8_t *msg)
{
    uint16_t h0, h8;
    uint32_t w4;
    switch (msg[2]) {
    case 18u:
        audio_ble_ota_handler_state[3] = msg[3] == 0u ? 1u : 0u;
        break;
    case 160u:
        am_hal_reset_control(0u, 0);
        break;
    case 167u:
        audio_ble_ota_handler_state[3] = 0u;
        __builtin_memcpy(&w4, msg + 4, 4);
        __builtin_memcpy(&h8, msg + 8, 2);
        __builtin_memcpy(&h0, msg, 2);
        AttsHandleValueNtf((uint8_t)h0, 0x824u, h8, (const uint8_t *)w4);
        break;
    case 161u:
        AppConnClose(audio_ble_ota_handler_state[0]);
        fw_evt_loop_push_delayed(_evenOtaReset, 0u, 200u);
        break;
    case 20u:
        _evenOtaProcCccState(msg);
        break;
    case 39u:
        break;
    case 40u:
        __builtin_memcpy(&h0, msg, 2);
        if (DmConnRole((uint8_t)h0) == 1u) {
            audio_ble_ota_handler_state[0] = 0u;
            semantic_OtaCancelExport();
        }
        break;
    default:
        break;
    }
}

typedef void (*g2_page_ev_cb_t)(void *obj, void *target, uint32_t code, uint32_t arg);
void page_manager_close_event_45ed90(void **e)
{
    uint8_t *obj = (uint8_t *)e[0];
    uint8_t *ext = (uint8_t *)g2c_load32(obj + 16);
    ext[28] = 0u;
    page_manager_refresh_45bbd2();
    uint8_t *p = (uint8_t *)lv_obj_get_parent(obj);
    while (p != 0 && g2c_load32(p + 16) == 0u)
        p = (uint8_t *)lv_obj_get_parent(p);
    uint8_t *owner = (uint8_t *)g2c_load32(p + 16);
    if (owner == 0)
        return;
    if (g2c_load32(owner + 16) != 0u) {
        uint32_t q = g2c_load32((const uint8_t *)g2c_load32(owner + 16));
        __builtin_memset(owner + 16, 0, 4);
        owner[20] = 0u;
        display_audio_queue(owner, q);
    } else {
        owner[20] = 0u;
        for (uint8_t *c = (uint8_t *)g2c_load32(owner + 12); c != 0; c = (uint8_t *)g2c_load32(c + 32)) {
            if (c[28] != 1u)
                continue;
            g2_page_ev_cb_t cb = (g2_page_ev_cb_t)g2c_load32(c + 24);
            if (cb != 0)
                cb(c, owner, 67u, 0u);
            __builtin_memcpy(owner + 4, &c, 4);
            cb = (g2_page_ev_cb_t)g2c_load32(ext + 24);
            if (cb != 0)
                cb(ext, owner, 78u, 0u);
            break;
        }
    }
    owner[232] = 0u;
    audio_uart_display_audio_dispatch(owner);
}

/* ---- batch 13 ---- */
extern void appDiscRestartDiscovery(uint8_t connId);                            /* 0x531f20 */
extern uint32_t osThreadFlagsSet(void *thread, uint32_t flags);                 /* 0x449238 */
extern uint8_t audio_ble_subsystem_rows_200733fc[];                             /* RAM 0x200733fc (pool 0x53386c), appDiscCb 16-byte rows */
extern uint8_t g2_notif_thread_context_bytes[];                                 /* RAM 0x200040fc (pool 0x4c9c94) */
extern uint8_t audio_uart_ring_thread_manager_bytes[];                          /* RAM 0x20004120 (pool 0x4c9c80) */
extern uint8_t audio_ble_rx_thread_state[];                                     /* RAM 0x20003ffc (pool 0x4c9c88) */
extern uint8_t audio_ble_msgtx_manager_bytes[];                                 /* RAM 0x20004020 (pool 0x4c9c8c) */
extern uint8_t audio_ble_wsf_thread_state[];                                    /* RAM 0x20004068 (pool 0x4c9c90) */
extern uint8_t g2_input_thread_desc_bytes[];                                    /* RAM 0x2000408c (pool 0x4c9c74) */
extern uint8_t g2_hub_thread_desc_bytes[];                                      /* RAM 0x20003664 (pool 0x4c9c78) */
extern uint8_t audio_display_driver_manager_bytes[];                            /* RAM 0x20000658 (pool 0x4c9cac) */

void AppDiscServiceChanged(const uint8_t *pMsg)
{
    uint16_t h0, len;
    const uint8_t *p;
    __builtin_memcpy(&h0, pMsg, 2);
    uint8_t *cb = audio_ble_subsystem_rows_200733fc + (uint32_t)h0 * 16u - 16u;
    __builtin_memcpy(&len, pMsg + 8, 2);
    if (len != 4u)
        return;
    p = (const uint8_t *)g2c_load32(pMsg + 4);
    uint16_t start = (uint16_t)(p[0] | (p[1] << 8));
    uint16_t end = (uint16_t)(p[2] | (p[3] << 8));
    if (start == 0u || end < start)
        return;
    uint8_t found = 0u;
    if (g2c_load32(cb + 4) != 0u) {
        const uint8_t *list = (const uint8_t *)g2c_load32(cb + 4);
        for (uint8_t n = cb[10]; n != 0u; n--, list += 2) {
            uint16_t hdl;
            __builtin_memcpy(&hdl, list, 2);
            if (hdl >= start && end >= hdl) {
                found = 1u;
                break;
            }
        }
    }
    if (found != 0u && cb[11] != 1u)
        appDiscRestartDiscovery((uint8_t)h0);
}

uint32_t thread_manager_stop_fanout(uint32_t flags)
{
    uint32_t m = 0u;
    m |= 2u;
    osThreadFlagsSet((void *)g2c_load32(g2_notif_thread_context_bytes + 8), 0x800000u);
    m |= 0x40u;
    osThreadFlagsSet((void *)g2c_load32(audio_uart_ring_thread_manager_bytes + 8), 0x800000u);
    m |= 0x800u;
    osThreadFlagsSet((void *)g2c_load32(g2_ble_production_context_bytes + 8), 0x800000u);
    if ((flags & 0x20u) == 0u) {
        m |= 0x80u;
        osThreadFlagsSet((void *)g2c_load32(audio_ble_rx_thread_state + 8), 0x800000u);
        m |= 0x100u;
        osThreadFlagsSet((void *)g2c_load32(audio_ble_msgtx_manager_bytes + 8), 0x800000u);
        m |= 0x200u;
        osThreadFlagsSet((void *)g2c_load32(audio_ble_wsf_thread_state + 8), 0x800000u);
    }
    m |= 8u;
    osThreadFlagsSet((void *)g2c_load32(g2_audio_dispatch_state + 8), 0x800000u);
    m |= 0x10u;
    osThreadFlagsSet((void *)g2c_load32(g2_input_thread_desc_bytes + 8), 0x800000u);
    m |= 0x20u;
    osThreadFlagsSet((void *)g2c_load32(g2_hub_thread_desc_bytes + 8), 0x800000u);
    m |= 0x1000u;
    osThreadFlagsSet((void *)g2c_load32(audio_display_driver_manager_bytes + 8), 0x800000u);
    return m;
}

/* ---- batch 14 ---- */
extern void *osSemaphoreNew(uint32_t max, uint32_t initial, const void *attr);  /* 0x44989a */
extern void *osMutexNew(const void *attr);                                      /* 0x44971c */
extern uint32_t am_hal_uart_initialize(uint32_t module, void **handle);         /* 0x58dae4 */
extern uint32_t am_hal_uart_buffer_configure(void *h, void *tx, uint32_t txlen, void *rx, uint32_t rxlen); /* 0x58ddd6 */
extern void __NVIC_ClearPendingIRQ(int32_t irq);                                /* 0x5849f2 */
extern void __NVIC_SetPriority(int32_t irq, uint32_t prio);                     /* 0x584a10 */
extern void __NVIC_EnableIRQ(int32_t irq);                                      /* 0x5849d4 */
extern uint32_t am_hal_uart_interrupt_enable(void *h, uint32_t mask);           /* 0x58e782 */
extern uint32_t am_hal_uart_fifo_read(void *h, uint8_t *dst, uint32_t len, uint32_t *nread); /* 0x58e2d8 */
extern int32_t lv_obj_get_width(const void *obj);                               /* 0x43fd9e */
extern int32_t lv_obj_get_height(const void *obj);                              /* 0x43fdda */
extern void *g2_uart_sync_semaphore_handle;                                     /* RAM 0x2007461c (pool 0x584e54) */
extern void *g2_uart_sync_mutex;                                                /* RAM 0x20074620 (pool 0x584e74) */
extern uint8_t g2_uart_sync_config_bytes[];                                     /* RAM 0x20000d9c (pool 0x584e80) */

/* Pin configs 0x78f108 / 0x78f10c (pools 0x584e78 / 0x584e7c) for pins 0 and 2. */
uint32_t uart_sync_hw_init(void)
{
    uint32_t r = 0u;
    if (g2_uart_sync_semaphore_handle == 0) {
        g2_uart_sync_semaphore_handle = osSemaphoreNew(1u, 0u, 0);
        if (g2_uart_sync_semaphore_handle == 0)
            return 1u;
    }
    if (g2_uart_sync_mutex == 0) {
        g2_uart_sync_mutex = osMutexNew(0);
        if (g2_uart_sync_mutex == 0)
            return 1u;
    }
    r |= am_hal_uart_initialize(0u, &g2_uart_sync_driver);
    if (r != 0u || g2_uart_sync_driver == 0)
        return 1u;
    r |= am_hal_gpio_pinconfig(0u, *(const uint32_t *)0x78f108u);
    r |= am_hal_gpio_pinconfig(2u, *(const uint32_t *)0x78f10cu);
    r |= am_hal_uart_power_control(g2_uart_sync_driver, 0u, 0u);
    r |= am_hal_uart_configure(g2_uart_sync_driver, g2_uart_sync_config_bytes);
    r |= am_hal_uart_buffer_configure(g2_uart_sync_driver, 0, 0u, 0, 0u);
    __NVIC_ClearPendingIRQ(15);
    __NVIC_SetPriority(15, 3u);
    __NVIC_EnableIRQ(15);
    r |= am_hal_uart_interrupt_enable(g2_uart_sync_driver, 0x1fd0u);
    g2_uart_sync_started = 1u;
    uart_sync_power_off();
    return r != 0u ? 1u : 0u;
}

/* Row +16: rx buffer descriptor (+8 fill, +12 base); row +20: rx callback. */
typedef void (*g2_uart_rx_cb_t)(uint8_t *buf, uint32_t len);
void uart_channel_rx_deliver(uint32_t ch, uint32_t len, uint8_t flush)
{
    uint32_t n = 0u;
    uint8_t *row = g2_uart_channel_rows_bytes + ch * 28u;
    uint8_t *rb = (uint8_t *)g2c_load32(row + 16);
    am_hal_uart_fifo_read((void *)g2c_load32(row + 4), (uint8_t *)(g2c_load32(rb + 12) + g2c_load32(rb + 8)), len, &n);
    rb = (uint8_t *)g2c_load32(row + 16);
    uint32_t fill = n + g2c_load32((const uint8_t *)g2c_load32(row + 16) + 8);
    __builtin_memcpy(rb + 8, &fill, 4);
    if (flush == 0u)
        return;
    g2_uart_rx_cb_t cb = (g2_uart_rx_cb_t)g2c_load32(row + 20);
    if (cb != 0) {
        rb = (uint8_t *)g2c_load32(row + 16);
        cb((uint8_t *)g2c_load32(rb + 12), g2c_load32(rb + 8));
    }
    rb = (uint8_t *)g2c_load32(row + 16);
    __builtin_memset(rb + 8, 0, 4);
}

void page_manager_slide_event_45ee34(void **e)
{
    uint8_t *obj = (uint8_t *)e[0];
    uint8_t *ext = (uint8_t *)g2c_load32(obj + 16);
    uint8_t mode = ext[10] != 0u ? ext[9] : ext[8];
    uint8_t *p = (uint8_t *)lv_obj_get_parent(obj);
    if (mode == 0u)
        lv_obj_set_x(obj, -lv_obj_get_width(obj));
    else if (mode == 1u)
        lv_obj_set_y(obj, lv_obj_get_height(p));
    else
        lv_obj_set_y(obj, -lv_obj_get_height(obj));
    ext[28] = 0u;
    page_manager_refresh_45bbd2();
    while (p != 0 && g2c_load32(p + 16) == 0u)
        p = (uint8_t *)lv_obj_get_parent(p);
    uint8_t *owner = (uint8_t *)g2c_load32(p + 16);
    if (owner == 0)
        return;
    if (g2c_load32(owner + 16) != 0u) {
        uint32_t q = g2c_load32((const uint8_t *)g2c_load32(owner + 16));
        __builtin_memset(owner + 16, 0, 4);
        owner[20] = 0u;
        display_audio_queue(owner, q);
    } else {
        owner[20] = 0u;
        for (uint8_t *c = (uint8_t *)g2c_load32(owner + 12); c != 0; c = (uint8_t *)g2c_load32(c + 32)) {
            if (c[28] != 1u)
                continue;
            g2_page_ev_cb_t cb = (g2_page_ev_cb_t)g2c_load32(c + 24);
            if (cb != 0)
                cb(c, owner, 67u, 0u);
            __builtin_memcpy(owner + 4, &c, 4);
            cb = (g2_page_ev_cb_t)g2c_load32(ext + 24);
            if (cb != 0)
                cb(ext, owner, 78u, 0u);
            break;
        }
    }
    owner[232] = 0u;
    audio_uart_display_audio_dispatch(owner);
}

/* ---- batch 15 ---- */
extern uint32_t am_hal_interrupt_master_disable(void);                          /* 0x473940 */
extern uint32_t g2_board_power_switch_mask;                                     /* RAM 0x2007436c (pool 0x50946c) */

void board_power_switch_set(uint32_t id, uint8_t on)
{
    switch ((uint8_t)id) {
    case 1u: hal_gpio_output_set(0x81u, on == 1u ? 1u : 0u); break;
    case 2u: hal_gpio_output_set(9u, on == 1u ? 1u : 0u); break;
    case 3u: hal_gpio_output_set(0x80u, on == 1u ? 1u : 0u); break;
    case 4u: hal_gpio_output_set(0x8eu, on == 1u ? 1u : 0u); break;
    case 6u:
    case 9u: {
        uint32_t pm = am_hal_interrupt_master_disable();
        if (on == 1u)
            g2_board_power_switch_mask |= 1u << (uint8_t)id;
        else if (on == 0u)
            g2_board_power_switch_mask &= ~(1u << (uint8_t)id);
        if (g2_board_power_switch_mask == 0u)
            hal_gpio_output_set(0x86u, 0u);
        else
            hal_gpio_output_set(0x86u, 1u);
        __asm volatile("msr primask, %0" ::"r"(pm) : "memory");
        break;
    }
    case 7u: hal_gpio_output_set(0x8fu, on == 1u ? 1u : 0u); break;
    case 8u: hal_gpio_output_set(0x92u, on == 1u ? 1u : 0u); break;
    default: break;
    }
}

/* ---- batch 16 ---- */
extern uint8_t g2_svc_pcm_app_rows[];                                           /* RAM 0x20073c20 (pool 0x57b3b4), 12-byte rows */

#define G2C_PCM_ROW(i) (g2_svc_pcm_app_rows + (uint32_t)(uint8_t)(i) * 12u)

int32_t SVC_PcmAppRegister(uint32_t app, uint32_t idx, void *cb)
{
    uint8_t *e;
    if ((uint8_t)idx >= 2u || cb == 0) {
        if ((g2_log_output_flags_get_43d0ce() & 2u) != 0u)
            elog_output(1u, (const char *)0x78be1cu, (const char *)0x7053c4u, (const char *)0x782e34u, 191u,
                        (const char *)0x74d82cu);
        if ((g2_log_output_flags_get_43d0ce() & 1u) != 0u || (g2_log_output_flags_get_43d0ce() & 4u) != 0u)
            compress_log_output(0x4000000u, (const char *)0x72ce6cu, (const char *)0x72ce6cu);
        return -1;
    }
    e = G2C_PCM_ROW(idx);
    if (g2c_load32(e + 8) != 0u) {
        if ((g2_log_output_flags_get_43d0ce() & 2u) != 0u)
            elog_output(2u, (const char *)0x78be1cu, (const char *)0x7053c4u, (const char *)0x782e34u, 198u,
                        (const char *)0x6fcb6cu, g2c_load32(G2C_PCM_ROW(idx)));
        if ((g2_log_output_flags_get_43d0ce() & 1u) != 0u || (g2_log_output_flags_get_43d0ce() & 4u) != 0u)
            compress_log_output(0x8400000u, (const char *)0x6e9af0u, (const char *)0x6e9af0u,
                                g2c_load32(G2C_PCM_ROW(idx)));
        __aeabi_memset(G2C_PCM_ROW(idx), 12u, 0u);
    }
    *(uint32_t *)(void *)G2C_PCM_ROW(idx) = app;
    G2C_PCM_ROW(idx)[4] = (uint8_t)idx;
    *(void **)(void *)(G2C_PCM_ROW(idx) + 8) = cb;
    if ((g2_log_output_flags_get_43d0ce() & 2u) != 0u)
        elog_output(3u, (const char *)0x78be1cu, (const char *)0x7053c4u, (const char *)0x782e34u, 208u,
                    (const char *)0x74d854u, app, (uint32_t)(uint8_t)idx);
    if ((g2_log_output_flags_get_43d0ce() & 1u) != 0u || (g2_log_output_flags_get_43d0ce() & 4u) != 0u)
        compress_log_output(0xc800000u, (const char *)0x737c34u, (const char *)0x737c34u, app,
                            (uint32_t)(uint8_t)idx);
    return 0;
}

int32_t SVC_PcmAppUnregister(uint32_t app, uint32_t idx)
{
    if (g2c_load32(G2C_PCM_ROW(idx) + 8) == 0u) {
        if ((g2_log_output_flags_get_43d0ce() & 2u) != 0u)
            elog_output(2u, (const char *)0x78be1cu, (const char *)0x7053c4u, (const char *)0x77b314u, 216u,
                        (const char *)0x77b32cu);
        if ((g2_log_output_flags_get_43d0ce() & 1u) != 0u || (g2_log_output_flags_get_43d0ce() & 4u) != 0u)
            compress_log_output(0x8000000u, (const char *)0x7591b0u, (const char *)0x7591b0u);
        return 0;
    }
    if (g2c_load32(G2C_PCM_ROW(idx)) != app) {
        if ((g2_log_output_flags_get_43d0ce() & 2u) != 0u)
            elog_output(2u, (const char *)0x78be1cu, (const char *)0x7053c4u, (const char *)0x77b314u, 221u,
                        (const char *)0x742a9cu, app, g2c_load32(G2C_PCM_ROW(idx)));
        if ((g2_log_output_flags_get_43d0ce() & 1u) != 0u || (g2_log_output_flags_get_43d0ce() & 4u) != 0u)
            compress_log_output(0x8800000u, (const char *)0x722628u, (const char *)0x722628u, app,
                                g2c_load32(G2C_PCM_ROW(idx)));
        return -1;
    }
    if ((g2_log_output_flags_get_43d0ce() & 2u) != 0u)
        elog_output(3u, (const char *)0x78be1cu, (const char *)0x7053c4u, (const char *)0x77b314u, 225u,
                    (const char *)0x770bd8u, app);
    if ((g2_log_output_flags_get_43d0ce() & 1u) != 0u || (g2_log_output_flags_get_43d0ce() & 4u) != 0u)
        compress_log_output(0xc400000u, (const char *)0x74d87cu, (const char *)0x74d87cu, app);
    __aeabi_memset(G2C_PCM_ROW(idx), 12u, 0u);
    return 0;
}

extern uint8_t g2_uart_sync_ready[];                                            /* RAM 0x20074fc9 (pool 0x584e4c) */
extern uint8_t g2_uart_sync_rx_error[];                                         /* RAM 0x20074fca (pool 0x584e58) */
extern void *g2_uart_sync_uart_handle;                                          /* RAM 0x20074610 (pool 0x584e48) */
extern uint8_t g2_uart_sync_dma_buf[];                                          /* RAM 0x20379da0 (pool 0x584e84) */
extern void uart_sync_dma_stop(void);                                           /* 0x584a64 */
extern void uart_sync_dma_start(void *buf, uint32_t len);                       /* 0x584a38 */
extern uint32_t am_hal_uart_flags_get(void *h, uint32_t *flags);                /* 0x58e754 */

uint32_t uart_sync_dma_write(const void *buf, uint32_t len)
{
    uint32_t status = 0u;
    uint32_t tries = 0u;
    int32_t n;
    uint32_t p;
    if (buf == 0 || len == 0u || len >= 1025u || g2_uart_sync_ready[0] != 1u || g2_uart_sync_uart_handle == 0 ||
        g2_uart_sync_mutex == 0 || g2_uart_sync_semaphore_handle == 0)
        return 1u;
    if (osMutexAcquire(g2_uart_sync_mutex, 0xffffffffu) != 0u)
        return 1u;
    (void)osKernelGetTickCount();
    __aeabi_memcpy(g2_uart_sync_dma_buf, buf, len);
    n = (int32_t)(((len + 31u) >> 5) << 5);
    p = (uint32_t)(uintptr_t)g2_uart_sync_dma_buf;
    if (n >= 1) {
        n += (int32_t)(p & 31u);
        __asm volatile("dsb sy" ::: "memory");
        do {
            *(volatile uint32_t *)0xe000ef68u = p;
            p += 32u;
            n -= 32;
        } while (n >= 1);
        __asm volatile("dsb sy\n\tisb sy" ::: "memory");
    }
    (void)osSemaphoreAcquire(g2_uart_sync_semaphore_handle, 0u);
    g2_uart_sync_rx_error[0] = 0u;
    uart_sync_dma_stop();
    uart_sync_dma_start(g2_uart_sync_dma_buf, len);
    if (osSemaphoreAcquire(g2_uart_sync_semaphore_handle, 100u) != 0u) {
        uart_sync_dma_stop();
        g2_uart_sync_rx_error[0] = 0u;
        (void)osMutexRelease(g2_uart_sync_mutex);
        return 1u;
    }
    if (g2_uart_sync_rx_error[0] != 0u) {
        g2_uart_sync_rx_error[0] = 0u;
        (void)osMutexRelease(g2_uart_sync_mutex);
        return 1u;
    }
    for (;;) {
        (void)am_hal_uart_flags_get(g2_uart_sync_uart_handle, &status);
        if ((status & 8u) == 0u)
            break;
        g2_norflash_delay_us_491102(10u);
        if (++tries >= 100u)
            break;
    }
    (void)osMutexRelease(g2_uart_sync_mutex);
    return 0u;
}

/* ---- batch 17 ---- */
extern uint8_t g2_bsp_i2s_pin_cfgs[];                                           /* RAM 0x20000114 (pools 0x4c36a8..0x4c36c8), 9 words */

void am_bsp_i2s_pins_enable(uint32_t module, uint8_t enable)
{
    if (module >= 2u)
        return;
    if (module == 0u) {
        if (enable != 0u) {
            (void)am_hal_gpio_pinconfig(32u, g2c_load32(g2_bsp_i2s_pin_cfgs + 0x00));
            (void)am_hal_gpio_pinconfig(100u, g2c_load32(g2_bsp_i2s_pin_cfgs + 0x08));
            (void)am_hal_gpio_pinconfig(102u, g2c_load32(g2_bsp_i2s_pin_cfgs + 0x0c));
        } else {
            (void)am_hal_gpio_pinconfig(100u, g2c_load32(g2_bsp_i2s_pin_cfgs + 0x08));
            (void)am_hal_gpio_pinconfig(102u, g2c_load32(g2_bsp_i2s_pin_cfgs + 0x0c));
            (void)am_hal_gpio_pinconfig(101u, g2c_load32(g2_bsp_i2s_pin_cfgs + 0x04));
        }
    } else {
        if (enable != 0u) {
            (void)am_hal_gpio_pinconfig(35u, g2c_load32(g2_bsp_i2s_pin_cfgs + 0x10));
            (void)am_hal_gpio_pinconfig(34u, g2c_load32(g2_bsp_i2s_pin_cfgs + 0x1c));
            (void)am_hal_gpio_pinconfig(36u, g2c_load32(g2_bsp_i2s_pin_cfgs + 0x20));
        } else {
            (void)am_hal_gpio_pinconfig(35u, g2c_load32(g2_bsp_i2s_pin_cfgs + 0x14));
            (void)am_hal_gpio_pinconfig(34u, g2c_load32(g2_bsp_i2s_pin_cfgs + 0x1c));
            (void)am_hal_gpio_pinconfig(36u, g2c_load32(g2_bsp_i2s_pin_cfgs + 0x20));
            (void)am_hal_gpio_pinconfig(3u, g2c_load32(g2_bsp_i2s_pin_cfgs + 0x18));
        }
    }
}

uint32_t g2_codec_i2s_dma_configure(uint32_t *h, uint8_t *cfg, uint32_t *t)
{
    volatile uint32_t *r;
    uint32_t m;
    if (h == 0 || (h[0] & 0x01ffffffu) != 0x1125125u)
        return 2u;
    m = h[1];
    h[15] = t[0];
    h[19] = h[15];
    h[16] = t[1];
    h[17] = t[3];
    h[20] = h[17];
    h[18] = t[4];
    h[21] = t[2] << 2;
    h[22] = t[5] << 2;
    *(uint32_t **)(void *)(cfg + 36) = t;
    r = (volatile uint32_t *)(uintptr_t)(0x40208000u + (m << 12));
    r[0x308 / 4] = 31u;
    r[0x4c / 4] = 0u;
    r[0x200 / 4] |= 0x1000000u;
    switch (cfg[1]) {
    case 0u:
        r[0x224 / 4] = h[15];
        r[0x220 / 4] = h[21] >> 2;
        r[0x21c / 4] = 1u;
        r[0x4c / 4] = 16u;
        r[0x300 / 4] = 16u;
        break;
    case 1u:
        r[0x22c / 4] = h[17];
        r[0x228 / 4] = h[22] >> 2;
        r[0x21c / 4] = 2u;
        r[0x4c / 4] = 32u;
        r[0x300 / 4] = 8u;
        break;
    case 2u:
        r[0x22c / 4] = h[17];
        r[0x228 / 4] = h[22] >> 2;
        r[0x224 / 4] = h[15];
        r[0x220 / 4] = h[21] >> 2;
        r[0x21c / 4] = 3u;
        r[0x4c / 4] = 48u;
        r[0x300 / 4] = 24u;
        break;
    default:
        break;
    }
    r[0x200 / 4] |= 2u;
    r[0x200 / 4] |= 32u;
    return 0u;
}

/* ---- batch 18 ---- */
extern uint8_t g2_bsp_pdm_pin_cfgs[];                                           /* RAM 0x2007421c (pools 0x4c36cc, 0x4c36d0), 2 words */

void am_bsp_pdm_pins_enable(uint32_t module)
{
    if (module >= 4u || module != 0u)
        return;
    (void)am_hal_gpio_pinconfig(50u, g2c_load32(g2_bsp_pdm_pin_cfgs + 0));
    (void)am_hal_gpio_pinconfig(51u, g2c_load32(g2_bsp_pdm_pin_cfgs + 4));
}

/* Bit-level float helpers at 0x577d18 / 0x577d50 (soft ABI: value in r0). */
uint32_t roundf_bits(uint32_t x)
{
    int32_t e = (int32_t)((x >> 23) & 0xffu) - 126;
    uint32_t m;
    if (e <= 0) /* 0x577d34: |x| < 0.5 -> +-0, 0.5 <= |x| < 1 -> +-1.0 (eq from subs #126) */
        return (x & 0x80000000u) | (e == 0 ? 0x3f800000u : 0u);
    if (e >= 24)
        return x;
    m = 0x00ffffffu >> (uint32_t)e;
    x &= ~(m >> 1);
    x += m;
    return x & ~m;
}

uint32_t ceilf_bits(uint32_t x)
{
    int32_t e = (int32_t)((x >> 23) & 0xffu) - 126;
    uint32_t m;
    if (e <= 0) {
        if ((x & 0x80000000u) != 0u)
            return 0x80000000u;
        return x != 0u ? 0x3f800000u : 0u;
    }
    if (e >= 24)
        return x;
    m = 0x00ffffffu >> (uint32_t)e;
    if ((int32_t)x >= 0)
        x += m;
    return x & ~m;
}

extern void lc3_put_bits_generic(void *bits, uint32_t v, int32_t n);           /* 0x439b12 */

void lc3_put_bits_5990cc(void *bits, uint32_t v, int32_t n)
{
    uint8_t *b = (uint8_t *)bits;
    int32_t used = *(int32_t *)(void *)(b + 32);
    int32_t nn = n + used;
    if (nn > 32) {
        lc3_put_bits_generic(bits, v, n);
        return;
    }
    *(int32_t *)(void *)(b + 32) = nn;
    *(uint32_t *)(void *)(b + 28) |= v << (uint32_t)used;
}

void lc3_put_bits_59b6ac(void *bits, uint32_t v, int32_t n)
{
    uint8_t *b = (uint8_t *)bits;
    int32_t used = *(int32_t *)(void *)(b + 32);
    int32_t nn = n + used;
    if (nn > 32) {
        lc3_put_bits_generic(bits, v, n);
        return;
    }
    *(int32_t *)(void *)(b + 32) = nn;
    *(uint32_t *)(void *)(b + 28) |= v << (uint32_t)used;
}

/* cfg is a 3-byte struct passed by value in r0: byte0 << 8 | byte1 << 4 | byte2. */
uint32_t am_hal_pwrctrl_pwrmodctl_cpdlp_config(uint32_t cfg)
{
    uint8_t b0 = (uint8_t)cfg, b1 = (uint8_t)(cfg >> 8), b2 = (uint8_t)(cfg >> 16);
    if (((*(volatile uint32_t *)0xe000ed14u & 0x20000u) != 0u || (*(volatile uint32_t *)0xe000ed14u & 0x10000u) != 0u) &&
        b0 == 3u)
        return 1u;
    *(volatile uint32_t *)0xe001e300u = ((uint32_t)b0 << 8) | ((uint32_t)b1 << 4) | (uint32_t)b2;
    return 0u;
}

void am_hal_spotmgr_timer_restart(uint32_t ticks)
{
    volatile uint32_t *ctrl = (volatile uint32_t *)0x400083e0u;
    *ctrl = (*ctrl >> 1) << 1;
    *ctrl |= 2u;
    *ctrl &= ~2u;
    *(volatile uint32_t *)0x400083e8u = ticks * 6u;
    *(volatile uint32_t *)0x40008068u = 0xc0000000u;
    *(volatile uint32_t *)0xe000e288u = 0x40000u;
    *ctrl |= 1u;
}

/* ---- batch 19: FlashDB-style KV sector walk (0x544736) ---- */
extern uint32_t read_sector_info(void *db, uint32_t addr, void *sector, uint32_t traversal); /* 0x54418e */
extern uint32_t get_next_sector_addr(void *db, void *sector, uint32_t traversed_len);       /* 0x544374 */
typedef uint32_t (*g2_sector_cb_t)(void *sector, void *arg1, void *arg2);

void sector_iterator(void *db, uint8_t *sector, uint32_t status, void *arg1, void *arg2, g2_sector_cb_t callback,
                     uint32_t traversal_kv)
{
    uint8_t *d = (uint8_t *)db;
    uint32_t traversed = 0u;
    uint32_t addr = *(uint32_t *)(void *)(d + 20);
    do {
        traversed += *(uint32_t *)(void *)(d + 12);
        (void)read_sector_info(db, addr, sector, 0u);
        if ((uint8_t)status == 0u || (uint8_t)status == sector[1]) {
            if ((uint8_t)traversal_kv != 0u)
                (void)read_sector_info(db, addr, sector, 1u);
            if (callback != 0 && callback(sector, arg1, arg2) != 0u)
                return;
        }
        addr = get_next_sector_addr(db, sector, traversed);
    } while (addr != 0xffffffffu);
}

/* ---- batch 20 ---- */
const char *ble_hci_status_str(uint32_t status)
{
    switch ((uint8_t)status) {
    case 0u: return (const char *)0x78c99cu;
    case 1u: return (const char *)0x77d9d4u;
    case 2u: return (const char *)0x75d6b0u;
    case 3u: return (const char *)0x77d9e8u;
    case 4u: return (const char *)0x784ca0u;
    case 5u: return (const char *)0x774c6cu;
    case 6u: return (const char *)0x77d9fcu;
    case 7u: return (const char *)0x768c50u;
    case 8u: return (const char *)0x77da10u;
    case 9u: return (const char *)0x768c6cu;
    case 10u: return (const char *)0x746f2cu;
    case 11u: return (const char *)0x75d6d0u;
    case 12u: return (const char *)0x77da24u;
    case 13u: return (const char *)0x746f54u;
    case 14u: return (const char *)0x746f7cu;
    case 15u: return (const char *)0x73bab8u;
    case 16u: return (const char *)0x75177cu;
    case 17u: return (const char *)0x746fa4u;
    case 18u: return (const char *)0x75d6f0u;
    case 19u: return (const char *)0x7517a0u;
    case 20u: return (const char *)0x768c88u;
    case 21u: return (const char *)0x774c84u;
    case 22u: return (const char *)0x7517c4u;
    case 23u: return (const char *)0x77d984u;
    case 24u: return (const char *)0x77da38u;
    case 25u: return (const char *)0x784cb0u;
    case 26u: return (const char *)0x768ca4u;
    case 27u: return (const char *)0x77da4cu;
    case 28u: return (const char *)0x774c9cu;
    case 29u: return (const char *)0x774cb4u;
    case 30u: return (const char *)0x774cccu;
    case 31u: return (const char *)0x77da60u;
    case 32u: return (const char *)0x75d710u;
    case 33u: return (const char *)0x774ce4u;
    case 34u: return (const char *)0x77da74u;
    case 35u: return (const char *)0x75d730u;
    case 36u: return (const char *)0x77da88u;
    case 37u: return (const char *)0x75d750u;
    case 38u: return (const char *)0x768cc0u;
    case 39u: return (const char *)0x768cdcu;
    case 40u: return (const char *)0x784cc0u;
    case 41u: return (const char *)0x7517e8u;
    case 42u: return (const char *)0x75d770u;
    case 46u: return (const char *)0x746fccu;
    case 47u: return (const char *)0x774cfcu;
    case 48u: return (const char *)0x75180cu;
    case 50u: return (const char *)0x77da9cu;
    case 52u: return (const char *)0x774d14u;
    case 53u: return (const char *)0x77dab0u;
    case 54u: return (const char *)0x751830u;
    case 55u: return (const char *)0x73bae4u;
    case 56u: return (const char *)0x77dac4u;
    case 57u: return (const char *)0x746ff4u;
    case 58u: return (const char *)0x784cd0u;
    case 59u: return (const char *)0x751854u;
    case 60u: return (const char *)0x77dad8u;
    case 61u: return (const char *)0x73bb10u;
    case 62u: return (const char *)0x751878u;
    case 63u: return (const char *)0x774d2cu;
    case 64u: return (const char *)0x75189cu;
    case 65u: return (const char *)0x768cf8u;
    case 66u: return (const char *)0x75d790u;
    case 67u: return (const char *)0x784ce0u;
    case 68u: return (const char *)0x768d14u;
    case 69u: return (const char *)0x784cf0u;
    default: return (const char *)0x784c90u;
    }
}

/* ---- batch 21: SDK 5.1.0 spotmgr_buck_deepsleep_state_determine (PCM2.0) at 0x5a0204 ---- */
extern uint8_t g2_spotmgr_is_pcm2p0[];                                          /* RAM 0x20074f67 (pool 0x5a09e8) */
extern uint8_t g2_spotmgr_tempco_range[];                                       /* RAM 0x20074f74 (pool 0x5a09dc) */
extern uint8_t g2_spotmgr_frc_buck_act[];                                       /* RAM 0x20074f7b (pool 0x5a09ec) */
extern uint32_t am_hal_stimer_is_running(void);                                 /* 0x48d620 */

#define G2C_TMR_CTRL0(i) (*(volatile uint32_t *)(uintptr_t)(0x40008000u + ((uint32_t)(i) << 5) + 0x200u))
#define G2C_TMR_CLK(i) ((G2C_TMR_CTRL0(i) >> 8) & 0x1ffu)

void spotmgr_buck_deepsleep_state_determine_pcm2_0(void)
{
    uint32_t i;
    if (g2_spotmgr_is_pcm2p0[0] == 0u)
        return;
    if (g2_spotmgr_tempco_range[0] == 2u) {
        g2_spotmgr_frc_buck_act[0] = 1u;
        return;
    }
    if (am_hal_stimer_is_running() != 0u && (int32_t)(*(volatile uint32_t *)0x40008800u & 15u) >= 1 &&
        (int32_t)(*(volatile uint32_t *)0x40008800u & 15u) < 3) {
        g2_spotmgr_frc_buck_act[0] = 1u;
        return;
    }
    for (i = 0u; i < 16u; i++) {
        if ((G2C_TMR_CTRL0(i) & 1u) != 0u && ((*(volatile uint32_t *)0x40008010u >> i) & 1u) != 0u) {
            uint32_t c0 = G2C_TMR_CLK(i);
            (void)c0;
            if (G2C_TMR_CLK(i) < 6u ||
                (G2C_TMR_CLK(i) >= 19u && G2C_TMR_CLK(i) < 25u) ||
                (G2C_TMR_CLK(i) >= 256u && G2C_TMR_CLK(i) < 480u)) {
                g2_spotmgr_frc_buck_act[0] = 1u;
                return;
            }
        }
    }
    g2_spotmgr_frc_buck_act[0] = 0u;
}

/* ---- batch 22: compress-log record encoder (0x43cb84). ap is the IAR va_list (a plain pointer). ---- */
extern uint8_t g2_compress_log_seq[];                                           /* RAM 0x20074f9f (pool 0x43d108) */
extern uint32_t g2_strlen_44a43c(const char *s);                                /* 0x44a43c */
extern void compress_log_ring_write(void *rec, uint32_t len);                   /* 0x43ca50 */

static uint8_t *g2c_va_align8(uint8_t *ap)
{
    return (uint8_t *)(((uintptr_t)ap + 7u) & ~(uintptr_t)7u);
}

void compress_log_encode_record(uint32_t id, const char *fmt, uint8_t *ap)
{
    uint8_t rec[44];
    uint8_t maxargs;
    uint32_t level = (id >> 26) & 7u;
    uint16_t off = 0u, total = 12u;
    uint8_t nargs = 0u;
    uint8_t seq;
    uint32_t h;
    __aeabi_memset(rec, 44u, 0u);
    maxargs = (uint8_t)((id >> 22) & 15u);
    if ((g2_log_output_flags_get_43d0ce() & 4u) != 0u) {
        if ((uint8_t)level >= 6u)
            return;
    } else if ((g2_log_output_flags_get_43d0ce() & 1u) != 0u) {
        if (audio_log_policy_get_43d0da() < (uint8_t)level)
            return;
    }
    seq = g2_compress_log_seq[0];
    g2_compress_log_seq[0] = (uint8_t)(seq + 1u);
    h = 123u | ((uint32_t)seq << 8);
    h |= ((osKernelGetTickCount() % 1000u) & 0x3ffu) << 16;
    h |= 55u << 26;
    __builtin_memcpy(rec, &h, 4);
    h = (uint32_t)service_time_current_epoch_get();
    __builtin_memcpy(rec + 4, &h, 4);
    __builtin_memcpy(rec + 8, &id, 4);
    while (*fmt != 0 && off < 32u && nargs < maxargs) {
        uint8_t ll = 0u;
        if (*fmt != '%') {
            fmt++;
            continue;
        }
        fmt++;
        if (*fmt == '0' || *fmt == '-' || *fmt == '+' || *fmt == ' ' || *fmt == '#')
            fmt++;
        while ((uint8_t)(*fmt - '0') < 10u)
            fmt++;
        if (*fmt == '.') {
            fmt++;
            if (*fmt == '*') {
                ap += 4;
                fmt++;
            } else {
                while ((uint8_t)(*fmt - '0') < 10u)
                    fmt++;
            }
        }
        if (*fmt == 'l') {
            fmt++;
            if (*fmt == 'l') {
                fmt++;
                ll = 1u;
            }
        } else if (*fmt == 'h') {
            fmt++;
            if (*fmt == 'h')
                fmt++;
        }
        if (*fmt == 0)
            continue;
        switch (*fmt) {
        case '%':
            break;
        case 'F':
        case 'f':
            ap = g2c_va_align8(ap);
            if ((int32_t)off + 4 < 33) {
                double dv;
                float fv;
                __builtin_memcpy(&dv, ap, 8);
                fv = (float)dv;
                __builtin_memcpy(rec + 12 + off, &fv, 4);
                off = (uint16_t)(off + 4u);
                total = (uint16_t)(total + 4u);
            }
            ap += 8;
            nargs++;
            break;
        case 'X': case 'c': case 'd': case 'i': case 'o': case 'p': case 'u': case 'x':
            if ((int32_t)off + 4 < 33) {
                if (ll != 0u) {
                    ap = g2c_va_align8(ap);
                    __builtin_memcpy(rec + 12 + off, ap, 4);
                    ap += 8;
                } else {
                    __builtin_memcpy(rec + 12 + off, ap, 4);
                    ap += 4;
                }
                off = (uint16_t)(off + 4u);
                total = (uint16_t)(total + 4u);
            } else {
                if (ll != 0u)
                    ap = g2c_va_align8(ap) + 8;
                else
                    ap += 4;
            }
            nargs++;
            break;
        case 's':
            if ((int32_t)off + 16 < 33) {
                const char *s;
                uint32_t n, cpy, skip;
                __builtin_memcpy(&s, ap, 4);
                ap += 4;
                n = s != 0 ? g2_strlen_44a43c(s) : 0u;
                cpy = n < 16u ? n : 16u;
                skip = n >= 16u ? n - 16u : 0u;
                if (s != 0 && cpy != 0u)
                    __aeabi_memcpy(rec + 12 + off, s + skip, cpy);
                if (cpy < 16u)
                    __aeabi_memset(rec + 12 + off + cpy, 16u - cpy, 0u);
                off = (uint16_t)(off + 16u);
                total = (uint16_t)(total + 16u);
            } else {
                ap += 4;
            }
            nargs++;
            break;
        default:
            if ((int32_t)off + 4 < 33) {
                __builtin_memcpy(rec + 12 + off, ap, 4);
                off = (uint16_t)(off + 4u);
                total = (uint16_t)(total + 4u);
            }
            ap += 4;
            nargs++;
            break;
        }
        fmt++;
    }
    id = (id & ~0x3c00000u) | ((uint32_t)nargs << 22);
    __builtin_memcpy(rec + 8, &id, 4);
    compress_log_ring_write(rec, total);
}

/* ---- batch 23: spotmgr PCM2.2 power transition sequence 0 (0x5a1f04) ---- */
extern uint8_t g2_spotmgr_trim_table[];                                         /* RAM 0x2005665c (pool 0x5a2af8) */
extern uint32_t g2_spotmgr_boost_state;                                         /* RAM 0x200002a4 (pool 0x5a2b00) */
extern uint32_t g2_spotmgr_last_arg;                                            /* RAM 0x200742e4 (pool 0x5a2b08) */
extern uint32_t g2_spotmgr_last_state;                                          /* RAM 0x200742e8 (pool 0x5a2b0c) */
extern uint32_t g2_spotmgr_cur_core_trim;                                       /* RAM 0x200742d8 (pool 0x5a2b10) */
extern uint32_t g2_spotmgr_cur_ton_trim;                                        /* RAM 0x200742dc (pool 0x5a2d10) */
extern uint32_t g2_spotmgr_cur_tonadj_trim;                                     /* RAM 0x200742e0 (pool 0x5a2d14) */
extern uint32_t g2_spotmgr_cur_mem_trim;                                        /* RAM 0x200742d4 (pool 0x5a2d18) */
extern uint8_t g2_spotmgr_tick_flag[];                                          /* RAM 0x20004540 (pool 0x5a2d08) */
extern void spotmgr_power_ton_adjust_pcm2_2(uint32_t arg, uint32_t state);     /* 0x5a423c */
extern void am_hal_spotmgr_timer_stop(void);                                    /* 0x4802ce */
extern void am_hal_delay_us(uint32_t us);                                       /* 0x4807a0 */
extern void am_hal_spotmgr_pcm2_2_boost_timer_interrupt_service(void);          /* 0x5a40ca */
extern void am_hal_cachectrl_icache_disable(void);                              /* 0x474efa */
extern void am_hal_cachectrl_icache_enable(void);                               /* 0x474eb4 */

#define G2C_REG(a) (*(volatile uint32_t *)(uintptr_t)(a))

void transition_sequence_0(uint32_t from, uint32_t to, uint32_t arg)
{
    const uint8_t *ef = g2_spotmgr_trim_table + from * 4u + 4u;
    uint32_t to_core = g2_spotmgr_trim_table[to * 4u + 4u] & 0x7fu;
    uint32_t mem = (g2c_load32(ef) >> 21) & 0x7fu;
    uint32_t core = ef[0] & 0x7fu;
    uint32_t t;
    int32_t d;
    uint8_t icache = 0u;
    if ((G2C_REG(0x400083e0u) & 1u) != 0u) {
        if (from == g2_spotmgr_boost_state) {
            spotmgr_power_ton_adjust_pcm2_2(arg, from);
            G2C_REG(0x40020044u) = ((G2C_REG(0x40020044u) >> 7) << 7) | mem;
            am_hal_spotmgr_timer_stop();
            g2_spotmgr_tick_flag[0] = 26u;
            return;
        }
        if ((G2C_REG(0x400083e0u) & 1u) != 0u) {
            uint32_t i;
            for (i = 0u; i < 60u && (G2C_REG(0x40008064u) & 0x40000000u) == 0u; i++)
                am_hal_delay_us(1u);
            am_hal_spotmgr_pcm2_2_boost_timer_interrupt_service();
        }
    }
    g2_spotmgr_last_arg = arg;
    g2_spotmgr_last_state = from;
    g2_spotmgr_cur_ton_trim = (g2c_load32(ef) >> 7) & 0x3ffu;
    g2_spotmgr_cur_tonadj_trim = (g2c_load32(ef) >> 17) & 15u;
    g2_spotmgr_cur_mem_trim = mem;
    g2_spotmgr_cur_core_trim = core;
    spotmgr_power_ton_adjust_pcm2_2(arg, from);
    d = (int32_t)core - (int32_t)to_core;
    d = d >= 1 ? d * 2 : 0;
    t = (uint32_t)d + to_core;
    if (t >= 128u)
        G2C_REG(0x4002004cu) |= 0x7fu;
    else
        G2C_REG(0x4002004cu) = (G2C_REG(0x4002004cu) & ~0x7fu) | (t & 0x7fu);
    am_hal_delay_us(50u);
    G2C_REG(0x4002004cu) = ((G2C_REG(0x4002004cu) >> 7) << 7) | core;
    if ((G2C_REG(0xe000ed14u) & 0x20000u) != 0u) {
        am_hal_cachectrl_icache_disable();
        icache = 1u;
    }
    G2C_REG(0x4002037cu) |= 0x10000u;
    G2C_REG(0x4002037cu) |= 0x2000000u;
    am_hal_delay_us(20u);
    if (icache != 0u)
        am_hal_cachectrl_icache_enable();
    G2C_REG(0x40020080u) = (G2C_REG(0x40020080u) & ~(15u << 10)) | (((g2c_load32(ef) >> 17) & 15u) << 10);
    G2C_REG(0x40020080u) = ((G2C_REG(0x40020080u) >> 10) << 10) | ((g2c_load32(ef) >> 7) & 0x3ffu);
    G2C_REG(0x40020044u) = ((G2C_REG(0x40020044u) >> 7) << 7) | mem;
}

/* spotmgr PCM2.2 power transition sequence 1 (0x5a20e8) */
void transition_sequence_1(uint32_t from, uint32_t to, uint32_t arg)
{
    const uint8_t *ef = g2_spotmgr_trim_table + from * 4u + 4u;
    uint32_t to_core = g2_spotmgr_trim_table[to * 4u + 4u] & 0x7fu;
    uint32_t to_mem = (g2c_load32(g2_spotmgr_trim_table + to * 4u + 4u) >> 21) & 0x7fu;
    uint32_t mem = (g2c_load32(ef) >> 21) & 0x7fu;
    uint32_t core = ef[0] & 0x7fu;
    uint32_t t;
    int32_t d;
    uint8_t icache = 0u;
    if ((G2C_REG(0x400083e0u) & 1u) != 0u) {
        uint32_t i;
        for (i = 0u; i < 60u && (G2C_REG(0x40008064u) & 0x40000000u) == 0u; i++)
            am_hal_delay_us(1u);
        am_hal_spotmgr_pcm2_2_boost_timer_interrupt_service();
    }
    g2_spotmgr_last_arg = arg;
    g2_spotmgr_last_state = from;
    g2_spotmgr_cur_ton_trim = (g2c_load32(ef) >> 7) & 0x3ffu;
    g2_spotmgr_cur_tonadj_trim = (g2c_load32(ef) >> 17) & 15u;
    g2_spotmgr_cur_mem_trim = mem;
    g2_spotmgr_cur_core_trim = core;
    spotmgr_power_ton_adjust_pcm2_2(arg, from);
    d = (int32_t)core - (int32_t)to_core;
    d = d >= 1 ? d * 2 : 0;
    t = (uint32_t)d + to_core;
    if (t >= 128u)
        G2C_REG(0x4002004cu) |= 0x7fu;
    else
        G2C_REG(0x4002004cu) = (G2C_REG(0x4002004cu) & ~0x7fu) | (t & 0x7fu);
    d = (int32_t)mem - (int32_t)to_mem;
    d = d >= 1 ? d * 2 : 0;
    t = (uint32_t)d + to_mem;
    if (t >= 128u)
        G2C_REG(0x40020044u) |= 0x7fu;
    else
        G2C_REG(0x40020044u) = (G2C_REG(0x40020044u) & ~0x7fu) | (t & 0x7fu);
    am_hal_delay_us(50u);
    G2C_REG(0x40020044u) = ((G2C_REG(0x40020044u) >> 7) << 7) | mem;
    G2C_REG(0x40020080u) = (G2C_REG(0x40020080u) & ~(15u << 10)) | (((g2c_load32(ef) >> 17) & 15u) << 10);
    G2C_REG(0x40020080u) = ((G2C_REG(0x40020080u) >> 10) << 10) | ((g2c_load32(ef) >> 7) & 0x3ffu);
    am_hal_delay_us(5u);
    G2C_REG(0x4002004cu) = ((G2C_REG(0x4002004cu) >> 7) << 7) | core;
    if ((G2C_REG(0xe000ed14u) & 0x20000u) != 0u) {
        am_hal_cachectrl_icache_disable();
        icache = 1u;
    }
    G2C_REG(0x4002037cu) |= 0x10000u;
    G2C_REG(0x4002037cu) |= 8u;
    G2C_REG(0x4002037cu) |= 0x40u;
    am_hal_delay_us(20u);
    if (icache != 0u)
        am_hal_cachectrl_icache_enable();
}

extern uint8_t g2_spotmgr_ts21_flag;                                             /* RAM 0x20074f77 (pool 0x5a45cc) */

/* spotmgr PCM2.2 power transition sequence 21 (0x5a3cc6): core trim only */
void transition_sequence_21(uint32_t from, uint32_t to, uint32_t arg)
{
    const uint8_t *ef = g2_spotmgr_trim_table + from * 4u + 4u;
    uint32_t to_core = g2_spotmgr_trim_table[to * 4u + 4u] & 0x7fu;
    uint32_t mem = (g2c_load32(ef) >> 21) & 0x7fu;
    uint32_t core = ef[0] & 0x7fu;
    uint32_t t;
    int32_t d;
    uint8_t icache = 0u;
    if ((G2C_REG(0x400083e0u) & 1u) != 0u) {
        uint32_t i;
        for (i = 0u; i < 60u && (G2C_REG(0x40008064u) & 0x40000000u) == 0u; i++)
            am_hal_delay_us(1u);
        am_hal_spotmgr_pcm2_2_boost_timer_interrupt_service();
    }
    g2_spotmgr_last_arg = arg;
    g2_spotmgr_last_state = from;
    g2_spotmgr_cur_ton_trim = (g2c_load32(ef) >> 7) & 0x3ffu;
    g2_spotmgr_cur_tonadj_trim = (g2c_load32(ef) >> 17) & 15u;
    g2_spotmgr_cur_mem_trim = mem;
    g2_spotmgr_cur_core_trim = core;
    g2_spotmgr_ts21_flag = 1u;
    spotmgr_power_ton_adjust_pcm2_2(arg, from);
    d = (int32_t)core - (int32_t)to_core;
    d = d >= 1 ? d * 2 : 0;
    t = (uint32_t)d + to_core;
    if (t >= 128u)
        G2C_REG(0x4002004cu) |= 0x7fu;
    else
        G2C_REG(0x4002004cu) = (G2C_REG(0x4002004cu) & ~0x7fu) | (t & 0x7fu);
    am_hal_delay_us(50u);
    G2C_REG(0x4002004cu) = ((G2C_REG(0x4002004cu) >> 7) << 7) | core;
    if ((G2C_REG(0xe000ed14u) & 0x20000u) != 0u) {
        am_hal_cachectrl_icache_disable();
        icache = 1u;
    }
    G2C_REG(0x4002037cu) |= 0x10000u;
    G2C_REG(0x4002037cu) |= 0x2000000u;
    am_hal_delay_us(20u);
    if (icache != 0u)
        am_hal_cachectrl_icache_enable();
}

extern uint32_t g2_spotmgr_pcm21_cur_state;                                     /* RAM 0x20000298 (pool 0x5a1730) */
extern const uint32_t g2_spotmgr_pcm21_rank_a[];                                 /* RAM 0x200001f4 (pool 0x5a1734) */
extern const uint32_t g2_spotmgr_pcm21_rank_b[];                                 /* RAM 0x20000244 (pool 0x5a1be8) */
extern uint32_t g2_spotmgr_pcm21_mem_trim;                                       /* RAM 0x200742cc (pool 0x5a13e4) */
extern uint32_t g2_spotmgr_pcm21_core_trim;                                      /* RAM 0x200742d0 (pool 0x5a16f4) */
extern uint32_t g2_spotmgr_pcm21_ton_offset;                                     /* RAM 0x200742c8 (pool 0x5a16ec) */
extern uint8_t g2_spotmgr_pcm21_flag;                                            /* RAM 0x20074f69 (pool 0x5a13dc) */
extern uint8_t g_bSwitchingToHp;                                                 /* RAM 0x20074f6d (pool 0x5a16f8) */
extern void spotmgr_power_ton_adjust_pcm2_1(uint32_t arg, uint32_t state);     /* 0x5a0d9c */
extern void spotmgr_ldo_boost_pcm2_1(uint32_t on);                              /* 0x5a0ae8 */
extern void am_hal_spotmgr_timer_start(uint32_t ticks);                         /* 0x480240 */
extern void spotmgr_buck_trims_update_pcm2_1(void);                             /* 0x5a0b9c */
extern void spotmgr_ldo_boost_remove_pcm2_1(uint32_t arg);                      /* 0x5a0b54 */

static int g2c_pcm21_ton_state(uint32_t s)
{
    return s == 1u || s == 5u || s == 17u || s == 8u || s == 12u || s == 14u || s == 15u;
}

static uint32_t g2c_pcm21_ton_offset(const uint8_t *e)
{
    uint32_t ton = (g2c_load32(e) >> 7) & 0x3ffu;
    g2_spotmgr_pcm21_ton_offset = (ton + 7u >= 1024u) ? 1023u - ton : 7u;
    return (g2_spotmgr_pcm21_ton_offset + (g2c_load32(e) >> 7)) & 0x3ffu;
}

/* spotmgr PCM2.1 power trims update (0x5a0fc4) */
void spotmgr_power_trims_update_pcm2_1(uint32_t from, uint32_t to, uint32_t arg, uint32_t prev_arg)
{
    const uint8_t *ef = g2_spotmgr_trim_table + from * 4u + 4u;
    const uint8_t *et = g2_spotmgr_trim_table + to * 4u + 4u;
    const uint8_t *ec = g2_spotmgr_trim_table + g2_spotmgr_pcm21_cur_state * 4u + 4u;
    uint8_t icache = 0u;
    if (from == to) {
        if (arg != prev_arg)
            spotmgr_power_ton_adjust_pcm2_1(arg, from);
        return;
    }
    if (g2_spotmgr_pcm21_rank_a[to] < g2_spotmgr_pcm21_rank_a[from] ||
        g2_spotmgr_pcm21_rank_b[to] < g2_spotmgr_pcm21_rank_b[from]) {
        uint32_t m, c, ticks;
        int32_t dm, dc;
        if (arg != prev_arg || g2c_pcm21_ton_state(from) || g2c_pcm21_ton_state(to))
            spotmgr_power_ton_adjust_pcm2_1(arg, from);
        g2_spotmgr_pcm21_mem_trim = (g2c_load32(ef) >> 21) & 0x7fu;
        g2_spotmgr_pcm21_core_trim = ef[0] & 0x7fu;
        G2C_REG(0x40020080u) = (G2C_REG(0x40020080u) & ~(15u << 10)) | (((g2c_load32(ef) >> 17) & 15u) << 10);
        if ((G2C_REG(0x400083e0u) & 1u) == 0u) {
            G2C_REG(0x40020080u) = ((G2C_REG(0x40020080u) >> 10) << 10) | ((g2c_load32(ef) >> 7) & 0x3ffu);
            m = (g2c_load32(et) >> 21) & 0x7fu;
            c = et[0] & 0x7fu;
        } else {
            uint32_t v = g2c_pcm21_ton_offset(ef);
            G2C_REG(0x40020080u) = ((G2C_REG(0x40020080u) >> 10) << 10) | v;
            m = (g2c_load32(ec) >> 21) & 0x7fu;
            c = ec[0] & 0x7fu;
        }
        dm = (int32_t)(g2_spotmgr_pcm21_mem_trim - m);
        if (m < g2_spotmgr_pcm21_mem_trim)
            dm *= 2;
        dc = (int32_t)(g2_spotmgr_pcm21_core_trim - c);
        if (c < g2_spotmgr_pcm21_core_trim)
            dc *= 2;
        if ((uint32_t)dm + m >= 128u || (uint32_t)dc + c >= 128u || g2_spotmgr_pcm21_flag != 0u) {
            G2C_REG(0x40020044u) = ((G2C_REG(0x40020044u) >> 7) << 7) | g2_spotmgr_pcm21_mem_trim;
            G2C_REG(0x4002004cu) = ((G2C_REG(0x4002004cu) >> 7) << 7) | g2_spotmgr_pcm21_core_trim;
            ticks = g2_spotmgr_pcm21_flag != 0u ? 2000u : 200u;
        } else {
            G2C_REG(0x40020044u) = (G2C_REG(0x40020044u) & ~0x7fu) | (((uint32_t)dm + m) & 0x7fu);
            G2C_REG(0x4002004cu) = (G2C_REG(0x4002004cu) & ~0x7fu) | (((uint32_t)dc + c) & 0x7fu);
            ticks = 50u;
        }
        if ((G2C_REG(0x400083e0u) & 1u) == 0u) {
            spotmgr_ldo_boost_pcm2_1(1u);
            am_hal_spotmgr_timer_start(ticks);
            g2_spotmgr_pcm21_cur_state = to;
        } else {
            am_hal_spotmgr_timer_restart(ticks);
        }
        if ((to < 8u || to - 16u < 4u) && from - 8u < 8u) {
            if ((G2C_REG(0xe000ed14u) & 0x20000u) != 0u) {
                am_hal_cachectrl_icache_disable();
                icache = 1u;
            }
            G2C_REG(0x4002037cu) |= 0x10000u;
            g_bSwitchingToHp = 1u;
        }
        am_hal_delay_us(20u);
        if (icache != 0u)
            am_hal_cachectrl_icache_enable();
        return;
    }
    if ((G2C_REG(0x400083e0u) & 1u) != 0u &&
        (g2_spotmgr_pcm21_rank_a[g2_spotmgr_pcm21_cur_state] < g2_spotmgr_pcm21_rank_a[from] ||
         g2_spotmgr_pcm21_rank_b[g2_spotmgr_pcm21_cur_state] < g2_spotmgr_pcm21_rank_b[from])) {
        uint32_t v = g2c_pcm21_ton_offset(ef);
        G2C_REG(0x40020080u) = ((G2C_REG(0x40020080u) >> 10) << 10) | v;
    } else {
        G2C_REG(0x40020080u) = ((G2C_REG(0x40020080u) >> 10) << 10) | ((g2c_load32(ef) >> 7) & 0x3ffu);
    }
    G2C_REG(0x40020080u) = (G2C_REG(0x40020080u) & ~(15u << 10)) | (((g2c_load32(ef) >> 17) & 15u) << 10);
    if (g2_spotmgr_pcm21_flag != 0u || (G2C_REG(0x400083e0u) & 1u) == 0u) {
        G2C_REG(0x40020044u) = ((G2C_REG(0x40020044u) >> 7) << 7) | ((g2c_load32(ef) >> 21) & 0x7fu);
        G2C_REG(0x4002004cu) = ((G2C_REG(0x4002004cu) >> 7) << 7) | (ef[0] & 0x7fu);
    } else {
        g2_spotmgr_pcm21_mem_trim = (g2c_load32(ef) >> 21) & 0x7fu;
        g2_spotmgr_pcm21_core_trim = ef[0] & 0x7fu;
    }
    if (arg != prev_arg || g2c_pcm21_ton_state(from) || g2c_pcm21_ton_state(to))
        spotmgr_power_ton_adjust_pcm2_1(arg, from);
    if ((G2C_REG(0x400083e0u) & 1u) != 0u &&
        g2_spotmgr_pcm21_rank_a[g2_spotmgr_pcm21_cur_state] >= g2_spotmgr_pcm21_rank_a[from] &&
        g2_spotmgr_pcm21_rank_b[g2_spotmgr_pcm21_cur_state] >= g2_spotmgr_pcm21_rank_b[from]) {
        am_hal_spotmgr_timer_stop();
        spotmgr_buck_trims_update_pcm2_1();
        spotmgr_ldo_boost_remove_pcm2_1(0u);
    }
}

extern uint8_t g_bTxtXlate;                                                      /* RAM 0x20074f7f (pool 0x473460) */
extern int32_t decstr_to_int(const char *s, uint32_t *count);                    /* 0x472d9c */
extern uint32_t simple_strlen(const char *s);                                    /* 0x472ebc */
extern int32_t padbuffer(char *buf, uint8_t pad, int32_t n);                     /* 0x472ed4 */
extern int32_t ndigits_in_hex(uint64_t v);                                       /* 0x472d76 */
extern int32_t uint64_to_hexstr(uint64_t v, char *buf, uint8_t lower);           /* 0x472e48 */
extern int32_t ndigits_in_u64(uint64_t v);                                       /* 0x472d40 */
extern int32_t uint64_to_str(uint64_t v, char *buf);                             /* 0x472de0 */
extern int32_t ndigits_in_i64(uint64_t v);                                       /* 0x472d64 */
extern int32_t ftoa(float v, char *buf, int32_t precision);                      /* 0x472ef6 */

#define G2C_VA_U32(ap) (((ap) += 4), *(const uint32_t *)((ap) - 4))
static uint64_t g2c_va_u64(uint8_t **ap)
{
    uint8_t *p = (uint8_t *)(((uint32_t)*ap + 7u) & ~7u);
    *ap = p + 8;
    return *(const uint64_t *)p;
}

/* AmbiqSuite am_util_stdio_vsprintf (0x473036); stock adds '.*' and a plain
 * precision clamp for %s.  The IAR va_list is a plain pointer. */
uint32_t am_util_stdio_vsprintf(char *buf, const char *fmt, uint8_t *ap)
{
    uint32_t cnt = 0u;
    while (*fmt != 0) {
        int32_t prec = -1;
        int32_t width, n;
        uint32_t nc;
        uint8_t pad, lower = 0u, ll = 0u;
        if (*fmt != '%') {
            if (buf != 0) {
                if (*fmt == '\n' && g_bTxtXlate != 0u) {
                    *buf++ = '\r';
                    cnt++;
                }
                *buf++ = *fmt;
            }
            fmt++;
            cnt++;
            continue;
        }
        fmt++;
        pad = ' ';
        if (*fmt == '0') {
            pad = '0';
            fmt++;
        }
        width = decstr_to_int(fmt, &nc);
        fmt += nc;
        if (*fmt != 's' && width < 0)
            width = -width;
        if (*fmt == '.') {
            fmt++;
            if (*fmt == '*') {
                prec = (int32_t)G2C_VA_U32(ap);
                fmt++;
            } else {
                prec = decstr_to_int(fmt, &nc);
                fmt += nc;
            }
        }
        if (*fmt == 'l') {
            fmt++;
            if (*fmt == 'l') {
                fmt++;
                ll = 1u;
            }
        }
        switch (*fmt) {
        case 'c': {
            uint32_t c = G2C_VA_U32(ap);
            if (buf != 0)
                *buf++ = (char)c;
            cnt++;
            break;
        }
        case 's': {
            const char *s = (const char *)G2C_VA_U32(ap);
            uint32_t len = simple_strlen(s);
            if (prec >= 0 && (uint32_t)prec < len)
                len = (uint32_t)prec;
            if (width >= 1 && len < (uint32_t)width) {
                n = padbuffer(buf, pad, width - (int32_t)len);
                buf += buf != 0 ? n : 0;
                cnt += (uint32_t)n;
                width = 0;
            }
            while (*s != 0 && len != 0u) {
                if (buf != 0)
                    *buf++ = *s;
                s++;
                cnt++;
                len--;
            }
            if (width != 0 && len < (uint32_t)-width) {
                n = padbuffer(buf, pad, -width - (int32_t)len);
                buf += buf != 0 ? n : 0;
                cnt += (uint32_t)n;
            }
            break;
        }
        case 'x':
            lower = 1u;
            /* fall through */
        case 'X': {
            uint64_t v = ll != 0u ? g2c_va_u64(&ap) : (uint64_t)G2C_VA_U32(ap);
            if (width != 0) {
                width -= ndigits_in_hex(v);
                n = padbuffer(buf, pad, width);
                buf += buf != 0 ? n : 0;
                cnt += (uint32_t)n;
            }
            n = uint64_to_hexstr(v, buf, lower);
            if (buf != 0)
                buf += n;
            cnt += (uint32_t)n;
            break;
        }
        case 'u': {
            uint64_t v = ll != 0u ? g2c_va_u64(&ap) : (uint64_t)G2C_VA_U32(ap);
            if (width != 0) {
                width -= ndigits_in_u64(v);
                n = padbuffer(buf, pad, width);
                buf += buf != 0 ? n : 0;
                cnt += (uint32_t)n;
            }
            n = uint64_to_str(v, buf);
            if (buf != 0)
                buf += n;
            cnt += (uint32_t)n;
            break;
        }
        case 'd':
        case 'i': {
            int64_t sv = ll != 0u ? (int64_t)g2c_va_u64(&ap) : (int64_t)(int32_t)G2C_VA_U32(ap);
            uint64_t v;
            uint8_t neg;
            if (sv < 0) {
                v = (uint64_t)-sv;
                neg = 1u;
            } else {
                v = (uint64_t)sv;
                neg = 0u;
            }
            if (width != 0) {
                width -= ndigits_in_i64(v);
                if (neg != 0u) {
                    width--;
                    if (pad == '0') {
                        if (buf != 0)
                            *buf++ = '-';
                        cnt++;
                    }
                }
                n = padbuffer(buf, pad, width);
                buf += buf != 0 ? n : 0;
                cnt += (uint32_t)n;
                if (neg != 0u && pad == ' ') {
                    if (buf != 0)
                        *buf++ = '-';
                    cnt++;
                }
            } else if (neg != 0u) {
                if (buf != 0)
                    *buf++ = '-';
                cnt++;
            }
            n = uint64_to_str(v, buf);
            if (buf != 0)
                buf += n;
            cnt += (uint32_t)n;
            break;
        }
        case 'f':
        case 'F':
            if (buf != 0) {
                uint64_t bits = g2c_va_u64(&ap);
                double d;
                __builtin_memcpy(&d, &bits, 8u);
                *(uint32_t *)buf = 20u;
                n = ftoa((float)d, buf, prec);
                if (n < 0) {
                    *(uint32_t *)buf = n == -1 ? 0x302e30u : n == -2 ? 0x232e23u : 0x3f2e3fu;
                    n = 3;
                }
                cnt += (uint32_t)n;
                buf += n;
            }
            break;
        default:
            if (buf != 0)
                *buf++ = *fmt;
            cnt++;
            break;
        }
        fmt++;
    }
    if (buf != 0)
        *buf = 0;
    return cnt;
}

/* Shared PCM2.2 transition head (0x5a2c30 shape): wait out a running boost
 * timer, then latch the 'from' state's trims into the current-trim cells. */
static uint32_t g2c_pcm22_latch(uint32_t from, uint32_t arg)
{
    const uint8_t *ef = g2_spotmgr_trim_table + from * 4u + 4u;
    uint32_t core = ef[0] & 0x7fu;
    if ((G2C_REG(0x400083e0u) & 1u) != 0u) {
        uint32_t i;
        for (i = 0u; i < 60u && (G2C_REG(0x40008064u) & 0x40000000u) == 0u; i++)
            am_hal_delay_us(1u);
        am_hal_spotmgr_pcm2_2_boost_timer_interrupt_service();
    }
    g2_spotmgr_last_arg = arg;
    g2_spotmgr_last_state = from;
    g2_spotmgr_cur_ton_trim = (g2c_load32(ef) >> 7) & 0x3ffu;
    g2_spotmgr_cur_tonadj_trim = (g2c_load32(ef) >> 17) & 15u;
    g2_spotmgr_cur_mem_trim = (g2c_load32(ef) >> 21) & 0x7fu;
    g2_spotmgr_cur_core_trim = core;
    return core;
}

/* spotmgr PCM2.2 transition sequence 8 (0x5a2c30) */
void transition_sequence_8(uint32_t from, uint32_t to, uint32_t arg)
{
    (void)to;
    (void)g2c_pcm22_latch(from, arg);
    spotmgr_power_ton_adjust_pcm2_2(arg, from);
}

/* spotmgr PCM2.2 transition sequence 10 (0x5a2e10): same body as 8 */
void transition_sequence_10(uint32_t from, uint32_t to, uint32_t arg)
{
    (void)to;
    (void)g2c_pcm22_latch(from, arg);
    spotmgr_power_ton_adjust_pcm2_2(arg, from);
}

/* spotmgr PCM2.2 transition sequence 14 (0x5a34ca): latch, then core trim to VDDC (0x4002004c) */
void transition_sequence_14(uint32_t from, uint32_t to, uint32_t arg)
{
    uint32_t core;
    (void)to;
    core = g2c_pcm22_latch(from, arg);
    G2C_REG(0x4002004cu) = ((G2C_REG(0x4002004cu) >> 7) << 7) | core;
}

/* spotmgr PCM2.2 transition sequence 16 (0x5a36ac): latch, then the 'from'
 * slot of the packed word at trim table +100 into 0x40020048 bits 0..6 */
void transition_sequence_16(uint32_t from, uint32_t to, uint32_t arg)
{
    uint32_t w = g2c_load32(g2_spotmgr_trim_table + 100u);
    uint32_t v = (w >> ((from & 3u) * 7u)) & 0x7fu;
    (void)to;
    (void)g2c_pcm22_latch(from, arg);
    G2C_REG(0x40020048u) = (G2C_REG(0x40020048u) & ~0x7fu) | v;
}

/* spotmgr PCM2.2 transition sequence 23 (0x5a3fe8): same body as 8 */
void transition_sequence_23(uint32_t from, uint32_t to, uint32_t arg)
{
    (void)to;
    (void)g2c_pcm22_latch(from, arg);
    spotmgr_power_ton_adjust_pcm2_2(arg, from);
}

typedef void (*g2_pcm22_seq_fn)(uint32_t from, uint32_t to, uint32_t arg, uint32_t prev_arg);
extern g2_pcm22_seq_fn g2_spotmgr_pcm22_seq_table[];                            /* RAM 0x200002a8 (pool 0x5a4e60) */
extern void spotmgr_temperature_transition_separate_pcm2_2(uint32_t from, uint32_t to, uint32_t arg, uint32_t prev_arg); /* 0x5a44ba */
extern uint32_t spotmgr_state_transition_sequence_determine_pcm2_2(uint32_t from, uint32_t to, uint8_t *seq); /* 0x5a4334 */

/* spotmgr PCM2.2 power trims update (0x5a453c): split a temperature change
 * out first, then run the transition sequence picked for (from, to). */
void spotmgr_power_trims_update_pcm2_2(uint32_t from, uint32_t to, uint32_t arg, uint32_t prev_arg)
{
    uint8_t seq = 26u;
    if (from == to) {
        if (arg != prev_arg)
            spotmgr_power_ton_adjust_pcm2_2(arg, from);
        return;
    }
    if ((from >> 2) == (to >> 2)) {
        spotmgr_temperature_transition_separate_pcm2_2(from, to, arg, prev_arg);
        return;
    }
    if ((from & 3u) != (to & 3u)) {
        uint32_t mid = ((to >> 2) << 2) | (from & 3u);
        spotmgr_temperature_transition_separate_pcm2_2(mid, to, arg, prev_arg);
        to = mid;
    }
    if (spotmgr_state_transition_sequence_determine_pcm2_2(from, to, &seq) == 0u)
        g2_spotmgr_pcm22_seq_table[seq](from, to, arg, prev_arg);
}

/* spotmgr PCM2.2 transition sequence 7 (0x5a29a0): latch, boost VDDC by
 * 0.9 x (core - state-1 core), clamp-step VDDF, arm the 50-tick boost timer */
void transition_sequence_7(uint32_t from, uint32_t to, uint32_t arg)
{
    uint32_t to_mem = (g2c_load32(g2_spotmgr_trim_table + to * 4u + 4u) >> 21) & 0x7fu;
    uint32_t mem = (g2c_load32(g2_spotmgr_trim_table + from * 4u + 4u) >> 21) & 0x7fu;
    uint32_t core, c, t;
    int32_t d;
    core = g2c_pcm22_latch(from, arg);
    spotmgr_power_ton_adjust_pcm2_2(arg, from);
    c = (uint32_t)((float)(core - (g2_spotmgr_trim_table[8] & 0x7fu)) * 0.9f);
    t = c + core;
    if (t >= 128u)
        G2C_REG(0x4002004cu) |= 0x7fu;
    else
        G2C_REG(0x4002004cu) = (G2C_REG(0x4002004cu) & ~0x7fu) | (t & 0x7fu);
    d = (int32_t)mem - (int32_t)to_mem;
    d = d >= 1 ? d * 2 : 0;
    t = (uint32_t)d + to_mem;
    if (t >= 128u)
        G2C_REG(0x40020044u) |= 0x7fu;
    else
        G2C_REG(0x40020044u) = (G2C_REG(0x40020044u) & ~0x7fu) | (t & 0x7fu);
    g2_spotmgr_boost_state = from;
    am_hal_spotmgr_timer_start(50u);
    g2_spotmgr_tick_flag[0] = 7u;
}

extern uint32_t am_hal_delay_us_status_change(uint32_t us, uint32_t addr, uint32_t mask, uint32_t value); /* 0x4807fc */

/* spotmgr PCM2.2 transition sequence 5 (0x5a26be) */
void transition_sequence_5(uint32_t from, uint32_t to, uint32_t arg)
{
    const uint8_t *ef = g2_spotmgr_trim_table + from * 4u + 4u;
    uint32_t mem = (g2c_load32(ef) >> 21) & 0x7fu;
    uint32_t core = ef[0] & 0x7fu;
    uint32_t i;
    uint8_t forced = 0u;
    (void)to;
    if ((G2C_REG(0x400083e0u) & 1u) != 0u) {
        if (from == g2_spotmgr_boost_state) {
            spotmgr_power_ton_adjust_pcm2_2(arg, from);
            G2C_REG(0x40020044u) = ((G2C_REG(0x40020044u) >> 7) << 7) | mem;
            am_hal_spotmgr_timer_stop();
            g2_spotmgr_tick_flag[0] = 26u;
            return;
        }
        if ((G2C_REG(0x400083e0u) & 1u) != 0u) {
            for (i = 0u; i < 60u && (G2C_REG(0x40008064u) & 0x40000000u) == 0u; i++)
                am_hal_delay_us(1u);
            am_hal_spotmgr_pcm2_2_boost_timer_interrupt_service();
        }
    }
    g2_spotmgr_last_arg = arg;
    g2_spotmgr_last_state = from;
    g2_spotmgr_cur_ton_trim = (g2c_load32(ef) >> 7) & 0x3ffu;
    g2_spotmgr_cur_tonadj_trim = (g2c_load32(ef) >> 17) & 15u;
    g2_spotmgr_cur_mem_trim = mem;
    g2_spotmgr_cur_core_trim = core;
    spotmgr_power_ton_adjust_pcm2_2(arg, from);
    G2C_REG(0x40021000u) = (G2C_REG(0x40021000u) & ~3u) | 1u;
    for (i = 0u; i < 20u && ((G2C_REG(0x40021000u) >> 2) & 1u) == 0u; i++)
        am_hal_delay_us(1u);
    G2C_REG(0x4002037cu) &= ~8u;
    G2C_REG(0x4002037cu) &= ~0x40u;
    G2C_REG(0x4002037cu) |= 0x2000000u;
    if ((G2C_REG(0x40004044u) & 0x20u) == 0u) {
        G2C_REG(0x40004044u) |= 0x20u;
        am_hal_delay_us(1u);
        (void)am_hal_delay_us_status_change(15u, 0x40004030u, 0x1000000u, 0x1000000u);
        forced = 1u;
    }
    if ((G2C_REG(0x40004030u) & 0x1000000u) != 0u) {
        G2C_REG(0x40021000u) = (G2C_REG(0x40021000u) & ~3u) | 2u;
        for (i = 0u; i < 20u && ((G2C_REG(0x40021000u) >> 2) & 1u) == 0u; i++)
            am_hal_delay_us(1u);
    }
    if (forced != 0u)
        G2C_REG(0x40004044u) &= ~0x20u;
    G2C_REG(0x40020080u) = (G2C_REG(0x40020080u) & ~(15u << 10)) | (((g2c_load32(ef) >> 17) & 15u) << 10);
    G2C_REG(0x40020080u) = ((G2C_REG(0x40020080u) >> 10) << 10) | ((g2c_load32(ef) >> 7) & 0x3ffu);
    G2C_REG(0x40020044u) = ((G2C_REG(0x40020044u) >> 7) << 7) | mem;
}

/* PCM2.2 LP->HP switch common to transition sequences 11/13 (0x5a2fc4..0x5a30a0):
 * request HP via 0x40021000, clear 0x4002037c bits 6/3, set bit 25, force
 * 0x40004044 bit 5 while waiting on 0x40004030 bit 24 */
static void g2c_pcm22_hp_switch(void)
{
    uint32_t i;
    uint8_t forced = 0u;
    G2C_REG(0x40021000u) = (G2C_REG(0x40021000u) & ~3u) | 1u;
    for (i = 0u; i < 20u && ((G2C_REG(0x40021000u) >> 2) & 1u) == 0u; i++)
        am_hal_delay_us(1u);
    G2C_REG(0x4002037cu) &= ~0x40u;
    G2C_REG(0x4002037cu) &= ~8u;
    G2C_REG(0x4002037cu) |= 0x2000000u;
    if ((G2C_REG(0x40004044u) & 0x20u) == 0u) {
        G2C_REG(0x40004044u) |= 0x20u;
        am_hal_delay_us(1u);
        (void)am_hal_delay_us_status_change(15u, 0x40004030u, 0x1000000u, 0x1000000u);
        forced = 1u;
    }
    if ((G2C_REG(0x40004030u) & 0x1000000u) != 0u) {
        G2C_REG(0x40021000u) = (G2C_REG(0x40021000u) & ~3u) | 2u;
        for (i = 0u; i < 20u && ((G2C_REG(0x40021000u) >> 2) & 1u) == 0u; i++)
            am_hal_delay_us(1u);
    }
    if (forced != 0u)
        G2C_REG(0x40004044u) &= ~0x20u;
}

/* spotmgr PCM2.2 transition sequence 11 (0x5a2eea) */
void transition_sequence_11(uint32_t from, uint32_t to, uint32_t arg)
{
    const uint8_t *ef = g2_spotmgr_trim_table + from * 4u + 4u;
    uint32_t to_core = g2_spotmgr_trim_table[to * 4u + 4u] & 0x7fu;
    uint32_t mem = (g2c_load32(ef) >> 21) & 0x7fu;
    uint32_t core, t;
    int32_t d;
    core = g2c_pcm22_latch(from, arg);
    g2c_pcm22_hp_switch();
    G2C_REG(0x40020080u) = (G2C_REG(0x40020080u) & ~(15u << 10)) | (((g2c_load32(ef) >> 17) & 15u) << 10);
    G2C_REG(0x40020080u) = ((G2C_REG(0x40020080u) >> 10) << 10) | ((g2c_load32(ef) >> 7) & 0x3ffu);
    G2C_REG(0x40020044u) = ((G2C_REG(0x40020044u) >> 7) << 7) | mem;
    d = (int32_t)core - (int32_t)to_core;
    d = d >= 1 ? d * 2 : 0;
    t = (uint32_t)d + to_core;
    if (t >= 128u)
        G2C_REG(0x4002004cu) |= 0x7fu;
    else
        G2C_REG(0x4002004cu) = (G2C_REG(0x4002004cu) & ~0x7fu) | (t & 0x7fu);
    am_hal_delay_us(50u);
    G2C_REG(0x4002004cu) = ((G2C_REG(0x4002004cu) >> 7) << 7) | core;
    spotmgr_power_ton_adjust_pcm2_2(arg, from);
}

/* spotmgr PCM2.2 transition sequence 13 (0x5a326c): boost then HP->LP switch */
void transition_sequence_13(uint32_t from, uint32_t to, uint32_t arg)
{
    const uint8_t *ef = g2_spotmgr_trim_table + from * 4u + 4u;
    uint32_t to_mem = (g2c_load32(g2_spotmgr_trim_table + to * 4u + 4u) >> 21) & 0x7fu;
    uint32_t mem = (g2c_load32(ef) >> 21) & 0x7fu;
    uint32_t core, c, t, i;
    int32_t d;
    uint8_t forced = 0u;
    core = g2c_pcm22_latch(from, arg);
    spotmgr_power_ton_adjust_pcm2_2(arg, from);
    c = (uint32_t)((float)(core - (g2_spotmgr_trim_table[8] & 0x7fu)) * 0.9f);
    t = c + core;
    if (t >= 128u)
        G2C_REG(0x4002004cu) |= 0x7fu;
    else
        G2C_REG(0x4002004cu) = (G2C_REG(0x4002004cu) & ~0x7fu) | (t & 0x7fu);
    d = (int32_t)mem - (int32_t)to_mem;
    d = d >= 1 ? d * 2 : 0;
    t = (uint32_t)d + to_mem;
    if (t >= 128u)
        G2C_REG(0x40020044u) |= 0x7fu;
    else
        G2C_REG(0x40020044u) = (G2C_REG(0x40020044u) & ~0x7fu) | (t & 0x7fu);
    am_hal_delay_us(50u);
    G2C_REG(0x40020044u) = ((G2C_REG(0x40020044u) >> 7) << 7) | mem;
    G2C_REG(0x40020080u) = (G2C_REG(0x40020080u) & ~(15u << 10)) | (((g2c_load32(ef) >> 17) & 15u) << 10);
    G2C_REG(0x40020080u) = ((G2C_REG(0x40020080u) >> 10) << 10) | ((g2c_load32(ef) >> 7) & 0x3ffu);
    am_hal_delay_us(5u);
    G2C_REG(0x4002004cu) = ((G2C_REG(0x4002004cu) >> 7) << 7) | core;
    G2C_REG(0x40021000u) = (G2C_REG(0x40021000u) & ~3u) | 1u;
    for (i = 0u; i < 20u && ((G2C_REG(0x40021000u) >> 2) & 1u) == 0u; i++)
        am_hal_delay_us(1u);
    G2C_REG(0x4002037cu) |= 0x40u;
    G2C_REG(0x4002037cu) |= 8u;
    G2C_REG(0x4002037cu) &= ~0x2000000u;
    if ((G2C_REG(0x40004044u) & 0x20u) == 0u) {
        G2C_REG(0x40004044u) |= 0x20u;
        am_hal_delay_us(1u);
        (void)am_hal_delay_us_status_change(15u, 0x40004030u, 0x1000000u, 0x1000000u);
        forced = 1u;
    }
    if ((G2C_REG(0x40004030u) & 0x1000000u) != 0u) {
        G2C_REG(0x40021000u) = (G2C_REG(0x40021000u) & ~3u) | 2u;
        for (i = 0u; i < 20u && ((G2C_REG(0x40021000u) >> 2) & 1u) == 0u; i++)
            am_hal_delay_us(1u);
    }
    if (forced != 0u)
        G2C_REG(0x40004044u) &= ~0x20u;
}

/* SPOT manager PCM2.0 temperature-compensation postponement */
extern void vddc_vddf_tempco(uint8_t temp);                                       /* 0x5a001c */
extern uint8_t g2_spotmgr_pcm20_tempco_temp;                                      /* RAM 0x20074f74 (pool 0x5a09dc) */
extern uint8_t g2_spotmgr_pcm20_tempco_postponed;                                 /* RAM 0x20074f71 (pool 0x5a09e0) */
extern uint8_t g2_spotmgr_pcm20_tempco_pending;                                   /* RAM 0x20074f72 (pool 0x5a09e4) */

/* 0x5a00c8: record the temperature; apply now unless postponed */
void vddc_vddf_tempco_top(uint8_t temp)
{
    uint32_t pm = am_hal_interrupt_master_disable();
    g2_spotmgr_pcm20_tempco_temp = temp;
    if (g2_spotmgr_pcm20_tempco_postponed != 0u)
        g2_spotmgr_pcm20_tempco_pending = 1u;
    else
        vddc_vddf_tempco(temp);
    __asm volatile("msr primask, %0" ::"r"(pm) : "memory");
}

/* 0x5a07e6 */
uint32_t am_hal_spotmgr_pcm2_0_tempco_postpone(void)
{
    g2_spotmgr_pcm20_tempco_postponed = 1u;
    return 0u;
}

/* 0x5a07f0: apply a postponed update and clear the postpone flag */
uint32_t am_hal_spotmgr_pcm2_0_tempco_pending_handle(void)
{
    uint32_t pm = am_hal_interrupt_master_disable();
    if (g2_spotmgr_pcm20_tempco_pending != 0u) {
        vddc_vddf_tempco(g2_spotmgr_pcm20_tempco_temp);
        g2_spotmgr_pcm20_tempco_pending = 0u;
    }
    g2_spotmgr_pcm20_tempco_postponed = 0u;
    __asm volatile("msr primask, %0" ::"r"(pm) : "memory");
    return 0u;
}

extern uint32_t g2_spotmgr_chip_rev;                                              /* RAM 0x200001e8 (pool 0x5a0a5c) */
extern uint8_t g2_spotmgr_pcm20_rev_flag_a;                                       /* RAM 0x20074f6e (pool 0x5a0a34) */
extern uint8_t g2_spotmgr_pcm20_rev_flag_b;                                       /* RAM 0x20074f6f (pool 0x5a09d0) */
extern uint8_t g2_spotmgr_pcm20_rev_flag_c;                                       /* RAM 0x20074f70 (pool 0x5a0a68) */
extern uint32_t g2_spotmgr_info_words[];                                          /* RAM 0x20071948 (pool 0x5a0a60), word 0x44 used */

/* 0x5a08e4: classify silicon revision (0x4002000c low byte vs chip_rev) */
uint32_t am_hal_spotmgr_pcm2_0_init(void)
{
    uint32_t w;
    g2_spotmgr_pcm20_rev_flag_a = ((G2C_REG(0x4002000cu) & 0xffu) == 0x21u && g2_spotmgr_chip_rev == 2u) ? 1u : 0u;
    if (((G2C_REG(0x4002000cu) & 0xffu) == 0x21u && g2_spotmgr_chip_rev == 2u) ||
        ((G2C_REG(0x4002000cu) & 0xffu) == 0x21u && g2_spotmgr_chip_rev == 3u) ||
        ((G2C_REG(0x4002000cu) & 0xffu) == 0x22u && g2_spotmgr_chip_rev == 0u))
        g2_spotmgr_pcm20_rev_flag_b = 1u;
    else
        g2_spotmgr_pcm20_rev_flag_b = 0u;
    if ((G2C_REG(0x4002000cu) & 0xffu) == 0x22u && g2_spotmgr_chip_rev == 1u) {
        g2_spotmgr_pcm20_rev_flag_c = 1u;
    } else if ((G2C_REG(0x4002000cu) & 0xffu) == 0x23u && g2_spotmgr_chip_rev == 0u) {
        uint8_t skip;
        w = g2_spotmgr_info_words[0x44u / 4u];
        if ((w & 0x3fe00000u) == 0x31800000u && ((g2_spotmgr_info_words[0x44u / 4u] >> 16) & 0x1fu) >= 20u &&
            (g2_spotmgr_info_words[0x44u / 4u] << 16) == 0u)
            skip = 1u;
        else
            skip = (((g2_spotmgr_info_words[0x44u / 4u] >> 25) & 0x1fu) >= 25u &&
                    (g2_spotmgr_info_words[0x44u / 4u] << 16) == 0u) ? 1u : 0u;
        g2_spotmgr_pcm20_rev_flag_c = skip != 0u ? 0u : 1u;
    } else {
        g2_spotmgr_pcm20_rev_flag_c = 0u;
    }
    return 0u;
}

/* XIP flash access bracket (0x46f65e / 0x46f674): hold the MSPI flash mutex and,
 * unless the font-flash mode is active, park/restore the display brightness */
extern void mspi_flash_mutex_lock(void);                                          /* 0x46f5a6 */
extern void mspi_flash_mutex_unlock(void);                                        /* 0x46f604 */
extern void brightness_open_prepare(void);                                        /* 0x46f52c */
extern void brightness_close_prepare(void);                                       /* 0x46f50c */
extern uint8_t audio_uart_font_flash_mode;                                        /* RAM 0x20074fb8 (pool 0x4702d4) */

void xip_flash_access_begin(void)
{
    mspi_flash_mutex_lock();
    if (audio_uart_font_flash_mode != 1u)
        brightness_open_prepare();
}

void xip_flash_access_end(void)
{
    if (audio_uart_font_flash_mode != 1u)
        brightness_close_prepare();
    mspi_flash_mutex_unlock();
}

/* I2S interrupt clear / status (0x590818 / 0x590848); handle magic 0x1125125,
 * module index at handle[1], registers at 0x40208000 + idx*0x1000 */
uint32_t am_hal_i2s_interrupt_clear(uint32_t *handle, uint32_t status)
{
    uint32_t idx;
    if (handle == 0 || (handle[0] & 0x01ffffffu) != 0x1125125u)
        return 2u;
    idx = handle[1];
    G2C_REG(0x40208000u + (idx << 12) + 0x308u) = status;
    (void)G2C_REG(0x40208000u + (idx << 12) + 0x304u);
    return 0u;
}

uint32_t am_hal_i2s_interrupt_status_get(uint32_t *handle, uint32_t *status, uint8_t enabled_only)
{
    uint32_t idx;
    if (handle == 0 || (handle[0] & 0x01ffffffu) != 0x1125125u)
        return 2u;
    idx = handle[1];
    if (enabled_only != 0u) {
        *status = G2C_REG(0x40208000u + (idx << 12) + 0x304u);
        *status = *status & G2C_REG(0x40208000u + (idx << 12) + 0x300u);
    } else {
        *status = G2C_REG(0x40208000u + (idx << 12) + 0x304u);
    }
    return 0u;
}

/* 0x471cae: am_hal_timer_config_t defaults (clock 1, function 1, compares ~0) */
uint32_t am_hal_timer_default_config_set(uint8_t *cfg)
{
    *(uint16_t *)(cfg + 0) = 1u;
    cfg[2] = 1u;
    *(uint32_t *)(cfg + 16) = 0xffffffffu;
    *(uint32_t *)(cfg + 20) = 0xffffffffu;
    cfg[3] = 0u;
    cfg[4] = 0u;
    cfg[5] = 0u;
    *(uint16_t *)(cfg + 6) = 1u;
    *(uint32_t *)(cfg + 12) = 0u;
    return 0u;
}

/* OTP word access (0x51381a / 0x513850): OTP array at 0x400c2000 + offset */
extern uint32_t validate_otp_offset(uint32_t offset);                             /* 0x5137c4 */
extern uint32_t otp_access_ready_wait(void);                                      /* 0x5137de */

uint32_t am_hal_otp_read_word(uint32_t offset, uint32_t *value)
{
    uint32_t st = validate_otp_offset(offset);
    if (st != 0u)
        return st;
    if (value == 0)
        return 6u;
    st = otp_access_ready_wait();
    if (st != 0u) {
        *value = 0u;
        return st;
    }
    *value = G2C_REG(0x400c2000u + offset);
    return st;
}

uint32_t am_hal_otp_write_word(uint32_t offset, uint32_t value)
{
    uint32_t st = validate_otp_offset(offset);
    if (st != 0u)
        return st;
    st = otp_access_ready_wait();
    if (st != 0u)
        return st;
    G2C_REG(0x400c2000u + offset) = value;
    while ((G2C_REG(0x400c1f04u) & 1u) == 0u) {
    }
    while ((G2C_REG(0x40014ac4u) & 1u) != 0u) {
    }
    if ((G2C_REG(0x400c2000u + offset) & value) != value)
        return 1u;
    return 0u;
}

/* ADC IRTT (0x55dbf0 / 0x55dc5e); handle magic 0x1afafaf, register 0x40038040 */
uint32_t am_hal_adc_configure_irtt(uint32_t *handle, const uint8_t *cfg)
{
    if (handle == 0 || (handle[0] & 0x01ffffffu) != 0x1afafafu)
        return 2u;
    G2C_REG(0x40038040u) = (((uint32_t)cfg[1] << 16) & 0x70000u) | (g2c_load32(cfg + 4) & 0x3ffu);
    return 0u;
}

uint32_t am_hal_adc_irtt_disable(uint32_t *handle)
{
    if (handle == 0 || (handle[0] & 0x01ffffffu) != 0x1afafafu)
        return 2u;
    G2C_REG(0x40038040u) &= ~0x80000000u;
    return 0u;
}

/* 0x55e7fa: blocking UART send on channel ch (<4): row[24] = opened,
 * row[25] = tx-done flag set by the callback, row+4 = HAL handle */
extern void audio_uart_lv_memzero_48949c(void *dst, uint32_t len);                /* 0x48949c */
extern uint32_t am_hal_uart_transfer(void *handle, void *xfer);                   /* 0x58e3f8 */

uint32_t uart_channel_send(uint8_t ch, const void *buf, uint32_t len)
{
    uint32_t xfer[14];
    uint8_t *row;
    uint32_t st, i;
    audio_uart_lv_memzero_48949c(xfer, sizeof xfer);
    if (ch >= 4u)
        return 1u;
    row = g2_uart_channel_rows_bytes + (uint32_t)ch * 28u;
    if (row[24] != 1u)
        return 1u;
    xfer[0] = (uint32_t)(uintptr_t)buf;
    xfer[1] = len;
    ((uint8_t *)xfer)[52] = 0u;
    xfer[3] = 0u;
    xfer[4] = 0u;
    row[25] = 0u;
    st = am_hal_uart_transfer((void *)(uintptr_t)g2c_load32(row + 4), xfer);
    for (i = 0u; i < 1000u && row[25] != 1u; i++)
        g2_norflash_delay_us_491102(10u);
    return st != 0u ? 1u : 0u;
}

/* cordio DM address-type mapping (0x4d2a84 / 0x4d2aa8): privacy enabled when
 * dmCb.byte22 != 0 (dmCb RAM 0x20073b78, pool 0x4d2ae8) */
extern uint8_t audio_ble_dm_handler_state[];                                      /* RAM 0x20073b78 (pool 0x4d2ae8) */
extern uint8_t dmScanPhyToIdx(uint8_t phy_mask, uint8_t phy);                    /* 0x4d2b00 */

uint8_t DmLlAddrType(uint8_t addr_type)
{
    uint8_t t = addr_type;
    if (audio_ble_dm_handler_state[22] != 0u) {
        if (addr_type == 0u)
            t = 2u;
        else if (addr_type == 1u)
            t = 3u;
    }
    return t;
}

uint8_t DmHostAddrType(uint8_t addr_type)
{
    uint8_t t = addr_type;
    if (audio_ble_dm_handler_state[22] != 0u) {
        if (addr_type == 2u)
            t = 0u;
        else if (addr_type == 3u)
            t = 1u;
    }
    return t;
}

/* 0x4d2b3e */
uint8_t DmScanPhyToIdx(uint8_t phy)
{
    return dmScanPhyToIdx(2u, phy);
}

/* 0x55e8f0: install the RX callback for UART channel ch */
void uart_channel_set_rx_callback(uint8_t ch, void *cb)
{
    if (ch < 4u && cb != 0)
        *(void **)(g2_uart_channel_rows_bytes + (uint32_t)ch * 28u + 20u) = cb;
}

/* 0x4b5a1e: service-changed CCC write hook */
uint8_t GattValueUpdate(const uint16_t *handle, uint8_t *msg)
{
    uint8_t st = 0u;
    if (*(uint16_t *)(msg + 10) == *handle)
        AppDiscServiceChanged(msg);
    else
        st = 10u;
    return st;
}

/* 0x508a4e: cached magnetometer WHO_AM_I */
extern uint8_t g2_invn_mag_whoami_valid;                                          /* RAM 0x20074fe1 (pool 0x508a8c) */
extern uint8_t g2_invn_mag_whoami_cached;                                         /* RAM 0x20074fe0 (pool 0x508a88) */
int32_t invn_mag_whoami_cached_get(uint8_t *out)
{
    if (out == 0)
        return -1;
    if (g2_invn_mag_whoami_valid == 0u)
        return -2;
    *out = g2_invn_mag_whoami_cached;
    return 0;
}

/* DM dispatch through the per-module interface table at RAM 0x20000694
 * (pool 0x4d2aec); handler-reset flag is audio_ble_dm_handler_state[16]. */
typedef void (*g2c_dm_msg_fn_t)(void *msg);
/* 0x4d2a5c */
void DmHandler(uint32_t event, uint8_t *msg)
{
    (void)event;
    if (msg != 0 && audio_ble_dm_handler_state[16] == 0u)
    {
        g2c_dm_msg_fn_t *fi = ((g2c_dm_msg_fn_t **)(void *)audio_ble_dm_config)[msg[2] >> 3];
        fi[2](msg);
    }
}

/* 0x4d29c2 */
void dmDevPassHciEvtToConn(void *evt)
{
    g2c_dm_msg_fn_t *fi = ((g2c_dm_msg_fn_t **)(void *)audio_ble_dm_config)[3];
    fi[1](evt);
}

extern void secCmacComplete(uint8_t *pCcb);                                      /* 0x536608 */
/* 0x536620 */
void SecCmacHciCback(uint8_t *pCcb, const uint8_t *pEvt)
{
    uint8_t *cmac = *(uint8_t **)(void *)(pCcb + 48);
    if (cmac == 0)
        return;
    Calc128Cpy(pCcb + 16, pEvt + 5);
    switch (cmac[41])
    {
    case 0: secCmacGenSubkey2(pCcb); break;
    case 1: secCmacProcessBlock(pCcb); break;
    case 2: secCmacComplete(pCcb); break;
    default: break;
    }
}

extern uint32_t g2_calendar_widget_init_flag_20074b1c;   /* RAM 0x20074b1c (pool 0x4eff54) */
extern uint32_t g2_calendar_scroll_anim_running_20074b20; /* RAM 0x20074b20 (pool 0x4eff84) */
extern void *g2_calendar_ext_content_20074b70;           /* RAM 0x20074b70 (pool 0x4eff90) */
extern void *g2_calendar_ext_scrollbar_20074b74;         /* RAM 0x20074b74 (pool 0x4efef0) */
extern int32_t g2_calendar_ext_content_height_20074b78;  /* RAM 0x20074b78 (pool 0x4efef4) */
extern int32_t g2_calendar_ext_scroll_y_20074b7c;        /* RAM 0x20074b7c (pool 0x4eff88) */
extern int32_t g2_calendar_ext_target_y_20074b80;        /* RAM 0x20074b80 (pool 0x4eff8c) */
extern uint32_t g2_calendar_state_20074b84;              /* RAM 0x20074b84 (pool 0x4eff24) */
extern uint32_t g2_calendar_ext_active_20074b90;         /* RAM 0x20074b90 (pool 0x4eff20) */
/* 0x4efeb0 */
void calendar_widget_deinit(void)
{
    g2_calendar_ext_active_20074b90 = 0u;
    g2_calendar_scroll_anim_running_20074b20 = 0u;
    g2_calendar_ext_scroll_y_20074b7c = 0;
    g2_calendar_ext_target_y_20074b80 = 0;
    g2_calendar_ext_content_20074b70 = 0;
    g2_calendar_ext_scrollbar_20074b74 = 0;
    g2_calendar_ext_content_height_20074b78 = 0;
    g2_calendar_state_20074b84 = 0u;
    g2_calendar_widget_init_flag_20074b1c = 0u;
}

/* 0x55e5bc: power the channel's UART on, then configure its TX and RX pins
 * from the row's pin-config block (row+8: {tx_pin, rx_pin, tx_cfg, rx_cfg}). */
uint32_t uart_channel_enable(uint8_t ch)
{
    uint8_t *row;
    const uint32_t *pins;
    uint32_t r;
    if (ch >= 4u)
        return 1u;
    row = g2c_uart_row(ch);
    r = am_hal_uart_power_control((void *)g2c_load32(row + 4), 0u, 1u);
    pins = (const uint32_t *)(uintptr_t)g2c_load32(row + 8);
    (void)am_hal_gpio_pinconfig(pins[1], pins[3]);
    (void)am_hal_gpio_pinconfig(pins[0], pins[2]);
    row[24] = 1u;
    return r;
}

/* 0x5a22c0: spotmgr PCM2.2 transition sequence 2: latch, ton adjust, VDDC
 * (0x4002004c) to the low 7 bits of trim table +80, clamp-step VDDF
 * (0x40020044), arm the 50-tick boost timer. */
void transition_sequence_2(uint32_t from, uint32_t to, uint32_t arg)
{
    uint32_t to_mem = (g2c_load32(g2_spotmgr_trim_table + to * 4u + 4u) >> 21) & 0x7fu;
    uint32_t mem = (g2c_load32(g2_spotmgr_trim_table + from * 4u + 4u) >> 21) & 0x7fu;
    uint32_t t;
    int32_t d;
    (void)g2c_pcm22_latch(from, arg);
    spotmgr_power_ton_adjust_pcm2_2(arg, from);
    G2C_REG(0x4002004cu) = (G2C_REG(0x4002004cu) & ~0x7fu) | (g2c_load32(g2_spotmgr_trim_table + 80u) & 0x7fu);
    d = (int32_t)mem - (int32_t)to_mem;
    d = d >= 1 ? d * 2 : 0;
    t = (uint32_t)d + to_mem;
    if (t >= 128u)
        G2C_REG(0x40020044u) |= 0x7fu;
    else
        G2C_REG(0x40020044u) = (G2C_REG(0x40020044u) & ~0x7fu) | (t & 0x7fu);
    g2_spotmgr_boost_state = from;
    am_hal_spotmgr_timer_start(50u);
    g2_spotmgr_tick_flag[0] = 2u;
}

/* 0x5a2462: spotmgr PCM2.2 transition sequence 3: latch, ton adjust,
 * clamp-step VDDC (0x4002004c) toward the 'to' core trim, settle 50 us,
 * then the 'from' core trim. */
void transition_sequence_3(uint32_t from, uint32_t to, uint32_t arg)
{
    uint32_t to_core = g2_spotmgr_trim_table[to * 4u + 4u] & 0x7fu;
    uint32_t core, t;
    int32_t d;
    core = g2c_pcm22_latch(from, arg);
    spotmgr_power_ton_adjust_pcm2_2(arg, from);
    d = (int32_t)core - (int32_t)to_core;
    d = d >= 1 ? d * 2 : 0;
    t = (uint32_t)d + to_core;
    if (t >= 128u)
        G2C_REG(0x4002004cu) |= 0x7fu;
    else
        G2C_REG(0x4002004cu) = (G2C_REG(0x4002004cu) & ~0x7fu) | (t & 0x7fu);
    am_hal_delay_us(50u);
    G2C_REG(0x4002004cu) = ((G2C_REG(0x4002004cu) >> 7) << 7) | core;
}

/* 0x5a2586: spotmgr PCM2.2 transition sequence 4: latch, write TONADJ/TON
 * (0x40020080), VDDF, VDDC, ton adjust, then clear 0x4002037c bits 3, 6, 16. */
void transition_sequence_4(uint32_t from, uint32_t to, uint32_t arg)
{
    const uint8_t *ef = g2_spotmgr_trim_table + from * 4u + 4u;
    uint32_t mem = (g2c_load32(ef) >> 21) & 0x7fu;
    uint32_t core;
    (void)to;
    core = g2c_pcm22_latch(from, arg);
    G2C_REG(0x40020080u) = (G2C_REG(0x40020080u) & ~(15u << 10)) | (((g2c_load32(ef) >> 17) & 15u) << 10);
    G2C_REG(0x40020080u) = ((G2C_REG(0x40020080u) >> 10) << 10) | ((g2c_load32(ef) >> 7) & 0x3ffu);
    G2C_REG(0x40020044u) = ((G2C_REG(0x40020044u) >> 7) << 7) | mem;
    G2C_REG(0x4002004cu) = ((G2C_REG(0x4002004cu) >> 7) << 7) | core;
    spotmgr_power_ton_adjust_pcm2_2(arg, from);
    G2C_REG(0x4002037cu) &= ~8u;
    G2C_REG(0x4002037cu) &= ~0x40u;
    G2C_REG(0x4002037cu) &= ~0x10000u;
}

/* 0x5a28c0: spotmgr PCM2.2 transition sequence 6: latch, VDDC to the
 * 'from' core trim, ton adjust. */
void transition_sequence_6(uint32_t from, uint32_t to, uint32_t arg)
{
    uint32_t core;
    (void)to;
    core = g2c_pcm22_latch(from, arg);
    G2C_REG(0x4002004cu) = ((G2C_REG(0x4002004cu) >> 7) << 7) | core;
    spotmgr_power_ton_adjust_pcm2_2(arg, from);
}

extern uint32_t am_hal_spotmgr_pcm2_0_tempco_update(void *psTempCo);             /* 0x5a00fc */
extern uint32_t am_hal_spotmgr_pcm2_0_gpu_on_sequence(uint8_t eState);           /* 0x5a0328 */
extern uint32_t am_hal_spotmgr_pcm2_0_gpu_off_sequence(void);                    /* 0x5a05e0 */

/* 0x5a0786: PCM2.0 stimulus dispatch. The stock build adds a CPU-state hook:
 * a deep-sleep request (state 2) re-evaluates the buck deep-sleep mode. */
uint32_t am_hal_spotmgr_pcm2_0_power_state_update(uint8_t eStimulus, uint8_t bOn, void *pArgs)
{
    uint32_t st = 0u;
    (void)bOn;
    switch (eStimulus) {
    case 0:
        if (pArgs != 0 && *(const uint8_t *)pArgs == 2u)
            spotmgr_buck_deepsleep_state_determine_pcm2_0();
        break;
    case 1: {
        uint8_t s = *(const uint8_t *)pArgs;
        if (s == 0u)
            st = am_hal_spotmgr_pcm2_0_gpu_off_sequence();
        else
            st = am_hal_spotmgr_pcm2_0_gpu_on_sequence(s);
        break;
    }
    case 2:
        st = am_hal_spotmgr_pcm2_0_tempco_update(pArgs);
        break;
    default:
        break;
    }
    return st;
}

/* 0x5a0842: SIMO buck post-enable trims (0x40020088 bits 0..5 = 1,
 * 0x400201b0 bits 15..16 = 2). */
uint32_t am_hal_spotmgr_pcm2_0_simobuck_init_aft_enable(void)
{
    G2C_REG(0x40020088u) = (G2C_REG(0x40020088u) & ~0x3fu) | 1u;
    G2C_REG(0x400201b0u) = (G2C_REG(0x400201b0u) & ~(3u << 15)) | (2u << 15);
    return 0u;
}

extern uint8_t g_bHpToDeepSleep;                                                 /* RAM 0x20074f6b (pool 0x5a1718) */

/* 0x5a0d44: PCM2.1 CPU power-domain bookkeeping. Stock adds a
 * g_bSwitchingToHp guard on the HP->deep-sleep latch. HP->LP clears
 * MCUCTRL PWRSW0 (0x4002037c) bits 16, 3 and 6 in that order. */
void spotmgr_internal_power_domain_set_pcm2_1(uint8_t eCpuState, uint8_t eLastCpuState)
{
    if (eLastCpuState == 1u && eCpuState == 2u && g_bSwitchingToHp == 0u)
        g_bHpToDeepSleep = 1u;
    if (eLastCpuState == 1u && eCpuState == 0u) {
        G2C_REG(0x4002037cu) &= ~0x10000u;
        G2C_REG(0x4002037cu) &= ~0x8u;
        G2C_REG(0x4002037cu) &= ~0x40u;
        g_bSwitchingToHp = 0u;
    }
}

/* 0x5a0c20: PCM2.1 buck deep-sleep decision. psPwrStatus: +0 u32 (any of
 * bits 0..29 forces active buck), +4 u32 (mask 0x4c4), +16 u8 (state 3).
 * MCUCTRL 0x400204d8 bit 29 also forces it; then the same STIMER/TIMER
 * clock checks as the PCM2.0 version (0x5a0204). */
void spotmgr_buck_deepsleep_state_determine_pcm2_1(const uint8_t *psPwrStatus)
{
    uint32_t i;
    if (psPwrStatus[16] == 3u || (*(const uint32_t *)psPwrStatus << 2) != 0u ||
        (*(const uint32_t *)(psPwrStatus + 4) & 0x4c4u) != 0u ||
        ((G2C_REG(0x400204d8u) >> 29) & 1u) != 0u) {
        g2_spotmgr_frc_buck_act[0] = 1u;
        return;
    }
    if (am_hal_stimer_is_running() != 0u && (int32_t)(*(volatile uint32_t *)0x40008800u & 15u) >= 1 &&
        (int32_t)(*(volatile uint32_t *)0x40008800u & 15u) < 3) {
        g2_spotmgr_frc_buck_act[0] = 1u;
        return;
    }
    for (i = 0u; i < 16u; i++) {
        if ((G2C_TMR_CTRL0(i) & 1u) != 0u && ((*(volatile uint32_t *)0x40008010u >> i) & 1u) != 0u) {
            if (G2C_TMR_CLK(i) < 6u ||
                (G2C_TMR_CLK(i) >= 19u && G2C_TMR_CLK(i) < 25u) ||
                (G2C_TMR_CLK(i) >= 256u && G2C_TMR_CLK(i) < 480u)) {
                g2_spotmgr_frc_buck_act[0] = 1u;
                return;
            }
        }
    }
    g2_spotmgr_frc_buck_act[0] = 0u;
}

/* 0x4801fc: SPOTMGR boost timer (TIMER15) init. CTRL 0x400083e0: clear
 * enable, then 0x110; MODE 0x400083f0 = 0x100; CMP0/CMP1 (0x400083e8/ec)
 * = ~0; clear INTSTAT bits 30/31 (0x40008068); INTEN 0x40008060 |= bit 30. */
void am_hal_spotmgr_timer_init(void)
{
    G2C_REG(0x400083e0u) = (G2C_REG(0x400083e0u) >> 1) << 1;
    G2C_REG(0x400083e0u) = 0x110u;
    G2C_REG(0x400083f0u) = 0x100u;
    G2C_REG(0x400083e8u) = 0xffffffffu;
    G2C_REG(0x400083ecu) = 0xffffffffu;
    G2C_REG(0x40008068u) = 0xc0000000u;
    G2C_REG(0x40008060u) |= 0x40000000u;
}

/* 0x480874: am_hal_mcuctrl device info. MCUCTRL CHIPPN..CHIPREV
 * (0x40020000..0x40020014); flash size from the u16 table at 0x78c97c
 * indexed by SKU bits 2..3, SRAM sizes from the 6-byte rows at 0x774bac
 * indexed by SKU bits 0..1 (all in KiB, shifted to bytes). Then the
 * CoreSight ROM-table PID/CID words at 0xe00fefe0..0xe00feffc, each read
 * followed by a 10 us delay. */
void device_info_get(uint32_t *psDevice)
{
    const uint16_t *flash_kb = (const uint16_t *)0x78c97cu;
    const uint8_t *sram_kb = (const uint8_t *)0x774bacu;
    psDevice[0] = G2C_REG(0x40020000u);
    psDevice[1] = G2C_REG(0x40020004u);
    psDevice[2] = G2C_REG(0x40020008u);
    psDevice[3] = G2C_REG(0x4002000cu);
    psDevice[4] = G2C_REG(0x40020010u);
    psDevice[5] = G2C_REG(0x40020014u);
    psDevice[6] = 1u;
    psDevice[11] = (uint32_t)flash_kb[(G2C_REG(0x40020014u) >> 2) & 3u] << 10;
    psDevice[8] = (uint32_t)*(const uint16_t *)(sram_kb + (G2C_REG(0x40020014u) & 3u) * 6u) << 10;
    psDevice[9] = (uint32_t)*(const uint16_t *)(sram_kb + (G2C_REG(0x40020014u) & 3u) * 6u + 2u) << 10;
    psDevice[10] = (uint32_t)*(const uint16_t *)(sram_kb + (G2C_REG(0x40020014u) & 3u) * 6u + 4u) << 10;
    psDevice[12] = G2C_REG(0xe00fefe0u) & 0xffu;
    g2_norflash_delay_us_491102(10u);
    psDevice[12] |= (G2C_REG(0xe00fefe4u) & 15u) << 8;
    g2_norflash_delay_us_491102(10u);
    psDevice[13] = (G2C_REG(0xe00fefe4u) >> 4) & 15u;
    g2_norflash_delay_us_491102(10u);
    psDevice[13] |= (G2C_REG(0xe00fefe8u) & 15u) << 4;
    g2_norflash_delay_us_491102(10u);
    psDevice[14] = ((G2C_REG(0xe00fefe8u) >> 4) & 15u) << 4;
    g2_norflash_delay_us_491102(10u);
    psDevice[14] |= (G2C_REG(0xe00fefecu) >> 4) & 15u;
    g2_norflash_delay_us_491102(10u);
    psDevice[15] = G2C_REG(0xe00feffcu) << 24;
    g2_norflash_delay_us_491102(10u);
    psDevice[15] |= (G2C_REG(0xe00feff8u) & 0xffu) << 16;
    g2_norflash_delay_us_491102(10u);
    psDevice[15] |= (G2C_REG(0xe00feff4u) & 0xffu) << 8;
    g2_norflash_delay_us_491102(10u);
    psDevice[15] |= G2C_REG(0xe00feff0u) & 0xffu;
    g2_norflash_delay_us_491102(10u);
}

/* ---- small first-party/vendored leaves (dashboard, terminal, td, npmx, cordio init) ---- */
extern uint32_t td_counter_b_get(void);                                          /* 0x5973dc */
extern void td_record_status_set(uint32_t rec, uint8_t status);                  /* 0x597464 */
extern uint8_t *td_current_record(void);                                         /* 0x597188 */
extern void AppDbInit(void);                                                     /* 0x47a85c */
extern uint8_t g2_app_handler_id;                                                /* RAM 0x20074f92 (pool 0x4bb3b8) */

/* 0x558030 */
uint8_t dashboard_widget_type_is_valid(uint8_t type)
{
    return type <= 4u ? 1u : 0u;
}

/* 0x558040 */
uint8_t dashboard_watchface_index_is_valid(uint8_t idx)
{
    return idx < 10u ? 1u : 0u;
}

/* 0x5e8294: states 1..3 are "processing". */
uint8_t semantic_terminal_state_is_processing(uint8_t state)
{
    return (uint8_t)(state - 1u) <= 2u ? 1u : 0u;
}

/* 0x597452 */
void td_record_status_write(uint8_t status)
{
    td_record_status_set(td_counter_b_get(), status);
}

/* 0x597652 */
void td_record_timer_clear(void)
{
    uint8_t *rec = td_current_record();
    if (rec != 0)
        *(uint32_t *)(rec + 136) = 0u;
}

/* 0x55f318: npmx ADC code -> mV (5000 mV full scale, 10-bit); returns NPMX_SUCCESS. */
uint32_t code_to_vbat(const void *p_pm, uint16_t code, uint32_t *p_mv)
{
    (void)p_pm;
    *p_mv = ((uint32_t)code * 5000u) >> 10;
    return 0x2bad0000u;
}

/* 0x55bf50: exactly one bit set. */
uint8_t onebit(uint32_t v)
{
    return (v != 0u && (v & (v - 1u)) == 0u) ? 1u : 0u;
}

/* 0x4bae6c */
void AppHandlerInit(uint8_t handlerId)
{
    g2_app_handler_id = handlerId;
    AppDbInit();
}

/* 0x5a0d9c: pcm2_1 TON adjust. Bumps 0x40020080[9:0] by up to +14 and 0x40020088[5:0] by up to +6 (saturating),
   pulses 0x40020380 bits 29/28 around the trim load, picks the 5-bit trim pair for eStimulus from
   g2_spotmgr_trim_table (+0x54/+0x58/+0x5c/+0x60) or MCUCTRL 0x40020344/0x40020354, then writes
   0x40020344[29:25], 0x40020358[12:8], 0x4002034c[29:25] and undoes the two bumps. */
#define G2C_TT(o) (*(volatile uint32_t *)(void *)(g2_spotmgr_trim_table + (o)))
void spotmgr_power_ton_adjust_pcm2_1(uint32_t arg, uint32_t state)
{
    uint32_t d0, d1, v, a, b;
    d0 = ((G2C_REG(0x40020080u) & 0x3ffu) + 14u < 1024u) ? 14u : 1023u - (G2C_REG(0x40020080u) & 0x3ffu);
    d1 = ((G2C_REG(0x40020088u) & 0x3fu) + 6u < 64u) ? 6u : 63u - (G2C_REG(0x40020088u) & 0x3fu);
    v = G2C_REG(0x40020080u); G2C_REG(0x40020080u) = (v & ~0x3ffu) | ((d0 + v) & 0x3ffu);
    v = G2C_REG(0x40020088u); G2C_REG(0x40020088u) = (v & ~0x3fu) | ((d1 + v) & 0x3fu);
    am_hal_delay_us(20u);
    G2C_REG(0x40020380u) |= 0x20000000u;
    G2C_REG(0x40020380u) |= 0x10000000u;
    am_hal_delay_us(20u);
    switch (arg) {
    case 0u: a = G2C_TT(0x5cu) & 31u; b = (G2C_TT(0x5cu) >> 10) & 31u; break;
    case 1u: a = (G2C_TT(0x5cu) >> 5) & 31u; b = (G2C_TT(0x5cu) >> 15) & 31u; break;
    case 2u: a = G2C_TT(0x54u) & 31u; b = G2C_TT(0x58u) & 31u; break;
    case 3u: a = (G2C_TT(0x54u) >> 10) & 31u; b = (G2C_TT(0x58u) >> 10) & 31u; break;
    case 4u: a = (G2C_TT(0x54u) >> 5) & 31u; b = (G2C_TT(0x58u) >> 5) & 31u; break;
    case 6u: a = G2C_TT(0x60u) & 31u; b = (G2C_TT(0x60u) >> 10) & 31u; break;
    case 7u: a = (G2C_REG(0x40020344u) >> 11) & 31u; b = (G2C_REG(0x40020354u) >> 17) & 31u; break;
    default: a = (G2C_TT(0x54u) >> 15) & 31u; b = (G2C_TT(0x58u) >> 15) & 31u; break; /* 5 and > 7 */
    }
    if (state == 8u) a = (G2C_TT(0x5cu) >> 20) & 31u;
    else if (state == 12u) a = (G2C_TT(0x54u) >> 20) & 31u;
    else if (state == 14u) a = (a + 6u < 32u) ? a + 6u : 31u;
    else if (state == 15u) a = (a + 12u < 32u) ? a + 12u : 31u;
    G2C_REG(0x40020344u) = (G2C_REG(0x40020344u) & ~(31u << 25)) | ((a & 31u) << 25);
    G2C_REG(0x40020358u) = (G2C_REG(0x40020358u) & ~(31u << 8)) | ((b & 31u) << 8);
    v = (state == 1u || state == 5u || state == 17u) ? 4u : 6u;
    G2C_REG(0x4002034cu) = (G2C_REG(0x4002034cu) & ~(31u << 25)) | (v << 25);
    G2C_REG(0x40020380u) &= ~0x20000000u;
    G2C_REG(0x40020380u) &= ~0x10000000u;
    v = G2C_REG(0x40020080u); G2C_REG(0x40020080u) = (v & ~0x3ffu) | ((v - d0) & 0x3ffu);
    v = G2C_REG(0x40020088u); G2C_REG(0x40020088u) = (v & ~0x3fu) | ((v - d1) & 0x3fu);
}
#undef G2C_TT

/* 0x5a13e8: pcm2_1 power-state determine. Packs a nibble key from psPwrStatus (+0 u32, +4 u32, +16/+17/+18 bytes) and
   PWRCTRL 0x40021000[1:0] (initial key word is the zero const at 0x78ee54), maps key & 0xf00fff to *peCpuState and
   key & 0xff00f to *peTonState; bit 0 of the RAM byte at 0x200742b0 selects the alternate CPU-state column.
   Returns 0, or 5 for an unmapped key. */
extern uint8_t g2_spotmgr_state_flag[];                                          /* RAM 0x200742b0 (pool 0x5a1e08) */
uint32_t spotmgr_power_state_determine_pcm2_1(const uint8_t *p, uint32_t *peCpuState, uint32_t *peTonState)
{
    uint32_t k = 0u, w0 = g2c_load32(p), w1 = g2c_load32(p + 4), act = ((w0 << 2) != 0u || (w1 & 0x4c4u) != 0u) ? 1u : 0u;
    uint32_t f = g2_spotmgr_state_flag[0] & 1u;
    k |= ((uint32_t)p[16] & 15u) << 8;
    if (p[17] == 1u) k |= 1u;
    else if (p[17] != 0u && (G2C_REG(0x40021000u) & 3u) == 2u) k |= 1u;
    if (p[18] == 1u || p[18] == 2u || act) k |= 1u << 4;
    if (p[18] == 2u) k |= 2u << 12; else if (p[18] == 1u) k |= 1u << 12;
    if (act) k |= 1u << 16;
    if ((w0 & 0xc00000u) != 0u) k |= 1u << 20;
    switch (k & 0xf00fffu) {
    case 0x000u: *peCpuState = f ? 7u : 3u; break;
    case 0x001u: *peCpuState = f ? 15u : 11u; break;
    case 0x010u: *peCpuState = 7u; break;
    case 0x011u: *peCpuState = 15u; break;
    case 0x100u: *peCpuState = f ? 6u : 2u; break;
    case 0x101u: *peCpuState = f ? 14u : 10u; break;
    case 0x110u: *peCpuState = 6u; break;
    case 0x111u: *peCpuState = 14u; break;
    case 0x200u: *peCpuState = f ? 5u : 1u; break;
    case 0x201u: *peCpuState = f ? 13u : 9u; break;
    case 0x210u: *peCpuState = 5u; break;
    case 0x211u: *peCpuState = 13u; break;
    case 0x300u: *peCpuState = f ? 4u : 0u; break;
    case 0x301u: *peCpuState = f ? 12u : 8u; break;
    case 0x310u: *peCpuState = 4u; break;
    case 0x311u: *peCpuState = 12u; break;
    case 0x100010u: *peCpuState = 19u; break;
    case 0x100011u: *peCpuState = 15u; break;
    case 0x100110u: *peCpuState = 18u; break;
    case 0x100111u: *peCpuState = 14u; break;
    case 0x100210u: *peCpuState = 17u; break;
    case 0x100211u: *peCpuState = 13u; break;
    case 0x100310u: *peCpuState = 16u; break;
    case 0x100311u: *peCpuState = 12u; break;
    default: return 5u;
    }
    switch (k & 0xff00fu) {
    case 0x00000u: *peTonState = 0u; break;
    case 0x00001u: *peTonState = (g2_spotmgr_state_flag[0] & 1u) ? 7u : 1u; break;
    case 0x01000u: case 0x11000u: *peTonState = 2u; break;
    case 0x01001u: case 0x11001u: *peTonState = 4u; break;
    case 0x02000u: case 0x12000u: *peTonState = 3u; break;
    case 0x02001u: case 0x12001u: *peTonState = 5u; break;
    case 0x10000u: *peTonState = 6u; break;
    case 0x10001u: *peTonState = 7u; break;
    default: return 5u;
    }
    return 0u;
}

/* DmFindAdType 0x4d2a06..0x4d2a46 (Cordio dm_main.c): walk [len][type][data...] AD structures.
 * Stops on len==0 or a zero length byte; an element whose length byte is >= the bytes left returns NULL
 * (0x4d2a2e cmp/bcs), else returns the element whose type byte (0x4d2a32) matches. */
uint8_t *DmFindAdType(uint8_t adType, uint16_t dataLen, uint8_t *pData) {
    while (dataLen != 0u && pData[0] != 0u) {
        if (pData[0] >= dataLen)
            return 0;
        if (pData[1] == adType)
            return pData;
        dataLen = (uint16_t)(dataLen - pData[0] - 1u);
        pData += pData[0] + 1u;
    }
    return 0;
}

/* ---- EM9305 block write/read: G2 build of AmbiqSuite R5.1 am_devices_em9305.c with am_util_stdio_printf
 * (0x4733ee) logging left enabled, a "Line: %d" not-ready message and AM_HAL_IOM_RX error log (stock 0x52e0d2, 0x52e1ea).
 * Transfer descriptor is the 0x30-byte am_hal_iom_transfer_t, laid out as stock fills it on the stack. */
typedef struct {
    uint32_t ui32SpiChipSelect;   /* +0x00 uPeerInfo */
    uint32_t ui32InstrLen;        /* +0x04 */
    uint64_t ui64Instr;           /* +0x08 */
    uint32_t ui32NumBytes;        /* +0x10 */
    uint8_t  eDirection;          /* +0x14: 1 RX, 2 full duplex */
    uint8_t  pad15[3];
    uint32_t *pui32TxBuffer;      /* +0x18 */
    uint32_t *pui32RxBuffer;      /* +0x1c */
    uint8_t  bContinue;           /* +0x20 */
    uint8_t  ui8RepeatCount;      /* +0x21 */
    uint8_t  pad22[2];
    uint32_t ui32PauseCondition;  /* +0x24 */
    uint32_t ui32StatusSetClr;    /* +0x28 */
    uint32_t pad2c;
} g2c_iom_transfer_t;
_Static_assert(sizeof(g2c_iom_transfer_t) == 0x30u, "g2c_iom_transfer_t size");

extern uint32_t am_devices_em9305_bus_enable(void *pHandle);              /* 0x52e072 */
extern void am_devices_em9305_bus_disable(void *pHandle);                 /* 0x52e0a2 */
extern void am_devices_em9305_tx_ends(void *pHandle);                     /* 0x52e058 */
extern uint8_t am_devices_em9305_tx_starts(void *pHandle);                /* 0x52df50 */
extern uint32_t am_devices_em9305_spi_bitbang_enabled(void);              /* 0x52dd1c */
extern void SPI_write_byte(uint8_t b);                                    /* 0x52dc98 */
extern uint8_t SPI_read_byte(void);                                       /* 0x52dcde */
extern uint32_t am_hal_iom_spi_blocking_fullduplex(void *h, g2c_iom_transfer_t *t); /* 0x55cf40 */
extern uint32_t am_hal_iom_blocking_transfer(void *h, g2c_iom_transfer_t *t);       /* 0x55cc1c */
extern volatile uint8_t g2c_em9305_spi_tx_in_progress;   /* RAM 0x20074f4f (pool 0x52eaf4) */

#define G2C_EM9305_RDY() (((*(volatile uint32_t *)0x40010410u) >> 21) & 1u)   /* GPIO RDIN, pool 0x52eba4 */
#define G2C_EM9305_CS_PIN 149u

uint32_t am_devices_em9305_block_write(void *pHandle, uint8_t *pui8Values, uint32_t ui32NumBytes)
{
    uint32_t *pIom = (uint32_t *)pHandle;   /* [0] ui32Module, [1] pIomHandle */
    g2c_iom_transfer_t Transaction;
    uint32_t sStas[4];
    uint32_t sData[65];
    uint32_t status = am_devices_em9305_bus_enable(pHandle);
    if (status != 0u)
        return status;
    if (ui32NumBytes < 260u) {   /* 0x52e0f4 */
        uint32_t i = 0;
        while (i < ui32NumBytes) {
            uint8_t bufSize = am_devices_em9305_tx_starts(pHandle);
            if (bufSize == 0u) {
                status = 8u;   /* AM_DEVICES_EM9305_RX_FULL */
                am_devices_em9305_tx_ends(pHandle);
                break;
            }
            uint32_t len = (bufSize < ui32NumBytes - i) ? bufSize : ui32NumBytes - i;
            if (len != 0u) {
                __aeabi_memcpy(sData, pui8Values + i, len);
                i += len;
                if (am_devices_em9305_spi_bitbang_enabled()) {
                    for (uint8_t k = 0; k < len; k++)
                        SPI_write_byte(((uint8_t *)sData)[k]);
                } else {
                    __aeabi_memset(&Transaction, 0x30u, 0u);
                    Transaction.eDirection = 2u;
                    Transaction.ui32NumBytes = len;
                    Transaction.pui32TxBuffer = sData;
                    Transaction.pui32RxBuffer = sStas;
                    Transaction.ui32SpiChipSelect = 0u;
                    uint8_t ret = (uint8_t)am_hal_iom_spi_blocking_fullduplex((void *)pIom[1], &Transaction);
                    if (ret != 0u) {
                        status = 11u;   /* AM_DEVICES_EM9305_DATA_TRANSFER_ERROR */
                        am_util_stdio_printf((const char *)0x71b740u, ret, pIom[0]);
                    }
                }
            }
            am_devices_em9305_tx_ends(pHandle);
        }
    } else {
        status = 9u;   /* AM_DEVICES_EM9305_DATA_LENGTH_ERROR */
        am_util_stdio_printf((const char *)0x730e54u);
    }
    am_devices_em9305_bus_disable(pHandle);
    return status;
}

uint32_t am_devices_em9305_block_read(void *pHandle, uint32_t *pui32Values, uint32_t *pui32NumBytes)
{
    uint32_t *pIom = (uint32_t *)pHandle;
    g2c_iom_transfer_t Transaction;
    uint8_t sCommand[4] = { 0x81u, 0u, 0u, 0u };   /* EM9305_SPI_HEADER_RX */
    uint8_t sStas[4];
    uint32_t status;

    if (g2c_em9305_spi_tx_in_progress) {
        am_util_stdio_printf((const char *)0x768ae4u);   /* "EM9305 SPI TX in progress\n" */
        return 3u;   /* AM_DEVICES_EM9305_TX_BUSY */
    }
    if (!G2C_EM9305_RDY())
        return 7u;   /* AM_DEVICES_EM9305_NO_DATA_TX */
    status = am_devices_em9305_bus_enable(pHandle);
    if (status != 0u)
        return status;
    do {
        uint8_t n;
        if (am_devices_em9305_spi_bitbang_enabled()) {
            am_hal_gpio_state_write(G2C_EM9305_CS_PIN, 0u);
            SPI_write_byte(0x81u);
            sStas[1] = SPI_read_byte();
            if (sStas[1] == 0u || sStas[1] == 0xffu) {
                am_hal_gpio_state_write(G2C_EM9305_CS_PIN, 1u);
                am_util_stdio_printf((const char *)0x6f7d84u, 862, sStas[0], sStas[1]);
                status = 6u;   /* AM_DEVICES_EM9305_NOT_READY */
                break;
            }
            n = sStas[1];
            if (G2C_EM9305_RDY() && n != 0u) {
                if (*pui32NumBytes + n >= 260u) {
                    am_hal_gpio_state_write(G2C_EM9305_CS_PIN, 1u);
                    am_util_stdio_printf((const char *)0x71b778u, sStas[0], sStas[1]);
                    status = 9u;
                    break;
                }
                uint8_t *p = (uint8_t *)pui32Values + *pui32NumBytes;
                for (uint8_t k = 0; k < n; k++)
                    *p++ = SPI_read_byte();
                *pui32NumBytes += n;
            }
        } else {
            for (uint32_t i = 0; i < 10u; i++) {
                am_hal_gpio_state_write(G2C_EM9305_CS_PIN, 0u);
                __aeabi_memset(&Transaction, 0x30u, 0u);
                Transaction.eDirection = 2u;
                Transaction.ui32NumBytes = 2u;
                Transaction.pui32TxBuffer = (uint32_t *)sCommand;
                Transaction.pui32RxBuffer = (uint32_t *)sStas;
                if ((uint8_t)am_hal_iom_spi_blocking_fullduplex((void *)pIom[1], &Transaction) != 0u) {
                    am_hal_gpio_state_write(G2C_EM9305_CS_PIN, 1u);
                    status = 10u;   /* AM_DEVICES_EM9305_CMD_TRANSFER_ERROR */
                    break;
                }
                if (sStas[0] == 0xc0u && sStas[1] != 0u)
                    break;
                am_hal_gpio_state_write(G2C_EM9305_CS_PIN, 1u);
            }
            if (sStas[0] != 0xc0u || sStas[1] == 0u) {   /* 0x52e32e */
                am_hal_gpio_state_write(G2C_EM9305_CS_PIN, 1u);
                am_util_stdio_printf((const char *)0x6f7d84u, 948, sStas[0], sStas[1]);
                status = 6u;
                break;
            }
            n = sStas[1];
            if (G2C_EM9305_RDY() && n != 0u) {
                if (*pui32NumBytes + n >= 260u) {
                    am_hal_gpio_state_write(G2C_EM9305_CS_PIN, 1u);
                    am_util_stdio_printf((const char *)0x71b778u, sStas[0], sStas[1]);
                    status = 9u;
                    break;
                }
                __aeabi_memset(&Transaction, 0x30u, 0u);
                Transaction.eDirection = 1u;
                Transaction.ui32NumBytes = n;
                Transaction.pui32RxBuffer = (uint32_t *)((uint8_t *)pui32Values + *pui32NumBytes);
                uint8_t ret = (uint8_t)am_hal_iom_blocking_transfer((void *)pIom[1], &Transaction);
                if (ret != 0u) {
                    am_hal_gpio_state_write(G2C_EM9305_CS_PIN, 1u);
                    am_util_stdio_printf((const char *)0x71b7b0u, ret);
                    status = 11u;
                    break;
                }
                *pui32NumBytes += n;
            }
        }
        am_hal_gpio_state_write(G2C_EM9305_CS_PIN, 1u);   /* 0x52e3bc */
    } while (G2C_EM9305_RDY());
    am_devices_em9305_bus_disable(pHandle);
    return status;
}

/* lv_i18n plural-rule operands v and e (0x45feb8, 0x45febc): this build has no fractional or exponent
 * operand support, both return 0 (movs r0,#0; bx lr). */
uint8_t op_v(int32_t val) {
    (void)val;
    return 0u;
}
uint8_t op_e(int32_t val) {
    (void)val;
    return 0u;
}

/* FreeType ftstroke.c ft_pos_abs 0x567fc6: cmp/bpl/negs. */
int32_t ft_pos_abs(int32_t x) {
    return x >= 0 ? x : -x;
}

/* Cordio hci_main.c HciEvtRegister 0x5367e4: hciCb.evtCback (hciCb at RAM 0x20073870, pool 0x536810) = cback. */
void HciEvtRegister(void *cb) {
    __builtin_memcpy(audio_ble_hci_stack_state_20073870 + 8, &cb, 4);
}

/* Cordio app_master.c AppScanGetNumResults, stock 0x503d14:
 * appMasterCb (RAM 0x20071670, pool 0x5040bc) numScanResults at +0x96. */
extern volatile uint8_t audio_ble_subsystem_state_20071670[];
uint8_t AppScanGetNumResults(void) { return audio_ble_subsystem_state_20071670[0x96]; }

/* LVGL lv_tick.c lv_tick_inc, stock 0x473474: tick state RAM 0x2006f600
 * (pool 0x4734bc), sys_time at +0, sys_irq_flag at +4. */
typedef struct { uint32_t sys_time; volatile uint8_t sys_irq_flag; } g2c_lv_tick_state_t;
extern g2c_lv_tick_state_t audio_uart_lv_tick_state_s __asm__("audio_uart_lv_tick_state");
void lv_tick_inc(uint32_t tick_period)
{
    audio_uart_lv_tick_state_s.sys_irq_flag = 0;
    audio_uart_lv_tick_state_s.sys_time += tick_period;
}

/* Cordio gatt_main.c GattSendServiceChangedInd, stock 0x4b5a44. gattCb at RAM
 * 0x20074f38 (pool 0x4b5ad8): +0 registered flag, +1 Service Changed CCC index.
 * Indicates handle 0x12 (GATT_SC_HDL) with {start, end} little-endian. */
extern volatile uint8_t audio_ble_adv_resume_state_20074f38[2];
extern uint16_t AttsCccEnabled(uint8_t connId, uint8_t idx);                       /* 0x52c628 */
extern void AttsHandleValueInd(uint8_t connId, uint16_t handle, uint16_t len, uint8_t *pValue); /* 0x533ebc */
void GattSendServiceChangedInd(uint8_t connId, uint16_t start, uint16_t end)
{
    uint8_t svcChangedValues[4];

    if (audio_ble_adv_resume_state_20074f38[0] != 0u) {
        svcChangedValues[0] = (uint8_t)start;
        svcChangedValues[1] = (uint8_t)(start >> 8);
        svcChangedValues[2] = (uint8_t)end;
        svcChangedValues[3] = (uint8_t)(end >> 8);
        if (connId == 0u) {
            for (connId = 1u; connId < 4u; connId++) {
                if (AttsCccEnabled(connId, audio_ble_adv_resume_state_20074f38[1]) != 0u) {
                    AttsHandleValueInd(connId, 0x12u, 4u, svcChangedValues);
                }
            }
        } else if (AttsCccEnabled(connId, audio_ble_adv_resume_state_20074f38[1]) != 0u) {
            AttsHandleValueInd(connId, 0x12u, 4u, svcChangedValues);
        }
    }
}

/* littlefs lfs.c lfs_ctz_traverse, stock 0x4cd974: walk a CTZ skip-list from
 * head, calling cb(data, block) on every block. */
extern uint32_t lfs_ctz_index(void *lfs, uint32_t *off);                        /* 0x4cd6e4 */
extern int lfs_bd_read(void *lfs, const void *pcache, void *rcache, uint32_t hint,
                       uint32_t block, uint32_t off, void *buffer, uint32_t size); /* 0x4ca83c */
extern uint32_t lfs_fromle32(uint32_t a);                                        /* 0x4ca7b6 */
typedef int (*g2c_lfs_traverse_cb_t)(void *, uint32_t);
int lfs_ctz_traverse(void *lfs, const void *pcache, void *rcache, uint32_t head, uint32_t size, g2c_lfs_traverse_cb_t cb, void *data)
{
    uint32_t off;
    uint32_t index;

    if (size == 0u) {
        return 0;
    }
    off = size - 1u;
    index = lfs_ctz_index(lfs, &off);
    while (1) {
        uint32_t heads[2];
        int count;
        int err = cb(data, head);
        if (err) {
            return err;
        }
        if (index == 0u) {
            return 0;
        }
        count = 2 - (int)(index & 1u);
        err = lfs_bd_read(lfs, pcache, rcache, (uint32_t)count * 4u, head, 0u, heads, (uint32_t)count * 4u);
        heads[0] = lfs_fromle32(heads[0]);
        heads[1] = lfs_fromle32(heads[1]);
        if (err) {
            return err;
        }
        for (int i = 0; i < count - 1; i++) {
            err = cb(data, heads[i]);
            if (err) {
                return err;
            }
        }
        head = heads[count - 1];
        index -= (uint32_t)count;
    }
}

/* Cordio dm_main.c dmHciEvtCback, stock 0x4d299c: dmCb (RAM 0x20073b78, pool 0x4d2ae8) resetting at +16;
 * dmFcnIfTbl RAM 0x20000694 (pool 0x4d2aec); HCI event to DM id table ROM 0x6e006c (pool 0x4d2af0). */
typedef void (*g2c_dm_hci_handler_t)(void *);
void dmHciEvtCback(uint8_t *pEvent)
{
    if (audio_ble_dm_handler_state[16] == 0u || pEvent[2] == 0u) {
        uint8_t idx = ((const uint8_t *)0x6e006cu)[pEvent[2]];
        uint8_t *fcn;
        g2c_dm_hci_handler_t h;
        __builtin_memcpy(&fcn, audio_ble_dm_config + 4u * idx, 4);
        __builtin_memcpy(&h, fcn + 4, 4);
        h(pEvent);
    }
}

/* LVGL lv_freertos.c lv_thread_delete, stock 0x4d4650 (lv_thread_t.xTaskHandle at +8). */
extern void vTaskDelete(void *task);                                       /* 0x454aae */
uint32_t lv_thread_delete(void *thread)
{
    vTaskDelete(((void **)thread)[2]);
    return 1u;
}

/* AmbiqSuite am_hal_utils.c am_hal_triple_read, stock 0x4d5888: three reads under PRIMASK. */
void am_hal_triple_read(uint32_t u32TimerAddr, uint32_t ui32Data[])
{
    volatile uint32_t *r = (volatile uint32_t *)u32TimerAddr;
    uint32_t pm, a, b, c;
    __asm__ volatile ("mrs %0, PRIMASK\n\tcpsid i" : "=r"(pm) :: "memory");
    a = *r; b = *r; c = *r;
    __asm__ volatile ("msr PRIMASK, %0" :: "r"(pm) : "memory");
    ui32Data[0] = a; ui32Data[1] = b; ui32Data[2] = c;
}

/* liblc3 bits.h lc3_put_symbol (tns.c copy), stock 0x59a9c8: ac.low +4, ac.range +8, ac.carry +16;
 * renormalise via lc3_ac_write_renorm 0x439b54. Symbols are {uint16 low, uint16 range}. */
extern void lc3_ac_write_renorm(uint32_t *bits);                           /* 0x439b54 */
void lc3_put_symbol(uint32_t *bits, const uint16_t *symbol, int32_t s)
{
    uint32_t range = bits[2] >> 10;
    uint32_t low = bits[1] + range * symbol[2 * s];
    range = range * symbol[2 * s + 1];
    bits[2] = range;
    bits[4] |= low >> 24;
    bits[1] = low & 0xffffffu;
    if (range < 0x10000u)
        lc3_ac_write_renorm(bits);
}

/* NemaGFX nema_vg_line_intersect, stock 0x522f50: |det| < 1e-5f (ROM 0x5232c4) means parallel. */
int32_t nema_vg_line_intersect(float *x, float *y, float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3)
{
#pragma clang fp contract(off)
    float dy1 = y1 - y0, dx1 = x0 - x1;
    float c1 = dy1 * x0 + dx1 * y0;
    float dy2 = y3 - y2, dx2 = x2 - x3;
    float c2 = dy2 * x2 + dx2 * y2;
    float det = dy1 * dx2 - dy2 * dx1;
    if (__builtin_fabsf(det) < 1.0000000656873453e-05f)
        return 0;
    *x = (dx2 * c1 - dx1 * c2) / det;
    *y = (dy1 * c2 - dy2 * c1) / det;
    return 1;
}

/* liblc3 spec.c quantize, stock 0x59b76c: lc3_ne(dt, sr) = (dt + 1) * per-sample-rate table ROM 0x7728f0
 * (pool 0x59c178, {20,40,60,80,100,120}); unquantize_gain 0x59b714, lc3_hr 0x59b6a0. */
extern float unquantize_gain(int32_t g_int);                               /* 0x59b714 */
static const int32_t *const g2c_lc3_ne_tbl = (const int32_t *)0x7728f0u;
void quantize(int32_t dt, int32_t sr, int32_t g_int, float *x, int32_t *n)
{
    int32_t ne = (dt + 1) * g2c_lc3_ne_tbl[sr];
    float g_inv = unquantize_gain(-g_int);
    *n = ne;
    for (int32_t i = 0; i < ne; i += 2) {
        float xq_min = lc3_hr(sr) ? 0.5f : 0.625f;
        x[i + 0] *= g_inv;
        x[i + 1] *= g_inv;
        *n = (__builtin_fabsf(x[i + 0]) >= xq_min || __builtin_fabsf(x[i + 1]) >= xq_min) ? ne : *n - 2;
    }
}

/* 0x44a43c strlen (IAR word-at-a-time scan; same result as a byte scan) */
uint32_t g2c_strlen_44a43c(const char *s)
{
    const char *p = s;
    while (*p != '\0')
        p++;
    return (uint32_t)(p - s);
}

/* 0x4751c8 memcmp (IAR): byte steps return the byte difference; once both pointers are word aligned it compares
   words and returns -1/1 for the first differing word (big-endian order), then finishes the tail bytewise. */
int32_t g2c_memcmp_4751c8(const void *a, const void *b, uint32_t n)
{
    const uint8_t *p = a, *q = b;
    int32_t d;
    while (((uint32_t)p & 3u) != 0u) {
        if (n == 0u)
            return 0;
        n--;
        d = (int32_t)*p++ - (int32_t)*q++;
        if (d != 0)
            return d;
    }
    if (((uint32_t)q & 3u) == 0u) {
        while (n >= 4u) {
            uint32_t x = *(const uint32_t *)p, y = *(const uint32_t *)q;
            n -= 4u;
            p += 4; q += 4;
            if (x != y) {
                x = __builtin_bswap32(x); y = __builtin_bswap32(y);
                return x < y ? -1 : 1;
            }
        }
    }
    while (n != 0u) {
        n--;
        d = (int32_t)*p++ - (int32_t)*q++;
        if (d != 0)
            return d;
    }
    return 0;
}

/* 0x44900e IRQ_Context (CMSIS-RTOS2 FreeRTOS port): 1 in a handler, or with interrupts masked once the
   scheduler has started (xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED (1)) */
uint32_t g2c_irq_context_44900e(void)
{
    uint32_t ipsr, primask, basepri;
    __asm volatile ("mrs %0, ipsr" : "=r" (ipsr));
    if (ipsr != 0u)
        return 1u;
    if (xTaskGetSchedulerState() == 1)
        return 0u;
    __asm volatile ("mrs %0, primask" : "=r" (primask));
    if (primask != 0u)
        return 1u;
    __asm volatile ("mrs %0, basepri" : "=r" (basepri));
    return basepri != 0u ? 1u : 0u;
}

/* 0x577c34 linker veneer to math_errno_domain_set (0x439ca4) */
extern void math_errno_domain_set(void); /* 0x439ca4 */
void g2c_math_errno_domain_set_veneer_577c34(void)
{
    math_errno_domain_set();
}

/* 0x439c04 __aeabi_memcpy4: word path. Copies 16-byte blocks (all four words loaded before any is stored), then an
   8-byte pair, a word, a halfword and a byte for the remaining length bits; matters only for overlapping buffers. */
static void g2c_memcpy_words_439c04(volatile uint32_t *d, const volatile uint32_t *s, uint32_t n)
{
    while (n >= 16u) {
        uint32_t a = s[0], b = s[1], c = s[2], e = s[3];
        d[0] = a; d[1] = b; d[2] = c; d[3] = e;
        d += 4; s += 4; n -= 16u;
    }
    if (n & 8u) { uint32_t a = s[0], b = s[1]; d[0] = a; d[1] = b; d += 2; s += 2; }
    if (n & 4u) { *d++ = *s++; }
    if (n & 2u) { *(volatile uint16_t *)d = *(const volatile uint16_t *)s; d = (uint32_t *)((uint8_t *)d + 2); s = (const uint32_t *)((const uint8_t *)s + 2); }
    if (n & 1u) { *(uint8_t *)d = *(const uint8_t *)s; }
}
void g2c_aeabi_memcpy4_439c04(void *dst, const void *src, uint32_t n)
{
    g2c_memcpy_words_439c04((uint32_t *)dst, (const uint32_t *)src, n);
}

/* 0x439be4 __aeabi_memcpy (IAR): copies bytes until the source is word-aligned, then takes the word path shared
   with __aeabi_memcpy4 (0x439c04) when the destination is aligned too; otherwise it loads source words and stores
   them as two halfwords (destination 2 mod 4) or byte, halfword, byte (odd destination), then copies the last
   n % 4 bytes one at a time. */
void g2c_aeabi_memcpy_439be4(void *dst, const void *src, uint32_t n)
{
    uint8_t *d = dst; const uint8_t *s = src;
    if (n == 0u) return;
    while (((uintptr_t)s & 3u) != 0u) {
        *d++ = *s++;
        if (--n == 0u) return;
    }
    if (((uintptr_t)d & 3u) == 0u) { g2c_memcpy_words_439c04((uint32_t *)d, (const uint32_t *)s, n); return; }
    if (((uintptr_t)d & 1u) == 0u) {
        for (; n >= 4u; n -= 4u) {
            uint32_t w = *(const volatile uint32_t *)s; s += 4;
            *(volatile uint16_t *)d = (uint16_t)w; d += 2;
            *(volatile uint16_t *)d = (uint16_t)(w >> 16); d += 2;
        }
    } else {
        for (; n >= 4u; n -= 4u) {
            uint32_t w = *(const volatile uint32_t *)s; s += 4;
            *d++ = (uint8_t)w;
            *(volatile uint16_t *)d = (uint16_t)(w >> 8); d += 2;
            *d++ = (uint8_t)(w >> 24);
        }
    }
    while (n != 0u) { *d++ = *s++; n--; }
}

/* 0x508ab4 invn_mag_enable_automrm (Even variant of invn_mag.c): reads the 4-byte MRM sample period from eDMP SRAM
   0x4a8, picks auto-MRM parameters for 10/20/40 ms (0 keeps the current ones, anything else fails with -1), then
   sets them and enables auto MRM. */
extern int inv_imu_read_sram(void *s, uint32_t addr, uint32_t len, void *buf); /* 0x508e8a */
extern int inv_imu_edmp_mrm_get_parameters(void *s, uint32_t *p);              /* 0x55d83c */
extern int inv_imu_edmp_mrm_set_parameters(void *s, const uint32_t *p);        /* 0x55d89e */
extern int inv_imu_edmp_mrm_enable_auto(void *s);                              /* 0x55d90c */
extern int inv_imu_edmp_mrm_disable_auto(void *s);                             /* 0x55d92c */
int invn_mag_enable_automrm_508ab4(void *s)
{
    int rc = 0;
    uint32_t p[6]; /* stock frame: parameters at sp+0..19, SRAM period word right after them at sp+20 */
    rc |= inv_imu_read_sram(s, 0x4a8u, 4u, &p[5]);
    rc |= inv_imu_edmp_mrm_get_parameters(s, p);
    uint32_t period = p[5];
    if (period != 0u) {
        uint32_t k;
        if (period == 10000u) k = 100u;
        else if (period == 20000u) k = 50u;
        else if (period == 40000u) k = 25u;
        else return -1;
        p[0] = k; p[1] = 1u; p[2] = k; p[3] = k * 15u; p[4] = k;
    }
    rc |= inv_imu_edmp_mrm_set_parameters(s, p);
    rc |= inv_imu_edmp_mrm_enable_auto(s);
    return rc;
}

/* 0x508b5a invn_mag_disable_automrm */
int invn_mag_disable_automrm_508b5a(void *s)
{
    int rc = 0;
    rc |= inv_imu_edmp_mrm_disable_auto(s);
    return rc;
}

/* 0x53ebbc nema_draw_line_aa(x0, y0, x1, y1, w): widens the segment into a quad of half-width w/2 (w clamped to >= 1)
   perpendicular to its direction (axis-aligned when |dx| < 0.5), enables AA on all four edges, rasterizes the quad in
   fixed point and restores the previous AA flags. */
extern float g2c_nema_atan(float x);                                  /* 0x524260 */
extern float nema_sin(float a);                                       /* 0x52405c */
extern float nema_cos(float a);                                       /* 0x524130 */
extern uint32_t nema_stencil_save(uint32_t e0, uint32_t e1, uint32_t e2, uint32_t e3); /* 0x52266e */
extern int32_t nema_f2fx(float f);                                    /* 0x5242cc */
extern void nema_raster_quad_fx(int32_t x0, int32_t y0, int32_t x1, int32_t y1,
                                int32_t x2, int32_t y2, int32_t x3, int32_t y3); /* 0x522e9c */
extern void nema_enable_aa_flags(uint32_t flags);                     /* 0x5226b2 */
void nema_draw_line_aa_53ebbc(float x0, float y0, float x1, float y1, float w)
{
    float dx = x1 - x0, dy = y1 - y0, adx, ox, oy;
    if (w < 1.0f) w = 1.0f;
    adx = (dx < 0.0f) ? -dx : dx;
    if (adx < 0.5f) {
        oy = 0.0f;
        ox = w * 0.5f;
    } else {
        float a = g2c_nema_atan(dy / dx);
        ox = (nema_sin(a) * w) * 0.5f;
        oy = (nema_cos(a) * w) * -0.5f;
    }
    {
        float ax = x0 + ox, bx = x1 + ox, cx = x1 - ox, dxx = x0 - ox;
        float ay = y0 + oy, by = y1 + oy, cy = y1 - oy, dyy = y0 - oy;
        uint32_t prev = nema_stencil_save(1u, 1u, 1u, 1u);
        int32_t f_dy = nema_f2fx(dyy), f_dx = nema_f2fx(dxx), f_cy = nema_f2fx(cy), f_cx = nema_f2fx(cx);
        int32_t f_by = nema_f2fx(by), f_bx = nema_f2fx(bx), f_ay = nema_f2fx(ay), f_ax = nema_f2fx(ax);
        nema_raster_quad_fx(f_ax, f_ay, f_bx, f_by, f_cx, f_cy, f_dx, f_dy);
        nema_enable_aa_flags(prev);
    }
}

/* 0x523a3a nema_raster_triangle_fan_f(verts, n, stride): emits the first triangle (v0, v1, v2) as a 7-slot command,
   then one 3-slot command per extra fan vertex, alternating the vertex register pair 0x130/0x134 and 0x140/0x144.
   Each command ends with 0xff000100 and the context flags word (+0x18 of the context at 0x20074efc) with bit 23
   copied from bit 24 and bit 2 set. */
extern uint32_t *nema_cl_get_space(int n); /* 0x514aec */
static uint32_t g2c_nema_fan_flags_523a3a(void)
{
    uint32_t f = *(volatile uint32_t *)(*(volatile uint32_t *)0x20074efcu + 0x18u);
    if (f & 0x01000000u) f |= 0x00800000u; else f &= ~0x00800000u;
    return f | 4u;
}
void nema_raster_triangle_fan_f_523a3a(const float *v, int n, int stride)
{
    int last = n - 2, i, k;
    int32_t ax = nema_f2fx(v[0]), ay = nema_f2fx(v[1]);
    int32_t bx = nema_f2fx(v[stride]), by = nema_f2fx(v[stride + 1]);
    int32_t cx = nema_f2fx(v[2 * stride]), cy = nema_f2fx(v[2 * stride + 1]);
    uint32_t *cl = nema_cl_get_space(7);
    int odd = 1;
    if (cl) {
        cl[0] = 0x120u; cl[1] = (uint32_t)ax; cl[2] = 0x124u; cl[3] = (uint32_t)ay;
        cl[4] = 0x130u; cl[5] = (uint32_t)bx; cl[6] = 0x134u; cl[7] = (uint32_t)by;
        cl[8] = 0x140u; cl[9] = (uint32_t)cx; cl[10] = 0x144u; cl[11] = (uint32_t)cy;
        cl[12] = 0xff000100u;
        cl[13] = g2c_nema_fan_flags_523a3a();
    }
    for (i = 1; i < last; i++) {
        int32_t x, y;
        k = (i + 2) * stride;
        x = nema_f2fx(v[k]);
        y = nema_f2fx(v[k + 1]);
        cl = nema_cl_get_space(3);
        if (cl) {
            cl[0] = odd ? 0x130u : 0x140u; cl[1] = (uint32_t)x;
            cl[2] = odd ? 0x134u : 0x144u; cl[3] = (uint32_t)y;
            cl[4] = 0xff000100u;
            cl[5] = g2c_nema_fan_flags_523a3a();
        }
        odd = !odd;
    }
}
