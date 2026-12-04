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
