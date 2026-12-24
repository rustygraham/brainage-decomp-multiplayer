#!/usr/bin/env python3
"""Parallel Emscripten (wasm32) object build and llvm-nm symbol auditor for brainage-web."""

from __future__ import annotations

import argparse
import concurrent.futures
import json
import math
import os
import re
import shutil
import struct
import subprocess
import sys
import time
import zlib
from collections import defaultdict
from pathlib import Path
from typing import Dict, List, Optional, Set, Tuple

WASM_SYNTHESIZED_SYMS = {
    "__indirect_function_table",
    "__stack_pointer",
    "__memory_base",
    "__table_base",
    "__tls_base",
}

LIBC_NAMES = {
    "abort", "abs", "acos", "asin", "atan", "atan2", "atoi", "atol", "bsearch",
    "calloc", "ceil", "cos", "cosh", "exit", "exp", "fabs", "floor", "fmod",
    "free", "labs", "ldexp", "log", "log10", "malloc", "memchr", "memcmp",
    "memcpy", "memmove", "memset", "modf", "pow", "printf", "puts", "qsort",
    "rand", "realloc", "sin", "sinh", "siprintf", "snprintf", "sprintf", "sqrt",
    "srand", "sscanf", "strcat", "strchr", "strcmp", "strcpy", "strcspn",
    "strlen", "strncat", "strncmp", "strncpy", "strpbrk", "strrchr", "strspn",
    "strstr", "strtod", "strtol", "strtoul", "tan", "tanh", "tolower",
    "toupper", "vsnprintf", "vsprintf", "wcslen", "wcscpy", "wcscmp", "wcsncpy",
}


def find_emsdk(
    emsdk_arg: Optional[Path],
) -> Tuple[Optional[Path], List[str], List[str], Optional[Path]]:
    """Return (emsdk_root, emcc_cmd, empp_cmd, llvm_nm_exe) for Linux/macOS/Windows."""
    candidates: List[Path] = []
    if emsdk_arg:
        candidates.append(emsdk_arg)
    if os.environ.get("EMSDK"):
        candidates.append(Path(os.environ["EMSDK"]))
    if os.name == "nt":
        candidates.append(Path(r"C:\emsdk"))

    for root in candidates:
        emcc_py = root / "upstream" / "emscripten" / "emcc.py"
        empp_py = root / "upstream" / "emscripten" / "em++.py"
        llvm_nm = root / "upstream" / "bin" / ("llvm-nm.exe" if os.name == "nt" else "llvm-nm")
        if not llvm_nm.exists():
            llvm_nm = root / "upstream" / "bin" / "llvm-nm"
        if emcc_py.exists():
            if os.name == "nt":
                py_candidates = sorted((root / "python").glob("*/python.exe"))
            else:
                py_candidates = sorted((root / "python").glob("*/bin/python3"))
            py_exe = py_candidates[0] if py_candidates else Path(sys.executable)
            return (
                root,
                [str(py_exe), str(emcc_py)],
                [str(py_exe), str(empp_py)],
                llvm_nm if llvm_nm.exists() else None,
            )

    # Fallback: resolve emcc/em++/llvm-nm directly from PATH (Linux/macOS/CI)
    emcc_which = shutil.which("emcc")
    if emcc_which:
        emcc_path = Path(emcc_which).resolve()
        empp_which = shutil.which("em++")
        empp_path = Path(empp_which).resolve() if empp_which else emcc_path.with_name(
            "em++.bat" if os.name == "nt" else "em++"
        )
        llvm_nm_which = shutil.which("llvm-nm")
        llvm_nm_path: Optional[Path] = Path(llvm_nm_which) if llvm_nm_which else None
        if llvm_nm_path is None:
            for probe in (
                emcc_path.parent.parent / "bin" / "llvm-nm",
                emcc_path.parent.parent / "bin" / "llvm-nm.exe",
            ):
                if probe.exists():
                    llvm_nm_path = probe
                    break
        emcc_py_sib = emcc_path.with_name("emcc.py")
        empp_py_sib = emcc_path.with_name("em++.py")
        if emcc_py_sib.exists() and empp_py_sib.exists():
            return (
                None,
                [str(Path(sys.executable)), str(emcc_py_sib)],
                [str(Path(sys.executable)), str(empp_py_sib)],
                llvm_nm_path,
            )
        return None, [str(emcc_path)], [str(empp_path)], llvm_nm_path

    raise FileNotFoundError(
        "Could not locate Emscripten SDK (checked --emsdk, $EMSDK, PATH, and Windows default)."
    )


