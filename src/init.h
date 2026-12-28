/**
 * \file init.h
 * \brief initialization
 *
 * Copyright (c) 2000 Robert Ruehlmann
 *
 * This software may be copied and distributed for educational, research,
 * and not for profit purposes provided that this copyright and statement
 * are included in all such copies.
 */

#ifndef INCLUDED_INIT_H
#define INCLUDED_INIT_H

#include "h-basic.h"
#include "z-bitflag.h"
#include "z-file.h"
#include "z-rand.h"
#include "z-util.h"
#include "datafile.h"
#include "object.h"

/** A level of severity for a non-O critical */
struct critical_level {
	struct critical_level *next;
	int cutoff;		/**< powers less than this and not in a previous
					level are included; ignored for the
					last level */
	int mult;		/**< damage multiplier for this level */
	int add;		/**< additive damage for this level */
	int msgt;		/**< message type to use for this level */
};

/** A level of severity for an O critical */
struct o_critical_level {
	struct o_critical_level *next;
	unsigned int chance;		/**< one in chance of this level unless
						this is the last level; the rest
						go to the next level */
	unsigned int added_dice;	/**< number of dice added for this
						level */
	int msgt;			/**< message type to use for this
						level */
};

/**
 * Information about maximal indices of certain arrays.
 *
 * This will become a list of "all" the game constants - NRM
 */
struct angband_constants
{
	/* Array bounds etc, set on parsing edit files */
	uint16_t store_max;	/**< Maximum number of stores */
	uint16_t trap_max;	/**< Maximum number of trap kinds */
	uint16_t k_max;		/**< Maximum number of object base kinds */
	uint16_t a_max;		/**< Maximum number of artifact kinds */
	uint16_t e_max;		/**< Maximum number of ego-item kinds */
	uint16_t r_max;		/**< Maximum number of monster races */
	uint16_t mp_max;	/**< Maximum number of monster pain message sets */
	uint16_t s_max;		/**< Maximum number of magic spells */
	uint16_t pit_max;	/**< Maximum number of monster pit types */
	uint16_t act_max;	/**< Maximum number of activations for randarts */
	uint8_t curse_max;	/**< Maximum number of curses */
	uint8_t slay_max;	/**< Maximum number of slays */
	uint8_t brand_max;	/**< Maximum number of brands */
	uint16_t mon_blows_max;	/**< Maximum number of monster blows */
	uint16_t blow_methods_max;	/**< Maximum number of monster blow methods */
	uint16_t blow_effects_max;	/**< Maximum number of monster blow effects */
	uint16_t equip_slots_max;	/**< Maximum number of player equipment slots */
	uint16_t profile_max;	/**< Maximum number of cave_profiles */
	uint16_t quest_max;	/**< Maximum number of quests */
	uint16_t projection_max;	/**< Maximum number of projection types */
	uint16_t calculation_max;	/**< Maximum number of object power calculations */
	uint16_t property_max;	/**< Maximum number of object properties */
	uint16_t simple_kind_max;
				/**< Maximum number of object kinds from
					object.txt */
	uint16_t ordinary_kind_max;
				/**< Maximum number of object kinds from
					object.txt and class.txt */
	uint16_t shape_max;	/**< Maximum number of player shapes */

	/* Maxima of things on a given level, read from constants.txt */
	uint16_t level_monster_max;	/**< Maximum number of monsters on a given level */

	/* Monster generation constants, read from constants.txt */
	uint16_t alloc_monster_chance;	/**< 1/per-turn-chance of generation */
	uint16_t level_monster_min;	/**< Minimum number generated */
	uint16_t town_monsters_day;	/**< Townsfolk generated - day */
	uint16_t town_monsters_night;	/**< Townsfolk generated  - night */
	uint16_t repro_monster_max;	/**< Maximum breeders on a level */
	uint16_t ood_monster_chance;	/**< Chance of OoD monster is 1 in this */
	uint16_t ood_monster_amount;	/**< Max number of levels OoD */
	uint16_t monster_group_max;	/**< Maximum size of a group */
	uint16_t monster_group_dist;	/**< Max dist of a group from a related group */

	/* Monster gameplay constants, read from constants.txt */
	uint16_t glyph_hardness;	/**< How hard for a monster to break a glyph */
	uint16_t repro_monster_rate;	/**< Monster reproduction rate-slower */
	uint16_t life_drain_percent;	/**< Percent of player life drained */
	uint16_t flee_range;		/**< Monsters run this many grids out of view */
	uint16_t turn_range;		/**< Monsters turn to fight closer than this */

