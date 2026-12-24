/*
 * dsa_journal.h - Auftragsjournal (DSA_EXTRA_JOURNAL=1, wird nur von dsa_platform_sdl2.cpp eingebunden)
 *
 * Was wohin gehoert, steht nicht hier, sondern in mods/<id>/journal.txt: Auftraege, Hinweise dazu und wann ein Hinweis
 * als erfahren gilt (ein bestimmter Text wurde angezeigt, ein Merker des Spielstands steht auf einem Wert ...).
 * Jede aktive Mod darf so eine Datei haben, auch zu Auftraegen einer anderen Mod. Format: mods/LIESMICH.txt.
 *
 * Dieser Teil liest die Listen, erkennt die Ereignisse und schreibt den Stand nach NAME.JRN neben NAME.GAM (UTF-8, mit
 * Pruefsumme von NAME.GAM). Der Spielstand selbst bleibt unveraendert. Das Fenster steht in dsa_journal_fenster.h.
 * Der Wortlaut kommt erst beim Spielen aus den Texten des Spiels, die Listen enthalten keine Originaltexte.
 * Es erscheint nur, was die Gruppe schon erfahren hat.
 */
#ifndef DSA_JOURNAL_H
#define DSA_JOURNAL_H

#include <algorithm>
#include "dsa_mods.h"

namespace journal {

static dsa_journal_merker_cb g_merker_cb = NULL;
static dsa_journal_lage_cb   g_lage_cb = NULL;
static dsa_journal_hat_cb    g_hat_cb = NULL;

enum Art { TEXT, MERKER, GEGENSTAND, HINWEIS, AUFTRAG };

struct Bedingung {
    Art         art;
    std::string name;       /* Textdatei, Merker, Kennung eines Hinweises oder Auftrags */
    int         nr;         /* Textnummer, Feld eines Merkers, Gegenstand */
    int         wert;       /* Merker: ab diesem Wert */
    std::string quelle;     /* wer es gesagt hat, leer = Name aus dem Gespraechsfenster */
    std::string schluessel; /* die Bedingung in fester Schreibweise */
};

struct Hinweis {
    std::string id, mod, auftrag, text, person, ort;
    std::string zu;         /* Ergaenzung zu diesem Hinweis: steht eingerueckt darunter und gilt mit ihm als erledigt */
    std::vector<Bedingung> wenn, erledigt;
    std::vector<Bedingung> ausser;  /* gilt davon etwas, zaehlen Merker und Verweise in wenn nicht */
    bool skript;            /* von einem Lua-Skript eingetragen, steht darum mit in NAME.JRN */
    Hinweis() : skript(false) {}
};

struct Auftrag {
    std::string id, mod, titel, vorher, von, text, zaehler, zaehler_text;   /* vorher = Titel, solange er nicht begonnen hat */
    int zaehler_felder;
    std::vector<Bedingung> beginnt, erledigt;
    Auftrag() : zaehler_felder(0) {}
};

struct Fund { std::string schluessel, quelle, ort, datum, wortlaut; };

struct Stand {              /* was in diesem Spiel zu einem Hinweis oder Auftrag bekannt ist */
    std::vector<Fund> funde;
    bool        neu, erledigt, zu;
    int         hand;       /* von Hand: -1 = nichts, 0 = offen, 1 = erledigt */
    std::string erledigt_am;
    Stand() : neu(false), erledigt(false), zu(false), hand(-1) {}
    bool fertig() const { return hand < 0 ? erledigt : hand == 1; }
};

struct Notiz { std::string auftrag, datum, text; };

static const char *const SONSTIGES = "";        /* Kennung fuer Eintraege ohne bekannten Auftrag */

static int g_an = -1;
static std::vector<Auftrag> g_auftraege;        /* in Anzeigereihenfolge */
static std::vector<Hinweis> g_hinweise;
static std::map<std::string, std::string> g_mod_namen;   /* id -> Name aus mod.json */
static std::map<std::string, std::string> g_woerter;     /* GROSS -> Schreibweise */

static bool                         g_spiel_laeuft = false;   /* erst nach dem ersten Laden */
static int                          g_gespraech = 0;
static std::map<std::string, Stand> g_stand;                  /* "h:<id>" oder "a:<id>" */
static std::vector<Notiz>           g_notizen;
static std::vector<std::string>     g_fremde_zeilen;          /* Eintraege von Mods, die gerade fehlen */
static unsigned                     g_aenderung = 1;          /* zaehlt hoch, dann zeichnet das Fenster neu */

/* geladene Textdateien: Zeigertabelle -> Dateiname, dazu die Texte, auf die gewartet wird */
static std::map<const void *, std::string>             g_tabellen;
static std::map<std::string, std::map<int, std::string> > g_erwartet;

/* ---- kleine Helfer ---- */

static std::string ohne_rand(const std::string &s) {
    size_t a = 0, e = s.size();
    while (a < e && (unsigned char)s[a] <= ' ') ++a;
    while (e > a && (unsigned char)s[e - 1] <= ' ') --e;
    return s.substr(a, e - a);
}

static std::vector<std::string> teile(const std::string &s, char trenner) {
    std::vector<std::string> aus;
    size_t p = 0;
    for (;;) {
        const size_t e = s.find(trenner, p);
        aus.push_back(s.substr(p, e == std::string::npos ? e : e - p));
        if (e == std::string::npos) return aus;
        p = e + 1;
    }
}

static std::vector<std::string> worte(const std::string &s) {
    std::vector<std::string> aus, roh = teile(s, ' ');
    for (size_t i = 0; i < roh.size(); ++i) if (!roh[i].empty()) aus.push_back(roh[i]);
    return aus;
}

static std::string zahl(int n) {
    char s[20];
    snprintf(s, sizeof(s), "%d", n);
    return s;
}

/* Text des Spiels (CP437, @ = neue Zeile, ^ = festes Leerzeichen, < > = Anfuehrungszeichen, 0xF0.. = Farben) -> UTF-8 */
static std::string aus_spiel(const char *s) {
    static const struct { unsigned char dos; const char *utf8; } zeichen[] = {
        { 0x84, "\xC3\xA4" }, { 0x94, "\xC3\xB6" }, { 0x81, "\xC3\xBC" }, { 0xE1, "\xC3\x9F" },
        { 0x8E, "\xC3\x84" }, { 0x99, "\xC3\x96" }, { 0x9A, "\xC3\x9C" }
    };
    std::string aus;
    for (; *s; ++s) {
        const unsigned char c = (unsigned char)*s;
        if (c == '@') {
            while (!aus.empty() && aus[aus.size() - 1] == ' ') aus.erase(aus.size() - 1);
            if (!aus.empty() && aus[aus.size() - 1] != '\n') aus += '\n';
        } else if (c <= ' ' || c == '^' || c == '~') {
            if (!aus.empty() && aus[aus.size() - 1] != ' ' && aus[aus.size() - 1] != '\n') aus += ' ';
        } else if (c == '<') {
            aus += "\xE2\x80\x9E";
        } else if (c == '>') {
            aus += "\xE2\x80\x9C";
        } else if (c < 0x80) {
            aus += (char)c;
        } else {
            for (size_t i = 0; i < sizeof(zeichen) / sizeof(zeichen[0]); ++i) if (zeichen[i].dos == c) aus += zeichen[i].utf8;
        }
    }
    return ohne_rand(aus);
}

/* Laenge eines Buchstabens (A-Z, a-z, deutsche Sonderzeichen) in Byte, 0 = keiner */
static int buchstabe(const std::string &s, size_t i) {
    const unsigned char c = (unsigned char)s[i];
    if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')) return 1;
    if (c == 0xC3 && i + 1 < s.size() && strchr("\x84\x96\x9C\x9F\xA4\xB6\xBC", s[i + 1])) return 2;
    return 0;
}

static std::string klein(const std::string &s) {
    std::string aus = s;
    for (size_t i = 0; i < aus.size(); ++i) {
        if (aus[i] >= 'A' && aus[i] <= 'Z') aus[i] += 32;
        else if ((unsigned char)aus[i] == 0xC3 && i + 1 < aus.size() && strchr("\x84\x96\x9C", aus[i + 1])) aus[++i] += 32;
    }
    return aus;
}

/* nur fuer das erste Zeichen und fuer Suchschluessel, sz wird zu SS */
static std::string gross(const std::string &s) {
    std::string aus;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] >= 'a' && s[i] <= 'z') aus += (char)(s[i] - 32);
        else if ((unsigned char)s[i] == 0xC3 && i + 1 < s.size()) {
            const char z = s[++i];
            if (z == '\x9F') aus += "SS";
            else { aus += '\xC3'; aus += strchr("\xA4\xB6\xBC", z) ? (char)(z - 32) : z; }
        } else aus += s[i];
    }
    return aus;
}

