# 2.2.7.14 port progress

Last update 2026-12-04 02:18 CST. Tag `v2.2.7.14` is not reached.

## Tag criteria
1. Every changed or added function has C (untestable ones listed).
2. The 2.2.7.14 build links and boots the same as stock in the sim (`v22714/simcur.sh`).
3. The 2.2.6.10 per-file objects are unchanged (`v22714/ident.sh`). The only expected DIFF is the uncommitted g2c_nema_vg_path.c fix; NEW entries are the empty 2.2.7.14-only units.

## Tracker
Run `python3 build/vdiff/2.2.7.14/track2.py -v` from the repo root (needs both `v2.2.6.10-link` and `v2.2.7.14-link` ELFs).
- changed: done when a 2.2.7.14-guarded file cites the new address, or the new address is in `reviewed.tsv` (stock body checked: same code, or a change that lands without a citing file, such as the generated Cordio app_main.c).
- changed-const: done when a file citing the address or the stock name has every `old->new` pair from the note as `G2_FW_SINCE(2, 2, 7, 14, new, old)`. Pairs listed in `const_derived.tsv` (computed in C as base+N, sizeof, or a dead branch) count as done.
- removed: handled when the symbol is linked in the 2.2.6.10 image but not in the 2.2.7.14 one (or a guarded file cites it).

| Category | Count |
|---|---|
| changed-done | 251 |
| changed-todo | 1 |
| changed-noC | 0 |
| const-done | 327 |
| const-todo | 0 |
| removed-handled | 64 |
| removed-todo | 0 |
| removed-noC | 10 (5 teleprompt page-data functions guarded out) |

Added spans: 29 of 102 are uncovered (4,352 bytes).

## Done (teleprompt rework)
- **teleprompt_line_cache.c** (0x59123c–0x5926dc): difft v22714-d.
- **APP_PbTxEncodePageLoadDone** (0x58e472): Inferred, not difft-tested.
- **Descriptor 0x7845d4**: committed.
- **teleprompt_line_view.c** (0x59014c–0x590727): difft v22714-e.
- **UI state layout** (RAM 0x2006fb1c, 0x1bc bytes):
  - Defined in teleprompt_ui_internal.h and teleprompt_ui.c.
  - The views in teleprompt_timer_mgr.c and teleprompt_fsm_actions.c follow it.
  - The size is set in teleprompt_translate_data.c.
  - TRANSITIONAL: the 2.2.6.10-only fields (sync_mode, window_first_page, current_page, current_line, switching) sit after +0x1bc, so the array is 0x1d0 bytes. Remove them once the page-window functions are ported, then assert sizeof == 0x1bc.
- **UI functions:**
  - verified by difft v22714-f: pause_hint_show/hide, action_pause/resume/exit/exit_animated, height_anim_exec_cb
  - verified by difft v22714-g: state_get, elapsed_time_update (event 0x12→0x10), input_handler
  - verified by difft v22714-h: menu_list_event_cb, collapse_animate (log line 0x67d), collapse_anim_ready_cb (2.2.7.14 0x55c162 adds a line-view rebalance)
  - verified by difft v22714-i: teleprompt_ui_scroll_bar_set_value_55a734 (stock teleprompt_ui_scroll_bar_update, one argument: top gline)
  - verified by difft v22714-j: teleprompt_timer_countdown_start and auto_scroll_start
  - verified by difft v22714-k: scroll_event_cb
  - verified by difft v22714-l: scroll_sync_send 0x55ab88 (struct passed to APP_PbTxEncodeScrollSync recorded via `hookrec` in mkui.py)
  - verified by difft v22714-m: action_main_page_create 0x55afd0 (page labels gone; line cache init/focus, line view create)
  - verified by difft v22714-n: action_display_main_page 0x55b2b8
  - verified by difft v22714-o: action_page_data 0x55b71c, action_ai_sync 0x55bac0 (the added span; same C name ..._5564a8), action_scroll_sync 0x55bbb0
  - verified by difft v22714-p: get_scroll_y_by_offset 0x55a538 (new; functions.tsv wrongly pairs it with ai_mode_page_process), main_input 0x55a972. mkui.py now has a0/a1/a2_override and hrt_script for per-call stub values.
  - verified by difft v22714-q: action_display_menu_page 0x55ae3c, action_update_elapsed_time 0x55c268 (log lines only)
  - verified by difft v22714-r: fsm_handler 0x559de0 and event_name 0x559d46 (17 events; tables in S5-ui-b-data/teleprompt_data.c: event names RAM 0x20003e10, FSM table ROM 0x6c5068 checked byte by byte). Note: a mutant that changes TP_UI_EVENTS makes the harness lock up (bad table pointer -> PC 0xeffffffe), so use log-line mutants instead.
  - static check (stock listing): teleprompt.c common_data_handler 0x58f852 (log lines) and ui_event_handler 0x58f99c (exit calls teleprompt_line_cache_deinit 0x591d8c)
  - 2.2.6.10 objects SAME for teleprompt_ui.c, teleprompt_ui_actions.c, teleprompt_data.c, teleprompt.c (21:36 CST)
  - The line cache and line view are now linked into the 2.2.7.14 image, via the exit paths and the ready callback.
- **Controller / FSM (2.2.7.14 only, 2.2.6.10 objects SAME):**
  - verified by difft v22714-s: action_page_data 0x5930b0 (line cache; new window test), ai_sync 0x593192 / scroll_sync 0x593300 (events 0x0e/0x0f), heartbeat 0x5933cc
  - verified by difft v22714-t: action_app_start 0x592a2a (start_line < 10; total_lines checks), action_file_list 0x593008
  - static check: timer_mgr_process_auto_reflash 0x58ea90 (get_scroll_y_by_offset), prvCommand_teleprompt 0x587a88 (page dump from the line cache)
- **Page window removed for 2.2.7.14:** the transitional UI fields are gone (sizeof 0x1bc asserted; teleprompt_translate_data.c sizes the array 0x1bc). get_scroll_target_y, window_scroll_max, line_in_window, window_first_page_for, get_scroll_y_by_page_line_id, ai_mode_page_process, scroll_bar_set_value (old), scroll_end_check, page_label_create/set_text, window_labels_refresh, main_page_switch_prev/next and all of teleprompt_page_data.c are now `#if !G2_FW_AT_LEAST(2, 2, 7, 14)`.
- **Helpers** in build/ws-app-20261122/v22714/ (untracked):
  - `fdiff.py NAME`: old/new diff
  - `resid.py NAMES`: residual diff after relocation normalisation
  - `reloc.py`: relocation-only classifier. None of the changed rows are relocation-only.
  - `rammap.py OLDRAM...`: 2.2.6.10→2.2.7.14 RAM addresses
  - `mkui.py SPEC`: generic UI difft spec generator; add a CFG entry
  - `ann2.py`, `cl2.py`, `logargs.py`: listings

