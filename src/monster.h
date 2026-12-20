/**
 * \file monster.h
 * \brief Flags, structures and variables for monsters
 *
 * Copyright (c) 2007 Andi Sidwell
 * Copyright (c) 2010 Chris Carr
 *
 * This work is free software; you can redistribute it and/or modify it
 * under the terms of either:
 *
 * a) the GNU General Public License as published by the Free Software
 *    Foundation, version 2, or
 *
 * b) the "Angband licence":
 *    This software may be copied and distributed for educational, research,
 *    and not for profit purposes provided that this copyright and statement
 *    are included in all such copies.  Other copyrights may also apply.
 */
#ifndef MONSTER_MONSTER_H
#define MONSTER_MONSTER_H

#include "h-basic.h"
#include "z-bitflag.h"
#include "z-rand.h"
#include "cave.h"
#include "target.h"
#include "mon-timed.h"
#include "mon-blows.h"

/*** Monster flags ***/

/**
 * Special Monster Flags (all temporary)
 */
enum
{
	#define MFLAG(a, b) MFLAG_##a,
	#include "list-mon-temp-flags.h"
	#undef MFLAG
	MFLAG_MAX
};

#define MFLAG_SIZE                FLAG_SIZE(MFLAG_MAX)

#define mflag_has(f, flag)        flag_has_dbg(f, MFLAG_SIZE, flag, #f, #flag)
#define mflag_next(f, flag)       flag_next(f, MFLAG_SIZE, flag)
#define mflag_is_empty(f)         flag_is_empty(f, MFLAG_SIZE)
#define mflag_is_full(f)          flag_is_full(f, MFLAG_SIZE)
#define mflag_is_inter(f1, f2)    flag_is_inter(f1, f2, MFLAG_SIZE)
#define mflag_is_subset(f1, f2)   flag_is_subset(f1, f2, MFLAG_SIZE)
#define mflag_is_equal(f1, f2)    flag_is_equal(f1, f2, MFLAG_SIZE)
#define mflag_on(f, flag)         flag_on_dbg(f, MFLAG_SIZE, flag, #f, #flag)
#define mflag_off(f, flag)        flag_off(f, MFLAG_SIZE, flag)
#define mflag_wipe(f)             flag_wipe(f, MFLAG_SIZE)
#define mflag_setall(f)           flag_setall(f, MFLAG_SIZE)
#define mflag_negate(f)           flag_negate(f, MFLAG_SIZE)
#define mflag_copy(f1, f2)        flag_copy(f1, f2, MFLAG_SIZE)
#define mflag_union(f1, f2)       flag_union(f1, f2, MFLAG_SIZE)
#define mflag_inter(f1, f2)       flag_inter(f1, f2, MFLAG_SIZE)
#define mflag_diff(f1, f2)        flag_diff(f1, f2, MFLAG_SIZE)

/**
 * Monster property and ability flags (race flags)
 */
enum
{
	#define RF(a, b, c) RF_##a,
	#include "list-mon-race-flags.h"
	#undef RF
	RF_MAX
};


/**
 * Categories for the monster race flags
 */
enum monster_flag_type {
	RFT_NONE = 0,	/**< placeholder flag */
	RFT_OBV,	/**< an obvious property */
	RFT_DISP,	/**< for display purposes */
	RFT_GEN,	/**< related to generation */
	RFT_NOTE,	/**< especially noteworthy for lore */
	RFT_BEHAV,	/**< behaviour-related */
	RFT_DROP,	/**< drop details */
	RFT_DET,	/**< detection properties */
	RFT_ALTER,	/**< environment shaping */
	RFT_RACE_N,	/**< types of monster (noun) */
	RFT_RACE_A,	/**< types of monster (adjective) */
	RFT_VULN,	/**< vulnerabilities with no corresponding resistance */
	RFT_VULN_I,	/**< vulnerabilities with a corresponding resistance */
	RFT_RES,	/**< elemental resistances */
	RFT_PROT,	/**< immunity from status effects */

	RFT_MAX
};

#define RF_SIZE                FLAG_SIZE(RF_MAX)

