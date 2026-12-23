/*
 * seg074_minimap - Minimap in einem eigenen Fenster (Extra des nativen Ports, DSA_EXTRA_MINIMAP=1)
 *
 * Inhalt:    minimap_zeichnen() malt die Automap aus seg074 laufend mit: gleiche Felder, Farben
 *            und Pfeile wie show_automap(), dazu Ortsname, Legende und der Name des Feldes unter
 *            dem Mauszeiger. Rahmen, Schrift und Farben sind die der Textfenster des Spiels.
 * Aufrufer:  dsa_minimap.h (Plattform), etwa zehnmal je Sekunde aus dsa_platform_present().
 * Besonders: Darf den Spielzustand nur lesen. Deshalb keine Zeichenfunktionen und keine Textpuffer
 *            des Spiels, keine Talentprobe (Zufallszahlen) und fuer die Ortsnamen ein eigener
 *            Lesezugriff auf SCHICK.DAT.
 *            Gezeigt werden nur betretene Felder und die Feldarten, die auch die Automap verraet
 *            (z. B. sehen Scheinwaende wie Waende aus).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "v302de.h"
#include "common.h"

#include "seg002.h"
#include "seg007.h"
#include "seg066.h"
#include "seg074.h"
#include "seg096.h"

#include "dsa_platform.h"

#define KARTE_X  (16)
#define KARTE_Y  (21)
#define KARTE_B  (256)
#define KARTE_H  (128)

extern const uint8_t g_palette_fight2[32][3];

static uint32_t *g_bild;

/* wie g_palette_textbox in seg120 (Farben 0xd8..0xdf) */
static const uint8_t g_textfenster[8][3] = {
	{ 0x00, 0x00, 0x00 }, { 0x38, 0x30, 0x28 }, { 0x38, 0x30, 0x10 }, { 0x30, 0x28, 0x0c },
	{ 0x2c, 0x24, 0x08 }, { 0x28, 0x20, 0x04 }, { 0x18, 0x14, 0x00 }, { 0x0b, 0x19, 0x0c }
};

/* Pfeile der Automap, eine Zeile je Byte, Bit 6 = linker Punkt */
static const uint8_t g_pfeil_hoch[7]   = { 0x08, 0x08, 0x1c, 0x1c, 0x36, 0x22, 0x41 };
static const uint8_t g_pfeil_rechts[7] = { 0x40, 0x30, 0x1c, 0x0f, 0x1c, 0x30, 0x40 };

/* Texte wie im Spiel in CP437: \x8e = Ae, \x99 = Oe, \x9a = Ue */
struct legende {
	int8_t farbe;
	const char *text;
};

static const struct legende g_legende_stadt[8] = {
	{ MAP_TILE_ORANGE, "TEMPEL" }, { MAP_TILE_LIGHT_BLUE, "GASTHAUS" }, { MAP_TILE_GREY, "H\x8eNDLER" }, { MAP_TILE_RED, "WEGWEISER" },
	{ MAP_TILE_PINK, "HEILER" }, { MAP_TILE_DARK_GREEN, "SCHMIED" }, { MAP_TILE_DARK_RED, "HAUS" }, { MAP_TILE_BLUE, "WASSER" }
};

static const struct legende g_legende_dungeon[8] = {
	{ MAP_TILE_RED, "WAND" }, { MAP_TILE_DARK_RED, "T\x9aR" }, { MAP_TILE_LIGHT_BLUE, "AUFGANG" }, { MAP_TILE_BRIGHT_GREEN, "DECKENLOCH" },
	{ MAP_TILE_DARK_GREY, "GANG" }, { MAP_TILE_BROWN, "TRUHE" }, { MAP_TILE_BLUE, "ABGANG" }, { MAP_TILE_DARK_GREEN, "FALLGRUBE" }
};

static uint32_t rgb6(const uint8_t *p)
{
	return 0xff000000u | ((uint32_t)(p[0] << 2 | p[0] >> 4) << 16) | ((uint32_t)(p[1] << 2 | p[1] >> 4) << 8) | (uint32_t)(p[2] << 2 | p[2] >> 4);
}

static uint32_t kartenfarbe(const int farbe)
{
	return rgb6(g_palette_fight2[farbe]);
}

static void punkt(const int x, const int y, const uint32_t farbe)
{
	if ((x >= 0) && (x < DSA_MINIMAP_B) && (y >= 0) && (y < DSA_MINIMAP_H)) g_bild[y * DSA_MINIMAP_B + x] = farbe;
}

static void flaeche(const int x, const int y, const int b, const int h, const uint32_t farbe)
{
	int i, j;

	for (j = 0; j < h; j++) {
		for (i = 0; i < b; i++) punkt(x + i, y + j, farbe);
	}
}

