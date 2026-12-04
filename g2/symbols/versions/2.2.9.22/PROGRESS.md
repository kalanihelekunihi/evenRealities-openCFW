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
- Not ported, RAM-layout dependent: vApplicationGetIdleTaskMemory idle stack 1024 -> 4096 words.
- lv_i18n: C exists (display_context_registry.c, page_locale_lookup_460050.c,
  display_locale_data_20001588.c). 2.2.9.22 has 9 locales (ko between ja and zh-CN, records at
  0x77d69c) and 174 ids (tables stride 0x2b8 at RAM 0x2000169c..). A count-only change would
  over-read the 157-entry tables; a correct port needs regenerated tables, so it is deferred.
