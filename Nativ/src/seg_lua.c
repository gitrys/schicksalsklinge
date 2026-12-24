/*
 * seg_lua - Lua-Skripte aus dem Mod-Ordner (Probefassung, nur Stufen Wichtig und Alle)
 *
 * Inhalt:    laedt mods/<id>/skript.lua der aktiven Mods, ruft bei Ereignissen die mit bei() angemeldeten
 *            Funktionen auf und stellt den Skripten einige Befehle bereit (g_befehle, g_held_befehle).
 * Aufrufer:  Haken in seg002 (Schaden, AP), seg026 (Speichern, Laden),
 *            seg041 (Schaden an Gegnern), seg066 (Schritt in der Stadt), seg098 (Zauberprobe), seg103 (Talentprobe).
 * Besonders: Jede Mod hat ihren eigenen Lua-Zustand ohne Zugriff auf Dateien oder Programme. Ein Fehler, zu viel
 *            Speicher oder eine Endlosschleife schaltet nur diese Mod bis zum naechsten Start ab (Grund in protokoll.txt).
 *            Was eine Mod in der Tabelle "speicher" ablegt, steht in NAME.MOD neben NAME.GAM. NAME.GAM bleibt unveraendert.
 */
#include "dsa_lua.h"
#if DSA_LUA

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if !defined(_WIN32)
#include <fcntl.h>
#endif

#pragma pack(push, 16)
#include "../third_party/lua/lua.h"
#include "../third_party/lua/lauxlib.h"
#include "../third_party/lua/lualib.h"
#pragma pack(pop)

#include "v302de.h"
#include "common.h"

#include "seg002.h"
#include "seg007.h"
#include "seg096.h"
#include "seg097.h"
#include "seg103.h"
#include "seg105.h"

#include "dsa_platform.h"

#define MAX_LUA_MODS     (64)
#define SPEICHER_GRENZE  (16u * 1024 * 1024)
#define BEFEHLS_GRENZE   (2000000)
#define TEXT_GRENZE      (400)
#define HELD_TYP         "dsa.held"

struct lua_mod {
	char id[41];
	lua_State *L;
	size_t belegt;
	signed int aus;		/* 1 = nach einem Fehler abgeschaltet */
	signed int laeuft;	/* 1 = eine Funktion dieser Mod laeuft gerade, sie wird nicht noch einmal aufgerufen */
};

struct lua_held {
	signed int platz;
	unsigned int aufruf;	/* gilt nur, solange dieser Aufruf laeuft: danach koennen Helden den Platz wechseln */
};

static struct lua_mod g_lua_mods[MAX_LUA_MODS];
static signed int g_lua_anzahl = -1;	/* -1 = Skripte noch nicht geladen */
static signed int g_dialog_erlaubt;	/* Textfenster nur bei Ereignissen, die auch das Original mit Textfenstern hat */
static char g_fehler_mod[41];		/* noch nicht gemeldete Abschaltung */
static char *g_fremde_zeilen;		/* aus NAME.MOD: Eintraege von Mods, die gerade nicht laufen */

static const char *const g_talent_namen[] = {
	"WAFFENLOS", "HIEBWAFFEN", "STICHWAFFEN", "SCHWERTER", "AEXTE", "SPEERE", "ZWEIHAENDER", "SCHUSSWAFFEN", "WURFWAFFEN",
	"AKROBATIK", "KLETTERN", "KOERPERBEHERRSCHUNG", "REITEN", "SCHLEICHEN", "SCHWIMMEN", "SELBSTBEHERRSCHUNG", "TANZEN",
	"VERSTECKEN", "ZECHEN", "BEKEHREN", "BETOEREN", "FEILSCHEN", "GASSENWISSEN", "LUEGEN", "MENSCHENKENNTNIS", "SCHAETZEN",
	"FAEHRTENSUCHEN", "FESSELN", "ORIENTIERUNG", "PFLANZENKUNDE", "TIERKUNDE", "WILDNISLEBEN", "ALCHIMIE", "ALTE_SPRACHEN",
	"GEOGRAPHIE", "GESCHICHTE", "GOETTER_KULTE", "KRIEGSKUNST", "LESEN", "MAGIEKUNDE", "SPRACHEN", "ABRICHTEN", "FAHRZEUGE",
	"FALSCHSPIEL", "HEILEN_GIFT", "HEILEN_KRANKHEITEN", "HEILEN_WUNDEN", "MUSIZIEREN", "SCHLOESSER", "TASCHENDIEBSTAHL",
	"GEFAHRENSINN", "SINNESSCHAERFE"
};
STATIC_ASSERT(sizeof(g_talent_namen) / sizeof(g_talent_namen[0]) == TA__END, talent_namen_vollstaendig);

static const char *const g_eigenschaft_namen[7] = { "MU", "KL", "CH", "FF", "GE", "IN", "KK" };

static const char *const g_ereignisse[] = {
	"talentprobe", "eigenschaftsprobe", "zauberprobe", "held_schaden", "gegner_schaden", "abenteuerpunkte", "stadt_schritt", NULL
};