static std::string anfang_gross(const std::string &wort) {
    const int n = wort.empty() ? 0 : buchstabe(wort, 0);
    return n ? gross(wort.substr(0, n)) + wort.substr(n) : wort;
}

/* Beginnt nach dem Schlusszeichen bei s[i] ein neuer Satz? "..." MEINT ALRIK: nein. <SCHIFF> DIE KUESTE: nein. */
static bool nach_rede(const std::string &s, size_t i) {
    static const char *const VERBEN[] = { "MEINT", "SAGT", "FRAGT", "RUFT", "BRUMMT", "MURMELT", "ANTWORTET", "FLUESTERT" };
    static const char *const ANFANG[] = { "ER", "SIE", "ES", "IHR", "DANN" };
    const char vorher = i >= 4 ? s[i - 4] : ' ';
    while (i < s.size() && (s[i] == ' ' || s[i] == '\n')) ++i;
    const std::string wort = s.substr(i, s.find_first_of(" ,.\n", i) - i);
    for (size_t k = 0; k < sizeof(VERBEN) / sizeof(VERBEN[0]); ++k) if (wort == VERBEN[k]) return false;
    if (vorher == '.' || vorher == '!' || vorher == '?') return true;
    for (size_t k = 0; k < sizeof(ANFANG) / sizeof(ANFANG[0]); ++k) if (wort == ANFANG[k]) return true;
    return false;
}

/*
 * Das Spiel schreibt alles gross. Hier entsteht daraus normale Schreibweise: Satzanfaenge und Woerter aus woerter.txt
 * gross, der Rest klein. name = 1: jedes Wort gross (Namen von Personen und Orten).
 */
static std::string gemischt(const std::string &s, bool name = false) {
    for (size_t i = 0; i < s.size(); ++i) {
        const int n = buchstabe(s, i);
        if (!n) continue;
        /* enthaelt schon Kleinbuchstaben (aus einer Mod): so lassen */
        if (n == 1 ? s[i] >= 'a' : (s[i + 1] != '\x9F' && gross(s.substr(i, 2)) != s.substr(i, 2))) return s;
        i += n - 1;
    }
    std::string aus;
    bool satzanfang = true;
    for (size_t i = 0; i < s.size(); ) {
        if (buchstabe(s, i)) {
            size_t e = i;
            while (e < s.size() && (buchstabe(s, e) || (s[e] == '\'' && e + 1 < s.size() && buchstabe(s, e + 1))))
                e += s[e] == '\'' ? 1 : buchstabe(s, e);
            const std::string wort = s.substr(i, e - i);
            std::map<std::string, std::string>::const_iterator w = g_woerter.find(gross(wort));
            std::string neu = w != g_woerter.end() ? w->second : klein(wort);
            if (satzanfang || (name && w == g_woerter.end() && wort != "DER" && wort != "DIE" && wort != "DES" && wort != "VON" && wort != "IM" && wort != "UND"))
                neu = anfang_gross(neu);
            /* "HJORE A.": abgekuerzter Name, kein Satzende */
            if (e == i + 1 && e < s.size() && s[e] == '.') { aus += s.substr(i, 2); satzanfang = false; i = e + 1; continue; }
            aus += neu;
            satzanfang = false;
            i = e;
            continue;
        }
        const char c = s[i];
        if (c == '!' || c == '?') satzanfang = true;
        else if (c == '.') {
            /* "..." und "15.": kein Satzende */
            const bool punkte = (i + 1 < s.size() && s[i + 1] == '.') || (i > 0 && s[i - 1] == '.');
            if (!punkte && !(i > 0 && s[i - 1] >= '0' && s[i - 1] <= '9')) satzanfang = true;
        } else if (c == '\n') {
            satzanfang = i == 0 || s[i - 1] != ',';
        } else if (s.compare(i, 3, "\xE2\x80\x9E") == 0) {
            satzanfang = true;   /* woertliche Rede beginnt */
            if (!aus.empty() && aus[aus.size() - 1] != ' ' && aus[aus.size() - 1] != '\n') aus += ' ';
        }
        aus += c;
        ++i;
        if (i >= 3 && s.compare(i - 3, 3, "\xE2\x80\x9C") == 0) satzanfang = nach_rede(s, i);
    }
    return aus;
}

