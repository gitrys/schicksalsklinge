/*
 * seg100 - Zauber-Handler 2/3: Hellsicht, Illusion, Kampf, Verstaendigung
 *
 * Inhalt:    spell_*()-Handler fuer Eigenschaften seid gelesen, Exposami, Odem
 *            Arcanum, Penetrizzel, Chamaelioni, Duplicatus, Hexenknoten, Blitz,
 *            Ecliptifactus, Eisenrost, Fulminictus, Ignifaxius, Plumbumbarum,
 *            Radau, Saft Kraft Monstermacht und Scharfes Auge; einige Sprueche
 *            sind leer. Wirkung, Meldung und Kosten wie in seg099.
 * Aufrufer:  use_spell() (seg098) ueber g_spell_handlers.
 * Daten:     g_hexenknoten_gfx_buf: Grafik der Hexenknoten-Barriere im
 *            Kampfobjektpuffer (nur beim ersten Wirken geladen).
 * Besonders: spell_hexenknoten(): der Puffer wird nie zurueckgesetzt, ab dem
 *            zweiten Wirken (auch in spaeteren Kaempfen) stimmen Breite, Hoehe
 *            und Grafik nicht. spell_exposami() vergleicht mit einem nicht
 *            beschriebenen Tabelleneintrag. Schadensanzeige von "Eigenschaften
 *            seid gelesen" nur 80 % (Original-Bug 63).
 *
 * Uebersetzen: BCC.EXE -mlarge -O- -c -1 -Yo seg100.c
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "v302de.h"
#include "common.h"

#include "seg002.h"
#include "seg006.h"
#include "seg007.h"
#include "seg039.h"
#include "seg096.h"
#include "seg097.h"
#include "seg098.h"
#include "seg099.h"
#include "seg105.h"

static unsigned char *g_hexenknoten_gfx_buf = NULL; // ds:0xacc8; /* wird nur in spell_hexenknoten() gesetzt und nie wieder auf NULL, auch nicht bei Kampfende */

/* Clairvoyance / Hellsicht */

void spell_eigenschaften(void)
{
	dsa_trace_enter(888, "seg100:spell_eigenschaften");
	signed int min;
	signed int max;

	g_spelltarget_e = &g_enemy_sheets[get_spelluser()->target_object_id - 10];

	damage_range_template(g_spelltarget_e->dam1, &min, &max);

#if !FIX_0202
	/* Fix 202 (FIX_0202 = 1 laesst die Kuerzung weg): Nahkampfschaden ungekuerzt anzeigen */
	/* Original-Bug 63:
	 * When casting the spell "Eigenschaften seid gelesen", the displayed damage range is only 80% of the true numbers.
	 *
	 * Background: Apparently, late in the development process, a decision was made to make the fights easier.
	 * One adjustment is that the heroes now take only 80% of the damage from enemy ranged attacks.
	 * Probably, the damage from enemy melee attacks was also supposed to be reduced in the same way, but this was apparently forgotten.
	 * In the damage display of the spell "Eigenschaften seid gelesen", however, the value was still reduced to 80%.
	 *
	 * See also Feature mod 1.
	 */
	min = min * 8 / 10;
	max = max * 8 / 10;
#endif

	sprintf(g_dtp2, get_tx(25), GUI_name_base_form(g_monnames_index[g_spelltarget_e->monster_id]), /* "%s@STUFE %d@@AT %d PA %d RS %d@@%d ATTACKE%s@TP %d-%d@@LE %d/%d AE..." */
          g_spelltarget_e->level,	/* Level */
          g_spelltarget_e->at,		/* AT */
          g_spelltarget_e->pa,		/* PA */
          g_spelltarget_e->rs,		/* RS */
          g_spelltarget_e->attacks,	/* Attacks */
          (g_spelltarget_e->attacks > 1) ? get_tx(26) : get_tx(27), /* "N" */
          min,				/* TPmin */
          max,				/* TPmax */
          g_spelltarget_e->le,		/* LE */
          g_spelltarget_e->le_orig,	/* LEmax */
          g_spelltarget_e->ae,		/* AE */
          g_spelltarget_e->ae_orig);	/* AEmax */
	/* Incomplete list of properties not displayed:
	 * Damage from ranged attacks (throw, missile) and from 2nd melee attack
	 * MR
	 */
}

