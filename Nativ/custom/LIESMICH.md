# Custom-Fassung der Schicksalsklinge

Der Branch `custom` ist MiauKuhs unveränderter Stand (`main`) plus Extras, Mods, Klänge und Lua, ein Commit je Teil.

Ab MiauKuhs 1.6 gehört `SCHICK.DAT.ndp` neben die EXEs, und die Spielstände liegen im Ordner `Spielstaende` daneben.
Beim ersten Start kommen sie aus dem Spielordner als Kopie dorthin, auch `Weitere_Spielstaende` und was Mods und Journal
zu einem Spielstand festhalten.

| Hier | Inhalt |
|---|---|
| `extras.json` | die Extras zum Ankreuzen, gelesen von Hetmann |
| `mods/` | Anleitung für Mods. Die Mods selbst liegen einzeln in [gitrys/hetmann](https://github.com/gitrys/hetmann/tree/main/mods), keine ist im Paket |
| `Lizenzen/` | gehört bei jeder Weitergabe dazu |

Bauen unter Linux: `Nativ/tools/bauen_custom.sh <Zielordner>`. Das legt die EXEs und alles aus diesem Ordner zusammen.
Was eine EXE kann, steht als Kennzeichen in ihr: `Nativ/tools/kennung_lesen.py <EXE>`, Format in `Nativ/src/seg_kennung.c`.
