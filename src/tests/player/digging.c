/* player/digging.c */
/* Exercise aspects of players trying to tunnel. */

#include "unit-test.h"
#include "test-utils.h"
#include "cave.h"
#include "cmd-core.h"
#include "game-world.h"
#include "init.h"
#include "mon-make.h"
#include "object.h"
#include "obj-gear.h"
#include "obj-knowledge.h"
#include "obj-make.h"
#include "obj-pile.h"
#include "obj-tval.h"
#include "obj-util.h"
#include "player.h"
#include "player-birth.h"
#include "player-path.h"
#include "player-util.h"


static struct object *setup_object(int tval, int sval, int num) {
	struct object_kind *kind = lookup_kind(tval, sval);
	struct object *obj = NULL;

	if (kind) {
		obj = object_new();
		object_prep(obj, kind, 0, MINIMISE);
		obj->number = num;
		obj->known = object_new();
		object_set_base_known(player, obj);
		object_touch(player, obj);
	}
	return obj;
}


int setup_tests(void **state) {
	struct player_class *caster_class = NULL, *cursor_class;
	struct object *obj;

	set_file_paths();
	init_angband();
#ifdef UNIX
	/* Necessary for creating the randart file. */
	create_needed_dirs();
#endif

	/*
	 * Set up the player with a class that allows spells at the start.
	 * Do not use a class with the COMBAT_REGEN player flag.
	 */
	for (cursor_class = classes; cursor_class;
			cursor_class = cursor_class->next) {
		if (!pf_has(cursor_class->pflags, PF_COMBAT_REGEN)
				&& cursor_class->magic.spell_first == 1
				&& cursor_class->magic.books) {
			caster_class = cursor_class;
			break;
		}
	}
	if (!player_make_simple(NULL,
			(caster_class) ? caster_class->name : NULL, "Tester")) {
		cleanup_angband();
		return 1;
	}

	/*
	 * Set up a weapon that will positively affect hit points and mana.
	 * Equip it.
	 */
	obj = setup_object(TV_SWORD, 1, 1);
	if (!obj) {
		cleanup_angband();
		return 1;
	}
	if (obj->to_h < 8) {
		obj->to_h = 8;
	}
	if (obj->to_d < 8) {
		obj->to_d = 8;
	}
	obj->modifiers[OBJ_MOD_STR] = 0;
	obj->modifiers[OBJ_MOD_INT] = 6;
	obj->modifiers[OBJ_MOD_WIS] = 6;
	obj->modifiers[OBJ_MOD_CON] = 6;
	obj->modifiers[OBJ_MOD_TUNNEL] = 0;
	if (inven_carry_okay(obj)) {
		int slot = wield_slot(obj);

		if (!slot_object(player, slot)) {
			++player->upkeep->equip_cnt;
		}

		player->body.slots[slot].obj = obj;
		object_learn_on_wield(player, obj);
		pile_insert_end(&player->gear, obj);
		pile_insert_end(&player->gear_k, obj->known);
	} else {
		if (obj->known) {
			object_free(obj->known);
		}
		object_free(obj);
		cleanup_angband();
		return 1;
	}

	/*
	 * Set up a weapon that will be better for digging than the previous
	 * weapon but will not affect hit points or mana.  Leave that in the
	 * pack.
	 */
	obj = setup_object(TV_DIGGING, 1, 1);
	if (!obj) {
		cleanup_angband();
		return 1;
	}
	obj->to_h = 0;
	obj->to_d = 0;
	obj->modifiers[OBJ_MOD_STR] = 2;
	obj->modifiers[OBJ_MOD_INT] = 0;
	obj->modifiers[OBJ_MOD_WIS] = 0;
	obj->modifiers[OBJ_MOD_CON] = 0;
	obj->modifiers[OBJ_MOD_TUNNEL] = 4;
	if (inven_carry_okay(obj)) {
		object_learn_on_wield(player, obj);
		inven_carry(player, obj, true, false);
	} else {
		if (obj->known) {
			object_free(obj->known);
		}
		object_free(obj);
		cleanup_angband();
		return 1;
	}

	/*
	 * Set up some rings that will impact mana and hitpoints, but not
	 * tunneling.  Equip them.
	 */
	obj = setup_object(TV_RING, 1, 1);
	notnull(obj);
	obj->modifiers[OBJ_MOD_STR] = 0;
	obj->modifiers[OBJ_MOD_INT] = 4;
	obj->modifiers[OBJ_MOD_WIS] = 4;
	obj->modifiers[OBJ_MOD_CON] = 4;
	obj->modifiers[OBJ_MOD_TUNNEL] = 0;
	if (inven_carry_okay(obj)) {
		int slot = wield_slot(obj);

		if (!slot_object(player, slot)) {
			++player->upkeep->equip_cnt;
		}

		player->body.slots[slot].obj = obj;
		object_learn_on_wield(player, obj);
		pile_insert_end(&player->gear, obj);
		pile_insert_end(&player->gear_k, obj->known);
	} else {
		if (obj->known) {
			object_free(obj->known);
		}
		object_free(obj);
		cleanup_angband();
		return 1;
	}
	obj = setup_object(TV_RING, 1, 1);
	notnull(obj);
	obj->modifiers[OBJ_MOD_STR] = 0;
	obj->modifiers[OBJ_MOD_INT] = 2;
	obj->modifiers[OBJ_MOD_WIS] = 2;
	obj->modifiers[OBJ_MOD_CON] = 2;
	obj->modifiers[OBJ_MOD_TUNNEL] = 0;
	if (inven_carry_okay(obj)) {
		int slot = wield_slot(obj);

		if (!slot_object(player, slot)) {
			++player->upkeep->equip_cnt;
		}
		player->body.slots[slot].obj = obj;
		object_learn_on_wield(player, obj);
		pile_insert_end(&player->gear, obj);
		pile_insert_end(&player->gear_k, obj->known);
	} else {
		if (obj->known) {
			object_free(obj->known);
		}
		object_free(obj);
		cleanup_angband();
		return 1;
	}

	/*
	 * Set up a ring that will benefit tunneling, but will not affect mana
	 * or hitpoints.  Make it so its benefit to tunneling is less than
	 * weapon in the pack.  Leave the ring in the pack.
	 */
	obj = setup_object(TV_RING, 1, 1);
	notnull(obj);
	obj->modifiers[OBJ_MOD_STR] = 1;
	obj->modifiers[OBJ_MOD_INT] = 0;
	obj->modifiers[OBJ_MOD_WIS] = 0;
	obj->modifiers[OBJ_MOD_CON] = 0;
	obj->modifiers[OBJ_MOD_TUNNEL] = 3;
	if (inven_carry_okay(obj)) {
		inven_carry(player, obj, true, false);
	} else {
		if (obj->known) {
			object_free(obj->known);
		}
		object_free(obj);
		cleanup_angband();
		return 1;
	}

	return 0;
}


