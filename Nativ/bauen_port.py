#!/usr/bin/env python3
"""
bauen_port.py - Gesamtbau-Skript fuer den nativen 32-Bit-Windows-Port (Etappe 1)
von DSA 1: Die Schicksalsklinge (CD-Version 3.02 de).

Verwendung:
    python3 Port/bauen_port.py                  # baut FIX_BUGS=2 (alles) -> SCHICK_PORT.EXE + SCHICK_PORT_ALLES.EXE
    python3 Port/bauen_port.py wichtig          # baut FIX_BUGS=1         -> SCHICK_PORT.EXE + SCHICK_PORT_WICHTIG.EXE
    python3 Port/bauen_port.py original         # baut FIX_BUGS=0         -> SCHICK_PORT.EXE + SCHICK_PORT_ORIG.EXE
    python3 Port/bauen_port.py alle_stufen      # baut alle 3 Stufen (ORIG, WICHTIG, ALLES + SCHICK_PORT.EXE)
    python3 Port/bauen_port.py alles -DFIX_0042=0 -DSKIP_COPY_PROTECTION=0

Linux (64 Bit, K117):
    python3 bauen_port.py alle_stufen --linux --build-dir=/tmp/schick_bau --out-dir=build_linux
    -> SCHICK_PORT_ORIG, SCHICK_PORT_WICHTIG, SCHICK_PORT_ALLES, SCHICK_PORT (= ALLES) im --out-dir
       (Standard build/). Lader /lib64/ld-linux-x86-64.so.2, RPATH nur $ORIGIN/lib; nach dem Linken wird das
       geprueft. Fuer ein Paket immer einen leeren --build-dir nehmen. Paket: tools/paket_linux.py (BAUEN_LINUX.md).

Ablauf:
1. Fuehrt Port/tools/prepare_sources.py aus (kopiert Quelle/ dieser Fassung (MooMoo)
   nach Port/src/, erzeugt datseg_status.h und wendet die nativen Port-Anpassungen
   in #if !defined(__BORLANDC__) Zweigen an; Quelle/ bleibt unangetastet).
2. Kompiliert die 110 C-Module des Spiels sowie die SDL2-Plattformschicht parallel mit
   32-Bit-MinGW-GCC (-m32 -fpack-struct=1 -fsigned-char) im Arbeitsverzeichnis
   SCHICK_BUILD_DIR (oder --build-dir=...).
3. Linkt das native Windows-Executable nach Port/build/.
"""

from __future__ import annotations

from concurrent.futures import ThreadPoolExecutor, as_completed
import json
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

PORT_DIR = Path(__file__).resolve().parent
ROOT_DIR = PORT_DIR.parent if (PORT_DIR.parent / "Quelle").exists() else PORT_DIR.parent.parent


def _default_win_root() -> Path:
    if os.name == "nt":
        return Path(os.environ.get("SystemDrive", "C:") + "\\")
    parts = PORT_DIR.parts
    if len(parts) >= 3 and parts[1] == "mnt" and len(parts[2]) == 1:
        return Path("/") / parts[1] / parts[2]
    return Path("/tmp")


_WIN_ROOT = _default_win_root()
WIN_BUILD_DIR = Path(
    os.environ.get("SCHICK_BUILD_DIR", str(_WIN_ROOT / "Windows" / "Temp" / "schick_port_build"))
)
MINGW_BIN_WSL = os.environ.get(
    "SCHICK_MINGW_BIN",
    str(_WIN_ROOT / "Program Files (x86)" / "Embarcadero" / "Dev-Cpp" / "TDM-GCC-64" / "bin"),
)

STUFEN = {
    "original": (0, "SCHICK_PORT_ORIG.EXE"),
    "0":        (0, "SCHICK_PORT_ORIG.EXE"),
    "wichtig":  (1, "SCHICK_PORT_WICHTIG.EXE"),
    "1":        (1, "SCHICK_PORT_WICHTIG.EXE"),
    "alles":    (2, "SCHICK_PORT_ALLES.EXE"),
    "2":        (2, "SCHICK_PORT_ALLES.EXE"),
}


