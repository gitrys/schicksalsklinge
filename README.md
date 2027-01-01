# Die Schicksalsklinge – Quelltext im Attic-Stil

## 321 Fehler behoben – 34 Jahre nach Release

**Inoffizielle Bugfix-Fassung · spielbar ohne Compiler · das Original bleibt unangetastet · [gleich loslegen](#schnellstart-bugfix-fassung-spielen-ohne-compiler)**

**Neu in Version 1.5y · Windows 1.11 · Linux 1.0.10 · Browser** – Jurge, Orkangriff, Hetmann, Eliane und Tavernen. Die Ports behandeln fehlende Helden, Reiseunterbrechungen, Tasteneingaben und AdLib-Wiedergabe genauer.

**Neu in Version 1.5x, Windows 1.10, Linux 1.0.9 und im Browser** · 81 Tippfehler in den Spieltexten sind berichtigt (ab WICHTIG), das kommt von gitrys. Im Endkampf führt „Verlassen / Laden“ in ALLES sofort zur Auswahl des Spielstands. 281 von 321 Korrekturen sind im Spiel bestätigt, 30 nicht gezielt prüfbar und fünf offen. Download: [DOS 1.5x](https://github.com/MeowMuhMuhCow/schicksalsklinge/releases/tag/bugfix-1.5x), [Windows 1.10](https://github.com/MeowMuhMuhCow/schicksalsklinge/releases/tag/nativ-1.10-test), Linux im [Gesamtpaket](https://github.com/MeowMuhMuhCow/nordlandtrilogie/releases). [Im Browser spielen](https://meowmuhmuhcow.github.io/schicksalsklinge/).

**Neu in Windows 1.9, Linux 1.0.8 und im Browser** · Die Heldenerschaffung würfelt jetzt wie das Original. Bisher waren mit „Neue Werte“ gewürfelte Helden dort etwas zu gut, und jede Zaubersteigerung gelang. **Die DOS-Fassung war nie betroffen**, vorhandene Helden laden weiter. Im Browser läuft die Gruppe jetzt auch mit W, A, S und D. Danke an kurisuke, gitrys und Henne. Der Quelltext der Browserfassung liegt in [`Browser/`](Browser/LIESMICH.md). Neu ist auch der Quelltext der Heldenerschaffung `GEN.EXE` in [`Quelle/GEN`](Quelle/GEN/HERKUNFT.md), er baut bytegleich.

**Neu in Version 1.5w** · Neun Textfehler im Datenpatch sind berichtigt, und die native Fassung bleibt beim Musikwechsel nicht mehr stehen. Beides kommt von gitrys. Windows, Linux und die Browserfassung haben die neuen Texte auch. Alle drei Spiele zusammen gibt es [mit gemeinsamem Starter für Windows und Linux](https://github.com/MeowMuhMuhCow/nordlandtrilogie). **Seit 1.5v** läuft auf Schiffsreisen das eigene Schiffsstück, wenn du die Musikdatei selbst hast (`TRACK16.WAV` oder die ZIP des Schiffsmusik-Patches von NRS).

**Neu in Version 1.5q: Testspielstände, Probenlog für Göttergunst und Krankheiten, Blaue Keuche, Stufenanstieg.** In den Testspielständen fehlte Held JOERG unter DOSBox (Name mit Ö) – repariert. Das Probenlog zeigt jetzt jede Änderung der Göttergunst mit Anlass (Nr. 70 prüfbar), den täglichen Krankheitsverlauf (Nr. 266) und den freien Gegenschlag nach einem Patzer (Nr. 31). Der Dauerschaden am Genesungstag der Blauen Keuche tötet nicht mehr (Nr. 456), nicht magiebegabte Helden werden beim Stufenanstieg nicht mehr nach Zaubersteigerungen gefragt (Nr. 457). Testfassung mit häufigem Taschendieb (Nr. 64), neuer Testspielstand `KRANK2`, berichtigte Prüfhinweise u. a. zu Nr. 187.

**Neu in Version 1.5p: Erdrutsch, Illusionswand, Böser Blick im Kampf, Zeitgeber beim Entlassen, Tollwut, Testhilfen.** Beim Erdrutsch zwischen Ottarje und Orvil zählen tote und versteinerte Helden nicht mehr als Seil-/Strickleiterträger, und das Probenlog nennt den Trägerplatz (Nr. 158). Laufende Eigenschafts-/Talent-Zeitgeber werden beim Entlassen im Tempel oder beim Weggang eines NSCs sofort zurückgenommen, damit kein Abzug dauerhaft hängenbleibt (Nr. 453). Auf Illusionswänden bleibt die 3D-Ansicht nach Inventar, Speichern oder Laden nicht mehr trotz Lichtquelle schwarz (Nr. 454, auch in der Liste von NRS 2016). Ein mit „Böser Blick“ verhexter Held kommt im Kampf wieder zum Zug (Nr. 455), und bei Tollwut erscheint bei einem Helden ohne ausreichenden Sanftmut-Wert die Spielmeldung statt sofortigem Tobsuchtsanfall (Nr. 212). Dazu neue Testhilfen in `BLADEM_TEST_CHANCEN_STARTEN.bat` (Druide/Priester in Zwingfeste `DTHO05`, Olimone bei Meile 1) und berichtigte Prüfhinweise (Dank an Andrean und Lippens die Ente).

**Neu in Version 1.5o: Feuerbann, Totenschiff, Zwergenfeste, Akademie, Hjalsingor, Schaden im Probenlog, Testhilfen.** Feuerbann halbiert jetzt auch den Ignifaxius eines eigenen Helden (Nr. 213). Die Schule der Hellsicht erkennt und bricht den Fluch der Totenschiff-Truhe (Nr. 450, Hinweis von Zurgrimm und siebenstreich, wie im Fanpatch von NRS). Im Totenschiff erscheint das Fenster beim Goldschlüssel wirklich (Nr. 96), und die Falltür ins 3. Unterdeck schiebt die Gruppe nicht mehr zur Seite (Nr. 452). Die Gänge der Zwergenfeste stürzen nach Spielzeit statt nach Rechnertempo ein (Nr. 120), in Hjalsingor landet man auch von Overthorn aus am Hafen (Nr. 139), und „Gruppen vereinen“ ist nach einer Reise nicht mehr fälschlich aktiv (Nr. 451). Das Probenlog zeigt jetzt den Schaden jedes Treffers (Waffe, Wurf, KK, Zuschläge, Rüstung), das Einschlagen von Türen, den Erdrutsch und den Krakenmolch. Neu zum Prüfen: eine Testfassung, in der Straßenhändler und Treborn Kolberg viel öfter kommen (`BLADEM_TEST_CHANCEN_STARTEN.bat`), und das Werkzeug `Spielstand_ansehen`, das Eigenschaften und laufende Zeitgeber jedes Helden zeigt. Alles gemeldet bzw. gewünscht von Andrean.

**Neu in Version 1.5n: Axxeleratus und „Alte Optionen“, Zauber auf sich selbst, Zauberschaden im Probenlog, Original mit Probenlog.** Nach einem fliehenden Gegner bekam ein Held mit Axxeleratus über „Alte Optionen“ ein volles zweites Menü; das lag an unserer Änderung aus 1.5k und ist behoben (Nr. 379), dazu verbraucht „Alte Optionen“ die Bewegungspunkte jetzt wie die gewählte Aktion (Nr. 448). Zauber, die nicht auf den Zaubernden wirken, werden schon bei der Zielwahl abgewiesen, statt die Runde zu kosten (Nr. 449). Das Probenlog zeigt jeden Schaden durch Zauber, auch was Feuerbann und Gardianum abfangen. Neu ist außerdem die Fassung „Original mit Probenlog“: das Spiel ganz ohne Behebungen, nur mit Probenlog, würfelgleich mit dem Original (`BLADEM_ORIGINAL_MIT_PROBENLOG_STARTEN.bat`). Alles gemeldet bzw. gewünscht von Andrean.

**Neu in Version 1.5m: Tempelseiten, Wasserfass, Zauber auf Tote, Probenlog.** In Sichtweite eines Tempels erscheint wieder eine Tempelseite statt mehrerer schmaler Tempelbilder nebeneinander (Fehler aus 1.5l, Nr. 439). Ein leerer Wasserschlauch kostet am Fass 2 Einheiten statt 1 (Nr. 447). Ein Zauber auf einen gefallenen Gegner oder Helden wird wie ein Angriff abgewiesen, außer Skelettarius (Nr. 446). Das Probenlog zeigt jetzt auch die Regeneration im Schlaf, Wundfieber nach misslungener Wundheilung und das Treffen mit Olvir oder Treborn Kolberg auf Reisen. Alles gemeldet bzw. gewünscht von Andrean.

**Neu in Version 1.5l: Hauswände links wieder wie im Original.** Das Umdrehen der linken Hauswände (Nr. 438, 443) sah im Spiel schlechter aus als Attics Zeichnung und ist zurückgenommen (auf Wunsch von MooMoo); die Tempelseiten (Nr. 439) bleiben.

**Neu in Version 1.5k: Heilungszauber im Kampf, Axxeleratus, „Alte Optionen“, Hauswand links.** Balsam Salabunde, Hexenspeichel, Klarum Purum und Tiere besprechen lassen sich im Kampf jetzt wählen, wie es die Zaubertabelle vorsieht (Nr. 444). „Alte Optionen“ mit einer Fernwaffe ohne Munition kostet nicht mehr die Runde, es kommt die Meldung und man wählt neu (Nr. 445). Die zweite Aktion durch Axxeleratus greift nur noch an, wenn das Ziel erreichbar ist, sonst wartet der Held (Nr. 379, gemeldet von Andrean). Und auch die Hauswand direkt neben der Gruppe steht auf der linken Straßenseite richtig herum, bei Haus 1 erst das Bootsgerüst, dann der Schornstein (Nr. 443, entdeckt von MooMoo; in 1.5l zurückgenommen). Neu ist außerdem die [Talentliste](Analyse/Talentliste.md): alle 52 Talente mit jeder Stelle, an der das Spiel sie prüft. Die [Zauberliste](Analyse/Zauberliste.md) ist ergänzt.

**Neu in Version 1.5j: Stürze und Zufallsbegegnungen im Probenlog, Symbol „Gruppen vereinen“ nach dem Laden.** Das Probenlog zeigt jetzt bei Stürzen in Fallgruben und durch Falltüren je gestürztem Held den Wurf auf die Zahl der Stürzenden (im Dunkeln ohne Wurf für die ganze Gruppe) und den Schaden, sowie auf Landreisen die Art der Zufallsbegegnung (Landschaftstyp, Begegnungs-W100, Begegnung und bei Kämpfen den Kampfwurf W100 ≤ 33, auf Wunsch von Andrean). Außerdem stimmt das Symbol „Gruppen vereinen“ sofort nach dem Laden eines Spielstands (Nr. 442, gemeldet von Andrean).

**Neu in Version 1.5i: Gegnerzauber, Gardianum und Feuerbann im Probenlog & Nachschlagewerk aller Zauber und Gegenstände.** Wenn ein Gegner im Kampf zaubert, zeigt das Probenlog jetzt Gegnername, Zauber, Ziel, die Dreifachprobe (Eigenschaften, Werte, Magieresistenz, alle drei W20, Ergebnis) und die genaue Wirkung – inklusive wie viele Schadenspunkte *Feuerbann* und *Gardianum* der Helden abfangen und wie viel Schildstärke übrig bleibt (gemeldet von Andrean). Dazu neu aus dem Quelltext zusammengestellt: **[Zauberliste](Analyse/Zauberliste.md)** ([zauber.json](Analyse/zauber.json), alle 85 Helden-, 7 Stab- und 14 Gegnerzauber mit den Formeln aus dem Code) und **[Gegenstandsliste](Analyse/Gegenstandsliste.md)** ([gegenstaende.json](Analyse/gegenstaende.json), alle 253 Gegenstände mit allen Stellen, an denen der Code sie abfragt). Jeder Eintrag trennt „Im Code“ (nachprüfbar, mit Codestelle) von der „Deutung der KI“; Korrekturen aus dem Spiel bitte im Crystals-DSA-Forum.

**Neu in Version 1.5f: Flüssiges Drehen, keine Kopierschutzabfrage mehr & Mauszeiger flackert nicht mehr.** Beim Drehen in Städten und Dungeons schwenkt die Ansicht jetzt weich statt hart um 90 Grad (Rahmen, Verzierungen, Kompass und Mauszeiger bleiben fest stehen; standardmäßig an, abschaltbar mit `DREHEN_AUS.bat` bzw. `DREHEN=0`). Außerdem entfällt in den Fix-Fassungen beim Spielstart die Kopierschutzabfrage (wie in der Windows-Fassung), und der Mauszeiger flackert beim Laufen, Drehen und Betreten/Verlassen von Häusern nicht mehr.

**Neu in Version 1.5d:** Das Probenlog zeigt jetzt auch die gewürfelte Gegnerzahl (z. B. WILD8), den Überfallwurf im Nachtlager und die Begegnungs- und Kampfwürfe auf Reisen (Wunsch von Andrean). Und in der [Änderungsliste](BUGFIXES.md) steht bei jeder Behebung „So prüfst du es“: wo man sie im Spiel sieht und was vorher anders war.

**Neu in Version 1.5c:** Tempel sehen jetzt auch von der Seite aus wie Tempel, mit Torbogen und Schild, statt wie ein Fachwerkhaus (Nr. 439).

**Neu in Version 1.5b:** Die Hauswände auf der linken Straßenseite zeigen die Fassade jetzt richtig herum (Nr. 438). Bisher standen dort zum Beispiel Fenster, Schornstein, Bootsrumpf, vor dem Haus aber Bootsrumpf, Schornstein, Fenster.

**Neu in Version 1.5a:** Nach dem Umschalten auf eine Gruppe, die in einer Herberge steht (etwa einen brauenden Helden), zeigt die Statuszeile wieder die richtige Herberge, und es gelten deren Preise (Nr. 437, gemeldet von siebenstreich). Außerdem steht in der [Änderungsliste](BUGFIXES.md) jetzt bei jedem Eintrag, ob der Fehler schon im Projekt Bright-Eyes vermerkt war und ob auch die Behebung von dort stammt.

**Neu in Version 1.5: Das Probenlog zeigt jetzt auch den Stufenanstieg**, also jeden Steigerungswurf für Talente und Zauber, die Eigenschaften, den LE-Wurf und beim Magier den AE-Tausch (Wunsch von Andrean im Crystals-Forum). Gerade im Anfängermodus, wo das Spiel selbst steigert, sieht man so erstmals, was passiert.

**Neu in Version 1.4a: zwei Zusatzfunktionen zum Einschalten**, beide standardmäßig aus: der **lebendige Stadthimmel** (ziehende Wolken nach dem Tageswind des Spiels, Sonne, Mond und Sterne, rundum in jeder Blickrichtung) mit `HIMMEL_AN.bat`, und **Speichern ohne AP-Verlust** außerhalb von Tempeln mit `SPEICHERN_OHNE_AP_AN.bat` (Linux: `HIMMEL=1`, `SPEICHERN_OHNE_AP=1`). Ausschalten mit den `..._AUS.bat`. Details in [BUGFIXES.md](BUGFIXES.md).

**Neu in Version 1.3: Probenlog.** Jede Probe, die das Spiel würfelt (Eigenschaften, Talente, Zauber, Attacke und Parade), erscheint live in einem Fenster neben dem Spiel, mit jedem einzelnen Würfel. Starten mit `BLADEM_FIX_WICHTIG_MIT_PROBENLOG_STARTEN.bat` (Linux: `bash Linux/starten.sh wichtig log`), hinterher ansehen mit `Probenlog/Probenlog_Schicksalsklinge.html`. Beschreibung: [Probenlog/LIESMICH.md](Probenlog/LIESMICH.md).

**Neu in Version 1.2.1:** läuft jetzt auch unter **Linux** (`bash Linux/patchen.sh`, `bash Linux/starten.sh wichtig`), die Bugfix-EXEs sind dieselben wie in 1.2.

**Neu in Version 1.2:** Abgleich mit dem Patch von **NRS** (Stand 26.04.2021): 29 weitere Fehler behoben, u. a. Manrek-Schatzkammertür, Totenschiff-Falltüren, Daspota-Tür und -Schatz, Oberorken-Wasserfalle, Gurthag, Treborn Kolberg, dazu korrigierte Spieldaten (Magieresistenzen, fehlende Texte, Rechtschreibung). Details in [BUGFIXES.md](BUGFIXES.md).

**Neu in Version 1.1:** Zauber so, wie das Lösungsbuch sie beschreibt: **Visibili macht die ganze Gruppe unsichtbar** (alle unsichtbar = kein Kampf), **Gardianum** fängt feindliche Kampfzauber ab, **Feuerbann** halbiert feindliches Feuer, **Große Gier** vertreibt Gegner. Details in [BUGFIXES.md](BUGFIXES.md).

> **Zum ersten Mal seit 1992:** Auf Landreisen trifft man **Höhlenbären und Kvillottern** und kann **Karene,
> Wildschweine, Auerochsen und Nashörner jagen**. Attic hatte das alles eingebaut, aber ein verkehrt herum
> geschriebener Vergleich machte es unerreichbar. Dazu: keine Spielhänger mehr bei Priester, Drache und Einbruch,
> keine 168.000 Dukaten mehr per ESC, und die Kvillotter beißt endlich. → [alle 284 Änderungen](BUGFIXES.md)

**Zusammen mit [Sternenschweif](https://github.com/MeowMuhMuhCow/sternenschweif): 508 Bugfixes für DSA 1 und DSA 2.**

**Das Schwarze Auge 1: Die Schicksalsklinge** (Attic, 1992), deutsche CD-Fassung 3.02, als lesbarer C-Quelltext.
Borland C++ 3.1 baut daraus eine `BLADEM.EXE`, die **Byte für Byte dem Original gleicht**
(MD5 `4ce035f95ead01a8b2553b4487544e5d`), **ohne Nachbearbeitung**.

> **Passt zur GOG-Fassung:** Grundlage ist die deutsche `SCHICKM.EXE` (CD-Version 3.02), wie sie in **„Realms of Arkania 1 - Blade of Destiny Classic“ bei GOG** enthalten ist (MD5 `4ce035f95ead01a8b2553b4487544e5d`). Andere Fassungen (Diskette, englisch, andere Patchstände) ergeben eine andere EXE. Vor dem Bauen die eigene EXE mit dieser Prüfsumme vergleichen.

*English: Source code of the 1992 DOS RPG "Realms of Arkania: Blade of Destiny" (German CD 3.02, as sold by GOG), based on the
Bright-Eyes project, reworked to plain C like the original. Rebuilds a byte-identical executable with Borland C++ 3.1. Includes an unofficial, untested
bug-fix build (~240 original bugs fixed, savegame compatible) behind compile-time switches.
Documentation is in German.*

## Schnellstart: Bugfix-Fassung spielen, ohne Compiler

**Alle Änderungen als übersichtliche Liste: [BUGFIXES.md](BUGFIXES.md).** Das fertige Paket zum Herunterladen gibt es unter **Releases** (rechts).

Für alle, die nur spielen wollen. Nötig sind Windows und Schicksalsklinge von GOG, sonst nichts: kein Python, kein Compiler. (Linux: siehe unten.)

1. Rechts unter **Releases** das Paket `schicksalsklinge_Bugfix_1.5y.zip` herunterladen (oder oben **Code → Download ZIP**) und irgendwohin entpacken.
2. **`PATCHEN.bat`** doppelklicken. Es findet den GOG-Spielordner (oder fragt danach), prüft per Prüfsumme, ob die
   eigene EXE genau die passende ist, und erzeugt daraus `Build\BLADEM_FIX_WICHTIG.EXE` und `Build\BLADEM_FIX_ALLES.EXE`.
   **Die Original-EXE wird nicht verändert**, das Spiel bleibt wie es ist.
3. **`BLADEM_FIX_WICHTIG_STARTEN.bat`** (wichtige Fehler) oder **`BLADEM_FIX_ALLES_STARTEN.bat`** (alle) doppelklicken.
   Das Spiel startet mit den GOG-Daten. Die Spielstände landen in eigenen Ordnern unter `Build\`, die echten bleiben unberührt.

**Mit Probenlog:** statt Schritt 3 `BLADEM_FIX_WICHTIG_MIT_PROBENLOG_STARTEN.bat` doppelklicken, dann erscheint jede Probe live in einem zweiten Fenster. Zum Vergleich mit dem unveränderten Spiel: `BLADEM_ORIGINAL_MIT_PROBENLOG_STARTEN.bat` startet das Original ohne jede Behebung, nur mit Probenlog (würfelt genau wie das Original).

**Zum Prüfen seltener Ereignisse:** `BLADEM_TEST_CHANCEN_STARTEN.bat` startet eine Testfassung (wie ALLES, Straßenhändler, Treborn Kolberg, Olimone und Zaubergegner in `DTHO05` gezielt prüfbar, Probenlog immer an). `Spielstand_ansehen\SPIELSTAND_ANSEHEN.bat` zeigt einen Spielstand als Text (Eigenschaften, laufende Zeitgeber), `TEST_308_WENIG_SPEICHER.bat` prüft Nr. 308.

**Linux:** genauso mit `bash Linux/patchen.sh` und `bash Linux/starten.sh wichtig` (bzw. `alles`, mit Probenlog: `wichtig log`, Original mit Probenlog: `original`, Testfassung: `test`). Nötig sind Python 3 und DOSBox, Anleitung: [Linux/LIESMICH.md](Linux/LIESMICH.md).

**Funktionieren meine Spielstände weiter?** Ja. Die Bugfix-Fassung ändert das Speicherformat nicht, kein Feld, keine
Größe. Eure alten Spielstände aus dem GOG-Ordner erscheinen beim Laden automatisch und lassen sich weiterspielen.
Was ihr mit der Bugfix-Fassung neu speichert, landet in einem eigenen Ordner unter `Build\`. Eure Original-Spielstände
werden dabei nie überschrieben. Und weil das Format gleich bleibt, kann man jederzeit zurück zum Original.

Der Patch (`Patch\*.ndp`, je 35–60 KB) enthält nur die geänderten Bytes, kein Originalprogramm. Ohne gekauftes
Spiel lässt sich damit nichts anfangen.

## Danke

Dieses Projekt steht auf den Schultern von Menschen, die sich jahrelang, unbezahlt und aus reiner Liebe zu diesen
Spielen durch Maschinencode gearbeitet haben. **Ohne sie gäbe es das hier nicht.**

| | |
|---|---|
| **Henne** | Er hat im Projekt **[Bright-Eyes](https://github.com/Henne/Bright-Eyes)** die eigentliche Herkulesarbeit geleistet: Die Schicksalsklinge Funktion für Funktion aus dem Maschinencode in binäräquivalenten Code zurückgewonnen, dazu die Werkzeuge und den Weg, den historischen Borland-Compiler in DOSBox anzusteuern. Über viele Jahre, größtenteils allein, mit einem Stundenaufwand, der sich kaum ermessen lässt. Er hat den Rohdiamanten ausgegraben. Seine native Fassung für Windows und Linux ohne DOSBox entsteht in [BrightEyes](https://github.com/Henne/BrightEyes). |
| **siebenstreich** | hat Bright-Eyes weitergeführt, den C-Code geschliffen und das Projekt am Leben gehalten ([github.com/siebenstreich/BrightEyes](https://github.com/siebenstreich/BrightEyes)), und hat unsere Fragen geduldig und offen beantwortet. |
| **Kerygma83** | hat mit **[MobileEyes](https://github.com/Kerygma83/mobile-eyes)** die Schicksalsklinge mobil in den Browser gebracht. Die CD-Musik-Umsetzung und der Intro-Ablauf unserer Windows-Fassung (Ordner `Nativ/`) stammen von dort (GPL v3). |
| **cmfrydos** | entschlüsselt mit dem **Riva HD Viewer** die Datenformate der Nordlandtrilogie (Dungeons, Ereigniszonen, Dialoge, Kampfsystem) und teilt seine Ergebnisse offen im Forum und im Wiki. |
| **Das Crystals-DSA-Forum** | Seit 2006 sammeln die Spielerinnen und Spieler dort Fehler, Beobachtungen und Rätsel der Nordlandtrilogie, im Thread „Bugs in Sternenschweif“, in den Truhenpatch-Threads, in Tipps-Sammlungen und in der Technischen Werkstatt. Viele Einträge unserer Fehlerlisten gehen auf ihre Meldungen zurück und sind dort zuerst beschrieben worden. Danke an alle, die dort über die Jahre geschrieben, gemessen und nachgespielt haben, und an die Forenbetreiber, die das alles erhalten. |
| **NRS** | hat 2016 im Crystals-Forum einen Sammelpatch für die Schicksalsklinge veröffentlicht, direkt im Maschinencode, rund 190 Änderungen ohne Quelltext. Seine Lösungen haben uns gezeigt, wie viele Stellen gemeint waren, und seine Datenkorrekturen stecken in der Bugfix-Fassung 1.2. |
| **Alle Beteiligten an Bright-Eyes, am BrightEyes-Wiki und an den Reverse-Engineering-Projekten der Nordlandtrilogie** | für Karten, Datenformate, Dokumentation und den langen Atem. |
| **Attic Entertainment Software** | für diese Spiele. 30 Jahre später lohnt es sich immer noch, jeden Winkel davon zu verstehen. |

Fehler in diesem Repository sind unsere eigenen. Alles, was gut daran ist, beruht auf ihrer Vorarbeit.

## Grundlage: Bright-Eyes

Die eigentliche Pionierarbeit, das Spiel aus dem Maschinencode in binäräquivalenten Code zurückzugewinnen, hat
**Henne** über viele Jahre im Projekt [Bright-Eyes](https://github.com/Henne/Bright-Eyes) geleistet; **siebenstreich** hat es weitergeführt
([github.com/siebenstreich/BrightEyes](https://github.com/siebenstreich/BrightEyes)). Dieser Stand baut darauf auf.

| Neu gegenüber Bright-Eyes | |
|---|---|
| **100 % bytegleich** | die letzten Bytes gefunden: Stack-Segment gehört zu DGROUP, Link mit dem IDE-Linker (`BC.EXE /b`), der den EXE-Namen groß schreibt wie das Original |
| **C statt C++** | Attic hat DSA 1 als C übersetzt; alle 106 Module als `.c`, wie im Original |
| Assembler | seg008/009/010/013 in Attics Schreibweise, kommentiert |
| Heldenerschaffung | `GEN.EXE` 1.05 baut ebenfalls bytegleich, Quelltext unverändert aus Bright-Eyes ([`Quelle/GEN`](Quelle/GEN/HERKUNFT.md)) |
| Beschriftung | sieben Prüfwellen, 117 Umbenennungen, Spieltexte als Kommentar an 3.406 Textstellen |
| Fehler im Original | 417 Einträge, davon 381 echte Fehler und 47 Exploits ([Fehlerliste](Analyse/Fehler/Spieler/Fehlerliste_Schicksalsklinge.pdf)) |
| 16 Fehler in Bright-Eyes | falsche Aufrufziele, Vorzeichen, Absturz in `pass_item` – korrigiert |
| Bau-Paket | Windows: `Bauen\BAUEN.bat` mit der DOSBox aus der GOG-Installation, Linux: `python3 Bauen/bauen.py` mit DOSBox Staging, 0.74 oder DOSBox-X |

## Bugfix-Fassung: die Schicksalsklinge ohne die Fehler von 1992

Neben dem originalgetreuen Bau gibt es eine **inoffizielle Fehlerbehebung**: rund 240 Fehler aus dem Original lassen
sich per Schalter beheben.

| | |
|---|---|
| Stufe „wichtig“ | kritische und mittlere Fehler, darunter 23 von 25 kritischen: Spiel hängt bei Priester, fliehendem Drachen und Einbruch, Totenschiff beendet das Spiel für alle Gruppen, Absturz bei der Gruppensuche, Stufenanstieg per ESC bringt 168.000 Dukaten |
| Stufe „alles“ | zusätzlich viele kleine Fehler ohne große Spielwirkung |
| Neu erreichbar | Fix 181: Auf Landreisen sind erstmals Höhlenbär, Kvillotter und die Jagden (Karene, Wildschwein, Auerochse, Nashorn) erreichbar, im Original kam praktisch nur ein einziger Wildtierkampf vor (abschaltbar mit `-DFIX_0181=0`). Dazu behoben: Bär und Krakenmolch würfeln AT/PA verkehrt, die Kvillotter beißt nie, Krakenmolch-Endlosschleife (177–180) |
| Exploits | standardmäßig mit behoben (z. B. KK +5 durch Umlegen am Körper). Wer sie behalten will: `FIX_EXPLOITS 0` |
| Spielstände | **kompatibel**, das Speicherformat ist unverändert |
| Bauen | `Bauen\BAUEN.bat wichtig` oder `Bauen\BAUEN.bat alles` (Linux: `python3 Bauen/bauen.py wichtig`) → `Build\BLADEM_FIX_WICHTIG.EXE` bzw. `BLADEM_FIX_ALLES.EXE` |
| Spielen | `BLADEM_FIX_WICHTIG_STARTEN.bat` bzw. `BLADEM_FIX_ALLES_STARTEN.bat` (eigene Spielstand-Ordner) |
| Stand | statisch vollständig geprüft, in DOSBox gestartet, **281 von 321 Korrekturen von einem Menschen im Spiel getestet** (Andrean im Crystals-Forum, Nr. 415 MooMoo), 30 nicht gezielt prüfbar, 10 offen ( [Teststand](BUGFIXES.md#teststand)) – Prüfliste in [Analyse/Bericht_Fehler_Patches.md](Analyse/Bericht_Fehler_Patches.md) |

Welcher Fehler wie behoben ist und was bewusst nicht geändert wurde: [Bauen/FIXES.md](Bauen/FIXES.md).

## Bauen (Windows und Linux)

Ausführlich in [START_HIER.md](START_HIER.md) und [Bauen/BAUEN.md](Bauen/BAUEN.md):

1. Python 3 installieren.
2. Borland C++ 3.1 besorgen (z. B. https://archive.org/details/bcpp31) und nach `Compiler\` kopieren.
3. Die eigene `SCHICKM.EXE` aus der GOG-Installation nach `Original\` kopieren (nur zum Vergleich).
4. `Bauen\BAUEN.bat` → „BYTEGLEICH mit dem Original“ (unter einer Minute).
5. `BLADEM_STARTEN.bat` startet das Spiel mit der gebauten EXE und den GOG-Daten.

**Linux:** Python 3 und DOSBox (Staging, 0.74 oder DOSBox-X) installieren, Schritte 2 und 3 wie oben, dann
`python3 Bauen/bauen.py` (bzw. `wichtig` / `alles`) und `bash Linux/starten.sh quelltext`. Mit DOSBox Staging geht beim
Bauen kurz ein Fenster auf. Einzelheiten im Abschnitt „Linux“ von [Bauen/BAUEN.md](Bauen/BAUEN.md).

## Aufbau

| Ordner | Inhalt |
|---|---|
| `Quelle/` | 106 Module in C, Assembler, Miles-Klangbibliothek (`AIL/`), Header, Projekt der Entwicklungsumgebung |
| `Analyse/` | [Zauberliste](Analyse/Zauberliste.md) ([zauber.json](Analyse/zauber.json)), [Talentliste](Analyse/Talentliste.md) ([talente.json](Analyse/talente.json)), [Gegenstandsliste](Analyse/Gegenstandsliste.md) ([gegenstaende.json](Analyse/gegenstaende.json)), Fehlerliste, Namensliste, Kopierschutz-Bericht, Quelltextkarte, Beschriftungsprüfung, Spieltexte |
| `Bauen/` | Bau-Paket für Windows und Linux (`bauen.py`, unter Windows über `BAUEN.bat`) |
| `Werkzeuge/` | Werkzeuge der Bearbeitung |
| `Referenz/` | der unveränderte Bright-Eyes-Stand |

Lesereihenfolge: [LIESMICH.md](LIESMICH.md). Gesamtbericht: [ABSCHLUSSBERICHT.md](ABSCHLUSSBERICHT.md).
Fortsetzung: Sternenschweif (DSA 2) im selben Stil, vollständig rekonstruiert.

## Lizenz und Rechte

GPL v2 wie Bright-Eyes ([LICENSE](LICENSE)). Rechte am Spiel bei den Rechteinhabern, kein Originalprogramm, keine
Spieldaten, kein Compiler im Repository: [RECHTE.md](RECHTE.md).

MooMoo mit Claude, Oktober 2026.
