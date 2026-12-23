/**
 * \file z-file.h
 * \brief Low-level file (and directory) handling
 *
 * Copyright (c) 1997-2007 Ben Harrison, pelpel, Andi Sidwell, Matthew Jones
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
#ifndef INCLUDED_Z_FILE_H
#define INCLUDED_Z_FILE_H

#include "h-basic.h"

/*
 * ------------------------------------------------------------------------
 * Permissions code
 * ------------------------------------------------------------------------ */


extern int player_uid;
extern int player_egid;

void safe_setuid_grab(void);
void safe_setuid_drop(void);


/*
 * ------------------------------------------------------------------------
 * Path building code
 * ------------------------------------------------------------------------ */


size_t path_build(char *buf, size_t len, const char *base, const char *leaf);
int path_normalize(char *buf, size_t len, const char *path_in,
		bool trailing_sep, size_t *req_len, size_t *root_len);
size_t path_filename_index( const char *path );

/*
 * ------------------------------------------------------------------------
 * File access code
 * ------------------------------------------------------------------------ */


/**
 * An opaque file handle for Angband file handling.
 */
typedef struct ang_file ang_file;

/**
 * Specifies what kind of access is required to a file.  See file_open().
 */
typedef enum
{
	MODE_WRITE,
	MODE_READ,
	MODE_APPEND
} file_mode;

/**
 * Specifies what kind of thing a file is, when writing.  See file_open().
 */
typedef enum
{
	FTYPE_TEXT = 1,
	FTYPE_SAVE,
	FTYPE_RAW,
	FTYPE_HTML
} file_type;


bool file_exists(const char *fname);
bool file_delete(const char *fname);

void file_get_savefile(char *filename, size_t max, const char *base,
	const char *ext);
void file_get_tempfile(char *filename, size_t max, const char *base,
	const char *ext);

bool file_move(const char *fname, const char *newname);
bool file_newer(const char *first, const char *second);


/* File handle creation */

extern void (*file_open_hook)(const char *path, file_type ftype);


ang_file *file_open(const char *buf, file_mode mode, file_type ftype);
bool file_close(ang_file *f);


/* File locking */

void file_lock(ang_file *f);
void file_unlock(ang_file *f);


/* Line-based IO */

bool file_getl(ang_file *f, char *buf, size_t n);
bool file_put(ang_file *f, const char *buf);
bool file_putf(ang_file *f, const char *fmt, ...)
	ATTRIBUTE ((format (printf, 2, 3)));
bool file_vputf(ang_file *f, const char *fmt, va_list vp);

/* Byte-based IO */

bool file_skip(ang_file *f, int bytes);
int file_read(ang_file *f, char *buf, size_t n);
bool file_write(ang_file *f, const char *buf, size_t n);
bool file_readc(ang_file *f, uint8_t *b);
bool file_writec(ang_file *f, uint8_t b);


/*
 * ------------------------------------------------------------------------
 * Directory code
 * ------------------------------------------------------------------------ */


bool dir_exists(const char *dirname);
bool dir_create(const char *dirname);

/**
 * An opaque file handle for Angband directory handling.
 */
typedef struct ang_dir ang_dir;


ang_dir *my_dopen(const char *dirname);
bool alter_ang_dir_only_files(ang_dir *dir, bool newval);
bool my_dread(ang_dir *dir, char *fname, size_t len);
void my_dclose(ang_dir *dir);

#endif /* INCLUDED_Z_FILE_H */
