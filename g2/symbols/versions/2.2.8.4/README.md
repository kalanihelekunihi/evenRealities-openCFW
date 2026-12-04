# Stock 2.2.7.14 -> 2.2.8.4 (Apollo main)

Stock git `V2.2.8:v2.2.8.4-0-g43c04a89fe48`, build date `Aug  7 2026`. Inputs (never tracked):
`ota_s200_firmware_ota.bin` of each release from the SybilSight webflasher mirror
(`dist/firmware-updates/source-files/<ver>/`); the app image is the payload minus its 32-byte header,
run at `0x00438000`. 2.2.7.14 app sha256 `9732b98f...bf905b6`, 2.2.8.4 app sha256 `77bb2c9f...b3b780`.

Regenerate:

```sh
W=<webflasher>/dist/firmware-updates/source-files
python3 g2/tools/apollo_version_diff.py --old-ota $W/2.2.7.14/ota_s200_firmware_ota.bin \
    --new-ota $W/2.2.8.4/ota_s200_firmware_ota.bin --symbols g2/symbols/apollo_main-2.2.7.14.tsv \
    --out-dir build/vdiff/2.2.8.4 --old-version 2.2.7.14 --new-version 2.2.8.4 \
    --new-symbols g2/symbols/apollo_main-2.2.8.4.tsv --named g2/symbols/versions/2.2.8.4/named.tsv
cp build/vdiff/2.2.8.4/{functions,added,strings,addrmap}.tsv build/vdiff/2.2.8.4/summary.json g2/symbols/versions/2.2.8.4/
```

The baseline is 2.2.7.14 (not 2.2.6.10): every `old_*` column is a 2.2.7.14 address. Files and
classes are as in `../2.2.7.14/README.md`; `reviewed.tsv` lists rows checked by hand and found
equivalent (or not code), `const_derived.tsv` immediates that follow from a layout change.

## Summary

| | count |
|---|---:|
| 2.2.7.14 code functions | 9,621 |
| unchanged + moved (+ moved-ref) | 9,492 |
| changed-const | 11 |
| changed | 116 (56,008 bytes in 2.2.7.14) |
| removed | 13 |
| added bodies | 18 spans, 1,496 bytes |
| strings | 527 added, 481 removed |

Cross-cutting: stock was built from a renamed workspace. Every source path string (358 of them,
`__FILE__` and elog file arguments) changed from `D:\01_workspace\s200_ap510b_iar_git\...` to
`D:\01_workspace\s200_ap510b_iar\...`, which accounts for most `changed` rows by itself.

## What 2.2.8.4 changes (ported behind `G2_FW_AT_LEAST(2, 2, 8, 4)`)

- Workspace rename: `G2_STOCK_ROOT` (g2_fw_version.h) plus build-level rewriting in
  tools/build/sources.py. Exception: g2c_nema_vg_path.c (off limits) still spells `_iar_git` in
  one lv_log_add path (line 11354), so that one string differs from stock.
- Korean, the ninth UI language (index 8, code "ko"): general_configure.c, kvdb LANGUAGE_COUNT,
  display_language_index, general_configure_language_code_get, the SetLanguage CLI table.
- Log line numbers +2 in display_thread.c (ui_display_thread_handler), display_slave_send.c,
  service_prepare0.c and general_configure.c.
- get_version: 8-byte version buffer ("2.2.8.4").
- Everything else in `changed` is relocation-only (reviewed.tsv). Many rows were mis-paired or
  under-sized by functions.tsv (row starts inside a BL, or a tail became an "added" span); the
  true ranges are in named.tsv.
- Not ported: lv_i18n Korean. CORRECTION (2026-12-04): this README first said lv_i18n has no C in
  this tree. It does: system/context-registry/display_context_registry.c (locale records, plural
  fns), app/page-locale/page_locale_lookup_460050.c (lv_i18n_get_singular_id, count 157) and
  app/locale-data/display_locale_data_20001588.c (the 8 x 157 translation tables at RAM 0x20001588).
  2.2.8.4 inserts a ko record between ja and zh-CN (records at 0x75ed28; ko_plural_fn 0x460396),
  raises the id count 157 -> 165 and rebuilds all 9 tables (stride 0x294). The v2.2.8.4 tag keeps
  the 2.2.6.10 tables; porting needs regenerated table data, not a count change alone.