	/* Dungeon generation constants, read from constants.txt */
	uint16_t level_room_max;	/**< Maximum number of rooms on a level */
	uint16_t level_door_max;	/**< Maximum number of potential doors on a level */
	uint16_t wall_pierce_max;	/**< Maximum number of potential wall piercings */
	uint16_t tunn_grid_max;		/**< Maximum number of tunnel grids */
	uint16_t room_item_av;		/**< Average number of items in rooms */
	uint16_t both_item_av;		/**< Average number of items in random places */
	uint16_t both_gold_av;		/**< Average number of money items */
	uint16_t level_pit_max;		/**< Maximum number of pits on a level */

	/* World shape constants, read from constants.txt */
	uint16_t max_depth;	/**< Maximum dungeon level */
	uint16_t day_length;	/**< Number of turns from dawn to dawn */
	uint16_t dungeon_hgt;	/**< Maximum number of vertical grids on a level */
	uint16_t dungeon_wid;	/**< Maximum number of horizontical grids on a level */
	uint16_t town_hgt;	/**< Maximum number of vertical grids in the town */
	uint16_t town_wid;	/**< Maximum number of horizontical grids in the town */
	uint16_t feeling_total;	/**< Total number of feeling squares per level */
	uint16_t feeling_need;	/**< Squares needed to see to get first feeling */
	uint16_t stair_skip;	/**< Number of levels to skip for each down stair */
	uint16_t move_energy;	/**< Energy the player or monster needs to move */

	/* Carrying capacity constants, read from constants.txt */
	uint16_t pack_size;		/**< Maximum number of pack slots */
	uint16_t quiver_size;		/**< Maximum number of quiver slots */
	uint16_t quiver_slot_size;	/**< Maximum number of missiles per quiver slot */
	uint16_t thrown_quiver_mult;	/**< Size multiplier for non-ammo in quiver */
	uint16_t floor_size;		/**< Maximum number of items per floor grid */

	/* Store parameters, read from constants.txt */
	uint16_t store_inven_max;	/**< Maximum number of objects in store inventory */
	uint16_t store_turns;		/**< Number of turns between turnovers */
	uint16_t store_shuffle;		/**< 1/per-day-chance of owner changing */
	uint16_t store_magic_level;	/**< Level for apply_magic() in normal stores */

	/* Object creation constants, read from constants.txt */
	uint16_t max_obj_depth;	/**< Maximum depth used in object allocation */
	uint16_t great_obj;	/**< 1/chance of inflating the requested object level */
	uint16_t great_ego;	/**< 1/chance of inflating the requested ego item level */
	uint16_t fuel_torch;	/**< Maximum amount of fuel in a torch */
	uint16_t fuel_lamp;	/**< Maximum amount of fuel in a lantern */
	uint16_t default_lamp;	/**< Default amount of fuel in a lantern  */

	/* Player constants, read from constants.txt */
	uint16_t max_sight;	/**< Maximum visual range */
	uint16_t max_range;	/**< Maximum missile and spell range */
	uint16_t start_gold;	/**< Amount of gold the player starts with */
	uint16_t food_value;	/**< Number of turns 1% of food lasts */
	uint16_t lore_cast_threshold;
				/**< Number of casts that have to be observed
					before knowing frequency for lore */

