/**
 * \file config.h
 * \brief Configuration options
 *
 * Copyright (c) 1997 Ben Harrison, James E. Wilson, Robert A. Koeneke
 * Copyright (c) 2013 Chris Carr, Andi Sidwell
 *
 * This software may be copied and distributed for educational, research,
 * and not for profit purposes provided that this copyright and statement
 * are included in all such copies.  Other copyrights may also apply.
 */

#ifndef INCLUDED_CONFIG_H
#define INCLUDED_CONFIG_H

/*
 * ------------------------------------------------------------------------
 * Some really important things you ought to change
 * ------------------------------------------------------------------------ */


#ifndef DEFAULT_CONFIG_PATH
/**
 * Default path for per-installation configurable data (always the customize
 * directory and, if the GAMEDATA_IN_LIB preprocessor macro is not set, the
 * gamedata directory) when the port uses main.c or for unit test cases using
 * set_file_paths()
 *
 * Using "./lib/" below tells Angband that the user will run angband from the
 * same directory that contains the "lib" directory:  a reasonable but
 * imperfect default.
 *
 * cmake or configure will override what is set here.  If you are not using one
 * of those to set up the build and want a version that is installed at a fixedo
 * location, set DEFAULT_CONFIG_PATH to the directory where the configurable
 * data will be stored:  "/etc/angband/" is a common choice for a system-wide
 * installation on a Unix/Unix-like system.
 */
# define DEFAULT_CONFIG_PATH "." PATH_SEP "lib" PATH_SEP
#endif 

#ifndef DEFAULT_LIB_PATH
/**
 * Default path for per-installation static data (always the help, screens,
 * fonts, tiles, sounds, and icons directories and, if the GAMEDATA_IN_LIB
 * preprocessor macro is set, the gamedata directory) when the port uses main.c
 * or for unit test cases using set_file_paths()
 *
 * Using "./lib/" below tells Angband that the user will run angband from the
 * same directory that contains the "lib" directory:  a reasonable but
 * imperfect default.
 *
 * cmake or configure will override what is set here.  If you are not using one
 * of those to set up the build and want a version that is installed at a fixed
 * location, set DEFAULT_LIB_PATH to the directory where the static data will
 * be stored:  "/usr/share/angband/" is a common choice for a system-wide
 * installation on a Unix/Unix-like system.
 */
# define DEFAULT_LIB_PATH "." PATH_SEP "lib" PATH_SEP
#endif 

#ifndef DEFAULT_DATA_PATH
/**
 * Default path for per-installation variable data (the save, panic, and scores
 * directories) when the port uses main.c or for unit test cases using
 * set_file_paths()
 *
 * When the USE_PRIVATE_PATHS preprocessor macro is set, the save, panic, and
 * scores directories will be placed in the user directory instead.  If
 * PRIVATE_USER_PATH is set, that, with the contents of the VERSION_NAME
 * preprocessor macro and a path separator appended, is where the user
 * directory will be placed.  Otherwise (there is an exception for the native
 * macOS front end; if that is of interest look at init_file_paths()), the user
 * directory is what is passed as the third argument to init_file_paths() with
 * "user/" appended.. For main.c and the test cases using set_file_paths(),
 * the third argument to init_file_paths() is DEFAULT_DATA_PATH.
 *
 * Using "./lib/" below tells Angband that the user will run angband from the
 * same directory that contains the "lib" directory:  a reasonable but
 * imperfect default.
 *
 * cmake or configure will override what is set here.  If you are not using
 * one of those to set up the build and want a version that is installed at a
 * fixed location, set DEFAULT_DATA_PATH to the directory where the
 * configurable data will be stored:  "/var/games/angband" is a common choice
 * for a system-wide installation on a Unix/Unix-like system (on such a system
 * you will want to ensure PRIVATE_USER_PATH is set).
 */
# define DEFAULT_DATA_PATH "." PATH_SEP "lib" PATH_SEP
#endif 


#if defined(UNIX) && !defined(MACH_O_CARBON) && !defined(PRIVATE_USER_PATH) && !defined(DJGPP)
/**
 * OPTION: Create and use a hidden directory in the users home directory
 * for storing pref files and character dumps.
 */
# define PRIVATE_USER_PATH "~/.angband"
#endif


#endif /* !INCLUDED_CONFIG_H */
