#!/usr/bin/env python3
"""Writes src/core/source/ByteSwapTables.cpp: for each on-disk struct, the
runs of 2-, 4- and 8-byte fields to byte-swap when the host is big-endian.

The Tracker's files are little-endian images of its structs. The layouts
come from clang's record-layout dump of the desktop build; the reference
renders show that layout matches the Tracker's files, and the generated
file asserts each struct's size, so a compiler laying a struct out
differently (MIPSpro) fails to build instead of misreading files.

Run it after changing an on-disk struct:

    tools/genswap.py            rewrite the tables
    tools/genswap.py --check    exit 1 if they are out of date
"""
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "src", "core", "source", "ByteSwapTables.cpp")

# (layout name in ByteSwap.h, C++ type, header that defines it)
ROOTS = [
    ("kSwapProjectFile", "strProjectFile", "fileManagerDefs.h"),
    ("kSwapInstrumentFile", "strInstrumentFile", "fileManagerDefs.h"),
    ("kSwapPattern", "Sequencer::strPattern", "mtSequencer.h"),
]

SCALARS = {
    "char": 1, "signed char": 1, "unsigned char": 1, "bool": 1,
    "uint8_t": 1, "int8_t": 1,
    "uint16_t": 2, "int16_t": 2, "short": 2, "unsigned short": 2,
    "uint32_t": 4, "int32_t": 4, "int": 4, "unsigned int": 4, "float": 4,
    "uint64_t": 8, "int64_t": 8, "double": 8, "long long": 8, "unsigned long long": 8,
}


def include_flags():
    # INC in GNUmakefile, which may continue over lines ending in "\\".
    text = open(os.path.join(ROOT, "GNUmakefile")).read().replace("\\\n", " ")
    m = re.search(r"^INC = (.*)$", text, re.M)
    return m.group(1).split()


def dump_layouts():
    src = "\n".join('#include "%s"' % h for h in sorted(set(r[2] for r in ROOTS)))
    src += "\nunsigned yiphopGenswapSizes[] = {\n"
    for _, t, _ in ROOTS:
        src += "    sizeof(%s),\n" % t
    src += "};\n"
    path = os.path.join(ROOT, "build", "scratch", "genswap.cpp")
    os.makedirs(os.path.dirname(path), exist_ok=True)
    open(path, "w").write(src)
    cmd = ["clang++", "-std=c++98", "-funsigned-char", "-DAUDIO_NULL_IS_SILENCE=1", "-DYIPHOP_POSIX",
           "-fsyntax-only", "-Xclang", "-fdump-record-layouts"] + include_flags() + [path]
    r = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True)
    if r.returncode != 0:
        raise SystemExit("genswap: clang failed:\n" + r.stderr[-2000:])
    return r.stdout


def parse(dump):
    """Record name -> (size, [(offset, depth, type, name)]) for its direct members."""
    records = {}
    for block in dump.split("*** Dumping AST Record Layout"):
        lines = [l for l in block.splitlines() if "|" in l]
        if not lines:
            continue
        head = lines[0].split("|", 1)[1]
        m = re.match(r"^\s*(?:(struct|class|union) )?(.+?)\s*$", head)
        if not m:
            continue
        kind, name = m.group(1) or "struct", m.group(2)
        size = None
        members = []
        for l in lines[1:]:
            left, right = l.split("|", 1)
            sm = re.search(r"sizeof=(\d+)", right)
            if sm:
                size = int(sm.group(1))
                continue
            if not left.strip():
                continue
            depth = (len(right) - len(right.lstrip(" "))) // 2
            offtext = left.strip()
            bitfield = ":" in offtext
            members.append((int(offtext.split(":")[0]), depth, right.strip() + (" <bitfield>" if bitfield else "")))
        direct = []
        for off, depth, text in members:
            if depth != 1:
                continue
            tm = re.match(r"^(.*?)\s+(\w+|<bitfield>)$", text)
            if not tm:
                continue
            direct.append((off, tm.group(1), tm.group(2)))
        records[name] = (kind, size, direct)
    return records


def resolve(records, scope, rec):
    """The dump names a nested type in full (A::B) where a field gives B."""
    if rec in records:
        return rec
    # innermost enclosing scope first, as C++ looks names up
    parts = scope.split("::")
    for i in range(len(parts), -1, -1):
        cand = "::".join(parts[:i] + [rec])
        if cand in records:
            return cand
    found = [n for n in records if n.endswith("::" + rec)]
    if len(found) == 1:
        return found[0]
    return rec


