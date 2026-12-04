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
