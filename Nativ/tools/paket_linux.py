#!/usr/bin/env python3
"""
paket_linux.py (K117, 12.12.2026) - schnuert das Linux-Paket der Schicksalsklinge (64 Bit,
DSA1_Schicksalsklinge_Linux_x86_64.tar.gz) bzw. von Sternenschweif (32 Bit, DSA2_Sternenschweif_Linux_x86.tar.gz).
Vorbild: Riva tools/paket_linux.py (K116). Welches Spiel, ergibt sich aus den Programmen im --bin-ordner.

Aufbau des Pakets (Wurzelordner release/ wie bisher):
  SCHICK_PORT, _ORIG, _WICHTIG, _ALLES  bzw.  SCHWEIF_PORT, _ORIG, _WICHTIG, _ALLES
             Lader am Standardort (/lib64/ld-linux-x86-64.so.2 bzw. /lib/ld-linux.so.2), RPATH nur $ORIGIN/lib
  lib/       libSDL2, libstdc++, libgcc_s und alles, was sie nach sich ziehen (ohne glibc), Dateiname = SONAME
  lib/glibc/ glibc mit Lader; die Startskripte starten das Programm ueber diesen Lader (--library-path lib/glibc:lib),
             damit das Paket ohne Pakete des Systems (32 Bit: gar keine 32-Bit-Pakete) und mit aelterer System-glibc
             laeuft. Liegt bewusst NICHT im RPATH (sonst mischte der System-Lader eine fremde libc ein).
  lib/lizenzen/  Copyright-Dateien der Ubuntu-Pakete, aus denen die Bibliotheken stammen
  lib/BIBLIOTHEKEN.txt  Liste: Bibliothek, Paket, Version
  Startskripte, LIESMICH_LINUX.txt, BAUEN_LINUX.md, Probenlog/ aus --vorlage (Standard: release/ des Ports)

Bibliotheken werden in dieser Reihenfolge gesucht: --lib-ordner, eine ausgepackte Toolchain (SCHICK_TOOLCHAIN oder
der Ordner, in dem der Compiler libSDL2.so findet), dann das System (/usr/lib/x86_64-linux-gnu bzw. i386, /usr/lib32).
Paket und Version: dpkg (System) bzw. changelog.Debian.gz der Toolchain. Ein fester RUNPATH einer Bibliothek
(libpulse: .../pulseaudio) wird in der Paketkopie auf $ORIGIN umgeschrieben (gleiche Stelle, mit Nullbytes aufgefuellt).

Aufruf:
  python3 tools/paket_linux.py --bin-ordner BAUAUSGABE --ziel ORDNER [--tar DATEI.tar.gz]
"""
from __future__ import annotations

import argparse
import gzip
import io
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tarfile

PORT_DIR = Path(__file__).resolve().parents[1]


def toolchain_ordner(bits: int) -> Path:
    """Wurzel einer ausgepackten Ubuntu-Toolchain: SCHICK_TOOLCHAIN oder der Ordner, in dem der Compiler (ggf. ein
    Wrapper in ~/.local/bin) libSDL2.so findet (<Wurzel>/usr/lib/<Triplet>/libSDL2.so). Ohne: Path("/") = System."""
    if os.environ.get("SCHICK_TOOLCHAIN"):
        return Path(os.environ["SCHICK_TOOLCHAIN"])
    env = os.environ.copy()
    env["PATH"] = f"{Path.home() / '.local' / 'bin'}:{env.get('PATH', '')}"
    try:
        aus = subprocess.run(["bash", "-c", f"g++ {'-m32' if bits == 32 else '-m64'} -print-file-name=libSDL2.so"],
                             env=env, text=True, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, timeout=60).stdout.strip()
    except (OSError, subprocess.SubprocessError):
        return Path("/")
    p = Path(os.path.normpath(aus)) if aus and os.path.isabs(aus) else None
    return p.parents[3] if p is not None and p.exists() and len(p.parents) >= 4 else Path("/")


TC = Path("/")  # wird in main() gesetzt
SPIELE = {
    "SCHICK_PORT": {"bits": 64, "programme": ["SCHICK_PORT", "SCHICK_PORT_ORIG", "SCHICK_PORT_WICHTIG", "SCHICK_PORT_ALLES"],
                    "lader": "ld-linux-x86-64.so.2", "lader_pfad": "/lib64/ld-linux-x86-64.so.2"},
    "SCHWEIF_PORT": {"bits": 32, "programme": ["SCHWEIF_PORT", "SCHWEIF_PORT_ORIG", "SCHWEIF_PORT_WICHTIG",
                                               "SCHWEIF_PORT_ALLES"],
                     "lader": "ld-linux.so.2", "lader_pfad": "/lib/ld-linux.so.2"},
}
GLIBC = {"ld-linux.so.2", "ld-linux-x86-64.so.2", "libc.so.6", "libm.so.6", "libpthread.so.0", "libdl.so.2",
         "librt.so.1", "libresolv.so.2", "libutil.so.1", "libanl.so.1", "libmvec.so.1"}
