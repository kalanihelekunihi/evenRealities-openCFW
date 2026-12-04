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
