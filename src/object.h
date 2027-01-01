/**
 * \file object.h
 * \brief basic object structs and enums
 */
#ifndef INCLUDED_OBJECT_H
#define INCLUDED_OBJECT_H

#include "z-type.h"
#include "z-quark.h"
#include "z-bitflag.h"
#include "z-dice.h"
#include "obj-properties.h"


/*** Game constants ***/

/**
 * Elements
 */
enum
{
	#define ELEM(a) ELEM_##a,
	#include "list-elements.h"
	#undef ELEM

	ELEM_MAX
};

#define ELEM_BASE_MIN  ELEM_ACID
#define ELEM_BASE_MAX  (ELEM_COLD + 1)
#define ELEM_HIGH_MIN  ELEM_POIS
#define ELEM_HIGH_MAX  (ELEM_DISEN + 1)

/**
 * Object origin kinds
 */

enum {
	#define ORIGIN(a, b, c) ORIGIN_##a,
	#include "list-origins.h"
	#undef ORIGIN

	ORIGIN_MAX
};


/*** Structures ***/

/**
 * Effect
 */
struct effect {
	struct effect *next;	/**< points to the next effect in this chain */
	uint16_t index;	/**< The effect index */
	dice_t *dice;	/**< Dice expression used in the effect */
	int y;		/**< Y coordinate or distance */
	int x;		/**< X coordinate or distance */
	int subtype;	/**< Projection type, timed effect type, etc. */
	int radius;	/**< Radius of the effect (if it has one) */
	int other;	/**< Extra parameter to be passed to the handler */
	char *msg;	/**< Message for death or whatever */
};

/**
 * Chests
 */
struct chest_trap {
	struct chest_trap *next;	/**< pointer to the next chest trap */
	char *name;			/**< name for the trap; displayed to
						the user when the chest has
						one known trap */
	int level;			/**< the trap can be applied to chests
						whose kind->level is greater
						than or equal to level */
	struct effect *effect;		/**< chain of effects that fires when
						the trap is triggered */
	int pval;			/**< difficulty to disarm */
	bool destroy;			/**< if true, the chest is destroyed
						when the trap triggers */
	bool magic;			/**< if true, test against the disarm
						magic skill when disarming;
						otherwise, test against the
						disarm physical skill */
	char *msg;			/**< message shown to the user when
						the trap is triggered */
	char *msg_death;		/**< recorded cause of death if the
						triggered trap kills the
						character */
};

/**
 * Brand type
 */
struct brand {
	char *code;		/**< name used to refer to this brand in data
					files other than brand.txt */
	char *name;		/**< name of the element for this brand */
	char *verb;		/**< verb used when a susceptible monster is hit */
	int resist_flag;	/**< the RF_ flag a monster must have to resist
					the brand; if RF_NONE (0), no monster
					resists  */
	int vuln_flag;		/**< the RF_ flag a monster must have to be
					especially vulnerable to the brand;
					if RF_NONE (0), no monster is
					especially vulnerable */
	int multiplier;		/**< damage multiplier, for non-O calculations,
					when the monster does not resist;
					the multiplier for especially
					vulnerable monsters is twice as large */
	int o_multiplier;	/**< damage multiplier, for O calculations,
					when the monster does not resist;
					the multiplier for especially
					vulnerable monsters is
					2 * (o_multiplier - 10) + 10 */
	int power;		/**< weighting in object power calculations;
					100 is neutral */
	struct brand *next;	/**< pointer to the next brand */
};

/**
 * Slay type
 */