	/*
	 * Constants for non-O melee critical calculations; read from
	 * constants.txt
	 */
	/**
	 * Additive adjustment to to-hit used in the non-O melee critical
	 * calculations when the monster is debuffed (see player-attack.c's
	 * is_debuffed() for the definition of debuffed)
	 */
	int m_crit_debuff_toh;
	/**
	 * Scale factor applied to the weapon's weight to calculate one of
	 * the terms that is summed up to get the threshold for a non-O melee
	 * critical (higher threshold means more criticals)
	 */
	int m_crit_chance_weight_scl;
	/**
	 * Scale factor applied to the to-hit (player's state.to_h plus the
	 * to-hit from the weapon and, if the target is debuffed,
	 * m_crit_debuff_toh) to calculate one of the terms that is summed up
	 * to get the threshold for a non-O melee critical (higher threshold
	 * means more criticals)
	 */
	int m_crit_chance_toh_scl;
	/**
	 * Scale factor applied to the player's level to calculate one of
	 * the terms that is summed up to get the threshold for a non-O melee
	 * critical (higher threshold means more criticals)
	 */
	int m_crit_chance_level_scl;
	/**
	 * Scale factor applied to the player's skills[SKILLS_TO_HIT_MELEE]
	 * to calculate one of the terms that is summed up to get the threshold
	 * for a non-O melee critical (higher threshold means more criticals)
	 */
	int m_crit_chance_toh_skill_scl;
	/**
	 * Base threshold value for non-O melee criticals; the terms related
	 * to m_crit_chance_weight_scl, m_crit_chance_toh_scl,
	 * m_crit_chance_level_scl, and m_crit_chance_toh_skill_scl are added
	 * to the base to get the final threshold (higher threshold means more
	 * criticals)
	 */
	int m_crit_chance_offset;
	/**
	 * A non-O melee critical occurs if m_crit_level_head is not NULL and
	 * randint1(m_crit_chance_range) rolls a value that is less than or
	 * equal to the threshold for a critical (see m_crit_chance_offset for
	 * how the threshold is calculated)
	 */
	int m_crit_chance_range;
	/**
	 * Scale factor for the weapon's weight to calculate one of the terms
	 * summed up to get a non-O melee critical's power; that power is used
	 * to look up the critical's effects in m_crit_level_head
	 */
	int m_crit_power_weight_scl;
	/**
	 * randint1(m_crit_power_random) is the random roll that is one of the
	 * terms summed up to get a non-O melee critical's power; that power
	 * is used to look up the critical's effects in m_crit_level_head.
	 */
	int m_crit_power_random;
	/**
	 * A linked list of the non-O melee critical levels; ordered such that
	 * the values of the cutoff field strictly increase
	 */
	struct critical_level *m_crit_level_head;

	/*
	 * Constants for non-O ranged critical calculations; read from
	 * constants.txt
	 */
	/**
	 * Additive adjustment to to-hit used in the non-O ranged critical
	 * calculations when the monster is debuffed (see player-attack.c's
	 * is_debuffed() for the definition of debuffed)
	 */
	int r_crit_debuff_toh;
	/**
	 * Scale factor applied to the missile's weight to calculate one of
	 * the terms that is summed up to get the threshold for a non-O ranged
	 * critical (higher threshold means more criticals)
	 */
	int r_crit_chance_weight_scl;
	/**
	 * Scale factor applied to the to-hit (player's state.to_h plus the
	 * to-hit from the missile and, if present, launcher and, if the
	 * target is debuffed, r_crit_debuff_toh) to calculate one of the
	 * terms that is summed up to get the threshold for a non-O ranged
	 * critical (higher threshold means more criticals)
	 */
	int r_crit_chance_toh_scl;
	/**
	 * Scale factor applied to the player's level to calculate one of
	 * the terms that is summed up to get the threshold for a non-O ranged
	 * critical (higher threshold means more criticals)
	 */
	int r_crit_chance_level_scl;
	/**
	 * Scale factor applied to the player's skills[SKILLS_TO_HIT_BOW]
	 * to calculate one of the terms that is summed up to get the threshold
	 * for a non-O ranged critical from a launched missile (higher
	 * threshold means more criticals)
	 */
	int r_crit_chance_launched_toh_skill_scl;
	/**
	 * Scale factor applied to the player's skills[SKILLS_TO_HIT_THROW]
	 * to calculate one of the terms that is summed up to get the threshold
	 * for a non-O ranged critical from a thrown missile (higher threshold
	 * means more criticals)
	 */
	int r_crit_chance_thrown_toh_skill_scl;
	/**
	 * Base threshold value for non-O ranged criticals; the terms related
	 * to r_crit_chance_weight_scl, r_crit_chance_toh_scl,
	 * r_crit_chance_level_scl, r_crit_chance_launched_toh_skill_scl
	 * (if the attack is with a launched missile), and
	 * r_crit_chance_thrown_toh_skill_scl (if the attack is with a thrown
	 * missile) are added to the base to get the final threshold (higher
	 * threshold means more criticals)
	 */
	int r_crit_chance_offset;
	/**
	 * A non-O ranged critical occurs if r_crit_level_head is not NULL and
	 * randint1(r_crit_chance_range) rolls a value that is less than or
	 * equal to the threshold for a critical (see r_crit_chance_offset for
	 * how the threshold is calculated)
	 */
	int r_crit_chance_range;
	/**
	 * Scale factor for the missile's weight to calculate one of the terms
	 * summed up to get a non-O ranged critical's power; that power is used
	 * to look up the critical's effects in r_crit_level_head
	 */
	int r_crit_power_weight_scl;
	/**
	 * randint1(r_crit_power_random) is the random roll that is one of the
	 * terms summed up to get a non-O ranged critical's power; that power
	 * is used to look up the critical's effects in r_crit_level_head.
	 */
	int r_crit_power_random;
	/**
	 * A linked list of the non-O ranged critical levels; ordered such that
	 * the values of the cutoff field strictly increase
	 */
	struct critical_level *r_crit_level_head;

