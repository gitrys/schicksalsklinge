# Die Schicksalsklinge im Browser: Quelltext und Bau

Hier liegt, was die Browserfassung (<https://meowmuhmuhcow.github.io/schicksalsklinge/>) zusätzlich braucht. Die Spielquellen liegen nicht doppelt hier, der Bau nimmt `Nativ/src`, `Nativ/platform` und `Nativ/third_party`. Nur `dsa_platform_sdl2.cpp` hat im Browser eine eigene Fassung.

| Datei oder Ordner | Inhalt |
| --- | --- |
| `bauen_web.py` | Bauskript für alle drei Stufen (ORIGINAL, WICHTIG, ALLES) |
| `src_web/` | die Webseite: Oberfläche, Einlesen der eigenen Spieldaten, Spielstände |
| `platform/` | Bild, Ton, Eingabe und Dateien im Browser |
| `LIZENZEN.md` | Herkunft und Lizenzen (GPL v3) |

## Bauen

Gebraucht werden Linux oder WSL, Python 3.10 oder neuer und **Emscripten 7.0.0**:

```bash
git clone https://github.com/emscripten-core/emsdk && cd emsdk
./emsdk install 7.0.0 && ./emsdk activate 7.0.0
export EMSDK="$PWD"
```

Dann im Ordner dieses Repos:

```bash
python3 Browser/bauen_web.py
```

Beim ersten Mal lädt Emscripten SDL2 selbst nach. Das Ergebnis liegt in `Browser/pages/`. Zum Ausprobieren `python3 -m http.server -d Browser/pages` starten und <http://localhost:8000> öffnen.

Spieldaten stecken nicht im Ergebnis. Die Seite liest sie aus der eigenen Installation.
