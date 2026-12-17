/**
 * \file game-event.h
 * \brief Allows the registering of handlers to be told about game events.
 *
 * Copyright (c) 2007 Antony Sidwell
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

#ifndef INCLUDED_GAME_EVENT_H
#define INCLUDED_GAME_EVENT_H

#include "z-type.h"

/**
 * The various events we can send signals about.
 */
typedef enum game_event_type
{
	EVENT_MAP = 0,		/**< Some part of the map may have changed;
					the point field in game_event_data
					has the coordinates of the changed
					point or (-1, -1) to request a complete
					recalculation of the map */

	EVENT_STATS,  		/**< One or more of the player's stats may have
					changed; no accompanying data */
	EVENT_HP,	   	/**< The player's current hit points or maximum
					hit points may have changed; no
					accompanying data */
	EVENT_MANA,		/**< The player's mana or maximum mana may have
					changed; no accompanying data */
	EVENT_AC,		/**< The player's armour class may have changed;
					no accompanying data */
	EVENT_EXPERIENCE,	/**< The player's experience or maximum
					experience may have changed; no
					accompanying data */
	EVENT_PLAYERLEVEL,	/**< The player's level may have changed; no
					accompanying data */
	EVENT_PLAYERTITLE,	/**< The player's title may have changed; no
					accompanying data */
	EVENT_GOLD,		/**< The player's amount of gold may have
					changed; no accompanying data */
	EVENT_MONSTERHEALTH,	/**< The observed monster's health level may
					have changed; no accomanying data */
	EVENT_DUNGEONLEVEL,	/**< The player's depth in the dungeon may
					have changed; no accompanying data */
	EVENT_PLAYERSPEED,	/**< The player's speed may have changed; no
					accompanying data */
	EVENT_RACE_CLASS,	/**< The player's race or class may have
					changed; no accompanying data */
	EVENT_STUDYSTATUS,	/**< The number of spells currently available
					for the player to learn may have
					changed; no accompanying data */
	EVENT_STATUS,		/**< The contents of the player's status line
					may have changed; no accompanying
					data */
	EVENT_DETECTIONSTATUS,  /**< The trap detection status for the player
					may have changed; no accompanying
					data */
	EVENT_FEELING,		/**< The level's object feeling is now known
					by the player; no accompanying data */
	EVENT_LIGHT,		/**< The light level at the player may have
					changed; no accompanying data */
	EVENT_STATE,		/**< The number of repeats for the current
					command may have changed; no
					accompanying data */

	EVENT_PLAYERMOVED,	/**< Request a change, if desirable, to the
					player's panel; no accompanying data */
	EVENT_SEEFLOOR,         /**< Request that a summary of the items at
					the player's feet be displayed; no
					accompanying data */
	EVENT_EXPLOSION,	/**< An explosion occurred; the explosion
					field in game_event_data has the
					accompanying data */
	EVENT_BOLT,		/**< A projection that is not an arc advanced
					by a grid; the bolt field in
					game_event_data has the accompanying
					data */
	EVENT_MISSILE,		/**< A missile launched or thrown by the
					player has advanced by a grid; the
					missile field in game_event_data has
					the accompanying data */

	EVENT_INVENTORY,	/**< The player's inventory may have changed;
					no accompanying data */
	EVENT_EQUIPMENT,	/**< The player's equipment may have changed;
					no accompanying data */
	EVENT_ITEMLIST,		/**< The objects on the floor of the current
					level that are remembered or seen
					by the player may have changed;
					no accompanying data */
	EVENT_MONSTERLIST,	/**< The monsters on the current level whose
					positions are known to the player may
					have changed; no accompanying data */
	EVENT_MONSTERTARGET,	/**< The player's currently tracked monster
					or the recalled information about it
					may have changed; no accompanying
					data */
	EVENT_OBJECTTARGET,	/**< The player's currently tracked object
					or object kind or the recalled
					information about it may have changed;
					no accompanying data */
	EVENT_MESSAGE,		/**< There is a message for the player; may
					have accompanying data; if it does, the
					message field in game_event_data has
					that data */
	EVENT_SOUND,		/**< There is a sound to play; the message field
					in game_event_data has the accompanying
					data:  in the current usage, msg will
					be NULL and type will have the MSG_
					code for the sound to play */
	EVENT_BELL,		/**< Ring the sytem bell; the message field
					in game_event_data has the accompanying
					data:  in the current usage, msg will
					be NULL and type will be MSG_BELL */
	EVENT_USE_STORE,	/**< Prepare for the player to use a store;
					no accompanying data */
	EVENT_STORECHANGED,	/**< A successful buy/retrieve or sell/drop
					may have changed the contents of a
					store; no accompanying data */

	EVENT_INPUT_FLUSH,	/**< Flush pending input; no accompanying
					data */
	EVENT_MESSAGE_FLUSH,	/**< Display queued messages; no accompanying
					data */
	EVENT_CHECK_INTERRUPT,	/**< Check for a user interaction that would
					interrupt running, resting, or a
					repeated command; no accompanying
					data */
	EVENT_REFRESH,		/**< Refresh the screen and, if
					OPT(player, show_target) is true,
					ensure the cursor is correctly placed;
					no accompanying data */
	EVENT_NEW_LEVEL_DISPLAY,/**< The player is on a different level;
					no accompanying data */
	EVENT_COMMAND_REPEAT,	/**< The player's next command has more than
					one repeat; no accompanying data */
	EVENT_ANIMATE,		/**< The game is at a place where it is
					convenient to update flickering
					or shimmering monsters; no accompanying
					data */
	EVENT_CHEAT_DEATH,	/**< The player died and the player opted to
					cheat death; no accompanying data */

	EVENT_INITSTATUS,	/**< Display a message during initialization;
					the message field in game_event_data
					has the accompanying data; in current
					usage, the type for the message is
					either zero or MSG_BIRTH */
	EVENT_BIRTHPOINTS,	/**< Change in the birth points; the birthpoints
					field in game_event_data has the
					accompanying data */

	/* Changing of the game state/context. */
	EVENT_ENTER_INIT,	/**< The game has started to initialize itself;
					no accompanying data */
	EVENT_LEAVE_INIT,	/**< The game has finished its initialization;
					no accompanying data */
	EVENT_ENTER_BIRTH,	/**< Character generation has started; the
					flag field in game_event_data will be
					true if quickstart is allowed and false
					if quickstart is not allowed */
	EVENT_LEAVE_BIRTH,	/**< Character generation has finished; no
					accompanying data */
	EVENT_ENTER_GAME,	/**< The player is ready to start playing;
					no accompanying data */
	EVENT_LEAVE_GAME,	/**< The player is done playing; no accompanying
					data */
	EVENT_ENTER_WORLD,	/**< The player is ready to enter the game's
					world; no accompanying data */
	EVENT_LEAVE_WORLD,	/**< The player has left the game's world; no
					accompanying data */
	EVENT_ENTER_STORE,	/**< The player is about to enter a store;
					no accompanying data */
	EVENT_LEAVE_STORE,	/**< The player has left a store; no
					accompanying data */
	EVENT_ENTER_DEATH,
	EVENT_LEAVE_DEATH,

	/* Events for introspection into dungeon generation */
	EVENT_GEN_LEVEL_START,	/**< Starting an attempt to generate a level;
					the string field in game_event_data
					points to the name of the type of level
					to generate */
	EVENT_GEN_LEVEL_END,	/**< Reached the end of an attempt to generate
					a level; the flag field in
					game_event_data is true if the attempt
					succeeded or is false if the attempt
					failed */
	EVENT_GEN_ROOM_START,	/**< Starting an attempt to generate a room;
					the string field in game_event_data
					points to the name for the type of
					room to generate */
	EVENT_GEN_ROOM_CHOOSE_SIZE,
				/**< Chose a size for the room being generated;
					the size field in game_event_data has
					the size chosen */
	EVENT_GEN_ROOM_CHOOSE_SUBTYPE,
				/**< Chose a subtype for room being generated;
					the string field in game_event_data
					points to the name of the subtype
					chosen */
	EVENT_GEN_ROOM_END,	/**< Reached the end of an attempt to generate
					a room; the flag field in
					game_event_data will be true if the
					attempt succeeded or false if the
					attempt failed */
	EVENT_GEN_TUNNEL_FINISHED,
				/**< Finished creating a tunnel; the tunnel
					field in game_event_data has the
					accompanying data */

	/* Events for implementing debugging commands */
	EVENT_HACK_MAP, 	/**< A debugging command wants to alter
					what would normally be shown for a
					position in the dungeon; the hack_map
					field in game_event_data has the
					accompanying data */

	EVENT_END		/**< Can be sent at the end of a series of
					events; no accompanying data */
} game_event_type;