## Done (changed-const, 22:12 CST)
All 35 leftovers are versioned; 2.2.6.10 objects SAME for all 22 touched files. Each new value was checked against the stock listing (`fdiff.py`):
- sync_framework.c +4 lines: the four DataCmd listeners, five timeout listeners, reply listeners (base only), SyncScheduleManagerInit, SyncTimeoutDetectionThreadStartup, SyncModuleReceivedDataHandler.
- _fileCaculateCRC (ota_service_file_parse.c, +127 lines), app_db.c (_evenEraseAllBondInfo 142/144→176/178, AppDbDeleteAllRecords 1114→1478), APP_MasterSetTargetAddrName 1144/1150→1306/1312, SVC_FlashDBBlobRead 241→268, AUD_SendMessage 281→283, ancc _rxSyncEventCallback 372/374→380/382, BLE WSF _thread_resource_init 108→109 (thread_ble_wsf.c; the g2c_untested_leaves copy is the production thread), SVC_CodecDMICOpen/Close second line, APP_MasterRingMacIsSet, RPC_SystemBleStatusSync, RequestDisplayReflash, DEV_SendMessage.
- am_devices_hongshi_status_check_and_recovery: the four value logs move from level 3 (mask 0x0c400000) to level 4 (0x10400000); the 676→904 size is literal pool only.
- findConnIdByAddr: **appConnCb_t grows 0x30→0x44** in 2.2.7.14 (array 0x200717b0→0x20071680). Versioned in app_ble_peer_mgr.c only; every other user of the array still assumes 0x30 (see Next).

## Done (appConnCb_t stride, 22:20 CST)
appConnCb_t (Cordio app connection CB, RAM 0x200717b0 → 0x20071680) grows from 0x30 to 0x44 bytes in 2.2.7.14. The 12 stock load sites only change the stride, and `[row, #-63]` (= +5 with the new stride) shows the 0x00..0x2f fields keep their offsets, so the 20 bytes are appended. Every C user now uses `APP_CONN_CB_STRIDE` = `G2_FW_SINCE(2, 2, 7, 14, 0x44u, 0x30u)`; the structs in app_connect_params.c, app_master_conn.c and app_slave_product.c size their tail from it. Log lines also moved for appSlaveConnOpen (0x129→0x12a), appSlaveResolveAddr (0x166→0x168), AppMasterSecurityReq (0x3a5→0x3ad). 2.2.6.10 objects SAME (g2c_untested_leaves.c is not built).

## Done (22:32 CST)
- **Generated Cordio appConnCb_t**: sources.json now generates `cordio/.../apps/app/app_main.h` with a 0x14-byte `g2Tail` when `G2_FW_VERSION >= 2020714`, so the generated app_main.c/app_master.c/app_slave.c (AppDbGetHdl, appNumConns, AppConnIsOpen, ...) index with stride 0x44. 2.2.6.10 generated objects SAME. Hand copies in master-dispatch (pair_event, dispatch_b, slave_finish, slave_finish_ccc) use APP_CONN_CB_STRIDE too.
- Stride/log-only rows cited: _bleMasterGetCB, AppAddDevToResList, appConnReadRemoteFeatTimerStart, AppCheckBonded, AppMasterProcDmMsg, APP_BleHwErrorReset (942/946→1108/1112), APP_BleConnectTimeoutCheckEvt (914→1080).
- `reviewed.tsv`: 13 "changed" rows whose body is identical after relocation (the tsv size includes the pool or trailing data), the 3 generated app_main.c rows, teleprompt_ui_event_name.
- functions.tsv: AppDbSetCacheByHash is not removed; it is 0x47cd0c (same five callers), dropped from added.tsv.
- Helper `v22714/cclass.py` (untracked): splits each changed row's stock diff into immediate-only and structural changes (`cclass.out`).

## Done (22:45 CST)
- **even_ai action-7 timeout** (b7770be69): new `even_ai_action7_timeout_ms` 0x4e78a8 (10000 ms when ready state +9 is 1, else 3000).
- **Log lines**: thread_audio.c 252→254 (row 0x541fe6), service_gesture_processor.c 0x25→0x26 (0x507854), box_uart_mgr.c comm_read 0x1a/0x40→0x3a/0x60 (0x53f8ea).
- **Box detect case state** (2.2.7.14 local record RAM 0x200751bc): new tracepoint `box_detect_trace_case_state_4adbdc` (event 0x208, 7 words); set_in_case 0x4add10 and set_lid_open 0x4ae4f8 now store/check/trace only on change; set_soc/set_charging are replaced by the combined `box_detect_set_case_info_4ae490` (trace only when charging or lid changed), called from get_battery_status 0x575184 (a 6-byte frame keeps the current lid; log lines 0x418/0x41f→0x413/0x41a); BoxDetect_ReceiveCaseInfoFromPeer traces when the peer in-case byte changes (call 0x4ae7ee; log lines 0x267/0x26c/0x29e→0x299/0x29e/0x2d1). 2.2.6.10 objects SAME.
- functions.tsv: box_detect_get_soc is 0x4ae4e8 (0x4ae3e2 is BoxDetect_GetForceOutBox); case_soc/case_charge are not removed (0x4ae884/0x4ae894, same bodies; span dropped from added.tsv).

## Done (22:56 CST)
- even_ai_common_timer_mgr_process_timeout: both retry timers use even_ai_action7_timeout_ms (0x4e78a8); log line 0x55→0x5a.
- IMU_AIDStateUpdate log lines 0x39c/0x39e→0x3b3/0x3b5 (rest is register allocation).
- jbd4010 failure tracepoint 0x20305 {kind,0,0,0,0}: PartialReflash (kind 3, line 0x1cc→0x1cd), read_chipId (kind 4, lines 0x256/0x259→0x258/0x25c), read_dieId (kind 5, lines 0x268/0x26e→0x26b/0x272).
- UART sync errors: UART0_IRQHandler counts overrun (bit 10, new counter); new uart_sync_error_stats_trace 0x58a1ac (tracepoint 0x705 per moved counter) called by uart_thread_handler after each wait; log line 0x9f→0xa3.
- Citations: AppDiscProcAttMsg 0x537f18, appDiscPairCmpl 0x537768 (stride only). reviewed.tsv: ui_onboarding_menu_create, central_cancel_connect_retry_work, am_util_stdio_snprintf, ft_lv_fs_stream_close.
- functions.tsv: SendDataToBothExt starts at 0x46536e (0x465444 is mid-body); span dropped from added.tsv.
- Found: the 2.2.7.14 tracepoint 0x705 also fires on sync-module allocation failure (SendDataToBothExt and siblings, CommonEventDataPacket); port with the Send* rows.

## Done (23:01 CST)
- **Sync-module allocation tracepoint** (new `include/g2_sync_trace.h`, `G2_SYNC_TRACE_ALLOC(line)` = tracepoint 0x705 {1, line}, a no-op before 2.2.7.14): SendDataToBoth, SendDataToBothExt, SendDataToPeer/PeerExt (send_core.c), SendInputEventToPeers, SendIdle/SendStartUpCommandtoScheduleManager, SendUserDataToThreadPool (user_response.c), AsyncRequestDisplayStartUp/Reflash, AsyncSendInputEventToPeers; all their log lines versioned. 2.2.6.10 objects SAME.
- Still to do in this family: CommonEventDataPacket (restructured, two 0x705 sites at lines 58/65), system_monitor_common_data_handler (0x705 kind 6).