def build_emsdk_env(emsdk_root: Optional[Path]) -> Dict[str, str]:
    env = dict(os.environ)
    if emsdk_root is None:
        return env
    env["EMSDK"] = str(emsdk_root).replace("\\", "/")
    em_config = emsdk_root / ".emscripten"
    if em_config.exists():
        env["EM_CONFIG"] = str(em_config)
    node_bins = sorted((emsdk_root / "node").glob("*/bin"))
    node_dirs = sorted((emsdk_root / "node").glob("*"))
    extra_paths = [
        str(emsdk_root),
        str(emsdk_root / "upstream" / "emscripten"),
        str(emsdk_root / "upstream" / "bin"),
    ]
    if node_bins:
        extra_paths.append(str(node_bins[0]))
    elif node_dirs:
        extra_paths.append(str(node_dirs[0]))
    env["PATH"] = os.pathsep.join(extra_paths) + os.pathsep + env.get("PATH", "")
    return env


def classify_symbol(sym: str) -> str:
    if sym.startswith("_Z") or sym.startswith("__cxa_") or sym.startswith("__gxx_"):
        return "CPP_Mangled"
    if sym.startswith(("GX_", "GXS_", "GXi_", "GXx_", "G2_", "G2S_", "G2x_", "G3_", "G3X_", "G3i_", "G3C_", "G3B_", "G3BS_", "G3CS_")):
        return "GX/G2/G3"
    if sym.startswith(("NNS_G2d", "NNSi_G2d")):
        return "NNS_G2d"
    if sym.startswith(("NNS_G3d", "NNSi_G3d", "NNS_Gfd", "NNSi_Gfd")):
        return "NNS_G3d"
    if sym.startswith(("NNS_Fnd", "NNSi_Fnd")):
        return "NNS_Fnd"
    if sym.startswith(("NNS_Snd", "NNSi_Snd", "SND_", "SNDi_")):
        return "SND/NNS_Snd"
    if sym.startswith(("FX_", "FXi_", "MTX_", "VEC_", "MATH_", "CP_", "CPi_")):
        return "FX/MTX/MATH/CP"
    if sym.startswith(("OS_", "OSi_", "DC_", "IC_", "SVC_", "PM_", "PMi_", "PXI_", "PXIi_")):
        return "OS"
    if sym.startswith(("MI_", "MIi_")):
        return "MI"
    if sym.startswith(("FS_", "FSi_")):
        return "FS"
    if sym.startswith(("CARD_", "CARDi_")):
        return "CARD"
    if sym.startswith(("TP_", "TPi_")):
        return "TP"
    if sym.startswith(("RTC_", "RTCi_")):
        return "RTC"
    if sym.startswith(("MIC_", "MICi_")):
        return "MIC"
    if sym.startswith(("WM_", "WMi_", "WBT_", "WBTi_", "MB_", "MBi_")):
        return "WM/WBT/MB"
    if (
        sym in LIBC_NAMES
        or sym.startswith((
            "__", "_s_", "_d_", "_f_", "_ll_", "_ull_",
            "_d2", "_dadd", "_dsub", "_dmul", "_ddiv", "_deq", "_dneq", "_dlt", "_dle", "_dgt", "_dge",
            "_f2", "_fadd", "_fsub", "_fmul", "_fdiv", "_feq", "_fneq", "_flt", "_fle", "_fgt", "_fge",
            "_s2", "_u2", "_s32_", "_u32_", "_s64_", "_u64_",
            "MslRt_", "MwExcept_", "ARM9_CTOR_",
        ))
    ):
        return "MSL/CRT"
    return "Other"