def run_cmd_win(cmd_str: str, cwd: Path = WIN_BUILD_DIR) -> tuple[int, str]:
    env = os.environ.copy()
    home_local_bin = str(Path.home() / ".local" / "bin")
    env["PATH"] = f"{home_local_bin}:{MINGW_BIN_WSL}:{env.get('PATH', '')}"
    env["WSLENV"] = "PATH/l"
    res = subprocess.run(
        ["bash", "-c", cmd_str],
        cwd=str(cwd),
        env=env,
        stdin=subprocess.DEVNULL,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        text=True,
        encoding="latin-1",
    )
    return res.returncode, res.stdout




def toolchain_ordner(arch_flag: str = "-m64") -> Path | None:
    """Wurzel einer ausgepackten Ubuntu-Toolchain (GCC 15, SDL2) oder None (dann gcc/g++ des Systems).

    SCHICK_TOOLCHAIN=ORDNER legt sie fest. Sonst gilt der Ordner, in dem der Compiler (ggf. ein Wrapper in
    ~/.local/bin) libSDL2.so findet: <Wurzel>/usr/lib/<Triplet>/libSDL2.so, sofern dort auch der GCC 15 liegt.
    """
    if os.environ.get("SCHICK_TOOLCHAIN"):
        return Path(os.environ["SCHICK_TOOLCHAIN"])
    env = os.environ.copy()
    env["PATH"] = f"{Path.home() / '.local' / 'bin'}:{env.get('PATH', '')}"
    try:
        aus = subprocess.run(["bash", "-c", f"g++ {arch_flag} -print-file-name=libSDL2.so"], env=env, text=True,
                             stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, timeout=60).stdout.strip()
    except (OSError, subprocess.SubprocessError):
        return None
    p = Path(os.path.normpath(aus)) if aus and os.path.isabs(aus) else None
    if p is None or not p.exists() or len(p.parents) < 4:
        return None
    wurzel = p.parents[3]
    return wurzel if wurzel != Path("/") and (wurzel / "usr/bin/x86_64-linux-gnu-g++-15").exists() else None


LINUX_LADER = {"-m64": "/lib64/ld-linux-x86-64.so.2", "-m32": "/lib/ld-linux.so.2"}
LINUX_OUT_DIR: Path | None = None  # --out-dir=... (Standard: build/ neben diesem Skript)


def linux_toolchain(arch_flag: str) -> tuple[str, str, list[str]]:
    """C++-Compiler, Include-Schalter und Bibliotheksordner (nur fuer -rpath-link) der Linux-Toolchain.

    Gibt es eine ausgepackte Ubuntu-Toolchain (toolchain_ordner), wird sie benutzt (so entstand das Paket),
    sonst gcc/g++ des Systems (z. B. Pakete g++ und libsdl2-dev).
    """
    tc = toolchain_ordner(arch_flag)
    if tc is None:
        return "g++", "", []
    tc_inc = (
        f"-isystem {tc}/usr/include/c++/15 "
        f"-isystem {tc}/usr/include/x86_64-linux-gnu/c++/15 "
        f"-isystem {tc}/usr/include/x86_64-linux-gnu "
        f"-isystem {tc}/usr/include/SDL2 "
        f"-isystem {tc}/usr/include"
    )
    cxx = (
        f"{tc}/usr/bin/x86_64-linux-gnu-g++-15 "
        f"-B{tc}/usr/libexec/gcc/x86_64-linux-gnu/15 "
        f"-B{tc}/usr/lib/gcc/x86_64-linux-gnu/15 "
        f"-B{tc}/usr/lib/x86_64-linux-gnu "
        f"-L{tc}/usr/lib/x86_64-linux-gnu "
        f"-L{tc}/lib/x86_64-linux-gnu"
    )
    libdirs = [f"{tc}/usr/lib/x86_64-linux-gnu", f"{tc}/usr/lib/x86_64-linux-gnu/pulseaudio", f"{tc}/lib/x86_64-linux-gnu"]
    return cxx, tc_inc, libdirs


