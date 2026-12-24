/*
 * Extra "Unpassende Menuepunkte ausblenden" (DSA_EXTRA_MENUE_AUFRAEUMEN) fuer das Rechtsklick-Menue beim Helden.
 * Wird nur von seg048.c eingebunden, nach den Kopfdateien des Spiels.
 */
#ifndef EXTRA_MENUE_AUFRAEUMEN_H
#define EXTRA_MENUE_AUFRAEUMEN_H

#include <stdarg.h>
#include <string.h>

/* Menuepunkte, die wegfallen koennen */
enum {
	MENUEPUNKT_NAME       = 1,
	MENUEPUNKT_BENUTZEN   = 2,
	MENUEPUNKT_WEGWERFEN  = 4,
	MENUEPUNKT_TALENT     = 8,
	MENUEPUNKT_ZAUBERN    = 16,
	MENUEPUNKT_ZAUBERFERT = 32
};

/* 1, wenn das Extra an ist und der gewaehlte Gegenstand ueber das Menue gegessen oder getrunken wird */
static signed int menue_verzehren(const struct struct_hero *hero)
{
	const struct item_stats *item_desc = &g_itemsdat[hero->inventory[g_statuspage_sel_slot].item_id];

	return dsa_platform_extra_aktiv("DSA_EXTRA_MENUE_AUFRAEUMEN") && item_desc->flags.nutrition && !item_desc->flags.usable;
}

/* Liefert die Punkte, die beim gezeigten Helden gerade nichts bewirken; ohne das Extra keine */
static signed int menue_unpassend(const struct struct_hero *hero, const struct struct_hero *owner, const signed int ohne_auswahl)
{
	const signed int item_id = hero->inventory[g_statuspage_sel_slot].item_id;
	const struct item_stats *item_desc = &g_itemsdat[item_id];
	signed int weg = MENUEPUNKT_ZAUBERN;
	signed int i;

	if (!dsa_platform_extra_aktiv("DSA_EXTRA_MENUE_AUFRAEUMEN")) {
		return 0;
	}

	if (hero->npc_id != 0) weg |= MENUEPUNKT_NAME;
	if (hero->typus < HERO_TYPE_HEXE) weg |= MENUEPUNKT_ZAUBERFERT;
	if (!check_hero(hero)) weg |= MENUEPUNKT_TALENT | MENUEPUNKT_BENUTZEN;

	if ((owner != hero) || (item_id == ITEM_ID_NONE) || ohne_auswahl) {
		/* Weitergabe an einen anderen Helden, leeres Feld oder nichts ausgewaehlt */
		weg |= MENUEPUNKT_BENUTZEN | MENUEPUNKT_WEGWERFEN;
	} else if (!item_desc->flags.nutrition && (!item_desc->flags.usable ||
			(!item_desc->flags.herb_potion && (item_desc->item_type_stats_id >= USABLE_ITEM_STATS_ID__END))))
	{
		weg |= MENUEPUNKT_BENUTZEN;
	}

	/* ZAUBER SPRECHEN fragt nach dem Helden, es genuegt also ein Zauberkundiger in der Gruppe */
	for (i = 0; i < 7; i++) {
		const struct struct_hero *held = get_hero(i);

		if ((held->typus >= HERO_TYPE_HEXE) && (held->group_id == gs_active_group_id) && check_hero(held)) {
			weg &= ~MENUEPUNKT_ZAUBERN;
		}
	}

	return weg;
}

/* Wie GUI_radio() ohne Ueberschrift, laesst aber die Punkte in weg aus. Vor jedem Text steht sein MENUEPUNKT_ oder 0.
 * Der Rueckgabewert zaehlt die ausgelassenen Punkte mit. */
static signed int menue_radio(const signed int weg, const signed int options, ...)
{
	char *text[10];
	signed int nummer[10];
	signed int anzahl = 0;
	signed int answer;
	signed int i;
	va_list arguments;

	memset(text, 0, sizeof(text));

	va_start(arguments, options);
	for (i = 1; i <= options; i++) {
		const signed int punkt = va_arg(arguments, signed int);
		char *zeile = va_arg(arguments, char*);

		if (!(weg & punkt)) {
			text[anzahl] = zeile;
			nummer[anzahl++] = i;
		}
	}
	va_end(arguments);

	answer = GUI_radio(NULL, anzahl, text[0], text[1], text[2], text[3], text[4], text[5], text[6], text[7], text[8], text[9]);

	return (answer > 0) ? nummer[answer - 1] : answer;
}

#endif /* EXTRA_MENUE_AUFRAEUMEN_H */
