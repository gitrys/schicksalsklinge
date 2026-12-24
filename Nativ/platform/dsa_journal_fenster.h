/*
 * dsa_journal_fenster.h - das Fenster des Journals (nur Windows, wird von dsa_journal.h eingebunden)
 *
 * Oben Reiter, Suche und Schalter, unten das Feld fuer eigene Notizen, dazwischen eine Liste mit Rollbalken. Kopf, Fuss
 * und Rollbalken sind immer da, und fette Schrift hat ihren Platz vorab, damit sich beim Bedienen nichts verschiebt.
 * Das Spiel behaelt den Tastaturfokus, ausser man klickt in ein Textfeld. F8 blendet das Fenster aus und wieder ein,
 * Lage und Groesse merkt sich journal.ini neben der EXE.
 */
#ifdef _WIN32
#include <windowsx.h>

namespace journal {

typedef std::wstring W;

static W weit(const std::string &s) {
    const int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), NULL, 0);
    W aus(n, L'\0');
    if (n) MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &aus[0], n);
    return aus;
}

static std::string schmal(const W &s) {
    const int n = WideCharToMultiByte(CP_UTF8, 0, s.data(), (int)s.size(), NULL, 0, NULL, NULL);
    std::string aus(n, '\0');
    if (n) WideCharToMultiByte(CP_UTF8, 0, s.data(), (int)s.size(), &aus[0], n, NULL, NULL);
    return aus;
}

static const COLORREF GRUND = RGB(0x0f, 0x1f, 0x16), BLATT = RGB(0x18, 0x33, 0x24), HELLER = RGB(0x20, 0x41, 0x2e), LINIE = RGB(0x35, 0x5a, 0x43),
                      TINTE = RGB(0xf0, 0xf3, 0xe6), MATT = RGB(0xb4, 0xc7, 0xb4), GOLD = RGB(0xe8, 0xbd, 0x4e), NEU = RGB(0xff, 0x9a, 0x6b);

enum Schrift { TITEL, FETT, NORMAL, KLEIN, SCHRIFTEN };
enum Zeichen { DREIECK_ZU, DREIECK_AUF, KASTEN, KASTEN_AN, PUNKT, STRICH, BALKEN };
enum Tat { KEINE, REITER, ERLEDIGTES, ALLE_AUF, ALLE_ZU, GELESEN, GRUPPE, HINWEIS_AUF, HAKEN, AUFTRAG_HAKEN, NOTIZ_WEG };

struct Stueck { RECT r; W text; Schrift schrift; COLORREF farbe; };
struct Bild   { RECT r; Zeichen art; COLORREF farbe; };
struct Feld   { RECT r; Tat tat; std::string id; };

struct Flaeche {            /* alles, was in einem Fenster zu sehen und anzuklicken ist */
    std::vector<Stueck> texte;
    std::vector<Bild>   bilder;
    std::vector<Feld>   felder;
    int hoehe;
};

static HWND    g_fenster = NULL, g_liste = NULL, g_suche = NULL, g_notiz = NULL, g_spiel = NULL;
static HFONT   g_schrift[SCHRIFTEN];
static HBRUSH  g_feldgrund = NULL;
static WNDPROC g_edit_alt = NULL;
static int     g_dpi = 96, g_reiter = 0, g_rollen = 0;
static bool    g_erledigtes = true;
static unsigned g_gezeichnet = 0;
static DWORD   g_zuletzt = 0;
static Flaeche g_kopf, g_inhalt;
static std::string g_gewaehlt;                  /* Auftrag, zu dem Notizen gehoeren */
static std::set<std::string> g_auf;             /* aufgeklappte Hinweise, Personen und Orte */
static int     g_maus_feld = -1;                /* hervorgehobenes Feld der Liste */
static int     g_griff = -1;                    /* gezogener Rollbalken: Abstand der Maus vom oberen Rand des Griffs */

static int px(int n) { return MulDiv(n, g_dpi, 96); }

/* ---- Text messen und malen ---- */

static int texthoehe(HDC dc, const W &t, Schrift s, int breite) {
    RECT r = { 0, 0, breite > 1 ? breite : 1, 0 };
    SelectObject(dc, g_schrift[s]);
    DrawTextW(dc, t.c_str(), (int)t.size(), &r, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX);
    return r.bottom;
}

static int textbreite(HDC dc, const W &t, Schrift s) {
    SIZE g = { 0, 0 };
    SelectObject(dc, g_schrift[s]);
    GetTextExtentPoint32W(dc, t.c_str(), (int)t.size(), &g);
    return g.cx;
}

static RECT rechteck(int x, int y, int b, int h) { RECT r = { x, y, x + b, y + h }; return r; }

static int schreibe(Flaeche &f, HDC dc, int x, int y, int breite, const W &t, Schrift s, COLORREF farbe) {
    const int h = texthoehe(dc, t, s, breite);
    Stueck st = { rechteck(x, y, breite, h), t, s, farbe };
    f.texte.push_back(st);
    return h;
}

static void bild(Flaeche &f, int x, int y, int b, int h, Zeichen art, COLORREF farbe) {
    Bild z = { rechteck(x, y, b, h), art, farbe };
    f.bilder.push_back(z);
}

static void feld(Flaeche &f, int x, int y, int b, int h, Tat tat, const std::string &id) {
    Feld k;
    k.r = rechteck(x, y, b, h);
    k.tat = tat;
    k.id = id;
    f.felder.push_back(k);
}

