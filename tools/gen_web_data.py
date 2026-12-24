#!/usr/bin/env python3
"""Generate portable C data, rodata, and runtime pointer-relocation tables
from upstream brainage-decomp-v2.0 ARM9 `.s` data sections.

Outputs under <repo-root>/src/platform/generated/:
  - web_data.h     : declarations & counts
  - web_data.c     : all initialized .data symbols (exact bytes, natural alignment)
  - web_rodata.c   : all .rodata symbols (pure tables `const`; reloc-bearing tables writable)
  - web_relocs.c   : `void web_apply_relocs(void)` patching all pointer relocations
"""

from __future__ import annotations

import argparse
import json
import re
import struct
import sys
from dataclasses import dataclass, field
from pathlib import Path
from typing import Dict, List, Optional, Tuple

COMMENT_RE = re.compile(r"/\*.*?\*/")
INT_LIT_RE = re.compile(r"^(?:0x[0-9a-fA-F]+|-?\d+)$")
RELOC_EXPR_RE = re.compile(r"^([A-Za-z_][A-Za-z0-9_]*)(?:\s*([+-])\s*(0x[0-9a-fA-F]+|\d+))?$")


@dataclass
class RelocEntry:
    section: str       # "data" or "rodata"
    dst_sym: str
    dst_offset: int
    target_sym: str
    addend: int


@dataclass
class DataSymbol:
    name: str
    section: str
    start_offset: int
    raw_bytes: bytearray = field(default_factory=bytearray)
    relocs: List[RelocEntry] = field(default_factory=list)


def parse_int(tok: str) -> int:
    return int(tok, 0)


def parse_asm_data_file(path: Path, section_name: str) -> Tuple[List[DataSymbol], List[RelocEntry], int]:
    globals_order: List[str] = []
    symbols: List[DataSymbol] = []
    all_relocs: List[RelocEntry] = []

    cur_sym: Optional[DataSymbol] = None
    section_offset = 0

    for lineno, raw_line in enumerate(path.read_text(encoding="utf-8").splitlines(), 1):
        # Strip C-style block comments and ARM '@' comments
        line = COMMENT_RE.sub("", raw_line)
        if "@" in line:
            line = line.split("@", 1)[0]
        s = line.strip()
        if not s:
            continue

        if s.startswith(".section"):
            continue
        if s.startswith(".global"):
            parts = s.split()
            if len(parts) != 2:
                raise ValueError(f"{path}:{lineno}: unexpected .global: {raw_line}")
            globals_order.append(parts[1])
            continue

        if s.endswith(":"):
            label = s[:-1].strip()
            cur_sym = DataSymbol(name=label, section=section_name, start_offset=section_offset)
            symbols.append(cur_sym)
            continue

        if cur_sym is None:
            raise ValueError(f"{path}:{lineno}: directive before any label: {raw_line}")

        if s.startswith(".word"):
            rest = s[len(".word"):].strip()
            for item in [x.strip() for x in rest.split(",") if x.strip()]:
                if INT_LIT_RE.match(item):
                    val = parse_int(item) & 0xFFFFFFFF
                    cur_sym.raw_bytes.extend(struct.pack("<I", val))
                else:
                    m = RELOC_EXPR_RE.match(item)
                    if not m:
                        raise ValueError(f"{path}:{lineno}: unsupported .word expression: {item!r}")
                    target = m.group(1)
                    addend = 0
                    if m.group(2) is not None:
                        mag = parse_int(m.group(3))
                        addend = mag if m.group(2) == "+" else -mag
                    rel = RelocEntry(
                        section=section_name,
                        dst_sym=cur_sym.name,
                        dst_offset=len(cur_sym.raw_bytes),
                        target_sym=target,
                        addend=addend,
                    )
                    cur_sym.relocs.append(rel)
                    all_relocs.append(rel)
                    # Placeholder 0 word; patched at startup by web_apply_relocs()
                    cur_sym.raw_bytes.extend(b"\x00\x00\x00\x00")
                section_offset += 4
        elif s.startswith(".hword") or s.startswith(".short"):
            tok = ".hword" if s.startswith(".hword") else ".short"
            rest = s[len(tok):].strip()
            for item in [x.strip() for x in rest.split(",") if x.strip()]:
                if not INT_LIT_RE.match(item):
                    raise ValueError(f"{path}:{lineno}: non-numeric {tok}: {item!r}")
                val = parse_int(item) & 0xFFFF
                cur_sym.raw_bytes.extend(struct.pack("<H", val))
                section_offset += 2
        elif s.startswith(".byte"):
            rest = s[len(".byte"):].strip()
            for item in [x.strip() for x in rest.split(",") if x.strip()]:
                if not INT_LIT_RE.match(item):
                    raise ValueError(f"{path}:{lineno}: non-numeric .byte: {item!r}")
                val = parse_int(item) & 0xFF
                cur_sym.raw_bytes.append(val)
                section_offset += 1
        else:
            raise ValueError(f"{path}:{lineno}: unsupported directive: {raw_line!r}")

    if len(globals_order) != len(symbols):
        raise ValueError(
            f"{path}: .global count ({len(globals_order)}) != label count ({len(symbols)})"
        )

    return symbols, all_relocs, section_offset


