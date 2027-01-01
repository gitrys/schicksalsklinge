# Das Schwarze Auge: Die Schicksalsklinge — Nativer Port (V3.02de)

Nativ 1.11 · Fanpatch 1.5y. Jurge, Orkangriff, Hetmann, Eliane und Tavernen. Die Ports behandeln fehlende Helden, Reiseunterbrechungen, Tasteneingaben und AdLib-Wiedergabe genauer.

**Nativ 1.10 · Fanpatch 1.5x.** 81 Tippfehler in den Spieltexten sind berichtigt (WICHTIG und ALLES). Im Endkampf führt „Verlassen / Laden“ in ALLES sofort zur Auswahl des Spielstands. Vorhandene Helden und Spielstände laden weiter. SCHICK.DAT.ndp neben den Programmen lassen. WICHTIG und ALLES erzeugen SCHICK_FIX.DAT im Spielstandordner und prüfen sie bei jedem Start. Bei abweichenden Daten oder fehlendem Patch oder Schreibrecht bleibt das Original in Gebrauch. ORIGINAL liest immer die eigene SCHICK.DAT. Der Kräuterbonus greift in allen Stufen wie unter DOS.

Willkommen beim nativen C/SDL2-Port von **Das Schwarze Auge: Die Schicksalsklinge** (deutsche CD-/Disketten-Version V3.02de, 1992/1993 Attic Entertainment Software).
Der Port läuft direkt unter Windows und Linux **ohne DOSBox** — einschließlich eingebauter **Heldenerschaffung (`ngen`)**, **100 % kompatibler `.GAM`- und `.CHR`-Spielstände** zum DOS-Original, **CD-Audio (OGG oder CUE/BIN)**, **General MIDI** und **DOSBox-OPL2-AdLib-Emulation**.

---

## 1. Voraussetzungen: Original-Spieldaten (GOG oder CD-Version V3.02de)

Dieses Release-Paket enthält **ausschließlich den Programmquellcode** und **keine urheberrechtlich geschützten Spieldaten**. Zum Spielen wird eine vorhandene Installation der deutschen Version **V3.02de** benötigt (z. B. die GOG.com-Version *Realms of Arkania: Blade of Destiny (German)* oder die Original-CD-ROM):

