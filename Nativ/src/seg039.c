/*
 * seg039 - Kampf: Gegner und Helden aufstellen
 *
 * Inhalt:    fill_enemy_sheet() wuerfelt die Werte eines Gegners aus der
 *            MONSTER.DAT-Vorlage aus (LE auf 5/6 gekuerzt, Sonderfaelle F084, F126_08 und
 *            Endkampf F144). place_obj_on_cb() setzt Figuren und mehrfeldrige Objekte aufs
 *            Schachbrett, FIG_load_enemy_sprites() legt die Kampffigur eines Gegners an
 *            (bei doppelt grossen Gegnern zwei). FIG_init_enemies() und FIG_init_heroes()
 *            stellen alle Teilnehmer zu Kampfbeginn auf. Dazu manhattan_distance() und
 *            FIG_weapon_gfx_id_ranged() (Art der Fernwaffe).
 * Aufrufer:  do_fight() (seg032), seg099 (Zauber), seg100 (Hexenknoten);
 *            manhattan_distance() und FIG_weapon_gfx_id_ranged() aus vielen Kampfmodulen.
 * Daten:     Tabellen fuer das zweite Feld doppelt grosser Gegner (g_gfxtab_double_size_*).
 * Besonders: Endkampf F144: alle Gegner ausser dem Orkchampion sind gebannt, die uebrigen
 *            Helden stehen zufaellig. Kommentar zur Tabelle g_gfxtab_double_size_extra_oy
 *            war falsch.
 *
 * Uebersetzen: BCC.EXE -mlarge -O- -c -1 -Yo seg039.c
 */
#include <stdlib.h>
#include <string.h>

#include "v302de.h"
#include "common.h"

#include "seg002.h"
#include "seg006.h"
#include "seg007.h"
#include "seg027.h"
#include "seg032.h"

static const struct struct_point g_gfxtab_double_size_extra_cb[FIG_VIEWDIR__END] = {
	{ -1,  0 }, {  0,  1 }, {  1,  0 }, {  0, -1 } }; // ds:0x6018, position of the tail relative to the head: { {-1,0}, {0,1}, {1,0}, {0,-1} }
const signed char g_gfxtab_double_size_extra_ox[FIG_VIEWDIR__END] = { 10, -10, -10, 10 }; // ds:0x6028, { 10,-10,-10,10 }
const signed char g_gfxtab_double_size_extra_oy[FIG_VIEWDIR__END] = { 5, 5, -5, -5 }; // ds:0x602c, { 5,5,-5,-5 }
const signed char g_gfxtab_double_size_x1[FIG_VIEWDIR__END] = { 16, 0, 0, 16 }; // ds:0x6030
const signed char g_gfxtab_double_size_x2[FIG_VIEWDIR__END] = { 31, 15, 15, 31 }; // ds:0x6034
const signed char g_gfxtab_double_size_extra_x1[FIG_VIEWDIR__END] = { 0, 16, 16, 0 }; // ds:0x6038
const signed char g_gfxtab_double_size_extra_x2[FIG_VIEWDIR__END] = { 15, 31, 31, 15 }; // ds:0x603c


/**
 * \brief   calculates the Manhattan distance between (x1, y1) and (x2, y2).
 *
 *          This function is also used as a heuristic.
 *
 * \param   x1          x-coordinate of the first point
 * \param   y1          y-coordinate of the first point
 * \param   x2          x-coordinate of the second point
 * \param   y2          y-coordinate of the seconn point
 * \return              Manhattan distance |x1 - x2| + |y1 - y2| between the two points
 */
signed int manhattan_distance(const signed int x1, const signed int y1, const signed int x2, const signed int y2)
{
	dsa_trace_enter(370, "seg039:manhattan_distance");
	return __abs__(x1 - x2) + __abs__(y1 - y2);
}


/**
 * \brief   get the type of the range weapon of a hero
 *
 * \param   hero        pointer to hero
 * \return              range weapon type {-1, 3, 4, 5}: -1 = none, 3 = shooting, 4 = throwing, 5 = weapon of type spear, but not magic wand or quarterstaff
 */