def compile_tu(
    tu_rel: str,
    repo_root: Path,
    obj_root: Path,
    emcc_cmd: List[str],
    empp_cmd: List[str],
    env: Dict[str, str],
    include_dirs: List[str],
    force_include: str,
    opt_level: str,
    rebuild: bool = False,
) -> Tuple[str, int, str, Path, bool]:
    src_path = repo_root / tu_rel
    obj_path = obj_root / (tu_rel + ".o")
    obj_path.parent.mkdir(parents=True, exist_ok=True)

    # Incremental skip when .o is newer than .c (for fast HLE iteration)
    if not rebuild and obj_path.exists():
        if obj_path.stat().st_mtime >= src_path.stat().st_mtime:
            return tu_rel, 0, "", obj_path, True

    driver_cmd = empp_cmd if src_path.suffix.lower() == ".cpp" else emcc_cmd
    cmd = list(driver_cmd) + [
        "-c",
        "-DNON_MATCHING",
        "-DAVOID_UB",
        "-DWEB_PORT",
        opt_level,
        "-Wno-unknown-pragmas",
        "-fno-color-diagnostics",
        "-include",
        force_include,
        "-I",
        str(src_path.parent),
    ]
    for inc in include_dirs:
        cmd.extend(["-I", inc])
    cmd.extend(["-o", str(obj_path), str(src_path)])

    proc = subprocess.run(
        cmd,
        cwd=str(repo_root),
        env=env,
        capture_output=True,
        text=True,
        encoding="utf-8",
        errors="replace",
        creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0),
    )
    output = (proc.stdout + "\n" + proc.stderr).strip()
    return tu_rel, proc.returncode, output, obj_path, False


