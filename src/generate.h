/**
 * \file generate.h
 * \brief Dungeon generation.
 */


#ifndef GENERATE_H
#define GENERATE_H

#include "monster.h"

#if  __STDC_VERSION__ < 199901L
#define ROOM_LOG  if (OPT(player, cheat_room)) msg
#else
#define ROOM_LOG(...) if (OPT(player, cheat_room)) msg(__VA_ARGS__);
#endif

/**
 * Dungeon allocation places; used for the set argument of alloc_object()
 * and alloc_objects()
 */
enum
{
	SET_CORR = 0x01,	/**< Hallway */
	SET_ROOM = 0x02,	/**< Room */
	SET_BOTH = 0x03		/**< Anywhere */
};

/**
 * Things to allocate in the dungeon; used for the typ argument of
 * alloc_object() and alloc_objects()
 */
enum
{
	TYP_RUBBLE,	/**< Rubble */
	TYP_TRAP,	/**< Trap */
	TYP_GOLD,	/**< Gold */
	TYP_OBJECT,	/**< Object */
	TYP_GOOD,	/**< Good object */
	TYP_GREAT	/**< Great object */
};

/**
 * Flag for room types
 */
enum {
	ROOMF_NONE,
	#define ROOMF(a, b) ROOMF_##a,
	#include "list-room-flags.h"
	#undef ROOMF
};

#define ROOMF_SIZE FLAG_SIZE(ROOMF_MAX)

#define roomf_has(f, flag) flag_has_dbg(f, ROOMF_SIZE, flag, #f, #flag)
#define roomf_next(f, flag) flag_next(f, ROOMF_SIZE, flag)
#define roomf_count(f) flag_count(f, ROOMF_SIZE)
#define roomf_is_empty(f) flag_is_empty(f, ROOMF_SIZE)
#define roomf_is_full(f) flag_is_full(f, ROOMF_SIZE)
#define roomf_is_inter(f1, f2) flag_is_inter(f1, f2, ROOMF_SIZE)
#define roomf_is_subset(f1, f2) flag_is_subset(f1, f2, ROOMF_SIZE)
#define roomf_is_equal(f1, f2) flag_is_equal(f1, f2, ROOMF_SIZE)
#define roomf_on(f, flag) flag_on_dbg(f, ROOMF_SIZE, flag, #f, #flag)
#define roomf_off(f, flag) flag_off(f, ROOMF_SIZE, flag)
#define roomf_wipe(f) flag_wipe(f, ROOMF_SIZE)
#define roomf_setall(f) flag_setall(f, ROOMF_SIZE)
#define roomf_negate(f) flag_negate(f, ROOMF_SIZE)
#define roomf_copy(f1, f2) flag_copy(f1, f2, ROOMF_SIZE)
#define roomf_union(f1, f2) flag_union(f1, f2, ROOMF_SIZE)
#define roomf_inter(f1, f2) flag_iter(f1, f2, ROOMF_SIZE)
#define roomf_diff(f1, f2) flag_diff(f1, f2, ROOMF_SIZE)

/**
 * Linked list entry for a monster base; used by struct pit_profile
 */
struct pit_monster_profile {
	struct pit_monster_profile *next;

	struct monster_base *base;
};

/**
 * Linked list entry for a monster color; used by struct pit_profile
 */
struct pit_color_profile {
	struct pit_color_profile *next;

	uint8_t color;
};

/**
 * Linked list entry for a monster race; used by struct pit_profile
 */
struct pit_forbidden_monster {
	struct pit_forbidden_monster *next;

	struct monster_race *race;
};

/**
 * Profile for choosing monsters for pits, nests or other themed areas
 */
struct pit_profile {
	struct pit_profile *next;
				/**< Pointer to the next pit profile */