/* ---- Rahmen und Schrift der Textfenster ---- */

static void rahmenteil(const int x, const int y, const int b, const int quelle)
{
	int i;

	for (i = 0; i < b * 8; i++) {
		const uint8_t c = g_popup[quelle + i];

		punkt(x + i % b, y + i / b, (c >= 0xd8) && (c <= 0xdf) ? rgb6(g_textfenster[c - 0xd8]) : (c == 0xff ? 0xffffffffu : 0xff000000u));
	}
}

/* Aufbau wie GUI_draw_popup_line() */
static void rahmen(void)
{
	int x, y;

	for (y = 0; y < DSA_MINIMAP_H; y += 8) {
		const int oben = (y == 0);
		const int unten = (y == DSA_MINIMAP_H - 8);

		rahmenteil(0, y, 16, oben ? 0 : (unten ? 0x280 : 0x100));
		for (x = 16; x < DSA_MINIMAP_B - 16; x += 32) rahmenteil(x, y, 32, oben ? 0x380 : (unten ? 0x580 : 0x480));
		rahmenteil(DSA_MINIMAP_B - 16, y, 16, oben ? 0x80 : (unten ? 0x300 : 0x180));
	}
}

static int textbreite(const char *text)
{
	int breite = 0;

	for (; *text; text++) {
		signed int b;

		GUI_lookup_char_width(*text, &b);
		breite += b;
	}

	return breite;
}

static void schreibe(int x, const int y, const char *text, const uint32_t farbe)
{
	for (; *text; text++) {
		signed int b;
		const uint8_t *zeichen = g_buf_font6 + 8 * GUI_lookup_char_width(*text, &b) + (*text == ':');
		int i, j;

		for (j = 0; j < 7; j++) {
			for (i = 0; i < 8; i++) {
				if (zeichen[j] & (0x80 >> i)) punkt(x + i, y + j, farbe);
			}
		}
		x += b;
	}
}

static void schreibe_mittig(const int y, const char *text, const uint32_t farbe)
{
	schreibe((DSA_MINIMAP_B - textbreite(text)) / 2, y, text, farbe);
}

/* ---- Ortsnamen: Textdatei von Stadt oder Dungeon, eigener Lesezugriff auf SCHICK.DAT ---- */

static char g_texte[32768];
static int  g_texte_laenge = 0;
static int  g_texte_index = -1;

static void lade_texte(const int index)
{
	char pfad[1024];
	uint8_t kopf[8];
	FILE *f;

	if (g_texte_index == index) return;

	g_texte_index = index;
	g_texte_laenge = 0;

	if (!(f = fopen(dsa_platform_resolve_path("SCHICK.DAT", pfad, sizeof(pfad)), "rb"))) return;

	if (!fseek(f, 4L * index, SEEK_SET) && (fread(kopf, 1, 8, f) == 8)) {
		const uint32_t von = kopf[0] | kopf[1] << 8 | kopf[2] << 16 | (uint32_t)kopf[3] << 24;
		const uint32_t bis = kopf[4] | kopf[5] << 8 | kopf[6] << 16 | (uint32_t)kopf[7] << 24;

		if ((bis > von) && !fseek(f, (long)von, SEEK_SET)) {
			const uint32_t laenge = bis - von;

			g_texte_laenge = (int)fread(g_texte, 1, laenge < sizeof(g_texte) - 1 ? laenge : sizeof(g_texte) - 1, f);
		}
	}
	g_texte[g_texte_laenge] = '\0';
	fclose(f);
}

/* Text Nummer nr oder NULL, wenn es kein kurzer Name ist */
static const char *ortsname(int nr)
{
	const char *p = g_texte;
	const char *ende = g_texte + g_texte_laenge;

	while ((nr > 0) && (p < ende)) {
		p += strlen(p) + 1;
		nr--;
	}

	if ((nr != 0) || (p >= ende) || !*p || (strlen(p) > 32) || strpbrk(p, "\n\r<%@")) return NULL;

	return p;
}

/* ---- Karte ---- */

