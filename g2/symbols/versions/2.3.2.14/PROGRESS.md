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