#define rf_has(f, flag)        flag_has_dbg(f, RF_SIZE, flag, #f, #flag)
#define rf_next(f, flag)       flag_next(f, RF_SIZE, flag)
#define rf_count(f)            flag_count(f, RF_SIZE)
#define rf_is_empty(f)         flag_is_empty(f, RF_SIZE)
#define rf_is_full(f)          flag_is_full(f, RF_SIZE)
#define rf_is_inter(f1, f2)    flag_is_inter(f1, f2, RF_SIZE)
#define rf_is_subset(f1, f2)   flag_is_subset(f1, f2, RF_SIZE)
#define rf_is_equal(f1, f2)    flag_is_equal(f1, f2, RF_SIZE)
#define rf_on(f, flag)         flag_on_dbg(f, RF_SIZE, flag, #f, #flag)
#define rf_off(f, flag)        flag_off(f, RF_SIZE, flag)
#define rf_wipe(f)             flag_wipe(f, RF_SIZE)
#define rf_setall(f)           flag_setall(f, RF_SIZE)
#define rf_negate(f)           flag_negate(f, RF_SIZE)
#define rf_copy(f1, f2)        flag_copy(f1, f2, RF_SIZE)
#define rf_union(f1, f2)       flag_union(f1, f2, RF_SIZE)
#define rf_comp_union(f1, f2)  flag_comp_union(f1, f2, RF_SIZE)
#define rf_inter(f1, f2)       flag_inter(f1, f2, RF_SIZE)
#define rf_diff(f1, f2)        flag_diff(f1, f2, RF_SIZE)


/**
 * Monster spell flag indices
 */
enum
{
    #define RSF(a, b) RSF_##a,
    #include "list-mon-spells.h"
    #undef RSF
};

#define RSF_SIZE               FLAG_SIZE(RSF_MAX)


/**
 * The monster flag structure
 */
struct monster_flag {
	uint16_t index;			/**< the RF_ index */
	uint16_t type;			/**< RFT_ category */
	const char *desc;		/**< lore description */
};

/**
 * Monster blows
 */
struct monster_blow {
	struct monster_blow *next;	/**< Unused after parsing */

	struct blow_method *method;	/**< Method */
	struct blow_effect *effect;	/**< Effect */
	random_value dice;		/**< Damage dice */
	int times_seen;			/**< Sightings of the blow (lore only) */
};

/**
 * Monster pain messages
 */
struct monster_pain {
	const char *messages[7];	/**< Messages, missing the starting
						subject, to use when a monster
						is damaged; see message_pain()
						for how a message is selected
						from the set of 7 */
	int pain_idx;			/**< The index that monster_base.txt
						uses to link to a set of
						messages */

	struct monster_pain *next;
};


/**
 * Monster spell levels
 */
struct monster_spell_level {
	struct monster_spell_level *next;

	int power;			/**< Spell power at which this level starts */
	char *lore_desc;		/**< Description of the attack used in lore text */
	uint8_t lore_attr;		/**< Color of the attack used in lore text */
	uint8_t lore_attr_resist;	/**< Color used in lore text when resisted */
	uint8_t lore_attr_immune;	/**< Color used in lore text when resisted strongly */
	char *message;			/**< Description of the attack */
	char *blind_message;		/**< Description of the attack if unseen */
	char *miss_message;		/**< Description of a missed attack */
	char *save_message;		/**< Message on passing saving throw, if any */
};

/**
 * Monster spell types
 */
struct monster_spell {
	struct monster_spell *next;

	uint16_t index;				/**< Numerical index (RSF_FOO) */
	int msgt;				/**< Flag for message colouring */
	int hit;				/**< To-hit level for the attack */
	struct effect *effect;			/**< Effect(s) of the spell */
	struct monster_spell_level *level;	/**< Details dependent on the spell's power */
};


/**
 * Values for struct monster_altmsg's msg_type field
 */
enum monster_altmsg_type {
	MON_ALTMSG_SEEN,	/**< override the message field from the
					relevant struct monster_spell_level */
	MON_ALTMSG_UNSEEN,	/**< override the blind_message field from the
					relevant struct monster_spell_level */
	MON_ALTMSG_MISS		/**< override the miss_message field from the
					relevant struct monster_spell_level */
};
/**
 * Alternate spell message for a particular monster
 */
struct monster_altmsg {
	struct monster_altmsg *next;

	char *message;				/**< The alternate text;
							"" for no message */
	enum monster_altmsg_type msg_type;	/**< Which of the spell's
							messages to override */
	uint16_t index;				/**< The spell's numerical
							index (RSF_FOO) */
};


/**
 * Base monster type
 */
struct monster_base {
	struct monster_base *next;

	char *name;			/**< Name for recognition in code */
	char *text;			/**< In-game name */
	bitflag flags[RF_SIZE];         /**< Flags */
	wchar_t d_char;			/**< Default monster character */
	struct monster_pain *pain;	/**< Pain messages */
};


/**
 * Hold a specific item drop for a type of monster; configured by a
 * drop: or drop-base: directive in monster.txt
 */
struct monster_drop {
	struct monster_drop *next;
	struct object_kind *kind;	/**< Points to the kind to be dropped;
						if NULL, drop any kind that
						belongs to tval */
	unsigned int tval;		/**< Drop any kind from tval if kind
						is NULL; is zero when kind is
						not NULL */
	unsigned int percent_chance;	/**< The chance that this drop is
						included with the rest of the
						monster's drops */
	unsigned int min;		/**< The stack dropped will have
						min + randint0(max - min)
						items unless the item is
						an artifact */
	unsigned int max;		/**< The stack dropped will have
						min + randint0(max - min)
						items unless the item is
						an artifact */
};