def load_upstream_symbol_kinds(
    upstream_root: Path,
    data_syms: List[DataSymbol],
    rodata_syms: List[DataSymbol],
) -> Tuple[Dict[str, str], Dict[str, str]]:
    """Return (kind_map, origin_map) where kind is 'func'|'data'|'rodata'|'bss'."""
    kind_map: Dict[str, str] = {}
    origin_map: Dict[str, str] = {}

    for sym in data_syms:
        kind_map[sym.name] = "data"
        origin_map[sym.name] = "arm9_data.s"
    for sym in rodata_syms:
        kind_map[sym.name] = "rodata"
        origin_map[sym.name] = "arm9_rodata.s"

    bss_path = upstream_root / "src/arm9/arm9_bss.c"
    bss_txt = bss_path.read_text(encoding="utf-8")
    for m in re.finditer(r"^\s*(?:unsigned\s+(?:int|short|char))\s+([A-Za-z_][A-Za-z0-9_]*)\s*(?:\[|;)", bss_txt, re.M):
        name = m.group(1)
        kind_map[name] = "bss"
        origin_map[name] = "arm9_bss.c"

    src_json = json.loads((upstream_root / "tools/matching/sources.json").read_text(encoding="utf-8"))
    sym_to_src: Dict[str, str] = {}
    for g in src_json.get("groups", []):
        src = g["source"]
        for fn in g.get("functions", []):
            name = fn["symbol"]
            sym_to_src[name] = src
            kind_map[name] = "func"
            if src.startswith("src/arm9/game/"):
                origin_map[name] = "game"
            elif src.startswith("src/arm9/middleware/"):
                origin_map[name] = "middleware"
            elif src.startswith("src/arm9/libs/"):
                origin_map[name] = "libs"
            else:
                origin_map[name] = src

    for alias, target in src_json.get("aliases", {}).items():
        if target in sym_to_src:
            kind_map[alias] = "func"
            origin_map[alias] = origin_map.get(target, "alias")

    return kind_map, origin_map


def emit_symbol_def(sym: DataSymbol, make_const: bool) -> List[str]:
    n = len(sym.raw_bytes)
    lines: List[str] = []
    qual = "const " if make_const else ""
    note = ""
    if sym.section == "rodata" and not make_const:
        note = " /* writable for web_apply_relocs() */"

    if n % 4 == 0 and (sym.start_offset % 4 == 0) and n > 0:
        words = struct.unpack(f"<{n // 4}I", sym.raw_bytes)
        if len(words) == 1:
            lines.append(f"__attribute__((aligned(4))) {qual}unsigned int {sym.name}[1] = {{ 0x{words[0]:08x}u }};{note}")
        else:
            lines.append(f"__attribute__((aligned(4))) {qual}unsigned int {sym.name}[{len(words)}] = {{{note}")
            for i in range(0, len(words), 8):
                chunk = ", ".join(f"0x{w:08x}u" for w in words[i : i + 8])
                lines.append(f"    {chunk},")
            lines.append("};")
    else:
        align_attr = ""
        if sym.start_offset % 4 == 0 and n >= 4:
            align_attr = "__attribute__((aligned(4))) "
        elif sym.start_offset % 2 == 0 and n >= 2:
            align_attr = "__attribute__((aligned(2))) "
        bvals = list(sym.raw_bytes)
        if len(bvals) <= 12:
            chunk = ", ".join(f"0x{b:02x}u" for b in bvals)
            lines.append(f"{align_attr}{qual}unsigned char {sym.name}[{len(bvals)}] = {{ {chunk} }};{note}")
        else:
            lines.append(f"{align_attr}{qual}unsigned char {sym.name}[{len(bvals)}] = {{{note}")
            for i in range(0, len(bvals), 16):
                chunk = ", ".join(f"0x{b:02x}u" for b in bvals[i : i + 16])
                lines.append(f"    {chunk},")
            lines.append("};")
    return lines