/* Im Wortlaut stoeren angehaengte Auswahlfragen des Spiels ("WOLLT IHR") */
static std::string wortlaut(const char *text) {
    std::string s = aus_spiel(text);
    static const char *const ENDEN[] = { "WOLLT IHR?", "WOLLT IHR", "Wollt ihr?", "Wollt ihr" };
    for (size_t i = 0; i < sizeof(ENDEN) / sizeof(ENDEN[0]); ++i) {
        const size_t n = strlen(ENDEN[i]);
        if (s.size() > n && s.compare(s.size() - n, n, ENDEN[i]) == 0) return ohne_rand(s.substr(0, s.size() - n));
    }
    return s;
}

/* ---- Datum und Ort ---- */

static std::string heute(void) {
    static const char *const MONATE[] = { "Praios", "Rondra", "Efferd", "Travia", "Boron", "Hesinde", "Firun", "Tsa", "Phex",
                                          "Peraine", "Ingerimm", "Rahja" };
    int tag = 0, monat = 0, jahr = 0, dungeon = 0;
    const char *ort = "";
    char s[80];
    if (!g_lage_cb) return "";
    g_lage_cb(&tag, &monat, &jahr, &ort, &dungeon);
    if (monat >= 1 && monat <= 12 && tag > 0) snprintf(s, sizeof(s), "%d. %s %d Hal", tag, MONATE[monat - 1], jahr);
    else if (tag < 0) snprintf(s, sizeof(s), "%d. Namenloser Tag %d Hal", tag + 6, jahr);
    else return "";
    return s;
}

static std::string hier(void) {
    int tag, monat, jahr, dungeon = 0;
    const char *ort = "";
    if (!g_lage_cb) return "";
    g_lage_cb(&tag, &monat, &jahr, &ort, &dungeon);
    if (dungeon) return "im Dungeon";
    return ort && ort[0] ? gemischt(aus_spiel(ort), true) : "unterwegs";
}

/* ---- Listen lesen ---- */

static Auftrag *finde_auftrag(const std::string &id) {
    for (size_t i = 0; i < g_auftraege.size(); ++i) if (g_auftraege[i].id == id) return &g_auftraege[i];
    return NULL;
}

static Hinweis *finde_hinweis(const std::string &id) {
    for (size_t i = 0; i < g_hinweise.size(); ++i) if (g_hinweise[i].id == id) return &g_hinweise[i];
    return NULL;
}

/* "name" meint zuerst den Eintrag der eigenen Mod, dann den der Mod "journal", "mod:name" genau diesen. */
static std::string volle_id(const std::string &mod, const std::string &name, bool auftrag) {
    if (name.find(':') != std::string::npos) return name;
    const std::string eigene = mod + ":" + name, grund = "journal:" + name;
    if (auftrag ? finde_auftrag(eigene) != NULL : finde_hinweis(eigene) != NULL) return eigene;
    if (auftrag ? finde_auftrag(grund) != NULL : finde_hinweis(grund) != NULL) return grund;
    return eigene;
}

static const char *const INFORMANTEN[] = { "JURGE", "HJORE", "YASMA", "UMBRIK", "ISLEIF", "RAGNA", "BEORN", "ASGRIMM", "ELIANE", "OLVIR",
                                           "SWAFNILD", "TREBORN", "EINHORN", "ALGRID", "TIOMAR" };

/* leerer Rueckgabewert = gelungen, sonst was daran falsch ist */
static std::string lies_bedingung(const std::string &zeile, Bedingung &b) {
    const size_t strich = zeile.find('|');
    const std::vector<std::string> w = worte(zeile.substr(0, strich));
    if (strich != std::string::npos) b.quelle = ohne_rand(zeile.substr(strich + 1));
    b.nr = 0;
    b.wert = 1;
    if (w.size() < 2) return "zu kurz";
    const std::string art = klein(w[0]);
    char *ende = NULL;
    if (art == "text") {
        if (w.size() != 3) return "erwartet: text DATEI NUMMER";
        b.art = TEXT;
        b.name = dsa_mods::gross(w[1]);
        b.nr = (int)strtol(w[2].c_str(), &ende, 10);
        if (*ende || b.nr < 0) return "die Textnummer ist keine Zahl";
        b.schluessel = "text " + b.name + " " + zahl(b.nr);
    } else if (art == "merker") {
        b.art = MERKER;
        b.name = w[1];
        if (b.name.compare(0, 3, "gs_") == 0) b.name.erase(0, 3);
        const size_t k = b.name.find('[');
        if (k != std::string::npos) {
            b.nr = atoi(b.name.c_str() + k + 1);
            b.name.erase(k);
        }
        if (w.size() > 2) b.wert = atoi(w[2].c_str());
        int egal;
        if (g_merker_cb && !g_merker_cb(b.name.c_str(), b.nr, &egal)) return "diesen Merker gibt es nicht";
        b.schluessel = "merker " + b.name + "[" + zahl(b.nr) + "] " + zahl(b.wert);
    } else if (art == "informant") {
        b.art = MERKER;
        for (size_t i = 0; i < sizeof(INFORMANTEN) / sizeof(INFORMANTEN[0]); ++i)
            if (dsa_mods::gross(w[1]) == INFORMANTEN[i]) { b.name = "informer_flags"; b.nr = (int)i; }
        if (b.name.empty()) return "diesen Informanten gibt es nicht";
        if (w.size() > 2) b.wert = atoi(w[2].c_str());
        b.schluessel = "merker informer_flags[" + zahl(b.nr) + "] " + zahl(b.wert);
    } else if (art == "gegenstand") {
        b.art = GEGENSTAND;
        b.nr = atoi(w[1].c_str());
        if (b.nr <= 0) return "die Nummer des Gegenstands fehlt";
        b.schluessel = "gegenstand " + zahl(b.nr);
    } else if (art == "hinweis" || art == "auftrag") {
        b.art = art == "hinweis" ? HINWEIS : AUFTRAG;
        b.name = w[1];
        b.schluessel = art + " " + b.name;
    } else {
        return "unbekannte Bedingung";
    }
    return "";
}