# Kleine Stummel-Bibliotheken der glibc, die aeltere Systembibliotheken (z. B. GL-Treiber) noch verlangen
GLIBC_ZUSATZ = ["libpthread.so.0", "libdl.so.2", "librt.so.1"]
# SONAME -> Ubuntu-Paket (Toolchain ohne dpkg-Datenbank; 32-Bit-Namen der GCC-Laufzeit weichen ab)
PAKETE = {
    "libSDL2-2.0.so.0": "libsdl2-2.0-0", "libasound.so.2": "libasound2t64", "libpulse.so.0": "libpulse0",
    "libpulsecommon-17.0.so": "libpulse0", "libsamplerate.so.0": "libsamplerate0", "libX11.so.6": "libx11-6",
    "libX11-xcb.so.1": "libx11-xcb1", "libXext.so.6": "libxext6", "libXcursor.so.1": "libxcursor1",
    "libXi.so.6": "libxi6", "libXfixes.so.3": "libxfixes3", "libXrandr.so.2": "libxrandr2",
    "libXss.so.1": "libxss1", "libXrender.so.1": "libxrender1", "libXau.so.6": "libxau6",
    "libXdmcp.so.6": "libxdmcp6", "libxcb.so.1": "libxcb1", "libdrm.so.2": "libdrm2", "libgbm.so.1": "libgbm1",
    "libwayland-egl.so.1": "libwayland-egl1", "libwayland-client.so.0": "libwayland-client0",
    "libwayland-cursor.so.0": "libwayland-cursor0", "libwayland-server.so.0": "libwayland-server0",
    "libxkbcommon.so.0": "libxkbcommon0", "libdecor-0.so.0": "libdecor-0-0", "libdbus-1.so.3": "libdbus-1-3",
    "libexpat.so.1": "libexpat1", "libffi.so.8": "libffi8", "libsndfile.so.1": "libsndfile1",
    "libsystemd.so.0": "libsystemd0", "libasyncns.so.0": "libasyncns0", "libapparmor.so.1": "libapparmor1",
    "libFLAC.so.14": "libflac14", "libvorbis.so.0": "libvorbis0a", "libvorbisenc.so.2": "libvorbisenc2",
    "libopus.so.0": "libopus0", "libogg.so.0": "libogg0", "libmpg123.so.0": "libmpg123-0t64",
    "libmp3lame.so.0": "libmp3lame0", "libcap.so.2": "libcap2", "libgcrypt.so.20": "libgcrypt20",
    "libgpg-error.so.0": "libgpg-error0", "liblz4.so.1": "liblz4-1", "liblzma.so.5": "liblzma5",
    "libzstd.so.1": "libzstd1", "libxcb-randr.so.0": "libxcb-randr0",
}
PAKETE_32 = {"libgcc_s.so.1": "lib32gcc-s1", "libstdc++.so.6": "lib32stdc++6", "glibc": "libc6-i386"}
PAKETE_64 = {"libgcc_s.so.1": "libgcc-s1", "libstdc++.so.6": "libstdc++6", "glibc": "libc6"}
FESTE_ZEIT = 1765497600  # 12.12.2025 00:00 UTC: feste mtime im tar, damit gleiche Eingaben gleiches Paket geben