static struct lua_mod *mod_von(lua_State *L)
{
	return *(struct lua_mod**)lua_getextraspace(L);
}

/* ---- Texte: Skripte benutzen UTF-8, das Spiel CP437 und nur Grossbuchstaben ---- */

static const struct { const char *utf8; unsigned char gross; unsigned char klein; } g_umlaute[] = {
	{ "\xC3\x84", 0x8e, 0x8e }, { "\xC3\x96", 0x99, 0x99 }, { "\xC3\x9C", 0x9a, 0x9a }, { "\xC3\x9F", 0xe1, 0xe1 },
	{ "\xC3\xA4", 0x8e, 0x84 }, { "\xC3\xB6", 0x99, 0x94 }, { "\xC3\xBC", 0x9a, 0x81 }
};
#define NR_UMLAUTE ((signed int)(sizeof(g_umlaute) / sizeof(g_umlaute[0])))

static void text_ins_spiel(const char *ein, char *aus, const size_t platz)
{
	size_t n = 0;
	signed int i;

	while (*ein && (n + 1 < platz)) {
		const unsigned char c = (unsigned char)*ein;

		if (c >= 'a' && c <= 'z') {
			aus[n++] = c - 'a' + 'A';
			ein++;
		} else if (c == '\n') {
			aus[n++] = '@';	/* Zeilenumbruch in den Textfenstern */
			ein++;
		} else if (c < 0x20) {
			ein++;
		} else if (c < 0x80) {
			aus[n++] = c;
			ein++;
		} else {
			for (i = 0; (i < NR_UMLAUTE) && strncmp(ein, g_umlaute[i].utf8, 2); i++);

			if (i < NR_UMLAUTE) {
				aus[n++] = g_umlaute[i].gross;
				ein += 2;
			} else {
				/* Zeichen, das die Schrift nicht hat */
				aus[n++] = '?';
				ein++;
				while (((unsigned char)*ein & 0xc0) == 0x80) ein++;
			}
		}
	}
	aus[n] = '\0';
}

static void push_spieltext(lua_State *L, const char *ein)
{
	char aus[80];
	size_t n = 0;
	signed int i;

	for (; *ein && (n + 3 < sizeof(aus)); ein++) {
		const unsigned char c = (unsigned char)*ein;

		if (c < 0x80) {
			aus[n++] = c;
			continue;
		}
		for (i = 0; (i < NR_UMLAUTE) && (g_umlaute[i].gross != c) && (g_umlaute[i].klein != c); i++);
		if (i < NR_UMLAUTE) {
			/* Kleinbuchstaben stehen hinten in der Tabelle */
			if (c != g_umlaute[i].gross || c != g_umlaute[i].klein) {
				for (i = 0; g_umlaute[i].klein != c; i++);
			}
			aus[n++] = g_umlaute[i].utf8[0];
			aus[n++] = g_umlaute[i].utf8[1];
		} else {
			aus[n++] = '?';
		}
	}
	lua_pushlstring(L, aus, n);
}

/* ---- Schutz: Speicher und Rechenzeit ---- */

static void *lua_speicher(void *ud, void *ptr, size_t alt, size_t neu)
{
	struct lua_mod *m = (struct lua_mod*)ud;
	void *p;

	if (!ptr) alt = 0;

	if (neu == 0) {
		free(ptr);
		m->belegt -= alt;
		return NULL;
	}
	if ((neu > alt) && (m->belegt + (neu - alt) > SPEICHER_GRENZE)) return NULL;

	p = realloc(ptr, neu);
	if (p) m->belegt = m->belegt - alt + neu;
	return p;
}

static void zu_lange(lua_State *L, lua_Debug *ar)
{
	(void)ar;
	/* ab jetzt bei jedem Befehl, damit auch pcall() im Skript nicht weiterhilft */
	lua_sethook(L, zu_lange, LUA_MASKCOUNT, 1);
	luaL_error(L, "rechnet zu lange (Endlosschleife?)");
}

/* Ruft die Funktion auf dem Stapel geschuetzt auf. 0 = Fehler, die Mod ist dann abgeschaltet und der Stapel unveraendert bis auf Funktion und Werte. */
static signed int rufe(struct lua_mod *m, const signed int werte, const signed int ergebnisse)
{
	signed int fehler;

	lua_sethook(m->L, zu_lange, LUA_MASKCOUNT, BEFEHLS_GRENZE);
	m->laeuft = 1;
	fehler = lua_pcall(m->L, werte, ergebnisse, 0);
	m->laeuft = 0;
	lua_sethook(m->L, NULL, 0, 0);

	if (fehler) {
		char zeile[600];
		const char *grund = lua_tostring(m->L, -1);

		snprintf(zeile, sizeof(zeile), "FEHLER     %s: %.500s (Mod abgeschaltet)", m->id, grund ? grund : "unbekannt");
		dsa_platform_mod_melde(zeile);
		lua_pop(m->L, 1);
		m->aus = 1;
		strcpy(g_fehler_mod, m->id);
		return 0;
	}
	return 1;
}

/* ---- Helden ---- */

static unsigned int g_aufruf;	/* Nummer des laufenden Ereignisses */

