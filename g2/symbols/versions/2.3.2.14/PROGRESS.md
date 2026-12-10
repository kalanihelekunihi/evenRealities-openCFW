# 2.3.2.14 progress

## 2026-12-10 04:20 CST: setup
- Baseline: tag v2.3.0.24 (712031fc1, tag object e458ee237). Every old_* column is a 2.3.0.24 address. References:
  922 ref922-u42.bin, 1010 ref1010-u54.bin (both in v230024), 230 v230214/ref230-u55.bin (bar u55, the tag build,
  sha256 a782aab5249b6c06...).
- Stock inputs (read-only): SybilSight-webflasher dist/firmware-updates/source-files/2.3.2.14
  (ota_s200_firmware_ota.bin sha256 d6d29ec6a6d7..., per SHA256SUMS; app 3922604 bytes, crc32 ff86ca74).
  Release notes: customizable long-press shortcuts for G2 and R1; QuickNote (create and view notes on G2);
  background connection stability.
- Components vs the previous release: codec, EM9305, touch and box are byte-identical (same sha256); the bootloader
  (149755 -> 149760) and the main OTA image (3758720 -> 3922636; app 3758688 -> 3922604) changed.
- Symbols: g2/symbols/apollo_main-2.3.0.24.tsv, generated with apollo_version_diff.py --new-symbols from the folded
  1010 symbols (the run reproduces build/vdiff/2.3.0.24 byte for byte) and folded with v230214/fold230.py: the
  previous version's remap.tsv rows (51) and reviewed.tsv "removed row: found at" rows (75, size from the 1010 row,
  16 clipped at the next row): 125 corrections, 116 generated rows dropped, 9581 rows, 12 overlaps (11 shared tails
  already in the generated rows plus one remap row).
- Diff: g2/tools/apollo_version_diff.py --old-ota .../2.3.0.24/ota_s200_firmware_ota.bin --new-ota
  .../2.3.2.14/ota_s200_firmware_ota.bin --symbols g2/symbols/apollo_main-2.3.0.24.tsv --code-end 0x61BC2E (end of
  ambiq_get_path_buffers, the same anchor as 0x617686 in 1010) --out-dir build/vdiff/2.3.2.14.
  Code rows: unchanged 61, moved 8579, moved-ref 10, changed 538 (322,316 old bytes), changed-const 232, removed 155,
  added 209 bodies / 155,906 bytes; strings +946 / -98.
- Identity: g2_fw_version.h has the 2.3.2.14 branch (version string, git describe
  dev/v2.3.2:v2.3.2.14-0-g2eb039414425, build date Sep 29 2026, times 10:18:15 / 10:18:01 / 10:17:58). Still built
  from s200_ap510b_iar_git (377 embedded paths, no _iar one), so tools/build needs no change; the hci_evt.c path is
  92 bytes as before. Our first 2.3.2.14 build (qb-b1): 2738/2738, 19 unresolved ok, linked 3864288 bytes; version
  string 12 copies (11 in stock, same layout note as before), git describe 2, date 3, each time 1.
- Tracker: build/vdiff/2.3.2.14/track7.py (from track6.py by v230214/mk_track7.py; guard 2,3,2,14; chain 230 ->
  1010 -> 922 -> 8.4 -> 7.14). New from the start: a removed row credited only by a guarded file citing an old
  address is its own class, removed-heur, and is not done. Baseline (track7-a, no port yet): changed-todo 450,
  changed-noC 88, const-todo 211, const-noC 21, removed-todo 124, removed-noC 31, removed-heur 0, callee-todo 52,
  added 0/209 units (155,906 bytes).
- Largest changed rows: navigation_ui_reflash_page_handler (12144 -> 9536), FUN_00472088 (9256 -> 5340),
  FUN_004af5f4, evenhub_data_parser, FUN_004c8482 (5490 -> 3184), menu_inject_event (5052 -> 3752),
  navigation_data_handler, dashboard_async_update_data, _SyncScheduleManagerThreadHandler (3392 -> 4220).
  Largest added spans: 23316, 12716, 8640, 7104 and 7076 bytes (QuickNote and shortcuts, to be split).
- Bar script: build/ws-app-20261122/v230214/bar.sh (the v230024 bar plus: 230 bin vs ref230-u55, and the 2.3.2.14
  build, link and paired sims). Bar labels for this version are w1, w2, ...
- remap.tsv (111 rows, v230214/remap232.py + selremap232.py): candidates for changed rows with a size ratio outside
  0.8..1.25 or similarity < 0.6 and for removed rows, from a unique push-site prologue match (first 10 normalised
  instructions) or an identifier string loaded only inside one new function; the new span is extended over new
  boundaries while normalised similarity improves; accepted when equal instructions >= 0.6 of the longer body, the
  new start is not another row's moved/unchanged pairing, and no other row claims it. 41 re-pair changed rows (the
  diff paired a neighbour or a tail), 70 are removed rows that moved whole (ring task, device manager, AUD, GX8002,
  PCM recorder, teleprompt, conversate). 26 candidates rejected (scratch/remapsel-a.rej).
- With remap (track7-b): changed-todo 450, changed-noC 88, const-todo 211, const-noC 21, removed-todo 62,
  removed-noC 23, removed-remapped 70, removed-heur 0, callee-todo 52, added 0/132 units (115,726 bytes).
  triage.tsv (v230214/triage232.py): real 473, const 307, log 23, reloc 37 (840 rows).
- First layout leads (v230214/offvote232.py, aligned immediate-only differences): the universal-setting working
  record (kvUniversalSetting 20 -> 24 bytes, version 3 -> 6, CRC +0x12 -> +0x16, four new bytes +0x12..+0x15; the
  time-format and temperature records follow 4 bytes later), a navigation state struct (byte fields +0x0a..+0x0c
  move by 5, 11 functions), and onboarding / news / health widget halfword fields (+14).
- Bar w1 (04:17-04:27 CST, prev u55, log v230214/bar-w1.log, TOOLCHECK line first): 922 SAME AS REF u42; 1010 SAME
  AS REF u54; 230 SAME AS REF u55; 8.4/7.14/6.10 SAME; SAMEDIFF (identdiff empty, 48 NEWEMPTY); all build/link
  rc=0 (19 unresolved); 2.3.2.14 linked 3864288 bytes; paired sims RC=0, DFU_SAME, faults 0 for 922, 1010, 230 and
  2.3.2.14.

## 2026-12-10 04:45 CST: universal-setting record layout (kvUniversalSetting 24 bytes)

- kvUniversalSetting grows 20 -> 24 bytes, record version 3 -> 6, CRC span 0x12 -> 0x16. Four new
  bytes at +0x12..+0x15: shortcut_glasses_target (default 0), shortcut_glasses_application
  (default 1), shortcut_ring_application (default 0), shortcut_ring_display_off_enable (default 0).
  Evidence: 2.3.2.14 RAM-init default record (lz77 entry 0x7b58dc) `06 00 00 00 01 00 00 00 00 00 00 00
  ff ff ff ff ff ff 00 01 00 00 00 00`; default kv node at RAM 0x2000674c has length 0x18;
  SVC_KvdbWriteUniversalSetting 0x4e8dec / 0x4e8e00 / 0x4e8edc use 24-byte copies and strh +22.
- The working hand record (0x20076468) shifts every field after the kv record by 4: time-format
  record at +28 (getter 0x488eaa), temperature record at +40, CRCs at +22/+32/+44 (0x488942),
  sync packet 52 bytes (0x488ad2), compare adds memcmp(record+20, saved+18, 4) (0x488c98),
  sync receive rejects payload length != 52 with "invalid universal setting sync length: %u"
  (0x488d54), setting dispatch type 9 at record+0x1c (0x46cd60), gesture apptype (0x488f3c).
- New getters 0x48900e / 0x489014 / 0x48901a / 0x489020 (the last returns != 0); their callers in the
  shortcut subsystem are ported later.
- Expressed as G2_US_HI(off) = off + G2_FW_SINCE(2, 3, 2, 14, 4u, 0u) in include/g2_kvdb.h; track7
  treats a file using G2_US_HI as 2.3.2.14-guarded (same rule as G2_LIVE_HI for 2.3.0.24).
- callee_pairs.tsv: the six 3-instruction record getters 230 0x4882b2..0x4882d0 pair with 232
  0x488e92..0x488eba (tracker-pair; same accessor, time-format word +24 -> +28).
- Tracker track7-d: changed-todo 436, changed-done 16, callee-todo 42, callee-ok 10.

## 2026-12-10 05:00 CST: old-record load path check; log lines batch 1