	int pit_idx;		/**< Index in pit_info */
	const char *name;	/**< Is the name assigned to this profile;
					because mon_restrict() looks up the
					profile by name, each profile must
					have a unique name to work reliably;
					using "random" as the name will not
					work as expected since mon_restrict()
					uses that name to trigger a different
					algorithm for selecting monsters */
	int room_type;		/**< Code for the type of area this profile
					may be used for; currently this code
					is tested against three possible cases
					in the code:  for lair levels,
					gauntlet levels and rooms of chambers,
					a profile with any value for room_type
					is allowed; pits (see build_pit())
					request a profile with room_type equal
					to one; nests (see build_nest())
					request a profile with room_type equal
					to two */
	int ave;		/**< Level where this pit is most common */
	int rarity;		/**< This profile will be used if a
					one_in(rarity) check passes */
	int obj_rarity;		/**< How often objects appear with this
					profile; for pits and nests, a
					randint0(100) roll is done for each
					grid in the room and if it is less
					than obj_rarity, an object is placed
					at the grid; other users of profiles
					currently do not use this */
	bitflag flags[RF_SIZE];	/**< A monster race must have all the flags
					set here to be considered for
					inclusion in areas of this type */
	bitflag forbidden_flags[RF_SIZE];
				/**< A monster race will be forbidden from
					areas of this type if any of the flags
					set here are set for the race */
	int freq_innate;	/**< Only monster races with an innate spell
					frequency greater than or equal
					to freq_innate may be included in
					areas of this type */
	bitflag spell_flags[RSF_SIZE];
				/**< A monster race must have all of the spell
					flags set here to be considered for
					inclusion in areas of this type */
	bitflag forbidden_spell_flags[RSF_SIZE];
				/**< A monster race will be forbidden from
					areas of this type if any of the spell
					flags set here are set for the race */
	struct pit_monster_profile *bases;
				/**< Linked list of monster bases that may
					appear in areas of this type */
	struct pit_color_profile *colors;
				/**< Linked list of monster colors that may
					appear in areas of this type */
	struct pit_forbidden_monster *forbidden_monsters;
				/**< Linked list of monster races forbidden
					from areas of this type */
};

extern struct pit_profile *pit_info;


/**
 * Hold data for a level currently being generated
 */
struct dun_data {
	/** The profile used to generate the level */
	const struct cave_profile *profile;

	/** Number of rooms */
	int cent_n;
	/** Array with cent_n elements; cent[i] is the center of the ith room */
	struct loc *cent;

	/**
	 * Array with cent_n elements; ent_n[i] is the number of marked possible
	 * entrances for the ith room
	 */
	int *ent_n;

	/**
	 * Array of arrays; number of entries in the first array is cent_n;
	 * ent[i] has ent_n[i] elements; ent[i][j] is the jth marked possible
	 * entrance point for the ith room
	 */
	struct loc **ent;

	/**
	 * Array of arrays; number of entries in the first dimension is
	 * one plus the level's height, h, in grids; ent2room[h] is NULL;
	 * ent2room[i] for i in [0, h - 1], has w elements where w is the
	 * the level's width in grids; ent2room[i][j] is -1 if the grid at row
	 * i and column j is not a marked possible entrance or the room
	 * number of the corresponding room if it is a marked possible entrance
	 */
	int **ent2room;

	/**
	 * Total number generated, so far, of doors associated with tunnels
	 */
	int door_n;
	/**
	 * An array of z_info->level_door_max elements; door[i] is the position
	 * of the ith door associated with a tunnel
	 */
	struct loc *door;

	/**
	 * Total number, so far, of places a tunnel pierces an outer wall for
	 * a room
	 */
	int wall_n;
	/**
	 * An array of z_info->wall_pierce_max elements; wall[i] is the position
	 * of the ith piercing of a room's outer wall by a tunnel
	 */
	struct loc *wall;

	/** Total number, so far, of grids generated in tunnels */
	int tunn_n;
	/**
	 * An array of z_info->tunn_grid_max elements; tunn[i] is the position
	 * of the ith grid in tunnel
	 */
	struct loc *tunn;

	/** Vertical dimension, in grids, for each block */
	int block_hgt;

	/** Horizontal dimension, in grids, for each block */
	int block_wid;

	/** Number of blocks along the vertical axis */
	int row_blocks;
	/** Number of blocks along the horizontal axis */
	int col_blocks;