/* Farbe eines Feldes, gleiche Regeln wie render_automap() */
static int feldfarbe(const int x, const int y)
{
	const int wert = (g_map_size_x == 16) ? get_mapval_small(x, y) : get_mapval_large(x, y);
	int art;

	if (gs_dungeon_id != DUNGEON_ID_NONE) {

		switch (wert >> 4) {
			case DNG_TILE_CORRIDOR:       return MAP_TILE_DARK_GREY;
			case DNG_TILE_CLOSED_DOOR:
			case DNG_TILE_SMASHED_DOOR:
			case DNG_TILE_OPEN_DOOR:      return MAP_TILE_DARK_RED;
			case DNG_TILE_STAIR_UP:       return MAP_TILE_LIGHT_BLUE;
			case DNG_TILE_STAIR_DOWN:     return MAP_TILE_BLUE;
			case DNG_TILE_PIT_IN_CEILING: return MAP_TILE_BRIGHT_GREEN;
			case DNG_TILE_CHEST:          return MAP_TILE_BROWN;
			case DNG_TILE_PIT:            return MAP_TILE_DARK_GREEN;
			default:                      return MAP_TILE_RED;
		}
	}

	if (!(art = get_maploc(x, y))) art = get_town_tile_type(wert);

	switch (art) {
		case TOWN_TILE_STREET:        return MAP_TILE_DARK_GREY;
		case TOWN_TILE_WATER:         return MAP_TILE_BLUE;
		case TOWN_TILE_GRASS:         return MAP_TILE_GREEN;
		case TOWN_TILE_SIGNPOST:      return MAP_TILE_RED;
		case TOWN_TILE_TEMPLE:        return MAP_TILE_ORANGE;
		case TOWN_TILE_INN_OR_TAVERN: return MAP_TILE_LIGHT_BLUE;
		case TOWN_TILE_MERCHANT:      return MAP_TILE_GREY;
		case TOWN_TILE_SMITH:         return MAP_TILE_DARK_GREEN;
		case TOWN_TILE_HEALER:        return MAP_TILE_PINK;
		case TOWN_TILE_BLACK_FINGER:  return MAP_TILE_DARK_PURPLE;
		case TOWN_TILE_HOUSE_1:
		case TOWN_TILE_HOUSE_2:
		case TOWN_TILE_HOUSE_3:
		case TOWN_TILE_HOUSE_4:       return MAP_TILE_DARK_RED;
		default:                      return MAP_TILE_BLACK;
	}
}

static void zeichne_feld(const int links, const int x, const int y)
{
	const int farbe = feldfarbe(x, y);
	const int px = links + 8 * x;
	const int py = KARTE_Y + 8 * y;

	flaeche(px, py, 7, 7, kartenfarbe(farbe));

	/* Tuerseite der Gebaeude, wie draw_automap_entrance() */
	if (!gs_dungeon_id && (farbe != MAP_TILE_DARK_GREY) && (farbe != MAP_TILE_GREEN) && (farbe != MAP_TILE_BLUE) && (farbe != MAP_TILE_RED)) {

		switch (((g_map_size_x == 16) ? get_mapval_small(x, y) : get_mapval_large(x, y)) & 3) {
			case NORTH: flaeche(px + 2, py, 3, 1, 0xff000000u); break;
			case EAST:  flaeche(px + 6, py + 2, 1, 3, 0xff000000u); break;
			case SOUTH: flaeche(px + 2, py + 6, 3, 1, 0xff000000u); break;
			default:    flaeche(px, py + 2, 1, 3, 0xff000000u); break;
		}
	}
}

static void zeichne_pfeil(const int links, const int x, const int y, const int richtung, const int farbe)
{
	const uint8_t *form = ((richtung == NORTH) || (richtung == SOUTH)) ? g_pfeil_hoch : g_pfeil_rechts;
	const int gedreht = (richtung == SOUTH) || (richtung == WEST);
	int i, j;

	if ((x < 0) || (x >= g_map_size_x) || (y < 0) || (y > 15)) return;

	for (j = 0; j < 7; j++) {
		for (i = 0; i < 7; i++) {
			const int an = gedreht ? (form[6 - j] >> i) & 1 : (form[j] >> (6 - i)) & 1;

			punkt(links + 8 * x + i, KARTE_Y + 8 * y + j, an ? kartenfarbe(farbe) : 0xff000000u);
		}
	}
}

/* Beschreibung des Feldes unter dem Mauszeiger */
static void beschreibe_feld(const int x, const int y, char *text, const size_t groesse)
{
	const struct legende *legende = gs_dungeon_id ? g_legende_dungeon : g_legende_stadt;
	const int farbe = feldfarbe(x, y);
	const char *art = "";
	const char *name = NULL;
	int i;

	for (i = 0; i < 8; i++) {
		if (legende[i].farbe == farbe) art = legende[i].text;
	}

	if (!gs_dungeon_id) {
		const struct location *ort;

		if (farbe == MAP_TILE_DARK_GREY) art = "STRASSE";
		if (farbe == MAP_TILE_GREEN) art = "WIESE";
		if (farbe == MAP_TILE_DARK_PURPLE) art = "TURM";

		for (ort = g_locations_tab; (ort < g_locations_tab + 150) && (ort->pos != -1); ort++) {

			if (ort->pos != TOWN_POS(x, y)) continue;

			switch (ort->loctype) {
				case LOCTYPE_TEMPLE:   name = get_ttx(ort->typeindex + 21); break; /* TEXT.LTX 22..35: Gott */
				case LOCTYPE_TAVERN:
				case LOCTYPE_INN:
				case LOCTYPE_HEALER:
				case LOCTYPE_MERCHANT:
				case LOCTYPE_SMITH:
				case LOCTYPE_SPECIAL:  name = ortsname(ort->locdata); break;
				case LOCTYPE_MARKET:   art = "MARKTPLATZ"; break;
				case LOCTYPE_HARBOR:   art = "HAFEN"; break;
			}
			if (ort->loctype == LOCTYPE_TAVERN) art = "TAVERNE";
			if (ort->loctype == LOCTYPE_INN) art = "HERBERGE";
			break;
		}
	}

	snprintf(text, groesse, name ? "%s: %s" : "%s", art, name);
}