## Done (23:08 CST)
- Display manager queue failures emit tracepoint 0x20405 {1}: the five Async_GraphicsDev_* senders (display_manager_state_table_776a3c.c) and send_async_reflash_msg; log lines versioned. functions.tsv: Async_GraphicsDev_BrightCtrl runs to 0x47487e (0x474852 span dropped from added.tsv).
- Storage tracepoint 0x405: littlefs_init {1,1,0,first mount error,0} when the mount only works after the format; SVC_KvdbInit / SVC_NvdbInit {2,0,0,result,0} on fdb init failure; all log lines versioned.
- Tracepoint survey: `v22714/tpsites.out` (untracked) lists every 2.2.7.14 call to 0x475012 by function, event id and word count.
- Disp_Mgr_ThreadHandler: functions.tsv pairs it with a new `display_device_mode_set` (command 8) at 0x474324; the thread handler itself starts later (events 0x20100/0x20101). Still to port.

## Done (23:12 CST)
- **flashDB error tracepoints** (added 0x5469f8..0x546aa5, now in fal-norflash-read.c): rate limiter `flashdb_trace_window_take` (12-byte window, clock 0x47e9f4, period 60), `flashdb_trace_op_error` (0x405 {3,0,op,err,count}) and `flashdb_trace_kv_error` (0x405 {4,0,0,err,count}). 0x546aa6 is the moved `_flashDBInit` (already paired).
- _flashDBRead / _flashDBWrite / _flashDBErase: op 1/2/3 traces on failure; lines 75→99, 85→110, 98/105/114→124/131/140.
- SVC_FlashDBBlobWrite 0x546df6: a failed store now logs "set the %s value fail, ret = %d" (line 284, db.api) and traces kv_error.

## Done (23:18 CST)
- system_monitor_common_data_handler 0x58a630: 0x705 {6,0} after "display is running"; lines 0x30/34/36/38/3d/4c -> 0x31/35/37/3a/3f/4e.
- DRV_ALSInit 0x4afe8e: 0x60405 {1} on an ID mismatch; lines 400/0x193 -> 0x1a2/0x1a7.
- silent_mode_common_data_handler 0x469a1c: on turning silent mode off, master traces 0x40402 {ticks since on} and clears the on-tick (RAM 0x20075258, new global `silent_mode_on_tick`). The on-side (silent_mode_ui_event_handler 0x46a0a8: 0x40401 {1|2}, then stores the tick) has no C yet, so the off trace reports 0 until that handler is ported. Line 0xbd -> 0xc5.
- jdb4010_status_check 0x599684: 0x20305 {reg 1|2, status byte, 0,0,0} after each of the 4 failure logs; lines 0x2da/2dd/2e3/2e6 -> 0x2de/2e2/2e9/2ed.
- jdb4010_status_recovery 0x599894 (lines 0x310/314/316 -> 0x318/31c/31e) and am_devices_jbd4010_set_display_offset 0x598d44 (lines 373/382/389/396 -> 374/383/390/397).
- functions.tsv: status_recovery size 100 -> 304 (dropped bogus added span 0x5998f8); set_display_offset start 0x598da4 -> 0x598d44, size 464.

## Done (23:33 CST)
- **ALS read status** (static check against the stock listing): opt3007_register_read 0x518c70 now stores through a pointer and returns the I2C status; the value-only form is the added wrapper 0x518ca8 (field helpers, production test). DRV_ALSReadData 0x4affb2 returns the status; Start 0x4b0214 logs "ALS start read i2c error" (line 0x216), Polling 0x4b04b0 traces once per kind via the added `als_trace_error_once_4af8a8` (0x60405 {2}, mask RAM 0x200757f4, cleared by Open 0x4b0050 / Close 0x4b0164). All ALS log lines versioned. functions.tsv: Adjust is 0x4b0374, Handler 0x4b0690, Polling 0x4b04b0 (476), ReadData 158 bytes; bogus spans 0x4b0036/0x4b0374 dropped.
- **Touch driver traces**: Save/ReadProximityBaseline, Write/ReadGestureCfg emit 0x30105 {1, kind 1..4, ret, count, 0} through the added rate window 0x5602d0 / tracer 0x5606f4 (RAM 0x200747f8, period 60); log lines versioned. ReadGestureCfg is 164 bytes.
- **GX8002 requests**: a failure on the third attempt traces 0x50405 {3,0,0,0,cmd,status,0,0} (added 0x580ea8 window, 0x581a74 tracer, RAM 0x200748b8) in ReadVersion, SwitchBFMode, SwitchWakeupMode, QueryMicState, SetMicGain, DMICCtrl, I2SOutputCtrl, MicDelay1Bit, GetVoiceEvent (cmd 0xffff); all their log lines versioned.
- 2.2.6.10 objects SAME for every touched unit.

## Done (23:41 CST)
- **Gesture slider error**: after the SLIDER_EVENT_ERROR reset and version read, 0x5079f0 traces 0x30105 {3,0,0,0,0} (template ROM 0x78b63c); log lines versioned.
- **Box UART errors**: added 60000-tick error window (`box_uart_error_trace_53f844`, flush 0x53f896, tracepoint 0x805, RAM 0x20075840/0x20074bc8/0x20074bcc); DEV_BoxRevcMsgProcess 0x53fb0c traces stop/clear/unpack/send/tx-flush/start failures; log lines versioned.
- **npmx I2C errors**: added 600000-tick window (`npmx_i2c_error_trace_515c66`, flush 0x515cc2, tracepoint 0x305 from ROM 0x789850/0x789864); i2c_read 0x515d46 and i2c_write 0x515dd8 trace failures; log lines versioned.
- **DEV_CheckBatInfo 0x4cae14**: 0x106 battery trace every 300 ticks while discharging / 1800 while charging (count resets on a state change), then flushes the npmx and box windows; log lines versioned.
- 2.2.6.10 objects SAME for every touched unit.

## Done (23:55 CST)
- **Notification-settings trace**: added 0x4db538 (`pb_notif_settings_trace_4db538`, tracepoint 0x40205 {flags, whitelist CRC, 0, reason}, role 1 only). PB_RxNotifCtrl 0x4db7aa traces reason 1 when a setting byte changes; PB_RxNotifWhitelistCtrl 0x4dbe1c reason 2 when the whitelist-disable byte changes; the notification thread handler 0x48feac reason 3 when a whitelist reload changes the cached CRC. Fault-template and log lines versioned (Ctrl 0x85/0x87/0x8c, WhitelistCtrl 0x12b/0x12d/0x131, handler 0xde, _thread_exit 0x48ff7a 0xf5/0xf7, Thread_SendEvtToNotifTask 0x100). Built code of 0x4db538 checked against the stock listing.
- 2.2.6.10 objects SAME for every touched unit.

