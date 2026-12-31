/**
 * \file effect-handler.h
 * \brief Internal header for effect handler functions
 *
 * Copyright (c) 2007 Andi Sidwell
 * Copyright (c) 2016 Ben Semmler, Nick McConnell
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

#ifndef INCLUDED_EFFECT_HANDLER_H
#define INCLUDED_EFFECT_HANDLER_H

#include "effects.h"

/**
 * Value for EF_ENCHANT's subtype or enchant()'s eflag argument:  change the
 * to-hit bonus
 */
#define ENCH_TOHIT   0x01
/**
 * Value for EF_ENCHANT's subtype or enchant()'s eflag argument:  change the
 * to-dam bonus
 */
#define ENCH_TODAM   0x02
/**
 * Value for EF_ENCHANT's subtype or enchant()'s eflag argument:  change the
 * to-hit and to-dam bonus
 */
#define ENCH_TOBOTH  0x03
/**
 * Value for EF_ENCHANT's subtype or enchant()'s eflag argument:  change the
 * to-a bonus
 */
#define ENCH_TOAC	0x04

/**
 * State communicated between effect_do() and an effect handler
 */
typedef struct effect_handler_context_s {
	const effect_index effect;	/**< The EF_ index for the effect */
	const struct source origin;	/**< The originator of the effect */
	const struct object *obj;	/**< NULL or the object causing the
						effect (the magic device a
						player uses or the chest
						with a trap) */
	const bool aware;		/**< If true, the player is aware of
						the effect already */
	const int dir;			/**< Is the direction the effect will
						go in */
	const int beam;			/**< Base chance out of 100 that a
						BOLT_OR_BEAM effect will beam */
	const int boost;		/**< Is the extent to which skill
						surpasses difficulty; used as
						a percent boost */
	const random_value value;	/**< Specifies the random roll the
						effect handler should use;
						most handlers should call
						effect_calculate_value() rather
						than use this directly */
	const int subtype;		/**< The effect's subtype index */
	const int radius;		/**< Specified radius for the effect */
	const int other;		/**< Specified miscellaneous parameter
						for the effect */
	const int y;			/**< Specified y extent for the
						effect */
	const int x;			/**< Specified x extent for the
						effect */
	const char *msg;		/**< Specified message for the effect */
	bool ident;			/**< Input and output:  whether the
						effect will be identified by
						the player */
	struct command *cmd;		/**< NULL or the pointer to the player
						command that invoked the
						effect */
} effect_handler_context_t;

typedef bool (*effect_handler_f)(effect_handler_context_t *);

/**
 * Metainformation about an effect
 */
struct effect_kind {
	uint16_t index;		/**< Effect index */
	bool aim;		/**< Whether the effect requires aiming */
	const char *info;	/**< Effect info (for spell tips) */
	effect_handler_f handler;
				/**< Function to perform the effect */
	const char *desc;	/**< Effect description */
	const char *menu_name;	/**< Format string for short name */
};

/* Prototype every effect handler */
#define EFFECT(x, a, b, c, d, e, f)	bool effect_handler_##x(effect_handler_context_t *context);
#include "list-effects.h"
#undef EFFECT

int effect_calculate_value(effect_handler_context_t *context, bool use_boost);
struct monster *monster_target_monster(effect_handler_context_t *context);

#endif /* INCLUDED_EFFECT_HANDLER_H */
