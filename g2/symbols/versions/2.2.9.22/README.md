# Stock 2.2.9.22 vs 2.2.8.4

Release notes (metadata.json): "Changed the Menu gesture to tap then long press; allows more settings
while features run, lets features continue with the display off, and supports ending features via
Even AI." Ships a new touch-controller firmware and a rebuilt bootloader; codec, box and EM9305 are
unchanged (components.json).

Regenerate:

```sh
W=<webflasher>/dist/firmware-updates/source-files
python3 g2/tools/apollo_version_diff.py --old-ota $W/2.2.8.4/ota_s200_firmware_ota.bin \
    --new-ota $W/2.2.9.22/ota_s200_firmware_ota.bin --symbols g2/symbols/apollo_main-2.2.8.4.tsv \
    --out-dir build/vdiff/2.2.9.22 --old-version 2.2.8.4 --new-version 2.2.9.22 \
    --new-symbols g2/symbols/apollo_main-2.2.9.22.tsv --named g2/symbols/versions/2.2.9.22/named.tsv
cp build/vdiff/2.2.9.22/{functions,added,strings,addrmap}.tsv build/vdiff/2.2.9.22/summary.json g2/symbols/versions/2.2.9.22/
```

The baseline is 2.2.8.4: every `old_*` column is a 2.2.8.4 address. Files and classes are as in
`../2.2.7.14/README.md`.

## Summary

| | count |
|---|---:|
| 2.2.8.4 code functions | 9,635 |
| unchanged + moved (+ moved-ref) | 8,444 |
| changed-const | 364 |
| changed | 548 (300,792 bytes in 2.2.8.4) |
| removed | 279 |
| added bodies | 233 spans, 173,678 bytes |
| strings | 1,644 added, 671 removed |

Cross-cutting:
- The stock workspace is back to `D:\01_workspace\s200_ap510b_iar_git` (all 363 path strings), so
  `G2_STOCK_ROOT` is `_iar` for 2.2.8.4 only, and tools/build/sources.py rewrites flags only for
  2.2.8.4.
- Touch firmware: new blob, handled as an official_blob provider in `g2/manifests/g2-2.2.9.22.json`
  (see components.json). That manifest re-assembles the stock 2.2.9.22 EVENOTA bundle byte-exact
  from `g2/blobs/official/g2-2.2.9.22/`.
- This is a large functional release: most `changed` rows are real code changes (triage in
  PROGRESS.md), not relocation.

## Status (2026-12-04 07:47 CST; not tagged)

Tracker (`build/vdiff/2.2.9.22/track4.py`): changed-done 131 / 548, const-done 344 / 364,
removed-handled 76 / 279, added spans covered 14 / 233 (only addresses cited on a line naming 2.2.9.22 count;
bare hex hits were mostly coincidental old addresses, see PROGRESS.md 07:21). The 2.2.6.10, 2.2.7.14 and
2.2.8.4 objects are unchanged apart from the documented log-line/path corrections (send_begin_type2.c
and the 11-site audit, PROGRESS.md 04:58) and the uncommitted g2c working-copy change. The 2.2.9.22
build links and boots in the sim like stock (DFU_SAME, HCI 924, adv 1, display 2, faults 0).

Ported: log-line constants (most changed-const rows plus mov-immediate-only changed rows), the
page-manager entry layout (44-byte entry), the flash chip classifier used by mspi_timing_check,
ring touch type 9, DRV_TouchReadReport status, the even-AI empty answer label, removal of the
dashboard_layout CLI command, unconditional AppDbSetCacheByHash persist, norflash wait 1000 ticks,
the teleprompt config without use_audio and its protocol changes, the compact-WARN rate limiter and
its Cordio trace sites, idle task stack 0x400 -> 0x1000 words, removal of the app and terminal CLI commands and of AT^BTDBG (deep-sleep and NVM-skip test switches), the terminal session-switch flag (UI block 0x2a4), appSlaveCb_t 0x84 with the address-resolution token, and the translate
language switch on the protocol side (pb descriptors, FSM with 8 events and the 0x2c context, 0xa5
dispatch, error status 1).

Open, largest first (details in PROGRESS.md): the translate UI rewrite (language menu, lang list
load, mode/lang applied states) and the in-app menu overlay it uses (menu_page.c); evenhub_menu.c;
conversate UI language/interface switch and its event-name table (21 -> 27); health highlight
snapshot (store status byte +0x5cd, 40-byte time snapshot, pb RX/TX, health pages);
conversate data/note-list sizes; evenhub container offsets;
lv_i18n Korean + 174-id tables; every row that calls one of the added bodies; a fresh vdiff address
mapping (functions.tsv has mis-mapped rows, PROGRESS.md 07:41) before the tracker can sign off the tag.

Post-boot display fixtures (emulator `fixtures/gpu-first-*.json`,
`firmware-display-ingress.json`) are pinned to the canonical patched 2.2.9.22 mainapp addresses;
they have not been run against this build (needs symbol-based re-pinning, emulator is read-only).
