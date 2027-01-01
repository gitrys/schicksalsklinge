# Realms of Arkania: Blade of Destiny (Das Schwarze Auge: Die Schicksalsklinge) — Native Port (V3.02de)

Native 1.11 · Fan patch 1.5y. Corrects the location of Jurge, the deadline, two conversations and tavern reports.

**Native 1.10 · Fan patch 1.5x.** 81 typos in the game texts are fixed (WICHTIG and ALLES). In the final battle, “Verlassen / Laden” now goes straight to the savegame list in ALLES. Existing heroes and savegames still load. Keep SCHICK.DAT.ndp next to the programs. WICHTIG and ALLES create and verify SCHICK_FIX.DAT in the save directory. A missing patch, incompatible data or write failure leaves the game using the original archive. ORIGINAL always reads the original. The herb bonus works as in DOS at all levels.

Native 32-bit/64-bit C/C++ and SDL2 port of **Das Schwarze Auge: Die Schicksalsklinge** (German version V3.02de, 1992/1993 Attic Entertainment Software).
Runs natively on Windows and Linux **without DOSBox**, featuring integrated **character generation (`ngen`)**, **100% binary-compatible `.GAM` and `.CHR` savegames** with the original DOS release, **CD audio (OGG or CUE/BIN)**, **General MIDI**, and **DOSBox OPL2/AdLib synthesis**.

---

## 1. Requirements: Original Game Data (V3.02de)

This release package contains **source code and build scripts only** — **no proprietary game data or binaries** are included. To play, you need the German **V3.02de** game data (e.g., from the GOG.com release *Realms of Arkania: Blade of Destiny (German)* or the original German CD-ROM):

- `SCHICK.DAT` (main data archive)
- `MUSIC/Track02.OGG` .. `Track15.OGG` (optional, used by default for original CD-Audio soundtrack as in the GOG release)

---

## 2. Building from Source

### Option A: Python Build Script (`bauen_port.py`)
Builds all three bugfix preset executables (`SCHICK_PORT_ORIG.EXE`, `SCHICK_PORT_WICHTIG.EXE`, `SCHICK_PORT_ALLES.EXE`) as well as the default `SCHICK_PORT.EXE`:

```bash
python3 bauen_port.py
```

You can also build a single preset or override individual bugfix flags from `s_fix.h`:
```bash
python3 bauen_port.pyalles -DFIX_0042=0 -DFIX_HIMMEL=1 -DFIX_SPEICHERN=1 -DFIX_PROBENLOG=0
```

### Option B: CMake (`CMakeLists.txt`)
```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j4
```

---

## 3. Running the Game (`SPIELPFAD`)

### Windows (`Schicksalsklinge_starten_*.bat` / `start_schicksalsklinge.bat`)
- `Schicksalsklinge_starten_ALLE_FIXES.bat` / `Schicksalsklinge_starten_ALLE_FIXES_MIT_PROBENLOG.bat`
- `Schicksalsklinge_starten_WICHTIGE_FIXES.bat` / `Schicksalsklinge_starten_WICHTIGE_FIXES_MIT_PROBENLOG.bat`
- `Schicksalsklinge_starten_ORIGINAL.bat`

```bat
set "SPIELPFAD=C:\GOG Games\Realms of Arkania - Blade of Destiny German"
start_schicksalsklinge.bat
```
Or pass the game directory directly as the first argument:
```bat
start_schicksalsklinge.bat "C:\GOG Games\Realms of Arkania - Blade of Destiny German"
```
*(Savegames and `PROBEN.CSV` are automatically redirected to a `Spielstaende\` folder next to the EXE. With `*_MIT_PROBENLOG.bat`, previous `PROBEN.CSV` files are archived with a timestamp to `Probenlogs\` and the live roll log window `Probenlog\probenlog_fenster.ps1` opens alongside the game; see `Probenlog/LIESMICH.md` and `Probenlog/Probenlog_Schicksalsklinge.html`.)*

### Linux (`start_schicksalsklinge.sh`)
```bash
SPIELPFAD="/path/to/BladeOfDestinyGerman" ./start_schicksalsklinge.sh
```

---

## 4. Intro, Audio Modes & Hotkeys

Open the gear on the first game card and choose **Select CUE …** under **Native · Music**. Select the `.cue` file of your own CD image. This selects CD audio and saves the path. Use **×** to clear it. For each piece, the game tries OGG, then the image, then the synth. The intro uses CD tracks 02 and 03 for music and narration.

**Ship music (bug 415).** Put `TRACK16.WAV` or the unchanged ZIP of the ship music patch by NRS (`dsa1mus_2021-04-26.zip`) next to the program, next to the launcher or into the game folder. From WICHTIG on, sea voyages then use their own piece. Without the file the merchant music plays as before. No package contains the music. `MUSIC/Track16.OGG` or your own CD image with 16 tracks work as well.

Keep the game data in the game folder. The CUE sheet must point to raw CD audio in one or more BIN files (BINARY, 2352 bytes per sector). On Linux use `--optionen` or `--musik=cd --cue="/path/Game CD.cue"` with the start script. Use `--cue=` to clear the path. The synth plays the written note durations without the long sustain pedal. Set `DSA_CUE` to the CUE path when starting the program directly.

- **Original Intro (`INTRO_E.OVL` + `INTRODAT.*`)**: Runs automatically at startup with CD tracks 02 and 03 (synchronized via the original `INT 80h` table from `INTRO.EXE`). Press **`ESC`**, **`Space`**, or **click the mouse** to skip at any time, or pass `--kein-intro` / `--no-intro` (`DSA_INTRO=0`) to disable it.
- `--music=cd` *(Default)*: Plays the 14 CD-Audio Ogg Vorbis tracks (`MUSIC/Track02.OGG` .. `Track15.OGG`) identically to the GOG release (`DSA1_CD.BAT`) and `MobileEyes` (`g_use_cdaudio_flag = 1`). Missing tracks use the CD image first, then fall back to General MIDI on Windows or AdLib OPL2 on Linux and systems without MIDI. The original intro only has CD music.
- `--music=off` disables music and keeps sound effects. Save preferences via the gear on the first game card or use `--optionen` with the Linux start script.
- **W/S** move forward and back, **A/D** turn in town and dungeon views. Disable via **WSAD zum Bewegen** or `DSA_WSAD=0`.
- `--music=gm`: Real-time XMIDI-to-General-MIDI playback via Windows Multimedia MIDI (`midiOut` / *Microsoft GS Wavetable Synth*). The pieces were written for the Roland MT-32, so instrument numbers are translated to General MIDI.
- `--music=opl`: Cycle-accurate OPL2/AdLib FM synthesis via DOSBox 0.74 `DBOPL` using the 79 original timbres from `SAMPLE.AD`.
- **`Alt+Enter`**: Toggle between windowed and fullscreen mode at any time (`--fenster=2|3|4|5|vollbild`, `--skalierung=ganzzahlig|fuellend`, always preserving the exact 4:3 CRT aspect ratio).
- **`F10`**: Cycle music engines live during gameplay (`CD-Audio` → `General MIDI` → `AdLib/OPL2` → `Off`, skipping unavailable sources).
- **`F11` / `F12`**: Decrease / increase master volume.

---

## 5. License & Credits

Licensed under the **GNU General Public License v3.0 (GPLv3)**. See [`COPYING`](COPYING) for full license terms and third-party attributions (`Bright-Eyes`, `MobileEyes` by Gero Ohrner, DOSBox `DBOPL`, `stb_vorbis` by Sean Barrett, and Heikki Orsila's `pp20` decompressor).
