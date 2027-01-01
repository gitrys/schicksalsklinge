#!/usr/bin/env python3
"""
bauen_web.py - Baut DSA 1: Die Schicksalsklinge (Spielquellen aus Port/ bzw. Nativ/) mit Emscripten (emcc/em++)
fuer alle drei Fix-Stufen (ORIG, WICHTIG, ALLES) nach Web/dist/.

Verwendung:
    python3 Web/bauen_web.py               # baut alle 3 Stufen (ORIG, WICHTIG, ALLES) nach Web/dist/
    python3 Web/bauen_web.py alles         # baut nur FIX_BUGS=2 (index.js/.wasm + schick_alles.js/.wasm)
    python3 Web/bauen_web.py wichtig       # baut nur FIX_BUGS=1 (schick_wichtig.js/.wasm)
    python3 Web/bauen_web.py original      # baut nur FIX_BUGS=0 (schick_orig.js/.wasm)
"""

from __future__ import annotations

from concurrent.futures import ThreadPoolExecutor, as_completed
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

WEB_DIR = Path(__file__).resolve().parent
# Spielquellen: dieselben wie fuer die native Fassung (Projekt: Port/, Repo: Nativ/). Hier liegt nur, was der Browser eigen hat.
SPIEL_DIR = next((d for d in (WEB_DIR.parent / "Port", WEB_DIR.parent / "Nativ") if (d / "src").is_dir()), WEB_DIR.parent / "Nativ")
PLATFORM_DIR = WEB_DIR / "platform"
SRC_WEB_DIR = WEB_DIR / "src_web"
DIST_DIR = WEB_DIR / "dist"
STAGE_DIR = Path(os.environ.get("SCHICK_WEB_BUILD", "/tmp/schick_web_build"))

EMSDK_ROOT = Path(os.environ.get("EMSDK") or Path.home() / "emsdk")
EMCC_DIR = EMSDK_ROOT / "upstream" / "emscripten"
NODE_BIN_DIRS = list((EMSDK_ROOT / "node").glob("*/bin"))

STUFEN = {
    "original": (0, "schick_orig.js"),
    "wichtig":  (1, "schick_wichtig.js"),
    "alles":    (2, "index.js"),
}

EXPORTED_FUNCTIONS = ",".join([
    "_main",
    "_dsa_platform_sync_savegames",
    "_dsa_platform_get_music_mode",
    "_dsa_platform_set_music_mode",
    "_dsa_web_inject_mouse",
    "_dsa_web_inject_key",
    "_dsa_web_get_poll_step",
    "_dsa_web_get_audio_frames",
    "_dsa_web_get_music_notes",
    "_dsa_web_get_voc_plays",
    "_dsa_web_get_audio_underruns",
    "_dsa_web_get_max_switch_block_ms",
    "_dsa_web_get_last_switch_block_ms",
    "_dsa_web_reset_audio_perf_stats",
    "_dsa_web_set_probenlog",
    "_dsa_web_get_probenlog",
    "_dsa_web_set_volume",
    "_dsa_web_get_volume",
    "_dsa_web_reload_savegame_names",
    "_dsa_platform_set_fast_replay",
])


def build_env() -> dict[str, str]:
    env = os.environ.copy()
    extra_paths = [str(EMCC_DIR), str(EMSDK_ROOT)]
    for nb in NODE_BIN_DIRS:
        extra_paths.append(str(nb))
    env["PATH"] = ":".join(extra_paths) + ":" + env.get("PATH", "")
    env["EMSDK"] = str(EMSDK_ROOT)
    return env


def run_cmd(args: list[str], cwd: Path, env: dict[str, str]) -> None:
    res = subprocess.run(
        args,
        cwd=str(cwd),
        env=env,
        stdin=subprocess.DEVNULL,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        text=True,
    )
    if res.returncode != 0:
        print(f"\n--- FEHLER bei Befehl: {' '.join(args)} ---\n{res.stdout}", file=sys.stderr)
        raise RuntimeError(f"Befehl fehlgeschlagen (rc={res.returncode})")