static void push_held(lua_State *L, const signed int platz)
{
	struct lua_held *h = (struct lua_held*)lua_newuserdatauv(L, sizeof(struct lua_held), 0);

	h->platz = platz;
	h->aufruf = g_aufruf;
	luaL_setmetatable(L, HELD_TYP);
}

static struct struct_hero *hole_held(lua_State *L, const signed int arg)
{
	struct lua_held *h = (struct lua_held*)luaL_checkudata(L, arg, HELD_TYP);

	if (!mod_von(L)->laeuft || (h->aufruf != g_aufruf)) {
		luaL_error(L, "dieser Held stammt aus einem frueheren Ereignis, bitte mit gruppe() neu holen");
	}
	return get_hero(h->platz);
}

static signed int held_platz(const struct struct_hero *hero)
{
	signed int i;

	for (i = 0; i <= 6; i++) {
		if (hero == get_hero(i)) return hero->typus ? i : -1;
	}
	return -1;
}

static signed int zahl(lua_State *L, const signed int arg, const signed int von, const signed int bis)
{
	const lua_Integer n = luaL_checkinteger(L, arg);

	if (n < von || n > bis) {
		luaL_error(L, "Wert %d muss zwischen %d und %d liegen", arg, von, bis);
	}
	return (signed int)n;
}

static void nur_im_ereignis(lua_State *L)
{
	if (!mod_von(L)->laeuft || !g_aufruf) luaL_error(L, "dieser Befehl geht nur in einem Ereignis, also in bei(...)");
}

static int held_schade(lua_State *L)
{
	sub_hero_le(hole_held(L, 1), zahl(L, 2, 1, 1000));
	return 0;
}

static int held_heile(lua_State *L)
{
	add_hero_le(hole_held(L, 1), zahl(L, 2, 1, 1000));
	return 0;
}

static int held_gib_ap(lua_State *L)
{
	add_hero_ap(hole_held(L, 1), zahl(L, 2, 1, 10000));
	return 0;
}

static int held_talent(lua_State *L)
{
	lua_pushinteger(L, hole_held(L, 1)->talents[zahl(L, 2, 0, TA__END - 1)]);
	return 1;
}

static int held_probe(lua_State *L)
{
	struct struct_hero *hero = hole_held(L, 1);
	const signed int talent = zahl(L, 2, TA_SCHUSSWAFFEN, TA__END - 1);

	lua_pushboolean(L, test_talent(hero, talent, lua_isnoneornil(L, 3) ? 0 : zahl(L, 3, -50, 50)) > 0);
	return 1;
}

static int held_hat(lua_State *L)
{
	lua_pushboolean(L, inv_slot_of_item(hole_held(L, 1), zahl(L, 2, 1, ITEM_ID__END - 1)) != -1);
	return 1;
}

static const luaL_Reg g_held_befehle[] = {
	{ "schade", held_schade }, { "heile", held_heile }, { "gib_ap", held_gib_ap }, { "talent", held_talent },
	{ "probe", held_probe }, { "hat", held_hat }, { NULL, NULL }
};

static int held_lesen(lua_State *L)
{
	const struct struct_hero *hero = hole_held(L, 1);
	const char *feld = luaL_checkstring(L, 2);
	signed int i;

	for (i = 0; g_held_befehle[i].name; i++) {
		if (!strcmp(feld, g_held_befehle[i].name)) {
			lua_pushcfunction(L, g_held_befehle[i].func);
			return 1;
		}
	}
	for (i = 0; i < 7; i++) {
		if (!strcmp(feld, g_eigenschaft_namen[i])) {
			lua_pushinteger(L, hero->attrib[i].current + hero->attrib[i].mod);
			return 1;
		}
	}

	if (!strcmp(feld, "name")) push_spieltext(L, hero->alias);
	else if (!strcmp(feld, "le")) lua_pushinteger(L, hero->le);
	else if (!strcmp(feld, "le_max")) lua_pushinteger(L, hero->le_max);
	else if (!strcmp(feld, "ae")) lua_pushinteger(L, hero->ae);
	else if (!strcmp(feld, "ae_max")) lua_pushinteger(L, hero->ae_max);
	else if (!strcmp(feld, "ap")) lua_pushinteger(L, hero->ap);
	else if (!strcmp(feld, "stufe")) lua_pushinteger(L, hero->level);
	else return luaL_error(L, "ein Held hat kein Feld \"%s\"", feld);
	return 1;
}

static int held_schreiben(lua_State *L)
{
	return luaL_error(L, "Heldenwerte sind nur lesbar, zum Aendern gibt es heile, schade und gib_ap");
}

/* ---- Befehle ---- */

static int befehl_bei(lua_State *L)
{
	const signed int nr = luaL_checkoption(L, 1, NULL, g_ereignisse);

	luaL_checktype(L, 2, LUA_TFUNCTION);
	if (lua_getfield(L, LUA_REGISTRYINDEX, g_ereignisse[nr]) != LUA_TTABLE) {
		lua_pop(L, 1);
		lua_newtable(L);
		lua_pushvalue(L, -1);
		lua_setfield(L, LUA_REGISTRYINDEX, g_ereignisse[nr]);
	}
	lua_pushvalue(L, 2);
	lua_rawseti(L, -2, (lua_Integer)lua_rawlen(L, -2) + 1);
	return 0;
}