def write_web_data_h(out_path: Path, data_syms: int, data_bytes: int, rodata_syms: int, rodata_bytes: int, reloc_count: int) -> None:
    content = f"""#ifndef BRAINAGE_WEB_GENERATED_DATA_H
#define BRAINAGE_WEB_GENERATED_DATA_H

/* Auto-generated by tools/gen_web_data.py from upstream arm9_data.s & arm9_rodata.s. */

#define WEB_DATA_SYMBOL_COUNT   {data_syms}U
#define WEB_DATA_TOTAL_BYTES    {data_bytes}U
#define WEB_RODATA_SYMBOL_COUNT {rodata_syms}U
#define WEB_RODATA_TOTAL_BYTES  {rodata_bytes}U
#define WEB_RELOC_COUNT         {reloc_count}U

#ifdef __cplusplus
extern "C" {{
#endif

/* Patches all pointer relocations in web_data.c and web_rodata.c with their
 * runtime wasm32 addresses. Must be called once at startup before App_Init(). */
void web_apply_relocs(void);

#ifdef __cplusplus
}}
#endif

#endif /* BRAINAGE_WEB_GENERATED_DATA_H */
"""
    out_path.write_text(content, encoding="utf-8", newline="\n")


def write_section_c(out_path: Path, symbols: List[DataSymbol], section_name: str, total_bytes: int) -> Tuple[int, int]:
    lines: List[str] = [
        f"/* Auto-generated by tools/gen_web_data.py from upstream arm9_{section_name}.s.",
        f" * Symbols: {len(symbols)}, Total bytes: {total_bytes}.",
        f" * Do not edit manually; regenerate with `python tools/gen_web_data.py`.",
        f" */",
        "",
    ]
    const_count = 0
    writable_count = 0
    for sym in symbols:
        make_const = (section_name == "rodata") and (len(sym.relocs) == 0)
        if make_const:
            const_count += 1
        else:
            writable_count += 1
        lines.extend(emit_symbol_def(sym, make_const=make_const))
    lines.append("")
    out_path.write_text("\n".join(lines), encoding="utf-8", newline="\n")
    return const_count, writable_count