#define  N_GAME_EVENTS EVENT_END + 1

/**
 * Data accompanying a game event
 */
typedef union
{
	struct loc point;

	const char *string;

	bool flag;

	struct {
		const char *msg;	/**< NULL or the pointer to the message
						to displayed */
		int type;		/**< The MSG_ constant from message.h
						for the message */
	} message;

	struct
	{
		bool reset;
		const char *hint;
		int n_choices;
		int initial_choice;
		const char **choices;
		const char **helptexts;
		void *xtra;
	} birthstage;

  	struct
	{
		const int *points;	/**< points[i] has the number of
						points spent so far on the ith
						stat, i in [0, STAT_MAX - 1] */
		const int *inc_points;	/**< inc_points[i] is the cost to buy
						one more point of the ith
						stat, i in [0, STAT_MAX - 1] */
		int remaining;		/**< Number of points remaining to be
						spent */
	} birthpoints;

	struct
	{
		int proj_type;		/**< Code for what is being projected;
						generally, this is the subtype
						index of the effect which
						generated the projection */
		int num_grids;		/**< Number of grids affected by the
						explosion */
		int *distance_to_grid;	/**< distance_to_grid[i] is the distance
						from the center of the explosion
						to the ith grid; the points are
						ordered so the distances are
						nondecreasing */
		bool drawing;
		bool *player_sees_grid;	/**< player_sees_grid[i] is true if
						the ith grid in the explosion
						is visible to the player;
						i in [0, num_grids - 1] */
		struct loc *blast_grid;	/**< blast_grid[i] is the coordinates
						in the cave for the ith
						grid in the explosion; i in
						[0, num_grids - 1] */
		struct loc centre;	/**< Coordinates in the cave for the
						center of the explosion */
	} explosion;

	struct
	{
		int proj_type;		/**< Code for what is being projected;
						generally, this is the subtype
						index of the effect which
						generated the projection */
		bool drawing;
		bool seen;		/**< Is the grid specified by y and x
						visible to the player */
		bool beam;		/**< Is this a beam rather than a
						bolt */
		int oy;			/**< Vertical coordinate, in grids, for
						the previous position of the
						bolt */
		int ox;			/**< Horizontal coordinate, in grids,
						for the previous position of
						the bolt */
		int y;			/**< Vertical coordinate, in grids, for
						the current position of the
						bolt */
		int x;			/**< Horizontal coordinate, in grids,
						for the current position of the
						bolt */
	} bolt;

	struct
	{
		struct object *obj;	/**< Pointer to the object that was
						thrown or launched */
		bool seen;		/**< Is the grid where that object is
						visible to the player */
		int y;			/**< Vertical coordinate, in grids,
						for the missile's current
						position in the cave */
		int x;			/**< Horizontal coordinate, in grids,
						for the missile's current
						position in the cave */
	} missile;

	struct
	{
		int h;			/**< Vertical extent, in grids */
		int w;			/**< Horizontal extent, in grids */
	} size;

	struct
	{
		/** The number of tunneling steps for the tunnel */
		int nstep;
		/**
		 * The number of times the tunnel pierced the walls of rooms
		 */
		int npierce;
		/**
		 * The number of grids excavated, excluding wall piercings
		 */
		int ndug;
		/**
		 * The city block distance, in grids, (i.e. ABS(start.x -
		 * end.x) + ABS(start.y - end.y)) between the starting point
		 * and the goal for the tunnel.
		 */
		int dstart;
		/**
		 * The city block distance between the final point in the
		 * tunnel and its goal; if zero, the tunnel reached its goal
		 */
		int dend;
		/**
		 * true if the tunnel was terminated by the random early
		 * termination criteria
		 */
		bool early;
	} tunnel;

	struct {
		int y;		/**< Vertical coordinate, in grids and with
					respect to the full cave, of the grid
					to hack */
		int x;		/**< Horizontal coordinate, in grids and with
					respect to the full cave, of the grid
					to hack */
		wchar_t c;	/**< Character to display in the map for that
					grid */
		uint8_t a;	/**< The color to use for that character */
	} hack_map;
} game_event_data;


