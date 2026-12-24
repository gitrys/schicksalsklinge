/*
 * dsa_mods.h - Probefassung eines Mod-Systems (wird nur von dsa_platform_sdl2.cpp eingebunden)
 *
 * Eine Mod ist ein Ordner:
 *   mods/<id>/mod.json             Name, Beschreibung, Abhaengigkeiten (liest nur der Starter)
 *   mods/<id>/dateien/COMPASS      ersetzt die gleichnamige Datei aus SCHICK.DAT
 *   mods/<id>/texte/TEXT.LTX.txt   ersetzt einzelne Texte, je Zeile "Nummer = neuer Text" (UTF-8),
 *                                  oder verbessert Stellen darin: "Nummer: falsch => richtig"
 *   mods/<id>/skript.lua           Lua-Skript, laeuft in den Stufen Wichtig und Alle (src/seg_lua.c)
 *
 * DSA_MODS=<id>;<id>  aktive Mods in Ladereihenfolge, bei Ueberschneidungen gewinnt die spaetere.
 * DSA_MODS_DIR        Ordner mit den Mods (voller Pfad).
 * Ohne DSA_MODS passiert nichts. SCHICK.DAT und Spielstaende werden nie veraendert.
 * Was geladen oder abgelehnt wurde, steht nach dem Start in <DSA_MODS_DIR>/protokoll.txt.
 */
#ifndef DSA_MODS_H
#define DSA_MODS_H

#include <ctype.h>
#include <dirent.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <map>
#include <set>
#include <string>
#include <vector>
#ifdef _WIN32
#include <io.h>
#include <sys/stat.h>
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace dsa_mods {

struct Mod {
    std::string id;
    std::map<std::string, std::string> dateien;                /* NAME -> Pfad */
    std::map<std::string, std::map<int, std::string> > texte;  /* NAME -> Nummer -> Text (Zeichensatz des Spiels) */
    std::map<std::string, std::map<int, std::vector<std::pair<std::string, std::string> > > > stellen;  /* ... -> falsch, richtig */
    std::string skript;                                        /* Pfad von skript.lua oder leer */
};

static std::vector<Mod>      g_mods;
static std::string           g_protokoll;      /* Pfad */
static std::set<std::string> g_gemeldet;       /* jede Meldung nur einmal */
static bool                  g_geladen = false;

static void melde(const char *fmt, ...) {
    char zeile[700];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(zeile, sizeof(zeile), fmt, ap);
    va_end(ap);
    if (!g_gemeldet.insert(zeile).second) return;
    FILE *fp = fopen(g_protokoll.c_str(), "a");
    if (!fp) return;
    fprintf(fp, "%s\n", zeile);
    fclose(fp);
}

static std::string gross(std::string s) {
    for (size_t i = 0; i < s.size(); ++i) s[i] = (char)toupper((unsigned char)s[i]);
    return s;
}

static bool gueltige_id(const std::string &id) {
    if (id.empty() || id.size() > 40) return false;
    for (size_t i = 0; i < id.size(); ++i) {
        char c = id[i];
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '-')) return false;
    }
    return true;
}

static bool lies_datei(const std::string &pfad, std::string &aus) {
    FILE *fp = fopen(pfad.c_str(), "rb");
    if (!fp) return false;
    char buf[4096];
    size_t n;
    aus.clear();
    while ((n = fread(buf, 1, sizeof(buf), fp)) > 0) aus.append(buf, n);
    fclose(fp);
    return true;
}

static std::vector<std::string> ordner_inhalt(const std::string &pfad) {
    std::vector<std::string> namen;
    DIR *d = opendir(pfad.c_str());
    if (!d) return namen;
    while (struct dirent *e = readdir(d)) {
        if (e->d_name[0] != '.') namen.push_back(e->d_name);
    }
    closedir(d);
    return namen;
}