struct slay {
	char *code;		/**< name used to refer to this slay in
					data files other than slay.txt */
	char *name;		/**< name describing the creatures slain */
	char *base;		/**< monsters whose base->name matches this
					string are susceptible; if NULL,
					susceptible monsters are determined
					only by race_flag */
	char *melee_verb;	/**< verb used when an affected monster is hit
					in melee */
	char *range_verb;	/**< verb used when an affected monster is hit
					by a ranged attack */
	int race_flag;		/**< monsters that have this RF_ flag will be
					susceptible */
	int multiplier;		/**< damage multiplier, for non-O calculations,
					when the monster is affected */
	int o_multiplier;	/**< damage multiplier, for O calculations,
					when the monster is affected */
	int power;		/**< weighting in object power calculations;
					100 is neutral */
	struct slay *next;	/**< pointer to the next slay */
};

/**
 * Curse type
 */
struct curse {
	struct curse *next;	/**< pointer to the next curse */
	char *name;		/**< name of the curse; not NULL for any curse
					that could appear on an item */
	bool *poss;		/**< an array of TV_MAX elements; poss[i] is
					true if the curse can be applied to the
					tval, i; otherwise, poss[i] is false */
	struct object *obj;	/**< points to an object structure which has
					the properties of the curse applied */
	char *conflict;		/**< hold names of curses that conflict with
					this curse; each name is surrounded
					by "|"s; if NULL there are no
					conflicting curses */
	bitflag conflict_flags[OF_SIZE];	/**< of_has(conflict_flags, f)
							is true for any OF_
							flag, f, that conflicts
							with this curse; all
							other bits in
							conflict_flags are
							off */
	char *desc;		/**< description of the curse; shown in the
					detailed information for an object
					when the object is known to have the
					curse */
};

enum {
	/**
	 * Bit flag for struct element_info's flags field; the item is
	 * vulnerable to destruction by the element described by the
	 * struct element_info; overridden by EL_INFO_IGNORE when both
	 * are on
	 */
	EL_INFO_HATES = 0x01,
	/**
	 * Bit flag for struct element_info's flags field; the item is
	 * immune to destruction by the element described by the struct
	 * element_info; overrides EL_INFO_HATES when both are on
	 */
	EL_INFO_IGNORE = 0x02,
	/**
	 * Bit flag for struct element_info's flags field; the resistance
	 * in the struct element_info's res_level field was added because
	 * of a KF_RAND_RES_POWER, KF_RAND_BASE_RES, KF_RAND_HI_RES kind flag
	 */
	EL_INFO_RANDOM = 0x04,
};

/**
 * Element info type
 */
struct element_info {
	int16_t res_level;	/**< resistance (1), vulnerability (-1), or
					immunity (3) conferred to the wielder
					of the object */
	bitflag flags;		/**< zero or a bitwise-or of one or more of
					EL_INFO_HATES, EL_INFO_IGNORE, or
					EL_INFO_RANDOM */
};

/**
 * Activation structure
 */
struct activation {
	struct activation *next;	/**< pointer to the next activation */
	char *name;			/**< the name used to refer to the
						activation from data files
						other than activation.txt */
	int index;			/**< is the zero-based index of this
						activation in the activations
						array (activations[0] is empty
						so the index should always be
						greater than zero and less than
						or equal to z_info->act_max) */
	bool aim;			/**< if true, the activation requires
						aiming; if false, it does not
						require aiming */
	int level;			/**< difficulty for triggering the
						activation */
	int power;			/**< relative power used for object
						power calculations; also used
						to calculate the recharge time
						when used for a random
						artifact */
	struct effect *effect;		/**< effect chain invoked when the
						activation is triggered */
	char *message;			/**< additional message to display when
						the activation is triggered;
						if NULL, no additional message
						is displayed; an artifact can
						use an alternate message:  see
						the alt_msg field in struct
						artifact */
	char *desc;			/**< when an object's activation is
						known, used to complete the
						phrase, "When used, it ", in
						the detailed information about
						the object */
};

extern struct activation *activations;

/**
 * Information about an object type, like rods, wands, etc.
 */