enum monster_group_role {
	MON_GROUP_LEADER,
	MON_GROUP_SERVANT,
	MON_GROUP_BODYGUARD,
	MON_GROUP_MEMBER,
	MON_GROUP_SUMMON
};

/**
 * Monster friends (specific monster)
 */
struct monster_friends {
	struct monster_friends *next;
	char *name;			/**< Used transiently during
						initialization; otherwise it
						is NULL; during initialization,
						it will either be "same" to
						use the same monster type as
						the monster who has this
						friend or the name of the
						type of monster */
	struct monster_race *race;	/**< The type of monster */
	enum monster_group_role role;	/**< The role this friend plays in the
						group  */
	unsigned int percent_chance;	/**< Chance this friend
						appears alongside the monster
						who has it as a friend; note
						that subsequent tests can
						reject this friend after that
						initial dice roll */
	unsigned int number_dice;	/**< The number of this type of friend
						that will appear is a random
						roll of number_dice dice each
						with number_side sides;
						additional conditions in
						place_friends() may reduce that
						number */
	unsigned int number_side;	/**< The number of this type of friend
						that will appear is a random
						roll of number_dice dice each
						with number_side sides;
						additional conditions in
						place_friends() may reduce that
						number */
};

/**
 * Monster friends (general type)
 */
struct monster_friends_base {
	struct monster_friends_base *next;
	struct monster_base *base;	/**< The monster base that the friend
						has */
	enum monster_group_role role;	/**< The role this friend plays in the
						group */
	unsigned int percent_chance;	/**< Chance this friend appears
						alongside the monster who has
						it as a friend; note that
						susequent tests can reject
						this friend after that initial
						dice roll */
	unsigned int number_dice;	/**< The number of this type of friend
						that will appear is a random
						roll of number_dice dice each
						with number_side sides;
						additional conditions in
						place_friends() may reduce that
						number */
	unsigned int number_side; 	/**< The number of this type of friend
						that will appear is a random
						roll of number_dice dice each
						with number_side sides;
						additional conditions in
						place_friends() may reduce that
						number */
};

/**
 * Monster group info
 */
struct monster_group_info {
	int index;			/**< The index for the group in the
						cave's monster_groups array */
	enum monster_group_role role;
};

/**
 * Array indices with a terminating array size element for struct monster's
 * group_info field
 */
enum monster_group_type {
	PRIMARY_GROUP,
	SUMMON_GROUP,
	GROUP_MAX
};

/**
 * Linked list entry for types of objects a monster may mimic
 */
struct monster_mimic {
	struct monster_mimic *next;
	struct object_kind *kind;
};

/**
 * Linked list entry for shapes that a monster can temporarily transform into
 */
struct monster_shape {
	struct monster_shape *next;
	char *name;			/**< Used transiently during
						initialization and is NULL
						after that; during
						initialization it is the name
						of the monster base or monster
						race of the shape */
	struct monster_race *race;	/**< Points to the monster race of the
						shape; if not NULL, base will
						be NULL */
	struct monster_base *base;	/**< Points to the monster base which
						the shape must have; if not
						NULL, race will be NULL */
};

/**
 * Monster "race" information
 *
 * Note that "d_attr" and "d_char" are used for MORE than "visual" stuff.
 * Monster generation, see mon_restrict() and get_vault_monsters(), use
 * "d_char" as does banishment, see effect_handler_BANISH().  Pits that
 * select monsters by color look at "d_attr", see mon_pit_hook().
 *
 * Note that "cur_num" (and "max_num") represent the number of monsters
 * of the given race currently present (and allowed).  "cur_num" only accounts
 * for the original race of the monster and is not adjusted for shape changes.
 * Without persistent levels, cur_num is the number of monsters of the given
 * race on the current level (if in a Single Combat arena it is the number of
 * monsters on the level where Single Combat was cast).  With persistent levels,
 * the numbers are across all visited levels.  When a Single Combat arena is
 * active, the monster taken to the arena is only counted once even though it
 * appears both in the arena and in the level where Single Combat was cast.
 * "cur_num" and "max_num" are reset when a new player is created.
 *
 * Maybe "cur_num", and "max_num" should be moved out of this array since
 * they are not read from "monster.txt" and are the only fields affected by
 * the contents of the save file.
 */
struct monster_race {
	struct monster_race *next;

	unsigned int ridx;		/**< Index of this race in the r_info
						array */