def audit_objects_with_nm(
    llvm_nm: Path,
    obj_paths: List[Tuple[str, Path]],
    env: Dict[str, str],
) -> Dict[str, object]:
    defined: Dict[str, List[str]] = defaultdict(list)
    undefined_refs: Dict[str, List[str]] = defaultdict(list)
    cpp_ctors: Dict[str, List[str]] = {}

    # Batch llvm-nm calls in chunks of 80 for speed
    chunk_size = 80
    path_to_rel = {str(p.resolve()): rel for rel, p in obj_paths}
    path_to_rel_lower = {k.lower(): v for k, v in path_to_rel.items()}

    for i in range(0, len(obj_paths), chunk_size):
        chunk = obj_paths[i : i + chunk_size]
        cmd = [str(llvm_nm), "--print-file-name", "--extern-only"] + [str(p) for _, p in chunk]
        proc = subprocess.run(
            cmd,
            env=env,
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
            check=True,
            creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0),
        )
        for line in proc.stdout.splitlines():
            if not line.strip():
                continue
            # Format: <filepath>: [addr] <type> <symbol>
            # On Windows filepath starts with C:\... so split on ': '
            idx = line.find(": ")
            if idx == -1:
                continue
            fpath_raw = line[:idx].strip()
            rest = line[idx + 2 :].strip().split()
            if len(rest) < 2:
                continue
            rel = path_to_rel_lower.get(str(Path(fpath_raw).resolve()).lower(), fpath_raw)
            if len(rest) == 2:
                sym_type, sym_name = rest[0], rest[1]
            else:
                sym_type, sym_name = rest[-2], rest[-1]

            if sym_type == "U":
                undefined_refs[sym_name].append(rel)
            elif sym_type in ("T", "D", "B", "R", "W", "V", "C", "G", "S"):
                defined[sym_name].append(rel)
                if rel.endswith(".cpp") and ("__cxx_global_var_init" in sym_name or "_GLOBAL__sub_I_" in sym_name):
                    cpp_ctors.setdefault(rel, []).append(sym_name)

    # Also check .cpp objects specifically with -a for any local static ctors
    for rel, p in obj_paths:
        if not rel.endswith(".cpp"):
            continue
        proc = subprocess.run(
            [str(llvm_nm), str(p)],
            env=env,
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
            check=True,
            creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0),
        )
        for line in proc.stdout.splitlines():
            parts = line.strip().split()
            if parts and ("__cxx_global_var_init" in parts[-1] or "_GLOBAL__sub_I_" in parts[-1] or "__sinit" in parts[-1]):
                cpp_ctors.setdefault(rel, []).append(parts[-1])

    defined_set: Set[str] = set(defined.keys())
    wasm_synth = sorted(sym for sym in undefined_refs.keys() if sym in WASM_SYNTHESIZED_SYMS)
    unresolved_syms = sorted(
        sym for sym in undefined_refs.keys()
        if sym not in defined_set and sym not in WASM_SYNTHESIZED_SYMS
    )
    duplicates = {sym: sorted(tus) for sym, tus in defined.items() if len(tus) > 1}

    grouped: Dict[str, List[Dict[str, object]]] = defaultdict(list)
    for sym in unresolved_syms:
        cat = classify_symbol(sym)
        refs = sorted(set(undefined_refs[sym]))
        grouped[cat].append({"symbol": sym, "ref_count": len(refs), "referenced_by_sample": refs[:5]})

    # Sort categories nicely
    cat_order = [
        "GX/G2/G3", "NNS_G2d", "NNS_G3d", "NNS_Fnd", "FX/MTX/MATH/CP",
        "OS", "MI", "FS", "CARD", "TP", "RTC", "SND/NNS_Snd", "MIC",
        "WM/WBT/MB", "MSL/CRT", "CPP_Mangled", "Other",
    ]
    ordered_groups: Dict[str, List[Dict[str, object]]] = {}
    group_counts: Dict[str, int] = {}
    for c in cat_order:
        if c in grouped:
            ordered_groups[c] = grouped[c]
            group_counts[c] = len(grouped[c])
    for c in sorted(grouped.keys()):
        if c not in ordered_groups:
            ordered_groups[c] = grouped[c]
            group_counts[c] = len(grouped[c])

    return {
        "total_objects": len(obj_paths),
        "total_defined_extern_symbols": len(defined_set),
        "duplicate_defined_symbols_count": len(duplicates),
        "duplicate_defined_symbols": duplicates,
        "cpp_static_initializers_detected": cpp_ctors,
        "wasm_linker_synthesized_symbols": wasm_synth,
        "total_unresolved_symbols": len(unresolved_syms),
        "unresolved_counts_by_subsystem": group_counts,
        "unresolved_by_subsystem": ordered_groups,
    }


def _png_chunk(chunk_type: bytes, data: bytes) -> bytes:
    crc = zlib.crc32(chunk_type + data) & 0xFFFFFFFF
    return struct.pack(">I", len(data)) + chunk_type + data + struct.pack(">I", crc)


def _write_rgba_png(out_path: Path, width: int, height: int, rgba: bytearray) -> None:
    sig = b"\x89PNG\r\n\x1a\n"
    ihdr = struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0)
    stride = width * 4
    raw = bytearray((stride + 1) * height)
    for y in range(height):
        dst_off = y * (stride + 1)
        raw[dst_off] = 0
        src_off = y * stride
        raw[dst_off + 1 : dst_off + 1 + stride] = rgba[src_off : src_off + stride]
    idat = zlib.compress(bytes(raw), level=6)
    out_path.write_bytes(sig + _png_chunk(b"IHDR", ihdr) + _png_chunk(b"IDAT", idat) + _png_chunk(b"IEND", b""))