static void meldung(const char *titel, const char *text)
{
	schreibe_mittig(9, titel, 0xffffffffu);
	schreibe_mittig(KARTE_Y + KARTE_H / 2 - 4, text, 0xffffffffu);
}

void minimap_zeichnen(uint32_t *bild, const int maus_x, const int maus_y)
{
	const struct legende *legende;
	const int links = KARTE_X + (KARTE_B - 8 * g_map_size_x) / 2;
	char text[96];
	const char *name;
	int x, y, i;

	g_bild = bild;

	if (!g_popup || !g_buf_font6) {
		flaeche(0, 0, DSA_MINIMAP_B, DSA_MINIMAP_H, 0xff000000u);
		return;
	}

	rahmen();
	flaeche(KARTE_X - 2, KARTE_Y - 2, KARTE_B + 3, KARTE_H + 3, 0xff000000u);

	if (g_pregame_state || (!gs_town_id && !gs_dungeon_id) || ((g_map_size_x != 16) && (g_map_size_x != 32))) {
		meldung("KARTE", g_pregame_state ? "NOCH KEIN SPIEL GELADEN" : "UNTERWEGS");
		return;
	}

	lade_texte(gs_dungeon_id ? gs_dungeon_id + ARCHIVE_FILE_DNGS_DTX : gs_town_id + ARCHIVE_FILE_CITY_LTX);
	name = ortsname(0);

	if (gs_dungeon_id) {
		snprintf(text, sizeof(text), "%s, EBENE %d", name ? name : "DUNGEON", gs_dungeon_level + 1);
	} else {
		snprintf(text, sizeof(text), "%s", name ? name : "STADT");
	}

	/* show_automap() zeigt die Karte ohne Licht nicht oder nur nach einer Orientierungsprobe */
	if (gs_dungeon_id && gs_dungeon_light) {
		meldung(text, "ZU DUNKEL");
		return;
	}

	schreibe_mittig(9, text, 0xffffffffu);

	for (y = 0; y < 16; y++) {
		for (x = 0; x < g_map_size_x; x++) {
			if (is_discovered(x, y)) zeichne_feld(links, x, y);
		}
	}

	for (i = 0; i < 6; i++) {
		if ((gs_active_group_id != i) && (gs_group_member_counts[i] > 0) &&
			(gs_groups_dng_level[i] == gs_dungeon_level) && (gs_groups_town_id[i] == gs_town_id) &&
			(gs_groups_dungeon_id[i] == gs_dungeon_id) && !is_group_in_prison(i))
		{
			zeichne_pfeil(links, gs_groups_x[i], gs_groups_y[i], gs_groups_viewdir[i], MAP_TILE_PURPLE_ARROW);
		}
	}
	zeichne_pfeil(links, gs_x, gs_y, gs_viewdir, MAP_TILE_YELLOW_ARROW);

	/* Zeile unter der Karte: Feld unter dem Mauszeiger */
	if ((maus_x >= links) && (maus_y >= KARTE_Y)) {
		x = (maus_x - links) / 8;
		y = (maus_y - KARTE_Y) / 8;

		if ((x < g_map_size_x) && (y < 16) && is_discovered(x, y)) {
			beschreibe_feld(x, y, text, sizeof(text));
			schreibe_mittig(153, text, rgb6(g_textfenster[2]));
		}
	}

	legende = gs_dungeon_id ? g_legende_dungeon : g_legende_stadt;
	for (i = 0; i < 8; i++) {
		x = 12 + 67 * (i & 3);
		y = 165 + 10 * (i >> 2);
		flaeche(x, y - 1, 7, 7, 0xff000000u);
		flaeche(x + 1, y, 5, 5, kartenfarbe(legende[i].farbe));
		schreibe(x + 9, y - 1, legende[i].text, 0xffffffffu);
	}
}