def elf_lader_und_suchpfade(pfad: Path) -> tuple[str, list[str]]:
    """Programm-Interpreter (Lader) und alle RPATH/RUNPATH-Eintraege einer ELF-Datei (32 oder 64 Bit)."""
    import struct
    d = pfad.read_bytes()
    if d[:4] != b"\x7fELF":
        raise RuntimeError(f"{pfad.name} ist keine ELF-Datei.")
    b64 = d[4] == 2
    if b64:
        e_phoff = struct.unpack_from("<Q", d, 32)[0]
        e_phentsize, e_phnum = struct.unpack_from("<HH", d, 54)
    else:
        e_phoff = struct.unpack_from("<I", d, 28)[0]
        e_phentsize, e_phnum = struct.unpack_from("<HH", d, 42)
    lader, loads, dyn = "", [], None
    for i in range(e_phnum):
        o = e_phoff + i * e_phentsize
        if b64:
            p_type, _, p_offset, p_vaddr, _, p_filesz = struct.unpack_from("<IIQQQQ", d, o)
        else:
            p_type, p_offset, p_vaddr, _, p_filesz = struct.unpack_from("<IIIII", d, o)
        if p_type == 3:
            lader = d[p_offset:p_offset + p_filesz].split(b"\0")[0].decode("latin-1")
        elif p_type == 1:
            loads.append((p_vaddr, p_offset, p_filesz))
        elif p_type == 2:
            dyn = (p_offset, p_filesz)
    pfade: list[str] = []
    if dyn:
        fmt, gr = ("<qQ", 16) if b64 else ("<iI", 8)
        eintraege = [struct.unpack_from(fmt, d, dyn[0] + k) for k in range(0, dyn[1], gr)]
        strtab_va = next(v for t, v in eintraege if t == 5)
        strtab = next(off + strtab_va - va for va, off, sz in loads if va <= strtab_va < va + sz)
        for t, v in eintraege:
            if t in (15, 29):
                pfade += d[strtab + v:d.index(b"\0", strtab + v)].decode("latin-1").split(":")
    return lader, pfade


def pruefe_elf_pfade(pfad: Path, arch_flag: str) -> None:
    """Abbruch, wenn das Programm einen anderen Lader als den Standardort oder einen Suchpfad ausser $ORIGIN enthaelt
    (z. B. /tmp/... einer ausgepackten Toolchain - so ein Programm startet auf keinem anderen Rechner)."""
    lader, pfade = elf_lader_und_suchpfade(pfad)
    soll = LINUX_LADER.get(arch_flag, LINUX_LADER["-m64"])
    fremd = [p for p in pfade if not p.startswith("$ORIGIN")]
    if lader != soll or fremd or not pfade:
        raise RuntimeError(f"{pfad.name}: Lader '{lader}' (Soll {soll}), Suchpfade {pfade} - nicht verteilbar.")
    print(f"      Pruefung: Lader {lader}, RPATH {':'.join(pfade)}")