static void male(HDC ziel, const RECT &flaeche, const Flaeche &f, int rollen, COLORREF grund, int hell) {
    const int b = flaeche.right, h = flaeche.bottom;
    HDC dc = CreateCompatibleDC(ziel);
    HBITMAP bm = CreateCompatibleBitmap(ziel, b > 0 ? b : 1, h > 0 ? h : 1);
    HGDIOBJ alt = SelectObject(dc, bm), alte_schrift = GetCurrentObject(dc, OBJ_FONT);
    HBRUSH hg = CreateSolidBrush(grund);
    FillRect(dc, &flaeche, hg);
    DeleteObject(hg);
    SetBkMode(dc, TRANSPARENT);
    if (hell >= 0 && hell < (int)f.felder.size()) {
        RECT r = f.felder[hell].r;
        OffsetRect(&r, 0, -rollen);
        HBRUSH p = CreateSolidBrush(HELLER);
        FillRect(dc, &r, p);
        DeleteObject(p);
    }
    for (size_t i = 0; i < f.bilder.size(); ++i) {
        RECT r = f.bilder[i].r;
        OffsetRect(&r, 0, -rollen);
        if (r.bottom < 0 || r.top > h) continue;
        const COLORREF farbe = f.bilder[i].farbe;
        HBRUSH p = CreateSolidBrush(farbe);
        HPEN stift = CreatePen(PS_SOLID, px(1) < 1 ? 1 : px(1), farbe);
        HGDIOBJ ap = SelectObject(dc, p), as = SelectObject(dc, stift);
        const int mx = (r.left + r.right) / 2, my = (r.top + r.bottom) / 2;
        switch (f.bilder[i].art) {
        case DREIECK_ZU:  { POINT q[3] = { { r.left + px(2), r.top }, { r.right - px(1), my }, { r.left + px(2), r.bottom } }; Polygon(dc, q, 3); break; }
        case DREIECK_AUF: { POINT q[3] = { { r.left, r.top + px(2) }, { r.right, r.top + px(2) }, { mx, r.bottom - px(1) } }; Polygon(dc, q, 3); break; }
        case PUNKT:       Ellipse(dc, r.left, r.top, r.right, r.bottom); break;
        case STRICH:
        case BALKEN:      FillRect(dc, &r, p); break;
        case KASTEN:
        case KASTEN_AN:
            SelectObject(dc, GetStockObject(NULL_BRUSH));
            Rectangle(dc, r.left, r.top, r.right, r.bottom);
            if (f.bilder[i].art == KASTEN_AN) {
                HPEN dick = CreatePen(PS_SOLID, px(2), GOLD);
                SelectObject(dc, dick);
                MoveToEx(dc, r.left + px(3), my, NULL);
                LineTo(dc, mx - px(1), r.bottom - px(4));
                LineTo(dc, r.right - px(3), r.top + px(3));
                SelectObject(dc, stift);
                DeleteObject(dick);
            }
            break;
        }
        SelectObject(dc, ap);
        SelectObject(dc, as);
        DeleteObject(p);
        DeleteObject(stift);
    }
    for (size_t i = 0; i < f.texte.size(); ++i) {
        RECT r = f.texte[i].r;
        OffsetRect(&r, 0, -rollen);
        if (r.bottom < 0 || r.top > h) continue;
        SelectObject(dc, g_schrift[f.texte[i].schrift]);
        SetTextColor(dc, f.texte[i].farbe);
        DrawTextW(dc, f.texte[i].text.c_str(), (int)f.texte[i].text.size(), &r, DT_WORDBREAK | DT_NOPREFIX);
    }
    BitBlt(ziel, 0, 0, b, h, dc, 0, 0, SRCCOPY);
    SelectObject(dc, alte_schrift);
    SelectObject(dc, alt);
    DeleteObject(bm);
    DeleteDC(dc);
}

/* ---- Inhalt ---- */

static W suchtext(void) {
    wchar_t t[80] = L"";
    GetWindowTextW(g_suche, t, 80);
    CharLowerW(t);
    return t;
}

static bool passt(const W &suche, const std::string &text) {
    if (suche.empty()) return true;
    W t = weit(text);
    if (!t.empty()) CharLowerBuffW(&t[0], (DWORD)t.size());
    return t.find(suche) != W::npos;
}

static bool hinweis_passt(const W &suche, const Hinweis &h) {
    if (passt(suche, h.text) || passt(suche, h.person) || passt(suche, h.ort)) return true;
    for (size_t i = 0; i < g_hinweise.size(); ++i)
        if (g_hinweise[i].zu == h.id && bekannt_h(g_hinweise[i].id) && passt(suche, g_hinweise[i].text)) return true;
    const Stand &s = stand_h(h.id);
    for (size_t i = 0; i < s.funde.size(); ++i)
        if (passt(suche, s.funde[i].quelle) || passt(suche, s.funde[i].ort) || passt(suche, gemischt(s.funde[i].wortlaut))) return true;
    return false;
}

/* "Hetmann Tronde, Thorwal, 17. Praios 15 Hal" */
static std::string herkunft(const Fund &f) {
    std::string s = f.quelle;
    if (!f.ort.empty() && f.quelle.find(f.ort) == std::string::npos) s += (s.empty() ? "" : ", ") + f.ort;
    if (!f.datum.empty()) s += (s.empty() ? "" : ", ") + f.datum;
    return s;
}

static std::string herkunft(const Hinweis &h, const Stand &s) {
    std::string aus;
    for (size_t i = 0; i < s.funde.size(); ++i) {
        const std::string q = herkunft(s.funde[i]);
        if (!q.empty() && aus.find(q) == std::string::npos) aus += (aus.empty() ? "" : "; ") + q;
    }
    if (aus.empty() && s.funde.size() && s.funde[0].schluessel.compare(0, 7, "hinweis") != 0) aus = "Schon vor dem Journal bekannt";
    if (h.mod != "journal") aus += (aus.empty() ? "" : "; ") + ("Mod " + mod_name(h.mod));
    return aus;
}