struct object_base {
	char *name;		/**< displayed name for the base; bases with
					NULL for the name are ignored */
	int tval;		/**< the index of the tval, a TV_ constant,
					corresponding to this base */
	struct object_base *next;	/**< pointer to the next base */
	int attr;		/**< index of the color to use when an item
					with this base is shown in most lists */
	bitflag flags[OF_SIZE];	/**< OF_ flags inherited by all kinds that use
					this base */
	bitflag kind_flags[KF_SIZE];		/**< KF_ flags inherited by
							all kinds that use
							this base */
	struct element_info el_info[ELEM_MAX];	/**< element information
							inherited by all kinds
							that use this base;
							in practice, only flags,
							and not res_level,
							may be non-zero and
							inherited */
	int break_perc;		/**< chance, as a percent, of breakage when
					thrown or fired */
	int max_stack;		/**< maximum number that can appear in a
					stack */
	int num_svals;		/**< number of object kinds that have this
					base */
};

extern struct object_base *kb_info;

/**
 * Information about an object kind, including player knowledge.
 *
 * TODO: split out the user-changeable bits into a separate struct so this
 * one can be read-only.
 */
struct object_kind {
	char *name;			/**< Displayed name for the kind */
	char *text;			/**< Description of the kind */

	struct object_base *base;	/**< Pointer to the structure
						describing this kind's
						general object type (tval) */

	struct object_kind *next;	/**< Pointer to the next object kind */
	uint32_t kidx;			/**< Kind's index in the k_info array */

	int tval;			/**< General object type (see TV_ macros) */
	int sval;			/**< Object sub-type  */

	random_value pval;		/**< Item extra-parameter */

	random_value to_h;		/**< Bonus to hit */
	random_value to_d;		/**< Bonus to damage */
	random_value to_a;		/**< Bonus to armor */
	int ac;				/**< Base armor */

	int dd;				/**< Damage dice */
	int ds;				/**< Damage sides */
	int weight;			/**< Weight, in 1/10lbs */

	int cost;			/**< Object base cost */

	bitflag flags[OF_SIZE];		/**< Flags */
	bitflag kind_flags[KF_SIZE];	/**< Kind flags */

	random_value modifiers[OBJ_MOD_MAX];
	struct element_info el_info[ELEM_MAX];

	bool *brands;			/**< If not NULL and brands[i] is true,
						the kind has the ith brand */
	bool *slays;			/**< If not NULL and slays[i] is true,
						the kind has the ith slay */
	int *curses;			/**< If not NULL and curses[i] is
						non-zero, the ith curse is
						present with power, curses[i] */

	uint8_t d_attr;			/**< Default object attribute */
	wchar_t d_char;			/**< Default object character */

	int alloc_prob;			/**< Allocation: commonness */
	int alloc_min;			/**< Highest normal dungeon level */
	int alloc_max;			/**< Lowest normal dungeon level */
	int level;			/**< Level (difficulty of activation) */

	struct activation *activation;	/**< Artifact-like activation */
	struct effect *effect;		/**< Effect this item produces (effects.c) */
	int power;			/**< Power of the item's effect */
	char *effect_msg;		/**< If activation is NULL, the message
						to display when the object
						is used; unless NULL, takes
						precedence over vis_msg */
	char *vis_msg;			/**< If activation is NULL, the message
						to display when the object
						is used and the character can
						see; if NULL and effect_msg
						is NULL, no message will be
						displayed */
	random_value time;		/**< Recharge time (rods/activation) */
	random_value charge;		/**< Number of charges (staves/wands) */

	int gen_mult_prob;		/**< Probability of generating more than one */
	random_value stack_size;	/**< Number to generate */

	struct flavor *flavor;		/**< Special object flavor (or zero) */

	quark_t note_aware;		/**< Quark number for autoinscription
						if aware; corresponding string
						is recorded in the savefile */
	quark_t note_unaware;		/**< Quark number for autoinscription
						if unware; corresponding string
						is recorded in the savefile */