/* UTF-8 -> Zeichensatz des Spiels (CP437), \xNN fuer Steuerzeichen wie die Farbumschaltung \xF1 ... \xF0 */
static bool wandle_text(const std::string &ein, std::string &aus) {
    static const struct { const char *utf8; char dos; } umlaute[] = {
        { "\xC3\xA4", '\x84' }, { "\xC3\xB6", '\x94' }, { "\xC3\xBC", '\x81' }, { "\xC3\x9F", '\xE1' },
        { "\xC3\x84", '\x8E' }, { "\xC3\x96", '\x99' }, { "\xC3\x9C", '\x9A' }
    };
    aus.clear();
    for (size_t i = 0; i < ein.size(); ) {
        if (ein[i] == '\\' && i + 3 < ein.size() && ein[i + 1] == 'x' &&
            isxdigit((unsigned char)ein[i + 2]) && isxdigit((unsigned char)ein[i + 3])) {
            char c = (char)strtol(ein.substr(i + 2, 2).c_str(), NULL, 16);
            if (c == 0) return false;   /* 0 trennt die Texte */
            aus += c;
            i += 4;
        } else if ((unsigned char)ein[i] < 0x80) {
            aus += ein[i++];
        } else {
            size_t u = 0;
            while (u < sizeof(umlaute) / sizeof(umlaute[0]) && ein.compare(i, 2, umlaute[u].utf8) != 0) ++u;
            if (u == sizeof(umlaute) / sizeof(umlaute[0])) return false;
            aus += umlaute[u].dos;
            i += 2;
        }
    }
    return true;
}

static void lies_texte(Mod &mod, const std::string &name, const std::string &pfad) {
    std::string inhalt;
    if (!lies_datei(pfad, inhalt)) return;
    if (inhalt.compare(0, 3, "\xEF\xBB\xBF") == 0) inhalt.erase(0, 3);
    for (size_t p = 0; p < inhalt.size(); ) {
        size_t ende = inhalt.find('\n', p);
        if (ende == std::string::npos) ende = inhalt.size();
        std::string zeile = inhalt.substr(p, ende - p);
        p = ende + 1;
        while (!zeile.empty() && (zeile[zeile.size() - 1] == '\r')) zeile.erase(zeile.size() - 1);
        if (zeile.empty() || zeile[0] == '#') continue;
        char *rest = NULL;
        long nr = strtol(zeile.c_str(), &rest, 10);
        const bool hat_nr = rest != zeile.c_str();
        while (*rest == ' ') ++rest;
        std::string text;
        if (hat_nr && nr >= 0 && rest[0] == ':' && rest[1] == ' ') {
            const std::string beide = rest + 2;
            const size_t pfeil = beide.find(" => ");
            std::string falsch, richtig;
            if (pfeil == std::string::npos || pfeil == 0 || !wandle_text(beide.substr(0, pfeil), falsch) ||
                !wandle_text(beide.substr(pfeil + 4), richtig)) {
                melde("ABGELEHNT  %s: Zeile in %s nicht lesbar: %.60s", mod.id.c_str(), name.c_str(), zeile.c_str());
            } else {
                mod.stellen[name][(int)nr].push_back(std::make_pair(falsch, richtig));
            }
            continue;
        }
        if (!hat_nr || nr < 0 || *rest != '=' || !wandle_text(rest + (rest[1] == ' ' ? 2 : 1), text)) {
            melde("ABGELEHNT  %s: Zeile in %s nicht lesbar: %.60s", mod.id.c_str(), name.c_str(), zeile.c_str());
            continue;
        }
        mod.texte[name][(int)nr] = text;
    }
}

static void lade(void) {
    g_geladen = true;
    const char *liste = getenv("DSA_MODS");
    const char *ordner = getenv("DSA_MODS_DIR");
    if (!liste || !liste[0] || !ordner || !ordner[0]) return;
    const std::string basis = ordner;
    g_protokoll = basis + "/protokoll.txt";
    remove(g_protokoll.c_str());

    std::string rest = liste;
    while (!rest.empty()) {
        size_t t = rest.find(';');
        std::string id = rest.substr(0, t);
        rest = t == std::string::npos ? "" : rest.substr(t + 1);
        if (!gueltige_id(id)) continue;
        Mod mod;
        mod.id = id;
        const std::string pfad = basis + "/" + id;
        std::vector<std::string> namen = ordner_inhalt(pfad + "/dateien");
        for (size_t i = 0; i < namen.size(); ++i) mod.dateien[gross(namen[i])] = pfad + "/dateien/" + namen[i];
        namen = ordner_inhalt(pfad + "/texte");
        for (size_t i = 0; i < namen.size(); ++i) {
            std::string n = gross(namen[i]);
            if (n.size() > 4 && n.compare(n.size() - 4, 4, ".TXT") == 0)
                lies_texte(mod, n.substr(0, n.size() - 4), pfad + "/texte/" + namen[i]);
        }
        if (FILE *fp = fopen((pfad + "/skript.lua").c_str(), "rb")) {
            fclose(fp);
            mod.skript = pfad + "/skript.lua";
        }
        g_mods.push_back(mod);
        melde("MOD        %d. %s", (int)g_mods.size(), id.c_str());
    }
}