static int befehl_protokoll(lua_State *L)
{
	char zeile[600];

	snprintf(zeile, sizeof(zeile), "SKRIPT     %s: %.500s", mod_von(L)->id, luaL_tolstring(L, 1, NULL));
	dsa_platform_mod_melde(zeile);
	return 0;
}

static void pruefe_dialog(lua_State *L)
{
	nur_im_ereignis(L);
	if (!g_dialog_erlaubt) luaL_error(L, "Textfenster und Gegenstaende gehen nur im Ereignis stadt_schritt");
}

static int befehl_zeige(lua_State *L)
{
	char text[TEXT_GRENZE];

	pruefe_dialog(L);
	text_ins_spiel(luaL_checkstring(L, 1), text, sizeof(text));
	GUI_output(text);
	return 0;
}

static int befehl_frage(lua_State *L)
{
	char text[TEXT_GRENZE];

	pruefe_dialog(L);
	text_ins_spiel(luaL_checkstring(L, 1), text, sizeof(text));
	lua_pushboolean(L, GUI_bool(text));
	return 1;
}

/* waehle(text, {"a", "b"}): Nummer der Antwort oder nil bei Abbruch */
static int befehl_waehle(lua_State *L)
{
	char text[TEXT_GRENZE];
	char antwort[6][60];
	signed int i;
	signed int anzahl;

	pruefe_dialog(L);
	text_ins_spiel(luaL_checkstring(L, 1), text, sizeof(text));
	luaL_checktype(L, 2, LUA_TTABLE);
	anzahl = (signed int)lua_rawlen(L, 2);
	if (anzahl < 2 || anzahl > 6) return luaL_error(L, "waehle braucht 2 bis 6 Antworten");

	for (i = 0; i < anzahl; i++) {
		lua_rawgeti(L, 2, i + 1);
		if (!lua_isstring(L, -1)) return luaL_error(L, "Antwort %d ist kein Text", i + 1);
		text_ins_spiel(lua_tostring(L, -1), antwort[i], sizeof(antwort[i]));
		lua_pop(L, 1);
	}
	i = GUI_radio(text, (signed char)anzahl, antwort[0], antwort[1], antwort[2], antwort[3], antwort[4], antwort[5]);
	if (i < 1) lua_pushnil(L);
	else lua_pushinteger(L, i);
	return 1;
}

static int befehl_wuerfel(lua_State *L)
{
	nur_im_ereignis(L);
	lua_pushinteger(L, random_schick(zahl(L, 1, 1, 30000)));
	return 1;
}

static int befehl_gruppe(lua_State *L)
{
	signed int i;
	signed int n = 0;

	nur_im_ereignis(L);
	lua_newtable(L);
	for (i = 0; i <= 6; i++) {
		const struct struct_hero *hero = get_hero(i);

		if (hero->typus && (hero->group_id == gs_active_group_id) && !hero->flags.dead) {
			push_held(L, i);
			lua_rawseti(L, -2, ++n);
		}
	}
	return 1;
}

static int befehl_geld(lua_State *L)
{
	nur_im_ereignis(L);
	lua_pushinteger(L, get_party_money());
	return 1;
}

static int befehl_gib_geld(lua_State *L)
{
	nur_im_ereignis(L);
	add_party_money(zahl(L, 1, -1000000, 1000000));
	return 0;
}

static int befehl_gib_gegenstand(lua_State *L)
{
	signed int nr;

	pruefe_dialog(L);
	nr = zahl(L, 1, 1, ITEM_ID__END - 1);
	lua_pushinteger(L, give_new_item_to_group(nr, 1, lua_isnoneornil(L, 2) ? 1 : zahl(L, 2, 1, 99)));
	return 1;
}

static void setze_zahl(lua_State *L, const char *name, const lua_Integer wert)
{
	lua_pushinteger(L, wert);
	lua_setfield(L, -2, name);
}

static int befehl_ort(lua_State *L)
{
	nur_im_ereignis(L);
	lua_newtable(L);
	setze_zahl(L, "stadt", gs_town_id);
	setze_zahl(L, "dungeon", gs_dungeon_id);
	setze_zahl(L, "x", gs_x);
	setze_zahl(L, "y", gs_y);
	setze_zahl(L, "jahr", gs_year);
	setze_zahl(L, "monat", gs_month);
	setze_zahl(L, "tag", gs_day_of_month);
	setze_zahl(L, "stunde", gs_day_timer / HOURS(1));
	return 1;
}

static const char *feld_text(lua_State *L, const char *name)
{
	const char *text;

	/* der Text gehoert zur Tabelle, sie haelt ihn am Leben */
	text = (lua_getfield(L, 1, name) == LUA_TNIL) ? NULL : luaL_checkstring(L, -1);
	lua_pop(L, 1);
	return text;
}