signed int FIG_weapon_gfx_id_ranged(const struct struct_hero *hero)
{
	dsa_trace_enter(371, "seg039:FIG_weapon_gfx_id_ranged");
	struct item_stats *item_p;
	signed int retval = -1;
	signed int weapon_id;

	/* get equipped item in the right hand of the hero and make a pointer to the entry of ITEMS.DAT */
	item_p = &g_itemsdat[weapon_id = hero->inventory[HERO_INVENTORY_SLOT_RIGHT_HAND].item_id];

	if (item_p->flags.weapon) {
		/* is a weapon */

		/* MagicStaffs or Fightstaffs are spears, but no range weapons */
		if ((item_p->item_subtype_id == WEAPON_TYPE_SPEER) && (weapon_id != ITEM_ID_ZAUBERSTAB) && (weapon_id != ITEM_ID_KAMPFSTAB)) {
			/* TODO: according to original DSA2/3 rules, weapon type SPEER is a melee discipline... */

			retval = 5;

		} else if (item_p->item_subtype_id == WEAPON_TYPE_SCHUSSWAFFE) {

			retval = 3;

		} else if (item_p->item_subtype_id == WEAPON_TYPE_WURFWAFFE) {

			retval = 4;
		}
	}

	return retval;
}

/**
 * \brief   fills an enemies sheet from a template
 *
 * \param   enemy_id    the number of the sheet
 * \param   monster_id  index of the monster template in MONSTER.DAT
 * \param   round       the fight round the enemy appears
 *
 * \remark: special fight situations should be handled elsewhere
 */
void fill_enemy_sheet(const signed int enemy_id, const signed char monster_id, const signed char round)
{
	dsa_trace_enter(372, "seg039:fill_enemy_sheet");
	struct monster *monster;
	struct enemy_sheet *sheet;
	signed int i;

	/* calculate the pointers */
	monster = &g_monster_dat_buf[monster_id];
	sheet = &g_enemy_sheets[enemy_id];

	/* erease the sheet */
	memset(sheet, 0, sizeof(struct enemy_sheet));

	/* copy enemy id, actor_sprite_id and RS to the sheet */
	sheet->monster_id = monster->monster_id;
	sheet->actor_sprite_id = monster->actor_sprite_id;
	sheet->rs = monster->rs;

	/* roll attributes  and save them to the sheet */
	for (i = 0; i < 7; i++) {

		/* UGLY: a = b = dice_template() */
		sheet->attrib[i * 2] = sheet->attrib[i * 2 + 1] = dice_template(monster->attrib[i]);
	}

	/* roll out LE and save it to the sheet */
	sheet->le_orig = dice_template(monster->le);
#if FIX_0462
	/* Fix 462: der feste Teil der Wuerfelformel ist ein Byte mit Vorzeichen, der Wert 150 des Lindwurms wird zu -106 */
	if (sheet->le_orig < 0) {
		sheet->le_orig += 256;
	}
#endif

	/* Feature mod 1: avoid the a posteriori weakening of the enemies (5/6 LE) of the original game. */
#ifndef M302de_FEATURE_MOD
	/* recalculate LE = LE / 6 * 5; */
	sheet->le_orig = sheet->le_orig / 6 * 5;
#endif

	/* copy LE*/
	sheet->le = sheet->le_orig;

	/* roll out AE and save it to the sheet */
	sheet->ae_orig = sheet->ae = dice_template(monster->ae);

	/* roll out MR  and save it */
	sheet->mr = dice_template(monster->mr);

	/* Terrible hack:
		if the current fight is FIGHT_ID_F084, set MR to 5 (Travel-Event 84),
		if the current fight is FIGHT_ID_F144 (final fight), and the enemy is no "Orkchampion" then set the 'tied' flag */
	if (g_current_fight_id == FIGHT_ID_F084) {

		sheet->mr = 5;

	} else if ((g_current_fight_id == FIGHT_ID_F144) && (sheet->monster_id != MONSTER_ID_ORKCHAMPION)) {

		/* set 'tied' flag */
		sheet->flags.tied = 1;
	}

	sheet->first_ap = monster->first_ap;
	sheet->attacks = monster->attacks;
	sheet->at = monster->at;
	sheet->pa = monster->pa;
	sheet->dam1 = monster->dam1;
	sheet->dam2 = monster->dam2;

	sheet->bp_orig = monster->bp;

	if (sheet->bp_orig > 10)
		sheet->bp_orig = 10;

	sheet->magic = monster->magic;
	sheet->spellbook_id = monster->spellbook_id;

	/* unset 'dead' flag */
	/* bogus this value is 0x00 or 0x20 */
	sheet->flags.dead = 0;

	sheet->fighter_id = -1;
	sheet->level = monster->level;
	sheet->target_size = monster->target_size;
	sheet->is_animal = monster->is_animal;
	sheet->round_appear = round;

	sheet->viewdir = g_current_fight->enemies[enemy_id].viewdir;

	sheet->shots = monster->shots;
	sheet->shot_dam = monster->shot_dam;
	sheet->throws = monster->throws;
	sheet->throw_dam = monster->throw_dam;
	sheet->le_flee = monster->le_flee;

	/* Another hack:
		If the current fight == FIGHT_ID_F126_08 (fleeing cultist) and the enemy is "Kultist", set the 'scared' flag */
	if ((g_current_fight_id == FIGHT_ID_F126_08) && (sheet->monster_id == MONSTER_ID_KULTIST__LVL_4)) {
		/* Kultist will flee */
		/* set 'scared' flag */
		sheet->flags.scared = 1;
	}
}