def sync_stage() -> None:
    STAGE_DIR.mkdir(parents=True, exist_ok=True)
    # Reihenfolge: die Browser-Plattformdatei ersetzt die native
    for src_sub, sub in ((SPIEL_DIR / "src", "src"), (SPIEL_DIR / "platform", "platform"),
                         (SPIEL_DIR / "third_party", "third_party"), (PLATFORM_DIR, "platform")):
        dst_sub = STAGE_DIR / sub
        for item in src_sub.rglob("*"):
            if item.is_file():
                rel = item.relative_to(src_sub)
                target = dst_sub / rel
                if src_sub != PLATFORM_DIR and sub == "platform" and (PLATFORM_DIR / rel).exists():
                    continue
                target.parent.mkdir(parents=True, exist_ok=True)
                b = item.read_bytes()
                if not target.exists() or target.read_bytes() != b:
                    target.write_bytes(b)
    shutil.copy2(SRC_WEB_DIR / "pre.js", STAGE_DIR / "pre.js")


def compile_platform(env: dict[str, str]) -> list[str]:
    obj_plat = STAGE_DIR / "obj_plat"
    obj_plat.mkdir(parents=True, exist_ok=True)
    prefix_flags = [
        f"-ffile-prefix-map={STAGE_DIR}=.",
        f"-ffile-prefix-map={EMSDK_ROOT}=emsdk",
    ]
    tasks = [
        (
            "vgalib.c",
            STAGE_DIR / "platform/vgalib.c",
            obj_plat / "vgalib.o",
            ["emcc", "-std=gnu99", "-O2", "-sUSE_SDL=2", *prefix_flags, "-Isrc", "-Iplatform", "-c", "platform/vgalib.c", "-o", "obj_plat/vgalib.o"],
        ),
        (
            "stb_vorbis.c",
            STAGE_DIR / "third_party/stb_vorbis/stb_vorbis.c",
            obj_plat / "stb_vorbis.o",
            ["emcc", "-std=gnu99", "-O2", "-w", *prefix_flags, "-c", "third_party/stb_vorbis/stb_vorbis.c", "-o", "obj_plat/stb_vorbis.o"],
        ),
        (
            "dbopl.cpp",
            STAGE_DIR / "third_party/dbopl/dbopl.cpp",
            obj_plat / "dbopl.o",
            ["em++", "-O2", *prefix_flags, "-Ithird_party/dbopl", "-c", "third_party/dbopl/dbopl.cpp", "-o", "obj_plat/dbopl.o"],
        ),
        (
            "dsa_platform_sdl2.cpp",
            STAGE_DIR / "platform/dsa_platform_sdl2.cpp",
            obj_plat / "dsa_platform_sdl2.o",
            ["em++", "-O2", "-sUSE_SDL=2", *prefix_flags, "-Iplatform", "-Ithird_party/dbopl", "-c", "platform/dsa_platform_sdl2.cpp", "-o", "obj_plat/dsa_platform_sdl2.o"],
        ),
        (
            "dsa_intro.cpp",
            STAGE_DIR / "platform/dsa_intro.cpp",
            obj_plat / "dsa_intro.o",
            ["em++", "-O2", "-sUSE_SDL=2", *prefix_flags, "-Iplatform", "-c", "platform/dsa_intro.cpp", "-o", "obj_plat/dsa_intro.o"],
        ),
    ]
    h_mtime = max((p.stat().st_mtime for p in (STAGE_DIR / "platform").glob("*.h")), default=0.0)
    for name, src_p, obj_p, cmd in tasks:
        if obj_p.exists() and obj_p.stat().st_mtime >= max(src_p.stat().st_mtime, h_mtime):
            continue
        print(f"  [Plattform] Kompiliere {name} ...")
        if obj_p.exists():
            obj_p.unlink()
        run_cmd(cmd, cwd=STAGE_DIR, env=env)

    return [f"obj_plat/{t[2].name}" for t in tasks]


