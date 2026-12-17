/**
 * \file game-world.h
 * \brief Game core management of the game world
 *
 * Copyright (c) 1997 Ben Harrison, James E. Wilson, Robert A. Koeneke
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

#ifndef GAME_WORLD_H
#define GAME_WORLD_H

#include "cave.h"

/**
 * Linked list entry for a place in the world the player can visit
 */
struct level {
	int depth;		/**< The depth, an integer in [0,
					z_info->max_depth - 1], of this place;
					for reliable operation of
					level_by_depth(), this depth should
					be different from the depth for any
					other place */
	char *name;		/**< The name of this place; for reliable
					operation of level_by_name(), this
					name should be different from the name
					for any other place */
	char *up;		/**< NULL or the name of the place whose depth
					reached by going up one step from this
					place */
	char *down;		/**< NULL or the name of the place reached
					by going down one step from this
					place */
	struct level *next;
};

extern uint16_t daycount;
extern uint32_t seed_randart;
extern uint32_t seed_flavor;
extern int32_t turn;
extern bool character_generated;
extern bool character_dungeon;
extern const uint8_t extract_energy[200];
extern struct level *world;

struct level *level_by_name(const char *name);
struct level *level_by_depth(int depth);
bool is_daytime(void);
int turn_energy(int speed);
void play_ambient_sound(void);
void process_world(struct chunk *c);
void on_new_level(void);
void process_player(void);
void run_game_loop(void);
void make_noise(struct player *p, const struct loc *origin,
		const uint16_t *falloff);
void forget_noise(void);
void age_scent(void);


#endif /* !GAME_WORLD_H */