/* journal{ auftrag = "...", id = "...", text = "...", quelle = "...", ort = "..." }: true, wenn der Hinweis neu ist */
static int befehl_journal(lua_State *L)
{
	const char *id;

	nur_im_ereignis(L);
	luaL_checktype(L, 1, LUA_TTABLE);
	id = feld_text(L, "id");
	if (!id || !id[0] || strpbrk(id, "\t\r\n ")) return luaL_error(L, "journal braucht id = \"kurzer_name\" ohne Leerzeichen");
	lua_pushboolean(L, dsa_platform_journal_eintrag(mod_von(L)->id, id, feld_text(L, "auftrag"), feld_text(L, "text"),
		feld_text(L, "quelle"), feld_text(L, "ort")));
	return 1;
}

static int befehl_journal_erledigt(lua_State *L)
{
	nur_im_ereignis(L);
	lua_pushboolean(L, dsa_platform_journal_erledigt(mod_von(L)->id, luaL_checkstring(L, 1)));
	return 1;
}

static const luaL_Reg g_befehle[] = {
	{ "bei", befehl_bei }, { "protokoll", befehl_protokoll }, { "print", befehl_protokoll }, { "zeige", befehl_zeige },
	{ "frage", befehl_frage }, { "waehle", befehl_waehle }, { "wuerfel", befehl_wuerfel }, { "gruppe", befehl_gruppe },
	{ "geld", befehl_geld }, { "gib_geld", befehl_gib_geld }, { "gib_gegenstand", befehl_gib_gegenstand },
	{ "ort", befehl_ort }, { "journal", befehl_journal }, { "journal_erledigt", befehl_journal_erledigt }, { NULL, NULL }
};

/* ---- Laden der Skripte ---- */

static int richte_ein(lua_State *L)
{
	static const luaL_Reg bibliotheken[] = {
		{ "_G", luaopen_base }, { "string", luaopen_string }, { "table", luaopen_table }, { "math", luaopen_math },
		{ "utf8", luaopen_utf8 }, { NULL, NULL }
	};
	static const char *const weg[] = { "dofile", "loadfile", "load", "collectgarbage", NULL };
	signed int i;

	for (i = 0; bibliotheken[i].name; i++) {
		luaL_requiref(L, bibliotheken[i].name, bibliotheken[i].func, 1);
		lua_pop(L, 1);
	}
	for (i = 0; weg[i]; i++) {
		lua_pushnil(L);
		lua_setglobal(L, weg[i]);
	}
	/* Zufall nur ueber wuerfel(), also mit den Zufallszahlen des Spiels */
	lua_getglobal(L, "math");
	lua_pushnil(L);
	lua_setfield(L, -2, "random");
	lua_pushnil(L);
	lua_setfield(L, -2, "randomseed");
	lua_pop(L, 1);
	lua_getglobal(L, "string");
	lua_pushnil(L);
	lua_setfield(L, -2, "dump");
	lua_pop(L, 1);

	luaL_newmetatable(L, HELD_TYP);
	lua_pushcfunction(L, held_lesen);
	lua_setfield(L, -2, "__index");
	lua_pushcfunction(L, held_schreiben);
	lua_setfield(L, -2, "__newindex");
	lua_pushliteral(L, "Held");
	lua_setfield(L, -2, "__metatable");
	lua_pop(L, 1);

	for (i = 0; g_befehle[i].name; i++) lua_register(L, g_befehle[i].name, g_befehle[i].func);

	lua_newtable(L);
	for (i = 0; i < TA__END; i++) setze_zahl(L, g_talent_namen[i], i);
	lua_setglobal(L, "TALENT");

	lua_newtable(L);
	for (i = 0; i < 7; i++) setze_zahl(L, g_eigenschaft_namen[i], i);
	lua_setglobal(L, "EIGENSCHAFT");

	/* Die Tabelle steht auch in der Registry, damit sie gefunden wird, wenn ein Skript die Variable ueberschreibt */
	lua_newtable(L);
	lua_pushvalue(L, -1);
	lua_setfield(L, LUA_REGISTRYINDEX, "speicher");
	lua_setglobal(L, "speicher");
	return 0;
}

static char *lies_ganz(const char *pfad, size_t *laenge)
{
	FILE *f = fopen(pfad, "rb");
	char *daten = NULL;
	long n;

	*laenge = 0;
#if !defined(_WIN32)
	/* Das Spiel nennt seine Dateien mal gross, mal klein */
	if (!f) {
		const signed int handle = dsa_platform_open_ci(pfad, O_RDONLY, 0);

		if (handle != -1) f = fdopen(handle, "rb");
	}
#endif
	if (!f) return NULL;
	if (!fseek(f, 0, SEEK_END) && ((n = ftell(f)) >= 0) && (n < 8 * 1024 * 1024) && !fseek(f, 0, SEEK_SET) &&
		((daten = (char*)malloc(n + 1)) != NULL))
	{
		*laenge = fread(daten, 1, n, f);
		daten[*laenge] = '\0';
	}
	fclose(f);
	return daten;
}

