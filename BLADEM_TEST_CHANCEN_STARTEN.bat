@echo off
rem ============================================================
rem  BLADEM_TEST_CHANCEN_STARTEN.bat - startet die TESTFASSUNG
rem  Build\BLADEM_TEST_CHANCEN.EXE: alle Fehlerbehebungen wie ALLES, aber
rem  seltene Ereignisse viel haeufiger, damit man sie pruefen kann:
rem    Strassenhaendler in Thorwal, Prem, Phexcaer, Oberorken etwa 1:9 je
rem    Schritt statt 1:900 (Nr. 65, 332), Olvir/Treborn-Begegnung jeden
rem    Reisetag (ab dem 4. Monat), davon 3 von 4 Treborn Kolberg (Nr. 338, 341),
rem    in der Alten Zwingfeste Ebene 1 Feld (1,2) Kampf DTHO05 mit Druide
rem    (Spruchbuch 1: Boeser Blick, Nr. 31) und Priester (Spruchbuch 8: Balsam,
rem    Nr. 36) sowie auf der Route Phexcaer-Skelellen die Olimone-Begegnung
rem    sofort bei Meile 1 (Nr. 171), dazu (ab 1.5q) der Taschendieb in den vier
rem    grossen Staedten etwa 1:9 je Schritt (Nr. 64), dazu (ab 1.5r) in der
rem    Speisekammer der Alten Zwingfeste (Ebene 1, Feld 7,6, Blick Nord) zuerst
rem    eine Testtruhe mit langen Gegenstandsnamen (Nr. 216), dazu (ab 1.5x) auf
rem    Ebene 1, Felder (10,1) und (13,4) ein einzelner Lindwurm (Nr. 462).
rem  NUR ZUM PRUEFEN, NICHT ZUM NORMALEN SPIELEN. Das Probenlog ist immer an.
rem  Spielstaende landen in Build\Testspielstaende_Test_Chancen. Beim Start
rem  kommen die Spielstaende der ALLES-Fassung dazu (nur fehlende Dateien),
rem  so laesst sich ein ALLES-Spielstand direkt laden; zurueck geht nichts.
rem  Gebaut wird sie mit Bauen\BAUEN.bat test (oder PATCHEN.bat).
rem  Den Spielordner findet SPIELPFAD_SUCHEN.cmd (oder fragt nach).
rem ============================================================

set "HIER=%~dp0"
set "BUILD=%HIER%Build"
set "SAVES=%BUILD%\Testspielstaende_Test_Chancen"
set "ALLES_SAVES=%BUILD%\Testspielstaende_Fix_Alles"
set "PROBENLOG=1"
set "FIXEXE=%BUILD%\BLADEM_TEST_CHANCEN.EXE"
set "RUN=%BUILD%\Test_Chancen"
set "CONF=%TEMP%\dosbox_bladem_test_chancen.conf"

if not exist "%FIXEXE%" goto keinexe
call "%HIER%SPIELPFAD_SUCHEN.cmd"
if not defined SPIEL goto keinspiel
set "GOG=%SPIEL%"
if not exist "%SAVES%" mkdir "%SAVES%"
rem --- Spielstaende der ALLES-Fassung mitnehmen (nur fehlende Dateien; vorhandene Test-Spielstaende bleiben)
if exist "%ALLES_SAVES%" robocopy "%ALLES_SAVES%" "%SAVES%" *.GAM GAMES.NAM /XC /XN /XO /R:1 /W:1 >nul
rem --- Spielordner in den Spielstand-Ordner spiegeln: nur fehlende Dateien, vorhandene (Spielstaende,
rem     korrigierte Spieldaten) bleiben. Die DOSBox 0.74 von GOG kennt keine Overlay-Laufwerke, deshalb ist
rem     dieser Ordner das ganze Laufwerk C:. Alte Spielstaende des Originals (Windows-VirtualStore) kommen mit.
rem     Nur die Dateien direkt im Spielordner, keine Unterordner: so kann ein Bugfix-Ordner, der im
rem     Spielordner liegt, nicht in sich selbst kopiert werden.
robocopy "%GOG%" "%SAVES%" /XC /XN /XO /R:1 /W:1 /XF game.gog game.inst *.pdf *.zip TRACK16.WAV *.lnk *.ico *.dll *.ini *.info unins000.* goggame* >nul
set "VSTORE=%LOCALAPPDATA%\VirtualStore%GOG:~2%"
if exist "%VSTORE%" robocopy "%VSTORE%" "%SAVES%" /XC /XN /XO /R:1 /W:1 >nul
rem     Einzige Ausnahme: TEMP (dort liegen die Start-Helden, das Spiel legt den Ordner nicht selbst an)
if not exist "%SAVES%\TEMP" mkdir "%SAVES%\TEMP"
if exist "%GOG%\TEMP" robocopy "%GOG%\TEMP" "%SAVES%\TEMP" /XC /XN /XO /R:1 /W:1 >nul
if exist "%VSTORE%\TEMP" robocopy "%VSTORE%\TEMP" "%SAVES%\TEMP" /XC /XN /XO /R:1 /W:1 >nul
if not exist "%RUN%" mkdir "%RUN%"
copy /y "%FIXEXE%" "%RUN%\BLADEM.EXE" >nul
rem --- korrigierte Spieldaten (von PATCHEN.bat) in den Spielstand-Ordner legen
if exist "%BUILD%\SCHICK.DAT" copy /y "%BUILD%\SCHICK.DAT" "%SAVES%\SCHICK.DAT" >nul
rem --- Probenlog: in der Testfassung immer an.
rem     Das Spiel schreibt nur, wenn PROBEN.CSV da ist. Ein altes Log wandert nach Build\Probenlogs.
if exist "%SAVES%\PROBEN.CSV" for %%A in ("%SAVES%\PROBEN.CSV") do if %%~zA==0 del "%SAVES%\PROBEN.CSV"
if exist "%SAVES%\PROBEN.CSV" (
  if not exist "%BUILD%\Probenlogs" mkdir "%BUILD%\Probenlogs"
  for /f %%t in ('powershell -NoProfile -Command "Get-Date -Format yyyy-MM-dd_HH-mm-ss"') do move /y "%SAVES%\PROBEN.CSV" "%BUILD%\Probenlogs\PROBEN_Test_Chancen_%%t.CSV" >nul
)
if "%PROBENLOG%"=="1" (
  type nul > "%SAVES%\PROBEN.CSV"
  start "Probenlog" powershell -NoProfile -ExecutionPolicy Bypass -File "%HIER%Probenlog\probenlog_fenster.ps1" -Datei "%SAVES%\PROBEN.CSV"
)