void spell_exposami(void)
{
	dsa_trace_enter(889, "seg100:spell_exposami");
	signed int j;
	signed int id;
	signed int found;
	int arr[20][2]; /* je Monstertyp: [0] = monster_id, [1] = Anzahl; nicht initialisiert */

	signed int i;
	signed int count;

	count = 0;

	for (i = 0; i < g_nr_of_enemies; i++) {

		/* nur Gegner, die erst in einer spaeteren Runde erscheinen */
		if (g_current_fight->enemies[i].round_appear) {

			id = g_current_fight->enemies[i].monster_id;

			found = 0;

			/* Original-Fehler: '<=' liest auch arr[count], der noch nicht beschrieben ist.
			 * Steht dort zufaellig dieselbe monster_id, wird der Muell hochgezaehlt und
			 * der Monstertyp fehlt in der Liste. Richtig waere '<'. */
#if FIX_0203
			/* Fix 203: nur beschriebene Eintraege vergleichen */
			for (j = 0; j < count; j++) {
#else
			for (j = 0; j <= count; j++) {
#endif
				if (arr[j][0] == id) {
					/* found an entry with this id */
					arr[j][1]++;
					found = 1;
					break;
				}
			}

			/* create a new entry */
			if (found == 0) {
				arr[count][0] = id;
				arr[count][1] = 1;
				count++;
			}
		}
	}


	if (count) {
		/* Intro text */
		strcpy(g_dtp2, get_tx(31)); /* "FOLGENDE MONSTER SIND AUF DEM WEG ZUM KAMPFSZENARIO:@@" */

		for (i = 0; count - 1 > i; i++) {
			sprintf(g_text_output_buf, get_tx(33),		/* "%d %s" */
				arr[i][1],
				(char*)(uint8_t*)GUI_name_inflect_with_article(
					((arr[i][1] > 1) ? INFLECT_PLURAL : INFLECT_SINGULAR)
						+ (INFLECT_OMIT_ARTICLE | INFLECT_1ST_CASE),
					arr[i][0],
					INFLECT_NAME_TYPE_MONSTER
				)
			);
			strcat(g_dtp2, g_text_output_buf);

			if (count - 2 > i) {
				strcat(g_dtp2, get_tx(28));		/* "," */
			}
		}

		if (count > 1) {
			strcat(g_dtp2, get_tx(29)); /* "UND@" */		/* "AND" */
		}

		sprintf(g_text_output_buf, get_tx(33), /* "%d %s" */
			arr[count - 1][1],	/* TODO: this field access produces other code */
			(char*)(uint8_t*)GUI_name_inflect_with_article(
				((arr[count - 1][1] > 1) ? 4 : INFLECT_SINGULAR) // TODO: '4' should be 'INFLECT_PLURAL'. but this breaks binary equivalence :(
					+ (INFLECT_OMIT_ARTICLE | INFLECT_1ST_CASE),
				arr[count - 1][0],
				INFLECT_NAME_TYPE_MONSTER
			)
		);

		strcat(g_dtp2, g_text_output_buf);

		strcat(g_dtp2, get_tx(30));			/* "." */
	} else {
		/* no more hidden enemies */
		strcpy(g_dtp2, get_tx(32)); /* "KEINE WEITEREN MONSTER MEHR IN SICHT!" */
	}
}

void spell_odem_arcanum(void)
{
	dsa_trace_enter(890, "seg100:spell_odem_arcanum");
	signed int inv_pos;
	signed int item_id;

	inv_pos = select_item_to_drop(get_spelluser());

#if FIX_0200 || !defined(__BORLANDC__)
	/* Fix 200: Abbruch der Gegenstandswahl (-1) nicht als Inventarplatz benutzen;
	 * g_dtp2 enthaelt aus select_item_to_drop() noch den ersten Gegenstandsnamen -> Text 52/53 ausgeben */
	if (inv_pos == -1)
	{
		sprintf(g_dtp2, get_tx(53), get_spelluser()->alias, get_tx(52));
		return;
	}
#endif

	item_id = get_spelluser()->inventory[inv_pos].item_id;

	if (item_id) {

		if (get_spelluser()->inventory[inv_pos].flags.magic) {

			sprintf(g_dtp2, get_tx(81), GUI_name_inflect_with_article( /* "%s IST MAGISCH BEHANDELT WORDEN!" */
				INFLECT_DEFINITE_ARTICLE | INFLECT_SINGULAR | INFLECT_1ST_CASE,
				item_id,
				INFLECT_NAME_TYPE_ITEM
			));

			get_spelluser()->inventory[inv_pos].flags.magic_revealed = 1;

		} else {
			sprintf(g_dtp2, get_tx(82), GUI_name_inflect_with_article( /* "%s IST NICHT MAGISCH!" */
				INFLECT_DEFINITE_ARTICLE | INFLECT_SINGULAR | INFLECT_1ST_CASE,
				item_id,
				INFLECT_NAME_TYPE_ITEM
			));
		}
	}
}

void spell_penetrizzel(void)
{
	dsa_trace_enter(891, "seg100:spell_penetrizzel");
	signed int y;
	signed int x;

	for (y = -2;  y <= 2; y++) {
		for (x = -2;  x <= 2; x++) {
			if ((gs_y + y >= 0) && (gs_x + x >= 0)) {
				if ((g_map_size_x - 1 >= gs_x + x) && (gs_y + y <= 15)) {
					set_automap_tile(gs_x + x, gs_y + y);
				}
			}
		}
	}
}

void spell_sensibar(void)
{
	dsa_trace_enter(892, "seg100:spell_sensibar");
#if !defined(__BORLANDC__)
        D1_INFO("Zauberspruch \"Sensibar\" ist nicht implementiert\n");
#endif
}

/* Illusion */
void spell_chamaelioni(void)
{
	dsa_trace_enter(893, "seg100:spell_chamaelioni");
	get_spelluser()->flags.chamaelioni = 1;

	/* prepare the message */
	sprintf(g_dtp2,	get_tx(83), get_spelluser()->alias, /* "%s VERSCHMILZT MIT DEM HINTERGRUND UND WIRD SCHLECHTER SICHTBAR, SO..." */
		(GUI_get_personal_pronoun(get_spelluser()->sex, GRAMMAR_CASE_1ST)));
}

void spell_duplicatus(void)
{
	dsa_trace_enter(894, "seg100:spell_duplicatus");
	get_spelluser()->flags.duplicatus = 1;

	/* prepare the message */
	sprintf(g_dtp2, get_tx(84), get_spelluser()->alias, /* "PLÖTZLICH SCHEINT NEBEN %s EIN DOPPELGÄNGER ZU ENTSTEHEN.@DAS DÜRFT..." */
		GUI_get_personal_pronoun(get_spelluser()->sex, GRAMMAR_CASE_1ST));
}

void spell_harmlos(void)
{
	dsa_trace_enter(895, "seg100:spell_harmlos");
#if !defined(__BORLANDC__)
        D1_INFO("Zauberspruch \"Harmlos\" ist nicht implementiert\n");
#endif
}

void spell_hexenknoten(void)
{
	dsa_trace_enter(896, "seg100:spell_hexenknoten");
	struct struct_fighter *p_fighter;
	uint8_t *rp;
	signed int x;
	signed int y;
	signed int no;
	signed int height;
	signed int width;
	struct nvf_extract_desc nvf;

	if (g_fightobj_buf_freespace < 0x240L) {
		g_spell_special_aecost = -2;
		return;
	}

	p_fighter = FIG_get_fighter(get_spelluser()->fighter_id);
	x = p_fighter->cbx;
	y = p_fighter->cby;

	if (!get_spelluser()->viewdir) {
		x++;
	}
	if (get_spelluser()->viewdir == FIG_VIEWDIR_DOWN) {
		y--;
	}
	if (get_spelluser()->viewdir == FIG_VIEWDIR_LEFT) {
		x--;
	}
	if (get_spelluser()->viewdir == FIG_VIEWDIR_UP) {
		y++;
	}

	if (get_cb_val(x, y) != 0) {
		g_spell_special_aecost = -2;
		return;
	}

	no = 24;

	if (g_hexenknoten_gfx_buf) {
		rp = g_hexenknoten_gfx_buf;
		/* TODO: graphic bug if cast more than once */
		/* Ursache: width und height werden nur im else-Zweig von process_nvf_extraction()
		 * gesetzt, hier bleiben sie uninitialisiert und gehen so in g_fig_list_elem.
		 * Ausserdem zeigt g_hexenknoten_gfx_buf in einem spaeteren Kampf auf fremde Daten
		 * im Kampfobjektpuffer, weil er nie zurueckgesetzt wird. */
	} else {
		rp = g_fightobj_buf_seek_ptr;
		nvf.dst = rp;
		nvf.src = g_spellobj_nvf_buf;
		nvf.image_num = no;
		nvf.compression_type = 0;
		nvf.width = &width;
		nvf.height = &height;
		process_nvf_extraction(&nvf);

		g_hexenknoten_gfx_buf = g_fightobj_buf_seek_ptr;
		/* move pointer further */
		g_fightobj_buf_seek_ptr += width * height + 8;
		g_fightobj_buf_freespace -= width * height + 8L;
	}

	g_fig_list_elem.figure = 0;
	g_fig_list_elem.nvf_no = 127;
	g_fig_list_elem.cbx = x;
	g_fig_list_elem.cby = y;
	g_fig_list_elem.offsetx = 0;
	g_fig_list_elem.offsety = 0;
	g_fig_list_elem.height = height;
	g_fig_list_elem.width = width;
	g_fig_list_elem.x1 = 0;
	g_fig_list_elem.y1 = 0;
	g_fig_list_elem.x2 = width - 1;
	g_fig_list_elem.y2 = height - 1;
	g_fig_list_elem.reload = 0;
	g_fig_list_elem.ani_track_id_weapon = FANI_TRACK_ID_NONE;
	g_fig_list_elem.ani_track_id_base = FANI_TRACK_ID_NONE;
	g_fig_list_elem.gfxbuf = rp;
	g_fig_list_elem.z = 50;
	g_fig_list_elem.visible = 1;
	g_fig_list_elem.double_size = -1;

	FIG_add_to_list(-1);

	place_obj_on_cb(x, y, 127, 127, 0); /* BAE-TODO: not linked correctly: 2xBit16, 3xBit8 */
}


/* Combat / Kampf */

void spell_blitz(void)
{
	dsa_trace_enter(897, "seg100:spell_blitz");

	if (get_spelluser()->target_object_id < 10) {
		/* cast a hero */

		/* set the spell target */
		g_spelltarget = get_hero(get_spelluser()->target_object_id - 1);

		if (get_spelltarget() == get_spelluser()) {

			g_spell_special_aecost = 0;

			strcpy(g_dtp2, get_tx(112)); /* "DIESER SPRUCH IST NICHT AUF SICH SELBST ANWENDBAR!" */
		} else {
			/* set the rounds counter */
			get_spelltarget()->blind_timer = 3;

			/* prepare the message */
			sprintf(g_dtp2, get_tx(86), get_spelltarget()->alias); /* "%s IST GEBLENDET." */
		}
	} else {
		/* cast an enemy */

		/* set a pointer to the enemy */
		g_spelltarget_e = &g_enemy_sheets[get_spelluser()->target_object_id - 10];

		/* set the rounds counter */
		g_spelltarget_e->blind = 3;

		/* prepare the message */
		sprintf(g_dtp2, get_tx(85), GUI_name_inflect_with_article( /* "%s IST GEBLENDET." */
			INFLECT_DEFINITE_ARTICLE | INFLECT_SINGULAR | INFLECT_1ST_CASE,
			g_spelltarget_e->monster_id,
			INFLECT_NAME_TYPE_MONSTER
		));
	}
}

void spell_ecliptifactus(void)
{
	dsa_trace_enter(898, "seg100:spell_ecliptifactus");
	signed int rounds;
	signed int ae;

	/* ask how many rounds */
	rounds = GUI_input(get_tx(87), 1); /* "WIE VIELE KAMPFRUNDEN SOLL DER ZAUBER WIRKEN?" */

	if (rounds != -1) {

		/* calculate the AE costs */
		ae = rounds * 2 + 5;

		if (get_spelluser()->ae >= ae) {
			/* set AE costs */
			g_spell_special_aecost = ae;
			/* enable the spell */
			get_spelluser()->ecliptifactus_timer = rounds + 1;
			/* prepare the message */
			sprintf(g_dtp2, get_tx(88), get_spelluser()->alias, /* "%sS SCHATTEN WIRD LEBENDIG UND UNTERSTÜZT %s %d KAMPFRUNDEN LANG." */
				GUI_get_personal_pronoun(get_spelluser()->sex, GRAMMAR_CASE_3RD), rounds);
		} else {
			/* prepare the message */
			sprintf(g_dtp2, get_ttx(607), get_spelluser()->alias); /* "%s HAT NICHT GENÜGEND ASTRALENERGIE FÜR DIESEN ZAUBER." */
			/* set costs to 0 */
			g_spell_special_aecost = 0;
		}
	} else {
		g_spell_special_aecost = -2;
	}
}

#if FIX_0390
/* Fix 390: unzerbrechliche Waffen (Zauberstab, Hexenbesen, magische Orknase, magisches Kurzschwert, Grimring) zerbrechen
 * nicht durch Eisenrost, ein falscher Bruchfaktor (Curians Stab: bf 5) wird dabei auf -99 berichtigt */
static signed int fix_unbreakable_weapon(struct inventory *p)
{
	dsa_trace_enter(899, "seg100:fix_unbreakable_weapon");
	signed int item_id = p->item_id;

	if ((item_id == ITEM_ID_ZAUBERSTAB) || (item_id == ITEM_ID_HEXENBESEN) || (item_id == ITEM_ID_ORKNASE__MAGIC) ||
		(item_id == ITEM_ID_KURZSCHWERT__MAGIC) || (item_id == ITEM_ID_DAS_SCHWERT_GRIMRING))
	{
		p->bf = -99;
		return 1;
	}

	return 0;
}
#endif

void spell_eisenrost(void)
{
	dsa_trace_enter(900, "seg100:spell_eisenrost");
	signed int item_id;

	if (get_spelluser()->target_object_id < 10) {
		/* target is a hero */

		/* set the spell target */
		g_spelltarget = get_hero(get_spelluser()->target_object_id - 1);

		if (get_spelltarget() == get_spelluser()) {

			g_spell_special_aecost = 0;

			strcpy(g_dtp2, get_tx(112)); /* "DIESER SPRUCH IST NICHT AUF SICH SELBST ANWENDBAR!" */
		} else {
			/* get weapon id of the target */
			item_id = get_spelltarget()->inventory[HERO_INVENTORY_SLOT_RIGHT_HAND].item_id;

			if (!item_id) {
				/* no weapon in hand */
				g_spell_special_aecost = -2;
			} else {
				/* check if weapon is already broken */
				if (get_spelltarget()->inventory[HERO_INVENTORY_SLOT_RIGHT_HAND].flags.broken) {

					strcpy(g_dtp2, get_tx(90)); /* "DIE WAFFE IST BEREITS ZERBROCHEN!" */

				} else {

#if !FIX_0390
					if (get_spelltarget()->inventory[HERO_INVENTORY_SLOT_RIGHT_HAND].bf > 0) {
#else
					/* Fix 390: unzerbrechliche Waffen zerbrechen nicht (bf > 0 bleibt Bedingung) */
					if ((get_spelltarget()->inventory[HERO_INVENTORY_SLOT_RIGHT_HAND].bf > 0) &&
						!fix_unbreakable_weapon(&get_spelltarget()->inventory[HERO_INVENTORY_SLOT_RIGHT_HAND])) {
#endif

						get_spelltarget()->inventory[HERO_INVENTORY_SLOT_RIGHT_HAND].flags.broken = 1;

						sprintf(g_dtp2, get_tx(92), GUI_name_inflect_with_article( /* "%s VON %s IST ZERBROCHEN!" */
							INFLECT_DEFINITE_ARTICLE | INFLECT_SINGULAR | INFLECT_1ST_CASE,
							item_id,
							INFLECT_NAME_TYPE_ITEM
						), (char*)get_spelltarget()->alias);
					} else {
						g_spell_special_aecost = -2;
					}
				}
			}
		}
	} else {
		/* target is an enemy */
		g_spelltarget_e = &g_enemy_sheets[get_spelluser()->target_object_id - 10];

		/* check if target is an animal */
		if (g_spelltarget_e->is_animal)
		{
#if defined(__BORLANDC__)
			sprintf(g_dtp2, get_tx(89)); /* "TIERE HABEN KEINE WAFFEN, DIE MAN ZERBRECHEN LASSEN KANN!" */
#else
			strcpy(g_dtp2, get_tx(89)); /* "TIERE HABEN KEINE WAFFEN, DIE MAN ZERBRECHEN LASSEN KANN!" */
#endif
#if FIX_0205
			/* Fix 205: keine Kosten, wie bei Bannbaladin */
			g_spell_special_aecost = 0;
#endif
		} else {
			/* check if weapon is already broken */
			if (g_spelltarget_e->weapon_broken) {
				strcpy(g_dtp2, get_tx(90)); /* "DIE WAFFE IST BEREITS ZERBROCHEN!" */
			} else {

				/* set weapon broken */
				g_spelltarget_e->weapon_broken = 1;

				/* prepare message */
				sprintf(g_dtp2, get_tx(91), GUI_name_inflect_with_article( /* "%s MUSS AB JETZT MIT BLOSSEN HÄNDEN KÄMPFEN!" */
					INFLECT_DEFINITE_ARTICLE | INFLECT_SINGULAR | INFLECT_1ST_CASE,
					g_spelltarget_e->monster_id,
					INFLECT_NAME_TYPE_MONSTER
				));
			}
		}
	}
}

void spell_fulminictus(void)
{
	dsa_trace_enter(901, "seg100:spell_fulminictus");
	signed int damage;

	if ((get_spelluser()->target_object_id < 10) &&
		get_hero(get_spelluser()->target_object_id - 1) == get_spelluser()) {

		/* do not attack yourself */

		/* set costs to 0 */
		g_spell_special_aecost = 0;

		/* prepare message */
		strcpy(g_dtp2, get_tx(112)); /* "DIESER SPRUCH IST NICHT AUF SICH SELBST ANWENDBAR!" */
	} else {
		/* roll 3W6+0 damage */
		damage = dice_roll(3, 6, 0);

		/* add level to damage */
		damage += get_spelluser()->level;

		/* reduce damage if the spellcaster has not enough AE */
		if (get_spelluser()->ae < damage) {

			damage = get_spelluser()->ae;
		}

		/* do the damage */
		FIG_do_spell_damage(damage);

		/* set costs to damage AE */
		g_spell_special_aecost = damage;
	}
}

void spell_ignifaxius(void)
{
	dsa_trace_enter(902, "seg100:spell_ignifaxius");
	signed int rs_malus;
	signed int hero_pos;
	signed int mod_slot;
	signed int mummy = 0;
	struct inventory *p_armor;
	signed int damage;
	signed int level;

	if (get_spelluser()->target_object_id < 10) {

		if (get_hero(get_spelluser()->target_object_id - 1) == get_spelluser()) {

			/* don't attack yourself */
			g_spell_special_aecost = 0;

			/* prepare message */
			strcpy(g_dtp2, get_tx(112)); /* "DIESER SPRUCH IST NICHT AUF SICH SELBST ANWENDBAR!" */
			return;;
		}
	}

	/* get spell level... */
	if ((g_autofight == 0) && (get_spelluser()->npc_id == 0)) {
		/* ... manual mode */

		/* prepare question of spell level */
		sprintf(g_dtp2, get_tx(93), get_spelluser()->level + 1); /* "WELCHE STUFE SOLL DIE FEUERLANZE HABEN (MAX. %d)?" */

		level = GUI_input(g_dtp2, 2);

		if (level <= 0) {
			/* abort */
			/* terminate string */
			*g_dtp2 = '\0';
			g_spell_special_aecost = 0;
			return;
		}

		/* adjust wrong input */
		if ((get_spelluser()->level + 1) < level) {
			level = get_spelluser()->level + 1;
		}

	} else {
		/* ... autofight mode */
		/* always cast at maximum possible spell level */
		level = get_spelluser()->level + 1;
	}

	/* calculate: damage = level * W6 */
	damage = dice_roll(level, 6, 0);

	/* damage must not exceed AE of the spelluser */
	if (get_spelluser()->ae < damage) {
		damage = get_spelluser()->ae;
	}

	/* damage doubles if the target is a mummy */
	if ((get_spelluser()->target_object_id >= 10) &&
			(g_enemy_sheets[get_spelluser()->target_object_id - 10].actor_sprite_id == ACTOR_SPRITE_ID_MUMIE))
	{
		damage *= 2;
		mummy = 1;
	}

	/* do the damage to the target */
	FIG_do_spell_damage(damage);

	rs_malus = damage / 10;
#if FIX_0213
	/* Fix 213: Feuerbann des Ziels halbiert den Schaden (in FIG_do_spell_damage); der Ruestungsschaden folgt dem
	 * halbierten Schaden, ganz abgefangen -> keine Nebenwirkungen. Die AE kostet der volle Wurf (wie bei Gegnern). */
	if ((get_spelluser()->target_object_id < 10) && get_hero(get_spelluser()->target_object_id - 1)->fireban) {
		rs_malus = (damage / 2) / 10;
		if ((damage / 2) == 0) {
			*g_dtp2 = '\0';
			g_spell_special_aecost = damage;
			return;
		}
	}
#endif

	if (get_spelluser()->target_object_id < 10) {

		/* target is a hero */
		hero_pos = get_spelluser()->target_object_id - 1;

		/* set the spell target */
		g_spelltarget = get_hero(hero_pos);

		/* get a pointer to the armor */
		p_armor = (struct inventory*)&(get_spelltarget()->inventory[HERO_INVENTORY_SLOT_BODY]);

		if ((p_armor->item_id != ITEM_ID_NONE) && (rs_malus != 0)) {

			/* adjust rs_malus such that the RS of the worn body armor won't be negative */
			if ((p_armor->rs_lost + rs_malus) > g_armor_stats_table[g_itemsdat[p_armor->item_id].item_type_stats_id].rs) {
				rs_malus = g_armor_stats_table[g_itemsdat[p_armor->item_id].item_type_stats_id].rs - p_armor->rs_lost;
			}

			/* add rs_malus to the armor */
			p_armor->rs_lost = p_armor->rs_lost + rs_malus;
			/* subtract rs_malus from RS1 */
			get_spelltarget()->rs_bonus = get_spelltarget()->rs_bonus - rs_malus;
		}

		/* get an AT/PA-Malus of -level / 2 for the current weapon and one hour */
		mod_slot = get_free_mod_slot();
		set_mod_slot(mod_slot, HOURS(1),
			(uint8_t*)&get_spelltarget()->at_talent_bonus[get_spelltarget()->weapon_type],
			-level / 2, (signed char)hero_pos);

		mod_slot = get_free_mod_slot();
		set_mod_slot(mod_slot, HOURS(1),
			(uint8_t*)&get_spelltarget()->pa_talent_bonus[get_spelltarget()->weapon_type],
			-level / 2, (signed char)hero_pos);

	} else {
		/* target is an enemy */

		/* set a pointer to the enemy */
		g_spelltarget_e = &g_enemy_sheets[get_spelluser()->target_object_id - 10];

		g_spelltarget_e->rs = g_spelltarget_e->rs - rs_malus;
		g_spelltarget_e->at -= level / 2;
		g_spelltarget_e->pa -= level / 2;

	}

	/* terminate output string */
	*g_dtp2 = '\0';

	if (mummy != 0) {
		/* halve damage to get the correct AE costs */
		damage /= 2;
	}

	/* set spell costs */
	g_spell_special_aecost = damage;
}

void spell_plumbumbarum(void)
{
	dsa_trace_enter(903, "seg100:spell_plumbumbarum");
	signed int mod_slot;
	signed int hero_pos;

	if (get_spelluser()->target_object_id < 10) {

		/* target is a hero */

		hero_pos = get_spelluser()->target_object_id - 1;

		/* set the spell target */
		g_spelltarget = get_hero(hero_pos);

		if (get_spelltarget() == get_spelluser()) {

			/* don't attack yourself */
			g_spell_special_aecost = 0;

			/* prepare message */
			strcpy(g_dtp2, get_tx(112)); /* "DIESER SPRUCH IST NICHT AUF SICH SELBST ANWENDBAR!" */

		} else {

			/* give a short AT-malus of -3 to the current weapon of the target */
			mod_slot = get_free_mod_slot();
			set_mod_slot(mod_slot, FIGHT_ROUNDS(5),
				(uint8_t*)&get_spelltarget()->at_talent_bonus[get_spelltarget()->weapon_type],
				-3, (signed char)hero_pos);

			/* prepare the message */
			sprintf(g_dtp2, get_tx(94), get_spelltarget()->alias); /* "%sS ATTACKE SINKT UM 3 PUNKTE!" */
		}

		return;

	}

	/* target is an enemy */

	/* set a pointer to the enemy */
	g_spelltarget_e = &g_enemy_sheets[get_spelluser()->target_object_id - 10];

	/* AT-malus of -3 (permanent) */
	g_spelltarget_e->at -= 3;

	/* prepare the message */
	sprintf(g_dtp2, get_tx(95), GUI_name_inflect_with_article( /* "DIE ATTACKE %s SINKT UM 3 PUNKTE!" */
		INFLECT_DEFINITE_ARTICLE | INFLECT_SINGULAR | INFLECT_2ND_CASE,
		g_spelltarget_e->monster_id,
		INFLECT_NAME_TYPE_MONSTER
	));
}

/* Radau: gleiche Wirkung wie Kraehenruf */
void spell_radau(void)
{
	dsa_trace_enter(904, "seg100:spell_radau");
	spell_kraehenruf();
}

void spell_saft_kraft(void)
{
	dsa_trace_enter(905, "seg100:spell_saft_kraft");
	signed int target;
	signed int mod_slot;
	signed int rounds;
#if FIX_0206
	char *p;
#endif

	rounds = random_schick(20);

	/* get the index of the hero on whom the spell is cast */
	target = get_spelluser()->target_object_id - 1;

	/* set a pointer to the target */
	g_spelltarget = get_hero(target);

	/* +5 on AT of the current weapon */
	mod_slot = get_free_mod_slot();

	set_mod_slot(mod_slot, FIGHT_ROUNDS(rounds),
		(uint8_t*)&get_spelltarget()->at_talent_bonus[get_spelltarget()->weapon_type],
		5, (signed char)target);

	/* -5 on PA of the current weapon */
	mod_slot = get_free_mod_slot();

	set_mod_slot(mod_slot, FIGHT_ROUNDS(rounds),
		(uint8_t*)&get_spelltarget()->pa_talent_bonus[get_spelltarget()->weapon_type],
		-5, (signed char)target);

	/* +5 extra damage */
	mod_slot = get_free_mod_slot();

	set_mod_slot(mod_slot, FIGHT_ROUNDS(rounds), (uint8_t*)&get_spelltarget()->saftkraft, 5, (signed char)target);

	/* set ae costs */
	g_spell_special_aecost = rounds;

#if FIX_0206
	/* Fix 206: Tippfehler im geladenen Text zur Laufzeit berichtigen */
	p = get_tx(96); /* "%s VERWANDLET SICH IN EINE KAMPFMASCHINE." */

	if (p[10] == 'L' && p[11] == 'E') {
		/* change "VERWANDLET" into "VERWANDELT" */
		p[10] = 'E';
		p[11] = 'L';
	}
#endif

	/* prepare message */
	sprintf(g_dtp2, get_tx(96), get_spelltarget()->alias); /* "%s VERWANDLET SICH IN EINE KAMPFMASCHINE." */

}

void spell_scharfes_auge(void)
{
	dsa_trace_enter(906, "seg100:spell_scharfes_auge");
	signed int target;
	signed int mod_slot;

	/* get the index of the hero on whom the spell is cast */
	target = get_spelluser()->target_object_id - 1;

	/* set a pointer to the target */
	g_spelltarget = get_hero(target);

	/* all range talents are boosted + 3 */

	mod_slot = get_free_mod_slot();

	set_mod_slot(mod_slot, FIGHT_ROUNDS(3), (uint8_t*)&get_spelltarget()->talents[TA_WURFWAFFEN], 3, (signed char)target); /* TA_WURFWAFFEN */

	mod_slot = get_free_mod_slot();

	set_mod_slot(mod_slot, FIGHT_ROUNDS(3), (uint8_t*)&get_spelltarget()->talents[TA_SCHUSSWAFFEN], 3, (signed char)target); /* TA_SCHUSSWAFFEN */

	sprintf(g_dtp2, get_tx(97), get_spelltarget()->alias); /* "%s WIRD JETZT BESSER ENTFERNTE ZIELE TREFFEN." */
}


/* Communication / Verstaendigung */
void spell_hexenblick(void)
{
	dsa_trace_enter(907, "seg100:spell_hexenblick");
#if !defined(__BORLANDC__)
        D1_INFO("Zauberspruch \"Hexenblick\" ist nicht implementiert\n");
#endif
}

void spell_necropathia(void)
{
	dsa_trace_enter(908, "seg100:spell_necropathia");
#if !defined(__BORLANDC__)
        D1_INFO("Zauberspruch \"Necropathia\" ist nicht implementiert\n");
#endif
}
