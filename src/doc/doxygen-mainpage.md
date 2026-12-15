This documentation was automatically generated from the game's source code
using doxygen.  It does not cover the game's data files in
lib/gamedata or the preferences in lib/customize.  Each of Vanilla Angband's
data files is briefly described in
https://angband.readthedocs.io/en/latest/hacking/modifying.html#the-data-files .
For more information than that, it is best to look at the comments at the
start of the data files.  For the preferences,
https://angband.readthedocs.io/en/latest/customize.html has some documentation
aimed at the typical player.  https://angband.readthedocs.io/en/latest/hacking/modifying.html#making-graphical-tilesets
has more specific instructions about the preference files for graphical
tilesets.

You might look at https://angband.readthedocs.io/en/latest/hacking/how-it-works.html
for an overview of the game's code.  If there are details about a particular
structure or file that are not mentioned there, you may find them in the
structures and files menus that doxygen put at the top of this page.

If you want to find how a particular game command is implemented and are
impatient, look at cmds.h and see if a function's name matches up with
the command you are looking for.  To be more thorough about pinning down the
command, look at the #cmd_item, #cmd_info, #cmd_util, and #cmd_hidden arrays
in ui-game.c .  Some commands entries in those arrays will refer to the command
by a CMD_ constant that is not CMD_NULL.  For those, look at the #game_cmds
array in cmd-core.c which maps the constant to the name of the function
implementing the command.  Other entries in the ui-game.c's arrays use
CMD_NULL followed by the name of the function that executes the command.

If you are interested in dungeon generation, look at cave_generate() in
generate.c.  That function controls the process of creating a new level.
There is a bit of indirection involved:  lib/gamedata/dungeon_profile.txt
specifies types of dungeons by name ("classic", "modified", "moria", ...)
which are implement by functions (classic_gen(), modified_gen(), moria_gen(),
...) in gen-cave.c.  Something similar happens with how a room on a level
is generated.  To find the function implementing a room named in
lib/gamedata/dungeon_profile.txt , look at list-rooms.h , locate the ROOM()
macro whose first argument matches that name, then the name of the function
that builds that type of room is build_ prepended to the last argument in
ROOM() macro.  For instance, build_simple() handles the basic rectangular
rooms (with some minor variations).  The functions to build individual rooms
are all in gen-room.c.

If you are interested in tracing the game's logic after initialization,
start with play_game() in ui-game.c.  The key function that it calls to
do virtually all the work is game-world.c's run_game_loop().

If you are interested in how the game's data is initialized, look at
init_angband() in init.c.  Via the init function pointers in elements of
init.c's #modules array, that calls quarks_init(), messages_init(),
visuals_module_init(), init_arrays(), init_player(), run_template_parser(),
init_rune(), init_obj_make(), init_ignore(), init_race_allocs(), store_init(),
and init_options().   init_arrays(), in turn, calls run_parser() on each
parser specified in init.c's #pl array.
