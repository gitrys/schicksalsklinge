# Lizenznachweis & Quellenangaben (`Browser/LIZENZEN.md`)

**Projektlizenz:** GNU General Public License Version 3 (**GPL v3**, siehe `Browser/src_web/COPYING`, `Browser/dist/COPYING` und `Browser/pages/COPYING` — identisch mit `Nativ/COPYING`)  

---

## 1. Lizenzrahmen

Der native Port (`Nativ/`) und die daraus abgeleitete Browser-Fassung (`Browser/src_web/`, `Browser/dist/`, `Browser/pages/`) stehen unter der **GNU General Public License Version 3.0 (GPL v3)** (siehe `Nativ/COPYING`).  
Sie enthalten **keine urheberrechtlich geschützten Original-Spieldaten** von Attic Entertainment Software.

Sowohl der **Bright-Eyes**-Fork (GPL v3) als auch **MobileEyes** (Gero Ohrner, GPL v3) sowie die eingesetzten Bibliotheken (`fflate` unter MIT, `DBOPL` unter GPL v2+, `stb_vorbis` unter Public Domain/MIT, `SDL2` unter zlib) sind vollständig mit **GPL v3** vereinbar.

---

## 2. Quellen- und Herkunftsnachweis der Module

| Nr. | Komponente / Datei | Herkunft & Umsetzung | Lizenz |
|---:|---|---|---|
| 1 | **C-Spielkern (`seg001..seg122`) & Fehlerbehebungen (`s_fix.h`)** in `Nativ/src/` | Rekonstruierter C-Quellcode von `SCHICKM.EXE` V3.02de aus **Bright-Eyes** (`https://github.com/shihan42/Bright-Eyes`), erweitert um Bugfix-Stufen (`FIX_BUGS=0/1/2`), `datseg_status.h` und das Probenlog (`PROBEN.CSV`). | **GPL v3** |
| 2 | **Eingebetteter 8086-Intro-Interpreter (`dsa_run_original_intro`)** in `Nativ/platform/dsa_intro.cpp` | Übersetzt aus `werkzeuge/intro.js` von **MobileEyes** (`https://github.com/Kerygma83/mobile-eyes`, Commit `b5e8cc39`, Autor: Gero Ohrner), ergänzt um die exakte `INT-80h`-CD-Synchronisationstabelle aus `INTRO.EXE` für `INTRO_E.OVL` (`Track02.ogg` / `Track03.ogg`). | **GPL v3** |
| 3 | **CD-Audio-Steuerung (`CD_set_track`, `start_music`)** in `Nativ/src/seg001.c`, `seg002.c` und `ngen_embed.c` | Zuordnung der 14 CD-Audio-Spuren (`MUSIC/Track02..15.OGG` für Intro, Heldenerschaffung und Hauptspiel) übernommen aus **MobileEyes** (Commits `4638425f` und `734d7dca`, Autor: Gero Ohrner). | **GPL v3** |
| 4 | **Heldenerschaffung (`ngen_run`)** in `Nativ/src/ngen_embed.c` | Eingebetteter Heldengenerator auf Basis von **Bright-Eyes** (`src/ngen`) und **MobileEyes** (Autor: Gero Ohrner). | **GPL v3** |
| 5 | **ZIP-Entpacker & ZIP-Generator (`zipLesen`, `zipErzeugen`)** in `Browser/src_web/daten.js` + `Browser/src_web/fflate.min.js` | Nutzt **`fflate` v0.8.3** (`fflate.unzipSync` und `fflate.zipSync`, Autor: Arjun Barrett) für schnelle synchrone ZIP-Verarbeitung im Browser. | **MIT License** (`fflate`) + **GPL v3** (Wrapper in `daten.js`) |
| 6 | **Versionskennung `SCHICKM.EXE` (`berechneSha256Hex`)** in `Browser/src_web/daten.js` | Nutzt die W3C Web Crypto API (`crypto.subtle.digest('SHA-256', u8)`) zur Prüfung der deutschen `SCHICKM.EXE` V3.02de (`05be9c9a3da5798700048e2df6b0cb682f6b1f6e9133ffd1a5038451b03cb627`). | **GPL v3** (auf W3C-Browser-Standard `SubtleCrypto`) |
| 7 | **Spieldaten-Ablage (IndexedDB) & Dateisystembrücke (`/spiel` MEMFS, `/spielstand` IDBFS)** in `Browser/src_web/daten.js` und `Browser/src_web/pre.js` | Eigene Implementierung unter GPL v3 nach dem Architekturvorbild von **MobileEyes** (`werkzeuge/daten.js` und `werkzeuge/pre.js`, Autor: Gero Ohrner), erweitert um Ordner-Drag-and-Drop (`webkitGetAsEntry`), Knopf *„Spieldaten vergessen“* und W9-Vorbereitung (`InnosetupEntpackerWasm`). | **GPL v3** |
| 8 | **Web-Oberfläche & Live-Probenlog-Seitenfenster** in `Browser/src_web/index.html` | 4:3-Bühne, Fix-Stufen-Umschalter, Audio-/Vollbild-Steuerung und einblendbares Live-Probenlog-Seitenfenster (`#probenlog-fenster` aus `/spiel/PROBEN.CSV`). | **GPL v3** |

---

## 3. Vollständige Lizenzübersicht aller Bibliotheken

| Bibliothek / Komponente | Pfad in `Browser/` | Autor / Urheber | Lizenz | Vereinbar mit GPL v3? |
|---|---|---|---|---|
| **Bright-Eyes (`seg001..seg122`, `ngen`)** | `Nativ/src/` | shihan42 & Bright-Eyes Contributors | **GPL v3** | Ja (Hauptlizenz) |
| **MobileEyes (Intro-VM, CD-Audio-Zuordnung & Web-Konzept)** | `Nativ/platform/dsa_intro.cpp`, `Nativ/src/seg001.c`, `ngen_embed.c`, `Browser/src_web/` | Gero Ohrner (`Kerygma83/mobile-eyes`) | **GPL v3** | Ja (Hauptlizenz) |
| **PowerPacker-2.0-Entpacker (`decomp_pp20`)** | `Nativ/src/seg008.c` | Heikki Orsila (`ppdepack`) | **GPL v2+ / LGPL** | Ja |
| **DOSBox OPL2/OPL3-Emulator (`DBOPL`)** | `Nativ/third_party/dbopl/` | The DOSBox Team | **GPL v2+** (`kompatibel mit GPL v3 gemäß § 14 GPLv2 / § 7 GPLv3`) | Ja |
| **Ogg-Vorbis-Decoder (`stb_vorbis.c`)** | `Nativ/third_party/stb_vorbis.c` | Sean Barrett | **Public Domain (Unlicense) / MIT License** | Ja |
| **Simple DirectMedia Layer (`SDL2`)** | Emscripten `-sUSE_SDL=2` | Sam Lantinga & SDL Contributors | **zlib License** | Ja |
| **Emscripten Runtime (`index.js`, `schick_*.js`, `IDBFS`)** | `~/emsdk` (`emcc`/`em++`) | Emscripten Authors | **MIT License / University of Illinois NCSA License** | Ja |
| **`fflate` v0.8.3 (ZIP-Entpacker & ZIP-Generator)** | `Browser/src_web/fflate.min.js`, `Browser/dist/fflate.min.js`, `Browser/pages/fflate.min.js` | Arjun Barrett (`101arrowz/fflate`) | **MIT License** | Ja |