static std::string mod_name(const std::string &id) {
    std::map<std::string, std::string>::const_iterator n = g_mod_namen.find(id);
    return n == g_mod_namen.end() || n->second.empty() ? id : n->second;
}

/* "name": "..." aus mod.json */
static std::string json_name(const std::string &json) {
    size_t p = json.find("\"name\"");
    if (p == std::string::npos || (p = json.find(':', p)) == std::string::npos || (p = json.find('"', p)) == std::string::npos) return "";
    std::string aus;
    for (++p; p < json.size() && json[p] != '"'; ++p) {
        if (json[p] == '\\' && p + 1 < json.size()) ++p;
        aus += json[p];
    }
    return aus;
}

static void lies_woerter(const std::string &pfad) {
    std::string inhalt;
    if (!dsa_mods::lies_datei(pfad, inhalt)) return;
    if (inhalt.compare(0, 3, "\xEF\xBB\xBF") == 0) inhalt.erase(0, 3);
    const std::vector<std::string> zeilen = teile(inhalt, '\n');
    for (size_t i = 0; i < zeilen.size(); ++i) {
        const std::string z = ohne_rand(zeilen[i]);
        if (z.empty() || z[0] == '#') continue;
        const std::vector<std::string> w = worte(z);
        for (size_t k = 0; k < w.size(); ++k) g_woerter[gross(w[k])] = w[k];
    }
}

static void lies_liste(const std::string &mod, const std::string &pfad) {
    std::string inhalt;
    if (!dsa_mods::lies_datei(pfad, inhalt)) return;
    if (inhalt.compare(0, 3, "\xEF\xBB\xBF") == 0) inhalt.erase(0, 3);
    const std::vector<std::string> zeilen = teile(inhalt, '\n');
    int  offen = 0;         /* 1 = Auftrag, 2 = Hinweis, 3 = Zusatz zum Hinweis einer anderen Mod, 0 = ueberspringen */
    int  auftraege = 0, hinweise = 0;
    std::string ziel;       /* Kennung des offenen Abschnitts */
    for (size_t i = 0; i < zeilen.size(); ++i) {
        const std::string z = ohne_rand(zeilen[i]);
        const char *grund = NULL;
        std::string fehler;
        if (z.empty() || z[0] == '#') continue;
        if (z[0] == '[') {
            const std::vector<std::string> w = worte(z.substr(1, z.find(']') == std::string::npos ? std::string::npos : z.find(']') - 1));
            offen = 0;
            if (w.size() != 2 || (w[0] != "auftrag" && w[0] != "hinweis")) grund = "erwartet: [auftrag name] oder [hinweis name]";
            else if (w[0] == "hinweis" && w[1].find(':') != std::string::npos) {
                ziel = w[1];
                if (finde_hinweis(ziel)) offen = 3;
                else grund = "diesen Hinweis gibt es nicht (oder seine Mod steht in der Reihenfolge spaeter)";
            } else if (!dsa_mods::gueltige_id(w[1])) grund = "der Name darf nur a-z, 0-9, _ und - enthalten";
            else {
                ziel = mod + ":" + w[1];
                if (w[0] == "auftrag" ? finde_auftrag(ziel) != NULL : finde_hinweis(ziel) != NULL) grund = "diesen Namen gibt es schon";
                else if (w[0] == "auftrag") {
                    Auftrag a;
                    a.id = ziel; a.mod = mod; a.titel = w[1];
                    g_auftraege.push_back(a);
                    ++auftraege;
                    offen = 1;
                } else {
                    Hinweis h;
                    h.id = ziel; h.mod = mod; h.text = w[1];
                    g_hinweise.push_back(h);
                    ++hinweise;
                    offen = 2;
                }
            }
            if (grund) dsa_mods::melde("JOURNAL    %s: journal.txt Zeile %d: %s", mod.c_str(), (int)i + 1, grund);
            continue;
        }
        if (!offen) continue;
        const size_t gleich = z.find('=');
        const std::string feld = ohne_rand(z.substr(0, gleich)), wert = gleich == std::string::npos ? "" : ohne_rand(z.substr(gleich + 1));
        Auftrag *a = offen == 1 ? finde_auftrag(ziel) : NULL;
        Hinweis *h = offen >= 2 ? finde_hinweis(ziel) : NULL;
        if (gleich == std::string::npos || wert.empty()) fehler = "erwartet: feld = wert";
        else if (feld == "wenn" || feld == "ausser" || feld == "erledigt" || feld == "beginnt") {
            Bedingung b;
            fehler = lies_bedingung(wert, b);
            if (fehler.empty()) {
                if (feld == "wenn" && h) h->wenn.push_back(b);
                else if (feld == "ausser" && h && offen == 2 && b.art != TEXT) h->ausser.push_back(b);
                else if (feld == "erledigt" && h && offen == 2) h->erledigt.push_back(b);
                else if (feld == "beginnt" && a) a->beginnt.push_back(b);
                else if (feld == "erledigt" && a) a->erledigt.push_back(b);
                else fehler = "dieses Feld gehoert nicht in diesen Abschnitt";
            }
        } else if (a && feld == "titel") a->titel = wert;
        else if (a && feld == "vorher") a->vorher = wert;
        else if (a && feld == "von") a->von = wert;
        else if (a && feld == "text") a->text = wert;
        else if (a && feld == "zaehle") {
            /* zaehle = merker name anzahl | Beschriftung: wie viele Felder sind nicht 0 */
            const size_t strich = wert.find('|');
            const std::vector<std::string> w = worte(wert.substr(0, strich));
            int egal;
            if (w.size() != 3 || strich == std::string::npos || (g_merker_cb && !g_merker_cb(w[1].c_str(), atoi(w[2].c_str()) - 1, &egal)))
                fehler = "erwartet: zaehle = merker name anzahl | Beschriftung";
            else { a->zaehler = w[1]; a->zaehler_felder = atoi(w[2].c_str()); a->zaehler_text = ohne_rand(wert.substr(strich + 1)); }
        } else if (h && offen == 2 && feld == "auftrag") h->auftrag = wert;
        else if (h && offen == 2 && feld == "zu") h->zu = wert;
        else if (h && offen == 2 && feld == "text") h->text = wert;
        else if (h && offen == 2 && feld == "person") h->person = wert;
        else if (h && offen == 2 && feld == "ort") h->ort = wert;
        else fehler = "unbekanntes Feld";
        if (!fehler.empty()) dsa_mods::melde("JOURNAL    %s: journal.txt Zeile %d: %s", mod.c_str(), (int)i + 1, fehler.c_str());
    }
    dsa_mods::melde("JOURNAL    %s: %d Auftraege, %d Hinweise", mod.c_str(), auftraege, hinweise);
}