## Done (23:54 CST)
- **OTA trace helpers** (added in 2.2.7.14, in ota_service_export.c): 0x4448f4 `ota_trace_event_4448f4` (tracepoint 0x70106 {type, kind, sub, offset}; subs 1..3 once per session via mask RAM 0x200750d8; sub 8/10 set the reported flag RAM 0x200758a9), 0x444964 file type of the active session (0xff idle), 0x444976 tracepoint 0x70107 {type, seconds since g2_ota_start_tick (RAM 0x200750cc)}. 0x444964/0x444976 have no callers wired yet beyond the status notifiers; the 30 call sites in _fileCmdParse/_fileRawDataParse/_verifyFlashContent etc. are still to do (list: v22714/otatr.callers).
- semantic_OtaNotifyStatus4/3/5 (0x448978/0x4489b8/0x448a00) trace {type, 4/3/5, 2/1/3} first; semantic_OtaCancelExport 0x448a4c traces an unfinished transfer (0x70305 {offset, size}) unless a failure was reported, then clears the trace state. Built code checked against the stock listing.
- Verification this session: ident.sh (23:52) only the expected g2c_nema_vg_path.c DIFF plus the 3 NEW 2.2.7.14-only units; sim v22714d1 (23:52) DFU_SAME, HCI 924, adv 1, display 2, faults 0.

## Done (00:01 CST)
- **_fileCmdParse 0x44577c / _fileRawDataParse 0x446f58 OTA tracepoints**: an event-stream diff of the stock bodies (calls + log lines; v22714/evstream.py, evmap.py) shows the only structural changes are the added trace calls. _fileCmdParse: trace(0xff,10,7) on START close failure, (0xff,1,4) header too short, (type,1,5) set-address failure, (type,6,7) open/close/open failures, (type,1,6) path error, (type,1,5) XIP address error; INFORMATION success clears the trace state and emits 0x70105 {type, storage, length, version}; RESULT_CHECK success paths emit the elapsed trace 0x70107 (external-flash second check only for non-zero types), failure paths trace (type,7,11/7/12/8). _fileRawDataParse: (type,6,12) session not ready, (6,8) buffered write failure, (6,9) after a write-verify failure, (6,10) for each external-flash erase/write/read/verify failure. All log lines in both functions versioned from the event map.
- added.tsv: span 0x446a5a..0x446f58 dropped (it is the tail of _fileCmdParse; the Strong functions.tsv row size 4830 is left alone, the real body ends at 0x446f58).
- 2.2.6.10 object SAME.

## Done (00:04 CST)
- **OTA FS self-repair**: _otaFsHealthProbe 0x4451d4 returns the failing step (1 alloc, 2 open-write, 3 short write, 4 open-read, 5 short read, 6 mismatch) instead of -1; _otaFsHealthCheckAndHeal 0x445534 emits tracepoint 0x70205 {first probe step, healed} on format failure, still-broken and healed (template ROM 0x796404 = {0, 1}). Log lines of both versioned. 2.2.6.10 object SAME.

## Done (00:09 CST)
- **Triage of every remaining row** (v22714/triage.py, evdiff.sh, opdiff.py; output v22714/triage.out): event-stream and opcode diffs old vs new per row.
- navigation_data_handler 0x58ca5c: same logic (events and log lines identical; only stack-slot allocation and pool data differ) -> reviewed.tsv.
- APP_ConnectParamHandler 0x47910c: log lines only (0x20e..0x249 -> 0x220..0x25b), versioned.
- DEV_CheckBoxOtaTimeout 0x4cafb6: line 0x1b8 -> 0x1e1 and tracepoint 0x805 {2, 0, elapsed seconds} (template ROM 0x792d24).
- _thread_exit comment cites its functions.tsv row 0x48ffbc (real start 0x48ff7a).
- 2.2.6.10 objects SAME.

### 2026-12-04 00:17 CST: charger session traces

- charger_common.c: new `chg_case_bits_4aebd8`, `chg_trace_session_start_4aebf8` (0x206) and
  `chg_trace_session_end_4aec52` (0x207) with session id/active globals (stock RAM 0x20074bd4 /
  0x20075844). CHG_OnBatteryLevelChanged (0x4af32a) opens/closes a session on an accepted
  charging change. _CHG_HandleInitSync (0x4aecc2) traces the startup-sync timeout as 0x105
  {3,0,0,0,0,retries}; lines 0x44/0x4f/0x5d/0x118 -> 0x81/0x8c/0x9c/0x15e.
- CHG_InitBatterySync (0x4aee32): clears the session state; lines 0x68/0x6d -> 0xa7/0xac.
- device_mgr.c: empty-battery poll (0x4cb04a) traces the first empty poll (0x105 {2,0,0,mV,soc,0}),
  ends the session (reason 2) and marks the power-off; ship-mode request (0x4cac30) ends the
  session (reason 4) and marks the power-off.
- display_ring_wear_persist.c: new `ring_persist_poweroff_mark_4751c8` (key 0xffffff83, then pull).
- 2.2.6.10 objects SAME. Still open in this area: added 0x4ae490 (box-detect triple-state
  change notify) and 0x4af8a8 (once-per-bit trace).

### 2026-12-04 00:23 CST: IMU bus-error traces, touch tracepoint, two log lines

- imu_icm45608.c: semantic_bus_read/write (0x4a5222/0x4a5266) report I2C errors through new
  `imu_bus_error_trace_4a51ec` (0x60205 {2,0,rc,count}, one per 60 clock units per direction via
  `imu_err_window_hit_4a51b8`, window state RAM 0x20074364). semantic_device_context_init
  (0x4a5332) reports a failed init as 0x60205 {1,0,rc,0}.
- service_input_manager.c: inpm_dev_type_index (0x4ca2c4) drops the ring slot, so
  INPM_TouchTracepoint (0x4ca2de) only emits the glasses record; line 0x104 -> 0xfa.
- APP_BleSlaveDisconnect (0x46f84c) line 0x304 -> 0x33a; APP_MasterResetSceneConnectPending
  (0x4a4204) line 0x503 -> 0x5a5. Both tsv sizes are short (Proven rows, left alone).
- 2.2.6.10 objects SAME.

### 2026-12-04 00:26 CST: fuel-gauge init failure trace

- npmx_main_driver.c: initialize_fuel_gauge (0x517088) records the failing step and error through
  new `fg_init_fail_record_515c58` (step 1 variant/ADC, 2 init, 3 ext state/inform; RAM
  0x2007589e / 0x200750ac), now stops after a failed nrf_fuel_gauge_init, and clears the record on
  success; 10 lines versioned (0x2a0.. -> 0x3c0..0x3f7). check_fuel_gauge_init (0x517cec) counts
  attempts (0x2007589d, max 3) and after the third traces 0x105 {1, step, err, 0, 0, 0} once
  (0x2007589f). npmx_backend_init (0x515e6a) traces a failed core init as 0x305 {2,1,0,err,0};
  lines 0x169/0x171 -> 0x1c1/0x1cb.
