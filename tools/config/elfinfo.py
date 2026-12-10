# SPDX-License-Identifier: MIT
"""Minimal ELF32 little-endian reader: sections, load segments and symbols."""
import struct
from pathlib import Path

SHT_SYMTAB, SHT_NOBITS = 2, 8
SHF_WRITE, SHF_ALLOC, SHF_EXEC = 1, 2, 4
PT_LOAD = 1


class Elf:
    def __init__(self, path):
        self.path = Path(path)
        data = self.data = self.path.read_bytes()
        if data[:4] != b"\x7fELF" or data[4] != 1 or data[5] != 1:
            raise ValueError(f"expected little-endian ELF32: {path}")
        self.phoff, shoff = struct.unpack_from("<II", data, 28)
        self.phentsize, self.phnum, shentsize, shnum, shstrndx = struct.unpack_from("<HHHHH", data, 42)
        if shnum == 0 and shoff:
            shnum = struct.unpack_from("<I", data, shoff + 20)[0]
        raw = [struct.unpack_from("<10I", data, shoff + i * shentsize) for i in range(shnum)]
        if shstrndx == 0xFFFF and raw:
            shstrndx = raw[0][6]
        names = data[raw[shstrndx][4]:raw[shstrndx][4] + raw[shstrndx][5]] if raw else b""
        self._raw = raw
        self.sections = [
            {"name": names[r[0]:].split(b"\0", 1)[0].decode(), "type": r[1], "flags": r[2],
             "addr": r[3], "offset": r[4], "size": r[5], "align": r[8]}
            for r in raw
        ]

    def segments(self):
        out = []
        for i in range(self.phnum):
            p_type, offset, vaddr, paddr, filesz, memsz, flags, _ = struct.unpack_from(
                "<8I", self.data, self.phoff + i * self.phentsize)
            if p_type == PT_LOAD:
                out.append({"offset": offset, "vaddr": vaddr, "paddr": paddr,
                            "filesz": filesz, "memsz": memsz, "flags": flags})
        return out

    def symbols(self):
        """Global and weak symbols: name -> (defined, kind, size, weak)."""
        out = {}
        for r in self._raw:
            if r[1] != SHT_SYMTAB:
                continue
            strtab = self._raw[r[6]]
            names = self.data[strtab[4]:strtab[4] + strtab[5]]
            for at in range(r[4], r[4] + r[5], r[9]):
                name, _value, size, info, _other, shndx = struct.unpack_from("<IIIBBH", self.data, at)
                bind, kind = info >> 4, info & 15
                if not name or bind not in (1, 2):
                    continue
                label = names[name:].split(b"\0", 1)[0].decode()
                out[label] = (shndx != 0, {1: "object", 2: "func"}.get(kind, "other"), size, bind == 2)
        return out

    def footprint(self):
        """Bytes this object contributes before section garbage collection."""
        flash = data = bss = 0
        for s in self.sections:
            if not s["flags"] & SHF_ALLOC:
                continue
            if s["type"] == SHT_NOBITS:
                bss += s["size"]
            elif s["flags"] & SHF_WRITE:
                data += s["size"]
            else:
                flash += s["size"]
        return {"flash": flash, "data": data, "bss": bss}

    def read(self, addr, length):
        """Bytes at a load address (LMA), or None when no segment holds them."""
        for seg in self.segments():
            if seg["paddr"] <= addr and addr + length <= seg["paddr"] + seg["filesz"]:
                start = seg["offset"] + addr - seg["paddr"]
                return self.data[start:start + length]
        return None


def region_usage(elf, regions):
    """High-water mark per memory region of a linked image.

    Flash regions are measured by load address (so .data's image counts),
    RAM regions by run address.
    """
    used = {name: 0 for name in regions}
    for name, (origin, length, kind) in regions.items():
        end = origin + length
        top = origin
        if kind == "flash":
            for seg in elf.segments():
                if seg["filesz"] and origin <= seg["paddr"] < end:
                    top = max(top, seg["paddr"] + seg["filesz"])
        for s in elf.sections:
            if not s["flags"] & SHF_ALLOC or not s["size"]:
                continue
            if origin <= s["addr"] < end and (kind != "flash" or s["type"] != SHT_NOBITS):
                top = max(top, s["addr"] + s["size"])
        used[name] = top - origin
    return used