	bool aware;			/**< Set if player is aware of the
						kind's effects; recorded in
						the savefile */
	bool tried;			/**< Set if kind has been tried;
						recorded in the savefile */
	uint8_t ignore;  		/**< Zero or bitwise-or of one or
						more of IGNORE_IF_AWARE and
						IGNORE_IF_UNAWARE; recorded
						in the savefile */
	bool everseen;			/**< Kind has been seen (to despoilify
						ignore menus); recorded in
						the savefile */
};

extern struct object_kind *k_info;
extern struct object_kind *unknown_item_kind;
extern struct object_kind *unknown_gold_kind;
extern struct object_kind *pile_kind;
extern struct object_kind *curse_object_kind;

/**
 * Unchanging information about an artifact
 */
struct artifact {
	char *name;	/**< Name of the artifact; appended after the base kind's name */
	char *text;	/**< Description of the artifact */

	uint32_t aidx;	/**< Artifact's index in the a_info and aup_info arrays */

	struct artifact *next;	/**< Pointer to the next artifact */

	int tval;	/**< General artifact type (see TV_ macros) */
	int sval;	/**< Artifact sub-type  */

	int to_h;	/**< Bonus to hit */
	int to_d;	/**< Bonus to damage */
	int to_a;	/**< Bonus to armor */
	int ac;		/**< Base armor */

	int dd;		/**< Base damage dice */
	int ds;		/**< Base damage sides */

	int weight;	/**< Weight in 1/10lbs */

	int cost;	/**< Artifact (pseudo-)worth */

	bitflag flags[OF_SIZE];			/**< Flags */

	int modifiers[OBJ_MOD_MAX];
	struct element_info el_info[ELEM_MAX];

	bool *brands;	/**< If not NULL and brands[i] is true, has the ith brand */
	bool *slays;	/**< If not NULL and slays[i] is true, has the ith slay */
	int *curses;	/**< If not NULL and curses[i] is non-zero, the ith
				curse is present with power, curses[i] */

	int level;	/**< Difficulty level for activation */

	int alloc_prob;		/**< Chance of being generated (i.e. rarity) */
	int alloc_min;		/**< Minimum depth (can appear earlier) */
	int alloc_max;		/**< Maximum depth (will NEVER appear deeper) */

	struct activation *activation;	/**< Artifact activation */
	char *alt_msg;		/**< If not NULL, used instead of
					activation->message as the message
					when activated */

	random_value time;	/**< Recharge time (if appropriate) */
};

/**
 * Information about an artifact that changes during the course of play;
 * except for aidx, saved to the save file
 */
struct artifact_upkeep {
	uint32_t aidx;	/**< For cross-indexing with struct artifact */
	bool created;	/**< Whether this artifact has been created */
	bool seen;	/**< Whether this artifact has been seen this game */
	bool everseen;	/**< Whether this artifact has ever been seen  */
};

/** Array of the unchanging information about all the artifacts */
extern struct artifact *a_info;
/** Array of the upkeep information about all the artifacts */
extern struct artifact_upkeep *aup_info;


/**
 * Information about an ego
 */
struct ego_item {
	struct ego_item *next;		/**< Pointer to the next ego */

	char *name;			/**< Name of the ego; generally appended
						after the base object's name */
	char *text;			/**< Displayed in the detailed
						description of an item that is
						known to have the ego or of
						the ego itself */

	bitflag *poss_items;		/**< Dynamically allocated bitflag array
						with n elements where n =
						FLAG_SIZE(
						z_info->simple_kind_max);
						flag_has(poss_items, n, i) is
						true if an ordinary kind with
						index i can have this ego */

	uint32_t eidx;			/**< Zero-based index in the e_info
						array */

	int cost;			/**< Ego-item "cost" */

	bitflag flags[OF_SIZE];		/**< Flags to add to the base object */
	bitflag flags_off[OF_SIZE];	/**< Flags to remove from the base object */
	bitflag kind_flags[KF_SIZE];	/**< Kind flags */

