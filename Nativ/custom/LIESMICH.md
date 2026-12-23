# Custom-Fassung der Schicksalsklinge

Der Branch `custom` ist MiauKuhs unveränderter Stand (`main`) plus unsere Extras, Mods, Klänge und Lua, ein Commit je Teil.

| Hier | Inhalt |
|---|---|
| `extras.json` | die Extras zum Ankreuzen, gelesen von Hetmann |
| `mods/` | Beispiel-Mods und Anleitung |
| `Lizenzen/` | gehört bei jeder Weitergabe dazu |

Bauen unter Linux: `Nativ/tools/bauen_custom.sh <Zielordner>`. Das legt die EXEs und alles aus diesem Ordner zusammen.
Was eine EXE kann, steht als Kennzeichen in ihr: `Nativ/tools/kennung_lesen.py <EXE>`, Format in `Nativ/src/seg_kennung.c`.