def build_stufe(stufe_name: str, fix_bugs: int, out_js_name: str, plat_objs: list[str], env: dict[str, str]) -> None:
    obj_dir = STAGE_DIR / f"obj_fix{fix_bugs}"
    obj_dir.mkdir(parents=True, exist_ok=True)

    c_files = sorted((STAGE_DIR / "src").glob("*.c"))
    h_mtime = max((p.stat().st_mtime for p in (STAGE_DIR / "src").glob("*.h")), default=0.0)

    prefix_flags = [
        f"-ffile-prefix-map={STAGE_DIR}=.",
        f"-ffile-prefix-map={EMSDK_ROOT}=emsdk",
    ]
    base_cflags = [
        "emcc",
        "-std=gnu99",
        "-O2",
        "-fno-strict-overflow",
        "-fpack-struct=1",
        "-fsigned-char",
        "-Wno-incompatible-pointer-types",
        "-Wno-implicit-function-declaration",
        "-Wno-int-conversion",
        "-w",
        "-sUSE_SDL=2",
        *prefix_flags,
        f"-DFIX_BUGS={fix_bugs}",
        "-DFIX_PROBENLOG=1",
        "-DSKIP_COPY_PROTECTION=1",
        "-Isrc",
        "-Isrc/AIL",
        "-Iplatform",
    ]

    to_compile: list[tuple[Path, Path]] = []
    for c_p in c_files:
        o_p = obj_dir / f"{c_p.stem}.o"
        if o_p.exists() and o_p.stat().st_mtime >= max(c_p.stat().st_mtime, h_mtime):
            continue
        to_compile.append((c_p, o_p))

    if to_compile:
        print(f"  [{stufe_name.upper()}] Kompiliere {len(to_compile)} C-Spielmodule (FIX_BUGS={fix_bugs}) parallel ...")
        workers = min(len(to_compile), max(2, os.cpu_count() or 4))

        def _compile_one(item: tuple[Path, Path]) -> str:
            cp, op = item
            if op.exists():
                op.unlink()
            cmd = [*base_cflags, "-c", f"src/{cp.name}", "-o", f"{obj_dir.name}/{op.name}"]
            run_cmd(cmd, cwd=STAGE_DIR, env=env)
            return cp.name

        with ThreadPoolExecutor(max_workers=workers) as pool:
            futures = [pool.submit(_compile_one, it) for it in to_compile]
            for fut in as_completed(futures):
                fut.result()

    all_objs = [f"{obj_dir.name}/{c_p.stem}.o" for c_p in c_files] + plat_objs
    out_js_stage = STAGE_DIR / out_js_name
    out_wasm_stage = STAGE_DIR / (Path(out_js_name).stem + ".wasm")
    for p in (out_js_stage, out_wasm_stage):
        if p.exists():
            p.unlink()

    print(f"  [{stufe_name.upper()}] Linke {out_js_name} + {out_wasm_stage.name} ...")
    link_cmd = [
        "em++",
        "-O2",
        *all_objs,
        "-o",
        out_js_name,
        "-sUSE_SDL=2",
        "-sASYNCIFY",
        "-sASYNCIFY_STACK_SIZE=65536",
        "-sALLOW_MEMORY_GROWTH=1",
        "-sINITIAL_MEMORY=33554432",
        "-sSTACK_SIZE=1048576",
        "-sFORCE_FILESYSTEM=1",
        "-lidbfs.js",
        "--pre-js",
        "pre.js",
        "-sEXPORTED_RUNTIME_METHODS=FS,callMain,UTF8ToString",
        f"-sEXPORTED_FUNCTIONS={EXPORTED_FUNCTIONS}",
    ]
    run_cmd(link_cmd, cwd=STAGE_DIR, env=env)

    # Neutrale Bereinigung etwaiger Kommentarzeilen mit Pfaden in der erzeugten JS-Datei
    js_txt = out_js_stage.read_text(encoding="utf-8")
    js_txt = re.sub(r"^[ \t]*// (?:end )?include: .*$\n?", "", js_txt, flags=re.M)
    js_txt = js_txt.replace("/" + "home/web_user", "/spiel")
    out_js_stage.write_text(js_txt, encoding="utf-8")

    DIST_DIR.mkdir(parents=True, exist_ok=True)
    shutil.copy2(out_js_stage, DIST_DIR / out_js_name)
    shutil.copy2(out_wasm_stage, DIST_DIR / out_wasm_stage.name)
    print(f"  [{stufe_name.upper()}] Fertig: Web/dist/{out_js_name} ({(DIST_DIR / out_js_name).stat().st_size:,} B), "
          f"Web/dist/{out_wasm_stage.name} ({(DIST_DIR / out_wasm_stage.name).stat().st_size:,} B)")