static void erwarte(const std::vector<Bedingung> &liste) {
    for (size_t i = 0; i < liste.size(); ++i) if (liste[i].art == TEXT) g_erwartet[liste[i].name][liste[i].nr];
}

static void loese_auf(const std::string &mod, std::vector<Bedingung> &liste) {
    for (size_t i = 0; i < liste.size(); ++i) {
        if (liste[i].art != HINWEIS && liste[i].art != AUFTRAG) continue;
        liste[i].name = volle_id(mod, liste[i].name, liste[i].art == AUFTRAG);
        if (liste[i].art == AUFTRAG ? !finde_auftrag(liste[i].name) : !finde_hinweis(liste[i].name))
            dsa_mods::melde("JOURNAL    %s: %s gibt es nicht", mod.c_str(), liste[i].schluessel.c_str());
    }
}

/* leer = Sonstiges, damit ein Hinweis nie verloren geht */
static std::string auftrag_von(const std::string &mod, const std::string &name) {
    if (name.empty()) return SONSTIGES;
    const std::string id = volle_id(mod, name, true);
    if (finde_auftrag(id)) return id;
    dsa_mods::melde("JOURNAL    %s: den Auftrag %s gibt es nicht, der Hinweis steht unter Sonstiges", mod.c_str(), name.c_str());
    return SONSTIGES;
}

static bool an(void) {
    if (g_an >= 0) return g_an == 1;
    if (!dsa_platform_extra_aktiv("DSA_EXTRA_JOURNAL")) { g_an = 0; return false; }
    if (!dsa_mods::g_geladen) dsa_mods::lade();
    g_an = 1;
    const char *ordner = getenv("DSA_MODS_DIR");
    /* erst die Mod "journal" mit den Auftraegen des Spiels, damit andere sich darauf beziehen koennen */
    std::vector<std::string> ids;
    for (size_t i = 0; i < dsa_mods::g_mods.size(); ++i) {
        const std::string &id = dsa_mods::g_mods[i].id;
        ids.insert(id == "journal" ? ids.begin() : ids.end(), id);
    }
    for (size_t i = 0; i < ids.size(); ++i) {
        const std::string pfad = std::string(ordner ? ordner : ".") + "/" + ids[i];
        std::string json;
        if (dsa_mods::lies_datei(pfad + "/mod.json", json)) g_mod_namen[ids[i]] = json_name(json);
        lies_woerter(pfad + "/woerter.txt");
        lies_liste(ids[i], pfad + "/journal.txt");
    }
    for (size_t i = 0; i < g_auftraege.size(); ++i) {
        loese_auf(g_auftraege[i].mod, g_auftraege[i].beginnt);
        loese_auf(g_auftraege[i].mod, g_auftraege[i].erledigt);
        erwarte(g_auftraege[i].beginnt);
        erwarte(g_auftraege[i].erledigt);
    }
    for (size_t i = 0; i < g_hinweise.size(); ++i) {
        Hinweis &h = g_hinweise[i];
        if (!h.zu.empty()) {
            h.zu = volle_id(h.mod, h.zu, false);
            const Hinweis *ziel = finde_hinweis(h.zu);
            if (ziel && ziel != &h && ziel->zu.empty()) {
                h.auftrag = ziel->auftrag.empty() ? "" : volle_id(ziel->mod, ziel->auftrag, true);
                if (h.wenn.empty()) {
                    Bedingung b;
                    lies_bedingung("hinweis " + h.zu, b);
                    h.wenn.push_back(b);
                }
            } else {
                dsa_mods::melde("JOURNAL    %s: zu = %s geht nicht, der Hinweis steht fuer sich", h.id.c_str(), h.zu.c_str());
                h.zu.clear();
            }
        }
        h.auftrag = auftrag_von(h.mod, h.auftrag);
        loese_auf(h.mod, h.wenn);
        loese_auf(h.mod, h.erledigt);
        loese_auf(h.mod, h.ausser);
        erwarte(h.wenn);
        erwarte(h.erledigt);
    }
    return true;
}

/* ---- Ereignisse ---- */

static Stand &stand_h(const std::string &id) { return g_stand["h:" + id]; }
static Stand &stand_a(const std::string &id) { return g_stand["a:" + id]; }
static bool bekannt_h(const std::string &id) { std::map<std::string, Stand>::const_iterator s = g_stand.find("h:" + id); return s != g_stand.end() && !s->second.funde.empty(); }
static bool begonnen(const std::string &id) { std::map<std::string, Stand>::const_iterator s = g_stand.find("a:" + id); return s != g_stand.end() && !s->second.funde.empty(); }

static bool fertig_h(const Hinweis &h) { return stand_h(h.id).fertig() || (!h.zu.empty() && bekannt_h(h.zu) && stand_h(h.zu).fertig()); }

static const std::string &titel_von(const Auftrag &a) { return a.vorher.empty() || begonnen(a.id) ? a.titel : a.vorher; }

static void trage_ein(Stand &s, const char *was, const std::string &id, const Fund &f) {
    s.neu = true;
    s.funde.push_back(f);
    ++g_aenderung;
    dsa_mods::melde("EINTRAG    %s %s: %s%s%s", was, id.c_str(), f.schluessel.c_str(), f.quelle.empty() ? "" : ", von ", f.quelle.c_str());
}