def _sample_brain_hemisphere_poly(mirror: bool = False, steps_per_curve: int = 24) -> List[Tuple[float, float]]:
    """Flatten the SVG brain hemisphere cubic Bezier path in 32x32 viewBox coordinates."""
    # Exact curves from web/icon.svg (left hemisphere; mirror across x=16 for right)
    curves = [
        ((15.2, 8.2), (15.2, 5.9), (13.6, 4.8), (11.6, 4.8)),
        ((11.6, 4.8), (9.3, 4.8), (7.6, 6.2), (7.6, 8.3)),
        ((7.6, 8.3), (5.4, 8.5), (4.2, 10.1), (4.2, 12.2)),
        ((4.2, 12.2), (4.2, 14.1), (5.0, 15.3), (6.2, 16.0)),
        ((6.2, 16.0), (5.0, 16.7), (4.2, 17.9), (4.2, 19.8)),
        ((4.2, 19.8), (4.2, 21.9), (5.4, 23.5), (7.6, 23.7)),
        ((7.6, 23.7), (7.6, 25.8), (9.3, 27.2), (11.6, 27.2)),
        ((11.6, 27.2), (13.6, 27.2), (15.2, 26.1), (15.2, 23.8)),
    ]
    pts: List[Tuple[float, float]] = []
    for p0, p1, p2, p3 in curves:
        for i in range(steps_per_curve):
            t = i / steps_per_curve
            u = 1.0 - t
            x = (u ** 3) * p0[0] + 3 * (u ** 2) * t * p1[0] + 3 * u * (t ** 2) * p2[0] + (t ** 3) * p3[0]
            y = (u ** 3) * p0[1] + 3 * (u ** 2) * t * p1[1] + 3 * u * (t ** 2) * p2[1] + (t ** 3) * p3[1]
            pts.append((32.0 - x if mirror else x, y))
    pts.append((32.0 - 15.2 if mirror else 15.2, 23.8))
    return pts


def _scanline_intervals(poly: List[Tuple[float, float]], y: float) -> List[Tuple[float, float]]:
    xs: List[float] = []
    n = len(poly)
    for i in range(n):
        x0, y0 = poly[i]
        x1, y1 = poly[(i + 1) % n]
        if (y0 <= y < y1) or (y1 <= y < y0):
            t = (y - y0) / (y1 - y0)
            xs.append(x0 + t * (x1 - x0))
    xs.sort()
    return [(xs[i], xs[i + 1]) for i in range(0, len(xs) - 1, 2)]


def _render_brain_icon_rgba(size: int, full_bleed: bool = False) -> bytearray:
    """Render the split Ceramic Frost / Steel Blue brain icon matching web/icon.svg."""
    buf = bytearray(size * size * 4)
    left_poly = _sample_brain_hemisphere_poly(mirror=False)
    right_poly = _sample_brain_hemisphere_poly(mirror=True)

    def steel_blue(vy: float) -> Tuple[float, float, float]:
        # Matches #537596 -> #3E5C78 over full height (0..32) or tile height (1..31)
        t = max(0.0, min(1.0, (vy / 32.0) if full_bleed else ((vy - 1.0) / 30.0)))
        return (
            0x53 + (0x3E - 0x53) * t,
            0x75 + (0x5C - 0x75) * t,
            0x96 + (0x78 - 0x96) * t,
        )

    def tile_sdf(vx: float, vy: float) -> float:
        # Rounded rect x=1..31, y=1..31, rx=7
        cx, cy = 16.0, 16.0
        hx, hy, rad = 15.0 - 7.0, 15.0 - 7.0, 7.0
        qx = abs(vx - cx) - hx
        qy = abs(vy - cy) - hy
        return math.hypot(max(qx, 0.0), max(qy, 0.0)) + min(max(qx, qy), 0.0) - rad

    # 4x vertical supersampling per pixel row for crisp anti-aliased brain curves
    sub_offsets = (0.125, 0.375, 0.625, 0.875)
    inv_px = 32.0 / size

    for iy in range(size):
        row_off = iy * size * 4
        # Precompute scanline intervals for the 4 vertical sub-samples
        sub_rows = []
        for sy in sub_offsets:
            vy = (iy + sy) * inv_px
            l_iv = _scanline_intervals(left_poly, vy)
            r_iv = _scanline_intervals(right_poly, vy)
            sb = steel_blue(vy)
            sub_rows.append((vy, l_iv, r_iv, sb))

        for ix in range(size):
            ar = ag = ab = aa = 0.0
            for vy, l_iv, r_iv, sb in sub_rows:
                for sx in sub_offsets:
                    vx = (ix + sx) * inv_px
                    if not full_bleed:
                        d = tile_sdf(vx, vy)
                        if d > 0.0:
                            continue
                    # Base split tile color
                    if vx < 16.0:
                        cr, cg, cb = 244.0, 247.0, 250.0  # #F4F7FA
                        for xa, xb in l_iv:
                            if xa <= vx <= xb:
                                cr, cg, cb = sb
                                break
                    else:
                        cr, cg, cb = sb
                        for xa, xb in r_iv:
                            if xa <= vx <= xb:
                                cr, cg, cb = 255.0, 255.0, 255.0
                                break
                    # Subtle inner border stroke (x=1.5..30.5, stroke-width=1, #94A3B8 @ 0.38)
                    if not full_bleed and d >= -1.0:
                        sa = 0.38
                        cr = cr * (1.0 - sa) + 0x94 * sa
                        cg = cg * (1.0 - sa) + 0xA3 * sa
                        cb = cb * (1.0 - sa) + 0xB8 * sa
                    ar += cr
                    ag += cg
                    ab += cb
                    aa += 1.0

            if aa > 0.0:
                idx = row_off + ix * 4
                buf[idx] = int(round(ar / aa))
                buf[idx + 1] = int(round(ag / aa))
                buf[idx + 2] = int(round(ab / aa))
                buf[idx + 3] = int(round((aa / 16.0) * 255.0))

    return buf