def main() -> int:
    gewaehlt = ["original", "wichtig", "alles"]
    if len(sys.argv) > 1:
        arg = sys.argv[1].lower()
        if arg in STUFEN:
            gewaehlt = [arg]
        elif arg == "alle_stufen":
            gewaehlt = ["original", "wichtig", "alles"]
        else:
            print(f"Unbekannte Stufe: {arg}", file=sys.stderr)
            return 2

    env = build_env()
    print(f"[1/4] Kopiere {SPIEL_DIR.name}/ und {WEB_DIR.name}/platform/ nach {STAGE_DIR} ...")
    sync_stage()

    print("[2/4] Kompiliere gemeinsame SDL2-/Audio-Plattformmodule ...")
    plat_objs = compile_platform(env)

    print("[3/4] Kompiliere und linke WebAssembly-Stufen ...")
    for stufe in gewaehlt:
        fix_bugs, out_js = STUFEN[stufe]
        build_stufe(stufe, fix_bugs, out_js, plat_objs, env)

    print("[4/4] Kopiere index.html, daten.js und fflate.min.js nach Web/dist/ ...")
    DIST_DIR.mkdir(parents=True, exist_ok=True)
    for dup in ("schick_alles.js", "schick_alles.wasm"):
        dup_p = DIST_DIR / dup
        if dup_p.exists():
            dup_p.unlink()
    shutil.copy2(SRC_WEB_DIR / "index.html", DIST_DIR / "index.html")
    shutil.copy2(SRC_WEB_DIR / "Probenlog_Schicksalsklinge.html", DIST_DIR / "Probenlog_Schicksalsklinge.html")
    shutil.copy2(SRC_WEB_DIR / "daten.js", DIST_DIR / "daten.js")
    shutil.copy2(SRC_WEB_DIR / "fflate.min.js", DIST_DIR / "fflate.min.js")
    shutil.copy2(SRC_WEB_DIR / "spielstand_umzug.js", DIST_DIR / "spielstand_umzug.js")
    shutil.copy2(SPIEL_DIR / "SCHICK.DAT.ndp", DIST_DIR / "SCHICK.DAT.ndp")
    shutil.copy2(SRC_WEB_DIR / "COPYING", DIST_DIR / "COPYING")

    # Synchronisiere Web/pages/ fuer GitHub Pages (B4)
    pages_dir = WEB_DIR / "pages"
    if pages_dir.exists():
        shutil.rmtree(pages_dir)
    pages_dir.mkdir(parents=True, exist_ok=True)
    for f in sorted(DIST_DIR.iterdir()):
        if f.is_file():
            shutil.copy2(f, pages_dir / f.name)
    (pages_dir / ".nojekyll").write_text("", encoding="utf-8")
    print("Web-Build und Web/pages/ erfolgreich abgeschlossen.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