	random_value modifiers[OBJ_MOD_MAX];	/**< Adjustments to apply
							to the modifiers
							from the base object */
	int min_modifiers[OBJ_MOD_MAX];		/**< After applying modifiers[i]
							to the ith modifier,
							the result is coerced
							to be at least as large
							as min_modifiers[i] */

	struct element_info el_info[ELEM_MAX];	/**< Elemental resistance and
							flags to apply to
							the properties of the
							base object */

	bool *brands;			/**< If not NULL and brands[i] is true,
						has the ith brand */
	bool *slays;			/**< If not NULL and slays[i] is true,
						has the ith slay */
	int *curses;			/**< If not NULL and curses[i] is
						non-zero, the ith curse is
						present with power, curses[i] */

	int rating;			/**< Level rating boost */
	int alloc_prob; 		/**< Chance of being generated (i.e. rarity) */
	int alloc_min;			/**< Minimum depth (can appear earlier) */
	int alloc_max;			/**< Maximum depth (will NEVER appear deeper) */

	random_value to_h;		/**< Extra to-hit bonus */
	random_value to_d;		/**< Extra to-dam bonus */
	random_value to_a;		/**< Extra to-ac bonus */

	int min_to_h;			/**< If not equal to NO_MINIMUM, minimum to-hit value */
	int min_to_d;			/**< If not equal to NO_MINIMUM, minimum to-dam value */
	int min_to_a;			/**< If not equal to NO_MINIMUM, minimum to-ac value */

	struct activation *activation;	/**< Activation */
	random_value time;		/**< Recharge time for activation */

	bool everseen;			/**< Do not spoil ignore menus */
};

/** Array of all egos */
extern struct ego_item *e_info;

/**
 * Flags for the obj->notice field
 */
enum {
	/** The object has been worn at least once by the player */
	OBJ_NOTICE_WORN = 0x01,
	/** The object has been in the same grid as the player, was subject
		to a call to object_learn_unknown_rune (i.e. an IDENTIFY
		effect), was part of a store's inventory, was part of the
		player's starting items, or is a stock curse object */
	OBJ_NOTICE_ASSESSED = 0x02,
	/** The player chose to ignore this specific object */
	OBJ_NOTICE_IGNORE = 0x04,
	/** This is a player's known version of an object and the corresponding
		real object no longer exists (a placeholder will still be
		present for bookkeeping purposes) */
	OBJ_NOTICE_IMAGINED = 0x08,
};

/**
 * Record the properties of a curse applied to an object
 */
struct curse_data {
	int power;	/**< Zero if the curse is not present; otherwise,
				the difficulty of removing the curse */
	int timeout;	/**< The next time the curse's random effect will
				trigger is after timeout * 10 game turns of
				the item being worn */
};

/**
 * Object information, for a specific object.
 *
 * Note that inscriptions are now handled via the "quark_str()" function
 * applied to the "note" field, which will return NULL if "note" is zero.
 *
 * Each cave grid points to one (or zero) objects via the "obj" field in
 * its "squares" struct.  Each object then points to one (or zero) objects
 * via the "next" field, and (aside from the first) back via its "prev"
 * field, forming a doubly linked list, which in game terms represents a
 * stack of objects in the same grid.
 *
 * Each monster points to one (or zero) objects via the "held_obj"
 * field (see monster.h).  Each object then points to one (or zero) objects
 * and back to previous objects by its own "next" and "prev" fields,
 * forming a doubly linked list, which in game terms represents the
 * monster's inventory.
 *
 * The "held_m_idx" field is used to indicate which monster, if any,
 * is holding the object.  Objects being held have (0, 0) as a grid.
 *
 * Note that object records are not now copied, but allocated on object
 * creation and freed on object destruction.  These records are handed
 * around between player and monster inventories and the floor on a fairly
 * regular basis, and care must be taken when handling such objects.
 */