	/**
	 * Array of arrays; the first dimension has row_blocks elements;
	 * room_map[i] has col_blocks elements; room_map[i][j] will be true
	 * if the block in the ith row and jth column has been used; otherwise,
	 * it will be false
	 */
	bool **room_map;

	/** Number of pits/nests on the level */
	int pit_num;

	/** Current pit profile in use */
	struct pit_profile *pit_type;

	/** Info for connecting to persistent levels */
	struct connector *join;

	/**
	 * Info for avoiding conflicts with persistent level two levels before
	 */
	struct connector *one_off_above;
	/**
	 * Info for avoiding conflicts with persistent level two levels after
	 */
	struct connector *one_off_below;

	/** The connection information to use for the next staircase room */
	struct connector *curr_join;

	/** The number of staircase rooms */
	int nstair_room;

	/** Whether or not this is a quest level */
	bool quest;

	/** Whether or not persistent levels are being used */
	bool persist;

	/** Whether or not forced descent is being used */
	bool forced_descent;
};


/**
 * Input parameters for the tunneling algorithm:  see build_tunnel()
 */
struct tunnel_profile {
	const char *name;
			/**< Currently unused */
	int rnd;	/**< % chance of choosing random direction */
	int chg;	/**< % chance of changing direction */
	int con;	/**< % chance of extra tunneling */
	int pen;	/**< % chance of placing doors at room entrances */
	int jct;	/**< % chance of doors at tunnel junctions */
};

/**
 * Input parameters for the algorithm to insert veins of rock in a level:
 * see build_streamer()
 */
struct streamer_profile {
	const char *name;	/**< Currently unused */
	int den;		/**< Density of streamers */
	int rng;		/**< Width of streamers */
	int mag;		/**< Number of magma streamers */
	int mc;			/**< 1/chance of treasure per magma */
	int qua;		/**< Number of quartz streamers */
	int qc;			/**< 1/chance of treasure per quartz */
};

/**
 * A function pointer to build a level
 */
typedef struct chunk * (*cave_builder) (struct player *p, int h, int w,
		const char **p_error);


/**
 * A type of random level that can be built by cave_generate()
 */
struct cave_profile {
	struct cave_profile *next;

	const char *name;	/**< Used for diagnostic messages and
					get_level_profile_index_from_name()
					(currently only used by statistics
					collected from a debugging command);
					to best satifsy those uses, use
					a unique name for each profile */
	cave_builder builder;	/**< Function used to build the level */
	int block_size;		/**< Default height and width of dungeon blocks */
	int dun_rooms;		/**< Number of rooms to attempt */
	int dun_unusual;	/**< Controls the chance of getting rooms whose
					rarity is greater than 0; for the
					classic, modified, and moria generators,
					the desired rarity for a room starts
					out at zero and is boosted by one if
					a randint0(dun_unusual) roll is less
					than 50 + (depth of the level / 2) */
	int max_rarity;		/**< Maximum number of rarity levels for rooms
					with this profile */
	int n_room_profiles;	/**< The number of room types, each with
					with a profile in room_profiles,
					configured for this profile */
	struct tunnel_profile tun;
				/**< Tunnel building parameters for this
					profile */
	struct streamer_profile str;
				/**< Mineral streamer parameters for this
					profile */
	struct room_profile *room_profiles;
				/**< Array (also traversable as linked list)
					of n_room_profiles elements with
					the room types configured for this
					profile */
	int min_level;		/**< Shallowest level to use this profile */
	int alloc;		/**< Allocation weight for this profile */
};


/**
 * A function pointer which builds rooms in the cave given anchor coordinates
 */
typedef bool (*room_builder) (struct chunk *c, struct loc centre, int rating);


/**
 * A type of room configured for use by a random level generator
 */
struct room_profile {
	struct room_profile *next;

