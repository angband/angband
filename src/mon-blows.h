/**
 * \file mon-blows.h
 * \brief Functions for managing monster melee.
 *
 * Copyright (c) 1997 Ben Harrison, David Reeve Sward, Keldon Jones.
 *               2013 Ben Semmler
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

#ifndef MON_BLOWS_H
#define MON_BLOWS_H

#include "player.h"
#include "monster.h"

/** Linked list entry for a struct blow_method's messages */
struct blow_message {
	char *act_msg;
	struct blow_message *next;
};

/** Type of melee attack for monsters */
struct blow_method {
	char *name;		/**< Name used to refer to this method
					from monster.txt */
	bool cut;		/**< True if the blow can cut the target */
	bool stun;		/**< True if the blow can stun the target */
	bool miss;		/**< True if the player is informed about a miss */
	bool phys;		/**< True if the blow does physical damage */
	int msgt;		/**< The message type code, MSG_x from
					message.h, to use when displaying a
					message for a blow using this method */
	struct blow_message *messages;
				/**< Linked list of possible messages to
					display for blows using this method */
	int num_messages;	/**< Number of entries in messages */
	char *desc;		/**< Text used in lore for a blow with this
					method */
	struct blow_method *next;
};

/**
 * Flat array of z_info->blow_methods_max elements configured from
 * blow_methods.txt
 */
extern struct blow_method *blow_methods;

/**
 * Storage for context information for effect handlers called in
 * make_attack_normal().
 *
 * The members of this struct are initialized in an order-dependent way
 * (to be more cross-platform). If the members change, make sure to change
 * any initializers. Ideally, this should eventually used named initializers.
 */
typedef struct melee_effect_handler_context_s {
	struct player * const p;	/**< Target (if player) */
	struct monster * const mon;	/**< Attacker */
	struct monster * const t_mon;	/**< Target (if other monster) */
	const int rlev;			/**< Attacker's level */
	const struct blow_method *method;
					/**< Points to the blow being used in
						the attack */
	const int ac;			/**< Target's armor class */
	const char *ddesc;		/**< Short monster name for death
						messages; unused if target is
						not the player */
	bool obvious;			/**< Is the attack obvious */
	bool blinked;			/**< Did the attacker teleport away */
	int damage;			/**< Damage caused by the blow */
	const char *m_name;		/**< Monster name for messaging */
} melee_effect_handler_context_t;

/**
 * Melee blow effect handler.
 */
typedef void (*melee_effect_handler_f)(melee_effect_handler_context_t *);

/** Extra effect that can be associated with a monster's melee attack */
struct blow_effect {
	char *name;			/**< Name used to refer to the effect
						in monster.txt; if
						lore_attr_immune is non-zero,
						it is also used to lookup, via
						proj_name_to_idx() the index
						of the element granting
						immunity */
	int power;			/**< Modifies the to-hit chance of the
						blow */
	int eval;
	char *desc;			/**< Description the of effect for lore:
						appears, with "to " prepended
						to it, after the description
						for the blow's method */
	uint8_t lore_attr;		/**< Color of the attack used in lore text */
	uint8_t lore_attr_resist;	/**< Color used in lore text when resisted */
	uint8_t lore_attr_immune;	/**< Color used in lore text when resisted strongly */
	char *effect_type;		/**< Name of the type of resistance
						("element", "flag",
						"all_sustains", "theft",
						"drain", "eat-food",
						or "eat-light") that protects
						against the effect; used, if
						lore_attr_resist is non-zero
						and lore_attr_immune is zero,
						by lore display */
	int resist;			/**< If effect_type is "element" or
						"flag", the index of the element
						or object flag that provides
						resistance */
	int lash_type;			/**< The index of the projection that
						should be used if a monster
						uses a blow with this effect as
						the basis for a lash */
	struct blow_effect *next;
};

/**
 * Flat array of the z_info->blow_effects_max effects configured from
 * blow_effects.txt
 */
extern struct blow_effect *blow_effects;

/* Functions */
int blow_index(const char *name);
char *monster_blow_method_action(const struct blow_method *method, int midx);
extern melee_effect_handler_f melee_handler_for_blow_effect(const char *name);

#endif /* MON_BLOWS_H */