static void hake_ab(Stand &s, const char *was, const std::string &id, bool frueher) {
    if (s.erledigt) return;
    s.erledigt = true;
    s.erledigt_am = frueher ? "" : heute();
    ++g_aenderung;
    dsa_mods::melde("ERLEDIGT   %s %s", was, id.c_str());
}

/* Merker, Gegenstaende und Verweise. Texte erkennt gezeigt(). */
static bool erfuellt(const Bedingung &b) {
    int wert;
    if (b.art == MERKER) return g_merker_cb && g_merker_cb(b.name.c_str(), b.nr, &wert) && wert >= b.wert;
    if (b.art == GEGENSTAND) return g_hat_cb && g_hat_cb(b.nr);
    if (b.art == HINWEIS) return bekannt_h(b.name);
    if (b.art == AUFTRAG) return begonnen(b.name);
    return false;
}

static const Bedingung *eine_erfuellt(const std::vector<Bedingung> &liste) {
    for (size_t i = 0; i < liste.size(); ++i) if (erfuellt(liste[i])) return &liste[i];
    return NULL;
}

/* frueher = 1: gerade geladen und noch kein Journal dazu, also weder Quelle noch Datum bekannt */
static void pruefe_merker(bool frueher) {
    bool weiter = true;
    for (int runde = 0; weiter && runde < 5; ++runde) {
        weiter = false;
        for (size_t i = 0; i < g_auftraege.size(); ++i) {
            const Auftrag &a = g_auftraege[i];
            const Bedingung *b;
            if (!begonnen(a.id) && (b = eine_erfuellt(a.beginnt)) != NULL) {
                Fund f;
                f.schluessel = b->schluessel;
                if (!frueher) { f.datum = heute(); f.ort = hier(); f.quelle = b->quelle; }
                trage_ein(stand_a(a.id), "Auftrag", a.id, f);
                if (frueher) stand_a(a.id).neu = false;
                weiter = true;
            }
            if (eine_erfuellt(a.erledigt)) hake_ab(stand_a(a.id), "Auftrag", a.id, frueher);
        }
        for (size_t i = 0; i < g_hinweise.size(); ++i) {
            const Hinweis &h = g_hinweise[i];
            const Bedingung *b;
            if (!bekannt_h(h.id) && !eine_erfuellt(h.ausser) && (b = eine_erfuellt(h.wenn)) != NULL) {
                Fund f;
                f.schluessel = b->schluessel;
                f.quelle = b->quelle;
                /* ein Hinweis, der nur auf einem anderen aufbaut, wurde nicht an einem Ort erfahren */
                if (!frueher && b->art != HINWEIS && b->art != AUFTRAG) { f.datum = heute(); f.ort = hier(); }
                trage_ein(stand_h(h.id), "Hinweis", h.id, f);
                if (frueher) stand_h(h.id).neu = false;
                weiter = true;
            }
            if (eine_erfuellt(h.erledigt)) hake_ab(stand_h(h.id), "Hinweis", h.id, frueher);
        }
    }
}

/* Steht der erwartete Text im gezeigten? Platzhalter wie %s duerfen fuer beliebigen Text stehen. */
static bool enthaelt(const char *gezeigt, const std::string &erwartet) {
    std::vector<std::string> stuecke(1);
    size_t fest = 0;
    for (size_t i = 0; i < erwartet.size(); ++i) {
        if (erwartet[i] == '%' && i + 1 < erwartet.size()) {
            size_t e = i + 1;
            while (e < erwartet.size() && strchr("0123456789.+-# l", erwartet[e])) ++e;
            stuecke.push_back("");
            i = e;
        } else {
            stuecke[stuecke.size() - 1] += erwartet[i];
            ++fest;
        }
    }
    /* sehr kurze Texte kaemen zu leicht zufaellig vor */
    if (fest < 12) return stuecke.size() == 1 && fest > 0 && erwartet == gezeigt;
    const char *p = gezeigt;
    for (size_t i = 0; i < stuecke.size(); ++i) {
        const char *da = strstr(p, stuecke[i].c_str());
        if (!da) return false;
        p = da + stuecke[i].size();
    }
    return true;
}

static bool in_liste(const std::vector<Bedingung> &liste, const std::set<std::string> &getroffen) {
    for (size_t i = 0; i < liste.size(); ++i) if (liste[i].art == TEXT && getroffen.count(liste[i].schluessel)) return true;
    return false;
}

static void gezeigt(const char *text, const char *sprecher) {
    if (!text || !text[0] || !an() || !g_spiel_laeuft) return;
    std::set<std::string> offen, getroffen;
    for (std::map<const void *, std::string>::const_iterator t = g_tabellen.begin(); t != g_tabellen.end(); ++t) offen.insert(t->second);
    for (std::set<std::string>::const_iterator d = offen.begin(); d != offen.end(); ++d) {
        const std::map<int, std::string> &texte = g_erwartet[*d];
        for (std::map<int, std::string>::const_iterator t = texte.begin(); t != texte.end(); ++t)
            if (!t->second.empty() && enthaelt(text, t->second)) getroffen.insert("text " + *d + " " + zahl(t->first));
    }
    if (getroffen.empty()) return;

    for (size_t i = 0; i < g_auftraege.size(); ++i) {
        const Auftrag &a = g_auftraege[i];
        for (size_t k = 0; k < a.beginnt.size(); ++k) {
            if (a.beginnt[k].art != TEXT || !getroffen.count(a.beginnt[k].schluessel) || begonnen(a.id)) continue;
            Fund f;
            f.schluessel = a.beginnt[k].schluessel;
            f.quelle = a.beginnt[k].quelle;
            f.datum = heute();
            f.ort = hier();
            f.wortlaut = wortlaut(text);
            trage_ein(stand_a(a.id), "Auftrag", a.id, f);
        }
        if (in_liste(a.erledigt, getroffen)) hake_ab(stand_a(a.id), "Auftrag", a.id, false);
    }
    for (size_t i = 0; i < g_hinweise.size(); ++i) {
        const Hinweis &h = g_hinweise[i];
        for (size_t k = 0; k < h.wenn.size(); ++k) {
            if (h.wenn[k].art != TEXT || !getroffen.count(h.wenn[k].schluessel)) continue;
            Stand &s = stand_h(h.id);
            Fund f;
            f.schluessel = h.wenn[k].schluessel;
            f.quelle = !h.wenn[k].quelle.empty() ? h.wenn[k].quelle : sprecher && sprecher[0] ? gemischt(aus_spiel(sprecher), true) : "";
            f.datum = heute();
            f.ort = hier();
            f.wortlaut = wortlaut(text);
            /* dasselbe von einer zweiten Person ist eine neue Quelle, von derselben nicht */
            bool da = false;
            for (size_t q = 0; q < s.funde.size(); ++q) da = da || (s.funde[q].schluessel == f.schluessel && s.funde[q].quelle == f.quelle) || s.funde[q].wortlaut == f.wortlaut;
            if (!da) trage_ein(s, "Hinweis", h.id, f);
        }
        if (in_liste(h.erledigt, getroffen)) hake_ab(stand_h(h.id), "Hinweis", h.id, false);
    }
}