def generate_pwa_icons(web_wasm_dir: Path) -> None:
    """Generate crisp full-bleed PWA PNG icons matching web/icon.svg into gitignored web/wasm/."""
    specs = [
        ("apple-touch-icon.png", 180, True),
        ("icon-192.png", 192, True),
        ("icon-512.png", 512, True),
    ]
    for filename, sz, full_bleed in specs:
        rgba = _render_brain_icon_rgba(sz, full_bleed=full_bleed)
        _write_rgba_png(web_wasm_dir / filename, sz, sz, rgba)


def main() -> int:
    repo_root = Path(__file__).resolve().parent.parent
    parser = argparse.ArgumentParser(description="Compile brainage-web TUs to wasm32 .o and audit symbols.")
    parser.add_argument("--emsdk", type=Path, default=None, help="Path to emsdk root (default: $EMSDK or PATH)")
    parser.add_argument("--jobs", type=int, default=os.cpu_count() or 4, help="Parallel compile workers (default: CPU count)")
    parser.add_argument("--opt", default="-O2", help="Optimization flag (default: -O2)")
    parser.add_argument("--sources", type=Path, default=repo_root / "tools/sources_web.json")
    parser.add_argument("--audit-out", type=Path, default=repo_root / "local/reports/milestone1_1_unresolved_symbols.json")
    parser.add_argument("--no-audit", action="store_true", help="Skip llvm-nm symbol audit")
    parser.add_argument("--audit-only", action="store_true", help="Skip compilation and audit existing build/obj/*.o")
    parser.add_argument("--no-link", action="store_true", help="Skip linking build/brainage.js + brainage.wasm")
    parser.add_argument("--rebuild", action="store_true", help="Force recompile of all TUs")
    parser.add_argument("--copy-web", action="store_true", help="Copy build/brainage.{js,wasm}, manifest, and PWA icons to web/wasm/")
    parser.add_argument("--mp-server-url", default="", help="Optional production multiplayer server URL written to gitignored web/wasm/mp-config.js")
    parser.add_argument("--client-tag", default="byor", help="Optional lowercase client tag written to gitignored web/wasm/mp-config.js (default: byor)")
    args = parser.parse_args()

    emsdk_root, emcc_cmd, empp_cmd, llvm_nm = find_emsdk(args.emsdk)
    env = build_emsdk_env(emsdk_root)

    spec = json.loads(args.sources.read_text(encoding="utf-8"))
    tus: List[str] = []
    tus.extend(spec["game_tus"])
    tus.extend(spec["middleware_tus"])
    tus.append(spec["bss_tu"])
    tus.extend(spec["platform_tus"])

    include_dirs = [
        str(repo_root / "src/decomp/include"),
        str(repo_root / "src/decomp/game"),
        str(repo_root / "src/decomp/middleware/asr_hmm"),
        str(repo_root / "src/decomp/middleware/decuma"),
        str(repo_root / "src/decomp/middleware/shared"),
        str(repo_root / "src/platform"),
        str(repo_root / "src/platform/generated"),
    ]
    force_include = str(repo_root / "src/platform/nds_mmio.h")
    obj_root = repo_root / "build/obj"
    obj_root.mkdir(parents=True, exist_ok=True)

    obj_paths: List[Tuple[str, Path]] = []

    if args.audit_only:
        for tu in tus:
            op = obj_root / (tu + ".o")
            if not op.exists():
                print(f"ERROR: Missing object file for --audit-only: {op}", file=sys.stderr)
                return 1
            obj_paths.append((tu, op))
        print(f"Auditing {len(obj_paths)} existing .o files via {llvm_nm} ...")
    else:
        t0 = time.time()
        toolchain_label = str(emsdk_root) if emsdk_root else " ".join(emcc_cmd)
        print(f"Compiling {len(tus)} TUs to wasm32 ({args.opt}, jobs={args.jobs}) via {toolchain_label} ...")

        failures: List[Tuple[str, int, str]] = []
        warnings_tus = 0
        cached_tus = 0

        with concurrent.futures.ThreadPoolExecutor(max_workers=args.jobs) as ex:
            futs = [
                ex.submit(
                    compile_tu,
                    tu,
                    repo_root,
                    obj_root,
                    emcc_cmd,
                    empp_cmd,
                    env,
                    include_dirs,
                    force_include,
                    args.opt,
                    args.rebuild,
                )
                for tu in tus
            ]
            for fut in concurrent.futures.as_completed(futs):
                tu_rel, rc, out, obj_path, was_cached = fut.result()
                if rc != 0:
                    failures.append((tu_rel, rc, out))
                else:
                    obj_paths.append((tu_rel, obj_path))
                    if was_cached:
                        cached_tus += 1
                    elif out:
                        warnings_tus += 1

        elapsed = time.time() - t0
        passed = len(obj_paths)
        print(f"Compile finished in {elapsed:.1f}s: {passed}/{len(tus)} succeeded ({cached_tus} cached), {len(failures)} failed ({warnings_tus} compiled TUs with warnings).")

        if failures:
            failures.sort(key=lambda x: x[0])
            print("\n=== COMPILE FAILURES ===")
            for tu_rel, rc, out in failures[:30]:
                print(f"\n--- {tu_rel} (rc={rc}) ---")
                print(out[:1500])
            if len(failures) > 30:
                print(f"\n... and {len(failures) - 30} more failing TUs.")
            fail_log = repo_root / "local/reports/compile_failures.txt"
            fail_log.parent.mkdir(parents=True, exist_ok=True)
            with fail_log.open("w", encoding="utf-8") as f:
                for tu_rel, rc, out in failures:
                    f.write(f"=== {tu_rel} (rc={rc}) ===\n{out}\n\n")
            print(f"Full error log written to: {fail_log}")
            return 1

    if not args.no_audit:
        if llvm_nm is None:
            print("WARNING: llvm-nm not found; skipping symbol audit.", file=sys.stderr)
        else:
            obj_paths.sort(key=lambda x: x[0])
            audit = audit_objects_with_nm(llvm_nm, obj_paths, env)
            args.audit_out.parent.mkdir(parents=True, exist_ok=True)
            args.audit_out.write_text(json.dumps(audit, indent=2) + "\n", encoding="utf-8")
            print(f"\nSymbol audit written to: {args.audit_out}")
            print(f"  Defined extern symbols:   {audit['total_defined_extern_symbols']}")
            print(f"  Duplicate defined syms:   {audit['duplicate_defined_symbols_count']}")
            print(f"  C++ static initializers:  {audit['cpp_static_initializers_detected']}")
            print(f"  Total unresolved symbols: {audit['total_unresolved_symbols']}")
            print("  Unresolved by subsystem:")
            for cat, cnt in audit["unresolved_counts_by_subsystem"].items():
                print(f"    {cat:18s}: {cnt}")

    if not args.no_link and not args.audit_only:
        obj_paths.sort(key=lambda x: x[0])
        build_dir = repo_root / "build"
        out_js = build_dir / "brainage.js"
        out_wasm = build_dir / "brainage.wasm"
        rsp_file = build_dir / "link_objects.rsp"
        rsp_file.write_text("\n".join(str(p).replace("\\", "/") for _, p in obj_paths) + "\n", encoding="utf-8")

        link_cmd = list(emcc_cmd) + [
            f"@{rsp_file}",
            args.opt,
            "--profiling-funcs",
            "--no-entry",
            "-sALLOW_MEMORY_GROWTH=1",
            "-sINITIAL_MEMORY=33554432",
            "-sMODULARIZE=1",
            "-sEXPORT_ES6=1",
            "-sEXPORT_NAME=createBrainAgeModule",
            "-sEMULATE_FUNCTION_POINTER_CASTS=1",
            '-sEXPORTED_RUNTIME_METHODS=["ccall","cwrap","UTF8ToString","HEAPU8","HEAPU16","HEAPU32"]',
            "-o",
            str(out_js),
        ]
        t_link = time.time()
        print(f"\nLinking {len(obj_paths)} objects -> {out_js} + {out_wasm} ...")
        proc = subprocess.run(
            link_cmd,
            cwd=str(repo_root),
            env=env,
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
            creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0),
        )
        link_out = (proc.stdout + "\n" + proc.stderr).strip()
        if link_out:
            print(link_out[:4000])
        if proc.returncode != 0:
            print(f"LINK FAILED (rc={proc.returncode})", file=sys.stderr)
            return proc.returncode
        wasm_sz = out_wasm.stat().st_size if out_wasm.exists() else 0
        js_sz = out_js.stat().st_size if out_js.exists() else 0
        print(f"Link succeeded in {time.time() - t_link:.1f}s: brainage.wasm = {wasm_sz:,} bytes ({wasm_sz / 1024:.1f} KiB), brainage.js = {js_sz:,} bytes.")

        if args.copy_web:
            web_wasm_dir = repo_root / "web" / "wasm"
            web_wasm_dir.mkdir(parents=True, exist_ok=True)
            shutil.copy2(out_js, web_wasm_dir / "brainage.js")
            shutil.copy2(out_wasm, web_wasm_dir / "brainage.wasm")
            manifest_src = repo_root / "assets" / "nitrofs_manifest.json"
            if manifest_src.exists():
                shutil.copy2(manifest_src, web_wasm_dir / "nitrofs_manifest.json")
            generate_pwa_icons(web_wasm_dir)
            mp_url = (args.mp_server_url or "").strip().rstrip("/")
            raw_tag = (args.client_tag or "byor").strip().lower()
            client_tag = re.sub(r"[^a-z0-9_-]", "", raw_tag)[:24] or "byor"
            mp_cfg = web_wasm_dir / "mp-config.js"
            mp_cfg.write_text(
                "// Auto-generated by build_wasm.py (not tracked in Git)\n"
                f"export const MP_SERVER_URL = {json.dumps(mp_url)};\n"
                f"export const MP_CLIENT_TAG = {json.dumps(client_tag)};\n"
                "export const serverUrl = MP_SERVER_URL;\n"
                "export const clientTag = MP_CLIENT_TAG;\n",
                encoding="utf-8",
            )
            print(f"Copied brainage.js, brainage.wasm, manifest, mp-config.js, and generated PWA icons in {web_wasm_dir}")

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
