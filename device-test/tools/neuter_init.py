#!/usr/bin/env python3
"""Point every .init_array/.preinit_array entry of libdtrev.so at dt_noop.
Whole-archive reversed code has thousands of global constructors that
assume a running game (first crash: FxManager_c ctor); the differential
tests call functions explicitly and seed state themselves, so global
constructors must not run. Usage: neuter_init.py <libdtrev.so>"""
import os, struct, subprocess, sys, pathlib

path = pathlib.Path(sys.argv[1])
data = bytearray(path.read_bytes())
assert data[:4] == b"\x7fELF" and data[4] == 2
e_phoff, = struct.unpack_from("<Q", data, 32)
e_phentsize, e_phnum = struct.unpack_from("<HH", data, 54)
loads, dynamic = [], None
for i in range(e_phnum):
    p_type, _, p_offset, p_vaddr, _, p_filesz, _, _ = struct.unpack_from(
        "<IIQQQQQQ", data, e_phoff + i * e_phentsize)
    if p_type == 1:
        loads.append((p_vaddr, p_offset, p_filesz))
    elif p_type == 2:
        dynamic = (p_offset, p_filesz)

def v2o(vaddr):
    for v, o, sz in loads:
        if v <= vaddr < v + sz:
            return o + (vaddr - v)
    raise ValueError(hex(vaddr))

tags = {}
off, sz = dynamic
for i in range(sz // 16):
    tag, val = struct.unpack_from("<qQ", data, off + i * 16)
    tags.setdefault(tag, []).append(val)
    if tag == 0:
        break

TC = pathlib.Path(os.environ.get("DT_TC") or pathlib.Path.home() / "Android/Sdk/ndk/26.2.11394342/toolchains/llvm/prebuilt/linux-x86_64/bin")

def _tool(name):
    p = TC / (name + ".exe")
    return str(p if p.exists() else TC / name)

nm = subprocess.run([_tool("llvm-nm"), "-D", str(path)],
                    capture_output=True, text=True).stdout
noop = None
for line in nm.splitlines():
    parts = line.split()
    if len(parts) == 3 and parts[2] == "dt_noop":
        noop = int(parts[0], 16)
assert noop, "dt_noop not exported"

count = 0
ranges = []
for arr_tag, sz_tag in ((25, 27), (32, 33)):  # INIT_ARRAY/INIT_ARRAYSZ, PREINIT_*
    if arr_tag in tags and sz_tag in tags:
        base, total = tags[arr_tag][0], tags[sz_tag][0]
        ranges.append((base, base + total))
        for i in range(total // 8):
            struct.pack_into("<Q", data, v2o(base) + i * 8, noop)
            count += 1
# RELATIVE relocations would overwrite the patched entries at load time;
# rewrite their addends to dt_noop too.
if 7 in tags and 8 in tags:  # DT_RELA, DT_RELASZ
    rela, relasz = tags[7][0], tags[8][0]
    for i in range(relasz // 24):
        off = v2o(rela) + i * 24
        r_offset, r_info, _ = struct.unpack_from("<QQq", data, off)
        if any(lo <= r_offset < hi for lo, hi in ranges):
            struct.pack_into("<q", data, off + 16, noop)
path.write_bytes(data)
print(f"neutered {count} init entries -> dt_noop@{noop:#x}")