/**
 * \brief   places an object on the chessboard
 *
 * \param[in]   x           X-Coordinate
 * \param[in]   y           Y-Coordinate
 * \param[in]   object_id   object ID
 * \param[in]   type        typus for heroes, actor_sprite_id for enemies,
 *                          object number (object_id - 50) for objects
 * \param[in]   viewdir     viewing direction
 * \return  1 if the placement was successful or 0 if not.
 */
signed int place_obj_on_cb(const signed int x, const signed int y, const signed int object_id, const signed int type, const signed char viewdir)
{
	dsa_trace_enter(373, "seg039:place_obj_on_cb");
	/* check if an object is already on that square
		check if the object id is valid */
	if ((get_cb_val(x, y) > 0) || (object_id < 0)) {
		return 0;
	}

	/* check if the object is decoration */
	if (object_id >= 50) {

		signed int i;

		if ((signed char)type == 57 || (signed char)type == 56 || (signed char)type == 62) {

			FIG_set_cb_object(y + 1, x, object_id);
			FIG_set_cb_object(y + 1, x - 1, object_id);
			FIG_set_cb_object(y, x - 1, object_id);

		} else if ((signed char)type == 9) {

			FIG_set_cb_object(y, x + 1, object_id);
			FIG_set_cb_object(y - 1, x, object_id);

		} else if ((signed char)type == 43 || (signed char)type == 44 || (signed char)type == 48 ||
				(signed char)type == 49 || (signed char)type == 50 || (signed char)type == 51 ||
				(signed char)type == 52 || (signed char)type == 53 || (signed char)type == 54 ||
				(signed char)type == 55) {

			FIG_set_cb_object(y + 1, x, object_id);

		} else if ((signed char)type == 60) {

			for (i = 0; i < 7; i++)
				FIG_set_cb_object(y + i, x, object_id);

		} else if ((signed char)type == 61) {

			for (i = 0; i < 7; i++)
				FIG_set_cb_object(y, x + i, object_id);
		}

	} else {
		/* if object is a double-size enemy */
		if (object_id >= 10 && is_in_byte_array(type, g_double_size_actor_sprite_id_table))
		{

			/* check if square is empty */
			if ((get_cb_val(x + g_gfxtab_double_size_extra_cb[viewdir].x, y + g_gfxtab_double_size_extra_cb[viewdir].y)) ||
				(y + g_gfxtab_double_size_extra_cb[viewdir].y < 0) ||
				(y + g_gfxtab_double_size_extra_cb[viewdir].y > 23) ||
				(x + g_gfxtab_double_size_extra_cb[viewdir].x < 0 ||
				(x + g_gfxtab_double_size_extra_cb[viewdir].x > 23)))
			{
				return 0;
			}

			FIG_set_cb_object(y + g_gfxtab_double_size_extra_cb[viewdir].y, x + g_gfxtab_double_size_extra_cb[viewdir].x, object_id + 20);
		}
	}

	/* set the object to the chessboard */
	FIG_set_cb_object(y, x, object_id);

	return 1;
}

