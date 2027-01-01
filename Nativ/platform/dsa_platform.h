/*
 * dsa_platform.h - Gemeinsame Plattformschnittstelle fuer die Nordlandtrilogie
 *   - DSA 1: Die Schicksalsklinge (320x200, 256 Farben)
 *   - DSA 2: Sternenschweif       (320x200 / SVGA, 256 Farben)
 *   - DSA 3: Schatten ueber Riva  (320x200 & 640x480/640x400 SVGA, 256 Farben)
 *
 * Kapselt Grafik (8-Bit-Framebuffer + 256-Farben-VGA-DAC-Palette -> SDL2-Textur),
 * Maus- und Tastatureingaben (DOS Int 0x33 / BIOS Int 0x16 / Scancode-Matrix),
 * Zeitgeber (PIT-Ticks) sowie Dateipfad-Aufloesung relativ zum Spielverzeichnis.
 */

#ifndef DSA_PLATFORM_H
#define DSA_PLATFORM_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DSA_MAX_VRAM_WIDTH   640
#define DSA_MAX_VRAM_HEIGHT  480
#define DSA_VRAM_SIZE        (DSA_MAX_VRAM_WIDTH * DSA_MAX_VRAM_HEIGHT)

/* Initialisierung & Lebenszyklus */
int  dsa_platform_init(const char *window_title, int width, int height, const char *game_dir);
void dsa_platform_shutdown(void);
void dsa_platform_pump_and_present_if_due(void);
void dsa_platform_poll_events_only(void);

/* Grafikmodus & 8-Bit-Framebuffer */
void           dsa_platform_set_mode(int dos_mode, int width, int height);
int            dsa_platform_get_width(void);
int            dsa_platform_get_height(void);
unsigned char *dsa_platform_get_vram(void);
void           dsa_platform_present(void);
void           dsa_platform_wait_vsync(void);
/* Zweig Drehen: Hinweis auf 90-Grad-Drehung (mod 1 = rechts, 3 = links), Ansicht 208x135 bei (x,y) */
void           dsa_platform_turn_hint(int mod, int x, int y);
int            dsa_platform_get_scale(void);
void           dsa_platform_cycle_scale(void);

/* 256-Farben VGA-DAC-Palette (6-Bit-Komponenten 0..63) */
void dsa_platform_set_palette_entry(int index, unsigned char r6, unsigned char g6, unsigned char b6);
void dsa_platform_set_palette_range(int first, int count, const unsigned char *rgb6_triplets);
void dsa_platform_get_palette_entry(int index, unsigned char *r6, unsigned char *g6, unsigned char *b6);
void dsa_platform_get_palette_range(int first, int count, unsigned char *rgb6_triplets);

/* Maus (DOS Int 0x33 kompatibel) */
void dsa_platform_get_mouse(int *x, int *y, int *buttons);
void dsa_platform_poll_mouse_events(int *x, int *y, int *moved, int *left_click, int *right_click);
/* 1, wenn zuletzt die Maus benutzt wurde (bewegt oder geklickt), 0 nach einem Tastendruck */
int  dsa_platform_maus_zuletzt(void);
void dsa_platform_set_mouse_pos(int x, int y);
void dsa_platform_set_mouse_range_x(int min_x, int max_x);
void dsa_platform_set_mouse_range_y(int min_y, int max_y);

/* Tastatur (BIOS Int 0x16 & Int 0x09 Scancode-Tabelle kompatibel) */
unsigned short dsa_platform_key_ready(void);
unsigned short dsa_platform_key_read(void);
unsigned short dsa_platform_key_shift_status(void);
unsigned char  dsa_platform_get_scancode_state(int dos_scancode);

/* Zeitgeber */
uint32_t dsa_platform_get_ticks_ms(void);
void     dsa_platform_delay_ms(uint32_t ms);

/* Dateipfad-Aufloesung relativ zum konfigurierbaren Spielordner */
void        dsa_platform_set_game_dir(const char *path);
const char *dsa_platform_get_game_dir(void);
void        dsa_platform_set_save_dir(const char *path);
const char *dsa_platform_archive(int fix_level);
const char *dsa_platform_get_save_dir(void);
int         dsa_platform_is_save_dir_redirected(void);
int         dsa_platform_is_replay_active(void);
const char *dsa_platform_resolve_path(const char *dos_path, char *out_buf, size_t out_size);
int         dsa_platform_open_ci(const char *fname, int flags, int mode);
int         dsa_platform_unlink_ci(const char *fname);

/* Audio: CD-Audio (MUSIC/Track02..15.OGG wie MobileEyes/GOG) + General MIDI + DOSBox OPL2 & VOC-Effekte */
#define DSA_MUSIC_MODE_CD  0
#define DSA_MUSIC_MODE_GM  1
#define DSA_MUSIC_MODE_OPL 2
#define DSA_MUSIC_MODE_OFF 3

void dsa_platform_set_music_mode(int mode);
int  dsa_platform_get_music_mode(void);
int  dsa_platform_play_cd_track(int track_no);
int  dsa_platform_has_ship_track(void); /* Schiffsmusik (Fix 415): eigene Spur 16 vorhanden? */
void dsa_platform_pause_cd_audio(int pause_on);
void dsa_platform_stop_cd_audio(void);
void dsa_platform_load_adlib_bank(const unsigned char *data, uint32_t len);
int  dsa_platform_play_xmidi(const unsigned char *xmi_data, uint32_t xmi_len, int loop);
void dsa_platform_stop_music(void);
void dsa_platform_pause_music(int pause_on);
void dsa_platform_set_music_volume(int vol_0_127);
int  dsa_platform_get_music_volume(void);