struct object {
	struct object_kind *kind;	/**< Kind of the object */
	struct ego_item *ego;		/**< Ego item info of the object, if any */
	const struct artifact *artifact;	/**< Artifact info of the object, if any */

	struct object *prev;	/**< Previous object in a pile */
	struct object *next;	/**< Next object in a pile */
	struct object *known;	/**< Known version of this object */

	uint16_t oidx;		/**< Item list index, if any */

	struct loc grid;	/**< position on map, or (0, 0) */

	uint8_t tval;		/**< Item type (from kind) */
	uint8_t sval;		/**< Item sub-type (from kind) */

	int16_t pval;		/**< Item extra-parameter */

	int16_t weight;		/**< Item weight */

	uint8_t dd;		/**< Number of damage dice */
	uint8_t ds;		/**< Number of sides on each damage die */
	int16_t ac;		/**< Normal AC */
	int16_t to_a;		/**< Plusses to AC */
	int16_t to_h;		/**< Plusses to hit */
	int16_t to_d;		/**< Plusses to damage */

	bitflag flags[OF_SIZE];	/**< Object flags */
	int16_t modifiers[OBJ_MOD_MAX];	/**< Object modifiers*/
	struct element_info el_info[ELEM_MAX];	/**< Object element info */
	bool *brands;			/**< Flag absence/presence of each brand */
	bool *slays;			/**< Flag absence/presence of each slay */
	struct curse_data *curses;	/**< Array of curse powers and timeouts */

	struct effect *effect;	/**< Effect this item produces (effects.c) */
	char *effect_msg;		/**< Message on use */
	struct activation *activation;	/**< Artifact activation, if applicable */
	random_value time;		/**< Recharge time (rods/activation) */
	int16_t timeout;		/**< Timeout Counter */

	uint8_t number;			/**< Number of items */
	bitflag notice;			/**< Attention paid to the object */

	int16_t held_m_idx;		/**< Monster holding us (if any) */
	int16_t mimicking_m_idx;	/**< Monster mimicking us (if any) */

	uint8_t origin;			/**< How this item was found */
	uint8_t origin_depth;		/**< What depth the item was found at */
	const struct monster_race *origin_race;	/**< Monster race that dropped it */

	quark_t note; 			/**< Inscription index */
};

/**
 * Null object constant, for safe initialization.
 */
static struct object const OBJECT_NULL = {
	.kind = NULL,
	.ego = NULL,
	.artifact = NULL,
	.prev = NULL,
	.next = NULL,
	.known = NULL,
	.oidx = 0,
	.grid = { 0, 0 },
	.tval = 0,
	.sval = 0,
	.pval = 0,
	.weight = 0,
	.dd = 0,
	.ds = 0,
	.ac = 0,
	.to_a = 0,
	.to_h = 0,
	.to_d = 0,
	.flags = { 0 },
	.modifiers = { 0 },
	.el_info = { { 0, 0 } },
	.brands = NULL,
	.slays = NULL,
	.curses = NULL,
	.effect = NULL,
	.effect_msg = NULL,
	.activation = NULL,
	.time = { 0, 0, 0, 0 },
	.timeout = 0,
	.number = 0,
	.notice = 0,
	.held_m_idx = 0,
	.mimicking_m_idx = 0,
	.origin = 0,
	.origin_depth = 0,
	.origin_race = NULL,
	.note = 0,
};

struct flavor
{
	char *text;
	struct flavor *next;
	unsigned int fidx;

	uint8_t tval;	/**< Associated object type */
	uint8_t sval;	/**< Associated object sub-type */

	uint8_t d_attr;	/**< Default flavor attribute */
	wchar_t d_char;	/**< Default flavor character */
};

extern struct flavor *flavors;


typedef bool (*item_tester)(const struct object *);


#endif /* !INCLUDED_OBJECT_H */