def build_stufe_linux(fix_bugs: int, bin_name: str, extra_defines: list[str], copy_to_default: bool, linux_build_dir: Path, arch_flag: str = "-m64") -> Path:
    obj_dir = linux_build_dir / f"obj_linux_fix{fix_bugs}"
    obj_dir.mkdir(parents=True, exist_ok=True)

    def_flags = [f"-DFIX_BUGS={fix_bugs}", "-DSKIP_COPY_PROTECTION=1"] + extra_defines
    def_str = " ".join(def_flags)

    cxx_linux, tc_inc, tc_libdirs = linux_toolchain(arch_flag)
    c_files = sorted((linux_build_dir / "src").glob("*.c"))
    h_mtime = max((p.stat().st_mtime for p in (linux_build_dir / "src").glob("*.h")), default=0.0)
    dirty_c: list[str] = []

    for c_path in c_files:
        stem = c_path.stem
        obj_path = obj_dir / f"{stem}.o"
        if obj_path.exists() and obj_path.stat().st_mtime >= max(c_path.stat().st_mtime, h_mtime):
            continue
        dirty_c.append(f"../src/{c_path.name}")

    if dirty_c:
        print(f"      [Linux 64-Bit] Kompiliere {len(dirty_c)} Spiel-Module fuer FIX_BUGS={fix_bugs} ({bin_name})...")
        c_rsp = obj_dir / "dirty_c.rsp"
        c_rsp.write_text("\n".join(dirty_c) + "\n", encoding="utf-8")
        batch_cmd = (
            f"gcc {arch_flag} -std=gnu99 -O2 -fno-strict-overflow -fno-aggressive-loop-optimizations -fpack-struct=1 -fsigned-char -w "
            f"{def_str} -I../src -I../src/AIL -I../platform {tc_inc} "
            f"-c @dirty_c.rsp"
        )
        rc, out = run_cmd_win(batch_cmd, cwd=obj_dir)
        if rc != 0:
            print(f"\n--- FEHLER beim Kompilieren (Linux) ---\n{out}", file=sys.stderr)
            raise RuntimeError("Spiel-Module konnten nicht fuer Linux uebersetzt werden.")

    plat_defs = [
        (
            "vgalib.c",
            linux_build_dir / "platform/vgalib.c",
            f"gcc {arch_flag} -std=gnu99 -O2 -Isrc -Iplatform {tc_inc} "
            f"-c platform/vgalib.c -o {obj_dir.name}/vgalib.o",
            obj_dir / "vgalib.o",
        ),
        (
            "stb_vorbis.c",
            linux_build_dir / "third_party/stb_vorbis/stb_vorbis.c",
            f"gcc {arch_flag} -std=gnu99 -O2 -w {tc_inc} "
            f"-c third_party/stb_vorbis/stb_vorbis.c -o {obj_dir.name}/stb_vorbis.o",
            obj_dir / "stb_vorbis.o",
        ),
        (
            "dbopl.cpp",
            linux_build_dir / "third_party/dbopl/dbopl.cpp",
            f"{cxx_linux} {arch_flag} -O2 -Ithird_party/dbopl {tc_inc} "
            f"-c third_party/dbopl/dbopl.cpp -o {obj_dir.name}/dbopl.o",
            obj_dir / "dbopl.o",
        ),
        (
            "dsa_platform_sdl2.cpp",
            linux_build_dir / "platform/dsa_platform_sdl2.cpp",
            f"{cxx_linux} {arch_flag} -O2 -Iplatform -Ithird_party/dbopl {tc_inc} "
            f"-c platform/dsa_platform_sdl2.cpp -o {obj_dir.name}/dsa_platform_sdl2.o",
            obj_dir / "dsa_platform_sdl2.o",
        ),
        (
            "dsa_intro.cpp",
            linux_build_dir / "platform/dsa_intro.cpp",
            f"{cxx_linux} {arch_flag} -O2 -Iplatform {tc_inc} "
            f"-c platform/dsa_intro.cpp -o {obj_dir.name}/dsa_intro.o",
            obj_dir / "dsa_intro.o",
        ),
    ]
    for pname, psrc, pcmd, pobj in plat_defs:
        if pobj.exists() and pobj.stat().st_mtime >= psrc.stat().st_mtime:
            continue
        print(f"      [Linux 64-Bit] Kompiliere Plattform-Modul {pname}...")
        rc, out = run_cmd_win(pcmd, cwd=linux_build_dir)
        if rc != 0:
            print(f"\n--- FEHLER in {pname} ---\n{out}", file=sys.stderr)
            raise RuntimeError(f"{pname} konnte nicht fuer Linux uebersetzt werden.")

    rsp_file = linux_build_dir / f"objs_linux_fix{fix_bugs}.rsp"
    rsp_items = [f"{obj_dir.name}/{p.stem}.o" for p in c_files] + [
        f"{obj_dir.name}/vgalib.o",
        f"{obj_dir.name}/stb_vorbis.o",
        f"{obj_dir.name}/dbopl.o",
        f"{obj_dir.name}/dsa_platform_sdl2.o",
        f"{obj_dir.name}/dsa_intro.o",
    ]
    rsp_file.write_text("\n".join(rsp_items) + "\n", encoding="utf-8")

    # K117: Lader fest am Standardort, Suchpfad (RPATH, gilt auch fuer die Abhaengigkeiten von libSDL2) nur der
    # Ordner lib/ neben dem Programm. Die Toolchain-Ordner stehen nur in -rpath-link (fuer den Linker, nicht im Programm).
    rpath_flag = (
        f"-Wl,--dynamic-linker={LINUX_LADER.get(arch_flag, LINUX_LADER['-m64'])} "
        "-Wl,--disable-new-dtags "
        "-Wl,-rpath,'$ORIGIN/lib' "
        + (f"-Wl,-rpath-link,{':'.join(tc_libdirs)} " if tc_libdirs else "")
        + "-Wl,--allow-shlib-undefined -rdynamic"
    ) if sys.platform.startswith("linux") else ""
    dl_flag = "-ldl" if sys.platform.startswith("linux") else ""
    link_cmd = (
        f"{cxx_linux} {arch_flag} {rpath_flag} -o {bin_name} @{rsp_file.name} -lSDL2 -lm -lpthread {dl_flag}"
    )
    rc, out = run_cmd_win(link_cmd, cwd=linux_build_dir)
    if rc != 0:
        print(out, file=sys.stderr)
        raise RuntimeError(f"Linken von {bin_name} fehlgeschlagen.")

    if sys.platform.startswith("linux"):
        pruefe_elf_pfade(linux_build_dir / bin_name, arch_flag)
    build_out_dir = LINUX_OUT_DIR or (PORT_DIR / "build")
    build_out_dir.mkdir(parents=True, exist_ok=True)
    out_bin = build_out_dir / bin_name
    shutil.copy2(linux_build_dir / bin_name, out_bin)
    os.chmod(out_bin, 0o755)
    print(f"      Gebaut (Linux): {out_bin} ({out_bin.stat().st_size:,} Bytes)")

    if copy_to_default:
        default_bin = build_out_dir / "SCHICK_PORT"
        shutil.copy2(linux_build_dir / bin_name, default_bin)
        os.chmod(default_bin, 0o755)
        print(f"      Standard-Binary (Linux): {default_bin} ({default_bin.stat().st_size:,} Bytes)")

    return out_bin


