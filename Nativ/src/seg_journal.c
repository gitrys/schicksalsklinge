/*
 * seg_journal - Spielzustand fuer das Journal-Fenster (Extra des nativen Ports, DSA_EXTRA_JOURNAL=1)
 *
 * Inhalt:    journal_merker() findet eine Variable des Spielstands ueber ihren Namen (alle aus datseg_status.h, ohne das
 *            "gs_" davor), journal_lage() nennt Datum und Ort, journal_hat() sucht einen Gegenstand in der Gruppe.
 * Aufrufer:  dsa_journal.h (Plattform). Was wo eingetragen wird, steht in mods/<id>/journal.txt.
 * Besonders: Liest nur. Das Journal veraendert weder den Spielzustand noch NAME.GAM.
 */
#include <string.h>

#include "v302de.h"
#include "common.h"

#include "seg002.h"
#include "seg007.h"

#include "dsa_platform.h"

#ifndef STATUS_DECLARED
#define STATUS_VAR(off, len, var)
#define STATUS_DUMMY(off, len, var)
#define STATUS_PTR(off, len, var)
#define STATUS_SKIP(off, len, var)
#include "datseg_status.h"
#undef STATUS_VAR
#undef STATUS_DUMMY
#undef STATUS_PTR
#undef STATUS_SKIP
#endif

/* Groesse eines Elements: bei Feldern das erste, sonst die ganze Variable */
#define ELEMENT(var) sizeof(*__builtin_choose_expr(__builtin_classify_type(var) == __builtin_classify_type((char*)0), (var), &(var)))

static const struct {
	const char *name;
	const void *ort;
	uint16_t laenge;
	uint16_t element;
} g_journal_merker[] = {
#define STATUS_VAR(off, len, var) { #var, &(var), (len), ELEMENT(var) },
#define STATUS_DUMMY(off, len, var)
#define STATUS_PTR(off, len, var)
#define STATUS_SKIP(off, len, var)
#include "datseg_status.h"
#undef STATUS_VAR
#undef STATUS_DUMMY
#undef STATUS_PTR
#undef STATUS_SKIP
};

/* 1 und der Wert, 0 = diese Variable (oder das Feld nr) gibt es nicht. nr = 0 bei einfachen Variablen */
int journal_merker(const char *name, const int nr, int *wert)
{
	unsigned int i;

	for (i = 0; i < sizeof(g_journal_merker) / sizeof(g_journal_merker[0]); i++) {
		const char *var = g_journal_merker[i].name;
		const unsigned int element = g_journal_merker[i].element;

		if (strncmp(var, "gs_", 3) || strcmp(var + 3, name)) continue;
		if ((nr < 0) || ((nr + 1) * element > g_journal_merker[i].laenge)) return 0;

		if (element == 1) {
			*wert = ((const uint8_t*)g_journal_merker[i].ort)[nr];
		} else if (element == 2) {
			int16_t w;

			memcpy(&w, (const char*)g_journal_merker[i].ort + 2 * nr, 2);
			*wert = w;
		} else if (element == 4) {
			int32_t w;

			memcpy(&w, (const char*)g_journal_merker[i].ort + 4 * nr, 4);
			*wert = w;
		} else {
			return 0;
		}
		return 1;
	}
	return 0;
}

/* In den namenlosen Tagen ist monat 13 und tag negativ (-5 bis -1). ort: Name in Grossbuchstaben oder "" */
void journal_lage(int *tag, int *monat, int *jahr, const char **ort, int *dungeon)
{
	*tag = (signed char)gs_day_of_month;
	*monat = (unsigned char)gs_month;
	*jahr = (unsigned char)gs_year;
	*dungeon = gs_dungeon_id;
	*ort = gs_town_id ? get_ttx(235 + gs_town_id) : "";
}

int journal_hat(const int gegenstand)
{
	return get_first_hero_with_item(gegenstand) != -1;
}