/* eine Textdatei wurde geladen und in Zeiger zerlegt */
static void texte_geladen(const char *dateiname, char **texte, const char *puffer, uint32_t laenge) {
    if (!an()) return;
    const std::string name = dsa_mods::gross(dateiname);
    g_tabellen[texte] = name;
    std::map<std::string, std::map<int, std::string> >::iterator e = g_erwartet.find(name);
    if (e == g_erwartet.end()) return;
    int anzahl = 0;
    for (uint32_t i = 0; i < laenge; ++i) anzahl += puffer[i] == 0;
    for (std::map<int, std::string>::iterator t = e->second.begin(); t != e->second.end(); ++t) {
        if (t->first < anzahl) t->second = texte[t->first];
        else dsa_mods::melde("JOURNAL    %s hat keinen Text Nr. %d", name.c_str(), t->first);
    }
}

/* ---- Lua ---- */

static int eintrag(const std::string &mod, const std::string &name, const std::string &auftrag, const std::string &text, const std::string &quelle, const std::string &ort) {
    if (!an() || !g_spiel_laeuft) return 0;
    std::string id = name.find(':') == std::string::npos ? mod + ":" + name : name;
    if (!finde_hinweis(id)) {
        if (name.find(':') != std::string::npos || text.empty()) {
            dsa_mods::melde("JOURNAL    %s: den Hinweis %s gibt es nicht", mod.c_str(), name.c_str());
            return 0;
        }
        Hinweis h;
        h.id = id; h.mod = mod; h.text = text; h.skript = true;
        h.auftrag = auftrag_von(mod, auftrag);
        g_hinweise.push_back(h);
    }
    if (bekannt_h(id)) return 0;
    Fund f;
    f.schluessel = "skript " + mod;
    f.quelle = quelle;
    f.datum = heute();
    f.ort = ort.empty() ? hier() : ort;
    trage_ein(stand_h(id), "Hinweis", id, f);
    return 1;
}

static int skript_erledigt(const std::string &mod, const std::string &name) {
    if (!an() || !g_spiel_laeuft) return 0;
    const std::string h = volle_id(mod, name, false), a = volle_id(mod, name, true);
    if (finde_hinweis(h)) hake_ab(stand_h(h), "Hinweis", h, false);
    else if (finde_auftrag(a)) hake_ab(stand_a(a), "Auftrag", a, false);
    else { dsa_mods::melde("JOURNAL    %s: %s gibt es nicht", mod.c_str(), name.c_str()); return 0; }
    return 1;
}

/* ---- NAME.JRN: Zeile 1 "DSA-JOURNAL 1 <Pruefsumme von NAME.GAM>", danach je Zeile Felder mit Tabulator ----
 *   D id mod auftrag text                                 Hinweis aus einem Lua-Skript
 *   S h:id|a:id neu erledigt zu hand erledigt_am
 *   F h:id|a:id schluessel quelle ort datum wortlaut      eine Fundstelle
 *   N auftrag datum text                                  eigene Notiz */

static std::string verpackt(const std::string &s) {
    std::string aus;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\\') aus += "\\\\";
        else if (s[i] == '\n') aus += "\\n";
        else if (s[i] == '\t' || s[i] == '\r') aus += ' ';
        else aus += s[i];
    }
    return aus;
}

static std::string ausgepackt(const std::string &s) {
    std::string aus;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\\' && i + 1 < s.size()) aus += s[++i] == 'n' ? '\n' : s[i];
        else aus += s[i];
    }
    return aus;
}

/* Das Spiel nennt seine Dateien mal gross, mal klein. Unter Windows ist das egal. */
static bool lies_spieldatei(const std::string &pfad, std::string &aus) {
    if (dsa_mods::lies_datei(pfad, aus)) return true;
#ifndef _WIN32
    const int fd = dsa_platform_open_ci(pfad.c_str(), O_RDONLY, 0);
    if (fd < 0) return false;
    char buf[4096];
    int n;
    aus.clear();
    while ((n = (int)read(fd, buf, sizeof(buf))) > 0) aus.append(buf, n);
    close(fd);
    return true;
#else
    return false;
#endif
}

static uint32_t pruefsumme(const std::string &pfad) {
    std::string daten;
    uint32_t summe = 2166136261u;   /* FNV-1a, wie bei NAME.MOD */
    if (!lies_spieldatei(pfad, daten)) return 0;
    for (size_t i = 0; i < daten.size(); ++i) summe = (summe ^ (unsigned char)daten[i]) * 16777619u;
    return summe;
}

static std::string stamm(const std::string &gam) { return gam.size() > 4 ? gam.substr(0, gam.size() - 4) : gam; }