	const char *name;	/**< The name of the room type; used for
					diagnostic messages,
					get_room_builder_index_from_name(), and
					get_room_builder_name_from_index() */
	room_builder builder;	/**< Function used to build this type of room */
	int rating;		/**< Passed as the last argument to builder;
					only build_template() does not ignore
					that argument; in build_template(), it
					selects from the rooms in
					room_template.txt which have that
					rating value */
	int height;		/**< Maximum vertical space, in grids,
					required by a room of this type */
	int width;		/**< Maximum horizontal space, in grids,
					required by a room of this type */
	int level;		/**< Minimum dungeon level where this type of
					room can appear */
	bool pit;		/**< If true, a successful room of this type
					should count against the level's
					maximum number of pits and nests */
	int rarity;		/**< The minimum rarity level needed to select
					this type of room */
	int cutoff;		/**< For each room, the level builder generates
					randint0(100) roll; if the value of that
					roll is less than cutoff, this type
					of room may be used for the room */
};


/**
 * A room layout configured by vault.txt
 */
struct vault {
	struct vault *next;	/**< Pointer to next vault template */

	char *name;		/**< Vault name */
	char *text;		/**< At most hgt * wid characters will be
					accessed from text and a null character
					that occurs earlier than that will
					mean the remaining grids in the vault
					will remain what they were in the level;
					when there is no earlier terminating
					null character, text[i * wid + j]
					specifies the contents at the ith row
					and jth column of the vault */

	char *typ;		/**< Vault type; to be used it must match
					one of these hardwired strings:
					"Interesting room", "Lesser vault",
					"Lesser vault (new)", "Medium vault",
					"Medium vault (new)", "Greater vault",
					or "Greater vault (new)" */

	bitflag flags[ROOMF_SIZE];
				/**< ROOMF_x flags relevant for this vault */

	uint8_t rat;		/**< Successfully building this vault boosts
					the monster rating of the level by
					rat (that is in additition to whatever
					the monsters in the vault contribute
					to the monster rating) */

	uint8_t hgt;		/**< Vertical extent, in grids, of the vault */
	uint8_t wid;		/**< Horizontal extent, in grids, of the vault */

	uint8_t min_lev;	/**< Minimum dungeon level that can include
					this vault */
	uint8_t max_lev;	/**< Maximum dungeon level that can include
					this vault */
};



/**
 * A room layout configured by room_template.txt
 */
struct room_template {
	struct room_template *next;
				/**< Pointer to next room template */

	char *name;		/**< Room name */
	char *text;		/**< At most hgt * wid characters will be
					accessed from text and a null character
					that occurs earlier than that will
					mean the remaining grids in the room
					will remain what they were in the level;
					when there is no earlier terminating
					null character, text[i * wid + j]
					specifies the contents at the ith row
					and jth column of the room */

	bitflag flags[ROOMF_SIZE];
				/**< ROOMF_x flags relevant for this template */

	uint8_t typ;		/**< Room type; currently a template will
					only be used if typ is one */

	uint8_t rat;		/**< Room rating; a template will only be
					used if rat matches that rating
					value specified for the room profile
					building the rooms */

	uint8_t hgt;		/**< Vertical extent, in grids, of the room */
	uint8_t wid;		/**< Horizontal extent, in grids, of the room */
	uint8_t dor;		/**< Number of types of random doors;
					builder rolls randint1(dor) and the
					locations marked with '1', '2, '3', '4',
					'5' or '6' in the layout that match
					the roll have a secret door; the other
					such locations have a granite wall */
	uint8_t tval;		/**< tval for objects placed by '[' in the
					template's layout */
};

/**
 * Bit flag for get_random_symmetry_transform()'s flags argument:
 * do not impose additional restrictions on the type of transform
 */
#define SYMTR_FLAG_NONE (0)
/**
 * Bit flag for get_random_symmetry_transform()'s flags argument:  do not
 * allow rotations
 */
#define SYMTR_FLAG_NO_ROT (1)
/**
 * Bit flag for get_random_symmetry_transform()'s flags argument:  do not
 * allow reflections
 */
#define SYMTR_FLAG_NO_REF (2)
/**
 * Bit flag for get_random_symmetry_transform()'s flags argument:  require
 * a reflection
 */