def elf_dynamik(pfad: Path) -> tuple[int, list[str], list[tuple[int, str]]]:
    """Bitbreite, NEEDED-Liste und (Dateiposition, Text) aller RPATH/RUNPATH-Eintraege einer ELF-Datei."""
    d = pfad.read_bytes()
    if d[:4] != b"\x7fELF":
        raise SystemExit(f"ABBRUCH: keine ELF-Datei: {pfad}")
    b64 = d[4] == 2
    if b64:
        e_phoff = struct.unpack_from("<Q", d, 32)[0]
        e_phentsize, e_phnum = struct.unpack_from("<HH", d, 54)
    else:
        e_phoff = struct.unpack_from("<I", d, 28)[0]
        e_phentsize, e_phnum = struct.unpack_from("<HH", d, 42)
    loads, dyn = [], None
    for i in range(e_phnum):
        o = e_phoff + i * e_phentsize
        if b64:
            p_type, _, p_offset, p_vaddr, _, p_filesz = struct.unpack_from("<IIQQQQ", d, o)
        else:
            p_type, p_offset, p_vaddr, _, p_filesz = struct.unpack_from("<IIIII", d, o)
        if p_type == 1:
            loads.append((p_vaddr, p_offset, p_filesz))
        elif p_type == 2:
            dyn = (p_offset, p_filesz)
    bits = 64 if b64 else 32
    if dyn is None:
        return bits, [], []
    fmt, gr = ("<qQ", 16) if b64 else ("<iI", 8)
    eintraege = [struct.unpack_from(fmt, d, dyn[0] + k) for k in range(0, dyn[1], gr)]
    strtab_va = next(v for t, v in eintraege if t == 5)
    strtab = next(off + strtab_va - va for va, off, sz in loads if va <= strtab_va < va + sz)

    def text(v: int) -> str:
        return d[strtab + v:d.index(b"\0", strtab + v)].decode("latin-1")

    needed = [text(v) for t, v in eintraege if t == 1]
    pfade = [(strtab + v, text(v)) for t, v in eintraege if t in (15, 29)]
    return bits, needed, pfade


def finde(soname: str, ordner: list[Path], bits: int) -> Path:
    for o in ordner:
        p = o / soname
        if p.exists() and elf_dynamik(p.resolve())[0] == bits:
            return p
    raise SystemExit(f"ABBRUCH: {soname} ({bits} Bit) in keinem Bibliotheksordner gefunden: {[str(o) for o in ordner]}")


def herkunft(datei: Path, bits: int, so: str) -> tuple[str, str, Path | None]:
    """(Paket, Version, Copyright-Datei) einer Bibliothek: System ueber dpkg, Toolchain ueber die Tabelle."""
    sonder = PAKETE_64 if bits == 64 else PAKETE_32
    if so in GLIBC:
        so = "glibc"
    echt = datei.resolve()
    in_tc = TC != Path("/") and str(echt).startswith(str(TC.resolve()) + "/")
    if in_tc:
        paket = sonder.get(so) or PAKETE.get(so)
        if not paket:
            raise SystemExit(f"ABBRUCH: Paketzuordnung fehlt fuer {so}")
        doc = TC.resolve() / "usr/share/doc"
        version = "-"
        log = doc / paket / "changelog.Debian.gz"
        if log.is_file():
            erste = gzip.open(log, "rt", encoding="utf-8", errors="replace").readline()
            version = erste.split("(", 1)[1].split(")", 1)[0] if "(" in erste else "-"
    else:
        for kand in (str(datei), str(echt), "/usr" + str(datei) if not str(datei).startswith("/usr") else ""):
            if not kand:
                continue
            p = subprocess.run(["dpkg", "-S", kand], text=True, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)
            if p.returncode == 0 and p.stdout:
                paket = p.stdout.split(":", 1)[0].strip()
                break
        else:
            paket = sonder.get(so) or PAKETE.get(so)
            if not paket:
                raise SystemExit(f"ABBRUCH: {datei} gehoert zu keinem dpkg-Paket")
        doc = Path("/usr/share/doc")
        version = subprocess.run(["dpkg-query", "-W", "-f", "${Version}", paket], text=True,
                                 stdout=subprocess.PIPE, stderr=subprocess.DEVNULL).stdout.strip() or "-"
    if version == "-" and so == "glibc" and echt.name.startswith("libc.so"):
        d = echt.read_bytes()
        i = d.find(b"GNU C Library (")
        if i >= 0:
            version = d[i + 15:d.index(b")", i)].decode("latin-1").split()[-1]
    cp = doc / paket / "copyright"
    if not cp.is_file():
        # libstdc++/libgcc: Copyright liegt bei gcc-NN-base (gleiche GCC-Lizenz)
        kand = sorted(doc.glob("gcc-*-base/copyright")) + sorted(Path("/usr/share/doc").glob("gcc-*-base/copyright"))
        cp = kand[-1] if paket.startswith(("lib32gcc", "lib32stdc", "libgcc", "libstdc")) and kand else None
    return paket, version, cp