static void gespeichert(const char *gam) {
    if (!an()) return;
    std::string aus;
    char kopf[60];
    snprintf(kopf, sizeof(kopf), "DSA-JOURNAL 1 %08x\n", (unsigned)pruefsumme(gam));
    aus = kopf;
    for (size_t i = 0; i < g_hinweise.size(); ++i) {
        const Hinweis &h = g_hinweise[i];
        if (h.skript && bekannt_h(h.id)) aus += "D\t" + h.id + "\t" + h.mod + "\t" + h.auftrag + "\t" + verpackt(h.text) + "\n";
    }
    for (std::map<std::string, Stand>::const_iterator s = g_stand.begin(); s != g_stand.end(); ++s) {
        const Stand &x = s->second;
        if (x.funde.empty() && !x.erledigt && x.hand < 0 && !x.zu) continue;
        aus += "S\t" + s->first + "\t" + zahl(x.neu) + "\t" + zahl(x.erledigt) + "\t" + zahl(x.zu) + "\t" + zahl(x.hand) + "\t" + x.erledigt_am + "\n";
        for (size_t i = 0; i < x.funde.size(); ++i)
            aus += "F\t" + s->first + "\t" + verpackt(x.funde[i].schluessel) + "\t" + verpackt(x.funde[i].quelle) + "\t" + verpackt(x.funde[i].ort) + "\t" +
                   x.funde[i].datum + "\t" + verpackt(x.funde[i].wortlaut) + "\n";
    }
    for (size_t i = 0; i < g_notizen.size(); ++i) aus += "N\t" + g_notizen[i].auftrag + "\t" + g_notizen[i].datum + "\t" + verpackt(g_notizen[i].text) + "\n";
    for (size_t i = 0; i < g_fremde_zeilen.size(); ++i) aus += g_fremde_zeilen[i] + "\n";

    /* erst daneben schreiben, damit bei einem Abbruch die alte Datei bleibt */
    const std::string ziel = stamm(gam) + ".JRN", neu = stamm(gam) + ".JR_";
    FILE *fp = fopen(neu.c_str(), "wb");
    bool gut = fp && fwrite(aus.data(), 1, aus.size(), fp) == aus.size();
    if (fp) gut = (fclose(fp) == 0) && gut;
    if (gut) {
        remove(ziel.c_str());
        gut = rename(neu.c_str(), ziel.c_str()) == 0;
    }
    if (!gut) dsa_mods::melde("JOURNAL    %s laesst sich nicht schreiben", ziel.c_str());
}

static bool kennt(const std::string &schluessel) {
    const std::string id = schluessel.size() > 2 ? schluessel.substr(2) : "";
    return schluessel.compare(0, 2, "a:") == 0 ? id == SONSTIGES || finde_auftrag(id) != NULL : finde_hinweis(id) != NULL;
}

static bool lies_stand(const char *gam) {
    std::string inhalt;
    unsigned summe = 0;
    const std::string pfad = stamm(gam) + ".JRN";
    if (!lies_spieldatei(pfad, inhalt)) return false;
    if (sscanf(inhalt.c_str(), "DSA-JOURNAL 1 %8x", &summe) != 1 || !summe || summe != pruefsumme(gam)) {
        /* Der Spielstand wurde ohne Journal ueberschrieben. Die alten Eintraege (auch Notizen) aufheben, aber nicht benutzen. */
        const std::string alt = stamm(gam) + ".JRA";
        remove(alt.c_str());
        rename(pfad.c_str(), alt.c_str());
        dsa_mods::melde("JOURNAL    %s passt nicht zum Spielstand, liegt jetzt als %s daneben", pfad.c_str(), alt.c_str());
        return false;
    }
    const std::vector<std::string> zeilen = teile(inhalt, '\n');
    for (size_t i = 1; i < zeilen.size(); ++i) {
        std::vector<std::string> f = teile(zeilen[i], '\t');
        if (f[0] == "D" && f.size() == 5) {
            Hinweis h;
            h.id = f[1]; h.mod = f[2]; h.auftrag = finde_auftrag(f[3]) ? f[3] : SONSTIGES; h.text = ausgepackt(f[4]); h.skript = true;
            if (!finde_hinweis(h.id)) g_hinweise.push_back(h);
        } else if (f[0] == "S" && f.size() == 7 && kennt(f[1])) {
            Stand &s = g_stand[f[1]];
            s.neu = f[2] == "1"; s.erledigt = f[3] == "1"; s.zu = f[4] == "1"; s.hand = atoi(f[5].c_str()); s.erledigt_am = f[6];
        } else if (f[0] == "F" && f.size() == 7 && kennt(f[1])) {
            Fund x;
            x.schluessel = ausgepackt(f[2]); x.quelle = ausgepackt(f[3]); x.ort = ausgepackt(f[4]); x.datum = f[5]; x.wortlaut = ausgepackt(f[6]);
            g_stand[f[1]].funde.push_back(x);
        } else if (f[0] == "N" && f.size() == 4 && (f[1] == SONSTIGES || finde_auftrag(f[1]))) {
            Notiz n;
            n.auftrag = f[1]; n.datum = f[2]; n.text = ausgepackt(f[3]);
            g_notizen.push_back(n);
        } else if (!zeilen[i].empty()) {
            g_fremde_zeilen.push_back(zeilen[i]);
        }
    }
    return true;
}

static void geladen(const char *gam) {
    if (!an()) return;
    g_stand.clear();
    g_notizen.clear();
    g_fremde_zeilen.clear();
    for (size_t i = g_hinweise.size(); i-- > 0; ) if (g_hinweise[i].skript) g_hinweise.erase(g_hinweise.begin() + i);
    /* Ohne NAME.JRN bleibt, was der Spielstand selbst weiss: Hinweise ohne Quelle und Datum */
    if (!lies_stand(gam)) pruefe_merker(true);
    g_gespraech = 0;
    g_spiel_laeuft = true;
    ++g_aenderung;
}

} /* namespace journal */

#include "dsa_journal_fenster.h"

void dsa_platform_register_journal_cb(dsa_journal_merker_cb merker, dsa_journal_lage_cb lage, dsa_journal_hat_cb hat) {
    journal::g_merker_cb = merker;
    journal::g_lage_cb = lage;
    journal::g_hat_cb = hat;
}
void dsa_platform_journal_text(const char *text, const char *sprecher) { journal::gezeigt(text, sprecher); }
void dsa_platform_journal_gespraech(int laeuft) { journal::g_gespraech = laeuft; }
void dsa_platform_journal_geladen(const char *gam_datei) { journal::geladen(gam_datei); }
void dsa_platform_journal_gespeichert(const char *gam_datei) { journal::gespeichert(gam_datei); }
int dsa_platform_journal_eintrag(const char *mod, const char *id, const char *auftrag, const char *text, const char *quelle, const char *ort) {
    return journal::eintrag(mod, id, auftrag ? auftrag : "", text ? text : "", quelle ? quelle : "", ort ? ort : "");
}
int dsa_platform_journal_erledigt(const char *mod, const char *id) { return journal::skript_erledigt(mod, id); }

#endif
