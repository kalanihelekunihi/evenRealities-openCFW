# 2.2.8.4 port progress

Source of truth for the 2.2.7.14 -> 2.2.8.4 port. Tag bar (same as v2.2.7.14): every changed or added
function has C (untestable ones listed), the 2.2.8.4 build links and boots like stock in the sim
(paired.sh: DFU_SAME, HCI 924, adv 1, display 2, faults 0), and the 2.2.6.10 and 2.2.7.14 per-file
objects are unchanged (`build/ws-app-20261122/v2284/ident2.sh`: 2.2.6.10 vs b1, 2.2.7.14 vs the
objects built at tag v2.2.7.14, kept in `build/ws-app-20261122/ref-v2.2.7.14`).

Helpers (build/ws-app-20261122/v2284, local): build3.sh (2.2.8.4 build+link, then 2.2.7.14 and
2.2.6.10 objects), ident2.sh, simcur.sh LABEL, evdiff.sh, reloc.py, fdiff.py, triall.py.
Tracker: `python3 build/vdiff/2.2.8.4/track3.py [-v]` (guard `G2_FW_AT_LEAST(2,2,8,4)`).

## 02:47 CST
- Diff generated (functions/added/strings/addrmap/summary), g2_fw_version.h has the 2.2.8.4 identity
  strings; first 2.2.8.4 build links; ident2 clean (only the uncommitted g2c working-copy DIFF).
- Biggest win first: the workspace path rename (see README) behind G2_FW_AT_LEAST(2,2,8,4).

## 03:00 CST
- Workspace rename done. g2_fw_version.h defines G2_STOCK_ROOT (`..._iar` from 2.2.8.4, `..._iar_git`
  before); 1033 path literals in 969 apollo-main files plus TF_Config.h now read
  `G2_STOCK_ROOT "\\dir\\file.c"`. tools/build/sources.py force-includes g2_fw_version.h in every
  apollo-main unit (`-include`, so no `__LINE__` moves) and, for 2.2.8.4+, rewrites the stock root in
  apollo-main flags (`-DG2_ASSERT_FILE`, `-ffile-prefix-map`) and in generated vendor copies (elog, tlsf).
- radio_strings.c: hci_evt.c path array is 88 bytes from 2.2.8.4 (static assert versioned).
- Not converted: g2c_nema_vg_path.c (one lv_log_add path at line 11354) because that file is off
  limits (uncommitted work of someone else); its 2.2.8.4 string still has `_git`.
- Build: 2.2.8.4 links; ident2: 2.2.6.10 and 2.2.7.14 objects identical (only the g2c working-copy DIFF).

## 03:05 CST
- 83 of 116 changed rows are the same code after relocation (bdiff.py: every differing byte is a BL
  to a mapped callee or a pool word that maps; string pointers compared by content with the
  workspace rename) -> reviewed.tsv. Sim v2284a (workspace rename) pending.
- Tracker: changed-done 83, changed-todo 13, changed-noC 20; const-todo 4, const-noC 7;
  removed-noC 20, removed-todo 1; added 0/18 covered (1496 bytes).
- Themes in what is left: language selection (display_language_index, general_configure_language_*,
  _kvdbUpdataLanguage, prvCommand_SetLanguage, lv_i18n), display thread, npmx, AppDb NVM writes.

## 03:10 CST
- Korean (ninth language, index 8, code "ko") behind G2_FW_AT_LEAST(2,2,8,4): general_configure.c
  (GC_LANGUAGE_COUNT 9, every log line +2), _kvdbUpdataLanguage LANGUAGE_COUNT, display_language_index,
  general_configure_language_code_get, prvCommand_SetLanguage table.
- Display thread: ui_display_thread_handler, display_startup/refresh/close/close_all and
  ui_display_thread_startup differ only in log line numbers (+2) -> G2_FW_SINCE literals.
- 11 more relocation-only rows reviewed. Build links; ident2 clean (only the g2c working-copy DIFF).
- Tracker: changed-done 101, changed-todo 3, changed-noC 12; const-done 9, const-todo 1,
  const-noC 1; removed-noC 20, removed-todo 1; added 2/18 covered.

## 03:16 CST
- functions.tsv mis-pairs or under-sizes several rows (row starts inside a BL, or the tail became an
  "added" span). New tool bdiffat.py (explicit old/new/len) + align.py: _Scanf, FUN_00446a5a,
  FUN_00479766, UX_LocalProductionSyncHandler, FUN_005160c2, FUN_00545844, lv_dropdown_event,
  lv_spinbox_updatevalue, dashboard_send_page_state_to_app, FUN_005bec90,
  DRV_IMUStopRawDataCollection, FUN_004a424e, FUN_00577b7c are relocation-only -> reviewed.tsv, with
  named.tsv rows for the true ranges. FUN_004a020c is a literal pool.
- get_version (pt_cmd_1C_handler): version buffer is 8 bytes from 2.2.8.4 ("2.2.8.4") ->
  G2_FW_SINCE(2,2,8,4,8u,12u).
- ui_display_thread_startup lwrb-init line 1092->1094 recorded in const_derived.tsv (not modelled).
- Build links; ident2 clean (only the g2c working-copy DIFF).
- Tracker: changed-done 116/116, const-done 10, const-noC 1 (lv_i18n 157->165); removed-noC 20,
  removed-todo 1; added 7/18 covered (11 left, 618 bytes).

## 03:22 CST
- Removed rows: the 0x600074.. RAM-code block moved +0x38 unchanged (8 functions, bdiffat clean);
  FUN_0046a0d4 moved to 0x46a0f0 unchanged; the rest are literal pools. Added spans: 10 literal
  pools, ko_plural_fn 0x46039e (named; lv_i18n has no C here), the rest are tails of mis-paired rows.
- Tracker: changed-done 116/116, const-done 10, const-noC 1 (lv_i18n_get_singular_id, untestable:
  no C), removed-handled 17, removed-noC 4 (unnamed pools, listed in reviewed.tsv); added 18/18.
- Sim v2284b (all source changes): DFU_SAME, HCI 924, adv 1, display 2, faults 0.
- ident2 (03:15, after the last source edit): 2.2.6.10 and 2.2.7.14 objects identical (only the g2c
  working-copy DIFF).
- Untestable/not ported: lv_i18n tables (no C); lwrb-init log line in ui_display_thread_startup
  (const_derived.tsv); g2c_nema_vg_path.c keeps the `_git` path (file off limits).
- Bar met -> tag v2.2.8.4.

## 2026-12-04 03:55 CST correction (after the v2.2.8.4 tag)
- Entries above say "lv_i18n has no C in this tree". Wrong: display_context_registry.c,
  page_locale_lookup_460050.c and display_locale_data_20001588.c hold it (2.2.6.10 layout). The
  2.2.8.4 Korean record/tables are NOT ported; see README. ko_plural_fn is 0x460396 (named.tsv
  fixed; it said 0x46039e, which is zh-HK's). The tag was not moved.