int teardown_tests(void *state) {
	cleanup_angband();
	return 0;
}


/*
 * Check that autoswapping for a digger in the pack and swapping back does not
 * have extra side effects on the player's state (namely the amount of current
 * hit and spell points).
 */
static int test_autoswap_side_effects_0(void *state) {
	int16_t old_chp, old_csp;

	if (player->cave) {
		cave_free(player->cave);
	}
	if (cave) {
		wipe_mon_list(cave, player);
		cave_free(cave);
	}
	cave = t_build_arena(9, 9);

	/* Give the player something difficult to dig. */
	square_set_feat(cave, loc(4, 4), FEAT_GRANITE);

	/* Put the player in the cave. */
	player_place(cave, player, loc(5, 4));
	player->cave = cave_new(cave->height, cave->width);
	player->cave->depth = cave->depth;
	mem_free(player->cave->objects);
	player->cave->objects = mem_zalloc((cave->obj_max + 1)
		* sizeof(struct object*));
	player->cave->obj_max = cave->obj_max;
	cave_illuminate(cave, true);
	character_dungeon = true;
	on_new_level();

	/* Rest until hit points and mana are fully recovered. */
	player->chp = player->mhp;
	player->chp_frac = 0;
	player->csp = player->msp;
	player->csp_frac = 0;
	old_chp = player->chp;
	old_csp = player->csp;

	/*
	 * Dig out the granite.  That should autoswap to what is in the pack,
	 * and then swap back.  There should be no effect on hit points or mana.
	 */
	cmdq_push(CMD_TUNNEL);
	cmd_set_arg_direction(cmdq_peek(), "direction", 4);
	cmdq_execute(CTX_GAME);
	eq(player->chp, old_chp);
	eq(player->chp_frac, 0);
	eq(player->csp, old_csp);
	eq(player->csp_frac, 0);

	/*
	 * Try pathfinding which will autoswap to determine the time cost
	 * to deal with rubble and then swap back.  There should be no effect
	 * on hit points or mana.
	 */
	(void)find_path(player, player->grid, loc(7, 7), NULL);
	eq(player->chp, old_chp);
	eq(player->chp_frac, 0);
	eq(player->csp, old_csp);
	eq(player->csp_frac, 0);

	if (player->cave) {
		cave_free(player->cave);
		player->cave = NULL;
	}
	wipe_mon_list(cave, player);
	cave_free(cave);
	cave = NULL;
	character_dungeon = false;

	ok;
}