	/*
	 * Constants for O melee critical calculations; read from
	 * constants.txt
	 */
	/**
	 * Additive adjustment to the result of chance_of_melee_hit_base() used
	 * in the O melee critical calculations when the monster is debuffed
	 * (see player-attack.c's is_debuffed() for the definition of debuffed)
	 */
	int o_m_crit_debuff_toh;
	/**
	 * Numerator of a rational scale factor applied to the chance of hit
	 * to get the "power" for O melee critical calculations
	 */
	int o_m_crit_power_toh_scl_num;
	/**
	 * Denominator of a rational scale factor applied to the chance of hit
	 * to get the "power" for O melee critical calculations
	 */
	int o_m_crit_power_toh_scl_den;
	/**
	 * An O melee critical occurs if o_m_crit_level_head is not NULL and
	 * randint1(p * o_m_crit_chance_power_scl_den + o_m_crit_chance_add_den)
	 * is less than or equal to p * o_m_crit_change_power_scl_num, where p
	 * is the "power" of the attack (chance of hit scaled by
	 * o_m_crit_power_toh_scl_num and then divided by
	 * o_m_crit_power_toh_scl_den)
	 */
	int o_m_crit_chance_power_scl_num;
	/**
	 * An O melee critical occurs if o_m_crit_level_head is not NULL and
	 * randint1(p * o_m_crit_chance_power_scl_den + o_m_crit_chance_add_den)
	 * is less than or equal to p * o_m_crit_change_power_scl_num, where p
	 * is the "power" of the attack (chance of hit scaled by
	 * o_m_crit_power_toh_scl_num and then divided by
	 * o_m_crit_power_toh_scl_den)
	 */
	int o_m_crit_chance_power_scl_den;
	/**
	 * An O melee critical occurs if o_m_crit_level_head is not NULL and
	 * randint1(p * o_m_crit_chance_power_scl_den + o_m_crit_chance_add_den)
	 * is less than or equal to p * o_m_crit_change_power_scl_num, where p
	 * is the "power" of the attack (chance of hit scaled by
	 * o_m_crit_power_toh_scl_num and then divided by
	 * o_m_crit_power_toh_scl_den)
	 */
	int o_m_crit_chance_add_den;
	/**
	 * A linked list of the O melee critical levels in the order they
	 * appear in constants.txt
	 */
	struct o_critical_level *o_m_crit_level_head;
	/**
	 * The expected number of dice to add when an O melee critical occurs;
	 * does not depend on the properties of the player or weapon so can do
	 * the calculation once, in obj-info.c, and remember it for future use
	 */
	struct my_rational o_m_max_added;