- Load path of an older stored kvUniversalSetting (Kalani's check, 04:46): stock 2.3.2.14 _kvdbUpdataUniversalSetting
  0x4e8e00 zeroes a 24-byte buffer, reads the blob (a version-3 record fills 20 bytes; +20..+23 stay 0), logs
  version %d(%d) with 6 and crc 0x%x(0x%x) with the stored +22 halfword against the sealed default record, and when
  the CRCs differ and the stored version is below 6 calls SVC_KvdbWriteUniversalSetting 0x4e8edc on the default
  record (copy, version 6, CRC over 22 bytes, blob write of 24 bytes). No field migration: an older record is replaced
  by the defaults, including the shortcut bytes 0/1/0/0. A failed read (ret < 1) writes the defaults too. Earlier
  versions take the same path (single version < 6 test). Migration table 0x7a809c is the 2.3.0.24 table in the same
  order (10 entries), and SVC_KvdbRunMigrations / SVC_KvdbReadAll / SVC_KvdbInit / fdb_kv_get_blob are moved-only,
  so ReadAll reloads the 24-byte record after the rewrite. Our 841336830 port matches (objdump of our 2.3.2.14
  _kvdbUpdataUniversalSetting: memset 24, read 24, blt on ret < 1, cmp crc +22 / record +22, version <= 5 -> write).
  Verdict: already ported, no change.
- Log lines batch 1: logs/all230.txt and logs/all232.txt (scratch/stocklog.py, every elog_output call in the stock
  images) and scratch/logchk232.py on our build (scratch/ourlog.py). Before: 520 bad / 1468 good of 1998 resolved
  2.3.2.14 sites (2.3.0.24: 2 bad). edits/shiftlines.py wrapped 435 log-line expressions as
  G2_FW_SINCE(2, 3, 2, 14, NEWu, <230 expr>), new line = stock 232 line of the same (format, file) paired by sorted
  position; only log-call line arguments active for 230. After: 85 bad / 1903 good (+435 good, so every rewrite fixed
  exactly one site). Remaining 85: offset macros (DL / DCDH_L in the dashboard files), log-string tables
  (send_begin / user_response / mac_role), helpers taking a line parameter, and sites in functions with real changes.
- Tracker track7-e: changed-todo 435, changed-done 17, const-todo 160, const-done 54, const-noC 18, removed-todo 53,
  removed-heur 9 (heuristic-only: files that now carry a 2.3.2.14 guard; not counted as done), callee-todo 42.

## Post-tag fixes

Verified stock mismatches in our 2.2.9.22 / 2.2.10.10 / 2.3.0.24 builds found during the 2.3.2.14 port (standing
rule: own commit, own bar, new references; tags v2.2.9.22, v2.2.10.10 and v2.3.0.24 are not moved).

### 2026-12-10 05:20 CST: Async_GraphicsDev_Deinit_Force clear-screen error text (922 / 1010 / 230)

- Found by logchk 2.3.0.24 on the new stock tables (logs/all230.txt): our 431 site printed
  "Error - Failed to send ASYNC_DISPLAY_DEVICE_CLEAR_SCREEN_COMMAND.\r\n" (the line-305 display-manager text with the
  period); stock prints the text without the period. scratch/fnstrs.py (strings loaded inside the stock function)
  shows the no-period text and its [task.displaydrvmgr] short form in every stock image: 6.10 0x4743e0/0x474406,
  7.14 0x474c2c/0x474c52, 8.4 0x474c50/0x474c76, 922 0x47a130/0x47a156, 1010 0x47b3cc/0x47b3f2,
  230 0x47afd4/0x47affa, 232 0x47ac14/0x47ac3a.
- Fix (edits/e06.py): app/deinit-force/display_deinit_force_47432c.c uses the no-period texts under
  G2_FW_AT_LEAST(2, 2, 9, 22). 8.4 / 7.14 / 6.10 keep the period text and stay byte-identical (old-version list item 8).
- Object gate (scratch/objsha-*-w3/w4.txt): in each of the 922, 1010, 230 and 232 builds only
  display_deinit_force_47432c.c.o (and the composed g2-apollo-main.o) changed; its .text is the same size, the two
  rodata strings are 1 byte shorter. Bin gate: same sizes; 534-535 bytes differ, all address consequences of the two
  shorter strings: 3 movw string immediates in audio_wear_child_47432c, 2 in audio_display_manager_clear_473e2e, one
  entry each in the audio_wear_child_474100 messages / short_messages tables, and the 543-byte rodata run after
  clear_error (texts shifted by 1 then 2 bytes). logchk 2.3.0.24: 2 bad -> 1 bad.
- Bar w4 (05:12-05:19 CST, prev w3): 922 CHANGED VS REF u42, 1010 CHANGED VS REF u54, 230 CHANGED VS REF u55 (all
  expected, gate PASS); 8.4/7.14/6.10 SAME; identdiff 0, 48 NEWEMPTY; all build/link rc=0; 4 paired sims RC=0,
  DFU_SAME, faults 0.
- New references from w4 on: v230024/ref922-w4.bin (sha256 de2378265a9639ae...), v230024/ref1010-w4.bin
  (sha256 d0e9fa62590adae2...), v230214/ref230-w4.bin (sha256 6227c621b4d72b8d...). bar.sh compares against them; the
  earlier refs stay (ref922-u42, ref1010-u54, ref230-u55 = v2.3.0.24 tag build).

### 2026-12-10 05:35 CST: APP_PbTxEncodeEvenAICommResp "Encoding failed" text (922 / 1010 / 230)

- Found by the same logchk 2.3.0.24 run: our pb_service_even_ai.c line-899 site printed "Encoding failed: %s\n";
  stock prints "Encoding failed: %s" (no newline; the other pb_service_even_ai.c encoders use the newline text).
  scratch/fnstrs.py shows the no-newline text and its [pb.evenai] short form inside the stock function in every
  image: 6.10 0x4e539e/0x4e53d0, 7.14 0x4e9e4e/0x4e9e80, 8.4 0x4e9e72/0x4e9ea4, 922 0x4f8562/0x4f8594,
  1010 0x4fae06/0x4fae38, 230 0x4fc5a2/0x4fc5d4, 232 0x4fdac6/0x4fdaf8.
- Fix (edits/e07.py): app/even-ai/even_ai_common_response_4e5338.c uses the no-newline texts under
  G2_FW_AT_LEAST(2, 2, 9, 22) (and now includes g2_fw_version.h). 8.4 / 7.14 / 6.10 unchanged (old-version list item 9).
- Object gate (scratch/objsha-*-w4/w5.txt): in the 922, 1010, 230 and 232 builds only
  even_ai_common_response_4e5338.c.o (and the composed g2-apollo-main.o) changed. Bin gate: same sizes; the two
  shorter strings shift the rodata after them, so more bytes differ than for the w4 fix (230: 10423, 1010: 10110,
  922: 101797, 232: 10423). Classified against the FUNC symbols of each new ELF: every differing byte inside a
  function is a movw/movt immediate or a literal-pool word (230: 367 + 7, 1010: 368 + 7, 922: 2863 + 372,
  232: 367 + 7); all others are data/rodata. No other instruction differs. logchk 2.3.0.24: 1 bad -> 0 bad.
- Bar w5 (05:24-05:31 CST, prev w4): 922 / 1010 / 230 CHANGED VS REF w4 (expected, gate PASS); 8.4/7.14/6.10 SAME;
  identdiff 0, 48 NEWEMPTY; all build/link rc=0; 4 paired sims RC=0, DFU_SAME, faults 0.
- New references from w5 on: v230024/ref922-w5.bin (sha256 2c0c72ca9d730a9a...), v230024/ref1010-w5.bin
  (sha256 82e6e7e9d6326d57...), v230214/ref230-w5.bin (sha256 cbb9cacd018b6ebd...). The w4 refs are kept.

### 2026-12-10 06:10 CST: terminal content upsert session mismatch text (230)

- Found while checking the stock-log extraction (scratch/stocklog.py) for our two formats absent from stock
  2.3.2.14: the extraction was right for this site (230 0x6078f8 / 232 0x61efc0, line 411). Stock prints
  "... sync_active=%u sync=%lu" in both texts (230: 0x702e28 and [terminal.pb] 0x6fadf0; 232: 0x71e3bc / 0x7161f8);
  our C printed "sync_session=%lu". The logchk "not-in-stock" bucket hid it (not counted as bad).
- Fix (edits/e10.py): app/terminal-command/terminal_pb_msg_handler_230.c uses the stock texts. The file is
  G2_FW_AT_LEAST(2, 3, 0, 24) as a whole, so 922 / 1010 and older do not compile it (no old-version list item).
- Object gate (scratch/objsha-*-w6/w7.txt): only terminal_pb_msg_handler_230.c.o (and the composed g2-apollo-main.o)
  changed in the 230 and 232 builds; 922 / 1010 objects unchanged. The previous object was rebuilt from HEAD with the
  build's own argv (scratch/gate10/; the rebuilt current object reproduces the build's sha 5ddbf00f): .text and
  relocations identical (objdump -dr), only the two rodata strings are 8 bytes shorter each. The 230 bin is 16 bytes
  shorter (3864280 -> 3864264); all other differences are the resulting address shifts.
- Bar w7 (05:52-05:59 CST, prev w6): 922 / 1010 SAME AS REF w5, 230 CHANGED VS REF w5 (expected, gate PASS);
  8.4/7.14/6.10 SAME; identdiff 0, 48 NEWEMPTY; all build/link rc=0; 4 paired sims RC=0, DFU_SAME, faults 0.
- New 230 reference from w7 on: v230214/ref230-w7.bin (sha256 3f4fee7f7e10e9c4...); ref922-w5 / ref1010-w5 stay.
  logchk 2.3.0.24 (scratch/logchk230-j.txt): 0 bad / 1996 good / 0 not-in-stock.
- Stock-log extraction v2 (same check): the tracepoint "merge file list" site was a real extraction miss (line 518
  held in callee-saved r6 since 0x624c02, outside the 24-instruction window); one conversate_pb_msg_handler.c "%s"
  site loaded its format with adr; and one app_disc.c line-620 site was mis-attributed ("UUID128:" from a stale
  register; stock loads " " by adr). stocklog.py now traces registers back to the function's push and reads adr
  strings: 230 6803 -> 6804 sites (+2, 1 corrected), 232 7097 -> 7098 (+2, 1 corrected). The 6 elog calls still
  skipped per image pass a runtime format (a parameter or a stack buffer).

### 2026-12-10 06:25 CST: Calendar_ext_Widget_init fifo-failure log line 1264 (922 / 1010 / 230)

- Found once scratch/ourlog.py resolves pc-literal loads and ip/lr registers (06:30 version; 2.3.0.24 sites resolved
  1996 -> 2625, 2.3.2.14 1998 -> 2627) and stock tables exist for every version (scratch/stocklogx.py:
  logs/all610, all714, all84, all922, all1010; all230 / all232 from stocklog.py). Our "calendar_ext_fifo create
  failed" site used 0x4e8 (1256) in every build; stock is 1256 in 6.10 / 7.14 / 8.4 and 1264 in 922 (0x502d0c),
  1010 (0x5055b0), 230 (0x507ac4) and 232 (0x509650).
- Fix (edits/e12.py): ui/a-33-calendar-page/ui_calendar_page_ext.c uses G2_FW_SINCE(2, 2, 9, 22, 1264u, 0x4e8u).
  8.4 / 7.14 / 6.10 unchanged (they match stock; no old-version list item).