def main() -> int:
    ap = argparse.ArgumentParser(description="Linux-Paket der Schicksalsklinge bzw. von Sternenschweif schnueren")
    ap.add_argument("--bin-ordner", type=Path, required=True, help="Bauausgabe mit den vier Programmen")
    ap.add_argument("--ziel", type=Path, required=True, help="Paketordner (wird neu angelegt, darf nicht existieren)")
    ap.add_argument("--tar", type=Path, help="zusaetzlich dieses tar.gz schreiben (Wurzelordner release/)")
    ap.add_argument("--vorlage", type=Path, default=PORT_DIR / "release",
                    help="Ordner mit Startskripten, LIESMICH_LINUX.txt, BAUEN_LINUX.md, Probenlog/")
    ap.add_argument("--lib-ordner", action="append", type=Path, default=[], help="zusaetzlicher Bibliotheksordner (zuerst)")
    args = ap.parse_args()

    spiel = next((k for k in SPIELE if (args.bin_ordner / k).is_file()), None)
    if not spiel:
        raise SystemExit("ABBRUCH: weder SCHICK_PORT noch SCHWEIF_PORT im --bin-ordner.")
    sp = SPIELE[spiel]
    bits = sp["bits"]
    global TC
    TC = toolchain_ordner(bits)
    ziel = args.ziel.resolve()
    if ziel.exists() and any(ziel.iterdir()):
        raise SystemExit(f"ABBRUCH: {ziel} existiert und ist nicht leer.")

    if bits == 64:
        ordner = [TC / "usr/lib/x86_64-linux-gnu", TC / "usr/lib/x86_64-linux-gnu/pulseaudio",
                  TC / "lib/x86_64-linux-gnu", Path("/usr/lib/x86_64-linux-gnu"),
                  Path("/usr/lib/x86_64-linux-gnu/pulseaudio")]
        glibc_ordner = [Path("/usr/lib/x86_64-linux-gnu"), Path("/usr/lib64")]
    else:
        ordner = [TC / "usr/lib/i386-linux-gnu", TC / "usr/lib/i386-linux-gnu/pulseaudio", TC / "lib/i386-linux-gnu",
                  TC / "usr/lib32", Path("/usr/lib/i386-linux-gnu"), Path("/usr/lib32")]
        glibc_ordner = [TC / "usr/lib32", Path("/usr/lib32"), Path("/usr/lib/i386-linux-gnu")]
    ordner = [p.resolve() for p in args.lib_ordner] + [o for o in ordner if o.is_dir()]

    # 1. Programme pruefen, Abhaengigkeitshuelle (ohne glibc)
    gefunden: dict[str, Path] = {}
    offen: list[str] = []
    for prog in sp["programme"]:
        b, needed, pfade = elf_dynamik(args.bin_ordner / prog)
        if b != bits or [p for _, p in pfade] != ["$ORIGIN/lib"]:
            raise SystemExit(f"ABBRUCH: {prog}: {b} Bit, Suchpfade {[p for _, p in pfade]} (Soll {bits} Bit, $ORIGIN/lib)")
        interp = subprocess.run(["readelf", "-l", str(args.bin_ordner / prog)], text=True, stdout=subprocess.PIPE).stdout
        if f"[Requesting program interpreter: {sp['lader_pfad']}]" not in interp:
            raise SystemExit(f"ABBRUCH: {prog}: Lader nicht {sp['lader_pfad']}")
        offen += needed
    while offen:
        so = offen.pop()
        if so in GLIBC or so in gefunden:
            continue
        gefunden[so] = finde(so, ordner, bits)
        offen += elf_dynamik(gefunden[so].resolve())[1]

    # 2. Paketordner: Startskripte, Texte, Probenlog aus der Vorlage; Programme
    vorlage = args.vorlage.resolve()
    ziel.mkdir(parents=True, exist_ok=True)
    teile = sorted(vorlage.glob("start_*.sh")) + sorted(vorlage.glob("*_starten_*.sh")) + [vorlage / n for n in ("LIESMICH_LINUX.txt", "BAUEN_LINUX.md")]
    if "SCHICK_PORT" in sp["programme"]:
        teile.append(vorlage / "SCHICK.DAT.ndp")
    teile += sorted(p for p in (vorlage / "Probenlog").glob("*") if p.is_file())
    for quelle in teile:
        if not quelle.is_file():
            raise SystemExit(f"ABBRUCH: {quelle} fehlt in der Vorlage.")
        dest = ziel / quelle.relative_to(vorlage)
        dest.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(quelle, dest)
        os.chmod(dest, 0o755 if quelle.suffix in (".sh", ".py") else 0o644)
    for prog in sp["programme"]:
        shutil.copyfile(args.bin_ordner / prog, ziel / prog)
        os.chmod(ziel / prog, 0o755)

    # 3. Bibliotheken
    lib = ziel / "lib"
    (lib / "glibc").mkdir(parents=True)
    (lib / "lizenzen").mkdir()
    umgeschrieben = []
    for so, quelle in sorted(gefunden.items()):
        daten = bytearray(quelle.read_bytes())
        for pos, pfad in elf_dynamik(quelle.resolve())[2]:
            if not all(t.startswith("$ORIGIN") for t in pfad.split(":")):
                neu = b"$ORIGIN"
                daten[pos:pos + len(pfad)] = neu + b"\0" * (len(pfad) - len(neu))
                umgeschrieben.append(f"{so}: {pfad} -> $ORIGIN")
        (lib / so).write_bytes(bytes(daten))
        os.chmod(lib / so, 0o644)
    glibc_namen = [sp["lader"], "libc.so.6", "libm.so.6"] + GLIBC_ZUSATZ
    # weitere glibc-Teile, die mitgelieferte Bibliotheken verlangen (64 Bit z. B. libmvec fuer libopus)
    glibc_namen += sorted({so for g in gefunden.values() for so in elf_dynamik(g.resolve())[1]
                           if so in GLIBC and so not in glibc_namen})
    glibc_quellen = {so: finde(so, glibc_ordner, bits) for so in glibc_namen}
    for so, q in glibc_quellen.items():
        shutil.copyfile(q, lib / "glibc" / so)
        os.chmod(lib / "glibc" / so, 0o755 if so == sp["lader"] else 0o644)
    for so in [so for g in gefunden.values() for so in elf_dynamik(g.resolve())[1] if so in GLIBC] + ["libm.so.6", "libc.so.6"]:
        if so not in glibc_namen:
            raise SystemExit(f"ABBRUCH: {so} (glibc) wird verlangt, ist aber nicht in lib/glibc.")

    # 4. Lizenzen und Liste
    zeilen = [f"Mitgelieferte Bibliotheken ({bits} Bit, unveraendert aus den genannten Ubuntu-Paketen;",
              "Lizenztexte in lizenzen/<Paket>.copyright). Quelltexte: https://launchpad.net/ubuntu/+source/<Quellpaket>",
              ""]
    libc_paket, libc_version, libc_cp = herkunft(glibc_quellen["libc.so.6"], bits, "libc.so.6")
    eintraege = [(so, *herkunft(q, bits, so)) for so, q in sorted(gefunden.items())]
    eintraege += [("glibc/" + n, libc_paket, libc_version, libc_cp) for n in glibc_namen]
    for so, paket, version, cp in eintraege:
        if cp is None or not cp.is_file():
            raise SystemExit(f"ABBRUCH: Lizenzdatei fehlt: {paket}/copyright")
        shutil.copyfile(cp, lib / "lizenzen" / f"{paket}.copyright")
        os.chmod(lib / "lizenzen" / f"{paket}.copyright", 0o644)
        zeilen.append(f"{so:28s} {paket:22s} {version}")
    if umgeschrieben:
        zeilen += ["", "Einzige Aenderung: fester Suchpfad auf $ORIGIN (Paketordner lib/) umgestellt:"]
        zeilen += ["  " + u for u in umgeschrieben]
    (lib / "BIBLIOTHEKEN.txt").write_text("\n".join(zeilen) + "\n", encoding="utf-8")
    os.chmod(lib / "BIBLIOTHEKEN.txt", 0o644)
    print(f"Paketordner: {len(gefunden)} Bibliotheken in lib/, {len(glibc_namen)} in lib/glibc/ (glibc "
          f"{libc_version}), {len(umgeschrieben)} Suchpfade umgeschrieben")

    # 5. tar.gz (Wurzelordner release/ wie bisher; Eigentuemer 0/0, feste Zeit, sortiert)
    if args.tar:
        puffer = io.BytesIO()
        with tarfile.open(fileobj=puffer, mode="w", format=tarfile.GNU_FORMAT) as tf:
            for p in [ziel] + sorted(ziel.rglob("*")):
                rel = p.relative_to(ziel)
                info = tf.gettarinfo(str(p), arcname="release" if str(rel) == "." else f"release/{rel}")
                info.uid = info.gid = 0
                info.uname = info.gname = ""
                info.mtime = FESTE_ZEIT
                info.mode = 0o755 if p.is_dir() else (os.stat(p).st_mode & 0o777)
                if p.is_file():
                    with open(p, "rb") as f:
                        tf.addfile(info, f)
                else:
                    tf.addfile(info)
        args.tar.parent.mkdir(parents=True, exist_ok=True)
        with open(args.tar, "wb") as f:
            with gzip.GzipFile(filename="", mode="wb", fileobj=f, mtime=0, compresslevel=9) as gz:
                gz.write(puffer.getvalue())
        print(f"Paket: {args.tar.name} ({args.tar.stat().st_size:,} Bytes)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
