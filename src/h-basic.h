/**
 * \file h-basic.h
 * \brief The lowest level header
 *
 * Copyright (c) 1997 Ben Harrison, James E. Wilson, Robert A. Koeneke
 *
 * This software may be copied and distributed for educational, research,
 * and not for profit purposes provided that this copyright and statement
 * are included in all such copies.  Other copyrights may also apply.
 */

#ifndef INCLUDED_H_BASIC_H
#define INCLUDED_H_BASIC_H

/*
 * Include autoconf autodetections, otherwise try to autodetect ourselves
 */
#ifdef HAVE_CONFIG_H

# include "autoconf.h"

#else

# if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 199901L
#  define HAVE_STDbool_H
# endif

/*
 * Everyone except RISC OS has fcntl.h and sys/stat.h
 */
#define HAVE_FCNTL_H
#define HAVE_STAT

#endif /* HAVE_CONFIG_H */

/*
 * Extract the "WINDOWS" flag from the compiler
 */
# if defined(_Windows) || defined(__WINDOWS__) || \
     defined(__WIN32__) || defined(WIN32) || \
     defined(__WINNT__) || defined(__NT__)
#  ifndef WINDOWS
#   define WINDOWS
#  endif
# endif

/*
 * Define UNIX if our OS is UNIXy
 */
#if !defined(WINDOWS) && !defined(GAMEBOY) && !defined(NDS)
# define UNIX

# ifndef HAVE_DIRENT_H
#  define HAVE_DIRENT_H
# endif

/*
 * May need to be tightened:  without autoconf.h assume all Unixes have mkdir(),
 * sigaction(), and sigprocmask().
 */
# if !defined(HAVE_MKDIR) && !defined(HAVE_CONFIG_H)
#   define HAVE_MKDIR
# endif
# if !defined(HAVE_SIGACTION) && !defined(HAVE_CONFIG_H)
#   define HAVE_SIGACTION 1
# endif
# if !defined(HAVE_SIGPROCMASK) && !defined(HAVE_CONFIG_H)
#   define HAVE_SIGPROCMASK 1
# endif

#endif

/*
 * Every system seems to use its own symbol as a path separator.
 *
 * Default to the standard Unix slash, but attempt to change this
 * for various other systems.  Note that any system that uses the
 * "period" as a separator (i.e. RISCOS) will have to pretend that
 * it uses the slash, and do its own mapping of period <-> slash.
 *
 * It is most definitely wrong to have such things here.  Platform-specific
 * code should handle shifting Angband filenames to platform ones. XXX
 */
#undef PATH_SEP
/** The path separator for the system as a string constant */
#define PATH_SEP "/"
/** The path separator for the system as a character constant */
#define PATH_SEPC '/'

#ifdef WINDOWS
# undef PATH_SEP
# undef PATH_SEPC
# define PATH_SEP "\\"
# define PATH_SEPC '\\'
#endif


/*
 * ------------------------------------------------------------------------
 * Include the library header files
 * ------------------------------------------------------------------------ */


/* Use various POSIX functions if available */
#undef _GNU_SOURCE
#define _GNU_SOURCE

/* ANSI C headers */
#include <ctype.h>
#include <stdbool.h>
#include <stdint.h>
#include <errno.h>
#include <limits.h>
#include <assert.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <time.h>

#include <wchar.h>
#include <wctype.h>

/* POSIX headers */
#ifdef UNIX
# include <pwd.h>
# include <sys/stat.h>
# include <unistd.h>
#endif

#if defined(__GNUC__) || defined(__clang__)
#define ATTRIBUTE __attribute__
#else
#define ATTRIBUTE(x)
#endif

/*
 * ------------------------------------------------------------------------
 * Define the basic game types
 * ------------------------------------------------------------------------ */


/**
 * errr is an error code
 */

typedef int errr;

/** Debugging macro that expands to "x" */
#define DSTRINGIFY(x) #x
/** Debugging macro that expands to "x" */
#define DSTRING(x)    DSTRINGIFY(x)
/**
 * Debugging macro that expands to "source_file:source_line: " where
 * source_file and source_line are substituted with what is appropriate for
 * the line with the macro
 */
#define DHERE         __FILE__ ":" DSTRING(__LINE__) ": "


/*
 * ------------------------------------------------------------------------
 * Basic math macros
 * ------------------------------------------------------------------------ */


#undef MIN
#undef MAX
#undef ABS
#undef SGN
#undef CMP

/**
 * Evaluates to the smaller of a and b; accesses each argument multiple times
 * so this is unsafe to use if either argument contains ++ or --
 */
#define MIN(a,b)	(((a) > (b)) ? (b)  : (a))
/**
 * Evaluates to the larger of a and b; accesses each argument multiple times
 * so this is unsafe to use if either argument contains ++ or --
 */
#define MAX(a,b)	(((a) < (b)) ? (b)  : (a))
/**
 * Evaluates to the absolute value of a; beware that on most systems (those
 * using two's complement representation for signed integers) ABS(a) will either
 * overflow or return a itself when a is equal to INT_MIN or LONG_MIN; accesses
 * the argument multiple times so this unsafe to use if that argument uses ++
 * or --
 */
#define ABS(a)		(((a) < 0)   ? (-(a)) : (a))
/**
 * Evaluates to -1 if a is negative, 0 if a is 0, or 1 if a is positive;
 * access the argument multiple times so this is unsafe to use if that argument
 * uses ++ or --
 */
#define SGN(a)		(((a) < 0)   ? (-1) : ((a) != 0))
/**
 * Evaluates to -1 if a is less than, 0 if a equals b, or 1 if a is greater
 * than b; accesses both arguments multiple times to this is unsafe to use if
 * either argument contains ++ or --
 */
#define CMP(a,b) ((a) < (b) ? -1 : ((b) < (a) ? 1 : 0))


/*
 * ------------------------------------------------------------------------
 * Useful fairly generic macros
 * ------------------------------------------------------------------------ */


/**
 * Given an array, determine how many elements are in it.
 */
#define N_ELEMENTS(a) (sizeof(a) / sizeof((a)[0]))

/*
 * ------------------------------------------------------------------------
 * Some hackish character manipulation
 * ------------------------------------------------------------------------ */


/**
 * Convert a lower case letter to its zero-based index in English's
 * alphabetical order for a to z
 */
#define A2I(X)	((X) - 'a')
/**
 * Convert a zero-based index in English's alphabetical order for a to z to
 * the corresponding character code
 */
#define I2A(X)	((X) + 'a')
/**
 * Convert a decimal digit character (i.e '0', '1', ....) to its corresponding
 * numeric value
 */
#define D2I(X)	((X) - '0')
/**
 * Convert a value in [0, 9] to the corresponding decimal digit character
 */
#define I2D(X)	((X) + '0')

#endif /* INCLUDED_H_BASIC_H */