/* Ein Hinweis: Kaestchen, Text, darunter klein die Herkunft, aufgeklappt der Wortlaut. Liefert die neue Hoehe. */
static int zeile_hinweis(Flaeche &f, HDC dc, int x, int y, int breite, const Hinweis &h, const std::string &sicht, bool ergaenzung = false) {
    Stand &s = stand_h(h.id);
    const bool fertig = fertig_h(h);
    const std::string schluessel = sicht + h.id;
    bool wortlaut_da = false;
    for (size_t i = 0; i < s.funde.size(); ++i) wortlaut_da = wortlaut_da || !s.funde[i].wortlaut.empty();
    const bool auf = g_auf.count(schluessel) != 0;
    const int text_x = x + px(ergaenzung ? 58 : 44), text_b = breite - (text_x - x) - px(8), oben = y;

    y += px(6);
    if (s.neu) bild(f, x + px(4), y + px(6), px(7), px(7), PUNKT, NEU);
    if (ergaenzung) bild(f, x + px(46), y + px(2), px(2), px(15), BALKEN, LINIE);
    else bild(f, x + px(18), y + px(2), px(15), px(15), fertig ? KASTEN_AN : KASTEN, fertig ? MATT : GOLD);
    y += schreibe(f, dc, text_x, y, text_b, weit(h.text), NORMAL, fertig ? MATT : TINTE);
    std::string unter = herkunft(h, s);
    if (fertig && s.erledigt && !ergaenzung) unter += (unter.empty() ? "" : "; ") + ("erledigt" + (s.erledigt_am.empty() ? "" : " am " + s.erledigt_am));
    if (!unter.empty()) y += px(1) + schreibe(f, dc, text_x, y + px(1), text_b, weit(unter), KLEIN, MATT);
    y += px(6);
    /* erst das Kaestchen, dann die Zeile: gefunden wird das erste Feld unter der Maus */
    if (!ergaenzung) feld(f, x + px(12), oben, px(28), y - oben, HAKEN, h.id);
    feld(f, x, oben, breite, y - oben, HINWEIS_AUF, schluessel);
    if (auf) {
        for (size_t i = 0; i < s.funde.size(); ++i) {
            const Fund &q = s.funde[i];
            if (q.wortlaut.empty()) continue;
            const int start = y;
            const std::string wer = herkunft(q);
            y += px(4);
            if (!wer.empty()) y += schreibe(f, dc, text_x + px(12), y, text_b - px(12), weit(wer), FETT, GOLD);
            y += schreibe(f, dc, text_x + px(12), y, text_b - px(12), weit(gemischt(q.wortlaut)), NORMAL, TINTE) + px(4);
            bild(f, text_x, start + px(4), px(2), y - start - px(6), BALKEN, LINIE);
        }
        if (!wortlaut_da) y += schreibe(f, dc, text_x + px(12), y, text_b - px(12), L"Der Wortlaut ist nicht aufgezeichnet.", KLEIN, MATT) + px(4);
        y += px(4);
    }
    return y;
}

/* gehoert unter einen anderen Hinweis, der hier auch zu sehen ist */
static bool ist_ergaenzung(const Hinweis &h) { return !h.zu.empty() && bekannt_h(h.zu); }

/* ein Hinweis und darunter, was andere dazu beisteuern */
static int mit_ergaenzungen(Flaeche &f, HDC dc, int x, int y, int breite, const Hinweis &h, const std::string &sicht) {
    y = zeile_hinweis(f, dc, x, y, breite, h, sicht);
    for (size_t i = 0; i < g_hinweise.size(); ++i)
        if (g_hinweise[i].zu == h.id && bekannt_h(g_hinweise[i].id)) y = zeile_hinweis(f, dc, x, y, breite, g_hinweise[i], sicht, true);
    return y;
}

struct Gruppe { std::string id, titel, zusatz; std::vector<const Hinweis *> hinweise, gesagt; };

static int kopfzeile(Flaeche &f, HDC dc, int x, int y, int breite, const std::string &titel, const W &rechts, bool auf, bool gewaehlt, bool neu, bool fertig, const std::string &id) {
    const int rechts_b = textbreite(dc, L"99 offen, 99 erledigt", KLEIN) + px(12);
    const int h = texthoehe(dc, weit(titel), TITEL, breite - px(34) - rechts_b);
    if (gewaehlt) bild(f, x, y + px(4), px(3), h + px(10), BALKEN, GOLD);
    bild(f, x + px(14), y + px(8) + (texthoehe(dc, L"X", TITEL, 1000) - px(11)) / 2, px(11), px(11), auf ? DREIECK_AUF : DREIECK_ZU, GOLD);
    schreibe(f, dc, x + px(34), y + px(8), breite - px(34) - rechts_b, weit(titel), TITEL, fertig ? MATT : GOLD);
    const int rb = textbreite(dc, rechts, KLEIN);
    schreibe(f, dc, x + breite - px(8) - rb, y + px(8) + (texthoehe(dc, L"X", TITEL, 1000) - texthoehe(dc, L"X", KLEIN, 1000)) / 2 + px(1), rb + px(2), rechts, KLEIN, neu ? NEU : MATT);
    feld(f, x, y, breite, h + px(16), GRUPPE, id);
    return y + h + px(16);
}

static W anzahl_text(int offen, int fertig) {
    if (!offen && !fertig) return L"";
    if (!offen) return L"alles erledigt";
    return weit(zahl(offen) + " offen" + (fertig ? ", " + zahl(fertig) + " erledigt" : ""));
}

