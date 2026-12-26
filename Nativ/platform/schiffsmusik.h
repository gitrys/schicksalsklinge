/* Schiffsmusik (Fix 415): eigene Datei TRACK16.WAV oder die unveraenderte ZIP des Schiffsmusik-Patches von NRS.
 * Aus der ZIP wird nur TRACK16.WAV in den Speicher gelesen, sonst nichts ausgepackt oder ausgefuehrt. */
#pragma once
#include "schick_ndp.h"

namespace schiffsmusik {
typedef schick_ndp::Bytes Bytes;
static const char *const ZIP = "dsa1mus_2021-04-26.zip";
static const char *const WAV = "TRACK16.WAV";
static uint32_t le16(const uint8_t *p) { return p[0] | p[1] << 8; }

/* TRACK16.WAV aus der ZIP: Laenge und CRC muessen zur bekannten Datei passen. */
static bool from_zip(const Bytes &zip, Bytes &wav) {
    const uint32_t SIZE = 7895708, CRC = 0xb60bec5d;
    const size_t n = zip.size();
    if (n < 22) return false;
    size_t e = n - 22, low = n > 22 + 65535 ? n - 22 - 65535 : 0;
    while (schick_ndp::le(&zip[e]) != 0x06054b50) if (e-- == low) return false;
    size_t pos = schick_ndp::le(&zip[e + 16]);
    for (unsigned i = le16(&zip[e + 10]); i--;) {
        if (pos > n || n - pos < 46 || schick_ndp::le(&zip[pos]) != 0x02014b50) return false;
        const uint8_t *c = &zip[pos];
        const size_t name = le16(c + 28), next = 46 + name + le16(c + 30) + le16(c + 32);
        if (n - pos < next) return false;
        if (name == strlen(WAV) && !memcmp(c + 46, WAV, name)) {
            const size_t packed = schick_ndp::le(c + 20), local = schick_ndp::le(c + 42);
            if (le16(c + 10) != 8 || (c[8] & 1) || schick_ndp::le(c + 16) != CRC || schick_ndp::le(c + 24) != SIZE ||
                local > n || n - local < 30 || schick_ndp::le(&zip[local]) != 0x04034b50) return false;
            const size_t data = local + 30 + le16(&zip[local + 26]) + le16(&zip[local + 28]);
            return data <= n && packed <= n - data &&
                   schick_ndp::inflate(zip, data, data + packed, SIZE, CRC, wav);
        }
        pos += next;
    }
    return false;
}

/* PCM, 44100 Hz, stereo, 16 Bit. Liefert Stereopaare in einem malloc-Block oder 0. */
static int from_wav(const Bytes &wav, short **samples) {
    const size_t n = wav.size();
    if (n < 12 || memcmp(&wav[0], "RIFF", 4) || memcmp(&wav[8], "WAVE", 4)) return 0;
    bool format = false;
    for (size_t pos = 12; n - pos >= 8;) {
        const uint8_t *c = &wav[pos];
        const size_t len = schick_ndp::le(c + 4);
        pos += 8;
        if (len > n - pos) return 0;
        if (!memcmp(c, "fmt ", 4)) {
            if (len < 16 || le16(c + 8) != 1 || le16(c + 10) != 2 || schick_ndp::le(c + 12) != 44100 ||
                le16(c + 22) != 16) return 0;
            format = true;
        } else if (!memcmp(c, "data", 4)) {
            if (!format || len < 4) return 0;
            *samples = (short *)malloc(len & ~(size_t)3);
            if (!*samples) return 0;
            memcpy(*samples, &wav[pos], len & ~(size_t)3);
            return (int)(len / 4);
        }
        pos += len;
        if ((len & 1) && pos < n) ++pos;
    }
    return 0;
}

static int read(const char *path, bool zip, short **samples) {
    Bytes file, wav;
    if (!schick_ndp::load(path, file, zip ? 16 * 1024 * 1024 : 128 * 1024 * 1024)) return 0;
    if (!zip) return from_wav(file, samples);
    return from_zip(file, wav) ? from_wav(wav, samples) : 0;
}
} // namespace schiffsmusik
