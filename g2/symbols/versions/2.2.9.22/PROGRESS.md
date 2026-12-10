# 2.2.9.22 progress

## 03:37 CST
- Diff vs 2.2.8.4 generated; identity strings (version, git describe `master:v2.2.9.22-0-ga2f3e58e5d69`,
  `Aug 18 2026`, 15:30:59 / 15:31:03 / 15:30:45) in g2_fw_version.h.
- Workspace back to `_iar_git`: G2_STOCK_ROOT and the sources.py flag rewrite are 2.2.8.4-only;
  radio_strings hci_evt path array 92 bytes again; get_version buffer 12 bytes again.
- Touch blob: g2/manifests/g2-2.2.9.22.json (official_blob providers for all six payloads,
  touch_application 34688 bytes); assemble_evenota reproduces the stock bundle sha256.
- Build: 2.2.9.22 links (2723/2723). ident: 2.2.6.10, 2.2.7.14 and 2.2.8.4 objects identical
  (2.2.8.4 reference = objects at tag v2.2.8.4; only the uncommitted g2c working-copy DIFF).
- Triage of the 548 changed rows (bdiff + best alignment): 55 relocation-only, 2 relocation with a
  straddling BL, 491 with real residuals (normalised instruction diff: 9 log-line-only, 480 code).
- Tracker: build/vdiff/2.2.9.22/track4.py.

## 2026-12-04 03:50 CST
- Log-line constants: 780 literals in 149 files wrapped as G2_FW_SINCE(2, 2, 9, 22, new, old)
  (an existing 2.2.7.14/2.2.8.4 SINCE is nested as the old value). Rows located through the
  2.2.8.4 -> 2.2.7.14 -> 2.2.6.10 address chain. g2_norflash_wait_idle 500 -> 1000 ticks.
- Tracker (track4 now follows the address chain and nested SINCE): const-done 331/364,
  const-todo 32 (partial/ambiguous), changed-done 58, changed-todo 372 (C exists, cites a
  2.2.6.10 address), changed-noC 118; added 33/233 covered.
- Build 03:47: 2.2.9.22 links; ident2: 2.2.7.14 and 2.2.8.4 identical, 2.2.6.10 identical except
  the g2c working-copy DIFF (3 NEW units are absent from the b1 seed, not diffs).
- vApplicationGetIdleTaskMemory idle stack 1024 -> 4096 words: ported 07:03 (G2_FW_SINCE in idle_task_memory.c and the stack array).
- lv_i18n: C exists (display_context_registry.c, page_locale_lookup_460050.c,
  display_locale_data_20001588.c). 2.2.9.22 has 9 locales (ko between ja and zh-CN, records at
  0x77d69c) and 174 ids (tables stride 0x2b8 at RAM 0x2000169c..). A count-only change would
  over-read the 157-entry tables; a correct port needs regenerated tables, so it is deferred.

## 2026-12-04 04:00 CST
- Hand-ported line constants: display_slave_send.c (display_startup/refresh/close 0x3a6/0x3c4/0x3e2),
  ui_onboarding_news_scroll.c (0x7ff, 0x838), display_driver_dispatch_gate.c (UledCtrlCheck
  0x46/0x4c/0x52), ring task sync/event/exit (458, 379, 367/369), DEV_SendMessage 301.
  5 changed rows reviewed (movw/mov.w line number only, rest maps).
- Build 03:56; ident2 03:58: 2.2.7.14 and 2.2.8.4 identical, 2.2.6.10 identical except g2c DIFF.
- Sim v22922c: DFU_SAME, HCI 924, adv 1, display 2, faults 0.
- Tracker: changed-done 63, changed-todo 367, changed-noC 118, const-done 337/364, const-todo 26,
  removed-handled 22, removed-todo 136, removed-noC 121; added 33/233.
- Post-boot fixtures (emulator fixtures/gpu-first-*.json, firmware-display-ingress.json) are
  pinned to the canonical patched 2.2.9.22 mainapp (sha f0bf809a, 78 tracepoint pins at stock
  addresses). Our image has other addresses and still runs 2.2.8.4-era code for most functions, so
  the fixture comparison is not meaningful yet; it needs symbol-based re-pinning in an overlay root
  under build/ (emulator stays read-only). Not run.

## 2026-12-04 04:06 CST
- movw-only rows (build/ws-app-20261122/v22922/movwbatch.py + movwapply.py): SyncModuleInit
  (ready.c), _MasterInputEventDataCmd_Listener (send_begin3.c), DRV_TouchReadGestureCfg, the four
  sync timeout listeners (send_timeout_end.c, base -9), _MasterDisplayCmd_Listener
  (send_begin_type2.c, 15 lines -9). 8 rows reviewed.
- FIX for the tagged 2.2.7.14/2.2.8.4 builds: send_begin_type2.c had the exit/unknown lines at
  2.2.6.10 values (0x5b3/0x5b6/0x5c0); stock 2.2.7.14 uses 0x5b7/0x5ba/0x5c4 (checked in the
  2.2.7.14 image). Now G2_FW_SINCE(2, 2, 7, 14, ...). ident2 04:04: that object DIFFs vs the
  v2.2.7.14 and v2.2.8.4 references (intended; checked by disassembly: 1463/1466/1476); all
  other objects identical; 2.2.6.10 identical except g2c.
- Sim v22922d: DFU_SAME, HCI 924, adv 1, display 2, faults 0.
- Tracker: changed-done 71, changed-todo 359, changed-noC 118, const-done 337, const-todo 26.

## 2026-12-04 04:17 CST
- Resumed after interruption (tree clean at 1909d8a90). Line constants: _evenEraseAllBondInfo and
  AppDbDeleteAllRecords (erase_all.c, duplicated entry/log literals), _thread_notify_event_handler
  (+11), ring_task_msg_send (+5), BrightnessLevelToLumAndCurrent (+10), _rxSyncEventCallback (+4),
  SyncScheduleManagerInit (-9), conversate_heartbeat_check (report code 19 -> 21),
  svc_universal_setting_get_gesture_apptype (moved to 0x486b3e, line 0x11e). PB_TxEncode* third
  line is length_line+3 (const_derived.tsv).
- Not ported (layout): terminal_ui_stop moved to 0x5fe884 and its state block grew 0x2a0 -> 0x2a4
  (RAM struct size); getRunningAppID and EvenAI_common_data_handler grew (code change, not lines).
- Build 04:13; ident2 04:14: only the intended send_begin_type2.c DIFF on 2.2.7.14/2.2.8.4, g2c on
  2.2.6.10. Sim v22922e: DFU_SAME, HCI 924, adv 1, display 2, faults 0.
- Tracker: changed-done 72, changed-todo 358, changed-noC 118, const-done 347/364, const-todo 16,
  removed-handled 26, removed-todo 132, removed-noC 121; added 35/233.

## 2026-12-04 04:24 CST
- ncls.py (normalised-diff classifier over changed-todo): 29 rows differ only in mov-immediates
  (+ pool tail); 19 ported via movwapply.py (reviewed.tsv: "pool tail not byte-checked"), e.g.
  _fileCaculateCRC, BoxDetect_*, AppDbClearRecordByConnId/HandleResolvedAddr, APP_BleSlave*,
  teleprompt UI, ANCC, IMU accel. FUN_004c3844 skipped (ambiguous literal); 9 pool-only rows
  (pt_box_ota_*, exit_mic_recording_mode, ...) left for a byte check.
- AUDIT of the 03:49 constbatch fallback: two comments had been rewritten (pb_service_onboarding.c,
  teleprompt_file_list.c) - restored. Five non-line constants were RAM-layout sizes/offsets
  (conversate app_close zero 6->16, conversate data reset 0xaa8->0xe28, note list 2728->3624,
  evenhub container offsets 0x369c/0x36a0 -> 0x36dc/0x36e0): reverted, since applying them without
  the 2.2.9.22 struct layouts could overrun 2.2.6.10-sized objects. Listed as layout work.
  Also layout: teleprompt file list 0xf52 -> 0xf54, terminal UI state 0x2a0 -> 0x2a4, idle stack.
- APP_PbTxEncodeOnboardingEvent null-check line 0x102. const_derived: ui_display_thread_startup
  lwrb line 1094 -> 1149.
- Build 04:18; ident2 04:20 (only the intended send_begin_type2.c DIFF; g2c). Sim v22922f:
  DFU_SAME, HCI 924, adv 1, display 2, faults 0.
- Tracker: changed-done 91, changed-todo 339, changed-noC 118, const-done 341, const-todo 22,
  removed-handled 29, removed-todo 129, removed-noC 121; added 37/233.

## 2026-12-04 04:30 CST
- First real code changes for 2.2.9.22:
  - RING_CmdTouchUpdata (0x47829a): ring touch type 9 -> event 17 (display_ring_send_packet_children.c).
  - even_ai_add_answer (0x4f9730): the answer label is set to "" right after creation; log line 0x68e.
  - mspi_timing_check (0x474f80): the RDID test uses the new chip classifier 0x474cae
    (g2_norflash_chip_type_474cae: MX25U 0xc22539 / 0x2539xx -> 0, 0xc86019 / 0x6019xx -> 1, else 2)
    instead of id == 0x2539c2; log lines 0x201/0x208/0x20e (drv_mx25u25643g.c).
- 8 rows relocation-only with RAM pool words that move by a block delta (not in addrmap):
  pt_box_ota_*, exit_mic_recording_mode, crash_record_recover_to_file, disable_lsdw2_voltage,
  DEV_BoxRevcMsgProcess, FUN_005160c2.
- Layout (not ported): page_manager_slide_event struct offsets +4; conversate_ui_list_view_refresh
  calls a new 3388-byte body 0x5c71b0.
- Build 04:25; ident2 04:26 (2.2.6.10/2.2.7.14/2.2.8.4 unchanged apart from the intended
  send_begin_type2.c fix and g2c). Sim v22922g: DFU_SAME, HCI 924, adv 1, display 2, faults 0.
- Tracker: {'changed-todo': 328, 'changed-noC': 118, 'removed-todo': 129, 'const-todo': 22, 'removed-noC': 121, 'changed-done': 102, 'const-done': 341, 'removed-handled': 29, 'const-noC': 1}
added covered 37 of 233 uncovered 196 bytes 108614

## 2026-12-04 04:34 CST
- Page-manager entry layout ported (13 rows): entry 40 -> 44 bytes, config copy 28 -> 32, state
  byte @28 -> @32, next/prev @32/@36 -> @36/@40, all as G2_FW_SINCE in audio/audio-* (register,
  slide/close/ready/finish anim callbacks, queue, activate, release, unique, find, is_active,
  ready, remove). The register copy now reads 32 config bytes; our callers' config rows are still
  the 28-byte 2.2.6.10 layout (the extra word is unused by ported code).
- Build 04:31; ident2: unchanged (only the intended send_begin_type2.c fix + g2c).
  Sim v22922h: DFU_SAME, HCI 924, adv 1, display 2, faults 0.
- Tracker: {'changed-todo': 315, 'changed-noC': 118, 'removed-todo': 129, 'const-todo': 22, 'removed-noC': 121, 'changed-done': 115, 'const-done': 341, 'removed-handled': 29, 'const-noC': 1} added covered 38 of 233 uncovered 195 bytes 107794 

## 2026-12-04 04:41 CST
- DRV_TouchReadReport (0x57366e) now returns a status in 2.2.9.22 (-1 NULL, read error passed
  through, 0 ok); #if block in drv_cy8c4046fni.c + prototype in g2_touch_cy8c4046.h. Mid-file
  #if blocks keep older objects identical (no debug line info in the objects).
- Log lines: APP_BleSlaveSetKeepConnectFlag 0x638, onboarding_stock_scroll_create_container 0x105.
- Needs new bodies first (not ported): hciCmdTimeout (wait helper 0x4cbc3a, 200 ms),
  onboarding_saved_color_state_reset (0x485ff6), _RPC_SystemOtaStatusSync (0x47dcb4),
  conversate_ui_list_view_refresh (0x5c71b0).
- Build 04:36; ident2 unchanged (intended send_begin_type2.c + g2c). Sim v22922i: DFU_SAME,
  HCI 924, adv 1, display 2, faults 0.
- Tracker: changed-done 118, changed-todo 312, changed-noC 118, const-done 341, const-todo 22,
  removed-handled 29, removed-todo 129, removed-noC 121; added 38/233.

## 2026-12-04 04:45 CST
- cli_register_ui_commands: dashboard_layout CLI command dropped (string gone). AppDbSetCacheByHash
  (0x48326c): persists unconditionally.
- Found, not yet ported (layout/new data): teleprompt FSM config lost a 4-byte field (config
  0x2c -> 0x28; ctrl jump fields 0x3d/0x40 -> 0x39/0x3c; struct duplicated in 5 files);
  cordio app-slave CB +5 (appSlaveLegAdvRestart 117 -> 122, appSlaveConnOpen 124 -> 128);
  conversate UI event-name table 21 -> 27 (RAM table data); BoxDetect_SetForceOutBox and
  hciCmdTimeout call new bodies.
- Build 04:41; ident2 unchanged (intended send_begin_type2.c + g2c). Sim v22922j: DFU_SAME,
  HCI 924, adv 1, display 2, faults 0.
- Tracker: {'changed-todo': 310, 'changed-noC': 118, 'removed-todo': 126, 'const-todo': 22, 'removed-noC': 121, 'changed-done': 120, 'const-done': 341, 'removed-handled': 32, 'const-noC': 1} added covered 38 of 233 uncovered 195 bytes 107794 

## 2026-12-04 04:58 CST - audit of the 2.2.7.14 / 2.2.8.4 builds (log lines, file paths)
- Method (build/ws-app-20261122/audit-lines/audit3.py): for every function in our linked
  2.2.7.14 / 2.2.8.4 ELF that maps to a stock function (address suffix, functions.tsv name, or a
  Stock/Native 0x... comment), compare mov-immediates 16..4095 with the stock function; flag a value
  only if ours still has the 2.2.6.10 stock value and stock V has a new one (both checked against
  the stock 2.2.6.10 function too). File paths: every "\...\x.c" string in our ELF vs stock strings.
- Found 11 more stale sites beyond send_begin_type2.c (all 2.2.7.14 changes carried into 2.2.8.4),
  fixed with G2_FW_SINCE(2, 2, 7, 14, ...) after verify2.py per site against both stock functions:
  _SyncScheduleManagerThreadHandler (31 lines, +4, sync_schedule_manager.c), AUD_MessageProcesser
  269->271, AUD_PeerSyncMsg 539/546->554/561, TouchSetAppMeta 0x207/0x20d/0x20f -> +0x10,
  load_touch_firmware_from_package 0x342->0x352, uled type0 frame_lower 0x217->0x219,
  teleprompt_controller_post 0x87/0x89/0x8e -> +1, DRV_IMUReadWhoAmI 0x6a8->0x6c6,
  DRV_MAGReadWhoAmI 0x6b7->0x6d5, _exportFileParse 0x72c/0x72f/0x740 -> +0x7f,
  audio_uart_alloc_retry 0x1e->0x1f.
- One file path: the 2.2.8.4 box_shadow assert path was a raw _iar_git literal in
  g2c_nema_vg_path.c; now G2_STOCK_ROOT (only that line committed; the file's other working-tree
  changes are not mine and stay unstaged).
- Rejected flags (checked in stock): sync_send_to_both_ext 206 (trace array is in rodata, 206/213
  correct), ancc get_notification_attribute, wear child 0x47432c, ble master child (struct stride).
- Audit after the fix: 0 log-line/path mismatches left beyond those 4 known false positives.
- Build 04:56, ident2: 2.2.7.14/2.2.8.4 DIFF only in the 9 fixed objects; 2.2.6.10 unchanged
  (g2c DIFF is the uncommitted working-tree change). Sim v22922k: DFU_SAME, HCI 924, adv 1,
  display 2, faults 0.

## 2026-12-04 05:11 CST - teleprompt struct
- 2.2.9.22 drops use_audio from the teleprompt document config (0x2c -> 0x28 bytes): display_lines
  +0x20, scroll_mode +0x24 in the config; FSM control block 0x44 -> 0x40 (ai_sync 0x2c, jump
  0x39/0x3c, page_covered 0x38). Checked in stock: app_start 0x5a5b0a (memcpy 0x28, ldr [r5,#36],
  ldrb [r5,#40]), jump_set/clear 0x5a5954/0x5a5962 (+0x39/+0x3c), page_data 0x5a624a,
  visible_lines 0x56d2a0, ai_sync 0x5a6344 (+0x2c), timer auto_reflash 0x5a25ae and
  ui_main_input 0x56deb6 (+0x28), heartbeat/event handlers 0x5a194e/0x5a1c28 (+0x38), memset 0x40
  at 0x5a1f92. Gated in all seven struct copies (teleprompt_fsm.c, teleprompt.c,
  teleprompt_timer_mgr.c, teleprompt_line_view.c, teleprompt_fsm_actions.c, teleprompt_ui.c,
  teleprompt_ui_internal.h).
- nanopb: config descriptor (2.2.9.22 ROM 0x76a70c / desc 0x7a5338) 11 -> 10 fields; APP_START
  control descriptor (0x7ad508 / 0x7a5350) config size 0x28 plus a new u8 tag 3 at +0x2c (not
  read by the FSM; field3 in g2_teleprompt_app_start_t).
- teleprompt_action_app_start: config log without use_audio (header 0x0e800000, 10 args); at the
  end AI mode (mode 0) acquires audio, other modes call AUDM_appRelease; all its log lines +2.
- teleprompt_timer_mgr_process_auto_reflash countdown-end line 0x146.
- Not yet: the file list grew 0xf52 -> 0xf54 (two new bytes read at +0xf52/+0xf53 by
  teleprompt_action_file_list 0x5a612c and teleprompt_ui_action_file_list_update 0x56e808);
  prvCommand_teleprompt (CLI start payload with the old layout) is gone in 2.2.9.22 - still built.
- audit922.py (audit-lines/) runs the same log-line audit against stock 2.2.9.22: 136 functions
  still carry a 2.2.6.10 value that 2.2.9.22 changed (to-do list, overlaps the tracker).
- Build 05:08, ident2 unchanged (only the audit objects + g2c). Sim v22922l: DFU_SAME, HCI 924,
  adv 1, display 2, faults 0.

## 05:22 teleprompt protocol (2.2.9.22)
- File list 0xf52 -> 0xf54 (menu config: has @0xf52, mode @0xf53); new file_list action body (0x5a612c) applies mode<3 when not running.
- ScrollSync 3 -> 2 u32 (mode dropped): Tx encoder (log 0xec->0x11f), UI sync_send (memset 8, log 0x30f->0x3fa), pb field_info/desc counts.
- New command 0xa9 -> controller event 10 (mode_switch_rsp, len 1), action teleprompt_action_mode_switch_rsp_5a66cc posts UI 18/19; EVENT_COUNT 10 -> 11.
- pb descriptors: field_info_6d7ee8 [34], 78c4dc, submsg 78eacc/7390a4[16], new u8/empty msgdescs, main count 17.
- Log lines: data_recv 0xd0/0xe0, controller post 0x8a/0x8c/0x91, mode handler 0x63/0x67/0x6e/0x75, scroll_sync action 0x1a0/0x1a4.
- Each site checked against 922 disasm; ident 2.2.6.10/2.2.7.14/2.2.8.4 unchanged (only audit objects + g2c foreign); sim v22922m DFU_SAME, HCI 924, adv 1, display 2, faults 0.
- Next: UI FSM grows 17 -> 20 events (MODE_APPLIED/MODE_FAILED/END_SESSION) with ~240 new lines in teleprompt_ui.c; then new function bodies largest first.

## 05:30 compact-WARN rate limiter + app_disc.c (2.2.9.22)
- New body 0x43d760 compress_log_rate_allow_43d760 (compress_log_flags.c): not in ISR, critical
  section, max 2 compact records per 30 s sliding window, saturating drop counter (RAM 0x20075f74).
  127 call sites in 2.2.9.22, all cordio WARN trace macros (level-1 arm only).
- app_disc.c (AppDiscSetHdlList/Complete/FindService/Configure): APP_TRACE_WARN level-1 arm emits
  compress_log_output(0x04400000, msg, msg, ...) when flags&1|4 and the limiter allows; log lines
  0x3f1/0x408/0x43c/0x452/0x47d. Each checked against 922 0x549adc..0x54a2f4 ndiff.
- The other ~30 cordio files with the same macro (dm adv/conn, smp, atts csf, app slave/server...)
  still need the same per-file macro + line update; the rest of app_disc (ProcAttMsg, cfgStart,
  start, restart, print*) also gains a connId-valid helper 0x5492ca and a 0x79 check.
- Build 05:27; ident2 unchanged (audit objects + g2c). Sim v22922n: DFU_SAME, HCI 924, adv 1,
  display 2, faults 0.

## 05:34 app_disc start/cfgStart/restart (2.2.9.22)
- appDiscStart (0x7c->0x7d), appDiscCfgStart (0x5d->0x5e), appDiscRestartDiscovery (0xc3->0xc4):
  level-1 arm adds rate-limited compact record (0x04400000 / 0x04800000 for cfgStart's 2 args).
  Checked against ndiff 0x5371ec..0x5376da vs 0x548508..0x548a82.
- Fix to the 05:30 app_disc.c macro: compact header follows the arg count (AppDiscComplete has
  2 args -> 0x04800000, stock 0x549cfe).
- Still to do in app_disc: AppDiscProcAttMsg (0x549350) gains DmConnRole + new hook 0x4c8404
  (disc-fail report, 7 args), "[DISC] fail norm/raw" logs (0x30d, 0x35b) and a reworked
  config-complete branch; print char/desc info; PairCmpl/Init/Register/ReadDatabaseHash.
- Build 05:31; ident2 unchanged. Sim v22922o: DFU_SAME, HCI 924, adv 1, display 2, faults 0.

## 05:41 app_disc print/ReadDatabaseHash (2.2.9.22)
- appDiscPrintCharInfo/appDiscPrintDescInfo: every log line +1 (11 sites, PL() macro), nothing
  else changed (ndiff 0x53790e..0x537f22 vs 0x548cb6..0x5492ca).
- AppDiscReadDatabaseHash: line 0x46a -> 0x4f3 and the level-1 compact WARN (0x54a3e2); tail
  unchanged. PairCmpl/Init/Register: no change beyond codegen.
- Note: 2.2.9.22 carries both _iar and _iar_git path literals for app_disc.c / smp_db.c; the
  922 path audit (G2_STOCK_ROOT per site) is still open.
- Build 05:37; ident2 unchanged. Sim v22922p: DFU_SAME, HCI 924, adv 1, display 2, faults 0.
- Next: compact-WARN sites outside app_disc (88 functions, 127 calls; list in
  build/ws-app-20261122/v22922/tp/warn_sites.tsv, per-function check with v22922/fdn.py).

## 05:47 compact WARN: SMP db + ATT/ATTS CSF (2.2.9.22)
- New include/g2_trace_compact.h: G2_TRACE_COMPACT_L1(fmt, args...) = level-1 arm compact record
  (header 0x04000000 | nargs << 22, rate limiter 0x43d760); no-op before 2.2.9.22.
- Applied, each function checked with v22922/fdn.py (only COMPACT inserts, no line changes):
  smp_db (smpDbAddDevice, smpDbGetRecord x2, SmpDbGetPairingDisabledTime, Set/GetFailureCount,
  SmpDbMaxAttemptReached, SmpDbPairingFailed), SmpScGetCancelMsgWithReattempt, attCcbByConnId,
  attsCcbByConnId x2, attsCsfIsClientChangeAware, attsCsfSetHashUpdateStatus x2,
  attsCsfActClientState x4, AttsCsfSetClientChangeAwareState (reachable arm), AttsCsfConnOpen,
  AttsCsfWriteFeatures x2, AttsCsfGetFeatures, AttsCsfGetClientChangeAwareState.
  Object check: rate-limiter calls and headers per file match the stock arg counts.
- Build 05:44; ident2 unchanged. Sim v22922q: DFU_SAME, HCI 924, adv 1, display 2, faults 0.

## 05:52 compact WARN in the generated Cordio units (2.2.9.22)
- Stock check: 127 WsfTrace call sites and 127 limiter calls, every WsfTrace site has a limiter
  call just before it in the same function, so the change is in the trace macro itself.
- g2/config-recovered/cordio/g2-config/wsf_trace_g2.h: G2_WSF_TRACE level-1 arm adds
  G2_WSF_TRACE_COMPACT (header 0x04000000 | nargs << 22). Gated on the -D G2_FW_VERSION
  (g2_fw_version.h is not force-included in those units).
- Our 922 image now has 64 limiter calls in 54 functions; every one of them is a stock 922
  limiter caller (list in build/ws-app-20261122/v22922/tp/ours_rate.txt), headers spot-checked
  (dmConnCcbAlloc, smpSmExecute, AttcDiscServiceCmpl) against fdn.py.
- Still missing (hand-written files): dmAdv*, AppSlave*/appSlaveAdvMode, AppCheckBonded,
  AppAddDevToResList, appConnReadRemoteFeatTimerStart, AppUiDisplay*, appMaster*/appConnOpen,
  l2c* (7), attc send/data/conn/msg/ccb, hciEvt* (4), APP_BleHwErrorReset, smpDbGetRecord path
  is done; ProcAttMsg pending its hook.
- Build 05:49; ident2 unchanged. Sim v22922r: DFU_SAME, HCI 924, adv 1, display 2, faults 0.

## 05:57 compact-WARN: l2c + attc handwritten sites
- g2_trace_compact.h now declares audio_log_flags() itself.
- l2c: log_default (cid 0x04400000 / data 0x04000000), rx signaling (0x04400000), hci acl (0x04800000),
  slave timeout (0x04000000), signaling role handlers (0x04c00000).
- attc: SendMtuReq 0x13c (0), DataCback 0x20c (1), MsgCback 0x28b (2), CcbByConnId 0x2f0 (2) / 0x2f9 (1).
- Each site checked with fdn.py (COMPACT only, no line changes) and object header immediates verified.
  Limiter callers in link: 75. ident 19 DIFF + g2c; sim DFU_SAME / HCI 924 / adv 1 / display 2 / faults 0.
- Gap noted: attcConnCback "attcReqClear" trace has no handwritten counterpart in our tree (pre-existing).

## 06:01 compact-WARN: app_main / app_ui invalid-connId sites
- AppCheckBonded (0xb5), AppAddDevToResList (400), appConnReadRemoteFeatTimerStart (0x22c),
  AppUiDisplayPasskey/ConfirmValue (shared helper): one-arg compact (0x04400000) in the level-1 arm.
- fdn: COMPACT only, no line changes. Limiter callers 79. ident 19 DIFF; sim DFU_SAME/924/adv 1/display 2/faults 0.
- Deferred (real body rewrites, not just compact): AppSlaveProcDmMsg (DLE rework, appSlaveCb +4 shift
  0x78->0x7c), appSlaveAdvMode (same appSlaveCb shift), APP_BleHwErrorReset, smpLogByteArray,
  appConnOpen/AppMasterSecurityReq/FUN_004b5bc4 (line shifts + compact).

## 06:05 compact-WARN: app_master / pairing-complete sites
- appMasterScanStop (0x112, 1 arg), appMasterSecPairCmpl NVM rollback (0x1f5, 0 args),
  appSecPairCmpl NVM rollback (line 0x421 -> 0x48c, 0 args), AppMasterSecurityReq (0x3ad -> 0x3be, 1 arg),
  appConnOpen line 0x386 -> 0x397 (its invalid-connId branch is unreachable and is folded away, as before).
- fdn checked per site; object immediates verified. Limiter callers 83. ident 19 DIFF; sim DFU_SAME/924/adv 1/display 2/faults 0.

## 06:14 compact-WARN: dmConnSmExecute, dmAdvConnected/ConnectFailed, appSlaveAdvMode
- dmConnSmExecute: all five traces (0x8d trace2, 0x98 trace3, 0x9a/0x9b/0xa0 trace1) get the compact in the
  level-1 arm (stock 0x54ed96/0x54ef1c/0x54f09e/0x54f1fa/0x54f34c; functions.tsv mislabels them smprStateStr).
- dmAdvConnected (0x1ef) / dmAdvConnectFailed (0x203): 1-arg compact (stock 0x4ce916 / 0x4cea6c).
- appSlaveAdvMode (322): 0-arg compact. Its appSlaveCb offsets are NOT yet shifted (see below).
- Limiter callers 88 (stock 127). ident 19 DIFF; sim DFU_SAME/924/adv 1/display 2/faults 0.
- Tools: tp/ourcompact.py (our link) and tp/stockcompact.py (stock) list compact sites by message.
- FOUND, deferred: appSlaveCb grows 0x80 -> 0x84 in 2.2.9.22. New u16 +0x76 and u8 +0x78/+0x79,
  old +0x75 -> +0x7a, advStopCback/advRestartCback +0x78/+0x7c -> +0x7c/+0x80 (AppSlaveInit 0x4c573c,
  appSlaveAdvModeInit 0x4c4808, appSlaveLegAdvRestart 0x4c4066, appSecFindLtk 0x4c5534, AppSlaveIsAdvertising
  0x4c62dc). The struct comes from the vendored appSlaveCb_t in generated app_slave.c, so this needs a
  generator-side 2.2.9.22 patch plus the DLE-deferral logic in AppSlaveProcDmMsg/appSecFindLtk. Do it together.
- Remaining compact gaps are in rewritten bodies (AppSlaveProcDmMsg x3, smpLogByteArray x3,
  APP_BleHwErrorReset, dmConnUpdExecute "Invalid action set ID", attcConnCback) or generated HCI units whose
  traces are absent in every version (hciEvtProcessLeConnIQReport x2, ConlessIQReport, hciEvtProcessMsg).

## 06:22 appSlaveCb_t 0x80 -> 0x84 (layout only)
- sources.json: generated app_main.h gains, under G2_FW_VERSION >= 2020922, g2ResolveConnId (u16 +0x76),
  g2Rsv78 (+0x78), g2FindLtkConnId (+0x79) before advDirected; advDirected +0x7a, advStopCback/advRestartCback
  +0x7c/+0x80. Link: appSlaveCb size 0x84.
- Handwritten users gated with G2_FW_SINCE: subsystem children (cb clear +0x7c/+0x80, init clear 0x84 bytes, plus
  zeroing of +0x76..+0x79 as in AppSlaveInit 0x4c57b6), app_slave_variants restart cb +0x80, app_slave_adv_callbacks
  advStopCback +0x7c, app_slave_product adv-stop cb +0x7c, g2c_untested_leaves appSlaveLegAdvRestart advDirected 122.
- Each checked in the link disassembly (#124/#128/#122/#118, memset loop 3x44=0x84) against stock 0x4c4808,
  0x4c40b4, 0x4c4066, 0x4c573c. ident 19 DIFF; sim DFU_SAME/924/adv 1/display 2/faults 0.
- Still to port: the logic that uses the new fields (appSecFindLtk 0x4c5534, the reset at 0x4c62dc,
  AppSlaveProcDmMsg DLE deferral).

## 06:29 slave address-resolution token (uses the new appSlaveCb fields)
- appSlaveCb +0x78 renamed g2ResolveSeq. appSlaveResolveAddr (0x4c4b3c): seq = seq==0xff ? 1 : seq+1, token
  (+0x76) = connId | seq<<8, passed to DmPrivResolveAddr instead of the connId (slave_open_fallback.c).
- AppSlaveProcDmMsg (0x4c5834): for DM_PRIV_RESOLVED_ADDR_IND the conn cb comes from the token's low byte.
- appSlaveResolvedAddrInd (0x4c4ea6): not-in-progress line 0x2c5; token mismatch -> WARN 0x2d5 + compact 0x08800000,
  drop; NULL cb -> ERR 0x2df + compact 0x04400000, clear state; pending LTK replied only for its own connId
  (+0x79); the IRK search skips records without an IRK and re-resolves under the same token; on finish the token is
  cleared and a pending LTK for this connection gets WARN 0x383 + compact and a negative reply.
- appSecFindLtk (0x4c5534, slave_finish_children_c.c): line 1163 -> 1270; defers only for the resolving connId and
  records +0x79; a found record cancels the resolution only if it is this connection's.
- appSlaveProcConnClose (0x4c4d94, generated app_slave.c via sources.json): cancels resolution / pending LTK only
  when they belong to the closing connection.
- Checked in the link disassembly (seq csinc, strh +0x76, lines 709/725/735/899, compact headers, cmp #55 cb path).
  ident 19 DIFF; sim DFU_SAME/924/adv 1/display 2/faults 0. The sim does not exercise private-address resolution.

## 06:40 translate.c log lines (2.2.9.22)
- Resumed after interruption (tree clean at 721b432f2). Audit (1) and teleprompt struct (2) already done above.
- translate.c: 21 log lines under G2_FW_SINCE(2, 2, 9, 22) (mutex init 0x4c/0x4f, lock 0x5e/101, unlock 0x73,
  request 0x84/0x88, heartbeat 0xa6, recv 0xb5/0xb8/0xc3/0xc7/202/0xcf, page 0xf1, common 0x11c/0x122/0x129,
  ui 0x140/0x157/0x15e). Checked: the line immediates in our 922 link (0x4cc0e8..) are exactly the stock set
  in 0x606758..0x607158 (76 79 94 101 115 132 136 166 181 184 195 199 202 207 241 284 290 297 320 343 350).
- The translate.c added span stays open on purpose (span address not cited): the rest of the file belongs with
  the translate FSM/UI rewrite (language switch feature), see the next entry.
- Build 06:36; ident2 unchanged (19 audit DIFFs + g2c). Sim v22922z: DFU_SAME, HCI 924, adv 1, display 2, faults 0.

## 06:55 translate language switch: pb descriptors + FSM (2.2.9.22)
- What changed in stock: the translate app gains a language-switch feature. translate.c, translate_fsm.c and
  translate_ui.c were rebuilt (added spans 0x606758 translate.c, 0x6073F4 / 0x60797C UI, 0x6084A8 UI tail +
  FSM 0x608d18..0x6093c8); the old functions are the "removed" rows of g2-translate*.
- pb (pb_descriptors_data.c, whole tree compared word for word against stock ROM 0x7a5f50 with
  v22922/pbdump.py: PB_SAME): top message 10 fields (new oneof tag 9 lang switch request bytes(8), tag 10
  response u8); ctrl 0x14 -> 0x398 (language list count @0x12, 20 x 0x2c items @0x14 {key bytes(8), label
  bytes(32)}, source/target key bytes(8) @0x384/@0x38e). Tags 2/@0xc/@0x10 keep their offsets, so the old
  FSM still reads the same fields.
- FSM (translate_fsm.c): 8 events (table ROM 0x78f208), context 0x10 -> 0x2c (src +1, dst +0xa, "src>dst"
  label +0x13 via snprintf(18) 0x608d18, use_audio +0x28), bounded key copy 0x608d48, app_open per 0x608f0a
  (unsupported status 3, passed to UI stop), close per 0x6091ca (errCode log 250, passed to UI stop),
  lang_switch_rsp 0x60931c (UI event 10 applied / 11 failed), all log lines (107/111/118/125, 143/157/174/
  181/193, 250, 270, 290, 305/310). Checked in the link disassembly (offsets 900/902/910/912, #44 clears,
  str [r4,#40], 10+cinc, table 0x20, names 0x24).
- translate.c: ctrl size 0x398 to the FSM, command 0xa5 -> event 7 (len 1); session extern 0x2c (exit clear).
- Data: g2_translate_session 0x2c; the UI label alias now points at +0x13 (what the 2.2.9.22 UI shows,
  0x608644); event names 9 (LANG_SWITCH_RSP at 7; order from the enum use, the .data image is compressed).
- NOT yet ported (open): translate_ui_lang_list_load 0x607ac6 (menu items from the ctrl list, needs the menu
  config at RAM 0x20004944) and the rest of the translate UI rewrite (0x6073F4, 0x60797C, 0x6084a8..0x608d18:
  menu, lang applied/failed, mode change), translate.c common handler status 1 and new CommResp 0x5e6736,
  page handler popup checks (0x468c8a/0x468c92), exit path calls (0x463388(5), 0x607c2c).
- Tracker caveat: spans can be "covered" by a coincidental 2.2.6.10 address in a guarded file. Found two
  (0x59e8b0 navigation end-session, hit by 0x59ec28/0x59e9e2; 0x4649d0 menu boundary wrap, hit by 0x464bb2
  in ~20 files); track4.py now lists them as FALSEHIT. Every covered span needs a by-name check before the tag.
- ident2: unchanged (only the 19 audit DIFFs + g2c). Sim v22922aa: DFU_SAME, HCI 924, adv 1, display 2, faults 0.
- Tracker: changed-done 124/548, const-done 343/364, removed-handled 58/279, added 69/233 (FALSEHIT-corrected).

## 06:57 translate command response status (2.2.9.22)
- Translate_common_data_handler: error responses carry status 1 instead of 7 (TRANSLATE_RESP_ERROR). The new
  APP_PbTranslateTxEncodeCommResp body (0x5e6736) is the same code at a new address (checked by ndiff), so only
  the caller changed. ModeSwitch (removed) / LangSwitchReq (0x5e6868, new) go with the translate UI port.
- Page handler not ported: it needs the menu overlay state from menu_page.c (getter 0x468c8a, dismiss
  0x468c92, RAM 0x20077390), part of the new in-app menu (also behind the translate lang list).
- Build 06:54; ident2 unchanged. Sim v22922ab: DFU_SAME, HCI 924, adv 1, display 2, faults 0.
- Looked at next: health_data_manager (added 0x5139B0, 3336 B) is a layout change too: the health store
  (RAM 0x200f453c in 2.2.9.22) gains a status byte at +0x5cd and a 40-byte time snapshot at +0x5d0
  (0x44b82e/0x44b768), plus health_data_clear_highlight (0x5139b0) and lock-failure paths; every log line
  moves (+45). Needs the store struct extended under the gate and the health pages checked.

## 06:57 status / next
- Tracker: changed-done 124/548, const-done 343/364, removed-handled 58/279, added 69/233 (FALSEHIT-corrected).
- Next, largest first: translate UI (0x6073F4 / 0x60797C / 0x6084a8..0x608d18; needs the menu_page.c overlay
  state 0x468c8a/0x468c92 and the menu config at RAM 0x20004944, plus the translate.c page/exit paths and
  LangSwitchReq 0x5e6868); evenhub_menu.c (0x4F2B78); conversate UI switch (0x5C71B0, event names 21 -> 27);
  health highlight snapshot (0x5139B0 + health pages + PB_RxHealthMultHighlight/APP_PbTxEncodeHealthMultHighlight);
  evenhub_data_parser (0x4EC2E0).
- 07:03 idle stack 0x400 -> 0x1000 words (stock 0x4955d4 mov.w r0,#4096; ours emits the same stores, size store
  scheduled before the stack store). Builds rc=0, ident2 20 DIFF (baseline), sim ac DFU_SAME/HCI 924/adv 1/display 2/faults 0.
- 07:12 CLI removal: stock shell_task 0x558a80 nops the cli_register_app_commands / cli_register_terminal_command
  calls (0x558ab8..0x558abf), dropping the teleprompt/translate/conversate/legalregulatory and terminal CLI
  commands. Ported as an `#if !922` around the two calls in uart_shell_task.c; the handlers and senders are
  garbage-collected from the 922 link. Two literals from cli_commands_data.c ("legalregulatory", "legalregulatory
  xxx:") still land in merged .rodata.str; harmless, gate the command records there if exact string parity is wanted.
  track4.py now also matches removed rows against the 2.2.6.10-suffixed symbol name (11 CLI rows, all checked by
  name: removed-handled 59 -> 70). Builds rc=0, ident2 20 DIFF (baseline), sim ad DFU_SAME/HCI 924/adv 1/display 2/faults 0.
- 07:15 AT^BTDBG removed in 2.2.9.22 (log registrar 0x5990a4 registers only logcat/logf/AT^LOGTYPE; strings
  "BTDBG:", "AppDbConnFlagsNvmSkipSet", "task_deepsleep_disable_set" gone). Gated to 2.2.7.14..2.2.8.4: the command
  record, handler, registration, task_deepsleep_disable_set/get + flag, AppDbConnFlagsNvmSkipSet + flag, and the
  skip test in AppDbSetCacheByHash. am_freertos_sleep returns to the 2.2.6.10 shape (stock 0x4716de: feed, vote,
  sleep(vote?0:1)). Builds rc=0, ident2 20 DIFF (baseline), sim ae DFU_SAME/HCI 924/adv 1/display 2/faults 0.
- 07:21 TRACKER CORRECTION. Added-span coverage counted any hex address in a guarded file; a by-name audit
  (v22922/tp/covaudit.txt) showed nearly all of those hits were 2.2.6.10/2.2.7.14 addresses that happen to fall
  inside new 2.2.9.22 bodies. track4.py now counts an added span only when the citing line names 2.2.9.22.
  Reviewed spans with genuine ports got their comments tagged (0x4C504C slave token, 0x548CB6 app_disc lines).
  Result: added covered 10 / 233 (uncovered 223 spans, 158,538 bytes), not 69. The whole-module teleprompt.c
  span 0x5A161C (2760 B) is not counted: only its 0xa9 dispatch case cites 2.2.9.22; needs a full check.
  removed-handled 75 / 279.
- 07:25 changed-done audit: two rows were counted through coincidental old addresses (0x4BB3AC, 0x4BBF44;
  FALSEDONE in track4.py). Cited 2.2.9.22 addresses for three rows whose C was already right (am_freertos_sleep
  0x4716de, teleprompt_fsm_jump_clear 0x5a5962 via the struct, appSlaveLegAdvRestart 0x4c4066 via +0x7a).
  Row 0x47F518 "FUN_004795d0" is a misalignment: stock 2.2.9.22 code there is a new _dbNextTimestamp (app_db
  timestamp counter, part of the new app_db span 0x47A2E2), not AppDbConnFlagsNvmSkipSet; still todo.
- Terminal pb handler (terminal_command_5e9f74.c) analysed: 2.2.9.22 adds a session-switch byte flag at ui +0x29c
  (sync_tick moves to +0x2a0, state 0x2a4), a clear helper 0x5ff802 (flag=0, tick=0) called next to 0x5ff7f0 at
  6 sites, session_id_changed sets the flag when session != 0, agent_content tests it, and every log line in
  terminal_pb_msg_handler.c moves (+9..+12). Not ported yet.
- 07:26 terminal session-switch port plan (not started in C; all sites checked against stock):
  * RAM block 0x2a0 -> 0x2a4 (terminal_ui_stop 0x5fe884 memsets 0x2a4): terminal_ui_state_cluster_2006e0d0.c array +
    `.set` names (new byte flag +0x29c, audio_terminal_session_switch_tick -> +0x2a0), terminal_ui_a67.h struct
    (sync_tick +0x2a0, size 0x2a4), terminal_ui_stop_5e720c.c memset size.
  * New helper 0x5ff802 (after semantic_terminal_reset_output_tracking 0x5ff7f0): flag = 0, tick = 0.
  * terminal_action_mode_sync 0x5ffed0: bl 0x5ff802 added after each of its two 0x5ff7f0 calls (0x6000de, 0x600210).
  * terminal_action_session_status 0x6006f8: "session sync end" path calls 0x5ff7f0 + 0x5ff802 instead of tick = 0;
    log text becomes "session history sync end, reset content trigger and unblock input: session=%lu" (+ short form).
  * terminal_action_new_session_result 0x601568: 0x5ff7f0 + 0x5ff802 at 0x60157c (row is counted const-done on its
    line constant 778->790, but the body also changed: the td_* calls 0x59da18/0x59d4bc are gone; recheck in full).
  * terminal_action_session_id_changed 0x601618: line 807; session == 0 -> bl 0x5ff802; after apply, session != 0 ->
    flag = 1.
  * terminal_action_agent_content 0x600a24: reads the flag (0x600bae) before the +0x20c == 3 test; lines +9/+10.
  * terminal_ui_session_switch_sync_pending 0x5fe96c: tick at +0x2a0 (falls out of the struct change).
  Lesson: changed-const rows are judged on constants only; new_session_result shows a const row can hide call changes.
- 07:33 terminal session switch ported (plan above, every site checked against stock): UI block 0x2a4 with the flag
  at +0x29c and the tick at +0x2a0 (cluster, a67 header, terminal_ui_stop memset 0x5fe8a2); new
  audio_terminal_reset_session_switch (0x5ff802); mode_sync (2 resets, 7 log lines), session_status (sync-end reset
  pair, reworded message, 5 lines), agent_content (trigger needs the flag clear, 7 lines), session_id_changed
  (line 807, reset on session 0, flag set after the apply), new_session_result (reset replaces
  td_record_flags_clear_all). Compiled 922 objects read back: +0x2a0 tick in switch_sync_pending, flag store after
  apply, flag test in agent_content. Builds rc=0, ident2 20 DIFF (baseline), sim af DFU_SAME/HCI 924/adv 1/display
  2/faults 0. Tracker: changed-done 130, removed-handled 76, added 12 / 233 (0x5FE884 terminal_ui_stop, 0x5FF802).
- 07:35 changed-const structure audit (v22922/tp/constaudit.txt): ndiff of all 364 const rows for inserted or
  deleted instructions. 4 hits, all row-size artefacts (the 2.2.8.4 row ends before the function's tail or pool):
  display_close_all, APP_BleSlaveDisconnect, APP_MasterResetSceneConnectPending (checked by hand, same code),
  Conversate_common_data_handler (tail runs into the next function; not checked by hand). Limitation: ndiff
  normalises call targets, so a swapped callee (as in new_session_result) is invisible to it; a callee-name diff
  through the address chain is still needed before the tag.
- 07:40 callee audit of the 364 changed-const rows (v22922/tp/calleeaudit.txt; old callees mapped through
  functions.tsv plus aliases learned from consistent call pairs). 21 flagged: 4 are the row-size artefacts above;
  terminal_action_new_session_result is the one already fixed; the other 16 call an address that falls in a 2.2.9.22
  added span or an unmapped address, i.e. either the callee was rewritten in place (caller C unchanged) or the caller
  really calls something new. To check one by one before the tag: SVC_Settings_BrightnessLevelToLumAndCurrent
  (GetMaxLum -> 0x4700a0), FUN_0047be20 (0x47bb6c -> 0x482098), PB_RxOnboardingEvent (-> 0x48609e),
  _box_detect_notify_status_change (-> 0x4bdd64/0x4bdd6a), PB_RxUnpairInfo (phone_type_get -> 0x4c9566),
  _ancsValueUpdate (-> 0x4c9640), _ringEnableCccd (-> 0x4ccbfc), DEV_ResourceInit (svc_universal_setting_init ->
  0x486c80), evenhub_common_data_handler (parser -> 0x4ec2e0), Health_ext_Widget_init (-> 0x50f9e4),
  Onboarding_NewsWidget_init (-> 0x51fc14), onboarding_news_scroll_load_news_data (-> 0x484c60),
  navigation_container_A_fade_in_complete_cb (-> 0x56057e), navigation_ui_exit_page_handler (-> 0x55db4c),
  teleprompt_action_app_resume (-> 0x5a17e0), am_devices_mspi_jbd4010_configure (0x598d7c -> 0x5ac1b4).
- 07:41 follow-up on the swapped callees (normalised similarity, old body vs the address actually called):
  functions.tsv has mis-mapped rows. Same function at a different 2.2.9.22 address than the row says:
  SVC_Settings_GetMaxLum 0x4700a0 (row 0x4700C2, sim 0.95), app_ble_phone_type_get 0x4c9566 (row 0x4CE170, 1.00),
  health_ext_widget_page_create 0x50f9e4 (row 0x5100EE, 0.95), navigation_hide_container_B_thunk 0x56057e (row
  0x560576, 1.00). Rows marked removed that still exist: svc_universal_setting_init 0x486c80 (0.95),
  navigation_free_max_map_buffer 0x55db4c (0.93), teleprompt_request_display 0x5a17e0 (0.98). Each needs its real
  diff checked and ported, and the tracker needs a per-row override (reviewed.tsv) once done. Real rewrites
  (sim < 0.5): onboarding_common_data_handler -> 0x48609e, FUN_004ae884 -> 0x4bdd64, FUN_004bc3f4 -> 0x4c9640,
  Onboarding_NewsWidget_init_Reflash -> 0x51fc14. The vdiff address mapping should be re-run before trusting
  tracker counts for the tag.
- 07:47 three missed log-line ports found through the mis-mapped rows: svc_universal_setting_init (0x486c80, +1 x4),
  navigation_free_max_map_buffer (0x55db4c, 0x206 -> 0x240), SVC_Settings_GetMaxLum (0x4700a0, +10 x3); plus
  teleprompt_request_display confirmed already ported. reviewed.tsv rows added for all four. Immediates read back
  from the 922 objects. Builds rc=0, ident2 20 DIFF (baseline), sim ag DFU_SAME/HCI 924/adv 1/display 2/faults 0.
  health_ext_widget_page_create (real body 0x50f9e4) is part of the health highlight feature (+0x5cd status,
  LOOKING_GOOD / GATHERING_INSIGHTS labels); left with health_data_manager.
  Tracker now: changed-done 131 / 548, const-done 344 / 364, removed-handled 76 / 279, added 14 / 233.

## 08:05 CST — log lines of still-present "removed" rows

Ported the 922 log-line numbers for functions functions.tsv lists as removed but which still exist (tp/removedremap.txt). Each site was read from the 922 and 8.4 disassembly (dlit/dlito), and the built 922 objects were checked for the new immediates:
- compress_log_export_notify 0x443b84: 0x15d/0x171 -> 0x1c5/0x1d9; compress_log_export_timeout_callback 0x443b3c: 0x157 -> 0x1bf.
- SyncModuleSendDataHandler 0x461034 (process_event2.c): 1510/1513/1559/1568/1571 -> 1501/1504/1550/1559/1562.
- svc_universal_setting_set_gesture_apptype 0x486bae: 299/309 -> 300/310.
- OTA_FileSystemSetBootloaderFlag 0x47f626: 186/193/203 -> 212/219/229.
- AppDbSetKey 0x482d80 (key_store.c): all ten lines +381 (1658..1712 -> 2039..2093).
- Thread_MsgRxFromBle 0x4858fc: all five lines +15.
- HUB_ParameterConfig 0x4b81d2: 417 -> 413.
- app_ble_phone_type_get: reviewed as a mis-mapped row (no C change).
Build rc=0 for all four versions, ident2 20 DIFF (baseline), sims ah/ai DFU_SAME, HCI 924, adv 1, display 2, faults 0.

Open: compress_log_sync_to_files (922 0x4439e4) is a real rewrite, not a line move. It adds a fallback open path and error checks, and drops the "[SYNC] <<< sync_to_files done" log. It is not ported yet. Also open: file_write and file_heap_* +8 lines, and the body changes listed at 07:47.
Tracker: changed-done 136/548, const-done 344/364, removed-handled 81/279, added 16/233.

## 08:11 CST: file_write and file_heap_* log lines

- file_write 0x457d34 (tracepoint_file_write_474682.c): 566/572/586/590 -> 574/580/594/598.
- file_heap_allocate 0x458382 (codec-heap-allocate.c) 1074 -> 1082; file_heap_free 0x4583c6 (file-heap-free.c) 1086 -> 1094; file_heap_reallocate 0x458404 (file_heap_realloc_474d54.c) 1097 -> 1105.
Each was read from dlit/dlito and checked in the built 922 objects. Build rc=0 for all four versions, ident2 20 DIFF, sim aj DFU_SAME, HCI 924, adv 1, display 2, faults 0.
Tracker: changed-done 136/548, const-done 344/364, removed-handled 82/279, added 18/233. The heap/write rows land in removed-noC because their C sits under alias names; reviewed.tsv records them.

## 08:13 CST: connect-param "pending mode" feature (scoped, not ported)

ble_state_skip_manual_start (8.4 0x478f64 -> 922 0x47c18c; C is tracepoint_reset_pull_478110.c) gains one call: `bl 0x47a686` with the mode (0xa3) before the delayed-request timers. 0x47a686 is new in 922 and has no functions.tsv row. Under a critical section (0x443ce0/0x443cf8) it stores the mode byte at 0x20004d83 (conn_mode 0x20004d80 + 3) and increments a counter at 0x20076578.
- Callers (5), all in the connect-param cluster: 0x47c1a4 (skip_manual_start, 0xa3), 0x47c256 (fn 0x47c1dc, 0xa3), 0x47c2d2 (fn 0x47c27c, 0xa3), 0x47c34a (fn 0x47c2fc, 0xa4), 0x47c3ce (fn 0x47c378, 0xa3).
- Readers of 0x20004d83/0x20076578: 0x47a8a0, 0x47bdf8/0x47be08/0x47be20/0x47be30, 0x47c070/0x47c080. These look like a generation check that drops stale connection-parameter requests.
None of these 922 addresses are in functions.tsv yet (stale mapping), so this needs the fresh vdiff mapping first. Port it as one unit: the helper, the five call sites, the readers, and two new RAM cells. A partial port would change behaviour, so nothing was gated yet.

## 08:17 CST: svc_universal_setting_sync_handler body change

922 0x486a2e (8.4 0x4669ae, C registry_child_466412.c): after the three hand-record copies, the slave branch now calls ring_unpair_commit_hand (922 0x486632, byte-identical to 8.4 0x4665b2 per ndiff; C audio_uart_ring_unpair_commit_hand_466016). Ported under `#if G2_FW_AT_LEAST(2, 2, 9, 22)`. Log lines 0xef/0xf2 -> 0xf0/0xf3. The object shows a tail call to the commit after the copies; the stock return value is unused. Build rc=0 for all four versions, ident2 20 DIFF, sim ak DFU_SAME, HCI 924, adv 1, display 2, faults 0.

## 08:21 CST: APP_BleConnectPhoneTypeSet

922 0x4c957c (8.4 0x4bc354, C app_ble_accessors.c): ndiff shows only log line 0x432 -> 0x641 (1601); the other diffs are in the literal pool. Gated; the object shows #0x641. Build rc=0 for all four versions, ident2 20 DIFF, sim al DFU_SAME, HCI 924, adv 1, display 2, faults 0.
Still open from the removed-but-present list: compress_log_sync_to_files (rewrite), ble_state_skip_manual_start plus the pending-mode feature (08:13), APP_ConnectParamESSSetFastMode (same cluster), file_open, appDiscStart, osMessageQueueGet, teleprompt_timer_mgr_on_state_change, and health_data_save_single/mult.

## 08:31 CST: fresh 2.2.8.4 -> 2.2.9.22 mapping for the "removed" rows

functions.tsv (Strong rows untouched) listed 279 functions as removed; many only moved. New tracked overlay files:
- **remap.tsv**, made by build/ws-app-20261122/v22922/remap/remap.py and finalize.py.
  - Candidates: added.tsv spans, every BL target and every literal-pool function pointer in the 2.2.9.22 image.
  - Score: normalised Thumb tokens (BL/B/literal/branch offsets masked; a body ends at the next prologue) via difflib, near the address predicted from neighbouring mapped rows.
  - Accept: similarity >= 0.80 with a 0.10 margin over the runner-up. Small functions (< 32 B) must be token-identical. An address already held by a moved/changed-const row, or by a row within 0.10 of our score, goes to review.
  - Contiguity rule: a review row is accepted when its 2.2.8.4 neighbour is accepted and the block moved together.
  - Result: 111 accepted (16 token-identical "moved", 95 changed), 67 review, 94 with no candidate (genuinely gone or rewritten past recognition). Corrected at 08:33; the first count was wrong.
  - Spot checks agree with every address verified by hand earlier: osMessageQueueGet, AppDbSetKey, Thread_MsgRxFromBle, HUB_ParameterConfig, file_*, APP_BleConnectPhoneTypeSet, svc_universal_setting_*, teleprompt_request_display, ble_state_skip_manual_start.
- **new_functions.tsv**: the connection-parameter new-body spans (0x47a2e2..0x47c16c, 0x47c18c..0x47c66c) split into real functions. Boundaries come from the push/pop pairs in the disassembly. It includes conn_param_pending_mode_set 0x47a686, the two mode setters 0x47c2fc/0x47c378 and the reader 0x47a6a4, which sits where _bleSlaveConnUpdate was and grew from 252 to 694 B.
- **track4.py**: accepted remap rows are classified as remap-moved / remap-done / remap-todo / remap-noC. Added spans covered by remapped bodies no longer count as added; spans containing new_functions rows are replaced by those rows.
Tracker now: changed-done 136/548, const-done 344/364, removed-handled 52 + remap-moved 16 + remap-done 15. The rest are remap-todo 44, remap-noC 36, removed-todo 43 and removed-noC 73. Added covered 10/213, with 30 spans excluded as remapped old bodies. The earlier "removed-handled 83" counted some rows by name only; those now show up as remap-done or remap-todo at their real address.

## 08:33 CST: pending-mode feature semantics (analysis for the one-unit port)

The 2.2.9.22 disassembly shows a "retry the latest request" mechanism:
- conn_param_pending_mode_set(mode) (0x47a686): in a critical section, pending_mode (0x20004d83) = mode and ++request_gen (0x20076578).
- The request sender (0x47a6a4, the grown _bleSlaveConnUpdate): when it sends, sets in-flight mode 0x20004d82, timestamp 0x20076574 and sent_gen (0x2007657c) = request_gen, then arms the _connectParamReq timer (0x47b475) at 46000 ms.
- _connUpdateFinishInd (0x47b96c) retry paths (0x47bdf8 explicit reject, 30000 ms; 0x47be20, 10000 ms then 0x47a528(0); 0x47c070, 2000 ms for 0xa3 and 4000 ms otherwise): retry mode = (request_gen != sent_gen) ? pending_mode : in-flight mode. A request made while one is in flight therefore wins at the retry.
- Callers of the setter: ble_state_skip_manual_start (0xa3), APP_ConnectParamESSSetFastMode (0xa3), APP_ConnectParamOTASetFastMode (0xa3), 0x47c2fc (0xa4), 0x47c378 (0xa3).
Port as one unit:
- the setter, the three RAM cells (pending_mode, request_gen, sent_gen);
- the sender rewrite (0x47a6a4, 694 B; needs its own diff against 8.4 _bleSlaveConnUpdate 0x477aca);
- the three retry sites in _connUpdateFinishInd;
- the five call sites, two of which are in new functions with no C yet.
Not started in C: it does not fit a verified port in this window.

## 08:36 CST: connection-parameter names

The function-name log strings in 2.2.9.22 name the new functions: 0x47a2e2 _firstConnectPhaseSet, 0x47a382 APP_BleFastBudgetAcquire, 0x47a49a APP_BleFastBudgetRelease, 0x47a528 _firstConnectCycleFinish, 0x47a5de _otaFastRejectTrack, 0x47c2fc APP_ConnectParamSetSlowMode (new). Two are existing 2.2.8.4 functions:
- 0x47a6a4 is _bleSlaveConnUpdate (8.4 0x477aca), grown from 252 to 694 B with "[CPARAM] ... deferred: link-not-idle / ll-in-progress" and "in-progress stuck >%dms, resync" paths.
- 0x47c418 is APP_ConnectParamHandler (8.4 0x479130), rewritten.
new_functions.tsv is updated. So the 2.2.9.22 connection-parameter change is bigger than the pending-mode setter: it adds a fast-mode budget (acquire/release with cap and link/LE counts), a first-connect phase machine, OTA fast-request reject tracking, and deferral and stuck detection in _bleSlaveConnUpdate.
Side-by-side disassembly and ndiffs are in build/ws-app-20261122/v22922/tp/connparam/ (gitignored). The C lives in ble/p-04-connect-params/app_connect_params.c, which has no 2.2.9.22 gates yet.

## 08:41 CST: connection-parameter port, stage 1 (state + helpers), NOT WIRED

**Do not tag 2.2.9.22 while this section lists unwired callers.**
Added to ble/p-04-connect-params/app_connect_params.c under `#if G2_FW_AT_LEAST(2, 2, 9, 22)`:
- State: inflight mode (0x20004d82), pending mode (0x20004d83), inflight tick (0x20076574), request generation (0x20076578), sent generation (0x2007657c), link-is-fast (0x20077321), OTA fast-reject count (0x20077323), fast-budget mask (0x20077324). The first-connect phase flag (0x20077322) is the existing audio_tracepoint_pull_connection_flag_20074f8f (sFirstConnectFlag).
- Helpers: _firstConnectPhaseSet 0x47a2e2, popcount8 0x47a366, APP_BleFastBudgetCount 0x47a51a, APP_BleFastBudgetAcquire 0x47a382, APP_BleFastBudgetRelease 0x47a49a, _firstConnectCycleFinish 0x47a528, _otaFastRejectTrack 0x47a5de, app_connect_param_pending_mode_set 0x47a686, app_connect_param_link_is_fast 0x47c362.
Build rc=0 for all four versions; ident2 20 DIFF (baseline). Earlier versions are unaffected because everything is inside the #if.
Still unwired, so nothing calls the helpers yet:
1. _bleSlaveConnUpdate 0x47a6a4: deferral, stuck resync, sets inflight mode, tick and sent generation.
2. _connUpdateFinishInd 0x47b96c: three retry sites use pending-vs-inflight; sets link-is-fast; calls _firstConnectCycleFinish.
3. APP_ConnectParamHandler 0x47c418: clears link-is-fast and calls APP_BleFastBudgetRelease(0) on disconnect, among other changes.
4. Mode setters: ESS 0x47c1dc, OTA 0x47c27c (fast budget + OTA reject), the new APP_ConnectParamSetSlowMode 0x47c2fc and 0x47c378.
5. ble_state_skip_manual_start 0x47c18c: calls pending_mode_set(0xa3).
6. The getter's caller at 0x44642e.

## 08:48 CST: connection-parameter stage 2a (simple callers wired), STILL PARTIAL

Wired under `#if G2_FW_AT_LEAST(2, 2, 9, 22)`, each read against the stock disassembly and checked in the built 2.2.9.22 object:
- ble_state_skip_manual_start 0x47c18c (tracepoint_reset_pull_478110.c): calls pending_mode_set(0xa3) after the conn-mode store.
- APP_ConnectParamESSSetFastMode 0x47c1dc (display_ble_fast_mode.c): log line 506 -> 764; pending_mode_set(0xa3) before the timer reset. Cells check out: throttle_enabled = 0x20077325, last_reject_tick = 0x20076570.
- APP_ConnectParamOTASetFastMode 0x47c27c: log line 517 -> 776; `flag = 0` becomes _firstConnectPhaseSet(0, "ota-fast"); OTA reject count = 0; pending_mode_set(0xa3).
Build rc=0 for all four versions; ident2 20 DIFF. Harmless as committed: the generation and pending mode are written but not read yet.
Still unwired (do not tag): _bleSlaveConnUpdate 0x47a6a4; _connUpdateFinishInd 0x47b96c; APP_ConnectParamHandler 0x47c418; the new APP_ConnectParamSetSlowMode 0x47c2fc and fn 0x47c378, plus their callers; the 0x47c362 getter caller 0x44642e. Sim to be run once these are wired.

## 08:58 CST: difft on the stage-1 helpers: no verdict yet

Spec: build/ws-app-20261122/specs/v22922-cp1 (gitignored).
- Setup: DIFFT_STOCK=build/vdiff/2.2.9.22/new.app.bin, 8 ops x 200 cases, 6 mutants. State cells sit at the stock RAM addresses on the stock side and in the C globals on the C side.
- Build-only links (BUILD_OK).
- The Renode run hit the 900 s limit with no results (RENODE_RC=-9, out/renode.log). Probably a stub or a stock-side hang; candidates are the ring_wear_persist stub with its stack record, or the critical-section stubs.
Next step: bisect by op (NOP=1 per op, fewer cases) to find the hang, then rerun. Until then the helpers are verified by reading the disassembly only.

## 09:05 CST: stage 2b: _bleSlaveConnUpdate 0x47a6a4 wired, STILL PARTIAL

PID 28198 (my own hung `ps`) is stuck in state U (uninterruptible). kill had no effect, so it was left alone as instructed.
The new body sits in app_connect_params.c under `#if G2_FW_AT_LEAST(2, 2, 9, 22)`; the old body is kept verbatim under `#else`. New state: conn-update-in-progress 0x20077327 (audio_ble_conn_update_in_progress_922).
Flow, read against stock 0x47a6a4..0x47a95a:
- If an update is in flight and less than 45001 ticks have passed: re-arm retry (2000 ms if 0xa3, else 4000 ms) and log "defer_ll" (line 0x144, compact 0x0c800000).
- If it has been 45001 ticks or more: log "stuck" (line 0x13e, level 1) and clear in-progress.
- Idle-check log at line 0x14b.
- Submit: in_progress=1, inflight mode/tick, sent_gen=request_gen, the cb+0xc counter++, push timeout 46000, then DmConnUpdate.
- Otherwise: conn_was_idle=idle, re-arm 2000/4000, log "defer_idle" (line 0x168, compact 0x0c400000).
The request_gen and inflight_mode definitions are now non-volatile, to match the shared externs.
Build rc=0 for all four versions; ident2 20 DIFF. Object checked: immediates 0x13e/0x144/0x14b/0x168/0xb3b0/0xfa0/0x7d0 present, in stock call order.
Still unwired (do not tag): _connUpdateFinishInd 0x47b96c (in-progress clear + retry sites + link_fast); APP_ConnectParamHandler 0x47c418; APP_ConnectParamSetSlowMode 0x47c2fc + 0x47c378 and their callers; the 0x47c362 getter caller 0x44642e.
Note: until _connUpdateFinishInd clears in-progress, the 922 build relies on the 45 s stuck path. Do not sim-validate before stage 2c.

## 09:12 CST: stage 2c: _connUpdateFinishInd 0x47b96c wired, STILL PARTIAL

(The 2b heading above says 09:05; it was committed at 09:03 Mac time.)
The new body sits under `#if G2_FW_AT_LEAST(2, 2, 9, 22)`; the old body is kept verbatim under `#else`. Read against stock 0x47b96c..0x47c13e:
- Logs moved to lines 0x23c..0x240, 0x247 (now "target=%s hope=%s": inflight, then requested) and 0x248.
- Failure with nothing in flight: "peer/stale ..." (0x254), then ignored.
- Failure with a request in flight:
  - 0x257 log, _otaFastRejectTrack(inflight, 1), link-event trace on the inflight mode, reject tick, throttle=1.
  - New cells: failed mode 0x20004d81, explicit-reject flag 0x20077326. in-progress cleared.
  - 0x0c/0x3b: log 0x26e, then retry in 30 s. Otherwise: retry in 10 s and _firstConnectCycleFinish(0).
  - The retry mode is pending if the generation moved on, else inflight.
- Success:
  - Cache the parameters, plus ble_diag_conn_params_set(1, ...) (0x4cc614).
  - link_fast = interval < 25 && latency == the iOS fast profile latency.
  - Nothing in flight: peer-initiated reconcile (current mode, is_fast, budget acquire with the 0x290 log, or release; throttle clear when the failed mode matches; OTA reject reset; log 0x29d).
  - Something in flight: target check (slow: interval >= 36; fast: link_fast rule).
    - Fail: 0x2ad log, throttle=0, in-progress=0, retry 2/4 s, then cycle finish(0).
    - Ok: current mode, is_fast, 0x2ba log, OTA reject reset, release on slow, throttle=0, in-progress=0, then cycle finish(1).
- Strings 2.2.9.22 dropped (hope_mode, peer_rejected, retry_30s, the old first_connect pair) are now under `#if !G2_FW_AT_LEAST(2,2,9,22)`.
Correction to 2b: stock 0x20077327 is the 2.2.9.22 home of audio_ble_connect_request_pending (0x20074f91 in 2.2.8.4).
- The 922 _connectParamReq_impl (0x47ae4c) reads it for its own 45 s stuck check.
- The 922 path now uses that cell (`#define conn_update_in_progress`), and the separate _922 variable is gone.
- Consequence: **_connectParamReq_impl 0x47ae4c must be ported before the sim.** Its old body still sets pending=1 before sending the message and runs the "duplicate request" check, which in 922 became "defer: ll procedure in flight" plus the stuck resync.
Object checked: all line immediates present; 30000/10000/2000/4000 present; tail-merged fail paths end in _firstConnectCycleFinish(0) and the ok path in _firstConnectCycleFinish(1); the callee set matches stock.
Gap found, not fixed (pre-existing, outside 922): the 2.2.8.4 and earlier C bodies omit the stock call 0x4ba1da(1, interval, latency, timeout) (ble_diag_conn_params_set) on success. Fixing it would change ident, so it is left for a separate change.
Build rc=0 for all four versions; ident2 20 DIFF.
Still unwired (do not tag):
1. _connectParamReq_impl 0x47ae4c (newly found; see above).
2. APP_ConnectParamHandler 0x47c418.
3. APP_ConnectParamSetSlowMode 0x47c2fc + 0x47c378, and their callers.
4. The 0x47c362 getter caller 0x44642e.

## 09:22 CST: stage 2d/2e: APP_ConnectParamHandler wired (ea17f8532) + 0x47c378 added, STILL PARTIAL

APP_ConnectParamHandler 0x47c418 is under `#if G2_FW_AT_LEAST(2, 2, 9, 22)`, with the old body under `#else`.
- Cases: 0x27 open (slave -> _bleConnParaConnectEvt); 0x28 close; 0x29 -> _connUpdateFinishInd; 0x40 (logs 0x35f, 0x364); 0xb9 (log 0x36a -> _connectParamReq_impl).
- 0x28 close, now slave only: remove the retry, in-progress=0, link_fast=0, APP_BleFastBudgetRelease(0).
- The 0xa3/0xa4 EVEN_CONN_PARAMS_FAST/SLOW cases are gone in 922. Their 14 strings are now under `#if !G2_FW_AT_LEAST(2,2,9,22)`.
- Stock still computes an appConnCb pointer that no case uses. Base 0x20072a40, **stride 0x44 in 2.2.9.22, not 0x30**; that matters for the _connectParamReq_impl port.
conn_param_set_mode_a3_47c378 (0x47c378), checked in the object against stock, returns:
- 1 while an update has been in flight for less than 45001 ticks;
- 2 if the throttle is on, the reject tick is non-zero, the failed mode is fast, the explicit-reject flag is set, and less than 30000 ticks have passed since the reject;
- otherwise pending_mode_set(0xa3), remove, push(0xa3, 0), and returns 0.
Its only caller, _otaAcceptedRxMark 0x44645a (ota_service.c), is not ported yet.
Not done: APP_ConnectParamSetSlowMode 0x47c2fc.
- It needs the OTA-service predicate 0x4464e0 (ota_service.c: cells 0x200773ad and 0x200773b0, tick 0x20076b84, 15000 ms), which has no C yet.
- It has 8 callers in 922: _exportFileParse, semantic_OtaCancelExport, _efsFileCmdParse x2, _efsExportFileParse x2, EFS_CancelExport, PB_RxBleConnectParams.
- The getter caller 0x44642e is the same OTA function, _otaAcceptedRxMark.
Build rc=0 for all four versions; ident2 20 DIFF for each stage.
**Interim 922 behaviour is broken until _connectParamReq_impl 0x47ae4c is ported.** The old impl sends 0xa3/0xa4 messages that the 922 handler now ignores, and sets the in-progress cell itself. Do not sim or tag before it is ported.
Still unwired (do not tag):
1. _connectParamReq_impl 0x47ae4c.
2. APP_ConnectParamSetSlowMode 0x47c2fc, plus the OTA predicate 0x4464e0 and the 8 callers.
3. _otaAcceptedRxMark (callers of 0x47c362 and 0x47c378).

## 09:28 CST: difft cp1 bisect: no hang in any single helper

specs/v22922-cp1-op0..op7 (gitignored): one op each, 20 cases, no mutants, 90 s cap. All eight finished in about 1.5 min each, with no Renode timeout.
- EQUIVALENT: op5 pending_mode_set, op6 BudgetCount, op7 link_is_fast.
- DIFFERENT: op0 PhaseSet 13/20, op1 Acquire 4/20, op2 Release 4/20, op3 CycleFinish 9/20, op4 OtaRejectTrack 2/20.
- Every first-difference shown is a log string argument. The stock side records raw ROM pointers ('ble.param' 0x7b3e3c, '_otaFastRejectTrack' 0x7a707c, 'enter'/'exit' 0x7b6968/0x7b6970). Strings at 0x716454 and below are content-hashed on both sides, so the harness string hashing apparently stops below about 0x7a0000 on the 2.2.9.22 image.
- Behaviour cells in those records match. This is not a verdict yet: run.log shows only the first difference per test.
- The 900 s hang is therefore volume or the mutant loop (8x200x2 calls plus 6x120x2), not a stuck helper.
Next: widen the harness string range for the 922 image (or add a strings map), then rerun ops 0-4 and the mutants in small batches.

## 09:35 CST: correction toward stock for 2.2.7.14/2.2.8.4: ble_diag_conn_params_set in _connUpdateFinishInd

This follows the send_begin_type2.c precedent; no tags were moved.
Stock check:
- **2.2.6.10 0x477adc** (vdiff/2.2.7.14/old.app.bin): no such call. Its callee set is only log, DmConnRole, dmGetConnParamPtr, tick and the event loop.
- **2.2.7.14 0x478e12**: `bl 0x4ba1b6` (1, interval, latency, timeout), right after the cached-parameter stores in the reached-mode branch.
- **2.2.8.4 0x478e36**: `bl 0x4ba1da`, same place.
So the C body was right for 2.2.6.10 and missing the call for 2.2.7.14 and 2.2.8.4.
Fix in app_connect_params.c: the old-body success path calls ble_diag_conn_params_set(1, ...) after the sup_timeout store, under `#if G2_FW_AT_LEAST(2, 2, 7, 14)`. The extern moved to the 2.2.7.14 block.
Checked in the 2.2.8.4 object: the three strh are followed by `movs r0,#1; bl ble_diag_conn_params_set`, then the mode store, matching stock order.
**Expected ident change: 20 -> 22 DIFF.** The new DIFFs are app_connect_params.c.o for 2.2.7.14 and 2.2.8.4 (reference objects predate the fix); 2.2.6.10 stays identical. ident2 09:34: 22, exactly those two. The new baseline is 22.

## 09:38 CST: stage 2f: _connectParamReq_impl 0x47ae4c wired, STILL PARTIAL

display_ble_connect_request_impl.c: the new body is under `#if G2_FW_AT_LEAST(2, 2, 9, 22)`; the old body is kept under `#else`. Read against stock 0x47ae4c..0x47b450:
- Invalid connection: logged at line 0x1a6. In 922 this path no longer clears the in-progress cell.
- Logs at lines 0x1aa..0x1ad.
- In-progress check:
  - In flight for less than 45001 ticks: requested=mode, log 0x1bb "defer: ll procedure in flight (target, req)", re-arm (10 s if the mode equals inflight, else 2/4 s), return.
  - Otherwise: log 0x1b5 "stuck" and clear the cell.
- Slow request with slow already reached: current=0xa4 and APP_BleFastBudgetRelease(0).
- Fast request with fast already reached: current=0xa3 and APP_BleFastBudgetAcquire(0).
- A fast request over budget re-arms 2 s.
- Log 0x1e1.
- Profile: fast is always the 0x7ae7b4 profile (the Android branch is gone), slow is 0x7ae7a4. Logs 0x1e7/0x1ea.
- Log 0x1ec "[CPARAM] req sent mode=%d connId=%d".
- Then _bleSlaveConnUpdate(mode, conn) is called directly; the WSF 0xa3/0xa4 message is gone. Then requested=mode.
- The "duplicate request" strings are not built on 922.
Object checked: all line immediates present, 10000/2000/4000; two Acquire calls and one Release, as in stock.
Build rc=0 for all four versions; ident2 22 DIFF (the new baseline).
Still unwired or unchecked before the sim (do not tag):
1. _isConnParamsFast 0x47a95a and _isConnParamsSlow 0x47ab90 (remap-todo, changed; impl calls them).
2. _connectParamReq 0x47b474 (remap-todo).
3. APP_ConnectParamSetSlowMode 0x47c2fc, with the OTA predicate 0x4464e0 and its 8 callers.
4. _otaAcceptedRxMark.

## 09:42 CST: _isConnParamsFast 0x47a95a / _isConnParamsSlow 0x47ab90 and the 2.2.9.22 slow profile

Read from ndiff against 2.2.8.4 0x477bc6/0x477df0 and checked in the 922 objects.
- Fast: log base 0x17c (+3/+4/+5). Fast now also needs latency == the fast profile latency (ROM 0x7ae7b4+8). Line 0x187 for fast, 0x18a for slow.
- Slow: base 0x190 (+3/+4/+5). Threshold 36 (was 72). Line 0x198 for slow, 0x19b for fast.
- The slow profile in 2.2.9.22 ROM 0x7ae7a4 is interval 36..72, latency 4, timeout 600; it was 72..84.
  - display_ble_conn_param_profile_records_20261017.c now uses those bytes on 922.
  - The classify log's slow triple is {36, 72, 4} on 922.
  - The 922 image has no Android fast profile after 0x7ae7b4 (0xffff…); impl already uses 0x7ae7b4 for every fast request.
Build rc=0 for all four versions; ident2 22 DIFF (baseline, no new DIFFs).
Still unwired before the sim (do not tag):
1. _connectParamReq 0x47b474 (remap-todo).
2. APP_ConnectParamSetSlowMode 0x47c2fc, with the OTA predicate 0x4464e0 and the 8 callers.
3. _otaAcceptedRxMark.

## 09:54 CST: stage 2g: _connectParamReq 0x47b474 wired, STILL PARTIAL

- ndiff 8.4 0x47842c -> 922 0x47b474: the only change is the log line numbers, 0x121/0x126/0x12b -> 0x1f8/0x1fd/0x202.
- display_ble_connect_request.c: the three log_skip lines are now nested `G2_FW_SINCE(2, 2, 9, 22, 504u/509u/514u, <old>)`. The 922 object has #0x1f8/#0x1fd/#0x202. Build rc=0 on all four versions; ident 22 DIFF (unchanged).
- difft cp1 200-case batch (HRT_STOCK_HI fix): op0 and op1 are EQUIVALENT 200/200; op2..op7 are still running.
- Still unwired: OTA predicate 0x4464e0, APP_ConnectParamSetSlowMode 0x47c2fc and its 8 callers, _otaAcceptedRxMark (calls 0x47c362/0x47c378). No sim run yet, no tag.

## 09:58 CST: notes for the OTA-service pieces (not started in C)

- 0x4464e0 (in new body 0x44639c..0x44657e, next to _otaAcceptedRxMark) returns 1 iff byte[0x200773ad]==0 && byte[0x200773b0]!=0 && (tick 0x442880() - word[0x20076b84]) < 15000. The same three cells appear in the pool of 8.4 FUN_004448f4 (now 0x44657e, "changed 0.803, Unverified"), so the C names for them should come from ota_service_flash.c (native 0x4448f4..).
- APP_ConnectParamSetSlowMode 0x47c2fc..0x47c362 is listed in new_functions.tsv:10. No C exists yet. Its 8 callers are in ota_service_file_parse.c / ota_service_export.c and PB_RxBleConnectParams.

## 10:08 CST: stage 3a: APP_ConnectParamSetSlowMode 0x47c2fc + OTA accepted-rx helpers, STILL PARTIAL

- APP_ConnectParamSetSlowMode 0x47c2fc is the 922 body of 8.4 `ble_param_reset_delayed_event` 0x4790b0. The tracker marks 0x4790b0 "removed", but every 8.4 caller of it calls 0x47c2fc in 922, at the same offset in the "moved" EFS functions. So all 14 callers (EFS/OTA export/PB/EvenAI/navigation/teleprompt/Conversate/terminal/translate) are wired already through `audio_ble_param_reset_delayed_event`. 922 body (display_ble_param_reset_delayed.c): if 0x4464e0, log level 2, line 0x315 "[CPARAM] ota transfer active, drop slow request (timeout=%u)", compact 0x08400000, then return. Otherwise pending_mode_set(0xa4), remove, push(0xa4, delay).
- display_ble_ota_cancel_sync.c (ota_service.c module), 922 only:
  - ota_rx_arm_44639c / ota_rx_disarm_4463b2;
  - ota_accepted_rx_mark 0x4463bc (_otaAcceptedRxMark: skip log line 376 / compact 0x08000000; keep-fast at most once per 5 s through 0x47c362 / 0x47c378, line 400, compact 0x08400000);
  - ota_ble_transfer_active_4464e0.
  - RAM cell names: 0x200773ad = audio_ble_ota_sync_enabled (the OTA interface, printed as "if=%d" in "OTA abort req rejected"); 0x200745c4 = audio_ble_ota_export_state[0]; new cells ota_rx_armed_tick_922 0x20076b80, ota_accepted_rx_tick_922 0x20076b84, ota_keepfast_tick_922 0x20076b88, ota_rx_armed_922 0x200773af, ota_accepted_rx_922 0x200773b0, ota_keepfast_sent_922 0x200773b1.
- Object check: callees and immediates match stock (0x315/0xa4/0x8400000; 376/400/0x8000000/0x8400000/5000/15000).
- Build rc=0 on all four versions; ident 22 DIFF (unchanged).
- NOT WIRED (part of the bigger 922 "OTA watchdog" change to ota_service.c):
  - callers of ota_accepted_rx_mark: _fileCmdParse+2c8/+e14, _fileRawDataParse+16c/+56c/+c78;
  - arm/disarm: _fileCmdParse+2c/+4a/+f4, semantic_OtaFrameDispatch+5e;
  - _otaWatchdogDisarm 0x44650e (epoch 0x20076b7c, timer callback 0x44a9cb) and the watchdog arm in _fileCmdParse (10 s timer, "OTA watchdog armed: epoch=%u, xfer=%us, localProc=%us");
  - semantic_OtaCancelExport 0x44a8f8, which now takes a reason (1 = inactivity: persist 0x70405 and SetSlowMode(0); otherwise "conn close reset") and clears 0x200773b0/b1;
  - the OTA abort request path around 0x44ab00.
  - _fileCmdParse grew from 4830 to 6356 bytes and needs a full ndiff port.
  - Until then the predicate is always 0 on 922, so SetSlowMode never drops.
- difft cp1 200-case batch: op2 EQUIVALENT 200/200. Its 14 min run was Renode slow to quit after END_PC (harness RENODE_RC=-9) while builds/ident ran alongside, not a firmware hang.

## 10:27 CST: stage 3b: semantic_OtaFrameDispatch 0x44a738 (922), STILL PARTIAL

- ota_service_export.c, 922 only: control and raw frames (0xc0/0xc1) store osKernelGetTickCount() in ota_last_frame_tick_922 (RAM 0x20076b78). After _fileRawDataParse, if file_size (+0x58) != 0 and sent_total (+0x64) >= file_size, call ota_rx_arm_44639c. The object matches stock (c0/c1 tick store; 0x58/0x64 compare; arm call).
- Build rc=0 on all four versions; ident 22 DIFF, the same list as before.
- Sim `am`: the match half finished RC=0; the paired half was still running at 10:27.
- difft cp1 200-case batch: op3 (_firstConnectCycleFinish 0x47a528) produced NO results. Renode never reached END_PC and was killed at about 14.5 min (rc=3). This is the likely source of the original 900 s cp1 hang. op3 passed 20/20 before, so one of the 200 random cases probably loops on one side. Next: split op3 by case range to find the case. ops 4..7 are running.

## 10:37 CST: sim `am` and stage 4a: OTA watchdog check/abort, CancelExport(reason), msgrx 0x800, STILL PARTIAL

- Sim `am` (after 0e3b2039e): DFU_SAME, HCI 924, adv 1, display 2, faults 0.
- display_ble_ota_cancel_sync.c (922):
  - `audio_ble_ota_cancel_export_922(reason)` 0x44a8f8. Reason 1 always traces 0x70405 {offset, size}; otherwise the old 0x70305 rule. It then clears accepted-rx/keep-fast, calls _otaWatchdogDisarm("inactivity reset"/"conn close reset"), and on reason 1 calls SetSlowMode(0).
  - `audio_ble_ota_disconnect` is the 0x44a9c0 wrapper (reason 0).
  - `ota_watchdog_disarm_44650e`: line 420, compact 0x0c800000.
  - `ota_watchdog_check_44a9ca`: tick log every 6th run, line 0x924, compact 0x0d800000. Limit 300 s when armed, 90 s otherwise. Over the limit it logs 0x92a, posts msgrx 0x800 {epoch}, and re-arms every 10 s.
  - `OTA_InactivityAbortIfStillValid` 0x44ab40: lines 0x940/0x949/0x94e.
  - New cells: ota_watchdog_epoch_922 0x20076b7c, ota_watchdog_ticks_922 0x200773b2.
- thread_ble_msgrx.c (922):
  - new Thread_MsgRxLocalPost 0x485af8 (lines 387/397);
  - _thread_pb_msg_handler 0x485638: new case 0x800 (length 4, then OTA_InactivityAbortIfStillValid); pair-erase log line 0xe9 -> 0xf4; AppBleMasterPeerMgrUnpairDev reason 3 -> 1 (ndiff).
- OTA_SetInterface log line 0x96a.
- Objects: callees and immediates match stock. Build rc=0 on all four versions; ident 22 DIFF, same list.
- NOT WIRED: nothing arms the watchdog yet. _fileCmdParse (arm, 10 s timer, epoch, the arm/disarm calls, accepted-rx marks) and _fileRawDataParse (3 accepted-rx marks) remain.
- op3 split: 0..49 EQUIVALENT 50/50; 50..199 running.

## 10:42 CST: stage 4b: _fileRawDataParse 0x448d8c (922), STILL PARTIAL

- ndiff 8.4 0x446f70 -> 922 0x448d8c: 28 log-line changes, plus `_otaAcceptedRxMark(1)` inserted after the recv counters at all 3 chunk-accept sites (0x448ef8/0x4492f8/0x449a04).
- ota_service_file_parse.c: OTA_CHUNK_ACCEPT calls OTA_ACCEPTED_RX_MARK() (922: ota_accepted_rx_mark(1); otherwise empty). The 28 line literals are nested `G2_FW_SINCE(2, 2, 9, 22, new, ...)`, applied by build/.../v22922/applylines922.py, which only touches the unique G2_FW_SINCE(2,2,7,14,old,..) in the function.
- Object check: the set of 922 line immediates in _fileRawDataParse equals stock's set (28 values). The mark sits in OUTLINED_FUNCTION_1 (3 call sites). Build rc=0 on all four versions; ident 22 DIFF, same list.
- _fileCmdParse 0x4474b8 (4830 -> 6356 bytes) has not started. The ndiff shows:
  - the entry arm/disarm;
  - the START watchdog arm (epoch++, frame tick, 10 s timer, "OTA watchdog armed" line 1272, compact 0x0cc00000; plus remove_delayed(0x44b91b), bl 0x47c27c, remove_delayed(0x4c95f9) under the BLE interface);
  - ota_accepted_rx_mark(0) at +0x2c8 (after the session reset, with keep-fast cleared) and at +0xe14;
  - _otaWatchdogDisarm at +0x15d2;
  - 48 log-line changes;
  - 82 more calls, with new log sites (transmit types AUDIO_BIN/BLE9305_BIN/BOX, EXTERNAL_FLASH crc verify, bootloader MRAM write failed, close failed, "transmit success", offset/recvTotalLen).
  - Needs a block-by-block port next.
- op3 split: 0..49, 50..99 and 100..149 are each EQUIVALENT 50/50; 150..199 running.

## 10:52 CST: stage 4c: _fileCmdParse 0x4474b8 entry + START watchdog arm + all log lines, STILL PARTIAL

- ota_service_file_parse.c, 922 only:
  - Entry: RESULT_CHECK (cid 3) calls ota_rx_arm_44639c and clears ota_accepted_rx_922; START/INFORMATION (cid 0/1) call ota_rx_disarm_4463b2.
  - START on the BLE interface: epoch++, frame tick, rx disarm, re-arm the 10 s _otaWatchdogCheck(epoch), log "OTA watchdog armed" line 1272, compact 0x0cc00000 (epoch, 90, 300).
  - After the START session reset on BLE: keep-fast cleared, then ota_accepted_rx_mark(0).
- Log lines: 48 pairs from the ndiff (applylines922.py), plus 8 tail pairs 1408..1485 -> 1564..1642. The first ndiff range (8.4 size 4830) stopped short of the function's real end; those 8 I checked one by one against the 8.4 tail at 0x446a62..0x446e34. The set of line immediates in the C object equals stock's 57 values.
- Build rc=0 on all four versions; ident 22 DIFF, same list.
- STILL NOT WIRED in _fileCmdParse:
  - ota_accepted_rx_mark(0) at +0xe14 (0x4482cc);
  - the RESULT_CHECK success path at 0x448a36..0x448a94: clears byte 0x200773c6, BLE-only remove/push of 0x4d312d after 3 s, then _otaWatchdogDisarm("transmit success") before status sync(0). Its 8.4 counterpart still needs comparing;
  - _otaWatchdogDisarm at +0x15d2;
  - the rest of the ndiff blocks (mostly register allocation and literal pools) need one more pass.
- difft cp1, 200 cases each: op0..op2 and op4..op7 are all EQUIVALENT 200/200. op3 split into 4x50 cases: all EQUIVALENT (200/200). No case loops. The single-run op3 stall (no END_PC, killed at about 14.5 min) did not reproduce with 50-case runs, so it was a Renode stall or the wall-clock cap under heavy load (build, ident, sim and the batch running together), not a C bug or an invalid-input stock loop.

## 10:56 CST: stage 4d: _fileCmdParse finished; OTA watchdog feature WIRED

- ota_accepted_rx_mark(0) after `session->state = 1` on INFORMATION success (0x4482cc). _otaWatchdogDisarm("transmit success") before _RPC_SystemOtaStatusSync(0) on the glasses-firmware CRC-ok path of the result check (0x448a8a). The only change on that path against 8.4 0x446c1e..0x446c76 is this inserted disarm.
- Final pass: the distinct stock 922 callees of _fileCmdParse (30) all map to C callees in the object, counting the outliner and indirect calls through the remove_delayed pointer: arm 1, rx-disarm 2, accepted-rx mark 2, watchdog disarm 1, trace_elapsed 4, status sync 2, tick 3, OTASetFastMode 1, export_mode_set 1, persist 1, fs heal 1. Line immediates were already equal (stage 4c).
- Build rc=0 on all four versions; ident 22 DIFF, same list.
- The OTA watchdog / accepted-rx / keep-fast / SetSlowMode feature has no remaining unwired caller.

## 10:59 CST: sim an, tracker citations, next-target survey
- Sim v22922an (after the _fileCmdParse finish 499112a3e): DFU_SAME, HCI 924, adv 1, display 2, faults 0.
- Tracker citations (comment lines only, no code change): _fileCmdParse 0x4474B8, _fileRawDataParse 0x448D8C,
  _isConnParamsSlow 0x47AB90, _connectParamReq 0x47B474, _thread_pb_msg_handler 0x485638. Tracker:
  changed-done 138 -> 140, remap-done 21 -> 24, changed-todo 294, remap-todo 36, remap-noC 35; added 24/213 covered.
- OPEN (found while checking the OTA rows): _RPC_SystemOtaStatusSync 0x446C84 changed: log line 884 -> 1003, and on
  BLE interface (0x200773ad == 0) it now calls the new UX_SetSelfOtaStatusLocal(state) 0x47dcb4 (RAM flag 0x20077408,
  logs "[OTAFLAG] self OTA status %u -> %u" line 72 ux_system.c, compact 0x0c800000). The flag is read near
  UX_SendRingStatusToPeer / UX_GetSelfRingStatus, so it is part of a self/peer OTA-flag feature: port it as one unit.
- FUN_004448f4 row (922 0x44657e): ndiff shows the 922 body equal to the 8.4 prefix; the extra 8.4 bytes are the next
  functions (TSV size overshoot). Not changed code; needs only a by-name check.
- Translate UI survey (922 0x6073F4..0x608D18, 32 functions; new: translate_menu_cb, translate_menu_timeout_converge,
  translate_ui_action_lang_applied/_failed, translate_ui_lang_list_load). Its external new callees are the rewritten
  menu framework: 0x462d52/0x46319e (custom-menu span 0x462D52: menu_set_custom, menu_clear_custom,
  menu_fill_custom_top_level, menu_apply_pending_custom, menu_process_pending_fifo, menu_session_realign,
  menu_sub_state_get), 0x4685ce/0x46888c/0x46889a/0x4688ba/0x468a48 (span 0x467F8C: Menu_ui_event_handler,
  menu_enter_submenu, menu_submenu_get/set_switch, menu_apply_result, menu_check_deadlines, ...), plus
  0x5a3bf0 (7 calls), LangSwitchReq 0x5e6868, 0x5e6994, 0x60691c, 0x6097c0.
- The same menu framework backs conversate (span 0x5C71B0: conversate_menu_cb, lang/interface applied/failed) and
  evenhub_menu (0x4F2B78). Order: menu framework first (menu_inject_event 0x464E48, Menu_ui_event_handler
  0x4673CA, Menu_common_data_handler 0x463E04, Menu_ReflashEventHandler 0x466FCC, menu_inject_event_absolute
  0x465EB0 + spans 0x462D52/0x465444/0x467F8C), then translate UI, conversate UI and evenhub menu.
- Largest added spans otherwise: _bleSlaveProcMsg (0x471F5E, 7634 B), _masterProcMsg (0x4AF5F4, 7340 B), ring
  touch/stall watchdog (0x4AD1C0, 3924 B), evenhub_data_parser (0x4EC2E0, 2910 B).
- cp1 mutants: not run; load average about 1000.

## 11:00 CST: self/peer OTA flag + peer OTA fuse (2.2.9.22), mapped, NOT ported
- Stock 922 keeps self/peer OTA status as separate bytes: self 0x20077408, peer 0x20077407 (our C still derives
  them from audio_ota_packed_status bits, display_ble_ota_status.c). Getters: 0x47ee84 self, 0x47ee8a peer.
- Added span 0x47DCB4 (608 B, ux_system.c):
  - 0x47dcb4 UX_SetSelfOtaStatusLocal(state), called only from _RPC_SystemOtaStatusSync (BLE interface only).
  - 0x47dd2c peer set: generation++ (0x20077224), set tick (0x20077220), peer=1, then arms the _peerOtaFuseCb
    timer for 3600000 ms. Called from UX_LocalSystemStatusSyncHandler 0x47e6f2.
  - 0x47dd64 peer clear: returns 1 if it was set and writes the elapsed ms. Called from 0x47de74 (fuse) and 0x47e710.
  - 0x47dda8 _peerOtaFuseCb(gen): when gen still matches and elapsed >= 1 h, force-clear and log
    "[OTAFUSE] peer OTA flag stuck %u min, force clear" (line 128, compact 0x08400000).
- Users: semantic_OtaTransferActive 0x44ac94 (self==1 || peer==1 || export_state==1), and the OTA abort
  "self=%d" log (already ported, it calls audio_ota_self_status). UX_LocalSystemStatusSyncHandler 0x47E440
  (remap-todo) case 1 logs "OTA status msg: from %s = %d (self=%d peer=%d)" (line 351) and sets/clears the peer flag.
- Plan: one unit under G2_FW_AT_LEAST(2,2,9,22): the 922 byte cells, the setter/getters, the peer set/clear and
  the fuse timer, the _RPC_SystemOtaStatusSync change (line 884 -> 1003, plus the setter call), and the
  UX_LocalSystemStatusSyncHandler case-1 rewrite. Then build, ident and sim.
- UX_LocalSystemStatusSyncHandler ndiff (8.4 0x47f194..0x47fa4c vs 922 0x47e440..0x47edda): 44 hunks, saved in
  build/ws-app-20261122/v22922/tp/uxsync_ndiff.txt (mostly line-number replaces; the case-1 block 0x47e570..0x47e710 is the real change).

## 11:15 CST: self/peer OTA flag + peer OTA fuse WIRED (2.2.9.22)
- display_ble_ota_status.c (922 block): self 0x20077408 / peer 0x20077407 cells, getters 0x47ee84/0x47ee8a,
  UX_SetSelfOtaStatusLocal 0x47dcb4 (line 72), peer set 0x47dd2c (gen++, set tick, 1 h fuse push
  (cb, gen, 3600000)), peer take 0x47dd64, _peerOtaFuseCb 0x47dda8 (line 128, trace 0x70505 {0,min}),
  UX_ClearPeerSystemOTAStatus 0x47de6c (line 140, "?" default, trace 0x70505 {1,min}). Old packed-bit getters under #else.
- _RPC_SystemOtaStatusSync 0x446C84: line 1003; BLE path calls UX_SetSelfOtaStatusLocal(status) before the peer packet.
- UX_LocalSystemStatusSyncHandler 0x47E440: all 17 log lines gated (341..540); case 1: new line-351 level-3
  "OTA status msg: from %s = %d (self=%d peer=%d)" (compact 0x0d000000) replaces the line-87 plain log (strings
  gated out); self branch no longer touches the packed byte; peer 1 -> peer set + restart, else peer take(NULL).
- system_monitor_common_data_handler 0x59BE20: len >= 6 check, lines 59/69/72/77/92, UX_ClearPeerSystemOTAStatus("peer-reboot") at the end.
- NOT ported (ring features, separate units): handler ids 7/8/9 (7 len>=18 -> APP_RingConnResultOnRelay 0x47e176,
  8 len>=14 -> APP_MasterSwitchOnOldLegDisc 0x4b3108(u16 +6, +8), 9 len>=14 and role 1 -> APP_MasterOnPeerRingUnpairReq
  0x4b1c7c(+6, +12 != 0)); system_monitor's APP_RingConnResultResetRxSeq 0x47e110 call after the reboot log.
- Checked in the link: new lines, callees, 0x36ee80 / 0xea60 constants, compact masks. Builds rc=0 (all four),
  ident2 22 DIFF (same list as bd), sim ao: DFU_SAME, HCI 924, adv 1, display 2, faults 0.

## 11:26 CST: menu framework stage M1/M2 (2.2.9.22), gated, NOT CALLED YET
- Function map of the 922 menu region (push-boundary + log-name scan): build/ws-app-20261122/v22922/tp/menu_map_922.txt
  (73 entries 0x462b42..0x4694a4). The TSV sizes are wrong in this area (e.g. menu_inject_event really runs
  0x464b9c..0x465eb0, 4884 B), so use the map, not functions.tsv, for ndiff ranges.
- menu_page.c 922 block (appended, nothing calls it yet; the link keeps only the BSS cells):
  - M1 custom tree state 0x462d52..0x463104: node (32 B: +8 children, +12 count, +30 kind 1 = switch group,
    +31 switch on), sub-state table 15 x 20 B (RAM 0x200712f4: node, sel[3] = -1, +7 loading, +9/+10 switch mask),
    menu_sub_state_get 0x462dd2 (line 456), table reset 0x462edc, busy/loading scans 0x462ef8/0x462f28,
    custom index/node 0x462f58/0x462f8e, menu_session_realign 0x462fb4 (lines 600/604), install 0x463070.
  - M2: menu_apply_pending_custom 0x463104 (656), menu_set_custom 0x46319e (665/684/696/702; args nodes, count,
    owner_sid, fixed_hide), menu_clear_custom 0x463388 (724/726; also timeout cell 0x200032dc = 6000).
  - Assumed .data initial values (check against a RAM dump before the tag): menu req 0x200032d8 = 1,
    timeout 0x200032dc = 6000.
  - Checked in the object: callee order, line numbers, masks, constants (#300 table, 6000, 0xfe). Builds rc=0 (all four),
    ident2 22 DIFF (same list), sim aq: DFU_SAME, HCI 924, adv 1, display 2, faults 0.
- Next stage M3 is the big one: the page item grows 0x34 -> 0x48 bytes in 922 (0x20063260 array 40 x 72:
  +0x34/+0x38 node+16/+20, +0x3c children, +0x40 count, +0x44 node), so every menu function that indexes items
  changes. Then menu_fill_items_from_nodes 0x46347c (line 750, capacity 40), menu_fill_custom_top_level 0x4635ec,
  menu_process_pending_fifo 0x4639bc, then the menu_page.c / navigation / ui rewrites (Menu_common_data_handler,
  menu_inject_event, Menu_ui_event_handler, submenu/loading/result flow 0x467f8c..0x4694a4).

## 11:38 CST: .data start values confirmed
- The values come from the stock 922 IAR init table (ROM 0x784CE0), decoded with the same lz77 scheme the startup code uses (gitignored tool v22922/iarinit922.py, output under v22922/tp/raminit922_*.bin). Results: g2_menu_req_922 (0x200032d8) = 1 and g2_menu_timeout_ms_922 (0x200032dc) = 6000. Both match the M1 assumption. The menu_page.c comments now cite this decode.

## 11:44 CST: stage M3a: 0x48 menu item and 40-row capacity (2.2.9.22 layout only, gated)
- g2_menu_page_item_t (menu_page.c, menu_page_private.h, service_kvdb_module_configure.c) gets the 922 tail fields: +0x34 node+16, +0x38 node+20, +0x3c children, +0x40 u8 count, +0x44 node ptr. The size assert is G2_FW_SINCE(...,0x48,0x34).
- Capacities are 40 under the gate (MENU_ITEM_MAX, G2_MENU_ITEM_MAX, G2_KVDB_MENU_ITEM_MAX). The pb message stays at 20 (new MENU_PB_ITEM_MAX).
- Sizes in the link: display/page arrays 0xb40, item_objs 0xa0, kv record 0x6e8, builtin table 0x240. Each one was checked against stock:
  - memset 0xb40 and pointer 0x20063da0 at 0x46414a, with stride-72 muls following.
  - kv record 0x6e8 at 0x49fdf0.
  - fill_items 0x46347c uses display 0x20063260.
  - row objects 0x20073290 are bounded by `cmp #40` at 0x4669e8.
  - Builtin ROM table 0x6d7890 has 8 x 0x48 rows with a zero tail (dumped).
- Logic is not changed yet: Menu_common_data_handler's new 922 calls (0x462a7c, 0x4629f6) and the kv read rewrite (922 size 600) are still pending in M3b and later.
- 11:48 CST: M3a verified on build `as`. ident shows 22 DIFF, the same list as ident-ao. Sim `as`: DFU_SAME, HCI 924, adv 1, display 2, faults 0.

## 11:53 CST: stage M3b: menu_fill_items_from_nodes 0x46347c + menu_fill_custom_top_level 0x4635ec (2.2.9.22), gated, NOT CALLED YET
- New 922-only icon g2_img_dsc_922_792260 ("back" row, 24x24 L8). Its pixels were copied from ROM 0x6c4450, and a check script confirmed the generated array matches the ROM bytes. It lives in ui_image_assets_data.c, gated.
- g2_menu_node_922_t now names +0 icon, +4 name, +16/+20 words and +29 position. Both fill functions write the 922 item tail (+0x34..+0x44) and set g2_menu_item_count (the 922 cell 0x200769e0, used by menu_update_item_styles).
- fill_items:
  - Optional back row (text_res 0xff1, app_type 3).
  - Truncation log line 750, mask 0x04800000.
  - Node rows have app_type 2 and text_res 0xff0.
- fill_custom_top_level:
  - Truncation log line 795.
  - Position validation log line 811, falling back to default order.
  - Fixed rows: display off (0xff2, omitted when flags bit 0 is set), brightness (0xff4), close (0xff3). Each fixed row has icon NULL and app_type 3, and its text is the translated key (strncpy 31).
- Callers come in later stages: menu_process_pending_fifo 0x4639bc, Menu_common_data_handler and the UI handler.
- KNOWN GAP (found here): 922 grows the i18n key table to 174 keys (lookup 0x462a7c: count 0xae, table 0x20002f14). The C lookup audio_uart_page_460084 still searches the 157-key stock blob g2_stock_ram_20002928 (count 0x9d) in every build. So keys new in 922 fall back to the raw key text until the i18n tables are ported (separate item). The three keys used here are already in the 8.4 ROM strings, so this function is unaffected.
- 12:03 CST: the M3a+M3b sources are not committed yet. ident `au` (M3a + both fill functions) shows 22 DIFF, the same list. Sim `au` is still running under load ~950. The source commit waits for a full verification cycle.
- 12:10 CST: sim `au` passed: DFU_SAME, HCI 924, adv 1, display 2, faults 0.

## 12:18 CST: stage M3c: Menu_common_data_handler 922 delta + menu_process_pending_fifo 0x4639bc
- ndiff 8.4 0x4609dc..0x461110 against 922 0x463e04..0x464594 (v22922/tp/handler_ndiff.txt) shows only these changes:
  - All 13 log lines move. The first seven get +672 (386->1058, 389->1061, 395->1067, 403->1075, 408->1080, 414->1086, 422->1094). The six after the new check get +678 (429->1107, 433->1111, 439->1117, 446->1124, 457->1135, 463->1141).
  - New `item_count == 0` reject: level 1, line 1100, mask 0x04000000, response(magic,1), returns -1. It sits after the count!=total check and before the lock.
  - memset 0xb40 and stride 72 come from M3a automatically.
  All 13 are gated with G2_FW_SINCE, plus the gated reject. The line constants were checked in the 922 object (#1058..#1141 and #1100 present).
- An earlier scripted pass wrongly applied +672 to all 13 lines. The per-site check against the ndiff caught it and fixed the six later lines before any commit. I stopped my own stale `av` ident/sim runs.
- menu_process_pending_fifo_4639bc added (gated, not called): if the FIFO is not empty, pop 5 into a zeroed 10-byte event, log line 895 level 4 mask 0x10400000, and run the shared menu_execute_fifo_event.
- 12:28 CST: stage M3a+M3b+M3c verified on build `aw`. ident shows 22 DIFF, the same list. Sim `aw`: DFU_SAME, HCI 924, adv 1, display 2, faults 0. Committed.

## 12:35 CST: kv menu read/write covered, handler citation, stage M4a loading-anim helpers (gated, not called)
- ndiff on SVC_KvdbReadMenuConfigureValue (8.4 0x493c7c..0x4940a2 against 922 0x49fdf0..0x4a0216) differs only in 0x378->0x6e8 (x2) and stride 52->72 (x2). SVC_KvdbWriteMenuConfigureValue (0x4940a2..0x49430a against 0x4a0216..0x4a047e) differs only in 0x378->0x6e8 (x3) and stride 52->72 (x2). M3a covers both, so these are citation comments only. The earlier note "922 size 600" was a tracker size error; the real 922 read size is 0x426.
- Menu_common_data_handler: added a 2.2.9.22 0x463e04 citation line.
- M4a, in menu_page.c:
  - New cells: g2_menu_view_flag_922 (0x20077391, byte), g2_menu_view_mode_922 (0x20076a04, word), g2_menu_loading_anim_922 (0x200769fc), g2_menu_loading_anim_busy_922 (0x20077395).
  - menu_loading_anim_ready_cb_466970: destroy(anim, 0) under the busy guard.
  - menu_loading_anim_stop_4669a0: destroy(anim, image valid ? 1 : 0).
  - menu_sub_state_loading_466e1a: flag && mode==1 && sub_state_get(aux,0)->loading==1. I checked its object code against stock.
- NEXT (mapped, not ported): menu_render_sub_states 0x466ac4 (854 B), with its row helpers 0x4669e4 (status obj per row, 24x24 at x = [0x200769c8]-58, y = (ROM 0x7b9644 = 0x32 - 24)/2) and 0x4668ec.
  - Callees, with C names: lv_image_create 0x4a60a8 = audio_uart_page_498668; lv_image_set_src 0x4a60c0 = audio_uart_page_498680; lv_obj_center 0x44113e = lv_obj_center_4409fa; set_style_image_opa 0x441b12 = audio_uart_page_4413ce; lv_obj_clean 0x450184 = audio_uart_page_44d878; lv_obj_get_child 0x4505ee = audio_uart_lv_child_get_44dce2; lv_label_set_text 0x4a6e6e = audio_uart_page_49942e; lv_obj_is_valid = audio_terminal_ui_object_valid_43e2ea; add_event_cb 0x4529a8 = audio_uart_page_451740; generic_animation_create/start 0x4694a4/0x4696e2 = _463c68/_463ea6.
  - New 40-entry arrays: 0x20073470 (status objs) and 0x20073510 (status images).
  - New 922 images: 0x79b004, 0x79d080, 0x79c0dc (switch on), 0x79c0c0 (switch off).
  - .data anim descriptor at 0x200032e0.
  - OPEN: the 922 meaning of 0x200769c8 (an int used as width; at 0x467fb8 it is also used for the rubber band), The C comments give 8.4/7.14 addresses, and rammap returned no votes, so this must be confirmed before porting. CONFIRMED from menu_jump_to_item_instant 0x4663c4: 0x200769bc is the menu root ('Menu page not initialized'), 0x200769e0 is item_count, and 0x200769e4 is current_index ('Already at target item'). Root-to-current spans 0x28 in 922 against 0x1c in the C layout, so 922 inserts three words; 0x200769c8 is one of them. At 0x4679fe: 0x200769cc = text width (at least 205) and 0x200769c8 = row width (text width + 84). Both are new 922 cells set by the level builder; 0x200769c4 is also read there.
- 12:42 CST: M4a and the citations verified on build `ax`. ident shows 22 DIFF, the same list. Sim `ax`: DFU_SAME, HCI 924, adv 1, display 2, faults 0. Committed.

## 12:55 CST: stages M4b + M4c (gated, not called yet)
- M4b menu_render_sub_states 0x466ac4 and the row status helper 0x4669e4:
  - Status slot: a 24x24 obj per row at x = row_width - 58, y = (50 - 24)/2, with no bg/border/outline/shadow/pad, and SCROLLABLE and CLICKABLE removed.
  - Per row (child = row - 1): loading==1 on this child shows the 25-frame spinner (period 50, loop) with the delete-event cb 0x466970. loading==2 on this child shows the option icon (node +24 options[st+8], fallback 0x79d080) and sets the label to the translated option key. A switch group shows on 0x79c0dc / off 0x79c0c0. Otherwise the selected child gets the mark 0x79b004.
  - Image opa is 255 on the current row and 32 elsewhere. Log line 2282 fires when creating the spinner fails.
  - New cells: g2_menu_row_width_922 (0x200769c8), g2_menu_row_status_objs_922[40] (0x20073470), g2_menu_row_status_imgs_922[40] (0x20073510).
  - The spinner frame table (stock .data 0x200032e0) is a const C table with the same 25 descriptors as g2_news_loading_frames_20004330. Each frame was matched by pixel content (v22922/imgmatch.py).
  - Four new gated 922 icons were added to ui_image_assets_data.c, and their pixels match ROM.
  - Node struct: +24 options (8-byte {key, icon}), +28 option_count. Sub-state +8 option_index.
- 12:54 CST: M4b verified on build `ay`. ident shows 22 DIFF, the same list. Sim `ay`: DFU_SAME, HCI 924, adv 1, display 2, faults 0.
- M4c:
  - menu_submenu_set_selected_4688ba(node, v): drop the in-flight request (loading=0, +12=+16=0, sel[1]=-1), sel[0]=sel[2]=v, render, apply_pending.
  - menu_submenu_set_switch_4688ee and get_switch_4689bc: same argument checks (switch group, 0 <= idx < child_count, idx < 8), bad-args logs at lines 3324/3354 (level 2, mask 0x08400000), set/clear the bit, switch_mask_orig = mask.
  - Sub-state +12/+16 are now named words.
- 12:59 CST: M4b+M4c verified on build `az`. ident shows 22 DIFF, the same list. Sim `az`: DFU_SAME, HCI 924, adv 1, display 2, faults 0. Committed.
- M4d (menu request begin/report, 2.2.9.22 gated):
  - Sub-state +12 is req_id and +16 is deadline (lv_tick ms).
  - menu_cb_begin_loading_4685ce: rejects at log lines 3219 and 3224. req counter g2_menu_req_922 wraps 0 to 1. It saves sel/switch, sets loading=1 and deadline=tick+timeout, logs at line 3242 (level 3, mask 0x0c800000), renders and returns req.
  - menu_report_result_468720(req, done, value, failed): rejects at log lines 3252 and 3287. Finds the loading sub-state by req and sends a 10-byte msg {2, req LE32, done, value, failed, node_index, child} through RequestDisplayReflash(3, msg, 10, 0).
  - Wrappers 0x46888c, 0x46889a and 0x4688aa. The names report_done/value/failed are inferred.
- 13:06 CST: M4d verified on build `ba`. ident shows 22 DIFF, the same list. Sim `ba`: DFU_SAME, HCI 924, adv 1, display 2, faults 0. Committed.
- M4e (2.2.9.22 gated):
  - menu_sub_state_revert_4685ac: loading=0, sel[0]=sel[2], switch_mask=orig, sel[1]=-1, deadline=0, render, apply_pending.
  - menu_check_deadlines_468a68: a sub-state times out once (int)(now-deadline)>=0.
    - If loading==1, it logs at line 3396 (level 2, mask 0x08400000) and clears req_id. If the node is the open sub-menu (aux 0x200769f8) and view_mode==1, it sets loading=2 and deadline=now+1000 and renders. Otherwise it reverts inline. Then it calls the aux2 callback (0x200769f4), if set, with req.
    - If loading==2, it calls revert. At the end it calls apply_pending.
- 13:12 CST: M4e verified on build `bb`. ident shows 22 DIFF, the same list. Sim `bb`: DFU_SAME, HCI 924, adv 1, display 2, faults 0. Committed.
- Order note: 0x468cc0 (leave the sub-state view and rebuild) and 0x468d8c/0x468d84 (menu refresh tick) call the unported 0x467fb4, 0x4678d4 and 0x467b34. They also use new cells 0x2007738a..0x2007738d, 0x20077394, 0x200769c4, 0x200769e8, 0x200769ec, 0x200769f0, 0x20076a00, 0x20076a08, 0x20076a0c and 0x20076768. They are deferred until the anim-done and level-builder functions are ported.
- M4f (2.2.9.22 gated, not called yet; callers are menu_inject_event, inputEventDataHandler, ui_display_thread_handler, WearDetect, evenhub/navigation/conversate handlers):
  - Cells g2_menu_pending_exit_922 (0x2007738f) and g2_menu_display_off_922 (0x20077390).
  - menu_run_pending_exit_action_468b64 takes the pending action and clears it.
    - Action 1 logs at line 3431, force-deinits the display and sets display_off=1.
    - Action 2 logs at line 3451. On the master it sends input event (6, 15, 0, 500) to peers.
    - Action 3, on the master only, logs at line 3459 and calls AsyncRequestDisplayStartUp(0x111, 0, 0, 300).
    - All three logs are level 3, mask 0x0c000000.
  - 0x468c8a returns display_off. 0x468c92 force-inits the display and clears the flag. 0x468cac clears the flag. These names are inferred.
- 13:18 CST: M4f verified on build `bc`. ident shows 22 DIFF, the same list. Sim `bc`: DFU_SAME, HCI 924, adv 1, display 2, faults 0. Committed.
- Note: v2.2.9.22 menu_page_data.c.o.log shows stale "missing node_fields" errors from an earlier compile, and its mtime keeps getting bumped. The .o is current: g2_menu_builtin_apps is 0x240 = 8 x 0x48 in both the object and the ELF.
- Correction: 0x4693ac is a literal pool, not a function. The real Menu_ui_event_handler is 0x468f2c (__func__ 0x7a2620). The TSV's "Menu_ui_event_handler" at 0x4673ca (Inferred) is menu_build_level_objects.
- M5a (2.2.9.22 gated; nothing calls the builder yet):
  - menu_update_item_styles 0x466716 (in menu_page_navigation.c): the guard is now the content container (0x200769d4), not the frame. It also fades the row's extra image 0x200733d0 (opa 255/80) and its status image 0x20073510 (255/32, only if lv_obj_is_valid).
  - New cells: g2_menu_row_slot_objs_922 (0x20073330), g2_menu_row_extra_imgs_922 (0x200733d0), g2_menu_box_width_922 (0x20076a18).
  - menu_row_slot_create_4668ec(row, x, w): a 40 x item_h slot at x+w-40 with styles zeroed, not scrollable and not clickable.
  - menu_build_level_objects_4673ca(parent): the 8.4 init layout with these changes:
    - The width is rounded up to even and stored in 0x20076a18. The 211 special case is gone.
    - The frame has clip_corner 0. The content logs are gone.
    - The 4 row arrays are memset.
    - A row with no icon gets a hidden 0x0 placeholder and its label at x=16.
    - Every row gets a slot.
    - It logs at line 2783 (level 4, mask 0x11000000).
    - It does not call locale_language_index.
  - Unchanged apart from row stride or log line, so already covered in C: icon_create 0x466868 (stride only) and calc_scroll 0x464594 (line 1183 was already gated).
- 13:26 CST: M5a verified on build `bd`. ident shows 22 DIFF, the same list. Sim `bd`: DFU_SAME, HCI 924, adv 1, display 2, faults 0. Committed.
- M5b (2.2.9.22 gated, not called yet):
  - menu_build_custom_frame_4678d4:
    - The text width is the max over the raw row names, every child name and every translated option key, clamped to 142..205 and stored in 0x200769cc.
    - row_w = (w+84) rounded up to even, stored in 0x200769c8. The root width is row_w+18, also stored in 0x20076a18.
    - It creates the bordered frame 0x200769c4 (x=16 only on the slave, clip_corner 1).
  - menu_build_custom_level_467b34(x): the viewport at (x, 0) in the frame (no clip_corner), then the content, the 4 array memsets and loading_anim_stop.
    - Each row's icon is moved to x=14. The label shows the raw name at x = lead-10 (lead is 60 with an icon, 24 without) with width row_w-60-lead (at least 0).
    - A row with children, or action 0xff4, gets an arrow image (new gated g2_img_dsc_922_79acbc, 24x24 L8, pixels from ROM 0x6d29d0) at row_w-34-w, centred vertically, opa 80, stored in 0x200733d0.
    - Each row gets a slot. Then render_sub_states, layout, scroll, styles, and a log at line 3002 (level 4, mask 0x11800000).
  - New cells: g2_menu_text_width_922 (0x200769cc), g2_menu_custom_frame_922 (0x200769c4).
- 13:33 CST: M5b verified on build `be`. ident shows 22 DIFF, the same list. Sim `be`: DFU_SAME, HCI 924, adv 1, display 2, faults 0. Committed.
- M5c (2.2.9.22 gated, not called yet):
  - New cells: g2_menu_slide_old_list_922 (0x20076a0c, the outgoing viewport, not a timer), g2_menu_sliding_922 (0x2007738a), g2_menu_submenu_index_922 (0x20076a08).
  - 0x467f84 is the slide exec cb (set_x).
  - 0x467f8c is the slide done cb: deletes the old viewport, clears sliding, then process_pending_fifo.
  - menu_slide_level_467fb4(forward): builds the custom level at ±row_w, then runs two 250 ms ease_in_out x anims (the old viewport out to ∓row_w, the new one in to 0, with the done cb).
  - menu_enter_submenu_468094(idx): rejects at log line 3066 if not in the custom view. A switch group with 9 or more children is truncated to 8 (log line 3080, level 1, mask 0x04800000). It sets the submenu index, view_mode=1, 0x20076a00=idx and aux=node, then check_deadlines, fill(children, n, back row), selects row 1 (or 0) and slides forward.
  - Note: 0x20076a00 (C g2_menu_custom_pending_922) is really the top-level row to return to.
- 13:40 CST: M5c verified on build `bf`. ident shows 22 DIFF, the same list. Sim `bf`: DFU_SAME, HCI 924, adv 1, display 2, faults 0. Committed.
- M5d (2.2.9.22 gated; these were the deferred ones, not called yet):
  - menu_leave_submenu_468cc0 (needs view_flag): view_mode=0, loading_anim_stop, aux=0, then fill_custom_top_level under the lock. It reselects the submenu index (clamped) with the 5-row offset rule (<2 → 0; >= count-2 → count-5, at least 0; else idx-2) and slides back.
  - menu_refresh_custom_468d8c:
    - It runs realign. If the root exists and a pending set is waiting, it clears aux and runs check_deadlines.
    - It needs the owner_sid to match the running page id from the page stack.
    - It sets view_flag=1 and rebuilds only if it was off, or view_mode != 0, or custom_active.
    - The rebuild: clean the root, reset the slide and frame cells and view_mode/submenu_index, fill the top level, clear custom_active, select row 0x20076a00, then build_custom_frame and build_custom_level(0).
  - 0x468d84 is a wrapper for 0x468d8c.
- 13:46 CST: M5d verified on build `bg`. ident shows 22 DIFF, the same list. Sim `bg`: DFU_SAME, HCI 924, adv 1, display 2, faults 0. Committed.
- M5e (2.2.9.22 gated, not called yet): menu_consume_nav_intent_4681f8 takes the nav intent (0x2007738e) and clears it.
  - 1 = leave the sub-menu if view_mode==1; otherwise log at line 3115 (level 2, mask 0x08000000).
  - 2 = RequestDisplayStop(3,0,0,0), master only.
- 13:55 CST: M5e verified on build `bh`. ident shows 22 DIFF, the same list. Sim `bh`: DFU_SAME, HCI 924, adv 1, display 2, faults 0. Committed.
- Wiring status: the new Menu_ui_event_handler 0x468f2c can't be wired yet. Its DATA path is Menu_ReflashEventHandler 0x466fcc (changed), which calls menu_inject_event 0x464b9c (changed, 4884 B), menu_apply_result 0x4682bc, menu_key_event_send 0x466e58 (changed, no C), inject_absolute 0x465eb0 and jump_instant 0x4663c4. Its tick path (event 4) needs generic_animation update/get_frame. The plan is to port apply_result, then Reflash and inject_event in stages, and then swap the registry callback under the gate in a single verified stage.
- M6a (2.2.9.22 gated, not called yet; the caller is Menu_ReflashEventHandler): menu_apply_result_4682bc(req, done, err_index, on, parent, child).
  - It finds the LOADING sub-state by req. Failing that, it looks up node_at(parent) → sub_state_get(node, 0) with loading==1 and sel[1]==child, and logs a desync at line 3165 (level 1, mask 0x05000000).
  - If nothing matches it logs "dropped" at line 3171 (level 1, mask 0x04c00000) and returns.
  - done: a switch group sets or clears bit sel[1] (log line 3184); any other node sets sel[0]=sel[1] (log line 3187). Then loading=0, sel[1]=-1, req_id=0, deadline=0.
  - Not done: option_index=err_index, loading=2, deadline=tick+1000, req_id=0 (log line 3198).
  - Then render and apply_pending.
- 14:02 CST: M6a verified on build `bi`. ident shows 22 DIFF, the same list. Sim `bi`: DFU_SAME, HCI 924, adv 1, display 2, faults 0. Committed (menu_page.c only).
- Correction (fix in M6b): 0x2007738a is the menu's existing anim-in-progress flag (C g2_menu_anim_in_progress). menu_focus_change_anim_start 0x464956 sets it, and key_event_send tests it in the same place 8.4 tested 0x20075c51. The separate g2_menu_sliding_922 cell from M5c/M5d is therefore wrong. It is unused so far, and M6b replaces it.
- M6b (build `bj`, 14:07 CST; ident 22 DIFF, same list; sim DFU_SAME, HCI 924, adv 1, display 2, faults 0):
  - menu_page.c: removed the g2_menu_sliding_922 duplicate. slide_level/done_cb now write g2_menu_anim_in_progress (0x2007738a).
  - menu_page_navigation.c, menu_jump_to_item_instant (922 0x4663c4): log lines 1911/1916/1924/1950/1961. Bound is index<0 || index>=count (8.4 rejected only index>count).
  - menu_page_navigation.c, menu_inject_event_absolute (922 0x465eb0): log lines 1772/1778/1784/1790/1814. New tail after the scroll anim starts: if view_flag && view_mode==0, return_row(0x20076a00) = cur. Early returns skip it.
  - menu_page_ui.c, menu_key_event_send (922 0x466e58): when the open sub-state is loading, keys 0x44/0x45/0x46/0x0a are dropped (log line 2339, level 4, mask 0x10400000) and return 0. Down/up/unknown keys return 0 (8.4 left r0 undefined). Verified in `bj` and committed with M6c, because menu_page_ui.c already held the M6c draft.
  - Note: 0x467350 is the key callback (menu_key_handler_463204 analog), not part of reflash. Its logic is unchanged from 8.4: master-only, keys 44/45/0a/48.
- M6c (build `bk`, 14:10 CST; ident 22 DIFF, same list; sim DFU_SAME, HCI 924, adv 1, display 2, faults 0). menu_page_ui.c. LIVE in the 922 build, because the existing 8.4-shaped page callback already calls reflash:
  - menu_key_event_send: see the M6b note.
  - Menu_ReflashEventHandler 0x466fcc..0x467318, full 922 body (#else keeps the 8.4 body). Changes:
    - NULL/len guard.
    - Type 0: needs len>=6 (log line 2510). If animating: fifo, log line 2516. Codes 0a/44/45/46/48 as before, but EXIT leaves the sub-menu when view_flag && view_mode==1 (0x468cc0); otherwise a master sends RequestDisplayStop. Unknown code: log line 2548.
    - Type 1: needs len>=6 (log line 2555). index = le32 data[2..5]; 0xf0 → log line 2566, refresh_custom 0x468d8c, and jump_instant only when view_flag==0.
    - Type 2 (MENU_PKT_ITEM_RESULT): needs len>=7 (log line 2478). apply_result(le32 data[1..4], data[5]!=0, data[6], len>=8&&data[7], len>=10?data[8]:0xff, len>=10?data[9]:0xff).
    - Type 3: needs len>=2. A non-master with a valid loading anim sets the frame to data[1] if it differs.
  - Checked against the 922 listing: compiled .o branch-for-branch vs reflash_922.s. The le32 reads compile to unaligned LDR; CCR.UNALIGN_TRP is clear on this core.
- TSV boundary finding: 922 menu_inject_event starts at 0x464b9c (Reflash and anim-done callbacks BL it) and runs to 0x465eb0 (4884 B). The TSV rows "menu_inject_event 0x464e48" and "FUN_00465444" are mid-function splits with no callers. FUN_004649d0 (0x4649d0..0x464b9c) is a new helper called from inject_event +0x78/+0x2ec, at the up/down wrap sites. ndiff vs 8.4 0x4619c4: v22922/tp/inject_ndiff.txt. Changes seen so far:
  - Up at the first row / down at the last row now wrap (log text "wrap to last/first", level 4, mask 0x10000000) instead of the rubber band.
  - Select switch has extra app-type cases (0xfe8..0xfed range).
  - A page id changed from 3 to 17.
  - Log lines shifted. Not ported yet.
- M7a (builds `bl` + `bm`, 14:19 CST; ident 22 DIFF, same list; sim DFU_SAME, HCI 924, adv 1, display 2, faults 0). menu_page_navigation.c, LIVE in 922:
  - New menu_scroll_to_opposite_end_4649d0(to_last): verified in `bl` on its own. idx = to_last ? count-1 : 0; returns if unchanged; same scroll-window rule. Log line 1332, level 4, mask 0x10c00000, "menu boundary wrap: to %s…" with last/first. 200 ms scroll anim, then restyle, then return_row if view_flag && view_mode==0. It does not set the anim flag (stock).
  - menu_inject_event (922 0x464b9c), part I1 (navigation half):
    - Up on row 0 / down on the last row log "at first item, wrap to last" (line 1400) / "at last item, wrap to first" (line 1453), level 4, mask 0x10000000. They call the wrap helper instead of the rubber band. The 8.4 strings are gated out for 922.
    - Nav log lines +600: 1344/1350/1361/1366/1378/1385/1393/1411/1416/1431/1438/1446. Cancel 1756, unknown 1759.
    - Common tail 0x465e16: return_row = cur if view_flag && view_mode==0, after every case. The not-init/busy early returns skip it. Checked in the compiled .o.
  - NOT YET (I2): the select half (0x465180..0x465d7c, C menu_select_current). Its log lines still carry 8.4 numbers in the 922 build. There is a new ~690 B block at 0x465550..0x465804 (evenhub main/loading page start with ext_app_id) and new app-type switch cases (0xfe8 base). A page id changed 3→17 at 0x465370. Draft input: v22922/tp/inject_922.s, inject_ndiff.txt.
- M7b + M7c (select half of menu_inject_event; `bn` 14:24 CST verified S1 alone, `bo` 14:26 CST verified S1+S2; ident 22 DIFF, same list; sim DFU_SAME, HCI 924, adv 1, display 2, faults 0). Committed together because the S2 draft was already in the file.
  - M7b (S1), existing select paths:
    - Log lines: select 1461; ext-app 1479/1497/1500/1502/1508/1511/1513; launch "already running" 1610/1631/1651/1672; dashboard 1712.
    - All 9 menu-close input events pass 17 instead of 3 (MENU_CLOSE_ARG).
    - ndiff shows no other changes in those paths (literal pools moved only).
  - M7c (S2), new action ids:
    - 0xff0 CUSTOM: children && child_count → enter_submenu(cur) (log line 1533). No on_select → log line 1557 (level 2). In a sub-state view on a non-switch node, if a sub-state exists, isn't loading, and sel[0]==cur-1 → "already checked" (log line 1545). Otherwise log "leaf select" (line 1550), nav-intent=0, on_select(+0x38 arg, row_slot_objs[cur]), consume_nav_intent.
    - 0xff1 BACK → leave_submenu (log line 1563).
    - 0xff2 display off / 0xff3 close app / 0xff4 brightness → pending_exit = 1/2/3 (log lines 1571/1592/1582); a master sends RequestDisplayStop(3).
    - Item +0x34/+0x38 (node_word16/20) are on_select/arg.
  - menu_inject_event 922 is now fully ported.
- M8 (build `bp`, sims done 15:07 CST; ident 22 DIFF, same list; sim DFU_SAME, HCI 924, adv 1, display 2, faults 0; display packets byte-identical to `bo`). Page callback wired to the 922 shape (0x468f2c). LIVE in the 922 build:
  - menu_page.c: scroll_anim_complete_cb log lines gated (0x204→0x4aa, 0x20c→0x4b2).
  - menu_page_ui.c: the 8.4 menu_page_init/exit/callback and their init-only strings are under #if !922. New 922 block:
    - menu_page_init_922(parent): log line 3625; display_off=0; mutex lock; top_sid from page_stack_current_45f6b4(handle) (−1 if none); view_flag = owner && owner==top_sid. Custom items (log line 3645) → fill_custom_top_level(nodes, count, hide), custom_active=0; else default (3649, 8 builtin) or ext (3653). Unlock; reset view_mode/submenu/old_list/custom_frame/anim flag. Root 0x110×0x120, black, no border/pad/radius, scrollbar off, flags +0x50000 −0x2004. cur=off=0. view_flag → custom frame + custom_level(0); else build_level_objects(root) + set_width(box_w). ctx+4 = root.
    - menu_page_tick_922 (event KEY=4): with a valid loading anim, if a sub-state is loading, update it; a master sends reflash {3, frame} when frame>=1 && (frame+1)&3==0; otherwise log line 3722 and stop the anim. Always check_deadlines.
    - menu_page_exit_922: log line 3728; stop anim; aux=0; anim flag=0; content/list anim_delete + set_y 0 (log line 3740); fifo reset; resume anim time; clear view_mode/submenu/view_flag/custom_frame/old_list; run_pending_exit_action.
    - Callback dispatch INIT/DATA/KEY/EXIT checked against v22922/tp/ui_468f2c.s.
  - Sim note: the boot sims show no menu traffic, so they don't exercise the new init. A hook run (renode/bphook-match.resc: callback 0x4df854, build_level_objects 0x4deef4, reflash 0x4debc0) is in progress to confirm whether the menu page is reached at boot.
- 15:11 CST, M8 sim check (control run renode/bpctl-match.resc on `bp`, log renode/bpctl-match.log): control breakpoints fire (vTaskStartScheduler once, xTaskCreate 6x, via self.Log), but the menu page callback 0x4df854, build_level_objects 0x4deef4 and reflash 0x4debc0 never run in 8 s, and g2_menu_item_count / g2_menu_list_obj / g2_menu_page_mutex are still 0 at the end. The menu page is not reached at boot. adv 1, faults 0.
  - Injecting menu events in Renode is not practical for the bar: opening the page needs a phone/touch request through the page manager on the UI task with LVGL up, and there is no stock-922 reference run to compare frames against. So the menu framework (M1..M8: page init/tick/exit, Menu_ReflashEventHandler, menu_inject_event incl. select half, inject_absolute, jump_instant, key_event_send, apply_result, custom tree) is listed as SIM-UNTESTABLE for the 2.2.9.22 tag. It is verified by per-instruction comparison of the compiled objects only.
- 15:12 CST, select half of menu_inject_event (0x465180..0x465d7c) confirmed fully ported. The action switch at 0x465240 reads item+0x24: 1→0x465c68, 2→0x465934, 3→0x465a06, 4→0x465ad6, 5→0x465bac, 6→0x465c88, 7→0x465ca8, 8→0x465d3c, 0xff0→0x4655fa (CUSTOM), 0xff1→0x4657a2 (BACK), 0xff2→0x4657fc, 0xff3→0x4658c0, 0xff4→0x46585e, 0xffe→ext app (line 1479). The "0xfe8" seen earlier is only the subtract constant for the 0xff0 base (no 0xfe8..0xfed actions). The block 0x465500..0x4655fa is the ext-app evenhub main-page path (lines 1511/1513), unchanged from 8.4 except for line numbers (M7b). Cases 1..8 and 0xffe: M7b. 0xff0..0xff4: M7c.

## 15:18 CST: ring features (2.2.9.22)
- Ring feature map (added spans, by log function names; full list build/ws-app-20261122/v22922/tp/added_names.txt):
  - 0x47DFE4 (3672 B, ux_system.c): APP_RingConnResultNotify 0x47dfe4, APP_RingConnResultResetRxSeq 0x47e110, APP_RingConnResultOnRelay 0x47e176, RPC_RingSwitchDiscReceiptToPeer, RPC_RingUnpairReqToMaster, RPC_SyncRingStatusWithPeer.
  - 0x4D1830 (70 B, pb_service_pair_mgr.c): relayed ring connect result, event 0xbb with hdr.param 1.
  - _bleSlaveProcMsg (new body 0x471F5E) case 0xbb: param 1 → deliver Impl(code) if slave cb+0x54 (line 1070) else drop (1073); param 0 → 12-byte record {type 0/1/2 (code 0 / other / 90), code, ringId[6] via 0x4b1fe4, [8]=0x4b27d6()} → APP_RingConnResultNotify. Depends on the _bleSlaveProcMsg 922 port (not done; its log lines are still 2.2.7.14 numbers).
  - Master side: RING_ConnectPolicyResetRingConnectInfoThrottle 0x4ACEB6; ring touch/stall/storm watchdog 0x4AD1C0 (3924 B); _ringConnOpenCommon 0x4AED10; APP_MasterOnPeerRingUnpairReq 0x4B1C7C; APP_MasterPublishRingLinkReadyEvt 0x4B2F10; _switchHandoffTimeoutEvt + APP_MasterSwitchOnOldLegDisc 0x4B3020; _bleRingReceiveData 0x4DA05C. Plus UX handler ids 8 (switch disc receipt) and 9 (peer ring unpair).
- R1 (build `bq`, 15:16 CST; ident 22 DIFF, same list; sim DFU_SAME, HCI 924, adv 1, display 2, faults 0):
  - display_ble_ota_status.c (ux_system.c 922 block): relay rx cells valid 0x20077409 / last seq 0x200772ba; APP_RingConnResultResetRxSeq 0x47e110: critical {read valid+last, clear both}; if it was valid, log line 250 level 3 "[RINGNOTI] peer rebooted, reset rx seq (was %d)", compact 0x0c400000.
  - system_monitor.c: calls it right after the peer-reboot log (stock 0x59bee0). Compiled body checked instruction by instruction against 0x47e110 (crit, ldrb/ldrh, strb/strh 0, exit, log args, tail-call compact).
- R2a (build `br`, 15:21 CST; ident 22 DIFF, same list; sim DFU_SAME, HCI 924, adv 1, display 2, faults 0; OTAPOINTER_AFTER_8S 0x00000000 — paired.sh printed it blank only because a Renode warning line split the "OTAPOINTER_AFTER_8S:" label in the log). Ring relay receive side:
  - display_ble_ota_status.c: APP_RingConnResultOnRelay 0x47e176 (NULL → -1; critical: read last, accept if !valid or (int16)(seq-last) >= 1, then valid=1, last=seq; reject → line 284 level 2 "[RINGNOTI] stale/dup relay seq=%d (last=%d), drop", compact 0x08800000, return 1; accept → return deliver(record[1])).
  - display_ble_master_connect_callbacks.c (pb_service_pair_mgr.c): ring_conn_result_relay_deliver_4d1830 = event 0xbb, hdr.param 1, +8 = code, to the ble cb handler (+0x56); -1 when no handler or alloc fails.
  - ux_system_status_sync.c: id 7 (SYSTEM_RING_CONN_RESULT_RELAY_ID, stock 0x47ed06): len >= 18 && peer_role == own role → OnRelay(msg+6).
  - All three checked instruction by instruction in the link (tail call to the deliver helper replaces stock bl+return; ldrh+sxth compare equals stock ldrsh).
  - LIVE but incomplete: the event 0xbb param 1 branch in _bleSlaveProcMsg (deliver on the phone leg, lines 1070/1073) is not ported, so our slave handler still treats a relayed result like a local one (Impl(code) when connId != 0). Sender side (APP_RingConnResultNotify 0x47dfe4) next.
- R2b (build `bs`, 15:29 CST; ident 22 DIFF, same list; sim DFU_SAME, HCI 924, adv 1, display 2, faults 0; link .bin byte-identical to `br`, since nothing calls it yet). display_ble_ota_status.c: APP_RingConnResultNotify 0x47dfe4. NULL → -1. Phone on this leg (profile_get_conn_state_byte, 0x4745c4) → return Impl(code). Otherwise tx seq++ (RAM 0x200772b8) into record+10; 20-byte packet from template ROM 0x7ae32c {07 00 0c 00, 0…}, [4]=role, [5]=role==1?2:1, [6..17]=record. Log line 205 level 3 (type, code, seq), compact 0x0cc00000. Send 0x103 with 18 bytes; failure → line 221 level 1 (ret, type, code), compact 0x04c00000, return -1. Compiled .o checked instruction by instruction against 0x47dfe4.
- R2c (build `bt`, 15:34 CST; ident 22 DIFF, same list; sim DFU_SAME, HCI 924, adv 1, display 2, faults 0). display_ble_slave_proc_msg.c (_bleSlaveProcMsg, C audio_ble_adv_message_preprocess), event 0xbb only:
  - 922 case 0xbb 0x473b9c has no connId gate (its "connId is 0" string is gone). It logs line 1066 level 4 "connRet = %d", compact 0x10400000. hdr.param 1 (relayed): conn_id() != 0 → line 1070 level 3 "[RINGNOTI] relay via phone-leg deliver", compact 0x0c400000, Impl(code); else line 1073 level 2 "… no phone on this leg, drop", compact 0x08400000. hdr.param 0 (local): 12-byte record zeroed, [0] = 0 if code 0 / 2 if code 90 / 1 otherwise, [1] = code, [8] = 0x4b27d6() (RAM 0x20077301), ringId via target_addr_copy(rec+2, 0) (0x4b1fe4), then APP_RingConnResultNotify(rec).
  - 0xba keeps the shared old code; the 0xbb branches inside it are #if !922. Compiled code checked against 0x473b9c..0x473cfe.
  - RAM 0x20077301 (audio_ble_master_ring_link_state_922) is written only by master ring-switch code that is not ported yet (0x4b1890, 0x4b2cc4, 0x4b381e), so record[8] is always 0 for now.
  - The rest of _bleSlaveProcMsg still has 2.2.7.14 log line numbers (the full 922 port of this new-body function is still open).
- Ring relay (RINGNOTI) is now wired end to end: local result → Notify → phone, or peer id 7 → OnRelay → 0xbb param 1 → phone leg; reset on peer reboot. Still open for the ring features: UX ids 8/9 (APP_MasterSwitchOnOldLegDisc 0x4b3108, APP_MasterOnPeerRingUnpairReq 0x4b1c7c), the ring switch/handoff state (0x20077301 writers, _switchHandoffTimeoutEvt), the touch/stall/storm watchdog 0x4AD1C0, _ringConnOpenCommon 0x4AED10, RING_ConnectPolicyResetRingConnectInfoThrottle 0x4ACEB6, APP_MasterPublishRingLinkReadyEvt 0x4B2F10, _bleRingReceiveData 0x4DA05C, and the RPC_RingSwitchDiscReceiptToPeer / RPC_RingUnpairReqToMaster / RPC_SyncRingStatusWithPeer senders in 0x47DFE4.
- R3 (build `bu`, 15:44 CST; ident 22 DIFF, same list; sim DFU_SAME, HCI 924, adv 1, display 2, faults 0). Peer RPC senders (ux_system.c, 922 block of display_ble_ota_status.c), not called yet (callers are master ring-switch / unpair code 0x4b02c2 and 0x4b377a):
  - RPC_RingSwitchDiscReceiptToPeer 0x47e222(txId, ringId): id 8 template ROM 0x7b3c24 {08 00 08 00}, [4]=role, [5]=role==1?2:1, +6 txId, +8 ringId[6]; line 302 level 3, compact 0x0c400000; send 0x103 14 B; failure line 311 level 1 (ret, txId), compact 0x04800000.
  - RPC_RingUnpairReqToMaster 0x47e308(ringId, flag): id 9 template ROM 0x7b3c34 {09 00 08 00 00 01}, [4]=role, [12]=flag!=0; returns if role==1 or ringId NULL; +6 ringId; send 0x103 14 B; failure line 333 level 1, compact 0x04000000.
  - RPC_SyncRingStatusWithPeer (0x47edd0..0x47ee34, C audio_uart_service_prepare6): only the log line changed, 0xfd → 549 (gated). The functions.tsv row for it (new 0x485778) is a wrong match.
  - Both senders' .o checked instruction by instruction (templates fold into constant stores).
- app_ble_central.c status: 32 changed functions in 0x4AC000..0x4B4000 plus _masterProcMsg (new body 0x4AF5F4) and the added spans listed above. ndiffs vs 8.4 in build/ws-app-20261122/v22922/tp/central/*.ndiff. The 922 ring link machinery adds state cells 0x200772ff (link state, names via 0x4ad038), 0x20077301 (switch state), 0x20077305/0x20077306, and _masterProcMsg events 0xc4/0xc5/0xc8/0xc9 (touch watchdog 0x4adf28/0x4ad4f8/0x4ad664/0x4ad918) and 0xc7 (peer unpair req: master role && ring mac set; ringId vs 0x48662c()+12, mismatch line 2404; then APP_MasterCleanupRingUnpair 0x4b3780(flag ? id : NULL)).

### 2026-12-04 15:56 CST — R4 central line-only moves (build bv)
- APP_MasterClearRingConnectFailureNotifyAfterRetry (922 line 2568), APP_MasterUnpairConnIdEvent (922 line 2843),
  APP_MasterRingMacIsSet (922 lines 3770/3771/3776): pure line-constant hunks (tp/central/classes.txt), gated with
  G2_FW_SINCE and checked in the link disassembly (0x474404, 0x4e422e, 0x48d56e/0x48d5d6/0x48d664).
- Bar: ident-bv SAME 22; sim bv DFU_SAME, HCI 924, adv 1, display 2, faults 0. Earlier versions build rc=0.
- Finding: 922 storm check 0x4AD1C0 is called from ~50 sites across app_ble_central.c (it counts suppressed logs while
  a connect-failure storm is active), so most remaining "OTHER" central hunks are storm gates around logs. The storm
  ENTER/summary/EXIT emitters call 0x43d2ca (= 0x43d23a(0), the 922 compress-log flush kick, 5000 ms rate limit),
  which has no C yet; it is part of the open compress-log flush rework.

### 2026-12-04 16:00 CST — R5a storm state core (build bw, same commit as R4)
- app_ble_central_events.c (922 only): state struct g2_ble_storm_922 (RAM 0x20075790, 40 B, layout in source),
  ble_storm_note_suppressed_4ad1c0, ble_storm_active_4ad1ee, ble_storm_record_reason_4ad1f6, ble_storm_take_4ad3e6,
  ble_storm_generation_is_4ad40e, ble_master_post_evt_c5_4ad4d0. Each checked line by line against dlit 922.
- No callers yet, so the linker drops them: bw link bin is byte-identical to bv (cmp), so the bv bar holds.
- Open in the span: emitters 0x4ad29e/0x4ad304/0x4ad432/0x4ad4a8 (need the 0x43d2ca flush kick), 0x4ad4f8 (0xc5
  handler), 0x4ad61c, 0x4ad808, 0x4ad918, 0x4add94, 0x4ade00, 0x4ade0e, 0x4ade8c, 0x4adf28; plus the ~50 caller sites.

### 2026-12-04 16:02 CST — R5b connect-info throttle reset (build bx)
- RING_ConnectPolicyResetRingConnectInfoThrottle (922 0x4ACEB6) takes a uint8_t quiet flag in 2.2.9.22: when set,
  both logs are skipped; the deadline cell is cleared either way; line 0xff -> 0x104 (level 3, compact 0x0c000000).
- Callers wired per stock: PB_RxDisconnectInfo passes 0 (0x4d1baa..0x4d1bac, after the NULL fault as before);
  _masterProcMsg DM_CONN_CLOSE_IND master path passes ble_storm_active_4ad1ee() (0x4afef0..0x4afef6, after the RSSI
  timer removal, same spot as before). Earlier versions keep the (void) form. Link checked: cbnz r0 skip, #260, both call sites.
- Storm state is never entered yet (ENTER path unported), so the quiet flag is 0 in practice, the same as stock with no storm.
- Compress-log flush rework scoped (needed by the storm emitters): 922 0x43d1da, 0x43d20c (timer re-arm or flag-2 kick),
  0x43d228, 0x43d23a (request seq 0x200765f4, urgent seq 0x200765fc, 5000 ms limit on 0x20076600, pending 0x2007733a),
  0x43d2ca/0x43d2d4 (kick normal/urgent), 0x43d2de (wait for synced seq 0x200765f8 on semaphore 0x20076608),
  0x43d360, 0x43d370 (sync-result bookkeeping, tail-write failure latch 0x2007733b/0x2007733c, "[CLOG] flush tail write
  failed, latched"), 0x43d45c (sync worker step), 0x43d534; compressed_log_output 0x43cff4/0x43d090 changes (kick after
  write). Its own stage (L1) before the storm emitters.
- Bar (bx): ident-bx SAME 22; sim bx DFU_SAME, HCI 924, adv 1, display 2, faults 0.

### 2026-12-04 16:05 CST — R5c link-ready line moves (build by)
- APP_MasterPublishRingLinkReady (C audio_uart_ring_publish_link_ready_4a271e): ndiff vs 922 0x4b2dae shows only line
  moves 0x5c3->3349, 0x5c7->3353, 0x5d6->3375 and one inserted `bl 0x4ad4d0` (post EVEN_MASTER 0xc5) after
  0x4b12a0(3). Lines gated and found in the link (0x48e632/0x48e698/0x48e702).
- The 0xc5 post is NOT wired yet: its handler is _ringStallArmOnBleTask 0x4ad4f8 (lines 657/681, needs link-state
  names 0x4ad038, stall timer 0x20075f14 event 0xc4 -> check 0x4adf28, cells 0x2007652c/0x20077308/0x20077309/
  0x20076530/0x20076534, thresh 45000 ms, check 10000 ms). Posting it to the 8.4-based _masterProcMsg would be
  half-wired, so it lands with the stall-watchdog stage (W1).
- Bar (by): ident-by SAME 22; sim by DFU_SAME, HCI 924, adv 1, display 2, faults 0.

### 2026-12-04 16:08 CST — next ring stages (plan, nothing half-wired in tree)
- S1 link-state rework: 922 _SetRingLinkState 0x4AD0A4 takes a reason CODE (u8, names via table ROM 0x71eb9c, 17
  entries, 0x4ad080) instead of a string; state names 0x4ad038 (IDLE, OPENING, CONNECTED, LOCAL_DISCONNECTING,
  SWITCH_DISCONNECTING, CANCELLING, UNPAIRING); lines 282/312; going to 0/1 (or 5 when 0x200772f7==0) during a storm
  sets the state silently. Every caller (C audio_ble_set_ring_link_state users) needs its 922 reason code.
- L1 compress-log flush rework (scoped above), then W1 stall watchdog (0xc4/0xc5: 0x4ad4f8 arm, 0x4adf28 check,
  0x4ade0e disarm at conn close) + storm ENTER/EXIT/summary emitters, then the 0xc5 post in link-ready.
- Then retry rework (TryReconnectRingByScene, _masterConnectEventRetry, APP_BleSceneRetryReset 0x4b23b8,
  0x200772fa), peer ids 8/9 + master receivers, switch/handoff + 0x20077301 writers, _ringConnOpenCommon,
  _bleRingReceiveData, then the remaining _masterProcMsg events.
- S1 detail: reason codes 0 connect-open, 1 connect-open-fail, 2 conn-open-ind, 3 unpair-close, 4 local-disconnect-close,
  5 switch-disconnect-close, 6 cancel-close, 7 abnormal-close, 8 evt-unpair, 9 evt-by-local, 10 evt-connect-cancel,
  11 handler-init, 12 dominant-disconnect, 13 dominant-idle, 14 unpair-cleanup-disc, 15 unpair-cleanup-idle,
  16 retarget-close. Stock 922 has 17 call sites of 0x4ad0a4; C has 5 callers of audio_ble_set_ring_link_state
  (the other sites are in unported 922 code: switch/unpair cleanup/dominant/retarget).

### 2026-12-04 16:12 CST — S1 link-state reason codes (build bz)
- New header ble/ble-ring/ble_ring_link_reason.h: reason enum (17 codes, ROM table 0x71eb9c) and
  RING_LINK_REASON(code, text), which gives the code in 2.2.9.22 and the old string before it.
- display_ble_ring_link_state.c (922): _ringLinkReasonName 0x4AD080 ("?" fallback, ROM 0x4ad300) and _SetRingLinkState
  0x4AD0A4: stay log level 4 line 282 "stay %s reason=%s" (compact 0x10800000); change log level 3 line 312
  "%u -> %u reason=%u" (compact 0x0cc00000); going to IDLE/OPENING, or CANCELLING with cancel intent 0, while
  ble_storm_note_suppressed_4ad1c0() is set stores the state silently. Cell ble_master_cancel_intent_922 (RAM 0x200772f7)
  added; its writers (CONNECT_CANCEL intent, cleared on close) come with the _masterProcMsg port, so it reads 0 for now.
- Callers switched to codes, each matched to the stock call site's r1: _masterConnect open 0 / open fail 1 (922 has these
  in _ringConnOpenCommon 0x4aeeea/0x4af12e and _masterConnect 0x4af2ce), CONN_OPEN_IND 2, close paths 3/4/5/6/7,
  DISCONNECT_EVT unpair 8 / by-local 9, CONNECT_CANCEL 10, handler init 11, dominant hand 12/13, unpair cleanup 14/15.
  Code 16 (retarget-close, 0x4b032c) has no C caller yet. Link checked: r1 values at the call sites, #282/#312, storm call.
- Bar (bz): ident-bz SAME 22; sim bz DFU_SAME, HCI 924, adv 1, display 2, faults 0.

### 2026-12-04 16:19 CST — L1a compress-log flush helpers (build ca)
- compress_log_core.c (922 only), checked function by function against dlit 922: cells for the flush pipeline
  (request/synced/urgent seq 0x200765f4/f8/fc, last flush tick 0x20076600, failed seq 0x20076604, synced semaphore
  0x20076608, one-shot timer 0x2007660c, owner/tail-log task 0x20076610/14, periodic tick 0x20076618, pending/fail
  count/latched 0x2007733a/3b/3c); ring_distance 0x43c9a8, consume 0x43c9b6, peek 0x43ca02, peek_any 0x43cac2,
  timer kick 0x43d20c, timer callback 0x43d228, request 0x43d23a, kick 0x43d2ca, urgent kick 0x43d2d4,
  wait 0x43d2de, flush-and-wait 0x43d360. Not wired yet, so the linker drops the functions (the cells remain in .bss).
- Bar (ca): ident-ca SAME 22; sim ca DFU_SAME, HCI 924, adv 1, display 2, faults 0.
- L1b (wiring) scope, all 922-gated: init 0x43c7cc (log mutex + consumer mutex 0x200765f0, binary semaphore,
  timer with callback 0x43d228; failures trap), drain 0x43d0f6/drain_owned 0x43d1da, commit 0x43d370 (latch log
  "[CLOG] flush tail write failed, latched: target=%u flushed=%u", compact 0x04800000), step 0x43d45c,
  svc sync 0x43d534 (consumer mutex, line 1056 "synced %u bytes"), force sync 0x43d63e (returns 0/1/2; lines
  1079/1083/1088), compress_log_sync_to_files 0x4439e4 returning bytes written, ring write returns 1 when written and
  wakes the log task only when both 0x444ff8 and 0x44ac94 are 0 (8.4 woke when either was 0), encoder returns
  bit0 written | bit1 (category < 2 && flags & 1), compressed_log_output = 0x43cff4 (drop logs from the draining task
  0x20076610; kick normal when result == 3 and the caller is not 0x20076614), urgent entry 0x43d090 (kick urgent when
  written), elog thread 0x44b3aa (clear each flag before its handler; KV-write runs a pending sync first; line 1058).

### 2026-12-04 16:25 CST — L1b compress-log file port rewrite (build cb)
- compress_log_port.c (922; the 2.2.8.4 bodies are kept under #if !922): manager_save 0x44385c (checks the close
  result), manager_load 0x443768 (also clears the pad byte on a bad record; pad 0xA5 = rotate after OTA: with
  no files just clear it, otherwise rotate and restore the record if that fails), header 0x4438ba (no logs any
  more), rotate 0x443906 (returns 0/-1; removes the new file if its header or close fails), new
  compress_log_manager_mark_rotate_4439ae, compress_log_sync_to_files 0x4439e4 (returns bytes committed; reopens
  with w+b when the offset is 0; removes a freshly created file on seek/write/close failure; rolls the offset back if
  the manager save fails; the "[SYNC] <<< sync_to_files done" log is gone). Each branch checked against dlit 922.
- The 2.2.8.4-shaped consumer (svc_compress_log_sync_to_files) still calls it and ignores the return value until L1c.
- Bar (cb): ident-cb SAME 22; sim cb DFU_SAME, HCI 924, adv 1, display 2, faults 0.
- L1c also has to cover the flush-and-wait callers: 0x43d2de/0x43d360 from 0x4c652a/0x4c6532/0x4cbc5e/0x559512,
  the urgent entry 0x43d090 from 12 sites (0x4c6520, 0x4cbdce..0x4cc11e incl. GPIO0_607F_IRQHandler), kicks from
  0x559506/0x4c8310, and svc_compress_log_mark_rotate_after_ota 0x43c872 (caller 0x44662e, OTA path).

### 2026-12-04 16:36 CST — L1c compress-log consumer + producers (build cc)
- compress_log_core.c (922; the 2.2.8.4 init/read/get_all/sync/force bodies and their strings kept under #if !922):
  compress_log_mutex_init 0x43c7cc (log mutex, consumer mutex 0x200765f0, binary semaphore, one-shot timer 0x43d228;
  each failure traps), drain 0x43d0f6, drain_owned 0x43d1da (sets the owner task 0x20076610), commit 0x43d370 (8 KB
  tail drain, synced seq + semaphore give, or the latched "[CLOG] flush tail write failed" log), step 0x43d45c,
  svc_compress_log_sync_to_files 0x43d534 (line 1056; 10 s periodic step), svc_compress_log_force_sync_to_files 0x43d63e
  (returns 0 ok / 1 busy / 2 failed; lines 1079/1083/1088).
- emit.c: ring write 0x43cb64 returns 1 when queued; wakes the log task only when both 0x444ff8 and 0x44ac94 are 0.
- format.c: encoder 0x43ccaa returns 0 (filtered / not queued) or 1 | 2 (category < 2 and flags bit 0).
- compressed.c: compressed_log_output = 0x43cff4 (drops logs from the draining task; result 3 from a task other than
  the tail-log task requests a normal flush).
- elog_async_handler_thread.c: 0x44b3aa (each flag cleared before its handler; KV write serves a pending sync first;
  line 1058).
- logger_setting_handler.c app_file_list: up to 3 force-sync attempts 200 ms apart while busy, then level 2 line 328
  "force sync incomplete (ret=%u)" (compact 0x08400000), as stock 0x45c12a. The other line numbers of
  loggerSetting_common_data_handler are still the 2.2.8.4 values (handler line-move stage still open).
- compress_log_core's 922 kicks call the existing audio_log_transport_wake (= 0x44b4b4, sets event flag 2).
- Link checked: compressed_log_output, elog thread call order, flag constants, lines.
- Bar (cc): ident-cc SAME 22; sim cc DFU_SAME, HCI 924, adv 1, display 2, faults 0 (sim bin = link bin).
- Still open (L1d): urgent entry 0x43d090 and its 12 sites, flush-and-wait callers 0x4c652a/0x4c6532/0x4cbc5e/0x559512,
  kicks 0x559506/0x4c8310, svc_compress_log_mark_rotate_after_ota 0x43c872 (OTA caller 0x44662e).

### 2026-12-04 16:49 CST — L1d mark-rotate-after-OTA + urgent log entry (build cd)
- compress_log_core.c: svc_compress_log_mark_rotate_after_ota 0x43c872 (level 1 lines 140 not ready / 147 mutex
  timeout / 161 save failed, 3 attempts 50 ms apart, 0 / -1).
- ota_service_export.c: ota_trace_elapsed_444976 = 922 _evenOtaTpSuccess 0x4465fe now marks the rotate after a
  firmware OTA (file type 0) and logs level 1 line 460 on failure (compact 0x04000000).
- compressed.c: compressed_log_output_urgent_43d090 (no draining-task check; a queued record requests an urgent flush,
  returns its sequence). No C caller yet: all 12 stock sites are in 922-new code: the EM9305 DFU retry loop 0x4c6454
  (success log then wait(seq, 200) or flush_and_wait(200), then reset) and the boot/shutdown trace block
  0x4cba08..0x4cc214 (GPIO0_607F_IRQHandler, wait helper 0x4cbc3a on RAM 0x20076e10). Other flush users also live in
  922-new code: APP_BootReplayBanner BOD replay 0x5594c0 (kick + wait 300) and a tracepoint path 0x4c8310 (kick).
  These are their own feature stages (EM9305 DFU retry, power trace, BOD replay), not part of the log port.
- Bar (cd): ident-cd SAME 22; sim cd DFU_SAME, HCI 924, adv 1, display 2, faults 0 (sim bin = link bin).

### 2026-12-04 16:51 CST — logger handler line moves (build ce)
- logger_setting_handler.c: 922 moved every log from logger_setting.c line 310 on by +24 (ndiff of
  loggerSetting_common_data_handler 0x459604 -> 0x45bcc4: the force-sync retry insert plus 31 line literals,
  nothing else apart from pools). LS_LINE(n) = G2_FW_SINCE(2, 2, 9, 22, n + 24, n) on those 31 sites (incl.
  decode_request 0x1db -> 499 and simplify_log_filename 538 -> 562); lines up to 301 unchanged. Every site checked
  against the stock literal; link: handler literals 301, 328, 334..551 = stock set, simplify 562.
  Helper v22922/extlines.py pairs ext-log (format, line) between 2.2.8.4 and 922.
- Bar (ce): ident-ce SAME 22; sim ce DFU_SAME, HCI 924, adv 1, display 2, faults 0 (sim bin = link bin).
- Correction to the L1d note: the 11 urgent-log sites 0x4cbdce..0x4cc11e are the 922 ble_diag BT recovery logs
  ("[bt.recov][RECOV] begin/secondary/done ...", src cmd_timeout / spi_err / hw_err / manual / radio_boot), in the
  relocated ble_diag unit 0x4cba08.. (inc32 0x4cba46, role_of 0x4cba56; role counters RAM 0x20075264 now 28 bytes per
  role). That unit is a separate stage (D1), needed by W1 too: the stall tick calls 0x4ccc38(2) (role counter +20).

### 2026-12-04 16:56 CST — W1a ring stall watchdog, STILL PARTIAL (build cf)
- app_ble_central_events.c (922): WSF timer 0x20075f14 (event 0xc4, handler from ctx +0x56), cells last-rx tick
  0x2007652c, stalled-since 0x20076530, miss rounds 0x20076534, armed 0x20077308, stalled 0x20077309.
  _ringStallArmOnBleTask 0x4ad4f8 (needs ctx conn and link state CONNECTED, else level 3 line 657 "arm skipped (stale)";
  re-arm refreshes the rx tick; first arm: 10 s timer + line 681 "armed (thresh=45000 check=10000)"),
  _ringStallDisarm 0x4ade0e (line 932), _ringStallOnRx 0x4ade8c (status 0x71 ignored; recovery line 950 + flush kick),
  _ringStallTick 0x4adf28 (age >= 45 s: miss++, first one logs level 2 line 975 + flush kick; re-starts the timer).
- Wired: _masterProcMsg cases 0xc4 -> tick, 0xc5 -> arm (stock 0x4af688/0x4af68e); master_gatt_value_rsp calls
  _ringStallOnRx(status) first (0x4af3c2); DM_CONN_CLOSE_IND disarms after the throttle reset (0x4aff0c);
  APP_MasterPublishRingLinkReady posts 0xc5 after the link event (0x4b2ea6).
- Link checked: timer +10 = 0xc4, +12 = handler id, 45000/10000, lines, tail calls from _masterProcMsg.
- Open (why PARTIAL): the stall tick also bumps the 922 bt-diag role counter (0x4ccc38(2), role struct RAM
  0x20075264, 28 B) before the kick; that needs D1 (922 tp_bt_diag unit 0x4cba08..). master_gatt_value_rsp's other
  922 additions (0x4c846e, 0x4c831e/0x4c842e GATT rx tracepoints, 0x4cccb8 diag) are D1 too.
- Bar (cf): ident-cf SAME 22; sim cf DFU_SAME, HCI 924, adv 1, display 2, faults 0 (sim bin = link bin).

### 2026-12-04 17:00 CST — W1b storm emitters + _masterConnectEventRetry rework (build cg)
- Storm struct: +2 is fail_rounds (u16, was pad), +36 is the last summary tick (was pad36).
- app_ble_central_events.c (922): ble_storm_note_failure_4adffc (fail_rounds++, last tick, retryCnt; 10 rounds
  enter: first/summary tick, attempts/suppressed cleared; active: attempts++, reason counted, summary every 300 s;
  logs only while the generation read under the lock is current — stock reads it on every path), ENTER 0x4ad29e
  (level 2 line 525), summary 0x4ad304 (line 553; rv = reasons, rc = 8-bit saturated counts, slot 3 = 0xff when
  reasons overflowed), _stormEmitExit 0x4ad432 (line 596, by=NULL -> ""), ble_storm_exit_4ad4a8 (take + exit),
  APP_BleReconnRetryReset 0x4b2328 (line 3013 unless a storm is active).
- _masterConnectEventRetry = 922 0x4b15a4: storm note first; 0x3e -> retry reset + line 2635 + 2 s; else
  retryCnt++, "[RECONN] retry=%d" line 2642, "nextInterval = %u ms" line 2646 (now always 2000), each log skipped
  (and counted) while a storm is active. Link checked (calls, lines, 2000, 300000, 10).
- Not yet wired (callers in unported 922 code): ble_storm_exit_4ad4a8 ("[RECONN] stop -> idle" 0x4b260c),
  _stormEmitExit "target-change" in APP_MasterSetTargetAddrName 0x4b1ecc, note_failure from _ringConnOpenCommon
  0x4af126 and the abnormal-close tail 0x4b0454; the other 8 APP_BleReconnRetryReset callers (_masterConnect 0x4af220,
  0x4af996, 0x4b0196/0x4b0210/0x4b02a0/0x4b031c, 0x4b223e, APP_MasterSysStartTryConnectRing 0x4b2c38) still zero the
  count directly in C.
- Bar (cg): ident-cg SAME 22; sim cg DFU_SAME, HCI 924, adv 1, display 2, faults 0 (sim bin = link bin).

### 2026-12-04 17:03 CST — APP_MasterResetRetryConnectCnt 922 (build ch)
- display_ble_master_connect_state_children.c: 922 0x4b21e0 logs line 2991 only when no storm is active (counted as
  suppressed otherwise) and resets through APP_BleReconnRetryReset (which logs line 3013 itself). Uses
  audio_log_flags (stock 0x43d74e). Link checked.
- Finding (not changed, older versions): this file tests audio_log_level() (policy byte) where stock tests the log
  flags; ident accepts it, so it needs a look at what audio_log_level resolves to before touching it.
- Remaining retry-reset sites are inside unported 922 code: close paths unpair/local/switch/retarget (each now
  0x4b131c handoff reset, retry reset, 0x4b2598 "[RECONN] stop -> idle (by)" which ends with ble_storm_exit),
  DM_CONN_OPEN_IND 0x4af996 (+ APP_BleSceneRetryReset 0x4b23b8, line 3023), _masterConnect 0x4af220 (+0x4b2420),
  APP_MasterSysStartTryConnectRing 0x4b2c38. They go with the _masterProcMsg / _masterConnect stages.
- Bar (ch): ident-ch SAME 22; sim ch DFU_SAME, HCI 924, adv 1, display 2, faults 0 (sim bin = link bin).

### 2026-12-04 17:09 CST — next: reconnect/retry rework scope (plan only, nothing half-wired in tree)
- APP_MasterTryReconnectRingByScene 0x4b3cfc: 9 log lines +2066 (1721->3787 .. 1792->3858) and the
  "connect_wait >= 11 -> 0" moved out: it now sets scene flag 0x200772fa = 1. _masterConnect 0x4af15c consumes the
  flag under the lock (0x4af200): if set, retryCnt >= 11 -> APP_BleReconnRetryReset, scene retry ++ (0x2007726c via
  0x4b2420), "[SCENE] retry=%d" (getter 0x4b242c). So the scene change and the _masterConnect change go in one stage.
- _masterConnect 922 also: owner check 0x4b2fec (C audio_uart_ring_active) -> "[RECONN] _masterConnect: not owner
  anymore, stop" + _reconnStop("not-owner"); "already OPENING" now storm-suppressed; open via _ringConnOpenCommon
  0x4aed10 (split out; also note_failure on AppConnOpen reject 0x4af126).
- _reconnStop 0x4b2598(by): takes reconnect-active 0x20077307 (cleared), removes delayed cb 0x4b2664, logs
  "[RECONN] stop -> idle (%s)" unless storm, then ble_storm_exit_4ad4a8(by). Callers: 0x4aed94, 0x4aee18 (open
  common), _masterConnect, 0x4afa14 (conn open), close paths unpair/local/switch (0x4b019e/0x4b0218/0x4b02a8),
  APP_MasterCleanupRingUnpair 0x4b37fa. Writers of 0x20077307 (=1/2) and 0x4b2664 still to map.
- APP_BleSceneRetryReset 0x4b23b8 (line 3023, scene count 0x2007726c) from DM_CONN_OPEN_IND 0x4af99a.

## 17:11 CST: intended correction (all versions): log flags vs policy byte in display_ble_master_connect_state_children.c

Follows the ble_diag_conn_params_set / send_begin_type2.c precedent; no tags moved.
Stock check at both log sites of APP_MasterResetRetryConnectCnt and APP_MasterClearRingConnectFailureNotifyAfterRetry:
- **2.2.6.10** 0x4a2300 / 0x4a15c0 (vdiff/2.2.7.14/old.app.bin): `bl 0x43d0ce` before each `lsls #30/#31/#29` test.
- **2.2.7.14** 0x4a3eac / 0x4a30c4: `bl 0x43d0ce`, same.
- **2.2.8.4** 0x4a3ed0 / 0x4a30e8: `bl 0x43d0ce`, same.
- **2.2.9.22** 0x4b21e0 / 0x4b131c: `bl 0x43d74e` (the same getter, moved).
0x43d0ce is `ldrb [0x20004543]` (log flags, C audio_log_flags); 0x43d0da is `ldrb [0x20004544]` (policy byte, C audio_log_level).
The C used audio_log_level() at all 7 calls, so it was wrong for every version (not a version difference, so no gate).
Fix: the file now declares audio_log_flags() once at the top (comment cites this entry) and all 7 calls use it.
**Expected ident change: 22 -> 25 DIFF.** New DIFFs: display_ble_master_connect_state_children.c.o for 2.2.6.10, 2.2.7.14
and 2.2.8.4 (reference objects predate the fix). ident cj: 25, exactly those three on top of the old 22. New baseline 25.
Sim cj: DFU_SAME, HCI 924, adv 1, display 2, faults 0; sim bin = link bin.
Wider finding, NOT changed: ~280 other C sites call audio_log_level() as the flag test. Stock 2.2.6.10 and 2.2.8.4 call
0x43d0ce ~17.7k times and 0x43d0da once, so most of those sites are probably the same bug. Left for a separate,
reviewed change (it would move many ident objects).

## 17:20 CST: retry rework R1: ADV suppress unit (leaf, no callers yet) + APP_BleSlaveAdvStartEvent line
The retry rework is bigger than the 17:09 scope: _ringConnOpenCommon and the reconnect unit call the new
922 ADV suppress unit (app_ble_peripheral.c 0x473f82..0x474554) and the scan-duty setter 0x4ae0f0, so the
order is bottom-up: R1 ADV unit, R2 reconnect unit 0x4b2420..0x4b29dc (+0x4ae0f0, retry/scan/scene counters),
R3 _masterConnect + _ringConnOpenCommon + TryReconnectRingByScene + _masterConnectCancel, R4 scan stop/report,
close paths, ConnectEvent, SysStartTryConnectRing. Tag stays blocked until R4.
R1 in app_ble_peripheral_a12.c (922 block), read against stock per function:
- 0x473f82 ble_adv_watchdog_post_473f82: event 0xc6, param ctx+0x54, +8=0, to handler ctx+0x56; alloc fail re-arms 10 s.
- 0x473fd8 APP_BleAdvSuppress(reason<6, max_ms): slot {active, deadline=max?tick+max:0} at RAM 0x20075304
  (8 B/slot); log level 4 line 1214, compact 0x10800000; names ROM 0x79d940 (phone_connected, scan_window,
  factory, ring_link_window, ble_not_ready, ctrl_recovery); -2 for a bad reason.
- 0x47408c APP_BleAdvUnsuppress: clears and logs (line 1225, 0x10400000) only if active.
- 0x474124 all-clear predicate; 0x474424 APP_BleAdvRecover (line 1330, level 2, 0x08400000; sets appSlaveCb+0x57=3
  when DM idle but app advertising, then APP_BleSlaveAdvStartEvent; -1 with no ctx or a phone link).
- 0x4744c8 post 0xbc (param<4; -2/-1/-3), 0x474518 post 0xbd.
- NOT ported: APP_BleAdvWatchdogCheck 0x474180 (escalates via 922 BT recovery 0x4c9658, stage D1).
APP_BleSlaveAdvStartEvent 922 0x473ea4: body unchanged, line 0x2c2 -> 0x493 now gated (was missing).
Build ck ok; ident ck 25 SAME as the 17:11 baseline; sim ck DFU_SAME, HCI 924, adv 1, display 2, faults 0; bin = link.
Note: display_ble_slave_advertising_restart.c also tests audio_log_level() (same wider finding as 17:11; not changed).

## 17:30 CST: retry rework R2: reconnect unit leaves (no callers yet) + appMasterCfg_t in RAM for 922
app_ble_central_events.c (922 block), each read against stock:
- 0x4ae0f0 ble_scan_duty_set_4ae0f0(low): appMasterCfg interval/window 1600/96 (low duty) or 160/128 (dense).
- 0x4b2254 APP_BleScanRetryReset (2999), 0x4b22b8 APP_BleScanRetryInc (3006, inc then log), 0x4b2318 get
  (cell 0x20077268); 0x4b238c/0x4b23a0 reconnect retry inc/get (C audio_ble_master_connect_wait = 922 0x2007726a);
  0x4b23b8 APP_BleSceneRetryReset (3023), 0x4b2420/0x4b242c scene inc/get (cell 0x2007726c); 0x4b21bc conn-id getter.
- Reconnect mode cell 0x20077307 (0 idle, 1 dense, 2 guard):
  0x4b2448 _reconnEnterDense (3034 unless already dense; duty dense; dense timeout 120 s);
  0x4b24d8 _reconnEnterGuard (3055, 0x0c800000 args 60/1000; mode 2; cancel retry work; if not scanning: low duty,
  conn cfg +0x15=0, ctx +0x59=1, +0x58=1, AppScanStart(cfg[6], cfg[7], 0); then ADV unsuppress scan_window + APP_BleAdvRecover);
  0x4b2598 _reconnStop(by) (3092 only if a mode was active; then ble_storm_exit_4ad4a8(by));
  0x4b2618 guard-or-restore; 0x4b2664 _reconnDenseTimeoutEvt (event 0xc1 param 0xfe; alloc fail/no ctx: log 3127, re-arm 1 s);
  0x4b28b4 APP_BleScanRestoreAdvIfNeeded (skip log 3246 is not storm-gated; restore log 3250; unsuppress + recover).
- Not yet: 0x4b26f8 (ring MAC from 0x48662c -> target "EVEN R1"), 0x4b2774/0x4b2800/0x4b285c (0xc1/0xc0 posts,
  30 s timer), getter 0x20077301. They go with R3/R4 where their callers are.
- appMasterCfg_t: 922 keeps it in .data (0x200003e0, written by the duty setter), so for 922 the table is a
  non-const initialized array (elf: D 0x20002b08); earlier versions keep the ROM record. The 922 init bytes are
  assumed unchanged {a0 00 80 00 10 27 00 01}: the IAR-packed .data image is not byte-searchable, and the dense
  values 160/128 written by 0x4ae0f0 match.
- R1/R2 functions are not referenced yet, so --gc-sections drops them from the 922 image until R3/R4 wire them.
Build cl ok; ident cl 25 SAME; sim cl DFU_SAME, HCI 924, adv 1, display 2, faults 0; bin = link.

## 17:47 CST: 922 appMasterCfg_t startup values CONFIRMED (no longer an assumption)
Decoded the 922 .data init: __iar_data_init3 0x5fb92c walks the table 0x784ce0..0x784d28 (zero-init pairs, then
three lz77 entries for routine 0x43a11e: {src_rel, packed_len<<1, dst}). v22922/lz77init.py unpacks them
(dst 0x40 len 0x18, 0x20000000 len 0x4d9d, 0x20080000 len 0xb50a8). 0x200003e0 = a0 00 80 00 10 27 00 01,
i.e. {0xa0, 0x80, 10000, 0, 1}, the same as the C init. Cross-check: 0x20004d84 = 01 03 (log flags 1, policy 3).

## 17:47 CST: retry rework R3: _masterConnect, _ringConnOpenCommon, TryReconnectRingByScene, _masterConnectCancel
- app_ble_central_proc_msg.c, 922 block (old body kept under #else):
  - _ringConnOpenCommon 0x4aed10(scan_hit): owner check (not owner: line 1414, cfg +0x15=0, ctx +0x59=0,
    AppScanStop if scanning, _reconnStop("not-owner"), scan->adv restore, return 0); target all-zero (memcmp
    vs ROM 0x7b6920): 1435, _reconnStop("target-cleared"); APP_BleAdvSuppress(scan_window, 15000); if advertising:
    1452/1454 then AppAdvStop; OPENING unless already; ble_diag_connect_start(2, retry||autoRetry); AppConnOpen;
    1488/1491 "addr=%08x%04x connId=%d src=%d" (hi = addr[5..2], lo = addr[1..0]); ctx +0x59=0, cfg +0x15=0;
    success: open cell, 4 s cancel guard, return id; reject: ble_diag_connect_fail(2,7,0,retry,0), 1512/1514 level 1,
    ble_storm_note_failure(0), IDLE (CONNECT_OPEN_FAIL), restore.
  - _masterConnect 0x4af15c: 1533; not owner: 1537 + _reconnStop("not-owner"); takes scene flag 0x200772fa under
    the critical section: retry >= 11 -> APP_BleReconnRetryReset, scene retry ++, "[SCENE] retry=%d" 1555;
    already OPENING 1562; OPENING; paired-record log 1574; scan interval; publish/link-ready cleared; _ringConnOpenCommon(0).
  - All logs except 1533 are storm-suppressed, as in stock.
- ble_master_try_reconnect_4a316c_20261017.c: 9 lines (3787 .. 3858, each checked against the movw values in
  0x4b3cfc..0x4b4134) and the 922 scene flag store (0x4b3f9e) instead of the connect_wait >= 11 reset.
- display_ble_master_connect_callbacks.c _masterConnectCancel 922 0x4aebe4: lines 1383/1386; msg +8 = param bits 8..15.
- Still dropped by gc: R2's dense/guard entry (no writer of mode 1/2 until R4).
Build cm ok; ident cm 25 SAME; sim cm DFU_SAME, HCI 924, adv 1, display 2, faults 0; bin = link.

## 17:55 CST: retry rework R4a: scan start/stop and _masterScan (app_ble_central_scan.c)
- _bleMasterScanStart 0x4ae154 (C ring_master_scan_start): failed start now also logs 1108 (level 1, 0x04400000,
  storm-suppressed), clears scan state, then in guard mode with no link re-arms the dense timeout in 1 s, else
  scan->adv restore. Success path unchanged.
- _bleMasterScanStop 0x4ae254: failed stop logs 1173 "[SCAN] stop failed ..., force scanState reset" (storm-
  suppressed), clears scan state, guard-or-restore. doConnect (1145) now opens through _ringConnOpenCommon(1).
  No target: guard-or-restore (was AppAdvStart). autoConnect (1152): ADV suppress scan_window 15 s, schedule connect
  1500 ms, scan retry ++, at 51: scan retry reset, cancel retry work, restore ADV (was connect_wait > 50).
  The "master connId" strings are unused in 922 (gated out).
- _masterScan 0x4ae418: lines 1181/1191/1200/1205; ADV suppress scan_window 15 s after doConnect=0; dense duty
  before AppScanStart.
- R4 scope check: the dense/guard entry callers (0x4b04ae/0x4b04ce/0x4b0db8/0x4b0f02) and the target load 0x4b26f8
  are all inside the 922 _masterProcMsg (0x4af5f4, one 7340-byte function; ndiff vs 2.2.8.4 0x4a1fb0: 221 hunks,
  incl. CPARAM tracking, cancel intent, RETARGET, SEC encrypt-fail erase, RECONN dense/guard, DM_CONN_OPEN_IND
  rework). So R4b = full 922 _masterProcMsg, split per event into commits. Mode 1/2 writers stay unwired until then.
Build cn ok; ident cn 25 SAME; sim cn DFU_SAME, HCI 924, adv 1, display 2, faults 0; bin = link.

## 18:03 CST: R4b map: 922 _masterProcMsg 0x4af5f4 case entries (for per-event commits)
5/13/14 -> 0x4af6aa (GATT value rsp via 0x4af3bc) | 9 -> 0x4af6c8 | 10 -> 0x4af78c | 21 -> 0x4af84e | 22 -> 0x4af89c |
36 -> 0x4af7a8 | 37 -> 0x4af7f6 | 38 -> 0x4af844 | 39 DM_CONN_OPEN_IND -> 0x4af90c | 40 DM_CONN_CLOSE_IND -> 0x4afe6a |
41 DM_CONN_UPDATE_IND -> 0x4afb98 (CPARAM) | 45 -> 0x4b05f4 | 57 -> 0x4b04e2 | 0xae -> 0x4b06c0 | 0xaf -> 0x4b084c |
0xb0 CONNECT_CANCEL -> 0x4b09bc (intent) | 0xb1 UNPAIR_DEV -> 0x4b0b74 | 0xb2 SCAN -> 0x4b0cd8 | 0xb3 -> 0x4b116c |
0xb4 -> 0x4b1204 | 0xc0 -> 0x4b0f40 | 0xc1 RECONN dense timeout/kick -> 0x4b0d50 | 0xc4 -> 0x4b06b8 | 0xc5 -> 0x4b06a0 |
0xc7 -> 0x4b0c4c | 0xc8 -> 0x4b06a8 | 0xc9 -> 0x4b06b0 | default -> 0x4b127e.
Order for R4b: 0xc1/0xc0 (reconnect kick/dense/guard, target load 0x4b26f8), close path 40 (dense/guard entry at
0x4b04ae/0x4b04ce, cancel intent, RETARGET, keep bond), 39 open (APP_BleSceneRetryReset, retry resets), 0xb0, 0xb1,
41 CPARAM, then the rest; each case gated with the old body kept.

### 17:58 — R4b-1: 922 _masterProcMsg case 0xc1 (dense timeout / reconnect kick)
- app_ble_central_events.c (922 block): ble_reconn_load_ring_target_4b26f8 (hand record +12 MAC, all-0xff -> 0,
  else APP_MasterSetTargetAddrName(mac,"EVEN R1"+ROM tail,15)), ble_reconn_kick_post_4b2774 (reason<5 else -2;
  ctx/owner/conn_id -> -1; alloc -> -3; posts 0xc1 param=reason), ble_master_reconn_evt_c1 = case body 0x4b0d50:
  0xfe: dense-timeout re-arm 2000 ms while open/link 1/5, else _reconnEnterGuard; kick: owner+no conn, mode 1 logs 2458
  (not storm-gated) and returns, else 2464 (storm-gated), mode 2 + scanning -> autoConnect=0 + AppScanStop,
  _reconnEnterDense, link 0 + target loaded -> auth_mode_set(1) + central_schedule_master_connect(500,0).
- app_ble_central_proc_msg.c: EVEN_MASTER_RECONN_EVT=0xc1 case in the 922 block.
- Kick post 0x4b2774 has no C caller yet (box detect / gesture callers are later stages) -> gc'd until wired.
- Bar (label co): build ok all 4, ident 25 SAME, sim DFU_SAME/HCI 924/adv 1/display 2/faults 0, bin==link.
- Next: 0xc0 CPARAM (0x4b0f40, helpers 0x4b27ec/0x4b2800/0x4b285c), close 40, open 39, 0xb0, 0xb1, 41, rest; then D1.

### 18:01 — R4b-2: 922 _masterProcMsg case 0xc0 (ring CPARAM track/idle)
- app_ble_central_events.c (922 block): cells g2_ring_cparam_inflight 0x20004d7d (=0xff), _queued 0x20004d7e (=0xff)
  (both init values confirmed with v22922/lz77init.py), _current 0x200772fb (.bss); specs track {0x10,0x18,2,600,0,0xffff}
  (ROM 0x7b3da0, logged 20~30/lat2) and idle {0x48,0x54,4,600,0,0xffff} (0x7b3dac, 90~105/lat4).
  ble_ring_cparam_post_4b2800, retry cb 0x4b27ec, idle cb 0x4b27f6, wear hook 0x4b285c (0 -> track now, 1 -> idle in 30 s),
  case body ble_master_ring_cparam_evt_c0 (lines 2490/2498/2514/2519; track needs APP_BleFastBudgetAcquire(1)==0 else 2 s retry).
- NOT yet wired: the wear hook callers (WearDetect_HandleStatusChange +0x56/+0xe2) and the update-complete path that
  clears in-flight / sets current / replays queued (case 41). Until both land 0xc0 is unreachable; do not tag before.
- Bar (label cp): build ok all 4, ident 25 SAME, sim DFU_SAME/HCI 924/adv 1/display 2/faults 0, bin==link.

### 18:04 — R4b-3: 922 case 41 (DM_CONN_UPDATE_IND) CPARAM completion
- proc_msg.c: 922 update log is line 1867 with latency + supTimeout ms (compact 0x0d400000); a failed update no longer
  breaks early, the interval store/short-interval tick stay status==0 only, then ble_master_ring_cparam_update_done
  (events.c, 0x4afcca..0x4afe66): track reached when intv<25, idle when intv>=72; 1907 confirmed (current=req, idle ->
  FastBudgetRelease(1)) / 1912 not achieved (level 2, track -> FastBudgetRelease(1)); queued replay or miss retry via the
  2 s 0x4b27ec timer when != current. Older versions unchanged (ident SAME).
- Remaining CPARAM wiring: WearDetect_HandleStatusChange callers of 0x4b285c (+0x56, +0xe2).
- Bar (label cq): build ok all 4, ident 25 SAME, sim DFU_SAME/HCI 924/adv 1/display 2/faults 0, bin==link.

### 18:06 — R4b-4: WearDetect_HandleStatusChange 922 (0x4ac35a) wires the ring CPARAM unit
- wear_detect_status_change_49ebb6.c: 922 lines 101/124/134; WEAR calls ble_ring_cparam_on_wear_4b285c(0) after the ring
  event and menu_display_off_clear_468cac() after Async_GraphicsDev_Init_Force; UNWEAR calls 0x4b285c(1) after its log.
  All other callees checked one by one against 0x4ac35a..0x4ac4b6 (same as 2.2.8.4). Older versions unchanged.
- CPARAM unit (0xc0 + case-41 completion + wear hook) is now complete and live in 922.
- Bar (label cr): build ok all 4, ident 25 SAME, sim DFU_SAME/HCI 924/adv 1/display 2/faults 0, bin==link.
- Next R4b: close 40 (dense/guard entry, cancel intent, RETARGET, keep bond), open 39, 0xb0, 0xb1, rest; kick-post callers.

### 18:13 — R4b-5: 922 DM_CONN_CLOSE_IND (case 40, 0x4afe6a..0x4b04de)
- proc_msg.c: master_conn_close has a full 922 body (old kept under #else). Lines 1935/2039/2043/2072/2095/2103/2131/
  2143/2146/2165 (2039/2043/2143/2146/2165 storm-gated, as stock). Cancel intent (0x200772f7) read+cleared up front;
  OPEN_CANCELLED + intent 1 -> unpair close, 2 -> switch close, 3 -> RETARGET (reason 16, connect now, no failure
  notify); diag class 4 for intent closes; every terminal close does handoff reset 0x4b131c + APP_BleReconnRetryReset
  (+ _reconnStop("unpair"/"local-disconnect"/"switch-disconnect")); switch close sends RPC_RingSwitchDiscReceiptToPeer
  with the handoff txId/ringId; abnormal/cancel close: guard mode -> storm note + 2165 + _reconnEnterGuard (no retry),
  idle mode -> _reconnEnterDense, then _masterConnectEventRetry + APP_BleScanRestoreAdvIfNeeded.
- events.c: ble_ring_cparam_reset_on_close (FastBudgetRelease(1), CPARAM cells, both timers), ring touch reset 0x4ad61c
  (cells 0x2007730a..f, WSF timer 0x20075f24 right after the stall timer), switch handoff record cells (pending
  0x20077304, txId 0x2007727a, ringId 0x200762e8; writers are the unported switch unit) + clear/take helpers.
- Known gap for D1: 922 ble_diag_connect_fail (0x4cc46c) has no detail argument; C still passes 0.
- Note: the 922 scan.c .o.log keeps the old 17:4x -Werror text with a new mtime; the .o (17:50:12) is newer than the
  source (17:50:11), so it is current. Not a build problem.
- Bar (label cs): build ok all 4, ident 25 SAME, sim DFU_SAME/HCI 924/adv 1/display 2/faults 0, bin==link.

### 18:16 — R4b-6: 922 DM_CONN_OPEN_IND (case 39, 0x4af90c..0x4afb94)
- Role check first, then storm-gated line 1793 "[LE] DM_CONN_OPEN_IND connId=%d role=%d"; scan/reconnect/scene retry
  resets (replacing connect_wait=0), APP_BleAdvUnsuppress(1), APP_BleFastBudgetAcquire(1) (busy -> 1805 level 2,
  storm-gated), CPARAM cells reset, _reconnStop("connected"), then the old sequence with lines 1831 (new open log with
  latency/supTimeout, compact 0x0d000000) and 1847. Old body kept under #else.
- Bar (label ct): build ok all 4, ident 25 SAME, sim DFU_SAME/HCI 924/adv 1/display 2/faults 0, bin==link.

### 18:20 — R4b-7: 922 EVEN_MASTER_CONNECT_CANCEL_EVT (0xb0, 0x4b09bc) + UNPAIR_DEV (0xb1, 0x4b0b74)
- 0xb0: intent = msg+8. Accepted when OPENING with open_conn==connId, or intent!=0 and CONNECTED on the ctx connId
  (line 2360 level 4, intent stored, state 5 reason 10, AppConnClose); intent!=0 while a close is in flight (state 5,
  stored intent 0) promotes the intent (2356 level 3); anything else logs "stale ... drop" (2369, also after a promote).
- 0xb1: lines 2378/2387; the address is copied first, then the bond clear, then new 922 helper 0x4b3718
  ble_master_unpair_forget_ring_4b3718(mac): forget hand-record MAC + commit; master arm publishes + UX BLE status 0,
  other arm sends RPC_RingUnpairReqToMaster(mac, 1) unless the address is unset. Old bodies under #else.
- Bar (label cu): build ok all 4, ident 25 SAME, sim DFU_SAME/HCI 924/adv 1/display 2/faults 0, bin==link.

### 18:24 — R4b-8: remaining 922 _masterProcMsg cases (lines + behaviour)
- Lines gated G2_FW_SINCE(2,2,9,22,...): WRITE_RSP 1697, SCAN_START 1752, SCAN_STOP 1757, DB_HASH 1767, RSSI fail 2206 /
  RSSI 2204, DISCONNECT_EVT 2284/2299/2303, SCAN_EVT 2415, READ_RSSI_EVT 2526, SET_PHY 2541.
- MTU (22): 922 logs "[LE] master MTU negotiated = %d" level 3 line 1777 (0x0c400000).
- ENCRYPT_FAIL (45): 922 adds the master-role check; log "[SEC] encrypt fail -> pair erase requested (ring)" 2224.
- CONNECT_EVT (0xae): 922 storm-gates the two address logs (2259/2260) and keeps the bond ("[RECONN] keep bond (no
  clear)" 2274) instead of clearing it; then ClearAddr + _masterConnect(1) as before.
- READ_RSSI_EVT (0xb3): 922 removes the RSSI timer before re-arming 10 s.
- Case list now matches 922 except: 0xc7 (peer unpair req -> APP_MasterCleanupRingUnpair 0x4b3780, peer-id stage),
  0xc8/0xc9 (ring touch unit 0x4ad664/0x4ad918, Ring Touch stage) and the WRITE_RSP diag calls 0x4c846e/0x4c842e/
  0x4c831e (D1).
- Bar (label cv): build ok all 4, ident 25 SAME, sim DFU_SAME/HCI 924/adv 1/display 2/faults 0, bin==link.

### 18:28 — R4b-9: SetTargetAddrName target-change, SysStartTryConnectRing, MasterConnectEvent
- SetTargetAddrName (connect_children.c): 922 stores the target through ble_master_target_addr_store_922 (events.c):
  critical section memcmp+copy; on change ble_storm_take_4ad3e6 + g2_ring_target_generation++ (0x2007727e, read by the
  ring touch unit); after unlock _stormEmitExit("target-change"). Lines 2885/2891 gated.
- SysStartTryConnectRing (start_connect.c): lines 3264/3273/3275/3279/3283/3285; 922 calls APP_BleReconnRetryReset()
  instead of zeroing connect_wait. (audio_log_level() sites left for the log-level stage.)
- MasterConnectEvent (connect_event.c): lines 2703/2716/2727/2738/2755/2759/2775/2786; 2716/2727/2755 storm-gated
  (LOG_NS); the cancel-on-retarget disconnect_delayed param carries intent 3 (connection|0x300) in 922.
- Bar (label cw): build ok all 4, ident 25 SAME, sim DFU_SAME/HCI 924/adv 1/display 2/faults 0, bin==link.

### 18:33 — R4b-10: box-detect kick-post callers (DEV_BoxDetectMsgProcess, BoxDetect_SetForceOutBox)
- DEV_BoxDetectMsgProcess (922 0x4bd48c, service_box_detect.c): lines 318/333/347/366/375/392/398/407 gated; in-box
  (evt 1) adds ble_slave_post_evt_bc_4744c8(1) + ble_reconn_kick_post_4b2774(1) after _BoxDetect_TryReconnectRing(0);
  wear (evt 2) adds post_bc(0) + kick_post(0) after TryReconnectRing(1); connect-failed (evt 5) log only when
  !ble_storm_active_4ad1ee() (the flag clear stays unconditional). Other events unchanged vs 8.4 0x4ae010.
- BoxDetect_SetForceOutBox (922 0x4bd7e0, case-force file): lines 437/442 gated; when the flag is set, 922 adds
  post_bc(1) + kick_post(1) after TryReconnectRing(0) (8.4 0x4ae33e ends at TryReconnectRing).
- Kick post 0x4b2774 and post 0xbc 0x4744c8 are now linked in 922 (nm: 0x4e5fac / 0x4e89c4).
- NOT wired: process_gesture_data +0x266 (0x517640). The 922 body is a rewrite (16-byte report via 0x47da6c,
  invalid-data check prox>=3 line 112, prox change-only log 132 + cell 0x200773d7 + 0x4ac286(3,prox), new
  CLICK_THEN_LONG_PRESS/LONG_PRESS logs 183/186, input post 0x4db2dc/0x4db388 codes 13/0x1010/1/17/3/5/4/14,
  press bit -> post_bc(2) + kick_post(3)). Its own stage: "gesture processor 922 rewrite" (with the Ring Touch unit).
  Also note functions.tsv 922 start 0x5173da is mid-function (real start is before 0x517320; Inferred row, not edited).
- Bar (label cx): build ok all 4, ident 25 SAME, sim DFU_SAME/HCI 924/adv 1/display 2/faults 0, bin==link.

### 18:33 — R4b closed; D1 scoping started
- R4b status: every _masterProcMsg case ported except 0xc7 (peer-id stage) and 0xc8/0xc9 (Ring Touch stage); kick-post
  callers wired except process_gesture_data (gesture processor 922 rewrite, own stage). Getter 0x20077301 reader is
  in C (display_ble_slave_proc_msg.c); its writers belong to the switch/handoff stage. No half-wired R4b feature left.
- D1 scope (not started in C): ble_diag_stats.c is the 2.2.7.14 unit (0x4b9938..0x4bb226, 1027 lines, no 922 gates).
  922 unit is at 0x4cba08..~0x4ccd00 (~40 function entries; role struct 0x20075264 now 28 B/role; inc32 0x4cba46,
  role_of 0x4cba56; BT recovery urgent logs 0x4cbdce..0x4cc11e; connect_fail 0x4cc46c without the detail arg;
  role counter bump 0x4ccc38). The ble.comm unit 0x4c8000..0x4c97b4 (15 functions) holds the GATT-rx tracepoints
  0x4c831e/0x4c842e/0x4c846e called from WRITE_RSP / master_gatt_value_rsp. Plan: map each 922 entry to the 7.14
  function (ndiff by literal pairs), port in file-group commits, then wire W1 stall tick, WRITE_RSP diag, adv watchdog
  0x474180 -> 0x4c9658, EM9305 DFU retry / BOD replay.

### 18:43 — D1a: 922 ble_diag BT recovery group + HCI driver callers (build cy)
- Unit map (v22922/d1/d1map.py, out d1/map2.out): 8.4 unit 0x4b995c..0x4bb24a (7.14 addr + 0x24) vs 922
  0x4cba08..0x4cd784. 1.00 matches need no change; the changed/new 922 entries are listed per group below.
  functions.tsv rows bleDelayedStartCback/GPIO0_607F_IRQHandler/APP_BleAddressGet/appBleStart point at ble_diag
  functions in 922 (0x4cbc7e session_begin, 0x4cbfc0 manual recov, 0x4cc64a conn_params_get, 0x4ccb48); Strong rows,
  not edited — flagged for review.
- ble_diag_stats.c (922 gated): emit_link reads open/conn counts under the IRQ lock (0x4cbacc); new urgent-log rate
  limit RAM 0x200762b4 {ts[2], n, inflight, dropped} rl_begin 0x4cbb3e (2 per 30 s or in flight, else dropped++ and
  -1) / rl_done 0x4cbbaa / rl_abort 0x4cbbe8 (dropped += drop+1, sat); seq note 0x4cbc1c (RAM 0x20076e10, max);
  recov_wait 0x4cbc3a (compress_log_flush_wait_43d2de until the newest seq syncs). Urgent logs
  (compressed_log_output_urgent_43d090) added to cmd_timeout 0x4cbd56, hw_err/reset_begin 0x4cbf08, manual/
  reset_report 0x4cbfc0, session_end 0x4cc00c (before the flush request), radio_boot 0x4cc0aa; new spi err
  0x4cbe16 = ble_diag_hci_spi_err(status, dir, pkt_len) (record words dir/pkt_len; "no recovery" when no session).
- HCI driver: error_check 0x4c63f2 takes (code, dir, pkt_len) in 922; hciDrvWrite (1,0) x2; HciDrvHandler
  rx overflow (0, radio_active), fatal path adds error_check(c,0,0) + recov_wait(200) before restart, write-fail
  threshold 10001 -> 33 and after the loop reports the last failed write (result or 0x9000006, dir 1, pkt len);
  hci_drv_error_recover and hciCmdTimeout add recov_wait(200). Old versions untouched (#else).
- Open in this group: _bleCommProcMsg callers of reset_begin (0x4c9196), manual (0x4c8ba0), session_end
  (0x4c86c8) and recov_wait (0x4c8ba6/0x4c919c) — with the ble.comm unit.
- Bar (cy): build ok all 4, ident 25 SAME, sim DFU_SAME/HCI 924/adv 1/display 2/faults 0, bin==link.

### 18:50 — D1b: 922 ble_diag link group (build da; cz failed to compile, fixed)
- connect_start 0x4cc1c0: a still-pending attempt is first closed as connect_fail_state(link, 7, 0, l->reason, 0xff).
- connect_fail_state 0x4cc3a6 / connect_fail 0x4cc46c lose the detail argument; the record's last word is now
  now - conn_tick. link_close 0x4cc4a0 drops its conn_dt and calls the 5-arg form. Callers (central scan.c 337,
  proc_msg.c 316/403/549/674, all passed detail 0) now use BLE_DIAG_CONNECT_FAIL(link, stage, status, reason),
  which expands to the old 5-arg call (detail 0) before 922. Each site checked by hand.
- DLE watchdog: watch struct gains conn_id at +12 (a/b move to +14/+16); watch_arm(link, conn_id, a, b) 0x4cc7fa
  (callers app_slave_product.c: DM_REMOTE_FEATURES_IND msg->param 0x4c5c3a, appSlaveDleFlush conn_id 0x4c4e9e via
  BLE_DIAG_WATCH_ARM); watch_fire (dle_watch_timeout_evt 0x4cc724) logs level 2 line 1046 "[DLE] timeout connId=%d
  req=%08x elapsed=%ums" (tp_bt_diag.c, module bt.recov, compact 0x08c00000) before the link event.
- Unchanged vs 8.4 (checked by ndiff): link_state_set, link_open, link_ready, count_fail, close_class,
  conn_params_set/get, rssi_sample, link_event, watch_disarm, em9305_update.
- Bar (da): build ok all 4, ident 25 SAME, sim DFU_SAME/HCI 924/adv 1/display 2/faults 0, bin==link.

### 18:54 — D1c: 922 ble_diag GATT stall counter + hourly flush (build db)
- GATT counters (RAM 0x20075264) are 28 B per role in 922: new u32 stall at +20, seq moves to +24.
  New ble_diag_gatt_stall(link) 0x4ccc38 (inc32 under lock). _ringStallTick now calls it with link 2 before the
  flush kick (0x4adfc0), which closes the W1a TODO. The other caller 0x4adc86 is in the ring touch unit (Ring Touch
  stage).
- ble_diag_flush 0x4cd154: the GATT record no longer starts from the ROM template; word 7 is the stall count (was
  0xffffffff). The 28 B snapshot/clear follows from the struct.
- Checked by ndiff, unchanged in 922 apart from pools: sec_fail/start/mic_fail/encrypted, bond_cleared/nvm_fail/
  nvm_write, slave_event, gatt_disc_fail/cccd_write/rx/error (stride 24 -> 28 only), ring_scan_start/stop,
  stall_pack/tag/count/begin/end, init.
- ble_diag unit status: every 922 entry 0x4cba08..0x4cd784 now has C. Open D1 items outside the unit:
  _bleCommProcMsg callers (0x4c86c8 session_end, 0x4c8ba0 manual + 0x4c8ba6 wait, 0x4c9196 hw_err + 0x4c919c wait),
  WRITE_RSP/GATT-rx tracepoints in ble.comm (0x4c831e/0x4c842e/0x4c846e), APP_BleAdvWatchdogCheck 0x474180 ->
  0x4c9658, EM9305 DFU retry and BOD replay.
- Bar (db): build ok all 4, ident 25 SAME, sim DFU_SAME/HCI 924/adv 1/display 2/faults 0, bin==link.

### 18:58 — D1d-1: ble.comm/app_ble log lines (build dc)
- Unit map (d1/comm.out): 8.4 0x4bb476..0x4bc594 vs 922 0x4c7b30..0x4c97b4. New in 922: ATT aggregation diag block
  0x4c7b30..0x4c8530 (entries 7b30/7b74/7ba0/7c5e/7ce2/7cf8/7d0a/7d54/7d7a "[ATT] agg", tracepoints 831e/8404/842e/
  846e/8482). Then _bleCommProcMsg 0x4c8530 (0.90, diag callers), _bleCommHandler 0x4c90e4, bleCommHandlerInit
  0x4c925c, bleStackRegister 0x4c92d0, _bleExactleStackInit 0x4c9390, appBleStart 0x4c952c (pool only),
  PhoneTypeSet 0x4c957c (already gated), TimeoutCheck 0x4c95f8, HwErrorReset 0x4c9658, StatusSync 0x4c9714.
- Gated per site by ndiff (8.4 vs 922): HwErrorReset 0x454->0x663, 0x458->0x667; TimeoutCheck 0x438->0x647;
  RPC_SystemBleStatusSync 1118->1645; _bleExactleStackInit excess log 944->1471.
- Next: _bleCommProcMsg 922 port, the handler/init/register trio, then the ATT aggregation block.
- Bar (dc): build ok all 4, ident 25 SAME, sim DFU_SAME/HCI 924/adv 1/display 2/faults 0, bin==link.

### 19:10 — D1d-2: ble.comm ATT aggregation, _bleCommProcMsg/_bleCommHandler/bleCommHandlerInit (build dd)
- display_ble_comm_proc_msg.c (922 block): ATT aggregation diagnostics 0x4c7b74..0x4c8482 in C: active buckets
  (RAM 0x20075740, 4 x 10 B), records (0x20075768), drop counters 0x20077264/0x20077266, armed 0x200772f5, record
  count 0x200772f6, flag 0x200772f4, 30 s wsfTimer 0x20075f04 (event 0xbf). Functions: active_count 0x4c7b74,
  record_add 0x4c7ba0, find 0x4c7c5e, pack 0x4c7ce2, sat8 0x4c7cf8, pending 0x4c7d0a, arm 0x4c7d54,
  ble_att_agg_tick 0x4c7d7a (_attAggBucketTick, lines 707/723), ble_att_agg_track 0x4c831e, ble_att_agg_record
  0x4c8404, ble_att_agg_close 0x4c842e, ble_att_agg_enabled 0x4c846e, ble_att_agg_close_conn 0x4c8482.
  Each function checked against dlit 922 (d1/attagg.dis).
- _bleCommProcMsg 922: event 0xbf runs the tick and returns (no slave state update); 0xbc -> 0xc3 (WSF running);
  DM_CONN_CLOSE_IND closes the connection's ATT buckets after the disc watchdog close, and master-role close logs
  are skipped while ble_storm_active_4ad1ee(); 0xa6 adds ble_diag_recov_wait(200) after reset_report; new 0x31
  DM_SEC_PAIR_IND log (L3, 1135); 0x2d adds "[SEC] encrypt fail connId role status" (L1, 1236, after the diag
  call); 19 log lines moved (890..1266, each checked against d1/procmsg922.dis).
- _bleCommHandler 922: ATT events set the agg flag from new app_disc helper app_disc_conn_busy_5492ca (in
  display_ble_discovery_process.c: connId 1..3 with row +11 != 0); DM_HW_ERROR_IND (0x79) calls
  ble_diag_reset_begin(m[4]) + recov_wait(200) after the DM log; lines 1324/1351.
- bleCommHandlerInit 922: agg timer handlerId (+12) and event 0xbf (+10). bleDelayedStartCback posts 0xc3.
  bleStackRegister: no change beyond pools.
- Not wired here (owned by later stages, listed so nothing is lost):
  - ENC grace stage (app_ble_peripheral.c 0x474688..0x4748c0 new, APP_BleSlaveWaitSecurityRequestEvt rewrite
    posting 0xc2): procmsg hooks 0x474720/0x474702(1) in 0x31, 0x474702(0) in 0x2a, 0x4747cc+0x474702(0) in
    0x2b, 0x47483c in 0x2c (status 0, role 1).
  - Ring Touch stage: 0x4ade00 (-> 0x4ad664 arm) at the end of 0x2c for role 0.
  - Callers of track/close/enabled: _bleSlaveProcMsg rewrite 0x471f5e.. (0x471f62/8a/a0, 0x47219c/b6/ca) and
    0x4af3c6/404/41a, 0x4af722/74e/780; ble_att_agg_record from AppDiscProcAttMsg 0x549350 and the four app_disc
    sites 0x549606/0x5497a8/0x549934/0x549a16 + APP_BleServerDiscCback 0x54ba0c. Until then the linker drops them.
- Bar (dd): build ok all 4, ident 25 SAME, sim DFU_SAME/HCI 924/adv 1/display 2/faults 0, bin==link.

### 19:13 — D1d-3: APP_BleAdvWatchdogCheck 0x474180 (build de)
- app_ble_peripheral_a12.c (922 block), checked against d1/advwd.dis: suppress slots past their deadline are
  force-cleared (L2 1249, 0x08400000); with any reason active it only logs "selfcheck skip (scanning)" (L4 1255,
  when scan_window is set) and clears the miss state. Otherwise DM adv state 1 resets miss/since/retry; states 3/5
  need 2001 ms since first seen, other states two ticks; then mismatch log (L1 1297, 0x04c00000), persist record
  0x10705 (8 words, ROM template 0x785768 = {0,0,0,0,0,2,1,dm}) via audio_uart_ring_wear_persist_48eb32 (922
  0x47c8ca), APP_BleAdvRecover up to 3 retries, then L1 1308 (0x04000000), retry 0, APP_BleAdvSuppress(5, 15000)
  and app_ble_hw_error_reset_4b8224 (922 0x4c9658). RAM: retry 0x2007731e, miss 0x2007731f, since 0x20076564.
- Caller (ADV watchdog event 0xc6 in the slave message path) comes with the _bleSlaveProcMsg stage.
- Bar (de): build ok all 4, ident 25 SAME, sim DFU_SAME/HCI 924/adv 1/display 2/faults 0, bin==link.

### 19:17 — D1d-4: EM9305 DFU retry (_bleEm9305Dfu 0x4c6454) + SVC_BleEm9305ForceDfu 0x4c661a (build df)
- display_ble_hci_radio_reconfigure.c (922 branch, checked against d1/em9305.dis): start log (L3 431, 0x0c800000,
  target rev read once, retry_max 2); up to 2 attempts; success = boot log, commit with a fresh revision read, diag
  em9305_update(0, attempts, target, 1), urgent compact "success ver attempts -> mcu reset" then flush_wait(seq,
  200) or flush_and_wait(200), ble_radio_ready (no context check in 922); fail = boot log, L2 486 (0x08800000),
  dispatch_set(1); after the loop L1 497 final fail (0x04c00000) and the diag record again (stock writes it twice
  on success).
- em9305_force_dfu.c: "[DFU] force dfu requested" (L2 513, 0x08000000) before the retry-byte boot.
- Bar (df): build ok all 4, ident 25 SAME, sim DFU_SAME/HCI 924/adv 1/display 2/faults 0, bin==link.

### 19:19 — D1 status
- D1 done for the BT diag unit, HCI driver callers, ble.comm (app_ble.c) unit, ADV watchdog and EM9305 DFU.
- Remaining from the D1 list: BOD replay = main.c boot banner block 0x558f7c..0x55974c (2000 B new body:
  APP_BootReplayBanner, startup-reason table, "[BOOT] replay/prev BOD/BOD mark kept" logs, flush kick + wait 300).
  It rewrites the main_config.c banner path, so it is its own stage (next), not a tail of D1.
- Open hooks recorded in D1d-2 go with ENC grace, Ring Touch, _bleSlaveProcMsg and AppDiscProcAttMsg stages.
- Next after BOD replay: audio_log_level() stage (5:34 rules), then the rest of PROGRESS.md.

### 19:35 — B1: BOD replay stage, main.c 0x558f7c..0x55974c (build dg)
- main_config.c (922-gated, older versions byte-identical: 8.4/7.14/6.10 build rc=0, ident 3x checked, no new DIFF):
  - new bodies: mark checksum 0x558f7c, g2_bod_mark_set_558f90, mark valid 0x558fac, reset reason code 0x558fd8
    (ext 1, por 2, bod 3, swpor 4, swpoi 5, dbgr 6, wdt 7, aircr 8, else 0), git hash parse 0x559030 (last "-g", up to
    8 hex), version pack 0x5590b2 ("2.2.9.22" -> 0x02020916), APP_BootReplayBanner 0x559450 (L2 227 replay banner,
    mask 0x09000000; valid mark -> L2 234 prev rstgen 0x08400000, flush kick + wait 300, clear magic on success,
    else L2 244 "mark kept" 0x08000000).
  - BOD mark: 16 B {'BOD1', 1, rstgen, sum}, stock RAM 0x200795d4 is outside the IAR zero range [0x20004da0,0x2007740c)
    and outside the lz77 images, so it survives reset; placed in .noinit.bod_mark (linked 0x2036b4c4, after __bss_end,
    next to self_recovery/crash_record noinit).
  - startup_reason_printf: lines 184/186/188/197/199/201/203/205/207, STAT 209 (922); BOD branch now sets the mark from
    the sign-extended status before the SWPOR reset (stock 0x55924e). board_init unchanged (same calls, 0x559114 vs 0x5d40c8).
  - main 0x55955e: lines 253/259/260/261 (order and masks unchanged). Correction: functions.tsv marks 8.4 main
    (row L8522) "removed"; it is remap.tsv L271 that pairs it with 0x5cb848 (conversate_tag_auto_pop_check). The real
    922 main is the new-body 0x55955e (see "Strong rows for Kalani" #7).
- thread_manager.c: _thread_manager calls APP_BootReplayBanner after storage init (0x4df5a4); version log line 0x12e (922).
- Bar: build dg 2723/2723, 19 unresolved ok; ident = 25-DIFF baseline; DFU_SAME, HCI 924, adv 1, display 2, faults 0.
- Extra BOD sims (v22922/bodsim.sh, bodsim2.sh; renode/bod-*.log), cur and stock 922 side by side with entry hooks:
  - cold boot (RSTGEN status 0, no mark): banner runs once, no mark_set, no flush kick, mark stays zero, adv 1, 0 faults. Same as stock.
  - preseeded valid BOD1 mark: banner + flush kick, flush not confirmed in Renode so the mark is kept. Same as stock.
  - forced bod flag at startup_reason_printf entry: mark_set then reset_control(SWPOR,0); mark bytes identical to stock
    (424F4431 1 0 E7EA1E6A). Renode does not model the SWPOR reboot in either build, so the replay-after-BOD boot is covered
    only by the preseeded run.
- Next: audio_log_level() stage (5:34 rules), then the rest of PROGRESS.md (encryption grace stage first).

### 19:45 — L2: audio_log_level() -> audio_log_flags() at log gates, all versions (build dh)
- Stock proof, per version, by exhaustive BL scan of each image (not sampled):
  - 2.2.6.10 / 2.2.7.14 / 2.2.8.4: flags getter 0x43d0ce (ldrb [0x20004913]) 17663 / 17806 / 17806 callers; policy getter
    0x43d0da (ldrb [0x20004914]) exactly 1 caller, 0x43cbc8 inside the short formatter 0x43cb84.
  - 2.2.9.22: flags getter 0x43d74e 19260 callers; policy getter 0x43d75a exactly 1 caller, 0x43ccf6 in
    compress_log_encode_record. (functions.tsv row 82 maps 0x43d0da to 0x43d74e; it is really 0x43d75a. Investigation
    row, not edited here.)
  - So the only real policy-byte site is format.c:42 (`audio_log_level()<category`, the formatter): KEPT.
- Per-site check of the C (v22922/loglevel-sites.txt): 277 lines; 1 POLICY-KEEP (format.c:42), 1 comment
  (display_ble_master_connect_state_children.c:12), 267 direct log gates (`&1u/&2u/&4u` next to audio_log_extended /
  compressed output), 8 helper wrappers ext()/extended() and compact-gate helpers in display_ble_privacy_nvm_write.c,
  display_ble_privacy_loader.c, display_tpl_rx_timeout_handler.c, display_tpl_timeout_callback.c, each used only to gate
  audio_log_extended / compressed output. No site uses the policy value other than format.c:42.
- Edit: 71 files, declaration renamed and 395 call occurrences renamed; each diff line checked to differ only by the rename.
  Not version-gated (same bug in every version, as the 17:11 fix).
- New ident baseline 238 DIFF (v22922/ident-base238.out): the old 25 plus exactly the 71 edited objects for 2.2.6.10,
  2.2.7.14 and 2.2.8.4 (213; reference objects predate the fix). Verified set-equal by script, no other change.
- Bar: dh 2723/2723, 19 unresolved ok, no new compile logs in edited files; DFU_SAME, HCI 924, adv 1, display 2, faults 0, BINEQ.
- Commits by file group: ble/ (37), app/ (22), audio/ + drivers/ + graphics/ (12) + this entry.
- Next: encryption grace stage, then the rest of PROGRESS.md.

### 19:50 — E1 encryption grace: mapping only (nothing in tree yet)
922 app_ble_peripheral.c new bodies 0x474688..0x4747cc and 0x47483c..0x4748c0 (d1/enc.dis):
- 0x474688 APP_BleSlaveWaitSecurityRequestEvt (922 rewrite, a fw_evt_loop delayed callback, arg = connId): if slave cb
  0x20076554 set, WsfMsgAlloc(12) -> {connId, event 0xc2} -> WsfMsgSend(cb->handlerId +0x56); on alloc fail L2 1496
  "[ENC] timeout msg alloc failed, re-arm 1s" (0x08000000) and fw_evt_loop_push_delayed(self, connId, 1000).
  8.4 body 0x46f814 only logged "WaitSecurityRequestCmd failed disconnect" (L2 815), C display_ble_slave_proc_callbacks.c:21.
  functions.tsv row 1363 pairs it with 0x4747cc; by the function-name string it is 0x474688 (0x4747cc is APP_BleEncOnSmpFail).
- 0x474702 flag setter: byte 0x2007731d = arg.
- 0x474720 APP_BleEncOnSmpStart: productModeGet()!=0 -> return; grace flag 0x20077318 set -> return; set 1; L3 1521
  "[ENC] smp started, switch to grace %dms" 60000 (0x0c400000); remove_delayed(cb); push_delayed(cb, *(u16*)0x20077286, 60000).
- 0x4747cc APP_BleEncOnSmpFail: productModeGet()!=0 -> return; L2 1533 (0x08000000); remove_delayed(cb); push_delayed(cb, conn, 100).
- 0x47483c APP_BleEncTimeoutCancel: remove_delayed(cb); (*(u16*)0x20077286)++; byte 0x2007731a=0; memset(0x200762f8,0,6);
  byte 0x2007731b=0; L4 1547 "[ENC] encrypted, timeout cancelled" (0x10000000).
- Callers: all in 922 _bleSlaveProcMsg (0x4c8ad2/0x4c8c1c/0x4c8c22/0x4c8c58/0x4c8c5e/0x4c8d66). The callback literal
  0x474689 is also in pools near _bleSlaveSecReq (0x471ebc), APP_BleSlaveAdvStart/StopEvent and _PB_RxRingConnectInfoOwnerExecute.
- Plan: E1a leaves + the 922-gated WaitSecurityRequestEvt rewrite (no callers yet); E1b the arm sites (_bleSlaveSecReq,
  adv start/stop, ring connect info); E1c the _bleSlaveProcMsg hooks plus the procmsg 0x31/0x2a/0x2b/0x2c hooks.
  The tag needs E1c, which depends on the _bleSlaveProcMsg 922 port.

### 19:52 — E1a + E1b: ENC grace leaves, gated callback signature, _bleCommProcMsg hooks (build di)
- functions.tsv row 82 (0x43d0da policy getter): NOT edited. Its confidence column (col 9) is "Strong" (col 8 holds
  "investigation-required-no-evidence"), so it falls under the Strong-row rule. Verified against stock: the 2.2.9.22
  policy getter is 0x43d75a (ldrb [0x20004d85], the byte after the flags at 0x20004d84; 8.4 0x43d0da ldrb [0x20004914]
  after flags 0x20004913). Correct value for Kalani: new_address 0x0043D75A.
- E1a display_ble_slave_proc_callbacks.c (922-gated; <922 keeps the old void body, byte-identical):
  APP_BleSlaveWaitSecurityRequestEvt 0x474688 now `audio_ble_slave_open_followup(uint32_t generation)`: posts 0xc2
  {param = generation} to profile ctx (0x20076554) handler +0x56; alloc fail -> L2 1496 + re-arm 1000 ms.
  app_ble_enc_flag_set_474702, APP_BleEncOnSmpStart 0x474720 (L3 1521, 60000 ms grace), APP_BleEncOnSmpFail 0x4747cc
  (L2 1533, 100 ms), APP_BleEncTimeoutCancel 0x47483c (L4 1547; generation++, clears 0x2007731a/0x2007731b and the
  6-byte 0x200762f8). RAM: gen 0x20077286, grace 0x20077318, 0x2007731a, 0x2007731b, flag 0x2007731d, addr 0x200762f8
  (all inside the stock zero range, plain .bss). Profile ctx = 0x20076554 confirmed via APP_SlaveStartSecurityRequestEvent
  (922 0x4745f0 uses 0x20076558 slave ctx +0x20 and 0x20076554 +0x56, 8.4 uses 0x20074f40/0x20074f3c).
  Callers' declarations (display_ble_slave_proc_msg.c, pb_service_pair_mgr.c) use SLAVE_WAIT_SEC_CB: the (uint32_t)
  prototype cast to void(*)(void) for 922, the old name otherwise. pb_service_pair_mgr.c now includes g2_fw_version.h.
  922 PB_RxSecAuth 0x4d0836 still removes 0x474689 (checked).
- E1b display_ble_comm_proc_msg.c (922 _bleCommProcMsg 0x4c8530), conn && DmConnRole==1 at each site:
  0x2a after the log: flag_set(0) (0x4c8ad2); 0x2b after DmSecGenerateEccKeyReq: SmpFail + flag_set(0) (0x4c8c58);
  0x2c after the log, status 0 only: TimeoutCancel (0x4c8d66); 0x31 after the log: SmpStart + flag_set(1) (0x4c8c1c).
- Bar: di 2723/2723, 19 unresolved ok; ident = 238 baseline; DFU_SAME, HCI 924, adv 1, display 2, faults 0, BINEQ.
- STILL HALF-WIRED at runtime (no tag): event 0xc2 is handled in the 922 _bleSlaveProcMsg, and the arm sites are there
  too. E1c = 922 _bleSlaveProcMsg 0x472088..0x473d30 (about 7.3 KB vs 8.4 2422 B; 0x471f5e..0x472088 is a separate
  slave DM callback wrapper). d1/slave922.dis, d1/slaveproc_ndiff.txt.

### 20:03 — E1c map: 922 _bleSlaveProcMsg 0x472088..0x473d30 (plan; nothing in tree yet)
- Dispatch (d1/slavepm922.dis): 5/13/14 0x472130, 9/10 0x472146, 0x15 0x4721d2, 0x47 0x4721dc, 0x48 0x472252,
  0x21 0x47230c, 0x22 0x472488, 0x16 0x472624, 0x27 0x47268c, 0x37 0x472934, 0x28 0x472a04, 0x39 0x472cd6 (new),
  0xc6 0x472d84 (new; adv watchdog caller), 0xb6 0x472dc4, 0xb7 0x473216, 0xbc 0x4732c4 (new), 0xc2 0x47352c (new, ENC),
  0xbe 0x473766 (new), 0xbd 0x473788 (new), 0xb5 0x4738dc, 0xad 0x4739ac, 0xb8 0x473a58, 0xba 0x473ac0, 0xbb 0x473b9c.
  Case 5/13/14 now calls 0x471f5e (slave DM callback wrapper: diag 0x4c831e/0x4c842e, then 0x4c9dae(*0x2007655c, msg)).
- 0xc2 (decoded): gen=hdr.param; gen != *0x20077286 -> L4 920 "[ENC] stale timeout gen=%u (cur=%u), drop" (0x10800000);
  profile ctx +0x54 == 0 -> done; close-pending 0x2007731c set -> L2 928 "[ENC] close retry (no CLOSE_IND within
  confirm window)" (0x08000000), AppConnClose(connId), push_delayed(cb, gen, 5000); else L1 933 "[ENC] timeout disc
  (bonded=%d, smp=%d)" (bonded 0x20077319, smp 0x20077318; 0x04800000); memcmp(0x200762f8, peer 0x200762f0, 6): same ->
  storm 0x2007731a++ (sat 255), else copy + storm=1; ble_diag_sec_mic_fail(1,1,0); storm>=3 -> L1 953 "[ENC] storm: %d
  consecutive timeouts same peer, backoff adv restart %dms" (30000, 0x04800000) and 0x2007731b=1; then 0x2007731c=1,
  AppConnClose(connId), remove + push_delayed(cb, gen, 5000).
- 0x27 ENC part: remove cb; gen++; 0x20077318=0; 0x2007731d=0; productModeGet()==0 -> push_delayed(cb, gen, 30000)
  (8.4: param 0); peer = 0x4cb3d2(conn): copy to 0x200762f0 and bonded 0x20077319 = 0x482c04(type, peer)!=0, else zero
  both; new "[CONN] connId=%d peer=... type=%d bonded=%d" log; the open watchdog is 0x474b1d (FUN_0046fab0), not 0x46f350.
  Other 922 changes in 0x27: 0x20077312/16/17 cleared, 0x474519 timer removed, 0x473fd8(0,0), line 646, etc.
- 0x28 ENC part touches cb/gen/0x2007731d/0x2007731c/0x2007731a/0x200762f8/0x2007731b (0x472a12..0x472c22).
- Plan: port _bleSlaveProcMsg case by case (one commit per case group, R4b style), 0x27/0x28/0xc2 first; tag only when
  every case is in.
- E1c 0x27 full decode (922 0x47268c..0x472934) vs 8.4 0x46ea4a (8.4 _bleSlaveProcMsg really starts at 0x46e764;
  functions.tsv row starts mid-case at 0x46eb22, Inferred):
  role==1: clear 0x20077312 (= 8.4 unpair flag 0x20075bf3; 922 0x28 loads it in the same slot, 0x472ae0 vs 0x46ecc6),
  0x20077317, 0x20077316; remove_delayed(0x474519 = ble_slave_post_evt_bd_474518); APP_BleAdvSuppress(0,0)
  ("phone_connected", no deadline); slave ctx +0x20 = 0; diag connect_start(1, app_db_paired_count(0)!=0),
  link_open(1), conn_params_set(1, m+16, m+18, m+20); appSlaveConnOpen; _bleSlaveRequestMtuExchange; ENC block as above;
  remove + push_delayed(0x474b1d = 922 _bleSlaveSyncConnectEvt, changed 0.534, also needs its 922 port, 1, 3000);
  L3 646 open log; L4 655 "[CONN] connId=%d peer=%02X..(peer[5]..peer[0]) type=%d bonded=%d" (0x12400000);
  L3 664 paired count; DmConnReadRssi(conn); remove + push_delayed(0x473f83 ble_adv_watchdog_post_473f82, 0, 5000).
  C names: app_db_paired_count = audio_ble_pair_count, AppDbFindByAddr = audio_ble_pair_record_find_47ad74,
  DmConnPeerAddr/DmConnPeerAddrType/DmConnReadRssi/AppConnClose as named; memcmp 922 0x47cebc, __aeabi_memcpy 0x439be4;
  ble_diag 0x4cc9a4 = ble_diag_sec_mic_fail.

### 20:03 — E1c-1: 922 _bleSlaveProcMsg case 0x27 (DM_CONN_OPEN_IND) + new case 0xc2 (ENC timeout) (build dj)
- display_ble_slave_proc_msg.c: 922 0x27 body per the decode above (lines 646/655/664; ENC gen++/grace/flag reset and
  arm with gen; peer copy + bonded; suppress "phone_connected"; RSSI read; 5 s ADV watchdog post). <922 body unchanged
  (#else). 0xc2 case per the 0x47352c decode (stale drop L4 920, close retry L2 928, timeout disc L1 933, storm L1 953).
- New RAM in display_ble_slave_proc_callbacks.c: bonded 0x20077319, close pending 0x2007731c, peer 0x200762f0;
  in proc_msg.c 0x20077316/0x20077317. The unpair flag is 922 0x20077312 (existing C var).
- Interim (still no tag): 0x27 arms the 8.4-era open watchdog instead of 922 0x474b1c; 0x28 is not yet ported, so the
  922 disconnect clears (close pending, unsuppress phone_connected 0x472b36, storm/addr) are missing. Nothing reads the
  suppress slots yet (only the uncalled watchdog check), and 0xc6 has no case yet, so the ADV watchdog post is a no-op.
- Bar: dj 2723/2723, 19 unresolved ok; ident = 238 baseline; DFU_SAME, HCI 924, adv 1, display 2, faults 0, BINEQ.
- Next: 0x28, 922 _bleSlaveSyncConnectEvt 0x474b1c, 0xc6/0xbc/0xbd/0xbe/0x39, then the remaining changed cases.

### 20:10 — E1c-2: 922 _bleSlaveProcMsg case 0x28 (DM_CONN_CLOSE_IND) + _bleSlaveSyncConnectEvt line (build dl)
- 0x28 (922 0x472a04): remove ENC cb, gen++, 0x2007731d=0; close pending set -> clear it (link close stage 5), else storm
  0x2007731a=0 and memset 0x200762f8; remove _bleSlaveSyncConnectEvt; ctx +0x20=0; link flags (922 0x20077313) &=0x80;
  L3 712 disconnect log; link_close stage = unpair 4 / ENC close 5 / reason stage (0x4719ac); remove the disconnect
  followup (0x4745f1) and the ADV watchdog post (0x473f83); security_state(0) (922 0x4c9714); ctx +0x54=0;
  APP_BleAdvUnsuppress(0); tpl reset, tx/rx queue clear; unpair -> remove pair, L3 745, 0x20077316=0, adv restart 5 s;
  else 0x20077316=0, and adv restart 30 s after an ENC storm (L2 760 "enc-storm backoff", 0x08400000, clears 0x2007731b)
  or 1 s (L3 763).
- Correction to the 20:03 entries: 922 0x474b1c is the same _bleSlaveSyncConnectEvt as the C audio_ble_slave_open_watchdog
  (L4 log + security_state(event)); functions.tsv "changed 0.534" counts its literal pool. Only its line moves: 1603 (922),
  now gated. The interim TODOs are removed. functions.tsv row (0x0046FACC FUN_0046fab0, Unverified) left as is.
- Note for Kalani's Strong-row list: 922 0x4cc64a (row "APP_BleAddressGet", Strong) is called here as
  ble_diag_conn_params_get(1) right before ble_diag_link_close, consistent with it being mismatched.
- With 0x27, 0x28 and 0xc2 in, the ENC grace path is wired end to end. Still no tag: the remaining 922 _bleSlaveProcMsg
  cases (0x39, 0xc6, 0xbc, 0xbd, 0xbe new; 0x15/0x16/0x21/0x22/0x37/0x47/0x48/0xad/0xb5..0xbb changes and line moves)
  and the 5/13/14 wrapper 0x471f5e are next.

### 20:17 — E1c-3: 0x471f5e wrapper + 9/10, 0x16, 0x21, 0x22, 0x47, 0x48 (build dm, commit a4bdcc35d)
- 0x471f5e is the 922 dmSlaveAdvStopOnDisconnect (case 5/13/14 when role 1): before the GATT update it feeds the ATT
  aggregation: idle = ble_att_agg_enabled()==0; status!=0 -> ble_att_agg_track(1,conn,evt,m+10,status), else
  ble_att_agg_close(1,conn,evt,m+10); then GattValueUpdate(*0x2007655c,msg) when status 0 (unchanged). In
  display_ble_slave_adv_stop.c, 922-gated.
- 9/10 (0x472146): L4 474, then for evt 9 with agg idle the same close/track. 0x16 MTU line 595.
- 0x47 (0x4721dc) / 0x48 (0x472252): L2 512 / 524 "[ADV] SET_START|SET_STOP failed status advState" (mask 0x08800000,
  advState = link_state +0x57), 0x48 log 520.
- 0x21 (0x47230c): 533, L2 538 START failed; tier = advState!=0 with L3 547 "tier fast->slow" on 0->1 (new RAM
  0x20077315); 0x20077316=0; kick pending (0x20077317) -> L3 553 + AppAdvStop.
- 0x22 (0x472488): 561, L2 566 STOP failed (with blockRestart, mask 0x08c00000), ring 575; kick pending -> dm state 0
  APP_BleSlaveAdvStartEvent(0) else L3 587 defer.

### 20:27 — E1c-4: 0x37, 0x39, 0xc6, 0xb6, 0xb7, 0xbc, 0xbd, 0xbe, line moves, _bleAdvInit (build do)
- 0x37 (0x472934): 674/677; dbHdl!=0 and peer addr (0x482d6c) -> copy to 0x200762f0, bonded (0x20077319)=1.
- 0x39 new (0x472cd6) DM_CONN_READ_RSSI_IND: role 1: ok -> ble_diag_rssi_sample(1,rssi) + L4 774, else L2 776.
- 0xc6 new (0x472d84): this is a 10 s RSSI poll while the phone link is up, not an ADV watchdog: conn && role 1 ->
  DmConnReadRssi + re-post 0x473f82 in 10 s. (The a12 names ble_adv_watchdog_post_473f82 / EVEN_SLAVE_ADV_WATCHDOG_EVT
  are misnomers; left as is.)
- 0xb6 (0x472dc4): 798; new drops "phone connected" (L4 803) and "suppressed" (slots 1/5/4, L3 809); dm 0 path adds
  tier=0, kick=0, APP_BleAdvUnsuppress(3) and the 1 s start confirm (0x4719d6); dm 1/3 kick handling (843/847/849);
  lines 826/835/837/853.
- 0xb7 (0x473216): 862/865, kick=0.
- 0xbc new (0x4732c4) ADV kick: reason wear/box/key/internal; drops: phone connected 876, product mode, debounce
  500 ms 884 (new RAM 0x20076560), not advertising 890; L3 894 kick->fast; 0x20077316=0, cancel 0xbd, gen 0x20077284++;
  dm 1 -> kick=1, AppAdvStop, restart in 2 s; dm 3/5 -> kick=1; else restart now.
- 0xbd new (0x473788) start confirm: generation check; dm 1 or connected -> clear retries; dm 3 -> re-arm 1 s; else up
  to 3 retries (L1 997) then L1 1000 + persist 0x10705 {..,1,1,dm} and clear.
- 0xbe new (0x473766): APP_BleAdvWatchdogCheck + WsfTimerStartMs(0x20075f34, 10 s). The timer (g2_ble_adv_wd_timer,
  a12) gets its handler/event in the 922 APP_SlaveHanderInit, not ported yet, so 0xbe cannot fire in the sim yet.
- 0x4719d6 new: ble_slave_adv_confirm_arm_4719d6 (gen 0x20077284++, post 0xbd in 1 s).
- Line moves: 0xad 1027/1029, 0xb5 1013/1017, 0xb8 1045, 0xba 1052/1056.
- _bleAdvInit (0x4719fa, display_ble_adv_init.c): test mode adds APP_BleAdvSuppress(2,0) (line 265); normal mode is
  60 s fast with "%ds" message (271, mask 0x0c400000, arg 60); after DmAdvSetAddrType: tier=0, 0x20077316=0,
  AppAdvStart(1), start confirm arm, Unsuppress(4), Unsuppress(5), AppSetBondable(1).
- Not testable in the sim: 0xbe (timer never started), 0xbc (no poster until the gesture/box/wear callers land),
  0x39/0xc6/0x37 bonded path and 0xbd retries (need a phone link / ADV failure).
- Remaining before the tag: none of the _bleSlaveProcMsg cases. Next: peer ids 8/9 + 0xc7 switch/handoff, Ring Touch +
  gesture + 0x4adc86 gatt_stall + 0x4ade00 hook, _bleRingReceiveData, AppDiscProcAttMsg, then translate/conversate/
  evenhub/i18n.

### 20:33 — status: _bleSlaveProcMsg 922 complete; next stage = peer ids 8/9 + 0xc7 (nothing in tree yet)
- Every 922 _bleSlaveProcMsg case (dispatch 0x472088..0x473d00, tail 0x473d00 emit unchanged) and the 0x471f5e wrapper
  are ported (E1c-1..4). The ENC grace / ADV kick-confirm units are wired end to end except the 0xbe timer init and the
  0xbc posters, which belong to APP_SlaveHanderInit / gesture / box / wear stages.
- (Done 20:39/20:45, see below.) Peer-id stage: APP_MasterCleanupRingUnpair 922 0x4b3780 (660 B vs 612 B; C display_ring_unpair_cleanup.c;
  20 hunks in v22922/tp/central/APP_MasterCleanupRingUnpair.ndiff), _masterProcMsg 0xc7 (0x4b0c4c, mismatch log 2404),
  APP_MasterOnPeerRingUnpairReq 0x4b1c7c (UX id 9), APP_MasterSwitchOnOldLegDisc 0x4b3108 + _switchHandoffTimeoutEvt
  0x4b3020 (UX id 8), 0x20077301 writers, RPC senders in 0x47dfe4. Land them together so 0xc7 has its poster.

### 20:34 — APP_SlaveHanderInit 922 (build dp, commit 84d962f86)
- 0x473dc0: line 1126; after _bleAdvNameSet: APP_BleAdvSuppress(4 ble_not_ready, 0) (released by _bleAdvInit),
  ADV watchdog timer 0x20075f34 handlerId=handler, event 0xbe, WsfTimerStartMs 10 s. Boot path; sim unchanged
  (8 s run, the first 0xbe tick is at 10 s).

### 20:39 — peer ring unpair: UX id 9 -> 0xc7 -> APP_MasterCleanupRingUnpair 922 (build dq, commit 1b267cbc8)
- UX id 9 (0x47ed3a): len >= 14, addressed role, master arm -> APP_MasterOnPeerRingUnpairReq(msg+6, msg[12]!=0).
- APP_MasterOnPeerRingUnpairReq 0x4b1c7c (events.c): 18-byte EVEN_MASTER 0xc7, status = flag, addr = msg+12, len 6;
  alloc failure L1 2808.
- _masterProcMsg 0xc7 (0x4b0c4c): master arm with ring MAC set; ring id vs stored MAC (record +12), mismatch L2 2404;
  else cleanup(flag ? ring id : NULL).
- APP_MasterCleanupRingUnpair 0x4b3780: lines 3673/3708/3713/3724; adds _reconnStop("unpair-cleanup") and scan stop
  (ctx +0x58 -> +0x59=0, AppScanStop); the hand-record block is now the forget helper 0x4b3718 (which RPCs the master
  from the other arm); NULL record -> L2 3702 "no ring addr..., skip bond clear"; cancel uses flag 0x100 (unpair).

### 20:45 — ring switch handoff: APP_MasterOnDominantHandChangedEx 922 + UX id 8 (build dr)
- 0x4b3284: generation 0x20077276++, handoff pending 0x20077302=0, cancel _switchHandoffTimeoutEvt; lines
  3522/3527/3532/3571/3590/3610. Owner, not silent, peer still has the ring -> record {txId 0x20077278, delay
  0x200003dc, silent 0x20077303, pending} and wait 2 s (L3 3566) instead of connecting. Non-owner cancel/silent
  disconnect first records the old-leg handoff (0x20077304 / 0x2007727a / 0x200762e8, first change wins); cancel
  uses flag 0x200 (switch close -> RPC_RingSwitchDiscReceiptToPeer, already in proc_msg).
- 0x4b3020 take helper, _switchHandoffTimeoutEvt 0x4b3078 (L2 3480, connect with the stored delay),
  APP_MasterSwitchOnOldLegDisc 0x4b3108 (target mismatch L2 3494, not taken L4 3498, else L3 3503 and connect now).
- UX id 8 (0x47ed1e): len >= 14, addressed role -> APP_MasterSwitchOnOldLegDisc(u16 msg+6, msg+8).
- Not testable in the sim (need two arms and a ring): ids 8/9, 0xc7, cleanup, handoff.

### 20:52 — one-off 15 s tick sim (cur dr build vs stock 922), not part of the bar
- v22922/ticksim.sh (renode/tick-cur|stock.resc/.log): match-mode boot, 1 s markers after 8 s, hooks on the 0xbe call
  site (cur 0x4813b6 / stock 0x473766) and APP_BleAdvWatchdogCheck entry (0x4eb6dc / 0x474180).
- Both fire be_case + wd_check exactly once between T=10 s and T=11 s; nothing else differs after 8 s (adv 1,
  display 2, faults 0 in both). Known boot-time differences seen in the full-log diff were already there at 19:28
  (bod runs): OTA pointer after 0.01 s (cur 0xAFD1363A, stock 0) and 5 extra pwrctrl AudioADCPowerStatus reads in stock.

### 21:05 — Ring Touch unit + ring rx 922 (builds dt, du)
- app_ble_central_events.c (922): _ringTouchArmOnBleTask 0x4ad664 (L3 709/735/742), APP_MasterRingTouchAckOnBleTask
  0x4ad808 (L2 754, L3 758), _ringTouchTick 0x4ad918 (target gen / epoch / relink drops 778/787/800; close retry
  817; close ineffective 824 -> 60 s nagging; resend 847/849; after 3 resends gatt_stall(2) 0x4adc86 + flush kick,
  drop limit 874 or close 883), APP_MasterRingTouchArm 0x4add94 (post 0xc8, alloc fail L2 906),
  APP_MasterRingTouchArmOnEncrypt 0x4ade00, active getter 0x4ade08, APP_MasterPublishRingLinkReadyEvt 0x4b2f10
  (touch still pending -> L1 3399 + flush kick, then publish). New RAM: epoch 0x2007727c, armed gen 0x20077280,
  seen gen 0x20077282, drop rounds 0x20077310. Each branch checked against v22922/d1/touch922.dis.
- Callers: _masterProcMsg 0xc8 -> arm, 0xc9 -> tick; _bleCommProcMsg 0x2c master role arms after
  Thread_SendEvtToRingTask(0x10) (closes the D1d-2 TODO); ring task handler (thread_ring.c, d1/ringthread922.dis)
  posts the arm after the glasses-status send in PAIR_CMPL and RECONNECT_RING, idle period 1000 -> 800, lines
  321/327/338/348; the 3 s ring-task timer now runs APP_MasterPublishRingLinkReadyEvt.
- profile_ring.c (d1/ringrx922.dis, d1/ringpm922.dis): _bleRingReceiveData 0x4da06e rx sampling (first packet L3 254,
  60 s summary L3 259, else L4 264 0x10000000) and the touch ack on notification 0x89 0x01 from the active conn;
  0x4da05c reset on master connect (0x27); epoch getter 0x4d9dd8. APP_BleRingProcMsg lines 313/328/332/364/371/391.
  C keeps the service_handles NULL check that 922 dropped (same result when set).
- Not testable in the sim (no ring): arm/ack/tick, resend/close/nag paths, publish warning, rx sampling.
- Bar dt (unit + callers): ident 238 DIFF identical, DFU_SAME, HCI 924, adv 1, display 2, faults 0, bin==link.
  Bar du (adds ring proc-msg lines): ident 238 DIFF identical, DFU_SAME, HCI 924, adv 1, display 2, faults 0, bin==link.
- Gesture processor 922 rewrite (process_gesture_data 0x517640..) is the touchpad side (post_bc(2) + kick_post(3)),
  not the ring touch unit; it stays its own next stage.
- Next: gesture processor 922 rewrite (+ its 0xbc/kick posters), AppDiscProcAttMsg 0x549350 (ATT agg callers), the
  ring task msg handler 0x4da848 / exit 0x4dae0e line check, then translate, conversate, evenhub, i18n.

### 21:15 — boot differences vs stock explained (no code change; v22922/otasim.sh, renode/ota-*.log)
- One-off 2 s boots with write watchpoints on OTAPOINTER 0x40020264 and read watchpoints on pwrctrl 0x400211a0..bc,
  for cur/stock 922 and cur/stock 8.4.
- OTAPOINTER 0xAFD1363A at 0.01 s (ours only, 922 and 8.4 alike): written by g2_recovery_arm_early (922 pc 0x53ad20,
  8.4 0x531a14) from low_level_init: the deliberate OpenCFW self-recovery arm (MRAM recovery key, self_recovery.c,
  docs/reference/self-recovery-arming.md), not uninitialised RAM, not a sim artefact, not a port gap. It is cleared by
  g2_recovery_disarm_on_advertising (pc 0x53ad8e, val 0) when advertising starts, so OTAPOINTER_AFTER_8S is 0 in
  both. Not stock behaviour by design; leave as is.
- 5 extra pwrctrl reads in stock: am_hal_spotmgr_pcm2_0_simobuck_lp_autosw_init (stock 922 0x5b5618, ours 0x5c52fc).
  Both write the same values to 0x400211a0/a4/a8/ac/b4/bc (0, 800, 450, 600, 250, then clear bits 1 and 0); IAR
  emits a dummy read before each full-width volatile bitfield store (a4/a8/ac/b4/bc), GCC stores directly. Same
  register writes, no missing call. Same in 8.4 (stock 0x5a6c14 vs ours 0x5bc50e).

### 21:18 — gesture processor 922 rewrite + ring task line check (build dv)
- service_gesture_processor.c (922 body, checked against v22922/d1/gesture922.dis, stock 0x5172b0..0x517788):
  read status != 0 -> L1 97 "read touch data failed" (0x04400000) and return; prox >= 3 -> L1 112 invalid data
  (0x05000000) and return; data log 128; prox forwarded only when non-zero and changed (L3 132, cell, wear sync 3);
  slider log 146; error reset 149 + trace 0x30105 {3,0,0,0,0} (ROM 0x7ac914); PRESS posts 13 then
  ble_slave_post_evt_bc_4744c8(2) + ble_reconn_kick_post_4b2774(3) (the last unwired kick-post / 0xbc poster);
  LONG with click count 2 -> L3 183 CLICK_THEN_LONG_PRESS (input 17), else L3 186 LONG_PRESS (input 3), both
  0x0c400000. Older versions keep the old body (#else).
- Ring task: _thread_msg_handler 0x4da848 (line 192, ids 2/0x80/0x400/0x1000) and app_ring_enable_touch 0x4da944
  (240/249/253) match C; _thread_exit lines were already gated (367/369). No change needed.
- Not testable in the sim: touch reports (no touch IRQ in the boot sim).
- Bar dv: ident 238 DIFF identical, DFU_SAME, HCI 924, adv 1, display 2, faults 0, bin==link.
- AppDiscProcAttMsg 922 (0x549350..0x549a80, ~1.8 KB, d1/appdisc922.dis dumped) is next.

### 21:28 — AppDiscProcAttMsg 922 (0x549350..0x549a80) (build dw)
- display_ble_discovery_process.c gets a 2.2.9.22 body. The old body and invalid_open stay under #else, so older versions are byte-identical (ident matches the 238 baseline).
- Changes: logger lines 0x2b5/756/757/822/929/953. Config-failed now logs at level 4 with mask 0x10400000.
- invalid connId: the WARN/ERR/INFO ladder now uses the log-enabled getter. The level-1 arm adds a rate-limited compact record (0x04400000) and connId is passed.
- Failure report through ble_att_agg_record 0x4c8404 (role, conn, evt, hdl msg+10, norm, raw, x):
  - service: when raw or norm is not 0/0x79, x=0;
  - char: raw 0/0x79/10 counts as ok, x=0;
  - config evt 5/9: raw not 0/0x79 and no sec retry; norm=2, x=ctx ? ctx[18] : 0;
  - other evt in state 2 with a bad raw: same arguments.
- "[DISC] fail norm/raw" (L4, 0x10800000) at lines 781 (service) and 859 (char) before the idle clear and dispatch 5.
- The sec retry (raw 5/0x0f, sec level 0) now also needs row+14 clear; the row+14 restart still comes first.
- Bar dw: 2723/2723, 19 unresolved ok; ident = 238 baseline; DFU_SAME, HCI 924, adv 1, display 2, faults 0; cur-sim bin == link bin.
- Can't be tested in the sim: there is no GATT discovery against a peer in the sim, so all of these paths are hand-checked against the stock disassembly (v22922/d1/appdisc922.dis).

### 21:33 — translate UI 922 map (plan only; nothing in the tree)
- translate_ui.c has no 922 gate yet. The menu framework it depends on (M1..M8) is done and live. Disassembly is in v22922/d1/transui922.dis (0x6073f4..0x608d18, 34 functions).
- Function starts: create_src_container 0x6073f4, create_dst_container 0x60759e, main_page_create 0x607738, ui_init 0x6077d8, ui_deinit 0x6078bc, main_page_input_event_handler 0x607910, translate_input_event_handler 0x60797c, (0x607a40, 0x607a90), lang_list_load 0x607ac6, (0x607c2c exit helper), menu_timeout_converge 0x607c46, (0x607cb2/0x607cba/0x607cd0/0x607ce8), menu_cb 0x607d24, ui_fsm_handler 0x607e8c, gif_complete 0x608140, display_main_page 0x6081a4, text_refresh_check 0x608228, text_update 0x6082c0, (0x608444, 0x6084a8), lang_applied 0x608530, lang_failed 0x6086d0, (0x60874c, 0x6087fe), mode_change_anim_done_cb 0x60881c, (0x608874), mode_change 0x6088ac, display_loading_page 0x608a0c, pause 0x608aec, resume 0x608ba8.
- Order for the next stage: leaves and containers, then lang_list_load and menu_cb/timeout_converge (menu_set_custom/clear_custom), then the fsm_handler with lang_applied/failed and mode_change, then the translate.c page/exit paths (0x463388(5), 0x607c2c) and LangSwitchReq 0x5e6868. Commit it only as one wired unit with the bar. Conversate (0x5C71B0) and evenhub_menu (0x4F2B78) come after, then i18n.

### 21:38 — translate UI T1: log line moves (build dx)
- translate_ui.c: all 30 TUI_LOG sites use TUI_L(922, old) = G2_FW_SINCE(2,2,9,22,...). ndiff of every 8.4 body against its 922 body (v22922/d1/tui_*.ndiff) shows only line changes for: gif_cb 0x56, pair 0x74, src 0x91/0x99, dst 0xb8/0xbf, main 0xcf, init 0xea, deinit 0xef, page input 0xfc, input 0x10a/0x10e, gif_complete 600, refresh 649, text 672/690/695, mode_cb 859, pause 950, resume 979. In functions that change further, only the lines moved here: fsm 550/554/558/568/580/584, display_main 636, mode 876, loading 925/938. The link shows 979 and the fsm lines.
- No logic change. Still open (T2, one wired unit):
  - FSM 12 events (table ROM 0x6e4e54: [1][8] -> 0x60874c exit_reminder 922 with arg 2/3/4; [1][10] lang_applied 0x608530; [1][11] lang_failed 0x6086d0);
  - lang_list_load 0x607ac6 with helpers 0x607a40/0x607a90 (nodes 0x2006b304, labels 0x2006b804, keys 0x2007104c, count 0x200773fc, menu cfg 0x20004944, cur 0x20004d97, pending 0x20004d98, req 0x20076e54, timer 0x20076e58);
  - menu_cb 0x607d24 with timer 0x607cb2..0x607ce8 and converge 0x607c46;
  - menu publish 0x6084a8; display_main calls 0x607c2c first; loading calls menu_set_custom(0,0,5,0); mode_change 0x6088ac body; mode-switch notify 0x6087fe -> 0x5e6994.
- Bar dx: 2723/2723, 19 unresolved ok; ident = 238 baseline; DFU_SAME, HCI 924, adv 1, display 2, faults 0; cur-sim bin == link bin.

### 21:45 — translate UI T2 scope (plan; nothing in the tree) + fresh track4
- T2 callers and sites (one wired unit, all 922-gated):
  - translate_fsm app_open 0x6090bc -> lang_list_load 0x607ac6.
  - display_main 0x6081a4: 0x607c2c first (req=0, pending=-1, stop timer), clean (0x450184), page, dst, src, pair, then menu publish 0x6084a8 (count 0 -> set_custom(0,0,5,0); else cfg 0x20004944 +4 = text "ID_TRANSLATE_FROM", set_custom(cfg,1,5,0), submenu_set_selected(cfg, cur), check_deadlines-cb 0x468a48(0x607cb3)).
  - loading 0x608a0c: set_custom(0,0,5,0) after the BLE check, before the notify log.
  - translate.c display exit 0x60708c: menu_clear_custom(5) 0x463388, then 0x607c2c, then ui_deinit.
  - menu_cb 0x607d24 (registered as node +16 by lang_list_load): idx out of range or == cur -> 0x462d52; else req = begin_loading 0x4685ce, pending = idx, start timer 0x607ce8 (6600 ms, cb 0x607cba -> converge); master: LangSwitchReq(key, strlen) 0x5e6868, log line 476.
  - converge 0x607c46 (line 409, L2 0x08400000). lang_applied 0x608530 (lines 759/766/800): copy the key into session+1, call 0x608d18 (label), set dst label text to session+0x13 if valid. lang_failed 0x6086d0 (line 810).
  - exit_reminder 922 0x60874c: arg 3 unsupported (5 s, flag 0) / 2 ID_EVEN_AI_NETWORK_ERROR / 4 ID_TRANSLATE_SOMETHING_WRONG_CLOSE / else END_SAVED (flag 1).
  - FSM table ROM 0x6e4e54 (3x12; [1][8] = 0x60874c, [1][10] = 0x608530, [1][11] = 0x6086d0), event-name table 12 (RAM 0x20004974).
  - pb_service_translate.c: APP_PbTranslateTxEncodeLangSwitchReq 0x5e6868 (new) and the mode-switch encoder at 0x5e6994 (notify 0x6087fe passes ctx+0x24).
  - translate.c page handler popup checks 0x468c8a/0x468c92 (still open).
- Until T2 lands, translate_fsm's UI events 10/11 hit the UI FSM's "UI event is invalid" log. This was already the case before today, and nothing crashes.
- track4 -v at 21:39 (build dx tree; v22922/track-dx.out): changed-done 180, changed-todo 258, changed-noC 110; removed-handled 72, removed-todo 23, removed-noC 73; const-done 344, const-todo 19, const-noC 1; remap-done 28, remap-moved 16, remap-todo 34, remap-noC 33; added covered 57 of 213, uncovered 156 spans / 64088 bytes.
  - At 12:43 it was changed-done 146, changed-todo 288, added covered 29.
  - Largest changed-todo: navigation_ui_reflash_page_handler, loggerSetting_common_data_handler, evenhub_data_parser, APP_BleServerDiscCback, _SyncScheduleManagerThreadHandler, dashboard_async_update_data, evenhub_ui_*.
  - Largest added: evenhub_menu 0x4F2B78 (3996 B), conversate UI 0x5C71B0 (3388 B), evenhub_data_parser 0x4EC2E0 (2910 B), 0x51EC16 (2370 B), 0x59F744 (2294 B).

### 21:54 — translate UI T2: language-switch menu, wired (build dy)
- Correction: the "21:45" entry above was written at about 21:39 Mac time.
- translate_ui.c (2.2.9.22 gated):
  - UI FSM 12 events (table ROM 0x6e4e54: [1][8] exit_reminder_60874c, [1][10] lang_applied_608530, [1][11] lang_failed_6086d0), so translate_fsm's events 10/11 now reach real actions.
  - Language-switch menu functions:
    - list load 0x607ac6 and helpers 0x607a40/0x607a90 (nodes/labels/keys, count capped at 40, cur from the session src key, line 392);
    - menu_cb 0x607d24, which needs master and a req before LangSwitchReq + line 476;
    - one-shot 6600 ms timer 0x607ce8/0x607cba/0x607cd0;
    - converge 0x607c46 (line 409);
    - reset 0x607c2c;
    - publish 0x6084a8 (ID_TRANSLATE_FROM node, set_custom(cfg,1,5,0), select cur, deadline cb 0x607cb2);
    - lang_applied (759/766/800: report done/value, src key, label update, lang label text, select);
    - lang_failed (810);
    - exit_reminder 922 (arg 3/2/4/else).
  - display_main calls reset first and publish last. The loading page calls set_custom(NULL,0,5,0).
- Data: .data cells cfg node 0x20004944 (children = nodes), cur 0x20004d97 = -1 and pending 0x20004d98 = -1, from the stock 922 init image. Option ROM 0x7b8f08 = {"ID_GENERAL_SWITCH_FAILED", NULL}. Event names table: 12 + NUM.
- menu_page.c: menu_set_deadline_cb_468a48 (stores aux2 0x200769f4, which check_deadlines already calls).
- pb_service_translate.c: APP_PbTranslateTxEncodeLangSwitchReq 0x5e6868 (cmd 0xa4, tag 9, bytes(8), lines 191/208, hex dump, master notify). ModeSwitch lines are 227/240 (0x5e6994 is the same body).
- translate_fsm app_open calls lang_list_load (0x6090bc). translate.c display exit calls menu_clear_custom(5) then reset before ui_deinit (0x60708c/0x607092).
- Checked against stock disassembly: LVGL timer calls (0x469ca2 create, 0x469de8 lv_timer_set_repeat_count by its assert string, 0x469d2a delete); 0x4a6e6e lv_label_set_text; 0x44deac strncpy; on_select ABI (arg = node +20).
- Bar dy: 2723/2723, 19 unresolved ok; ident = 238 baseline; DFU_SAME, HCI 924, adv 1, display 2, faults 0; cur-sim bin == link bin.
- Can't be tested in the sim: the whole language-switch flow needs a phone ctrl message and menu input.
- Still open in translate.c: the page handler's menu display-off checks (0x606d06 menu_display_off_get / 0x606df2 menu_display_restore, plus the 0x44/0x45 key swap at 0x606cf8). The same pattern exists in the evenhub, navigation and conversate handlers and in inputEventDataHandler, so port it as one cross-page unit.

### 21:57 — track4 after T2 + what is left before the 2.2.9.22 tag
- track4 -v on the dy tree (v22922/track-dy.out): changed-done 180, changed-todo 258, changed-noC 110; removed-handled 73, removed-todo 23, removed-noC 72; const-done 344, const-todo 19, const-noC 1; remap-done 28, remap-moved 16, remap-todo 34, remap-noC 33; added covered 57 of 213, uncovered 156 spans / 64088 B.
  - Only removed-handled/noC moved (exit_reminder). The translate UI spans were already outside the uncovered list.
- Left before the tag (largest first):
  - added: evenhub_menu 0x4F2B78 (3996), conversate UI 0x5C71B0 (3388), evenhub_data_parser 0x4EC2E0 (2910), 0x51EC16 (2370), 0x59F744 (2294), 0x561C0C (1940), 0x5C0CEA (1626), plus about 150 smaller spans;
  - changed-todo, top: navigation_ui_reflash_page_handler, loggerSetting_common_data_handler, evenhub_data_parser, APP_BleServerDiscCback, _SyncScheduleManagerThreadHandler, dashboard_async_update_data, evenhub_ui_* (reflash/page_create/rebuild), health_ext_widget_page_create, ui_Screen1_screen_init, ui_display_thread_handler;
  - remap-todo 34 (top: _bleCommProcMsg, dmConnSmExecute, _bleConnParaConnectEvt, onboarding_animation_init, Translate_ui_event_handler, appDiscPrintDescInfo, health_data_save_mult);
  - const-todo 19; removed-todo 23;
  - changed-noC 110 / remap-noC 33 / removed-noC 72 need a "no C needed" triage;
  - cross-page menu display-off unit (translate/evenhub/navigation/conversate/inputEventDataHandler);
  - i18n;
  - the Strong rows below (Kalani).
- Not started this session: conversate, evenhub_menu, i18n.

## 22:10 (Mac clock) menu display-off unit, sites wired (bar dz: DFU_SAME, HCI 924, adv 1, display 2, faults 0; ident 238 = base; sim bin = link bin)
The menu "display off" item (menu_page.c, g2_menu_display_off_922 RAM 0x20077390, set at line ~1687) was already
live, but nothing called menu_display_restore_468c92. All 922-gated now:
- translate_page_event_handler (translate.c): 0x606d06 swallows raw 0x0a/0x08/0x44/0x45/0x4a while off;
  0x606dea double click (0x48) restores instead of dispatching; 0x606db2 foreground 0x111 (brightness) no longer dims.
  This makes the C handler match the 922 body fully.
- teleprompt_page_event_handler 0x5a1b56 swallow + 0x5a1c64 restore (teleprompt.c). The rest of the 922 body
  (state==1 -> 0x5a192c before the input handler) is still todo.
- conversate page handler 0x5c5a36 swallow + 0x5c5b3c restore (conversate_page_event_handler_5b05d0.c). Rest of 922
  body (force-invalidate root after foreground hidden, 0x440d9a) still todo.
- evenhub_page_event_handler 0x4f40c8 and navigation_page_event_handler 0x59de2a: double click restores first.
- ReStartCommandDataHandler 0x444698: after "page restart success" (menu-jump path), app 4 or 7 while off logs
  "display off: auto wake up for app %d" (L3, line 279) and restores (stock 0x44425e is the app 4/7 test).
- 22:16 inputEventDataHandler 0x44495e ported (display_thread_handlers.c, bar ea: DFU_SAME, HCI 924, adv 1, display 2, faults 0; ident 238 = base): type 3 = TOUCHBAR_LONG_PRESS
  (L3 411, key -> event 8); new type 17 = long press, restores the display first (0x444a40); gated long press logs
  474 and sends 0x11; terminal mode logs 465 only; foreground has no close-page special case; background
  non-menu calls menu_refresh_custom_468d84 before the stop; all 15 log lines use the 922 numbers (IN_L).
  Callee mapping checked through functions.tsv (8.4 -> 922): 0x4448e0 display_input_gated, 0x45e6e8 terminal_mode,
  0x46222c find, 0x4620f2 priority, 0x462498 stop, 0x443e9a schedule, 0x463aa4 resume_menu_anim_time,
  0x46a39e RequestDisplayStartUp = C audio_uart_master_display_start (0x464b2e), 0x4704e4/0x470840 and
  0x4704bc/0x470866 brightness/profile. The menu display-off unit is now fully wired.
  Still open in this file: the ReStartCommandDataHandler line renumbering (e.g. terminal 0xbc -> 197) and the rest
  of its 922 diff.
- Can't test in the sim: no menu or key input at boot.

## Conversate UI 922 scope (no C yet)
Span 0x5c71b0..0x5c7eec read in full (v22922/d1/conv922f.dis). It's a language-switch plus "interface" menu
(transcription / AI cues switches, END SESSION) under the conversate page, same shape as translate T2. Wiring it needs:
- UI ctx 0x20072e2c +0xac req_lang, +0xb0 s8 pending_lang, +0xb4 req_if, +0xb8 s8 pending_if; timers 0x20076630/34
  (6600 ms, repeat 1); keys 0x20072ee8[20][9], count 0x20077340, cur 0x20004d86; nodes 0x2006f0a8 (20x32),
  labels 0x2006f328; top cfg 0x2000064c (3 nodes) / interface 0x2000060c (2 nodes, child at 0x2000066c);
  data 0x200e3e6c [1] ai_cue, [2] transcribe, +6 lang key[8], [14]=0.
- New pb encoders 0x5c84e0 (lang switch req), 0x5c8620 (interface switch req(transcribe, ai_cue)), 0x5c86fa (end
  session) and the pb RX 0x5c7eec, plus 0x5c5730, 0x5c687c and 0x4688aa (menu item report with a bool, not yet named).
- Callers in changed functions: app_open (0x5c73c0 with payload+0x94/+0x92), prep_note_list_update (0x5c73dc),
  display_main_page (0x5c74f8), menu_page_create (0x5c7502), list_view_refresh (0x5c7524 and is called back by
  interface_applied), reset 0x5c7584 from ui_event_handler/deinit/network_error/0x5c706e/0x5c70f2, FSM 21 -> 27 events,
  data reset 0xaa8 -> 0xe28, note list 2728 -> 3624.
Plan: C1 data + pb encoders + RX; C2 the span; C3 callers + FSM; bar after each, no tag until C3.

## 22:36 (Mac clock) conversate stage C1: pb descriptor graph + request encoders (bar eb)
Bar eb: DFU_SAME, HCI 924, adv 1, display 2, faults 0; ident 238 = base; sim bin = link bin.
- conversate_response_descriptor_775b24.c: 922-gated nanopb graph from root 0x79e5d0 (21 descriptors),
  generated by build/ws-app-20261122/v22922/pbdesc_c.py. That generator reproduces the existing (older) graph
  word for word from 2.2.8.4 (root 0x77ed60), and the linked 922 image's graph matches stock (pbdesc.py diff).
  Top message 13 -> 18 fields. Existing field offsets don't move, so today's consumers read the same bytes; the
  new fields (app-open language list at +0x92/+0x94, current key +0x404; prep-note new list; fields 14..18) are
  decoded and ignored until C3.
- The RX (APP_PbConversateRxFrameDataProcess 0x5c7eec) is unchanged apart from the descriptor (lines 62/69/72/79).
- conversate_menu_request_prep_notes_5b1e52.c, 922-gated, not called yet (callers come in C2):
  APP_PbConversateTxEncodeLangSwitchReq_5c84e0 (0xa6, field 16 bytes(8), lines 240/257),
  APP_PbConversateTxEncodeInterfaceSwitchReq_5c8620 (0xa4, field 14 {transcribe, ai_cue}, line 284),
  APP_PbConversateTxEncodeEndSessionRequest_5c86fa (0xa8, field 18, line 308).
- Note: fields 15 and 17 (phone -> glasses switch results?) are handled in data_recv_handler 0x5c5dac (C3).

## 22:37 (Mac clock; was mislabelled 22:50) conversate stage C2 prep
Every span function has been read; the C2 template is translate_ui.c T2 (same find/utf8-copy/list-load/timer/
converge/menu_cb shape). Facts pinned down for C2:
- .data init (raminit922): interface nodes 0x2000060c = {name set at runtime, cb 0x5c7d35 interface_menu_cb,
  arg 0 / 1, options 0x7b71b8, option_count 1}; top nodes 0x2000064c = [0] lang {children 0x2006f0a8, count at
  runtime}, [1] interface {children 0x2000060c, count 2, kind(+30) 1}, [2] end session {cb 0x5c7d19,
  position(+29) 5}. cur 0x20004d86 = 0xff. Option 0x7b71b8 = {0x792a5c ("ID_GENERAL_SWITCH_FAILED"?, check), NULL}.
- lang items: 44 bytes {u16 key_len, key[8], u16 label_len, label[32]}, count capped at 20, labels 32 bytes,
  keys 9 bytes; node {name, cb 0x5c7c31, arg i, options 0x7b71b8, option_count 1}; log 862 L3.
- RAM growth that C2/C3 must gate: the conversate data block (stock 0x200e3e6c; C
  audio_conversate_machine_context_200e3aec[8]) is read at [1] ai_cue, [2] transcribe, +6 lang key[8], [14]=0,
  so it needs >= 15 bytes in 922; the UI ctx (stock 0x20072e2c; C audio_conversate_ui_state_20071368 +
  ui_settings_extension[0x94]) gains +0xac req_lang, +0xb0 s8 pending_lang, +0xb4 req_if, +0xb8 s8 pending_if.
  Plan: keep the four request cells and the two timers (0x20076630/34) as separate 922 globals, as T2 did, and
  grow the machine-context array under the gate.
- Callees: 0x5c687c = conversate_ui_settings_update (C conversate_ui_settings_update_5b133c.c), 0x5c9a74 =
  conversate_ui_list_view_refresh (changed; C name still to be mapped), 0x5c5730 = conversate_request_display
  (end-session cb sends (19, 0)), 0x462d5c = menu_mode_set2_462d5c, 0x4688aa = menu_item_report_failed_4688aa
  (interface_applied passes the new switch state), 0x462a7c/0x4629f6 = audio_uart_page_460084/45fffe.
- interface_applied(state, arg): bit0 transcribe, bit1 ai_cue; pending idx 0/1 picks the bit; master reports
  4688aa(req, on); set_switch(0x2000066c, idx, on), then re-sync the other row; store data[2]=transcribe,
  data[1]=ai_cue; log 1199 L3; if state != 3 -> settings_update() + list_view_refresh(state, 0).
- menu_cb (0x5c7c30) log 1241; interface_menu_cb (0x5c7d34) toggles the chosen row, then calls
  APP_PbConversateTxEncodeInterfaceSwitchReq_5c8620(transcribe, ai_cue), log 1293 L3 (0x0cc00000).

## 22:41 (Mac clock) conversate stage C2: menu span in C (bar ec: DFU_SAME, HCI 924, adv 1, display 2, faults 0; ident 238 = base; sim bin = link bin)
conversate_ui_menu_page_5b58e8.c, 922-gated block, nothing calls it yet (C3 does):
find_5c71b0, utf8_copy_5c721c, lang_items_load_5c7252 (+ from_open_5c73c0 / from_list_5c73dc), names_5c73f6,
timer cell/stop/start 5c7688/5c76b8/5c76d8/5c76e8 (6600 ms, repeat 1), menu_reset_5c7584, converge_5c75b8 (984),
deadline 5c7644, timer cbs 5c764c/5c7664, publish_5c7478 (+ main_5c74f8 / page_5c7502), sync_switches_5c7524,
FSM actions lang_failed_5c7744 (1058), interface_failed_5c77dc (1078), lang_applied_5c7890 (1103/1110/1139),
interface_applied_5c7a34 (1154/1163/1199), menu callbacks 5c7c30 (1241), end session 5c7d18, interface 5c7d34 (1293).
Data: nodes/labels/keys/count/cur as stock cells; top menu (3 rows) and interface rows with the stock .data init;
the four request cells and two timers are separate globals (stock UI ctx +0xac..+0xb8). The current language key
(stock machine context +6) is the separate cell g2_conversate_cur_lang_key[9], because the machine-context array
sits in its own linker section and can't grow without touching the layout; C3's data handler must write it.
Callee mapping (8.4 size match): list_view_refresh = audio_conversate_ui_route_5b3398 (260 B),
settings_update = audio_conversate_apply_config_5b133c (194 B), request_display = audio_conversate_report_5b02e4.

## Conversate C3 next (wiring)
922 FSM event names (RAM 0x2000059c, 27): 0 NONE, 1 MENU_START, 2 PREP_NOTE_LIST, 3 APP_START, 4 LOADING_DONE,
5 TAG_UPDATE, 6 PREP_NOTE_SHOW, 7 PREP_NOTE_CONTENT_READY, 8 TAG_SHOW, 9 TAG_COUNTDOWN_REFLASH, 10 MAIN_SHOW,
11 TRANSCRIBE_RESULT, 12 SELECTED, 13 UNSELECTED, 14 SCROLL_UP, 15 SCROLL_DOWN, 16 DISPLAY_CONFIG,
17 UPDATE_REAL_TIME, 18 GIF_COMPLETE, 19 END_SESSION, 20 END_SESSION_EMPTY_LIST, 21 MENU_EXIT, 22 APP_EXIT,
23 LANG_APPLIED, 24 LANG_FAILED, 25 INTERFACE_APPLIED, 26 INTERFACE_FAILED. To do: diff against the 21 old names,
port the FSM table/handler, data_recv_handler (fields 15/17 -> events 23..26, current key into
g2_conversate_cur_lang_key), app_open (0x5c73c0), prep_note_list_update (0x5c73dc), display_main_page
(0x5c74f8), menu_page_create (0x5c7502), list_view_refresh (0x5c7524), reset callers, layout growth.

### Conversate C3a layout (22:53 Mac clock, bar ed: 238 DIFF same, DFU_SAME, HCI 924, adv 1, display 2, faults 0)
Stock layout kept instead of separate variables (both 922-gated; 8.4/7.14/6.10 objects unchanged):
- machine context 0x200e3e6c grows 8 -> 16 (app_close clears 16): language key at +6, [14] = 0, [15] set by end
  session. g2_conversate_cur_lang_key is now a macro for context + 6 (the separate variable is gone).
- UI ctx 0x20072e2c grows 0x95 -> 0xbc (end session clears 0xbc): extension 0x94 -> 0xbb; lang/iface request
  cells and pending indexes at ctx +0xac/+0xb0/+0xb4/+0xb8 via byte access (the composed link puts the
  extension at a non-stock alignment; existing code already uses byte word helpers there).
Both sections are linked sequentially, so growth only shifts later cells. Still unwired (C3 wires them).
Map notes: 922 0x5a3bf0 is common_exit_prompt_show (8.4 0x590a86, C 58bfb2); functions.tsv pairs that 8.4 row
with 0x5a3b30, which is actually the added common_exit_fade_out(parent, app_id) (log lines 79/82).

### Conversate C3b FSM (23:04 Mac clock, bar eg)
All 922-gated; older versions keep the 21-event table/names/lines (ident covers 8.4/7.14/6.10).
- Route matrix 7x27 generated from stock 0x69f4e0; old events 0..18 unchanged, MENU_EXIT/APP_EXIT 19/20 -> 21/22.
  Checked in the linked image: all 189 next_state bytes and the null-handler pattern match stock.
- Event names 27 (stock RAM 0x2000059c), name lookup bound 27, conversate_ui_fsm_handler bound 27, lines
  613/617/620/628/638/643, and the 922 re-read of the UI state after the action (stock 0x5c6e28).
- Posters: app_close posts APP_EXIT 22 (stock 0x5cc238) and clears the 16-byte machine context (stock 0x5cc204);
  heartbeat already posted MENU_EXIT 21. Before this the 922 heartbeat post was out of range for the 21-row table.
- New actions in conversate_ui_menu_page_5b58e8.c: end_session 0x5c6fd0 (logs 682/686, clears 0xbc UI ctx,
  key cell [6], [15]=1, reloads prep-note list), end_session_empty 0x5c70f0 (ID_CONVERSATE_SESSION_ENDED).
- exit_prompt 0x5c6f14: state 3 + arg 2 uses the new common_exit_fade_out 0x5a3b30 (ported in
  conversate_ui_message_send_58bfb2.c, lines 79/82; show lines 100/104). network_error 0x5c7128: menu reset
  first, arg 3 = ID_CONVERSATE_SWITCH_FAILED.
Not yet posted (functions still to port, so nothing user-visible is half-wired): 19 END_SESSION is posted only by
the C2 menu (not published yet); 20 by prep_note_list_update 0x5cc70c; 21 with value 2 by the changed
Conversate_common_data_handler 0x5c5b7c; 23..26 by new machine actions 13/14 (0x5ccbb8, 0x5cccb8).
C3 remaining: data_recv_handler 0x5c5dac (new 0xa5 -> machine event 14 len 3, 0xa7 -> 13 len 1; ctrl copy
0x94 -> 0x410, type 3 0xaa8 -> 0xe28, unknown ctrl now logs and returns 1; lines 375/394), machine handler
0x5cbbc2 (15 actions) + actions 13/14, common_data_handler, prep_note_list_update, app_open/from_open,
display_main_page/publish_main, menu_page_create/publish_page, list_view_refresh/sync_switches, ui_event_handler
and deinit resets.

### Conversate C3c machine events (23:10 Mac clock, bar ei)
conversate_machine_handler 0x5cbbc2: 15 actions (bound 15, lines 103/107/114/121); event names 15 (RAM
0x20000528: 13 LANG_SWITCH_RSP, 14 INTERFACE_SWITCH_RSP). New actions in conversate_machine_dispatch_5b4904.c:
lang_switch_rsp 0x5ccb14 (logs 473/478; err==0 -> UI 23 else 24) and interface_switch_rsp 0x5ccbd8 (logs
500/507; ok -> UI 25 with transcribe | ai_cue << 1, else 26 with 0). Reached only through data_recv_handler's new
0xa5 (-> 14, len 3) / 0xa7 (-> 13, len 1) cases, which are not ported yet, so still unwired.
Open question for data_recv_handler: 922 passes ctrl len 0x410 (was 0x94) and type 3 len 0xe28 (was 0xaa8).
The C1 RX descriptor graph is already 922-layout; the decode buffer audio_conversate_context_200d5bd8 is 0xfac,
so it fits, but the changed-const consumers (prep_note_list_update, tag_data, transcribe_data, ...) still use 8.4
offsets. Check field offsets of the 922 RX structs against those consumers before porting data_recv_handler.

### Conversate C3d: RX offsets checked + wiring (23:25 Mac clock, bar ek/el; Mac clock runs slow)
Offset check (922 RX structs vs the consumers prep_note_list 0x5ca... / tag_data / transcribe_data): no field moved;
922 only appends. The one real mismatch was the reply-list record size: 922 copies 0xe28 bytes (8.4: 0xaa8). Fixed,
gated: prep_note_list_data_update buffer 4+CONV_PREP_LIST_SIZE and copy G2_FW_SINCE(0xe28, 2728); reply_list_clear
size G2_FW_SINCE(0xe28, 0xaa8). New 922 fields used: pkt+0xaa8 has-settings, +0xaaa/+0xaab switches, +0xe1e/+0xe20
language key (len, 9 bytes max) -> ctx+6; app_open pkt+0x404/+0x406 key -> ctx+6.
Wired (all G2_FW_SINCE / AT_LEAST 2.2.9.22, older objects byte-identical per ident):
- conversate_data_handler_5b08a2 (Conversate_common_data_handler 0x5c58c2): ctrl 1..5 -> machine with 0x410, unknown
  ctrl log 375; 3->8 (0xe28), 5->10, 6->11, 7->9, 0xa5->14 (3), 0xa7->13 (1), 255->12; unknown log 394.
- page event handler 0x5c5a1c: 0x42 foreground 0x111, 0x43 force-invalidate root (log 256), 0x4f report 0x13/0.
- prep_note_list 0x5ca...: lines 322/326/328/366, settings/key from the packet, end_session flag ctx[15] -> UI 20 when
  the list is empty (log 362). app_open: lines 139/146/156/168, ctx[15]=0, key + from_open.
- exit_finalize (conversate_ui_deinit 0x5c6aac): menu reset, state=0, ext 0xbb cleared separately (line 440).
- screen call sites: main page -> publish_main_5c74f8; list_view_refresh -> sync_switches_5c7524; menu_page_create ->
  publish_page_5c7502(replies[0xaa8]).
- Conversate_ui_event_handler 0x5c5b8a (event_callback_5b06aa): lines 288/318/332; startup ->
  menu_set_custom(NULL, 0, 11, start==1); exit -> menu_clear_custom(11) + menu reset first; context clear 16 (was 6).
- Link-layout workaround (922 only): conversate_root and the auto duration label read via ext-1+N.
Untestable in the sim (no phone/BLE conversate session): every conversate runtime path above, the C2 menu, the C3
FSM/machine actions. Only boot/ident are proven.
LINK LAYOUT BUG (pre-existing, all versions, for Kalani): the composed link puts audio_conversate_ui_state_20071368
after the extension (0x200268b8, followed by locale data); stock has state+ext+tail contiguous (0xac). So any
`&state + N` (N>=1) is wrong memory in 8.4/7.14/6.10 builds (page handler root +0x20, duration label +0x1c/+0x96, the
old deinit 0xac clear clobbers locale). Proposed fix: in g2/src/apollo-main/link/g2-apollo-main.ld near line 92
(INPUT_SECTION_FLAGS (SHF_WRITE) *(.g2_*)) place .g2_conversate_ui_state_20071368,
.g2_conversate_ui_settings_extension_20071369, .g2_conversate_ui_deinit_tail_200713fd explicitly in that order.
Not done: it changes the older versions' link output. 922 is worked around in C.

## 23:36 (Mac clock, runs slow): intended correction (all versions): conversate UI ctx layout (bar em)
Kalani's decision (23:28): fix the link layout as its own documented correction, like the audio_log fix; no tags moved.
Stock (deinit memset base/size; select_timeout reads +0x96 = tail[1] in every version):
- 2.2.6.10 0x5b156c: ctx 0x20071368, 0xac. 2.2.7.14 0x5b78e8: 0x20071a6c, 0xac. 2.2.8.4 0x5b7920: 0x20071e2c, 0xac.
- 2.2.9.22 0x5c6aac: 0x20072e2c, 0xbc (select_timeout 0x5ca094 still +0x96). All bases word-aligned.
So the record is state (+0) + extension (+0x01..+0x94) + tail (+0x95..), contiguous; 922 only grows the tail.
Before: orphan placement put tail, extension, state apart (8.4: tail 0x2002684c, ext 0x2002687c, state 0x20026910),
so every `&state + N` read/write hit other data (page-handler root +0x20, duration label +0x1c/+0x96, deinit 0xac
clear over locale data) in every version.
Changes:
- g2-apollo-main.ld: .data places .g2_conversate_ui_state_20071368, ..._settings_extension_20071369,
  ..._deinit_tail_200713fd in order from ALIGN(4) (symbols __g2_conversate_ui_ctx_start/_end), with an ASSERT
  (ext = start+1, tail = start+0x95, size 0xac or 0xbc).
- tools/build/sources.py align_writable: _KEEP_PACKED exempts the extension and tail from the compose-step raise
  to 4 (it padded the extension to a word, so it could not follow the state byte). Nothing else changes.
- C: extension aligned(1), size 0x94 in every version (922 was 0xbb); tail aligned(1), G2_FW_SINCE(0x27, 0x17).
  922 workarounds removed: page-handler root and duration label read &state + N again (stock way); deinit clears
  &state for G2_FW_SINCE(0xbc, 0xac) after the 922 menu reset; end session clears &state 0xbc; the C2 request
  cells (ctx +0xac/+0xb0/+0xb4/+0xb8) are word cells from &state again.
Resulting layout (nm; composed link does not pin absolute addresses, offsets/adjacency match stock):
- 2.2.6.10 state 0x20017778, ext 0x20017779 (0x94), tail 0x2001780d (0x17), end 0x20017824 = +0xac.
- 2.2.7.14 and 2.2.8.4: 0x20017790 / 0x20017791 / 0x20017825, end +0xac.
- 2.2.9.22: 0x200177e0 / 0x200177e1 / 0x20017875 (0x27), end +0xbc.
Link change: .data order changes for every version (the three sections now come first in .g2_*); older links
relinked by hand with tools/build/link_g2_sources.py (rc 0, assert holds), not simmed. Ident: no change (238 DIFF =
base; clang already emits these sections at alignment 1). Sim em: DFU_SAME, HCI 924, adv 1, display 2, faults 0;
sim bin = link bin.

## evenhub_menu 922 scope (0x4F2B78..0x4F3B14; plan only, nothing in the tree; disasm v22922/d1/ehmenu922.dis)
New module (stock evenhub_menu.c), 11 functions, ~3.3 KB code (pools at 0x4f354c, 0x4f3a3a):
- 0x4f2b78 (26) state reset: [0x20076868] u32 req = 0, [0x20077368] = 0, [0x20077369] = 0 (5 callers in-span).
- 0x4f2b92 (958) evenhub_menu_validate(menu, flag): count u16 at +0 (max 10), items 0xe4 bytes from +4 (id at
  item+0x20, name at item+0); lines 76/82/87/92/97/103/109/114; returns 0 / -1 / -2 ... Called by
  evenhub_data_parser 0x4ec742 and 0x4ecc14.
- 0x4f2f50 (238) eh_menu_l1_select_cb (lines 132/135; [0x20077366]; 0x45cfdc role, 0x462d5c,
  evenhub_SendMenuStartup_cmd 0x4eb6e4).
- 0x4f303e (416) eh_menu_l2_select_cb (151/157/165; 0x4685ce request start, 0x4eb7ce, tick 0x442880, sets
  0x20076868/0x2007686c/0x20077368/0x20077369).
- 0x4f31de (212) eh_menu_handle_timeout (181/184) + two 8-byte wrappers 0x4f32b2 / 0x4f32ba (0x4f32ba called
  from 0x4a4138).
- 0x4f32c2 (122) evenhub_menu_loading_fallback_tick (209; evenhub_common_device_private_event_cmd 0x4ebd08), called
  from evenhub_ui_event_handler 0x4f486a.
- 0x4f333c (450) evenhub_menu_handle_switch_response (225/232/236; menu report wrappers 0x46888c/0x46889a, select
  0x4688ba), called from 0x4a40d6.
- 0x4f34fe (78) checked-state sync helper (0x4688ba).
- 0x4f35ac (1140) evenhub_menu_apply (290/296/320; memset, strncpy 0x44deac, menu_set_custom 0x46319e,
  0x468a48 deadline cb), called from evenhub_ui_page_create 0x4a2dd2 and evenhub_ui_page_rebuild 0x4a3778.
- 0x4f3a20 (26) exit: menu_clear_custom 0x463388(owner), reset, [0x20077366]=[0x20077367]=0; from
  evenhub_ui_event_handler 0x4f4996.
Wiring needed in the same unit (rule: no half-wired tag): evenhub_data_parser (menu field + validate), evenhub_ui
page_create/rebuild (apply), evenhub_ui_event_handler (fallback tick, exit), the 0x4a40d6/0x4a4138 sites (switch
response, timeout), evenhub_SendMenuStartup_cmd / 0x4eb7ce / private_event_cmd changes. Order: E1 leaf C (in the
existing evenhub .c that owns the page, no new file), E2 parser + page sites, E3 event handler + responses, then the bar.

### evenhub_menu E1: module in C, unwired (23:44 Mac clock, bar en)
ui/a-14-evenhub-ui/evenhub_ui_events.c, 922-gated block: every function of 0x4f2b78..0x4f3a39 checked against the
disassembly (all 26 log lines, levels and masks; validate codes -1..-8; RX item 0xe4 / applied item 0xdc layouts;
node/child fields: name +4, children +8, count +12, cb +16, arg +20, options +24 (ROM 0x7b7558 = {"Switch failed",
NULL}), option_count +28, position +29). RAM: req 0x20076868, tick 0x2007686c, count 0x20077366, registered
0x20077367, cur item/sub 0x20077368/9, items 0x2036fb98 (0x898), nodes 0x20378a5c (0x140), children 0x203714c0
(0x640). New senders in ui/a-25-evenhub-data-parser/evenhub_data_parser.c: evenhub_SendMenuItemClick_cmd 0x4eb6e4
(cmd 0x15/which 0x18, line 247) and evenhub_SendMenuSubItemSwitchReq_cmd 0x4eb7ce (0x16/0x19, line 272), unlock
after send as in 922.
NOT wired, and the evenhub tx layer is still the 8.4 one: the 922 message/packet are 0x4088/0x433e (C 0x3758/0x38ec)
with descriptor 0x7a0178, and 922 unlocks after the send in every encoder (fdiff of private_event 0x4ebd08: also
line 0x17c -> 437). So E2 = evenhub pb layer for 922 (descriptor graph like conversate C1, sizes, unlock order,
lines; this is the evenhub_data_parser item), then E3 = callers (parser validate 0x4ec742/0x4ecc14, page_create/
rebuild apply, ui_event_handler 0x4f486a tick / 0x4f4996 exit, 0x4a40d6 switch response, 0x4a4138 timeout).

### 23:50 (Mac clock) older-version boot sims after the conversate UI ctx link correction
Snapshots of the relinked c7b67266d-tree links (v22922/old-sim/<ver>) and the stock images (v22922/stock-sim/<ver>:
6.10 = vdiff/2.2.7.14/old.app.bin, 7.14 = vdiff/2.2.7.14/new.app.bin, 8.4 = vdiff/2.2.8.4/new.app.bin), each through
paired.sh (logs v22922/paired-old22610/old22714/old2284 and paired-stk*):
- 2.2.6.10 ours: DFU_SAME, HCI 924, adv 1, display 2, faults 0; stock: DFU_SAME, HCI 924, adv 1, display 2, faults 0.
- 2.2.7.14 ours: DFU_SAME, HCI 924, adv 1, display 2, faults 0; stock: the same.
- 2.2.8.4 ours: DFU_SAME, HCI 924, adv 1, display 2, faults 0; stock: the same.
No regression; nothing to fix.

### evenhub E2: 922 evenhub pb message layer (about 00:00 Mac clock, runs slow; bar eo: ident 238 DIFF = base, DFU_SAME, HCI 924, adv 1, display 2, faults 0; sim bin = link bin)
Fixes the live 922 mismatch (the tx/rx/parser used the 8.4 descriptor and sizes). All gated, older versions
byte-identical (ident).
- Descriptor: ui/S4-ui-a-data/evenhub_data.c, 922 graph generated from root 0x7a0178 with v22922/ehpbgen.py (tool
  first verified to regenerate the C 6.10 graph word for word: 296 words, 30 descriptors); 36 descriptors, root keeps
  the C name g2_evenhub_pb_msg_fields_77754c. New root tags 24/25/26 (sizes 4/0xc/0xc), create/rebuild bodies
  0x4084/0x4080, text-upgrade body 0x7f4.
- Sizes: tx/parser/rx messages 0x4088 (C 0x3758), tx packet 0x433e (C 0x38ec) in evenhub_data.c and the a-25 / a-14
  private headers. Body offsets: text record 0x430 (new field 14 has +0x428 / value +0x42c; a-26 struct field14[8]),
  images count/data +0x36dc/+0x36e0 (a-13), create-body startup widget msg+0x3794 (a-14), msg menu area 0x8f0 (a-26).
- Lock order: 922 encoders keep the data lock through pb_encode and release it after the send, or after the
  encode-failure log (checked per encoder: 0x4eb34e, 0x4eb3de, 0x4eb4fe, 0x4eb5f2, 0x4eb8c2, 0x4eb9da, 0x4ebad2,
  0x4ebd08, 0x4ebe30, 0x4ebf14, 0x4ebfb4). evenhub_tx_encode no longer unlocks under 922; new evenhub_tx_end()
  (unlock only under 922) at every exit after the encode. The menu senders now share the same path.
- Lines (922): common_response 154, SendSystemEvent 190, SendMenuStartup 216, SendIMUEvent 299, SendSystemExitEvent
  333, SendDeviceEvent 365/396/402, private_event 437, response_imu_ctr 520 (lock 77 / unlock 86 / imu_setting
  604/607 were already done).
Left for E3: 0x4ec088 = evenhub_image_final_packet_finish(rx, seq, id, req) (new body, lines 553 "image transfer
complete" / 566 "reflash event post failed, ack immediately"; called 3x from the parser 0x4ed74a/0x4ed8dc/0x4edb42):
clears rx+0x10, stores seq at rx+0x49, req words +0x14/+0x20/+0x24 at rx+0x4c/0x50/0x54, sets pending rx+0x48=1; in
service mode 1 and if 0x445040(0xe0)==1 posts private_event(id, req+4, 0x4c, 0) and returns (ack deferred to the reflash
completion, consumer TBD); otherwise clears +0x48 and sends image_raw_resp(seq, 4, id, req...) at once. So the 922
image rx state grows by the +0x48..+0x57 pending-ack block, and the deferred-ack consumer must be found before this is
wired. 0x4ec184 (new FP helper),
the a-26 parser 0x4ece3e changes (validate 0x4ec742/0x4ecc14), page_create/rebuild apply, menu tick/exit/switch/timeout
call sites, and consumers of text field 14.

### evenhub E3a: deferred image ack, both ends wired (00:10 Mac clock, runs slow; bar ep)
922 no longer acks the last image fragment from the parser: it posts the image refresh and acks when the refresh
is done. All gated; older versions byte-identical (ident).
- common_image_handle_t (a-26-common-image-container) 0x48 -> 0x58 under 922 (922 common_image_create, real start
  0x4EDCEA, allocates and zeroes 88 bytes; its 16 log lines are unchanged): ack_pending +0x48, ack_seq +0x49,
  ack_session_id +0x4c, ack_fragment_index +0x50, ack_fragment_size +0x54. The a-26 parser's evenhub_image_rx_t
  view of the handle has the same fields (asserted 0x48 / 0x58).
- evenhub_image_final_packet_finish_4ec088 (a-26 parser, new): log 553 (total), session 0, store the ack, pending
  1; if master + EvenHub app running, post private_event(id, name, 0x4c, 0) and return when that returns 0;
  otherwise log 566 (on post failure), pending 0, ack status 4 at once.
- Parser image path (real 922 parser start 0x4EC2E0): fragment 0 / session restart at fragment 0 / matched
  fragment now store the data, then the last fragment goes to final_packet_finish and any other gets ack 4 (old:
  ack first, then the refresh post; the restart path did not check completion). Lines 881, 883, 897, 901, 911,
  924, 942, 953, 955, 972, 982, 993, 1002, unknown cmd 1028.
- evenhub_ui_image_deferred_ack_4a3eb0 (a-14 evenhub_ui_page.c, new): if pending: clear; on the master send
  image_raw_resp(seq, 4, id, name, session, handle total +0x14, compress +0x18, index, size). Called at the three
  exits of the reflash handler's image refresh (decode buffer alloc failure, decompress failure, after set data /
  free), with id = msg value and name = msg +8, exactly as 0x4a42be / 0x4a434c / 0x4a44ac.
- Reflash handler lines (real 922 start 0x4A3EF8): enter 1522, NULL 1526, no data 1531, decode 1539, image branch
  1600 / 1672 / 1615 / 1639 / 1647 / 1652 / 1657 / 1659.
E3b next (reflash handler rest): cmd 23/which 26 -> evenhub_menu_handle_switch_response_4f333c(msg+4); private
event code 0x51 -> evenhub_menu_timeout_4f32ba(data); list click code 10; text upgrade: node must be type 1 with
ui, then text field 14 consumer 0x4f15fe(text, min(count,4)) and pb +0x428/+0x42c (new body), new "not found or
not a text container" text; timeout-exit and shutdown-exit go through the new evenhub_request_exit 0x4F3BBA
(evenhub_main: exiting flag 0x20076860, ctx 0x20076844, stops a foreground app first, then fade); remaining lines
(private 1556, found 1563, not found 1678, shutdown 1686, rebuild 1693/1695/1700, timeout 1714/1722, text
1729/1731/1748/1754/1759, shutdown 1768/1775/1784/1789, audio 1806, cmd 1816). Then the parser create/rebuild
menu validate (0x4ec742 / 0x4ecc14), same/different widget id, page_create/rebuild apply.

### evenhub E3b: evenhub_request_exit + 922 page event handler (about 00:20 Mac clock; bar eq)
- evenhub_main.c, 922: evenhub_main_app_is_overlay_4f3ba8 (apps 4 / 7) and evenhub_request_exit_4f3bba (lines 82,
  90, 104, 107): drop when exit_pending (0x20076860) is already 1; no manager/root -> stop display (master); else
  exit_pending 1, getRunningAppID, stop a non-overlay foreground app first (master), dimmed 0, opacity 255,
  Common_Fadeout. evenhub_main_exit_pending_set_4e0ca0 is gone in 922 (gated out; it was "removed" in the diff).
  RequestDisplayStop's extern now returns int32_t (stock checks it in request_exit; older callers ignore it).
- evenhub_page_event_handler 922: foregroundID 0x111 also does not dim (lines 175/178); FOREGROUND sets
  foreground first and, while exit_pending is 1, clears dimmed and re-sends RequestDisplayStop on the master (line
  196) instead of restoring opacity (203); double click 254/262; new page events 8 (master: g2_evenhub_press_held
  0x20077365 = 1, system event 9) and 0x4a (if held: clear, system event 10); SYSTEM_EXIT_NOTIFY -> request_exit,
  exit record, lines 282/288. find_node_by_id line 158. New RAM byte g2_evenhub_press_held (evenhub_data.c).
- Reflash handler: timeout-page exit and phone shutdown exit call evenhub_request_exit (stock 0x4a4790 /
  0x4a4a2a); lines 1714/1722 and shutdown 1768/1775/1784/1789.

### evenhub E3c: reflash handler menu hooks + lines (about 00:25 Mac clock; bar er)
- cmd 0x17 / which 0x1a -> evenhub_menu_handle_switch_response_4f333c(msg + 4) (stock 0x4a40c4..0x4a40d6).
- private event code 0x51 -> evenhub_menu_timeout_4f32ba(event data) before the container lookup (0x4a4130).
- lines: private 1556, found 1563, not found 1678, shutdown in progress 1686, rebuild 1693/1695/1700, audio 1806,
  unknown cmd 1816. List event codes unchanged (10 / 0x44 / 0x45).
Still open in the reflash handler: text upgrade (node type 1 + ui check, new "not found or not a text container"
text, lines 1729/1731/1748/1754/1759) and the text field 14 consumer = text color: new common_text_set_color
0x4f15fe (lines 361/369, level -> color via new 0x4f1724, lv style text color on the label at handle +8), called
with min(field14, 4), then pb text record +0x428 = 1 / +0x42c = level; evenhub_text_config_from_pb (changed,
80 -> 106 bytes) likely carries field 14 at create. Then evenhub_ui_event_handler 922 (menu tick 0x4f486a / exit
0x4f4996, lines), parser create/rebuild menu validate + widget-id check, page_create / rebuild menu apply.

### evenhub E3d: text colour level (pb text field 14), both ends (00:32 CST; bar es: ident 238 DIFF = base, DFU_SAME, HCI 924, adv 1, display 2, faults 0; sim bin = link bin)
- a-27 common_text_config_t 922 layout: text_color_level +0x0c, text_align +0x0d, content[0x800] +0x0e (size 0x80e; old 0x814 layout kept under #else).
- a-27 core: get_text_color_from_level_4f1724 (levels 0..4 -> 0x333333/0x666666/0x999999/0xcccccc/0xffffff, >=5 logs line 426 and uses 4),
  common_text_set_color_4f15fe (line 361 on a missing label, else colour + line 369); common_text_create uses the level (memcpy copy, 922 lines).
- a-14 evenhub_text_config_t mirror + evenhub_text_config_from_pb: level = pb+0x428 ? min(u32 pb+0x42c, 4) : 4.
- a-14 reflash TEXT_UPGRADE 922 (0x4a4796): lines 1729/1759/1731; not-a-text-container line 1754 (new string ROM 0x71137c/0x6fee9c) + reply 9;
  copy, optional colour level from msg+0x7f0/+0x7f4 -> common_text_set_color + pb fields; line 1748; inject 2; reply 8.
- Untestable in the sim (no phone): the colour path itself; checked by disassembly only.

### evenhub E3e: evenhub_ui_event_handler 922 (real start 0x4f4608, TSV row says 0x4F4648) (00:37 CST; bar et: ident 238 DIFF = base, DFU_SAME, HCI 924, adv 1, display 2, faults 0; sim bin = link bin)
- lines 370/377/379/384 (startup), 412/423 (auto reflash), 433/441/456 (exit).
- AUTO_REFLASH first calls evenhub_menu_loading_fallback_tick_4f32c2; DISPLAY_EXIT calls evenhub_menu_exit_4f3a20 and clears
  g2_evenhub_press_held right after its log; after the session-time record it calls the new a-13
  evenhub_main_widget_id_clear_4a0f0a (startup widget id = 0).
- With this every evenhub_menu entry point is wired (validate in the parser is next: E3f).

### evenhub E3f: evenhub_data_parser 922 switch (real start 0x4ec2e0) (00:44 CST; bar eu: ident 238 DIFF = base, DFU_SAME, HCI 924, adv 1, display 2, faults 0; sim bin = link bin)
- all 922 lines 618..875 (create 639..707, rebuild 721..779, text 790..795, shutdown 803..808, hb 831/834, audio 840/843,
  imu 849..857, menu failed 866/875); image/unknown lines were already done in E3a.
- create: evenhub_menu_validate_4f2b92(msg+0x379c, has-menu msg+0x3798) after the capture check (line 687, reply 1/4/1, -4);
  already running: same widget id -> lines 701/702 only; different -> line 704, RequestDisplayExit(0) (audio_uart_master_control),
  AsyncRequestDisplayStartUp(0xe0, data, len, 800) (audio_system_alert_command_45a8ee), line 707, start record 0x40101.
- rebuild: validate(msg+0x3798, has-menu msg+0x3794) (line 769, reply 8/8/7, -4).
- new cmd 0x17 / which 0x1a (menu subitem switch response): lines 816/819/825, forwarded with RequestDisplayReflash.
- Next E3g: evenhub_ui_page_create (0x4a24fc) / page_rebuild (0x4a2ee4) 922 line pass + evenhub_menu_apply_4f35ac(menu, has, 0/1).

### evenhub E3g: evenhub_ui_page_create / page_rebuild 922 + menu apply (00:48 CST; bar ev: ident 238 DIFF = base, DFU_SAME, HCI 924, adv 1, display 2, faults 0; sim bin = link bin)
- fdiff vs 8.4 (TSV starts 0x4a24fc / 0x4a2ee4 are right): only lines, the 0x80e text config (struct from E3d) and the
  apply call differ. Lines: create 24 sites (817..1014, +5 except decode 835), rebuild 23 sites (+8, 1028..1220).
- evenhub_menu_apply_4f35ac(menu, has, rebuild) after the no-capture log, before the final reply: create menu msg+0x379c /
  has msg+0x3798 / 0; rebuild msg+0x3798 / msg+0x3794 / 1.
- evenhub_menu (0x4F2B78 span) is now wired end to end: parser validate (E3f), page apply (E3g), event-handler tick/exit
  (E3e), reflash switch response / timeout (E3c), senders (E1/E2). Untestable in the sim (needs the phone app): the menu
  flow itself; every site was checked against the disassembly.

### 00:52 CST: item-10 row check + one non-Strong row fixed (functions.tsv); next spans scoped (bar ew)
- Item-10 rows L2266, L3934, L3936, L3980, L3981 and L3984 are all Strong: not edited, listed below for Kalani.
- Fixed (Inferred, verified against stock): L7008 navigation_data_handler 0x005A020C/1868 -> 0x0059F744/4478. 0x59f744
  is the entry (stmdb, 11 logs with fn 'navigation_data_handler', called from registry cb 0x59dc06); its only epilogue
  is 0x5a08be and pool data follows at 0x5a08c2; 0x5a020c is a block inside it (no callers). Similarity blanked
  (it was measured against the wrong range).
- 0x59F744 span = that 922 navigation_data_handler rewrite (C: ui/a-61-navigation-data/navigation_data_handler.c, no
  922 gate yet). New in 922 per strings: switch transport method (bad msg_ctx tag), location list
  (list_num/name_cnt/icon_cnt check), mini map single-fragment / first-fragment-index handling. Next unit.
- 0x51EC16 span = new onboarding menu module (18 functions, LVGL + i18n 0x462a7c, no own strings); entry 0x51f180
  called from new 0x4bcb44 ("failed to initialize onboarding menu", line 3338), which ui_onboarding_main_create
  calls at 0x4bcd02. C goes in a-19 onboarding (no new .c). After navigation.
- Then i18n (174-key table, see KNOWN GAP above) and changed-todo.

### navigation_data_handler 922 rewrite (0x59f744) (01:01 CST; bar ex: ident 238 DIFF = base, DFU_SAME, HCI 924, adv 1, display 2, faults 0; sim bin = link bin)
- navigation_pb_data.c: root field_info_6d2d10 sized G2_FW_SINCE(48,40) words; 922 adds tags 11/12 (0x0001382e,
  0x00013832 ...), two new 1-field descriptors g2_pb_msgdesc_7a2788 / 7a27a0 (field 0x40001204), submsg_info_756c48[11];
  root field_count / largest_tag G2_FW_SINCE(12,10). All other 922 sub-descriptors word-identical to the existing C.
- navigation_data_handler.c (all 922-gated): lines remapped (0x2d3->846, 0x2db->854, 0x2f8->917, mini map 1045..1141,
  max map 1203..1266; mini/max logic itself unchanged, checked); location list check (total 0 or >20, or != name_cnt /
  icon_cnt -> log 908 level 1 + navigation_send_type_1_shared(magic,1)), list->count = in->total; basic-info log replaced
  by "nav: road_name..." (line 1003); new type 19 NAV_RX_SWITCH_METHOD (lines 863 / 867 bad tag / 878; page
  [0xfa][magic][(u8)method] len 6 through the sync gate + refresh).
- FOR KALANI (older versions, not changed): the navigation start record is unconditional in stock 8.4 (0x58cda4) and
  922, but the C puts it inside the master `if` for every version. Fixed only under the 922 gate so older builds stay
  byte-identical; the older-version fix is an intended correction to decide on.
- Untestable in the sim (needs the phone app's navigation stream): all of the above; checked site by site against
  v22922/d1/nav922.dis / nav84.dis.

### onboarding menu O1: span 0x51EC16 module in C, unwired (01:09 CST; bar ey: ident 238 DIFF = base, DFU_SAME, HCI 924, adv 1, display 2, faults 0; sim bin = link bin)
- Put in ui/x-05-onboarding/ui_onboarding_main_menu.c (home of the 8.4 ui_onboarding_menu_create 0x4AD41C that 922
  removed; not a-19 as scoped), 922-gated, from v22922/d1/onbmenu922.dis. Ctx RAM 0x20004a58 (0x9c: root, panel,
  item/icon/label/badge[8], mode +0x88, sel[2] +0x8c, count +0x94, inited +0x98). Rows: ROM 0x6f9d4c (8 feature rows,
  same icons/keys as the menu built-ins) and 0x73cbe4 (5 settings rows, arrow 0x79acbc on TRANSLATE_FROM / BRIGHTNESS).
- Functions: pad_all 51ebe4, text_width 51ec16, layout 51ec84, refresh 51ed32, build_features 51ede0, build_settings
  51eeea, set_mode 51f03e, anim exec 51f082 / 51f08a, delay anim 51f08c (200 ms), slide 51f0f6 (250 ms), init 51f180,
  reset 51f364, show 51f37c, hide 51f3d8, slide_in 51f404, slide_out 51f41a, select 51f43a, selected 51f468,
  step 51f48e, width 51f504.
- Next O2 (wiring; each site is inside a changed onboarding main-page function that needs its own 922 pass):
  init <- ui_Onboarding_menu_init 0x4bcb44 <- ui_onboarding_main_create 0x4bcd02 (that function also calls the new
  translate page 0x51f610, span 0x51F58A, not in C yet); reset <- 0x4bcd7c; show <- 0x4b9b3e; hide <- 0x4ba0b2,
  0x4bb978, 0x4bb9fc, 0x4bba7c, 0x4bbed8; slide_in <- 0x4bbc76, 0x4bbd42; slide_out <- 0x4bbcba, 0x4bbd86;
  select <- 0x4bbd3a; selected <- 0x4ba516, 0x4bb08a; step <- 0x4bb054, 0x4bb074; width <- 0x4bc438.
- i18n scope (not started): key blob g2_stock_ram_20002928 (system/stock-ram/stock_ram_cells.c, 0x9d words, sorted,
  bsearch) must become 0xae under 922 (stock 0x20002f14), and every audio_uart_locale_data_<lang> array
  (system/context-registry/display_context_registry.c lists the packs) needs the 922 strings in the new order.

### 01:13 CST: tracker citations + track4 (bar ez: ident 238 DIFF = base, DFU_SAME, HCI 924, adv 1, display 2, faults 0; sim bin = link bin)
- Comment-only: cited the 922 addresses of ported functions so track4 sees them (navigation_data_handler 0x59f744,
  evenhub_ui_page_create 0x4a24fc, evenhub_ui_page_rebuild 0x4a2ee4).
- Still listed changed-todo although ported, because their Strong rows carry wrong 922 addresses (Kalani items 10):
  evenhub_data_parser (row 0x4ECE3E, real 0x4ec2e0), evenhub_ui_reflash_event_handler (row 0x4A424E, real 0x4a3ef8),
  evenhub_ui_event_handler (row 0x4F4648, real 0x4f4608). Not cited at the wrong addresses on purpose.
- track4 -v (v22922/track-fb.out): changed-done 191, changed-todo 248, changed-noC 109; removed-handled 78,
  removed-todo 18, removed-noC 72; const-done 350, const-todo 13, const-noC 1; remap-done 28, remap-moved 16,
  remap-todo 35, remap-noC 32; added covered 66 of 213, uncovered 147 spans / 53452 B.
- Order note: the onboarding wiring (O2) needs the new translate page (span 0x51F58A, stock file
  ui_onboarding_translate_page.c, 6 functions, keys ID_ONBOARDING_TRANSLATE_DEMO / _PAIR) and the 922 i18n keys.
  ROM ID_ strings 8.4 -> 922: new ID_CONVERSATE_SESSION_ENDED, ID_GENERAL_PAUSED, ID_ONBOARDING_LEARNED_BASICS,
  ID_ONBOARDING_NEWS_{1,2}_{TITLE,CONTENT}, ID_ONBOARDING_SCROLL_TO_CLOSE, ID_ONBOARDING_SINGLE_TAP_TO_SELECT,
  ID_ONBOARDING_TAP_LONG_PRESS_FEATURE_MENU, ID_ONBOARDING_TAP_LONG_PRESS_TO_ACCESS, ID_ONBOARDING_TRANSLATE_DEMO(_PAIR);
  gone ID_ONBOARDING_LONG_PRESS_TO_ACCESS, ID_ONBOARDING_NEWS_CONTENT_{1,2}, ID_ONBOARDING_NEWS_DEFAULT_{1,2},
  ID_ONBOARDING_NEWS_TITLE. So i18n next, then translate page, then O2.
- ui_onboarding_main_create 922 (0x4bcb94) also adds calls to new 0x4b9d44 (after the 0x200770cc clear) and ends
  in new 0x4bad82 (was sub_004A95E8); both need scoping in O2.

### 01:14 CST: i18n I1 scope (nothing in the tree)
- 922 key table (RAM init image v22922/tp/raminit922_20000000.bin at 0x20002f14): 174 keys, sorted, unique. Against
  the 157 in g2_stock_ram_20002928: 40 new (ID_CONVERSATE_AI_CUES/_AUTO_POPUP/_INTERFACE/_SESSION_ENDED/_SWITCH_FAILED/
  _TRANSCRIPTION/_TRANSLATION, ID_DASHBOARD_HEALTH_LOOKING_GOOD, ID_GENERAL_BRIGHTNESS/_CLOSE/_DISPLAY_OFF/_OFF/_PAUSED/
  _SWITCH_FAILED, ID_NAVIGATE_END_SESSION/_FAIL_LOCATION_TOO_CLOSE/_HOW_U_GET_THERE/_SWITCHING_TRAVEL_MODE/
  _SWITCH_FAILED/_TRAVEL_MODE, 11 ID_ONBOARDING_*, ID_TELEPROMPT_SCROLL_MODE(_AI/_AUTO/_MANUAL)/_SWITCHING_FAILED/
  _SWITCHING_MODE, ID_TRANSLATE_FROM/_SOMETHING_WRONG_CLOSE/_SWITCHINGLANGUAGE), 23 gone (ID_DASHBOARD_CALENDAR,
  _CALENDAR_NO_EVENT_2, 4 HEALTH defaults, 9 ID_EVEN_AI_*, 3 old ONBOARDING news/long-press, ID_TELEPROMPT_LOADING_A_FILE
  /_START, ID_TRANSLATE_START).
- Work: (1) 922 key blob under G2_FW_SINCE (0xae words) in system/stock-ram/stock_ram_cells.c, lookup count 0xae in
  app/page-locale lookup; (2) the 8 locale packs (app/locale-data/display_locale_data_20001588.c, 6749 lines, generated
  with stock section names) need 922 174-entry string tables, generated from the 922 image (each pack's +4 pointer array).
  Until then every key new in 922 (incl. the onboarding menu rows) shows its raw ID text.

## 01:18 CST: intended correction (2.2.7.14+): navigation start record (bar fa)
Kalani's decision (01:15): check 6.10 / 7.14 at the site; fix each older version where stock writes it every time; no
tags moved. Stock NAV_RX_START (navigation_data_handler, same size 4232 in all three older images):
- 2.2.6.10 0x5875d8: role check `bne 0x58761e` jumps PAST the record (0x587604 persist 0x48eb32, ROM 0x78dd4c) ->
  record only for the master: the C was right for 6.10, unchanged.
- 2.2.7.14 0x58cd40: `bne 0x58cd6c` lands ON the record (persist 0x475012, ROM 0x7962cc) -> written every time.
- 2.2.8.4 0x58cd78: `bne 0x58cda4` lands on the record (persist 0x475036, ROM 0x7979e4) -> written every time.
- 2.2.9.22 0x59fc02: written every time (already done under the 922 gate). Record bytes {4, 2} in every version.
Fix: navigation_data_handler.c gates moved from 2.2.9.22 to G2_FW_AT_LEAST(2, 2, 7, 14) (inside-if for 6.10, after the
if from 7.14), comment cites this entry.
**Ident baseline 238 -> 240.** New DIFFs, exactly: navigation_data_handler.c.o for 2.2.7.14 and 2.2.8.4 (reference
objects predate the fix); 6.10 unchanged. New baseline v22922/ident-base240.out (= ident-fa.out); compare against it
from now on. Sim fa: DFU_SAME, HCI 924, adv 1, display 2, faults 0; sim bin = link bin.

### i18n I2: 922 key table + nine locale packs, one piece (01:26 CST; bar fb: ident 240 DIFF = base240, DFU_SAME, HCI 924, adv 1, display 2, faults 0; sim bin = link bin)
- Generator build/ws-app-20261122/v22922/i18ngen.py IMAGE OUT.c [--body]: finds __iar_data_init3 by its code pattern,
  unpacks the lz77 .data init regions (routine = the 922 0x43a11e bytes), finds the locale records (36 B {name, data,
  reserved[6], plural}) from "en-GB", reads each pack's pointer table and the key table after the last pack, and emits
  display_locale_data_20001588.c format (text arrays sectioned by ROM address, NULL entries as 0). Outputs in v22922/i18n/.
- Validation: on the 2.2.6.10 image (vdiff/2.2.7.14/old.app.bin) the output is byte-identical to the committed
  display_locale_data_20001588.c (cmp), and its key list equals the 157 keys of g2_stock_ram_20002928 in order.
  The 8.4 packs could NOT be the check target: the committed packs are the 6.10 ones, and 8.4 differs (below).
- 922 (vdiff/2.2.9.22/new.app.bin): records ROM 0x77d69c, NINE languages (en-GB de es fr it ja ko zh-CN zh-HK), packs
  from RAM 0x2000169c, 174 entries each, 1347 texts; keys at 0x20002f14 (sorted, = the 174 seen by lookup 0x462a7c).
  Plural rules 922 vs 6.10: en/de identical bytes, es/fr/it differ only in bl/branch targets, ja/ko/zh return 5.
- C (all 922-gated, older builds unchanged; ident 240 = base):
  app/locale-data/display_locale_data_20001588.c: old block under #if !922, generated 922 block under #else (incl.
  audio_uart_locale_data_ko). system/context-registry/display_context_registry.c: arrays G2_FW_SINCE(174, 157),
  locales[9] with ko (invariant_plural) after ja, display_context[10]. system/stock-ram/stock_ram_cells.c: 922 key
  union 0xae words (0x2b8 B), same symbol. app/page-locale/page_locale_lookup_460050.c: count G2_FW_SINCE(0xae, 0x9d).
- Tool fix tools/build/sources.py elf_symbols: the composed object now has >= 0xff00 sections, so e_shnum = 0 (ELF
  extended numbering) and the parser saw no symbols ("0 unresolved"). It now reads the count from section 0's sh_size;
  the report is back to the real 19 (same list as nm -u: linker-script symbols + 3 weak IAR putchar hooks).
- FOR KALANI (older versions, not changed): the committed packs and the 157-key table are the 2.2.6.10 ones and are
  used for every build. Stock 2.2.7.14 has the same 157 keys/8 languages but one string differs (it pack index 106,
  ID_NAVIGATE_FAIL_NO_LOCATION_ACCESS: 7.14 breaks "...alla posizione" / "per utilizzare questa funzione." over 2 lines). Stock 2.2.8.4 has 165
  keys (lookup 0x460428 count 0xa5, table 0x20002cbc) and NINE languages (ko added). So our 7.14 build shows one
  Italian string unwrapped and our 8.4 build lacks 8 keys and Korean. The generator can emit both
  (v22922/i18n/packs714.c, packs84.c); fixing them would be an intended correction (new ident DIFFs for those objects).
- Untestable in the sim: the strings themselves (no text readback); every pack is a direct dump of the stock image.

### 2026-12-05 01:40 CST: onboarding translate page T1 (bar fc)

- Wrote the 922 translate demo page (stock ui_onboarding_translate_page.c, tag onboarding.translate), span 0x51F558..0x51F927, into the 922 block of ui/x-05-onboarding/ui_onboarding_main_menu.c: ctx RAM 0x20075d68 (24 B), plain style 0x51f5b6, anim-done cb 0x51f58a (master asks the display to replay: refresh app 16, byte 18), init 0x51f610 (log line 113 on anim failure), deinit 0x51f84c, show 0x51f872, hide 0x51f8a2, replay 0x51f8d2, visible 0x51f8f8, root 0x51f922. 0x51f558 is a second stock copy of pad_all; reused onb2_pad_all_51ebe4. Checked against v22922/d1/onbtr922.dis.
- Unwired, so the linker drops it and the sim image is unchanged (cur-sim == link bin). Bar fc: build 2723/2723, 19 unresolved; ident SAME240; DFU_SAME, HCI 924, adv 1 display 2 faults 0.
- O2 scope found: wiring the side menu and the translate page is not a few call edits. In 922 the whole onboarding main page changed: ui_onboarding_main_create 0x4BCB94 (now also clears 0x200770cc, calls new 0x4B9D44, translate init, ui_Onboarding_menu_init 0x4BCB44 in place of the removed ui_onboarding_menu_create, then new 0x4BAD82), destroy 0x4BCD30 (clears 0x200770d0 and 0x20077400, calls 0x4B9D44, 0x51E704, menu reset, translate deinit), welcome 0x4BBF44, view 0x4BC528, touch_tips 0x4BC1F8, Onboarding_ProcessStart 0x4BB6E0, Onboarding_ReflashEventHandler 0x4BB0D8 and the show/hide callers at 0x4B9B3E..0x4BBED8. These go in as one piece (O2) so 922 never runs a half-wired onboarding page.

### 2026-12-05 01:50 CST: i18n intended correction for 2.2.7.14 and 2.2.8.4 (bar fd, ident baseline 240 -> 246)

Kalani's decision (01:34): our 2.2.7.14 and 2.2.8.4 builds used the 2.2.6.10 locale data; correct both to their own stock data.
- Generator check: v22922/i18ngen.py still reproduces the committed 2.2.6.10 packs and the committed 922 body byte for byte, and its new
  `--keysinc` output reproduces the committed 922 key table rows byte for byte. New v22922/i18nverify.py checks a generated body directly
  against a stock image: every text array equals the image bytes at its ROM address (NUL-terminated, valid UTF-8, on a string boundary),
  the ROM locale records (names and RAM pack pointers, in order) equal the generated packs, each pack has NKEYS entries, and the key table
  base (from the stock lookup literal) is last pack + 4*NKEYS. OK for 2.2.6.10, 2.2.7.14 (1034 texts, 8 x 157, records 0x75dd24, keys
  0x20002928, lookup 0x46040c count 0x9d), 2.2.8.4 (1276 texts, 9 x 165, records 0x75ed28, keys 0x20002cbc, lookup 0x460428 count 0xa5) and 922.
- Changes, all version-gated:
  - app/locale-data/display_locale_data_20001588.c: 922 / 8.4 / 7.14 / 6.10 bodies (`#if 922 #elif 8.4 #elif 7.14 #else`). 7.14 differs from 6.10
    only in the Italian line break (index 106); 8.4 has 165 keys x 9 languages (ko after ja; stock 8.4 also has that Italian line break).
  - system/stock-ram/stock_ram_cells.c: own key tables for 8.4 (0xa5, stock addresses) and 7.14 (0x9d, same strings as 6.10, 7.14 addresses).
  - app/page-locale/page_locale_lookup_460050.c: count 0xae / 0xa5 / 0x9d.
  - system/context-registry/display_context_registry.c: 165 keys and the ninth (ko, invariant plural; stock 0x460396 returns 5) record from 8.4.
  - app/context-locale/display_context_locale.c (general_configure_language_code_get, stock 8.4 0x4718e0, same bytes in 922 0x476d58): index 8
    returns "ko" from 8.4. Before, our 8.4 and 922 builds mapped language 8 to en-GB even though set_general_configure_language and
    SVC_KvdbReadLanguage already accept 8. This is the one call site that would have picked a wrong locale.
- Key-ID callers: every C caller resolves the index at run time with audio_uart_page_460084(key string) and passes it to
  audio_uart_page_45fffe; no C code stores a numeric key index or indexes a pack directly (checked all 56 users), so no call site picks up a
  shifted index. v22922/keyuse.py lists the key strings in each version's objects against that version's key table: all 134 keys used by the
  6.10, 7.14 and 8.4 objects are in their tables except ID_ONBOARDING_NEWS_DEFAULT_1/_2, which are not in any stock table (stock falls back to the
  key name too). In 922, ID_ONBOARDING_LONG_PRESS_TO_ACCESS, ID_ONBOARDING_NEWS_CONTENT_1/_2 and ID_ONBOARDING_NEWS_TITLE are gone from stock;
  they are used by not-yet-ported 922 onboarding functions (onboarding O2 / changed-todo).
- Ident baseline v22922/ident-base246.out (246 DIFF) = 240 + the six intended objects: 7.14 locale data; 8.4 locale data, key table
  (stock_ram_cells), lookup count, registry and context_locale. 7.14 stock_ram_cells stays identical (same key strings); 6.10 is unchanged.
- Bar fd: build 2723/2723 for all four versions, 19 unresolved; 922 sim DFU_SAME, HCI 924, adv 1 display 2 faults 0. Older-version boot sims
  (new v22922/oldsim.sh: links the 8.4, 7.14 and 6.10 objects and runs paired.sh) give the same result for all three versions, before (label pre)
  and after (label fd). The linked 7.14 and 8.4 images contain the line-broken Italian string; 8.4 also contains its new keys and the ko record.
  Tags not moved.

### 2026-12-05 01:55 CST: onboarding O2 scope (no code yet)

v22922/o2scope.py walks the 922 call graph from the onboarding main page (0x4B9000..0x4BCE64, plus new 0x51E7E4 and 0x51E9EE) through every
changed or added function. The closure is 58 functions, 17,054 bytes, none ported yet: 34 changed and 24 new spans. It includes a new
peer-handshake state machine (RAM 0x200770c0..0x200770d4, 0x200f4bb0; 0x4B9D0A..0x4B9EBA), two more new modules (0x51F98E, 0x5222DA and
0x51E40C / 0x51FF32), the changed onboarding news and stock page handlers, and the changed compress-log ring writer and encoder. It goes in
as one piece, with the side menu (0x51EC16) and translate page (0x51F558) already in C. List (922 address, name, bytes): 43cb64 compress_log_ring_write (326), 43ccaa compress_log_encode_record (842), 43cff4 new (156), 4b911c APP_PbNotifyEncodeOnboardingConfig (406), 4b99e8 new (802), 4b9d0a ui_onboarding_main_sub_004A8610 (58), 4b9d44 new (72), 4b9d8c ui_onboarding_main_sub_004A8670 (72), 4b9dd4 new (158), 4b9e72 ui_onboarding_main_sub_004A86D2 (72), 4b9eba new (24), 4b9ee4 new (32), 4b9f10 new (24), 4b9f54 ui_onboarding_main_sub_004A874C (188), 4ba010 new (24), 4ba028 ui_onboarding_main_sub_004A87D0 (24), 4ba040 ui_onboarding_main_sub_004A8826 (78), 4ba08e new (72), 4ba1da new (94), 4ba490 ui_onboarding_main_sub_004A8DB6 (244), 4ba584 ui_onboarding_main_sub_004A8E6C (552), 4ba838 ui_onboarding_main_sub_004A9118 (64), 4ba878 ui_onboarding_main_sub_004A915C (68), 4ba8fc onboarding_tileview_ext_event_handler (460), 4baac8 ui_onboarding_main_sub_004A93B0 (592), 4bad18 ui_onboarding_main_sub_004A95E8 (106), 4bad82 new (14), 4bad90 ui_onboarding_main_sub_004A9648 (108), 4badfc new (56), 4baf46 ui_onboarding_main_sub_004A97EA (402), 4bb0d8 Onboarding_ReflashEventHandler (724), 4bb3ac ui_onboarding_main_sub_004A9C0C (432), 4bb6e0 Onboarding_ProcessStart (192), 4bb7a0 Onboarding_ProcessNext (328), 4bb8e8 new (44), 4bb914 ui_onboarding_main_sub_004AA048 (116), 4bb988 ui_onboarding_main_sub_004AA0C8 (128), 4bba08 ui_onboarding_main_sub_004AA16C (176), 4bbab8 new (912), 4bbe48 ui_onboarding_main_sub_004AAAA8 (150), 4bbf3c new (8), 4bbf44 ui_onboarding_main_welcome_create (692), 4bc1f8 ui_onboarding_main_touch_tips_create (500), 4bc3ec new (316), 4bc528 ui_onboarding_main_view_create (1564), 4bcb44 new (80), 4bcb94 ui_onboarding_main_create (412), 4bcd30 new (308), 51e40c new (928), 51e7e4 new (450), 51e9ee new (502), 51f98e new (34), 51ff32 new (286), 5203ae onboarding_news_ext_event_handler (298), 5219d4 onboarding_news_scroll_anim_exec_cb (112), 5222da new (32), 522e24 onboarding_stock_ext_event_handler (764), 5233c0 Onboarding_Stock_Page_Reflash (376).

### 2026-12-05 01:58 CST: onboarding O2 piece A1, animation module and frame assets (bar fe, unwired)

- New v22922/animgen.py extracts onboarding animation frame assets from a stock image (IAR .data init -> frame tables -> 28-byte
  lv_image_dsc_t -> pixel data). Validation: from the 2.2.6.10 image it reproduces the whole committed body of
  ui/S5-ui-b-data/onboarding_image_assets_data.c (44 descriptors including the three stock charts, 312,717 bytes) and the frame-table
  part of onboarding_data.c byte for byte.
- 2.2.9.22 output (gated): 34 frame descriptors (24x24 L8, 19,584 pixel bytes) appended to onboarding_image_assets_data.c; frame tables
  g2_onboarding_anim_frames_922_0..3 (RAM 0x2000357c/0x200035d0/0x20003628/0x20003670; 21/22/18/47 frames) and the session id pair
  g2_onboarding_session_tag_200f4bb0 in onboarding_data.c.
- ui/a-43-onboarding-animation/onboarding_animation.c, 922 block (from v22922/d1/onb51e4.dis): init_51e40c (phase 3 period 60, log lines
  113/239), deinit_51e704 (263), get_phase_image_51e7ac, show_for_substep_51e7e4 (922 map 0/6->0, 2/16->1, 4/10->2, 8/14->3; line 282),
  show_phase_51e88c (resets the phase sync slot; 345/372), stop_all_51e9a6, tick_51e9ee (master sends command 19 with phase, session tag
  and frame to the peer on a wrap or every sixth frame), peer_frame_51eac6 (peer, role 2, follows the frame), sync_rx_51eb14. Same state
  variables as the older module plus g2_onboarding_anim_sync_20076024[4]. Callers to wire in O2: touch_tips_create 0x4bc338/0x4bc33e,
  destroy 0x4bcd78, 0x4b9b98, 0x4b9a66/0x4b9bb4/0x4bbe96, 0x4bb3ae, 0x4baa8a/0x4bb344.
- Bar fe: build 2723/2723 x4, 19 unresolved; ident SAME246; 922 sim and the 8.4/7.14/6.10 boot sims DFU_SAME, HCI 924, adv 1 display 2
  faults 0; 922 sim image unchanged (unwired).
- Note: compress-log rows 0x43cb64/0x43ccaa/0x43cff4 in the O2 closure are already in system/log/audio-log/audio-log-entries/compressed.c.

### 2026-12-05 02:05 CST: O2 correction to A1 and piece H1, app process requests (bar ff, unwired)

- Correction to A1: 922 RAM 0x200f4bb0 is not a new session id pair. ramrev.py maps it to 8.4 0x200f4800, the existing
  g2_onboarding_process (+0 process_id, +1 substep; app/S3-app-data/service_data.c). The frame sync (tick_51e9ee bytes 2..3,
  sync_rx_51eb14 compare) now uses g2_onboarding_process[0..1]; g2_onboarding_session_tag_200f4bb0 is removed from onboarding_data.c.
- RAM map for the rest of O2 (922 -> 8.4 by ramrev, 8.4 -> 6.10 C names by the +0xc5c block shift): 0x20077038 event_fifo,
  0x2007703c main_obj_20074ce0 (tile list), 0x20077040 feature_page_open, 0x20077044 main_obj_20074ce8, 0x20077048 main_obj_20074cec,
  0x20077058 main_obj_20074cfc, 0x20077064 main_obj_20074d08, 0x20077068 main_obj_20074d0c, 0x200770bc tile_index, 0x200770c0
  opened_page, 0x200770c4 state_20074d74, 0x200770c8 list_saved_y, 0x200770cc anim_busy, 0x200770d8/dc/e0 state_d80/state_d84/
  main_flag_d88 (same destroy order); 0x200770d0 and 0x200770d4 are new.
- H1 in ui/x-05-onboarding/ui_onboarding_main_menu.c (922 block, checked against v22922/d1/onbhs922.dis): Onboarding_SaveAppProcessRequest
  0x4b9c20 ({21, process, substep, route}, only process 2 / route 1..2, log lines 529/538), 0x4b9d44 clear, 0x4b9d56 advance (substep 19),
  0x4b9d64 is-current; new state g2_onboarding_app_request_200770d0 and g2_onboarding_app_current_200770d4[3].
- Bar ff: build 2723/2723 x4, 19 unresolved; ident SAME246; 922 sim and 8.4/7.14/6.10 boot sims DFU_SAME, HCI 924, adv 1 display 2
  faults 0.

### 2026-12-05 02:13 CST: O2 piece H2, queued-key replay and set_visible (bar fh, unwired)

- ui_onboarding_main_menu.c 922 block: onboarding_replay_queued_key_4b9e72 (922 outlines the older ONB_REPLAY_QUEUED_KEY macro;
  fifo 0x5243ee/0x524408, decode 0x4baef8 = 004A979C, dispatch 0x4baf46 = 004A97EA) and onboarding_set_visible_4b99e8.
- Found for the next pieces: 0x4b9976 is the moved page-indicator helper 004A859E. 922 completed callbacks 0x4b9eba (tile scroll,
  = 004A8610), 0x4b9ee4 (edge bounce, = 004A8670, clears 0x200770e0 = main_flag_d88), 0x4b9f10 (fade-in, = 004A86D2) become
  busy = 0; if (!try_start_pending_4b9e52()) replay_4b9e72(). 0x4b9e52 starts Onboarding_ProcessStart 0x4bb6e0 when a saved
  request is pending and 0x4b9d0a reports not busy. 0x4b9d0a needs news 0x51f98e / stock 0x5222da: 0x200770ec = news_animating_20074d94,
  0x20077104 = stock_is_animating_20074dc0, plus new byte fields news ctx 0x20072b0c+0xc4 (8.4 0x20071b0c; 6.10 news_state 0x200715c8
  is only 0xa8 long) and stock ctx 0x20071420+0x124 (8.4 0x20070520, 2 votes): the news/stock 922 struct growth has to be worked out
  with those changed handlers (51ff32, 5203ae, 5219d4, 522e24, 5233c0) before the busy check can be written.
- Tracker track-fg: changed done 194 / todo 249 / noC 105; removed handled 80 / todo 17 / noC 71; const done 351 / todo 12 / noC 1;
  remap done 32 (+16 moved) / todo 34 / noC 29; added spans covered 67 of 213, 146 uncovered (53,294 bytes).
- Bars fg (replay only) and fh: build 2723/2723 x4, 19 unresolved; ident SAME246; 922 sim and 8.4/7.14/6.10 boot sims DFU_SAME,
  HCI 924, adv 1 display 2 faults 0.

### 2026-12-05 02:31 CST: O2 pieces H3..H7 (bars fi/fj/fk, unwired)

- News / stock state growth: none. The 922 news page state at 0x20072b0c is still cleared as 0xcc bytes (0x520568) with
  is_switching at +0xc4, and the stock scroll state at 0x20071420 keeps count +0x120 / is_animating +0x124 / frame +0x128 (the
  "+0xc4 / +0x124" bytes in the 922 busy checks are those existing fields; the earlier note that pointed at the 0xa8-byte
  news_state was a wrong mapping). No layout gating needed.
- H3: onboarding_news_is_busy_51f98e (news page file), onboarding_stock_is_busy_5222da (stock page file), app process route table
  0x7a2ce0 + onboarding_route_find_485f7a / onboarding_route_slot_48608a (app/p-06-onboarding/onboarding_data_manager.c, 922 block;
  route 2 = substeps 0..19 slot 0, route 1 = substeps 7..19 slot 1), and in ui_onboarding_main_menu.c onboarding_is_busy_4b9d0a,
  onboarding_app_apply_slot_4b9d8c, onboarding_app_consume_request_4b9dd4.
- H4: g2_onboarding_layout_t + the 17 layout records ROM 0x7b66bc..0x7b6787 (read from the stock image), onboarding_apply_layout_4b9a04,
  onboarding_process3_show_4bbe2e, onboarding_process4_show_4bbf3c.
- H5: process 0 / 1 screens 0x4bb914 / 0x4bb988 (922: translate hidden first, side menu hidden by menu2_hide_51f3d8).
- H6: onboarding_tip_layout_4bc3ec, onboarding_tip_show_4b9b8e, onboarding_tip_learned_basics_4b9bb2.
- H7: onboarding_fade_in_4bad18 / onboarding_fade_to_4bad90 (completed callback passed by the caller) with exec callbacks 0x4b9f04 / 0x4b9f28.
- Held back until the 922 Onboarding_ProcessStart exists (otherwise an unresolved symbol): try-start 0x4b9e52, completed callbacks
  0x4b9eba/0x4b9ee4/0x4b9f10/0x4ba010/0x4ba028/0x4ba040/0x4ba08e/0x4b9f54, 0x4bad82, 0x4badfc. Drafts in v22922/h4-pending.c (untracked).
- Remaining chain for ProcessStart 0x4bb6e0: Onboarding_ShowTouchTips 0x4bbab8 (20 substeps, analysed in v22922/d1/onbps922.dis),
  0x4b9f54 (needs APP_PbNotifyEncodeOnboardingConfig 0x4b911c, 0x4bb8e8, 0x486076), 0x4ba08e.
- Found: 0x4b9f54 (end of substep 19) sends APP_PbNotifyEncodeOnboardingConfig with ROM configs 0x7b9000 {4,0,..} / 0x7b9008 {3,0,..},
  and 922 changed the onboarding protobuf: root descriptor 0x7a2c20 (C still uses the 6.10 graph 0x779c94 for every version), config
  submessage 0x7a2c50 now {process_id u8, substep u8, oneof tag 3 (sub_process_type, pb_size_t at +2) -> submessage 0x7a2c38 {u8}},
  6 bytes (was 2). PB_RxOnboardingConfig logs "pConfig: process_id=%d, sub_process_type=%d" (line 110, 0x10800000) and passes 6 bytes
  to the new-body onboarding_common_data_handler 0x48609e (680 B, writes g2_onboarding_process); Tx/Notify config copy 6 bytes.
  To port as one piece (descriptor graph gated, config struct gated, the three pb bodies and 0x48609e); 8.4 descriptor 0x782ff0 to be
  checked against the 6.10 graph in the same pass.
- Bars fi (H3), fj (H3..H5), fk (H3..H7): build 2723/2723 x4, 19 unresolved; ident SAME246; 922 sim and 8.4/7.14/6.10 boot sims
  DFU_SAME, HCI 924, adv 1 display 2 faults 0.

### 2026-12-05 02:37 CST: O2 piece D1, 922 onboarding data manager receive path (bar fl, unwired)

- app/p-06-onboarding/onboarding_data_manager.c 922 block: onboarding_route_flag_486076, onboarding_route_by_touch_485f4c (route
  record field +0 is the phone's touch_sub_process_id: 9 -> route 2, 5 -> route 1), g2_onboarding_config_922_t (6-byte config
  submessage), new RAM g2_onboarding_touch_request_20076b64[4], onboarding_decode_rx_info_48609e (922 APP_DecodePbRxOnboardingInfo:
  touch_process for process 2 queues {1, 2, first substep, route} instead of moving the process; log lines 225/245/252/270) and
  onboarding_touch_request_take_485faa. Checked per branch against v22922/d1/onbcdh922.dis.
- TSV note: functions.tsv row 0x0047FEE8 -> 0x00485FAA "onboarding_common_data_handler" is really the request take; the 922
  handler is the new body at 0x48609e. (Strong row not edited.)
- Wiring stage must switch PB_RxOnboardingConfig / Tx / Notify to the 922 config struct and descriptor graph 0x7a2c20 together with this.

### 2026-12-05 02:41 CST: O2 piece P1, 922 onboarding protobuf descriptor graph (bar fm, unused until wiring)

- app/onboarding-event/onboarding_event_pb_descriptor_779c94.c: 922-gated audio_onboarding_event_descriptor_922_7a2c20 graph
  (0x7a2c20 root, 0x7a2c50 config, 0x7a2c38 touch_process, 0x7a2c68 heartbeat, 0x7a2c80 event); every field word read from the
  stock image and re-checked. Only change against the 6.10 graph: config size 6 (root word 0x60004) and the config oneof tag 3.
- 8.4 graph 0x782ff0 checked: same words as the 6.10 graph (no older-version correction). Still open for the wiring stage: PB_RxOnboardingConfig / APP_PbTxEncodeOnboardingConfig /
  APP_PbNotifyEncodeOnboardingConfig 922 bodies (6-byte copy, log line 110 with sub_process_type, encode with the 922 graph).

### 2026-12-05 02:56 CST: O2 pieces H8..H10, weather status bar, battery icons (bars fn/fo/fp, unwired)

- H8 (ui_onboarding_main_menu.c): onboarding_try_start_pending_4b9e52, completed callbacks 0x4b9eba/0x4b9ee4/0x4b9f10/0x4b9f34/
  0x4b9f54/0x4ba010/0x4ba040/0x4ba08e, onboarding_finish_4bb8e8, fade_in_default_4bad82, fade_out_4badfc,
  Onboarding_ShowTouchTips_4bbab8 (20 substeps, log line 2919), Onboarding_ProcessStart_4bb6e0 (log line 2578), ROM configs
  0x7b9000 / 0x7b9008 and the menu-closed payload 0x7b9a74. v22922/h4-pending.c merged and deleted.
- H9: Onboarding_ProcessNext_4bb7a0 (route table drives process 2: next substep from onboarding_route_next_substep_486026,
  log lines 2627 / 2643) and onboarding_route_next_substep_486026 in onboarding_data_manager.c.
- H10: onboarding_key_apply_4baf46 (older 004A97EA: gestures call ProcessNext; substeps 8/14 take key 0x11, substep 16 drives the
  side menu with 0x44/0x45 and selects with 0x0a when item 4 is chosen), onboarding_menu2_step_done_4ba028 (older 004A87D0 slot),
  onboarding_expand_done_4ba838 (older 004A9118, now also tries a pending start), onboarding_show_reconnect_4bba08 (older
  004AA16C: hides the translate overlay first, hides the side menu at the end).
- Weather status bar ui_onboarding_main_sub_004A93B0 (0x4baac8, shared C, now gated): 922 battery label y 250 (was 234) and six
  31x10 battery icons (0 %, 1..20, 21..40, 41..60, 61..80, >80) at ROM 0x793fe8..0x794074, added to ui_image_assets_data.c
  (pixels read from the stock image). Older versions keep the 24x24 five-band icons.
- Found for the event-handler step: the 922 news wrapper is 0x51ff32..0x520286 (functions.tsv row 0x0050F2F4 -> 0x00520050 starts
  mid-function); it only changes log line 396 -> 412 and calls the 922 Onboarding_NewsWidget_init_Reflash 0x51fc14, which is split
  into 0x51fc14 + widget-build helper 0x51fa30 (older 1002-byte body; TSV row "removed"). Tileview ext 0x4ba8fc adds record 19
  (animation sync 0x51eb14) and calls the 922 handlers.
- Bars fn (H8), fo (H8+H9), fp (H8..H10 + weather): build 2723/2723 x4, 19 unresolved; ident SAME246; 922 sim byte-identical to the
  link and DFU_SAME, HCI 924, adv 1 display 2 faults 0; 8.4/7.14/6.10 boot sims the same.

### 2026-12-05 03:02 CST: O2 piece H11, event handler and the news / stock handlers (bar fq, unwired)

- ui_onboarding_main_menu.c: onboarding_tileview_ext_4ba8fc (older 004A91F4; log lines 1670/1724, record 19 animation sync,
  922 news/stock handlers and reflashes) and Onboarding_ReflashEventHandler_4bb0d8 (older 004A99D0; -1 for bad arguments,
  record 21 save + ProcessStart, records 18/19/20 new, record 10 clears the saved request when one byte long, time labels
  log line 2260, timeout 2274). The queued-key replay 0x4b9e72 now calls onboarding_key_apply_4baf46. Checked per case
  against v22922/d1/onbreh922.dis and the 0x4ba8fc listing.
- ui_onboarding_news_page.c: onboarding_news_item_create_51fa30 + onboarding_news_reflash_51fc14 (922 tile card: two sample
  items from ROM table 0x7a6628, ids ID_ONBOARDING_NEWS_{1,2}_{TITLE,CONTENT}, times 14:41 / 16:17; log line 282; icon
  0x796f7c has the same pixels as the older news icon, so news_icon_76e7c0 is reused) and
  onboarding_news_ext_event_handler_5203ae (lines 639/644, ProcessNext).
- ui_onboarding_stock_page.c: onboarding_stock_ext_event_handler_522e24 (lines 1127..1297, ProcessNext) and
  onboarding_stock_page_reflash_5233c0 (lines 1548/1567; deferred rebuild is now a zeroed 7-byte record, key 0x47).
- Wiring stage, in addition to the earlier list: the news wrapper 0x51ff32 is the older wrapper with log line 412 and the 922
  reflash; Onboarding_NewsWidget_init 0x51fd40 calls the 922 reflash.

### 2026-12-05 03:09 CST: O2 piece H12 started, page create (bar fr)

- ui_Onboarding_page_init 0x4bcb94 (older ui_onboarding_main_create) analysed: 922 clears the shown app request
  (0x4b9d44) after the busy flag, builds welcome / view, then the translate page (0x51f610, log line 3381 on failure),
  ui_Onboarding_menu_init 0x4bcb44 (922 side menu), touch tips, ProcessStart 0x4bb6e0 and the 0x4bad82 fade-in.
- Added onboarding_menu_init_4bcb44 (log line 3338) in ui_onboarding_main_menu.c (unwired).
- Gated in the shared create code (922 only; older objects unchanged): welcome roller 0x4bc05c now shows the localized
  ID_ONBOARDING_CONNECT_THROUGH_EVEN_REALITIES in normal mode (older: built-in four-language text, infinite mode; the old
  string is compiled only before 922); the welcome icon 0x793ba4 has the older pixels. Touch-tip label 0x4bc366 gets
  max_width 472 and wrap mode. The touch-tip animation init switches to 0x51e40c only at wiring (with the animation module).
- Tracker after fq: changed done 213 / todo 242 / noC 93; removed handled 80 / todo 17; const done 351 / todo 12;
  added covered 74 of 213 (139 uncovered, 50,400 bytes).

### 2026-12-05 03:25 CST: O2 piece H13, page create / destroy (bar fs)
- view_create 0x4bc528 (vs 8.4 0x4acdc4) gated in place in a-19 main_create.c: date y 3->1, format "%s 13"
  (ROM 0x7b8ff0) with weekday key [0] (0x20004a38, same 7-entry array as 8.4 0x20004664), temperature text
  "21\u2103" (ROM 0x7b8ff8, UTF-8 degree Celsius, was "21*"), battery icon g2_img_dsc_922_794058 (31x10,
  no 24x24 resize) at x 169 / y 5, battery label y 250. Checked unchanged: digit strings "0 9" / "5 3",
  battery "10", indicator constants 206/114/6/16, weather 0x79d17c and status 0x796fb4 image pixels equal to
  8.4, fonts 0x77bc08 / 0x77bb9c have the same metrics as 8.4 0x75d36c / 0x75d300 (relocated).
- New unwired: ui_onboarding_main_create_4bcb94 (adds request clear, translate page init with log line 3381,
  menu_init_4bcb44, ProcessStart_4bb6e0, fade_in_default), ui_onboarding_main_destroy_4bcd30 (adds request
  clear + memset, animation deinit 51e704, menu2 reset, translate deinit), onboarding_tileview_show_4bbe48
  (a-18, 922 form of 004AAAA8). RAM order of the destroy stores matches 8.4 0x4ad8dc one for one.
- TSV note: L(page_event_handler) 0x469204 -> 0x46DC68 is wrong; 922 0x46dc68 is the BLE status callback
  (registered by Onboarding_ui_event_handler 0x46e1ce), so onboarding_ble_status_callback is not removed.
  Strong, not edited.
- Next (wiring): main-page tick 0x4bb3ac drafted (build/.../h13-tick-pending.c), then ui_event_handler 0x46e154
  (init: save request 4b9c20(a,b), main_create 4bcb94; 3 -> ReflashEventHandler 4bb0d8; 4 -> tick 4bb3ac;
  5 -> destroy 4bcd30; log lines 593/604/606/617), common data handler 0x46d7f4 and the protobuf together.

### 2026-12-05 03:35 CST: O2 wiring stage W1, onboarding page, protobuf and handler switched together (bar ft)
- ui/a-10-onboarding/onboarding.c (922-gated): Onboarding_ui_event_handler (0x46e154) init saves the app process
  request (4b9c20(a, b)) and creates the page with ui_onboarding_main_create_4bcb94; event 3 ->
  Onboarding_ReflashEventHandler_4bb0d8, 4 -> onboarding_main_tick_4bb3ac, 5 -> ui_onboarding_main_destroy_4bcd30,
  unknown events return the event (r0). Onboarding_common_data_handler (real start 0x46d634, TSV row 0x46d7f4 is
  mid-function): type 0 takes the queued touch request (485faa) and forwards it as {0x15, process, substep, route}
  (display start or refresh, master only); log lines 245/286/300/308/319/342/347/369/374/383/396/407.
  onboarding_ble_status_callback (922 0x46dc68, same logic) lines 429/434/438/447/462. onboarding_page_event_handler
  (922 0x46de88): foreground 0x111 also skips the darken, key 0x11 replaces 0x08, lines 485/490/500/520/584.
- pb_service_onboarding.c: 922 config struct is 6 bytes; all encoders and the frame decoder use the 922 graph 0x7a2c20;
  PB_RxOnboardingConfig (log line 110, sub_process_type) and PB_RxOnboardingEvent call onboarding_decode_rx_info_48609e;
  Tx / Notify copy 6 bytes (Notify clears byte 5); NULL-guard and log lines 0x78/0x8c/0x8f, 0x9b/0xaf/0xb3; the ROM
  fault templates' lines now follow 922 (0x76, 0x99, 0xbe, 0xcb, 0xf2, 0x100; read at 0x7ab708..0x7ab76c).
  onboarding_event_encode_4a8368.c uses the 922 graph too.
- a-18 main_page.c: 922 key accept table (0x4ba490: substeps 0/2/4/6/8/10/14/16, 16 also takes a click when side-menu
  row 4 is selected) and key 0x11 in the key handler (0x4ba584, otherwise identical); new onboarding_main_tick_4bb3ac
  (x-05 main_menu.c; process 2 nudges 1/3/5/7/9/11/12/13/15/18 after 1.5 s and 19 after 3.5 s with cmd 0x14, only when
  no fade runs; a pending app request restarts the process first).
- News tile init / ext-page close redraw through onboarding_news_reflash_51fc14 (922 0x51fd40); touch-tip create uses
  animation init 0x51e40c / phase image 0x51e7ac (922 0x4bc338).
- Still on the older body in 922 (changed-todo): RPC_OnboardingProcessSyncToPeer (0x486518, 276 vs 124 bytes),
  APP_PbNotifyEncodeOnboardingEvent extra body (500 vs 362), welcome_create / touch_tips_create remaining diffs.
  So the onboarding feature is not yet tag-complete.

### 2026-12-05 03:40 CST: O2 W2 check of the leftover onboarding rows (bar fu)
- Correction to W1's "still on the older body" list: RPC_OnboardingProcessSyncToPeer (0x486518) and
  APP_PbNotifyEncodeOnboardingEvent are the same code as 8.4; their TSV sizes (276 / 500) include the literal
  pool. welcome_create and touch_tips_create diffs are all covered (welcome roller key, tip max_width / long
  mode, animation 0x51e40c). Only fix: the event notify NULL fault record line is 296 in 922 (ROM template
  0x7ab780; 8.4 0x78b60c has 294), now G2_FW_SINCE.
- Tracker after fu: changed 216 done / 242 todo / 90 noC; removed 81 / 16 / 71; const 351 / 12 / 1; remap 32 (+16) /
  34 / 29; added 75 of 213 covered (138 uncovered, 50,092 bytes). The tracker does not see in-place G2_FW gating,
  so several onboarding rows still count as todo.

### 2026-12-05 03:46 CST: tracker housekeeping, citations for in-place gated onboarding bodies (bar fv)
- Citation comments ("2.2.9.22 0xADDR: gated in place ...") at welcome_create 0x4bbf44, view_create 0x4bc528,
  touch_tips_create 0x4bc1f8, Onboarding_common_data_handler 0x46d634, onboarding_ble_status_callback 0x46dc68,
  onboarding_page_event_handler 0x46de88, Onboarding_ui_event_handler 0x46e154.
- New: onboarding_touch_request_clear_485ff6 (data manager; mutex only when it exists), called by
  onboarding_saved_color_state_reset in 922 (0x46d1b8 zeroes the process record, then 0x485ff6).
- reviewed.tsv: onboarding_news_fifo_auto_init 0x52080e is relocation-only.
- build/vdiff/2.2.9.22/track4.py (untracked, under build/): a FALSEDONE address (0x4bb3ac, 0x4bbf44) or FALSEHIT span
  (0x46d634) counts once a guarded file cites it on a line that names 2.2.9.22.
- Tracker after fv: changed 224 done / 236 todo / 88 noC; removed 81 / 16 / 71; const 351 / 12 / 1; remap 33 (+16) /
  34 / 28; added 79 of 213 covered (134 uncovered, 47,688 bytes).
- Not counted on purpose: 19 changed-todo rows whose C body has 922 guards but no 922 address citation
  (build/ws-app-20261122/v22922/gated-cand.out: evenhub_data_parser, evenhub_ui_reflash_event_handler, menu_inject_event,
  evenhub_page_event_handler, navigation_page_event_handler, ...). Several are rows with a wrong 922 start (see the Strong
  rows list); each needs a per-function check that every diff is covered before it gets a citation.
- FUN_004bc314 (0x4bc338 -> 0x4ce16e) is a bad pairing: 922 0x4ce16e is a bare bx lr. Left as todo.

### 2026-12-05 03:59 CST: navigation map-page menu helpers (bar fw), handler not wired yet
- navigation_ui_reflash_page_handler (922 0x5623a0, changed-todo, biggest) depends on new code in added spans; ported
  those first, 922-gated, each checked against the 922 disassembly:
  - navigation_data_send.c: navigation_notify_request_end_session_59e8b0 (type 20),
    navigation_notify_request_switch_transport_method_59ea82 (type 18, which 11, method word),
    navigation_send_type_19_shared_59ed14 (type 19, switch answer ack). Encode failure logs and returns -1 in both
    notify senders (older notify senders return 0 silently).
  - navigation_ui_reflash_page_handler.c: map-page custom menu (owner 8) nodes from the 922 .data init (RAM 0x200034b0
    walk/cycling, 0x200034f0 travel mode/end session; option "Switch failed" ROM 0x7b7f58), navigation_state_cb 0x561c24,
    navigation_menu_req_get 0x561c0c, navigation_ui_rebuild_map_page_from_cache 0x561e60, nav_handle_menu_timeout
    0x562014, navigation_menu_req_reset 0x56217a, navigation_menu_loading_timeout_cb 0x562190,
    navigation_menu_loading_fallback_tick 0x5621e8 (7000 ms, sends 0xfb to the own UI).
  - navigation_state_cb keeps the stock fall-through: after a failed begin_loading it still sends 0xf9 (slave) or, on
    the master, the switch request only when a request id is held.
- RAM pairing (ramrev over 922 nav code): 0x20077398 = g2_navigation_flag_20074fe6, 0x2007739e = animation_running,
  0x200773a0 = g2_nav_compass_shown_20074fee, 0x20076a48 = container_b_shown, 0x20076a5c = calibrate_anim.
- Not called yet: the handler 0xfa/0xfb branches (0x5624f4..0x562786) and the data handler callers 0x59dfdc/0x59e27c
  (req reset) and 0x59e08a (fallback tick). No tag until the handler and those callers are switched over.
- Untestable in sim: all of it (needs phone navigation session and menu input).

### 2026-12-05 04:10 CST: navigation_ui_reflash_page_handler, first 922 pass (bar fx), in progress
- Log lines: 79 format-paired log calls (8.4 -> 922, same format and level, matched in order by
  build/ws-app-20261122/v22922/navlines.py) wrapped in G2_FW_SINCE(2, 2, 9, 22, new, old); each literal was unique in
  the body (navlineapply.py, table in v22922/d1/navlineapply.out).
- Ported (922-gated, from the 922 disassembly): prologue (NULL / len < 2 "bad packet", value word only when len >= 6),
  0xfa switch response (status, pending method, report done/failed, travel-mode node selection, rebuild from cache or
  error page, type-19 ack, clear pending/req), 0xfb fallback, MODE_SELECT double click back to the location list with
  the selected row kept in view (was: close app), basic info in ROUTE_LOADING (cache flag, map menu, consume in-flight
  request, select travel mode node), MAP state 0xf8 end session / 0xf9 mode change (status label, state 0 / 1, drop
  menu). Menu registration is a shared static helper (stock inlines it in the rebuild and the basic-info path).
- Still open in this function (call-sequence diff v22922/d1/navbl.diff): ROUTE_LOADING mini/max map file and error
  info / heartbeat-timeout paths (922 drops lv_obj_is_valid checks around 0x563fbe/0x563fee, adds an animation
  destroy at 0x564080 and extra record/clean/exit calls around 0x5640ae..0x5641ae); a full instruction-level pass of
  the remaining states. Callers of the request reset / fallback tick (0x59dfdc, 0x59e08a, 0x59e27c) not switched yet.
  No citation and no tag until those are done.
- 04:13: comment-only fix (922 binary identical): the prologue comment and the type-19 sender comment cited the
  handler start 0x5623a0, which made the tracker count the unfinished handler as done; reworded so it stays todo.
  Tracker (fy): changed 224 done / 236 todo / 88 noC; added 82 of 213 covered (131 uncovered, 44,624 bytes).

### 2026-12-05 04:30 CST: navigation handler finished, exit request, event/page handlers (bars fz, ga)
- New 922 exit-request span 0x55d338..0x55d4d6 ported in navigation_ui_reflash_page_handler.c (gated):
  navigation_app_is_4_or_7_55d338, navigation_ui_start_exit_fadeout_55d34a (NULL root log line 90, opa 255,
  Common_Fadeout), navigation_ui_request_exit_55d3ae (drop when pending, set pending, as master stop a foreground app
  other than 4/7 with RequestDisplayStop and log a failure, then fade out). Every 8.4 "Common_Fadeout + pending = 1"
  exit site in the handler is navigation_ui_request_exit in 922 (no handler store to 0x20076a38 left); done through
  the nav_fadeout()/NAV_FADEOUT_PENDING_SET() macros (macros, not a static function, so older objects stay identical).
- RequestDisplayStop (app/system-alert/system_alert_close_464c36.c) returns the request-core result in the 922 build
  (stock 0x46a4a6 tail-returns it; the new exit request checks it). Older builds keep the void form.
- ROUTE_LOADING: mini/max map file paths use NULL-only checks (no lv_obj_is_valid) in 922; error info and heartbeat
  timeout drop the calibration animation (non-NULL check) before the root is cleaned (0x564072, 0x564116).
- Instruction-level pass of the whole handler (v22922/d1/navndiff.txt, filtered navndiff.sig): every remaining hunk is
  a log line number (already SINCE-wrapped), the exit-request replacement, literal-pool noise or register scheduling.
- navigation_ui_event_handler (0x59dfce, navigation_main.c): INIT resets the menu request, logs line 0x180, registers
  an empty hidden custom menu (menu_set_custom(NULL, 0, 8, 1)) and stores the page name "Navigation" at context
  +0x1c; TICK runs the menu loading fallback first; clock labels NULL-only checks; DISPLAY_EXIT logs line 0x1f7,
  menu_clear_custom(8) and resets the request. The registry page context grows a +0x1c name word in the 922 build
  (system/S2-system-rtos-runtime-data/registry_context_data.c; 0x20 bytes, matching the 922 RAM layout where the
  heartbeat moved from ctx+0x1c to ctx+0x20).
- navigation_page_event_handler (0x59dc10): 922 line numbers (0x87, 0x8a, 0xa0, 0x98, 0xcb, 0xd3, 0xdb, 0xe3), foreground
  0x111 does not dim the page, FOREGROUND_LEAVE with an exit in progress clears the dim flag, re-requests the stop as
  master and returns before the opacity restore.
- fz showed the three older handler objects changed (static nav_fadeout wrapper not inlined); fixed with macros, ga:
  ident 246 DIFF identical set, sims DFU_SAME / HCI 924 / adv 1 display 2 faults 0, binary match, oldsims pass.
- Cited (fully covered): 0x5623a0 navigation_ui_reflash_page_handler, 0x59dc10 navigation_page_event_handler,
  0x59dfce navigation_ui_event_handler, 0x55d338 / 0x55d34a / 0x55d3ae. Untestable in sim (need phone input / exit
  flow): all of them.

### 2026-12-05 04:35 CST: gated-but-uncited review, first four (build-only check gc)
- Checked against the normalised 8.4 -> 922 diff (v22922/ndiff.py) and the 922 disassembly; every change already in C,
  so cited: 0x4c4d00 appSlaveConnOpen (advRestartCback +0x80, ble/u-02-cordio-variants/app_slave_variants.c; the
  display_ble_app_slave_conn_open.c function that carries the stock name is the product callback, not this body),
  0x4b1dac APP_MasterUnpairConnIdEvent (log line 2843 only), 0x5a13ca APP_PbTxEncodeScrollSync (2-word copy, line
  0x11f), 0x4c40b4 appSlaveAdvMode (+0x7c/+0x80 callbacks, G2_TRACE_COMPACT_L1 rate-limited compact record).
- Comment-only; gc: 922 binary identical to bar ga, ident 246 DIFF identical set.
  Tracker (gc): changed 231 done / 230 todo / 87 noC; added 83 of 213 covered (130 uncovered, 44,210 bytes).

### 2026-12-05 04:41 CST: gated-but-uncited review, three more (bar gd)
- PB_RxDisconnectInfo (0x4d1b88): its three log lines were still the 8.4 numbers; now G2_FW_SINCE(2, 2, 9, 22, 0x267 /
  0x26a / 0x26e, old). Rest (throttle reset with argument 0) was already gated. Cited.
- AppMasterSecurityReq (0x518664): line 0x3be and the compact ERR record already covered by trace_invalid_conn_id.
  Cited. teleprompt_machine_handler (0x5a597e): 11 events and lines 0x63/0x67/0x6e/0x75 already covered. Cited.
- appSlaveResolvedAddrInd (0x4c4ea6) looks fully ported (token drop / NULL abort / IRK skip loop) but the
  instruction-level check is not finished; not cited yet.
- gd: ident 246 DIFF identical set; sims DFU_SAME, HCI 924, adv 1 display 2 faults 0; binary match; oldsims pass.
  Tracker (gd): changed 234 done / 227 todo / 87 noC; added 83 of 213 covered (130 uncovered, 44,210 bytes).
- Gated-but-uncited still open (10, after appConnOpen below): evenhub_data_parser, evenhub_ui_reflash_event_handler,
  AppSlaveProcDmMsg, menu_inject_event, evenhub_page_event_handler, menu_inject_event_absolute,
  menu_jump_to_item_instant, ReStartCommandDataHandler, _masterScan, appSlaveResolvedAddrInd.
- 04:43 (build-only check ge): appConnOpen (0x518490) cited: line 0x397 + compact ERR record via
  trace_invalid_conn_id, the AppDbRecordInUse / record-find tail matches. ReStartCommandDataHandler shrank
  1370 -> 728 bytes in 922 (menu jump table removed): real work, next.
- 04:45 (build-only check gf): _masterScan (0x4ae418) cited: lines 1181/1191/1200/1205, APP_BleAdvSuppress(1, 15000)
  and ble_scan_duty_set(0) already gated; rest identical.
- Reconciled (04:47): the "still open (10)" list above was written before _masterScan was cited; after gf the
  gated-but-uncited set is 9: evenhub_data_parser, evenhub_ui_reflash_event_handler, AppSlaveProcDmMsg,
  menu_inject_event, evenhub_page_event_handler, menu_inject_event_absolute, menu_jump_to_item_instant,
  ReStartCommandDataHandler, appSlaveResolvedAddrInd. (The 04:46 report also listed _masterScan as open; it is cited.)

### 2026-12-05 04:52 CST: appSlaveResolvedAddrInd, ReStartCommandDataHandler (bar gg)
- appSlaveResolvedAddrInd (0x4c4ea6..0x4c5168, the functions.tsv size 422 stops mid-body): checked instruction by
  instruction (token drop line 0x2d5, NULL abort 0x2df clearing +0x74/+0x76/+0x6c/+0x79, success path CCC/CSF/
  service-changed/CSRK, LTK-conn match, IRK skip loop and re-resolve under the token, exhausted negative reply 0x383,
  final DmSecSlaveReq). Already all in C; cited.
- ReStartCommandDataHandler (0x444270..0x444834; tsv size 728 also short): its 11 log lines were still the old
  numbers; now G2_FW_SINCE (0xc5, 0xca, 0xcc, 0xce, 0xd4, 0xd9, 0xdb, 0xf7, 0x103, 0x109, 0x12d). New 922 call:
  resuming the menu (app 3) from a background page calls menu_refresh_custom (0x468d84) before the stop request
  (0x444800). The display-off wake (0x444698, helper 0x44425e = app 4 or 7) was already gated. Cited.
- gg: ident 246 DIFF identical set; sims DFU_SAME, HCI 924, adv 1 display 2 faults 0; binary match; oldsims 3/3.

### 2026-12-05 04:53 CST: menu jump/absolute cited (build-only check gh)
- menu_inject_event_absolute (0x465eb0) and menu_jump_to_item_instant (0x4663c4): normalised diff shows only the
  0x34 -> 0x48 row stride (g2_menu_page_item_t already 0x48 in 922), log lines (already SINCE), the signed jump bound
  and the custom-return-row tail (already gated). Cited. gh: binary identical to gg, ident identical set.
- menu_inject_event (0x464e48) is not cited: 8.4 had one 3880-byte body, 922 splits it (the tsv start 0x464e48 is
  mid-function; new helpers 0x464956, 0x464594, 0x4647ea, 0x4649d0), so it needs a function-by-function mapping.
- Gated-but-uncited left (5): evenhub_data_parser, evenhub_ui_reflash_event_handler, AppSlaveProcDmMsg,
  menu_inject_event, evenhub_page_event_handler.

## 04:59 CST: AppSlaveProcDmMsg 0x4c582c finished (bar gi full)
- app_slave_product.c AppSlaveProcDmMsg_4b3ca4, checked against 922 0x4c582c..0x4c5e4c (d1/procdm922.dis, d1/nd-procdm.txt):
  APP_TRACE level-1 arm gains the 922 rate-limited compact record (G2_TRACE_COMPACT_L1; empty before 922);
  remote-feature/DLE yes/DLE no lines 0x645/0x648/0x662, deferred line 0x65d (SINCE); new level-3
  '[DLE] req(immediate)' log line 0x652 (connId, 251, 0x848; compact 0x0cc00000) after DmConnSetDataLen;
  DM_CONN_DATA_LEN_CHANGE_IND uses the plain '[DLE] done connId maxRx maxTx' log line 0x678 (+0, +10, +6) instead
  of the APP_TRACE data-length record (s_data_len gated out in 922); HW error no longer calls ble_diag_reset_begin.
  Cited 0x4c582c. Untestable in sim (DM DLE events).
- Bar gi: ident 246 identical, DFU_SAME/HCI 924/adv 1 display 2 faults 0, cur-sim cmp ok, oldsims 3/3.
- Gated-but-uncited left (4): evenhub_data_parser, evenhub_ui_reflash_event_handler, menu_inject_event,
  evenhub_page_event_handler (instruction pass done: fully covered; real entry 0x4f3df6, tsv 0x4f3d8a is the
  separate evenhub_container_find_node_by_id just ahead of it; cite goes in with the next build).

## 05:02 CST: evenhub page/reflash handlers cited (comment-only; build gj: 922 bin = gi bin, ident 246 identical)
- evenhub_main.c evenhub_page_event_handler: instruction pass of 0x4f3df6..0x4f42d0 (d1/ehpage922.dis): foreground lost
  (0x111 no dim, lines 175/178), foreground (exit-pending stop line 196 via 0x46a4a6, restore line 203), click/scroll
  (0x4a1f20 inject, 0x4ebad2), double click (display-off wake 0x468c8a/0x468c92, lines 254/262), press held/released
  (role 0x45cfdc, events 9/10), exit notify (request_exit 0x4f3bba, record 0x7b7538, lines 282/288): all gated. Cited 0x4f3d8a.
- evenhub_ui_page.c evenhub_ui_reflash_event_handler: pass of 0x4a3ef8..0x4a4bc0 (d1/ehrf922.dis): menu switch response
  (cmd 23), private event 0x51 menu timeout, list/text/image inject, image decode with deferred ack 0x4a3eb0 at all 4
  exits, rebuild (service mode 0x45cfe4, slave abnormal handshake), timeout page, text upgrade (node type/handle check,
  colour level at msg+0x7f0/0x7f4, pb+0x428/0x42c), shutdown (request_exit, close page factory moved to 0x4eb030),
  audio ack/ctrl, unknown cmd 1816: all gated. Cited 0x4a424e. Untestable in sim (phone-app packets).
- Gated-but-uncited left (2): evenhub_data_parser, menu_inject_event.

## 05:09 CST: evenhub_data_parser cited (bar gk full)
- evenhub_data_parser.c, checked against 922 0x4ec2e0..0x4edcb8 (d1/ehdp922.dis): every log line number (57) and every
  string literal used in the body present in C; every callee mapped (incl. moved evenhub_response_imu_ctr_cmd at
  0x4ebfb4, tsv row 0x4ebffc is wrong); create arm (menu validate 687, start/same widget 701/702/diff widget
  704/707 with RequestDisplayExit(0) + AsyncRequestDisplayStartUp(0xe0, data, len, 800) + start record), image raw
  fragment paths (final packet 0x4ec088 at all 3 sites, status-4 ack otherwise), IMU and menu-startup-failed arms read
  instruction by instruction.
- Fix (2.2.9.22 only): the 'do nothing' record (line 702) passed the plain string as its compact string; 922 uses
  '[evenhub.data_parser]do nothing' (ROM 0x787ba8). Added s_do_nothing_s.
- Cited 0x4ece3e. Bar gk: ident 246 identical, DFU_SAME/HCI 924/adv 1 display 2 faults 0, cur-sim cmp ok, oldsims 3/3.
- Gated-but-uncited left (1): menu_inject_event. Correction to the 04:53 note: 922 does not split it. The body is one
  function 0x464b9c..0x465eb0 (4884 B; tsv row 0x464e48/1532 is mid-function); 0x464594/0x4647ea/0x464956 are the
  existing calculate_scroll_position_for_item / menu_scroll_anim_start / menu_focus_change_anim_start (moved), and
  0x4649d0 is menu_scroll_to_opposite_end (already in C). All 37 log line numbers of the 922 body are in C
  (d1/mie922body.dis, d1/nd-mie.txt); the instruction pass of the select arm (0x465530..0x465e50) is next.

## 05:13 CST: menu_inject_event cited (comment-only; build gl: 922 bin = gk bin, ident 246 identical)
- Pass of 0x464b9c..0x465eb0 vs menu_inject_event_461620 + menu_select_current/menu_select_custom_922/
  menu_select_exit_action_922: event dispatch (0/1/2/3), up/down focus/scroll arms incl. max_offset clamp and the
  922 wraps (0x464e7a, 0x4650ee -> 0x4649d0), hook 0x466714 + styles 0x466716 before each animation, select
  (scale anim 0x453202/0x4534fa/0x453234, built-in app arms with RequestDisplayStartUp + start record,
  dashboard, silent mode 0x46a81a(0x10a), ext app/evenhub loading/main), custom menu (children +0x3c/+0x40,
  on_select +0x34 with arg +0x38 and row slot, single-choice check via 0x462d66/0x462dd2), back/display off/close/
  brightness (pending exit 0x2007738f = 1/2/3, master stop 3), cancel 1756, unknown 1759, return-row tail 0x465e16.
  Cited 0x464e48. Untestable in sim (menu input).
- Gated-but-uncited: none left. Next: changed-todo list, biggest first.

## 05:16 CST: loggerSetting_common_data_handler cited (comment-only; build gm: 922 bin = gk bin, ident 246 identical)
- d1/nd-logset.txt (8.4 0x459604 vs 922 0x45bcc4): only the force-sync retry (3 tries, 200 ms osDelay between busy
  results, level-2 line 328 '[LOGGER] force sync incomplete') and the +24 line shift; rest is literal pools. Both already
  in logger_setting_handler.c; all 43 922 line constants produced by C (228 = decode_request 0xe4). Cited 0x45bcc4.
  Untestable in sim (phone logger packets).
- Next changed-todo by size: APP_BleServerDiscCback (0x54b6dc, 3412 B), then ui_Screen1_screen_init,
  News_Widget_ext_init, navigation_ui_create_map_page.

### 05:30 CST: APP_BleServerDiscCback 0x54b6dc + discovery watchdog (bar gn full, gn2 build-only)
- app_ble_discovery.c, all 922-gated (older versions unchanged; ident set identical).
- Watchdog slots grow to 20 B (link, step, retry, silent) and take/close copy them out (0x54b212/0x54b278/0x54b2b2/0x54b5fc).
  arm 0x54b2e6 (diag_start, silent) via 0x54b3e8 (start) and 0x54b3fe (silent re-arm). Timeout 0x54b434 reports only
  when not silent, then always ble_diag_connect_fail(link, 6, 0, 0) (0x4cc46c). Close removes first, then reports.
- FAILED: level 4; ble_att_agg_record(role, conn, 5, 0, 5, 0, discState) (0x4c8404); report as before plus silent re-arm.
- Levels to 4: fall-through (824) and after-inc (856). New "[DISC] round cmpl" logs: master 878 (only when
  ble_storm_active_4ad1ee()==0), slave 934. All 26 lines checked against stock per site.
- Callees all existed in C (ble_att_agg_record, ble_diag_connect_fail, ble_storm_active_4ad1ee, audio_uart_buffer_zero).
- Untestable in sim: GATT discovery failure/timeout paths (need a phone/ring).
- Line-shift checker: build/ws-app-20261122/v22922/linecheck.py (read-only lister). Result: 0 of 215 changed-todo are
  line-only (the tracker already splits const/line-only rows into changed-const). Validation: 110 of 364 changed-const rows
  list as LINEONLY.

### 05:37 CST: _SyncScheduleManagerThreadHandler 0x45eb44 (bar go full)
- sync_schedule_manager.c, 922-gated. Idle IMU lookup: levels 4->3 (873/878/884), onboarding text "...drop lookup event",
  new L2 log 888 when IMU startup is disabled. The idle long-press/getStartUpAppID block is gone; new input event 17
  (click-then-long-press, log 896 L4) starts the menu only (current_app = 3; no 0x1e input command, no dashboard start).
- 20 later lines move -9 (SSM_L), checked per site against 922 (913..1056); the rest of the body is pool/width noise only.
- Old long-press strings gated out of 922. Untestable in sim: idle touch/IMU input events.

### 05:42 CST: dashboard_async_update_data 0x4aa448 (bar gp full)
- dashboard_async_update_data.c (file had no version gating; now includes g2_fw_version.h). All 29 log sites +33 (DL),
  stock detail logs 682..685 and refresh/all-received 728/735 go L3->L4 with matching compact masks. Nothing else changed
  (per-site list vs stock; tsv new size 3322 is short, real body runs to ~0x4ab1d0).
- linecheck.py now also lists LOGONLY (line + level/mask only) and flags "?" when tsv sizes differ (prefix compared only).
  On track-gm: 1 LOGONLY? (this one), 4 LINEONLY? and 3 IDENTICAL? changed-todo candidates; each still needs a per-site check.
- Untestable in sim: phone dashboard packets.

### 05:47 CST: navigation_inject_event 0x565de4 (bar gq full)
- navigation_ui_select.c: linecheck LINEONLY? candidate; per-site check: all 24 log sites +0x1e2 (3263..3440 ->
  3745..3922), same levels/masks/strings, callees map through tsv; only pool words differ. The tsv new size
  (2420) runs into the next function at 0x566758. Untestable in sim: navigation location input.

### 05:51 CST: AppDbShowNvmStatus 0x4842c0 (bar gr full)
- display_ble_pair_failure_children.c: linecheck LINEONLY? candidate; per-site check: all 6 log sites +0x19c
  (2545..2569 -> 2957..2981), same levels/masks/strings; real 922 body 0x4842c0..0x48457c (tsv size 414 is short).
  Untestable in sim: NVM bond-record dump (needs bonded records).
- Tracker (gr): changed 252 done / 209 todo / 87 noC; added covered 87 of 213, 126 uncovered (39,834 B).

### 06:01 CST: const-done audit + 3 false const-done fixed (bar gs full)
- track4 counted changed-const as done when every "old->new" pair in the functions.tsv note was a 922 SINCE pair in a
  matched file. The notes stop at 12 pairs, so longer functions could pass with lines missing. New read-only
  build/ws-app-20261122/v22922/constaudit.py pulls every log line pair from stock (8.4 vs 922, aligned, including
  equal-count non-equal blocks) and writes build/vdiff/2.2.9.22/const_stock_pairs.tsv; track4 now requires those too.
- Result over 351 const-done: 344 ok, 3 PB_TxEncode* (documented in const_derived.tsv: length_line + 3u), 1 false alarm
  (Conversate_common_data_handler: the extra line is in the next function inside the tsv span), and 3 really missing:
  common_text_inject_event (10 lines 803..884 -> +55), NavigationInputEventHandler (1926/1934 -> +76),
  navigation_update_rotated_img (4100 -> 4581). All three now gated per site; audit re-run shows them ok.

### 06:12 CST: _PeerData_TimeoutListener lines (bar gt full) + 3 feature clusters found, not half-wired
- send_timeout_end.c audio_uart_send_end4: 922 0x4600e0 line 1200 -> 1191 (submit-failed 1203 -> 1194, line+3),
  full body checked by ndiff (tsv size 112 is short; tail past it is literal pool + next fn). Cited.
- health_ext_widget_page_create (922 0x50f9e4) NOT edited: its new +0x5cd "insight status" byte is written by
  health_data_save_single_highlight (remap-todo), an added init at 0x513828 (sets 3) and new code 0x5141fc..0x5146b8.
  Porting the reader alone would be half-wired; it goes with the health_data_manager cluster.
- ui_Screen1_screen_init (922 0x4fc68c) NOT edited: new "adopt peer(master) tile index" block needs the tile-index
  sync feature: take-pending 0x4a9616 (added), dashboard_sync_tile_index_to_peer 0x4a9624 (added),
  Dashboard_common_data_handler event 20 writer (changed-todo, 860 -> 1796 B), callers in Dashboard_ui_event_handler
  0x4ac18c and dashboard_main_screen_reset 0x4fa968. Rest of the function is line shifts (+27 / +45).
- ui_display_thread_handler (922 0x445290) NOT edited: line shifts +54/+55 plus one new call 0x468cac (clears flag
  byte 0x20077390) before SVC_Settings_AutoBrightnessClose; 0x467f8c..0x4694a4 has no functions.tsv or added.tsv
  rows at all, so that callee is uncatalogued. Needs identifying first.
- mspi_flash_mutex_unlock (line 204 -> 263, full body checked) has no C definition in g2/src (extern only); listed.
- track4: added spans that overlap a remapped old body were counted whole; now the uncovered gaps (>=16 B) are
  listed as remap-gap. Tracker gt: added covered 97 of 213, 143 uncovered (45,586 B), incl. 0x5141fc 1212 B.

### 06:15 CST: 2 checker candidates are code-identical (build-only gt2: cmp == gt bin, ident set identical)
- semantic_get_orientation_vector (922 0x4b6e58) and navigation_send_type_8_shared (922 0x59f09c): full bodies
  compared; only RAM/ROM literal and callee addresses differ (no line numbers). Comment-only 922 citations added.
- FUN_004448f4 (922 0x44657e) is NOT line-only: new "mark compress log rotation after OTA failed after retries"
  retry path past the tsv size (112 B). Back on the todo list.

### 06:24 CST: ui_display_thread_handler (bar gv full; gu discarded: one line was +54 instead of +55)
- display_thread.c: 18 log sites per-site checked with logsites (8.4 vs 922): 17 are +54, "unknow display thread
  command" is 859 -> 914 (+55). New call menu_display_off_clear_468cac() (menu_page.c, M4f) before
  SVC_Settings_AutoBrightnessClose in shutdown_display (922 0x4458b4). Body checked to 0x445c92 (tsv size short).
  Cited 0x445290. Built 922 ELF shows all 18 line values and the call order.

### 06:28 CST: dashboard tile-index sync cluster (bar gw full)
- dashboard_handlers.c: g2_dashboard_pending_peer_tile (.data -1, 922 RAM 0x200006ac);
  dashboard_take_pending_peer_tile_index (0x4a9616); dashboard_sync_tile_index_to_peer (0x4a9624: master only,
  {20, tile<256 else 0} via SendDataToPeerExt(1,msg,2,0,5), L2 line 112 on failure);
  Dashboard_common_data_handler sub-event 20 (slave, length >= 2: pending = data[1], L3 line 928) and all 7 lines
  +33 (cites 0x4ab3f0; real body ends 0x4ab7b2, tsv size 1796 is long); Dashboard_ui_event_handler EXIT now syncs
  last_saved_tile to the slave after ui_Screen1_Deinit (0x4ac188) and its 4 lines are gated (1135/1193/1225/1268).
  Dashboard_ui_event_handler NOT cited: its INIT "highlight clear at startup" block (lines 1171/1173) and the
  darkened-widgets restore at 0x4abf90 belong to the health highlight cluster (still todo).
- ui_dashboard_main_screen.c ui_Screen1_screen_init: 8 lines (+27 / +45) and the slave "adopt peer(master) tile
  index" block (L3 1774, role 0x45cfe4 == 2, skipped when the layout was just reset). Cites 0x4fc68c.
- ui_dashboard_main_screen_layout.c dashboard_main_screen_reset: take pending + sync tile 0 (0x4fa94e). Cited.
- Built 922 ELF checked: line sets {833..908, 928} and {1754, 1774, 1785..1982}; sync fn and reset tail-call match.
- Untestable in sim: peer tile sync (needs two glasses / peer link).

### 06:35 CST: mspi_flash_mutex_unlock (bar gx full) + FUN_004448f4 + health cluster plan
- mspi_flash_mutex_unlock is first-party (driver\flash\drv_mx25u25643g.c, not vendor HAL). Its C already exists as
  audio_uart_brightness_commit_46f604 (ui/freetype/font-flash/display_font_flash_lock.c); only the extern in
  g2c_untested_leaves.c uses the stock name. Line 204 -> 263 gated; cited 0x474dfa.
- FUN_004448f4 (tsv row 0x44657e spans 3 functions): the OTA retry change is in _evenOtaTpSuccess 0x4465fe and is
  already ported in ota_service_export.c (ota_trace_elapsed_444976, 922 block calling
  svc_compress_log_mark_rotate_after_ota, line 460). The other two parts differ only in encoding. Nothing to edit.
- Health insight cluster (todo, too big for one window; nothing edited yet). Pieces:
  * pb: g2_health_pb_mult_highlight_t gains a status byte at +0x315 in 922 (decoder must fill it);
    PB_RxHealthMultHighlight 0x572e?? logs "pMultHighlight: Highlight_count=%d, status=%d" (line 381, L4).
  * health_data_reset (922 0x513828): also sets status (+0x5cd) = 3 and clears a 40-byte date at +0x5d0
    (store grows past 0x5d0 in 922).
  * new 0x51385a: compares the stored highlight date (+0x5d0, words 3..5) with today
    (service_time_current_epoch_get + service_time_epoch_to_calendar), under health_lock_storage.
  * health_data_save_mult_highlight (922 0x5141fc, misfiled as a remap gap): date snapshot, "Failed to lock
    storage", status copied from pb, cap 3 with "exceeds protocol capacity" log, "Saved empty highlight
    snapshot", status = 1 when anything was saved, "No valid items" log, %u counts, lines +61..+78.
  * health_data_convert_highlight_from_pb (0x5145a8), health_data_save_single_highlight (0x513fb0, 392 -> 588),
    save_single / save_mult / convert_from_pb (remap-todo).
  * Dashboard_ui_event_handler INIT: "Highlight date differs from today while BLE disconnected, clear on startup"
    (1171/1173) and the darkened-widget restore at 0x4abf90.
  * health_ext_widget_page_create reader (rows < 5 cap, LOOKING_GOOD vs GATHERING_INSIGHTS on status 2).
- _AppDbUpdateNVM: 19 -> 20 log sites with level changes around 1227..1256; needs string-aligned per-site work.

## 06:45 CST health insight cluster, stage 1 (bar gy, unwired)
- Store growth gated: g2_health_data is 0x5f8 bytes in 2.2.9.22 (0x5d0 before); g2_health_store_t gets insight_status (+0x5cd) and, under `#if`, snapshot_date[10] (+0x5d0). health_data_reset's memset follows (0x5f8, matches 922 0x51399a).
- Line gates: save_single/save_mult/convert_from_pb +45, convert_highlight_from_pb 567.
- New unwired 922 functions: health_data_highlight_snapshot_reset (0x513828), health_data_highlight_date_is_stale (0x51385a), health_data_clear_highlight (0x5139b0, lines 123/130).
- g2_health_pb_mult_highlight_t gains flag314 and status (+0x315).
- Bar gy: 2723/2723, ident set identical (3 checked), sim DFU_SAME/HCI 924/adv 1/display 2/faults 0, old sims 3/3.
- Stage 2 (wiring) next: pb tag 3, PB_RxHealthMultHighlight logs, save_single/save_mult_highlight 922 rewrites, Health_Page_Reflash clear, Dashboard INIT stale-date clear, health_ext_widget_page_create placeholder/rows.

## 06:54 CST health insight cluster, stage 2 wired (bar gz)
- pb: mult-highlight descriptor gains tag 3 (u8 status @0x315, field count 3), matching 922 ROM 0x794250/0x7a0760; PB_RxHealthMultHighlight logs count and status (masks 0x10800000/0x0c800000).
- health_data_save_single_highlight (922 0x513fb0) and health_data_save_mult_highlight (922 0x5141fc) rewritten under `#if`: checked storage lock (rc 5), status/date recorded, 3-item protocol cap with truncation log, empty snapshot stored with its status, "No valid items" log, %u batch log. The old "No highlight data to save"/batch strings are gated to pre-922.
- Health_Page_Reflash: data[0]==2 clears the snapshot (health_data_clear_highlight, L1 564 on failure); lines 569/590.
- Dashboard_ui_event_handler INIT (role 1): BLE down and stale snapshot date -> {6, 2} reflash, L2 1171 / L3 1173. REFLASH event re-applies darken_tile_indicators + darken_widget_colors_recursive when darkened (922 0x4abf84).
- health_ext_widget_page_create: at most 5 insight rows; empty page shows ID_DASHBOARD_HEALTH_LOOKING_GOOD when status==2, else GATHERING_INSIGHTS.
- Built ELF checked: descriptor words/counts, all new call sites and line immediates present. Convert-failure lines 398/478 are folded away by the compiler (convert cannot fail with non-NULL args), same as the existing 8.4 build.
- Bar gz: 2723/2723, ident set identical, sim DFU_SAME/HCI 924/adv 1/display 2/faults 0, old sims 3/3.
- Untestable: health highlight sync (phone highlight packets, BLE-down startup clear).
- Next: _AppDbUpdateNVM cluster (922 0x48160c plus the new helper span 0x480d00..0x480eb8 and _updateOneRecordToNVM 0x480eb8).

## 06:59 CST _AppDbUpdateNVM (bar ha)
- display_ble_privacy_rewrite.c: 2.2.9.22 body for _AppDbUpdateNVM (922 0x48160c) under `#if`, older bodies untouched. Slot classification moves to the new helper span 0x480d00..0x480eb8, ported as app_db_record_fields_sane (0x480d00), _flags_sane (0x480d58), _uniform (0x480d7a), _bonded_in_use (0x480db6), _keys_blank (0x480dd6), _slot_free (0x480e48). "use free slot[%d]" replaces "Found empty slot"; the LRU scan skips rows with bad flag bytes and no longer dumps each row; EVICT slot/old/new (L2 1227/1231/1235) replace "Replacing record"/"Old device"; lines 1037..1265.
- The helpers are exported for the remaining callers (0x4803e0, 0x4804fa, 0x480c18, 0x483f54), which are not ported yet; _updateOneRecordToNVM (0x480eb8) changes also still todo.
- Built ELF: all 20 line immediates present; slot_free called from the unrolled loops.
- Bar ha: 2723/2723, ident set identical, sim DFU_SAME/HCI 924/adv 1/display 2/faults 0, old sims 3/3.

## 07:01 CST health citations (build-only ha2)
- Comment-only citations for fully covered functions: health_data_save_single 0x513a58, health_data_save_mult 0x513c5e, health_data_convert_from_pb 0x513f0e, health_data_convert_highlight_from_pb 0x5145a8 (ndiff: line immediates only), PB_RxHealthMultHighlight 0x572e2c, Health_Page_Reflash 0x50e926 (ndiff: new prefix + lines + register swaps). Dashboard_ui_event_handler and health_ext_widget_page_create stay uncited (other 922 changes remain).
- Build-only check: binary identical to the ha sim binary, ident set identical.

## 07:05 CST _updateOneRecordToNVM (bar hb)
- display_ble_privacy_nvm_write.c: log lines 865/874 (were 521/530); ndiff otherwise identical apart from literal pools. Cited 0x480eb8.
- Bar hb: 2723/2723, ident set identical, sim DFU_SAME/HCI 924/adv 1/display 2/faults 0, old sims 3/3.
- Tracker after ha2: changed 263 done / 200 todo / 85 noC; const 351 done / 12 todo / 1 noC; remap 38 done / 31 todo; added covered 102 of 213, 138 uncovered (43,420 B).
- Next in the bond-DB cluster: AppDbUpdateRecordTimestamp (922 0x4840e8) now takes _dbNextTimestamp (0x47f518, new) whose overflow path calls a renumber helper (0x484168); then the helper callers 0x4803b8 (added, 732 B), _CopyRecListFromNvmToRam, AppDbVerifyMramWrite.

## 07:10 CST bond-DB timestamps (bar hc)
- New _dbNextTimestamp (922 0x47f518) as app_db_next_timestamp in display_ble_pair_timestamp_update.c: overflow log L2 line 144, then AppDbResetAllTimestamps, then ++counter.
- AppDbUpdateRecordTimestamp (0x4840e8) takes its stamp from it; line 2907.
- AppDbResetAllTimestamps (0x484168): lines 2925/2935/2944; each renumbered row goes through _AppDbPersistRecord (922 calls 0x481fc8).
- _AppDbPersistRecord (0x481fc8): lines 1286/1295.
- Note: 8.4 stock AppDbResetAllTimestamps also calls _AppDbPersistRecord (0x47ba94) while the C for 2.2.7.14/2.2.8.4 calls the bare rewrite; left as is to keep older builds byte-identical (pre-existing, worth a look).
- Bar hc: 2723/2723, ident set identical, sim DFU_SAME/HCI 924/adv 1/display 2/faults 0, old sims 3/3.

## 07:15 CST bond-DB stamps and slot healing (bar hd)
- AppDbValidateRecord (0x482164, pair_state.c), AppDbNewRecord (0x482550, display_ble_pair_record_create.c: no-slot log now L1 mask 0x04000000, line 1675) and AppDbFindByLtkReq (0x482c68, pair_record_identity.c) take stamps from _dbNextTimestamp (APP_DB_NEXT_STAMP); 922 lines 1367/1395/1411/1418, 1629/1647/1675.
- New _AppDbHealUninitSlots (0x4803b8) as app_db_heal_uninit_slots in display_ble_privacy_rewrite.c: a uniformly non-zero-filled NVM slot is zeroed (own 256 B zero buffer), insane non-uniform slots only logged (lines 410/418/431/438). AppDbInit (0x4826dc, display_ble_privacy_start.c) calls it after the cache flush.
- Untestable in the sim: timestamp-overflow renumbering and uninit-slot healing (the sim NVM image has no such slots).
- Bar hd: 2723/2723, ident set identical, sim DFU_SAME/HCI 924/adv 1/display 2/faults 0, old sims 3/3.

## 07:20 CST NVM load and MRAM verify (bar he)
- _CopyRecListFromNvmToRam (0x480694, display_ble_privacy_loader.c): new SKIP/LOAD/EMPTY/summary texts (MAC, type, stamp; masks 0x12800000/0x10c00000), lines +101..+113; after the load it restores the LRU counter (0x20076580) from the newest stamp among non-free, sane NVM slots (line 630) and renumbers via AppDbResetAllTimestamps when it is >= 0xffffffeb (line 641).
- AppDbVerifyMramWrite (0x4836c8, display_ble_pair_record_validate.c): only log lines moved (+385), all 16 gated.
- Bar he: 2723/2723, ident set identical, sim DFU_SAME/HCI 924/adv 1/display 2/faults 0, old sims 3/3.

## 07:24 CST keydb dump and lookup stamp (bar hf)
- AppDbShowAllRecordsStatus (0x483d68, display_ble_pair_record_status.c): 922 rewrite as a keydb NVM dump: per-slot flags (occupied/valid/inUse/+0xc3), key mask, stamp and MAC (line 2860), census occupied/valid/zombie/free with the NVM-full note (2880), LRU ends (2886), end marker (2888).
- AppDbFindByAddr (0x482c04, pair_record_lookup.c): stamp from _dbNextTimestamp.
- The bond-DB cluster is complete: _dbNextTimestamp, timestamp update/reset, the 0x4803b8 heal, _CopyRecListFromNvmToRam, AppDbVerifyMramWrite and every _dbNextTimestamp caller (0x4821d0, 0x48267e, 0x482c48, 0x482cb6, 0x4840f2).
- Bar hf: 2723/2723, ident set identical, sim DFU_SAME/HCI 924/adv 1/display 2/faults 0, old sims 3/3.

## 07:28 CST navigation map page and Even AI text merge (bar hg)
- navigation_ui_create_map_page (0x55e85c, navigation_ui_pages.c): lv_obj_null_on_delete (upstream LVGL, 922 0x43ea66) on the A clock/loading, B clock, max-map and B loading globals; lines 937/1338.
- even_ai_async_update_data (0x4f5276, even_ai_ready_4e20f2.c): saved-text clamp 1023 (was 1024, the terminator wrote past the buffer); the saved text is dropped when the new chunk already starts with it (g2_lfs_memcmp); copy_bytes only when the stream is shorter than the saved prefix; 6 lines moved.
- Deferred: navigation_ui_startup_page_create only adds the clear of a new map-cache-ready byte (RAM 0x20077398) owned by the new rebuild-map path (0x561e60) and navigation_ui_reflash_page_handler; it goes with that cluster. common_text_create: the config struct copy shrank 2068 -> 2062 bytes, so its layout changed; needs a field-offset pass first.
- Bar hg: 2723/2723, ident set identical, sim DFU_SAME/HCI 924/adv 1/display 2/faults 0, old sims 3/3.

## 07:32 CST news list focus frame and OTA export lines (bar hh)
- News_Widget_ext_init (0x507994, ui_widget_news_page_ext.c): border of the dashboard focus frame (RAM 0x20076ef8, g2_dashboard_focus_frame) set to 0 over the news list and 255 over the empty state; 7 lines moved (2270 sits in the never-taken restore branch the compiler drops, as before).
- _exportFileParse (0x449fb8, ota_service_export.c): 15 log lines +160, nested over the 2.2.7.14 values.
- Bar hh: 2723/2723, ident set identical, sim DFU_SAME/HCI 924/adv 1/display 2/faults 0, old sims 3/3.

## 07:35 CST citations and const rows (bar hi)
- attsCsfActClientState 0x542be8: already ported (G2_TRACE_COMPACT_L1 arm), now cited.
- health_ext_widget_page_create 0x50f9e4 (real body; the 0x5100EE row is wrong): ndiff of the whole body shows only the 5-row cap and the +0x5cd LOOKING_GOOD/GATHERING choice from bar gz; now cited.
- Const rows: AppDbCheckValidRecord 0x48237c line 1441; DRV_IMUReadWhoAmI 0x4b757e line 1811; DRV_MAGReadWhoAmI 0x4b75f0 line 1826; EvenAI_common_data_handler 0x4f5b28 lines 670/677; am_devices_mspi_jbd4010_configure 0x5abed6 delay after command 0x99 is 70 ms (was 50).
- Not const-only after all: menu_find_item_by_name / menu_item_icon_create (52 -> 72 is the menu item stride; the menu item struct grew 20 bytes with the menu_set_custom cluster); quicklist_send_completed_uids (20 -> 10 is a behaviour constant, still to read).
- Bar hi: 2723/2723, ident set identical, sim DFU_SAME/HCI 924/adv 1/display 2/faults 0, old sims 3/3.

## Bar hj (07:39 CST): const rows
- terminal_running_app_ids.c getRunningAppID, 2.2.9.22 0x445074: log lines 0x27a/0x27f/0x283/0x289 (were 0x244/0x249/0x24d/0x253).
- settings_dump_config.c, 2.2.9.22 0x46f29c: DUMP_LINE0 0xac+i (was 0xaa+i).
- Bar: ident 3 checked, DIFF set identical to base246; sim DFU_SAME, HCI 924, adv 1, display 2, faults 0, bin cmp same; old sims 3/3.

## Bar hk (07:45 CST): quicklist_send_completed_uids
- quicklist_aux_update_4f6328.c, 2.2.9.22 0x509668: completed-UID batch size 10 (was 20) via QL_COMPLETED_BATCH; log lines 1220/1236/1267/1271 (+2). Object verified (cmp #0xa clamp, line immediates).
- Bar: ident 3 checked, DIFF set identical to base246; sim DFU_SAME, HCI 924, adv 1, display 2, faults 0, bin cmp same; old sims 3/3.
- Next: dashboard_ext_apply_layout_pb_to_runtime is not const-only (1134 -> 1352 B); dashboard_ext_load_layout_pb_file (908 -> 916 B, lines +36) C still to locate.

## Bar hl (07:56 CST): menu item size audit, evenhub loading menu
- Menu row size 52 -> 72 B audit: no live mismatch. g2_menu_page_item_t is G2_FW_SINCE(0x48, 0x34) in
  menu_page_private.h and service_kvdb_module_configure.c; g2_menu_display_items / g2_menu_page_items are 0xb40 B
  (40 rows) and g2_menu_builtin_apps carries the zero tail; G2_MENU_ITEM_MAX / G2_KVDB_MENU_ITEM_MAX are 40.
  Only six 922 objects reference the arrays (storage_data, service_kvdb_module_configure, menu_page_data,
  menu_page, menu_page_navigation, menu_page_ui), all sizeof-based. Objects: find_by_name steps by 0x48,
  icon_create indexes by r*9*8. kv record items stay 44 B (0x6e8 = 8 + 40 x 44).
  menu_set_custom 0x46319e / menu_clear_custom 0x463388 were already live (translate, conversate, evenhub_ui, navigation).
- Cited: menu_find_item_by_name 2.2.9.22 0x46620c, menu_item_icon_create 2.2.9.22 0x466868; const_derived rows for 52->72.
- evenhub_loading_page_ui_event_handler, 2.2.9.22 0x4a08cc: startup ends with menu_set_custom(NULL, 0, 0xffe, 0)
  (0x4a0c2c), exit ends with menu_clear_custom(0xffe) (0x4a0db4); 10 lines moved (+2/+5/+8). Object verified.
- Bar: ident 3 checked, DIFF set identical to base246; sim DFU_SAME, HCI 924, adv 1, display 2, faults 0, bin cmp same; old sims 3/3.

## Bar hm (08:00 CST): navigation map-cache-ready byte (live mismatch fixed)
- The 922 rebuild path used g2_navigation_flag_20074fe6 (the foreground-layer flag; 922 0x20077397, set/cleared by
  navigation_page_event_handler 0x59dc10, read by navigation_foreground_layer_active) as the map-cache-ready byte.
  Stock 922 uses a separate new byte 0x20077398: written only by startup 0x55ddae (0), reflash 0x563dba (1, route map
  shown) and 0x564354 (0, END_SESSION); read only by navigation_ui_rebuild_map_page_from_cache 0x561e60.
- New g2_navigation_map_cache_ready_922 (navigation_data.c, 922 only); the rebuild check/log and the two reflash
  stores now use it, so the foreground flag is no longer set by the route-ready path or cleared by END_SESSION.
- navigation_ui_startup_page_create, 2.2.9.22 0x55dc40: clears the new byte after the 64-byte buffer (object order
  verified); lines 0x251/0x29d/0x2de/0x2f6/0x30f (were 0x217/0x262/0x2a3/699/0x2d4).
- Bar: ident 3 checked, DIFF set identical to base246; sim DFU_SAME, HCI 924, adv 1, display 2, faults 0, bin cmp same; old sims 3/3.

## Bar hn (08:04 CST): dashboard_ext layout-hash consistency
- dashboard_ext_common_data_handler, 2.2.9.22 0x515afc: PEER_STATE with both files present and len >= 34 copies the
  slave's 32-byte hash (bytes 2..33, NUL at 31), compares it with the local layout hash (text1 getter, 922 0x5164c0)
  via strncmp 31; an empty side or a difference logs the SEVERE mismatch (line 737, 0x04800000), deletes the local
  file, clears the ready byte and sends delete record 4. Lines +8 (0x2a5..0x2c5) and +36 (0x2f1..0x329). Object verified.
- dashboard_ext_report_pb_state_to_peer (service_prepare9.c), 2.2.9.22 0x51530e: 34-byte record with
  strncpy(hash, 31) when the file exists; log line 0x1f9 with hash='%s', compact flags 0x0c800000. Object verified.
- Note: functions.tsv pairs 8.4 0x506c28 with 922 0x5164a8, but by code 0x506c28 (text1, decoded +0x10) is 922 0x5164c0
  and 0x5164a8 is text0; the tracker's "added 0x5164C0" row is that getter.
- Bar: ident 3 checked, DIFF set identical to base246; sim DFU_SAME, HCI 924, adv 1, display 2, faults 0, bin cmp same; old sims 3/3.

## Bar ho (08:08 CST): dashboard_ext load/apply lines
- dashboard_ext_load_layout_pb_file (service_prepare8.c), 2.2.9.22 0x516114: same code, 8 lines +36 (0x339..0x370).
- dashboard_ext_apply_layout_pb_to_runtime (dashboard_apply_layout.c), 2.2.9.22 0x516524: same code, 7 lines +36
  (0x391..0x432); the 1134 -> 1352 size change is the literal pool only.
- Bar: ident 3 checked, DIFF set identical to base246; sim DFU_SAME, HCI 924, adv 1, display 2, faults 0, bin cmp same; old sims 3/3.
- Already ported earlier (no change needed, tracker rows stale): common_text_create 0x80e config with colour level
  (common_containers_private.h, citation added for the next bar); health_ext_widget_page_create 0x50f9e4 (see bar gz/hi).

## Bar hp (08:12 CST): ble_pair_record_next bounds, common_text citation
- ble_pair_record_next (pair_record_iter.c), 2.2.9.22 0x482444: resolves current to its slot index first (pointer
  not in the 10-slot table -> 0), then scans only the following slots for +0x2f/+0x30 set; 8.4 walked 9 rows past
  current with no table-end clamp. Our compiler unrolls the index search (same behaviour).
- common_text_create cited 2.2.9.22 0x4f0ca2 (config 0x80e and colour-level path were already ported).
- Bar: ident 3 checked, DIFF set identical to base246; sim DFU_SAME, HCI 924, adv 1, display 2, faults 0, bin cmp same; old sims 3/3.

## Bar hq (08:15 CST): dashboard ext expand hide, conversate event-name citation
- ext_expand_anim_ready_cb (ui_dashboard_main_screen.c), 2.2.9.22 0x4fb580: after dashboard_ext_widget_init, adds
  LV_OBJ_FLAG_HIDDEN to g2_dashboard_obj_20074ba4 (922 0x20076f00) and the tileview (0x20076f04) when non-NULL.
  tileview_ext_event_handler / collapse cb have no matching clear in 922 (const-only / moved), so ported as stock.
- conversate_ui_event_name cited 2.2.9.22 0x5c6c40 (27-entry table already ported).
- Teleprompt: teleprompt_ui_visible_lines reads +0x24 in 922 (8.4 +0x28); with 19 teleprompt changed-todo rows this
  is a struct-layout cluster (doc struct offsets in teleprompt_ui_internal.h need re-checking), deferred.
- Bar: ident 3 checked, DIFF set identical to base246; sim DFU_SAME, HCI 924, adv 1, display 2, faults 0, bin cmp same; old sims 3/3.

## Tracker (08:17 CST, after hq)
- const_derived rows for quicklist 20->10 and the settings-dump DUMP_LINE0+i pairs: const-todo is now 0
  (const 363 done, 1 noC). changed 284 done / 179 todo / 85 noC; remap 38 done / 31 todo; added 106/213 covered,
  134 uncovered (41,674 B). Stale todo rows that are already ported: health_ext_widget_page_create (row address
  0x5100EE is wrong; real body 0x50f9e4 cited).

## 2026-12-05 08:27 CST - teleprompt pass, part 1 (bar hr)
- Struct audit (Kalani's use_audio concern): all teleprompt struct copies are already gated (05:11 entry):
  app config 0x28 in 922, a-53 fsm_ctrl scroll_mode +0x28 / ai at +0x2c, a-54 doc display_lines +0x20,
  p-09 ctrl display_lines +0x24 / ai_sync +0x2c / jump_page +0x3c. Built 922 object: visible_lines reads
  ctrl+0x24 (stock 0x56d2a4 `ldr r0,[r0,#36]`); teleprompt_action_page_data reads +0x39/+0x3c/+0x24 as stock.
  No live wrong-offset reads found.
- teleprompt_ui_actions.c 922 log lines (each value read from the stock disassembly): display_menu
  0x478/0x485/0x48f, main_create 0x4b9, display_main 0x504, list_update 0x517/0x557/0x564, menu_up
  0x5a1/0x5a6/0x5ae, main_up 0x5ee, main_down 0x5ff, ai_sync 0x611, scroll_sync 0x63a/0x63e/0x644/0x64b,
  gif_complete 0x815, collapse 0x845, elapsed 0x867/0x86e/0x87d. Each was checked in the built object.
- exit_animated (0x56f50c): arg 5 -> ID_TELEPROMPT_SWITCHING_FAILED toast (root, text, 6, 1, 0).
- pb_service_teleprompt.c: new APP_PbTxEncodeModeSwitchRequest 0x5a0f38 (cmd 0xa8, tag 15, u8 mode, line
  0x9e) and APP_PbTxEncodeEndSessionRequest 0x5a1024 (cmd 0xaa, tag 17, line 0xb7). Both use notify,
  as FileListRequest does. Not called yet.
- teleprompt_action_page_data line 0x14b.
- Remaining teleprompt work, which is a new feature (scroll-mode menu + end session), not offsets:
  - UI added span 0x56ceda (904 B): menu cover object; mode badge helper 0x56cf46 (factored out of
    main_page_create); i18n fill 0x56cfc4 for menu nodes RAM 0x20004484/0x200044e4/0x20004524;
    menu registration 0x56d048/0x56d074; request/timeout 0x56d0a0..0x56d162 (ui+0x1bc req, +0x1c0
    pending mode, +0x1c4 6600 ms timer); teleprompt_menu_cb 0x56d198.
  - UI added span 0x56f584 (1412 B): action_end_session plus three mode_applied/failed actions.
  - UI FSM 17 -> 20 events (table ROM 0x6c3adc).
  - Call-site changes: display_menu_page (bl 0x56d074), main_page_create (bl 0x56cf46),
    file_list_update (menu config 0xf52/0xf53 block), action_exit (state 1 / reason 2 block),
    teleprompt_ui_init/deinit.
  - Must land as one wired stage.
- Bar hr: build 2723/2723, 19 unresolved ok; ident 3 checked, same DIFF set; DFU_SAME, HCI 924, adv 1,
  display 2, faults 0; cmp ok; old sims 3/3.

## 2026-12-05 08:32 CST - settings_set_brightness_level + teleprompt citations (bar hs)
- settings_set_brightness_level (C audio_setting_manual_brightness_46c1c8, alias; 2.2.9.22 0x47001c): new uint8
  notify argument; after the refresh, notify != 0 calls setting_notify_device_status_to_app (0x4a9380).
  Callers: setting_handle_brightness_setting 0x46be94 passes 0 (setting_type1_brightness_466bec.c);
  atBrightnessHandler 0x5ba6e8 passes 0 (eat_core_sensor.c). The third caller, 0x5c0db4 (passes 1), sits in an
  unported added function (level index -> table 0x7b431c), so there is no C caller yet. Older versions keep the
  one-argument form.
- Citations, all already fully covered, for: teleprompt visible_lines 0x56d2a0, display_main_page 0x56e744,
  page_data 0x56ebd4, menu_scroll_up 0x56ec00, main_scroll_up/down 0x56ee8c/0x56ef00, ai_sync 0x56ef70,
  scroll_sync 0x56f054, gif_complete 0x56fb08, collapse_anim_ready_cb 0x56fbfe, collapse_animate 0x56fc28,
  update_elapsed_time 0x56fcec, teleprompt_action_page_data 0x5a624a. exit_animated 0x56f50c was cited in bar hr.
- reviewed.tsv:
  - health_ext_widget_page_create: the functions.tsv row is Strong, so it was not edited. Its 0x5100ee is
    mid-body; the real start is 0x50f9e4, already cited.
  - download_flashimg 0x591e6c: relocation-only. The single differing "instruction" is unreachable padding.
- Bar hs: build 2723/2723, 19 unresolved ok; ident 3 checked, same DIFF set; DFU_SAME, HCI 924, adv 1,
  display 2, faults 0; cmp ok; old sims 3/3.

## 2026-12-05 08:38 CST - teleprompt UI record 0x1bc -> 0x1c8 (bar ht)
- 2.2.9.22 grows the teleprompt UI record by three fields:
  - mode_req +0x1bc
  - int16 mode_pending +0x1c0 (-1 = none)
  - mode_timer +0x1c4
- teleprompt_ui_init (0x56d698) and teleprompt_ui_deinit (0x56d7b0) clear 0x1c8 bytes.
- Gated the field addition and the size assert in both struct copies: a-53 teleprompt_ui.c and
  a-54 teleprompt_ui_internal.h. The BSS g2_teleprompt_ui_window is now 0x1c8 for 922. The built
  init and deinit memset 0x1c8.
- Older versions are unchanged (ident has the same DIFF set). The other views (p-09, timer_mgr,
  line_view) only read below +0x1bc and have no size assert.
- Next session, the teleprompt menu feature as one wired stage. Notes for it:
  - Menu nodes (.data via lz77init):
    - 0x20004484: three mode children {cb 0x56d199, arg 0/1/2, options 0x7b8d60
      (ID_GENERAL_SWITCH_FAILED), option_count 1}.
    - 0x200044e4: {SCROLL_MODE -> children x3} plus 0x20004504 END_SESSION {cb 0x56d199, arg 0xff, kind 4}.
    - 0x20004524: SCROLL_MODE alone (file-list page; menu_set_custom(...,1,6,1)).
  - Actions: teleprompt_ui_action_end_session 0x56f584, mode_applied, mode_applied_menu (ends 0x56fafa),
    mode_failed.
  - UI table ROM 0x6c3adc (20 events). New columns:
    - state 1: events 18/19
    - state 2: events 14-19
  - Template: the translate_ui.c language menu (same 6600 ms timer, begin_loading, deadline callback).

## 2026-12-05 08:43 CST - teleprompt scroll-mode menu helpers, not wired yet (bar hu)
- New in a-53 teleprompt_ui.c (922 only), each checked against the stock disassembly:
  - menu nodes g2_teleprompt_mode_nodes[3] (RAM 0x20004484), g2_teleprompt_main_menu[2] (0x200044e4)
    and g2_teleprompt_list_menu (0x20004524), with .data values from lz77init
  - texts 0x56cfc4
  - timer stop / reset / converge / deadline / timer cb / timer start: 0x56d14a / 0x56d0a0 / 0x56d0ba
    (line 0xff, 0x08400000) / 0x56d12c / 0x56d134 / 0x56d162 (6600 ms, repeat 1)
  - publish_main 0x56d048: (menu, 2, owner 6, 0)
  - publish_list 0x56d074: (menu, 1, owner 6, 1)
  - teleprompt_menu_cb 0x56d198: 0xff -> menu_mode_set2, then on master EndSessionRequest and controller
    post 17; same mode -> menu_mode_set1; otherwise begin_loading -> req/pending, timer, ModeSwitchRequest,
    log 0x14e / 0x0c400000
- Not referenced yet. Next stage (one wired bar):
  - cover create 0x56ceda and mode badge 0x56cf46
  - init/deinit calls: reset 0x56d0a0 and cover at init; timer stop at deinit
  - display_menu_page -> publish_list
  - main_page_create -> badge
  - file_list_update 0xf52/0xf53 block
  - action_exit block
  - four new actions 0x56f584..0x56fafa
  - UI table 20 events (event names RAM table too)
- Tracker (track-hu): changed done 300, todo 163, noC 85; const 363/0/1; remap 38 done / 31 todo; added
  covered 109/213, uncovered 131 spans (40,280 B).
- Bar hu: build 2723/2723, 19 unresolved ok; ident 3 checked, same DIFF set; DFU_SAME, HCI 924, adv 1,
  display 2, faults 0; cmp ok; old sims 3/3.

### 08:57 CST bar hv: teleprompt scroll-mode / end-session wired
- a-53 teleprompt_ui.c: cover page 0x56ceda (teleprompt_ui_cover_create_56ceda) and title badge 0x56cf46 (teleprompt_ui_mode_badge_create_56cf46); init 0x56d64a calls mode reset + cover, lines 0x206/0x22b; deinit 0x56d7a2 stops the mode timer, line 0x23a; TP_UI_EVENTS 20 and fsm_handler 0x56d326 lines 0x1cf/0x1d4/0x1d6/0x1db/0x1e5/0x1f3/0x1fa.
- a-54 teleprompt_ui_actions.c: display_menu 0x56e37c publishes the list menu (0x56d074); main_create 0x56e50c ends badge + hide + publish_main (0x56d048); file_list_update 0x56e808 selects ctrl.mode when list[0xf52] && list[0xf53] < 3; exit 0x56f444 state1/reason2 goes through common_exit_fade_out_5a3b30; new actions end_session 0x56f584, mode_applied 0x56f6f8, mode_failed 0x56f8fc, mode_applied_menu 0x56f998 (stock 0x5a228a auto-scroll wrapper inlined). fsm ctrl +0x00 named `running`.
- S5 teleprompt_data.c: 922 [20] names (checked against RAM 0x20004558 init) and [4][20] table (26 cells checked against ROM 0x6c3adc).
- app/a-61 teleprompt.c: TP_REQ_ELAPSED 16 for 922 (stock 0x5a1808 cmp #16; 18 is now MODE_APPLIED). Note for Kalani: 7.14/8.4 keep 0x12 here although the 7.14 UI enum says 16; left untouched to keep older builds identical.
- Built objects checked per function against stock call order. Bar hv: build 2723/2723, 19 unresolved ok; ident 3 checked, DIFF set identical to base246; sim DFU_SAME / HCI 924 / adv 1 display 2 faults 0, bin cmp same; old sims 3/3.
- Untestable: teleprompt scroll-mode menu, end session, mode applied/failed (needs phone teleprompt session and menu input; the sim never enters teleprompt).
- Tracker track-hv: changed 307 done / 158 todo / 83 noC; const 363/0/1; remap 38 done / 31 todo; added 111/213 covered, 129 spans uncovered (38,864 B).

### 09:06 CST bar hw: _bleMasterScanReport; four larger rows found already ported
- a-16 app_ble_central_scan.c _bleMasterScanReport (2.2.9.22 0x4ae644): advertised name length clamped to 31 and NUL-terminated (0x4ae68e/0x4ae6c6); paired / RPA-detected / RPA-failed notes skipped while ble_storm_note_suppressed_4ad1c0() (0x4ae874/0x4ae966/0x4aea34); lines 1282..1358 (+883). Built function checked (3 storm calls, clamp to 31).
- reviewed.tsv (checked against stock, no code change needed): _bleCommProcMsg 0x4C8530 (all 21 922 log lines and the new calls already in display_ble_comm_proc_msg.c), dmConnSmExecute 0x54ED3C and attsCsfActClientState 0x542BE8 (only change is the level-1 compact record, already supplied by the 922-gated G2_TRACE_COMPACT_L1; line numbers unchanged), News_Widget_ext_init (tracker row 0x5079BA is mid-body; real start 0x507994, already ported and cited).
- Bar hw: build 2723/2723, 19 unresolved ok; ident 3 checked, DIFF set identical to base246; sim DFU_SAME / HCI 924 / adv 1 display 2 faults 0, bin cmp same; old sims 3/3.
- Untestable: scan-report name clamp and storm-suppressed notes (the sim has no ring advertiser).
- Tracker track-hw: changed 310 done / 155 todo / 83 noC; const 363/0/1; remap 40 done / 29 todo; added 111/213 covered, 129 spans uncovered (38,864 B).

### 09:11 CST bar hx: even_ai_ui_reflash
- a-30 ui_even_ai_page.c even_ai_ui_reflash (2.2.9.22 0x4f9e24): ASK now takes the state lock and reads the pending text first; NULL/empty text unlocks and logs "Even AI ASK: ignore empty text" (level 2, line 0x872, 0x08000000) and returns; streaming path unlocks before its log; direct path uses the text read up front. Lines 0x808/0x87c/0x889/0x8a5. Built function checked against stock call order.
- Bar hx: build 2723/2723, 19 unresolved ok; ident 3 checked, DIFF set identical to base246; sim DFU_SAME / HCI 924 / adv 1 display 2 faults 0, bin cmp same; old sims 3/3.
- Untestable: Even AI empty-ASK drop (needs phone Even AI session).
- Tracker track-hx: changed 311 done / 154 todo / 83 noC; const 363/0/1; remap 40 done / 29 todo; added 111/213 covered, 129 spans uncovered (38,864 B).

### 09:14 CST tracker-only: evenhub_ui_event_handler reviewed
- reviewed.tsv: evenhub_ui_event_handler (tracker row 0x4F4648 is mid-body; real start 0x4f4608). ndiff shows only the 370..456 line shifts and three new calls, all already in evenhub_main.c under 922 guards. No source change.
- The 08:44 list is finished: _bleCommProcMsg, dmConnSmExecute, attsCsfActClientState, News_Widget_ext_init and evenhub_ui_event_handler were already ported (reviewed rows); _bleMasterScanReport (hw) and even_ai_ui_reflash (hx) were ported.
- Tracker track-hy: changed 312 done / 153 todo / 83 noC; const 363/0/1; remap 40 done / 29 todo; added 111/213 covered, 129 spans uncovered (38,864 B). Next by size: Dashboard_ui_event_handler, _Scanf, common_image_create, smpLogByteArray, PrintSmpDbRecord, OTA_ReceivePacket, process_gesture_data, APP_MasterTryReconnectRingByScene.
- 2.2.9.22 is still not tag-ready.

### 09:19 CST bar hz: TP_REQ_ELAPSED old-version correction (real bug in 7.14/8.4 builds)
- Stock teleprompt_request_display compares the event with UPDATE_ELAPSED_TIME: 2.2.6.10 0x589b90 cmp #18; 2.2.7.14 0x58f3fc cmp #16; 2.2.8.4 0x58f434 cmp #16; 2.2.9.22 0x5a1808 cmp #16. The UI side posts 16 in 7.14 (0x55a32a movs r0,#16 → bl 0x58f3d4) and 8.4 (0x55a34e → bl 0x58f40c).
- Our 7.14 and 8.4 builds compared with 18 (enum gated only at 922 after bar hv), so the elapsed-time request took the generic level-3 log (line 0x8a, mask 0x0cc00000) instead of the level-4 line 0x88 (mask 0x10c00000). The display refresh was sent either way, so only logging was wrong. Fix: app/a-61 teleprompt.c `TP_REQ_ELAPSED = G2_FW_SINCE(2, 2, 7, 14, 0x10u, 0x12u)` with the stock addresses cited.
- Intended old-version binary change: oldlink-hz 7.14 and 8.4 .bin differ from hx (cmp r5,#16 now); 2.2.6.10 is unchanged (#18). Tags not moved.
- Bar hz: build 2723/2723, 19 unresolved ok; ident 3 checked, DIFF set identical to base246; sim DFU_SAME / HCI 924 / adv 1 display 2 faults 0, bin cmp same; old sims 3/3.

### 09:23 CST bar ia: Dashboard_ui_event_handler; common_image_create reviewed
- a-16 dashboard_handlers.c Dashboard_ui_event_handler (2.2.9.22 0x4abd48): in INIT, setting_notify_device_status_to_app now runs after the root registration (stock 0x4abdce), not right after config+0x34 = 1. The rest (stale highlight clear 1171/1173, reflash re-darken, exit tile sync, line shifts) was already ported; the role branch call list was checked against stock 0x4abddc..0x4abf84.
- reviewed.tsv: common_image_create (Strong row 0x4EDEFC is mid-body; real start 0x4edcea). Only the 0x48 -> 0x58 handle size changed, already handled by the gated struct.
- _Scanf (0x4E1F88, Inferred, score 0.658): the 922 body is a different, smaller IAR formatter (different helper set, 1230 vs 2574 bytes), not an edit of the 8.4 one. It needs its own reconstruction, so it is deferred behind the other rows.
- Bar ia: build 2723/2723, 19 unresolved ok; ident 3 checked, DIFF set identical to base246; sim DFU_SAME / HCI 924 / adv 1 display 2 faults 0, bin cmp same; old sims 3/3, and the old .bin files are byte-identical to hz.

### 2026-12-05 09:30 CST: bar ib (smpLogByteArray, PrintSmpDbRecord)

- smpLogByteArray (922 0x585270): level-1 arm of smp_trace_info0 now also emits the rate-limited compact record (stock 0x5852b8 / 0x5854b0 / 0x58559c), via the 922-gated G2_TRACE_COMPACT_L1. Verified in the built ELF (compress_log_rate_allow_43d760 then tail b.w compressed_log_output, mask 0x04000000). Untestable in the sim (needs SMP pairing logs at level 1).
- PrintSmpDbRecord (922 0x47f784, tracker row 0x47FBDA is mid-body): every log line +26; 29 lines gated. Untestable (bond DB dump).
- Bar ib: ident 3 checked, DIFF set identical to base246; sim DFU_SAME / HCI 924 / adv 1 display 2 faults 0; bin same; old sims 3/3; oldlink 6.10/7.14/8.4 bins identical to ia.

### 2026-12-05 09:34 CST: bar ic (OTA_ReceivePacket)

- OTA_ReceivePacket (922 0x49bc40, tracker row 0x49BD66 is mid-body): on a 0xC1 data frame with frame number 1, stock now saves the sync id (RAM 0x200773b7); _otaRxNextPacketTimeout (922 0x49bbd8) copies it into the error sync id, so the rest of a timed-out transfer is dropped. Plus the log line moves (timeout 0x3c -> 0x40; receive +8/+11). Ported in ota_transport.c under 922 guards; checked in the built ELF. Untestable (OTA data-frame timeout).
- Bar ic: ident 3 checked, same DIFF set; sim DFU_SAME / HCI 924 / adv 1 display 2 faults 0; bin same; old sims 3/3; oldlink bins identical to ib.

### 2026-12-05 09:40 CST: bar id (_bleConnParaConnectEvt, APP_MasterTryReconnectRingByScene citation)

- process_gesture_data (922 0x5172b0): already fully ported in service_gesture_processor.c; reviewed address-fix row only (tracker row 0x5173DA is mid-body), commit e9c588cf1.
- APP_MasterTryReconnectRingByScene (922 0x4b3cfc): already ported (lines 3787..3858, connect-pending flag 0x4b3f9e); added the citation comment only.
- _bleConnParaConnectEvt (remap row, 922 0x47b5c8): lines 537..553; the link-fast flag (RAM 0x20077321) is now also set on connection open (interval < 25 and latency == fast profile latency, 0x47b822); the old connection-flag store becomes _firstConnectPhaseSet(1, "conn-open") (0x47b856). Checked in the built ELF. Untestable (peripheral connection open with real params).
- Translate_ui_event_handler (remap row): the exit path adds calls 0x463388(5) / 0x607c2c belonging to the translate FSM/UI rewrite; deferred with that rewrite as translate.c already notes.
- Bar id: ident 3 checked, same DIFF set; sim DFU_SAME / HCI 924 / adv 1 display 2 faults 0; bin same; old sims 3/3; oldlink bins identical to ic.

### 2026-12-05 09:52 CST: bar if (dmAdv* compact records) and remap reviews

- dmAdvHciHandler (922 0x4ce30c): our C had no DM_TRACE_INFO1 at all ("HCI_LE_ADV_ENABLE_CMD_CMPL_CBACK_EVT: state: %d", line 327 in 6.10 0x4ba4b0, 7.14 0x4be688, 8.4 0x4be6ac and 922). Added the full trace plus the 922 level-1 compact record (0x4ce35e) for 2.2.9.22 only. A first try (bar ie) added it to every version: old sims 3/3 but three new old-version DIFFs, so it was narrowed to 922 (bar if: same DIFF set, old bins identical). **Candidate old-version correction for Kalani:** the stock trace also exists in 6.10/7.14/8.4 (log only).
- dmAdvStartDirected / dmAdvStopDirected: level-1 compact record added (G2_TRACE_COMPACT_L1). dmAdvConnected / dmAdvConnectFailed / AppDiscComplete / appDiscStart / appDiscRestartDiscovery / appDiscCfgStart were already ported; dmAdvReset unchanged. Reviewed rows added.
- Untestable: all of these are trace-only (DM advertising state traces, discovery invalid-connId warnings).
- Bar if: ident 3 checked, same DIFF set; sim DFU_SAME / HCI 924 / adv 1 display 2 faults 0; bin same; old sims 3/3; oldlink bins identical to id.

### 2026-12-05 09:56 CST: bar ig (attsIndConnCback) and remap reviews

- attsIndConnCback (922 0x54d73c): stock rejects connId 0 inside the DM_CONN_CLOSE_IND bearer loop (ATT_TRACE_WARN1 "Invalid pCcb->connId in AttsIndClear: %d", line 277, then return) and in 922 also writes the level-1 compact record. Our variant file is the pinned upstream body without that check; added for 2.2.9.22 only. **Candidate old-version correction for Kalani:** stock 8.4 0x539058 has the same check (without the compact record); our old builds index ccb[-1] if connId were 0. Untestable (close event with connId 0).
- Already ported, reviewed rows only: _bleCommHandler, _bleExactleStackInit, RPC_SystemBleStatusSync, bleCommHandlerInit; AppDiscInit unchanged.
- Bar ig: ident 3 checked, same DIFF set; sim DFU_SAME / HCI 924 / adv 1 display 2 faults 0; bin same; old sims 3/3; oldlink bins identical to if.

### 2026-12-05 10:01 CST: bar ih (msgrx log lines) and reviews

- Thread_BleMsgrxQueueClear (922 0x4857ce): three log lines +15; msgrx _thread_exit (922 0x485778): line 0x119. Checked in the built ELF.
- Reviewed only: APP_BleConnectTimeoutCheckEvt (already ported), _Stodx (unchanged).
- Bar ih: ident 3 checked, same DIFF set; sim DFU_SAME / HCI 924 / adv 1 display 2 faults 0; bin same; old sims 3/3; oldlink bins identical to ig.

### 2026-12-07 16:25 CST: bar ii (file_open mounted check, file_runtime_initialize lines)

- file_open (922 0x457bf4): stock now returns 0 when the file system is not ready (RAM flag != 1, 0x457bfa). Added for 2.2.9.22 only at the top of audio_file_open (display_file_api.c); checked in the built ELF (cmp #1 / movne r0,#0 / bxne lr). Untestable (file open while unmounted).
- file_runtime_initialize (922 0x45844c): redirect_init log lines 0x47a -> 0x482 and 0x47e -> 0x486 via G2_FW_SINCE (file_redirect_init_474d9c.c).
- Bar ii: ident 3 checked, same DIFF set as base246; sim DFU_SAME / HCI 924 / adv 1 display 2 faults 0; bin same; old sims 3/3; oldlink 6.10/7.14/8.4 bins identical to ih.

### 2026-12-07 21:18 CST: bar ij (navigation travel-mode page) and reviews

- navigation_ui_create_mode_list_page (922 0x560bd0, read in full to 0x560f78): new white title label (i18n ID_NAVIGATE_HOW_U_GET_THERE, primary font, lv_obj_set_pos 16,16); option box moves from (40,20) to (16,56) and its top/bottom padding 16 -> 0; each option row has padding 12 (was 20), y = 40*i, no border on create, a 24x24 travel-mode icon (0x79d064 walk, 0x792d50 cycling) aligned left-mid and the grey label aligned left-mid +32 (was centred); the horizontal centring pass is gone. Lines 0x6a6/0x6ce/0x6f3/0x70a -> 0x6fa/0x729/0x749/0x756. Icons generated from the stock image by v22922/navicon922.py into navigation_image_assets_data.c (922 only). Every call checked against stock in the built ELF (outlined helpers resolved by address).
- navigation_update_mode_item_styles (922 0x56692c): label is now child 1, icon child 0; icon image_opa 90 when unselected and 255 when selected. Ported in the same bar since the child order changed.
- Reviewed only: APP_MasterConnectEvent (already ported), prvCommand_AT_LOGTYPE (unchanged; real body 0x598dfc, the tracker row is the registrar pool).
- Untestable in the sim: the navigation travel-mode page (needs a navigation session from the phone).
- Bar ij: ident 3 checked, same DIFF set as base246; sim DFU_SAME / HCI 924 / adv 1 display 2 faults 0; bin same; old sims 3/3; oldlink 6.10/7.14/8.4 bins identical to ii.

### 2026-12-07 21:27 CST: bar ik (bond-DB NVM verify/persist/delete lines) and reviews

- _verifyRecordAtSlot (922 0x48101c, tracker FUN_0047ab68): log lines 563/578/589/597/605 -> 907/922/933/941/949. _persistRecordAtSlot (922 0x4813b8, added span): 632/641 -> 976/985. _invalidateNvmSlots (922 0x4814c0): unchanged, cited. AppDbDeleteRecord (922 0x482098, added span): 990 -> 1339. All in display_ble_privacy_nvm_write.c; checked in the built ELF. Untestable (NVM verify failures).
- Reviewed only: APP_BleRingProcMsg (already ported), prvCommand_AT_LOGTYPE address-fix row 0x598CCE.
- Bar ik: ident 3 checked, same DIFF set as base246; sim DFU_SAME / HCI 924 / adv 1 display 2 faults 0; bin same; old sims 3/3; oldlink bins identical to ij.

### 2026-12-07 21:32 CST: bar il (ANCC parser lines, tp cfg ring push) and reviews

- _anccParseAppAttributes (922 0x4d474c, tracker _anccAttrHandler) and _anccAttrHandler (922 0x4d4ac0, tracker FUN_004c3844): every log line +4 (11 lines), G2_FW_SINCE in display_ble_ancc_attr_parser.c.
- prvCommand_tp (922 0x59a21c): after "Gesture cfg updated and verified" stock now pushes the new long-press threshold to the ring when this side owns it (UX_GetSelfRingStatus 0x47eeb2, ring_mode_update 0x477f5e = ring task msg 0x1000) and prints queued / queue failed / ring not connected. Ported for 922 in prvCommand_touch.c (+ g2_fw_version.h include); checked in the built ELF. Untestable (CLI tp cfg write with a ring).
- Reviewed only: DEV_BoxDetectMsgProcess (already ported).
- Deferred with the conversate rewrite: conversate_ui_action_display_main_page (922 0x5c943c) only adds a tail call into the new 922 block 0x5c71b0 (0x5c74f8 -> 0x5c7478(1)); port together with that added span.
- Bar il: ident 3 checked, same DIFF set as base246; sim DFU_SAME / HCI 924 / adv 1 display 2 faults 0; bin same; old sims 3/3; oldlink bins identical to ik.

### 2026-12-07 21:37 CST: bar im (pairing-failure lines, IMU calib logs) and reviews

- AppDbHandlePairingFailure (922 0x48457c): 8 log lines +412 (2587.. -> 2999..), display_ble_pair_failure.c.
- HUB_IMUCalibParaInit (922 0x4b7d72, read in full): the single nine-float calibMatrix line (315) becomes "nvdb ret = %u" (306, the NVDB read result is now kept) plus acc / gyr / matrix[0..2] lines (307..311, level 3, compact 0x0cc00000). 922-only body in sensor_hub_calib.c; checked in the built ELF. Untestable in the sim beyond boot logging.
- Reviewed only: AttsCsfSetClientChangeAwareState (its new compact record at 0x543336 is in an unreachable branch; the live one was already ported), AttsCsfWriteFeatures (already ported).
- Bar im: ident 3 checked, same DIFF set as base246; sim DFU_SAME / HCI 924 / adv 1 display 2 faults 0; bin same; old sims 3/3; oldlink bins identical to il.

## Bar in (Dec 7 2026, 21:42 CST): RING_CmdPackageParse 0x4785a2
- display_ring_send_packet.c: 922 case 0x89 GLASSES_STATUS ack log line 646, line moves 631/662/666/675/702 (G2_FW_SINCE). Untestable in sim (needs ring traffic).
- Reviewed (already ported): _thread_notify_event_handler 0x4daade, attsCcbByConnId 0x54ac28, smpDbGetRecord 0x559bb0, attcCcbByConnId 0x547db8.
- Bar: 3 checked, SAMEDIFF vs base246, DFU_SAME, HCI 924, faults 0, BINSAME, old sims 3/3, old bins identical vs im.

## Bar io (Dec 7 2026, 21:52 CST): AppDb clear/resolve, evenhub loading page
- display_ble_pair_remove.c AppDbClearRecordByMacAddr 0x48341c (922 body): delete via address copy, other-addrType refusal (WARN 2660, ret 0), no match = idempotent success (2670, ret 1), lines 2605/2614/2638/2640. 922 AppDbFindByAddr also needs valid byte +0x30 (gated; the same check is in 8.4 0x47c6b4, candidate old-version correction, NOT applied).
- app_db_resolve_and_connect.c 0x482750: lines +381.
- evenhub_loading_page.c 0x4a05d6: lines +2, foreground 0x111 not dimmed.
- Reviewed (already ported): conversate_ui_fsm_handler, attsCsfSetHashUpdateStatus, attcMsgCback, conversate_ui_action_display_main_page, conversate_action_prep_note_list_update, added span 0x5c71b0 (conversate menu, all callers wired).
- Bar: 3 checked, SAMEDIFF vs base246, DFU_SAME, HCI 924, faults 0, BINSAME, old sims 3/3, old bins identical vs in. Untestable in sim: bond clear paths, evenhub dimming.

## Bar ip (Dec 7 2026, 22:03 CST): brightness app 0x111 (added span 0x5c0cea)
- setting_manual_brightness_46c1c8.c (922 block): brightness_page.c port, stock 0x5c0cb8..0x5c12cd: 41x121 panel, 24x119 bordered bar, 24x24 L8 sun icon (ROM 0x79d0b8 / pixels 0x6d4710), 20 grey segments, white indicator; steps 0..9 over levels 10..100 (ROM 0x7b431c). Up/down (0x44/0x45) on non-slave sends DISPLAY_REFLASH {1, step}; REFLASH applies via settings_set_brightness_level(level, notify=1) (the 0x5c0db4 caller); 0x48 stops on master; enter-anim syncs the step; exit saves settings; display event 0x35 area cb.
- ui_registry_table.c: 922 row 02 {0x111, init, ui handler, ctx} (44 rows, end +704); registry_context_data.c: ctx 0x200004b4 from the 922 init image. Launcher (menu 0x468c80) and the 0x111 no-dim checks were already ported, so the app is now reachable.
- Reviewed: settings_set_brightness_level (address fix), setting_handle_brightness_setting.
- Bar: 3 checked, SAMEDIFF vs base246, DFU_SAME, HCI 924, faults 0, BINSAME, old sims 3/3, old bins identical vs io. Untestable in sim: the page itself (needs menu input).

## Bar iq (Dec 7 2026, 22:10 CST): attcConnCback 0x54789a
- display_ble_attc_conn_53135a_20261017.c (922 gated): the slot loop returns for connId 0 after the inlined attcReqClear WARN "Invalid pCcb->connId in attcReqClear: %d" (line 610, level-1 arm adds the compact record). 8.4 0x536972 has the same check minus the compact record: candidate old-version correction, NOT applied.
- Reviewed (already ported): APP_MasterSysStartTryConnectRing, conversate_action_app_open.
- Bar: 3 checked, SAMEDIFF vs base246, DFU_SAME, HCI 924, faults 0, BINSAME, old sims 3/3, old bins identical vs ip. Untestable: connId-0 path.

### 2026-12-07 22:20 CST: bar ir (DRV_IMUSendUIEvent) and reviews

- Reviewed (already ported): AttsCccClearTable 0x542438, l2cMasterRxSignalingPkt 0x54d2b8, l2cSlaveRxSignalingPkt 0x54cf24, HciDrvHandler 0x4c68be (3-arg error_check, 33-try write limit, last-failure report, 200 ms recovery wait), ble_diag span 0x4cd154 (buf_class/flush/init).
- imu_icm45608.c semantic_emit_imu_event = 922 DRV_IMUSendUIEvent 0x4b5be4: a dropped event (input check refuses) now logs line 1105 "[IMU] event %d dropped by input event check" + compact 0x08400000. 922 only.
- Next in span 0x4b5be4: DRV_IMUCheckHeadUpEvent 0x4b5cb8 is a full rewrite (10 s diagnostic window: acc_gate_frames, no_reset_crossings, max_pitch, last acc_z, frame/quat counts; "head-up blocked" logs 0x49d/0x49e/0x49f, "no valid quat" 0x4a2; lines 0x480/0x485), plus IMU_SetHudStatus 0x4b7678 (span 0x4b7666: sets the window reset flag on change, logs "HUD detect %s" line 0x741). Port both together.
- Bar ir: ident 3 checked, same DIFF set; sim DFU_SAME / HCI 924 / faults 0; bin same; old sims 3/3; oldlink bins identical to iq. Untestable: dropped IMU event path.
- Old-version difference list added below (single section, 4 items).

### 2026-12-07 22:26 CST: bar is (head-up diagnostic window)

- imu_icm45608_fp.c DRV_IMUCheckHeadUpEvent (922 0x4b5cb8, separate 922 body; old body unchanged under #else): head-up/down lines 1152/1157; 10 s window counts acc_gate_frames (above threshold, head down, acc_z gate closed) and no_reset_crossings (above threshold with no head-down reset), max pitch, last acc_z, frame and quat counts; on expiry logs "head-up blocked" 1181/1182/1183 (compact 0x08800000/0x08c00000/0x08800000) when either count is set, and "no valid quat ... starved" 1186 (0x08400000) when no frame had a quat.
- imu_icm45608.c semantic_set_state_20074674 = 922 IMU_SetHudStatus 0x4b7678: sets the window reset flag (imu_data.c g2_imu_headup_window_reset, 922 RAM 0x20004d90, init 1) when the state changes, logs "HUD detect %s" line 1857 level 3 (compact 0x0c400000).
- Bar is: ident 3 checked, same DIFF set; sim DFU_SAME / HCI 924 / faults 0; bin same; old sims 3/3; oldlink bins identical to ir. Untestable in sim: head-up detection (needs IMU quat samples).

### 2026-12-07 22:30 CST: bar it (navigation method-switch error page)

- Found via span 0x55f20e: functions.tsv maps 8.4 break_exit to 922 0x55f704, but 0x55f704 is a new function, navigation_ui_create_method_switch_exit_page (line 1356, ID_NAVIGATE_SWITCH_FAILED). The real break_exit is 0x55f640 (line 1344). Our 922 build had break_exit logging 0x54c and both 922 "jump to error page" sites (nav_handle_menu_timeout 0x562150, switch transport method response 0x5626dc) calling break_exit, so they showed "connection time out" instead of "switch failed".
- Fixed for 922 only: break_exit line 0x540; new navigation_ui_create_method_switch_exit_page_55f704 in navigation_ui_pages.c (same layout as break_exit, checked instruction by instruction); the two sites now call it. Address-fix reviewed row 0x55F640.
- Reviewed spans: 0x55f20e (map page tail + break_exit), 0x4cc65a (12 ble_diag functions, all match).
- Bar it: ident 3 checked, same DIFF set; sim DFU_SAME / HCI 924 / faults 0; bin same; old sims 3/3; oldlink bins identical to is. Untestable in sim: navigation error pages.

### 2026-12-07 22:33 CST: tracker-only reviews

- HealthWidget_MainPage_init: real 922 start 0x50eaf8 (functions.tsv 0x50EBCE is mid-body). 0x50eaf8..0x50f57c vs 8.4 0x500234..0x500c8a has no instruction or callee change, only two code-relative literals moved by the 0xe8c4 shift. Address-fix row plus span 0x50f110 row; 0x50ea94 is Health_Page_Reflash's literal pool.
- Span 0x549f18 (remap gap): AppDiscFindService / AppDiscConfigure already ported (lines 1106/1149).
- Reviewed changed-todo: atBrightnessHandler 0x5ba6e0, hciCmdTimeout 0x540e4e, hci_drv_error_recover 0x4c6c94 (all already ported); elog_async_thread_init 0x44b478 and master_conn_id_is_set 0x4b219c (unchanged). thread_manager_sysstart_sync: the functions.tsv 922 address 0x4DF89C is mid-function (resolved in bar iv: 0x4df860).
- (Corrected 22:45: the 0x51f58a translate page was already ported and wired earlier; see the bar iu entry.)

### 2026-12-07 22:45 CST: bar iu (onboarding translate page check, news wrapper line)

- Onboarding translate page (span 0x51f58a): already ported and wired in ui_onboarding_main_menu.c (init/deinit/show/hide/replay/visible/root, animation done cb 0x51f58a). Every stock call site (init 0x4bccbe, deinit 0x4bcd80, show 0x4b9b50, replay 0x4bb34a, 7 hides, 3 visible, 3 root) has a matching C call. The animation tick 0x51e9ee is ported too. The Onboarding_common_data_handler hookup (real 922 start 0x46d634; functions.tsv 0x46D7F4 is mid-body) forwards a queued touch request as cmd 0x15 and is already in onboarding.c. Reviewed rows: 0x51f58a, 0x51e9ee, 0x46d634 (address fix).
- onboarding_news_ext_input_event_warpper: the real 922 start is 0x51ff32 (functions.tsv 0x520050 is mid-body). The body is the same as 8.4 0x50f2f4 apart from the 922 reflash 0x51fc14 (already going through NEWS_INIT_REFLASH). The not-init log line was still 0x18c for 922; it is now gated as 412. Address-fix row 0x51ff32.
- Span 0x46422c: tail of Menu_common_data_handler 0x463e04 (ported M3c); reviewed row.
- Bar iu: ident 3 checked, same DIFF set; sim DFU_SAME / HCI 924 / faults 0; bin same; old sims 3/3; oldlink bins identical to it.

### 2026-12-07 22:49 CST: bar iv (thread_manager_sysstart_sync)

- thread_manager_sysstart_sync: the real 922 start is 0x4df860 (functions.tsv 0x4DF89C is mid-function; the Strong row is not edited). Same code as 8.4 0x4ce2de, but our C still logged line 433 for 922. Now gated as 444 in display_ring_task_sync.c (sync_end 458 was already gated). Address-fix reviewed row 0x4df860.
- Reviewed spans (already ported): 0x47f89c (PrintSmpDbRecord 0x47f784..0x4801ee) and 0x45f884 (tail of _SyncScheduleManagerThreadHandler 0x45eb44, every line matches SSM_L -9).
- Bar iv: ident 3 checked, same DIFF set; sim DFU_SAME / HCI 924 / faults 0; bin same; old sims 3/3; oldlink bins identical to iu.

### 2026-12-07 22:55 CST: tracker-only reviews, NOR multi-chip scoped

- Tracker track-iv: changed-todo 102 (was 104), changed-noC 80 (was 84), uncovered added spans 106 / 18778 B (was 116 / 25280). The tsv-address rows 0x46d7f4 / 0x520050 clear the two onboarding changed-noC entries.
- Reviewed spans (already ported and wired): 0x5c84e0 (conversate lang/interface switch and end-session encoders), 0x5ccb14 (conversate lang/interface switch responses, instruction by instruction), 0x4ab142 (dashboard_async_update_data tail, lines +33).
- (Landed in bar iw, see below.) Scoped: 922 multi-chip NOR support. ROM table 0x7876c8 has 16-byte entries {id, name, quad_enable, is_4byte}: {0, "MX25U25643G", 0x476398, 0x475ca6} and {1, "GD25LE256H", gd_quad_enable 0x476698 (span, 768 B), 0x475d7c (span, 240 B)}. DRV_Mx25u25643g_init 922 0x475644 (changed-todo) classifies the RDID with 0x474cae (already ported), stores the entry pointer in RAM 0x2000091c, logs "Nor flash chip: %s" (line 724) or "Unknown nor flash ID 0x%06X, fallback to %s semantics" (726), calls enter_4byte, then entry->quad_enable via blx. mx25u25643g_enter_4byte_mode 0x475e6c calls entry->is_4byte (+12) instead of 0x475ca6. The other MX functions only change log lines. Note: our 922 mspi_timing_check already accepts type 1 (GD) through 0x474cae, but init still runs the MX quad/4-byte paths for it. The sim emulates the MX part, so the GD path is untestable in the sim.

### 2026-12-07 23:04 CST: bar iw (second flash chip support, GD25LE256H, one wired feature)

- 922 only. 6.10, 7.14 and 8.4 stock have no table or GD strings (no "GD25LE256H" or "fallback to %s semantics" in any old image), so nothing goes on the old-version list.
- drv_mx25u25643g.c (all 922-gated):
  - ROM table g2_norflash_chip_table_7876c8 {type, name, quad_enable, is_4byte}: {0, MX25U25643G, MX quad, MX is_4byte}, {1, GD25LE256H, gd_quad_enable_476698, gd_is_4byte_mode_475d7c}.
  - Pointer g2_norflash_chip_2000091c in initialised data, starting at the MX entry (922 raminit word 0x2000091c = 0x7876c8).
  - DRV_Mx25u25643g_init 0x475644: lines 704/714/718 (they were still 0x284/0x28e/0x292 in 922). After the ID log it classifies with 0x474cae. Type != 2 selects the entry and logs "Nor flash chip: %s" (L3, line 724, 0x0c400000). Type 2 keeps the current entry and logs "Unknown nor flash ID 0x%06X, fallback to %s semantics" (L1, line 726, 0x04800000). Then enter_4byte, entry->quad_enable(1), mutex init.
  - mx25u25643g_enter_4byte_mode 0x475e6c: lines +93 (0x425/0x42c/0x433/0x43b/0x441; they were still the 8.4 lines in 922), verify through entry->is_4byte.
  - gd_is_4byte_mode 0x475d7c: RDSR2 0x35 bit 3, lines 1038/1045.
  - gd_quad_enable 0x476698: SR1 0x05 and SR2 0x35, QE = SR2 bit 1, BP mask 0x7c, SR1 &= 0x83, WRSR 0x01 with 2 bytes, verify SR2; lines 1479/1484/1493/1500/1515/1525/1531.
  - Also fixed: 922 renames the MX log function names to "mx_is_4byte_mode" / "mx_quad_enable"; ours still used the 8.4 names.
- Checked instruction by instruction against stock: opcodes, masks, byte counts, lines, levels, compact tokens and strings. The compiled table holds the right four function pointers and the pointer's initial value is &table[0].
- Callers checked across the whole 922 image: only init and enter_4byte read 0x2000091c; the four chip functions are reached only through the table.
- Bar iw: ident 3 checked, same DIFF set; sim DFU_SAME / HCI 924 / faults 0; bin same; old sims 3/3; oldlink bins identical to iv. The MX path is what the sim boots. The citation-comment rebuild was checked: 922 bin identical, and an oldsim relink (iw2) gives identical 6.10/7.14/8.4 bins.
- UNTESTABLE in the sim: the GD25LE256H path (gd_quad_enable, gd_is_4byte_mode, the chip-select log) and the unknown-ID fallback. The sim emulates only the MX part.
- track4.py (gitignored, build/vdiff/2.2.9.22): a remap-gap span now counts as covered when a reviewed.tsv row address lies inside the gap (before, reviewed rows only credited new-body spans). Covered 134 -> 137.
- Tracker track-iw: changed-todo 101, changed-noC 79, uncovered added spans 103 / 16782 B (was 106 / 18778).

### 2026-12-07 23:10 CST: bar ix (dmAdvActConfig traces, span 0x4cd7c4)

- Span 0x4cd7c4 is dmAdvActConfig (functions.tsv lists it as removed; 8.4 0x4bdcbc, 7.14 0x4bdc98, 6.10 0x4b9ac0). Our C (audio_ble_dm_adv_config_4b9ac0) has the right logic but none of the stock traces, in any version.
- 922 only: DM_TRACE_INFO1 "dmAdvActConfig: state: %d" (line 111, arg control[0x1d]) at entry and DM_TRACE_WARN0 "DmAdvConfig during directed advertising!" (line 119) when state is 0 and the adv type is 1 or 4. Same level cascade as the dmAdvHciHandler trace (ERR/WARN/INFO compares, else level 4, else WSF trace unless DM vs HCI). The level-1 arm writes the 922 rate-limited compact record (0x04400000 / 0x04000000). Compiled lines, masks and callees checked against 0x4cd7c4..0x4cda6f.
- Old-version list item 5 added (nothing applied).
- Bar ix: ident 3 checked, same DIFF set; sim DFU_SAME / HCI 924 / faults 0; bin same; old sims 3/3; oldlink bins identical to iw. Untestable in the sim: the trace output.

### 2026-12-07 23:14 CST: bar iy (DRV_IMUSetSensorParameters, span 0x4b4f5e)

- DRV_IMUSetSensorParameters 922 0x4b4450..0x4b51c0 (changed-noC; span 0x4b4f5e is its tail) against 8.4 0x4a54f8: the callees are the same apart from the log function, the remaining diffs are register allocation and literal pools, and all 23 log lines move +1. imu_icm45608_fp.c: the 23 sites are nested G2_FW_SINCE(2,2,9,22, X+1, <7.14 form>). The C site list was checked in order against the stock list before editing, and the compiled 922 lines were checked afterwards.
- Bar iy: ident 3 checked, same DIFF set; sim DFU_SAME / HCI 924 / faults 0; bin same; old sims 3/3; oldlink bins identical to ix.
- Tracker track-iy: changed-todo 101, changed-noC 78, uncovered added spans 101 / 15456 B (was 106 / 18778 at 22:55). Next spans: 0x4cbd56 (ble_diag recovery logs; the C cites "922 0x4cbda8.." without "2.2.9.22", review pending), 0x5a3518 (teleprompt_line_view_rebalance), 0x4dc34c, 0x4a03a0, 0x43c7cc.

### 2026-12-07 23:25 CST: bar iz (DEV_BatInfoLogPoll; spans 0x4cbd56, 0x5a3518, 0x4a03a0, 0x4cce5e, 0x5a0058)

- New in 922: DEV_BatInfoLogPoll 0x4dc34c (span 0x4dc34c, 516 B) in app/a-22-device-manager/device_mgr.c, as device_mgr_bat_info_log_poll_4dc34c. It replaces the fixed 10-tick calculate_soc log of DEV_CheckBatInfo with an event-driven log, "calculate_soc: ..., chg=%d, disp=%d, iavg=%d" (line 572, mask 0x0dc00000). It logs on the first poll, a voltage step of 80 mV, a charge-current step of 25 mA, charging starting, every 300 polls, and every 60 polls while charging. Charging means a current of at least 25 mA (50 mA with the display awake, 0x444ff8), or an average of at least 10 mA over 300 polls with the display off, clamped to 500 mA. State is the 36-byte block at RAM 0x200758a0. Checked per instruction: every compare (signed/unsigned), the field offsets, the argument order and the read-after-update of iavg.
- DEV_CheckBatInfo 922 0x4dc218: as 8.4 0x4cae38, except the npmx line is 440 (now G2_FW_SINCE 922) and the tail calls the poll above. The old bat_info strings are now under !922 (-Wunused-const-variable). Old builds are byte-identical.
- Span 0x4cbd56 (ble_diag hci_cmd_timeout / hci_recover / spi_err / reset_begin): already ported. Rechecked per instruction (session kinds, counter offsets +0/+4/+6, emit args, rate limiter, masks 0x04c00000/0x05000000/0x05400000) and cited as "2.2.9.22" (comment only).
- Spans with reviewed rows only: 0x5a3518 teleprompt_line_view_set_total and 0x5a35ac rebalance (unchanged vs 7.14); 0x4a03a0, the tail of SVC_KvdbWriteMenuConfigureValue (922 body runs to 0x4a04ce); 0x4cce5e ble_diag_stall_count and 0x4cce9c ble_diag_stall_begin (unchanged); 0x5a0058, inside navigation_data_handler (lines 1095/1097/1120 already gated).
- Bar iz: ident 3 checked, same DIFF set; sim DFU_SAME / HCI 924 / faults 0; bin same; old sims 3/3; oldlink bins identical to iy.
- Untestable in the sim: the DEV_BatInfoLogPoll triggers (the sim boot does not exercise changing charger telemetry).

### 2026-12-07 23:31 CST: bar ja (comment-only cites; spans 0x43c7cc, 0x4da05c, 0x5a3bf0, 0x444e40, 0x549ab0)

- These were already ported and are now rechecked per instruction against the stock disassembly and cited "2.2.9.22" in comments:
  - compress_log_mutex_init 0x43c7cc: the two static recursive mutexes, the binary semaphore and the flush timer.
  - svc_compress_log_mark_rotate_after_ota 0x43c872: lines 140/147/161, 3 attempts, osDelay(50), lock timeout 500.
  - ring rx sampling 0x4da05c/0x4da06e: lines 254/259/264, the 60 s window and the 0x89 0x01 Ring Touch ack.
  - common_exit_prompt_show 0x5a3bf0: lines 100/104.
- Reviewed rows only:
  - 0x444e40: the inputEventDataHandler tail; 922 0x44495e runs to 0x444fee.
  - 0x549ab0: the unchanged register setter, plus AppDiscSetHdlList 0x549adc.
  - 0x4cc4a0, ble_diag_link_close: matches the C (922 call to connect_fail_state without detail). Its cite follows in the next bar.
- Bar ja: ident 3 checked, same DIFF set; sim DFU_SAME / HCI 924 / faults 0; bin same as iz (comments only); old sims 3/3; oldlink bins identical to iz.

### 2026-12-07 23:36 CST: bar jb (teleprompt action mutex lines; more span reviews)

- teleprompt.c: teleprompt_action_mutex_init_internal / lock / unlock, 922 0x5a161c / 0x5a16c6 / 0x5a1780 (span 0x5a161c). Same code; log lines +2 (81/84/99/106/120), nested G2_FW_SINCE. Checked the compiled 922 lines.
- ble_diag_link_close: cited 2.2.9.22 0x4cc4a0 (comment).
- Reviewed rows:
  - 0x4cc00c: ble_diag_session_end, radio_boot and reset_report.
  - 0x5c6fd0: conversate_ui_action_end_session and end_session_empty.
  - 0x55e710: the navigation_ui_pages literal pool (data).
  - 0x44acc0: OTA_SetInterface, line 2410.
  - (row added after the bar) 0x549ab0.
- Found, NOT done: span 0x50f89c is the tail of health_ext_event_handler 922 0x50f700 (8.4 0x500e34). Its unknown-event line is 1076 (ours 0x42e), and the 922 tail calls 0x4fc570, 0x5134e4(obj, 5) and 0x4fbd0c, which our C does not. It needs a full per-instruction port, which is next.
- Bar jb: ident 3 checked, same DIFF set; sim DFU_SAME / HCI 924 / faults 0; bin same; old sims 3/3; oldlink bins identical to ja.

### 2026-12-07 23:41 CST: bar jc (health_ext_event_handler lines)

- health_ext_event_handler 922 0x50f700..0x50f920 (span 0x50f89c): same body as 8.4 0x500e34; log lines +6 (981/985/1076), as G2_FW_SINCE 922. Checked per instruction, including the inline close path, the page bound 2 and the fadeout path. Its callee dashboard_focus_frame_shrink_anim is listed separately below.
- Found, NOT done: dashboard_focus_frame_shrink_anim 922 0x4fc570 (span 0x4fc570, 284 B) changed vs 8.4 0x4eddc8. Before the 250 ms anim it now adds HIDDEN to two objects (922 RAM 0x20076f00 / 0x20076f04, when non-null) and sets the focus frame border_opa to 255 (0x441a50). 0x20076f00 is a 576x288 object created in dashboard_main_screen 0x4fc7ae, so dashboard_main_screen's 922 object set has to be mapped first; its 0x4fc68c cite may not cover that object. Next.
- Bar jc: ident 3 checked, same DIFF set; sim DFU_SAME / HCI 924 / faults 0; bin same; old sims 3/3; oldlink bins identical to jb.
- Tracker track-jc: changed-todo 99 (was 101), changed-noC 78, uncovered added spans 83 / 7702 B (was 101 / 15456 at track-iy); covered 157 of 213.

### 2026-12-07 23:49 CST: bar jd (dashboard main screen object map; focus-frame shrink)

- dashboard_main_screen (ui_Screen1_screen_init) 922 0x4fc68c..0x4fd0f8 vs 8.4 0x4edeb8: normalised diff (ndiff) shows only the log lines (+27 / +45) and the slave peer-tile adoption block, which are already ported. The 576x288 object made at 0x4fc7ae is NOT new: it is the content layer, the same code as 8.4 0x4edfda (8.4 RAM 0x20075800).
- 922 dashboard RAM map, checked against 8.4 by the same loads and stores:
  - 0x20076ef4 = input fifo (8.4 0x200757f4, C g2_dashboard_input_fifo).
  - 0x20076ef8 = focus frame / ext container (8.4 0x200757f8, C g2_dashboard_focus_frame = g2_dashboard_ext_container_20074b9c).
  - 0x20076efc = auto-close hold (8.4 0x200757fc).
  - 0x20076f00 = content layer, 576x288 (8.4 0x20075800, C g2_dashboard_content = g2_dashboard_obj_20074ba4).
  - 0x20076f04 = tileview (8.4 0x20075804, C g2_dashboard_tileview = g2_dashboard_tileview_20074ba8).
  - 0x20076f0c = ext index; 0x20076f1c = anim running.
  - The C aliases share addresses in the 922 ELF (nm checked).
- 922 users of the content and tileview pointers, 0x4fa000..0x4fd100, against 8.4: the only new ones are ext_expand_anim_ready_cb 0x4fb580 (adds HIDDEN to both; already ported) and the shrink anim 0x4fc570. Correction to the jc note: the shrink anim CLEARS HIDDEN (0x43e6cc = lv_obj_remove_flag), it does not add it.
- dashboard_focus_frame_shrink_anim 922 0x4fc570: ported as one stage. Before the anim it shows the content layer and the tileview again when non-null, then sets the focus frame border_opa to 255 (selector 0). This undoes the hide in ext_expand_anim_ready_cb, so the expand/shrink pair is now fully wired. It is gated to 922. Checked in the built ELF: remove_flag x2, border_opa(ff, 0), then the same anim. No other 922 border_opa calls changed in the dashboard (only 0x4fcad6 / 0x4fccd0 in init, both present in 8.4).
- Untestable in sim: the expand/shrink only runs on an ext-widget open/close, and the boot sim never opens one.
- Bar jd: ident 3 checked, same DIFF set as base246 (SAMEDIFF); sim DFU_SAME / HCI 924 / adv 1 / display 2 / faults 0; bin same; old sims 3/3; oldlink bins identical to jc.

### 2026-12-07 23:55 CST: bar je (DRV_IMUHUDParameterConfig; evenhub cites; span reviews)

- semantic_set_motion_threshold (8.4 0x4a6bb8, row "removed") = 922 DRV_IMUHUDParameterConfig 0x4b5aec (span 0x4b5aec, 232 B). HUB_ParameterConfig 0x4b81d2 calls it for type 1, as in 8.4.
  - Same threshold store (922 RAM 0x20000f70) and same sine (0x51de7c, stored at 0x20075000+0x38).
  - New: it first sets g2_imu_headup_window_reset = 1 (RAM 0x20004d90).
  - New: logs "[IMU] HUD param config: threshold=%d, acc_z_threshold=%.3f" (line 1079, level 3, compact 0x0c800000, args threshold and (double)sine).
  - New: when threshold-1 >= 90 (unsigned, so 0 or > 90), warns "HUD threshold %d out of normal range, check head_up_angle calibration" (line 1081, level 2, compact 0x08400000).
  - Returns 0. Gated 922 in hub_semantic_motion_threshold_4a4e8c.c. Checked in the built ELF.
  - Untestable in sim: only runs when the phone sends an IMU parameter config.
- evenhub: SendMenuStartup_cmd is 922 0x4eb5f2 (span), now cited in C. The Strong functions.tsv row 0x4eb6e4 is MenuItemClick (already noted in the Strong list). The SubItemSwitchReq 0x4eb7ce comment line now carries "2.2.9.22". Both bodies were ported in E2.
- Reviewed rows:
  - 0x48445e: tail of AppDbShowNvmStatus 0x4842c0..0x48457c. Lines only, already ported.
  - 0x46ed90: get_silent_mode_ui_showing, unchanged (ndiff empty).
  - 0x4c9640: getter + APP_BleHwErrorReset 0x4c9658, lines already gated. The functions.tsv Inferred row 0x4ce172 is dmAdvActTimeout.
  - 0x460150: mid _PeerData_TimeoutListener, already ported.
  - 0x4b5aec: address fix.
- Bar je: ident 3 checked, same DIFF set as base246 (SAMEDIFF); sim DFU_SAME / HCI 924 / adv 1 / display 2 / faults 0; bin same; old sims 3/3; oldlink bins identical to jd.

### 2026-12-08 11:28 CST: bar jh (teleprompt timer rules; small lines; cites; span reviews)

- Process note: bar jf (23:59 Dec 7) failed its old links, because I edited display_ble_smp_cancel_record.c while the bar was running ("source changed since compilation"). It is void. Bar jg (00:04) then ran the same tree and passed, but the run stopped before the commit. On resume (Dec 8) I reviewed each diff against stock and ran a fresh bar, jh, on the exact tree that is committed.
- teleprompt_timer_mgr_on_state_change 922 0x5a2694: the only change from 8.4 0x58ebae is the loop bound, 5 -> 7. The 922 rule table at ROM 0x79b480 is 00020101 01020101 02020201 02010102 02010202 04030102 04030202. That is the old five rules with two new STOP rules (state 2 -> 1, countdown and auto-scroll) inserted after the third. Gated 922 in teleprompt_translate_data.c (array size and entries) and teleprompt_timer_mgr.c (TP_TIMER_RULES). Checked in the ELF: the table bytes equal ROM 0x79b480, and the loop compares against 28. This was missed before because the remap row is marked "moved". Untestable in sim: no teleprompt session runs.
- teleprompt_heartbeat_check 922 0x5a1942: timeout line 181 (8.4 179), nested SINCE. activity_tick_update 0x5a192c is unchanged; both are cited.
- _micFailSlot 922 0x4c7926: evict line 160 (8.4 159), the only change (ndiff).
- navigation_container_B_fade_in_complete_cb 922 0x560050..0x5602d2: same body, all seven lines +84 (1522/1523/1524/1528/1534/1537/1541). The functions.tsv row 0x5600fa is mid-function.
- Cites only, already ported, no other changes (ndiff):
  - SmpScGetCancelMsgWithReattempt 0x584f58 and SmpDbPairingFailed 0x55a554: L1 compact arm only.
  - APP_BleHwErrorReset 0x4c9658.
- Reviewed rows (span heads or address fixes):
  - 0x47f45c: littlefs_block_erase, unchanged.
  - 0x560042: nav B fade-in head.
  - 0x545644: EM9305 pool.
  - 0x5a26e0: timer mgr pool.
  - 0x5a32c4: line_view_apply_highlight. Only the ai_page_id offset changed, and it is already gated.
  - 0x4c94f4: helpers + appBleStart, unchanged.
  - 0x4c7926, 0x5a192c, 0x58504a, 0x4465ee.
  - 0x504d52: news pool.
  - 0x443316: osMessageQueueGet address fix, identical.
  - 0x56057e: hide_container_B thunk address fix.
  - 0x48553c: thread_ble_msgrx address fix, identical.
- Bar jh: build 2723/2723, 19 unresolved ok; ident 3 checked, SAMEDIFF vs base246; sim DFU_SAME / HCI 924 / adv 1 / display 2 / faults 0; bin same; old sims 3/3; oldlink bins identical to je.

### 2026-12-08 11:40 CST: bar ji (sync-framework listener lines; span reviews)

- _PeerData_Listener 922 0x45ff24..0x4600d8 (functions.tsv size 242 is short; spans 0x460016 and 0x46006e are its middle, tail and pool), _UserDataCmd_Listener 922 0x4601b4..0x460388 (the row 0x46020c is mid-function) and _SlaveScheduleModuleDataCmd_Listener 922 0x460470..0x460634: same bodies as 8.4 0x45d8f4 / 0x45db84 / 0x45de40; only the five log lines in each moved, all -9. Nested SINCE in send_begin4.c, send_begin_type1.c and send_begin0.c, same as send_begin3.c already had. _UserDataCmd_TimeoutListener 0x46039c was already ported (0x4e0).
- Reviewed rows: 0x45ff24, 0x460016, 0x46006e, 0x46020c (address fix), 0x46039c, 0x460470; data 0x5d6f30 (legal pool) and 0x5d002a (watchface pool, same 26 words, addresses only).
- Already ported, rows only: 0x4b2dae APP_MasterPublishRingLinkReady, 0x4b2f10 APP_MasterPublishRingLinkReadyEvt, 0x4b3718 forget-ring, 0x5990a4 log CLI registrar (BTDBG dropped), 0x485f4c onboarding route lookup (the 922 onboarding decoder 0x48609e is still not wired).
- Bar ji: build 2723/2723, 19 unresolved ok; ident 3 checked, SAMEDIFF vs base246; sim DFU_SAME / HCI 924 / adv 1 / display 2 / faults 0; bin same; old sims 3/3; oldlink bins identical to jh.

### 2026-12-08 11:49 CST: bar jk (nav motion fifo lines; AppSlaveClearAllBondingInfo; teleprompt heartbeat lines; span reviews)

- navigation_location_list_select_page_motion_fifo_handler 922 0x5651ea..0x565370: same body as 8.4 0x552086, the four drain lines +482 (0xd71/0xd76/0xd8b/0xd8e). Span 0x565342 is its tail and pool.
- AppSlaveClearAllBondingInfo 922 0x4c6302 (8.4 0x4b6b38): also zeroes appSlaveCb +0x76 (u16, after +0x74) and +0x79 (last). Gated in display_ble_pair_failure_reason.c.
- teleprompt_action_heartbeat 922 0x5a659c..0x5a66b8 (row 0x5a65f6 is mid-function): same body, lines +24 (430/436/440). Nested SINCE in teleprompt_fsm_actions.c.
- Reviewed rows, all checked by ndiff/disassembly: 0x565342, 0x4c6302, 0x5a659c; already ported: 0x4cbacc, 0x4cc1c0 (ble diag), 0x44385c, 0x443c2e (clog port), 0x4bcb44, 0x4b9d44, 0x4ba08e, 0x4badfc, 0x4bb8e8 (onboarding menu), 0x4ebfb4 (imu ctr reply head), 0x546a92 (l2c cid head), 0x5cbb8c; address fixes 0x47eddc (RPC_SyncRingStatusWithPeer) and 0x5ba70e (atBrightnessReadHandler); data 0x4e038e; tail 0x59f10c.
- Found, next stage: profileAnccConnCloseAdapter 922 0x4d3e28 now also cancels the delayed _anccGetNextNotificationHandler and zeroes the action list (state+28, 768 B) and the ANCS cache (0x2fc) before the state-machine reset.
- Bar jk: build 2723/2723, 19 unresolved ok; ident 3 checked, SAMEDIFF vs base246; sim DFU_SAME / HCI 924 / adv 1 / display 2 / faults 0; bin same; old sims 3/3; oldlink bins identical to ji.

### 2026-12-08 11:55 CST: bar jl (ANCC close adapter)

- profileAnccConnCloseAdapter 922 0x4d3e28 (8.4 0x4c2bf8): after state[0]=0 it now cancels the delayed _anccGetNextNotificationHandler (0x4d3eb4), zeroes the action list (state+0x1c, 0x300 B) and the ANCS cache (0x2fc B), then resets the state machine. Gated in display_ble_ancc_state_children.c. Untestable in sim (no ANCS link).
- Reviewed rows: 0x4d3e28; already ported: 0x4cfdbc/0x4cff04 AppCheckBonded and 0x517c04 appMasterScanStop (L1 compact arms only), 0x518480 scan-count getter, 0x4b9eba/0x4b9ee4/0x4b9f10/0x4ba010 onboarding anim callbacks; 0x442e50 osEventFlagsGet (CMSIS); data 0x55f880.
- Tracker fix (tracker-only commit): in the bar jk commit the rows after 0x59f10c were shifted by one field (an unquoted two-word name), which broke track4.py. Re-split by hand; every row now has 3 fields. Tracker after jl: changed-todo 91, changed-noC 76, uncovered added spans 26 / 1074 B.
- Bar jl: build 2723/2723, 19 unresolved ok; ident 3 checked, SAMEDIFF vs base246; sim DFU_SAME / HCI 924 / adv 1 / display 2 / faults 0; bin same; old sims 3/3; oldlink bins identical to jk.

### 2026-12-08 12:05 CST: tracker coverage fix; bar jm (onboarding decoder call sites)

- track4.py (build/vdiff, not in git; the earlier backup file was deleted Dec 8 12:52, no .bak files kept): the added-span count was wrong. Gaps of spans that overlap remapped old bodies were added to "covered" but not to the total, so it read 215 of 213. Now every unit (a whole added span, or one >=16 B gap of a remap-overlapping span) is counted once in both numbers, and an assert checks covered + uncovered = total. Result: covered 215 of 240 units, 25 uncovered / 1074 B (same uncovered list as before).
- Remap-gap credit rechecked: 27 gap units. Every gap credited by a reviewed row has that row's address inside the gap (0x44385c, 0x443c2e, 0x47eddc, 0x4c94f4, 0x4c9640, 0x549ab0, 0x549f18, 0x5a192c, 0x5a26e0). The other covered gaps are credited by a 2.2.9.22 cite inside the gap (the same rule as for whole spans). Caveat: one cite credits a whole gap, e.g. 0x5a1b3e (1446 B) by 0x5a1f92 and 0x5e6736 (606 B) by 0x5e6868.
- Onboarding decoder 0x48609e: it was already wired in bar ft (0aae8b65c); the "not wired yet" comment was stale, and my last report repeated it. Its stock callers are PB_RxOnboardingConfig 0x4b8f82 (type 1) and PB_RxOnboardingEvent 0x4b957c (type 3), and both match the C. The only difference: stock passes the submessage size in r2 (6 / 12), which the decoder does not read. The C now passes it too (third parameter, unused), with a 922 _Static_assert that the config is 6 bytes. Comment fixed. The other 922 helpers are wired too: take 0x485faa (onboarding.c), clear 0x485ff6, next substep 0x486026, slot 0x48608a, flag 0x486076.
- Rows: 0x4b8ec0, 0x4b94ba, 0x48609e (decoder body rechecked instruction by instruction), 0x44494e (inputEventDataHandler head, already ported).
- Bar jm: build 2723/2723, 19 unresolved ok; ident 3 checked, SAMEDIFF vs base246; sim DFU_SAME / HCI 924 / adv 1 / display 2 / faults 0; bin same; old sims 3/3; oldlink bins identical to jl.

## 12:10 CST: small spans; bar jn

- Bar jn: appSecRspLtk (922 0x4c4c10..0x4c4d00, same body as 8.4 0x4b569e) lines 449/458 gated in slave_resolve.c; SVC_Settings_RequestLeftVersion (922 0x46f844, same body as 8.4 0x46c01a) lines 245/249 gated in display_settings_request_left_version.c. Bar jn vs base246: SAMEDIFF, 2723/2723, 924 HCI / faults 0 in all four paired logs, BINSAME, old versions SAME.
- 20 reviewed rows: the jn spans, inlined or already-ported helpers (0x44425e, 0x5a228a, 0x4855e0, 0x4cba08, 0x4d9dd8, 0x46f296, 0x4bdd6a, 0x4bbf3c, 0x474e4e) and 9 literal pools.
- Tracker: added covered 236 of 240 units. Left: translate gaps 0x606CEE/0x607E38/0x607910 (deferred) and 0x517166 (922 prox name helper returns "PROXIMITY_INVALID" for prox >= 3; next stage).

## 12:18 CST: prox name guard; bar jo

- 922 0x517166 (process_gesture_data's prox name helper): a level >= 3 returns "PROXIMITY_INVALID"; gated in gesture_prox_name_502db6 (service_gesture_processor.c). Bar jo vs base246: all checks pass, old versions SAME.
- Tracker: added covered 237 of 240 units; only the deferred translate gaps remain.

## 12:26 CST: input manager and IMU lines; bar jp

- INPM_EventRecvHandler (922 0x4db7bc, same body as 8.4 0x4ca3e6): 8 log lines +2, nested in service_input_manager.c.
- DRV_IMUReadData (922 0x4b55e4, same body as 8.4 0x4a6694): 9 lines +1 in imu_icm45608.c. DRV_IMUDataParserCallback (922 0x4b6800): line 1338 -> 1415 in imu_icm45608_fp.c.
- teleprompt_action_app_start (row 0x5a5bf6 is mid-function, real start 0x5a5b0a): already ported; reviewed row.
- hciEvtProcessMsg (922 0x583894) has no C (only its strings in radio_strings.c); it stays noC, since porting it would need a new .c file.
- Bar jp vs base246: all checks pass, old versions SAME.

## 12:40 CST: piece-level tracker; teleprompt handlers; bar jq

- HealthWidget_MainPage_init: the 0x50EAF8 address-fix row was right. The real function is 0x50eaf8..0x50f54e (pool to 0x50f57c), unchanged vs 8.4 0x500234. The 12:26 note that it "shrank to 1346 B" misread the mid-body functions.tsv row 0x50EBCE; that row now has its own reviewed row.
- Tracker (track4.py; the backup file was deleted Dec 8 12:52, no .bak files kept): covered added units are split into pieces at BL targets and push/stmdb-lr prologues in the 922 binary. A unit counts only when every piece of 16 B or more has a reviewed row, named.tsv entry or 922 cite. Result: 190 of 240 units, 203 uncredited pieces (32356 B) left to audit. The earlier 237/240 over-credited multi-function spans.
- Gap 0x5a1b3e (credited by one cite, 0x5a1f92) was NOT fully ported. It holds teleprompt_page_event_handler, Teleprompt_common_data_handler and Teleprompt_ui_event_handler. Ported in teleprompt.c (bar jq): lines 0x106/0x145/0x14b/0x152/0x168/0x17f/0x189; foreground id 0x111 is not dimmed; a key in UI state 1 refreshes the activity tick; system exit posts TP_REQ_EXIT with 2; UI exit first calls menu_clear_custom_463388(6) and teleprompt_ui_mode_reset_56d0a0().
- Gap 0x5e6736: APP_PbTranslateTxEncodeCommResp, unchanged vs 8.4 0x5a5bf6; reviewed row.
- hciEvtProcessMsg is not "no C": it is built from the vendor hci_evt.c that source_linked_decoders.c includes, with WSF_TRACE_ENABLED off, so none of its stock traces are emitted. Stock 8.4 and 922 emit "LE meta sub event", "cte req failed" and others through the WSF level/strncmp arm. Old-version list: Cordio vendor TUs (hci_evt.c) emit no WSF traces.
- Bar jq vs base246: all checks pass, old versions SAME.

## 12:50 CST: thread_input; bar jr

- The INP_SetTerminalMode row 0x5291b4 spans several functions. Ported in thread_input.c: INP_BoxDetectInCase line 0x12e; INP_TouchInt 0x52920e (the touch-event route now runs process_gesture_data up to 4 times while GPIO 27 stays low, osDelay(1) between reports, warning line 0x147 when it is still low); INP_SetTerminalMode 0x5292a8 mode-0 long press 800 ms (was 1000), lines 0x164..0x183. Buzzer thunks unchanged.
- Bar jr vs base246: all checks pass, old versions SAME.

## 13:03 CST: WSF traces in hci_evt.c (922 only); bar js

- source_linked_decoders.c: under G2_FW_AT_LEAST(2,2,9,22) only, the stock WSF trace cascade (wsf_trace_g2.h, as in the generated Cordio units) is defined in front of the vendor include of hci_evt.c, with the stock IAR file path. The vendor file is unchanged. Each site was checked against the 922 image: hciEvtProcessLeConnIQReport 0x582ace (lines 1625, 1629), hciEvtProcessLeConlessIQReport 0x582dec (1680), hciEvtProcessMsg 0x583894 ("cte req failed....", 2831), all APP INFO with the WsfTrace fallback 0x5405a4. Stock has no "LE meta sub event" string, so APP_TRACE_INFO1 (its only use) stays empty, and HCI_TRACE_* stay off as in stock.
- Bar js vs base246: all checks pass, old versions SAME (8.4/7.14/6.10 still have no traces there; see the old-version list).
- Generated Cordio units already carry the 922 compact arm. v22922/cordstrip.py and ndfilt.py compare the 8.4 and 922 bodies with the compact arms removed (mnemonics + strings), and v22922/cordrate.out compares the stock limiter (0x43d760) call count with ours in the bar js ELF.

## 13:08 CST: Cordio changed rows already ported (reviewed rows, no source change)

- 30 Cordio rows built from generated units differ from 8.4 only by the compact arm and register/pool noise, and our limiter count equals stock: recorded as reviewed rows. They include smpSmExecute, smpSendKey, attcDiscProcCharDecl, AttcDiscServiceCmpl, dmConnCcbAlloc, AttcIndConfirm, attsConnCback, AttcDiscCharCmpl and attcDiscProcDescPair.
- dmConnUpdExecute: also reviewed. GCC drops the unreachable ERR "Invalid action set ID" branch in every version, so we have 1 limiter call against stock's 2.
- hciDrvWrite: reviewed; the new error_check (1, 0) args are already in display_ble_hci_driver_write.c.
- hci_evt rows (hciEvtProcessMsg, the IQ reports) are credited by the bar js cites.
- Tracker: changed-done 388 -> 424, todo 75, noC 49.
- Still open (hand-written C, no compact arm yet): l2c_main (l2cHciAclCback, l2cRxSignalingPkt, l2cDefaultDataCback, l2cDefaultDataCidCback with real start 0x546a92), attcDataCback, attcSendMtuReq, atts_csf (4), the smp_db rows (4) and l2cSlaveReqTimeout.

## 13:12 CST: uncredited pieces, ble.comm and ble_diag (reviewed rows, no source change)

- The pieces list is now dumped to v22922/pieces-js.txt (largest first). In ble.comm, 0x4c7ba0..0x4c846e (the ATT aggregation block, including _attAggBucketTick 0x4c7d7a with lines 707/723 matching stock) was already ported in display_ble_comm_proc_msg.c (bar dd). Its cites sit on lines that do not name 2.2.9.22, so the tracker did not credit them.
- The functions.tsv rows for bleDelayedStartCback (0x4cbc7e) and appBleStart (0x4ccb48) are mismatches; those rows were NOT edited. The real 922 bodies:
  - bleDelayedStartCback 0x4c7b30: only change is event 0xbc->0xc3, already gated.
  - appBleStart 0x4c952c: unchanged (pool only).
  - getter 0x4c9566: unchanged.
- ble_diag_flush 0x4cd1b0: already ported (gatt record 24->28 B, stall word).
- 14 reviewed rows. Tracker: 192 of 240 units, 189 pieces / 28642 B uncredited.
- 8 more reviewed rows, all already ported:
  - the navigation_data_handler piece 0x59fba0 (split at a false BL target);
  - the evenhub_menu pieces 0x4f2b92..0x4f35ac. Their C names carry the address as a suffix (evenhub_menu_validate_4f2b92 ...), which the tracker does not read as a cite.
- 13:16 CST: startup_reason_printf 0x55916c is already ported (as startup_reason_printf_5cdd6c in main_config.c), and so is APP_BleAdvWatchdogCheck 0x474180 (app_ble_peripheral_a12.c). Both were checked line by line against the 922 image; 2 reviewed rows added.
- Next: the onboarding pieces 0x51f610/0x51f180 (the file says "Not wired yet"; to check before crediting), the conversate pieces (0x5c7a34, 0x5c7d34, 0x5c7890, 0x5c7252, 0x5ccbd8), 0x5c0eaa/0x5c11ee (brightness), 0x54a10c, 0x549adc, 0x44a9ca and 0x4439e4. The translate pieces (0x608530, 0x608d7e, 0x607ac6) stay deferred.

## 13:28 CST: onboarding comments, Cordio compact check, pieces; bar jt

- Onboarding: the bar iu finding stands. The 922 side menu (0x51ec16..0x51f557) and the translate page (0x51f558..0x51f927) are wired.
  - ui_Onboarding_menu_init 0x4bcb44 calls onboarding_menu2_init_51f180.
  - The page create 0x4bcb94 (ONB_MAIN_CREATE in onboarding.c, 922) calls onboarding_translate_page_init_51f610 (line 3381 on failure).
  - The O2 pieces H1/H8..H12 are reached through onboarding.c too.
  - The seven "Not wired yet" comments and the H12 "in progress" note in ui_onboarding_main_menu.c were stale. Fixed (comments only; the bar jt 922 bin is identical to js).
- Hand-written Cordio C: the 922 compact record was already in place in all 15 rows. It goes through G2_TRACE_COMPACT_L1, the smp_db helpers (audio_ble_smp_db_diagnostic, trace2/trace3, 922-gated), assert_path and G2_ATT_TRACE.
  - Stock mask, line and limiter count (1 each) were checked per function: l2cHciAclCback 192, attcDataCback 524, l2cRxSignalingPkt 128, attsCsfIsClientChangeAware 128, SmpDbMaxAttemptReached 289, AttsCsfConnOpen 311, SmpDbSet/GetFailureCount 247/270, AttsCsfGetClientChangeAwareState 444, attcSendMtuReq 316, smpDbAddDevice 133, AttsCsfGetFeatures 422, l2cSlaveReqTimeout 74, l2cDefaultDataCback 58, l2cDefaultDataCidCback 75.
  - The cordrate "0 / not in ELF" counts were an artefact: the C names differ, or the compact sits in an out-of-line helper. No source change; 15 reviewed rows.
- Pieces already ported and wired (reviewed rows; v22922/suffixcred.py finds C functions named with the piece address as suffix):
  - 33 onboarding;
  - 34 conversate/brightness, plus the 2 mid-body encoder pieces 0x5c8598 / 0x5c8660;
  - AppDiscSetHdlList 0x549adc and AppDiscConfigure 0x54a10c (ndiff: lines and the compact arm only);
  - _otaWatchdogCheck 0x44a9ca;
  - compress_log_sync_to_files 0x4439e4.
- Tracker: changed-done 424 -> 439 (todo 60, noC 49); 207 of 240 units; 108 pieces / 11240 B uncredited (v22922/pieces-jt.txt).
- Bar jt vs base246: all checks pass, old versions SAME.
- Next: the ble_diag pieces 0x4cbbaa..0x4ccd84 and 0x4cd6d4, which have no 922 cite and need per-function ndiff; then 0x44ab40, 0x4ad808, 0x468796, 0x43d370/0x43d0f6/0x43d45c, 0x4ad304, 0x56d198, 0x55e720, 0x4b24d8. The translate pieces stay deferred.

## 13:42 CST: remaining pieces (reviewed rows only, no source change)

- 23 ble_diag rows (0x4CBBAA..0x4CD6D4, from 13:31) plus 70 new rows for pieces that were already ported in 922-gated C but cited without "2.2.9.22" (address-suffix names or bare "0x..." comments). Each was checked against stock: log line numbers and compact masks present in the C body, non-log call count equal, and the code inside a G2_FW_AT_LEAST(2,2,9,22) block.
  - OTA: OTA_InactivityAbortIfStillValid 0x44ab40, _evenOtaTpSuccess 0x4465fe, ota_ble_transfer_active 0x4464e0.
  - compress log: 0x43cff6 (compressed_log_output body; the piece starts at +2), 0x43d0f6/0x43d1da/0x43d20c/0x43d228/0x43d23a/0x43d2de/0x43d360/0x43d370/0x43d45c, 0x443906, 0x4439ae.
  - BLE central/adv: storm (0x4ad29e/0x4ad2e2/0x4ad304/0x4ad432/0x4ad4a8), ring touch (0x4ad61c/0x4ad808/0x4add94), reconnect (0x4b2448/0x4b24d8/0x4b2598/0x4b2618/0x4b2664/0x4b26f8/0x4b2800/0x4b285c), retry getters, 0x4b21bc, 0x4ae0f0, _switchHandoffTimeoutEvt 0x4b3078, APP_BleAdv* 0x473fd8/0x47408c/0x474124/0x474424/0x474518.
  - UI/app: menu_report_result 0x468796, teleprompt 0x56d048..0x56d198, main_config 0x558f90..0x559114 (board_init), privacy 0x480d58/0x480d7a/0x480db6, onboarding data 0x485f7a/0x486026/0x486076/0x48608a.
  - Data only (literal pools, no code): 0x55e720, 0x55e7e8, 0x4fc654, 0x5a2764, 0x4f17b0.
- Tracker: added pieces uncredited 108/11240 B -> 15/2112 B; units 207 -> 234 of 240. All 15 pieces and the 6 uncovered units are translate (0x606cee..0x609320), still deferred with _Scanf.
- changed-done 439, changed-todo 60, changed-noC 49 (unchanged).

## 13:57 CST: translate undefer stage tr1 (citations; bar tr1)

- Map first: 922 translate spans 0x606758..0x607268 (translate.c), 0x60729a..0x608cbc (UI), 0x608d18..0x60947c (FSM), 0x5e6736..0x5e6b24 (pb). Structs already gated like teleprompt: session 0x2c, ctrl 0x398, UI events 12, FSM context 0x2c.
- Checked every remap/new body against C (ndiff + blcmp + per-function line/mask/call counts). The language-switch rewrite (T1/T2, bars dx/dy) and the menu display-off unit (bar dz) were already wired and 922-gated; nothing half-wired is reachable. Remaining gap was tracker credit: cites used bare "0x…" / suffix names without naming "2.2.9.22".
- Source change (comments only): prefixed "2.2.9.22" onto 62 function-header cites in translate.c / translate_ui.c / translate_fsm.c / pb_service_translate.c. Bar tr1: SAMEDIFF; 2723/2723 with 19 unresolved; 924 HCI / 0 faults in all 4 paired logs; BINSAME; 8.4/7.14/6.10 SAME.
- Reviewed: 10 rows (FSM removed rows, event_to_string, main_page_input remap boundary, resume literal pool). Tracker: remap-done 65->90, pieces 15->0, units 234->240 of 240. Remaining translate tracker noise: remap-noC 5 / removed-noC translate rows that are already covered by the rewrite cites.
- Next: changed-todo largest first, starting with OTA flash line moves (_evenOtaSetFwAddr / _otaFsHealthCheckAndHeal / _otaFsHealthProbe / _verifyFlashContent).

## 14:04 CST: OTA flash line moves, stage ot1 (bar ot1)

- ota_service_flash.c, 17 log lines under G2_FW_SINCE(2,2,9,22,new,G2_FW_SINCE(2,2,7,14,...)): _evenOtaSetFwAddr 0x4467c4 (645/652/654/655 -> 764/771/773/774), _verifyFlashContent 0x4469e0 (750 -> 869), _otaFsHealthProbe 0x446f10 (1012..1073 -> 1136..1197, 8 sites), _otaFsHealthCheckAndHeal 0x447274 (1091/1094/1101/1105 -> 1215/1218/1225/1229). ndiff vs 8.4: nothing else changed (callees remap 0x475314/0x475446/0x475a96/0x475ada -> file_open/.../file_heap_*). Checked in the built ELF (922 has the new immediates, 8.4 the old).
- Bar ot1: SAMEDIFF; 2723/2723, 19 unresolved; 924 HCI / 0 faults x4; BINSAME; 8.4/7.14/6.10 SAME.
- New read-only helpers (not committed): v22922/lmove.py (line moves per changed row, by format string), v22922/lresid.py (residual ndiff).

## 14:17 CST: get_version, conversate cites, BLE central stage bc1 (bars cv1, bc1)

- get_version 0x588d14: cite only. Bar cv1 had moved the first log to 1179 because lmove paired it with the PT_PARA_NULL line; stock 922 keeps 1176/1179/1215/1226, so bc1 puts it back to 1176 (922 ELF checked: 1176, 1179). The only real 922 change is the 12-byte version copy, which was already gated.
- conversate dispatch 0x5cbbc2 and conversate_ui_menu_page_create 0x5cd096: cites only (already ported).
- _masterMaybeNotifyRingConnectFailure 0x4B13B8: the three skip logs are storm-gated in 922 (MASTER_LOG_NS via MAYBE_NOTIFY_SKIP_LOG; returns unchanged), the notify log is not; lines 2577/2583/2589/2604. APP_MasterScanEvent 0x4B2018: line 1338 -> 2917.
- Bars cv1 and bc1: SAMEDIFF; 2723/2723, 19 unresolved; 924 HCI / 0 faults x4; BINSAME; 8.4/7.14/6.10 SAME. Tracker: changed-done 448, changed-todo 53, changed-noC 47.

## 14:23 CST: BLE central stage bc2 (bar bc2)

- APP_MasterReadRssiEvent 0x4B20A4: 922 re-arms itself in 10 s (fw_event_loop_push_delayed(self, 0, 10000)) when WsfMsgAlloc fails; line 1352 -> 2931.
- APP_MasterCancelRingConnectRetry 0x4B3A14: retryCnt is read through APP_BleReconnRetryGet; lines 3750/3757. Our compiler inlines the getter (same TU), so the value is the same.
- APP_MasterUnpairDevEvent 0x4B1D2C: line 1271 -> 2822.
- Bar bc2: SAMEDIFF; 2723/2723, 19 unresolved; 924 HCI / 0 faults x4; BINSAME; 8.4/7.14/6.10 SAME. ELF immediates checked.

## 14:31 CST: translate exit_reminder_59e176 gated out of 922 (bar xr1)

- translate_ui.c: translate_ui_action_exit_reminder_59e176 (8.4 0x5a452a, removed in 2.2.9.22) and its prototype are now under #if !G2_FW_AT_LEAST(2,2,9,22). The 922 table already used translate_ui_action_exit_reminder_60874c. 922 ELF: symbol gone; 8.4 ELF: still present.
- reviewed row 0x005A452A "removed row". The 0x5E6736 removed-row verdict could not be added: addrev skips existing addresses, 0x5E6736 is already a row ("unchanged"), and the 8.4 address 0x005A5BF6 is already used by a teleprompt row (922 address space). Waiting for Kalani's decision.
- Bar xr1: SAMEDIFF; 2723/2723, 19 unresolved; 924 HCI / 0 faults x4; BINSAME; 8.4/7.14/6.10 SAME.

## 14:36 CST: BLE master stage bc3 (bar bc3)

- appMasterResolvedAddrInd 0x518056: 922 first drops a param >= 0x100 ("slave resolve token", level 2, line 602, mask 0x08400000) and returns; the other lines move 594..620 -> 609/613/621/626/630/635.
- _bleMasterGetCB 0x4AF444 (608/609 -> 1666/1667), APP_MasterHanderInit 0x4B1714 (1171/1174 -> 2684/2687; reason code 11 and the RAM appMasterCfg_t were already ported), APP_MasterClearRingConnectFailureNotifyAfterRetry 0x4B131C (cite; 2568 was already there), Conversate_ui_event_handler 0x5C5B8A (cite; menu set/clear/reset, 16-byte clear and lines were already gated).
- Each one checked against the stock disassembly (ndiff/blcmp plus a full dlit read) and against the built 922 ELF immediates.
- Bar bc3: SAMEDIFF; 2723/2723, 19 unresolved; 924 HCI / 0 faults x4; BINSAME; 8.4/7.14/6.10 SAME.

## 14:42 CST: settings / ring / privacy stage st1 (bar st1)

- SVC_Settings_HeadUpConfig 0x470398: logs the non-master skip (level 2, line 575), clamps the total before HUB_Open and logs "angle=%d calibration=%d total=%d" (line 594, mask 0x0cc00000) instead of the plain open log; close line 600. The old open strings are kept only for old builds.
- SVC_Settings_InputEventCheck 0x46EEAC / SVC_Settings_AppLaunchCheck 0x46F136: product test mode logs "... allowed" (level 2, lines 31 / 92) before returning 1; lines 37/43/49/55 and 98/104.
- AppLoadResList 0x480220 (337/364), APP_BleRingSendDataMsg 0x4DA5AA (449/461): line moves only.
- set_special_buzzer_status: the 0x58F116 remap row is mid-function (real start 0x58f06c). The body is unchanged vs 8.4 (lines 3419/3422/3442 same), so the "log sites removed" note from the last report was wrong. Recorded as a reviewed row.
- All checked against the stock dlit and against the built 922 ELF immediates (575/594/600, 31..55, 92/98/104, 337/364, 449/461).
- Bar st1: SAMEDIFF; 2723/2723, 19 unresolved; 924 HCI / 0 faults x4; BINSAME; 8.4/7.14/6.10 SAME.

## 14:48 CST: cordio compact-record cites and even_ai label, stage cd1 (bar cd1)

- Cites only, after checking each stock 922 body: appSecPairCmpl 0x4C5320, appMasterSecPairCmpl 0x517E92, AppAddDevToResList 0x4D0184, appConnReadRemoteFeatTimerStart 0x4D0374, AppUiDisplayPasskey 0x4D2BAE, AppUiDisplayConfirmValue 0x4D2D00. The only change in each is the G2_TRACE_COMPACT_L1 arm, which the earlier Cordio stage already ported.
- even_ai_add_question 0x4F9492: a new question label is first set to "" (lv_label_set_text, 0x4f95e0), 922 only. ELF checked.
- AppHandler 0x4CFF44 has no C (stock-linked), so it stays open.
- Bar cd1: SAMEDIFF; 2723/2723, 19 unresolved; 924 HCI / 0 faults x4; BINSAME; 8.4/7.14/6.10 SAME.

## 14:55 CST: navigation fail reason 5 and wear-detect cite, stage cd2 (bar cd2)

- navigation_ui_startup_failed_exit_page 0x55F898: reason 5 shows ID_NAVIGATE_FAIL_LOCATION_TOO_CLOSE (922 only); line 1304 -> 1385. ELF: 1385, and the table lookup now covers reasons 2..5.
- WearDetect_HandleStatusChange 0x4AC35A: cite only (ring cparam hooks, menu display-off clear and lines 101/124/134 were already gated).
- Bar cd2: SAMEDIFF; 2723/2723, 19 unresolved; 924 HCI / 0 faults x4; BINSAME; 8.4/7.14/6.10 SAME.

## 15:00 CST: APP_SlaveStartSecurityRequestEvent line, stage cd3 (bar cd3)

- APP_SlaveStartSecurityRequestEvent 0x4745F0: unchanged body, line 794 -> 1463 (ELF checked).
- Bar cd3: SAMEDIFF; 2723/2723, 19 unresolved; 924 HCI / 0 faults x4; BINSAME; 8.4/7.14/6.10 SAME.
- Tracker after cd3: changed-done 467, changed-todo 34, changed-noC 47, remap-done 90, units 240/240.
- Next: BoxDetect_SetForceOutBox (two new calls 0x4744c8(1), 0x4b2774(1) after a forced out-box; callees not yet identified), evenhub_SendIMUEvent / SystemExitEvent / response_imu_ctr (struct offsets 0x3758->0x4088, 0x38ec->0x433e), APP_BleHwErrorReset, _bleSlaveSecReq, the OTA export rows, appBleStart / bleDelayedStartCback / GPIO0_607F_IRQHandler; AppHandler has no C.

## 15:02 CST: APP_PbTranslateTxEncodeCommResp is a mapping, not a removal (tracker data only)

- Checked: 922 0x5E6736 is APP_PbTranslateTxEncodeCommResp, the same function as 8.4 0x5A5BF6. It references its own name, 'pResp is NULL' and 'Encoding failed: %s'; ndiff vs 8.4 is ldr.w encodings and the source-path string only.
- functions.tsv lists the 8.4 row as removed because the old vdiff name matching missed it. remap.tsv already had the 0x5A5BF6 -> 0x5E6736 row (similarity 0.914) at status "review".
- Choice: accept that mapping (status review -> accept:reviewed, one field in one row of remap.tsv). It is not marked removed. The tracker now counts it as remap-done through the existing 0x5E6736 cite in pb_service_translate.c (remap-done 91, removed-noC 60). reviewed.tsv is unchanged; its 0x5E6736 "unchanged" verdict is correct.
- The cd3 heading is corrected to 15:00 (box clock).

## 15:14 CST: evenhub IMU rows, BoxDetect, dmAdvActTimeout, _bleSlaveSecReq, ble_diag mis-pairings (bar ds1)

- Evenhub (SendIMUEvent 0x4EB8C2, SendSystemExitEvent 0x4EB9DA, response_imu_ctr 0x4EBFFC): **no live mismatch.** 0x3758/0x38ec -> 0x4088/0x433e are the memset/ostream sizes of the tx message and packet buffer, not field offsets. The C already gates them (EVENHUB_TX_MSG_SIZE / EVENHUB_TX_BUFFER_SIZE in evenhub_data_parser_private.h), and the 922 ELF shows #0x4088/#0x433e. The moved 0x4eb2f2 call is the unlock moving after the send or the failure log (evenhub_tx_encode/evenhub_tx_end, already gated). Lines 299/333/520 are already gated. Only the cites were missing: added in evenhub_data_parser_fp.c and evenhub_data_parser.c, plus a reviewed row for the mid-function row 0x4EBFFC.
- BoxDetect_SetForceOutBox 0x4BD7E0: already ported (lines 437/442; 0x4744c8(1) and 0x4b2774(1) when forced). Cite added.
- functions.tsv row APP_BleHwErrorReset -> 0x4CE172 is a mis-pairing: 0x4ce172 is dmAdvActTimeout. The real APP_BleHwErrorReset is 0x4c9658 and was already gated. dmAdvActTimeout: our C had no DM_TRACE_INFO0 "dmAdvActTimeout!" (line 271) for any version. Added for 922 only, with the same level cascade and a level-1 compact record (0x04000000), in display_ble_dm_adv_msg_4ba6ac.c. **Old-version candidate for Kalani:** stock 8.4 0x4be53e has the same trace without the compact arm (log only).
- _bleSlaveSecReq 0x471EBC (live mismatch, now fixed): stock 922 skips with "SecReq skipped: SMP in progress, connId = %d" (line 394, level 4, 0x10400000) while the flag at 0x2007731d is set. The request log moved to line 397 (old C used 313 on 922). Ported in display_ble_slave_security.c, 922 only.
- The cd1 compact-arm cites (0x4D0184, 0x4D0374, 0x517E92, 0x4D2BAE, 0x4D2D00) never counted, because those files have no 2.2.9.22 guard. I had not caught this earlier. Added reviewed rows for all five.
- ble_diag mis-pairings (functions.tsv rows NOT edited): 0x4CBFC0 GPIO0_607F_IRQHandler, 0x4CBC7E bleDelayedStartCback, 0x4CC64A APP_BleAddressGet, 0x4CCB48 appBleStart and 0x4CE16E FUN_004bc314. At those addresses 922 has ble_diag_reset_report, session_begin, conn_params_get, gatt_disc_start and an empty dm adv action, all already ported. The real 922 bodies: GPIO0_607F 0x4c94f4 (vector 75) and APP_BleAddressGet 0x4c9520 both have an empty ndiff vs 8.4; appBleStart 0x4c952c is unchanged; bleDelayedStartCback 0x4c7b30 is gated. Recorded as reviewed rows.
- Bar ds1 vs base246: SAMEDIFF, 2723/2723 (19 unresolved), 924 HCI / 0 faults in all 4 paired logs, BINSAME, 8.4/7.14/6.10 SAME.
- Tracker: changed-done 483, changed-todo 18, changed-noC 47, remap-done 92, remap-noC 4.

## 15:23 CST: APP_BleNameGet, master ATT aggregation, OTA/app_slave rows (bar ds2)

- APP_BleNameGet 0x473D30 (live mismatch, now fixed): line 650 -> 1110 on 922, now gated. Nothing else changed.
- FUN_004a1d9c = master_gatt_value_rsp 0x4AF3BC (live mismatch, now fixed): 922 adds the ATT aggregation accounting for link 0, the same as _bleSlaveProcMsg does for link 1. When ble_att_agg_enabled() == 0: on failure, ble_att_agg_track(0, connId, event, handle, status) after the gatt-error diag; on success, ble_att_agg_close(0, connId, event, handle). Ported in app_ble_central_proc_msg.c, 922 only. The call order was checked in our link.
- _otaRxNextPacketTimeout (row 0x49BBE8 is mid-function, real start 0x49bbd8): already ported (line 64, sync-id copy). Cite added.
- OTA export rows (NotifyStatus3/4/5, ResetExportState) and FUN_004448f4 = ota_trace_event: only ldr.w encodings, pool changes and name-linked callees. The 922 change sits in the neighbouring _evenOtaTpSuccess, which was already gated. Recorded as reviewed rows.
- profileAnccProcMsg: pool only, recorded as reviewed. Its callee profileAnccConnCloseAdapter 0x4d3e28 was already ported.
- app_slave rows ported at 06:22/06:29 but never cited (appSecFindLtk, AppSlaveInit, appSlaveResolveAddr, and appSecRspLtk mid-function): rechecked against stock and recorded as reviewed rows.
- Bar ds2 vs base246: SAMEDIFF, 2723/2723 (19 unresolved), 924 HCI / 0 faults x4, BINSAME, old SAME x3.
- Tracker: changed-done 496, changed-todo 5 (_Scanf, AppHandler, appSlaveProcMsg 0x4C5674, AppDbReloadResolvingList, appSlaveDleFlush 0x4C4E04), changed-noC 47.

## 15:31 CST: appSlaveDleFlush, appSlaveProcMsg, AppDbReloadResolvingList; AppHandler; evenhub noC rows (bar ds3)

- appSlaveDleFlush 0x4C4E04 (live mismatch, now fixed): stock 922 logs "[DLE] req(deferred) connId=%d maxTx=%d maxTime=%d" (line 637, mask 0x0cc00000, args connId/251/2120) in place of "appSlaveDleFlush: connId=%d send deferred DLE" (0x253, 0x0c400000). Ported in app_slave_product.c, 922 only. The old strings are kept for old builds only.
- appSlaveProcMsg 0x4C5674 (live mismatch, now fixed): busy-retry line 0x537 -> 1458.
- AppDbReloadResolvingList 0x483358 (live mismatch, now fixed): lines 2167/2175 -> 2559/2567.
- AppHandler 0x4CFF44: its only 922 change (the level-1 compact "App got evt %d") is already in our generated Cordio app_main.c. The cd1 note (14:48 entry) saying it "has no C" was wrong. **Old-version item for Kalani:** our trace line is 213 (vendor line plus generator shift), but stock is 219 in every version (log only). Fixing it needs a #line or generator change that would also move later lines, so I left it.
- Evenhub noC rows (SendDeviceEvent, common_response, SendSystemEvent, image_raw_data_response, audio_ctrl_reply, audio_ctrl_ack): checked against stock with ndiff. Only sizes, lines and the unlock move, all already gated. Recorded as reviewed rows.
- Found while checking evenhub_common_device_private_event_cmd 0x4EBD08 (live mismatch, not yet fixed): the long-press (event 0x4c) async reflash delay is 300 ms in 8.4 and 100 ms in 922. Our C passes 300 on 922. Fix comes next.
- First pass over the other noC rows: most have C (guarded files), but their 922 log lines are NOT ported. Live mismatches found so far include DRV_IMUWriteCSVDataLine, DRV_IMUCheckCompassEvent, DRV_IMUStartRawDataCollection, IMU_AIDStateUpdate, DRV_IMUWriteCSVHeader, APP_PbTxEncodeHealthMultHighlight, INP_HardwareInit/INP_ThreadHandler, darken_widget_colors_recursive, DEV_AgingRecordSocTo10Time, teleprompt_action_ai_sync and teleprompt_ui_scroll_bar_set_value. Next stage.
- Bar ds3 vs base246: SAMEDIFF, 2723/2723 (19 unresolved), 924 HCI / 0 faults x4, BINSAME, old SAME x3.

## 15:38 CST: noC line batch 1 and the evenhub private-event delay (bar ds4)

- evenhub_common_device_private_event_cmd 0x4EBD08 (live mismatch, now fixed): the long-press async reflash delay is G2_FW_SINCE(2,2,9,22, 100, 300). Checked in our link: #100.
- IMU (live mismatches, now fixed; line moves only, checked with ndiff vs 8.4): DRV_IMUWriteCSVDataLine 0x4B7008 (1696/1703), DRV_IMUCheckCompassEvent 0x4B620C (1233/1237/1251), DRV_IMUStartRawDataCollection 0x4B71FC (1717/1728/1734/1743), IMU_AIDStateUpdate 0x4B5472 (948/950), DRV_IMUWriteCSVHeader 0x4B6F64 (1658).
- darken_widget_colors_recursive 0x4A9F64 (430/434/439) and DEV_AgingRecordSocTo10Time 0x4DC7D8 (735/739): live mismatches, now fixed (line moves only).
- New helper v22922/lpatch.py (uncommitted, build/): wraps an 8.4-effective G2_FW_SINCE line in a 2.2.9.22 SINCE and refuses unless the expected number of hits is found.
- Bar ds4 vs base246: SAMEDIFF, 2723/2723 (19 unresolved), 924 HCI / 0 faults x4, BINSAME, old SAME x3.
- Still open in noC: APP_PbTxEncodeHealthMultHighlight (rewritten), INP_HardwareInit / INP_ThreadHandler (rewritten), APP_PbTxEncodeOnboardingConfig, the teleprompt rows (action_ai_sync, scroll_sync, ui_scroll_bar_set_value, ui_scroll_sync_send, ui_deinit, file_list checks), scroll_anim_complete_cb / menu_response_info_cmd, appServerHandleDbHashUpdate, even_ai_reflash_event_handler, _thread_manager, compress_log_*, appSlaveConnClose / appSlaveProcConnClose (generated), and the unnamed FUN_ rows. Then _Scanf.

## 15:48 CST: input thread startup (bar ds5)

- INP_HardwareInit 0x528CD4 (live behavior, now ported): after the DFU check, 922 reads the terminal mode (settings slot 6 byte 1, 0x20003d7c+24) and forces the startup long-press threshold to 500 ms (mode) or 800 ms. It writes, waits 100 ms, reads back and verifies, with new logs at lines 149/156/161/164/167. The read-fail log moves to 172 and gains %d. It ends with the new INP_CheckPendingTouchEvent 0x528F4A: if GPIO 27 is already low, it logs line 189 and queues a touch event.
- INP_ThreadHandler (real 922 address 0x528FC8): INP_ResourceInit now runs before INP_HardwareInit, because the hardware init can now queue a message. The Notify error line moves to 0xe2. The tracker's 'INP_ThreadHandler' row 0x528F4A is CheckPendingTouchEvent; recorded as a reviewed row.
- All 922-gated. Old builds keep the 8.4 order and lines 0x89/0x8b/0xb5. Checked in our 922 link: INP_ThreadHandler calls ResourceInit, then HardwareInit.
- Bar ds5 vs base246: SAMEDIFF, 2723/2723 (19 unresolved), 924 HCI / 0 faults x4, BINSAME, old SAME x3.

## 16:00 CST: health highlight Tx, text-stream compare, teleprompt/menu/onboarding noC rows (bar ds6)

- APP_PbTxEncodeHealthMultHighlight 0x572FBC (live behavior, now ported): the count is capped at 3 with a new L2 log at line 0x1a4 ("ACK highlight count=%u exceeds capacity=%u, truncating", compact 0x08800000). The insight status byte (+0x315) is echoed to message +0x319, and the txLen/encode lines are 0x1b7/0x1ba. Checked in our link.
- text_stream_prepare_input 0x56C1F4 (live behavior, now ported): modes 0/2 compare the new text with the pending text (+4) instead of the current text (+0). This is the only changed function in the text-stream module. The tracker could not see our C because the file cites only the 6.10 address.
- Line moves (live mismatches, now fixed): teleprompt_action_ai_sync 0x5A6344 (380/385/391/395), teleprompt_ui_scroll_bar_set_value 0x56DC74 (787), menu_response_info_cmd 0x463BFC (987).
- Checked with ndiff, already right in C, now cited: teleprompt_action_scroll_sync 0x5A64D0, teleprompt_ui_deinit 0x56D7A6 (row is 4 bytes into 0x56d7a2), teleprompt_ui_file_list_prev/next_check 0x56DD94/0x56DDDC, teleprompt_ui_main_input 0x56DEB6 (scroll_mode via struct), teleprompt_ui_scroll_sync_send 0x56E0CC, teleprompt_ui_scroll_event_cb 0x56E168, teleprompt_timer_mgr_process_auto_reflash 0x5A25AE, scroll_anim_complete_cb 0x46464E (menu item stride via struct), APP_PbTxEncodeOnboardingConfig 0x4B8F8C.
- Bar ds6 vs base246: SAMEDIFF, 2723/2723 (19 unresolved), 924 HCI / 0 faults x4, BINSAME, old SAME x3.

## 16:16 CST: last noC rows cleared (bar ds7)

- teleprompt_action_app_exit 0x5A609E (live behavior, now ported; functions.tsv calls this row FUN_00593008): 922 reads the exit message's errCode byte (+0x2c), logs it at L3 line 277 (compact 0x0c400000) and posts the exit request with errCode instead of 0.
- ui_onboarding_main_sub_004A915C 0x4BA878 (live behavior, now ported): after the collapse animation, 922 tries to start a pending phone request (onboarding_try_start_pending_4b9e52, already in ui_onboarding_main_menu.c). Checked in link (tail call).
- even_ai_reflash_event_handler 0x4F5C8E (live behavior, now ported): case 8 no longer calls service_even_ai_fn_004982d4(data[2]).
- inpm_event_id_name 0x4DB2FA (now ported): event 17 is named "CLICK_THEN_LONG_PRESS".
- Already right in C, now cited: ui_onboarding_main_sub_004A8E6C 0x4BA584 (hold key 0x11), evenhub_text_config_from_pb 0x4A386A, _thread_manager 0x4DF598.
- Reviewed rows: appServerHandleDbHashUpdate (only the generated WSF compact arm, checked in link). appSlaveProcConnClose / appSlaveConnClose (generated app_slave.c, already 922-gated, checked in link). Mis-pairs: compress_log_file_exists (real 0x4436c0, unchanged), compress_log_manager_save (real 0x44385c, already ported), thread_manager_deinit (real 0x4df84a, unchanged). FUN_0047e604 / FUN_005c0dc0 / FUN_005bec90: code unchanged; only literal pools differ or the row starts mid-instruction.
- Bar ds7 vs base246: SAMEDIFF, 2723/2723 (19 unresolved), 924 HCI / 0 faults x4, BINSAME, old SAME x3.
- Tracker track-ds7: changed-done 547, changed-noC 0, changed-todo 1 (_Scanf). Unchanged from before: const-todo 1 (navigation_ui_create_break_exit_page), const-noC 1 (menu_builtin_app_info_get), remap-noC 4, removed-noC 60.

## Old-version C vs stock: open list for Kalani (one decision; nothing applied)

Places where our 2.2.6.10 / 2.2.7.14 / 2.2.8.4 C differs from the stock image of that version. Each is
already handled for 2.2.9.22 only; the older builds are untouched (byte-identical). Keep this list updated.

| # | Function | Difference in our old C | 6.10 | 7.14 | 8.4 | 922 (ported) | Source file |
|---|---|---|---|---|---|---|---|
| 1 | dmAdvHciHandler | no DM_TRACE_INFO1 "HCI_LE_ADV_ENABLE_CMD_CMPL_CBACK_EVT: state: %d" (line 327); log only | 0x4ba4b0 | 0x4be688 | 0x4be6ac | 0x4ce30c | dm_adv (bar if) |
| 2 | attsIndConnCback | no connId-0 check in the DM_CONN_CLOSE_IND bearer loop (WARN "Invalid pCcb->connId in AttsIndClear: %d", line 277, return); old C would index ccb[-1] | 0x533a40 | 0x539034 | 0x539058 | 0x54d73c | atts_ind variant (bar ig) |
| 3 | attcConnCback | no connId-0 check in the slot loop (WARN "Invalid pCcb->connId in attcReqClear: %d", line 610, return); old C would index the client record at connId-1 | 0x53135a | 0x53694e | 0x536972 | 0x54789a | display_ble_attc_conn_53135a_20261017.c (bar iq) |
| 4 | AppDbFindByAddr | record match does not test the valid byte +0x30 (stock 7.14/8.4 require +0x2f and +0x30; 6.10 only +0x2f, so 6.10 matches our C) | n/a (matches) | 0x47c690 | 0x47c6b4 | 0x482c04 | display_ble_pair_remove.c audio_ble_pair_record_by_mac (bar io) |
| 5 | dmAdvActConfig | no DM_TRACE_INFO1 "dmAdvActConfig: state: %d" (line 111) at entry and no DM_TRACE_WARN0 "DmAdvConfig during directed advertising!" (line 119) on the directed reject; log only, logic matches | 0x4b9ac0 | 0x4bdc98 | 0x4bdcbc | 0x4cd7c4 | display_ble_dm_adv_msg_4ba6ac.c (bar ix) |
| 6 | Vendored Cordio AppHandler, DmConnLocalRpa, DmConnPeerRpa, DmConnSetIdle, dmConnCcbAlloc, dmConnCcbByBdAddr, dmConnCcbByHandle, dmConnCcbDealloc, dmConnCmplStates, dmConnUpdExecute | log line numbers follow the upstream Cordio text, not stock (stock/ours: 219/213, 1702/1705, 1681/1683, 1757/1759, 190,196/187,193, 266/263, 239/236, 212/209, 155/152, 625/617); dmConnUpdExecute also has no "Invalid action set" log (stock line 633). Log only. Decision (Kalani, Dec 9 07:45): vendored trees stay pristine, upstream text kept, nothing applied | not audited | not audited | not audited | same offsets in 922 and 1010 stock; not ported (kept upstream) | vendored Cordio (app_main.c, dm_conn.c) |
| 7 | dashboard_page_event_handler (2.2.10.10 only) | foreground 0x111 (brightness app) still dims the dashboard: no `foregroundID != 0x111` test before the darken; stock 2.2.9.22 has none either (0x4ab84e), so 6.10..922 match our C and only our 1010 build differs | n/a (matches) | n/a (matches) | n/a (matches) | n/a (stock 922 matches); stock 1010 0x4acb8a; the next version has it (commit 4b05563f1) | app/a-16-dashboard/dashboard_handlers.c dashboard_page_event_handler_49e144 |
| 8 | Async_GraphicsDev_Deinit_Force | clear-screen error log uses the text with a period ("...CLEAR_SCREEN_COMMAND.\r\n", the display-manager line-305 text); stock prints it without the period, in the long and the [task.displaydrvmgr] short form; log only | 0x4743e0 | 0x474c2c | 0x474c50 | 0x47a130 (fixed Dec 10 05:20 for 922/1010/230/232) | app/deinit-force/display_deinit_force_47432c.c audio_wear_child_47432c |
| 9 | APP_PbTxEncodeEvenAICommResp | encode-failure log uses "Encoding failed: %s\n" (the text of the other pb_service_even_ai.c encoders); stock prints "Encoding failed: %s" without the newline, long and [pb.evenai] short form; log only | 0x4e539e | 0x4e9e4e | 0x4e9e72 | 0x4f8562 (fixed Dec 10 05:35 for 922/1010/230/232) | app/even-ai/even_ai_common_response_4e5338.c audio_even_ai_encode_common |
| 10 | pt_cmd_1A_handler | audio-retry logs "audio data transf failed, seeking back in cache" / "Cannot seek before cache start, reset to beginning" use the 6.10 lines 1664 / 1670 (0x680 / 0x686); stock 7.14 and 8.4 use 1659 / 1665 like 922 (our gate starts at 2.2.9.22); log only | n/a (matches) | 0x576e7e / 0x576ed6 | 0x576ea2 / 0x576efa | 0x58a256 / 0x58a2ae (matches) | app/a-56-pt-protocol/pt_procsr_mic.c |
| 11 | terminal_request_display (pre-2.3.0.24 arm) | inlined RequestDisplayReflash log "REQUEST_DISPLAY_REFLASH applictionID = %d,length = %d" uses line 121; stock 7.14 and 8.4 use 124 like 922 (our gate starts at 2.2.9.22; display_master_requests.c already gates 124 from 2.2.7.14); log only | n/a (matches) | 0x464fae | 0x464fca | 0x46a45a (matches) | drivers/display/terminal-request/terminal_request_display.c |
| 12 | Registry page contexts Conversate 0x0b, gray screen 0x10f, production test 0x10b | our objects are 8 bytes ("observed minimum"); stock contexts are 28 bytes with +0x14..+0x17 bytes (Conversate 00 00 00 01, gray / production 00 00 64 01) and a +0x18 page event handler; the page manager copies 28 bytes, so it reads past our objects (garbage handler word). Stock handlers per version below the table | 0x200004d8 / 0x20003080 / 0x200030a0 | 0x200004d8 / 0x20003080 / 0x200030a0 | 0x200004d8 / 0x20003434 / 0x20003454 | 32-byte contexts, Dec 10 07:56 CST | app/conversate-ui/conversate_ui_callback_ram_20261016.c, system/test-screen/test_screen_registry_context_min.c |
| 13 | nvdb load / migrate function table (nvdbAdvMagicLoadAndMigrate, _nvdbUpdataBuzzer, _nvdbUpdataMac, _nvdbUpdataProdMd, _nvdbUpdataSensorCaldata, nvdbSensorCaldataAgLoadAndMigrate, _nvdbUpdataSysDt) | stock keeps a 7-entry pointer table in .rodata; our builds have no such table (the bodies are in storage/nvdb/service_nvdb_*.c, and the ones with no caller are not linked). Stock has no reader: no literal, MOVW/MOVT, BL or other pointer reaches it; the neighbouring literals (table -8 / -4, +0x1c) belong to the objects before and after it. No behaviour difference; not ported (keeping it would need a reference stock does not have, or a linker change) | 0x78f514 | 0x797bac | 0x799344 | n/a (same: stock 0x7b98bc has no reader; not ported) | storage/nvdb/service_nvdb_*.c |
- Item 7 is fixed in our 1010 build (Dec 10 03:55 CST, post-tag fix with object gate; see "Post-tag fixes" in the newest version's PROGRESS.md).
- Item 8 is fixed in our 922, 1010, 230 and 232 builds (Dec 10 05:20 CST, post-tag fix with object gate; see "Post-tag fixes" in 2.3.2.14 PROGRESS.md). 8.4/7.14/6.10 unchanged.
- Item 9 is fixed in our 922, 1010, 230 and 232 builds (Dec 10 05:35 CST, post-tag fix with object gate; see "Post-tag fixes" in 2.3.2.14 PROGRESS.md). 8.4/7.14/6.10 unchanged.
- Items 10 and 11 (found Dec 10 06:25 CST by the per-version log check with the new stock tables, scratch/logchk2.2.8.4-k.txt / logchk2.2.7.14-k.txt) affect only our 7.14 and 8.4 builds; not fixed (old builds stay byte-identical).
- Item 12 (found Dec 10 07:40 CST with scratch/oldctx.py on the stock 6.10 / 7.14 / 8.4 images; output in
  build/ws-app-20261122/v230214/scratch/oldctx-*.out): the other old contexts are 28 bytes in ours and stock. Fixed
  for 922 / 1010 / 230 / 232 (contexts 32 bytes; see "Post-tag fixes" in 2.3.2.14 PROGRESS.md); 8.4/7.14/6.10 unchanged.
  Stock +0x18 handlers (Conversate / gray / production):
  - 2.2.6.10: 0x5b05d0 / 0x5cf67a / 0x5cf7ee
  - 2.2.7.14: 0x5b694c / 0x5d59f6 / 0x5d5b6a
  - 2.2.8.4: 0x5b6984 / 0x5d5a2e / 0x5d5ba2
- Item 13 (checked Dec 10 09:40 CST, read-only; no build change in any version). Table address and its only
  nearby literals (both belong to the neighbouring objects):
  - 2.2.6.10: table 0x78f514; literals 0x4abc50 / 0x4abc58 (table -8 / -4), 0x5355a4 (table +0x1c)
  - 2.2.7.14: table 0x797bac; literals 0x4ad964 / 0x4ad96c (table -8 / -4), 0x53ae94 (table +0x1c)
  - 2.2.8.4: table 0x799344; literals 0x4ad988 / 0x4ad990 (table -8 / -4), 0x53aeb8 (table +0x1c)
  - 2.2.9.22: table 0x7b98bc; table -8 / -4 loaded by ui_onboarding_main_view_create, +0x1c by audio_ble_profile_handler_init
  - 2.2.10.10: table 0x7bd9bc; literals 0x4bece0 / 0x4bece8 (table -8 / -4), 0x54df48 (table +0x1c)
  - 2.3.0.24: table 0x7c83d8; literals 0x4bfd1c / 0x4bfd24 (table -8 / -4), 0x5512dc (table +0x1c)
  - 2.3.2.14: table 0x7f061c; literals 0x4bcb84 / 0x4bcb8c (table -8 / -4), 0x557e70 (table +0x1c)
  In every version, no BL / B.W reaches any of the 7 functions and no other word points at them. The nvdb init
  data are not copied to RAM (checked 2.2.9.22 and 2.3.2.14).
  - 2.2.9.22: SVC_NvdbUpdataAll 0x525c20 walks a separate 12-byte-record table (9 records, via literal 0x525fb0).
- Cordio vendor TUs built by include (hci_evt.c via source_linked_decoders.c) have WSF_TRACE_ENABLED off, so the stock WSF trace arms (e.g. hciEvtProcessMsg "cte req failed....", line 2831) are missing in 8.4/7.14/6.10 too (found Dec 8 12:40). 922 ported in bar js; old versions unchanged.

## Strong rows for Kalani (functions.tsv 2.2.9.22, NOT edited; evidence per row)
Rows marked Strong (col 9) that disagree with the stock 2.2.9.22 image. Line numbers are functions.tsv lines.
1. L3021 bleDelayedStartCback 0x4BB476 -> 0x4CBC7E (changed 0.471). 922 0x4cbc7e is the ble_diag session-begin helper
   (IRQ lock 0x484f00, RAM 0x200048e8, calls 0x4cba08); its callers are ble_diag paths (0x4cbd60, 0x4cbe10, 0x4cbf14,
   0x4cbfc6). Real bleDelayedStartCback is not at this address (the 922 one posts 0xc3, see D1d-2).
2. L3027 GPIO0_607F_IRQHandler 0x4BC2C0 -> 0x4CBFC0 (changed 0.522). 922 0x4cbfc0 logs
   "[bt.recov][RECOV] begin src=manual drop=%d" (ble_diag manual recovery, called from _bleCommProcMsg 0x4c8ba0).
3. L3028 APP_BleAddressGet 0x4BC2EC -> 0x4CC64A (changed 0.571). 922 0x4cc64a reads 0x200760a4 and is called only from
   _bleSlaveProcMsg 0x472ada as ble_diag_conn_params_get(1) right before ble_diag_link_close.
4. L3029 appBleStart 0x4BC2FC -> 0x4CCB48 (changed 0.513). Confidence is actually "Inferred", not Strong (listed for
   completeness). 922 0x4ccb48 is a ble_diag helper (0x4cba56 link lookup, IRQ lock, RAM 0x20075264, 0x4cba1e),
   called from 0x54b30a.
5. L82 audio_log_policy_get_43d0da 0x43D0DA -> 0x43D74E: should be 0x0043D75A. 8.4 0x43d0da ldrb [0x20004914] (flags
   byte 0x20004913 + 1); 922 0x43d74e ldrb [0x20004d84] is the flags getter (already row 81), 0x43d75a ldrb
   [0x20004d85] is the policy getter. Exactly one BL caller in each image, in the log formatter (0x43cbc8 / 0x43ccf6).
6. L1363 APP_BleSlaveWaitSecurityRequestEvt 0x46F814 -> 0x4747CC: should be 0x474688. 922 0x474688 loads the
   'APP_BleSlaveWaitSecurityRequestEvt' function string (L2 1496 log); 0x4747cc loads 'APP_BleEncOnSmpFail'.
7. L8522 main 0x5D43D2 "removed": 922 main is the new body at 0x55955e (delay 200, init table, ">>> SYSTEM BOOT START <<<"
   L4 253, startup_reason_printf 0x55916c, 259/260/261 logs, task_vote_init 0x47155e, kernel start). remap.tsv L271
   (review row, not Strong) pairs 8.4 main with 0x5cb848, which is conversate_tag_auto_pop_check (functions.tsv L7322).
8. L7074 common_exit_prompt_show 0x590A86 -> 0x5A3B30: should be 0x005A3BF0. 922 0x5a3b30 is a new fade-out helper
   (C: common_exit_fade_out_5a3b30); 0x5a3bf0 is the show (8.4 body + lines 100/104; C:
   audio_conversate_ui_message_send_58bfb2). Row is Strong, so not edited.
9. L3924 evenhub_SendMenuStartup_cmd 0x4DE944 -> 0x4EB6E4: should be 0x004EB5F2. 922 0x4eb6e4 loads the function
   string 'evenhub_SendMenuItemClick_cmd' (new; cmd 0x15, which 0x18, line 247); 0x4eb5f2 loads
   'evenhub_SendMenuStartup_cmd' (line 216, was 0xd2). Row is Strong, so not edited.
10. (E3a) wrong 922 starts on Strong rows: L3934 evenhub_data_parser 0x004ECE3E -> 0x004EC2E0 (push at 0x4ec2e0, one
  function to 0x4edcb8; 0x4ece3e is mid-function); L2266 evenhub_ui_reflash_event_handler 0x004A424E -> 0x004A3EF8
  (0x4a3eb0 is the new deferred-ack helper); L3936 common_image_create 0x004EDEFC -> 0x004EDCEA; L3980
  evenhub_container_find_node_by_id is not removed, it is at 0x004F3D8A (log "evenhub_container_find_node_by_id:
  manager_ctx is NULL..." line 158), so L3981 evenhub_page_event_handler -> 0x004F3D8A is wrong too.
  Also (E3e) L3984 evenhub_ui_event_handler 0x004F4648 -> should be 0x004F4608 (stmdb at 0x4f4608; 0x4f4648 is inside
  the DISPLAY_STARTUP branch). Strong, so not edited.

### 2026-12-08 16:26 CST: _Scanf (bar sc1)
- The changed-todo row _Scanf 0x4D5E80 (2574) -> 0x4E1F88 (1230) is mis-bounded on both sides: 0x4E1F88 is
  inside the float-conversion path. The real functions are 8.4 0x4D5DB4..0x4D688E and 922 0x4E197C..0x4E2456,
  both 2778 bytes (stmdb {r3-fp,lr} prologue right after scan_unget_char in each image).
- ndiff of the two full bodies: identical except one PC-relative literal word (0x4d6878 / 0x4e2440). All 41
  bl sites hit 14 distinct callees that map 1:1 through functions.tsv (scan_get_counted/char, scan_unget_char,
  getstr, strchr, isalpha, iar_locale, ring_locale_space, constraint_handler_call, dscale_core_regs,
  double_to_float, strtoull) plus two strto* entry chunks (8.4 0x547856/0x547ac0 = 922 0x559792/0x5599fc,
  byte-identical). Format dispatch is a cmp chain (no tbb/tbh), so the specifier set and the return paths are
  unchanged. No 922 variant: iar_scanf.c gets a header note only; reviewed row 0x004E1F88.
- Bar sc1: 2723/2723, 19 unresolved ok; ident DIFF set identical to ds7; sim DFU_SAME, HCI 924, adv 1,
  display 2, faults 0; old sims 3/3; old links SAME. Tracker: changed-done 548, changed-todo 0.

### 2026-12-08 16:35 CST: leftover tracker buckets (bar sc2)
- const-todo navigation_ui_create_break_exit_page 0x54D378 -> 0x55F704: mis-paired. 922 0x55f704 is the new
  navigation_ui_create_method_switch_exit_page (line 0x54c, ID_NAVIGATE_SWITCH_FAILED), already in
  navigation_ui_pages.c. 922 break_exit is 0x55f640; ndiff vs 8.4 shows only line 0x4fb -> 0x540, already
  G2_FW_SINCE. Reviewed row 0x0055F704.
- const-noC menu_builtin_app_info_get 0x4607F4 -> 0x463B64: only the row stride (movs #52 -> #72); field offsets
  unchanged. Covered by the 922 g2_menu_page_item_t size (0x48) and the 5-word tail on g2_menu_builtin_apps.
  Reviewed row 0x00463B64.
- remap-noC (4):
  - dmAdvActSetData 0x4cda7c, dmAdvActStart 0x4cdc0c, dmAdvActStop 0x4cdec8 (generic vendor code, hand-written
    C in display_ble_dm_adv_msg_4ba6ac.c): stock has DM_TRACE_INFO1 "state" traces (lines 143 / 170 / 200)
    and DM_TRACE_WARN0 directed-advertising rejects (178 / 208), each with the level-1 compact arm. Our C had
    none of them. Added for 922 only, like dmAdvActConfig: the cfg_ trace helpers are now generic
    (adv_trace_state / adv_trace_directed). Start and Stop take the stock order on 922: trace, state check,
    directed check + WARN, then body. The old-version bodies are unchanged. Checked in the sc2 ELF: line
    immediates 143/170/178/200/208, branch structure the same as stock, and the openCFW recovery disarm kept
    after HciLeSetAdvEnableCmd(1). The table 0x7871a8 confirms all three addresses plus the three bx lr stubs
    0x4ce16c/e/0x4ce170.
  - teleprompt_data_recv_handler 0x5a19ec: already fully ported in teleprompt.c (0xf54, scroll sync 8, new
    0xa9 -> event 10, lines 0xd0/0xe0). Added a 922 address cite.
- removed-noC (60), checked with rmscan.py (normalised 8.4 body searched across the whole 922 image), rmstr.py
  (strings/callees of anonymous rows) and a by-name C call scan with #if context:
  - 6 not removed, same body at a new 922 address, and our C builds them for 922: HUB_IMUFuncCloseHandler
    0x4b8534 (inside the mis-bounded HUB_IMUFuncOpenHandler row), thread_manager_kernel_start 0x4df822,
    teleprompt_action_lock 0x5a16c6 / unlock 0x5a1780 / activity_tick_update 0x5a192c / heartbeat_check
    0x5a1942 (added span 0x5a161c, already cited in teleprompt.c). Reviewed rows added for the five that had none.
  - 3 dmAdvActRemoveSet/ClearSets/SetRandAddr: bx lr stubs still in the 922 action table (0x4ce16c/e/0x4ce170);
    C keeps the stubs. Reviewed row 0x004CE16C (the other two already had rows).
  - 9 rewritten in 922 and already handled under version guards: ring_master_scan_start (= _bleMasterScanStart
    0x4ae154), startup_reason_printf (0x55916c), _write_file_version_header and compress_log_rotate_file (8.4
    bodies under !G2_FW_AT_LEAST, 922 bodies under G2_FW_AT_LEAST), semantic_emit_imu_event and
    DRV_IMUCheckHeadUpEvent (0x4b5cb8), Onboarding_ShowTouchTips (0x4bbab8), health_data_convert_highlight_from_pb
    (old-path calls only), teleprompt_action_app_exit (554f12a85). Reviewed row 0x004AE154.
  - 12 thin wrappers or stubs (2..40 B: threadBleMsgRx* x5, semantic_set_state_* x3, thread_input_terminate,
    input_touch_gesture_apply, input_buzzer_start/stop): their patterns recur many times in 922, so they can't
    be located uniquely. 922 inlines or folds them. The C helpers are pass-throughs, so calling them on the 922
    path does the same work.
  - 9 gone, with no C call on the 922 path: rubber_band_anim_complete_cb, trigger_rubber_band_effect,
    onboarding_menu_show/hide_with_animation, ui_onboarding_main_sub_004A87D8 / _004AAA4C,
    profileAnccConnCloseAdapter, am_hal_spotmgr_pcm0_7_init (no C reference at all), and prvCommand_teleprompt
    (named only in sources.json).
  - 21 anonymous FUN_/unnamed rows: 5 are fragments of functions present in both images (their strings are
    still referenced in 922 and carried by display_thread.c, ota_service_file_parse.c x2,
    conversate_bounce_play_58a680.c and terminal_command_5e9390.c). 1 starts mid-function. 15 have no strings,
    no calls and no C reference by address.
  - The 9 gone rows and the 21 anonymous rows are cited here only, with no reviewed rows. They have no 922
    address, and reviewed.tsv is keyed by 922 address: an 8.4 address would land on unrelated 922 code (6
    already collide with existing rows). The tracker therefore still prints removed-noC for them.
- Not in scope but listed: removed-todo 13 (lv_i18n_get_current_locale, mx25u25643g_read_data,
  threadBleMsgRxInit/Deinit, FUN_004ae884, HciDrvIntService, strtoll, _Stod, strtod,
  health_data_save_mult_highlight, attsProcMtuReq, teleprompt_page_event_handler, main). strtoll is in fact at
  922 0x5599fc (byte-identical entry chunk used by _Scanf), and main is the new 0x55955e (L8522 note above).
- Bar sc2: 2723/2723, 19 unresolved ok; ident DIFF set identical to sc1 (no new DIFF/NEW); sim DFU_SAME, HCI 924,
  adv 1, display 2, faults 0; old sims 3/3 (DFU_SAME, HCI 924, faults 0); old links byte-identical to sc1.
  Tracker: changed-done 548, changed-todo 0, changed-noC 0, remap-noC 0, removed-noC 53 (the 30 cited above
  plus the 23 covered by reviewed rows), const-todo 1 / const-noC 1 (both cited above;
  reviewed rows do not clear const rows: the tracker wants a matching G2_FW_SINCE pair, and the rows' pairs
  are a mis-pair and a stride).

## v2.2.9.22 tag notes: functions the simulator cannot exercise (draft)
The Renode bar boots the image and checks the DFU version-mismatch path, the HCI exchange with the EM9305
model, advertising, two display frames and faults. Everything below is outside that run. It is verified by
disassembly / ndiff against stock 922 and by per-instruction checks of the built objects, not by execution.
- External NOR (MSPI): the 922 multi-chip support (MX25U25643G / GD25LE256H chip-type probe, JEDEC id
  dispatch, per-chip timing scan and log lines in drv_mx25u25643g.c / mx25u_mspi_init.c) and every FAL/EFS
  read/write/erase above it. The sim has no NOR model, so the GD25LE256H branch is never taken.
- OTA: flash writes and erase of the received image, OTA_ReceivePacket sync-id save and _otaRxNextPacketTimeout
  error sync id, ota_accepted_rx_mark, the EFS export/cancel paths and the post-OTA log rotate. The bar only
  reaches the DFU version-mismatch handoff (DFU_SAME), not a real transfer.
- Touch (CY8C4046FNI over I2C + GPIO 27 IRQ): INP_HardwareInit startup gesture-config correction (read terminal
  mode, write the long-press threshold, read back and verify), INP_CheckPendingTouchEvent (GPIO 27 low after init),
  touch firmware update check, CLICK_THEN_LONG_PRESS (event 17) and every gesture/long-press consumer
  (onboarding, menu, teleprompt, prvCommand_tp ring threshold push).
- IMU (ICM45608) and sensor hub: DRV_IMUCheckHeadUpEvent / CheckCompassEvent, HUB_IMUCalibParaInit NVDB read and
  calibration logs, HUB_IMUFuncOpen/CloseHandler, head-up / semantic motion events, the dropped IMU event path.
- Buzzer, ALS, battery / charger (npmx, DEV_BatInfoLogPoll), case and ring battery messages.
- BLE with a real peer: private-address resolution and the new appSlaveCb resolve token, DLE / connection
  parameter fast-slow modes, GATT discovery failures, ATT connId-0 rejects, SMP/bond DB dumps and NVM slot
  repair, dense reconnect / scan-start failure (_bleMasterScanStart), ring scan and ring traffic (0x89 ack),
  peer tile sync between two glasses, and the dm advertising state traces (trace-only).
- Phone-app sessions: conversate, Even AI (empty-ASK drop, reflash), teleprompt (data recv incl. 0xa9 mode
  switch, scroll mode menu, app-exit errCode), navigation (map, travel mode, method-switch exit page), health
  highlight sync (status byte, count cap 3), dashboard, evenhub pages, logger settings, menu configure and the
  menu framework (page init/tick/exit, inject, apply). The sim never opens these pages, and there is no stock
  922 reference run to compare frames against.
- Text and fonts: i18n string packs and font data are direct dumps of the stock image. The sim has no text
  readback.
- Not exercised but unchanged in behaviour: _Scanf (same engine as 8.4, relocated callees).

### 2026-12-08 16:57 CST: the 13 removed-todo rows (bar sc3)
Checked like the removed-noC rows. The tools were rmscan.py (whole-image normalised search), subscan.py
(partial body or context), blto.py (BL call sites in either image) and the 922 RAM-init image (tp/raminit922_20000000.bin).
- Real gap 1, mx25u25643g_read_data (8.4 0x471144): gone in 922 (no string, no callers). Every 8.4 user calls
  norflash_quad_read 0x476c14 in 922 instead: _flashDBRead 0x5582c4, _fileRawDataParse readback 0x449914,
  prvCommand_file2xip verify 0x598410, and the XIP OTA backend read slot (RAM-init 0x20003750 =
  {.., 0x476c15, 0x476365, 0x476109}). These rows were classed "moved" because ndiff normalises callee
  addresses, so the callee swap was hidden. Ported for 922: fal-norflash-read.c, ota_service_file_parse.c,
  prvCommand_filesystem_xip.c and ota_efs_data.c call norflash_quad_read_471020 (same 0 = ok contract). The
  sc3 922 ELF no longer links g2_norflash_read_lower_4709c8.
- Real gap 2 (trace only), attsProcMtuReq (8.4 0x571AF0): 922 body 0x58650c (after attsPermissions). ndiff:
  only the level-1 compact arm on the "features" trace (0x04400000). Ported for 922 in attsProcMtuReq_56c6fc.c
  (ATTS_L1_COMPACT in the level-1 arm of G2_WSF_TRACE; no-op before 922). Checked in the ELF:
  compress_log_rate_allow + compressed_log_output in that arm.
- Moved, same body, C already right: threadBleMsgRxInit / Deinit (0x47d03c / 0x47d068, RAM-init 0x20004780),
  FUN_004ae884 case SoC getter (0x4bdd64), HciDrvIntService (0x4c68a4), strtoll (0x5599fc), _Stod / strtod
  (0x55b994 / 0x55b998).
- Rewritten in 922 and already ported: health_data_save_mult_highlight (922 0x5141fc),
  teleprompt_page_event_handler (0x5a1b3e), main (0x55955e).
- Gone, not called on the 922 path: lv_i18n_get_current_locale (8.4 0x4604AA). Its only caller
  display_language_index is reached from the 8.4 Menu_ui_event_handler path, which is under
  !G2_FW_AT_LEAST(2,2,9,22) in menu_page_ui.c. The sc3 922 ELF does not link display_language_index. It is
  cited here only (no 922 address), so the tracker keeps it as removed-todo 1.
- Reviewed rows added for the other 12 (keyed by their 922 address; mx25u25643g_read_data uses the
  replacement 0x476c14).
- Bar sc3: 2723/2723, 19 unresolved ok; ident DIFF set identical to sc2; sim DFU_SAME, HCI 924, adv 1,
  display 2, faults 0; old sims 3/3; old links byte-identical to sc2. Tracker: changed-done 548,
  removed-handled 113, removed-todo 1 (cited), removed-noC 53 (cited), const-todo 1 / const-noC 1 (cited).

## Post-tag fixes (after v2.2.9.22; the tag is not moved)

### 2026-12-08 17:20 CST: callee-aware audit of the 8.4 -> 922 moved rows (bar pt1)
- Tool: build/vdiff/calleelib.py (now also run by track4.py). For each moved / unchanged / moved-ref row
  (8454 rows), it collects the ordered BL / B.W targets and the code pointers loaded from literal pools in
  both bodies, maps each 8.4 target to 922 (functions.tsv start, same-size row offset, else addrmap anchor),
  aligns the two lists and flags every disagreement. ndiff normalises callee addresses, so these swaps
  were invisible to the "moved" class.
- 1084 rows flagged, 2878 flags, 46 distinct (old target, new target) pairs. Each pair was checked against
  the stock bodies and the C, and recorded in the new g2/symbols/versions/2.2.9.22/callee_pairs.tsv:
  - 2737 flags are compress_log_output: its 922 body is 0x43cff4 (already in compressed.c);
    functions.tsv pairs it with the urgent variant 0x43d090.
  - 32 pairs: tracker mispairs (the callee's functions.tsv 922 start is wrong or mid-function, or a
    gap-match row). The real 922 callee was already ported or reviewed.
  - 5 pairs: same body, relocated (2-byte thunks, start off by 2).
  - 2 pairs: data decoded as BL (md5 constants, IMU table).
  - 2 pairs: already gated (shell_task CLI registration).
  - Real gaps, fixed now (rows below).
- Fix 1, even_ai_stream_init_from_service (922 0x4f883c, "moved"): 922 calls the two text_stream getters
  the other way round. 0x4f88c4 calls 0x56bb2c (+16) into start_len, and 0x4f88cc calls 0x56bb20 (+12)
  into shown_len; 8.4 0x4ea1d4 / 0x4ea1dc have current (+12) then pending (+16). The getter bodies and the
  other 15 call sites are unchanged. Ported 922-gated in ui_even_ai_stream.c.
- Fix 2, onboarding completed callbacks (ui_onboarding_main_page.c, 922-gated). The 922 callbacks
  0x4b9eba / 0x4b9ee4 / 0x4b9f34 / 0x4b9f54 and the tile view 0x4bbe48 were ported earlier but were never
  wired from the moved callers. Those callers still used the older callbacks, which replay keys through
  004A97EA and skip the 922 pending-request start.
  - 004A8A24 (922 0x4ba0d6): done cb 0x4b9ee4.
  - Tile scroll 004A8B30 (922 0x4ba1da, called from 004A8B90 0x4ba238): done cb 0x4b9eba.
  - 004A96DC (922 0x4bae34): 0x4b9f34 (mode 1) / 0x4b9f54.
  - 004AAB4C (922 0x4bbede): onboarding_tileview_show_4bbe48, then onboarding_fade_in_default_4bad82
    (done cb 0x4b9f10).
  - Every 922 load of these callbacks was listed by a pool scan of 0x4b9000..0x4bd000; the other loads are
    in rows already ported in ui_onboarding_main_menu.c.
- Orphan check: 922-only global functions that are in the 922 objects but not the 922 ELF. After the fixes
  there are 17, and every one is inlined at its only (same-file) caller.
- Bar pt1: 2723/2723, 19 unresolved ok; ident SAMEDIFF vs base246 (old objects unchanged); 922 sim
  DFU_SAME, HCI 924, faults 0; old sims 3/3; old links byte-identical to sc3; 922 binary changes vs the tag
  (intended). Tracker: callee-ok 1084, callee-todo 0; other buckets as at the tag (removed-handled 115 /
  removed-noC 51 because the new ELF links the onboarding helpers).
- Note (17:38 CST): with the 922 callbacks wired, the pre-922 onboarding chain (004A9EDC ProcessStart,
  004AA270, 004A97EA key replay, the old done callbacks; about 4 KB) has no 922 caller left and is no longer
  linked into the 922 image. 922 uses Onboarding_ProcessStart_4bb6e0 instead. Older builds are unchanged.

### 2026-12-09 07:09 CST: schedule skip for a cleared target (bar t56; new 922 reference t56)
- Stock 922 _masterScheduleConnectWithRetryFlag (0x4b2c60; 2.2.10.10 0x4b4b30) first compares the target
  address (0x200003c4) with six 0xff bytes (ROM 0x7b6928, memcmp 0x47cebc). If the target is cleared
  (unpaired) it logs "[RECONN] schedule skipped: target cleared (unpaired)" (level 2, line 3300 / 3858,
  compact 0x08000000) and returns before cancel_retry, connect_state = 2 and the delayed connect event.
  Ours (audio_ble_master_schedule_connect, display_ble_master_connect_children.c) had no check. Ported,
  gated G2_FW_AT_LEAST(2,2,9,22); the 2.2.10.10 build gets the same code with line 3858.
- Bar t56 (BARDONE 07:09, log build/ws-app-20261122/v221010/bar-t56.log): 2723/2723, 19 unresolved ok; ident
  SAMEDIFF; old builds v2.2.8.4 / v2.2.7.14 / v2.2.6.10 byte-identical to t55; 922 sim match RC=0, DFU_SAME,
  faults 0; 1010 build+link rc=0 (3827724 bytes), paired match RC=0, DFU_SAME, faults 0. The 922 binary
  changes vs t55 (intended). New 922 reference: t56 (v221010/bin922-t56.bin, elf922-t56.elf).
- Whole-function diff t55 -> t56 (v221010/elfdiff.py: every FUNC symbol, addresses, pool words and movw/movt
  address halves masked; output v221010/elfdiff922-t56.out): 3 of 9865 functions differ.
  - audio_ble_master_schedule_connect: the new memcmp + log + early return (intended; matches stock 0x4b2c60).
  - audio_hub_semantic_motion_period_4a4ec0, xPortIsInsideInterrupt: one trailing 2-byte alignment pad
    dropped (layout shift); instructions unchanged.
  - New data: schedule_cleared_target (6 x 0xff), schedule_function ("_masterScheduleConnectWithRetryFlag").

### 2026-12-09 07:21 CST: record[8] getter reads the connect state (bar t57; new 922 reference t57)
- Stock 922 0x4b27d6 (ldrb 0x20077301) feeds record[8] in the slave message path; 0x20077301 is the master
  connect / scene-connect pending byte that _masterScheduleConnectWithRetryFlag sets to 2 (0x4b2cc4) and
  cancel / reset-scene / try-reconnect write. Ours read a 922-only placeholder
  (audio_ble_master_ring_link_state_922) that nothing wrote, so record[8] was always 0. The getter in
  display_ble_slave_proc_msg.c now returns audio_ble_master_connect_state for every >= 2.2.9.22 build (the
  2.2.10.10 branch already did); the placeholder is removed.
- Bar t57 (BARDONE 07:21, log v221010/bar-t57.log): 2723/2723, 19 unresolved ok; ident SAMEDIFF; old builds
  byte-identical to t56; 922 sim match RC=0, DFU_SAME, faults 0; 1010 build+link rc=0 (3827724 bytes,
  unchanged), paired match RC=0, DFU_SAME, faults 0. New 922 reference: t57 (bin922-t57.bin, elf922-t57.elf).
- Function diff t56 -> t57: the masked diff (elfdiff922-t57.out) shows 0 instruction changes, as the fix is an
  address. Unmasked: the 922 binary differs in 91 bytes, all movw/movt halves of BSS addresses.
  - audio_ble_adv_message_preprocess 0x484f0e (inlined getter): movw r0, #0xa64c -> #0xa3d2, i.e.
    audio_ble_master_ring_link_state_922 (0x2009a64c) -> audio_ble_master_connect_state (0x2009a3d2).
  - The other 90 bytes in 63 functions (HCI core, SMP DB, WSF OS, discovery, L2CAP slave and so on) are the
    same BSS objects one slot lower now that the placeholder byte is gone; their instructions are unchanged.

### 2026-12-09 07:33 CST: held log-line mismatches (bar t58; new 922 reference t58)
- HUB_IMU (sensor_hub.c): stock 922 FuncOpen/Close log lines are 4 lower than ours. Gated
  G2_FW_SINCE(2,2,9,22, new, old): Open 440/452/454/461/463/469 -> 436/448/450/457/459/465; Close
  484/507/510/513/516 -> 480/503/506/509/512.
- Dashboard (dashboard_handlers.c, dashboard_page_event_handler_49e144): 906/908/924/1000 -> 950/952/968/1044
  for >= 2.2.9.22.
- INPM / DEV_ThreadInit (device_mgr.c, device_mgr_fn_004c6240): 145/149/153 -> 172/176/180 for >= 2.2.9.22;
  2.2.7.14 and older values kept under the existing inner gate.
- smpLogByteArray line 755: no change. In stock 922 0x585270 the 755 `if (pos)` block is dead (pos, r4, is
  reset to 0 at 0x5853f2 on every path into it); our compiler folds the same dead block. Explained, not a gap.
- SVC_CodecCheckAndUpgrade line 798 ("Failed to parse codec version"): no change. Dead in stock too: the parser
  0x590d46 fails only on NULL pointers and is only called with stack addresses. Explained, not a gap.
- Bar t58 (BARDONE 07:33, log v221010/bar-t58.log): 2723/2723, 19 unresolved ok; ident SAMEDIFF; old builds
  (2.2.8.4, 2.2.7.14, 2.2.6.10) byte-identical to t57; 922 sim match RC=0, DFU_SAME, faults 0; 1010 build+link
  rc=0 (3827724 bytes, unchanged), paired match RC=0, DFU_SAME, faults 0. New 922 reference: t58
  (bin922-t58.bin, elf922-t58.elf).
- Function diff t57 -> t58 (elfdiff922-t58.out): 4 functions changed, immediates only, same instruction sizes,
  no layout shift (22 bytes differ in the binary, same size 3817140): HUB_IMUFuncOpenHandler (6),
  HUB_IMUFuncCloseHandler (5), dashboard_page_event_handler_49e144 (4; mov.w #1000 -> movw #1044, both 32-bit),
  device_mgr_fn_004c6240 (3).

### 2026-12-09 07:42 CST: whole-image 922 log audit, conversate_ui_get_button_img line (bar t59; new 922 reference t59)
- Whole-image audit on t57 (v221010/auditlines.py, audit922-t57.out): 5991 stock log calls; 24 value mismatches.
  Classification:
  - Fixed here: conversate_ui_get_button_img "Invalid tag type: %d" was 44, stock 922 and 1010 are 46.
    conversate_tag_icon_get_5b0af6.c now uses G2_FW_SINCE(2,2,9,22, 46u, 0x2cu) (and includes
    g2_fw_version.h); older builds keep 44.
  - Fixed by t58: HUB_IMU, dashboard, DEV_ThreadInit (see the 07:33 entry).
  - Resolver subsets, not wrong (our call set is a subset of stock's for the same line values):
    CommonEventDataPacket, RequestDisplayReflash, SendInputEventToPeers, _MasterDisplayCmd_Listener,
    _rxSyncEventCallback (x2), _thread_notify_event_handler, dashboard_parse_data_package, getRunningAppID,
    health_data_save_single, ui_display_thread_handler.
  - DRV_IMUSetSensorParameters: __LINE__ passed as an argument, checker noise.
  - Vendored Cordio (AppHandler 219/213, DmConnLocalRpa 1702/1705, DmConnPeerRpa 1681/1683, DmConnSetIdle
    1757/1759, dmConnCcbAlloc 190,196/187,193, dmConnCcbByBdAddr 266/263, dmConnCcbByHandle 239/236,
    dmConnCcbDealloc 212/209, dmConnCmplStates 155/152, dmConnUpdExecute 625/617 plus no 633 "Invalid action
    set"; stock/ours). Same offsets in 922 and 1010 stock and present since the tag: our builds use the upstream
    Cordio text. Not changed; open for Kalani (edit vendored text vs keep upstream).
- Bar t59 (BARDONE 07:42, log v221010/bar-t59.log): 2723/2723, 19 unresolved ok; ident SAMEDIFF; old builds
  byte-identical to t58; 922 sim match RC=0, DFU_SAME, faults 0; 1010 build+link rc=0 (3827724 bytes),
  paired match RC=0, DFU_SAME, faults 0. New 922 reference: t59 (bin922-t59.bin, elf922-t59.elf).
- Function diff t58 -> t59 (elfdiff922-t59.out): 1 function, audio_conversate_tag_icon_get_5b0af6:
  movs r0, #44 -> movs r0, #46. 1 byte differs in the binary (size 3817140 unchanged).