static int liste_auftraege(Flaeche &f, HDC dc, int x, int y, int breite, const W &suche) {
    int gezeigt = 0;
    std::vector<Auftrag> alle = g_auftraege;
    Auftrag rest;
    rest.id = SONSTIGES;
    rest.mod = "journal";
    rest.titel = "Sonstiges und eigene Notizen";
    alle.push_back(rest);
    /* feste Reihenfolge der Listen, auch fuer Erledigtes: beim Abhaken soll nichts verrutschen */
    for (size_t i = 0; i < alle.size(); ++i) {
        const Auftrag &a = alle[i];
        std::vector<const Hinweis *> dazu;
        std::vector<size_t> notizen;
        Stand &s = stand_a(a.id);
        const bool fertige = s.fertig();
        int offen = 0, fertig = 0, neu = s.neu;
        const bool titel_passt = passt(suche, titel_von(a)) || passt(suche, a.von) || passt(suche, a.text);
        for (size_t k = 0; k < g_hinweise.size(); ++k) {
            const Hinweis &h = g_hinweise[k];
            if (h.auftrag != a.id || !bekannt_h(h.id)) continue;
            neu += stand_h(h.id).neu;
            if (ist_ergaenzung(h)) continue;
            (fertig_h(h) ? fertig : offen)++;
            if ((!g_erledigtes && fertig_h(h)) || (!titel_passt && !hinweis_passt(suche, h))) continue;
            dazu.push_back(&h);
        }
        for (size_t k = 0; k < g_notizen.size(); ++k)
            if (g_notizen[k].auftrag == a.id && (titel_passt || passt(suche, g_notizen[k].text))) notizen.push_back(k);
        const bool bekannt = begonnen(a.id) || offen + fertig > 0 || (a.id == SONSTIGES && !notizen.empty());
        if (!bekannt || (fertige && !g_erledigtes) || (!suche.empty() && !titel_passt && dazu.empty() && notizen.empty())) continue;

        ++gezeigt;
        const bool auf = !suche.empty() || !s.zu;
        W rechts = fertige ? W(L"erledigt") : anzahl_text(offen, fertig);
        if (neu && !fertige) rechts = offen ? L"neu, " + rechts : W(L"neu");
        y = kopfzeile(f, dc, x, y, breite, titel_von(a), rechts, auf, g_gewaehlt == a.id, neu && !fertige, fertige, a.id);
        if (auf) {
            const int tx = x + px(34), tb = breite - px(42);
            if (begonnen(a.id)) {
                if (!a.von.empty()) {
                    const Fund &q = s.funde[0];
                    y += schreibe(f, dc, tx, y, tb, weit("Von " + a.von + (q.datum.empty() ? "" : ", " + q.datum)), KLEIN, MATT) + px(2);
                }
                if (!a.text.empty()) y += schreibe(f, dc, tx, y, tb, weit(a.text), NORMAL, TINTE) + px(4);
            }
            if (a.mod != "journal") y += schreibe(f, dc, tx, y, tb, weit("Mod " + mod_name(a.mod)), KLEIN, MATT) + px(2);
            if (a.zaehler_felder && g_merker_cb) {
                int n = 0, w;
                for (int k = 0; k < a.zaehler_felder; ++k) n += g_merker_cb(a.zaehler.c_str(), k, &w) && w != 0;
                if (n) y += schreibe(f, dc, tx, y, tb, weit(a.zaehler_text + ": " + zahl(n)), FETT, GOLD) + px(4);
            }
            for (size_t k = 0; k < dazu.size(); ++k) y = mit_ergaenzungen(f, dc, x, y, breite, *dazu[k], "a:");
            for (size_t k = 0; k < notizen.size(); ++k) {
                const Notiz &n = g_notizen[notizen[k]];
                const int weg_b = textbreite(dc, L"löschen", KLEIN) + px(12), oben = y;
                y += px(6);
                const int hoehe = schreibe(f, dc, x + px(44), y, breite - px(52) - weg_b, weit(n.text), NORMAL, TINTE);
                schreibe(f, dc, x + breite - px(8) - weg_b + px(6), y + px(2), weg_b, L"löschen", KLEIN, MATT);
                y += hoehe;
                y += schreibe(f, dc, x + px(44), y, breite - px(52), weit("Eigene Notiz" + (n.datum.empty() ? "" : ", " + n.datum)), KLEIN, MATT) + px(6);
                bild(f, x + px(24), oben + px(8), px(3), y - oben - px(14), BALKEN, GOLD);
                feld(f, x + breite - px(8) - weg_b, oben, weg_b, y - oben, NOTIZ_WEG, zahl((int)notizen[k]));
            }
            if (a.id != SONSTIGES) {
                const W t = fertige ? L"Auftrag wieder öffnen" : L"Auftrag als erledigt abhaken";
                const int tb2 = textbreite(dc, t, KLEIN);
                schreibe(f, dc, tx, y + px(4), tb2 + px(2), t, KLEIN, MATT);
                feld(f, tx - px(4), y, tb2 + px(10), texthoehe(dc, L"X", KLEIN, 100) + px(8), AUFTRAG_HAKEN, a.id);
                y += texthoehe(dc, L"X", KLEIN, 100) + px(8);
            }
            y += px(8);
        }
        bild(f, x, y, breite, 1, STRICH, LINIE);
        y += 1;
    }
    return gezeigt ? y : -1;
}

/* Reiter Personen (ueber person und wer es gesagt hat) und Orte (ueber ort und wo es gesagt wurde) */
static int liste_gruppen(Flaeche &f, HDC dc, int x, int y, int breite, const W &suche, bool personen) {
    std::map<W, Gruppe> gruppen;
    for (size_t i = 0; i < g_hinweise.size(); ++i) {
        const Hinweis &h = g_hinweise[i];
        if (!bekannt_h(h.id)) continue;
        const Stand &s = stand_h(h.id);
        if (!hinweis_passt(suche, h) || (!g_erledigtes && fertig_h(h)) || ist_ergaenzung(h)) continue;
        const std::string ziel = personen ? h.person : h.ort;
        if (!ziel.empty()) {
            Gruppe &g = gruppen[weit(ziel)];
            g.titel = ziel;
            if (personen && g.zusatz.empty()) g.zusatz = h.ort;
            g.hinweise.push_back(&h);
        }
        for (size_t k = 0; k < s.funde.size(); ++k) {
            const std::string wer = personen ? s.funde[k].quelle : s.funde[k].ort;
            if (wer.empty() || wer == "unterwegs" || wer == "im Dungeon") continue;
            Gruppe &g = gruppen[weit(wer)];
            g.titel = wer;
            if (personen && g.zusatz.empty() && !s.funde[k].ort.empty()) g.zusatz = s.funde[k].ort;
            if (std::find(g.gesagt.begin(), g.gesagt.end(), &h) == g.gesagt.end()) g.gesagt.push_back(&h);
        }
    }
    for (std::map<W, Gruppe>::const_iterator i = gruppen.begin(); i != gruppen.end(); ++i) {
        const Gruppe &g = i->second;
        const std::string id = (personen ? "p:" : "o:") + g.titel;
        const bool auf = !suche.empty() || g_auf.count(id);
        int offen = 0, fertig = 0, neu = 0;
        for (size_t k = 0; k < g.hinweise.size(); ++k) {
            (fertig_h(*g.hinweise[k]) ? fertig : offen)++;
            neu += stand_h(g.hinweise[k]->id).neu;
        }
        y = kopfzeile(f, dc, x, y, breite, g.titel + (g.zusatz.empty() ? "" : ", " + g.zusatz), anzahl_text(offen, fertig), auf, false, neu != 0, !offen, id);
        if (auf) {
            const int tx = x + px(34), tb = breite - px(42);
            for (size_t k = 0; k < g.hinweise.size(); ++k) y = mit_ergaenzungen(f, dc, x, y, breite, *g.hinweise[k], id);
            if (!g.gesagt.empty()) {
                y += px(4);
                y += schreibe(f, dc, tx, y, tb, personen ? L"Hat uns gesagt" : L"Hier erfahren", FETT, GOLD);
                for (size_t k = 0; k < g.gesagt.size(); ++k) y = zeile_hinweis(f, dc, x, y, breite, *g.gesagt[k], id + "!");
            }
            y += px(8);
        }
        bild(f, x, y, breite, 1, STRICH, LINIE);
        y += 1;
    }
    return gruppen.empty() ? -1 : y;
}