static void lade_skript(struct lua_mod *m, const char *pfad)
{
	size_t laenge;
	char *text = lies_ganz(pfad, &laenge);
	const char *start = text;
	signed int ergebnis;

	if (!text) {
		m->aus = 1;
		return;
	}
	if (!strncmp(text, "\xEF\xBB\xBF", 3)) {
		start += 3;
		laenge -= 3;
	}
	/* "t": nur Quelltext, kein Bytecode (der koennte Lua zum Absturz bringen) */
	ergebnis = luaL_loadbufferx(m->L, start, laenge, "=skript.lua", "t");
	free(text);

	if (ergebnis) {
		/* der Fehlertext liegt oben, rufe() meldet ihn ueber error() */
		lua_getglobal(m->L, "error");
		lua_insert(m->L, -2);
		lua_pushinteger(m->L, 0);
		rufe(m, 2, 0);
	} else if (rufe(m, 0, 0)) {
		char zeile[100];

		snprintf(zeile, sizeof(zeile), "SKRIPT     %s: skript.lua geladen", m->id);
		dsa_platform_mod_melde(zeile);
	}
}

static signed int bereit(void)
{
	const char *id;
	const char *pfad;
	signed int i;

	if (g_lua_anzahl >= 0) return g_lua_anzahl;

	g_lua_anzahl = 0;
	for (i = 0; (g_lua_anzahl < MAX_LUA_MODS) && dsa_platform_mod_skript(i, &id, &pfad); i++) {
		struct lua_mod *m = &g_lua_mods[g_lua_anzahl];

		snprintf(m->id, sizeof(m->id), "%s", id);
		if ((m->L = lua_newstate(lua_speicher, m)) == NULL) continue;
		*(struct lua_mod**)lua_getextraspace(m->L) = m;
		g_lua_anzahl++;

		lua_pushcfunction(m->L, richte_ein);
		if (rufe(m, 0, 0)) lade_skript(m, pfad);
	}
	return g_lua_anzahl;
}

/* ---- Ereignisse ---- */

/* Ruft alle Funktionen zu einem Ereignis auf, die unterste Mod zuerst. Gibt eine Funktion eine Zahl zurueck, gilt sie
 * ab dann als neuer Wert, die oberste Mod hat also das letzte Wort.
 * platz = Held oder -1, zusatz = weiterer Wert fuer das Skript oder NULL, wert = NULL, wenn das Ereignis keinen hat */
static void ereignis(const char *name, const signed int platz, const signed int *zusatz, int32_t *wert, const int32_t von, const int32_t bis)
{
	static unsigned int zaehler;
	const unsigned int aufruf_bak = g_aufruf;
	const signed int dialog_bak = g_dialog_erlaubt;
	signed int i;

	if (!bereit()) return;

	if (!++zaehler) zaehler = 1;
	g_aufruf = zaehler;
	/* auch fuer ein Ereignis, das mitten in einem anderen ausgeloest wird */
	g_dialog_erlaubt = !strcmp(name, "stadt_schritt");

	for (i = 0; i < g_lua_anzahl; i++) {
		struct lua_mod *m = &g_lua_mods[i];
		lua_State *L = m->L;
		signed int nr;
		signed int werte;

		if (m->aus || m->laeuft) continue;

		if (lua_getfield(L, LUA_REGISTRYINDEX, name) == LUA_TTABLE) {

			for (nr = 1; !m->aus && (lua_rawgeti(L, -1, nr) == LUA_TFUNCTION); nr++) {
				werte = 0;
				if (platz >= 0) { push_held(L, platz); werte++; }
				if (zusatz) { lua_pushinteger(L, *zusatz); werte++; }
				if (wert) { lua_pushinteger(L, *wert); werte++; }

				if (!rufe(m, werte, 1)) {
					lua_pushnil(L);
					break;
				}
				if (wert && !lua_isnil(L, -1)) {
					signed int ist_zahl;
					const lua_Integer neu = lua_tointegerx(L, -1, &ist_zahl);

					if (ist_zahl) {
						*wert = (int32_t)(neu < von ? von : (neu > bis ? bis : neu));
					} else {
						char zeile[160];

						snprintf(zeile, sizeof(zeile), "FEHLER     %s: %s muss eine ganze Zahl oder nichts zurueckgeben", m->id, name);
						dsa_platform_mod_melde(zeile);
					}
				}
				lua_pop(L, 1);
			}
			lua_pop(L, 1);
		}
		lua_pop(L, 1);
	}
	g_aufruf = aufruf_bak;
	g_dialog_erlaubt = dialog_bak;
}

static signed int probe(const char *name, const struct struct_hero *hero, const signed int worauf, const signed int zuschlag)
{
	const signed int platz = bereit() ? held_platz(hero) : -1;
	int32_t wert = zuschlag;

	/* -100 bis 100: der Zuschlag muss auch nach Abzug des Talentwerts noch in ein signed char passen */
	if (platz >= 0) ereignis(name, platz, &worauf, &wert, -100, 100);
	return wert;
}

int dsa_lua_talentprobe(const struct struct_hero *hero, int talent, int zuschlag)
{
	return probe("talentprobe", hero, talent, zuschlag);
}