	char *name;			/**< Name of the race; saving and
						retrieving monsters of this
						race from the save file uses
						this name */
	char *text;			/**< Description for monster lore */
	char *plural;			/**< Optional pluralized name */

	struct monster_base *base;	/**< Pointer to the base from which
						this race inherits properties */

	int avg_hp;			/**< Average HP for this creature */

	int ac;				/**< Armour Class */

	int sleep;			/**< Inactive counter (base) */
	int hearing;			/**< Monster sense of hearing (1-100, standard 20) */
	int smell;			/**< Monster sense of smell (0-50, standard 20) */
	int speed;			/**< Speed (normally 110) */
	int light;			/**< Light intensity */

	int mexp;			/**< Exp value for kill */

	int freq_innate;		/**< Innate spell frequency */
	int freq_spell;			/**< Other spell frequency */
	int spell_power;		/**< Power of spells */

	bitflag flags[RF_SIZE];         /**< Flags */
	bitflag spell_flags[RSF_SIZE];  /**< Spell flags */

	struct monster_blow *blow;	/**< Melee blows */

	int level;			/**< Level of creature */
	int rarity;			/**< Rarity of creature */

	uint8_t d_attr;			/**< Default monster attribute */
	wchar_t d_char;			/**< Default monster character */

	uint8_t max_num;		/**< Maximum population allowed */
	int cur_num;			/**< Current monster population */

	struct monster_altmsg *spell_msgs;
					/**< Linked list of alternate messages
						to override the generic ones */
	struct monster_drop *drops;	/**< Linked list of specific drops */

	struct monster_friends *friends;
					/**< Linked list of friends which have
						specific races */
	struct monster_friends_base *friends_base;
					/**< Linked list of friends which are
						only specified by the base */

	struct monster_mimic *mimic_kinds;
					/**< Linked list of object kinds a
						monster of this type may
						mimic */

	struct monster_shape *shapes;	/**< Linked list of shapes a monster
						of this type can temporarily
						transform into */
	int num_shapes;			/**< The number of entries in shapes */
};

/**
 * The portions of the player state a monster can learn
 */
struct monster_learned_player {
	bitflag flags[OF_SIZE];		/**< object flags applied to the
						player from the race or items */
	bitflag pflags[PF_SIZE];	/**< intrinsic player flags */
	int16_t res_level[ELEM_MAX];	/**< elemental resistances */
};

/**
 * Monster information, for a specific monster.
 *
 * Note: fy, fx constrain dungeon size to 256x256
 *
 * The "held_obj" field points to the first object of a stack
 * of objects (if any) being carried by the monster (see above).
 */
struct monster {
	struct monster_race *race;		/**< Monster's (current) race */
	struct monster_race *original_race;	/**< Changed monster's original race */
	int midx;				/**< Index in the cave's
							monsters array */

	struct loc grid;			/**< Location on map */

	int16_t hp;				/**< Current Hit points */
	int16_t maxhp;				/**< Max Hit points */

	int16_t m_timed[MON_TMD_MAX];		/**< Timed monster status effects */

	uint8_t mspeed;				/**< Monster "speed" */
	uint8_t energy;				/**< Monster "energy" */

	uint8_t cdis;				/**< Current distance from player */

	bitflag mflag[MFLAG_SIZE];		/**< Temporary monster flags */

	struct object *mimicked_obj;		/**< Object this monster is mimicking */
	struct object *held_obj;		/**< Linked list of objects being held (if any) */

	uint8_t attr;  				/**< Color index last used for drawing monster */

	struct monster_learned_player known_pstate;
						/**< Known player state */

	struct target target;			/**< Monster target */

	struct monster_group_info group_info[GROUP_MAX];
						/**< Monster group details */
	struct heatmap heatmap;			/**< Monster location heatmap */

	uint8_t min_range;			/**< What is the closest we want to be? */
	uint8_t best_range;			/**< How close do we want to be? */
};

/**
 * Array with z_info->mp_max elements; pain_messages[i] holds the messages
 * that a monster would use if its base was configured with a "pain:i" directive
 * in monster_base.txt; configured by pain.txt
 */
extern struct monster_pain *pain_messages;
/**
 * Linked list of possible monster spells; configured by monster_spell.txt
 */
extern struct monster_spell *monster_spells;
/**
 * Linked list of monster bases; configured by monster_base.txt.
 */
extern struct monster_base *rb_info;
/**
 * Array with z_info->r_max entries holding the types of monsters in the same
 * order as they are configured in monster.txt.
 */
extern struct monster_race *r_info;
/**
 * Points to the race of the monster casting a spell or being queried for
 * its spell-casting abilities; used in effect_value_base_spell_power() to
 * evaluate the monster's spell casting power in expressions that use
 * SPELL_POWER
 */
extern const struct monster_race *ref_race;

#endif /* !MONSTER_MONSTER_H */