/* Der Rollbalken ist selbst gezeichnet, damit er zu den Farben passt. Seine Spalte ist immer frei gehalten. */
static int balkenbreite(void) { return px(14); }

static RECT griff(const RECT &c) {
    int h = g_inhalt.hoehe > c.bottom ? MulDiv(c.bottom, c.bottom, g_inhalt.hoehe) : 0;
    if (h && h < px(30)) h = px(30);
    const int weg = g_inhalt.hoehe - c.bottom;
    return rechteck(c.right - balkenbreite() + px(3), h && weg > 0 ? MulDiv(c.bottom - h, g_rollen, weg) : 0, balkenbreite() - px(6), h);
}

static void baue_inhalt(void) {
    RECT c;
    GetClientRect(g_liste, &c);
    HDC dc = GetDC(g_liste);
    HGDIOBJ alt = GetCurrentObject(dc, OBJ_FONT);
    const W suche = suchtext();
    g_inhalt = Flaeche();
    const int rand = px(6), breite = c.right - 2 * rand - balkenbreite();
    int y = g_reiter == 0 ? liste_auftraege(g_inhalt, dc, rand, 0, breite, suche) : liste_gruppen(g_inhalt, dc, rand, 0, breite, suche, g_reiter == 1);
    if (y < 0) {
        const W leer = !suche.empty() ? L"Dazu steht nichts im Journal." :
                       !g_spiel_laeuft ? L"Das Journal beginnt, sobald ein Spielstand geladen ist." :
                       g_auftraege.empty() && g_hinweise.empty() ? L"Im Moment trägt keine Mod etwas ein. Für die Aufträge des Spiels gibt es die Mod „Journal: Hauptstory“. Eigene Notizen kannst du unten schreiben." :
                       L"Noch keine Einträge. Sie erscheinen von selbst, wenn die Gruppe etwas erfährt.";
        y = px(20);
        y += schreibe(g_inhalt, dc, rand + px(14), y, breite - px(28), leer, NORMAL, MATT) + px(20);
    }
    g_inhalt.hoehe = y;
    SelectObject(dc, alt);
    ReleaseDC(g_liste, dc);

    if (g_rollen > y - c.bottom) g_rollen = y - c.bottom;
    if (g_rollen < 0) g_rollen = 0;
}

static void knopf(Flaeche &f, HDC dc, int &x, int y, const W &t, Tat tat, bool aktiv) {
    const int b = textbreite(dc, t, KLEIN), h = texthoehe(dc, L"X", KLEIN, 100);
    schreibe(f, dc, x, y, b + px(2), t, KLEIN, aktiv ? TINTE : MATT);
    feld(f, x - px(6), y - px(4), b + px(12), h + px(8), tat, "");
    x += b + px(18);
}

static int kopfhoehe(void) { return px(78); }
static int suchbreite(void) { return px(170); }
static int fusshoehe(void) { return px(58); }

static void baue_kopf(void) {
    static const wchar_t *const NAMEN[3] = { L"Aufträge", L"Personen", L"Orte" };
    RECT c;
    GetClientRect(g_fenster, &c);
    HDC dc = GetDC(g_fenster);
    HGDIOBJ alt = GetCurrentObject(dc, OBJ_FONT);
    g_kopf = Flaeche();
    int x = px(14);
    for (int i = 0; i < 3; ++i) {
        const int b = textbreite(dc, NAMEN[i], TITEL), h = texthoehe(dc, NAMEN[i], TITEL, 1000);
        schreibe(g_kopf, dc, x, px(10), b + px(2), NAMEN[i], TITEL, g_reiter == i ? GOLD : MATT);
        if (g_reiter == i) bild(g_kopf, x, px(10) + h + px(2), b, px(2), BALKEN, GOLD);
        feld(g_kopf, x - px(6), px(4), b + px(12), h + px(14), REITER, zahl(i));
        x += b + px(20);
    }
    const int sb = textbreite(dc, L"Suchen", KLEIN);
    schreibe(g_kopf, dc, c.right - suchbreite() - px(20) - sb, px(16), sb + px(2), L"Suchen", KLEIN, MATT);
    x = px(14);
    const int y = px(52), kh = texthoehe(dc, L"X", KLEIN, 100);
    bild(g_kopf, x, y + (kh - px(13)) / 2, px(13), px(13), g_erledigtes ? KASTEN_AN : KASTEN, g_erledigtes ? GOLD : MATT);
    x += px(20);
    const int start = x - px(20);
    knopf(g_kopf, dc, x, y, L"Erledigtes zeigen", ERLEDIGTES, g_erledigtes);
    g_kopf.felder.back().r.left = start - px(4);
    knopf(g_kopf, dc, x, y, L"Alle aufklappen", ALLE_AUF, false);
    knopf(g_kopf, dc, x, y, L"Alle zuklappen", ALLE_ZU, false);
    knopf(g_kopf, dc, x, y, L"Alles gelesen", GELESEN, false);
    bild(g_kopf, 0, kopfhoehe() - 1, c.right, 1, STRICH, LINIE);

    const Auftrag *a = finde_auftrag(g_gewaehlt);
    const int fy = c.bottom - fusshoehe();
    bild(g_kopf, 0, fy, c.right, 1, STRICH, LINIE);
    Stueck s = { rechteck(px(14), fy + px(7), c.right - px(28), kh), weit("Eigene Notiz zu: " + (a ? titel_von(*a) : std::string("Sonstiges")) + " (Eingabetaste speichert)"), KLEIN, MATT };
    g_kopf.texte.push_back(s);
    SelectObject(dc, alt);
    ReleaseDC(g_fenster, dc);
}

static void auffrischen(void) {
    if (!g_fenster) return;
    g_gezeichnet = g_aenderung;
    g_maus_feld = -1;
    baue_kopf();
    baue_inhalt();
    InvalidateRect(g_fenster, NULL, FALSE);
    InvalidateRect(g_liste, NULL, FALSE);
}