- 2.2.6.10 objects SAME.

### 2026-12-04 00:32 CST: silent-mode app flag, conn-update link trace

- silent_mode_set_from_app_46921c.c (0x46979c): the app-originated flag (RAM 0x200758d5) is set
  only after a successful sync send; lines 0x58/0x63/0x7e -> 0x5d/0x67/0x82.
- app_connect_params.c _connUpdateFinishInd (0x4788cc): a failed update emits
  ble_diag_link_event(1, 2, class, status, mode) with new `conn_update_status_class_477a7c`;
  13 lines versioned.
- 2.2.6.10 objects SAME.

### 2026-12-04 00:36 CST: pairing protobuf half size, pair-record skip, ANCC timer restart

- display_ble_security_auth_notify_impl.c / display_ble_ring_connect_notify_impl.c: the encode
  buffer half shrinks 0xd4 -> 0xd0 (2.2.7.14 0x4bf912 / 0x4c037c); `PB_HALF` via G2_FW_SINCE.
- pair_record_iter.c ble_pair_record_next (0x47bee0): also skips records whose byte +0x30 is 0.
- display_ble_ancc_proc_msg.c: cite 2.2.7.14 0x4c3c30 (timer remove-before-push already guarded).
- Deferred: appSecEncryptInd (0x4b5d40) calls new appSlaveDleFlush 0x4b5828 (DLE cluster, the
  +0x30 pending flag and +0x34 timer are set elsewhere).
- 2.2.6.10 objects SAME.

### 2026-12-04 00:40 CST: OTA bootloader flag lines, PT buzzer/SN lines, crash-record RTC time

- display_ble_ota_export_mode.c OTA_FileSystemSetBootloaderFlag (0x4796fc): lines 0x98/0x9f/0xa9 ->
  0xba/0xc1/0xcb; body unchanged.
- pt_procsr_box_panel.c set_buzzer_base (starts 0x57bfa0, TSV row 0x57c000): 0xd9c/0xd9f/0xdac ->
  0xd97/0xd9a/0xda7. pt_procsr_device.c set_board_sn_info (0x577abc): 0x79e/0x7ad/0x7bb -> 0x799/0x7a8/0x7b6.
- crash_record.c crash_record_recover_to_file (0x47fd12): the header now reads the RTC
  (service_time_current_calendar_get 0x44a4aa), prints "%04u/%02u/%02u %02u:%02u:%02u%s" with
  " (RTC unsynced?)" when year < 2020, and uses the "Time: %s" header (ROM 0x6d9bc0).
- 2.2.6.10 objects SAME.

### 2026-12-04 00:51 CST: codec health traces, sync/CEDP lines, whitelist encode, stock chart buckets

- thread_audio_codec_ctrl.c: AUD_CodecDmaInt (0x5421ae; the TSV row pairs it with AUD_PdmCtr) and
  AUD_CodecAudioCheck (0x542416) emit tracepoint 0x50405 (8 words) at most once per 60 clock units
  via new `aud_trace_window_hit_541d2c`; PdmCtr/CodecCtr/AudioCheck lines versioned.
- process_event2.c SyncModuleSendDataHandler (0x45e9ec): only log lines move (+4).
- display_master_request_core.c CommonEventDataPacket (0x464b02): allocation failures emit 0x705
  {1, 0x3a/0x41}; 8 lines versioned.
- display_ble_ancc_not_whitelisted.c (0x4dbbdc): NULL args return 2, encode half 0x4c, strings
  clamped to 31 characters plus NUL; lines versioned. Descriptor unchanged.
- dashboard_data_process_stock.c draw_stock_bmp_by_index (0x503fe4): each column draws its bucket's
  min..max (new `stock_bucket_range_503d7c`), joined to the previous close; lines versioned.
- reviewed.tsv: layout1_refresh_kind3_slots row (0x5bebfc) is two unchanged functions.
- Deferred: _ringEnableCccd (0x4c8b6c) adds pending/enabled/attempt fields to the ring state
  (+10..+14) shared with APP_BleRingProcMsg (ring CCCD retry cluster).
- 2.2.6.10 objects SAME.

### 2026-12-04 00:59 CST: codec DFU, display power, ring-unpair bond check, master connect/appConnOpen

- codec_dfu.c SVC_CodecDfu (0x57f090): failures emit 0x50405 {4,0,0,0,0,0,stage,0} (stage 1 load,
  2 UART, 3 no 'M', 4..7 boot header / stage 1 / stage 2 / flash); 8 lines versioned.
- display_driver_event_loop.c Disp_Mgr_ThreadHandler (0x4743a4, TSV row 0x474324): power on traces
  0x20100 {0} and records the tick; power off traces 0x20101 {ms on}; 2 lines versioned.
- display_ring_unpair_cleanup.c (0x4a484c): AppMasterSecClearAddr only after a confirmed bond
  removal, else the new "bond clear FAILED" log (0x67b); 3 lines versioned.
