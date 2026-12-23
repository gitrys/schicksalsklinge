/* Eingebaute Synthesizer fuer die Musik im Modus Synth/GM.
 * DSA_EXTRA_KLANG=windows   Windows-Synth (Standard)
 * DSA_EXTRA_KLANG=soundfont FluidSynth, Datei aus DSA_EXTRA_SOUNDFONT,
 *                     sonst GeneralUser-GS.sf2 neben der EXE
 * DSA_EXTRA_KLANG=mt32      Munt (libmt32emu), Ordner aus DSA_EXTRA_MT32_ROMS,
 *                     sonst mt32-roms neben der EXE. Die Roland-ROMs
 *                     MT32_CONTROL.ROM und MT32_PCM.ROM liegen nicht bei.
 * Fehlt etwas, liefert dsa_klang_open NULL und es bleibt beim Windows-Synth. */
#ifndef DSA_KLANG_H
#define DSA_KLANG_H
#include <mutex>
#include <string>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fluidsynth.h>
#include <mt32emu/mt32emu.h>

struct DsaKlang {
    virtual ~DsaKlang() {}
    virtual void send(uint8_t st, uint8_t d1, uint8_t d2) = 0;
    virtual void render(int16_t *stereo, int frames) = 0;
    virtual const char *name() const = 0;
    virtual bool mt32() const { return false; } /* urspruengliche MT-32-Nummern */
};

struct DsaKlangSoundfont : DsaKlang {
    fluid_settings_t *settings = nullptr;
    fluid_synth_t *synth = nullptr;

    ~DsaKlangSoundfont() {
        if (synth) delete_fluid_synth(synth);
        if (settings) delete_fluid_settings(settings);
    }

    bool open(const std::string &datei, double rate) {
        if (!fluid_is_soundfont(datei.c_str())) return false;
        settings = new_fluid_settings();
        fluid_settings_setnum(settings, "synth.sample-rate", rate);
        fluid_settings_setnum(settings, "synth.gain", 0.5);
        synth = new_fluid_synth(settings);
        return synth && fluid_synth_sfload(synth, datei.c_str(), 1) != FLUID_FAILED;
    }

    void send(uint8_t st, uint8_t d1, uint8_t d2) {
        int ch = st & 0x0F;
        switch (st & 0xF0) {
        case 0x80: fluid_synth_noteoff(synth, ch, d1); break;
        case 0x90: fluid_synth_noteon(synth, ch, d1, d2); break;
        case 0xA0: fluid_synth_key_pressure(synth, ch, d1, d2); break;
        case 0xB0: fluid_synth_cc(synth, ch, d1, d2); break;
        case 0xC0: fluid_synth_program_change(synth, ch, d1); break;
        case 0xD0: fluid_synth_channel_pressure(synth, ch, d1); break;
        case 0xE0: fluid_synth_pitch_bend(synth, ch, d1 | (d2 << 7)); break;
        }
    }

    void render(int16_t *stereo, int frames) {
        fluid_synth_write_s16(synth, frames, stereo, 0, 2, stereo, 1, 2);
    }

    const char *name() const { return "Synth (SoundFont)"; }
};

struct DsaKlangMt32 : DsaKlang {
    MT32Emu::FileStream control_file, pcm_file;
    const MT32Emu::ROMImage *control = nullptr, *pcm = nullptr;
    MT32Emu::Synth synth;
    MT32Emu::SampleRateConverter *conv = nullptr;
    std::mutex lock; /* Spiel und Mischer greifen aus zwei Threads zu */

    ~DsaKlangMt32() {
        delete conv;
        synth.close();
        if (control) MT32Emu::ROMImage::freeROMImage(control);
        if (pcm) MT32Emu::ROMImage::freeROMImage(pcm);
    }

    void sysex(uint32_t addr, const uint8_t *data, int n) {
        uint8_t m[32] = {0xF0, 0x41, 0x10, 0x16, 0x12,
                         (uint8_t)(addr >> 16), (uint8_t)(addr >> 8), (uint8_t)addr};
        int sum = m[5] + m[6] + m[7], p = 8;
        for (int i = 0; i < n; ++i) { m[p++] = data[i]; sum += data[i]; }
        m[p++] = (uint8_t)((128 - (sum & 127)) & 127);
        m[p++] = 0xF7;
        synth.playSysex(m, (MT32Emu::Bit32u)p);
    }

    bool open(std::string ordner, double rate) {
        char ende = ordner.empty() ? 0 : ordner[ordner.size() - 1];
        if (ende != '\\' && ende != '/') ordner += "/";
        if (!control_file.open((ordner + "MT32_CONTROL.ROM").c_str()) ||
            !pcm_file.open((ordner + "MT32_PCM.ROM").c_str())) return false;
        control = MT32Emu::ROMImage::makeROMImage(&control_file);
        pcm = MT32Emu::ROMImage::makeROMImage(&pcm_file);
        /* Das Geraet hat 32 Teilstimmen und kappt sonst klingende Toene. */
        if (!control->getROMInfo() || !pcm->getROMInfo() ||
            !synth.open(*control, *pcm, 128u)) return false;
        conv = new MT32Emu::SampleRateConverter(
            synth, rate, MT32Emu::SamplerateConversionQuality_GOOD);
        synth.setMIDIDelayMode(MT32Emu::MIDIDelayMode_IMMEDIATE);
        /* Startwerte aus MT32MPU.ADV: Hall und Stimmenvorrat je Part */
        static const uint8_t hall[] = {0, 3, 2};
        static const uint8_t vorrat[] = {3, 4, 3, 4, 3, 4, 3, 4, 4};
        sysex(0x100001, hall, 3);
        sysex(0x100004, vorrat, 9);
        return true;
    }

    void send(uint8_t st, uint8_t d1, uint8_t d2) {
        std::lock_guard<std::mutex> g(lock);
        /* Immer ueber die Warteschlange: playMsgNow verwirft einen Anschlag,
         * solange die ausklingende alte Stimme derselben Taste noch abbricht. */
        uint32_t m = (uint32_t)st | ((uint32_t)d1 << 8) | ((uint32_t)d2 << 16);
        if (!synth.playMsg(m)) {
            synth.flushMIDIQueue();
            synth.playMsg(m);
        }
    }

    void render(int16_t *stereo, int frames) {
        std::lock_guard<std::mutex> g(lock);
        conv->getOutputSamples(stereo, (unsigned)frames);
    }

    const char *name() const { return "Synth (MT-32, Munt)"; }
    bool mt32() const { return true; }
};

/* exe_dir endet mit einem Trennzeichen */
static DsaKlang *dsa_klang_open(const std::string &exe_dir, double rate) {
    const char *klang = getenv("DSA_EXTRA_KLANG");
    if (!klang || !klang[0] || !strcmp(klang, "windows")) return nullptr;
    if (!strcmp(klang, "soundfont")) {
        const char *v = getenv("DSA_EXTRA_SOUNDFONT");
        DsaKlangSoundfont *s = new DsaKlangSoundfont;
        if (s->open(v && v[0] ? std::string(v) : exe_dir + "GeneralUser-GS.sf2", rate)) return s;
        delete s;
    } else if (!strcmp(klang, "mt32")) {
        const char *v = getenv("DSA_EXTRA_MT32_ROMS");
        DsaKlangMt32 *s = new DsaKlangMt32;
        if (s->open(v && v[0] ? std::string(v) : exe_dir + "mt32-roms", rate)) return s;
        delete s;
    }
    fprintf(stderr, "[KLANG] %s nicht verfuegbar, es spielt der Windows-Synth\n", klang);
    return nullptr;
}
#endif