/**
 * Like test_autoswap_side_effects_1(), but check that autoswapping the ring
 * rather than the weapon does not have side effects
 */
static int test_autoswap_side_effects_1(void *state) {
	struct object *obj;
	int16_t old_chp, old_csp;

	/*
	 * Weaken the weapon in the pack and strengthen the ring so the
	 * ring will be autoswapped.
	 */
	for (obj = player->gear; obj; obj = obj->next) {
		if (!object_is_equipped(player->body, obj)) {
			if (tval_is_melee_weapon(obj)) {
				--obj->modifiers[OBJ_MOD_STR];
				obj->modifiers[OBJ_MOD_TUNNEL] -= 2;
				object_learn_on_wield(player, obj);
			} else if (tval_is_ring(obj)) {
				obj->modifiers[OBJ_MOD_STR] += 2;
				obj->modifiers[OBJ_MOD_TUNNEL] += 3;
				object_learn_on_wield(player, obj);
			}
		}
	}

	if (player->cave) {
		cave_free(player->cave);
	}
	if (cave) {
		wipe_mon_list(cave, player);
		cave_free(cave);
	}
	cave = t_build_arena(9, 9);

	/* Give the player something difficult to dig. */
	square_set_feat(cave, loc(4, 4), FEAT_GRANITE);

	/* Put the player in the cave. */
	player_place(cave, player, loc(5, 4));
	player->cave = cave_new(cave->height, cave->width);
	player->cave->depth = cave->depth;
	mem_free(player->cave->objects);
	player->cave->objects = mem_zalloc((cave->obj_max + 1)
		* sizeof(struct object*));
	player->cave->obj_max = cave->obj_max;
	cave_illuminate(cave, true);
	character_dungeon = true;
	on_new_level();

	/* Rest until hit points and mana are fully recovered. */
	player->chp = player->mhp;
	player->chp_frac = 0;
	player->csp = player->msp;
	player->csp_frac = 0;
	old_chp = player->chp;
	old_csp = player->csp;

	/*
	 * Dig out the granite.  That should autoswap to what is in the pack,
	 * and then swap back.  There should be no effect on hit points or mana.
	 */
	cmdq_push(CMD_TUNNEL);
	cmd_set_arg_direction(cmdq_peek(), "direction", 4);
	cmdq_execute(CTX_GAME);
	eq(player->chp, old_chp);
	eq(player->chp_frac, 0);
	eq(player->csp, old_csp);
	eq(player->csp_frac, 0);

	/*
	 * Try pathfinding which will autoswap to determine the time cost
	 * to deal with rubble and then swap back.  There should be no effect
	 * on hit points or mana.
	 */
	(void)find_path(player, player->grid, loc(7, 7), NULL);
	eq(player->chp, old_chp);
	eq(player->chp_frac, 0);
	eq(player->csp, old_csp);
	eq(player->csp_frac, 0);

	if (player->cave) {
		cave_free(player->cave);
		player->cave = NULL;
	}
	wipe_mon_list(cave, player);
	cave_free(cave);
	cave = NULL;
	character_dungeon = false;

	ok;
}

const char *suite_name = "player/digging";
struct test tests[] = {
	{ "autoswap side effects 0", test_autoswap_side_effects_0 },
	{ "autoswap side effects 1", test_autoswap_side_effects_1 },
	{ NULL, NULL }
};