/* ---- Bedienung ---- */

static int feld_bei(const Flaeche &f, int x, int y) {
    const POINT p = { x, y };
    for (size_t i = 0; i < f.felder.size(); ++i) if (PtInRect(&f.felder[i].r, p)) return (int)i;
    return -1;
}

static void klappe(const std::string &id) {
    if (!g_auf.erase(id)) g_auf.insert(id);
}

/* von Hand umschalten: stimmt die Wahl wieder mit dem Spiel ueberein, gilt wieder das Spiel */
static void umhaken(Stand &s) {
    const bool soll = !s.fertig();
    s.hand = soll == s.erledigt ? -1 : soll;
    s.neu = false;
}

static void alle_klappen(bool auf) {
    if (g_reiter == 0) {
        stand_a(SONSTIGES).zu = !auf;
        for (size_t i = 0; i < g_auftraege.size(); ++i) stand_a(g_auftraege[i].id).zu = !auf;
        if (!auf) for (std::set<std::string>::iterator i = g_auf.begin(); i != g_auf.end(); ) { if (i->compare(0, 2, "a:") == 0) g_auf.erase(i++); else ++i; }
        return;
    }
    const std::string anfang = g_reiter == 1 ? "p:" : "o:";
    for (std::set<std::string>::iterator i = g_auf.begin(); i != g_auf.end(); ) { if (i->compare(0, 2, anfang) == 0) g_auf.erase(i++); else ++i; }
    if (auf) for (size_t i = 0; i < g_inhalt.felder.size(); ++i) if (g_inhalt.felder[i].tat == GRUPPE) g_auf.insert(g_inhalt.felder[i].id);
}

static void tue(const Feld f) {
    switch (f.tat) {
    case REITER:      g_reiter = atoi(f.id.c_str()); g_rollen = 0; break;
    case ERLEDIGTES:  g_erledigtes = !g_erledigtes; break;
    case ALLE_AUF:    alle_klappen(true); break;
    case ALLE_ZU:     alle_klappen(false); break;
    case GELESEN:     for (std::map<std::string, Stand>::iterator s = g_stand.begin(); s != g_stand.end(); ++s) s->second.neu = false; break;
    case GRUPPE:
        if (g_reiter == 0) {
            Stand &s = stand_a(f.id);
            s.zu = !s.zu;
            s.neu = false;
            g_gewaehlt = f.id;
        } else klappe(f.id);
        break;
    case HINWEIS_AUF: {
        klappe(f.id);
        for (size_t i = 0; i < g_hinweise.size(); ++i) {
            const std::string &id = g_hinweise[i].id;
            if (f.id.size() < id.size() || f.id.compare(f.id.size() - id.size(), id.size(), id) != 0 || !bekannt_h(id)) continue;
            stand_h(id).neu = false;
            if (g_reiter == 0) g_gewaehlt = g_hinweise[i].auftrag;
        }
        break;
    }
    case HAKEN:         umhaken(stand_h(f.id)); break;
    case AUFTRAG_HAKEN: umhaken(stand_a(f.id)); break;
    case NOTIZ_WEG: {
        const size_t n = atoi(f.id.c_str());
        if (n < g_notizen.size()) g_notizen.erase(g_notizen.begin() + n);
        break;
    }
    default: break;
    }
    ++g_aenderung;
    auffrischen();
}

static void rolle(int nach) {
    RECT c;
    GetClientRect(g_liste, &c);
    if (nach > g_inhalt.hoehe - c.bottom) nach = g_inhalt.hoehe - c.bottom;
    if (nach < 0) nach = 0;
    if (nach == g_rollen) return;
    g_rollen = nach;
    g_maus_feld = -1;
    InvalidateRect(g_liste, NULL, FALSE);
}

static LRESULT CALLBACK liste_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    RECT c;
    switch (msg) {
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        GetClientRect(hwnd, &c);
        Flaeche f = g_inhalt;
        const RECT g = griff(c);
        bild(f, c.right - balkenbreite(), g_rollen, balkenbreite(), c.bottom, BALKEN, GRUND);
        if (g.bottom > g.top) bild(f, g.left, g.top + g_rollen, g.right - g.left, g.bottom - g.top, BALKEN, g_griff >= 0 ? MATT : LINIE);
        male(dc, c, f, g_rollen, BLATT, g_maus_feld);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_MOUSEWHEEL:
        rolle(g_rollen - GET_WHEEL_DELTA_WPARAM(wp) * px(90) / WHEEL_DELTA);
        return 0;
    case WM_MOUSEMOVE: {
        if (g_griff >= 0) {
            GetClientRect(hwnd, &c);
            const RECT g = griff(c);
            const int weg = c.bottom - (g.bottom - g.top);
            rolle(weg > 0 ? MulDiv(GET_Y_LPARAM(lp) - g_griff, g_inhalt.hoehe - c.bottom, weg) : 0);
            return 0;
        }
        TRACKMOUSEEVENT t = { sizeof(t), TME_LEAVE, hwnd, 0 };
        TrackMouseEvent(&t);
        const int n = feld_bei(g_inhalt, GET_X_LPARAM(lp), GET_Y_LPARAM(lp) + g_rollen);
        if (n != g_maus_feld) { g_maus_feld = n; InvalidateRect(hwnd, NULL, FALSE); }
        SetCursor(LoadCursor(NULL, n >= 0 ? IDC_HAND : IDC_ARROW));
        return 0;
    }
    case WM_MOUSELEAVE:
        if (g_maus_feld >= 0) { g_maus_feld = -1; InvalidateRect(hwnd, NULL, FALSE); }
        return 0;
    case WM_SETCURSOR:
        if (LOWORD(lp) == HTCLIENT) return TRUE;
        break;
    case WM_LBUTTONUP:
    case WM_CAPTURECHANGED:
        if (g_griff >= 0) { g_griff = -1; if (msg == WM_LBUTTONUP) ReleaseCapture(); InvalidateRect(hwnd, NULL, FALSE); }
        return 0;
    case WM_LBUTTONDOWN:
    case WM_LBUTTONDBLCLK: {
        GetClientRect(hwnd, &c);
        if (GET_X_LPARAM(lp) >= c.right - balkenbreite()) {
            /* neben dem Griff: eine Seite weiter, auf dem Griff: ziehen */
            const RECT g = griff(c);
            const int y = GET_Y_LPARAM(lp);
            if (y < g.top) rolle(g_rollen - c.bottom + px(40));
            else if (y >= g.bottom) rolle(g_rollen + c.bottom - px(40));
            else { g_griff = y - g.top; SetCapture(hwnd); InvalidateRect(hwnd, NULL, FALSE); }
            return 0;
        }
        const int n = feld_bei(g_inhalt, GET_X_LPARAM(lp), GET_Y_LPARAM(lp) + g_rollen);
        if (n >= 0) tue(g_inhalt.felder[n]);
        return 0;
    }
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static void zum_spiel(void) {
    if (g_spiel) SetForegroundWindow(g_spiel);
}

static void notiz_speichern(void) {
    wchar_t t[600] = L"";
    GetWindowTextW(g_notiz, t, 600);
    Notiz n;
    n.text = ohne_rand(schmal(t));
    if (n.text.empty()) return;
    n.auftrag = finde_auftrag(g_gewaehlt) ? g_gewaehlt : SONSTIGES;
    n.datum = heute();
    g_notizen.push_back(n);
    stand_a(n.auftrag).zu = false;
    SetWindowTextW(g_notiz, L"");
    ++g_aenderung;
    auffrischen();
}

static int umschalten(int wiederholt);

static LRESULT CALLBACK edit_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_KEYDOWN && wp == VK_RETURN && hwnd == g_notiz) { notiz_speichern(); return 0; }
    if (msg == WM_KEYDOWN && wp == VK_ESCAPE) { if (hwnd == g_suche) SetWindowTextW(hwnd, L""); zum_spiel(); return 0; }
    if (msg == WM_KEYDOWN && wp == VK_F8) { umschalten(0); return 0; }
    if (msg == WM_CHAR && (wp == L'\r' || wp == 27)) return 0;   /* sonst piept Windows */
    return CallWindowProcW(g_edit_alt, hwnd, msg, wp, lp);
}

