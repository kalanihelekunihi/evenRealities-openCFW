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