/* Platzhalter (%s, %d ...) muessen in Art und Reihenfolge gleich bleiben, sonst wuerde das Spiel abstuerzen. */
static std::string platzhalter(const std::string &s) {
    std::string aus;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] != '%') continue;
        size_t e = i + 1;
        while (e < s.size() && strchr("0123456789.+-# l", s[e])) ++e;
        std::string p = s.substr(i, e + 1 - i);
        if (p == "%S") p = "%s";   /* Tippfehler im Original (SPELLTXT.LTX 5), eine Mod darf ihn verbessern */
        aus += p;
        i = e;
    }
    return aus;
}

static void ersetze_texte(const std::string &name, const Mod &mod, const std::map<int, std::string> &neu,
                          std::string &daten, size_t original_laenge) {
    /* TLK-Dateien (Dialoge) haben vor den Texten einen Kopf, dessen Laenge vorne steht */
    size_t start = 0;
    if (name.size() > 4 && name.compare(name.size() - 4, 4, ".TLK") == 0) {
        if (daten.size() < 6) return;
        const unsigned char *k = (const unsigned char *)daten.data();
        uint32_t kopf = k[0] | (k[1] << 8) | (k[2] << 16) | ((uint32_t)k[3] << 24);
        if (kopf > daten.size() - 6) return;
        start = kopf + 6;
    }
    std::vector<std::string> texte;
    for (size_t p = start; p < daten.size(); ) {
        size_t e = daten.find('\0', p);
        if (e == std::string::npos) e = daten.size();
        texte.push_back(daten.substr(p, e - p));
        p = e + 1;
    }
    /* So viel Platz haben die Textpuffer des Spiels (init_global_buffer) */
    const size_t platz = name == "TEXT.LTX" ? 30500 : (original_laenge > start + 10000 ? original_laenge : start + 10000);
    size_t laenge = daten.size();
    for (std::map<int, std::string>::const_iterator it = neu.begin(); it != neu.end(); ++it) {
        /* Fehlende Texte darf eine Mod am Ende der Datei lueckenlos anhaengen (im Original etwa SERSKE.LTX) */
        if (it->first == (int)texte.size() && it->first < 150 && laenge + it->second.size() + 1 <= platz) {
            laenge += it->second.size() + 1;
            texte.push_back(it->second);
            melde("TEXT       %s: %s Nr. %d (neu)", mod.id.c_str(), name.c_str(), it->first);
            continue;
        }
        if (it->first >= (int)texte.size()) {
            melde("ABGELEHNT  %s: %s hat keinen Text Nr. %d", mod.id.c_str(), name.c_str(), it->first);
            continue;
        }
        std::string &alt = texte[it->first];
        if (platzhalter(alt) != platzhalter(it->second)) {
            melde("ABGELEHNT  %s: %s Nr. %d hat andere Platzhalter als das Original", mod.id.c_str(), name.c_str(), it->first);
            continue;
        }
        if (laenge - alt.size() + it->second.size() > platz) {
            melde("ABGELEHNT  %s: %s Nr. %d ist zu lang, der Platz reicht nicht", mod.id.c_str(), name.c_str(), it->first);
            continue;
        }
        laenge = laenge - alt.size() + it->second.size();
        alt = it->second;
        melde("TEXT       %s: %s Nr. %d", mod.id.c_str(), name.c_str(), it->first);
    }
    daten.resize(start);
    for (size_t i = 0; i < texte.size(); ++i) { daten += texte[i]; daten += '\0'; }
}

/* Namenlose Datei ausserhalb des Spielordners, verschwindet beim Schliessen. */
static int temporaere_datei(const std::string &daten) {
#ifdef _WIN32
    char ordner[MAX_PATH], pfad[MAX_PATH];
    if (!GetTempPathA(sizeof(ordner), ordner) || !GetTempFileNameA(ordner, "dsa", 0, pfad)) return -1;
    int fd = _open(pfad, _O_RDWR | _O_BINARY | _O_CREAT | _O_TRUNC | _O_TEMPORARY, _S_IREAD | _S_IWRITE);
#else
    char pfad[] = "/tmp/dsa_modXXXXXX";
    int fd = mkstemp(pfad);
    if (fd >= 0) unlink(pfad);
#endif
    if (fd < 0) return -1;
    if (write(fd, daten.data(), (unsigned int)daten.size()) != (int)daten.size()) { close(fd); return -1; }
    lseek(fd, 0, SEEK_SET);
    return fd;
}