/**
 * \brief   load the sprites from an enemy
 *
 * \param   enemy       pointer to an enemy datasheet
 * \param   x           x-coordinate on the chessboard
 * \param   y           y-coordinate on the chessboard
 */
void FIG_load_enemy_sprites(struct enemy_sheet *enemy, const signed int x, const signed int y)
{
	dsa_trace_enter(374, "seg039:FIG_load_enemy_sprites");
	struct nvf_extract_desc nvf;
	signed int width_height;

	g_fig_list_elem.figure = g_gfxtab_figures_main[enemy->actor_sprite_id][0];
	g_fig_list_elem.nvf_no = enemy->viewdir;
	g_fig_list_elem.cbx = x;
	g_fig_list_elem.cby = y;

	g_fig_list_elem.offsetx = g_gfxtab_offsets_main[enemy->actor_sprite_id][enemy->viewdir].x;
	g_fig_list_elem.offsety = g_gfxtab_offsets_main[enemy->actor_sprite_id][enemy->viewdir].y;

	if (is_in_byte_array(enemy->actor_sprite_id, g_double_size_actor_sprite_id_table)) {

		/* sprite uses two squares */
		g_fig_list_elem.x1 = g_gfxtab_double_size_x1[enemy->viewdir];
		g_fig_list_elem.x2 = g_gfxtab_double_size_x2[enemy->viewdir];

		/* TODO: b = ++a; */
		g_fig_list_elem.double_size = g_fig_double_size_count = g_fig_double_size_count + 1;
	} else {
		/* sprite uses one square */
		g_fig_list_elem.x1 = 0;
		g_fig_list_elem.x2 = 0x1f;
		g_fig_list_elem.double_size = -1;
	}

	g_fig_list_elem.y1 = 0;
	g_fig_list_elem.y2 = 0x27;
	g_fig_list_elem.height = 0x28;
	g_fig_list_elem.width = 0x20;
	g_fig_list_elem.is_enemy = 1;
	g_fig_list_elem.actor_sprite_id = enemy->actor_sprite_id;
	g_fig_list_elem.reload = -1;
	g_fig_list_elem.ani_track_id_weapon = FANI_TRACK_ID_NONE;
	g_fig_list_elem.ani_track_id_base = FANI_TRACK_ID_NONE;
	g_fig_list_elem.gfxbuf = g_fightobj_buf_seek_ptr; /* ->prev */
	g_fig_list_elem.object_id = 0; /* ->next */

	g_fightobj_buf_seek_ptr += 0x508;

	g_fightobj_buf_freespace -= 0x508;
	g_fig_list_elem.z = 99;

	/* check presence in the first round */
	g_fig_list_elem.visible = (enemy->round_appear == 0 ? 1 : 0);

	if (is_in_byte_array(enemy->actor_sprite_id, g_double_size_actor_sprite_id_table)) {

		nvf.src = (uint8_t*)load_fight_figs(g_fig_list_elem.figure);
		nvf.dst = g_fig_list_elem.gfxbuf;
		nvf.image_num = g_fig_list_elem.nvf_no;
		nvf.compression_type = 0;
		nvf.width = &width_height;
		nvf.height = &width_height;
		process_nvf_extraction(&nvf);
		g_fig_list_elem.reload = 0;
	}

	enemy->fighter_id = FIG_add_to_list(-1);

	if (is_in_byte_array(enemy->actor_sprite_id, g_double_size_actor_sprite_id_table)) {

		/* create fighter entry for the tail of a double-size enemy */

		g_fig_list_elem.cbx = x + g_gfxtab_double_size_extra_cb[enemy->viewdir].x;
		g_fig_list_elem.cby = y + g_gfxtab_double_size_extra_cb[enemy->viewdir].y;

		g_fig_list_elem.offsetx += g_gfxtab_double_size_extra_ox[enemy->viewdir];
		g_fig_list_elem.offsety += g_gfxtab_double_size_extra_oy[enemy->viewdir];
		g_fig_list_elem.x1 = g_gfxtab_double_size_extra_x1[enemy->viewdir];
		g_fig_list_elem.x2 = g_gfxtab_double_size_extra_x2[enemy->viewdir];
		g_fig_list_elem.y1 = 0;
		g_fig_list_elem.y2 = 0x27;
		g_fig_list_elem.is_enemy = 1;
		g_fig_list_elem.z = 10;
		g_fig_list_elem.double_size = g_fig_double_size_count + 20;
		g_fig_double_size_fighter_id_table[g_fig_double_size_count] = FIG_add_to_list(-1);
	}
}

