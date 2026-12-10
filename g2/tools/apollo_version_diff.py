#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Function-level diff of two stock Apollo510 main-app images (bindiff-style).

usage: apollo_version_diff.py --old-ota OLD/ota_s200_firmware_ota.bin --new-ota NEW/ota_s200_firmware_ota.bin
                              --symbols g2/symbols/apollo_main.tsv --out-dir DIR [--new-version VER]

The app image is the OTA payload minus its 32-byte header, run at 0x00438000.
Each named old function (symbols TSV) is decoded as Thumb-2; relocation-dependent
bytes are masked (BL/B.W leaving the body, literal-pool words and MOVW/MOVT pairs that
hold flash/RAM addresses). A function is
  unchanged  - same bytes at the same address,
  moved      - masked bytes equal at another address, and every masked call target maps
               to the matched callee (call-graph consistent),
  moved-ref  - masked bytes equal but a masked reference could not be confirmed
               (data pointer into a moved data region: still code-identical),
  changed    - no masked match; paired by layout order + mnemonic similarity with a
               new-image body between its matched neighbours,
  removed    - no counterpart.
New-image bodies in unmatched gaps that pair with nothing are 'added'.
Outputs: DIR/functions.tsv, DIR/added.tsv, DIR/strings.tsv, DIR/summary.json,
and (with --new-symbols) a ported symbols TSV for the new image."""
import argparse, bisect, csv, difflib, hashlib, json, os, re, subprocess, sys
from collections import Counter, defaultdict

BASE = 0x438000

def addrlike(v):
    return (0x00400000 <= v < 0x00800000) or (0x10000000 <= v < 0x10100000) or (0x20000000 <= v < 0x20400000) \
        or (0x60000000 <= v < 0x64000000)

def u16(b, o): return b[o] | (b[o + 1] << 8)
def u32(b, o): return int.from_bytes(b[o:o + 4], 'little')

def decode(img, a, size):
    """Decode body [a, a+size) of img (run addresses). Returns (mask set of run addresses,
    refs list of (kind, insn_addr, value), lit words set). Literal words are skipped in the sweep."""
    mask = set(); refs = []; lits = {}
    o0 = a - BASE; end = a + size; pc = a; movw = {}
    while pc < end - 1:
        if pc in lits:
            pc += lits[pc]; continue
        o = pc - BASE; h1 = u16(img, o)
        if (h1 >> 11) in (0x1D, 0x1E, 0x1F) and pc + 4 <= end:
            h2 = u16(img, o + 2)
            if (h1 & 0xF800) == 0xF000 and (h2 & 0x8000):
                op = h2 & 0xD000
                cond = (h1 >> 6) & 0xF
                if op == 0x8000 and cond >= 0xE:
                    pass  # misc control (msr/mrs/hints)
                else:
                    s = (h1 >> 10) & 1; j1 = (h2 >> 13) & 1; j2 = (h2 >> 11) & 1
                    if op in (0xD000, 0x9000, 0xC000):
                        i1 = 1 - (j1 ^ s); i2 = 1 - (j2 ^ s)
                        imm = (s << 24) | (i1 << 23) | (i2 << 22) | ((h1 & 0x3FF) << 12) | ((h2 & 0x7FF) << 1)
                        if s: imm -= 1 << 25
                    else:  # conditional B<c>.W
                        imm = (s << 20) | (j2 << 19) | (j1 << 18) | ((h1 & 0x3F) << 12) | ((h2 & 0x7FF) << 1)
                        if s: imm -= 1 << 21
                    t = pc + 4 + imm
                    if op == 0xC000: t &= ~3
                    if not (a <= t < end):
                        mask.update(range(pc, pc + 4)); refs.append(('call' if op in (0xD000, 0xC000) else 'jump', pc, t))
            elif (h1 & 0xFF7F) in (0xF85F, 0xF81F, 0xF83F, 0xF91F, 0xF93F, 0xE95F) or (h1 & 0xFF3F) == 0xED1F:
                up = h1 & 0x80
                if (h1 & 0xFF3F) == 0xED1F: imm = (h2 & 0xFF) * 4; n = 8 if (h2 & 0x0F00) == 0x0B00 else 4
                elif (h1 & 0xFF7F) == 0xE95F: imm = (h2 & 0xFF) * 4; n = 8
                else: imm = h2 & 0xFFF; n = 4 if (h1 & 0xFF7F) == 0xF85F else 0
                t = ((pc + 4) & ~3) + (imm if up else -imm)
                if n and a <= t and t + n <= end:
                    for k in range(0, n, 4): lits[t + k] = 4
                elif n == 4 and BASE <= t < BASE + len(img) - 4:  # IAR pool shared past the body end
                    mask.update(range(pc, pc + 4)); refs.append(('xlit', pc, u32(img, t - BASE)))
            elif (h1 & 0xFBF0) in (0xF240, 0xF2C0):
                rd = (h2 >> 8) & 0xF
                v = ((h1 & 0xF) << 12) | (((h1 >> 10) & 1) << 11) | (((h2 >> 12) & 7) << 8) | (h2 & 0xFF)
                if (h1 & 0xFBF0) == 0xF240: movw[rd] = (pc, v)
                elif rd in movw:
                    wpc, lo = movw.pop(rd); val = (v << 16) | lo
                    if addrlike(val):
                        mask.update(range(wpc, wpc + 4)); mask.update(range(pc, pc + 4)); refs.append(('movwt', pc, val))
            pc += 4; continue
        if (h1 & 0xF800) == 0x4800:
            t = ((pc + 4) & ~3) + (h1 & 0xFF) * 4
            if a <= t and t + 4 <= end: lits[t] = 4
            elif BASE <= t < BASE + len(img) - 4:
                mask.update(range(pc, pc + 2)); refs.append(('xlit', pc, u32(img, t - BASE)))
        elif (h1 & 0xF000) == 0xD000 and (h1 & 0x0F00) < 0x0E00:
            imm = (h1 & 0xFF) << 1
            if imm & 0x100: imm -= 0x200
            t = pc + 4 + imm
            if not (a <= t < end): mask.update(range(pc, pc + 2)); refs.append(('jump', pc, t))
        elif (h1 & 0xF800) == 0xE000:
            imm = (h1 & 0x7FF) << 1
            if imm & 0x800: imm -= 0x1000
            t = pc + 4 + imm
            if not (a <= t < end): mask.update(range(pc, pc + 2)); refs.append(('jump', pc, t))
        pc += 2
    for t in lits:
        v = u32(img, t - BASE)
        if addrlike(v): mask.update(range(t, t + 4)); refs.append(('lit', t, v))
    return mask, refs, set(lits)

class Fn:
    __slots__ = ('row', 'a', 'size', 'name', 'mask', 'refs', 'cls', 'b', 'bsize', 'note', 'sim')

def masked_eq(A, B, f, b):
    if b < BASE or b + f.size - BASE > len(B): return False
    oa = f.a - BASE; ob = b - BASE
    if A[oa:oa + f.size] == B[ob:ob + f.size]: return True
    for i in range(f.size):
        if A[oa + i] != B[ob + i] and (f.a + i) not in f.mask:
            # an aligned pool word the decoder missed: both sides hold an address
            w = (f.a + i) & ~3; d = b - f.a
            if (d & 3) == 0 and w >= f.a and w + 4 <= f.a + f.size and addrlike(u32(A, w - BASE)) and addrlike(u32(B, w + d - BASE)):
                continue
            return False
    # masked literal words must still be address-like in the new image; shared-pool loads must load the same constant
    for k, at, v in f.refs:
        nb = at - f.a + b
        if k == 'lit' and not addrlike(u32(B, nb - BASE)): return False
        if k == 'xlit':
            nv = xlit_value(B, nb)
            if nv is None or not (nv == v or (addrlike(v) and addrlike(nv))): return False
    return True

def xlit_value(img, pc):
    o = pc - BASE; h1 = u16(img, o)
    h2 = u16(img, o + 2)
    if (h1 & 0xF800) == 0x4800: t = ((pc + 4) & ~3) + (h1 & 0xFF) * 4
    elif (h1 & 0xFF7F) == 0xF85F:
        t = ((pc + 4) & ~3) + ((h2 & 0xFFF) if h1 & 0x80 else -(h2 & 0xFFF))
    elif (h1 & 0xFF3F) == 0xED1F:
        t = ((pc + 4) & ~3) + ((h2 & 0xFF) * 4 if h1 & 0x80 else -(h2 & 0xFF) * 4)
    else: return None
    if not (BASE <= t < BASE + len(img) - 4): return None
    return u32(img, t - BASE)

def anchor(f, A):
    """Longest run of unmasked bytes (offset, bytes)."""
    best = (0, 0); start = None
    for i in range(f.size + 1):
        m = i == f.size or (f.a + i) in f.mask
        if not m and start is None: start = i
        if m and start is not None:
            if i - start > best[1] - best[0]: best = (start, i)
            start = None
    o = f.a - BASE
    return best[0], A[o + best[0]:o + best[1]]

def find_all(B, needle, limit=64):
    out = []; i = B.find(needle)
    while i >= 0 and len(out) < limit:
        out.append(i); i = B.find(needle, i + 1)
    return out

def objdump_mn(path, start, stop, cache):
    """Mnemonic stream {addr: mnemonic} for a whole code range (one objdump call per image)."""
    if path in cache: return cache[path]
    out = subprocess.run(['arm-none-eabi-objdump', '-D', '-b', 'binary', '-m', 'arm', '-M', 'force-thumb',
                          '--adjust-vma=0x%x' % BASE, '--start-address=0x%x' % start, '--stop-address=0x%x' % stop, path],
                         capture_output=True, text=True, check=True).stdout
    d = {}
    for line in out.splitlines():
        m = re.match(r'\s*([0-9a-f]+):\s+(?:[0-9a-f]{4}\s?){1,2}\s+(\S+)\s*([^@;]*)', line)
        if m: d[int(m.group(1), 16)] = (m.group(2), m.group(3).strip())
    cache[path] = (d, sorted(d))
    return cache[path]

def mnseq(mn, a, e):
    d, keys = mn; i = bisect.bisect_left(keys, a); out = []
    while i < len(keys) and keys[i] < e: out.append(d[keys[i]][0]); i += 1
    return out

def norm_ops(mn, a, e, consts=None, skip=None):
    """Instruction stream with branch targets and pc-relative offsets erased; with consts, mov/movw/movs
    immediates are erased too and collected."""
    d, keys = mn; i = bisect.bisect_left(keys, a); out = []
    while i < len(keys) and keys[i] < e:
        at = keys[i]; m, ops = d[at]; i += 1
        if skip and (at in skip or (at & ~3) in skip): continue
        if m.startswith(('b', 'cb')) and not m.startswith(('bic', 'bfi', 'bfc')): ops = re.sub(r'0x[0-9a-f]+', 'T', ops)
        if '[pc' in ops: ops = re.sub(r'#-?\d+', 'P', ops); m = m.replace('.w', '')
        if m in ('add', 'addw', 'adr', 'adr.w', 'sub', 'subw') and re.match(r'\w+, pc, #', ops): m = 'adr'; ops = re.sub(r'#-?\d+', 'P', ops)
        if consts is not None and re.match(r'movs?(\.w|\.n)?$|movw$', m) and '#' in ops:
            v = re.search(r'#(-?\d+)', ops)
            if v: consts.append(int(v.group(1))); ops = re.sub(r'#-?\d+.*', '#I', ops); m = 'mov'
        out.append(m + ' ' + ops)
    return out

def strings(img, minlen=6):
    out = {}
    for m in re.finditer(rb'[\x20-\x7e]{%d,}\x00' % minlen, img):
        out.setdefault(m.group()[:-1], m.start() + BASE)
    return out

def merge_spans(spans):
    merged = []
    for start, end in sorted(spans):
        if merged and start <= merged[-1][1]:
            merged[-1] = (merged[-1][0], max(end, merged[-1][1]))
        else:
            merged.append((start, end))
    return merged


def unoccupied_end(start, end, occupied):
    """Clip a candidate at the first occupied address in merged ranges."""
    i = bisect.bisect_right(occupied, (start, float('inf')))
    if i and start < occupied[i - 1][1]:
        return start
    return min(end, occupied[i][0]) if i < len(occupied) else end


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--old-ota', required=True); ap.add_argument('--new-ota', required=True)
    ap.add_argument('--symbols', required=True); ap.add_argument('--out-dir', required=True)
    ap.add_argument('--new-version', default='new'); ap.add_argument('--old-version', default='2.2.6.10')
    ap.add_argument('--new-symbols')
    ap.add_argument('--named', help='TSV of reviewed new-image rows (address end name module confidence evidence) '
                    'that replace the generated FUN_ rows they overlap')
    ap.add_argument('--code-end', type=lambda x: int(x, 0), default=None)
    ap.add_argument('--exclude-matched-spans', action='store_true',
                    help='exclude matched code spans from speculative gap pairing and added-body discovery')
    a = ap.parse_args()
    A = open(a.old_ota, 'rb').read()[32:]; B = open(a.new_ota, 'rb').read()[32:]
    os.makedirs(a.out_dir, exist_ok=True)
    cache_dir = a.out_dir
    for nm, img in (('old.app.bin', A), ('new.app.bin', B)):
        p = os.path.join(cache_dir, nm)
        if not os.path.exists(p) or open(p, 'rb').read() != img: open(p, 'wb').write(img)
    rows = list(csv.DictReader(open(a.symbols), delimiter='\t'))
    fns = []; seen = set()
    for r in rows:
        ad = int(r['address'], 16) & ~1
        try: sz = int(r['size'])
        except ValueError: continue
        if not (BASE <= ad < BASE + len(A)) or sz <= 0 or sz > 0x8000 or ad in seen: continue
        if 'rejected' in r['module']: continue
        seen.add(ad)
        f = Fn(); f.row = r; f.a = ad; f.size = sz; f.name = r['name']; f.cls = None; f.b = None; f.bsize = None; f.note = ''; f.sim = None
        fns.append(f)
    fns.sort(key=lambda f: f.a)
    code_end_old = a.code_end or max(f.a + f.size for f in fns if f.a < 0x600000)
    # code functions: decoded; rodata rows (below) are compared as data
    for f in fns:
        f.mask, f.refs, _ = decode(A, f.a, f.size) if f.a < code_end_old else (set(), [], None)
    # pass 1: same place, then unique masked match
    cand = {}
    for f in fns:
        o = f.a - BASE
        if A[o:o + f.size] == B[o:o + f.size]:
            f.cls = 'unchanged'; f.b = f.a; f.bsize = f.size; continue
        off, nd = anchor(f, A)
        cs = []
        if len(nd) >= 12:
            for i in find_all(B, nd):
                b = i + BASE - off
                if masked_eq(A, B, f, b): cs.append(b)
        cand[f.a] = cs
        if len(cs) == 1: f.cls = 'moved'; f.b = cs[0]; f.bsize = f.size
    # pass 2: layout-order disambiguation using local delta of nearest matched neighbours
    def deltas():
        m = [(f.a, f.b - f.a) for f in fns if f.b is not None]
        return [x[0] for x in m], [x[1] for x in m]
    for rnd in range(3):
        ka, kd = deltas()
        for f in fns:
            if f.b is not None: continue
            i = bisect.bisect_right(ka, f.a) - 1
            preds = set()
            for j in (i, i + 1):
                if 0 <= j < len(ka): preds.add(f.a + kd[j])
            hit = [b for b in preds if masked_eq(A, B, f, b)]
            if not hit and cand.get(f.a):
                # choose the candidate nearest to the predicted delta
                if preds:
                    p = min(preds); best = min(cand[f.a], key=lambda b: abs(b - p))
                    if abs(best - p) < 0x2000: hit = [best]
            if hit:
                f.cls = 'moved'; f.b = hit[0]; f.bsize = f.size
    # call-graph consistency
    amap = {f.a: f.b for f in fns if f.b is not None}
    for f in fns:
        if f.cls != 'moved': continue
        bad = 0; ok = 0
        for k, at, v in f.refs:
            nb = at - f.a + f.b
            if k in ('call', 'jump'):
                # decode new target
                o = nb - BASE
                mm, rr, _ = decode(B, nb, 4 if (u16(B, o) >> 11) in (0x1D, 0x1E, 0x1F) else 2)
                nt = rr[0][2] if rr else None
                exp = amap.get(v & ~1)
                if exp is None: continue
                if nt == exp: ok += 1
                else: bad += 1
            elif k == 'lit' and (v & ~1) in amap and v < 0x600000:
                if (u32(B, nb - BASE) & ~1) == amap[v & ~1]: ok += 1
                else: bad += 1
        if bad: f.cls = 'moved-ref'; f.note = 'callgraph %d ok %d mismatched' % (ok, bad)
        elif ok: f.note = 'callgraph %d ok' % ok
    # gaps: unmatched old functions between matched neighbours in layout order
    code_old = [f for f in fns if f.a < code_end_old]
    matched = [f for f in code_old if f.b is not None]
    # new-image function starts: BL targets + odd code pointers
    code_end_new = max(f.b + f.size for f in fns if f.b is not None and f.a < code_end_old)
    starts = set()
    for o in range(0, code_end_new - BASE - 4, 2):
        h1 = u16(B, o); h2 = u16(B, o + 2)
        if (h1 & 0xF800) == 0xF000 and (h2 & 0xD000) == 0xD000:
            s = (h1 >> 10) & 1; j1 = (h2 >> 13) & 1; j2 = (h2 >> 11) & 1
            imm = (s << 24) | ((1 - (j1 ^ s)) << 23) | ((1 - (j2 ^ s)) << 22) | ((h1 & 0x3FF) << 12) | ((h2 & 0x7FF) << 1)
            if s: imm -= 1 << 25
            t = o + BASE + 4 + imm
            if BASE <= t < code_end_new: starts.add(t)
    for o in range(0, len(B) - 4, 4):
        v = u32(B, o)
        if (v & 1) and BASE <= v < code_end_new: starts.add(v & ~1)
    for f in matched: starts.add(f.b)
    starts = sorted(starts)
    mcache = {}
    mnA = objdump_mn(os.path.join(cache_dir, 'old.app.bin'), BASE, code_end_old, mcache)
    mnB = objdump_mn(os.path.join(cache_dir, 'new.app.bin'), BASE, code_end_new, mcache)
    added = []
    # layout anchors: the longest increasing run of matched new addresses (out-of-order matches do not bound gaps)
    tails, prevx, idx = [], [None] * len(matched), []
    for k, f in enumerate(matched):
        q = bisect.bisect_left(tails, f.b)
        if q == len(tails): tails.append(f.b); idx.append(k)
        else: tails[q] = f.b; idx[q] = k
        prevx[k] = idx[q - 1] if q else None
    lis = set(); k = idx[-1] if idx else None
    while k is not None: lis.add(id(matched[k])); k = prevx[k]
    isanchor = lambda f: f.b is not None and id(f) in lis
    occupied = merge_spans((f.b, f.b + f.bsize) for f in matched) if a.exclude_matched_spans else []
    # walk old code in order, grouping unmatched functions between layout anchors
    i = 0
    while i < len(code_old):
        if code_old[i].b is not None: i += 1; continue
        j = i
        while j < len(code_old) and not isanchor(code_old[j]): j += 1
        group = [f for f in code_old[i:j] if f.b is None]
        pi = i - 1
        while pi >= 0 and not isanchor(code_old[pi]): pi -= 1
        prev = code_old[pi] if pi >= 0 else None; nxt = code_old[j] if j < len(code_old) else None
        lo = prev.b + prev.size if prev else BASE
        hi = nxt.b if nxt else code_end_new
        if hi < lo:
            for f in group: f.cls = 'removed'; f.note = 'neighbours reordered'
            i = j; continue
        segs = [s for s in starts if lo <= s < hi]
        if not segs or segs[0] > lo + 16: segs = [lo] + segs
        bodies = [(s, (segs[k + 1] if k + 1 < len(segs) else hi)) for k, s in enumerate(segs)]
        if a.exclude_matched_spans:
            bodies = [(s, unoccupied_end(s, e, occupied)) for s, e in bodies]
        bodies = [(s, e) for s, e in bodies if e - s >= 2 and any(B[s - BASE:e - BASE])]
        bstarts = [s for s, e in bodies]
        for f in group:
            for s0 in bstarts:
                if a.exclude_matched_spans and unoccupied_end(s0, s0 + f.size, occupied) != s0 + f.size:
                    continue
                if masked_eq(A, B, f, s0):
                    f.cls = 'moved'; f.b = s0; f.bsize = f.size; f.note = 'gap-match'
                    if a.exclude_matched_spans:
                        occupied = merge_spans([*occupied, (s0, s0 + f.size)])
                    break
        bodies = [(s, e) for s, e in bodies if s not in {f.b for f in group}]
        if a.exclude_matched_spans:
            bodies = [(s, stop) for s, e in bodies if (stop := unoccupied_end(s, e, occupied)) - s >= 2]
        rest = [f for f in group if f.b is None]
        if not rest:
            i = j; continue
        group = rest
        # pair group with bodies in order (DP over similarity)
        oseq = [mnseq(mnA, f.a, f.a + f.size) for f in group]
        nseq = [mnseq(mnB, s, e) for s, e in bodies]
        n, m = len(group), len(bodies)
        if n * m > 40000:
            for f in group: f.cls = 'removed'; f.note = 'gap too large to pair'
            i = j; continue
        sim = [[difflib.SequenceMatcher(None, oseq[x], nseq[y], autojunk=False).ratio() if oseq[x] and nseq[y] else 0
                for y in range(m)] for x in range(n)]
        dp = [[0.0] * (m + 1) for _ in range(n + 1)]; bt = {}
        for x in range(n - 1, -1, -1):
            for y in range(m - 1, -1, -1):
                best = (dp[x + 1][y], 'o'); 
                if dp[x][y + 1] > best[0]: best = (dp[x][y + 1], 'n')
                if sim[x][y] >= 0.45 and sim[x][y] + dp[x + 1][y + 1] > best[0]: best = (sim[x][y] + dp[x + 1][y + 1], 'p')
                dp[x][y] = best[0]; bt[x, y] = best[1]
        x = y = 0
        paired = []
        while x < n and y < m:
            k = bt[x, y]
            if k == 'p':
                f = group[x]; f.cls = 'changed'; f.b = bodies[y][0]; f.bsize = bodies[y][1] - bodies[y][0]; f.sim = round(sim[x][y], 3)
                if a.exclude_matched_spans:
                    paired.append(bodies[y])
                x += 1; y += 1
            elif k == 'o': x += 1
            else: y += 1
        if paired:
            occupied = merge_spans([*occupied, *paired])
        used = {f.b for f in group if f.b is not None}
        for f in group:
            if f.b is None: f.cls = 'removed'
        i = j
    for f in fns:
        if f.cls != 'changed': continue
        ca, cb = [], []
        la = decode(A, f.a, f.size)[2]; lb = decode(B, f.b, f.bsize)[2]
        na = norm_ops(mnA, f.a, f.a + f.size, ca, la); nb = norm_ops(mnB, f.b, f.b + f.bsize, cb, lb)
        # a new-side body that runs into a following pool: compare only up to the old length in instructions
        if na != nb and len(nb) > len(na) and nb[:len(na)] == na: nb = nb[:len(na)]; cb = cb[:len(ca)]
        if na == nb:
            pairs = sorted({(x, y) for x, y in zip(ca, cb) if x != y})
            if not pairs: f.cls = 'moved'; f.note = 'normalized-equal'
            else:
                f.cls = 'changed-const'; f.note = 'consts ' + ','.join('%d->%d' % p for p in pairs[:12])
    # added: new-image bodies (between function starts) not covered by a matched/paired function and not
    # present in the old image (reverse masked match, or same normalized code at the local layout delta)
    cov = sorted((f.b, f.b + (f.bsize or f.size), f.a) for f in fns if f.b is not None and f.b < code_end_new)
    cstarts = [c[0] for c in cov]
    rawb = []
    for k, s0 in enumerate(starts):
        e0 = starts[k + 1] if k + 1 < len(starts) else code_end_new
        q = bisect.bisect_right(cstarts, s0) - 1
        if q >= 0 and cov[q][0] <= s0 < cov[q][1]: continue
        q2 = bisect.bisect_right(cstarts, s0)
        if q2 < len(cov): e0 = min(e0, cov[q2][0])
        if a.exclude_matched_spans:
            e0 = unoccupied_end(s0, e0, occupied)
        if e0 - s0 >= 4 and any(B[s0 - BASE:e0 - BASE].strip(b'\0').strip(b'\xff')): rawb.append((s0, e0))
    if os.environ.get('VDIFF_DEBUG'):
        x = int(os.environ['VDIFF_DEBUG'], 16); q = bisect.bisect_right(cstarts, x) - 1
        print('debug cov', [(hex(c[0]), hex(c[1]), hex(c[2])) for c in cov[max(0, q - 2):q + 2]], x in set(starts), file=sys.stderr)
    for s0, e0 in rawb:
        g = Fn(); g.a = s0; g.size = e0 - s0; g.mask, g.refs, _ = decode(B, s0, g.size)
        found = False
        off, nd = anchor(g, B)
        if len(nd) >= 12:
            for i0 in find_all(A, nd, 16):
                if masked_eq(B, A, g, i0 + BASE - off): found = True; break
        if not found:
            q = bisect.bisect_right(cstarts, s0) - 1
            if q >= 0:
                c = s0 - cov[q][0] + cov[q][2] if False else s0 + (cov[q][2] - cov[q][0])
                if masked_eq(B, A, g, c) or norm_ops(mnB, s0, e0) == norm_ops(mnA, c, c + g.size): found = True
        if os.environ.get('VDIFF_DEBUG') and s0 <= int(os.environ['VDIFF_DEBUG'], 16) < e0:
            print('debug body', hex(s0), hex(e0), 'found', found, 'anchor', len(nd), file=sys.stderr)
        if not found: added.append((s0, e0, 'new-body'))
    # merge adjacent added bodies
    mg = []
    for s0, e0, w in sorted(added):
        if mg and s0 <= mg[-1][1] + 4 and (
            not a.exclude_matched_spans or unoccupied_end(mg[-1][0], e0, occupied) == e0
        ): mg[-1] = (mg[-1][0], max(e0, mg[-1][1]), w)
        else: mg.append((s0, e0, w))
    added = mg
    # data rows (rodata objects after the code) by exact content search
    for f in fns:
        if f.cls is None:
            f.cls = 'removed'
    # address map: function starts plus every masked reference of a code-identical function, by majority vote
    votes = defaultdict(Counter)
    for f in fns:
        if f.b is None or f.cls not in ('unchanged', 'moved', 'moved-ref'): continue
        votes[f.a][f.b] += 1000
        for k, at, v in f.refs:
            nb = at - f.a + f.b
            if k == 'lit': nv = u32(B, nb - BASE)
            elif k == 'xlit': nv = xlit_value(B, nb)
            elif k in ('call', 'jump'):
                o = nb - BASE
                rr = decode(B, nb, 4 if (u16(B, o) >> 11) in (0x1D, 0x1E, 0x1F) else 2)[1]
                nv = rr[0][2] if rr else None
            else:
                o = nb - BASE; h1 = u16(B, o); h2 = u16(B, o + 2); po = o - 4; p1 = u16(B, po); p2 = u16(B, po + 2)
                hi = ((h1 & 0xF) << 12) | (((h1 >> 10) & 1) << 11) | (((h2 >> 12) & 7) << 8) | (h2 & 0xFF)
                lo = ((p1 & 0xF) << 12) | (((p1 >> 10) & 1) << 11) | (((p2 >> 12) & 7) << 8) | (p2 & 0xFF)
                nv = (hi << 16) | lo if (p1 & 0xFBF0) == 0xF240 else None
            if nv is None or not addrlike(nv) or not addrlike(v): continue
            votes[v][nv] += 1
    with open(os.path.join(a.out_dir, 'addrmap.tsv'), 'w') as fo:
        fo.write('old\tnew\tdelta\tvotes\trival_votes\n')
        for v in sorted(votes):
            (nv, c), *rest = votes[v].most_common()
            fo.write('0x%08X\t0x%08X\t%d\t%d\t%d\n' % (v, nv, nv - v, c, sum(x[1] for x in rest)))
    # string diff
    sA = strings(A); sB = strings(B)
    s_added = sorted(set(sB) - set(sA), key=lambda s: sB[s]); s_removed = sorted(set(sA) - set(sB), key=lambda s: sA[s])
    with open(os.path.join(a.out_dir, 'strings.tsv'), 'w') as fo:
        fo.write('change\taddress\tstring\n')
        for s in s_removed: fo.write('removed\t0x%08X\t%s\n' % (sA[s], s.decode('ascii').replace('\t', '\\t')))
        for s in s_added: fo.write('added\t0x%08X\t%s\n' % (sB[s], s.decode('ascii').replace('\t', '\\t')))
    # data region (after code) diff in 4 KiB chunks: is each old chunk present in new?
    def region_stats(lo_a, lo_b):
        same = moved = gone = 0
        for o in range(lo_a - BASE, len(A), 256):
            c = A[o:o + 256]
            if len(c) < 256: break
            if B[o + (lo_b - lo_a):o + (lo_b - lo_a) + 256] == c: same += 1
            elif B.find(c) >= 0: moved += 1
            else: gone += 1
        return {'chunk': 256, 'same_offset': same, 'moved': moved, 'not_found': gone}
    with open(os.path.join(a.out_dir, 'functions.tsv'), 'w') as fo:
        fo.write('old_address\told_size\tnew_address\tnew_size\tclass\tsimilarity\tname\tmodule\tconfidence\tnote\n')
        for f in fns:
            fo.write('0x%08X\t%d\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n' % (f.a, f.size, '0x%08X' % f.b if f.b is not None else '',
                     f.bsize if f.bsize is not None else '', f.cls, f.sim if f.sim is not None else '', f.name, f.row['module'], f.row['confidence'], f.note))
    with open(os.path.join(a.out_dir, 'added.tsv'), 'w') as fo:
        fo.write('new_address\tnew_end\tsize\twhy\n')
        for s, e, w in sorted(added): fo.write('0x%08X\t0x%08X\t%d\t%s\n' % (s, e, e - s, w))
    cls = Counter(f.cls for f in fns)
    ccode = Counter(f.cls for f in code_old)
    summary = {'old_version': a.old_version, 'new_version': a.new_version,
               'old_image': {'size': len(A), 'sha256': hashlib.sha256(A).hexdigest()},
               'new_image': {'size': len(B), 'sha256': hashlib.sha256(B).hexdigest()},
               'code_end_old': '0x%x' % code_end_old,
               'functions_all_rows': dict(cls), 'functions_code': dict(ccode),
               'added_bodies': len(added), 'added_bytes': sum(e - s for s, e, w in added),
               'changed_bytes_old': sum(f.size for f in code_old if f.cls == 'changed'),
               'strings': {'old': len(sA), 'new': len(sB), 'added': len(s_added), 'removed': len(s_removed)}}
    json.dump(summary, open(os.path.join(a.out_dir, 'summary.json'), 'w'), indent=1)
    print(json.dumps(summary, indent=1))
    if a.new_symbols:
        with open(a.new_symbols, 'w') as fo:
            fo.write('address\tend\tsize\tname\tmodule\tconfidence\tevidence\tstock_sha256\n')
            out = []
            for f in fns:
                if f.b is None: continue
                conf = f.row['confidence']
                if conf == 'Proven': conf = 'Strong'
                if f.cls == 'changed' and conf == 'Strong': conf = 'Inferred'
                sz = f.bsize
                body = B[f.b - BASE:f.b - BASE + sz]
                ev = '%s: %s from %s 0x%08X%s' % (a.new_version, f.cls, a.old_version, f.a, (' sim %.3f' % f.sim) if f.sim is not None else '')
                out.append((f.b, '0x%08X\t0x%08X\t%d\t%s\t%s\t%s\t%s\t%s\n' % (f.b, f.b + sz, sz, f.name, f.row['module'], conf, ev, hashlib.sha256(body).hexdigest())))
            for s, e, w in added:
                out.append((s, '0x%08X\t0x%08X\t%d\t%s\t\tUnverified\t%s: added (%s)\t%s\n' % (s, e, e - s, 'FUN_%08x' % s, a.new_version, w, hashlib.sha256(B[s - BASE:e - BASE]).hexdigest())))
            if a.named and os.path.exists(a.named):
                named = list(csv.DictReader(open(a.named), delimiter='\t'))
                spans = [(int(r['address'], 16), int(r['end'], 16)) for r in named]
                keep = []
                nstarts = {s0 for s0, e0 in spans}
                for ad, l in out:
                    e = int(l.split('\t')[1], 16)
                    if ad in nstarts: continue  # a reviewed row replaces the generated one at its address
                    if any(s0 <= ad < e0 or ad <= s0 < e for s0, e0 in spans) and '\tFUN_' in l:
                        # keep the unreviewed remainder of a generated row outside the reviewed spans
                        cuts = sorted(x for s0, e0 in spans for x in (s0, e0) if ad < x < e)
                        pts = [ad] + cuts + [e]
                        for p0, p1 in zip(pts, pts[1:]):
                            if any(s0 <= p0 < e0 for s0, e0 in spans) or p1 - p0 < 2: continue
                            keep.append((p0, '0x%08X\t0x%08X\t%d\tFUN_%08x\t\tUnverified\t%s: added (new-body remainder)\t%s\n' % (
                                p0, p1, p1 - p0, p0, a.new_version, hashlib.sha256(B[p0 - BASE:p1 - BASE]).hexdigest())))
                        continue
                    keep.append((ad, l))
                for r in named:
                    s0, e0 = int(r['address'], 16), int(r['end'], 16)
                    keep.append((s0, '0x%08X\t0x%08X\t%d\t%s\t%s\t%s\t%s\t%s\n' % (s0, e0, e0 - s0, r['name'], r['module'], r['confidence'],
                                 r['evidence'], hashlib.sha256(B[s0 - BASE:e0 - BASE]).hexdigest())))
                out = keep
            for _, l in sorted(out): fo.write(l)

if __name__ == '__main__':
    main()