	/*
	 * Constants for O ranged critical calculations; read from
	 * constants.txt
	 */
	/**
	 * Additive adjustment to the result of chance_of_missile_hit_base()
	 * used in the O ranged critical calculations when the monster is
	 * debuffed (see player-attack.c's is_debuffed() for the definition of
	 * debuffed)
	 */
	int o_r_crit_debuff_toh;
	/**
	 * Numerator of a rational scale factor applied to the chance of hit
	 * to get the "power" for O ranged critical calculations with a launched
	 * missile
	 */
	int o_r_crit_power_launched_toh_scl_num;
	/**
	 * Denominator of a rational scale factor applied to the chance of hit
	 * to get the "power" for O ranged critical calculations with a launched
	 * missile
	 */
	int o_r_crit_power_launched_toh_scl_den;
	/**
	 * Numerator of a rational scale factor applied to the chance of hit
	 * to get the "power" for O ranged critical calculations with a thrown
	 * missile
	 */
	int o_r_crit_power_thrown_toh_scl_num;
	/**
	 * Denominator of a rational scale factor applied to the chance of hit
	 * to get the "power" for O ranged critical calculations with a thrown
	 * missile
	 */
	int o_r_crit_power_thrown_toh_scl_den;
	/**
	 * An O ranged critical occurs if o_r_crit_level_head is not NULL and
	 * randint1(p * o_r_crit_chance_power_scl_den + o_r_crit_chance_add_den)
	 * is less than or equal to p * o_r_crit_change_power_scl_num, where p
	 * is the "power" of the attack (scaled chance of hit)
	 */
	int o_r_crit_chance_power_scl_num;
	/**
	 * An O ranged critical occurs if o_r_crit_level_head is not NULL and
	 * randint1(p * o_r_crit_chance_power_scl_den + o_r_crit_chance_add_den)
	 * is less than or equal to p * o_r_crit_change_power_scl_num, where p
	 * is the "power" of the attack (scaled chance of hit)
	 */
	int o_r_crit_chance_power_scl_den;
	/**
	 * An O ranged critical occurs if o_r_crit_level_head is not NULL and
	 * randint1(p * o_r_crit_chance_power_scl_den + o_r_crit_chance_add_den)
	 * is less than or equal to p * o_r_crit_change_power_scl_num, where p
	 * is the "power" of the attack (scaled chance of hit)
	 */
	int o_r_crit_chance_add_den;
	/**
	 * A linked list of the O ranged critical levels in the order they
	 * appear in constants.txt
	 */
	struct o_critical_level *o_r_crit_level_head;
	/**
	 * The expected number of dice to add when an O ranged critical occurs;
	 * does not depend on the properties of the player or weapon so can do
	 * the calculation once, in obj-info.c, and remember it for future use
	 */
	struct my_rational o_r_max_added;

	/** Remember the largest hearing value from monster.txt. */
	int max_hearing;
};

/**
 * An initialization to be performed in init_angband() with the corresponding
 * clean up to be performed in cleanup_angband()
 */
struct init_module {
	const char *name;
	void (*init)(void);
	void (*cleanup)(void);
};

extern bool play_again;

extern const char *list_element_names[];
extern const char *list_obj_flag_names[];

extern struct angband_constants *z_info;

extern const char *ANGBAND_SYS;

extern char *ANGBAND_DIR_GAMEDATA;
extern char *ANGBAND_DIR_CUSTOMIZE;
extern char *ANGBAND_DIR_HELP;
extern char *ANGBAND_DIR_SCREENS;
extern char *ANGBAND_DIR_FONTS;
extern char *ANGBAND_DIR_TILES;
extern char *ANGBAND_DIR_SOUNDS;
extern char *ANGBAND_DIR_ICONS;
extern char *ANGBAND_DIR_USER;
extern char *ANGBAND_DIR_SAVE;
extern char *ANGBAND_DIR_PANIC;
extern char *ANGBAND_DIR_SCORES;
extern char *ANGBAND_DIR_ARCHIVE;

extern struct parser *init_parse_artifact(void);
extern struct parser *init_parse_ego(void);
extern struct parser *init_parse_object(void);
extern struct parser *init_parse_object_base(void);
extern struct parser *init_parse_pain(void);
extern struct parser *init_parse_pit(void);
extern struct parser *init_parse_monster(void);
extern struct parser *init_parse_vault(void);
extern struct parser *init_parse_chest_trap(void);
extern struct parser *init_parse_quest(void);

/* These are public primarily to facilitate writing test cases */
extern struct file_parser body_parser;
extern struct file_parser class_parser;
extern struct file_parser constants_parser;
extern struct file_parser feat_parser;
extern struct file_parser flavor_parser;
extern struct file_parser hints_parser;
extern struct file_parser history_parser;
extern struct file_parser names_parser;
extern struct file_parser player_property_parser;
extern struct file_parser p_race_parser;
extern struct file_parser realm_parser;
extern struct file_parser shape_parser;
extern struct file_parser trap_parser;
extern struct file_parser world_parser;

errr grab_effect_data(struct parser *p, struct effect *effect);
extern void init_file_paths(const char *config, const char *lib, const char *data);
extern void init_game_constants(void);
extern void init_arrays(void);
extern void create_needed_dirs(void);
extern bool init_angband(void);
extern void cleanup_angband(void);

#endif /* INCLUDED_INIT_H */