#define SYMTR_FLAG_FORCE_REF (4)
/**
 * The allocation weight to use in get_random_symmetry_transform() for a
 * transformation that is to receive a full weighting; since there are eight
 * possible transformations and an int is used to store the accumulated weight,
 * 8 * SYMTR_MAX_WEIGHT must be less than or equal to INT_MAX; if
 * SYMTR_MAX_WEIGHT is evenly divisible by 64, calc_default_transpose_weight()
 * will return SYMTR_MAX_WEIGHT when the height and width are the same
 */
#define SYMTR_MAX_WEIGHT (32768)

extern struct dun_data *dun;
extern struct vault *vaults;
extern struct room_template *room_templates;

/* generate.c */
void prepare_next_level(struct player *p);
int get_room_builder_count(void);
int get_room_builder_index_from_name(const char *name);
const char *get_room_builder_name_from_index(int i);
int get_level_profile_index_from_name(const char *name);
const char *get_level_profile_name_from_index(int i);

/* gen-cave.c */
struct chunk *town_gen(struct player *p, int min_height, int min_width,
	const char **p_error);
struct chunk *classic_gen(struct player *p, int min_height, int min_width,
	const char **p_error);
struct chunk *labyrinth_gen(struct player *p, int min_height, int min_width,
	const char **p_error);
void ensure_connectedness(struct chunk *c, bool allow_vault_disconnect);
struct chunk *cavern_gen(struct player *p, int min_height, int min_width,
	const char **p_error);
struct chunk *modified_gen(struct player *p, int min_height, int min_width,
	const char **p_error);
struct chunk *moria_gen(struct player *p, int min_height, int min_width,
	const char **p_error);
struct chunk *hard_centre_gen(struct player *p, int min_height, int min_width,
	const char **p_error);
struct chunk *lair_gen(struct player *p, int min_height, int min_width,
	const char **p_error);
struct chunk *gauntlet_gen(struct player *p, int min_height, int min_width,
	const char **p_error);
struct chunk *arena_gen(struct player *p, int min_height, int min_width);

/* gen-chunk.c */
struct chunk *chunk_write(struct chunk *c);
void chunk_list_add(struct chunk *c);
bool chunk_list_remove(const char *name);
struct chunk *chunk_find_name(const char *name);
bool chunk_find(struct chunk *c);
struct chunk *chunk_find_adjacent(int depth, bool above);
void symmetry_transform(struct loc *grid, int y0, int x0, int height, int width,
	int rotate, bool reflect);
void get_random_symmetry_transform(int height, int width, int flags,
	int transpose_weight, int *rotate, bool *reflect,
	int *theight, int *twidth);
int calc_default_transpose_weight(int height, int width);
bool chunk_copy(struct chunk *dest, struct player *p, struct chunk *source,
	 int y0, int x0, int rotate, bool reflect);

void chunk_validate_objects(struct chunk *c);


/* gen-room.c */
void fill_rectangle(struct chunk *c, int y1, int x1, int y2, int x2, int feat,
					int flag);
void generate_mark(struct chunk *c, int y1, int x1, int y2, int x2, int flag);
void draw_rectangle(struct chunk *c, int y1, int x1, int y2, int x2, int feat, 
					int flag, bool overwrite_perm);
void set_marked_granite(struct chunk *c, struct loc grid, int flag);
extern bool generate_starburst_room(struct chunk *c, int y1, int x1, int y2, 
									int x2, bool light, int feat, 
									bool special_ok);

struct vault *random_vault(int depth, const char *typ);
bool build_vault(struct chunk *c, struct loc centre, struct vault *v);