def flatten(records, name, base, runs, path):
    kind, size, members = records[name]
    if kind == "union":
        raise SystemExit("genswap: %s is a union (in %s): cannot swap it field by field" % (name, path))
    for off, typ, field in members:
        place = "%s.%s" % (path, field)
        if field == "<bitfield>" or typ.endswith("<bitfield>"):
            raise SystemExit("genswap: bitfield at %s: its bit order differs on big-endian" % place)
        count = 1
        am = re.match(r"^(.*)\[(\d+)\]$", typ)
        if am:
            typ, count = am.group(1), int(am.group(2))
            while True:  # multi-dimensional: T[a][b] shows as T[a][b]
                bm = re.match(r"^(.*)\[(\d+)\]$", typ)
                if not bm:
                    break
                typ, count = bm.group(1), count * int(bm.group(2))
        typ = re.sub(r"^(const |volatile )", "", typ)
        rec = resolve(records, name, re.sub(r"^(struct|class|union) ", "", typ))
        if "*" in typ or re.search(r"\blong\b", typ) and "long long" not in typ:
            raise SystemExit("genswap: %s has type %s, which differs between ABIs" % (place, typ))
        if typ in SCALARS:
            if SCALARS[typ] > 1:
                runs.append((base + off, SCALARS[typ], count))
        elif rec in records:
            esize = records[rec][1]
            for i in range(count):
                flatten(records, rec, base + off + i * esize, runs, place)
        elif typ.startswith("enum ") or re.match(r"^[\w:]+$", typ):
            # enums (4 bytes in every ABI here) and typedefs of scalars
            raise SystemExit("genswap: unknown field type %s at %s; add it to SCALARS" % (typ, place))
        else:
            raise SystemExit("genswap: cannot handle %s at %s" % (typ, place))


def merge(runs):
    runs.sort()
    out = []
    for off, size, count in runs:
        if out and out[-1][1] == size and out[-1][0] + out[-1][1] * out[-1][2] == off:
            out[-1] = (out[-1][0], size, out[-1][2] + count)
        else:
            out.append((off, size, count))
    return out


def main():
    records = parse(dump_layouts())
    lines = [
        "// Generated by tools/genswap.py from the structs' layouts; do not edit.",
        "// Byte-swap runs for the Tracker's on-disk structs (see ByteSwap.h).",
        "",
        '#include "ByteSwap.h"',
        "",
    ]
    for h in sorted(set(r[2] for r in ROOTS)):
        lines.append('#include "%s"' % h)
    lines += ["", "namespace", "{"]
    sizes = []
    for layout, typ, _ in ROOTS:
        if typ not in records:
            raise SystemExit("genswap: no layout for %s" % typ)
        runs = []
        flatten(records, typ, 0, runs, typ)
        runs = merge(runs)
        sizes.append((layout, typ, records[typ][1], len(runs)))
        lines.append("const ByteSwapRun k%sRuns[] = {" % layout[5:])
        for off, size, count in runs:
            lines.append("    { %d, %d, %d }," % (off, size, count))
        lines.append("};")
    lines += ["} // namespace", ""]
    for layout, typ, size, n in sizes:
        lines.append('YIPHOP_STATIC_ASSERT(sizeof(%s) == %d, "%s has the Tracker\'s file layout");' % (typ, size, typ))
    lines += ["", "const ByteSwapLayoutInfo kByteSwapLayouts[kSwapLayoutCount] = {"]
    for layout, typ, size, n in sizes:
        lines.append("    { k%sRuns, %d, %d }, // %s" % (layout[5:], n, size, typ))
    lines += ["};", ""]
    text = "\n".join(lines)
    if "--check" in sys.argv:
        cur = open(OUT).read() if os.path.exists(OUT) else ""
        if cur != text:
            print("ByteSwapTables.cpp is out of date: run tools/genswap.py")
            return 1
        print("ByteSwapTables.cpp is up to date")
        return 0
    open(OUT, "w").write(text)
    for layout, typ, size, n in sizes:
        print("%s: %d bytes, %d runs" % (typ, size, n))
    return 0


if __name__ == "__main__":
    sys.exit(main())