/**
 * \brief   fills the enemy sheets from the fight and places the enemies of round 0
 *          on the chessboard
 */
void FIG_init_enemies(void)
{
	dsa_trace_enter(375, "seg039:FIG_init_enemies");
	signed int i;

	/* Cleanup the old enemy tables */
	for (i = 0; i < 20; i++) {

		if (g_enemy_sheets[i].fighter_id != -1) {

			FIG_remove_from_list(g_enemy_sheets[i].fighter_id, 0);

			g_enemy_sheets[i].fighter_id = -1;
		}

		g_enemy_sheets[i].flags.dead = 1;
	}

	g_nr_of_enemies = 0;

	/* Fill the tables with new values */
	for (i = 0; i < 20; i++) {

#if FIX_TESTCHANCEN
		/* Testfassung: Zwingfeste DTHO14, Ebene 1, Felder (10,1) und (13,4): nur ein Gegner, siehe unten */
		if (g_current_fight->enemies[i].monster_id && !(g_current_fight_id == FIGHT_ID_DTHO14 && i)) {
#else
		if (g_current_fight->enemies[i].monster_id) {
#endif

#if FIX_TESTCHANCEN
			/* Testfassung: Zwingfeste (0,1,2) DTHO05 mit Druide (Spruchbuch 1: Boeser Blick, Nr. 31)
			 * und Priester (Spruchbuch 8: Balsam, Nr. 36) mit 60 LE / 120 AE besetzen */
			if (g_current_fight_id == FIGHT_ID_DTHO05 && i < 2) {
				fill_enemy_sheet(i, (i == 0) ? MONSTER_ID_DRUIDE__LVL_3 : MONSTER_ID_PRIESTER__LVL_2,
					g_current_fight->enemies[i].round_appear);
				g_enemy_sheets[i].le_orig = g_enemy_sheets[i].le = 60;
				g_enemy_sheets[i].ae_orig = g_enemy_sheets[i].ae = 120;
			} else if (g_current_fight_id == FIGHT_ID_DTHO14) {
				/* Testfassung: der Lindwurm (Nr. 462) hat im Spiel keinen bekannten Ausloeser */
				fill_enemy_sheet(i, MONSTER_ID_LINDWURM, g_current_fight->enemies[i].round_appear);
			} else {
				fill_enemy_sheet(i, g_current_fight->enemies[i].monster_id, g_current_fight->enemies[i].round_appear);
			}
#else
			fill_enemy_sheet(i, g_current_fight->enemies[i].monster_id, g_current_fight->enemies[i].round_appear);
#endif

			g_nr_of_enemies++;
		}
	}

	/* place the enemies on the chessboard */
	for (i = 0; i < g_nr_of_enemies; i++) {

		const signed int x = g_current_fight->enemies[i].x;
		const signed int y = g_current_fight->enemies[i].y;

		/* place only the enemies from round 0 */
		if (!g_current_fight->enemies[i].round_appear) {
#if !defined(__BORLANDC__)
			place_obj_on_cb(x, y, i + 10, g_enemy_sheets[i].actor_sprite_id,	g_current_fight->enemies[i].viewdir);
#else
			place_obj_on_cb(x, y, i + 10, (_AL = g_enemy_sheets[i].actor_sprite_id, _AX), g_current_fight->enemies[i].viewdir);
#endif
		}

		/* load the sprites */
		FIG_load_enemy_sprites(&g_enemy_sheets[i], x, y);
	}
}

#if FIX_0461
/**
 * \brief   moves a start position to the nearest free square, if it is occupied
 *
 * \param   p_x         pointer to the x-coordinate
 * \param   p_y         pointer to the y-coordinate
 */
static void fix_free_start_square(signed int *p_x, signed int *p_y)
{
	dsa_trace_enter(1205, "seg039:fix_free_start_square");
	signed int x;
	signed int y;
	signed int dist;
	signed int best_dist = 99;
	signed int best_x = *p_x;
	signed int best_y = *p_y;

	/* Nur doppelte Heldenplaetze korrigieren. */
	if (get_cb_val(*p_x, *p_y) <= 0 || get_cb_val(*p_x, *p_y) > 7) {
		return;
	}

	for (y = 0; y < 24; y++) {
		for (x = 0; x < 24; x++) {

			dist = (x > *p_x ? x - *p_x : *p_x - x) + (y > *p_y ? y - *p_y : *p_y - y);

			if ((dist < best_dist) && (get_cb_val(x, y) == 0)) {
				best_dist = dist;
				best_x = x;
				best_y = y;
			}
		}
	}

	*p_x = best_x;
	*p_y = best_y;
}
#endif

/**
 * \brief   places the heroes of the active group on the chessboard and creates their fighters
 */
void FIG_init_heroes(void)
{
	dsa_trace_enter(376, "seg039:FIG_init_heroes");
	struct struct_hero *hero;
	signed int cb_x;
	signed int cb_y;
	signed int i;
	signed int hero_pos; /* REMARK: double use: also weapon_gfx_id_ranged */

	for (i = 0; i <= 6; i++) {

		if (get_hero(i)->fighter_id != -1) {

			FIG_remove_from_list(get_hero(i)->fighter_id, 0);

			get_hero(i)->fighter_id = -1;
		}
	}

	for (i = 0; i <= 6; i++) {

		hero = get_hero(i);

		if ((hero->typus != HERO_TYPE_NONE) && (hero->group_id == gs_active_group_id)) {

			hero->action_id = FIG_ACTION_WAIT;
			hero->target_object_id = 0;

			/* FINAL FIGHT */
			if (g_current_fight_id == FIGHT_ID_F144) {

				if (hero == gs_main_acting_hero) {

					cb_x = g_current_fight->heroes[0].x;
					cb_y = g_current_fight->heroes[0].y;

					hero->viewdir = g_current_fight->heroes[0].viewdir;

				} else {
					do {
						hero_pos = random_schick(6);

						cb_x = g_current_fight->heroes[hero_pos].x;
						cb_y = g_current_fight->heroes[hero_pos].y;
						hero->viewdir = g_current_fight->heroes[hero_pos].viewdir;

					} while (get_cb_val(cb_x, cb_y) != 0);
				}
			} else {

				cb_x = g_current_fight->heroes[i].x;
				cb_y = g_current_fight->heroes[i].y;
				hero->viewdir = g_current_fight->heroes[i].viewdir;
#if FIX_0461
				/* Fix 461: in vier Kaempfen haben zwei Helden dasselbe Startfeld. Der zweite stand nicht auf dem Feld,
				 * kam nie zum Zug und war kein Ziel; fielen alle anderen, endete der Kampf nie. */
				fix_free_start_square(&cb_x, &cb_y);
#endif
			}

			/* heroes sleep until they appear */
#if FIX_0313
			/* Fix 313: beim Lagerueberfall ist die eingeteilte Wache wach (gs_camp_incident = Nummer der Wache,
			 * do_wildcamp()/do_area_camp() loeschen den Wert jetzt erst nach dem Kampf) */
			if (g_current_fight->heroes[i].round_appear &&
				!((gs_camp_incident >= 0) && (gs_camp_incident <= 2) &&
				((((g_current_fight_id == FIGHT_ID_CAMPFIGHT1) || (g_current_fight_id == FIGHT_ID_CAMPFIGHT2) ||
					(g_current_fight_id == FIGHT_ID_CAMPFIGHT3) || (g_current_fight_id == FIGHT_ID_CAMPFIGHT4)) &&
					(g_wildcamp_guards[gs_camp_incident] == i)) ||
				(((g_current_fight_id == FIGHT_ID_DCAMPFIGHT1) || (g_current_fight_id == FIGHT_ID_DCAMPFIGHT2) ||
					(g_current_fight_id == FIGHT_ID_DCAMPFIGHT3) || (g_current_fight_id == FIGHT_ID_DCAMPFIGHT4)) &&
					(g_area_camp_guards[gs_camp_incident] == i)))))
			{
#else
			if (g_current_fight->heroes[i].round_appear) {
#endif

				if (!hero->flags.dead) {
					hero->flags.asleep = 1;
				}
			}

#if !defined(__BORLANDC__)
			place_obj_on_cb(cb_x, cb_y, i + 1, hero->typus, hero->viewdir);
#else
			place_obj_on_cb(cb_x, cb_y, i + 1, (_AL = hero->typus, _AX), hero->viewdir);
#endif

			hero_pos = FIG_weapon_gfx_id_ranged(hero);

			if (hero_pos != WEAPON_GFX_ID_NONE) {
				g_fig_list_elem.nvf_no = g_nvftab_figures_rangeweapon[hero->actor_sprite_id - 1][hero_pos][hero->viewdir];
			} else {
				g_fig_list_elem.nvf_no = hero->viewdir;
			}

			g_fig_list_elem.figure = g_gfxtab_figures_main[hero->actor_sprite_id][0];
			g_fig_list_elem.cbx = cb_x;
			g_fig_list_elem.cby = cb_y;
			g_fig_list_elem.offsetx = 0;
			g_fig_list_elem.offsety = 0;

			if (hero->flags.dead) {

				/* hero is dead */
				g_fig_list_elem.nvf_no = g_nvftab_figures_dead[hero->actor_sprite_id];
				g_fig_list_elem.offsetx = g_gfxtab_offsets_main[hero->actor_sprite_id][4].x;
				g_fig_list_elem.offsety = g_gfxtab_offsets_main[hero->actor_sprite_id][4].y;

			} else if (hero->flags.asleep || hero->flags.unconscious) {

				/* hero is asleep or unconscious */
				g_fig_list_elem.nvf_no = g_nvftab_figures_unconscious[hero->actor_sprite_id] + hero->viewdir;
				g_fig_list_elem.offsetx = g_gfxtab_offsets_unconscious[hero->actor_sprite_id][hero->viewdir].x;
				g_fig_list_elem.offsety = g_gfxtab_offsets_unconscious[hero->actor_sprite_id][hero->viewdir].y;
			}


			g_fig_list_elem.height = 40;
			g_fig_list_elem.width = 32;
			g_fig_list_elem.x1 = 0;
			g_fig_list_elem.y1 = 0;
			g_fig_list_elem.x2 = 31;
			g_fig_list_elem.y2 = 39;

			/* in the next line, value 0 (hero) would make better sense.
			 * however, the apparently only read operation checks for ==1, so the value 2 does not make a difference */
			g_fig_list_elem.is_enemy = 2;

			g_fig_list_elem.actor_sprite_id = hero->actor_sprite_id;
			g_fig_list_elem.reload = -1;
			g_fig_list_elem.ani_track_id_weapon = FANI_TRACK_ID_NONE;
			g_fig_list_elem.ani_track_id_base = FANI_TRACK_ID_NONE;
			g_fig_list_elem.gfxbuf = g_fightobj_buf_seek_ptr;
			g_fig_list_elem.object_id = 0;
			g_fightobj_buf_seek_ptr += 0x508;
			g_fightobj_buf_freespace -= 0x508L;
			g_fig_list_elem.z = 99;
			g_fig_list_elem.visible = 1;
			g_fig_list_elem.double_size = -1;

			get_hero(i)->fighter_id = FIG_add_to_list(-1);
		}
	}
}