static void ordne(void) {
    RECT c;
    GetClientRect(g_fenster, &c);
    const int k = kopfhoehe(), f = fusshoehe(), eh = px(24), sb = suchbreite();
    MoveWindow(g_liste, 0, k, c.right, c.bottom - k - f > 0 ? c.bottom - k - f : 0, TRUE);
    MoveWindow(g_suche, c.right - sb - px(12), px(12), sb, eh, TRUE);
    MoveWindow(g_notiz, px(14), c.bottom - eh - px(8), c.right - px(28), eh, TRUE);
}

static void lage_merken(void) {
    char pfad[600], text[80];
    RECT r;
    if (!g_fenster || IsIconic(g_fenster) || !GetWindowRect(g_fenster, &r)) return;
    snprintf(pfad, sizeof(pfad), "%s\\journal.ini", g_exe_dir);
    snprintf(text, sizeof(text), "%ld %ld %ld %ld", (long)r.left, (long)r.top, (long)(r.right - r.left), (long)(r.bottom - r.top));
    WritePrivateProfileStringA("journal", "lage", text, pfad);
}

static LRESULT CALLBACK fenster_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_MOUSEACTIVATE: {
        /* nur die Textfelder duerfen dem Spiel die Tastatur nehmen */
        POINT p;
        GetCursorPos(&p);
        const HWND ziel = WindowFromPoint(p);
        return ziel == g_suche || ziel == g_notiz ? MA_ACTIVATE : MA_NOACTIVATE;
    }
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        RECT c;
        HDC dc = BeginPaint(hwnd, &ps);
        GetClientRect(hwnd, &c);
        if (g_fenster) male(dc, c, g_kopf, 0, GRUND, -1);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_SIZE:
        if (g_fenster && g_notiz) { ordne(); auffrischen(); }
        return 0;
    case WM_CTLCOLOREDIT:
        SetTextColor((HDC)wp, TINTE);
        SetBkColor((HDC)wp, HELLER);
        return (LRESULT)g_feldgrund;
    case WM_COMMAND:
        if (HIWORD(wp) == EN_CHANGE && (HWND)lp == g_suche) { g_rollen = 0; auffrischen(); }
        return 0;
    case WM_LBUTTONDOWN:
    case WM_LBUTTONDBLCLK: {
        const int n = feld_bei(g_kopf, GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
        if (n >= 0) tue(g_kopf.felder[n]);
        return 0;
    }
    case WM_MOUSEMOVE:
        SetCursor(LoadCursor(NULL, feld_bei(g_kopf, GET_X_LPARAM(lp), GET_Y_LPARAM(lp)) >= 0 ? IDC_HAND : IDC_ARROW));
        return 0;
    case WM_SETCURSOR:
        if (LOWORD(lp) == HTCLIENT && (HWND)wp == hwnd) return TRUE;
        break;
    case WM_MOUSEWHEEL:
        return SendMessageW(g_liste, msg, wp, lp);
    case WM_GETMINMAXINFO:
        ((MINMAXINFO *)lp)->ptMinTrackSize.x = px(480);
        ((MINMAXINFO *)lp)->ptMinTrackSize.y = px(320);
        return 0;
    case WM_EXITSIZEMOVE:
        lage_merken();
        return 0;
    case WM_CLOSE:
        ShowWindow(hwnd, SW_HIDE);
        zum_spiel();
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static BOOL CALLBACK finde_spielfenster(HWND hwnd, LPARAM ziel) {
    wchar_t klasse[40] = L"";
    if (!IsWindowVisible(hwnd) || GetWindow(hwnd, GW_OWNER)) return TRUE;
    GetClassNameW(hwnd, klasse, 40);
    if (wcsncmp(klasse, L"DSA_", 4) == 0) return TRUE;
    *(HWND *)ziel = hwnd;
    return FALSE;
}

static HFONT schrift(const wchar_t *name, int groesse, int staerke) {
    return CreateFontW(-px(groesse), 0, 0, 0, staerke, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, name);
}

static void oeffnen(void) {
    const DWORD stil = WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_THICKFRAME | WS_CLIPCHILDREN;
    char pfad[600], text[80];
    int x = 0, y = 0, b = 0, h = 0;
    EnumThreadWindows(GetCurrentThreadId(), finde_spielfenster, (LPARAM)&g_spiel);

    HDC dc = GetDC(NULL);
    g_dpi = GetDeviceCaps(dc, LOGPIXELSY);
    ReleaseDC(NULL, dc);
    g_schrift[TITEL]  = schrift(L"Palatino Linotype", 18, FW_BOLD);
    g_schrift[FETT]   = schrift(L"Segoe UI", 14, FW_SEMIBOLD);
    g_schrift[NORMAL] = schrift(L"Segoe UI", 15, FW_NORMAL);
    g_schrift[KLEIN]  = schrift(L"Segoe UI", 13, FW_NORMAL);
    g_feldgrund = CreateSolidBrush(HELLER);

    WNDCLASSW wc;
    memset(&wc, 0, sizeof(wc));
    wc.style = CS_DBLCLKS;
    wc.lpfnWndProc = fenster_proc;
    wc.hInstance = GetModuleHandleW(NULL);
    wc.lpszClassName = L"DSA_Journal";
    RegisterClassW(&wc);
    wc.lpfnWndProc = liste_proc;
    wc.lpszClassName = L"DSA_JournalListe";
    RegisterClassW(&wc);

    snprintf(pfad, sizeof(pfad), "%s\\journal.ini", g_exe_dir);
    GetPrivateProfileStringA("journal", "lage", "", text, sizeof(text), pfad);
    bool gemerkt = sscanf(text, "%d %d %d %d", &x, &y, &b, &h) == 4;
    if (gemerkt) {
        RECT r = { x, y, x + b, y + h };
        gemerkt = MonitorFromRect(&r, MONITOR_DEFAULTTONULL) != NULL;
    }
    if (!gemerkt) {
        /* links neben das Spiel, wenn dort Platz ist (rechts oeffnet sich die Minimap), sonst rechts, sonst links oben */
        RECT s = { 0, 0, 0, 0 };
        MONITORINFO mi;
        mi.cbSize = sizeof(mi);
        if (g_spiel) GetWindowRect(g_spiel, &s);
        GetMonitorInfoA(MonitorFromWindow(g_spiel, MONITOR_DEFAULTTOPRIMARY), &mi);
        const RECT &a = mi.rcWork;
        b = px(560);
        h = px(680);
        if (h > a.bottom - a.top) h = a.bottom - a.top;
        y = s.top > a.top && s.top + h <= a.bottom ? s.top : a.top;
        x = s.left - a.left >= b ? s.left - b : a.right - s.right >= b ? s.right : a.left;
    }
    HWND w = CreateWindowExW(WS_EX_TOOLWINDOW, L"DSA_Journal", L"Journal (F8)", stil, x, y, b, h, g_spiel, NULL, wc.hInstance, NULL);
    if (!w) return;
    /* dunkle Titelleiste, gibt es erst seit Windows 10 */
    typedef HRESULT (WINAPI *Attribut)(HWND, DWORD, LPCVOID, DWORD);
    const HMODULE dwm = LoadLibraryA("dwmapi.dll");
    const Attribut setze = dwm ? (Attribut)(void *)GetProcAddress(dwm, "DwmSetWindowAttribute") : NULL;
    const BOOL ja = TRUE;
    if (setze) setze(w, 20 /* DWMWA_USE_IMMERSIVE_DARK_MODE */, &ja, sizeof(ja));
    g_liste = CreateWindowExW(0, L"DSA_JournalListe", L"", WS_CHILD | WS_VISIBLE, 0, 0, 10, 10, w, NULL, wc.hInstance, NULL);
    g_suche = CreateWindowExW(0, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL, 0, 0, 10, 10, w, NULL, wc.hInstance, NULL);
    g_notiz = CreateWindowExW(0, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL, 0, 0, 10, 10, w, NULL, wc.hInstance, NULL);
    const HWND felder[2] = { g_suche, g_notiz };
    for (int i = 0; i < 2; ++i) {
        SendMessageW(felder[i], WM_SETFONT, (WPARAM)g_schrift[NORMAL], FALSE);
        g_edit_alt = (WNDPROC)SetWindowLongPtrW(felder[i], GWLP_WNDPROC, (LONG_PTR)edit_proc);
    }
    SendMessageW(g_suche, EM_LIMITTEXT, 70, 0);
    SendMessageW(g_notiz, EM_LIMITTEXT, 500, 0);
    g_fenster = w;
    ordne();
    auffrischen();
    ShowWindow(g_fenster, SW_SHOWNOACTIVATE);
}

static void schliessen(void) {
    if (g_fenster) { const HWND w = g_fenster; g_fenster = NULL; DestroyWindow(w); }
    g_spiel_laeuft = false;
    g_an = 0;
}

/* 0, wenn das Journal aus ist: dann bekommt das Spiel die Taste */
static int umschalten(int wiederholt) {
    if (!g_fenster) return 0;
    if (!wiederholt) {
        const bool sichtbar = IsWindowVisible(g_fenster) != 0;
        ShowWindow(g_fenster, sichtbar ? SW_HIDE : SW_SHOWNOACTIVATE);
        if (sichtbar) zum_spiel();
    }
    return 1;
}

static void aktualisieren(void) {
    const DWORD jetzt = GetTickCount();
    if (!g_an || jetzt - g_zuletzt < 100) return;
    g_zuletzt = jetzt;
    if (!an() || !g_lage_cb) return;
    if (!g_fenster) {
        oeffnen();
        if (!g_fenster) { g_an = 0; return; }
    }
    if (g_spiel_laeuft && !g_gespraech) pruefe_merker(false);
    if (g_gezeichnet != g_aenderung && IsWindowVisible(g_fenster)) auffrischen();
}

} /* namespace journal */
#else
namespace journal {
static void schliessen(void) {}
static int umschalten(int) { return 0; }
static void aktualisieren(void) {
    static uint32_t zuletzt = 0;
    const uint32_t jetzt = SDL_GetTicks();
    if (jetzt - zuletzt < 100 || !an()) return;
    zuletzt = jetzt;
    if (g_spiel_laeuft && !g_gespraech) pruefe_merker(false);
}
} /* namespace journal */
#endif