- Gate: objsha w7 -> w8: only ui_calendar_page_ext.c.o (and the composed g2-apollo-main.o) changed in the 922, 1010,
  230 and 232 builds. HEAD vs work-tree object (scratch/objgate.py; flags reconstructed, not byte-reproducing this
  object, so the bin gate decides): one instruction, mov.w r5, #1256 -> #1264, no section size change. Bin gate
  (scratch/bingate.py vs the previous refs): exactly 1 byte differs in each of 922 / 1010 / 230, the line immediate
  of Calendar_ext_Widget_init_4ef9a4 (mov.w r0, #1264 at 0x50cb60 / 0x50ee84 / 0x513308).
- Bar w8 (06:11-06:18 CST, prev w7): 922 CHANGED VS REF w5, 1010 CHANGED VS REF w5, 230 CHANGED VS REF w7 (all
  expected, gate PASS); 8.4/7.14/6.10 SAME; identdiff 0, 48 NEWEMPTY; all build/link rc=0; 4 paired sims RC=0,
  DFU_SAME, faults 0.
- New references from w8 on: v230024/ref922-w8.bin (sha256 5958ef2f175a043f...), v230024/ref1010-w8.bin
  (sha256 38b22f1932505df7...), v230214/ref230-w8.bin (sha256 9b64d3fabb8e265a...). Earlier refs kept.
- The same check, per version (scratch/logchk<ver>-k.txt): 922 9 bad, 1010 12, 230 12, 8.4 / 7.14 16, 6.10 13.
  Explained: vendored Cordio AppHandler / dm_conn.c lines (old-version item 6, Kalani's Dec 9 decision: vendored
  trees stay pristine); Deinit_Force and even-ai texts in 8.4 and older (items 8, 9); this calendar line (fixed
  here); AppSlaveProcDmMsg DLE lines in 1010 / 230 (next post-tag fix); two new 7.14 / 8.4-only items (10, 11 in
  2.2.9.22 PROGRESS.md).

### 2026-12-10 06:30 CST: AppSlaveProcDmMsg DLE log lines 1692 / 1695 / 1721 (1010 / 230)

- Found by the same per-version log check: our "remote feature: 0x%x,  DLE:0x%x", "Remote device support DLE" and
  "Remote device doesn't support DLE" sites used the 922 lines 1605 / 1608 / 1634 for every build from 922 on; stock
  1010 (0x4c7a88...), 230 (0x4c8968...) and 232 (0x4c57e0...) use 1692 / 1695 / 1721 (stock app_slave.c grew 87
  lines in 1010); 922 (0x4c595c...) keeps 1605 / 1608 / 1634.
- Fix (edits/e13.py): ble/a-19-app-ble/app_slave_product.c wraps the three lines in G2_FW_SINCE(2, 2, 10, 10, ...).
  922 and older unchanged (no old-version list item).
- Gate: objsha w8 -> w9: only app_slave_product.c.o (and the composed g2-apollo-main.o) changed in the 1010, 230 and
  232 builds; 922 objects unchanged. Bin gate (scratch/bingate.py vs ref1010-w8 / ref230-w8): same sizes, 5 bytes
  differ in each, all movw immediates inside AppSlaveProcDmMsg (0x504a40 in 230); 922 bin identical to ref922-w8.
- Bar w9 (06:20-06:27 CST, prev w8): 922 SAME AS REF w8, 1010 CHANGED VS REF w8, 230 CHANGED VS REF w8 (expected,
  gate PASS); 8.4/7.14/6.10 SAME; identdiff 0, 48 NEWEMPTY; all build/link rc=0; 4 paired sims RC=0, DFU_SAME,
  faults 0.
- New references from w9 on: v230024/ref1010-w9.bin (sha256 3065735023ce0327...), v230214/ref230-w9.bin
  (sha256 22f4d15950ac6b15...); ref922-w8 stays.

### 2026-12-10 07:35 CST: terminal_action_lock / terminal_action_unlock failure logs (230)

- Found while walking the credit232 log-unres rows: stock 230 terminal_action_lock 0x601e12 / terminal_action_unlock
  0x601ecc (232 0x6193fe / 0x6194b8, same code apart from the lines) log "terminal action mutex init failed" (level
  1, line 168, compact 0x04000000), "terminal action mutex acquire failed: %d" (175, compact 0x04400000 with the
  result) and "terminal action mutex release failed: %d" (186); 232 lines 171 / 178 / 189. Ours
  (drivers/peripherals/registry-ring/registry_ring_connect_mutex_5e438e.c) kept the 922 form (48 / 20 bytes, no logs)
  for 230 and 232. Return values unchanged (init failure 0, acquire failure 0, success 1).
- Fix (edits/e16.py): the 2.3.0.24 bodies under G2_FW_AT_LEAST(2, 3, 0, 24), lines G2_FW_SINCE(2, 3, 2, 14, ...).
  922 and older unchanged (stock 922 has no such logs; no old-version list item).
- Gate: scratch/objgate.py on the file: 6.10 / 9.22 / 10.10 objects reproduce and equal HEAD (0 text / reloc diff
  lines); 2.3.0.24 and 2.3.2.14 differ only in this object (the two wrappers grow, strings added). 230 logchk: good
  2620 (+3), bad 8 (vendored); 232 logchk good 2613 (+3).
- Bar w14 (07:24-07:32 CST, prev w13): 922 SAME AS REF w8, 1010 SAME AS REF w9, 230 CHANGED VS REF w9 (expected);
  8.4/7.14/6.10 SAME; identdiff 0, 48 NEWEMPTY; all build/link rc=0; 4 paired sims RC=0, DFU_SAME, faults 0.
- New reference from w14 on: v230214/ref230-w14.bin (sha256 ba3e69f79029bc0b...); ref922-w8 and ref1010-w9 stay.

### 2026-12-10 07:56 CST: registry page contexts are 32 bytes (922 / 1010 / 230; bar w15; new refs w15)

- Stock check (scratch/pagecfg.py 922 / 1010 / 230, init images unpacked by scratch/lz77init.py): every stock
  registry page context is 0x20 bytes (stride to the next context, e.g. 922 0x20003344 / 0x20003364 / 0x20003384;
  +0x1c name = 0 in the init image). Bytes +0..+0x17 equal ours for every context; +0x18 is each version's handler.
  Ours were short: 12 contexts of 28 bytes (g2_app_page_context_t, page_context_data.c; g2_ui_registry_context_t,
  display_data.c) and 3 "observed minimum" objects of 8 bytes (Conversate 0x0b, gray screen 0x10f, production
  test 0x10b). The page manager copies 32 bytes from each context in 922+, so it read past the short objects.
- Stock RAM of the three 8-byte contexts:
  - 2.2.9.22: Conversate 0x20000508, gray 0x20003794, production 0x200037b8
  - 2.2.10.10: Conversate 0x20000508, gray 0x20003794, production 0x200037b8
  - 2.3.0.24: Conversate 0x20000508, gray 0x20003ef0, production 0x20003f14
- Fix (edits/e17.py, e17b.py): from 2.2.9.22 on, the 28-byte types get +0x1c name (0) and the three 8-byte objects
  become full 32-byte contexts with the stock init bytes (Conversate +0x17 = 0x01; gray / production +0x16 = 0x64,
  +0x17 = 0x01). The +0x18 handler of these three stays 0 here (wired in its own commit). The Conversate object
  keeps its section (.g2_conversate_registry_context_200004d8, placed by the generic writable .g2_* rule in .data;
  nothing pins it). 8.4 and older unchanged (old-version item 12).
- Moved-address gate (scratch/movegate.py PRE POST; PRE = the w14 ELFs that equal ref922-w8 / ref1010-w9 /
  ref230-w14; POST = the w15 ELFs):
  - Map diff: exactly 15 size changes, all of them the contexts (12 x 28->32, 3 x 8->32; +120 bytes); every other
    .data / .dtcm_heap / .dtcm_bss symbol (922 1507, 1010 1524, 230 1526) moves by exactly the running total of
    growth before it (0 mismatches); .dtcm_heap and .dtcm_bss start +120; no other section changes.
  - Relocation check: .text / .itcm_text / .ARM.exidx same size; every differing literal word and MOVW/MOVT pair is
    an old moved-range address mapped to its new address (922 2781 words + 1265 pairs, 1010 2787 + 1319, 230 2788
    + 1323), 0 residual bytes, 0 stale pairs. Three pairs needed a far or shared MOVT
    (g2_log_transport_vformat_unbounded, layout2_deinit_5b96b4, _buzzerPlayVoice); one in-range constant is
    not an address (pt_cmd_1B_handler 0x20030120 = response bytes 20 01 03 20, unchanged). .data: after mapping,
    identical except the inserted context bytes (0 byte diffs). The region-table end words (dtcm_bss end) map too.
  - Output: v230214/scratch/movegate-922-w15.out, movegate-1010-w15.out, movegate-230-w15.out. After the build
    pagecfg shows all contexts 32 bytes and equal to stock except +0x18 (922 22, 1010 22, 230 23).
- Bar w15 (07:48-07:55 CST, prev w14): 922 / 1010 / 230 CHANGED vs refs (expected); 8.4/7.14/6.10 SAME; identdiff
  0, 48 NEWEMPTY; all build/link rc=0; 4 paired sims RC=0, DFU_SAME, faults 0.
- New references from w15 on: v230214/ref922-w15.bin (sha256 96c4a07b8e3c015c...), ref1010-w15.bin (a881bb04b75fb3d1...),
  ref230-w15.bin (aa873f89b8adbaf8...).

### 2026-12-10 08:12 CST: Conversate page context +0x18 handler (922 / 1010 / 230; bar w16; new refs w16)

- How stock reaches it: page_manager_container_event_cb calls the entry's +0x18 handler as
  handler(entry, page, code, event) at three sites after the three page selectors (each entry is the enqueued
  copy of the registry page context), and display_audio_queue calls the prior entry's +0x18 with code 0x42.
  - 2.2.9.22: container_event_cb 0x462300, +0x18 calls 0x462428 / 0x462442 / 0x46245e; handler 0x5c5a1c
  - 2.2.10.10: container_event_cb 0x462680, +0x18 calls 0x4627a8 / 0x4627c2 / 0x4627de; handler 0x5c8658
  - 2.3.0.24: container_event_cb 0x45def4, +0x18 calls 0x45e01c / 0x45e036 / 0x45e052; handler 0x5cb168
  The stock init images hold these handlers in the Conversate context +0x18 (scratch/pagecfg.py). Ours had
  conversate_page_event_handler_5b05d0 (already ported, 922 changes gated) but nothing referenced it, so it and
  its whole input path were not linked: Conversate pages never got page-manager events.
- Fix (edits/e18.py): from 2.2.9.22 on the Conversate context is a struct (24 init bytes, handler, name) with
  +0x18 = conversate_page_event_handler_5b05d0; other code still views it as bytes. 8.4 and older unchanged
  (old-version item 12).
- Gate (scratch/movegate2.py, symbol-mapped: w15 ELF vs the post-change ELF from the same tree as w16): every w15
  symbol matched (922 35354, 1010 35489, 230 35907; 0 lost, 0 size changes); after mapping literal words,
  MOVW/MOVT pairs, BL / B.W targets and self-relative region-table words, 0 residual bytes in symbols and gaps;
  the only intended data change is the context +0x18 word (0 -> handler). New: 58 symbols (5153 bytes; 1010
  5149), the handler and the 14 functions it reaches (conversate_input_event_handler_5b15e0, the list / menu /
  prep-note / tag-extend input handlers and scroll getters, two timer-manager resets) plus their log strings.
  Gap changes are only where these were inserted, and zero padding elsewhere (2 to 3 gaps).
  Output: v230214/scratch/mg2-922-b20.out, mg2-1010-b20.out, mg2-230-b20.out.
- Bar w16 (08:03-08:11 CST, prev w15): 922 / 1010 / 230 CHANGED vs refs w15 (expected); 8.4/7.14/6.10 SAME;
  identdiff 0, 48 NEWEMPTY; all build/link rc=0; 4 paired sims RC=0, DFU_SAME, faults 0.
- New references from w16 on: v230214/ref922-w16.bin (sha256 cb925c3a4497b568...), ref1010-w16.bin (840dfb162f0c57ee...),
  ref230-w16.bin (a4970673cb0fcb9e...).

### 2026-12-10 08:30 CST: gray-screen / production-test page context +0x18 handlers (922 / 1010 / 230; bar w17; new refs w17)

- Stock reaches them the same way as the Conversate handler (page_manager_container_event_cb, three +0x18 calls).
  Stock handlers (gray / production), each "movs r0,#1; bx lr":
  - 2.2.9.22: 0x5e6eea / 0x5e705e
  - 2.2.10.10: 0x5e9bda / 0x5e9d4e
  - 2.3.0.24: 0x5ed07e / 0x5ed1f2
  Ours left +0x18 at 0, so semantic_gray_screen_predicate_true / semantic_production_test_predicate_true
  (ui/p-16-pdt-screens/pdt_screen_helpers.c) were not linked.
- Fix (edits/e19.py): from 2.2.9.22 on both contexts are structs (page words, bytes, handler, name) with the
  handlers at +0x18; other code still views them as uint32_t[]. 8.4 and older unchanged (old-version item 12).
- Gate (scratch/movegate2.py, w16 ELFs vs w17 ELFs): all symbols matched, 0 residual bytes; new: the two 4-byte
  functions; the only intended data changes are the two +0x18 words; gap changes are the insertion point and
  zero padding. Output: v230214/scratch/mg2-922-w17.out, mg2-1010-w17.out, mg2-230-w17.out.
- Bar w17 (08:13-08:20 CST, prev w16): 922 / 1010 / 230 CHANGED vs refs w16 (expected); 8.4/7.14/6.10 SAME;
  identdiff 0, 48 NEWEMPTY; all build/link rc=0; 4 paired sims RC=0, DFU_SAME, faults 0.
- New references from w17 on: v230214/ref922-w17.bin (sha256 e59c0a1110b13fe2...), ref1010-w17.bin (cf25aab0919ed25a...),
  ref230-w17.bin (60ef973c53da57be...).

## Log lines batch 2 (2026-12-10)

- shiftlines pass d (sites in files that define the site's function; 32 rewrites, `shift-e-apply.out`) and pass e
  (file-local macros/arithmetic evaluated; 9 rewrites in the conversate action/UI files, `shift-f-apply.out`).
- `edits/e08.py`: dashboard_async_update_data.c `DL()` macro gains a 2.3.2.14 base (+90; stock dashboard.c
  lines are 6 above 2.3.0.24 for every DL site, 230 lines 574..875).
- `edits/e09.py`: 28 hand rewrites the tool cannot reach (helpers without "log" in the name, line held in a
  variable, a comment inside the argument, unresolved sibling sites). Every value follows the stock 230->232
  line-delta run of its file (`scratch/pmap232.py`): conversate_tag_data.c 112..445 -4 (4 sites),
  dashboard_ext.c 971..1074 +3 (1), display_thread.c 747..841 +113 (4, terminal_running_app_ids.c) and
  971..1269 +116 (2, service_prepare0.c), sync_framework.c 951..1625 +30 (17: process_event2.c,
  send_begin0/3/4.c, send_begin_type1.c, the 12 line variables of send_begin_type2.c).
- logchk 2.3.2.14 (`scratch/logchk232-h.txt`): 0 bad / 1988 good, 819 sites unresolved by ourlog (same
  coverage limit as the 2.3.0.24 check). logchk 2.3.0.24: 0 bad / 1992 good.
- 10 of our formats are not in stock 2.3.2.14's elog set (to be handled with their functions' rows, not as
  line fixes): conversate_pb_msg_handler.c:437 '%s', conversate_comm_data.c:264/288 'prep_note[_packet] is
  NULL', conversate_tag_data.c:101, terminal_pb_msg_handler.c:411 (upsert session mismatch), app_disc.c:620 ' ',
  system_hint.c:267 (sh_render), tracepoint_setting.c:518, service_nvdb_sensor_caldata.c:176,
  dashboard_data_process.c:1721.

## Log lines batch 3 (2026-12-10 06:40 CST)

- Tools: scratch/ourlog.py now follows pc-literal loads and ip/lr registers (232 sites resolved 1998 -> 2627,
  unresolved 819 -> 190); scratch/stocklog.py v2 (registers traced to the function's push, adr strings); stock tables
  for every version (scratch/stocklogx.py). Per-version log check with the w9 builds (scratch/logchk<ver>-l.txt):
  922, 1010 and 230 each 8 bad, all vendored Cordio AppHandler / dm_conn.c lines (old-version item 6, Kalani's
  Dec 9 decision).
- 2.3.2.14 fixes: shiftlines (scratch/shift-g-apply.out) 161 rewrites in 88 files; edits/e11.py
  (conversate_pb_msg_handler.c "%s" packet site 437 -> 442, found by stocklog v2's adr strings); edits/e14.py
  (5 conversate_tag_auto_pop_check note() sites, conversate_tag_data.c run -4).
- logchk 2.3.2.14 (scratch/logchk2.3.2.14-m.txt): 9 bad / 2609 good, was 176 bad on the new resolution. Left: the 8
  vendored lines above, and teleprompt_file_list.c 19 -> 40, which is a changed function in 2.3.2.14 (new
  allocation-failure / unavailable logs replace "file_list is NULL"); it is ported with its row. The 9 formats
  absent from stock 2.3.2.14 (conversate_comm_data.c 264 / 288, conversate_tag_data.c 101, system_hint.c 267,
  service_nvdb_sensor_caldata.c 176, service_even_ai.c 366, dashboard_data_process.c 1721, service_audio.c 287,
  teleprompt_file_list.c 14) are function changes, ported with their rows.
- Still open: about 190 of our sites are not statically resolved (helper-wrapped log calls); their stock lines
  are checked next from the source side (scratch/synbad.py + shiftlines OLX).

## Log lines batch 4: helper-wrapped sites (2026-12-10 06:50 CST)

- Many of our log statements pass the line to a file-local helper or macro (MENU_LOG, NAV log helpers, ...), so
  the ELF has one unresolvable elog call per helper and logchk cannot see the call sites. scratch/synbad.py builds
  synthetic logchk rows for stock 2.3.2.14 sites our ELF does not resolve: same number of stock 230 and 232 sites
  for the (format, file), paired by sorted position, the pair also in the file's format alignment (pmap232
  'equal' runs), old lines that are also a 232 line of the same file left out. shiftlines (OLX=scratch/synbad-ol.txt;
  scratch/shift-h-apply.out) rewrote 1359 arguments in 69 files (navigation_ui_reflash_page_handler.c 94,
  ota_service_file_parse.c 78, evenhub_ui_page.c 77, app_ble_central_proc_msg.c 68, ...).
- logchk 2.3.2.14 unchanged at 9 bad / 2609 good (scratch/logchk2.3.2.14-n.txt). New check scratch/helperchk.py
  (format loads with a nearby line immediate): 2.3.0.24 build 6109 ok / 0 suspect; 2.3.2.14 after this batch
  5907 ok / 179 suspect (scratch/helperchk-232-a.txt), handled in batch 5.

## Log lines batch 5 and log-only row credit (2026-12-10 07:00 CST)

- edits/fixsites.py: the 179 helperchk suspects; the new line is the stock 232 line aligned with the old line in
  the format's file, and the call holding the format (literal or its identifier) gets the argument that evaluates
  to the old line for 230 and 232 wrapped. 140 rewrites in 33 files (scratch/fixsites-a-apply.out).
- logchk 2.3.2.14 (scratch/logchk2.3.2.14-p.txt): 8 bad / 2610 good, all vendored Cordio (old-version item 6).
  helperchk 2.3.2.14 (scratch/helperchk-232-c.txt): 6055 ok / 31 suspect. The 31 are in changed functions ported
  with their rows (inputEventDataHandler 10, navigation / menu / news / common_list shared-format sites,
  audio_uart_listener_slave2 3, display_thread 1, teleprompt_line_cache_init, teleprompt_file_list) or shared
  formats whose nearby immediate is another statement's line.
- build/ws-app-20261122/v230214/credit232.py (from credit1010.py): per changed / changed-const / remap row, the
  stock 230 -> 232 body difference (triage232 masking) must be only stock log-line immediates or log-call windows,
  the referenced strings unchanged apart from verified formats, no compressed-log call changed, and every stock
  232 elog site of the body found in our ELF with that line (resolved, or helperchk evidence). Credited: 245
  log-done + 31 equiv (credit232.out); not credited, with reasons (credit232-todo.out): 36 const-real, 27 str-todo,
  16 log-unres, 8 log-todo, 4 cmp-todo.
- Tracker track7-g: changed-done 245, changed-todo 355, changed-noC 57, changed-remapped 41, remap-done 54;
  const-done 44, const-todo 25, const-noC 3; removed-todo 24, removed-heur 38 (heuristic-only, not done; up from 9
  because the batch 4 / 5 files now carry 2.3.2.14 guards and cite old addresses), removed-noC 23,
  removed-remapped 70; callee-todo 42, callee-ok 10.

## Spot check of the credit232 crediting (2026-12-10 07:15 CST)

Random sample (Python random.Random(20261210) over credit232.out; scratch/spot-pick.tsv), each read by hand from the
stock disassembly with scratch/showrow.py (aligned 230 / 232 bodies, literal-pool words removed, values of every
pc-literal load compared by class / string text, stock elog sites, our 2.3.2.14 evidence) plus the raw tail words.
All 8 pass; nothing uncredited.

| Row | Verdict | Stock 230 -> 232 difference (by hand) | Our 2.3.2.14 |
|---|---|---|---|
| RING_SetPhyProcess 0x479012 -> 0x4de85c (remap) | log-done | one hunk: line 440 -> 483 (mov.w -> movw); 5 literal loads same | ELF site 483 |
| clear_news_cache_data_to_disp_buffer 0x516098 -> 0x51ae90 | log-done | one hunk: line 402 -> 404 | ELF site 404 |
| FUN_004aed10 0x4b0f38 -> 0x4aba60 | log-done | 9 line immediates, each -1 (1781 -> 1780 ... 1898 -> 1897); the other hunks are the 22 data words after the final ldmia ...pc, same classes in the same order (strings, RAM, thumb code pointers) | helper sites 1780 ... 1897 (app_ble_central_proc_msg.c MASTER_LOG_NS) |
| execute_bounce_effect 0x4ffb16 -> 0x50112a | log-done | 3 line immediates +2 (506 / 516 / 510 -> 508 / 518 / 512); 27 literal loads same | helper sites (ui_dashboard_main_screen.c DASH_LOG 508 / 512 / 518) |
| page_fade_in_anim_ready_cb 0x4ff9b4 -> 0x500fc8 | log-done | one hunk: 453 -> 455 | helper site 455 |
| SmpHandler 0x5543d4 -> 0x55bacc | equiv | code identical; hunks only in the 17 data words after pop {r4, r5, pc}, pairwise the same kind (string / "RRE" / "SMP" constants / RAM / thumb code pointers); 4 elog sites at 885 in both | ELF sites 885 |
| device_mgr_fn_004c6a56 0x4e05fc -> 0x533064 (remap) | equiv | code identical up to pop {r0, pc}; 232 size includes 2 pool words of the next function | - |
| even_ai_reflash_event_handler 0x4f9cce -> 0x4fb0f2 | equiv | code identical; one literal-pool word moved out of the body (pc #24 -> pc #600) so the tail layout differs, but the 9 values the code loads are the same in order (RAM / strings) | - |

Note for the script: comparing literal values in code order (as credit232 strs() does through the load targets)
is the right test; tail data decoded as instructions shows up as noise in a raw diff only.

## Log lines batch 6: helper / table line arguments (2026-12-10 CST)

The 24 credit232-todo log-todo / log-unres rows were walked one by one. scratch/rowpairs.py pairs the stock 230 and
232 elog sites inside each row by format and order (85 changed pairs, no count mismatches); scratch/valfind.py lists
the expressions in a file that still evaluate to the 2.3.0.24 line for 2.3.2.14. The lines reach the log through a
helper argument or a table, which ourlog / helperchk cannot follow, so the rows had no evidence.

Ported (edits/e15.py, edits/rowfn.py for navigation_ui_select.c), all under G2_FW_SINCE(2, 3, 2, 14, ...):
- send_timeout_end.c: Peer / User / Slave / Input / Display timeout listeners 1197 / 1254 / 1306 / 1362 / 1492 ->
  1227 / 1284 / 1336 / 1392 / 1522 (timeout_end() logs line and line+3).
- display_init_force_474100.c Async_GraphicsDev_Init_Force send-failure table 396 / 402 / 408 -> 404 / 410 / 416.
- evenhub_data_parser.c MenuItemClick 247 -> 293, MenuSubItemSwitchReq 272 -> 318.
- dashboard_data_process.c requesetAppUpgradeNewsInfo encode failure 446 -> 448.
- ui_msg_notif_list.c message_notify_ui_reflash FIFO 2025 -> 2029 (a-53), msg_notif_delete_virtual_scroll_tileview
  974 -> 976 (a-52).
- ui_widget_news_page_detail.c NewsWidgetInputEventHandler bases 2007 / 2032 / 2059 / 2084 -> 2029 / 2054 / 2081 / 2106.
- ui_widget_news_page.c fifo replays 664 / 680 / 696 -> 676 / 692 / 708.
- display_slave_send.c display_startup 1048 -> 1164.
- navigation_ui_container_anim.c container B / A fade-in replays 1538..1551 / 1564..1577 -> +81.
- navigation_ui_select.c navigation_inject_event 3819 / 3827 / 3882 / 3933 / 3947 -> +99, mode-select fifo 4168 /
  4173 / 4176 / 4179 -> +99.

Evidence for crediting:
- scratch/argchk.py (new, one level): a function holding the 2.3.2.14 line (mov immediate, or a word of data it
  points to) that references the format or calls a function that does, and does not also hold the 2.3.0.24 line;
  helper offsets only where hand-checked (timeout_end line+3). Output scratch/argchk-2.3.2.14.ok.
- scratch/handok-2.3.2.14.tsv (hand-checked, each with its evidence): the Init_Force table words in the bin
  ({404, 410, 416} at audio_wear_child_474100.lines), the NewsWidgetInputEventHandler derived lines (base movw plus
  adds / add.w / orr.w), and two stock dead arms: common_text_inject_event 939 (stock 0x4f7580..0x4f7592 returns
  early unless event is 0 / 1 / 2, so the arm is unreachable) and smpLogByteArray 755 (the trailing if (pos) arm;
  pos is 0 after every loop pass). IAR keeps those arms; GCC drops them; no behaviour change.
- Rows already right in our source but unseen: resume_tile_indicators 446, message_notify_ui_reflash 2036..2052.

Left (credit232-todo log-unres 3):
- terminal_action_lock / terminal_action_unlock: the 2.3.0.24 bodies (0x601e12 / 0x601ecc) log "terminal action
  mutex init failed" / "acquire failed: %d" / "release failed: %d"; ours (registry_ring_connect_mutex_5e438e.c) is
  still the 2.2.9.22 form for 230 too. A 230 stock mismatch: its own post-tag commit next.
- _nvdbUpdataSensorCaldata: our function is not linked in the 2.3.2.14 ELF (no caller); to be traced.
  Traced Dec 10 09:40 CST: stock has no caller either; it is reached only from an unread 7-entry pointer table
  (old-version item 13 in 2.2.9.22 PROGRESS.md). No build change.
  - 2.3.2.14: table 0x7f061c, _nvdbUpdataSensorCaldata 0x529c24.

Results (qb-b14): logchk 2.3.2.14 bad 8 (vendored, old-version item 6) good 2610 not-in-stock 9 (unchanged);
credit232: log-done 264 (+19), equiv 33 (+2), log-unres 3, const-real 36, str-todo 27, cmp-todo 4.
Tracker track7-h: changed-done 266, changed-todo 344, changed-noC 56, changed-remapped 41, remap-done 54;
const-done 45, const-todo 15, const-noC 3; removed-todo 22, removed-heur 40 (heuristic-only, not done), removed-noC
23, removed-remapped 70; callee-todo 42, callee-ok 10.

## Page manager entry layout and animation hook (2026-12-10 08:45 CST)

Stock 2.3.2.14 page contexts are 0x24 bytes (pagecfg 232: 0x24 stride; 2.3.0.24 and older: 0x20). The new word at
+0x20 is an optional animation hook. Stock 2.3.2.14 display_audio_page_start checks it after prepare_45bbb6:
- 2.3.2.14 0x45c916..0x45c946: if ctx+0x20 is set, animation words[4] = finish_d (when !forward and entry[11] == 1)
  else finish_c, then hook(entry, forward, &animation), lv_anim_start, return; the old path is at 0x45cb26.
Page manager entries grow by 4 with it in 2.3.2.14 (the layout fields after +32 move by +4; the allocation is 48
bytes, not 44).

Change (2.3.2.14 only, G2_FW_SINCE(2, 3, 2, 14, ...)):
- 30 layout sites in the 13 display_audio_* files (anim_finish a / b / c / d, enqueue, activate, queue, ready,
  remove, selectors, release, stop_children, unique) take the 2.3.2.14 offsets.
- display_audio_page_start_45ef24.c: the hook path above.
- display_audio_enqueue_alloc_failure_45f402.c: the two remaining assert sites use line 526 (2.3.2.14 stock).
- anim_hook +0x20 in the registry / page / display / test-screen / Conversate contexts (asserted size 0x24, hook 0).

Gate (moved-address, scratch/movegate2.py on the quick-build ELFs; mg2-232-b22.out):
- 2.2.9.22 / 2.2.10.10 / 2.3.0.24 bins identical to the w17 refs (and again in bar w18).
- 2.3.2.14: 23 contexts GROWN 32 -> 36, old 32 bytes equal after mapping, tail 0; display_audio_page_start 434 -> 474;
  residual symbol bytes only in the edited functions. Their disassembly diffs show only the +4 offsets (32 -> 36,
  36 -> 40, alloc 44 -> 48, copy 32 -> 36, link bytes 37..43 -> 41..47), the assert line 515 -> 526, the hook and a
  register / nop shuffle. The 1 gap residual is the region-table word whose value 0x2002d560 is both the .data end
  and the ucHeap start (moved with .data).
- Bar w18: 922 / 1010 / 230 SAME AS REF w17, 8.4 / 7.14 / 6.10 SAME, identdiff 0, 48 NEWEMPTY, 4 sims RC=0 DFU_SAME
  faults 0.

Later (registry work): our 0x113 context in the 2.3.2.14 build keeps the values of the older stock builds.
- 2.3.2.14 stock: app 0x113 has its name set (0x7eeabc); app 0x117 carries what app 0x113 held before.

## credit232 str-todo / cmp-todo walk, batch 1 (2026-12-10 09:50 CST)

credit232.py re-run after the A commit (scratch/credit232-0714.out kept): log-done 266, equiv 33, str-todo 27,
const-real 36, cmp-todo 4, log-unres 1 (_nvdbUpdataSensorCaldata: not linked, stock has no caller either; old-version
item 13). Every str-todo / cmp-todo row read with scratch/showrow.py (scratch/showrow-todo-a.out). Most "strings"
deltas are tail data decoded as text; the real deltas found so far are 2.3.2.14 log lines our source did not have:
- display_refresh / display_close / display_close_all (app/slave-send/display_slave_send.c): 1194 / 1224 / 1252.
  - 2.3.2.14 stock: 0x445ea8 / 0x445fa0 / 0x44608c (display_startup 0x445dc4 already had 1164).
- ModuleConfigureService_response_inquiry_cmd, ModuleDashboardAutoCloseValueService_response_inquiry_cmd /
  _response_set_cmd (app/p-03-general-configure/general_configure.c): 118 / 127, 144 / 155, 170 / 181.
  - 2.3.2.14 stock: 0x47838e, 0x478498, 0x478596.
- message_notify_page_init FIFO failure (ui/a-53-msg-notif-list/ui_msg_notif_list.c): 2186.
  - 2.3.2.14 stock: 0x576514 (site 0x57659c).
Checked in our 2.3.2.14 ELF (qb-b23): each line is the immediate passed by its function; 922 / 1010 / 230 bins
identical to the w17 refs.

Not changed here (later steps):
- inputEventDataHandler (FUN_00444e40; 2.3.2.14 stock body 680 bytes, lines 763..799) and teleprompt_file_list_update
  ("file list unavailable", line 35): large-function step.
- ui_display_thread_startup lwrb-init failure log: not modelled in any version (existing note in service_prepare0.c).
- FUN_005e6736 "Encoding failed: %s" 141 / 208 / 240: same lines in 2.3.0.24 and 2.3.2.14; ours passes them through
  log_encode_failed (ourlog does not resolve helper sites).

## credit232 hand-check inputs (2026-12-10 10:02 CST)

- credit232.py now reads scratch/strnoise-2.3.2.14.tsv: string deltas checked by hand with scratch/litpair.py (raw
  pc-literal values in code order, with the bytes at each value). 13 rows are noise: pb field tables, queue / task
  attribute structs, the colour constant 0x444444, a RAM pointer or tail data that happen to decode as text. Two rows
  are the firmware version text, checked as "2.3.2.14" in our 2.3.2.14 build (setting_build_full_status_package,
  _thread_manager). These rows then go through the normal log-site checks.
- scratch/handok-2.3.2.14.tsv: the 11 sites fixed in d103c48a3 plus message_notify_page_init 2325 (our ELF holds
  #2325 in a register for the loop's log call), each with its ELF evidence.
- Result: log-done 280, equiv 33; todo str-todo 12, const-real 36, cmp-todo 4, log-unres 2 (ui_display_thread_startup
  lwrb-init, not modelled in any version; _nvdbUpdataSensorCaldata, old-version item 13).
- Tracker track7-j: changed-done 283, changed-todo 339, changed-noC 56, changed-remapped 41, remap-done 56;
  const-done 39, const-todo 11, const-noC 1 (12 changed-const rows now count through credit232 as changed-done);
  removed-todo 22, removed-heur 40 (heuristic-only, not done), removed-noC 23, removed-remapped 70; callee-todo 42,
  callee-ok 10.

## credit232 const-real walk, batch 1 (2026-12-10 10:10 CST)

- Each const-real row was mapped to our function through the functions.tsv chain down to 2.2.6.10 (our names carry
  the 6.10 address), and its stock immediates checked against our own 2.3.0.24 -> 2.3.2.14 differences
  (scratch/ourimm.py; inputs scratch/constok-2.3.2.14.tsv, read by credit232.py).
- Found: audio_uart_page_notify_active_45d320 (audio/audio-anim/display_audio_anim_finish_a_45ee34.c) still used the
  2.3.0.24 entry offsets in our 2.3.2.14 build. A (a3b7c50d3) missed it, and the moved-address gate cannot catch it
  because the function's bytes did not change. Now state byte +36 and next link +40 under 2.3.2.14.
  - 2.3.2.14 stock: 0x45c6ce (ldr [r0, #40], ldrb [r0, #36]).
  I checked the audio/ tree for other unguarded entry offsets: the remaining +32 / +36 uses are the page-context hook
  (context +0x20) and manager-state fields (call_ui_event_callback_by_id, display_audio_release state+36), which do
  not change in stock.
- Mapped and matching: the 13 page-manager rows (A) and the 4 universal-setting record rows (04:45 entry).
- svc_universal_setting_get_date_format / _distance_unit / _temperature_unit and the next getter: functions.tsv pairs
  each with the following stock getter. Our getters keep their offsets, which is right (see the 04:45 entry and
  callee_pairs.tsv).
  - 2.3.0.24: getter run 0x4882b2 (+1), 0x4882b8 (+2), 0x4882be (+3), 0x4882c4 (+24), 0x4882ca (+4), 0x4882d0 (+11).
  - 2.3.2.14: getter run 0x488e92 (+1), 0x488e9a (+2), 0x488ea2 (+3), 0x488eaa (+28), 0x488eb2 (+4), 0x488eba (+11).
- Left (const-real): lv_i18n_get_singular_id, onboarding / evenhub_loading page handlers (275 -> 279),
  APP_MasterHanderInit, AUDM_* / prvCommand_audm (8 -> 9), teleprompt_* rows, FUN_0059123c, FUN_004ae9fc.

## Audio manager app slots 8 -> 9 (2026-12-10 10:20 CST)

Stock 2.3.2.14 keeps nine audio-manager app slots (2.3.0.24: eight); found by the const-real walk (rows
AUDM_activeAppCount, AUDM_appAcquire, AUDM_appRelease, AUDM_Init, prvCommand_audm: imm 8 -> 9).
- 2.3.2.14 stock: AUDM_activeAppCount 0x5735c4 (loop to 9), AUDM_appAcquire 0x5735e0 and AUDM_appRelease 0x573772
  (cmp #9 / bge), AUDM_Init 0x573af2 (memset 9), prvCommand_audm 0x5a48d8 (status loop to 9).
Change: AUDM_APP_SLOTS = G2_FW_SINCE(2, 3, 2, 14, 9, 8) for g2_audio_app_acquired and its users
(even_ai_app_acquire_54f380.c, even_ai_app_release_54f50e.c, service_audio_manager_sync.c, prvCommand_audio.c).
Gate (qb-b25): 922 / 1010 / 230 bins identical to the w17 refs. 2.3.2.14 movegate2 against w20
(scratch/mg2-232-b25.out): 0 lost, residual bytes only the four 8 -> 9 immediates (release bound x2, AUDM_Init
memset, cli loop). Size changes: the count and acquire helpers (80 -> 88, 662 -> 686; GCC code for the 9 bound).
.bss: the array grows 8 -> 9 bytes and the next .bss symbols move by 1; every reference maps.

## Board hardware-version fallback by board serial (2026-12-10 10:31 CST)

Found by the credit232 cmp-todo walk (row thread_manager_storage_init, 20 -> 30 bytes: one new call).
2.3.2.14 adds BSP_HwVersionFallbackByBoardSn (board_config.c lines 390 / 394, level 2, tag BSP). It runs in
thread_manager_storage_init after SVC_FlashDBInit with SVC_NvdbGetSysData(1) (the board serial). If the ADC probe
left hw_version at 0xff, BSN[6..7] == "SS" selects 6 (DVT3 / Hongshi); anything else, a short serial or NULL selects
5 (DVT2 / JBD). Both arms log adc mV and the serial ("NULL" when absent).
- 2.3.2.14 stock: fallback 0x528698 (206 bytes, between board_init and power_init), its only caller 0x4dd224,
  strlen 0x44bb9c, board info 0x20077758 (+1 hw_version, +2 adc mV).
- 2.3.2.14 stock strings: fn 0x7b6c6c, DVT3 0x73dc54 / 0x72db70, DVT2 0x747418 / 0x735444.
- board_hw_version_detect (602 -> 620) and power_init (114 -> 248) were read with showrow: the same code, and the size
  differences are the fallback pool placement. power_init line 418 was already guarded.
Change: app/a-41-board-config/board_config.c (new function, 2.3.2.14 only) and
system/a-22-thread-manager/thread_manager.c (the call, 2.3.2.14 only).
Gate (qb-b26): 2.3.2.14 movegate2 against w21 (scratch/mg2-232-b26.out): 0 lost, 7 new symbols (the function and
its strings), storage_init 22 -> 32. Residuals: only the bl operands in thread_task_exit / thread_manager_task /
thread_notify_event_handler, which follow OUTLINED_FUNCTION_1 / _2 trading bodies (callers reach the same body).
credit232: the cmpok input (scratch/cmpok-2.3.2.14.tsv) covers page_manager_register (malloc 44 -> 48 seen in the
call window).

## EvenHub page release on container-creation failure (2026-12-10 10:42 CST)

Found by the credit232 cmp-todo walk (row evenhub_ui_page_rebuild: a new call after the error reply).
2.3.2.14 adds a two-call helper (stock 0x49d488, 18 bytes): evenhub_unbind_event_container, then
evenhub_container_list_destroy. It is called on the manager after the error reply at all six container-creation
failures (List / Text / Image) before return -3:
- page_create: 0x49daf2 / 0x49dcb6 / 0x49dd84;
- page_rebuild: 0x49e492 / 0x49e674 / 0x49e742.
In 2.3.0.24 the partly built page was left in place.
Change: ui/a-14-evenhub-ui/evenhub_ui_page.c, evenhub_ui_page_release_containers (2.3.2.14 only) at the six sites.
GCC merges the three failure tails of each function, so our build has one call per function on the shared path.
Gate (qb-b27): 2.3.2.14 movegate2 against w22 (scratch/mg2-232-b27.out): 0 lost, 0 residual bytes, the new helper,
page_create 2244 -> 2252 and page_rebuild 2012 -> 2020.
Checked by hand, not changes (credit232 inputs scratch/cmpok-2.3.2.14.tsv and scratch/strnoise-2.3.2.14.tsv):
- StockWidget_MainPage_init: log lines only.
- FUN_004b3d18: a remap row whose 230 range starts with the getter that 232 keeps at 0x4af1fc.
- WearDetect_DataHandler, APP_IsLocalSlaveAsCmdRole, smpSmExecute, common_text_event_callback,
  conversate_action_prep_note_list_update, APP_BleRingSendDataMsg, FUN_005e6736: the string deltas are pool words
  after the final return.

## Teleprompt heap cluster: line cache and file list on the file heap (2026-12-10 11:05 CST)

2.3.2.14 moves the two big teleprompt buffers from .bss to the file heap (malloc 0x47ec6a / free 0x47ecae) for the
life of the app. Mapped from the stock bytes (2.3.0.24 -> 2.3.2.14):
- Line cache: ctx is a pointer at RAM 0x20078038 (0x52fc bytes), mutex 0x2007803c, timer 0x20078040.
  The old static context was at 0x20103424. 22 functions pair 0x5aa680..0x5ab8d4 -> 0x5b63b0..0x5b77d8 (timer_stop 0x5aafc2 -> 0x5b6d5e,
  deinit 0x5ab1d0 -> 0x5b70c8).
- 0x5b6d70 teleprompt_line_cache_alloc (name from its fn string 0x7ce4b4): creates the mutex when missing (line 377,
  the mutex string that 2.3.0.24 logged from init), takes the lock, mallocs and zeroes the context once, unlocks;
  a failed malloc logs line 393 "line cache allocation failed: bytes=%u" (21244) and is fatal.
- 0x5b6e7c (no string; we call it teleprompt_line_cache_free): under the lock, timer_stop, free(ctx), ctx = NULL.
- 0x5b6d5e is the moved line_cache_preload_timer_stop (osTimerStop), not new code.
- line_cache_lock returns 0 (2.3.0.24: 1) when there is no mutex. init no longer creates the mutex; after the lock
  it needs the context (line 424 "line cache not allocated at startup", unlock first) and stops the preload timer
  before the memset. deinit no longer deletes the timer or the mutex. on_page_data, get_line, page_loaded,
  set_focus and deinit add "ctx == NULL ||" to their initialized checks; the timer callback gets a new
  unlock-and-return when ctx is NULL or not initialized. The helpers only go through the pointer.
- File list: pointer at RAM 0x20078034 (0xf54 bytes; the old static list was at 0x201024d0). 0x5b5754
  teleprompt_file_list_alloc (fn string 0x7ce214): malloc and zero once, line 18 on failure, then fatal; returns 1.
  0x5b57d0 teleprompt_file_list_free. 0x5b57e0 update now returns 0 with line 35 "file list unavailable" when the
  source or the list is NULL (the old "file_list is NULL" string and line 14 are gone), else 1. reset only clears
  an allocated list; get returns the pointer.
- Callers: teleprompt_action_app_start (0x5b193c) allocates both when the UI is idle or on the menu; on failure it
  frees both and fails with line 181. Teleprompt_ui_event_handler startup (0x5b3c94) sets the root, then allocates
  both; on failure line 396, UI state 3 (+0x1ac), status 0x0104 (ROM 0x7f07e2) to the phone, controller state 0
  and RequestDisplayStop(6, 0, 0, 0); the UI FSM handler only runs after both allocations (2.3.0.24 ran it before
  the root assignment). Exit frees the file list and then the line cache after ui_deinit. The file-list action
  fails when update returns 0. The file-count getter returns 0 without a list, and the UI file-list update fails
  with line 1307 "Menu page or file list is NULL" (it was line 1303 "Menu page is NULL").
- Fatal path, checked against both stock sites (0x5b6e60 and 0x5b57b2): ulSetInterruptMask (0x63322c), store 0 to
  0xffffffff, branch to self. Ours: ulSetInterruptMask, the same store (GCC swaps r0 / r1), branch to self.
Change: app/a-62-teleprompt/teleprompt_line_cache.c, teleprompt_file_list.c, teleprompt_fsm.c,
app/a-61-teleprompt/teleprompt.c, ui/a-54-teleprompt-ui/teleprompt_ui_actions.c and
include/g2_teleprompt_page_data.h, all under G2_FW_AT_LEAST(2, 3, 2, 14).
Not in this change: the rest of the 2.3.2.14 UI file-list update (0x579cd4: the menu-config preset now reads the
controller global mode, ctrl +57 / 0x5b1758, and the empty list path changes) and the global-mode parts of the
file-list action (0x5b1fc8). They belong to the GLOBAL_MODE_UPDATE work.
Gate (qb-b28): 2.3.2.14 movegate2 against w23 (scratch/mg2-232-b28.out): lost only g2_teleprompt_line_ctx
(21244 bytes of .bss), new symbols are the four functions, the two pointers and their strings. Residuals are in
the changed teleprompt functions, their callers in the same files (OUTLINED_FUNCTION numbers traded) and pool
words of later functions (ui_onboarding_main_create, navigation_icon_name_for_code) whose string addresses moved.
Wrong functions.tsv pairings found here (rows left unchanged; 2.3.0.24 row -> paired 2.3.2.14 address -> what is
there):
- teleprompt_machine_handler 0x5abc0e -> 0x5b6904: teleprompt_request_page_data.
- teleprompt_action_app_resume 0x5ac2e0 -> 0x5b6a70: ready_range_notify_app.
- teleprompt_action_file_list 0x5ac3bc -> 0x5b6b90: line_cache_find_next_request (the action is 0x5b1fc8).
- teleprompt_action_page_data 0x5ac4da -> 0x5b6d70: teleprompt_line_cache_alloc (the action is 0x5b2180).
- teleprompt_action_ai_sync 0x5ac5d4 -> 0x5b70c8: teleprompt_line_cache_deinit.
- added.tsv rows 0x5b64ee, 0x5b69c4, 0x5b6ad2, 0x5b6d5e and 0x5b6e7c are mis-bounded "new-body" entries; the first
  four are existing line-cache functions, and 0x5b6e7c is the free above.
- FUN_0059123c (0x5aa680 -> 0x5b63b0) is line_cache_lock; its 1 -> 0 const-real delta is the lock change above.
- teleprompt_action_app_start is listed as removed (row 0x5abe86); it is at 0x5b193c.
- Tracker track7-k (before this change): changed-done 308, changed-todo 318, changed-noC 54, changed-remapped 41,
  remap-done 60; const-done 38, const-todo 10, const-noC 1; removed-todo 22, removed-heur 40, removed-noC 23,
  removed-remapped 70; callee-todo 42, callee-ok 10.

## File heap size check after the teleprompt heap change (2026-12-10 11:20 CST)

Question: can our 2.3.2.14 file heap hold the new teleprompt allocations (0x52fc + 0xf54 = 0x6250 bytes)?
- Stock 2.3.2.14 tlsf_adapter_init (0x623a68, fn string 0x7e3568) zeroes and creates the TLSF pool with
  0xbb800 bytes (768000) at 0x201e1c30; the pool handle is at 0x20078088.
- The older stock pool is 0x70800 bytes (460800). Its tlsf_adapter_init is at 0x60c3a0, the backing is at
  0x2020219c and the handle is at 0x20077ed0.
- Ours: storage/file-tlsf/file_tlsf_pool_init_5eda64.c and file_tlsf_backing_ram.c use 0x70800 in every build,
  2.3.2.14 included. So our 2.3.2.14 heap is 0x4b000 bytes (307200) smaller than stock. It is not the same size.
- Room: our 2.3.2.14 link uses 0x2eba94 of the 0x300000-byte SSRAM region (.bss + .noinit end at 0x2036ba94),
  leaving 0x1456c bytes (83308). That is enough for the 0x6250 bytes, but not for stock's +0x4b000 growth unless
  the static buffers that stock 2.3.2.14 moved off .bss are ported first (its .bss below the pool shrank by
  0x2056c; the teleprompt pair accounts for 0x6250 of that, and our .bss shrank by 0x6240 with it).
- Not changed in this entry: growing the pool needs that RAM budget and a version-gated backing size; it is a
  separate change.
Simulator: the bar sims (paired.sh) boot our build to the advertising / display / DFU checks only. The emulator
teleprompter recipes (g2-firmware-emulator scripts/probe-teleprompter-lifetime.py, probe-stock-teleprompter-
roundtrip.py and the allocator-trace probes) are bound to the canonical stock 2.2.9.22 image in
firmware.lock.json, whose phone inputs and hooks are fixed to that image. They cannot load our 2.3.2.14 build.
So the teleprompt start and exit paths, allocation failures and leaks were not exercised. The heap fit above is
static only: free-heap headroom at teleprompt start is not measured.

## Stock static-RAM to heap moves, inventory for the heap growth (2026-12-10 11:32 CST)

Decision (Kalani, 11:26): keep our 0x70800 pool for now; the 2.3.2.14 pool must be 0xbb800 before the tag. The
list is in heap_moves.tsv (one row per object; columns: stock_old_ram is the 2.3.0.24 address, stock_new_home
and owner_new are 2.3.2.14). track7 counts it as heap-todo / heap-done / heap-grow, and the tag gate needs
heap-todo 0.
Method (scratch/ramdelta.py, gapobjs.py, ramrefs.py): RAM literals of the paired functions give an old -> new RAM
map. The steps in (new - old) locate removed or resized objects, and each gap is split at the objects the old
code still loads. An object that maps to a DTCM cell (below 0x20080000) became a heap pointer.
Below the old pool (0x2020219c; the new pool starts 0x2056c lower), net -132460 bytes:
- bmp: nine 0x1ff8-byte stock BMP buffers at 0x200bac20 (73656 bytes). The new get_stock_bmp_array
  0x51c190 mallocs 8191 bytes per index into a slot table. Owner row draw_stock_bmp_by_index 0x005176C4.
- prepnote-layout / prepnote-text: 0x200d8a44 (28012 bytes) and 0x200df7b0 (14004 bytes). The new
  conversate_prep_note_buffers_alloc 0x5deb5a mallocs 28012 and 14001 bytes. Owner rows: the removed
  conversate_prep_note_* rows 0x005CFE34..0x005D05AA.
- tp-linecache / tp-filelist: 21244 + 3924 bytes, done in e37d184d3.
- grow-below: +8380 bytes of stock growth (menu event fifo and menu config, quicklist event, new window code).
  These are not moves.
- Sum: 73656 + 28012 + 14004 + 21244 + 3924 - 8380 = 132460 = 0x2056c.
Above the old pool (old pool end 0x2027299c), net -295112 bytes (stock total SSRAM use falls by 0x1d634 despite
the larger pool):
- Navigation map buffers 78432 (0x202ba09c), 60000 (0x202ecd78) and 18000 (0x20326f94) became the heap
  pointers 0x20077c5c / 0x20077c64 / 0x20077c60, allocated in the 0x567df6 row.
- Navigation buffers 60028 (0x202de2fc), 18036 (0x20322920) and the rotated-image buffers 28928 (0x20304720) and
  28900 (0x2030b820) are gone from static RAM; their heap pointers are not identified yet.
- The evenhub page buffer at 0x20337a48 shrank by 16384 and stays static; dash-62038 is a 5312-byte
  Dashboard_common_data_handler buffer that left static RAM.
- grow-above: +18908 bytes of growth.
- Sum: 78432 + 60028 + 60000 + 28928 + 28900 + 18036 + 18000 + 16384 + 5312 - 18908 = 295112 = 0x480c8.
Sizes marked "to the next object" in the tsv include alignment.
RAM budget for our build: our 2.3.2.14 link has 83308 bytes of SSRAM free and the pool needs +307200. The
below-pool moves still to port free 115672 bytes, which is not enough alone. Some of the above-pool navigation
moves (or the rest) have to land before the pool can grow. Each move is ported with its owning function; the
pool commit comes last and is gated by a map check and the sims.
Tracker track7-m: as track7-l plus heap-todo 13, heap-done 2, heap-grow 2.

## Heap pointers for the remaining navigation and dashboard rows (2026-12-10 11:52 CST)

Found from the stock bytes (heap_moves.tsv updated; the rows stay todo until ported):
- All seven navigation buffers come from one new function, navigation_session_buffers_alloc_locked (0x567f9a,
  fn string 0x7a15bc). It calls navigation_session_malloc (0x567f26, fn string 0x7c9664; "nav session buffer
  %s malloc %u bytes failed") once per buffer and logs "nav session buffers allocated, %u bytes total" with
  0x475c8 (292296). The buffers (name string, size, pointer cell):
  mini_map_data 18036 0x20077c54; max_map_data 60028 0x20077c58; disp_origin_data 78432 0x20077c5c;
  mini_map_decode 18000 0x20077c60; max_map_decode 60000 0x20077c64; img_input 28900 0x20077c68;
  img_rotated 28900 0x20077c6c.
- The old addresses: max_map_data was 0x202de2fc, mini_map_data 0x20322920, img_input 0x20304720 and img_rotated
  0x2030b820 (pairing from navigation_update_rotated_img literal order). The 28928-byte gap after img_input is
  28900 bytes plus 28 bytes of alignment.
- dash-62038 is not a heap move. Dashboard_common_data_handler (new 0x4a7860) still loads a static buffer, now
  at 0x20353400 later in link order. Its fields at +0x14b3..+0x14b9 are now at +0x813..+0x819, so the object
  shrank by about 3232 bytes. The row stays todo as a struct shrink; the re-inserted object is part of the
  grow-above total.
Our counterparts, the same seven sizes as statics in our 2.3.2.14 link (292296 bytes):
g2_navigation_ui_data_202c0d70, g2_nav_buf_202e4fc8, g2_navigation_max_map_decode_202f3a44, g2_nav_buf_20329600,
g2_navigation_mini_map_decode_2032dc74, g2_nav_rotated_img_gray_2030b400 and g2_nav_rotated_img_canvas_20312500.
Porting the navigation session allocation frees these 292296 bytes. With today's 83308 bytes free, that covers the
+307200 pool growth even before the BMP and prep-note moves.

## Navigation session buffers on the file heap (2026-12-10 12:26 CST)

Ported for 2.3.2.14 only (every change is under G2_FW_AT_LEAST(2, 3, 2, 14); older builds byte-identical):
- New functions in navigation_ui_reflash_page_handler.c, after navigation_ui_request_exit as in stock:
  navigation_session_buffers_allocated (0x567f1e, name ours), navigation_session_malloc (0x567f26),
  navigation_session_buffers_alloc_locked (0x567f9a) and navigation_session_buffers_free_locked (0x5680de).
  The malloc logs "nav session buffer %s malloc %u bytes failed" (line 180) and then asserts like stock
  (ulSetInterruptMask, store to 0xffffffff, spin). The alloc returns early with "already allocated, reuse" (line
  190), allocates the seven buffers in stock order, sets the flag, clears only the two decode buffers and logs
  the 292296-byte total (line 208). The free returns silently when nothing is allocated; otherwise it copies the
  seven pointers, clears the cells and the flag, frees all seven and logs "nav session buffers freed" (line 233).
- Callers: the startup page allocates right after taking the navigation mutex (0x568b52); the exit page frees
  under the mutex at its end (0x570584). create_map_page (line 1025), store_mini_map_data (2138),
  store_max_map_data (2170) and the reflash handler (2555, "drop cmd %d") refuse to run without the buffers.
  The data handler drops mini / max map fragments that arrive without the buffers (lines 1044 / 1187): it
  releases the mutex, logs, and acknowledges with status 0. navigation_update_rotated_img returns -1 when
  img_input / img_rotated are missing (line 4573).
- Every other user reads the pointer cell through the NAV_SESSION_* names in the new
  ui/a-48-navigation-ui/navigation_session_buffers.h (static buffers for older versions).
- RAM: the seven statics (292296 bytes) are gone from the 2.3.2.14 link. SSRAM use is now 0x2a44b4 of 0x300000,
  leaving 0x5bb4c (375628) bytes, enough for the +0x4b000 pool growth.
- heap_moves.tsv: the seven nav rows are done.
- Not exercised: I did not drive the navigation app in the simulator; the four sims cover boot and DFU only.
Bar w30 (code) and w31 (with these notes) green.

## File TLSF pool 0xbb800 for 2.3.2.14 (2026-12-10 12:35 CST)

One coupled change, 2.3.2.14 only (G2_FW_SINCE(2, 3, 2, 14, 0xbb800u, 0x70800u)): the backing array
g2_file_tlsf_backing_20208e70 and its _Static_assert, the zero + g2_tlsf_create_with_pool size in
audio_file_tlsf_pool_init_5eda64 (stock tlsf_adapter_init 0x623a68, literal 0x623ac4), and FREE_POOL_BYTES in the
CLI "free" handler (stock literal 0x5a3c2c, loaded at 0x5a3214).
Map check (scratch/heapmapcheck.py, mapcheck-b30.out): backing 0xbb800 at 0x200b3960; SSRAM .bss + .noinit end
at 0x2036f4b4 of 0x20380000, 0x10b4c (68428) bytes left; both functions build 0xbb800 and no 0x70800. The same
check on the w30 2.3.2.14 ELF still shows 0x70800, and the older builds are unchanged (bar).
heap_moves.tsv: pool done. Still todo: bmp, prepnote-layout, prepnote-text, evenhub-shrink and dash-62038 (a
static shrink); each is ported when its function comes up.

## GATT database hash differs during simulator boot

Starting both images from the same stock bootloader in Renode reproduced
one missing HCI LE Encrypt command (`0x2017`) on the rebuilt Apollo main
in both stock 2.3.0.24 and 2.3.2.14. Both pairs reached advertising with
matching display frames and zero CFSR/HFSR. The reported call counts were
31 stock versus 30 rebuilt from `secCmacProcessBlock`, plus one subkey
call on each side.

Reading the serialized GATT database at `SecCmac` in Renode found the
same single difference in both versions. Stock hashes 494 bytes and the
rebuild hashes 471. The extra 23-byte record declares the EUS
characteristic `00002760-08c2-11e1-9073-0e8ac72e5403` at handle `0x0846`,
with Write property `0x08` and value handle `0x0847`. All other serialized
attributes matched by handle, type, and value.

The stock table ends at `0x0847` from 2.3.0.24 through 2.5.0.14. The
five earlier stock releases end at `0x0845`, as does the current
rebuild. For 2.3.2.14, the stock group is at `0x20006B48` and its
attribute list is at `0x712EB0`. The value row stores a one-byte initial
zero and has maximum length one, a 128-bit UUID, a write callback, and
an encrypted-write requirement. The first-party callback for
`0x0847` is already present in `profile_eus.c`.
[Archive inventory and simulator hashes](../../../evidence/g2-eus-gatt-database-inventory.json)