int dsa_lua_eigenschaftsprobe(const struct struct_hero *hero, int eigenschaft, int zuschlag)
{
	return probe("eigenschaftsprobe", hero, eigenschaft, zuschlag);
}

int dsa_lua_zauberprobe(const struct struct_hero *hero, int zauber, int zuschlag)
{
	return probe("zauberprobe", hero, zauber, zuschlag);
}

int dsa_lua_gegner_schaden(int monster, int le)
{
	int32_t wert = le;

	ereignis("gegner_schaden", -1, &monster, &wert, 0, 30000);
	return wert;
}

int dsa_lua_schaden(struct struct_hero *hero, int le)
{
	const signed int platz = bereit() ? held_platz(hero) : -1;
	int32_t wert = le;

	if (platz >= 0) ereignis("held_schaden", platz, NULL, &wert, 0, 30000);
	return wert;
}

int32_t dsa_lua_ap(struct struct_hero *hero, int32_t ap)
{
	const signed int platz = bereit() ? held_platz(hero) : -1;

	if (platz >= 0) ereignis("abenteuerpunkte", platz, NULL, &ap, 0, 100000);
	return ap;
}

void dsa_lua_stadt_schritt(void)
{
	if (!bereit()) return;

	if (g_fehler_mod[0]) {
		char text[200];
		char id[60];

		text_ins_spiel(g_fehler_mod, id, sizeof(id));
		snprintf(text, sizeof(text), "DIE MOD %s HAT EINEN FEHLER UND WURDE ABGESCHALTET.@DER GRUND STEHT IN PROTOKOLL.TXT.", id);
		g_fehler_mod[0] = '\0';
		GUI_output(text);
	}

	ereignis("stadt_schritt", -1, NULL, NULL, 0, 0);
}

/* ---- Spielstand: NAME.MOD neben NAME.GAM ----
 * Zeile 1: DSA-MOD 1 <Pruefsumme von NAME.GAM>, danach je Zeile: id, Schluessel, Wert (mit Tabulator getrennt).
 * Schluessel und Wert beginnen mit der Art: s Text, i ganze Zahl, n Kommazahl, b Wahrheitswert.
 * Passt die Pruefsumme nicht (NAME.GAM kam aus einer Fassung ohne Lua), wird die Datei nicht benutzt. */

static void mod_datei(char *aus, const size_t platz, const char *gam_datei)
{
	const size_t n = strlen(gam_datei);

	snprintf(aus, platz, "%.*s.MOD", (int)(n > 4 ? n - 4 : n), gam_datei);
}

static uint32_t pruefsumme(const char *pfad)
{
	size_t laenge;
	size_t i;
	uint32_t summe = 2166136261u;	/* FNV-1a */
	char *daten = lies_ganz(pfad, &laenge);

	if (!daten) return 0;
	for (i = 0; i < laenge; i++) summe = (summe ^ (unsigned char)daten[i]) * 16777619u;
	free(daten);
	return summe;
}

static void schreibe_wert(FILE *f, lua_State *L, const signed int idx)
{
	if (lua_type(L, idx) == LUA_TBOOLEAN) {
		fprintf(f, "\tb%d", lua_toboolean(L, idx));
	} else if (lua_type(L, idx) == LUA_TSTRING) {
		size_t n;
		const char *s = lua_tolstring(L, idx, &n);

		fputs("\ts", f);
		for (; n; n--, s++) {
			if ((unsigned char)*s < 0x20 || *s == '\\') fprintf(f, "\\%02x", (unsigned char)*s);
			else fputc(*s, f);
		}
	} else if (lua_isinteger(L, idx)) {
		fprintf(f, "\ti%s", lua_pushfstring(L, "%I", (LUAI_UACINT)lua_tointeger(L, idx)));
		lua_pop(L, 1);
	} else {
		fprintf(f, "\tn%.17g", (double)lua_tonumber(L, idx));
	}
}

static signed int speicherbar(lua_State *L, const signed int idx, const signed int schluessel)
{
	const signed int art = lua_type(L, idx);

	if (art == LUA_TSTRING) return 1;
	if (art == LUA_TNUMBER) return !schluessel || lua_isinteger(L, idx);
	return (art == LUA_TBOOLEAN) && !schluessel;
}

/* Lua-Funktion, damit auch ein Speichermangel nur die Mod trifft. Wert 1: FILE* */
static int schreibe_speicher(lua_State *L)
{
	FILE *f = (FILE*)lua_touserdata(L, 1);

	lua_getfield(L, LUA_REGISTRYINDEX, "speicher");
	lua_pushnil(L);
	while (lua_next(L, 2)) {
		if (speicherbar(L, 3, 1) && speicherbar(L, 4, 0)) {
			fputs(mod_von(L)->id, f);
			schreibe_wert(f, L, 3);
			schreibe_wert(f, L, 4);
			fputc('\n', f);
		} else {
			char zeile[160];

			snprintf(zeile, sizeof(zeile), "FEHLER     %s: speicher kann nur Texte, Zahlen und wahr/falsch behalten", mod_von(L)->id);
			dsa_platform_mod_melde(zeile);
		}
		lua_pop(L, 1);
	}
	return 0;
}

