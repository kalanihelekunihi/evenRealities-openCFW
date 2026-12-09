/* BLE link diagnostics (new in stock 2.2.7.14, IAR unit 0x4b9938-0x4bb226).
 * Implemented in ble_diag_stats.c; only present when G2_FW_AT_LEAST(2, 2, 7, 14). */
#ifndef G2_BLE_DIAG_STATS_H
#define G2_BLE_DIAG_STATS_H
#include <stdint.h>
#include "../../include/g2_fw_version.h"


uint32_t ble_diag_now(void);
void ble_diag_inc8(uint8_t *p);
void ble_diag_inc16(uint16_t *p);
void ble_diag_add16(uint16_t *p, uint32_t add);
void ble_diag_inc32(uint32_t *p);
int32_t ble_diag_role_of(uint8_t link);
void ble_diag_emit(uint32_t id, uint8_t link, uint8_t kind, uint8_t flags, uint32_t w1, uint32_t w2, uint32_t w3, uint32_t w5, uint32_t w6, uint32_t w7);
void ble_diag_emit_link(uint32_t id, uint8_t link, uint8_t kind, uint8_t flags, uint32_t w3, uint32_t w5, uint32_t w6, uint32_t w7);
uint8_t ble_diag_link_state(uint8_t link);
uint32_t ble_diag_session_begin(uint8_t kind, uint32_t unused);
uint8_t ble_diag_session_mark(void);
void ble_diag_session_report(uint8_t kind, uint8_t arg);
void ble_diag_hci_cmd_timeout(uint16_t opcode);
void ble_diag_hci_recover(uint32_t arg);
void ble_diag_hci_error(uint32_t err);
void ble_diag_reset_begin(uint8_t reason);
void ble_diag_reset_report(void);
void ble_diag_session_end(void);
void ble_diag_radio_boot(uint8_t stage, uint32_t status);
#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* 2.2.9.22 BT recovery urgent-log helpers (0x4cbb3e..0x4cbc3a) and the error_check diag with dir/pkt_len. */
int32_t ble_diag_recov_rl_begin(void);
void ble_diag_recov_rl_done(void);
void ble_diag_recov_rl_abort(uint16_t drop);
void ble_diag_recov_seq_note(uint32_t seq);
uint8_t ble_diag_recov_wait(uint32_t timeout_ms);
void ble_diag_hci_spi_err(uint32_t status, uint8_t dir, uint32_t pkt_len);
void ble_diag_gatt_stall(uint8_t link); /* 0x4ccc38 */
#endif
void ble_diag_em9305_update(uint32_t status, uint8_t step, uint32_t detail, uint8_t extra);
void ble_diag_link_state_set(uint8_t link, uint8_t state);
void ble_diag_connect_start(uint8_t link, uint8_t kind);
void ble_diag_link_open(uint8_t link);
#if G2_FW_AT_LEAST(2, 2, 10, 10)
void ble_diag_link_peer_set(uint8_t link, uint8_t type, const uint8_t *addr); /* 2.2.10.10 0x4cef92 */
#endif
void ble_diag_link_ready(uint8_t link);
#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* 2.2.9.22 0x4cc3a6/0x4cc46c: no detail argument (the record carries the time since the attempt started). */
void ble_diag_connect_fail_state(uint8_t link, uint8_t stage, uint8_t status, uint16_t reason, uint8_t state);
void ble_diag_connect_fail(uint8_t link, uint8_t stage, uint8_t status, uint16_t reason);
#define BLE_DIAG_CONNECT_FAIL(link, stage, status, reason) ble_diag_connect_fail((link), (stage), (status), (reason))
#else
void ble_diag_connect_fail_state(uint8_t link, uint8_t stage, uint8_t status, uint16_t reason, uint32_t detail, uint8_t state);
void ble_diag_connect_fail(uint8_t link, uint8_t stage, uint8_t status, uint16_t reason, uint32_t detail);
#define BLE_DIAG_CONNECT_FAIL(link, stage, status, reason) ble_diag_connect_fail((link), (stage), (status), (reason), 0u)
#endif
uint8_t ble_diag_close_class(uint8_t reason);
void ble_diag_link_close(uint8_t link, uint8_t reason, uint8_t stage, uint32_t detail);
void ble_diag_conn_params_set(uint8_t link, uint16_t interval, uint16_t latency, uint16_t timeout);
uint32_t ble_diag_conn_params_get(uint8_t link);
void ble_diag_rssi_sample(uint8_t link, int8_t rssi);
void ble_diag_link_event(uint8_t link, uint8_t a, uint8_t b, uint8_t c, uint32_t d);
void ble_diag_watch_fire(uint32_t seq);
#if G2_FW_AT_LEAST(2, 2, 9, 22)
void ble_diag_watch_arm(uint8_t link, uint8_t conn_id, uint16_t a, uint16_t b); /* 0x4cc7fa */
#else
void ble_diag_watch_arm(uint8_t link, uint16_t a, uint16_t b);
#endif
void ble_diag_watch_disarm(uint8_t link);
void ble_diag_sec_fail(uint8_t link, uint8_t status, uint8_t bonded, uint8_t ltk);
void ble_diag_sec_start(uint8_t link);
void ble_diag_sec_mic_fail(uint8_t link, uint8_t a, uint8_t b);
void ble_diag_sec_encrypted(uint8_t link, uint8_t ok);
void ble_diag_bond_cleared(uint8_t link);
void ble_diag_bond_nvm_fail(uint32_t err, uint32_t alt, uint8_t slot);
void ble_diag_bond_nvm_write(void);
void ble_diag_slave_event(uint8_t a, uint8_t b, uint8_t c, uint8_t d);
void ble_diag_gatt_disc_start(uint8_t link);
void ble_diag_gatt_disc_fail(uint8_t link, uint8_t status, uint16_t handle, uint8_t retry, uint8_t step, uint32_t detail);
void ble_diag_gatt_cccd_write(uint8_t link, uint16_t handle);
void ble_diag_gatt_rx(uint8_t link, uint8_t ok);
void ble_diag_gatt_error(uint8_t link, uint8_t status, uint16_t a, uint16_t handle, uint16_t d);
void ble_diag_ring_scan_start(uint8_t reason);
void ble_diag_ring_scan_stop(uint16_t a, uint16_t found, uint32_t c, uint8_t d, uint8_t e, uint8_t f);
uint32_t ble_diag_stall_pack(uint8_t kind, uint8_t sub, uint16_t arg);
uint8_t ble_diag_stall_tag(uint8_t kind);
void ble_diag_stall_count(uint8_t kind);
void ble_diag_stall_begin(uint8_t kind, uint16_t arg, uint8_t sub);
void ble_diag_stall_end(uint8_t kind);
void ble_diag_buf_class(uint8_t cls);
void ble_diag_flush(uint32_t unused);
void ble_diag_init(void);

#endif