def write_relocs_c(
    out_path: Path,
    relocs: List[RelocEntry],
    kind_map: Dict[str, str],
    origin_map: Dict[str, str],
) -> Dict[str, int]:
    dst_syms = sorted({r.dst_sym for r in relocs})
    target_syms = sorted({r.target_sym for r in relocs})

    unknown = [t for t in target_syms if t not in kind_map]
    if unknown:
        raise ValueError(f"Unclassified relocation targets ({len(unknown)}): {unknown[:10]}")

    lines: List[str] = [
        "/* Auto-generated by tools/gen_web_data.py.",
        f" * Patches {len(relocs)} pointer relocations across web_data.c and web_rodata.c.",
        " * Uses __UINTPTR_TYPE__ and __builtin_memcpy to avoid libc header collisions.",
        " */",
        "",
        '#include "web_data.h"',
        "",
        "typedef __UINTPTR_TYPE__ web_uptr;",
        "",
        "static inline void web_patch_u32(void *base, unsigned int offset, web_uptr value) {",
        "    unsigned int v = (unsigned int)value;",
        "    __builtin_memcpy((unsigned char *)base + offset, &v, sizeof(v));",
        "}",
        "",
        "/* Destination symbols (defined in web_data.c / web_rodata.c) */",
    ]
    for d in dst_syms:
        lines.append(f"extern unsigned char {d}[];")

    lines.append("")
    lines.append("/* Relocation target forward declarations (typed by wasm32 symbol kind) */")
    origin_counts: Dict[str, int] = {}
    for t in target_syms:
        kind = kind_map[t]
        origin = origin_map.get(t, kind)
        key = f"{kind}:{origin}"
        origin_counts[key] = origin_counts.get(key, 0) + 1
        if t in dst_syms and kind != "func":
            continue  # already declared above as writable destination
        if kind == "func":
            lines.append(f"extern void {t}(void); /* func ({origin}) */")
        else:
            lines.append(f"extern const unsigned char {t}[]; /* {kind} ({origin}) */")

    lines.append("")
    lines.append("void web_apply_relocs(void) {")
    for r in relocs:
        kind = kind_map[r.target_sym]
        if kind == "func":
            expr = f"(web_uptr)&{r.target_sym}"
        else:
            expr = f"(web_uptr){r.target_sym}"
        if r.addend > 0:
            expr = f"({expr} + 0x{r.addend:x}u)"
        elif r.addend < 0:
            expr = f"({expr} - 0x{-r.addend:x}u)"
        lines.append(f"    web_patch_u32({r.dst_sym}, 0x{r.dst_offset:x}u, {expr}); /* {r.section} */")
    lines.append("}")
    lines.append("")

    out_path.write_text("\n".join(lines), encoding="utf-8", newline="\n")
    return origin_counts


def main() -> int:
    repo_root = Path(__file__).resolve().parent.parent
    parser = argparse.ArgumentParser(description="Generate portable C data/rodata/reloc files for brainage-web.")
    parser.add_argument(
        "--upstream-root",
        type=Path,
        default=repo_root.parent / "brainage-decomp-v2.0",
        help="Path to read-only brainage-decomp-v2.0 repository",
    )
    parser.add_argument(
        "--out-dir",
        type=Path,
        default=repo_root / "src/platform/generated",
        help="Output directory for generated C files",
    )
    args = parser.parse_args()

    upstream = args.upstream_root.resolve()
    data_s = upstream / "src/arm9/arm9_data.s"
    rodata_s = upstream / "src/arm9/arm9_rodata.s"
    if not data_s.exists() or not rodata_s.exists():
        print(f"ERROR: Could not find arm9_data.s / arm9_rodata.s under {upstream}", file=sys.stderr)
        return 1

    data_syms, data_relocs, data_bytes = parse_asm_data_file(data_s, "data")
    rodata_syms, rodata_relocs, rodata_bytes = parse_asm_data_file(rodata_s, "rodata")
    all_relocs = data_relocs + rodata_relocs

    kind_map, origin_map = load_upstream_symbol_kinds(upstream, data_syms, rodata_syms)

    args.out_dir.mkdir(parents=True, exist_ok=True)
    write_web_data_h(
        args.out_dir / "web_data.h",
        len(data_syms),
        data_bytes,
        len(rodata_syms),
        rodata_bytes,
        len(all_relocs),
    )
    _, data_writable = write_section_c(args.out_dir / "web_data.c", data_syms, "data", data_bytes)
    ro_const, ro_writable = write_section_c(args.out_dir / "web_rodata.c", rodata_syms, "rodata", rodata_bytes)
    origin_counts = write_relocs_c(args.out_dir / "web_relocs.c", all_relocs, kind_map, origin_map)

    summary = {
        "upstream_root": str(upstream),
        "data_symbols": len(data_syms),
        "data_bytes": data_bytes,
        "data_relocs": len(data_relocs),
        "rodata_symbols": len(rodata_syms),
        "rodata_bytes": rodata_bytes,
        "rodata_const_symbols": ro_const,
        "rodata_writable_symbols": ro_writable,
        "rodata_relocs": len(rodata_relocs),
        "total_relocs": len(all_relocs),
        "unique_reloc_targets_by_kind": origin_counts,
    }
    print(json.dumps(summary, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
