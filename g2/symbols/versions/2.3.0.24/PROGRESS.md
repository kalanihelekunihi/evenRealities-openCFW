# 2.3.0.24 progress

## 2026-12-09 08:20 CST: setup
- Baseline: tag v2.2.10.10 (90b53f926, tag object 2202c9aeb). Every old_* column is a 2.2.10.10 address. The
  2.2.10.10 reference bin is bar t60 (build/ws-app-20261122/v230024/tag1010.bin); the 2.2.9.22 reference is t59.
- Stock inputs (read-only): SybilSight-webflasher dist/firmware-updates/source-files/2.3.0.24
  (ota_s200_firmware_ota.bin sha256 c07813ceaf7e..., per SHA256SUMS). The 2.3.0.24-97dcac92482b variant (SybilSight
  CFW build) is skipped.
  Release notes: Terminal Mode alongside other features (App Home access); real-time session sync with the Agent
  for Terminal; Even Hub plug-in startup / exit / audio reliability; Bluetooth pairing, reconnection and firmware
  update reliability.
- Components vs 2.2.10.10: codec, EM9305, touch and box are byte-identical (same sha256); the bootloader
  (149693 -> 149755) and the main OTA image (3713884 -> 3758720; app 3713852 -> 3758688) changed.
- Symbols: g2/symbols/apollo_main-2.2.10.10.tsv generated with apollo_version_diff.py --new-symbols from the
  2.2.9.22 symbols (same diff as build/vdiff/2.2.10.10; its functions.tsv is byte-identical to the committed one).
  remap.tsv corrections are not folded in (they stay in versions/2.2.10.10/remap.tsv).
- Diff: g2/tools/apollo_version_diff.py --old-ota .../2.2.10.10/ota_s200_firmware_ota.bin --new-ota
  .../2.3.0.24/ota_s200_firmware_ota.bin --symbols g2/symbols/apollo_main-2.2.10.10.tsv
  --out-dir build/vdiff/2.3.0.24 --old-version 2.2.10.10 --new-version 2.3.0.24.
- First look (code rows): unchanged 148, moved 8268, moved-ref 4, changed 406 (235,600 bytes in 1010),
  changed-const 159, removed 171 (250 over all rows), added 121 bodies / 72,298 bytes; strings +1030 / -714.
  Largest changed rows: navigation_ui_reflash_page_handler (10162 -> 7318), FUN_00471f5e (9256 -> 7100),
  FUN_004af5f4 (7292 -> 7932), loggerSetting_common_data_handler (const), FUN_00465444 (menu, 3564 -> 5052),
  dashboard_async_update_data, FUN_004c8482, DRV_IMUSetSensorParameters, evenhub_ui_reflash_event_handler.
- Identity: g2_fw_version.h has the 2.3.0.24 branch (version string 0x7C25F8..., git describe
  master:v2.3.0.24-0-g0a1396b8031b, build date Sep  9 2026, times 17:12:31 / 17:12:36 / 17:12:16).
  2.3.0.24 is built from s200_ap510b_iar_git again (364 embedded paths, no _iar one), so G2_STOCK_ROOT and
  tools/build/sources.py stock_root_renamed() select _iar_git for >= 2.3.0.24; radio_strings.c hci_evt.c path
  assert is 92 bytes for 2.3.0.24.
- Bar script: build/ws-app-20261122/v230024/bar.sh (922 + old objects, ident, 922 sim, old sims and old bins vs
  PREV, 922 bin vs ref t59, 1010 build+link+sim and bin vs tag1010, 2.3.0.24 build+link+sim).
- Next: tracker (track5 adapted to the 2.3.0.24 guard and the 1010 -> 922 -> 8.4 -> 7.14 chain), callee audit,
  triage, then the biggest real changes first.
- First full bar (u2, BARDONE 08:23, log build/ws-app-20261122/v230024/bar-u2.log; u1 was stopped by me before
  its 2.3.0.24 build because the hci_evt.c path assert still said 88): 922 2723/2723, 19 unresolved ok, ident
  SAMEDIFF, 922 bin identical to the t59 reference, sim match RC=0, DFU_SAME, faults 0; 8.4/7.14/6.10 bins
  identical to t60, all 3 old sims OK; 2.2.10.10 bin identical to the v2.2.10.10 tag build (t60), paired match
  RC=0, DFU_SAME, faults 0; 2.3.0.24: 2723/2723, 19 unresolved ok, linked 3831548 bytes, paired match RC=0,
  DFU_SAME, faults 0. Identity strings present in our 2.3.0.24 bin (version string 12 copies vs 10 in stock,
  git describe 2, date 3, the three times 1 each; no _iar path).