/* original_fd steht am Anfang der Datei in SCHICK.DAT. Ergebnis: neues Handle oder -1, wenn keine Mod sie aendert. */
static int oeffne(const char *dateiname, int original_fd, uint32_t laenge) {
    if (!g_geladen) lade();
    if (g_mods.empty()) return -1;
    const std::string name = gross(dateiname);
    bool betroffen = false;
    for (size_t i = 0; i < g_mods.size(); ++i)
        betroffen = betroffen || g_mods[i].dateien.count(name) || g_mods[i].texte.count(name);
    if (!betroffen) return -1;

    const long pos = lseek(original_fd, 0, SEEK_CUR);
    std::string daten(laenge, '\0');
    const bool gelesen = read(original_fd, &daten[0], laenge) == (int)laenge;
    lseek(original_fd, pos, SEEK_SET);
    if (!gelesen) return -1;

    for (size_t i = 0; i < g_mods.size(); ++i) {
        const Mod &mod = g_mods[i];
        std::map<std::string, std::string>::const_iterator d = mod.dateien.find(name);
        if (d != mod.dateien.end()) {
            std::string neu;
            if (!lies_datei(d->second, neu) || neu.empty()) {
                melde("ABGELEHNT  %s: %s nicht lesbar", mod.id.c_str(), name.c_str());
            } else if (neu.size() > laenge) {
                /* Viele Puffer im Spiel sind genau auf die Originaldatei bemessen. */
                melde("ABGELEHNT  %s: %s ist mit %u Byte groesser als das Original (%u)", mod.id.c_str(), name.c_str(),
                      (unsigned)neu.size(), (unsigned)laenge);
            } else {
                daten = neu;
                melde("DATEI      %s: %s", mod.id.c_str(), name.c_str());
            }
        }
        std::map<std::string, std::map<int, std::string> >::const_iterator t = mod.texte.find(name);
        if (t == mod.texte.end()) continue;
        const std::string endung = name.size() > 4 ? name.substr(name.size() - 4) : "";
        if (endung == ".LTX" || endung == ".TLK" || endung == ".DTX") ersetze_texte(name, mod, t->second, daten, laenge);
        else melde("ABGELEHNT  %s: %s ist keine Textdatei", mod.id.c_str(), name.c_str());
    }
    return temporaere_datei(daten);
}

struct Stelle { size_t von, bis; std::string neu; };

/* Steht an der Fundstelle p schon der richtige Text? Bei "WAGEN => WAGEN," steckt das Falsche im Richtigen und wird
 * auch dann gefunden, wenn MiauKuhs korrigierte SCHICK_FIX.DAT das Komma schon hat. */
static bool schon_richtig(const std::string &alt, size_t p, const std::string &falsch, const std::string &richtig) {
    for (size_t k = richtig.find(falsch); k != std::string::npos; k = richtig.find(falsch, k + 1))
        if (k <= p && alt.compare(p - k, richtig.size(), richtig) == 0) return true;
    return false;
}

/*
 * Verbessert die Stellen "falsch => richtig" aller aktiven Mods. Wird aufgerufen, nachdem das Spiel eine Textdatei
 * geladen und in Zeiger zerlegt hat. Verbesserte Texte liegen in eigenem Speicher, der Textpuffer des Spiels bleibt
 * unveraendert, darum gibt es keine Laengengrenze.
 * Alle Mods suchen im selben Ausgangstext. So koennen mehrere denselben Text verbessern. Treffen sich zwei genau an
 * derselben Stelle, gewinnt die spaetere. Woerter, die nur zum Wiederfinden dabeistehen, zaehlen dafuer nicht.
 */