/**
 * A function called when a game event occurs; these are registered to be
 * called by event_add_handler() or event_add_handler_set(), and deregistered
 * when they should no longer be called through event_remove_handler(),
 * event_remove_handler_set(), event_remove_handler_type(), or
 * event_remove_all_handlers()
 */
typedef void game_event_handler(game_event_type type, game_event_data *data, void *user);

void event_add_handler(game_event_type type, game_event_handler *fn, void *user);
void event_remove_handler(game_event_type type, game_event_handler *fn, void *user);
void event_remove_handler_type(game_event_type type);
void event_remove_all_handlers(void);
void event_add_handler_set(game_event_type *type, size_t n_types, game_event_handler *fn, void *user);
void event_remove_handler_set(game_event_type *type, size_t n_types, game_event_handler *fn, void *user);

void event_signal_birthpoints(const int *points, const int *inc_points,
	int remaining);

void event_signal_point(game_event_type, int x, int y);
void event_signal_string(game_event_type, const char *s);
void event_signal_message(game_event_type type, int t, const char *s);
void event_signal_flag(game_event_type type, bool flag);
void event_signal(game_event_type);
void event_signal_blast(game_event_type type,
						int proj_type,
						int num_grids,
						int *distance_to_grid,
						bool seen,
						bool *player_sees_grid,
						struct loc *blast_grid,
						struct loc centre);
void event_signal_bolt(game_event_type type,
					   int proj_type,
					   bool drawing,
					   bool seen,
					   bool beam,
					   int oy,
					   int ox,
					   int y,
					   int x);
void event_signal_missile(game_event_type type,
						  struct object *obj,
						  bool seen,
						  int y,
						  int x);
void event_signal_size(game_event_type type, int h, int w);
void event_signal_tunnel(game_event_type type, int nstep, int npierce, int ndug,
		int dstart, int dend, bool early);
void event_signal_hack_map(game_event_type type, int x, int y, wchar_t c,
		uint8_t a);
#endif /* INCLUDED_GAME_EVENT_H */
