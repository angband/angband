/**
 * \file z-util.h
 * \brief Low-level string handling and other utilities.
 *
 * Copyright (c) 1997-2005 Ben Harrison, Robert Ruehlmann.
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

#ifndef INCLUDED_Z_UTIL_H
#define INCLUDED_Z_UTIL_H

#include "h-basic.h"


struct my_rational {
	unsigned int n; /**< numerator */
	unsigned int d; /**< denominator */
};


/*
 * ------------------------------------------------------------------------
 * Available variables
 * ------------------------------------------------------------------------ */


extern char *argv0;


extern size_t (*text_mbcs_hook)(wchar_t *dest, const char *src, int n);
extern int (*text_wctomb_hook)(char *s, wchar_t wchar);
extern int (*text_wcsz_hook)(void);
extern int (*text_iswprint_hook)(wint_t wc);
extern wchar_t *(*text_wcschr_hook)(const wchar_t *wcs, wchar_t wc);
extern size_t (*text_wcslen_hook)(const wchar_t *s);
extern void (*plog_aux)(const char *);
extern void (*quit_aux)(const char *);


/*
 * ------------------------------------------------------------------------
 * Available Functions
 * ------------------------------------------------------------------------ */


/**
 * Return "s" (or not) depending on whether n is singular.
 */
#define PLURAL(n)		((n) == 1 ? "" : "s")

/**
 * Return the verb form matching the given count
 */
#define VERB_AGREEMENT(count, singular, plural)    (((count) == 1) ? (singular) : (plural))


size_t utf8_strlen(const char *s);
void utf8_clipto(char *s, size_t n);
char *utf8_fskip(char *s, size_t n, char *lim);
size_t utf8_fcount(const char *s, size_t n, const char *lim, size_t *nleft);
char *utf8_rskip(char *s, size_t n, char *lim);
size_t utf8_rcount(const char *s, size_t n, const char *lim, size_t *nleft);
size_t utf32_to_utf8(char *out, size_t n_out, const uint32_t *in, size_t n_in,
	size_t *pn_cnvt);
bool utf32_isprint(uint32_t v);

int my_stricmp(const char *s1, const char *s2);
int my_strnicmp(const char *a, const char *b, int n);
char *my_stristr(const char *string, const char *pattern);
size_t my_strcpy(char *buf, const char *src, size_t bufsize);
size_t my_strcat(char *buf, const char *src, size_t bufsize);
void my_strcap(char *buf);
bool streq(const char *s, const char *t);
bool prefix(const char *s, const char *t);
bool prefix_i(const char *s, const char *t);
bool suffix(const char *s, const char *t);
bool suffix_i(const char *s, const char *t);

#define streq(s, t)		(!strcmp(s, t))

void strskip(char *s, const char c, const char e);
void strescape(char *s, const char c);

int hex_str_to_int(const char *s);

void strunescape(char *s);

bool contains_only_spaces(const char* s);

bool is_a_vowel(int ch);

size_t text_mbstowcs(wchar_t *dest, const char *src, int n);
int text_wctomb(char *s, wchar_t wchar);
int text_wcsz(void);
int text_iswprint(wint_t wc);
wchar_t *text_wcschr(const wchar_t *wcs, wchar_t wc);
size_t text_wcslen(const wchar_t *s);

void plog(const char *str);

void quit(const char *str);

void sort(void *base, size_t nmemb, size_t smemb,
		int (*comp)(const void *, const void *));

uint32_t djb2_hash(const char *str);

int add_guardi(int a, int b);
int sub_guardi(int a, int b);
int add_guardi16(int16_t a, int16_t b);
int sub_guardi16(int16_t a, int16_t b);
int mean(const int *nums, int size, struct my_rational *frac);
int variance(const int *nums, int size, bool unbiased, bool of_mean,
		struct my_rational *frac);
unsigned int gcd(unsigned int a, unsigned int b);
struct my_rational my_rational_construct(unsigned int numerator,
		unsigned int denominator);
unsigned int my_rational_to_uint(const struct my_rational *a,
		unsigned int scale, unsigned int *remainder);
struct my_rational my_rational_product(const struct my_rational *a,
		const struct my_rational *b);
struct my_rational my_rational_sum(const struct my_rational *a,
		const struct my_rational *b);

#endif /* INCLUDED_Z_UTIL_H */