bool build_staircase(struct chunk *c, struct loc centre, int rating);
bool build_simple(struct chunk *c, struct loc centre, int rating);
bool build_circular(struct chunk *c, struct loc centre, int rating);
bool build_overlap(struct chunk *c, struct loc centre, int rating);
bool build_crossed(struct chunk *c, struct loc centre, int rating);
bool build_large(struct chunk *c, struct loc centre, int rating);
bool mon_pit_hook(struct monster_race *race);
void set_pit_type(int depth, int type);
bool build_nest(struct chunk *c, struct loc centre, int rating);
bool build_pit(struct chunk *c, struct loc centre, int rating);
bool build_template(struct chunk *c, struct loc centre, int rating);
bool build_interesting(struct chunk *c, struct loc centre, int rating);
bool build_lesser_vault(struct chunk *c, struct loc centre, int rating);
bool build_lesser_new_vault(struct chunk *c, struct loc centre, int rating);
bool build_medium_vault(struct chunk *c, struct loc centre, int rating);
bool build_medium_new_vault(struct chunk *c, struct loc centre, int rating);
bool build_greater_vault(struct chunk *c, struct loc centre, int rating);
bool build_greater_new_vault(struct chunk *c, struct loc centre, int rating);
bool build_moria(struct chunk *c, struct loc centre, int rating);
bool build_room_of_chambers(struct chunk *c, struct loc centre, int rating);
bool build_huge(struct chunk *c, struct loc centre, int rating);
bool room_build(struct chunk *c, int by0, int bx0, struct room_profile profile,
	bool finds_own_space);


/* gen-util.c */
extern uint8_t get_angle_to_grid[41][41];

int grid_to_i(struct loc grid, int w);
void i_to_grid(int i, int w, struct loc *grid);
void shuffle(int *arr, int n);
int *cave_find_init(struct loc top_left, struct loc bottom_right);
void cave_find_reset(int *state);
bool cave_find_get_grid(struct loc *grid, int *state);

bool cave_find_in_range(struct chunk *c, struct loc *grid, struct loc top_left,
	struct loc bottom_right, square_predicate pred);
bool cave_find(struct chunk *c, struct loc *grid, square_predicate pred);
bool find_empty(struct chunk *c, struct loc *grid);
bool find_empty_range(struct chunk *c, struct loc *grid, struct loc top_left,
					  struct loc bottom_right);
bool find_nearby_grid(struct chunk *c, struct loc *grid, struct loc centre,
					  int yd, int xd);
void correct_dir(struct loc *offset, struct loc grid1, struct loc grid2);
void rand_dir(struct loc *offset);
bool new_player_spot(struct chunk *c, struct player *p);
void place_object(struct chunk *c, struct loc grid, int level, bool good,
	bool great, uint8_t origin, int tval);
void place_gold(struct chunk *c, struct loc grid, int level, uint8_t origin);
void place_secret_door(struct chunk *c, struct loc grid);
void place_closed_door(struct chunk *c, struct loc grid);
void place_random_door(struct chunk *c, struct loc grid);
void place_random_stairs(struct chunk *c, struct loc grid, bool quest,
	bool forced_descent);
void alloc_stairs(struct chunk *c, int feat, int num, int minsep, bool sepany,
	const struct connector *avoid_list, bool quest, bool forced_descent);
void vault_objects(struct chunk *c, struct loc grid, int depth, int num);
void vault_traps(struct chunk *c, struct loc grid, int yd, int xd, int num);
void vault_monsters(struct chunk *c, struct loc grid, int depth, int num);
int alloc_objects(struct chunk *c, int set, int typ, int num, int depth,
	uint8_t origin);
bool alloc_object(struct chunk *c, int set, int typ, int depth, uint8_t origin);
void uncreate_artifacts(struct chunk *c);
void dump_level_simple(const char *basefilename, const char *title,
	struct chunk *c);
void dump_level(ang_file *fo, const char *title, struct chunk *c, int **dist);
void dump_level_header(ang_file *fo, const char *title);
void dump_level_body(ang_file *fo, const char *title, struct chunk *c,
	int **dist);
void dump_level_footer(ang_file *fo);

/* gen-monster.c */
bool mon_restrict(const char *monster_type, int depth,
	int current_depth, bool unique_ok);
void spread_monsters(struct chunk *c, const char *type, int depth, int num, 
	int y0, int x0, int dy, int dx, uint8_t origin);
void get_vault_monsters(struct chunk *c, char racial_symbol[], char *vault_type,
						const char *data, int y1, int y2, int x1, int x2);
void get_chamber_monsters(struct chunk *c, int y1, int x1, int y2, int x2, char *name, int area);


#endif /* !GENERATE_H */
