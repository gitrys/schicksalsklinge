/*
 * pre.js - Emscripten-Dateisystembruecke (/spiel im MEMFS, /spielstand_schick im IDBFS)
 *          fuer DSA 1: Die Schicksalsklinge im Browser
 *
 * Lizenz: GNU General Public License Version 3 (GPL v3, siehe COPYING)
 *
 * Quellen & Konzept:
 *   Trennung von /spiel (MEMFS) und /spielstand_schick (IDBFS) nach dem Vorbild von
 *   MobileEyes (https://github.com/Kerygma83/mobile-eyes, Autor: Gero Ohrner, GPL v3).
 */

(function () {
    'use strict';

    const PFAD_SPIEL = '/spiel';
    const PFAD_SPIELSTAND = '/spielstand_schick';

    function istPersistenteSpielstandDatei(dateiName) {
        return (
            dateiName === 'GAMES.NAM' ||
            dateiName === 'HIMMEL.AN' ||
            dateiName === 'APFREI.AN' ||
            /\.(GAM|CHR)$/i.test(dateiName)
        );
    }

    let syncAktiv = false;
    let syncNochmal = false;
    const wartendeCallbacks = [];

    function sichereSpielstaendeNachIdbfsVerzeichnis() {
        const aktuelleNamen = new Set();
        try {
            for (const eintrag of FS.readdir(PFAD_SPIEL)) {
                if (eintrag === '.' || eintrag === '..') continue;
                if (!istPersistenteSpielstandDatei(eintrag)) continue;
                const normName = eintrag.toUpperCase();
                const inhalt = FS.readFile(`${PFAD_SPIEL}/${eintrag}`);
                FS.writeFile(`${PFAD_SPIELSTAND}/${normName}`, inhalt);
                aktuelleNamen.add(normName);
            }
        } catch (err) {
            console.warn('Lesen von /spiel fehlgeschlagen:', err);
        }

        try {
            for (const alterEintrag of FS.readdir(PFAD_SPIELSTAND)) {
                if (alterEintrag === '.' || alterEintrag === '..') continue;
                if (
                    istPersistenteSpielstandDatei(alterEintrag) &&
                    !aktuelleNamen.has(alterEintrag.toUpperCase())
                ) {
                    try {
                        FS.unlink(`${PFAD_SPIELSTAND}/${alterEintrag}`);
                    } catch (_) {}
                }
            }
        } catch (_) {}
    }

    function uebernehmeSpielstaendeAusIdbfsVerzeichnis() {
        let uebernommen = 0;
        try {
            for (const eintrag of FS.readdir(PFAD_SPIELSTAND)) {
                if (eintrag === '.' || eintrag === '..') continue;
                if (!istPersistenteSpielstandDatei(eintrag)) continue;
                const inhalt = FS.readFile(`${PFAD_SPIELSTAND}/${eintrag}`);
                const normName = eintrag.toUpperCase();
                FS.writeFile(`${PFAD_SPIEL}/${normName}`, inhalt);
                if (/\.CHR$/i.test(normName)) {
                    try {
                        FS.writeFile(`${PFAD_SPIEL}/TEMP/${normName}`, inhalt);
                    } catch (_) {}
                }
                uebernommen++;
            }
        } catch (err) {
            console.warn('Uebernahme aus /spielstand_schick fehlgeschlagen:', err);
        }
        return uebernommen;
    }

    function anstossenIdbfsSync() {
        if (syncAktiv) {
            syncNochmal = true;
            return;
        }
        syncAktiv = true;
        FS.syncfs(false, function (fehler) {
            syncAktiv = false;
            if (fehler) {
                console.warn('IDBFS-Schreibvorgang fehlgeschlagen:', fehler);
            }
            if (syncNochmal) {
                syncNochmal = false;
                anstossenIdbfsSync();
                return;
            }
            const abzuarbeiten = wartendeCallbacks.splice(0, wartendeCallbacks.length);
            for (const cb of abzuarbeiten) {
                try {
                    cb(!fehler);
                } catch (_) {}
            }
            if (typeof Module.onSpielstaendeGesichert === 'function') {
                try {
                    Module.onSpielstaendeGesichert(!fehler);
                } catch (_) {}
            }
        });
    }

    Module.spielstaendeSichern = function () {
        return new Promise(function (resolve) {
            try {
                sichereSpielstaendeNachIdbfsVerzeichnis();
                wartendeCallbacks.push(resolve);
                anstossenIdbfsSync();
            } catch (err) {
                console.warn('Spielstand-Sicherung fehlgeschlagen:', err);
                resolve(false);
            }
        });
    };

    /* URL-Parameter auf main()-Argumente abbilden */
    Module.arguments = Module.arguments || [];
    try {
        const urlSuchParams = new URLSearchParams(window.location.search);
        if (
            urlSuchParams.get('keinIntro') === '1' ||
            urlSuchParams.has('ohneIntro') ||
            urlSuchParams.get('intro') === '0'
        ) {
            if (!Module.arguments.includes('--kein-intro')) {
                Module.arguments.push('--kein-intro');
            }
        }
        const musikWahl = urlSuchParams.get('musik');
        if (musikWahl === 'opl' || musikWahl === 'adlib') {
            Module.arguments.push('--music=opl');
        } else if (musikWahl === 'cd' || musikWahl === 'ogg') {
            Module.arguments.push('--music=cd');
        }
    } catch (_) {}

    Module.preRun = Module.preRun || [];
    Module.preRun.push(function () {
        addRunDependency('schick_fs_init');
        (async function () {
            try {
                FS.mkdirTree(PFAD_SPIEL);
                // Nur der kleine Patch kommt vom selben Server. Die Kopie bleibt im MEMFS.
                if (document.getElementById('select-fix-stufe').value !== 'original') {
                    try {
                        const res = await fetch('SCHICK.DAT.ndp', {cache: 'no-cache'});
                        if (res.ok) FS.writeFile('/SCHICK.DAT.ndp', new Uint8Array(await res.arrayBuffer()));
                    } catch (_) { /* Die Plattform protokolliert den Rueckfall aufs Original. */ }
                }
                FS.mkdirTree(`${PFAD_SPIEL}/TEMP`);
                FS.mkdirTree(`${PFAD_SPIEL}/MUSIC`);

                if (typeof Module.spieldatenHolen === 'function') {
                    const spieldatenMap = await Module.spieldatenHolen();
                    for (const [relPfad, rohDaten] of spieldatenMap.entries()) {
                        const segmente = relPfad.split('/');
                        if (segmente.length > 1) {
                            FS.mkdirTree(`${PFAD_SPIEL}/` + segmente.slice(0, -1).join('/'));
                        }
                        const bytes = rohDaten instanceof Uint8Array ? rohDaten : new Uint8Array(rohDaten);
                        FS.writeFile(`${PFAD_SPIEL}/${relPfad}`, bytes);
                        if (/^[A-Z0-9_]+\.CHR$/i.test(relPfad)) {
                            try {
                                FS.writeFile(`${PFAD_SPIEL}/TEMP/${relPfad.toUpperCase()}`, bytes);
                            } catch (_) {}
                        }
                    }
                }

                try {
                    FS.stat(`${PFAD_SPIEL}/PROBEN.CSV`);
                } catch (_) {
                    FS.writeFile(`${PFAD_SPIEL}/PROBEN.CSV`, new Uint8Array(0));
                }

                let idbfsEingehakt = false;
                try {
                    FS.mkdirTree(PFAD_SPIELSTAND);
                    FS.mount(IDBFS, {}, PFAD_SPIELSTAND);
                    idbfsEingehakt = true;
                } catch (err) {
                    console.warn('IDBFS-Mount fehlgeschlagen:', err);
                }

                if (idbfsEingehakt) {
                    await new Promise(function (resolve) {
                        FS.syncfs(true, function (fehler) {
                            if (fehler) {
                                console.warn('Laden aus IDBFS fehlgeschlagen:', fehler);
                            }
                            resolve();
                        });
                    });
                    const anzahlGeladen = uebernehmeSpielstaendeAusIdbfsVerzeichnis();
                    if (anzahlGeladen === 0) {
                        sichereSpielstaendeNachIdbfsVerzeichnis();
                        anstossenIdbfsSync();
                    }
                }

                try {
                    FS.stat(`${PFAD_SPIEL}/GAMES.NAM`);
                } catch (_) {
                    FS.writeFile(`${PFAD_SPIEL}/GAMES.NAM`, new Uint8Array(45));
                }
                try {
                    FS.chdir(PFAD_SPIEL);
                } catch (err) {
                    console.warn('chdir(/spiel) fehlgeschlagen:', err);
                }
            } catch (err) {
                console.warn('Dateisystem-Initialisierung fehlgeschlagen:', err);
                if (typeof Module.setStatus === 'function') {
                    Module.setStatus('Spieldaten fehlen oder konnten nicht geladen werden.');
                }
            } finally {
                removeRunDependency('schick_fs_init');
            }
        })();
    });
})();
