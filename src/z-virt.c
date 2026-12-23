/**
 * \file z-virt.c
 * \brief Memory management routines
 *
 * Copyright (c) 1997 Ben Harrison.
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
#include "z-virt.h"
#include "z-util.h"

/**
 * Allocate `len` bytes of memory.
 *
 * Returns:
 *  - NULL if `len` == 0; or
 *  - a pointer to a block of memory of at least `len` bytes
 *
 * Doesn't return on out of memory.
 */
void *mem_alloc(size_t len)
{
	/* Note:  the behavior of malloc() when passed a size of zero is
	 * implementation-defined:  either return NULL or return a non-NULL
	 * pointer that should not be dereferenced and should be freed.
	 * Angband enforces the former behavior regardless of what the
	 * platform does.
	 */
	if (!len)
		return NULL;

	void *p = malloc(len);
	if (!p)
		quit("Out of memory!");
	return p;
}

/**
 * Allocates `len` bytes of memory and guarantees that all the bytes are set to
 * zero.
 *
 * Returns NULL if `len` is zero or a pointer to a block of memory of at
 * least `len` bytes.  Does not return on out of memory.
 */
void *mem_zalloc(size_t len)
{
	void *mem = mem_alloc(len);
	if (len)
		memset(mem, 0, len);
	return mem;
}

/**
 * Releases an allocation made by mem_alloc(), mem_zalloc(), or mem_realloc().
 */
void mem_free(void *p)
{
	free(p);
}

/**
 * Reallocates a prior allocation, `p`, made by mem_alloc(), mem_zalloc(), or
 * mem_realloc().  Functions identically to mem_alloc() when `p` is NULL.
 *
 * Returns NULL if `len` is zero (note that `p` is not freed in that case).
 * Otherwise, returns a non-NULL pointer pointing to at least `len` bytes.
 * When `p` is non-NULL as much of the contents as possible pointed to by `p`
 * are preserved at the start of the block pointed to by the returned value,
 * and, if a new block was required, `p` is freed.
 */
void *mem_realloc(void *p, size_t len)
{
	/* Note: up to and including C17, the behavior of realloc() when passed
	 * a zero length was implementation-defined (could return NULL and may
	 * or may not free the passed in pointer or a non-NULL pointer that
	 * should not be dereferenced could be returned).  For C23, the
	 * behavior when a length of zero is used is undefined.
	 */
	if (!len)
		return NULL;

	p = realloc(p, len);
	if (!p)
		quit("Out of Memory!");
	return p;
}

/**
 * Duplicates an existing string `str`, allocating as much memory as necessary.
 */
char *string_make(const char *str)
{
	char *res;
	size_t siz;

	/* Error-checking */
	if (!str) return NULL;

	/* Allocate space for the string (including terminator) */
	siz = strlen(str) + 1;
	res = mem_alloc(siz);

	/* Copy the string (with terminator) */
	my_strcpy(res, str, siz);

	return res;
}

/**
 * Releases a string allocated by string_make() or string_append().
 */
void string_free(char *str)
{
	mem_free(str);
}

/**
 * Reallocates s1 and fills it with the contents of s2 appended to the
 * contents of s1.
 *
 * Returns NULL if s1 and s2 are NULL.  Is equivalent to string_make(s2) if
 * s1 is NULL.  Simply returns s1 if s2 is NULL.
 */
char *string_append(char *s1, const char *s2)
{
	size_t len;
	if (!s1 && !s2) {
		return NULL;
	} else if (s1 && !s2) {
		return s1;
	} else if (!s1 && s2) {
		return string_make(s2);
	}
	len = strlen(s1);
	s1 = mem_realloc(s1, len + strlen(s2) + 1);
	my_strcpy(s1 + len, s2, strlen(s2) + 1);
	return s1;
}
