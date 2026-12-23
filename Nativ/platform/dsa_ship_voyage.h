/* Extra "Ship Voyage auf Schiffsreisen" (DSA_EXTRA_SHIP_VOYAGE=1).
 *
 * Das Stueck gab es nur in der deutschen Diskettenversion. Musik liegt hier nicht bei,
 * der Spieler nennt in DSA_EXTRA_SHIP_VOYAGE_DATEI eine eigene Datei:
 *   SCHICK.DAT  der Diskettenversion, die Noten stehen dort in SONGLOC1.AWS
 *   .mid        Standard-MIDI-Datei (Format 0 oder 1)
 *   .wav, .ogg  Aufnahme
 * Unterschieden wird nach dem Inhalt. Passt etwas nicht, bleibt es bei der Haendlermusik. */
#ifndef DSA_SHIP_VOYAGE_H
#define DSA_SHIP_VOYAGE_H

#include <algorithm>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>
#ifdef _WIN32
#include <windows.h>
#endif

extern "C" int stb_vorbis_decode_memory(const unsigned char *mem, int len, int *channels, int *sample_rate, short **output);

namespace shipvoyage {

typedef std::vector<uint8_t> Bytes;
enum Art { FEHLT, NOTEN, AUFNAHME };

const uint32_t MAX_DATEI = 100u << 20;

static Art                  g_art = FEHLT;
static Bytes                g_evnt;         /* NOTEN: EVNT-Strom, 120 Ticks je Sekunde, Programme nach General MIDI */
static bool                 g_hat_klang = false;
static uint8_t              g_klang[11];    /* AdLib-Klang der Diskette: 20 23 40 43 60 63 80 83 E0 E3 C0 */
static std::vector<int16_t> g_pcm;          /* AUFNAHME: stereo */

static uint32_t le16(const uint8_t *p) { return p[0] | (p[1] << 8); }
static uint32_t le32(const uint8_t *p) { return le16(p) | (le16(p + 2) << 16); }
static uint32_t be32(const uint8_t *p) { return ((uint32_t)p[0] << 24) | (p[1] << 16) | (p[2] << 8) | p[3]; }

struct Note { uint32_t start, ende; uint8_t status, d1, d2; };

static void put_vlq(Bytes &out, uint32_t v) {
    for (int shift = 28; shift > 0; shift -= 7)
        if (v >> shift) out.push_back((uint8_t)(0x80 | ((v >> shift) & 0x7F)));
    out.push_back((uint8_t)(v & 0x7F));
}

/* Ereignisse (Zeiten in 120-Hz-Ticks, nach Beginn sortiert) als EVNT-Strom */
static void schreibe_evnt(const std::vector<Note> &noten, uint32_t laenge, Bytes &out) {
    uint32_t jetzt = 0;
    auto warte = [&](uint32_t t) {
        while (jetzt < t) {
            uint32_t n = (std::min<uint32_t>)(t - jetzt, 0x7F);
            out.push_back((uint8_t)n);
            jetzt += n;
        }
    };
    for (const Note &n : noten) {
        uint8_t hi = n.status & 0xF0;
        warte(n.start);
        out.push_back(n.status);
        out.push_back(n.d1);
        if (hi != 0xC0 && hi != 0xD0) out.push_back(n.d2);
        if (hi == 0x90) put_vlq(out, n.ende > n.start ? n.ende - n.start : 1);
    }
    warte(laenge);
    out.push_back(0xFF);
    out.push_back(0x2F);
    out.push_back(0x00);
}

/* SONGLOC1.AWS ("AUDIOS WAVE SLAVE PC"), aufgebaut wie TFMX, alles little endian:
 *   0x14 Zeiger auf die Klangtabelle, 0x16 auf die Mustertabelle (je 128 Worte)
 *   0x1A, 0x5A, 0x9A  je Stueck erste Zeile, letzte Zeile, Tempo (Takte je Schritt - 1, 50 Hz)
 *   0xDA Zeilen zu 8 Spuren: Muster im unteren Byte (FF = leer), Transponierung im oberen
 * Ship Voyage ist Stueck 4: zwei Zeilen zu je zwoelf Noten, danach Schleife. */
static bool lies_aws(const uint8_t *d, uint32_t len) {
    const int STUECK = 4, SCHRITTE = 70, NOTEN_JE_ZEILE = 12;
    if (len < 0x400 || len > 0xFFFF || memcmp(d, "AUDIOS WAVE SLAVE PC", 20) != 0) return false;
    uint32_t klaenge = le16(d + 0x14), muster = le16(d + 0x16);
    if (klaenge + 256 > len || muster + 256 > len) return false;
    uint32_t erste = le16(d + 0x1A + 2 * STUECK), letzte = le16(d + 0x5A + 2 * STUECK);
    uint32_t takte = le16(d + 0x9A + 2 * STUECK) + 1;
    if (letzte != erste + 2 || 0xDA + 16 * (letzte + 1) > len || takte > 16) return false;
    if (le16(d + 0xDA + 16 * letzte) != 0xFEEF) return false;

    struct Roh { int schritt, note, stimme; };
    std::vector<Roh> roh;
    int klang = -1;
    for (uint32_t z = 0; z < 2; ++z) {
        const uint8_t *zeile = d + 0xDA + 16 * (erste + z);
        for (int s = 1; s < 8; ++s)
            if (zeile[2 * s] != 0xFF) return false;
        if (zeile[0] > 127) return false;
        uint32_t p = le16(d + muster + 2 * zeile[0]);
        int schritt = 0;
        for (int i = 0; ; ++i, p += 4) {
            if (p + 4 > len) return false;
            uint8_t befehl = d[p + 3];
            if (befehl == 0xF0) {
                if (i != NOTEN_JE_ZEILE || schritt != SCHRITTE) return false;
                break;
            }
            if (i >= NOTEN_JE_ZEILE || (befehl & 0xC0) != 0x80) return false;
            if (klang >= 0 && klang != d[p + 2]) return false;
            klang = d[p + 2];
            /* Note 0 der Tabelle entspricht der MIDI-Taste 25 */
            Roh r = { (int)z * SCHRITTE + schritt, (befehl & 0x3F) + (int8_t)zeile[1] + 25, d[p + 1] & 0x0F };
            if (r.note < 24 || r.note > 96) return false;
            roh.push_back(r);
            schritt += d[p] + 1;
        }
    }

    /* Eine Note klingt, bis dieselbe Stimme oder dieselbe Taste wieder anschlaegt. */
    const int n = (int)roh.size(), alle = 2 * SCHRITTE;
    auto tick = [&](int schritt) { return (uint32_t)(schritt * takte * 120 + 25) / 50; };
    std::vector<Note> noten;
    noten.push_back(Note{ 0, 0, 0xC0, 24, 0 }); /* Nylongitarre */
    for (int i = 0; i < n; ++i) {
        int ende = alle;
        for (int k = i + 1; k < n; ++k) {
            if (roh[k].stimme == roh[i].stimme || roh[k].note == roh[i].note) { ende = roh[k].schritt; break; }
        }
        noten.push_back(Note{ tick(roh[i].schritt), tick(ende), 0x90, (uint8_t)roh[i].note, 100 });
    }
    schreibe_evnt(noten, tick(alle), g_evnt);

    /* Klangprogramm: 13 = Register setzen, 14 = Register C0, danach beginnt die Wartezeit. */
    static const uint8_t REG[11] = { 0x20, 0x23, 0x40, 0x43, 0x60, 0x63, 0x80, 0x83, 0xE0, 0xE3, 0xC0 };
    if (klang > 127) return true;
    unsigned da = 0;
    for (uint32_t p = le16(d + klaenge + 2 * klang), i = 0; i < 32 && p + 4 <= len; ++i, p += 4) {
        if (d[p + 3] != 0x13 && d[p + 3] != 0x14) { if (da) break; continue; }
        for (int k = 0; k < 11; ++k)
            if (REG[k] == d[p]) { g_klang[k] = d[p + 1]; da |= 1u << k; }
    }
    g_hat_klang = da == 0x7FF;
    return true;
}

/* SCHICK.DAT beginnt mit der Tabelle der Dateianfaenge. SONGLOC1.AWS ist die erste AWS-Datei. */
static bool lies_schick_dat(const Bytes &b) {
    if (b.size() < 2048) return false;
    uint32_t anzahl = le32(&b[0]) / 4;
    if (anzahl < 2 || anzahl > 1024 || (size_t)anzahl * 4 > b.size()) return false;
    for (uint32_t i = 0; i + 1 < anzahl; ++i) {
        uint32_t a = le32(&b[4 * i]), e = le32(&b[4 * i + 4]);
        if (a > e || e > b.size() || e - a < 20) continue;
        if (memcmp(&b[a], "AUDIOS WAVE SLAVE PC", 20) == 0) return lies_aws(&b[a], e - a);
    }
    return false;
}

static bool lies_midi(const Bytes &b) {
    const uint8_t *d = b.data();
    const uint32_t len = (uint32_t)b.size(), MAX_TICK = 0x0FFFFFFF;
    if (len < 14) return false;
    uint32_t kopf = be32(d + 4), format = (d[8] << 8) | d[9], teilung = (d[12] << 8) | d[13];
    if (kopf < 6 || kopf > len - 8 || format > 1 || !teilung || (teilung & 0x8000)) return false;

    struct Tempo { uint32_t tick, us; };
    std::vector<Note>  ev;
    std::vector<Tempo> tempi;
    uint32_t schluss = 0, pos = 8 + kopf;
    bool klingt = false;
    while (len - pos >= 8) {
        uint32_t n = be32(d + pos + 4), p = pos + 8;
        bool spur = memcmp(d + pos, "MTrk", 4) == 0;
        if (n > len - p) return false;
        const uint32_t ende = pos = p + n;
        if (!spur) continue;
        uint32_t tick = 0;
        uint8_t  status = 0;
        std::vector<size_t> offen;
        auto vlq = [&](uint32_t &v) {
            v = 0;
            for (int i = 0; i < 4 && p < ende; ++i) {
                uint8_t c = d[p++];
                v = (v << 7) | (c & 0x7F);
                if (!(c & 0x80)) return true;
            }
            return false;
        };
        while (p < ende) {
            uint32_t v;
            if (!vlq(v) || p >= ende) return false;
            tick += v;
            if (tick > MAX_TICK) return false;
            if (d[p] == 0xFF) {
                if (ende - p < 2) return false;
                uint8_t typ = d[p + 1];
                p += 2;
                if (!vlq(v) || v > ende - p) return false;
                if (typ == 0x2F) break;
                if (typ == 0x51 && v == 3) {
                    Tempo t = { tick, ((uint32_t)d[p] << 16) | (d[p + 1] << 8) | d[p + 2] };
                    if (t.us) tempi.push_back(t);
                }
                p += v;
                continue;
            }
            if (d[p] == 0xF0 || d[p] == 0xF7) {
                ++p;
                if (!vlq(v) || v > ende - p) return false;
                p += v;
                status = 0;
                continue;
            }
            if (d[p] & 0x80) status = d[p++];
            uint8_t  hi = status & 0xF0;
            uint32_t brauch = (hi == 0xC0 || hi == 0xD0) ? 1 : 2;
            if (hi < 0x80 || hi == 0xF0 || brauch > ende - p) return false;
            Note e = { tick, tick, status, d[p], (uint8_t)(brauch == 2 ? d[p + 1] : 0) };
            p += brauch;
            if ((e.d1 | e.d2) & 0x80) return false;
            if (hi == 0x80 || hi == 0x90) {
                /* gleiche Taste: beendet die laufende Note, auch bei neuem Anschlag */
                for (size_t i = 0; i < offen.size(); ++i) {
                    Note &o = ev[offen[i]];
                    if (((o.status ^ status) & 0x0F) == 0 && o.d1 == e.d1) {
                        o.ende = tick;
                        offen.erase(offen.begin() + i);
                        break;
                    }
                }
                if (hi == 0x80 || !e.d2) continue;
                offen.push_back(ev.size());
                klingt = true;
            }
            if (hi == 0xB0 && e.d1 >= 110 && e.d1 < 120) continue; /* in XMIDI Steuerbefehle */
            ev.push_back(e);
        }
        for (size_t i : offen) ev[i].ende = tick;
        schluss = (std::max)(schluss, tick);
    }
    if (!klingt || !schluss) return false;
    std::stable_sort(tempi.begin(), tempi.end(), [](const Tempo &a, const Tempo &b) { return a.tick < b.tick; });
    auto tick120 = [&](uint32_t t) {
        double us = 0, je_viertel = 500000;
        uint32_t ab = 0;
        for (const Tempo &x : tempi) {
            if (x.tick >= t) break;
            us += (double)(x.tick - ab) * je_viertel / teilung;
            ab = x.tick;
            je_viertel = x.us;
        }
        return (us + (double)(t - ab) * je_viertel / teilung) * 120.0 / 1e6 + 0.5;
    };
    double laenge = tick120(schluss);
    if (laenge < 2.0 || laenge > 120.0 * 3600.0) return false; /* hoechstens eine Stunde */
    for (Note &e : ev) {
        e.start = (uint32_t)tick120(e.start);
        e.ende  = (uint32_t)tick120(e.ende);
    }
    std::stable_sort(ev.begin(), ev.end(), [](const Note &a, const Note &b) { return a.start < b.start; });
    schreibe_evnt(ev, (uint32_t)laenge, g_evnt);
    return true;
}

static bool nimm_pcm(const int16_t *s, uint32_t bilder, uint32_t kanaele, uint32_t rate, uint32_t zielrate) {
    if (!bilder || !kanaele || kanaele > 8 || rate < 4000 || rate > 192000) return false;
    uint64_t n = (uint64_t)bilder * zielrate / rate;
    if (!n || n > (uint64_t)zielrate * 3600) return false;
    g_pcm.resize((size_t)n * 2);
    for (uint64_t i = 0; i < n; ++i) {
        const int16_t *q = s + (size_t)(i * rate / zielrate) * kanaele;
        g_pcm[(size_t)i * 2]     = q[0];
        g_pcm[(size_t)i * 2 + 1] = q[kanaele > 1 ? 1 : 0];
    }
    return true;
}

/* WAV: unkomprimiert, 8 oder 16 Bit */
static bool lies_wav(const Bytes &b, uint32_t zielrate) {
    const uint8_t *d = b.data();
    const uint32_t len = (uint32_t)b.size();
    uint32_t kanaele = 0, rate = 0, bits = 0;
    if (len < 12 || memcmp(d + 8, "WAVE", 4) != 0) return false;
    for (uint32_t p = 12; len - p >= 8; ) {
        uint32_t n = le32(d + p + 4);
        const uint8_t *c = d + p + 8;
        p += 8;
        if (n > len - p) n = len - p;
        if (memcmp(c - 8, "fmt ", 4) == 0 && n >= 16) {
            uint32_t form = le16(c);
            if (form == 0xFFFE && n >= 26) form = le16(c + 24);
            if (form != 1) return false;
            kanaele = le16(c + 2); rate = le32(c + 4); bits = le16(c + 14);
        } else if (memcmp(c - 8, "data", 4) == 0) {
            if (!kanaele || kanaele > 8 || (bits != 8 && bits != 16)) return false;
            uint32_t werte = n / (bits / 8);
            std::vector<int16_t> s(werte);
            for (uint32_t i = 0; i < werte; ++i)
                s[i] = bits == 16 ? (int16_t)le16(c + 2 * i) : (int16_t)((c[i] - 128) * 256);
            return nimm_pcm(s.data(), werte / kanaele, kanaele, rate, zielrate);
        }
        p += n;
        if (p < len && (n & 1)) ++p;
    }
    return false;
}

static bool lies_ogg(const Bytes &b, uint32_t zielrate) {
    int kanaele = 0, rate = 0;
    short *s = NULL;
    int n = stb_vorbis_decode_memory(b.data(), (int)b.size(), &kanaele, &rate, &s);
    bool ok = n > 0 && s && kanaele > 0 && rate > 0 &&
              nimm_pcm(s, (uint32_t)n, (uint32_t)kanaele, (uint32_t)rate, zielrate);
    free(s);
    return ok;
}

static bool lies_datei(Bytes &b) {
    FILE *f = NULL;
#ifdef _WIN32
    wchar_t pfad[1024]; /* auch fuer Umlaute im Pfad */
    DWORD z = GetEnvironmentVariableW(L"DSA_EXTRA_SHIP_VOYAGE_DATEI", pfad, 1024);
    if (z > 0 && z < 1024) f = _wfopen(pfad, L"rb");
#else
    const char *pfad = getenv("DSA_EXTRA_SHIP_VOYAGE_DATEI");
    if (pfad && pfad[0]) f = fopen(pfad, "rb");
#endif
    if (!f) return false;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    bool ok = n >= 12 && (uint32_t)n <= MAX_DATEI;
    if (ok) {
        b.resize((size_t)n);
        ok = fread(b.data(), 1, b.size(), f) == b.size();
    }
    fclose(f);
    return ok;
}

/* Liest die Datei beim ersten Aufruf und merkt sich das Ergebnis. */
static Art lade(uint32_t zielrate) {
    static bool fertig = false;
    if (fertig) return g_art;
    fertig = true;
    const char *an = getenv("DSA_EXTRA_SHIP_VOYAGE");
    if (!an || an[0] != '1') return g_art;
    Bytes b;
    const char *was = "keine lesbare Datei";
    if (lies_datei(b)) {
        was = "Inhalt passt nicht";
        if (memcmp(b.data(), "MThd", 4) == 0) {
            if (lies_midi(b)) { g_art = NOTEN; was = "MIDI"; }
        } else if (memcmp(b.data(), "RIFF", 4) == 0) {
            if (lies_wav(b, zielrate)) { g_art = AUFNAHME; was = "WAV"; }
        } else if (memcmp(b.data(), "OggS", 4) == 0) {
            if (lies_ogg(b, zielrate)) { g_art = AUFNAHME; was = "OGG"; }
        } else if (lies_schick_dat(b)) {
            g_art = NOTEN; was = "SCHICK.DAT der Diskettenversion";
        }
    }
    if (getenv("DSA_AUDIO_LOG")) fprintf(stderr, "[SHIP] %s\n", was);
    return g_art;
}

} /* namespace shipvoyage */

#endif