static void lies_wert(lua_State *L, char *s)
{
	const char art = *s++;

	if (art == 'i') {
		lua_pushinteger(L, (lua_Integer)strtoll(s, NULL, 10));
	} else if (art == 'n') {
		lua_pushnumber(L, strtod(s, NULL));
	} else if (art == 'b') {
		lua_pushboolean(L, *s == '1');
	} else {
		char *aus = s;
		char *ein = s;

		while (*ein) {
			if (ein[0] == '\\' && ein[1] && ein[2]) {
				const char hex[3] = { ein[1], ein[2], '\0' };

				*aus++ = (char)strtol(hex, NULL, 16);
				ein += 3;
			} else {
				*aus++ = *ein++;
			}
		}
		lua_pushlstring(L, s, aus - s);
	}
}

/* Wert 1: Schluessel, Wert 2: Wert (beide als char*), ohne Werte: Tabelle leeren */
static int lies_speicher(lua_State *L)
{
	lua_settop(L, 2);
	lua_getfield(L, LUA_REGISTRYINDEX, "speicher");
	if (lua_isnil(L, 1)) {
		lua_pushnil(L);
		while (lua_next(L, 3)) {
			lua_pop(L, 1);
			lua_pushvalue(L, -1);
			lua_pushnil(L);
			lua_rawset(L, 3);
		}
	} else {
		lies_wert(L, (char*)lua_touserdata(L, 1));
		lies_wert(L, (char*)lua_touserdata(L, 2));
		lua_rawset(L, 3);
	}
	return 0;
}

static struct lua_mod *finde_mod(const char *id)
{
	signed int i;

	for (i = 0; i < g_lua_anzahl; i++) {
		if (!strcmp(g_lua_mods[i].id, id)) return &g_lua_mods[i];
	}
	return NULL;
}

void dsa_lua_gespeichert(const char *gam_datei)
{
	char pfad[80];
	FILE *f;
	long kopf;
	signed int i;

	bereit();
	mod_datei(pfad, sizeof(pfad), gam_datei);

	if (!g_lua_anzahl && !g_fremde_zeilen) {
		/* eine alte Datei desselben Namens passt nicht mehr */
		remove(pfad);
		return;
	}
	if ((f = fopen(pfad, "wb")) == NULL) return;

	fprintf(f, "DSA-MOD 1 %08x\n", (unsigned int)pruefsumme(gam_datei));
	kopf = ftell(f);
	for (i = 0; i < g_lua_anzahl; i++) {
		struct lua_mod *m = &g_lua_mods[i];

		lua_pushcfunction(m->L, schreibe_speicher);
		lua_pushlightuserdata(m->L, f);
		rufe(m, 1, 0);
	}
	if (g_fremde_zeilen) fputs(g_fremde_zeilen, f);
	i = (ftell(f) == kopf);
	fclose(f);
	if (i) remove(pfad);
}

void dsa_lua_geladen(const char *gam_datei)
{
	char pfad[80];
	char *daten;
	char *zeile;
	size_t laenge;
	size_t fremd = 0;
	unsigned int summe;
	signed int i;

	bereit();
	free(g_fremde_zeilen);
	g_fremde_zeilen = NULL;

	for (i = 0; i < g_lua_anzahl; i++) {
		lua_pushcfunction(g_lua_mods[i].L, lies_speicher);
		rufe(&g_lua_mods[i], 0, 0);
	}

	mod_datei(pfad, sizeof(pfad), gam_datei);
	if ((daten = lies_ganz(pfad, &laenge)) == NULL) return;

	if ((sscanf(daten, "DSA-MOD 1 %8x", &summe) != 1) ||
		!summe || (summe != pruefsumme(gam_datei)))
	{
		dsa_platform_mod_melde("SPEICHER   Mod-Daten passen nicht zum Spielstand und werden nicht benutzt");
		free(daten);
		return;
	}
	g_fremde_zeilen = (char*)calloc(laenge + 1, 1);

	zeile = strchr(daten, '\n');
	while (zeile && *++zeile) {
		char *ende = strchr(zeile, '\n');
		char *schluessel;
		char *wert;
		struct lua_mod *m;

		if (!ende) break;	/* abgeschnittene Zeile */
		*ende = '\0';

		if ((schluessel = strchr(zeile, '\t')) && (wert = strchr(schluessel + 1, '\t'))) {
			*schluessel = '\0';
			if ((m = finde_mod(zeile)) != NULL) {
				*wert = '\0';
				lua_pushcfunction(m->L, lies_speicher);
				lua_pushlightuserdata(m->L, schluessel + 1);
				lua_pushlightuserdata(m->L, wert + 1);
				rufe(m, 2, 0);
			} else if (g_fremde_zeilen) {
				*schluessel = '\t';
				fremd += sprintf(g_fremde_zeilen + fremd, "%s\n", zeile);
			}
		}
		zeile = ende;
	}
	free(daten);
	if (!fremd) {
		free(g_fremde_zeilen);
		g_fremde_zeilen = NULL;
	}
}

#endif