static void verbessere(const char *dateiname, char **texte, const char *puffer, uint32_t laenge) {
    static std::map<std::string, std::map<int, std::string> > kopien;
    if (!g_geladen) lade();
    if (g_mods.empty()) return;
    const std::string name = gross(dateiname);
    int anzahl = -1;
    std::map<int, std::vector<Stelle> > alle;

    for (size_t m = g_mods.size(); m-- > 0; ) {
        const Mod &mod = g_mods[m];
        std::map<std::string, std::map<int, std::vector<std::pair<std::string, std::string> > > >::const_iterator d = mod.stellen.find(name);
        if (d == mod.stellen.end()) continue;
        if (anzahl < 0) {
            anzahl = 0;
            for (uint32_t i = 0; i < laenge; ++i) anzahl += puffer[i] == 0;
        }
        for (std::map<int, std::vector<std::pair<std::string, std::string> > >::const_iterator t = d->second.begin(); t != d->second.end(); ++t) {
            if (t->first >= anzahl) {
                melde("ABGELEHNT  %s: %s hat keinen Text Nr. %d", mod.id.c_str(), name.c_str(), t->first);
                continue;
            }
            const std::string alt = texte[t->first];
            for (size_t k = 0; k < t->second.size(); ++k) {
                const std::string &falsch = t->second[k].first, &richtig = t->second[k].second;
                const size_t p = alt.find(falsch);
                if (p == std::string::npos ? alt.find(richtig) != std::string::npos : schon_richtig(alt, p, falsch, richtig)) {
                    melde("SCHON DA   %s: %s Nr. %d, Stelle %d", mod.id.c_str(), name.c_str(), t->first, (int)k + 1);
                    continue;
                }
                if (p == std::string::npos) {
                    melde("NICHT DA   %s: %s Nr. %d, Stelle %d", mod.id.c_str(), name.c_str(), t->first, (int)k + 1);
                    continue;
                }
                if (platzhalter(falsch) != platzhalter(richtig)) {
                    melde("ABGELEHNT  %s: %s Nr. %d hat andere Platzhalter als das Original", mod.id.c_str(), name.c_str(), t->first);
                    continue;
                }
                size_t vorn = 0, hinten = 0;
                const size_t kurz = falsch.size() < richtig.size() ? falsch.size() : richtig.size();
                while (vorn < kurz && falsch[vorn] == richtig[vorn]) ++vorn;
                while (hinten < kurz - vorn && falsch[falsch.size() - 1 - hinten] == richtig[richtig.size() - 1 - hinten]) ++hinten;
                Stelle s;
                s.von = p + vorn;
                s.bis = p + falsch.size() - hinten;
                s.neu = richtig.substr(vorn, richtig.size() - vorn - hinten);
                std::vector<Stelle> &liste = alle[t->first];
                size_t i = 0;
                while (i < liste.size() && s.von != liste[i].von && (s.bis <= liste[i].von || s.von >= liste[i].bis)) ++i;
                if (i < liste.size()) {
                    if (s.von != liste[i].von || s.bis != liste[i].bis || s.neu != liste[i].neu)
                        melde("UEBERGANGEN %s: %s Nr. %d, eine andere Mod aendert dieselbe Stelle", mod.id.c_str(), name.c_str(), t->first);
                    continue;
                }
                liste.push_back(s);
                melde("STELLE     %s: %s Nr. %d", mod.id.c_str(), name.c_str(), t->first);
            }
        }
    }

    for (std::map<int, std::vector<Stelle> >::iterator a = alle.begin(); a != alle.end(); ++a) {
        std::string neu = texte[a->first];
        std::vector<Stelle> &liste = a->second;
        /* von hinten nach vorn, damit die Positionen stimmen */
        while (!liste.empty()) {
            size_t letzte = 0;
            for (size_t i = 1; i < liste.size(); ++i) if (liste[i].von > liste[letzte].von) letzte = i;
            neu.replace(liste[letzte].von, liste[letzte].bis - liste[letzte].von, liste[letzte].neu);
            liste.erase(liste.begin() + letzte);
        }
        std::string &kopie = kopien[name][a->first];
        if (kopie != neu) kopie = neu;   /* gleicher Inhalt: aeltere Zeiger darauf bleiben gueltig */
        texte[a->first] = &kopie[0];
    }
}

/* Die nr-te aktive Mod mit Skript, in Ladereihenfolge */
static int skript(int nr, const char **id, const char **pfad) {
    if (!g_geladen) lade();
    for (size_t i = 0; i < g_mods.size(); ++i) {
        if (g_mods[i].skript.empty() || nr-- > 0) continue;
        *id = g_mods[i].id.c_str();
        *pfad = g_mods[i].skript.c_str();
        return 1;
    }
    return 0;
}

} /* namespace dsa_mods */

#endif