- _masterConnect (0x4a1b58) was already ported (ble_diag connect start/fail); cited.
- app_master_conn.c appConnOpen (0x50896a): line 0x37e -> 0x386 (stride already guarded).
- ident.sh at 00:59: only g2c_nema_vg_path.c DIFF (another agent's edit) plus the 3 NEW units.
- 2.2.6.10 objects SAME.

### 2026-12-04 01:07 CST: touch DFU traces, menu radius, SMP record dump lines; sim check

- service_touch_dfu.c TouchUpdateFirmwareCheck (0x56641c): each failed stage emits tracepoint 0x30105
  {2, 0, ret, 0, stage} (ROM templates 0x78baec..0x78bb64; 1 load, 2 switch, 3 enter, 4 meta,
  5 send, 6 verify, 7 exit); 19 log lines versioned.
- menu_page_ui.c Menu_ui_event_handler (0x463606): radius 0 on the focus object (0x463892); 9 log
  lines +1.
- display_ble_privacy_dump.c PrintSmpDbRecord (0x479860, TSV row 0x479aee): same body, 29 log lines +0x22.
- Sim boot check v22714d2 on 8ffa25e31: DFU_SAME, HCI 924, adv 1, display 2, faults 0.
- Still deferred: AppSlaveProcDmMsg is part of the DLE-flush cluster (DmConnSecLevel, 0x4ba334,
  5 s WsfTimer, 0x4ba39a/0x4b9bf4).
- Next: the tracepoint file backend (removed 0x47dd08..0x47e232, new bodies 0x47e604..0x47f0a0).
- 2.2.6.10 objects SAME.

### 2026-12-04 01:13 CST: tracepoint file backend (/log/tp)

- The 13 "removed" tracepoint/ring-persist rows 0x47dd08..0x47e232 are the same unit moved to
  0x47ea88..0x47f0a0 (rows are Strong, left as is).
- Changed: read_version 0x47ea88 now packs four components, each clamped to 255, one per byte;
  ring_persist_notify 0x47eb26 remembers a request made before the defer timer exists (RAM
  0x200758f1) and tracepoint_defer_init 0x47efe4 replays it after setup, writing
  "tp: replay pre-init flush request" to RTT (new SEGGER_RTT_WriteString 0x4d7648 in segger_rtt.c);
  trim 0x47ee38 keeps up to 8 files (was 4) and counts each deletion with ble_diag_buf_class(0)
  (0x4bac24); write_batch 0x47ef24 counts a failed write with ble_diag_buf_class(2).
- Unchanged (checked against the 2.2.7.14 listing, entered in reviewed.tsv as "removed row ..."):
  parse_file_entry 0x47ebb6, write_state 0x47ecc6, read_state 0x47ed2a, pull_backend_init 0x47ed92,
  close_active_file 0x47ee12, storage_lock 0x47ee30, open_new_file 0x47ee76, reopen 0x47eef0.
  track2.py counts a removed row as handled when reviewed.tsv has such an entry for its name.
- 2.2.6.10 objects SAME.

### 2026-12-04 01:19 CST: AT^BTDBG CLI command, log CLI rows

- The 2.2.7.14 log registrar (0x585de0) registers a fourth command, AT^BTDBG [DSLEEP|DBNVM|STAT] [0|1]
  (handler 0x585cec, descriptor RAM 0x20003458; SetLanguage and later descriptors move up 0x10).
  Ported: handler in prvCommand_log.c, descriptor in cli_commands_data.c (parameter count 2 inferred),
  registration in prvCommand_registrars.c, and AppDbConnFlagsNvmSkipSet 0x4795d0 (flag RAM 0x2007583a)
  in display_ble_privacy_dump.c. DSLEEP uses the existing task_deepsleep_disable_set/get.
  The DBNVM state byte (RAM 0x2000456e, .data) defaults to 1, inferred from the help text.
- logcat (0x58593c) and logf (0x5859cc) are listed removed but are unchanged at their new addresses
  (literal-pool reach only); AT^LOGTYPE is unchanged at 0x585a28 (its TSV row 0x5858f6 spans logcat..AT^LOGTYPE).
- Still open: the readers of the two test flags in the AppDb NVM cluster (AppDbSetCacheByHash).
- Fixed the rtos_config.c comment that named AT_LOGTYPE as the deep-sleep switch's caller.
- 2.2.6.10 objects SAME.

### 2026-12-04 01:22 CST: two "removed" rows found at new addresses

- get_silent_mode_ui_showing is at 0x46a0d4 (same body); log line 0x18b -> 0x19f.
- display_device_mode_set is at 0x474324 (same body; this is the address the TSV gives to
  Disp_Mgr_ThreadHandler, which really starts at 0x4743a4); log line 0xc1 -> 0xc2.
- Found, not ported: AppDbCheckValidRecord is at 0x47be20 and now calls the new AppDbDeleteRecord
  0x47bb48 (NVM invalidation with RAM rollback, line 0x3de) and logs line 0x444 when the
  invalidation is not confirmed; _AppDbPersistRecord 0x47ba70 rewrites once on a verify failure
  (lines 0x3a9/0x3b2, failure counter RAM 0x20074b98). Part of the AppDb NVM cluster.
- 2.2.6.10 objects SAME.

### 2.2.7.14 checkpoint (04 01:27 CST)
- Verification on the f197f396a build: ident.sh rc=0, only g2c_nema_vg_path.c DIFF (another agent's uncommitted fix) plus 3 NEW units; sim v22714d3: DFU_SAME, HCI 924, adv 1, display 2, faults 0.
- reviewed.tsv: prvCommand_AT_LOGTYPE same code (AT^BTDBG ported separately); Strong removed rows found moved with same code: ble_appdb_print_all -> 0x47e604, ui_onboarding_main_destroy -> 0x4ad8b8, translate_data_get_dst_text -> 0x5a4d90.
- Counts: changed-todo 12, changed-noC 8, removed-todo 6, removed-noC 10; added covered 60/102 (42 uncovered, 8782 bytes).
- Left: BLE security (AppMaster/SlaveSecProcDmMsg, appSecEncryptInd, appSecPairCmpl, appMasterSecPairCmpl), DLE/watchdog in AppSlaveProcDmMsg, AppDb NVM (SetKey, SetCacheByHash, CheckValidRecord, _AppDbPersistRecord), ring CCCD, large BLE rows, _Scanf library change, appSlaveProcConnOpen/appSlaveProcMsg.

### 2026-12-04 01:36 CST: bond-not-persisted rollback in the pair-complete handlers

- child_pair_complete.c appMasterSecPairCmpl (0x5083ee) and slave_finish_pairing.c appSecPairCmpl
  (0x4b5bc4): when AppDbValidateRecord (0x47bc04, C pair_state.c) reports the bond did not reach NVM,
  log "bond NOT persisted to NVM - bonding rolled back" (lines 0x1f5 / 0x421, HCI vendor level
  ladder then WsfTrace fallback), clear the record pointer and row+5 (slave also row+7), and skip
  the pair-event callback. Checked against the stock listings.
- dispatch_b.c AppMasterSecProcDmMsg (0x508880): same dispatch, cited.
- get_silent_mode_ui_showing comment cites both addresses.
- 2.2.6.10 objects SAME; 2.2.7.14 links (01:32).

### 2026-12-04 01:47 CST: deferred DLE cluster, AppDb cache/check-valid

- Generated appConnCb_t (sources.json app_main.h hunk): the 2.2.7.14 tail is now named,
  `g2DlePending` (+0x30) and `g2DleTimer` (+0x34, wsfTimer_t), still 0x44 bytes. Generated
  app_slave.c appSlaveProcConnClose (0x4b57d4) stops that timer and clears the flag (reviewed.tsv).
- appSlaveProcConnOpen (0x4b57b4, app_slave_variants.c): clears the flag and sets the timer
  handler (appHandlerId, 2.2.7.14 RAM 0x2007583b), event 0x11, param connId.
- AppSlaveProcDmMsg (0x4b604c, app_slave_product.c): DLE only when DmConnSecLevel != 0 (then
  ble_diag_watch_arm(1, 251, 2120)), else deferred with a 5 s timer and log 0x5c9; data-length
  change disarms the watchdog (link 1); hardware error calls ble_diag_reset_begin(msg[4]) first;
  4 trace lines versioned (0x55b/0x55e/0x563/0x574 -> 0x5b8/0x5bb/0x5ce/0x5df).
- New appSlaveDleFlush 0x4b5828 and appSlaveProcMsg 0x4b5eb0 (deferred-DLE timer; retries in 1 s
  while DmConnCheckIdle & 3, log 0x537); appSecEncryptInd (0x4b5d40, slave_finish_ccc.c) flushes on
  status 0. appSlaveProcMsg C entry stays audio_ble_subsystem_primary_handler_4b3bec.
- AppSlaveSecProcDmMsg 0x4b69f0: stride only (cited).
- AppDbSetCacheByHash 0x47cd0c (display_ble_pair_record_clear.c): stores +0x86, persists through
  _AppDbPersistRecord unless the AT^BTDBG DBNVM switch (RAM 0x2007583a) is set.
- AppDbCheckValidRecord 0x47be20 (close_chain.c): deletes an unvalidated record through
  AppDbDeleteRecord and logs line 0x444 when the NVM invalidation is not confirmed.
- 2.2.6.10 objects SAME (incl. the generated app_slave.c/app_main.c/app_master.c objects); 2.2.7.14 links.
- Counts: changed-todo 7, changed-noC 7, removed-todo 0, removed-noC 10; added covered 66/102 (36 uncovered, 7594 bytes).

### 2026-12-04 01:52 CST: ring CCCD retry cluster, AppDbSetKey cite

- Ring state (ring_ui_state.c; 2.2.7.14 RAM 0x2007467c) grows 12 -> 16 bytes: +10 pending, +11
  enabled, +12 attempts, +14 epoch of the outstanding write.
- _ringEnableCccd 0x4c8b6c: skips the write (log 0x8c, level 4) when already enabled, pending, or 3
  attempts sent; otherwise ble_diag_gatt_cccd_write(2, handle), pending=1, attempts++, epoch, write.
  The flag-1 ring task event 4 still fires on the skip path. Lines 0x76/0x7e -> 0x83/0x92.
- APP_BleRingProcMsg 0x4c8e3c: new event 9 (ATT write response) handler: confirms (enabled=1), or
  retries after 200 ms (log 0x136) while attempts < 3 and the link is up, else gives up (0x13d);
  connect/disconnect clear the retry state; 4 lines versioned (0x110/0xe7/0xf6/0xfa -> 0x150/0x103/0x112/0x116).
- AppDbSetKey 0x47c820: event-stream diff shows only log lines and _AppDbPersistRecord; cited.
- Sim v22714d4 on a29a06a83 (deferred DLE): DFU_SAME, HCI 924, adv 1, display 2, faults 0.
- 2.2.6.10 objects SAME. Counts: changed-todo 4, changed-noC 7, removed-todo 0, removed-noC 10.

### 2026-12-04 01:54 CST: silent-mode exit trace, IMU traces

- silent_mode_ui.c silent_mode_ui_event_handler (0x469b34): display exit (status on) traces 0x40401
  {2 if app-originated else 1} on the master and stores the on-tick (RAM 0x20075258, never 0) read by
  the 0x40402 off-trace; 6 lines versioned (0xd6/0x14f/0x161/0x16c/0x171/0x17a -> 0xe4/0x15d/0x16f/0x17a/0x17f/0x188).
- DRV_IMUReadData (0x4a6670): FIFO parse failure traces 0x60205 {3, 0, rc, count} through a 60-unit
  window (RAM 0x2007484c); 9 lines versioned.
- DRV_IMUSetSensorParameters (0x4a54d4): magnetometer init failure traces 0x60305 {1, rc, 0}; 23 lines versioned.
- 2.2.6.10 objects SAME.

### 2026-12-04 01:58 CST: SSR microphone health check

- SVC_SSRProcess (0x5979a6): after the ratio, calls new 0x5977a8 (current, baseline): 50 blocks in a row
  with either energy >= 9e8 (kind 1) or a zero baseline (kind 2) trace 0x50405 {5, 0, 0, 0, 0, 0, 0, kind}
  through a 60-unit window (new 0x597774, RAM 0x200748ac); lines 0x63/0x69 -> 0x88/0x8e.
- 2.2.6.10 objects SAME.
- Still noC: npmx_get_adc_measurements (needs the new NTC fault code, added span 0x5160c2..0x516498 with
  0x516248/0x5162e4 and npmx lib additions 0x563ff0/0x564112/0x564336/0x56438a/0x564940),
  npmx_application_configure (1344->2100), unnamed 0x580056->0x5854aa.

### 2026-12-04 02:05 CST: nPM1300 charger error and temperature handling

- npmx_application_configure (0x516498): registers charger_event_callback (0x5160c2, BAT_CHAR_STATUS)
  and a BAT_CHAR_TEMP callback (0x5161fa), enables the charger error event (log 0x2bf), sets JEITA
  0/10/45/60 degC, NTC interval 3, die interval 0, enables cold/hot/die-high/die-resume events (0x31a),
  then enables the charger (moved from before the VBUS setup). All lines versioned.
- 0x56438a is a G2 variant of npmx_charger_errors_check (returns the error bytes; no release while the
  NTC sensor error is set); ported as npmx_charger_errors_check_56438a in npmx_main_driver.c. Its callback
  loop (types 9/10) is left out because G2 registers neither. The other new library bodies
  (temperature_set 0x563ff0, *_temperature_set 0x564336.., meas_interval_set 0x564940/0x564994,
  npmx_charger_task_trigger 0x564112) are the upstream npmx functions, now linked.
- 0x51613c traces 0x205 {1, code} per distinct error (16-entry ring, once a minute); 0x5161fa traces
  0x205 {2, new bits}; npmx_get_adc_measurements (0x516dd4) runs the cold/hot recovery poll (0x516248)
  and npmx_ntc_fault_recovery_poll (0x5162e4) after a good read; 4 lines versioned.
- 2.2.6.10 objects SAME.

- Sim v22714n1 on 12036b42b: DFU_SAME, HCI 924, adv 1, display 2, faults 0.

### 2026-12-04 02:11 CST: _bleSlaveProcMsg link diagnostics; unnamed 0x5854aa reviewed

- _bleSlaveProcMsg really starts at 0x46e748 in 2.2.7.14 (functions.tsv splits it at 0x46eb06; the
  "added" 0x46e748 span is its head). New: adv set-start/set-stop/start/stop with a non-zero status
  report ble_diag_slave_event; conn open runs ble_diag_connect_start(1, paired?), link_open and
  conn_params_set before appSlaveConnOpen; disconnect runs ble_diag_link_close(1, reason, stage, params)
  with stage 4 on unpair else new 0x46e188 (0x3e->3, 0x3d/5/6->5, else 7); adv-again with DM idle
  reports slave_event(4, 0, 3, 5). All 30 log lines versioned.
- 0x580056 -> 0x5854aa is a literal pool, not code: in reviewed.tsv.
- 2.2.6.10 objects SAME.

- Sim v22714n2 on 2a7f12144: DFU_SAME, HCI 924, adv 1, display 2, faults 0.

### 2026-12-04 02:15 CST: _bleCommProcMsg (0x4bb4ac) all but one call

- ATTS_HANDLE_VALUE_CNF: gatt_rx / stall_end(2) on success, stall_begin(2, 0, 0xff) on overflow,
  gatt_error on other failures (handle 0x12); hash-update start ends the diag session; DM_CONN_CLOSE_IND
  MIC failure self-heal (5-strike streak per bond in the 0x4bb252 slots, then AppDbClearRecordByConnId,
  logs 0x249/0x24c/0x254) and sec_mic_fail, other reasons release the slot; pair complete sec_start;
  pair fail sec_fail(bonded); encrypt logs status (0x2b0), sec_encrypted, link state 4, releases the
  slot; 0x2d sec_mic_fail(1, status); PHY failure link_event; radio reset reset_report. 15 lines versioned.
- Still missing: the new 0x53adf0 call in DM_CONN_CLOSE_IND (cancels a pending discovery timer and
  reports ble_diag_gatt_disc_fail); it belongs to the APP_BleServerDiscCback cluster (added 0x53aa7c),
  so the file does not cite 0x4bb4ac yet and the row stays todo.
- 2.2.6.10 objects SAME.

### 2026-12-04 02:18 CST: discovery watchdog; APP_BleServerDiscCback and _bleCommProcMsg done

- New in app_ble_discovery.c (added 0x53aa7c..0x53acde, 0x53adf0): per-link 30 s discovery watchdog
  (slot table RAM 0x20074274, generation-tagged timer, handlers in ROM table 0x794f44). APP_DISC_START
  arms it (ble_diag_gatt_disc_start); APP_DISC_FAILED reports ble_diag_gatt_disc_fail (retry flag,
  step, elapsed) and cancels; APP_DISC_CFG_CMPL cancels and, on the phone link, ble_diag_link_ready(1);
  a timeout or DM_CONN_CLOSE_IND (0x53adf0, now called from _bleCommProcMsg) reports the failure.
  26 log lines versioned.
- 2.2.6.10 objects SAME.

## Next (rest, biggest first)
- _fileCmdParse, _fileRawDataParse, _otaFsHealthProbe (OTA FS self-repair)
- navigation_data_handler
- DRV_IMUSetSensorParameters / DRV_IMUReadData
- APP_BleServerDiscCback
- _bleCommProcMsg
- _Scanf
- Menu_ui_event_handler
- _bleSlaveProcMsg
- even_ai_async_update_data (timer stop removed)
- npmx_application_configure / initialize_fuel_gauge
- appConnCb_t users still to review for non-stride changes: _bleMasterGetCB (178→408), _masterConnect, AppSlaveProcDmMsg, _connUpdateFinishInd, appConnOpen, appConnReadRemoteFeatTimerStart, appDiscPairCmpl (see app_db cluster).
- **app_db NVM cluster**: AppDbSetCacheByHash (0x47b3cc, C audio_ble_pair_record_clear_b) is "removed" but is really rewritten at 0x47cd0c: it stores +0x86, then calls new body 0x47ba70 only when flag byte 0x2007583a is 0. Goes with _AppDbUpdateNVM (changed), AppDbVerifyMramWrite (1224→1732) and the added span 0x47ba70..0x47bc04. Port as one unit.

See `build/vdiff/2.2.7.14/track.out` for the full list.

## Open notes
- Rodata and descriptor deltas (for example protobuf descriptors) are not tracked by functions.tsv; they need their own pass.
- APP_PbTxEncodeFileSelect (234→244) and PageDataRequest (214→228): checked, only literal/branch encodings grew (ldr → ldr.w); "moved" is right.
- functions.tsv corrections (2026-12-03): ai_mode_page_process is removed (0x55a538 is the new get_scroll_y_by_offset, now in added.tsv); common_data_handler starts 0x58f852; action_file_list starts 0x593008 (dropped from added.tsv); action_page_data is 226 bytes; prvCommand_teleprompt is 0x587a88..0x587e10; prvCommand_legalregulatory is not removed (moved to 0x587e10).
- difft harness: a spec must stub every called function whose old-address suffix is not in addrmap (mkui maps those to data 0x7fff01 and the call locks the CPU at 0xeffffffe), and must not stub memcpy 0x439be4 (use `extra={'calls': {...}}`).

## 02:19 CST
- _Scanf (0x4d5e48 row) reviewed as unchanged: real 2.2.7.14 body is 0x4d5d90..0x4d686a, same 2778 bytes as 0x4d1638; only call displacements/literals differ (callee 0x541bc2->0x547832, identical body). reviewed.tsv row added.
- Tracker: changed-done 252, changed-todo 0; removed-handled 64, removed-noC 10; const-done 327; added spans 73/102 covered, 29 uncovered (4352 bytes).
- Sim v22714n3 (c368d67bd): DFU_SAME, HCI 924, adv 1, display 2, faults 0.
- Not tagged yet: 29 added spans still need C or a listed reason.

## 02:24 CST
- ident.sh (02:19 run): only the expected g2c_nema_vg_path DIFF plus NEW units; checked 2722.
- named.tsv: 11 rows for the vendored npmx functions first linked in 2.2.7.14 (temperature_set, npmx_charger_task_trigger, cold/cool/warm/hot_temperature_set, ntc/die_temp_meas_interval_set, npmx_common_round/fabs/exp_get). Our build links the same vendored code.
- Added spans now 78/102 covered, 24 uncovered (3762 bytes).

## 02:31 CST
- All 102 added spans now accounted for (track2: added covered 102/102). Of the 24 that were left:
  - moved functions functions.tsv missed or mispaired, verified by event stream: draw_letter_cb, tracepoint_write/read_state + tracepoint_pull_backend_init, layout1_refresh_kind3_slots / layout1_set_ble_connected, ble_radio_crc_local, layout3_set_ring_battery, app_ble_comm_state_get, app_ble_connection_tick_get, translate_data_get_dst_text (named.tsv);
  - tails of functions whose tsv size is short (C already ported): SyncModuleSendDataHandler, GX8002_GetVoiceEvent, CommonEventDataPacket, Thread_SendEvtToNotifTask, appConnOpen (named.tsv);
  - _bleSlaveSyncConnectEvt 0x46fab0 (tsv says removed): log line 0x332 -> 0x368, now versioned in display_ble_slave_proc_callbacks.c;
  - 9 literal-pool spans (not code) listed in reviewed.tsv; local track2.py now honours reviewed.tsv for added spans.
- Build/ident/sim for the log-line change: see 02:40.

## 02:40 CST - tag bar met
- Tracker: changed-done 252 (todo 0, noC 0); removed-handled 64, removed-noC 10 (5 teleprompt page-data functions guarded out, 5 unnamed bodies with no C); const-done 327; added 102/102 (9 of them literal pools listed in reviewed.tsv).
- Build b69a4c91f: 2.2.7.14 links; display_ble_slave_proc_callbacks 2.2.6.10 object SAME.
- Sim v22714n4 (b69a4c91f): DFU_SAME, HCI 924, adv 1, display 2, faults 0.
- ident.sh 02:40: only g2c_nema_vg_path DIFF (uncommitted working-copy edit, not part of HEAD) plus 3 NEW units; checked 2722.
- Ported but not exercised by the boot sim (no stimulus there): SSR health-check trace (SVC_SSRProcess), npmx charger error/NTC/temperature recovery and JEITA set-up error paths, ble_diag link/security/GATT stall counters, MIC-failure self-heal (reason 0x3d), GATT discovery watchdog, _bleSlaveProcMsg adv/disconnect diag calls.
- Tagging v2.2.7.14 at this commit.