rem --- Zusatzfunktionen, die Schalter liegen neben den Startdateien:
rem     HIMMEL_AN.bat / HIMMEL_AUS.bat                   lebendiger Stadthimmel (Vorgabe aus) -> HIMMEL.AN im Spielstand-Ordner
rem     SPEICHERN_OHNE_AP_AN.bat / _AUS.bat              Speichern ohne AP-Verlust (Vorgabe aus) -> APFREI.AN im Spielstand-Ordner
rem     DREHEN_AN.bat / DREHEN_AUS.bat                   fluessiges Drehen (Vorgabe an) -> DREHEN.AUS im Spielstand-Ordner
if exist "%SAVES%\HIMMEL.AUS" del "%SAVES%\HIMMEL.AUS"
if exist "%HIER%HIMMEL_AN.txt" type nul > "%SAVES%\HIMMEL.AN"
if not exist "%HIER%HIMMEL_AN.txt" if exist "%SAVES%\HIMMEL.AN" del "%SAVES%\HIMMEL.AN"
if exist "%HIER%SPEICHERN_OHNE_AP.txt" type nul > "%SAVES%\APFREI.AN"
if not exist "%HIER%SPEICHERN_OHNE_AP.txt" if exist "%SAVES%\APFREI.AN" del "%SAVES%\APFREI.AN"
if exist "%HIER%DREHEN_AUS.txt" type nul > "%SAVES%\DREHEN.AUS"
if not exist "%HIER%DREHEN_AUS.txt" if exist "%SAVES%\DREHEN.AUS" del "%SAVES%\DREHEN.AUS"

rem --- Schiffsmusik (Fehler 415): liegt TRACK16.WAV oder dsa1mus_2021-04-26.zip neben dieser Datei oder im Spielordner,
rem     bekommt die CD einen Titel 16. Die eigene CD-Beschreibung liegt in Build\Schiffsmusik, sonst bleibt es bei game.inst.
set "CDBILD=%GOG%\game.inst"
set "SCHIFF="
for %%O in ("%HIER%" "%GOG%\" "%HIER%..\" "%HIER%..\..\") do (
  if exist "%%~OTRACK16.WAV" set "SCHIFF=1"
  if exist "%%~Odsa1mus_2021-04-26.zip" set "SCHIFF=1"
)
if defined SCHIFF for /f "usebackq delims=" %%c in (`powershell -NoProfile -ExecutionPolicy Bypass -File "%HIER%Patch\schiffsmusik.ps1"`) do if exist "%%c" set "CDBILD=%%c"

rem --- DOSBox-Startbefehle in eine kleine Zusatz-Konfiguration schreiben
rem     C: = Spielstand-Ordner (Kopie des Spielordners, dort landen auch die Spielstaende)
rem     D: = CD-Abbild von GOG (CD-Audio)
rem     E: = Build\Test_Chancen (die Test-EXE als BLADEM.EXE)
> "%CONF%" echo [sdl]
>>"%CONF%" echo fullscreen=false
>>"%CONF%" echo [autoexec]
>>"%CONF%" echo @echo off
>>"%CONF%" echo mount C "%SAVES%"
if exist "%GOG%\game.inst" >>"%CONF%" echo imgmount D "%CDBILD%" -t iso
>>"%CONF%" echo mount E "%RUN%"
>>"%CONF%" echo C:
>>"%CONF%" echo cls
>>"%CONF%" echo intro
>>"%CONF%" echo E:\BLADEM.EXE
>>"%CONF%" echo echo.
>>"%CONF%" echo echo BLADEM_TEST_CHANCEN.EXE (TESTFASSUNG mit erhoehten Ereignischancen) wurde beendet. Taste druecken zum Schliessen.
>>"%CONF%" echo pause
>>"%CONF%" echo exit

rem --- Einstellungen des Spielordners (Grafik, Sound), falls vorhanden, plus unsere Startbefehle
cd /d "%GOG%\DOSBOX"
if exist "..\dosbox_realms1.conf" start "" DOSBox.exe -conf "..\dosbox_realms1.conf" -conf "%CONF%" -noconsole
if not exist "..\dosbox_realms1.conf" start "" DOSBox.exe -conf "%CONF%" -noconsole
exit /b

:keinspiel
echo Ohne den Spielordner der Schicksalsklinge (GOG) kann das Spiel nicht starten.
pause
exit /b

:keinexe
echo Build\BLADEM_TEST_CHANCEN.EXE fehlt. Erst PATCHEN.bat ausfuehren (ohne Compiler) oder Bauen\BAUEN.bat test.
pause
exit /b