/* Extras aus dem Starter: 1, wenn die Umgebungsvariable (DSA_EXTRA_...) auf "1" steht, sonst 0 */
int  dsa_platform_extra_aktiv(const char *schalter);

/* Minimap im eigenen Fenster (dsa_minimap.h): cb malt das ganze Bild, Maus in Bildpunkten oder -1 */
#define DSA_MINIMAP_B 288
#define DSA_MINIMAP_H 192
typedef void (*dsa_minimap_cb)(uint32_t *bild, const int maus_x, const int maus_y);
void dsa_platform_register_minimap_cb(dsa_minimap_cb cb);

/* Journal im eigenen Fenster (dsa_journal.h). Die drei Rueckrufe lesen den Spielzustand (src/seg_journal.c). */
typedef int  (*dsa_journal_merker_cb)(const char *name, const int nr, int *wert);
typedef void (*dsa_journal_lage_cb)(int *tag, int *monat, int *jahr, const char **ort, int *dungeon);
typedef int  (*dsa_journal_hat_cb)(const int gegenstand);
void dsa_platform_register_journal_cb(dsa_journal_merker_cb merker, dsa_journal_lage_cb lage, dsa_journal_hat_cb hat);
int  journal_merker(const char *name, const int nr, int *wert);
void journal_lage(int *tag, int *monat, int *jahr, const char **ort, int *dungeon);
int  journal_hat(const int gegenstand);
void dsa_platform_journal_text(const char *text, const char *sprecher); /* dieser Text wird gerade angezeigt, sprecher darf NULL sein */
void dsa_platform_journal_gespraech(int laeuft);         /* waehrend eines Gespraechs werden keine Merker gelesen */
void dsa_platform_journal_geladen(const char *gam_datei);
void dsa_platform_journal_gespeichert(const char *gam_datei);  /* schreibt NAME.JRN neben NAME.GAM */
/* Lua: traegt einen Hinweis ein. mod = id der Mod, id = Kennung darin, Texte in UTF-8, NULL = keine Angabe */
int  dsa_platform_journal_eintrag(const char *mod, const char *id, const char *auftrag, const char *text, const char *quelle, const char *ort);
int  dsa_platform_journal_erledigt(const char *mod, const char *id);

/* Mods (dsa_mods.h): liefert ein neues Handle, wenn eine aktive Mod die Datei aus SCHICK.DAT aendert, sonst -1 */
int  dsa_platform_mod_oeffnen(const char *dateiname, int original_fd, uint32_t laenge);
/* nach split_textbuffer(): Mods verbessern einzelne Stellen, die Zeiger zeigen danach auf eigene Kopien */
void dsa_platform_mod_texte(const char *dateiname, char **texte, const char *puffer, uint32_t laenge);
/* Lua-Skripte (src/seg_lua.c): 1 und id/Pfad der nr-ten aktiven Mod mit skript.lua, sonst 0 */
int  dsa_platform_mod_skript(int nr, const char **id, const char **pfad);
void dsa_platform_mod_melde(const char *zeile); /* Zeile fuer mods/protokoll.txt */
int  dsa_platform_play_voc(const unsigned char *voc_data, uint32_t voc_len);
void dsa_platform_stop_voc(void);
int  dsa_platform_is_voc_playing(void);
void dsa_platform_set_sfx_volume(int vol_0_127);
int  dsa_platform_get_sfx_volume(void);

void dsa_platform_set_dump_wav(const char *path);
void dsa_platform_get_audio_stats(uint32_t *out_mixed_frames, uint32_t *out_music_notes, uint32_t *out_voc_plays, int *out_peak_sample);

#ifdef __EMSCRIPTEN__
void dsa_platform_sync_savegames(void);

/* Browser-/WebAssembly-Bruecke (W2..W7) */
void     dsa_web_inject_mouse(int x, int y, int moved, int left_click, int right_click);
void     dsa_web_inject_key(int bios_key);
uint32_t dsa_web_get_poll_step(void);
uint32_t dsa_web_get_audio_frames(void);
uint32_t dsa_web_get_music_notes(void);
uint32_t dsa_web_get_voc_plays(void);
uint32_t dsa_web_get_audio_underruns(void);
double   dsa_web_get_max_switch_block_ms(void);
double   dsa_web_get_last_switch_block_ms(void);
void     dsa_web_reset_audio_perf_stats(void);
void     dsa_web_set_probenlog(int enabled);
int      dsa_web_get_probenlog(void);
void     dsa_web_set_volume(int vol_0_100);
int      dsa_web_get_volume(void);
void     dsa_web_reload_savegame_names(void);
#endif

/* Werkzeuge W1 (Absturz-Logger), W2 (Stub-Waechter), W3 (Abdeckung), W4 (Record/Replay) */
extern const char *g_dsa_last_func;
extern int         g_dsa_coverage_enabled;

void dsa_platform_register_crash_state_cb(void (*cb)(char *buf, int buf_size));
void dsa_platform_log_stub(const char *func_name);
void dsa_platform_trace_func_hit(int func_id, const char *seg_and_func);
void dsa_platform_set_record_file(const char *path);
void dsa_platform_set_replay_file(const char *path);
void dsa_platform_set_fast_replay(int enabled);
int  dsa_platform_is_fast_replay(void);
void dsa_platform_save_screenshot_bmp(const char *path);
int  dsa_run_original_intro(void);

static inline void dsa_trace_enter(int func_id, const char *seg_and_func) {
    g_dsa_last_func = seg_and_func;
    if (g_dsa_coverage_enabled) {
        dsa_platform_trace_func_hit(func_id, seg_and_func);
    }
}

#define DSA_STUB(name) dsa_platform_log_stub(name)

#ifdef __cplusplus
}
#endif

#endif /* DSA_PLATFORM_H */