def fanpatch_version() -> tuple[str, str]:
    """Fanpatch-Version aus Starter/spiele.json, "Fanpatch v1.5t" -> ("1,5,0,0", "1.5t")."""
    try:
        daten = json.loads((ROOT_DIR / "Starter" / "spiele.json").read_text(encoding="utf-8-sig"))
        angabe = next(s["version"] for s in daten["spiele"] if s["id"] == "schicksalsklinge")
        m = re.search(r"(\d+)\.(\d+)[a-z]?", angabe)
        if m:
            return f"{m[1]},{m[2]},0,0", m[0]
    except (OSError, ValueError, KeyError, StopIteration):
        pass
    print("      Hinweis: keine Fanpatch-Version in Starter/spiele.json gefunden.")
    return "0,0,0,0", "unbekannt"


def build_stufe(fix_bugs: int, exe_name: str, extra_defines: list[str], copy_to_default: bool) -> Path:
    obj_dir = WIN_BUILD_DIR / f"obj_fix{fix_bugs}"
    obj_dir.mkdir(parents=True, exist_ok=True)

    def_flags = [f"-DFIX_BUGS={fix_bugs}", "-DSKIP_COPY_PROTECTION=1"] + extra_defines
    def_str = " ".join(def_flags)

    c_files = sorted((WIN_BUILD_DIR / "src").glob("*.c"))
    h_mtime = max((p.stat().st_mtime for p in (WIN_BUILD_DIR / "src").glob("*.h")), default=0.0)
    dirty_c: list[str] = []

    for c_path in c_files:
        stem = c_path.stem
        obj_path = obj_dir / f"{stem}.o"
        if obj_path.exists() and obj_path.stat().st_mtime >= max(c_path.stat().st_mtime, h_mtime):
            continue
        dirty_c.append(f"../src/{c_path.name}")

    if dirty_c:
        print(f"      Kompiliere {len(dirty_c)} Spiel-Module gebuendelt fuer FIX_BUGS={fix_bugs} ({exe_name})...")
        c_rsp = obj_dir / "dirty_c.rsp"
        c_rsp.write_text("\n".join(dirty_c) + "\n", encoding="utf-8")
        batch_cmd = (
            f"gcc.exe -m32 -std=gnu99 -O2 -fno-strict-overflow -fno-aggressive-loop-optimizations -fpack-struct=1 -fsigned-char -w "
            f"{def_str} -I../src -I../src/AIL -I../platform -I../third_party/SDL2/include "
            f"-c @dirty_c.rsp"
        )
        rc, out = run_cmd_win(batch_cmd, cwd=obj_dir)
        if rc != 0:
            print(f"\n--- FEHLER beim gebuendelten Kompilieren ---\n{out}", file=sys.stderr)
            raise RuntimeError("Spiel-Module konnten nicht uebersetzt werden.")

    # Plattform-Dateien
    plat_defs = [
        (
            "vgalib.c",
            WIN_BUILD_DIR / "platform/vgalib.c",
            f"gcc.exe -m32 -std=gnu99 -O2 -Isrc -Iplatform -Ithird_party/SDL2/include "
            f"-c platform/vgalib.c -o {obj_dir.name}/vgalib.o",
            obj_dir / "vgalib.o",
        ),
        (
            "sdl2_win32_provider.c",
            WIN_BUILD_DIR / "third_party/SDL2/sdl2_win32_provider.c",
            f"gcc.exe -m32 -std=gnu99 -O2 -Ithird_party/SDL2/include "
            f"-c third_party/SDL2/sdl2_win32_provider.c -o {obj_dir.name}/sdl2_win32_provider.o",
            obj_dir / "sdl2_win32_provider.o",
        ),
        (
            "stb_vorbis.c",
            WIN_BUILD_DIR / "third_party/stb_vorbis/stb_vorbis.c",
            f"gcc.exe -m32 -std=gnu99 -O2 -w "
            f"-c third_party/stb_vorbis/stb_vorbis.c -o {obj_dir.name}/stb_vorbis.o",
            obj_dir / "stb_vorbis.o",
        ),
        (
            "dbopl.cpp",
            WIN_BUILD_DIR / "third_party/dbopl/dbopl.cpp",
            f"g++.exe -m32 -O2 -Ithird_party/dbopl "
            f"-c third_party/dbopl/dbopl.cpp -o {obj_dir.name}/dbopl.o",
            obj_dir / "dbopl.o",
        ),
        (
            "dsa_platform_sdl2.cpp",
            WIN_BUILD_DIR / "platform/dsa_platform_sdl2.cpp",
            f"g++.exe -m32 -O2 -Iplatform -Ithird_party/SDL2/include -Ithird_party/dbopl "
            f"-c platform/dsa_platform_sdl2.cpp -o {obj_dir.name}/dsa_platform_sdl2.o",
            obj_dir / "dsa_platform_sdl2.o",
        ),
        (
            "dsa_intro.cpp",
            WIN_BUILD_DIR / "platform/dsa_intro.cpp",
            f"g++.exe -m32 -O2 -Iplatform "
            f"-c platform/dsa_intro.cpp -o {obj_dir.name}/dsa_intro.o",
            obj_dir / "dsa_intro.o",
        ),
    ]
    for pname, psrc, pcmd, pobj in plat_defs:
        if pobj.exists() and pobj.stat().st_mtime >= psrc.stat().st_mtime:
            continue
        print(f"      Kompiliere Plattform-Modul {pname}...")
        rc, out = run_cmd_win(pcmd)
        if rc != 0:
            print(f"\n--- FEHLER in {pname} ---\n{out}", file=sys.stderr)
            raise RuntimeError(f"{pname} konnte nicht uebersetzt werden.")

    # Versionsangabe der EXE (Eigenschaften, Details)
    zahl, text = fanpatch_version()
    (obj_dir / "version_nr.h").write_text(
        f'#define FANPATCH_ZAHL {zahl}\n#define FANPATCH_TEXT "{text}"\n', encoding="ascii"
    )
    rc, out = run_cmd_win(
        f"windres.exe -F pe-i386 -DFIX_BUGS={fix_bugs} -I{obj_dir.name} platform/version.rc -O coff -o {obj_dir.name}/version.o"
    )
    if rc != 0:
        print(f"\n--- FEHLER in version.rc ---\n{out}", file=sys.stderr)
        raise RuntimeError("version.rc konnte nicht uebersetzt werden.")

    rsp_file = WIN_BUILD_DIR / f"objs_fix{fix_bugs}.rsp"
    rsp_items = [f"{obj_dir.name}/{p.stem}.o" for p in c_files] + [
        f"{obj_dir.name}/vgalib.o",
        f"{obj_dir.name}/stb_vorbis.o",
        f"{obj_dir.name}/dbopl.o",
        f"{obj_dir.name}/dsa_platform_sdl2.o",
        f"{obj_dir.name}/dsa_intro.o",
        f"{obj_dir.name}/sdl2_win32_provider.o",
        f"{obj_dir.name}/version.o",
    ]
    rsp_file.write_text("\n".join(rsp_items) + "\n", encoding="utf-8")

    link_cmd = (
        f"g++.exe -m32 -mwindows -o {exe_name} @{rsp_file.name} -lgdi32 -luser32 -lwinmm"
    )
    rc, out = run_cmd_win(link_cmd)
    if rc != 0:
        print(out, file=sys.stderr)
        raise RuntimeError(f"Linken von {exe_name} fehlgeschlagen.")

    build_out_dir = PORT_DIR / "build"
    build_out_dir.mkdir(parents=True, exist_ok=True)
    out_exe = build_out_dir / exe_name
    shutil.copy2(WIN_BUILD_DIR / exe_name, out_exe)
    print(f"      Gebaut: {out_exe} ({out_exe.stat().st_size:,} Bytes)")

    release_dirs = [PORT_DIR / "release", ROOT_DIR / "Starter" / "release"]
    for rdir in release_dirs:
        if rdir.exists():
            shutil.copy2(out_exe, rdir / exe_name)

    if copy_to_default:
        shutil.copy2(WIN_BUILD_DIR / exe_name, WIN_BUILD_DIR / "SCHICK_PORT.EXE")
        default_exe = build_out_dir / "SCHICK_PORT.EXE"
        shutil.copy2(WIN_BUILD_DIR / exe_name, default_exe)
        for rdir in release_dirs:
            if rdir.exists():
                shutil.copy2(default_exe, rdir / "SCHICK_PORT.EXE")
        print(f"      Standard-EXE: {default_exe} ({default_exe.stat().st_size:,} Bytes)")

    return out_exe