- `SCHICK.DAT` (Hauptarchiv der Spieldaten)
- `TEMP\` (Unterordner für Spielstände; wird beim Start automatisch angelegt, falls nicht vorhanden)
- Optional für CD-Musik (Standardmodus): `MUSIC\Track02.OGG` .. `Track15.OGG` (liegen der GOG-Installation im Unterordner `MUSIC\` bei)

---

## 2. Kompilieren / Selber bauen (auch komplett ohne Python!)

### Option A:Unter Windows ohne Python (`SELBER_BAUEN.bat`)
Wer keine fertigen `.EXE`-Dateien aus dem Internet nutzen möchte (und auch kein Python installiert hat), lädt einfach das Quelltext-Repository herunter (**Code → Download ZIP**, enthält keine einzige `.EXE`) und doppelklickt **`SELBER_BAUEN.bat`**:
- Baut zuerst die DOS-Bugfix-EXEs (`Patch\patchen.ps1`) aus deiner GOG-Installation.
- Sucht einen 32-Bit-MinGW-Compiler (`gcc.exe`/`g++.exe`) oder lädt auf Wunsch mit einem Tastendruck (`[J/N]`) das portable `w64devkit (i686)` automatisch von GitHub nach `Compiler\w64devkit` herunter (keine Systeminstallation).
- Kompiliert alle nativen Windows-EXEs (`SCHICK_PORT_ORIG.EXE`, `SCHICK_PORT_WICHTIG.EXE`, `SCHICK_PORT_ALLES.EXE`, `SCHICK_PORT.EXE`) sowie den Auswahl-Starter (`NORDLANDTRILOGIE.EXE`) lokal aus dem C/C++-Quelltext.

### Option B: Ein-Befehl-Buildskript mit Python (`bauen_port.py`)
Baut automatisch alle drei Bugfix-Sammelstufen (`SCHICK_PORT_ORIG.EXE`, `SCHICK_PORT_WICHTIG.EXE`, `SCHICK_PORT_ALLES.EXE`) sowie die Standard-Programmdatei `SCHICK_PORT.EXE`:

```bash
python3 bauen_port.py
```

Einzelne Sammelstufe oder individuelle Fix-Schalter gezielt bauen:
```bash
python3 bauen_port.py orig
python3 bauen_port.py wichtig
python3 bauen_port.py alles
python3 bauen_port.py alles -DFIX_0042=0 -DFIX_HIMMEL=1 -DFIX_SPEICHERN=1 -DFIX_PROBENLOG=0
```

### Option C: CMake (`CMakeLists.txt`)
Unter Linux oder Windows (MinGW / MSVC) mit installiertem `SDL2`:
```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j4
```

---

## 3. Spiel starten (`SPIELPFAD`)

### Unter Windows (`Schicksalsklinge_starten_*.bat` / `start_schicksalsklinge.bat`)
1. Einfach eine der mitgelieferten Start-Dateien doppelklicken:
   - `Schicksalsklinge_starten_ALLE_FIXES.bat` — alle Fehlerbehebungen
   - `Schicksalsklinge_starten_ALLE_FIXES_MIT_PROBENLOG.bat` — alle Fehlerbehebungen + Live-Probenlog-Fenster (`Probenlog\probenlog_fenster.ps1`)
   - `Schicksalsklinge_starten_WICHTIGE_FIXES.bat` — nur die wichtigen Fehlerbehebungen
   - `Schicksalsklinge_starten_WICHTIGE_FIXES_MIT_PROBENLOG.bat` — wichtige Fehlerbehebungen + Live-Probenlog-Fenster
   - `Schicksalsklinge_starten_ORIGINAL.bat` — 100 % Originalverhalten
2. Alternativ `SPIELPFAD` setzen oder den Spielordner direkt als ersten Parameter übergeben:
   ```bat
   start_schicksalsklinge.bat "C:\GOG Games\Realms of Arkania - Blade of Destiny German"
   ```
   *(Ohne Angabe sucht das Startskript automatisch im aktuellen Ordner sowie in den typischen GOG-Installationspfaden. Die Startskripte legen Spielstände und `PROBEN.CSV` im Ordner `Spielstaende\` neben der EXE ab.)*

### Probenlog (`Probenlog\`)
- Beim Start über `*_MIT_PROBENLOG.bat` wird `Spielstaende\PROBEN.CSV` angelegt (ein vorhandenes altes Log wandert vorher mit Datum im Namen nach `Probenlogs\`) und neben dem Spiel öffnet sich das Live-Fenster (`Probenlog\probenlog_fenster.ps1`).
- Zum nachträglichen Auswerten liegt [`Probenlog/Probenlog_Schicksalsklinge.html`](Probenlog/Probenlog_Schicksalsklinge.html) samt Anleitung [`Probenlog/LIESMICH.md`](Probenlog/LIESMICH.md) bei.

### Unter Linux (`start_schicksalsklinge.sh`)
```bash
SPIELPFAD="/pfad/zu/Schicksalsklinge" ./start_schicksalsklinge.sh
# oder direkt:
./build/SCHICK_PORT "/pfad/zu/Schicksalsklinge"
```
Das fertige Linux-Paket (alle Bibliotheken dabei, nichts zu installieren) liegt im Nordlandtrilogie-Release; selbst bauen und schnüren: [`BAUEN_LINUX.md`](BAUEN_LINUX.md).

---

## 4. Musik- & Ton-Modi, Sammelstufen & Sondertasten

### Musik und Bewegung in der nativen Testversion 1.10

Klicke beim Zahnrad der Schicksalsklinge unter **Nativ · Musik** auf **CUE wählen …** und öffne die `.cue` deines eigenen CD-Images. Der Starter merkt sich die Datei und wählt **CD-Audio**. Mit **×** hebst du die Auswahl auf. Pro Stück sucht das Spiel zuerst eine OGG-Datei, dann die Audiospur im Image. Fehlen beide, übernimmt im Spiel der Synth. Für Musik und Sprache im Vorspann brauchst du die CD-Spuren 02 und 03.

**Schiffsmusik (Fehler 415).** Die Datei `TRACK16.WAV` oder die unveränderte ZIP des Schiffsmusik-Patches von NRS (`dsa1mus_2021-04-26.zip`) neben das Programm, neben den Starter oder in den Spielordner legen. Ab WICHTIG läuft auf Schiffsreisen dann das eigene Schiffsstück. Ohne die Datei bleibt es bei der Händlermusik. Die Musik ist in keinem Paket enthalten. `MUSIC/Track16.OGG` oder ein eigenes CD-Image mit 16 Titeln gehen ebenso.

Die Spieldateien bleiben im Spielordner. Die CUE-Datei verweist auf eine oder mehrere BIN-Dateien mit unkomprimierten CD-Audiospuren (BINARY, 2352 Bytes je Sektor). Der Port liest die Musik direkt. Unter Linux wählst du die CUE-Datei mit `--optionen` oder `--musik=cd --cue="/pfad/Spiel CD.cue"` am Startskript. Mit `--cue=` hebst du die Auswahl auf.

**Synth / GM** nutzt unter Windows den MIDI-Ausgang, bei fehlendem MIDI-Gerät und unter Linux den AdLib-Synth. Der Synth spielt ohne langes Haltepedal. **Aus** schaltet die Musik ab.

Beim Direktstart setzt `DSA_CUE` den Pfad zur CUE-Datei. Die Umgebungsvariable `DSA_MUSIC=cd|gm|opl|off` wählt den Musikmodus. Der Haken **WSAD zum Bewegen** aktiviert zusätzlich zu den Pfeilen W/S für vor und zurück und A/D zum Drehen in Stadt und Dungeon. Dafür gibt es auch `DSA_WSAD=1|0`.

### Extras

Extras sind kleine Zusätze, die in allen drei Fix-Stufen stecken und ohne Schalter nichts ändern. Der Starter setzt sie über **Extras …** beim Zahnrad, beim Direktstart geht es mit Umgebungsvariablen:

- `DSA_EXTRA_KLICK_SOFORT=1`: Nach einem Linksklick wartet das Spiel nicht mehr auf einen möglichen Doppelklick. Auf Heldenbildern wartet es weiterhin, dort öffnet der Doppelklick den Charakterbogen.
- `DSA_EXTRA_KLICKTON_AUS=1`: Der Klickton bleibt stumm, alle anderen Geräusche nicht.
- `DSA_EXTRA_HELDENBILDER=1`: Ein Linksklick auf ein Heldenbild öffnet sofort den Charakterbogen, ein Rechtsklick verschiebt den Helden. Beim Händler wählt der Linksklick wie bisher den Helden aus.
- `DSA_EXTRA_MEHR_SPIELSTAENDE=1`: 50 statt 5 Plätze zum Laden und Speichern, auf fünf Seiten. Die ersten fünf sind die gewohnten (`GAMES.NAM`), die übrigen liegen im Ordner `Weitere_Spielstaende` neben den Spielständen. Am Spielende, beim Spielstand für die Fortsetzung, stehen nur die ersten fünf zur Wahl.
- `DSA_EXTRA_EFFEKTE_LAUTSTAERKE=1..100`: Lautstärke der Soundeffekte in Prozent, die Musik bleibt gleich laut.
- `DSA_EXTRA_KLANG=windows|soundfont|mt32`: Klang der Musik im Modus Synth / GM. `soundfont` spielt eine .sf2-Datei (`DSA_EXTRA_SOUNDFONT`, sonst `GeneralUser-GS.sf2` neben der EXE), `mt32` einen nachgebildeten Roland MT-32. Dafür brauchst du eigene `MT32_CONTROL.ROM` und `MT32_PCM.ROM` (Ordner in `DSA_EXTRA_MT32_ROMS`, sonst `mt32-roms` neben der EXE). Fehlt etwas, spielt der Windows-Synth. Das Extra steckt nur in EXEs, die mit `tools/bauen_windows_mit_klang.sh` gebaut sind.
- `DSA_EXTRA_SPEICHERN_OHNE_AP=1`: Speichern kostet auch außerhalb von Tempeln keine Abenteuerpunkte, der Hinweis im Speicherfenster entfällt. Das ist eine Regeländerung. `APFREI.AN` wirkt weiterhin, aber nicht in der Fassung ohne Fixes.
- `DSA_EXTRA_MENUE_AN_MAUS=1`: Grüne Auswahlfenster beginnen bei dem Eintrag, der dem Mauszeiger am nächsten ist, statt immer beim obersten. Mit der Tastatur geöffnet beginnen sie wie bisher oben.
- `DSA_EXTRA_MENUE_AN_MAUS=1`: Grüne Auswahlfenster beginnen bei dem Eintrag, der dem Mauszeiger am nächsten ist, statt immer beim obersten. Mit der Tastatur geöffnet beginnen sie wie bisher oben.
- `DSA_EXTRA_RECHTSKLICK_ZEIGER=1`: Ein Rechtsklick auf einen Gegenstand im Inventar wählt ihn aus, das Menü (benutzen, wegwerfen) gilt dann für ihn. Auf einer freien Stelle ist danach nichts ausgewählt, und die beiden Punkte bewirken nichts. Beim Verschieben und beim Weitergeben an einen anderen Helden bleibt es wie bisher.
- `DSA_EXTRA_MENUE_AUFRAEUMEN=1`: Das Rechtsklick-Menü beim Helden zeigt nur Punkte, die gerade etwas bewirken, zum Beispiel „Zauberfert.“ nur bei Zauberkundigen. Bei Proviant und Getränken steht „Essen“ oder „Trinken“ statt „Ggst. benutzen“, das wirkt wie der Klick auf den Mund.
- `DSA_EXTRA_PORTRAET_MENUE=1`: Ein Rechtsklick auf ein Heldenporträt öffnet ein Menü nur für diesen Helden (ansehen, zaubern, Talent anwenden, umsetzen). Ein Rechtsklick ins Fenster öffnet wie bisher das Menü des Ortes. Zusammen mit `DSA_EXTRA_HELDENBILDER` öffnet der Linksklick den Charakterbogen und der Rechtsklick dieses Menü.
- `DSA_EXTRA_MINIMAP=1`: Zeichnet die Karte von Stadt und Dungeon in einem eigenen Fenster mit (nur Windows). F9 blendet es aus und wieder ein. Nah am Spielfenster rastet es ein und wandert mit, bis man es wegzieht. Lage und Größe stehen in `minimap.ini` neben der EXE.
- `DSA_EXTRA_JOURNAL=1`: Journal mit Aufträgen und Hinweisen im eigenen Fenster (nur Windows). Die Aufträge des Spiels trägt die Mod `journal` ein. F8 blendet es aus und wieder ein, Lage und Größe stehen in `journal.ini` neben der EXE. Welcher Text zu welchem Auftrag gehört, steht in `journal.txt` der Mods. Prüfen: `tools/journal_pruefen.py`.

### Mods (Probefassung)

Eine Mod ist ein Ordner mit eigenen Texten oder Dateien, die das Spiel statt der Fassung aus `SCHICK.DAT` lädt. Der Starter verwaltet sie unter **Mods …**. Beim Direktstart nennt `DSA_MODS_DIR` den Ordner mit allen Mods und `DSA_MODS=mod_a;mod_b` die aktiven in Ladereihenfolge, die spätere gewinnt. `SCHICK.DAT` und Spielstände bleiben unverändert. Aufbau und Regeln stehen in `platform/dsa_mods.h`.

### Musikschalter
| Schalter | Modus | Beschreibung |
| :--- | :--- | :--- |
| `--music=cd` *(Standard)* | **CD-Audio (OGG oder CUE/BIN)** | Spielt wie die GOG-Fassung (`DSA1_CD.BAT`) und `MobileEyes` (`g_use_cdaudio_flag = 1`) die 14 CD-Audio-Spuren `MUSIC/Track02.OGG` .. `Track15.OGG` ab. Fehlt die OGG-Datei, folgen CUE/BIN und dann der Synth. |
| `--music=off` | **Aus** | Die Musik ist aus, die Effekte bleiben hörbar. |
| `--music=gm` | **General MIDI (MPU-401)** | Setzt die XMIDI-Sequenzen (`*.XMI` aus `SCHICK.DAT`) in Echtzeit für den Windows-MIDI-Synthesizer (*Microsoft GS Wavetable Synth*) um. Die Stücke sind für den Roland MT-32 gesetzt, die Instrumentnummern werden deshalb nach General MIDI übersetzt. |
| `--music=opl` | **AdLib / OPL2 (DOSBox DBOPL)** | Exakte OPL2-Hardware-Emulation (DOSBox 0.74 `DBOPL`, 44100 Hz) mit den 79 Original-FM-Instrumenten aus `SAMPLE.AD` und dem 9-Stimmen-AIL-2.0-Algorithmus. |

### Vorspann (Original-Intro) & Sondertasten im Spiel
- **Original-Intro (`INTRO_E.OVL` + `INTRODAT.DIR`/`.VOL`/`.SND`)**: Startet wie im Original (`SCHICK.BAT`: `intro` → `schickm`) automatisch vor dem Hauptmenü mit Spur 02 (Logos, Titel, Credits) und Spur 03 (synchronisierte 10 Erzählszenen).
  - **Abbrechen**: Jederzeit per **`ESC`**, **`Leertaste`** oder **Mausklick** direkt ins Startmenü überspringbar.
  - **Abschalten per Schalter**: `--kein-intro` (oder `--no-intro` bzw. Umgebungsvariable `DSA_INTRO=0`).
- **`F10`**: Musiktreiber im laufenden Spiel live umschalten (`CD-Audio` → `General MIDI` → `AdLib/OPL2` → `Aus`, je nach Verfügbarkeit)
- **`F11` / `F12`**: Gesamtlautstärke (Musik & `.VOC`-Soundeffekte) leiser / lauter stellen
- **`Alt+Enter`**: Vollbild / Fenstermodus umschalten
- **`Strg+S`**: Tonmenü im Spiel öffnen
- **`Strg+E`**: Charakterbogen öffnen
- **`Strg+Q`**: Spiel sofort beenden

### Die drei Bugfix-Sammelstufen (`Quelle/s_fix.h`)
1. **`SCHICK_PORT_ORIG.EXE` (`SAMMEL_ORIG`)**: 100 % Originalverhalten von 1992/1993 einschließlich aller historischen Original-Bugs.
2. **`SCHICK_PORT_WICHTIG.EXE` (`SAMMEL_WICHTIG`)**: Behebt Abstürze, Endlosschleifen, Pufferüberläufe und Spielstand-Korruption bei unveränderter Spielmechanik (zudem flackert der Mauszeiger beim Laufen nicht mehr und die 3D-Ansicht schwenkt beim Drehen flüssig — Windows/Linux/Browser).
3. **`SCHICK_PORT_ALLES.EXE` / `SCHICK_PORT.EXE` (`SAMMEL_ALLES`, Standard)**: Aktiviert alle 154 dokumentierten Fehlerkorrekturen aus `s_fix.h` sowie die optionalen Komfortfunktionen (`FIX_HIMMEL`, `FIX_SPEICHERN` via Datei `APFREI.AN`, `FIX_PROBENLOG`).

---

## 5. Lizenz & Herkunft

Dieses Projekt steht unter der **GNU General Public License v3.0 (GPLv3)** — Details und alle Urheberhinweise siehe [`COPYING`](COPYING).
