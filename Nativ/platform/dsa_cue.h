/* Red-Book-Audio aus lokalen CUE/BIN-Dateien, ohne Einhaengen oder Extraktion.
 * Ein CD-Frame enthaelt 588 Stereopaare, signed 16 Bit little endian. */
#pragma once
#ifndef CDIMAGE_TEXT  // K132: Sternenschweif und Riva setzen hier einen festen Textpuffer und 99 Spuren ein
#include <string>
#define CDIMAGE_TEXT std::string
#define CDIMAGE_SPUREN 16
#endif
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <cstdlib>

namespace cdimage {
struct Track {
    CDIMAGE_TEXT file;
    int64_t first = -1, end = -1;  // CD-Frames relativ zum aktuellen FILE
};
static Track tracks[CDIMAGE_SPUREN + 1];  // Schicksalsklinge: 2..15 wie auf der CD, 16 = eigene Schiffsmusik
static CDIMAGE_TEXT daten;                // Datei der Datenspur (Spur 1 ab 00:00:00)
static int letzte = 0;                    // hoechste Spurnummer

static FILE *open_read(const CDIMAGE_TEXT &name) {
#ifdef _WIN32
    wchar_t path[2048];
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, name.c_str(), -1, path, 2048))
        return _wfopen(path, L"rb");
#endif
#ifdef __linux__
    return fopen64(name.c_str(), "rb");
#else
    return fopen(name.c_str(), "rb");
#endif
}

static CDIMAGE_TEXT word(char *&p) {
    p += strspn(p, " \t\r\n");
    bool quoted = *p == '"';
    if (quoted) ++p;
    const char *start = p;
    p += strcspn(p, quoted ? "\"\r\n" : " \t\r\n");
    if (quoted && *p != '"') return "";
    CDIMAGE_TEXT result(start, (size_t)(p - start));
    if (quoted) ++p;
    return result;
}

static bool parse(FILE *fp, const CDIMAGE_TEXT &path) {
    CDIMAGE_TEXT base = path.substr(0, path.find_last_of("/\\") + 1), file;
    char line[4096];
    int number = 0, last = 0;
    Track *audio = NULL, *previous = NULL;
    int64_t last_index = -1;
    bool binary = false, indexed = false, data = false;
    for (int n = 0; fgets(line, sizeof(line), fp); ++n) {
        if (n > 8192 || (!strchr(line, '\n') && !feof(fp))) return false;
        char *p = line;
        if (!n && !strncmp(p, "\xef\xbb\xbf", 3)) p += 3;
        CDIMAGE_TEXT key = word(p);
        if (!STRICMP(key.c_str(), "FILE")) {
            if (number && !indexed) return false;
            file = word(p);
            if (file.empty()) return false;
            for (char &c : file) if (c == '\\') c = '/';
            if (file[0] != '/' && !(file.size() > 1 && file[1] == ':')) file = base + file;
            binary = !STRICMP(word(p).c_str(), "BINARY");
            number = 0;
            last_index = -1;
            previous = audio = NULL;
        } else if (!STRICMP(key.c_str(), "TRACK")) {
            if (file.empty() || (number && !indexed)) return false;
            char tail;
            if (sscanf(word(p).c_str(), "%2d%c", &number, &tail) != 1 || number <= last) return false;
            last = letzte = number;
            indexed = false;
            CDIMAGE_TEXT type = word(p);
            data = binary && number == 1 && !strncmp(type.c_str(), "MODE", 4);
            if (STRICMP(type.c_str(), "AUDIO") && !strstr(type.c_str(), "/2352")) binary = false;
            audio = binary && !STRICMP(type.c_str(), "AUDIO") && number >= 2 && number <= CDIMAGE_SPUREN
                    ? &tracks[number] : NULL;
        } else if (!STRICMP(key.c_str(), "INDEX")) {
            int idx, min, sec, frame;
            char tail;
            if (!number || sscanf(p, "%2d %3d:%2d:%2d %c", &idx, &min, &sec, &frame, &tail) != 4 ||
                idx < 0 || min < 0 || sec < 0 || sec >= 60 || frame < 0 || frame >= 75) return false;
            int64_t pos = (min * 60 + sec) * 75 + frame;
            if (pos < last_index || (indexed && idx <= 1)) return false;
            last_index = pos;
            if (idx > 1) continue;
            // Gespeicherte Pause (INDEX 00) gehoert zu keinem der beiden Titel.
            if (previous) {
                if (pos <= previous->first) return false;
                previous->end = pos;
                previous = NULL;
            }
            if (idx == 1) {
                indexed = true;
                if (data && pos == 0) daten = file;
                if (audio) {
                    audio->file = file;
                    audio->first = pos;
                    previous = audio;
                }
            }
        }
    }
    return indexed && !ferror(fp);
}

static void init(const char *path) {
    for (Track &t : tracks) t = Track();
    daten = "";
    letzte = 0;
    if (!path || !*path) return;
    FILE *fp = open_read(path);
    if (!fp) return;
    bool ok = parse(fp, path);
    fclose(fp);
    if (!ok) {
        for (Track &t : tracks) t = Track();
        daten = "";
        letzte = 0;
    }
}

static int read(int number, short **samples) {
    if (number < 2 || number > CDIMAGE_SPUREN || tracks[number].first < 0) return 0;
    const Track &t = tracks[number];
    FILE *fp = open_read(t.file);
    if (!fp) return 0;
#ifdef _WIN32
    const auto seek = _fseeki64;
    const auto tell = _ftelli64;
#else
    const auto seek = fseeko;
    const auto tell = ftello;
#endif
    int64_t size = seek(fp, 0, SEEK_END) == 0 ? tell(fp) : -1;
    int64_t end = t.end < 0 ? size / 2352 : t.end;
    int64_t sectors = end - t.first;
    int frames = 0;
    if (size > 0 && size % 2352 == 0 && end <= size / 2352 &&
        sectors > 0 && sectors <= 75 * 60 * 20 && !seek(fp, t.first * 2352, SEEK_SET)) {
        if (!samples) frames = (int)sectors * 588;
        else {
            short *pcm = (short *)malloc((size_t)sectors * 2352);
            if (pcm && fread(pcm, 2352, (size_t)sectors, fp) == (size_t)sectors) {
                *samples = pcm;
                frames = (int)sectors * 588;
            } else free(pcm);
        }
    }
    fclose(fp);
    return frames;
}
} // namespace cdimage