def main() -> int:
    global WIN_BUILD_DIR, MINGW_BIN_WSL, LINUX_OUT_DIR
    stufe_arg = "alles"
    extra_defines: list[str] = []
    force_prep = False
    target_linux = False
    arch_flag = "-m64"
    linux_build_arg: Path | None = None

    for arg in sys.argv[1:]:
        if arg == "--prep":
            force_prep = True
        elif arg in ("--linux", "--posix", "--mac"):
            target_linux = True
        elif arg == "--win32":
            target_linux = False
        elif arg.startswith("--arch="):
            arch_flag = arg.split("=", 1)[1]
        elif arg.startswith("--build-dir="):
            WIN_BUILD_DIR = Path(arg.split("=", 1)[1])
            linux_build_arg = Path(arg.split("=", 1)[1])
        elif arg.startswith("--out-dir="):
            LINUX_OUT_DIR = Path(arg.split("=", 1)[1]).resolve()
        elif arg.startswith("--mingw-bin="):
            MINGW_BIN_WSL = arg.split("=", 1)[1]
        elif arg.startswith("-D"):
            extra_defines.append(arg)
        elif arg.lower() in STUFEN or arg.lower() == "alle_stufen":
            stufe_arg = arg.lower()
        else:
            print(f"Unbekanntes Argument: {arg}", file=sys.stderr)
            return 2

    prep_py = PORT_DIR / "tools" / "prepare_sources.py"
    ngen_c = PORT_DIR / "tools" / "ngen_base.c"
    seg2_c = PORT_DIR / "src" / "seg002.c"
    quelle_mtime = max((p.stat().st_mtime for p in (ROOT_DIR / "Quelle").glob("*.[ch]")), default=0.0)
    need_prep = (
        force_prep
        or (not seg2_c.exists())
        or (prep_py.stat().st_mtime > seg2_c.stat().st_mtime)
        or (ngen_c.exists() and ngen_c.stat().st_mtime > seg2_c.stat().st_mtime)
        or (quelle_mtime > seg2_c.stat().st_mtime)
    )
    if need_prep:
        print("[1/3] Bereite Port-Quellen vor (Port/tools/prepare_sources.py)...")
        subprocess.run([sys.executable, str(prep_py)], check=True)
    else:
        print("[1/3] Port/src/ ist aktuell (prepare_sources.py unveraendert).")

    if target_linux:
        # Bauordner: --build-dir=... (fuer ein Paket immer leer: Objekte werden nur nach Dateizeit neu uebersetzt)
        linux_build_dir = (linux_build_arg or Path("/tmp/schick_linux_build")).resolve()
        print(f"[2/3] Synchronisiere Quellen nach {linux_build_dir}...")
        linux_build_dir.mkdir(parents=True, exist_ok=True)
        (linux_build_dir / "src" / "AIL").mkdir(parents=True, exist_ok=True)
        stage_src = Path("/tmp/schick_src_stage") if Path("/tmp/schick_src_stage/seg002.c").exists() else (PORT_DIR / "src")
        for src_item in stage_src.rglob("*"):
            if src_item.is_file():
                rel = src_item.relative_to(stage_src)
                dst_item = linux_build_dir / "src" / rel
                dst_item.parent.mkdir(parents=True, exist_ok=True)
                if not dst_item.exists() or dst_item.stat().st_size != src_item.stat().st_size or dst_item.read_bytes() != src_item.read_bytes():
                    shutil.copy2(src_item, dst_item)
        shutil.copytree(PORT_DIR / "platform", linux_build_dir / "platform", dirs_exist_ok=True)
        shutil.copytree(PORT_DIR / "third_party", linux_build_dir / "third_party", dirs_exist_ok=True)

        print(f"[3/3] Kompiliere und linke native Linux/POSIX-Executable(s) ({arch_flag})...")
        if stufe_arg == "alle_stufen":
            build_stufe_linux(0, "SCHICK_PORT_ORIG", extra_defines, False, linux_build_dir, arch_flag)
            build_stufe_linux(1, "SCHICK_PORT_WICHTIG", extra_defines, False, linux_build_dir, arch_flag)
            build_stufe_linux(2, "SCHICK_PORT_ALLES", extra_defines, True, linux_build_dir, arch_flag)
        else:
            fix_bugs, exe_name = STUFEN[stufe_arg]
            bin_name = exe_name[:-4] if exe_name.endswith(".EXE") else exe_name
            build_stufe_linux(fix_bugs, bin_name, extra_defines, True, linux_build_dir, arch_flag)
        return 0

    print("[2/3] Synchronisiere Quellen nach C:/Windows/Temp/schick_port_build...")
    WIN_BUILD_DIR.mkdir(parents=True, exist_ok=True)
    (WIN_BUILD_DIR / "src" / "AIL").mkdir(parents=True, exist_ok=True)
    stage_src = Path("/tmp/schick_src_stage") if Path("/tmp/schick_src_stage/seg002.c").exists() else (PORT_DIR / "src")
    for src_item in stage_src.rglob("*"):
        if src_item.is_file():
            rel = src_item.relative_to(stage_src)
            dst_item = WIN_BUILD_DIR / "src" / rel
            dst_item.parent.mkdir(parents=True, exist_ok=True)
            if not dst_item.exists() or dst_item.stat().st_size != src_item.stat().st_size or dst_item.read_bytes() != src_item.read_bytes():
                shutil.copy2(src_item, dst_item)
    shutil.copytree(PORT_DIR / "platform", WIN_BUILD_DIR / "platform", dirs_exist_ok=True)
    shutil.copytree(PORT_DIR / "third_party", WIN_BUILD_DIR / "third_party", dirs_exist_ok=True)

    print("[3/3] Kompiliere und linke native Windows-Port-Executable(s)...")
    if stufe_arg == "alle_stufen":
        build_stufe(0, "SCHICK_PORT_ORIG.EXE", extra_defines, copy_to_default=False)
        build_stufe(1, "SCHICK_PORT_WICHTIG.EXE", extra_defines, copy_to_default=False)
        build_stufe(2, "SCHICK_PORT_ALLES.EXE", extra_defines, copy_to_default=True)
    else:
        fix_bugs, exe_name = STUFEN[stufe_arg]
        build_stufe(fix_bugs, exe_name, extra_defines, copy_to_default=True)

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
