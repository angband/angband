/**
 * \file sdl2/pui-ctrl.c
 * \brief Define handlers for simple controls used by the primitive UI toolkit
 * for SDL2.
 *
 * Copyright (c) 2023 Eric Branlund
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

#include "pui-ctrl.h"
#include "pui-dlg.h"
#include "pui-foc.h"
#include "pui-misc.h"
#include <limits.h>


static const char *get_image_type_name(const struct sdlpui_control *c);
static void render_image(struct sdlpui_control *c, struct sdlpui_dialog *d,
		struct sdlpui_window *w, SDL_Renderer *r);
static void resize_image(struct sdlpui_control *c, struct sdlpui_dialog *d,
		struct sdlpui_window *w, int width, int height);
static void query_image_natural_size(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		int *width, int *height);
static void cleanup_image(struct sdlpui_control *c);

static const char *get_label_type_name(const struct sdlpui_control *c);
static const char *get_label_caption(const struct sdlpui_control *c);
static void change_label_caption(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		const char *new_caption);
static void render_label(struct sdlpui_control *c, struct sdlpui_dialog *d,
		struct sdlpui_window *w, SDL_Renderer *r);
static void resize_label(struct sdlpui_control *c, struct sdlpui_dialog *d,
		struct sdlpui_window *w, int width, int height);
static void query_label_natural_size(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		int *width, int *height);
static void cleanup_label(struct sdlpui_control *c);

static const char *get_pb_type_name(const struct sdlpui_control *c);
static const char *get_pb_caption(const struct sdlpui_control *c);
static void change_pb_caption(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		const char *new_caption);
static void render_pb(struct sdlpui_control *c, struct sdlpui_dialog *d,
		struct sdlpui_window *w, SDL_Renderer *r);
static void respond_default_pb(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		enum sdlpui_action_hint hint);
static int get_pb_interactable_component(struct sdlpui_control *c,
		SDL_bool first);
static void resize_pb(struct sdlpui_control *c, struct sdlpui_dialog *d,
		struct sdlpui_window *w, int width, int height);
static void query_pb_natural_size(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		int *width, int *height);
static SDL_bool is_pb_disabled(const struct sdlpui_control *c);
static SDL_bool set_pb_disabled(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		SDL_bool disabled);
static int get_pb_tag(const struct sdlpui_control *c);
static int set_pb_tag(struct sdlpui_control *c, int new_tag);
static void cleanup_pb(struct sdlpui_control *c);

static SDL_bool handle_mb_mousemove(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		const struct SDL_MouseMotionEvent *e);
static SDL_bool handle_mb_mousewheel(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		const struct SDL_MouseWheelEvent *e);
static const char *get_mb_type_name(const struct sdlpui_control *c);
static const char *get_mb_caption(const struct sdlpui_control *c);
static void change_mb_caption(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		const char *new_caption);
static int get_mb_values(const struct sdlpui_control *c,
		const struct sdlpui_dialog *d, const struct sdlpui_window *w,
		va_list vp);
static SDL_bool set_mb_values(struct sdlpui_control *c, struct sdlpui_dialog *d,
		struct sdlpui_window *w, SDL_bool notify,
		enum sdlpui_action_hint hint, va_list vp);
static void render_mb(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		SDL_Renderer *r);
static void respond_default_mb(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		enum sdlpui_action_hint hint);
static void gain_focus_mb(struct sdlpui_control *c, struct sdlpui_dialog *d,
		struct sdlpui_window *w, enum sdlpui_action_hint ah,
		int comp_ind);
static void lose_focus_mb(struct sdlpui_control *c, struct sdlpui_dialog *d,
		struct sdlpui_window *w, enum sdlpui_action_hint ah,
		struct sdlpui_control *new_c, struct sdlpui_dialog *new_d);
static void lose_child_mb(struct sdlpui_control *c,
		struct sdlpui_dialog *child);
static int get_mb_interactable_component(struct sdlpui_control *c,
		SDL_bool first);
static int step_within_mb(struct sdlpui_control *c, SDL_bool forward);
static int get_mb_interactable_component_at(struct sdlpui_control *c, Sint32 x,
		Sint32 y);
static void resize_mb(struct sdlpui_control *c, struct sdlpui_dialog *d,
		struct sdlpui_window *w, int width, int height);
static void query_mb_natural_size(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		int *width, int *height);
static SDL_bool is_mb_disabled(const struct sdlpui_control *c);
static SDL_bool set_mb_disabled(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		SDL_bool disabled);
static int get_mb_tag(const struct sdlpui_control *c);
static int set_mb_tag(struct sdlpui_control *c, int new_tag);
static void cleanup_mb(struct sdlpui_control *c);

static SDL_bool handle_sb_key(struct sdlpui_control *c, struct sdlpui_dialog *d,
		struct sdlpui_window *w, const SDL_KeyboardEvent *e);
static SDL_bool handle_sb_mouseclick(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		const struct SDL_MouseButtonEvent *e);
static SDL_bool handle_sb_mousemove(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		const struct SDL_MouseMotionEvent *e);
static SDL_bool handle_sb_mousewheel(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		const struct SDL_MouseWheelEvent *e);
static const char *get_sb_type_name(const struct sdlpui_control *c);
static int get_sb_values(const struct sdlpui_control *c,
		const struct sdlpui_dialog *d, const struct sdlpui_window *w,
		va_list vp);
static SDL_bool set_sb_values(struct sdlpui_control *c, struct sdlpui_dialog *d,
		struct sdlpui_window *w, SDL_bool notify,
		enum sdlpui_action_hint hint, va_list vp);
static void render_sb(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		SDL_Renderer *r);
static int get_sb_interactable_component(struct sdlpui_control *c,
		SDL_bool first);
static int step_within_sb(struct sdlpui_control *c, SDL_bool forward);
static int get_sb_interactable_component_at(struct sdlpui_control *c, Sint32 x,
		Sint32 y);
static void query_sb_natural_size(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		int *width, int *height);
static SDL_bool is_sb_disabled(const struct sdlpui_control *c);
static SDL_bool set_sb_disabled(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		SDL_bool disabled);
static int get_sb_tag(const struct sdlpui_control *c);
static int set_sb_tag(struct sdlpui_control *c, int new_tag);
static void cleanup_sb(struct sdlpui_control *c);

static int get_sl_nvis(const struct sdlpui_control *c, int round);
static SDL_bool handle_sl_key(struct sdlpui_control *c, struct sdlpui_dialog *d,
		struct sdlpui_window *w, const SDL_KeyboardEvent *e);
static SDL_bool handle_sl_mouseclick(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		const struct SDL_MouseButtonEvent *e);
static SDL_bool handle_sl_mousemove(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		const struct SDL_MouseMotionEvent *e);
static SDL_bool handle_sl_mousewheel(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		const struct SDL_MouseWheelEvent *e);
static const char *get_sl_type_name(const struct sdlpui_control *c);
static int get_sl_values(const struct sdlpui_control *c,
		const struct sdlpui_dialog *d, const struct sdlpui_window *w,
		va_list vp);
static SDL_bool set_sl_values(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		SDL_bool notify, enum sdlpui_action_hint hint, va_list vp);
static void render_sl(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		SDL_Renderer *r);
static int get_sl_interactable_component(struct sdlpui_control *c,
		SDL_bool first);
static int step_within_sl(struct sdlpui_control *c, SDL_bool forward);
static int get_sl_interactable_component_at(struct sdlpui_control *c, Sint32 x,
		Sint32 y);
static void query_sl_natural_size(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		int *width, int *height);
static SDL_bool is_sl_disabled(const struct sdlpui_control *c);
static SDL_bool set_sl_disabled(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		SDL_bool disabled);
static int get_sl_tag(const struct sdlpui_control *c);
static int set_sl_tag(struct sdlpui_control *c, int new_tag);
static void cleanup_sl(struct sdlpui_control *c);

Uint32 SDLPUI_CTRL_IMAGE = 0;
Uint32 SDLPUI_CTRL_LABEL = 0;
Uint32 SDLPUI_CTRL_MENU_BUTTON = 0;
Uint32 SDLPUI_CTRL_PUSH_BUTTON = 0;
Uint32 SDLPUI_CTRL_SCROLL_BAR = 0;
Uint32 SDLPUI_CTRL_SCROLLED_LIST = 0;

/** Function table for sdlpui_image */
static const struct sdlpui_control_funcs image_funcs = {
	NULL,
	NULL,
	NULL,
	NULL,
	NULL,
	NULL,
	get_image_type_name,
	NULL,
	NULL,
	NULL,
	NULL,
	render_image,
	NULL,
	NULL,
	NULL,
	NULL,
	NULL,
	NULL,
	NULL,
	resize_image,
	query_image_natural_size,
	NULL,
	NULL,
	NULL,
	NULL,
	cleanup_image
};

/** Function table for sdlpui_label */
static const struct sdlpui_control_funcs label_funcs = {
	NULL,
	NULL,
	NULL,
	NULL,
	NULL,
	NULL,
	get_label_type_name,
	get_label_caption,
	change_label_caption,
	NULL,
	NULL,
	render_label,
	NULL,
	NULL,
	NULL,
	NULL,
	NULL,
	NULL,
	NULL,
	resize_label,
	query_label_natural_size,
	NULL,
	NULL,
	NULL,
	NULL,
	cleanup_label
};

/** Function table for sdlpui_push_button */
static const struct sdlpui_control_funcs push_button_funcs = {
	sdlpui_control_handle_key,
	NULL,
	NULL,
	sdlpui_control_handle_mouseclick,
	sdlpui_control_handle_mousemove,
	NULL,
	get_pb_type_name,
	get_pb_caption,
	change_pb_caption,
	NULL,
	NULL,
	render_pb,
	respond_default_pb,
	NULL,
	NULL,
	NULL,
	get_pb_interactable_component,
	NULL,
	NULL,
	resize_pb,
	query_pb_natural_size,
	is_pb_disabled,
	set_pb_disabled,
	get_pb_tag,
	set_pb_tag,
	cleanup_pb
};

/** Function table for sdlpui_menu_button */
static const struct sdlpui_control_funcs menu_button_funcs = {
	sdlpui_control_handle_key,
	NULL,
	NULL,
	sdlpui_control_handle_mouseclick,
	handle_mb_mousemove,
	handle_mb_mousewheel,
	get_mb_type_name,
	get_mb_caption,
	change_mb_caption,
	get_mb_values,
	set_mb_values,
	render_mb,
	respond_default_mb,
	gain_focus_mb,
	lose_focus_mb,
	lose_child_mb,
	get_mb_interactable_component,
	step_within_mb,
	get_mb_interactable_component_at,
	resize_mb,
	query_mb_natural_size,
	is_mb_disabled,
	set_mb_disabled,
	get_mb_tag,
	set_mb_tag,
	cleanup_mb
};

/** Function table for sdlpui_scroll_bar */
const struct sdlpui_control_funcs scroll_bar_funcs = {
	handle_sb_key,
	NULL,
	NULL,
	handle_sb_mouseclick,
	handle_sb_mousemove,
	handle_sb_mousewheel,
	get_sb_type_name,
	NULL,
	NULL,
	get_sb_values,
	set_sb_values,
	render_sb,
	NULL,
	NULL,
	NULL,
	NULL,
	get_sb_interactable_component,
	step_within_sb,
	get_sb_interactable_component_at,
	NULL,
	query_sb_natural_size,
	is_sb_disabled,
	set_sb_disabled,
	get_sb_tag,
	set_sb_tag,
	cleanup_sb
};


/** Function table for sdlpui_scrolled_list */
const struct sdlpui_control_funcs scrolled_list_funcs = {
	handle_sl_key,
	NULL,
	NULL,
	handle_sl_mouseclick,
	handle_sl_mousemove,
	handle_sl_mousewheel,
	get_sl_type_name,
	NULL,
	NULL,
	get_sl_values,
	set_sl_values,
	render_sl,
	NULL,
	NULL,
	NULL,
	NULL,
	get_sl_interactable_component,
	step_within_sl,
	get_sl_interactable_component_at,
	NULL,
	query_sl_natural_size,
	is_sl_disabled,
	set_sl_disabled,
	get_sl_tag,
	set_sl_tag,
	cleanup_sl
};


static const char *get_image_type_name(const struct sdlpui_control *c)
{
	return "image";
}


static void render_image(struct sdlpui_control *c, struct sdlpui_dialog *d,
		struct sdlpui_window *w, SDL_Renderer *r)
{
	struct sdlpui_image *ip;

	SDL_assert(c->type_code == SDLPUI_CTRL_IMAGE && c->priv);
	ip = c->priv;
	SDLPUI_RENDER_TRACER((*c->ftb->get_type_name)(c), c, "(none)",
		c->rect, ip->image_rect, d->texture);

	if (ip->image_rect.w > 0 && ip->image_rect.h > 0) {
		SDL_Rect dst_r = ip->image_rect;

		/* Get the coordinates relative to the dialog. */
		dst_r.x += c->rect.x;
		dst_r.y += c->rect.y;
		if (!d->texture) {
			/*
			 * Rendering directly to the window's buffer, so use
			 * its coordinates.
			 */
			dst_r.x += d->rect.x;
			dst_r.y += d->rect.y;
		}
		SDL_RenderCopy(r, ip->image, NULL, &dst_r);
	}
}


static void resize_image(struct sdlpui_control *c, struct sdlpui_dialog *d,
		struct sdlpui_window *w, int width, int height)
{
	struct sdlpui_image *ip;
	int tw, th, mhor, mver, nw, nh;

	SDL_assert(c->type_code == SDLPUI_CTRL_IMAGE && c->priv);
	ip = c->priv;

	if (SDL_QueryTexture(ip->image, NULL, NULL, &tw, &th)) {
		SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
			"SDL_QueryTexture() failed: %s", SDL_GetError());
		sdlpui_force_quit();
	}
	mhor = ip->left_margin + ip->right_margin;
	mver = ip->top_margin + ip->bottom_margin;
	nw = tw + mhor;
	nh = th + mver;

	if (width <= mhor || height <= mver) {
		/* No room to display anything at all. */
		ip->image_rect.x = 0;
		ip->image_rect.y = 0;
		ip->image_rect.w = 0;
		ip->image_rect.h = 0;
		return;
	}
	if (width >= nw && height >= nh) {
		/*
		 * Can display at the native size.  The internal rectangle
		 * has the same dimensions as the image.
		 */
		ip->image_rect.w = tw;
		ip->image_rect.h = th;
	} else {
		/*
		 * Set the internal rectangle dimensions to keep close to the
		 * original aspect ratio.
		 */
		long shor = (width >= nw) ?
			100L :
			(100L * tw + (width - mhor) / 2) / (width - mhor);
		long sver = (height >= nh) ?
			100L :
			(100L * th + (height - mver) / 2) / (height - mver);
		long scale = (shor <= sver) ? shor : sver;

		ip->image_rect.w = (int)((tw * scale + 50L) / 100L);
		ip->image_rect.h = (int)((th * scale + 50L) / 100L);
		if (ip->image_rect.w < 1) {
			ip->image_rect.w = 1;
		}
		if (ip->image_rect.h < 1) {
			ip->image_rect.h = 1;
		}
	}

	/*
	 * In x, honor the alignment specified when created.  In y, center if
	 * the full size of the control exceeds the inner rectangle's height
	 * plus the vertical margins.
	 */
	SDL_assert(width >= ip->image_rect.w + mhor);
	switch (ip->halign) {
	case SDLPUI_HOR_LEFT:
		ip->image_rect.x = ip->left_margin;
		break;

	case SDLPUI_HOR_RIGHT:
		ip->image_rect.x = width - ip->image_rect.w - ip->right_margin;
		break;

	default:
		ip->image_rect.x = (width - ip->image_rect.w - mhor) / 2
			+ ip->left_margin;
		break;
	}
	SDL_assert(height >= ip->image_rect.h + mver);
	ip->image_rect.y = (height - ip->image_rect.h - mver) / 2
		+ ip->top_margin;
	c->rect.w = width;
	c->rect.h = height;
}


static void query_image_natural_size(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		int *width, int *height)
{
	struct sdlpui_image *ip;

	SDL_assert(c->type_code == SDLPUI_CTRL_IMAGE && c->priv);
	ip = c->priv;
	if (SDL_QueryTexture(ip->image, NULL, NULL, width, height)) {
		SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
			"SDL_QueryTexture() failed: %s", SDL_GetError());
		sdlpui_force_quit();
	}
	*width += ip->left_margin + ip->right_margin;
	*height += ip->top_margin + ip->bottom_margin;
}


static void cleanup_image(struct sdlpui_control *c)
{
	struct sdlpui_image *ip;

	SDL_assert(c->type_code == SDLPUI_CTRL_IMAGE && c->priv);
	ip = c->priv;
	c->ftb = NULL;
	c->priv = NULL;
	c->type_code = 0;
	SDL_DestroyTexture(ip->image);
	SDL_free(ip);
}


static const char *get_label_type_name(const struct sdlpui_control *c)
{
	return "label";
}


static const char *get_label_caption(const struct sdlpui_control *c)
{
	struct sdlpui_label *lp;

	SDL_assert(c->type_code == SDLPUI_CTRL_LABEL && c->priv);
	lp = c->priv;
	return lp->caption;
}


static void change_label_caption(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		const char *new_caption)
{
	char *caption_copy = SDL_strdup(new_caption);
	struct sdlpui_label *lp;

	if (!caption_copy) {
		SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
			"could not allocate caption in change_label_caption()");
		sdlpui_force_quit();
	}
	SDL_assert(c->type_code == SDLPUI_CTRL_LABEL && c->priv);
	lp = c->priv;
	SDL_free(lp->caption);
	lp->caption = caption_copy;
	resize_label(c, d, w, c->rect.w, c->rect.h);
	sdlpui_dialog_mark_for_redraw(d, w);
}


static void render_label(struct sdlpui_control *c, struct sdlpui_dialog *d,
		struct sdlpui_window *w, SDL_Renderer *r)
{
	const SDL_Color *fg = sdlpui_get_color(w, SDLPUI_COLOR_DIALOG_FG);
	TTF_Font *font = sdlpui_get_ttf(w);
	struct sdlpui_label *lp;

	SDL_assert(c->type_code == SDLPUI_CTRL_LABEL && c->priv);
	lp = c->priv;
	SDLPUI_RENDER_TRACER((*c->ftb->get_type_name)(c), c,
		(*c->ftb->get_caption)(c), c->rect, lp->caption_rect,
		d->texture);

	if (lp->caption_rect.w > 0 && lp->caption_rect.h > 0) {
		SDL_Rect dst_r = lp->caption_rect;

		dst_r.x += c->rect.x;
		dst_r.y += c->rect.y;
		if (!d->texture) {
			/*
			 * Rendering directly to the window's buffer, so use
			 * its coordinates.
			 */
			dst_r.x += d->rect.x;
			dst_r.y += d->rect.y;
		}
		sdlpui_render_utf8_line(r, font, fg, &dst_r,
			(*c->ftb->get_caption)(c));
	}
}


static void resize_label(struct sdlpui_control *c, struct sdlpui_dialog *d,
		struct sdlpui_window *w, int width, int height)
{
	TTF_Font *font = sdlpui_get_ttf(w);
	struct sdlpui_label *lp;
	int sw, sh, border, nw, nh;

	SDL_assert(c->type_code == SDLPUI_CTRL_LABEL && c->priv);
	lp = c->priv;

	sdlpui_get_utf8_metrics(font, (*c->ftb->get_caption)(c), &sw, &sh);
	border = 2 * SDLPUI_DEFAULT_CTRL_BORDER;
	nw = sw + border;
	nh = sh + border;

	if (width <= border || height <= border) {
		/* No room to display anything at all. */
		lp->caption_rect.x = 0;
		lp->caption_rect.y = 0;
		lp->caption_rect.w = 0;
		lp->caption_rect.h = 0;
		return;
	}

	/* If necessary, truncate what will be displaced to the given size. */
	lp->caption_rect.w = (width >= nw) ? sw : width - border;
	lp->caption_rect.h = (height >= nh) ? sh : height - border;

	/*
	 * In x, honor the alignment specified when created.  In y, center if
	 * the full size of the control exceeds the inner rectangle's height
	 * plus the vertical borders.
	 */
	SDL_assert(width >= lp->caption_rect.w + border);
	switch (lp->halign) {
	case SDLPUI_HOR_LEFT:
		lp->caption_rect.x = SDLPUI_DEFAULT_CTRL_BORDER;
		break;

	case SDLPUI_HOR_RIGHT:
		lp->caption_rect.x = width - lp->caption_rect.w
			- SDLPUI_DEFAULT_CTRL_BORDER;
		break;

	default:
		lp->caption_rect.x = (width - lp->caption_rect.w - border) / 2
			+ SDLPUI_DEFAULT_CTRL_BORDER;
		break;
	}
	SDL_assert(height >= lp->caption_rect.h + border);
	lp->caption_rect.y = (height - lp->caption_rect.h - border) / 2
			+ SDLPUI_DEFAULT_CTRL_BORDER;
	c->rect.w = width;
	c->rect.h = height;
}


static void query_label_natural_size(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		int *width, int *height)
{
	TTF_Font *font = sdlpui_get_ttf(w);

	sdlpui_get_utf8_metrics(font, (*c->ftb->get_caption)(c), width, height);
	*width += SDLPUI_DEFAULT_CTRL_BORDER * 2;
	*height += SDLPUI_DEFAULT_CTRL_BORDER * 2;
}


static void cleanup_label(struct sdlpui_control *c)
{
	struct sdlpui_label *lp;

	SDL_assert(c->type_code == SDLPUI_CTRL_LABEL && c->priv);
	lp = c->priv;
	c->ftb = NULL;
	c->priv = NULL;
	c->type_code = 0;
	SDL_free(lp->caption);
	SDL_free(lp);
}


static const char *get_pb_type_name(const struct sdlpui_control *c)
{
	return "push button";
}


static const char *get_pb_caption(const struct sdlpui_control *c)
{
	struct sdlpui_label *pbp;

	SDL_assert(c->type_code == SDLPUI_CTRL_PUSH_BUTTON && c->priv);
	pbp = c->priv;
	return pbp->caption;
}


static void change_pb_caption(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		const char *new_caption)
{
	char *caption_copy = SDL_strdup(new_caption);
	struct sdlpui_label *pbp;

	if (!caption_copy) {
		SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
			"could not allocate caption in change_pb_caption()");
		sdlpui_force_quit();
	}
	SDL_assert(c->type_code == SDLPUI_CTRL_PUSH_BUTTON && c->priv);
	pbp = c->priv;
	SDL_free(pbp->caption);
	pbp->caption = caption_copy;
	resize_pb(c, d, w, c->rect.w, c->rect.h);
	sdlpui_dialog_mark_for_redraw(d, w);
}


static void render_pb(struct sdlpui_control *c, struct sdlpui_dialog *d,
		struct sdlpui_window *w, SDL_Renderer *r)
{
	const SDL_Color *fg = sdlpui_get_color(w, SDLPUI_COLOR_DIALOG_FG);
	const SDL_Color *countersink_color = sdlpui_get_color(w,
		SDLPUI_COLOR_COUNTERSINK);
	TTF_Font *font = sdlpui_get_ttf(w);
	struct sdlpui_push_button *pbp;
	struct sdlpui_control_feedback cf;
	SDL_Rect dst_r;

	SDL_assert(c->type_code == SDLPUI_CTRL_PUSH_BUTTON && c->priv);
	pbp = c->priv;
	SDLPUI_RENDER_TRACER((*c->ftb->get_type_name)(c), c,
		(*c->ftb->get_caption)(c), c->rect, pbp->caption_rect,
		d->texture);

	/* Always draw a border. */
	SDL_SetRenderDrawColor(r, countersink_color->r, countersink_color->g,
		countersink_color->b, countersink_color->a);
	dst_r = c->rect;
	if (!d->texture) {
		/*
		 * Drawing directly to the window's buffer, use its coordinates.
		 */
		dst_r.x += d->rect.x;
		dst_r.y += d->rect.y;
	}
	SDL_RenderDrawRect(r, &dst_r);
	++dst_r.x;
	++dst_r.y;
	dst_r.w -= 2;
	dst_r.h -= 2;

	sdlpui_begin_focus_transaction();
	if (sdlpui_query_feedback(c, &cf)) {
		/* Strengthen the inner border to signal that it has focus. */
		const SDL_Color *fc;
		SDL_bool is_fg;

		sdlpui_end_focus_transaction();
		if (cf.mf_mouse == SDLPUI_FEEDBACK_UNAVAIL
				|| cf.mf_key == SDLPUI_FEEDBACK_UNAVAIL
				|| (cf.mf_mouse == SDLPUI_FEEDBACK_NONE
				&& cf.cf_mouse == SDLPUI_FEEDBACK_UNAVAIL)
				|| (cf.mf_key == SDLPUI_FEEDBACK_NONE
				&& cf.cf_key == SDLPUI_FEEDBACK_UNAVAIL)) {
			fc = sdlpui_get_color(w, SDLPUI_COLOR_ACTION_UNAVAIL);
			is_fg = SDL_FALSE;
		} else if (cf.mf_mouse == SDLPUI_FEEDBACK_ACTION
				|| cf.mf_key == SDLPUI_FEEDBACK_ACTION
				|| (cf.mf_mouse == SDLPUI_FEEDBACK_NONE
				&& cf.cf_mouse == SDLPUI_FEEDBACK_ACTION)
				|| (cf.mf_key == SDLPUI_FEEDBACK_NONE
				&& cf.cf_key == SDLPUI_FEEDBACK_ACTION)) {
			fc = sdlpui_get_color(w, SDLPUI_COLOR_ACTION_FEEDBACK);
			is_fg = SDL_FALSE;
		} else {
			fc = fg;
			is_fg = SDL_TRUE;
		}

		SDL_SetRenderDrawColor(r, fc->r, fc->g, fc->b, fc->a);
		SDL_RenderDrawRect(r, &dst_r);
		if (!is_fg) {
			SDL_SetRenderDrawColor(r, fg->r, fg->g, fg->b, fg->a);
		}
	} else {
		sdlpui_end_focus_transaction();
		SDL_SetRenderDrawColor(r, fg->r, fg->g, fg->b, fg->a);
	}
	/* Draw the inner border */
	++dst_r.x;
	++dst_r.y;
	dst_r.w -= 2;
	dst_r.h -= 2;
	SDL_RenderDrawRect(r, &dst_r);

	if (pbp->caption_rect.h > 0 && pbp->caption_rect.w > 0) {
		dst_r = pbp->caption_rect;
		dst_r.x += c->rect.x;
		dst_r.y += c->rect.y;
		if (!d->texture) {
			dst_r.x += d->rect.x;
			dst_r.y += d->rect.y;
		}
		sdlpui_render_utf8_line(r, font, fg, &dst_r,
			(*c->ftb->get_caption)(c));
	}

	if (pbp->disabled) {
		struct sdlpui_stipple *stipple = sdlpui_get_stipple(w);

		dst_r = c->rect;
		if (!d->texture) {
			dst_r.x += d->rect.x;
			dst_r.y += d->rect.y;
		}
		++dst_r.x;
		++dst_r.y;
		dst_r.w -= 2;
		dst_r.h -= 2;
		sdlpui_stipple_rect(r, stipple, &dst_r);
	}
}


static void respond_default_pb(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		enum sdlpui_action_hint hint)
{
	struct sdlpui_push_button *pbp;

	SDL_assert(c->type_code == SDLPUI_CTRL_PUSH_BUTTON && c->priv);
	pbp = c->priv;
	if (!pbp->disabled && pbp->callback) {
		SDLPUI_EVENT_TRACER((*c->ftb->get_type_name)(c), c,
			(*c->ftb->get_caption)(c), "default action invoked");
		sdlpui_begin_focus_transaction();
		sdlpui_trigger_momentary_feedback(hint, SDL_TRUE);
		sdlpui_end_focus_transaction();
		sdlpui_dialog_mark_for_redraw(d, w);
		(pbp->callback)(c, d, w, hint);
	} else {
		SDLPUI_EVENT_TRACER((*c->ftb->get_type_name)(c), c,
			(*c->ftb->get_caption)(c),
			(pbp->disabled)
			? ((pbp->callback) ? "default action suppressed; disable yes, callback available" : "default action suppressed; disable yes, callback unavailable")
			: ((pbp->callback) ? "default action suppressed; disable no, callback available" : "default action suppressed; disable no, callback unavailable"));
	}
}


static int get_pb_interactable_component(struct sdlpui_control *c,
		SDL_bool first)
{
	struct sdlpui_push_button *pbp;

	SDL_assert(c->type_code == SDLPUI_CTRL_PUSH_BUTTON && c->priv);
	pbp = c->priv;
	return (pbp->disabled) ? 0 : 1;
}


static void resize_pb(struct sdlpui_control *c, struct sdlpui_dialog *d,
		struct sdlpui_window *w, int width, int height)
{
	TTF_Font *font = sdlpui_get_ttf(w);
	struct sdlpui_push_button *pbp;
	int sw, sh, border, nw, nh;

	SDL_assert(c->type_code == SDLPUI_CTRL_PUSH_BUTTON && c->priv);
	pbp = c->priv;

	sdlpui_get_utf8_metrics(font, (*c->ftb->get_caption)(c), &sw, &sh);
	border = 2 * (SDLPUI_DEFAULT_CTRL_BORDER + 2);
	nw = sw + border;
	nh = sh + border;

	if (width <= border || height <= border) {
		/* No room to display anything at all. */
		pbp->caption_rect.x = 0;
		pbp->caption_rect.y = 0;
		pbp->caption_rect.w = 0;
		pbp->caption_rect.h = 0;
		return;
	}

	/* If necessary, truncate what will be displaced to the given size. */
	pbp->caption_rect.w = (width >= nw) ? sw : width - border;
	pbp->caption_rect.h = (height >= nh) ? sh : height - border;

	/*
	 * In x, honor the alignment specified when created.  In y, center if
	 * the full size of the control exceeds the inner rectangle's height
	 * plus the vertical borders.
	 */
	SDL_assert(width >= pbp->caption_rect.w + border);
	switch (pbp->halign) {
	case SDLPUI_HOR_LEFT:
		pbp->caption_rect.x = SDLPUI_DEFAULT_CTRL_BORDER + 2;
		break;

	case SDLPUI_HOR_RIGHT:
		pbp->caption_rect.x = width - pbp->caption_rect.w
			- SDLPUI_DEFAULT_CTRL_BORDER - 2;
		break;

	default:
		pbp->caption_rect.x = (width - pbp->caption_rect.w - border) / 2
			+ SDLPUI_DEFAULT_CTRL_BORDER + 2;
		break;
	}
	SDL_assert(height >= pbp->caption_rect.h + border);
	pbp->caption_rect.y = (height - pbp->caption_rect.h - border) / 2
		+ SDLPUI_DEFAULT_CTRL_BORDER + 2;
	c->rect.w = width;
	c->rect.h = height;
}


static void query_pb_natural_size(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w, int *width,
		int *height)
{
	TTF_Font *font = sdlpui_get_ttf(w);

	sdlpui_get_utf8_metrics(font, (*c->ftb->get_caption)(c), width, height);
	*width += (SDLPUI_DEFAULT_CTRL_BORDER + 2) * 2;
	*height += (SDLPUI_DEFAULT_CTRL_BORDER + 2) * 2;
}


static SDL_bool is_pb_disabled(const struct sdlpui_control *c)
{
	const struct sdlpui_push_button *pbp;

	SDL_assert(c->type_code == SDLPUI_CTRL_PUSH_BUTTON && c->priv);
	pbp = c->priv;
	return pbp->disabled;
}


static SDL_bool set_pb_disabled(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		SDL_bool disabled)
{
	struct sdlpui_push_button *pbp;
	SDL_bool old_value;

	SDL_assert(c->type_code == SDLPUI_CTRL_PUSH_BUTTON && c->priv);
	pbp = c->priv;
	old_value = pbp->disabled;
	if (!old_value != !disabled) {
		pbp->disabled = (disabled) ? SDL_TRUE : SDL_FALSE;
		sdlpui_dialog_mark_for_redraw(d, w);
	}
	return old_value;
}


static int get_pb_tag(const struct sdlpui_control *c)
{
	const struct sdlpui_push_button *pbp;

	SDL_assert(c->type_code == SDLPUI_CTRL_PUSH_BUTTON && c->priv);
	pbp = c->priv;
	return pbp->tag;
}


static int set_pb_tag(struct sdlpui_control *c, int new_tag)
{
	struct sdlpui_push_button *pbp;
	int old_tag;

	SDL_assert(c->type_code == SDLPUI_CTRL_PUSH_BUTTON && c->priv);
	pbp = c->priv;
	old_tag = pbp->tag;
	pbp->tag = new_tag;
	return old_tag;
}


static void cleanup_pb(struct sdlpui_control *c)
{
	struct sdlpui_push_button *pbp;

	SDL_assert(c->type_code == SDLPUI_CTRL_PUSH_BUTTON && c->priv);
	pbp = c->priv;
	c->ftb = NULL;
	c->priv = NULL;
	c->type_code = 0;
	SDL_free(pbp->caption);
	SDL_free(pbp);
}


static void help_mb_popup_submenu(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w)
{
	struct sdlpui_menu_button *mbp;
	int ul_x_win, ul_y_win;

	SDL_assert(c->type_code == SDLPUI_CTRL_MENU_BUTTON && c->priv);
	mbp = c->priv;
	SDL_assert(mbp->subtype_code == SDLPUI_MB_SUBMENU);

	SDLPUI_EVENT_TRACER((*c->ftb->get_type_name)(c), c,
		(*c->ftb->get_caption)(c), "popping up child menu");

	ul_x_win = d->rect.x + c->rect.x;
	ul_y_win = d->rect.y + c->rect.y;
	switch (mbp->v.submenu.placement) {
	case SDLPUI_CHILD_MENU_ABOVE:
		ul_y_win -= mbp->v.submenu.child->rect.h;
		break;

	case SDLPUI_CHILD_MENU_BELOW:
		ul_y_win += c->rect.h;
		break;

	case SDLPUI_CHILD_MENU_LEFT:
		ul_x_win -= mbp->v.submenu.child->rect.w;
		break;

	case SDLPUI_CHILD_MENU_RIGHT:
		ul_x_win += c->rect.w;
		break;

	default:
		SDL_assert(0);
	}

	mbp->v.submenu.child = (*mbp->v.submenu.creator)(c, d, w, ul_x_win,
		ul_y_win);
	if (sdlpui_add_child_dialog(d, mbp->v.submenu.child) < 0) {
		SDL_assert(0);
	}
	if (mbp->v.submenu.child->pop_callback) {
		(*mbp->v.submenu.child->pop_callback)(mbp->v.submenu.child,
			w, SDL_TRUE);
	}
	sdlpui_dialog_push_to_top(w, mbp->v.submenu.child);
}


static SDL_bool handle_mb_mousemove(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		const struct SDL_MouseMotionEvent *e)
{
	if (sdlpui_is_in_control(c, d, e->x, e->y)) {
		/*
		 * ranged_int buttons care whether the mouse is in the left or
		 * right side of the button.  Otherwise, motion within the
		 * button does not matter.
		 */
		struct sdlpui_menu_button *mbp;

		SDL_assert(c->type_code == SDLPUI_CTRL_MENU_BUTTON && c->priv);
		mbp = c->priv;
		if (mbp->subtype_code == SDLPUI_MB_RANGED_INT) {
			sdlpui_begin_focus_transaction();
			if (!sdlpui_is_focus_locked(
					SDLPUI_ACTION_HINT_KEY_OR_MOUSE)) {
				int new_ci, old_ci = sdlpui_control_has_focus(c,
					SDLPUI_ACTION_HINT_MOUSE);

				if (e->x <= d->rect.x + c->rect.x
						+ c->rect.w / 2) {
					new_ci = (mbp->v.ranged_int.curr
						> mbp->v.ranged_int.min)
						? 1 : 0;
				} else {
					new_ci = (mbp->v.ranged_int.curr
						< mbp->v.ranged_int.max)
						? 2 : 0;
				}
				if (old_ci != new_ci) {
					if (!new_ci) {
						(void)sdlpui_change_focus(NULL,
							0, d, w,
							SDLPUI_ACTION_HINT_MOUSE,
							SDL_FALSE, SDL_TRUE);
					} else {
						(void)sdlpui_change_focus(c,
							new_ci - 1, d, w,
							SDLPUI_ACTION_HINT_MOUSE,
							SDL_FALSE, SDL_TRUE);
					}
				}
			}
			sdlpui_end_focus_transaction();
		}
		return SDL_TRUE;
	}
	/*
	 * Otherwise, let the dialog handle the motion to see if it enters
	 * another control.
	 */
	return SDL_FALSE;
}


static SDL_bool handle_mb_mousewheel(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		const struct SDL_MouseWheelEvent *e)
{
	struct sdlpui_menu_button *mbp;
	Sint32 change, result;
	int comp_ind;

	SDL_assert(c->type_code == SDLPUI_CTRL_MENU_BUTTON && c->priv);
	mbp = c->priv;

	/*
	 * Enabled ranged_int buttons allow vertical mouse wheel changes to
	 * adjust the value.  Everything else swallows the mouse wheel event
	 * without doing anything.
	 */
	if (mbp->disabled || mbp->subtype_code != SDLPUI_MB_RANGED_INT) {
		return SDL_TRUE;
	}

	sdlpui_begin_focus_transaction();
	comp_ind = sdlpui_control_has_focus(c, SDLPUI_ACTION_HINT_MOUSE);
	sdlpui_end_focus_transaction();
	if (comp_ind < 1 || comp_ind > 2) {
		SDL_assert(0);
		return SDL_TRUE;
	}

	change = e->y;
#if SDL_VERSION_ATLEAST(2, 0, 4)
	if (e->direction == SDL_MOUSEWHEEL_FLIPPED) {
		change *= -1;
	}
#endif
	/*
	 * Also flip if the left side of the control has focus (so the default
	 * direction of changes is negative).
	 */
	if (comp_ind == 1) {
		change *= -1;
	}
	result = mbp->v.ranged_int.curr + change;
	if (result < mbp->v.ranged_int.min) {
		result = mbp->v.ranged_int.min;
	} else if (result > mbp->v.ranged_int.max) {
		result = mbp->v.ranged_int.max;
	}
	if (mbp->v.ranged_int.curr != result) {
		if (mbp->v.ranged_int.expanded_caption) {
			SDL_free(mbp->v.ranged_int.expanded_caption);
			mbp->v.ranged_int.expanded_caption = NULL;
		}
		mbp->v.ranged_int.old = mbp->v.ranged_int.curr;
		mbp->v.ranged_int.curr = (int)result;
		SDLPUI_EVENT_TRACER((*c->ftb->get_type_name)(c), c,
			(*c->ftb->get_caption)(c),
			"value changed by mouse wheel");
		sdlpui_dialog_mark_for_redraw(d, w);
		if (mbp->callback) {
			(*mbp->callback)(c, d, w, SDLPUI_ACTION_HINT_MOUSE);
		}
	} else {
		SDLPUI_EVENT_TRACER((*c->ftb->get_type_name)(c), c,
			(*c->ftb->get_caption)(c),
			"value left as is by mouse wheel");
		sdlpui_begin_focus_transaction();
		sdlpui_trigger_momentary_feedback(SDLPUI_ACTION_HINT_MOUSE,
			SDL_FALSE);
		sdlpui_end_focus_transaction();
	}
	return SDL_TRUE;
}


static const char *get_mb_type_name(const struct sdlpui_control *c)
{
	struct sdlpui_menu_button *mbp;

	SDL_assert(c->type_code == SDLPUI_CTRL_MENU_BUTTON && c->priv);
	mbp = c->priv;
	switch (mbp->subtype_code) {
	case SDLPUI_MB_INVALID:
		return "menu invalid entry";

	case SDLPUI_MB_NONE:
		return "menu button";

	case SDLPUI_MB_INDICATOR:
		return "menu indicator";

	case SDLPUI_MB_RANGED_INT:
		return "menu ranged int";

	case SDLPUI_MB_SUBMENU:
		return "menu submenu button";

	case SDLPUI_MB_TOGGLE:
		return "menu toggle";

	default:
		return "menu unknown entry";
	}
}


static const char *get_mb_caption(const struct sdlpui_control *c)
{
	struct sdlpui_menu_button *mbp;

	SDL_assert(c->type_code == SDLPUI_CTRL_MENU_BUTTON && c->priv);
	mbp = c->priv;
	if (mbp->subtype_code != SDLPUI_MB_RANGED_INT) {
		return mbp->caption;
	}
	if (!mbp->v.ranged_int.expanded_caption) {
		size_t ecap_sz = SDL_strlen(mbp->caption) + 16;

		mbp->v.ranged_int.expanded_caption = SDL_malloc(ecap_sz);
		if (!mbp->v.ranged_int.expanded_caption) {
			SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
				"could not allocate expanded caption in "
				"get_mb_caption()");
			sdlpui_force_quit();
		}
		(void)SDL_snprintf(mbp->v.ranged_int.expanded_caption,
			ecap_sz, mbp->caption, mbp->v.ranged_int.curr);
	}
	return mbp->v.ranged_int.expanded_caption;
}


static void change_mb_caption(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		const char *new_caption)
{
	char *caption_copy = SDL_strdup(new_caption);
	struct sdlpui_menu_button *mbp;

	if (!caption_copy) {
		SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
			"could not allocate caption in change_mb_caption()");
		sdlpui_force_quit();
	}
	SDL_assert(c->type_code == SDLPUI_CTRL_MENU_BUTTON && c->priv);
	mbp = c->priv;
	SDL_free(mbp->caption);
	mbp->caption = caption_copy;
	if (mbp->subtype_code == SDLPUI_MB_RANGED_INT
			&& mbp->v.ranged_int.expanded_caption) {
		SDL_free(mbp->v.ranged_int.expanded_caption);
		mbp->v.ranged_int.expanded_caption = NULL;
	}
	resize_mb(c, d, w, c->rect.w, c->rect.h);
	sdlpui_dialog_mark_for_redraw(d, w);
}


static int get_mb_values(const struct sdlpui_control *c,
		const struct sdlpui_dialog *d, const struct sdlpui_window *w,
		va_list vp)
{
	const struct sdlpui_menu_button *mbp;
	struct sdlpui_values vals;

	SDL_assert(c->type_code == SDLPUI_CTRL_MENU_BUTTON && c->priv);
	mbp = c->priv;

	SDL_zero(vals);
	if (mbp->subtype_code == SDLPUI_MB_RANGED_INT) {
		vals.maximum.val = mbp->v.ranged_int.max;
		vals.maximum.set = 1;
		vals.minimum.val = mbp->v.ranged_int.min;
		vals.minimum.set = 1;
		vals.value.val = mbp->v.ranged_int.curr;
		vals.value.set = 1;
	} else if (mbp->subtype_code == SDLPUI_MB_TOGGLE
			|| mbp->subtype_code == SDLPUI_MB_INDICATOR) {
		vals.value.val = (mbp->v.toggled) ? 1 : 0;
		vals.value.set = 1;
	}
	return sdlpui_help_get_values(&vals, vp);
}


static SDL_bool set_mb_values(struct sdlpui_control *c, struct sdlpui_dialog *d,
		struct sdlpui_window *w, SDL_bool notify,
		enum sdlpui_action_hint hint, va_list vp)
{
	struct sdlpui_menu_button *mbp;
	struct sdlpui_values vals;
	int limits_changed, value_changed;

	SDL_assert(c->type_code == SDLPUI_CTRL_MENU_BUTTON && c->priv);
	mbp = c->priv;

	SDL_zero(vals);
	if (mbp->subtype_code == SDLPUI_MB_RANGED_INT) {
		vals.maximum.val = mbp->v.ranged_int.max;
		vals.maximum.set = -1;
		vals.minimum.val = mbp->v.ranged_int.min;
		vals.minimum.set = -1;
		vals.value.val = mbp->v.ranged_int.curr;
		vals.value.set = -1;
	} else if (mbp->subtype_code == SDLPUI_MB_TOGGLE
			|| mbp->subtype_code == SDLPUI_MB_INDICATOR) {
		vals.value.val = (mbp->v.toggled) ? 1 : 0;
		vals.value.set = -1;
	}
	if (sdlpui_help_set_values(&vals, vp)) {
		return SDL_TRUE;
	}

	/* Check that the modifications are correct. */
	limits_changed = 0;
	value_changed = 0;
	if (mbp->subtype_code == SDLPUI_MB_RANGED_INT) {
		if (vals.maximum.val != mbp->v.ranged_int.max
				|| vals.minimum.val != mbp->v.ranged_int.min) {
			if (vals.minimum.val > vals.maximum.val) {
				return SDL_TRUE;
			}
			if (vals.value.set > 0) {
				if (vals.value.val < vals.minimum.val
						|| vals.value.val
						> vals.maximum.val) {
					return SDL_TRUE;
				}
				value_changed = (vals.value.val
					!= mbp->v.ranged_int.curr);
			} else {
				/* Coerce prior value to new range. */
				if (vals.value.val < vals.minimum.val) {
					vals.value.val = vals.minimum.val;
					value_changed = 1;
				} else if (vals.value.val > vals.maximum.val) {
					vals.value.val = vals.maximum.val;
					value_changed = 1;
				}
			}
			limits_changed = 1;
		} else if (vals.value.val != mbp->v.ranged_int.curr) {
			if (vals.value.val < vals.minimum.val
					|| vals.value.val > vals.maximum.val) {
				return SDL_TRUE;
			}
			value_changed = 1;
		}
	} else if (mbp->subtype_code == SDLPUI_MB_TOGGLE
			|| mbp->subtype_code == SDLPUI_MB_INDICATOR) {
		if (!vals.value.val != !mbp->v.toggled) {
			value_changed = 1;
		}
	}

	/* Apply changes. */
	if (limits_changed) {
		SDL_assert(mbp->subtype_code == SDLPUI_MB_RANGED_INT);
		mbp->v.ranged_int.max = vals.maximum.val;
		mbp->v.ranged_int.min = vals.minimum.val;
		resize_mb(c, d, w, c->rect.w, c->rect.h);
	}
	if (value_changed) {
		if (mbp->subtype_code == SDLPUI_MB_RANGED_INT) {
			mbp->v.ranged_int.old = mbp->v.ranged_int.curr;
			mbp->v.ranged_int.curr = vals.value.val;
		} else if (mbp->subtype_code == SDLPUI_MB_TOGGLE
				|| mbp->subtype_code == SDLPUI_MB_INDICATOR) {
			mbp->v.toggled =
				(vals.value.val) ? SDL_TRUE : SDL_FALSE;
		} else {
			SDL_assert(0);
		}
		if (notify && mbp->callback) {
			(*mbp->callback)(c, d, w, hint);
		}
	}
	if (limits_changed || value_changed) {
		sdlpui_dialog_mark_for_redraw(d, w);
	}

	return SDL_FALSE;
}


static void render_mb(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		SDL_Renderer *r)
{
	const SDL_Color *fg = sdlpui_get_color(w, SDLPUI_COLOR_MENU_FG);
	TTF_Font *font = sdlpui_get_ttf(w);
	struct sdlpui_menu_button *mbp;
	struct sdlpui_control_feedback cf;
	struct SDL_Rect dst_r;

	SDL_assert(c->type_code == SDLPUI_CTRL_MENU_BUTTON && c->priv);
	mbp = c->priv;
	SDLPUI_RENDER_TRACER((*c->ftb->get_type_name)(c), c,
		(*c->ftb->get_caption)(c), c->rect, mbp->caption_rect,
		d->texture);

	sdlpui_begin_focus_transaction();
	if (sdlpui_query_feedback(c, &cf)) {
		/* Put a border on it to signal that it has focus. */
		SDL_bool last_fg;

		sdlpui_end_focus_transaction();
		if (mbp->subtype_code != SDLPUI_MB_RANGED_INT) {
			const SDL_Color *fc;

			if (cf.mf_mouse == SDLPUI_FEEDBACK_UNAVAIL
					|| cf.mf_key == SDLPUI_FEEDBACK_UNAVAIL
					|| (cf.mf_mouse == SDLPUI_FEEDBACK_NONE
					&& cf.cf_mouse == SDLPUI_FEEDBACK_UNAVAIL)
					|| (cf.mf_key == SDLPUI_FEEDBACK_NONE
					&& cf.cf_key == SDLPUI_FEEDBACK_UNAVAIL)) {
				fc = sdlpui_get_color(w,
					SDLPUI_COLOR_ACTION_UNAVAIL);
				last_fg = SDL_FALSE;
			} else if (cf.mf_mouse == SDLPUI_FEEDBACK_ACTION
					|| cf.mf_key == SDLPUI_FEEDBACK_ACTION
					|| (cf.mf_mouse == SDLPUI_FEEDBACK_NONE
					&& cf.cf_mouse == SDLPUI_FEEDBACK_ACTION)
					|| (cf.mf_key == SDLPUI_FEEDBACK_NONE
					&& cf.cf_key == SDLPUI_FEEDBACK_ACTION)) {
				fc = sdlpui_get_color(w,
					SDLPUI_COLOR_ACTION_FEEDBACK);
				last_fg = SDL_FALSE;
			} else {
				fc = fg;
				last_fg = SDL_TRUE;
			}
			SDL_SetRenderDrawColor(r, fc->r, fc->g, fc->b, fc->a);

			dst_r = c->rect;
			if (!d->texture) {
				/*
				 * Rendering directly to the window's buffer
				 * so use its coordinates.
				 */
				dst_r.x += d->rect.x;
				dst_r.y += d->rect.y;
			}
			++dst_r.x;
			++dst_r.y;
			dst_r.w -= 2;
			dst_r.h -= 2;
			SDL_RenderDrawRect(r, &dst_r);
		} else if (cf.key_focus && cf.mouse_focus
				&& cf.key_focus != cf.mouse_focus) {
			/*
			 * Both sides have focus.  Take care if the color of
			 * each side's indicator is different.
			 */
			if (cf.mf_mouse == cf.mf_key
					&& (cf.mf_mouse != SDLPUI_FEEDBACK_NONE
					|| cf.cf_mouse == cf.cf_key)) {
				const SDL_Color *fc;

				if (cf.mf_mouse == SDLPUI_FEEDBACK_UNAVAIL
						|| (cf.mf_mouse
						== SDLPUI_FEEDBACK_NONE
						&& cf.cf_mouse
						== SDLPUI_FEEDBACK_UNAVAIL)) {
					fc = sdlpui_get_color(w,
						SDLPUI_COLOR_ACTION_UNAVAIL);
					last_fg = SDL_FALSE;
				} else if (cf.mf_mouse == SDLPUI_FEEDBACK_ACTION
						|| (cf.mf_mouse
						== SDLPUI_FEEDBACK_NONE
						&& cf.cf_mouse
						== SDLPUI_FEEDBACK_ACTION)) {
					fc = sdlpui_get_color(w,
						SDLPUI_COLOR_ACTION_FEEDBACK);
					last_fg = SDL_FALSE;
				} else {
					fc = fg;
					last_fg = SDL_TRUE;
				}
				SDL_SetRenderDrawColor(r, fc->r, fc->g, fc->b,
					fc->a);

				dst_r = c->rect;
				if (!d->texture) {
					/*
					 * Rendering directly to the window's
					 * buffer so use its coordinates.
					 */
					dst_r.x += d->rect.x;
					dst_r.y += d->rect.y;
				}
				++dst_r.x;
				++dst_r.y;
				dst_r.w -= 2;
				dst_r.h -= 2;
				SDL_RenderDrawRect(r, &dst_r);
			} else {
				const SDL_Color *leftc, *rightc;
				SDL_Point points[4];
				SDL_bool left_fg, right_fg;

				/*
				 * For now, assume the left side has mouse
				 * focus and the right side has key focus.
				 * Swap later if necessary.
				 */
				if (cf.mf_mouse == SDLPUI_FEEDBACK_UNAVAIL
						|| (cf.mf_mouse ==
						SDLPUI_FEEDBACK_NONE
						&& cf.cf_mouse ==
						SDLPUI_FEEDBACK_UNAVAIL)) {
					leftc = sdlpui_get_color(w,
						SDLPUI_COLOR_ACTION_UNAVAIL);
					left_fg = SDL_FALSE;
				} else if (cf.mf_mouse == SDLPUI_FEEDBACK_ACTION
						|| (cf.mf_mouse ==
						SDLPUI_FEEDBACK_NONE
						&& cf.cf_mouse ==
						SDLPUI_FEEDBACK_ACTION)) {
					leftc = sdlpui_get_color(w,
						SDLPUI_COLOR_ACTION_FEEDBACK);
					left_fg = SDL_FALSE;
				} else {
					leftc = fg;
					left_fg = SDL_TRUE;
				}
				if (cf.mf_key == SDLPUI_FEEDBACK_UNAVAIL
						|| (cf.mf_key ==
						SDLPUI_FEEDBACK_NONE
						&& cf.cf_key ==
						SDLPUI_FEEDBACK_UNAVAIL)) {
					rightc = sdlpui_get_color(w,
						SDLPUI_COLOR_ACTION_UNAVAIL);
					right_fg = SDL_FALSE;
				} else if (cf.mf_key == SDLPUI_FEEDBACK_ACTION
						|| (cf.mf_key ==
						SDLPUI_FEEDBACK_NONE
						&& cf.cf_key ==
						SDLPUI_FEEDBACK_ACTION)) {
					rightc = sdlpui_get_color(w,
						SDLPUI_COLOR_ACTION_FEEDBACK);
					right_fg = SDL_FALSE;
				} else {
					rightc = fg;
					right_fg = SDL_TRUE;
				}
				if (cf.key_focus == 1) {
					const SDL_Color *tmp = leftc;

					leftc = rightc;
					rightc = tmp;
					last_fg = left_fg;
				} else {
					last_fg = right_fg;
				}

				points[0].x = c->rect.x + c->rect.w / 2;
				points[0].y = c->rect.y + 1;
				if (!d->texture) {
					points[0].x += d->rect.x;
					points[0].y += d->rect.y;
				}
				points[1].x = points[0].x - (c->rect.w - 2) / 2;
				points[1].y = points[0].y;
				points[2].x = points[1].x;
				points[2].y = points[1].y + c->rect.h - 3;
				points[3].x = points[0].x;
				points[3].y = points[2].y;
				SDL_SetRenderDrawColor(r, leftc->r, leftc->g,
					leftc->b, leftc->a);
				SDL_RenderDrawLines(r, points, 4);
				points[0].x = c->rect.x + c->rect.w / 2 + 1;
				points[0].y = c->rect.y + 1;
				if (!d->texture) {
					points[0].x += d->rect.x;
					points[0].y += d->rect.y;
				}
				points[1].x = points[0].x +
					(c->rect.w - 5) / 2;
				points[1].y = points[0].y;
				points[2].x = points[1].x;
				points[2].y = points[1].y + c->rect.h - 3;
				points[3].x = points[0].x;
				points[3].y = points[2].y;
				SDL_SetRenderDrawColor(r, rightc->r, rightc->g,
					rightc->b, rightc->a);
				SDL_RenderDrawLines(r, points, 4);
			}
		} else {
			/*
			 * Only the left or right side has focus.  Do not draw
			 * the line that would split the button in two.
			 */
			const SDL_Color *fc;
			SDL_Point points[4];

			if (cf.mf_mouse == SDLPUI_FEEDBACK_UNAVAIL
					|| cf.mf_key == SDLPUI_FEEDBACK_UNAVAIL
					|| (cf.mf_mouse == SDLPUI_FEEDBACK_NONE
					&& cf.cf_mouse
					== SDLPUI_FEEDBACK_UNAVAIL)
					|| (cf.mf_key == SDLPUI_FEEDBACK_NONE
					&& cf.cf_key
					== SDLPUI_FEEDBACK_UNAVAIL)) {
				fc = sdlpui_get_color(w,
					SDLPUI_COLOR_ACTION_UNAVAIL);
				last_fg = SDL_FALSE;
			} else if (cf.mf_mouse == SDLPUI_FEEDBACK_ACTION
					|| cf.mf_key == SDLPUI_FEEDBACK_ACTION
					|| (cf.mf_mouse == SDLPUI_FEEDBACK_NONE
					&& cf.cf_mouse
					== SDLPUI_FEEDBACK_ACTION)
					|| (cf.mf_key == SDLPUI_FEEDBACK_NONE
					&& cf.cf_key
					== SDLPUI_FEEDBACK_ACTION)) {
				fc = sdlpui_get_color(w,
					SDLPUI_COLOR_ACTION_FEEDBACK);
				last_fg = SDL_FALSE;
			} else {
				fc = fg;
				last_fg = SDL_TRUE;
			}
			SDL_SetRenderDrawColor(r, fc->r, fc->g, fc->b, fc->a);

			if (cf.key_focus == 1 || cf.mouse_focus == 1) {
				points[0].x = c->rect.x + c->rect.w / 2;
				points[0].y = c->rect.y + 1;
				if (!d->texture) {
					points[0].x += d->rect.x;
					points[0].y += d->rect.y;
				}
				points[1].x = points[0].x - c->rect.w / 2 + 1;
				points[1].y = points[0].y;
			} else {
				points[0].x = c->rect.x + c->rect.w / 2 + 1;
				points[0].y = c->rect.y + 1;
				if (!d->texture) {
					points[0].x += d->rect.x;
					points[0].y += d->rect.y;
				}
				points[1].x = points[0].x +
					(c->rect.w - 5) / 2;
				points[1].y = points[0].y;
			}
			points[2].x = points[1].x;
			points[2].y = points[1].y + c->rect.h - 3;
			points[3].x = points[0].x;
			points[3].y = points[2].y;
			SDL_RenderDrawLines(r, points, 4);
		}
		if (!last_fg) {
			SDL_SetRenderDrawColor(r, fg->r, fg->g, fg->b, fg->a);
		}
	} else {
		sdlpui_end_focus_transaction();
		SDL_SetRenderDrawColor(r, fg->r, fg->g, fg->b, fg->a);
	}

	if (mbp->caption_rect.h > 0 && mbp->caption_rect.w > 0) {
		dst_r = mbp->caption_rect;
		dst_r.x += c->rect.x;
		dst_r.y += c->rect.y;
		if (!d->texture) {
			dst_r.x += d->rect.x;
			dst_r.y += d->rect.y;
		}
		sdlpui_render_utf8_line(r, font, fg, &dst_r,
			(*c->ftb->get_caption)(c));

		if ((mbp->subtype_code == SDLPUI_MB_TOGGLE
				|| mbp->subtype_code == SDLPUI_MB_INDICATOR)
				&& mbp->caption_rect.h > 4
				&& c->rect.w > mbp->caption_rect.x
					+ mbp->caption_rect.w
					+ SDLPUI_DEFAULT_CTRL_BORDER
					+ mbp->caption_rect.h) {
			/*
			 * Add an indicator for the toggled state of this
			 * control.  Use a square drawn on the right side of the
			 * control with a side length set by the height of the
			 * caption minus 4.  Fill the square if the toggled
			 * state is on.
			 */
			dst_r.x = c->rect.x + c->rect.w
				- SDLPUI_DEFAULT_CTRL_BORDER
				- (mbp->caption_rect.h - 2);
			dst_r.y = c->rect.y
				+ (c->rect.h - mbp->caption_rect.h + 4) / 2;
			dst_r.w = mbp->caption_rect.h - 4;
			dst_r.h = dst_r.w;

			if (!d->texture) {
				dst_r.x += d->rect.x;
				dst_r.y += d->rect.y;
			}
			if (mbp->v.toggled) {
				SDL_RenderFillRect(r, &dst_r);
			} else {
				SDL_RenderDrawRect(r, &dst_r);
			}
		}
	}

	if (mbp->disabled) {
		struct sdlpui_stipple *stipple = sdlpui_get_stipple(w);

		dst_r = c->rect;
		if (!d->texture) {
			dst_r.x += d->rect.x;
			dst_r.y += d->rect.y;
		}
		sdlpui_stipple_rect(r, stipple, &dst_r);
	}
}


static void respond_default_mb(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		enum sdlpui_action_hint hint)
{
	struct sdlpui_menu_button *mbp;
	int has_key, has_mouse, inci, newi;
	SDL_bool child_already;

	SDL_assert(c->type_code == SDLPUI_CTRL_MENU_BUTTON && c->priv);
	mbp = c->priv;

	if (mbp->disabled) {
		return;
	}

	switch (mbp->subtype_code) {
	case SDLPUI_MB_NONE:
		sdlpui_begin_focus_transaction();
		sdlpui_trigger_momentary_feedback(hint,
			(mbp->callback) ? SDL_TRUE : SDL_FALSE);
		sdlpui_end_focus_transaction();
		sdlpui_dialog_mark_for_redraw(d, w);
		break;

	case SDLPUI_MB_SUBMENU:
		if (mbp->v.submenu.child) {
			SDLPUI_EVENT_TRACER((*c->ftb->get_type_name)(c), c,
				(*c->ftb->get_caption)(c),
				"child menu already displayed");
			child_already = SDL_TRUE;
		} else {
			help_mb_popup_submenu(c, d, w);
			child_already = SDL_FALSE;
		}
		/*
		 * Give the first button in the child menu keyboard focus.  If
		 * the menu was already displayed and key focus does not
		 * change, provide visual feedback.
		 */
		if (child_already) {
			struct sdlpui_control *old_key, *new_key;

			sdlpui_begin_focus_transaction();
			old_key = sdlpui_get_control_with_focus(
				SDLPUI_ACTION_HINT_KEY);
			if (mbp->v.submenu.child->ftb->goto_first_control) {
				new_key = (*mbp->v.submenu.child->ftb->goto_first_control)(mbp->v.submenu.child, w);
			} else {
				new_key = old_key;
			}
			if ((!old_key && !new_key) || (old_key && new_key
					&& old_key->id == new_key->id)) {
				sdlpui_trigger_momentary_feedback(hint,
					SDL_FALSE);
				sdlpui_dialog_mark_for_redraw(d, w);
			}
			sdlpui_end_focus_transaction();
		} else {
			if (mbp->v.submenu.child->ftb->goto_first_control) {
				(void)(*mbp->v.submenu.child->ftb->goto_first_control)(
					mbp->v.submenu.child, w);
			}
		}
		break;

	case SDLPUI_MB_RANGED_INT:
		sdlpui_begin_focus_transaction();
		has_key = sdlpui_control_has_focus(c, SDLPUI_ACTION_HINT_KEY);
		has_mouse = sdlpui_control_has_focus(c,
			SDLPUI_ACTION_HINT_MOUSE);
		if (hint == SDLPUI_ACTION_HINT_KEY || has_key == has_mouse) {
			inci = (has_key == 1) ? -1 : ((has_key == 2) ? 1 : 0);
		} else if (hint == SDLPUI_ACTION_HINT_MOUSE || has_key == 0) {
			inci = (has_mouse == 1)
				? -1 : ((has_mouse == 2) ? 1 : 0);
		} else if (has_mouse == 0) {
			inci = (has_key == 1) ? -1 : 1;
		} else {
			/* It's not clear what should be done, so do nothing. */
			inci = 0;
		}
		if (inci > 0) {
			if (mbp->v.ranged_int.curr > mbp->v.ranged_int.max
					- inci) {
				newi = mbp->v.ranged_int.max;
			} else {
				newi = mbp->v.ranged_int.curr + inci;
			}
		} else if (inci < 0) {
			if (mbp->v.ranged_int.curr < mbp->v.ranged_int.min
					- inci) {
				newi = mbp->v.ranged_int.min;
			} else {
				newi = mbp->v.ranged_int.curr + inci;
			}
		} else {
			newi = mbp->v.ranged_int.curr;
		}
		if (newi == mbp->v.ranged_int.curr) {
			SDLPUI_EVENT_TRACER((*c->ftb->get_type_name)(c), c,
				(*c->ftb->get_caption)(c),
				"left unchanged by default response");
			sdlpui_trigger_momentary_feedback(hint, SDL_FALSE);
			sdlpui_end_focus_transaction();
			sdlpui_dialog_mark_for_redraw(d, w);
			return;
		}
		if (mbp->v.ranged_int.expanded_caption) {
			SDL_free(mbp->v.ranged_int.expanded_caption);
			mbp->v.ranged_int.expanded_caption = NULL;
		}
		mbp->v.ranged_int.old = mbp->v.ranged_int.curr;
		mbp->v.ranged_int.curr = newi;
		SDLPUI_EVENT_TRACER((*c->ftb->get_type_name)(c), c,
			(*c->ftb->get_caption)(c),
			"changed by default response");
		sdlpui_end_focus_transaction();
		sdlpui_dialog_mark_for_redraw(d, w);
		break;

	case SDLPUI_MB_TOGGLE:
		SDLPUI_EVENT_TRACER((*c->ftb->get_type_name)(c), c,
			(*c->ftb->get_caption)(c),
			"changed by default response");
		mbp->v.toggled = !mbp->v.toggled;
		sdlpui_dialog_mark_for_redraw(d, w);
		break;

	default:
		break;
	}

	if (mbp->callback) {
		(*mbp->callback)(c, d, w, hint);
	}
}


static void gain_focus_mb(struct sdlpui_control *c, struct sdlpui_dialog *d,
		struct sdlpui_window *w, enum sdlpui_action_hint ah,
		int comp_ind)
{
	struct sdlpui_menu_button *mbp;

	SDL_assert(c->type_code == SDLPUI_CTRL_MENU_BUTTON && c->priv);
	mbp = c->priv;

	if (mbp->subtype_code == SDLPUI_MB_SUBMENU && !mbp->v.submenu.child) {
		help_mb_popup_submenu(c, d, w);
	}
}


static void lose_focus_mb(struct sdlpui_control *c, struct sdlpui_dialog *d,
		struct sdlpui_window *w, enum sdlpui_action_hint ah,
		struct sdlpui_control *new_c, struct sdlpui_dialog *new_d)
{
	struct sdlpui_menu_button *mbp;

	SDL_assert(c->type_code == SDLPUI_CTRL_MENU_BUTTON && c->priv);
	mbp = c->priv;

	switch (mbp->subtype_code) {
	case SDLPUI_MB_SUBMENU:
		if (mbp->v.submenu.child) {
			/*
			 * Pop down whatever parts of the menu tree with the
			 * the child that no longer have focus.
			 */
			(void)sdlpui_popdown_dialog(mbp->v.submenu.child,
				w, SDL_TRUE, SDL_TRUE, SDL_TRUE);
		}
		break;

	case SDLPUI_MB_NONE:
	case SDLPUI_MB_INDICATOR:
	case SDLPUI_MB_RANGED_INT:
	case SDLPUI_MB_TOGGLE:
		/*
		 * If a new dialog is gaining focus, pop down whatevers parts
		 * of the menu tree including the parent menu for this control
		 * that no longer have focus.
		 */
		if (!new_d || new_d->id != d->id) {
			(void)sdlpui_popdown_dialog(d, w, SDL_TRUE, SDL_TRUE,
				SDL_TRUE);
		}
		break;

	default:
		SDL_assert(0);
		break;
	}
}


static void lose_child_mb(struct sdlpui_control *c, struct sdlpui_dialog *child)
{
	struct sdlpui_menu_button *mbp;

	SDL_assert(c->type_code == SDLPUI_CTRL_MENU_BUTTON && c->priv);
	mbp = c->priv;
	SDL_assert(mbp->subtype_code == SDLPUI_MB_SUBMENU);

	/*
	 * Only forget the child if it is the one going away; this button may
	 * already hold a newer one.
	 */
	if (mbp->v.submenu.child && mbp->v.submenu.child->id == child->id) {
		mbp->v.submenu.child = NULL;
	}
}


static int get_mb_interactable_component(struct sdlpui_control *c,
		SDL_bool first)
{
	struct sdlpui_menu_button *mbp;

	SDL_assert(c->type_code == SDLPUI_CTRL_MENU_BUTTON && c->priv);
	mbp = c->priv;

	if (mbp->disabled || mbp->subtype_code == SDLPUI_MB_INDICATOR) {
		return 0;
	}
	if (mbp->subtype_code != SDLPUI_MB_RANGED_INT) {
		return 1;
	}
	if (first) {
		if (mbp->v.ranged_int.curr > mbp->v.ranged_int.min) {
			return 1;
		} else if (mbp->v.ranged_int.curr < mbp->v.ranged_int.max) {
			return 2;
		}
	} else {
		if (mbp->v.ranged_int.curr < mbp->v.ranged_int.max) {
			return 2;
		} else if (mbp->v.ranged_int.curr > mbp->v.ranged_int.min) {
			return 1;
		}
	}
	return 0;
}


static int step_within_mb(struct sdlpui_control *c, SDL_bool forward)
{
	struct sdlpui_menu_button *mbp;
	int result = 0;

	SDL_assert(c->type_code == SDLPUI_CTRL_MENU_BUTTON && c->priv);
	mbp = c->priv;

	if (mbp->subtype_code == SDLPUI_MB_RANGED_INT) {
		int has_key;

		sdlpui_begin_focus_transaction();

		has_key = sdlpui_control_has_focus(c, SDLPUI_ACTION_HINT_KEY);
		if (forward) {
			if (has_key == 1 && mbp->v.ranged_int.curr
					< mbp->v.ranged_int.max) {
				result = 2;
			}
		} else {
			if (has_key == 2 && mbp->v.ranged_int.curr
					> mbp->v.ranged_int.min) {
				result = 1;
			}
		}

		sdlpui_end_focus_transaction();
	}
	return result;
}


static int get_mb_interactable_component_at(struct sdlpui_control *c, Sint32 x,
		Sint32 y)
{
	struct sdlpui_menu_button *mbp;

	SDL_assert(c->type_code == SDLPUI_CTRL_MENU_BUTTON && c->priv);
	mbp = c->priv;

	if (mbp->disabled || mbp->subtype_code == SDLPUI_MB_INDICATOR
			|| x < c->rect.x || x >= c->rect.x + c->rect.w
			|| y < c->rect.y || y >= c->rect.y + c->rect.h) {
		return 0;
	}
	if (mbp->subtype_code == SDLPUI_MB_RANGED_INT) {
		if (x <= c->rect.x + c->rect.w / 2) {
			return (mbp->v.ranged_int.curr > mbp->v.ranged_int.min) ?
				1 : 0;
		}
		return (mbp->v.ranged_int.curr < mbp->v.ranged_int.max) ? 2 : 0;
	}
	return 1;
}


static void resize_mb(struct sdlpui_control *c, struct sdlpui_dialog *d,
		struct sdlpui_window *w, int width, int height)
{
	TTF_Font *font = sdlpui_get_ttf(w);
	struct sdlpui_menu_button *mbp;
	int sw, sh, tw, border, nw, nh;

	SDL_assert(c->type_code == SDLPUI_CTRL_MENU_BUTTON && c->priv);
	mbp = c->priv;

	if (mbp->subtype_code == SDLPUI_MB_RANGED_INT) {
		size_t ecap_sz = SDL_strlen(mbp->caption) + 16;
		char *ecap = SDL_malloc(ecap_sz);
		int wtmp, htmp;

		if (!ecap) {
			SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
				"could not allocate expanded caption in "
				"resize_mb()");
			sdlpui_force_quit();
		}
		(void)SDL_snprintf(ecap, ecap_sz, mbp->caption,
			mbp->v.ranged_int.min);
		sdlpui_get_utf8_metrics(font, ecap, &sw, &sh);
		(void)SDL_snprintf(ecap, ecap_sz, mbp->caption,
			mbp->v.ranged_int.max);
		sdlpui_get_utf8_metrics(font, ecap, &wtmp, &htmp);
		SDL_free(ecap);
		if (sw < wtmp) {
			sw = wtmp;
		}
		if (sh < htmp) {
			sh = htmp;
		}
	} else {
		sdlpui_get_utf8_metrics(font, (*c->ftb->get_caption)(c),
			&sw, &sh);
	}
	if (mbp->subtype_code == SDLPUI_MB_TOGGLE
			|| mbp->subtype_code == SDLPUI_MB_INDICATOR) {
		tw = sh;
	} else {
		tw = 0;
	}
	border = 2 * SDLPUI_DEFAULT_CTRL_BORDER;
	nw = sw + tw + border;
	nh = sh + border;

	if (width <= tw + border || height <= border) {
		/* No room to display anything at all. */
		mbp->caption_rect.x = 0;
		mbp->caption_rect.y = 0;
		mbp->caption_rect.w = 0;
		mbp->caption_rect.h = 0;
		return;
	}

	/*
	 * If necessary, truncate what will be displaced to the given size.
	 */
	mbp->caption_rect.h = (height >= nh) ? sh : height - border;
	if (width >= nw) {
		mbp->caption_rect.w = sw;
	} else {
		mbp->caption_rect.w = width - border - tw;
	}

	/*
	 * In x, honor the alignment specified when created.  In y, center
	 * if the full size of the control exceeds the inner rectangle's height
	 * plus the vertical borders.
	 */
	SDL_assert(width >= mbp->caption_rect.w + tw + border);
	switch(mbp->halign) {
	case SDLPUI_HOR_LEFT:
		mbp->caption_rect.x = SDLPUI_DEFAULT_CTRL_BORDER;
		break;

	case SDLPUI_HOR_RIGHT:
		mbp->caption_rect.x = width - mbp->caption_rect.w - tw
			- SDLPUI_DEFAULT_CTRL_BORDER;
		break;

	default:
		mbp->caption_rect.x =
			(width - mbp->caption_rect.w - tw - border) / 2
			+ SDLPUI_DEFAULT_CTRL_BORDER;
		break;
	}
	SDL_assert(height >= mbp->caption_rect.h + border);
	mbp->caption_rect.y = (height - mbp->caption_rect.h - border) / 2
		+ SDLPUI_DEFAULT_CTRL_BORDER;
	c->rect.w = width;
	c->rect.h = height;
}


static void query_mb_natural_size(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		int *width, int *height)
{
	TTF_Font *font = sdlpui_get_ttf(w);
	struct sdlpui_menu_button *mbp;

	SDL_assert(c->type_code == SDLPUI_CTRL_MENU_BUTTON && c->priv);
	mbp = c->priv;

	if (mbp->subtype_code == SDLPUI_MB_RANGED_INT) {
		size_t ecap_sz = SDL_strlen(mbp->caption) + 16;
		char *ecap = SDL_malloc(ecap_sz);
		int wtmp, htmp;

		if (!ecap) {
			SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
				"could not allocate expanded caption in "
				"query_mb_natural_size()");
			sdlpui_force_quit();
		}
		(void)SDL_snprintf(ecap, ecap_sz, mbp->caption,
			mbp->v.ranged_int.min);
		sdlpui_get_utf8_metrics(font, ecap, width, height);
		(void)SDL_snprintf(ecap, ecap_sz, mbp->caption,
			mbp->v.ranged_int.max);
		sdlpui_get_utf8_metrics(font, ecap, &wtmp, &htmp);
		SDL_free(ecap);
		if (*width < wtmp) {
			*width = wtmp;
		}
		if (*height < htmp) {
			*height = htmp;
		}
	} else {
		sdlpui_get_utf8_metrics(font, (*c->ftb->get_caption)(c),
			width, height);
	}
	if (mbp->subtype_code == SDLPUI_MB_TOGGLE
			|| mbp->subtype_code == SDLPUI_MB_INDICATOR) {
		*width += (*height) * 3;
	}
	*width += SDLPUI_DEFAULT_CTRL_BORDER * 2;
	*height += SDLPUI_DEFAULT_CTRL_BORDER * 2;
}


static SDL_bool is_mb_disabled(const struct sdlpui_control *c)
{
	const struct sdlpui_menu_button *mbp;

	SDL_assert(c->type_code == SDLPUI_CTRL_MENU_BUTTON && c->priv);
	mbp = c->priv;
	return mbp->disabled;
}


static SDL_bool set_mb_disabled(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		SDL_bool disabled)
{
	struct sdlpui_menu_button *mbp;
	SDL_bool old_value;

	SDL_assert(c->type_code == SDLPUI_CTRL_MENU_BUTTON && c->priv);
	mbp = c->priv;
	old_value = mbp->disabled;
	if (!old_value != !disabled) {
		mbp->disabled = (disabled) ? SDL_TRUE : SDL_FALSE;
		sdlpui_dialog_mark_for_redraw(d, w);
	}
	return old_value;
}


static int get_mb_tag(const struct sdlpui_control *c)
{
	const struct sdlpui_menu_button *mbp;

	SDL_assert(c->type_code == SDLPUI_CTRL_MENU_BUTTON && c->priv);
	mbp = c->priv;
	return mbp->tag;
}


static int set_mb_tag(struct sdlpui_control *c, int new_tag)
{
	struct sdlpui_menu_button *mbp;
	int old_tag;

	SDL_assert(c->type_code == SDLPUI_CTRL_MENU_BUTTON && c->priv);
	mbp = c->priv;
	old_tag = mbp->tag;
	mbp->tag = new_tag;
	return old_tag;
}


static void cleanup_mb(struct sdlpui_control *c)
{
	struct sdlpui_menu_button *mbp;

	SDL_assert(c->type_code == SDLPUI_CTRL_MENU_BUTTON && c->priv);
	mbp = c->priv;
	c->ftb = NULL;
	c->priv = NULL;
	c->type_code = 0;
	SDL_free(mbp->caption);
	if (mbp->subtype_code == SDLPUI_MB_RANGED_INT
			&& mbp->v.ranged_int.expanded_caption) {
		SDL_free(mbp->v.ranged_int.expanded_caption);
	}
	SDL_free(mbp);
}


/**
 * Helper for scroll bars:  convert between coordinate systems
 * \param inc is the input coordinate and must be less than equal to inr
 * \param inr is the allowed range for the input coordinate
 * \param outr is the allowed range for the output coordinate
 * \param reversed will, if not zero, causes the minimum of the input range
 * to be mapped to the maximum of the output range and the maximum of the
 * input range to be mapped to the minimum of the output range.
 * \return the output coordinate.  It will be in [0, outr].
 */
static unsigned int sb_convert_coordinate(unsigned int inc,
		unsigned int inr, unsigned int outr, int reversed)
{
	unsigned int result;

	if (!inr || !outr) {
		result = 0;
	} else if (inc <= UINT_MAX / outr) {
		unsigned int p = inc * outr;

		result = p / inr;
		if (p % inr >= (inr + 1) / 2) {
			SDL_assert(result < outr);
			++result;
		}
	} else {
		double d_result = (inc * (double)outr) / inr;
		double d_floor = SDL_floor(d_result);

		SDL_assert(d_floor <= (double)outr);
		result = (unsigned int)d_floor;
		if (d_result - d_floor >= 0.5) {
			SDL_assert(result < outr);
			++result;
		}
	}
	return (reversed) ? outr - result : result;
}


/**
 * Helper for scroll bars:  compute layout and, optionally, convert screen
 * coordinate to coordinate within the bar.
 */
static void sb_compute_layout(int *button_size, int *between_button_size,
		Sint32 *coord, const struct sdlpui_control *c,
		Sint32 x, Sint32 y)
{
	struct sdlpui_scroll_bar *sbp;

	SDL_assert(c->type_code == SDLPUI_CTRL_SCROLL_BAR && c->priv);
	sbp = c->priv;

	if (sbp->hor) {
		if (coord) {
			if (x < c->rect.x) {
				*coord = -1;
			} else if (x < c->rect.x + c->rect.w) {
				*coord = x - c->rect.x;
			} else {
				*coord = c->rect.w;
			}
		}
		if (c->rect.h <= SDLPUI_DEFAULT_CTRL_BORDER * 2) {
			*button_size = 1;
		} else {
			*button_size = c->rect.h;
		}
		if (c->rect.w <= *button_size * 2) {
			*between_button_size = 0;
		} else {
			*between_button_size = c->rect.w - (*button_size * 2);
		}
	} else {
		if (coord) {
			if (y < c->rect.y) {
				*coord = -1;
			} else if (y < c->rect.y + c->rect.h) {
				*coord = y - c->rect.y;
			} else {
				*coord = c->rect.h;
			}
		}
		if (c->rect.w <= SDLPUI_DEFAULT_CTRL_BORDER * 2) {
			*button_size = 1;
		} else {
			*button_size = c->rect.w;
		}
		if (c->rect.h <= *button_size * 2) {
			*between_button_size = 0;
		} else {
			*between_button_size = c->rect.h - (*button_size * 2);
		}
	}
}


/**
 * Helper for scroll bars:  report the given value to the application
 */
static void sb_report_value(struct sdlpui_control *c, struct sdlpui_dialog *d,
		struct sdlpui_window *w, enum sdlpui_action_hint hint,
		unsigned int v)
{
	struct sdlpui_scroll_bar *sbp;

	SDL_assert(c->type_code == SDLPUI_CTRL_SCROLL_BAR && c->priv);
	sbp = c->priv;

	SDL_assert(v <= sbp->range);
	sbp->curr = v;
	sbp->old = v;
	if (sbp->callback) {
		int vi = (v > sbp->range / 2) ?
			sbp->max - (int)(sbp->range - v) : sbp->min + (int)v;

		(*sbp->callback)(c, d, w, hint, vi);
	}
}


/**
 * Determine which component of the scroll bar contains the given point.
 *
 * \param c points to the scroll bar control.
 * \param curr is the current value of the scroll bar.
 * \param x is the x coordinate, relative to the dialog containing the scroll
 * bar, of the point.
 * \param y is the y coordinate, relative to the dialog containing the scroll
 * bar, of the point.
 * \return 0 if the point is not in a usable part of the scroll bar.  Return 1
 * if the point is in the button on the left/top of the scroll bar.  Return 2
 * if the point is between the button on the left/top and the slider.
 * Return 3 if the point is in the slider.  Return 4 if the point is between
 * the slider and the button on the right/bottom.  Return 5 if the point is
 * in the button on the right/bottom.
 */
static int get_sb_component_from_position(const struct sdlpui_control *c,
		unsigned int curr, Sint32 x, Sint32 y)
{
	struct sdlpui_scroll_bar *sbp;
	Sint32 testc;
	int button_size, between_button_size, comp_ind;

	SDL_assert(c->type_code == SDLPUI_CTRL_SCROLL_BAR && c->priv);
	sbp = c->priv;
	SDL_assert(sbp->slsz <= sbp->range && curr <= sbp->range - sbp->slsz);

	sb_compute_layout(&button_size, &between_button_size, &testc, c, x, y);

	if (testc < 0) {
		comp_ind = 0;
	} else if (testc < button_size) {
		if (sbp->reversed) {
			comp_ind = (curr < sbp->range - sbp->slsz) ? 1 : 0;
		} else {
			comp_ind = (curr) ? 1 : 0;
		}
	} else if (testc < button_size + between_button_size) {
		unsigned int rc = sb_convert_coordinate(
			(unsigned int)(testc - button_size),
			(unsigned int)(between_button_size - 1),
			sbp->range, sbp->reversed);

		if (rc < curr) {
			comp_ind = (sbp->reversed) ? 4 : 2;
		} else if (rc <= curr + sbp->slsz) {
			comp_ind = (curr || curr + sbp->slsz < sbp->range)
				? 3 : 0;
		} else {
			comp_ind = (curr + sbp->slsz < sbp->range)
				? ((sbp->reversed) ? 2 : 4) : 0;
		}
	} else if (testc < button_size * 2 + between_button_size) {
		if (sbp->reversed) {
			comp_ind = (curr) ? 5 : 0;
		} else {
			comp_ind = (curr < sbp->range - sbp->slsz) ? 5 : 0;
		}
	} else {
		comp_ind = 0;
	}
	return comp_ind;
}

/**
 * Symbolic constants for the types of actions an event can trigger on a
 * scroll bar
 */
enum sb_action {
	SB_ACTION_NONE,
	SB_ACTION_DEC,
	SB_ACTION_INC,
	SB_ACTION_DEC_PAGE,
	SB_ACTION_INC_PAGE,
	SB_ACTION_TO_END,
	SB_ACTION_TO_START,
};


static SDL_bool handle_sb_key(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		const struct SDL_KeyboardEvent *e)
{
	struct sdlpui_scroll_bar *sbp;
	enum sb_action action = SB_ACTION_NONE;
	SDL_Keymod mods;
	unsigned int result;

	/*
	 * If the event is a key release or the control is disabled, let the
	 * containing dialog handle it.
	 */
	if (e->state != SDL_PRESSED || sdlpui_is_disabled(c)) {
		return SDL_FALSE;
	}

	SDL_assert(c->type_code == SDLPUI_CTRL_SCROLL_BAR && c->priv);
	sbp = c->priv;

	SDL_assert(sbp->slsz <= sbp->range
		&& sbp->curr <= sbp->range - sbp->slsz);

	sdlpui_begin_focus_transaction();

	switch (e->keysym.sym) {
	case SDLK_END:
		action = SB_ACTION_TO_END;
		break;

	case SDLK_HOME:
		action = SB_ACTION_TO_START;
		break;

	case SDLK_PAGEDOWN:
		action = (sbp->reversed)
			? SB_ACTION_DEC_PAGE : SB_ACTION_INC_PAGE;
		break;

	case SDLK_PAGEUP:
		action = (sbp->reversed)
			? SB_ACTION_INC_PAGE : SB_ACTION_DEC_PAGE;
		break;

	case SDLK_RETURN:
		/* Only increments or decrements if not in the slider. */
		{
			int has_key = sdlpui_control_has_focus(c,
				SDLPUI_ACTION_HINT_KEY);

			if (has_key > 3) {
				action = (sbp->reversed) ?
					SB_ACTION_DEC : SB_ACTION_INC;
			} else if (has_key == 1 || has_key == 2) {
				action = (sbp->reversed) ?
					SB_ACTION_INC : SB_ACTION_DEC;
			}
		}
		break;

	/*
	 * Interpretation of these depends on the orientation of the scroll
	 * bar.  Also allow the in-game motion commands from either keyset.
	 */
	case SDLK_DOWN:
	case SDLK_2:
	case SDLK_KP_2:
	case SDLK_j:
		if (!sbp->hor) {
			action = (sbp->reversed) ?
				SB_ACTION_DEC : SB_ACTION_INC;
		}
		break;

	case SDLK_LEFT:
	case SDLK_4:
	case SDLK_KP_4:
	case SDLK_h:
		if (sbp->hor) {
			action = (sbp->reversed) ?
				SB_ACTION_INC : SB_ACTION_DEC;
		}
		break;

	case SDLK_RIGHT:
	case SDLK_6:
	case SDLK_KP_6:
	case SDLK_l:
		if (sbp->hor) {
			action = (sbp->reversed) ?
				SB_ACTION_DEC : SB_ACTION_INC;
		}
		break;

	case SDLK_UP:
	case SDLK_8:
	case SDLK_KP_8:
	case SDLK_k:
		if (!sbp->hor) {
			action = (sbp->reversed) ?
				SB_ACTION_INC : SB_ACTION_DEC;
		}
		break;

	default:
		/* All others will be handled by the containing dialog. */
		sdlpui_end_focus_transaction();
		return SDL_FALSE;
	}

	/*
	 * All of the responses can change the scroll bar's value.  That can
	 * change which component has mouse focus.  If mouse focus is fixed,
	 * ignore the event.
	 */
	if (sdlpui_is_focus_locked(SDLPUI_ACTION_HINT_MOUSE)) {
		sdlpui_end_focus_transaction();
		return SDL_TRUE;
	}

	mods = sdlpui_get_interesting_keymods();
	result = sbp->old;
	switch (action) {
	case SB_ACTION_DEC:
	case SB_ACTION_INC:
	case SB_ACTION_DEC_PAGE:
	case SB_ACTION_INC_PAGE:
		{
			unsigned int change = (action == SB_ACTION_DEC
				|| action == SB_ACTION_INC)
				? 1 : ((sbp->slsz > 0) ? sbp->slsz : 1);
			int negate = (action == SB_ACTION_DEC
				|| action == SB_ACTION_DEC_PAGE);

			/*
			 * Increase the amount of change if Shift or Control
			 * are pressed.
			 */
			if (mods & KMOD_SHIFT) {
				if (change <= UINT_MAX >> 1) {
					change <<= 1;
				} else {
					change = UINT_MAX;
				}
			}
			if (mods & KMOD_CTRL) {
				if (change <= UINT_MAX >> 2) {
					change <<= 2;
				} else {
					change = UINT_MAX;
				}
			}

			if (negate) {
				if (sbp->curr < change) {
					result = 0;
				} else {
					result = sbp->curr - change;
				}
			} else {
				if (change > (sbp->range - sbp->slsz)
						- sbp->curr) {
					result = sbp->range - sbp->slsz;
				} else {
					result = sbp->curr + change;
				}
			}
		}
		break;

	case SB_ACTION_TO_START:
		if (mods == KMOD_NONE) {
			result = 0;
		}
		break;

	case SB_ACTION_TO_END:
		if (mods == KMOD_NONE) {
			result = sbp->range - sbp->slsz;
		}
		break;

	default:
		/* There is nothing to do. */
		SDL_assert(action == SB_ACTION_NONE);
		break;
	}

	if (sbp->old != result) {
		sdlpui_end_focus_transaction();
		sdlpui_dialog_mark_for_redraw(d, w);
		SDLPUI_EVENT_TRACER((*c->ftb->get_type_name)(c), c,
			(c->ftb->get_caption) ? (*c->ftb->get_caption)(c)
			: "(none)", "position changed by keyboard event");
		sb_report_value(c, d, w, SDLPUI_ACTION_HINT_KEY, result);
	} else {
		sdlpui_trigger_momentary_feedback(SDLPUI_ACTION_HINT_KEY,
			SDL_FALSE);
		sdlpui_end_focus_transaction();
		sdlpui_dialog_mark_for_redraw(d, w);
	}

	return SDL_TRUE;
}


static Uint32 handle_sb_drag_timeout(Uint32 interval, void *param)
{
	struct sdlpui_control *c = param;
	struct sdlpui_scroll_bar *sbp;

	SDL_assert(c->type_code == SDLPUI_CTRL_SCROLL_BAR && c->priv);
	sbp = c->priv;

	SDL_assert(sbp->slsz <= sbp->range
		&& sbp->curr <= sbp->range - sbp->slsz);

	if (sbp->disabled) {
		/*
		 * The scroll bar has been disabled;  report the current
		 * position if it is different than the last reported position.
		 * Cancel the timer and locking of mouse focus.
		 */
		sdlpui_begin_focus_transaction();
		sdlpui_unlock_focus(SDLPUI_ACTION_HINT_MOUSE);
		sdlpui_end_focus_transaction();
		sbp->drag_timer = 0;
		if (sbp->old != sbp->curr) {
			sb_report_value(c, sbp->parentd, sbp->parentw,
				SDLPUI_ACTION_HINT_MOUSE, sbp->curr);
		}
		sdlpui_dialog_mark_for_redraw(sbp->parentd, sbp->parentw);
		SDLPUI_EVENT_TRACER((*c->ftb->get_type_name)(c), c,
			(c->ftb->get_caption) ? (*c->ftb->get_caption)(c)
			: "(none)", "drag ended because control is disabled");
		return 0;
	}

	/*
	 * If the current position is different than the last reported position
	 * and there has been a sufficiently long pause while dragging, report
	 * the current position.
	 */
	if (sbp->old != sbp->curr) {
		Uint32 stamp_curr = SDL_GetTicks();

		if (SDL_TICKS_PASSED(stamp_curr, sbp->stamp_motion + 300)) {
			sb_report_value(c, sbp->parentd, sbp->parentw,
				SDLPUI_ACTION_HINT_MOUSE, sbp->curr);
		}
	}

	return interval;
}

static SDL_bool handle_sb_mouseclick(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		const struct SDL_MouseButtonEvent *e)
{
	struct sdlpui_scroll_bar *sbp;

	if (sdlpui_is_disabled(c)) {
		return SDL_FALSE;
	}

	SDL_assert(c->type_code == SDLPUI_CTRL_SCROLL_BAR && c->priv);
	sbp = c->priv;

	SDL_assert(sbp->slsz <= sbp->range
		&& sbp->curr <= sbp->range - sbp->slsz);

	if (e->button == SDL_BUTTON_LEFT) {
		unsigned int result = sbp->old;
		int redraw = 0, has_mouse;

		sdlpui_begin_focus_transaction();
		has_mouse = sdlpui_control_has_focus(c,
			SDLPUI_ACTION_HINT_MOUSE);
		if (has_mouse == 3) {
			if (e->state == SDL_PRESSED) {
				if (!sbp->drag_timer) {
					/* Start dragging the slider. */
					sbp->parentd = d;
					sbp->parentw = w;
					sbp->stamp_motion = SDL_GetTicks();
					sbp->drag_timer = SDL_AddTimer(200,
						handle_sb_drag_timeout, c);
					if (sbp->drag_timer) {
						sdlpui_lock_focus(SDLPUI_ACTION_HINT_MOUSE);
						redraw = 1;
					} else {
						SDL_LogError(
							SDL_LOG_CATEGORY_APPLICATION,
							"scroll bar timer "
							"initialization "
							"failed: %s",
							SDL_GetError());
					}
				}
			} else {
				/* Stop dragging the slider. */
				if (sbp->drag_timer) {
					sdlpui_unlock_focus(SDLPUI_ACTION_HINT_MOUSE);
					if (!SDL_RemoveTimer(sbp->drag_timer)) {
						SDL_assert(0);
					}
					sbp->drag_timer = 0;
					redraw = 1;
					SDLPUI_EVENT_TRACER(
						(*c->ftb->get_type_name)(c), c,
						(c->ftb->get_caption)
						? (*c->ftb->get_caption)(c)
						: "(none)",
						"drag ended with mouse release");
				}
				result = sbp->curr;
			}
		} else {
			unsigned int change = 0;
			int negate = 0;

			if (e->state == SDL_PRESSED) {
				const Uint8 *keys;
				int nk;

				/*
				 * Clicking on the button at either end moves
				 * by one.  Clicking between the slider and
				 * the button moves by a page.
				 */
				if (has_mouse == 1 || has_mouse == 5) {
					change = 1;
				} else {
					change = (sbp->slsz) ? sbp->slsz : 1;
				}
				negate = (has_mouse == 1 || has_mouse == 2) ?
					!sbp->reversed : sbp->reversed;
				keys = SDL_GetKeyboardState(&nk);
				if ((SDL_SCANCODE_LSHIFT >= 0
						&& SDL_SCANCODE_LSHIFT < nk
						&& keys[SDL_SCANCODE_LSHIFT])
						|| (SDL_SCANCODE_RSHIFT >= 0
						&& SDL_SCANCODE_RSHIFT < nk
						&& keys[SDL_SCANCODE_RSHIFT])) {
					if (change <= UINT_MAX >> 1) {
						change <<= 1;
					} else {
						change = UINT_MAX;
					}
				}
				if ((SDL_SCANCODE_LCTRL >= 0
						&& SDL_SCANCODE_LCTRL < nk
						&& keys[SDL_SCANCODE_LCTRL])
						|| (SDL_SCANCODE_RCTRL >= 0
						&& SDL_SCANCODE_RCTRL < nk
						&& keys[SDL_SCANCODE_RCTRL])) {
					if (change <= UINT_MAX >> 2) {
						change <<= 2;
					} else {
						change = UINT_MAX;
					}
				}
			}

			if (change) {
				if (negate) {
					if (sbp->curr < change) {
						result = 0;
					} else {
						result = sbp->curr - change;
					}
				} else {
					if (change > (sbp->range - sbp->slsz)
							- sbp->curr) {
						result = sbp->range - sbp->slsz;
					} else {
						result = sbp->curr + change;
					}
				}
			}
		}

		if (sbp->old != result) {
			/*
			 * The value changed.  See if the component with focus
			 * needs to change.
			 */
			int new_mouse = get_sb_component_from_position(c,
				result, e->x - d->rect.x, e->y - d->rect.y);

			if (has_mouse != new_mouse) {
				sdlpui_change_focus((new_mouse) ? c : NULL,
					new_mouse - 1, d, w,
					SDLPUI_ACTION_HINT_MOUSE, SDL_FALSE,
					SDL_TRUE);
			}
			sdlpui_end_focus_transaction();
			sdlpui_dialog_mark_for_redraw(d, w);
			SDLPUI_EVENT_TRACER(
				(*c->ftb->get_type_name)(c), c,
				(c->ftb->get_caption)
				? (*c->ftb->get_caption)(c) : "(none)",
				(has_mouse == 3)
				? "position changed after drag"
				: "position changed by mouse press");
			sb_report_value(c, d, w, SDLPUI_ACTION_HINT_MOUSE,
				result);
		} else {
			if (has_mouse != 3) {
				sdlpui_trigger_momentary_feedback(
					SDLPUI_ACTION_HINT_MOUSE, SDL_FALSE);
				SDLPUI_EVENT_TRACER(
					(*c->ftb->get_type_name)(c), c,
					(c->ftb->get_caption)
					? (*c->ftb->get_caption)(c) : "(none)",
					"position unchanged by mouse press");
			}
			sdlpui_end_focus_transaction();
			if (redraw) {
				sdlpui_dialog_mark_for_redraw(d, w);
			}
		}
	}

	/* Swallow the event, even if nothing was done. */
	return SDL_TRUE;
}


static SDL_bool handle_sb_mousemove(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		const struct SDL_MouseMotionEvent *e)
{
	struct sdlpui_scroll_bar *sbp;
	int has_mouse;

	if (sdlpui_is_disabled(c)) {
		return SDL_FALSE;
	}

	SDL_assert(c->type_code == SDLPUI_CTRL_SCROLL_BAR && c->priv);
	sbp = c->priv;

	sdlpui_begin_focus_transaction();
	has_mouse = sdlpui_control_has_focus(c, SDLPUI_ACTION_HINT_MOUSE);

	/*
	 * Ignore and swallow moution events while mouse focus is locked unless
	 * dragging the scroll bar's slider.
	 */
	if (sdlpui_is_focus_locked(SDLPUI_ACTION_HINT_MOUSE)) {
		if (has_mouse == 3) {
			SDL_assert(sbp->slsz <= sbp->range
				&& sbp->curr <= sbp->range - sbp->slsz);
			Sint32 testc;
			int button_size, between_button_size;
			unsigned int new_curr;

			sb_compute_layout(&button_size, &between_button_size,
				&testc, c, e->x - d->rect.x, e->y - d->rect.y);
			if (testc < button_size) {
				new_curr = (sbp->reversed) ?
					sbp->range - sbp->slsz : 0;
			} else if (testc < button_size + between_button_size) {
				new_curr = sb_convert_coordinate(
					(unsigned int)(testc - button_size),
					(unsigned int)(between_button_size - 1),
					sbp->range, sbp->reversed);
				if (new_curr > sbp->range - sbp->slsz) {
					new_curr = sbp->range - sbp->slsz;
				}
			} else {
				new_curr = (sbp->reversed) ?
					0 : sbp->range - sbp->slsz;
			}
			if (sbp->curr != new_curr) {
				sbp->curr = new_curr;
				sdlpui_dialog_mark_for_redraw(d, w);
			}
		}
		sdlpui_end_focus_transaction();
		return SDL_TRUE;
	}

	if (sdlpui_is_in_control(c, d, e->x, e->y)) {
		int new_mouse = get_sb_component_from_position(c, sbp->curr,
			e->x - d->rect.x, e->y - d->rect.y);

		if (has_mouse != new_mouse) {
			sdlpui_change_focus((new_mouse) ? c : NULL,
				new_mouse - 1, d, w, SDLPUI_ACTION_HINT_MOUSE,
				SDL_FALSE, SDL_TRUE);
			sdlpui_dialog_mark_for_redraw(d, w);
		}
		sdlpui_end_focus_transaction();
		return SDL_TRUE;
	}

	/*
	 * Otherwise, let the dialog handle the motion to see if it enters
	 * another control.
	 */
	sdlpui_end_focus_transaction();
	return SDL_FALSE;
}


static SDL_bool handle_sb_mousewheel(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		const struct SDL_MouseWheelEvent *e)
{
	struct sdlpui_scroll_bar *sbp;
	Sint32 change;
	unsigned int result;

	SDL_assert(c->type_code == SDLPUI_CTRL_SCROLL_BAR && c->priv);
	sbp = c->priv;
	SDL_assert(sbp->slsz <= sbp->range
		&& sbp->curr <= sbp->range - sbp->slsz);
	if (sbp->disabled) {
		return SDL_FALSE;
	}

	/*
	 * Changing the scroll bar's value can change which component has
	 * mouse focus, so swallow the event if mouse focus is locked.
	 */
	sdlpui_begin_focus_transaction();
	if (sdlpui_is_focus_locked(SDLPUI_ACTION_HINT_MOUSE)) {
		sdlpui_end_focus_transaction();
		return SDL_TRUE;
	}

	change = e->y;
#if SDL_VERSION_ATLEAST(2, 0, 4)
	if (e->direction == SDL_MOUSEWHEEL_FLIPPED) {
		change *= -1;
	}
#endif
	/* Also flip if the scroll bar's minimum and maximum are reversed. */
	if (sbp->reversed) {
		change *= -1;
	}

	if (change >= 0) {
		if ((unsigned int)change > (sbp->range - sbp->slsz)
				- sbp->curr) {
			result = sbp->range - sbp->slsz;

		} else {
			result = sbp->curr + change;
		}
	} else {
		Uint32 uchange = (Uint32)(-(change + 1)) + 1;

		if (sbp->curr < uchange) {
			result = 0;
		} else {
			result = sbp->curr - uchange;
		}
	}

	if (sbp->old != result) {
		int x, y, old_comp_ind, new_comp_ind;

		/*
		 * Determine if the change in value affects which component
		 * has focus.
		 */
		(void)SDL_GetMouseState(&x, &y);
		new_comp_ind = get_sb_component_from_position(c, result,
			x - d->rect.x, y - d->rect.y);
		old_comp_ind = sdlpui_control_has_focus(c,
			SDLPUI_ACTION_HINT_MOUSE);
		if (old_comp_ind != new_comp_ind) {
			sdlpui_change_focus((new_comp_ind) ? c : NULL,
				new_comp_ind - 1, d, w,
				SDLPUI_ACTION_HINT_MOUSE, SDL_FALSE, SDL_TRUE);
		}
		sdlpui_end_focus_transaction();

		sdlpui_dialog_mark_for_redraw(d, w);
		SDLPUI_EVENT_TRACER((*c->ftb->get_type_name)(c), c,
			(c->ftb->get_caption)
			? (*c->ftb->get_caption)(c) : "none",
			"position changed by mouse wheel");
		sb_report_value(c, d, w, SDLPUI_ACTION_HINT_MOUSE, result);
	} else {
		sdlpui_end_focus_transaction();
		SDLPUI_EVENT_TRACER((*c->ftb->get_type_name)(c), c,
			(c->ftb->get_caption)
			? (*c->ftb->get_caption)(c) : "none",
			"position left as is by mouse wheel");
	}
	return SDL_TRUE;
}


static const char *get_sb_type_name(const struct sdlpui_control *c)
{
	return "scroll bar";
}


static int get_sb_values(const struct sdlpui_control *c,
		const struct sdlpui_dialog *d, const struct sdlpui_window *w,
		va_list vp)
{
	struct sdlpui_scroll_bar *sbp;
	struct sdlpui_values vals;

	SDL_assert(c->type_code == SDLPUI_CTRL_SCROLL_BAR && c->priv);
	sbp = c->priv;
	SDL_assert(sbp->min <= sbp->max && sbp->curr <= sbp->range);

	SDL_zero(vals);
	vals.maximum.val = sbp->max;
	vals.maximum.set = 1;
	vals.minimum.val = sbp->min;
	vals.minimum.set = 1;
	vals.slider_size.val = sbp->slsz;
	vals.slider_size.set = 1;
	vals.value.val = (sbp->curr > sbp->range / 2) ?
		sbp->max - (int)(sbp->range - sbp->curr)
		: sbp->min + (int)sbp->curr;
	vals.value.set = 1;
	return sdlpui_help_get_values(&vals, vp);
}


static SDL_bool set_sb_values(struct sdlpui_control *c, struct sdlpui_dialog *d,
		struct sdlpui_window *w, SDL_bool notify,
		enum sdlpui_action_hint hint, va_list vp)
{
	struct sdlpui_scroll_bar *sbp;
	struct sdlpui_values vals;
	int old_value;
	unsigned int range, new_uvalue;
	int limits_changed, slider_changed, value_changed;
	int old_comp_ind = 0, new_comp_ind = 0;

	SDL_assert(c->type_code == SDLPUI_CTRL_SCROLL_BAR && c->priv);
	sbp = c->priv;
	SDL_assert(sbp->min <= sbp->max && sbp->curr <= sbp->range);

	SDL_zero(vals);
	vals.maximum.set = -1;
	vals.maximum.val = sbp->max;
	vals.minimum.set = -1;
	vals.minimum.val = sbp->min;
	vals.slider_size.set = -1;
	vals.slider_size.val = sbp->slsz;
	old_value = (sbp->curr > sbp->range / 2)
		? sbp->max - (int)(sbp->range - sbp->curr)
		: sbp->min + (int)sbp->curr;
	vals.value.set = -1;
	vals.value.val = old_value;
	if (sdlpui_help_set_values(&vals, vp)) {
		return SDL_TRUE;
	}

	/* Check that modifications are correct. */
	limits_changed = 0;
	slider_changed = 0;
	value_changed = 0;
	if (vals.minimum.val > vals.maximum.val) {
		return SDL_TRUE;
	}
	if (vals.value.set > 0) {
		if (vals.value.val < vals.minimum.val) {
			return SDL_TRUE;
		}
	} else {
		/* Coerce to minimum. */
		if (vals.value.val < vals.minimum.val) {
			vals.value.val = vals.minimum.val;
			value_changed = 1;
		}
	}
	if (vals.minimum.val >= 0) {
		range = (unsigned int)(vals.maximum.val - vals.minimum.val);
		new_uvalue = (unsigned int)(vals.value.val - vals.minimum.val);
	} else {
		if (vals.maximum.val <= 0) {
			range = 1 + (unsigned int)(vals.maximum.val
				- (vals.minimum.val + 1));
		} else {
			range = 1 + (unsigned int)(-(vals.minimum.val + 1))
				+ (unsigned int)vals.maximum.val;
		}
		if (vals.value.val <= 0) {
			new_uvalue = 1 + (unsigned int)(vals.value.val
				- (vals.minimum.val + 1));
		} else {
			new_uvalue = 1 + (unsigned int)(-(vals.minimum.val + 1))
				+ (unsigned int)vals.value.val;
		}
	}
	if (vals.slider_size.set > 0) {
		if (vals.slider_size.val > range) {
			return 1;
		}
		slider_changed = (vals.slider_size.val != sbp->slsz);
	}
	if (vals.minimum.set > 0 || vals.maximum.set > 0) {
		limits_changed = (vals.maximum.val != sbp->max
			|| vals.minimum.val != sbp->min);
	}
	if (vals.value.set > 0) {
		if (new_uvalue > range - vals.slider_size.val) {
			return 1;
		}
		value_changed = (vals.value.val != old_value);
	} else {
		/* Coerce to maximum. */
		if (new_uvalue > range - vals.slider_size.val) {
			new_uvalue = range - vals.slider_size.val;
			vals.value.val = (new_uvalue > range / 2)
				? vals.maximum.val - (int)(range - new_uvalue)
				: vals.minimum.val + (int)new_uvalue;
			value_changed = (vals.value.val != old_value);
		}
	}

	if (limits_changed || slider_changed || value_changed) {
		/*
		 * Those changes can affect which component has mouse focus.
		 * Reject if mouse focus is locked.
		 */
		sdlpui_begin_focus_transaction();
		old_comp_ind = sdlpui_control_has_focus(c,
			SDLPUI_ACTION_HINT_MOUSE);
		if (sdlpui_dialog_has_focus(d, SDLPUI_ACTION_HINT_MOUSE)) {
			int x, y;

			(void)SDL_GetMouseState(&x, &y);
			if (sdlpui_is_in_control(c, d, x, y)) {
				new_comp_ind = get_sb_component_from_position(c,
					sbp->curr, x - d->rect.x,
					y - d->rect.y);
			}
		}
		if ((old_comp_ind || new_comp_ind) && sdlpui_is_focus_locked(
				SDLPUI_ACTION_HINT_MOUSE)) {
			sdlpui_end_focus_transaction();
			return SDL_TRUE;
		}
	}

	/* Apply changes. */
	if (limits_changed) {
		sbp->min = vals.minimum.val;
		sbp->max = vals.maximum.val;
		sbp->range = range;
	}
	if (slider_changed) {
		sbp->slsz = vals.slider_size.val;
	}
	if (value_changed || limits_changed) {
		if (value_changed && notify) {
			sb_report_value(c, d, w, hint, new_uvalue);
		} else {
			sbp->curr = new_uvalue;
		}
	}
	if (limits_changed || slider_changed || value_changed) {
		/*
		 * Determine if the change in value affects which component
		 * has focus.
		 */
		if (old_comp_ind != new_comp_ind) {
			sdlpui_change_focus((new_comp_ind) ? c : NULL,
				new_comp_ind - 1, d, w,
				SDLPUI_ACTION_HINT_MOUSE, SDL_FALSE, SDL_TRUE);
		}
		sdlpui_end_focus_transaction();

		sdlpui_dialog_mark_for_redraw(d, w);
	}

	return SDL_FALSE;
}


static void render_sb(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		SDL_Renderer *r)
{
	const SDL_Color *fg = sdlpui_get_color(w, SDLPUI_COLOR_DIALOG_FG);
	const SDL_Color *color_1 = fg;
	const SDL_Color *color_2 = fg;
	const SDL_Color *color_3 = fg;
	const SDL_Color *color_4 = fg;
	const SDL_Color *color_5 = fg;
	struct sdlpui_scroll_bar *sbp;
	struct sdlpui_control_feedback cf;
	SDL_Rect dst_r;
	int button_size, between_button_size;
	unsigned int sls, sle;
	SDL_bool color_1_fg = SDL_TRUE, color_2_fg = SDL_TRUE,
		color_3_fg = SDL_TRUE, color_4_fg = SDL_TRUE,
		color_5_fg = SDL_TRUE;

	SDL_assert(c->type_code == SDLPUI_CTRL_SCROLL_BAR && c->priv);
	sbp = c->priv;
	SDLPUI_RENDER_TRACER((*c->ftb->get_type_name)(c), c,
		c->ftb->get_caption ? (*c->ftb->get_caption)(c) : "(none)",
		c->rect, c->rect, d->texture);

	sb_compute_layout(&button_size, &between_button_size, NULL, c, 0, 0);
	SDL_assert(sbp->slsz <= sbp->range
		&& sbp->curr <= sbp->range - sbp->slsz);
	if (between_button_size < 1) {
		sls = 0;
		sle = 0;
	} else {
		sls = sb_convert_coordinate(sbp->curr, sbp->range,
			between_button_size - 1, sbp->reversed);
		sle = sb_convert_coordinate(sbp->curr + sbp->slsz, sbp->range,
			between_button_size - 1, sbp->reversed);
	}

	dst_r = c->rect;
	if (!d->texture) {
		/*
		 * Drawing directly to the window's buffer, use its coordinates.
		 */
		dst_r.x += d->rect.x;
		dst_r.y += d->rect.y;
	}

	sdlpui_begin_focus_transaction();
	if (sdlpui_query_feedback(c, &cf)) {
		if (cf.mouse_focus) {
			const SDL_Color *mouse_color;
			SDL_bool mouse_color_fg;

			if (sbp->drag_timer) {
				mouse_color = sdlpui_get_color(w,
					SDLPUI_COLOR_ACTION_DRAG);
				mouse_color_fg = SDL_FALSE;
			} else if (cf.mf_mouse == SDLPUI_FEEDBACK_UNAVAIL
					|| (cf.mf_mouse == SDLPUI_FEEDBACK_NONE
					&& cf.cf_mouse
					== SDLPUI_FEEDBACK_UNAVAIL)) {
				mouse_color = sdlpui_get_color(w,
					SDLPUI_COLOR_ACTION_UNAVAIL);
				mouse_color_fg = SDL_FALSE;
			} else if (cf.mf_mouse == SDLPUI_FEEDBACK_ACTION
					|| (cf.mf_mouse == SDLPUI_FEEDBACK_NONE
					&& cf.cf_mouse
					== SDLPUI_FEEDBACK_ACTION)) {
				mouse_color = sdlpui_get_color(w,
					SDLPUI_COLOR_ACTION_FEEDBACK);
				mouse_color_fg = SDL_FALSE;
			} else {
				mouse_color = fg;
				mouse_color_fg = SDL_TRUE;
			}
			switch (cf.mouse_focus) {
			case 1:
				color_1 = mouse_color;
				color_1_fg = mouse_color_fg;
				break;
			case 2:
				color_2 = mouse_color;
				color_2_fg = mouse_color_fg;
				break;
			case 3:
				color_3 = mouse_color;
				color_3_fg = mouse_color_fg;
				break;
			case 4:
				color_4 = mouse_color;
				color_4_fg = mouse_color_fg;
				break;
			case 5:
				color_5 = mouse_color;
				color_5_fg = mouse_color_fg;
				break;
			default:
				SDL_assert(0);
				break;
			}
		}
		if (cf.key_focus && cf.key_focus != cf.mouse_focus) {
			const SDL_Color *key_color;
			SDL_bool key_color_fg;

			if (cf.mf_key == SDLPUI_FEEDBACK_UNAVAIL
					|| (cf.mf_key == SDLPUI_FEEDBACK_NONE
					&& cf.cf_key
					== SDLPUI_FEEDBACK_UNAVAIL)) {
				key_color = sdlpui_get_color(w,
					SDLPUI_COLOR_ACTION_UNAVAIL);
			} else if (cf.mf_key == SDLPUI_FEEDBACK_ACTION
					|| (cf.mf_key == SDLPUI_FEEDBACK_NONE
					&& cf.cf_key
					== SDLPUI_FEEDBACK_ACTION)) {
				key_color = sdlpui_get_color(w,
					SDLPUI_COLOR_ACTION_FEEDBACK);
			} else {
				key_color = fg;
				key_color_fg = SDL_TRUE;
			}
			switch (cf.key_focus) {
			case 1:
				color_1 = key_color;
				color_1_fg = key_color_fg;
				break;
			case 2:
				color_2 = key_color;
				color_2_fg = key_color_fg;
				break;
			case 3:
				color_3 = key_color;
				color_3_fg = key_color_fg;
				break;
			case 4:
				color_4 = key_color;
				color_4_fg = key_color_fg;
				break;
			case 5:
				color_5 = key_color;
				color_5_fg = key_color_fg;
				break;
			default:
				SDL_assert(0);
				break;
			}
		}
	}
	sdlpui_end_focus_transaction();

	if (c->rect.h > SDLPUI_DEFAULT_CTRL_BORDER * 2
			&& c->rect.w > SDLPUI_DEFAULT_CTRL_BORDER * 2) {
		const SDL_Color *cs = sdlpui_get_color(w,
			SDLPUI_COLOR_COUNTERSINK);
		SDL_Rect part_r;
		SDL_Point points[3];

		/* Draw border. */
		SDL_SetRenderDrawColor(r, cs->r, cs->g, cs->b, cs->a);
		SDL_RenderDrawRect(r, &dst_r);
		dst_r.x += 1;
		dst_r.y += 1;
		dst_r.w -= 2;
		dst_r.h -= 2;
		SDL_SetRenderDrawColor(r, fg->r, fg->g, fg->b, fg->a);

		/* Draw button at left/top. */
		part_r.x = dst_r.x;
		part_r.y = dst_r.y;
		if (sbp->hor) {
			part_r.w = button_size - 2;
			part_r.h = dst_r.h;
		} else {
			part_r.w = dst_r.w;
			part_r.h = button_size - 2;
		}
		/* Draw focus/feedback indicator. */
		if (cf.mouse_focus == 1 || cf.key_focus == 1) {
			if (!color_1_fg) {
				SDL_SetRenderDrawColor(r, color_1->r,
					color_1->g, color_1->b, color_1->a);
			}
			SDL_RenderDrawRect(r, &part_r);
			if (!color_1_fg) {
				SDL_SetRenderDrawColor(r, fg->r, fg->g, fg->b,
					fg->a);
			}
		}
		++part_r.x;
		++part_r.y;
		part_r.w -= 2;
		part_r.h -= 2;
		/* Draw border. */
		SDL_RenderDrawRect(r, &part_r);
		/* Draw a chevron to indicate direction. */
		if (part_r.w > 5 && part_r.h > 5) {
			if (sbp->hor) {
				points[0].x = part_r.x + part_r.w - 2;
				points[0].y = part_r.y + 1;
				points[1].x = part_r.x + 1;
				points[1].y = part_r.y + part_r.h / 2;
				points[2].x = points[0].x;
				points[2].y = part_r.y + part_r.h - 2;
				SDL_RenderDrawLines(r, points, 3);
				++points[0].y;
				++points[1].x;
				--points[2].y;
				SDL_RenderDrawLines(r, points, 3);
			} else {
				points[0].x = part_r.x + 1;
				points[0].y = part_r.y + part_r.h - 2;
				points[1].x = part_r.x + part_r.w / 2;
				points[1].y = part_r.y + 1;
				points[2].x = part_r.x + part_r.w - 2;
				points[2].y = points[0].y;
				SDL_RenderDrawLines(r, points, 3);
				++points[0].x;
				++points[1].y;
				--points[2].x;
				SDL_RenderDrawLines(r, points, 3);
			}
		}

		/* Draw button at right/bottom. */
		if (sbp->hor) {
			part_r.w = button_size - 2;
			part_r.h = dst_r.h;
			part_r.x = dst_r.x + dst_r.w - part_r.w;
			part_r.y = dst_r.y;
		} else {
			part_r.w = dst_r.w;
			part_r.h = button_size - 2;
			part_r.x = dst_r.x;
			part_r.y = dst_r.y + dst_r.h - part_r.h;
		}
		/* Draw focus/feedback indicator. */
		if (cf.mouse_focus == 5 || cf.key_focus == 5) {
			if (!color_5_fg) {
				SDL_SetRenderDrawColor(r, color_1->r,
					color_1->g, color_1->b, color_1->a);
			}
			SDL_RenderDrawRect(r, &part_r);
			if (!color_5_fg) {
				SDL_SetRenderDrawColor(r, fg->r, fg->g, fg->b,
					fg->a);
			}
		}
		++part_r.x;
		++part_r.y;
		part_r.w -= 2;
		part_r.h -= 2;
		/* Draw border. */
		SDL_RenderDrawRect(r, &part_r);
		/* Draw a chevron to indicate direction. */
		if (part_r.w > 5 && part_r.h > 5) {
			if (sbp->hor) {
				points[0].x = part_r.x + 1;
				points[0].y = part_r.y + 1;
				points[1].x = part_r.x + part_r.w - 2;
				points[1].y = part_r.y + part_r.h / 2;
				points[2].x = points[0].x;
				points[2].y = part_r.y + part_r.h - 2;
				SDL_RenderDrawLines(r, points, 3);
				++points[0].y;
				--points[1].x;
				--points[2].y;
				SDL_RenderDrawLines(r, points, 3);
			} else {
				points[0].x = part_r.x + 1;
				points[0].y = part_r.y + 1;
				points[1].x = part_r.x + part_r.w / 2;
				points[1].y = part_r.y + part_r.h - 2;
				points[2].x = part_r.x + part_r.w - 2;
				points[2].y = points[0].y;
				SDL_RenderDrawLines(r, points, 3);
				++points[0].x;
				--points[1].y;
				--points[2].x;
				SDL_RenderDrawLines(r, points, 3);
			}
		}

		/* Draw trough and slider. */
		if (between_button_size > 0) {
			if (sbp->hor) {
				part_r.x = dst_r.x + button_size;
				part_r.y = dst_r.y;
				part_r.w = between_button_size;
				part_r.h = dst_r.h;
				/* Draw focus/feedback indicator. */
				if (sls > 0 && (cf.mouse_focus == 2
						|| cf.key_focus == 2)) {
					if (!color_2_fg) {
						SDL_SetRenderDrawColor(r,
							color_2->r, color_2->g,
							color_2->b, color_2->a);
					}
					if (sls == 1) {
						SDL_RenderDrawPoint(r,
							part_r.x, part_r.y);
						SDL_RenderDrawPoint(r,
							part_r.x, part_r.y
							+ part_r.h - 1);
					} else {
						SDL_RenderDrawLine(r,
							part_r.x, part_r.y,
							part_r.x + sls - 1,
							part_r.y);
						SDL_RenderDrawLine(r,
							part_r.x,
							part_r.y + part_r.h - 1,
							part_r.x + sls - 1,
							part_r.y
							+ part_r.h - 1);
					}
					if (!color_2_fg) {
						SDL_SetRenderDrawColor(r, fg->r,
							fg->g, fg->b, fg->a);
					}
				}
				if (cf.mouse_focus == 3 || cf.key_focus == 3) {
					if (!color_3_fg) {
						SDL_SetRenderDrawColor(r,
							color_3->r, color_3->g,
							color_3->b, color_3->a);
					}
					if (sls == sle) {
						SDL_RenderDrawPoint(r,
							part_r.x + sls,
							part_r.y);
						SDL_RenderDrawPoint(r,
							part_r.x + sls,
							part_r.y
							+ part_r.h - 1);
					} else {
						SDL_RenderDrawLine(r,
							part_r.x + sls,
							part_r.y,
							part_r.x + sle,
							part_r.y);
						SDL_RenderDrawLine(r,
							part_r.x + sls,
							part_r.y + part_r.h - 1,
							part_r.x + sle,
							part_r.y
							+ part_r.h - 1);
					}
					if (!color_3_fg) {
						SDL_SetRenderDrawColor(r, fg->r,
							fg->g, fg->b, fg->a);
					}
				}
				if (sle < (unsigned int)(part_r.w - 1)
						&& (cf.mouse_focus == 4
						|| cf.key_focus == 4)) {
					if (!color_4_fg) {
						SDL_SetRenderDrawColor(r,
							color_4->r, color_4->g,
							color_4->b, color_4->a);
					}
					if (sle == (unsigned int)(part_r.w
							- 2)) {
						SDL_RenderDrawPoint(r,
							part_r.x + sle + 1,
							part_r.y);
						SDL_RenderDrawPoint(r,
							part_r.x + sle + 1,
							part_r.y
							+ part_r.h - 1);
					} else {
						SDL_RenderDrawLine(r,
							part_r.x + sle + 1,
							part_r.y,
							part_r.x + part_r.w - 1,
							part_r.y);
						SDL_RenderDrawLine(r,
							part_r.x + sle + 1,
							part_r.y + part_r.h - 1,
							part_r.x + part_r.w - 1,
							part_r.y
							+ part_r.h - 1);
					}
					if (!color_4_fg) {
						SDL_SetRenderDrawColor(r, fg->r,
							fg->g, fg->b, fg->a);
					}
				}
				++part_r.y;
				part_r.h -= 2;
				/* Draw edges. */
				SDL_RenderDrawLine(r, part_r.x, part_r.y,
					part_r.x + part_r.w - 1, part_r.y);
				SDL_RenderDrawLine(r,
					part_r.x,
					part_r.y + part_r.h - 1,
					part_r.x + part_r.w - 1,
					part_r.y + part_r.h - 1);
				++part_r.y;
				part_r.h -= 2;
				/* Slider */
				part_r.x += sls;
				part_r.w = sle - sls + 1;
				SDL_RenderFillRect(r, &part_r);
			} else {
				part_r.x = dst_r.x;
				part_r.y = dst_r.y + button_size;
				part_r.w = dst_r.w;
				part_r.h = between_button_size;
				/* Draw focus/feedback indicator. */
				if (sls > 0 && (cf.mouse_focus == 2
						|| cf.key_focus == 2)) {
					if (!color_2_fg) {
						SDL_SetRenderDrawColor(r,
							color_2->r, color_2->g,
							color_2->b, color_2->a);
					}
					if (sls == 1) {
						SDL_RenderDrawPoint(r,
							part_r.x, part_r.y);
						SDL_RenderDrawPoint(r,
							part_r.x + part_r.w - 1,
							part_r.y);
					} else {
						SDL_RenderDrawLine(r,
							part_r.x,
							part_r.y,
							part_r.x,
							part_r.y + sls - 1);
						SDL_RenderDrawLine(r,
							part_r.x + part_r.w - 1,
							part_r.y,
							part_r.x + part_r.w - 1,
							part_r.y + sls - 1);
					}
					if (!color_2_fg) {
						SDL_SetRenderDrawColor(r, fg->r,
							fg->g, fg->b, fg->a);
					}
				}
				if (cf.mouse_focus == 3 || cf.key_focus == 3) {
					if (!color_3_fg) {
						SDL_SetRenderDrawColor(r,
							color_3->r, color_3->g,
							color_3->b, color_3->a);
					}
					if (sls == sle) {
						SDL_RenderDrawPoint(r,
							part_r.x,
							part_r.y + sls);
						SDL_RenderDrawPoint(r,
							part_r.x + part_r.w - 1,
							part_r.y + sls);
					} else {
						SDL_RenderDrawLine(r,
							part_r.x,
							part_r.y + sls,
							part_r.x,
							part_r.y + sle);
						SDL_RenderDrawLine(r,
							part_r.x + part_r.w - 1,
							part_r.y + sls,
							part_r.x + part_r.w - 1,
							part_r.y + sle);
					}
					if (!color_3_fg) {
						SDL_SetRenderDrawColor(r, fg->r,
							fg->g, fg->b, fg->a);
					}
				}
				if (sle < (unsigned int)(part_r.h - 1)
						&& (cf.mouse_focus == 4
						|| cf.key_focus == 4)) {
					if (!color_4_fg) {
						SDL_SetRenderDrawColor(r,
							color_4->r, color_4->g,
							color_4->b, color_4->a);
					}
					if (sle == (unsigned int)(part_r.h
							- 2)) {
						SDL_RenderDrawPoint(r,
							part_r.x,
							part_r.y + sle + 1);
						SDL_RenderDrawPoint(r,
							part_r.x + part_r.w - 1,
							part_r.y + sle + 1);
					} else {
						SDL_RenderDrawLine(r,
							part_r.x,
							part_r.y + sle + 1,
							part_r.x,
							part_r.y
							+ part_r.h - 1);
						SDL_RenderDrawLine(r,
							part_r.x + part_r.w - 1,
							part_r.y + sle + 1,
							part_r.x + part_r.w - 1,
							part_r.y
							+ part_r.h - 1);
					}
					if (!color_4_fg) {
						SDL_SetRenderDrawColor(r, fg->r,
							fg->g, fg->b, fg->a);
					}
				}
				++part_r.x;
				part_r.w -= 2;
				/* Draw edges. */
				SDL_RenderDrawLine(r, part_r.x, part_r.y,
					part_r.x, part_r.y + part_r.h - 1);
				SDL_RenderDrawLine(r, part_r.x + part_r.w - 1,
					part_r.y, part_r.x + part_r.w - 1,
					part_r.y + part_r.h - 1);
				++part_r.x;
				part_r.w -= 2;
				/* Slider */
				part_r.y += sls;
				part_r.h = sle - sls + 1;
				SDL_RenderFillRect(r, &part_r);
			}
		}
	} else {
		SDL_SetRenderDrawColor(r, fg->r, fg->g, fg->b, fg->a);

		if (sbp->hor) {
			dst_r.y += dst_r.h / 2;
			/* Draw buttons at either end. */
			if (!color_1_fg) {
				SDL_SetRenderDrawColor(r, color_1->r,
					color_1->g, color_1->b, color_1->a);
			}
			SDL_RenderDrawPoint(r, dst_r.x, dst_r.y);
			if (!color_1_fg) {
				SDL_SetRenderDrawColor(r, fg->r, fg->g, fg->b,
					fg->a);
			}

			if (!color_5_fg) {
				SDL_SetRenderDrawColor(r, color_5->r,
					color_5->g, color_5->b, color_5->a);
			}
			SDL_RenderDrawPoint(r, dst_r.x + dst_r.w - 1, dst_r.y);
			if (!color_5_fg) {
				SDL_SetRenderDrawColor(r, fg->r, fg->g, fg->b,
					fg->a);
			}

			/* Draw feedback for trough before slider. */
			if (!color_2_fg && sls > 0) {
				SDL_SetRenderDrawColor(r, color_2->r,
					color_2->g, color_2->b, color_2->a);
				if (sls == 1) {
					SDL_RenderDrawPoint(r, dst_r.x + 1,
						dst_r.y);
				} else {
					SDL_RenderDrawLine(r,
						dst_r.x + 1, dst_r.y,
						dst_r.x + sls, dst_r.y);
				}
				SDL_SetRenderDrawColor(r, fg->r, fg->g, fg->b,
					fg->a);
			}

			/* Draw slider. */
			if (!color_3_fg) {
				SDL_SetRenderDrawColor(r, color_3->r,
					color_3->g, color_3->b, color_3->a);
			}
			if (sls == sle) {
				SDL_RenderDrawPoint(r, dst_r.x + 1 + sls,
					dst_r.y);
			} else {
				SDL_RenderDrawLine(r, dst_r.x + 1 + sls,
					dst_r.y, dst_r.x + 1 + sle, dst_r.y);
			}
			if (!color_3_fg) {
				SDL_SetRenderDrawColor(r, fg->r, fg->g, fg->b,
					fg->a);
			}

			/* Draw feedback for trough after slider. */
			if (!color_4_fg && sle < (unsigned int)(dst_r.w - 2)) {
				SDL_SetRenderDrawColor(r, color_4->r,
					color_4->g, color_4->b, color_4->a);
				if (sle == (unsigned int)(dst_r.w - 3)) {
					SDL_RenderDrawPoint(r,
						dst_r.x + 1 + sle, dst_r.y);
				} else {
					SDL_RenderDrawLine(r,
						dst_r.x + 1 + sle, dst_r.y,
						dst_r.x + dst_r.w - 2, dst_r.y);
				}
				SDL_SetRenderDrawColor(r, fg->r, fg->g, fg->b,
					fg->a);
			}
		} else {
			dst_r.x += dst_r.w / 2;
			/* Draw buttons at either end. */
			if (!color_1_fg) {
				SDL_SetRenderDrawColor(r, color_1->r,
					color_1->g, color_1->b, color_1->a);
			}
			SDL_RenderDrawPoint(r, dst_r.x, dst_r.y);
			if (!color_1_fg) {
				SDL_SetRenderDrawColor(r, fg->r, fg->g, fg->b,
					fg->a);
			}

			if (!color_5_fg) {
				SDL_SetRenderDrawColor(r, color_5->r,
					color_5->g, color_5->b, color_5->a);
			}
			SDL_RenderDrawPoint(r, dst_r.x, dst_r.y + dst_r.h - 1);
			if (!color_5_fg) {
				SDL_SetRenderDrawColor(r, fg->r, fg->g, fg->b,
					fg->a);
			}

			/* Draw feedback for trough before slider. */
			if (!color_2_fg && sls > 0) {
				SDL_SetRenderDrawColor(r, color_2->r,
					color_2->g, color_2->b, color_2->a);
				if (sls == 1) {
					SDL_RenderDrawPoint(r, dst_r.x,
						dst_r.y + 1);
				} else {
					SDL_RenderDrawLine(r,
						dst_r.x, dst_r.y + 1,
						dst_r.x, dst_r.y + sls);
				}
				SDL_SetRenderDrawColor(r, fg->r, fg->g, fg->b,
					fg->a);
			}

			/* Draw slider. */
			if (!color_3_fg) {
				SDL_SetRenderDrawColor(r, color_3->r,
					color_3->g, color_3->b, color_3->a);
			}
			if (sls == sle) {
				SDL_RenderDrawPoint(r, dst_r.x,
					dst_r.y + 1 + sls);
			} else {
				SDL_RenderDrawLine(r,
					dst_r.x, dst_r.y + 1 + sls,
					dst_r.x, dst_r.y + 1 + sle);
			}
			if (!color_3_fg) {
				SDL_SetRenderDrawColor(r, fg->r, fg->g, fg->b,
					fg->a);
			}

			/* Draw feedback for trough after slider. */
			if (!color_4_fg && sle < (unsigned int)(dst_r.h - 2)) {
				SDL_SetRenderDrawColor(r, color_4->r,
					color_4->g, color_4->b, color_4->a);
				if (sle == (unsigned int)(dst_r.w - 3)) {
					SDL_RenderDrawPoint(r,
						dst_r.x, dst_r.y + 1 + sle);
				} else {
					SDL_RenderDrawLine(r,
						dst_r.x, dst_r.y + 1 + sle,
						dst_r.x, dst_r.y + dst_r.h - 2);
				}
				SDL_SetRenderDrawColor(r, fg->r, fg->g, fg->b,
					fg->a);
			}
		}
	}

	if (sbp->disabled) {
		struct sdlpui_stipple *stipple = sdlpui_get_stipple(w);

		dst_r = c->rect;
		if (!d->texture) {
			dst_r.x += d->rect.x;
			dst_r.y += d->rect.y;
		}
		if (c->rect.h > SDLPUI_DEFAULT_CTRL_BORDER * 2
				&& c->rect.w > SDLPUI_DEFAULT_CTRL_BORDER * 2) {
			dst_r.x += 2;
			dst_r.y += 2;
			dst_r.w -= 4;
			dst_r.h -= 4;
		}
		sdlpui_stipple_rect(r, stipple, &dst_r);
	}
}


static int get_sb_interactable_component(struct sdlpui_control *c,
		SDL_bool first)
{
	struct sdlpui_scroll_bar *sbp;
	SDL_bool high_avail, low_avail;

	SDL_assert(c->type_code == SDLPUI_CTRL_SCROLL_BAR && c->priv);
	sbp = c->priv;

	SDL_assert(sbp->slsz <= sbp->range
		&& sbp->curr <= sbp->range - sbp->slsz);
	if (sbp->disabled || sbp->slsz == sbp->range) {
		return 0;
	}
	/*
	 * The buttons at either end (1 and 5 one-based component indices)
	 * are the potential interactable parts.  In the non-reversed
	 * configuration, the button at the low end is useful if the slider is
	 * not at the minimum, and the button at the high end is useful if
	 * there is room between the slider and the maximum.
	 */
	low_avail = (sbp->curr != 0);
	high_avail = (sbp->curr < sbp->range - sbp->slsz);
	if (sbp->reversed) {
		SDL_bool tmp_avail;

		tmp_avail = low_avail;
		low_avail = high_avail;
		high_avail = tmp_avail;
	}
	if (first) {
		return (low_avail) ? 1 : ((high_avail) ? 5 : 0);
	}
	return (high_avail) ? 5 : ((low_avail) ? 1 : 0);
}


static int step_within_sb(struct sdlpui_control *c, SDL_bool forward)
{
	/*
	 * As in get_sb_interactable_component(), prefer to interact with
	 * buttons at either end when using the keyboard.  The mouse may
	 * leave focus at something in between so also have to handle those
	 * cases.
	 */
	struct sdlpui_scroll_bar *sbp;
	int has_key, result = 0;

	SDL_assert(c->type_code == SDLPUI_CTRL_SCROLL_BAR && c->priv);
	sbp = c->priv;

	SDL_assert(sbp->slsz <= sbp->range
		&& sbp->curr <= sbp->range - sbp->slsz);

	sdlpui_begin_focus_transaction();
	has_key = sdlpui_control_has_focus(c, SDLPUI_ACTION_HINT_KEY);
	sdlpui_end_focus_transaction();

	if (forward) {
		switch (has_key) {
		case 1:
		case 2:
		case 3:
		case 4:
			if (sbp->reversed) {
				if (sbp->curr) {
					result = 5;
				}
			} else {
				if (sbp->curr < sbp->range - sbp->slsz) {
					result = 5;
				}
			}
			break;

		case 5:
			/* There is no where to go. */
			break;

		default:
			SDL_assert(0);
			break;
		}
	} else {
		switch (has_key) {
		case 1:
			/* There is no where to go. */
			break;

		case 2:
		case 3:
		case 4:
		case 5:
			if (sbp->reversed) {
				if (sbp->curr < sbp->range - sbp->slsz) {
					result = 1;
				}
			} else {
				if (sbp->curr) {
					result = 1;
				}
			}
			break;

		default:
			SDL_assert(0);
			break;
		}
	}

	return result;
}


static int get_sb_interactable_component_at(struct sdlpui_control *c, Sint32 x,
		Sint32 y)
{
	struct sdlpui_scroll_bar *sbp;

	SDL_assert(c->type_code == SDLPUI_CTRL_SCROLL_BAR && c->priv);
	sbp = c->priv;

	SDL_assert(sbp->slsz <= sbp->range
		&& sbp->curr <= sbp->range - sbp->slsz);
	if (sbp->disabled || sbp->slsz == sbp->range) {
		return 0;
	}
	if (sbp->hor) {
		if (y < c->rect.y || y >= c->rect.y + c->rect.h) {
			return 0;
		}
	} else {
		if (x < c->rect.x || x >= c->rect.x + c->rect.w) {
			return 0;
		}
	}
	return get_sb_component_from_position(c, sbp->curr, x, y);
}


static void query_sb_natural_size(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		int *width, int *height)
{
	const int max_range_on_screen = 256;
	const int min_range_on_screen = 30;
	struct sdlpui_scroll_bar *sbp;

	SDL_assert(c->type_code == SDLPUI_CTRL_SCROLL_BAR && c->priv);
	sbp = c->priv;

	/* Make room for the buttons at either end. */
	*width = 10;
	*height = 10;
	/*
	 * Try to represent the range as accurately as possible while not
	 * getting too large.
	 */
	if (sbp->max >= INT_MIN + max_range_on_screen
			&& sbp->min <= sbp->max - max_range_on_screen) {
		*height += max_range_on_screen;
	} else {
		*height += (sbp->max - sbp->min) + 1;
		if (*height < min_range_on_screen) {
			*height *= min_range_on_screen / *height;
		}
	}
	*width += SDLPUI_DEFAULT_CTRL_BORDER * 2;
	*height += SDLPUI_DEFAULT_CTRL_BORDER * 2;
	if (sbp->hor) {
		int tmp = *width;

		*width = *height;
		*height = tmp;
	}
}


static SDL_bool is_sb_disabled(const struct sdlpui_control *c)
{
	const struct sdlpui_scroll_bar *sbp;

	SDL_assert(c->type_code == SDLPUI_CTRL_SCROLL_BAR && c->priv);
	sbp = c->priv;
	return sbp->disabled;
}


static SDL_bool set_sb_disabled(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		SDL_bool disabled)
{
	struct sdlpui_scroll_bar *sbp;
	SDL_bool old_value;

	SDL_assert(c->type_code == SDLPUI_CTRL_SCROLL_BAR && c->priv);
	sbp = c->priv;
	old_value = sbp->disabled;
	if (!old_value != !disabled) {
		sbp->disabled = (disabled) ? SDL_TRUE : SDL_FALSE;
		sdlpui_dialog_mark_for_redraw(d, w);
	}
	return old_value;
}


static int get_sb_tag(const struct sdlpui_control *c)
{
	const struct sdlpui_scroll_bar *sbp;

	SDL_assert(c->type_code == SDLPUI_CTRL_SCROLL_BAR && c->priv);
	sbp = c->priv;
	return sbp->tag;
}


static int set_sb_tag(struct sdlpui_control *c, int new_tag)
{
	struct sdlpui_scroll_bar *sbp;
	int old_tag;

	SDL_assert(c->type_code == SDLPUI_CTRL_SCROLL_BAR && c->priv);
	sbp = c->priv;
	old_tag = sbp->tag;
	sbp->tag = new_tag;
	return old_tag;
}


static void cleanup_sb(struct sdlpui_control *c)
{
	struct sdlpui_scroll_bar *sbp;

	SDL_assert(c->type_code == SDLPUI_CTRL_SCROLL_BAR && c->priv);
	sbp = c->priv;
	c->ftb = NULL;
	c->priv = NULL;
	c->type_code = 0;
	if (sbp->drag_timer) {
		(void)SDL_RemoveTimer(sbp->drag_timer);
	}
	SDL_free(sbp);
}


/**
 * Return the number of visible elements in a scrolled list.
 *
 * \param c is the control of interest.  It must be a scrolled list.
 * \param round controls how the result is rounded.  If zero, rounds to
 * the nearest unless the number of fully visible elements is zero, then it
 * rounds up.  If one, rounds down.  If two, rounds to the nearest integer.
 * If three, rounds up.
 */
static int get_sl_nvis(const struct sdlpui_control *c, int round)
{
	struct sdlpui_scrolled_list *slp;
	int d, n;

	SDL_assert(c->type_code == SDLPUI_CTRL_SCROLLED_LIST && c->priv);
	slp = c->priv;

	SDL_assert(slp->sdim > 0);
	d = ((slp->hor) ? c->rect.w : c->rect.h)
		- 2 * (SDLPUI_DEFAULT_CTRL_BORDER + 2);
	n = d / slp->sdim;
	if (round != 1) {
		int r = d - n * slp->sdim;

		if (r) {
			switch (round) {
			case 0:
				if (!n || r > slp->sdim / 2) {
					++n;
				}
				break;
			case 2:
				if (r > slp->sdim / 2) {
					++n;
				}
				break;
			case 3:
				++n;
				break;
			default:
				/* Do nothing. */
				break;
			}
		}
	}
	return n;
}


/**
 * Symbolic constants for the types of actions an event can trigger on a
 * scrolled list
 */
enum sl_action {
	SL_ACTION_NONE,
	SL_ACTION_SELECT,
	SL_ACTION_DEC,
	SL_ACTION_INC,
	SL_ACTION_DEC_PAGE,
	SL_ACTION_INC_PAGE,
	SL_ACTION_TO_END,
	SL_ACTION_TO_START,
};


static SDL_bool handle_sl_key(struct sdlpui_control *c, struct sdlpui_dialog *d,
		struct sdlpui_window *w, const SDL_KeyboardEvent *e)
{
	struct sdlpui_scrolled_list *slp;
	enum sl_action action = SL_ACTION_NONE;
	SDL_Keymod mods;
	int has_key, result, select;

	if (e->state != SDL_PRESSED || sdlpui_is_disabled(c)) {
		return SDL_FALSE;
	}

	SDL_assert(c->type_code == SDLPUI_CTRL_SCROLLED_LIST && c->priv);
	slp = c->priv;

	SDL_assert(slp->count > 0 && slp->sdim > 0);
	switch (e->keysym.sym) {
	case SDLK_END:
		action = SL_ACTION_TO_END;
		break;

	case SDLK_HOME:
		action = SL_ACTION_TO_START;
		break;

	case SDLK_PAGEDOWN:
		action = SL_ACTION_INC_PAGE;
		break;

	case SDLK_PAGEUP:
		action = SL_ACTION_DEC_PAGE;
		break;

	case SDLK_RETURN:
		action = SL_ACTION_SELECT;
		break;

	/*
	 * Interpretation of these depends on the orientation of the list.
	 * Also allow the in-game motion commands from either keyset.
	 */
	case SDLK_DOWN:
	case SDLK_2:
	case SDLK_KP_2:
	case SDLK_j:
		if (!slp->hor) {
			action = SL_ACTION_INC;
		}
		break;

	case SDLK_LEFT:
	case SDLK_4:
	case SDLK_KP_4:
	case SDLK_h:
		if (slp->hor) {
			action = SL_ACTION_DEC;
		}
		break;

	case SDLK_RIGHT:
	case SDLK_6:
	case SDLK_KP_6:
	case SDLK_l:
		if (slp->hor) {
			action = SL_ACTION_INC;
		}
		break;

	case SDLK_UP:
	case SDLK_8:
	case SDLK_KP_8:
	case SDLK_k:
		if (!slp->hor) {
			action = SL_ACTION_DEC;
		}
		break;

	default:
		/* All others will be handled by the containing dialog. */
		return SDL_FALSE;
	}

	sdlpui_begin_focus_transaction();
	has_key = sdlpui_control_has_focus(c, SDLPUI_ACTION_HINT_KEY);
	mods = sdlpui_get_interesting_keymods();
	result = has_key;
	select = slp->selection;
	switch (action) {
	case SL_ACTION_DEC:
	case SL_ACTION_INC:
	case SL_ACTION_DEC_PAGE:
	case SL_ACTION_INC_PAGE:
		{
			int negate = (action == SL_ACTION_DEC
				|| action == SL_ACTION_DEC_PAGE);
			unsigned int change;

			if (action == SL_ACTION_DEC
					|| action == SL_ACTION_INC) {
				change = 1;
			} else {
				/*
				 * Move by maximum(1, number of fully visible
				 * elements - 1) when moving by a page.
				 */
				change = get_sl_nvis(c, 1);
				if (change > 1) {
					--change;
				} else if (!change) {
					change = 1;
				}
			}

			/*
			 * Increase the amount of change if Shift or Control
			 * are pressed.
			 */
			if (mods & KMOD_SHIFT) {
				if (change <= UINT_MAX >> 1) {
					change <<= 1;
				} else {
					change = UINT_MAX;
				}
			}
			if (mods & KMOD_CTRL) {
				if (change <= UINT_MAX >> 2) {
					change <<= 2;
				} else {
					change = UINT_MAX;
				}
			}

			if (negate) {
				if ((unsigned int)result <= change) {
					result = 1;
				} else {
					result -= change;
				}
			} else {
				if (change > (unsigned int)(slp->count
						- result)) {
					result = slp->count;
				} else {
					result += change;
				}
			}
		}
		break;

	case SL_ACTION_TO_START:
		if (mods == KMOD_NONE) {
			result = 1;
		}
		break;

	case SL_ACTION_TO_END:
		if (mods == KMOD_NONE) {
			result = slp->count;
		}
		break;

	case SL_ACTION_SELECT:
		if (slp->select_cb && mods == KMOD_NONE) {
			select = has_key - 1;
		}
		break;

	default:
		/* There is nothing to do. */
		SDL_assert(action == SL_ACTION_NONE);
		break;
	}

	if (slp->selection != select) {
		sdlpui_end_focus_transaction();
		slp->selection = select;
		sdlpui_dialog_mark_for_redraw(d, w);
		SDLPUI_EVENT_TRACER((*c->ftb->get_type_name)(c), c,
			(c->ftb->get_caption) ? (*c->ftb->get_caption)(c)
			: "(none)", "selection changed by keyboard event");
		(*slp->select_cb)(c, d, w, SDLPUI_ACTION_HINT_MOUSE, select,
			slp->closure);
	} else if (has_key != result) {
		/* Shift view port if the new key focus is not in view. */
		int nvis = get_sl_nvis(c, 1);
		int old_ivis = slp->ivis;

		if (result <= slp->ivis) {
			int change = has_key - result;

			SDL_assert(result > 0);
			slp->ivis = (slp->ivis > change)
				? slp->ivis - change : 0;
		} else {
			SDL_assert(result <= slp->count);
			if (result > slp->ivis + nvis) {
				int change = result - has_key;

				slp->ivis = (slp->ivis < slp->count - nvis
					- change) ? slp->ivis + change
					: slp->count - nvis;
			}
		}
		if (old_ivis != slp->ivis) {
			/*
			 * When the view port is shifted, change the mouse
			 * focus as well since a new element is under the
			 * mouse.
			 */
			int has_mouse = sdlpui_control_has_focus(c,
				SDLPUI_ACTION_HINT_MOUSE);

			if (has_mouse) {
				SDL_assert(has_mouse >= old_ivis
					&& has_mouse <= old_ivis + nvis
					&& has_mouse <= slp->count);
				has_mouse += slp->ivis - old_ivis;
				if (has_mouse > slp->ivis + nvis
						|| has_mouse > slp->count) {
					has_mouse = 0;
				}
				sdlpui_change_focus((has_mouse) ? c : NULL,
					has_mouse - 1, d, w,
					SDLPUI_ACTION_HINT_MOUSE, SDL_FALSE,
					SDL_TRUE);
			}
			sdlpui_change_focus(c, result - 1, d, w,
				SDLPUI_ACTION_HINT_KEY, SDL_FALSE, SDL_TRUE);
			sdlpui_end_focus_transaction();
			if (slp->view_cb) {
				(*slp->view_cb)(c, d, w, SDLPUI_ACTION_HINT_KEY,
					slp->ivis, slp->closure);
			}
		} else {
			sdlpui_change_focus(c, result - 1, d, w,
				SDLPUI_ACTION_HINT_KEY, SDL_FALSE, SDL_TRUE);
			sdlpui_end_focus_transaction();
		}
		SDLPUI_EVENT_TRACER((*c->ftb->get_type_name)(c), c,
			(c->ftb->get_caption) ? (*c->ftb->get_caption)(c)
			: "(none)", "position changed by keyboard event");
	} else {
		sdlpui_trigger_momentary_feedback(SDLPUI_ACTION_HINT_KEY,
			SDL_FALSE);
		sdlpui_end_focus_transaction();
	}

	return SDL_TRUE;
}


static SDL_bool handle_sl_mouseclick(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		const SDL_MouseButtonEvent *e)
{
	struct sdlpui_scrolled_list *slp;

	SDL_assert(c->type_code == SDLPUI_CTRL_SCROLLED_LIST && c->priv);
	slp = c->priv;

	if (slp->disabled) {
		return SDL_FALSE;
	}
	if (e->button == SDL_BUTTON_LEFT && e->state == SDL_PRESSED
			&& slp->select_cb) {
		int has_mouse;

		sdlpui_begin_focus_transaction();
		has_mouse = sdlpui_control_has_focus(c,
			SDLPUI_ACTION_HINT_MOUSE);
		sdlpui_end_focus_transaction();
		if (has_mouse && slp->selection != has_mouse - 1) {
			slp->selection = has_mouse - 1;
			sdlpui_dialog_mark_for_redraw(d, w);
			SDLPUI_EVENT_TRACER("scroll list", c, "",
				"selection changed by mouse click");
			(*slp->select_cb)(c, d, w, SDLPUI_ACTION_HINT_MOUSE,
				slp->selection, slp->closure);
		}
	}

	return SDL_TRUE;
}


static SDL_bool handle_sl_mousemove(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		const SDL_MouseMotionEvent *e)
{

	/*
	 * Let the containing dialog handle it if the control is disabled or
	 * the mouse left.
	 */
	if (sdlpui_is_disabled(c) || !sdlpui_is_in_control(c, d, e->x, e->y)) {
		return SDL_FALSE;
	}

	sdlpui_begin_focus_transaction();
	/* Swallow event if mouse focus is locked. */
	if (!sdlpui_is_focus_locked(SDLPUI_ACTION_HINT_MOUSE)) {
		int old_index = sdlpui_control_has_focus(c,
			SDLPUI_ACTION_HINT_MOUSE);
		int nvis = get_sl_nvis(c, 0);
		struct sdlpui_scrolled_list *slp;
		int new_index;

		SDL_assert(c->type_code == SDLPUI_CTRL_SCROLLED_LIST
			&& c->priv);
		slp = c->priv;
		new_index = (slp->hor) ?  e->x - d->rect.x - c->rect.x
			: e->y - d->rect.y - c->rect.y;
		new_index = slp->ivis + 1 + (new_index
			- SDLPUI_DEFAULT_CTRL_BORDER - 1) / slp->sdim;
		if (new_index > slp->count || new_index > slp->ivis + nvis) {
			if (old_index) {
				(void)sdlpui_change_focus(NULL, 0, d, w,
					SDLPUI_ACTION_HINT_MOUSE, SDL_FALSE,
					SDL_TRUE);
			}
		} else if (old_index != new_index) {
			(void)sdlpui_change_focus(c, new_index - 1, d, w,
				SDLPUI_ACTION_HINT_MOUSE, SDL_FALSE, SDL_TRUE);
		}
	}
	sdlpui_end_focus_transaction();

	return SDL_TRUE;
}


static SDL_bool handle_sl_mousewheel(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		const SDL_MouseWheelEvent *e)
{
	struct sdlpui_scrolled_list *slp;
	Sint32 change;
	int nvis, has_mouse;

	if (sdlpui_is_disabled(c)) {
		return SDL_FALSE;
	}

	SDL_assert(c->type_code == SDLPUI_CTRL_SCROLLED_LIST && c->priv);
	slp = c->priv;

	change = e->y;
#if SDL_VERSION_ATLEAST(2, 0, 4)
	if (e->direction == SDL_MOUSEWHEEL_FLIPPED) {
		change *= -1;
	}
#endif

	if (!change) {
		return SDL_TRUE;
	}

	/*
	 * Keep the mouse pointer in the same place.  If possible, shift
	 * the view to reflect the change requested by moving the mouse
	 * wheel.
	 */
	nvis = get_sl_nvis(c, 1);
	sdlpui_begin_focus_transaction();
	if (sdlpui_is_focus_locked(SDLPUI_ACTION_HINT_MOUSE)) {
		sdlpui_end_focus_transaction();
		return SDL_TRUE;
	}
	has_mouse = sdlpui_control_has_focus(c, SDLPUI_ACTION_HINT_MOUSE);
	if (has_mouse <= slp->ivis || has_mouse > slp->count
			|| has_mouse > slp->ivis + nvis) {
		sdlpui_end_focus_transaction();
		return SDL_FALSE;
	}
	if (change > 0) {
		if (slp->ivis < slp->count - nvis) {
			if (change > slp->count - nvis - slp->ivis) {
				change = slp->count - nvis - slp->ivis;
			}
			slp->ivis += change;
			(void)sdlpui_change_focus(c, has_mouse + change - 1,
				d, w, SDLPUI_ACTION_HINT_MOUSE, SDL_FALSE,
				SDL_TRUE);
			sdlpui_end_focus_transaction();
			if (slp->view_cb) {
				(*slp->view_cb)(c, d, w,
					SDLPUI_ACTION_HINT_MOUSE, slp->ivis,
					slp->closure);
			}
		} else {
			sdlpui_end_focus_transaction();
		}
	} else {
		if (slp->ivis > 0) {
			if (change <= -slp->ivis) {
				change = -slp->ivis;
			}
			slp->ivis += change;
			(void)sdlpui_change_focus(c, has_mouse + change - 1,
				d, w, SDLPUI_ACTION_HINT_MOUSE, SDL_FALSE,
				SDL_TRUE);
			sdlpui_end_focus_transaction();
			if (slp->view_cb) {
				(*slp->view_cb)(c, d, w,
					SDLPUI_ACTION_HINT_MOUSE, slp->ivis,
					slp->closure);
			}
		} else {
			sdlpui_end_focus_transaction();
		}
	}

	return SDL_TRUE;
}


static const char *get_sl_type_name(const struct sdlpui_control *c)
{
	return "scrolled list";
}


static int get_sl_values(const struct sdlpui_control *c,
		const struct sdlpui_dialog *d, const struct sdlpui_window *w,
		va_list vp)
{
	struct sdlpui_scrolled_list *slp;
	struct sdlpui_values vals;

	SDL_assert(c->type_code == SDLPUI_CTRL_SCROLLED_LIST && c->priv);
	slp = c->priv;

	SDL_zero(vals);
	vals.count.val = slp->count;
	vals.count.set = 1;
	vals.selection.val = slp->selection;
	vals.selection.set = 1;
	vals.view_count.val = get_sl_nvis(c, 1);
	vals.view_count.set = 1;
	vals.view_start.val = slp->ivis;
	vals.view_start.set = 1;
	return sdlpui_help_get_values(&vals, vp);
}


static SDL_bool set_sl_values(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		SDL_bool notify, enum sdlpui_action_hint hint, va_list vp)
{
	struct sdlpui_scrolled_list *slp;
	struct sdlpui_values vals;
	int nvis, old_mouse, new_mouse, old_key, new_key;
	int count_changed, selection_changed, view_start_changed, redraw;

	SDL_assert(c->type_code == SDLPUI_CTRL_SCROLLED_LIST && c->priv);
	slp = c->priv;

	SDL_zero(vals);
	vals.count.set = -1;
	vals.count.val = slp->count;
	vals.selection.set = -1;
	vals.selection.val = slp->selection;
	vals.view_start.set = -1;
	vals.view_start.val = slp->ivis;
	if (sdlpui_help_set_values(&vals, vp)) {
		return SDL_TRUE;
	}

	/* Check that the modifications are correct. */
	nvis = get_sl_nvis(c, 1);
	count_changed = 0;
	selection_changed = 0;
	view_start_changed = 0;
	redraw = 0;
	if (vals.count.val != slp->count) {
		if (vals.count.val < 0) {
			return SDL_TRUE;
		}
		count_changed = 1;
		redraw = 1;
		/*
		 * Forget selection if not set in the changes and out of range.
		 */
		if (vals.selection.set <= 0
				&& vals.selection.val >= vals.count.val) {
			vals.selection.val = -1;
			selection_changed = 1;
		}
		/*
		 * If the view start is not set in the changes and would leave
		 * the view going past the end of the list, reset it to the
		 * start of the list.
		 */
		if (vals.view_start.set <= 0 && vals.view_start.val
				&& vals.view_start.val >= vals.count.val
				- nvis) {
			vals.view_start.val = 0;
			view_start_changed = 1;
		}
	}
	if (vals.selection.set > 0) {
		if ((vals.selection.val < 0 && vals.selection.val != -1)
				|| vals.selection.val >= vals.count.val) {
			return SDL_TRUE;
		}
		if (vals.selection.val != slp->selection) {
			selection_changed = 1;
			redraw = 1;
		}
	}
	if (vals.view_start.set > 0) {
		if (vals.view_start.val < 0 || (vals.view_start.val
				> vals.count.val - nvis
				&& vals.view_start.val)) {
			return SDL_TRUE;
		}
		if (vals.view_start.val != slp->ivis) {
			view_start_changed = 1;
			redraw = 1;
		}
	}

	/*
	 * If the starting point for the view port has changed, try to give
	 * mouse focus to the element that has the same relative position to
	 * start of the view port.  If that is not possible drop mouse focus.
	 * If the view port did not change but the element with mouse focus is
	 * now out of range, give up mouse focus.
	 */
	sdlpui_begin_focus_transaction();
	old_mouse = sdlpui_control_has_focus(c, SDLPUI_ACTION_HINT_MOUSE);
	old_key = sdlpui_control_has_focus(c, SDLPUI_ACTION_HINT_KEY);
	new_mouse = old_mouse;
	if (old_mouse && view_start_changed) {
		new_mouse += vals.view_start.val - slp->ivis;
		if (new_mouse <= vals.view_start.val
				|| new_mouse > vals.count.val) {
			new_mouse = 0;
		}
	} else if (old_mouse > vals.count.val) {
		new_mouse = 0;
	}
	/* Key focus follows mouse if they were the same. */
	if (old_key == old_mouse) {
		new_key = new_mouse;
	} else {
		new_key = old_key;
		/*
		 * If the element with key focus is no longer in view or in
		 * range, give key focus to the first element in view, if any.
		 */
		if (new_key && (new_key <= vals.view_start.val
				|| new_key > vals.view_start.val + nvis
				|| new_key > vals.count.val)) {
			new_key = (vals.count.val > 0) ?
				vals.view_start.val + 1 : 0;
		}
	}

	/* Apply changes. */
	if (new_mouse != old_mouse) {
		if (sdlpui_is_focus_locked(SDLPUI_ACTION_HINT_KEY_OR_MOUSE)) {
			sdlpui_end_focus_transaction();
			return SDL_TRUE;
		}
		(void)sdlpui_change_focus((new_mouse) ? c : NULL, new_mouse - 1,
			d, w, SDLPUI_ACTION_HINT_MOUSE, SDL_FALSE, SDL_TRUE);
		redraw = 0;
	}
	if (new_key != old_key && new_key != new_mouse) {
		if (sdlpui_is_focus_locked(SDLPUI_ACTION_HINT_KEY)) {
			sdlpui_end_focus_transaction();
			return SDL_TRUE;
		}
		(void)sdlpui_change_focus((new_key) ? c : NULL, new_key - 1,
			d, w, SDLPUI_ACTION_HINT_KEY, SDL_FALSE, SDL_TRUE);
		redraw = 0;
	}
	sdlpui_end_focus_transaction();
	if (count_changed) {
		slp->count = vals.count.val;
	}
	if (view_start_changed) {
		slp->ivis = vals.view_start.val;
	}
	if (selection_changed) {
		slp->selection = vals.selection.val;
	}
	if (view_start_changed && notify && slp->view_cb) {
		(*slp->view_cb)(c, d, w, hint, slp->ivis, slp->closure);
	}
	if (selection_changed && notify && slp->select_cb) {
		(*slp->select_cb)(c, d, w, hint, slp->selection, slp->closure);
	}
	if (redraw) {
		sdlpui_dialog_mark_for_redraw(d, w);
	}

	return SDL_FALSE;
}


static void render_sl(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		SDL_Renderer *r)
{
	const SDL_Color *fg = sdlpui_get_color(w, SDLPUI_COLOR_DIALOG_FG);
	const SDL_Color *countersink_color = sdlpui_get_color(w,
		SDLPUI_COLOR_COUNTERSINK);
	struct sdlpui_scrolled_list *slp;
	struct sdlpui_control_feedback cf;
	struct SDL_Rect crect, inner;
	int nvis = get_sl_nvis(c, 0);

	SDL_assert(c->type_code == SDLPUI_CTRL_SCROLLED_LIST && c->priv);
	slp = c->priv;
	SDLPUI_RENDER_TRACER((*c->ftb->get_type_name)(c), c,
		c->ftb->get_caption ? (*c->ftb->get_caption)(c) : "(none)",
		c->rect, c->rect, d->texture);

	/* Always draw a border. */
	SDL_SetRenderDrawColor(r, countersink_color->r, countersink_color->g,
		countersink_color->b, countersink_color->a);
	crect = c->rect;
	if (!d->texture) {
		/*
		 * Drawing directly to the window's buffer, use its coordinates.
		 */
		crect.x += d->rect.x;
		crect.y += d->rect.y;
	}
	SDL_RenderDrawRect(r, &crect);
	inner.x = crect.x + SDLPUI_DEFAULT_CTRL_BORDER + 1;
	inner.y = crect.y + SDLPUI_DEFAULT_CTRL_BORDER + 1;
	inner.w = crect.w - 2 * (SDLPUI_DEFAULT_CTRL_BORDER + 1);
	inner.h = crect.h - 2 * (SDLPUI_DEFAULT_CTRL_BORDER + 1);
	crect.x += 1;
	crect.y += 1;
	crect.w -= 2;
	crect.h -= 2;
	SDL_SetRenderDrawColor(r, fg->r, fg->g, fg->b, fg->a);
	SDL_RenderDrawRect(r, &crect);

	sdlpui_begin_focus_transaction();
	if (sdlpui_query_feedback(c, &cf)) {
		/* Outline elements that have focus. */
		int nelem = 0, elem[2], ielem;
		const SDL_Color *focus_colors[2];
		SDL_bool is_fg[2];
		SDL_Point points[4];

		sdlpui_end_focus_transaction();
		if (cf.mouse_focus) {
			elem[nelem] = cf.mouse_focus;
			if (cf.mf_mouse == SDLPUI_FEEDBACK_UNAVAIL
					|| (cf.key_focus == cf.mouse_focus
					&& cf.mf_key == SDLPUI_FEEDBACK_UNAVAIL)
					|| (cf.mf_mouse == SDLPUI_FEEDBACK_NONE
					&& cf.cf_mouse == SDLPUI_FEEDBACK_UNAVAIL)
					|| (cf.key_focus == cf.mouse_focus
					&& cf.mf_key == SDLPUI_FEEDBACK_NONE
					&& cf.cf_key == SDLPUI_FEEDBACK_UNAVAIL)) {
				focus_colors[nelem] = sdlpui_get_color(w,
					SDLPUI_COLOR_ACTION_UNAVAIL);
				is_fg[nelem] = SDL_FALSE;
			} else if (cf.mf_mouse == SDLPUI_FEEDBACK_ACTION
					|| (cf.key_focus == cf.mouse_focus
					&& cf.mf_key == SDLPUI_FEEDBACK_ACTION)
					|| (cf.mf_mouse == SDLPUI_FEEDBACK_NONE
					&& cf.cf_mouse == SDLPUI_FEEDBACK_ACTION)
					|| (cf.key_focus == cf.mouse_focus
					&& cf.mf_key == SDLPUI_FEEDBACK_NONE
					&& cf.cf_key == SDLPUI_FEEDBACK_ACTION)) {
				focus_colors[nelem] = sdlpui_get_color(w,
					SDLPUI_COLOR_ACTION_FEEDBACK);
				is_fg[nelem] = SDL_FALSE;
			} else {
				focus_colors[nelem] = fg;
				is_fg[nelem] = SDL_TRUE;
			}
			++nelem;
		}
		if (cf.key_focus && cf.key_focus != cf.mouse_focus) {
			elem[nelem] = cf.key_focus;
			if (cf.mf_key == SDLPUI_FEEDBACK_UNAVAIL
					|| (cf.mf_key == SDLPUI_FEEDBACK_NONE
					&& cf.cf_key == SDLPUI_FEEDBACK_UNAVAIL)) {
				focus_colors[nelem] = sdlpui_get_color(w,
					SDLPUI_COLOR_ACTION_UNAVAIL);
				is_fg[nelem] = SDL_FALSE;
			} else if (cf.mf_key == SDLPUI_FEEDBACK_ACTION
					|| (cf.mf_key == SDLPUI_FEEDBACK_NONE
					&& cf.cf_key == SDLPUI_FEEDBACK_ACTION)) {
				focus_colors[nelem] = sdlpui_get_color(w,
					SDLPUI_COLOR_ACTION_FEEDBACK);
				is_fg[nelem] = SDL_FALSE;
			} else {
				focus_colors[nelem] = fg;
				is_fg[nelem] = SDL_TRUE;
			}
			++nelem;
		}
		for (ielem = 0; ielem < nelem; ++ielem) {
			SDL_assert(elem[ielem] > slp->ivis
				&& slp->ivis <= slp->count
				&& elem[ielem] <= slp->ivis + nvis);
			if (!is_fg[ielem]) {
				SDL_SetRenderDrawColor(r,
					focus_colors[ielem]->r,
					focus_colors[ielem]->g,
					focus_colors[ielem]->b,
					focus_colors[ielem]->a);
			}
			if (slp->hor) {
				int x = inner.x + (elem[ielem] - 1 - slp->ivis)
					* slp->sdim;

				if (x < inner.x) {
					if (x + slp->sdim > inner.x + inner.w) {
						/*
						 * Clip left and right
						 * boundaries of outline.
						 */
						SDL_RenderDrawLine(r,
							inner.x,
							inner.y,
							inner.x + inner.w - 1,
							inner.y);
						SDL_RenderDrawLine(r,
							inner.x,
							inner.y + slp->xdim - 1,
							inner.x + inner.w - 1,
							inner.y + slp->xdim
							- 1);
					} else {
						/*
						 * Clip left boundary of
						 * outline.
						 */
						points[0].x = inner.x;
						points[0].y = inner.y;
						points[1].x = x + slp->sdim - 1;
						points[1].y = points[0].y;
						points[2].x = points[1].x;
						points[2].y = points[1].y
							+ slp->xdim - 1;
						points[3].x = points[0].x;
						points[3].y = points[2].y;
						SDL_RenderDrawLines(r,
							points, 4);
					}
				} else if (x + slp->sdim > inner.x + inner.w) {
					/* Clip right boundary of outline. */
					points[0].x = inner.x + inner.w - 1;
					points[0].y = inner.y;
					points[1].x = x;
					points[1].y = points[0].y;
					points[2].x = x;
					points[2].y = points[1].y
						+ slp->xdim - 1;
					points[3].x = points[0].x;
					points[3].y = points[2].y;
					SDL_RenderDrawLines(r, points, 4);
				} else {
					struct SDL_Rect orect;

					orect.x = x;
					orect.y = inner.y;
					orect.w = slp->sdim;
					orect.h = slp->xdim;
					SDL_RenderDrawRect(r, &orect);
				}
			} else {
				int y = inner.y + (elem[ielem] - 1 - slp->ivis)
					* slp->sdim;

				if (y < inner.y) {
					if (y + slp->sdim > inner.y + inner.h) {
						/*
						 * Clip top and bottom
						 * boundaries of outline.
						 */
						SDL_RenderDrawLine(r,
							inner.x,
							inner.y,
							inner.x,
							inner.y + inner.h - 1);
						SDL_RenderDrawLine(r,
							inner.x + slp->xdim,
							inner.y,
							inner.x + slp->xdim,
							inner.y + inner.h - 1);
					} else {
						/*
						 * Clip top boundary of
						 * outline.
						 */
						points[0].x = inner.x;
						points[0].y = inner.y;
						points[1].x = points[0].x;
						points[1].y = y + slp->sdim - 1;
						points[2].x = points[1].x
							+ slp->xdim - 1;
						points[2].y = points[1].y;
						points[3].x = points[2].x;
						points[3].y = points[0].y;
						SDL_RenderDrawLines(r,
							points, 4);
					}
				} else if (y + slp->sdim > inner.y + inner.h) {
					/* Clip bottom boundary of outline. */
					points[0].x = inner.x;
					points[0].y = inner.y + inner.h - 1;
					points[1].x = points[0].x;
					points[1].y = y;
					points[2].x = points[1].x
						+ slp->xdim - 1;
					points[2].y = y;
					points[3].x = points[2].x;
					points[3].y = points[0].y;
					SDL_RenderDrawLines(r, points, 4);
				} else {
					struct SDL_Rect orect;

					orect.x = inner.x;
					orect.y = y;
					orect.w = slp->xdim;
					orect.h = slp->sdim;
					SDL_RenderDrawRect(r, &orect);
				}
			}
			if (!is_fg[ielem]) {
				SDL_SetRenderDrawColor(r, fg->r, fg->g, fg->b,
					fg->a);
			}
		}
	} else {
		sdlpui_end_focus_transaction();
	}

	if (slp->render_cb) {
		struct SDL_Rect preclip, dst;
		int have_preclip;
		int i, xinc, yinc, failed_restore;

		SDL_RenderGetClipRect(r, &preclip);
		have_preclip = !SDL_RectEmpty(&preclip);
		if (!have_preclip) {
			preclip.x = 0;
			preclip.y = 0;
			preclip.w = 0;
			preclip.h = 0;
		}

		if (slp->hor) {
			dst.x = inner.x + 1;
			if (inner.h >= slp->xdim - 2) {
				dst.y = inner.y + 1
					+ (inner.h - slp->xdim + 2) / 2;
			} else {
				dst.y = inner.y + 1
					- ((slp->xdim - 2 - inner.h) / 2);
			}
			dst.w = slp->sdim - 2;
			dst.h = slp->xdim - 2;
			xinc = slp->sdim;
			yinc = 0;
		} else {
			if (inner.w >= slp->xdim - 2) {
				dst.x = inner.x + 1
					+ (inner.w - slp->xdim + 2) / 2;
			} else {
				dst.x = inner.x + 1
					- ((slp->xdim - 2 - inner.w) / 2);
			}
			dst.y = inner.y + 1;
			dst.w = slp->xdim - 2;
			dst.h = slp->sdim - 2;
			xinc = 0;
			yinc = slp->sdim;
		}

		for (i = slp->ivis; i < slp->count
				&& dst.x < inner.x + inner.w - 1
				&& dst.y < inner.y + inner.h - 1;
				++i, dst.x += xinc, dst.y += yinc) {
			SDL_Rect clip;

			if (dst.x < inner.x + 1) {
				clip.x = inner.x + 1;
				clip.w = dst.w - (inner.x + 1 - dst.x);
			} else {
				clip.x = dst.x;
				clip.w = dst.w;
			}
			if (clip.x + clip.w > inner.x + inner.w - 1) {
				clip.w = inner.x + inner.w - 1 - clip.x;
			}
			if (clip.w <= 0) {
				continue;
			}
			if (dst.y < inner.y + 1) {
				clip.y = inner.y + 1;
				clip.h = dst.h - (inner.y + 1 - dst.y);
			} else {
				clip.y = dst.y;
				clip.h = dst.h;
			}
			if (clip.y + clip.h > inner.y + inner.h - 1) {
				clip.h = inner.y + inner.h - 1 - clip.y;
			}
			if (clip.h <= 0) {
				continue;
			}
			if (have_preclip) {
				SDL_Rect clip_copy = clip;

				if (!SDL_IntersectRect(&preclip, &clip_copy,
						&clip)) {
					continue;
				}
			}
			if (SDL_RenderSetClipRect(r, &clip)) {
				SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
					"SDL_RenderSetClipRect() failed: %s",
					SDL_GetError());
				sdlpui_force_quit();
			}
			(*slp->render_cb)(c, d, w, r, &dst, i,
				i == slp->selection, slp->closure);
		}

		failed_restore = SDL_RenderSetClipRect(r,
			(have_preclip) ? &preclip : NULL);
		if (failed_restore) {
			SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
				"SDL_RenderSetClipRect() failed: %s",
				SDL_GetError());
			sdlpui_force_quit();
		}
	}

	if (slp->disabled) {
		struct sdlpui_stipple *stipple = sdlpui_get_stipple(w);

		sdlpui_stipple_rect(r, stipple, &crect);
	}
}


static int get_sl_interactable_component(struct sdlpui_control *c,
		SDL_bool first)
{
	struct sdlpui_scrolled_list *slp;

	SDL_assert(c->type_code == SDLPUI_CTRL_SCROLLED_LIST && c->priv);
	slp = c->priv;

	if (slp->disabled || slp->count < 1) {
		return 0;
	}
	SDL_assert(slp->ivis >= 0 && slp->ivis < slp->count);
	if (!first) {
		int nvis = get_sl_nvis(c, 0);
		int ielem = slp->ivis + ((nvis > 0) ? nvis : 1);

		if (ielem > slp->count) {
			ielem = slp->count;
		}
		return ielem;
	}
	return slp->ivis + 1;
}


static int step_within_sl(struct sdlpui_control *c, SDL_bool forward)
{
	struct sdlpui_scrolled_list *slp;
	int nvis, has_key;

	SDL_assert(c->type_code == SDLPUI_CTRL_SCROLLED_LIST && c->priv);
	slp = c->priv;

	nvis = get_sl_nvis(c, 0);
	sdlpui_begin_focus_transaction();
	has_key = sdlpui_control_has_focus(c, SDLPUI_ACTION_HINT_KEY);
	if (forward) {
		if (has_key && has_key < slp->ivis + nvis
				&& has_key < slp->count) {
			++has_key;
		} else {
			has_key = 0;
		}
	} else {
		if (has_key > slp->ivis + 1) {
			--has_key;
		} else {
			has_key = 0;
		}
	}
	sdlpui_end_focus_transaction();
	return has_key;
}


static int get_sl_interactable_component_at(struct sdlpui_control *c, Sint32 x,
		Sint32 y)
{
	struct sdlpui_scrolled_list *slp;
	int offset, i, nvis;

	SDL_assert(c->type_code == SDLPUI_CTRL_SCROLLED_LIST && c->priv);
	slp = c->priv;

	offset = SDLPUI_DEFAULT_CTRL_BORDER + 1;
	if (slp->disabled || x < c->rect.x + offset
			|| x >= c->rect.x + c->rect.w - offset
			|| y < c->rect.y + offset
			|| y >= c->rect.y + c->rect.h - offset) {
		return 0;
	}
	i = (((slp->hor) ? x - c->rect.x : y - c->rect.y) - offset) / slp->sdim
		+ slp->ivis;
	nvis = get_sl_nvis(c, 0);
	if (i >= slp->count || i >= slp->ivis + nvis) {
		return 0;
	}
	return i + 1;
}


static void query_sl_natural_size(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		int *width, int *height)
{
	struct sdlpui_scrolled_list *slp;

	SDL_assert(c->type_code == SDLPUI_CTRL_SCROLLED_LIST && c->priv);
	slp = c->priv;

	*height = slp->ldim;
	*width = slp->xdim;
	*width += (SDLPUI_DEFAULT_CTRL_BORDER + 1) * 2;
	*height += (SDLPUI_DEFAULT_CTRL_BORDER + 1) * 2;
	if (slp->hor) {
		int tmp = *width;

		*width = *height;
		*height = tmp;
	}
}


static SDL_bool is_sl_disabled(const struct sdlpui_control *c)
{
	const struct sdlpui_scrolled_list *slp;

	SDL_assert(c->type_code == SDLPUI_CTRL_SCROLLED_LIST && c->priv);
	slp = c->priv;
	return slp->disabled;
}


static SDL_bool set_sl_disabled(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		SDL_bool disabled)
{
	struct sdlpui_scrolled_list *slp;
	SDL_bool old_value;

	SDL_assert(c->type_code == SDLPUI_CTRL_SCROLLED_LIST && c->priv);
	slp = c->priv;
	old_value = slp->disabled;
	if (!old_value != !disabled) {
		slp->disabled = (disabled) ? SDL_TRUE : SDL_FALSE;
		sdlpui_dialog_mark_for_redraw(d, w);
	}
	return old_value;
}


static int get_sl_tag(const struct sdlpui_control *c)
{
	const struct sdlpui_scrolled_list *slp;

	SDL_assert(c->type_code == SDLPUI_CTRL_SCROLLED_LIST && c->priv);
	slp = c->priv;
	return slp->tag;
}


static int set_sl_tag(struct sdlpui_control *c, int new_tag)
{
	struct sdlpui_scrolled_list *slp;
	int old_tag;

	SDL_assert(c->type_code == SDLPUI_CTRL_SCROLLED_LIST && c->priv);
	slp = c->priv;
	old_tag = slp->tag;
	slp->tag = new_tag;
	return old_tag;
}


static void cleanup_sl(struct sdlpui_control *c)
{
	struct sdlpui_scrolled_list *slp;

	SDL_assert(c->type_code == SDLPUI_CTRL_SCROLLED_LIST && c->priv);
	slp = c->priv;
	c->ftb = NULL;
	c->priv = NULL;
	c->type_code = 0;
	SDL_free(slp);
}


/**
 * Determine if a given coordinate, relative to the window, is in a control.
 *
 * \param c is the control of interest.
 * \param d is the dialog that holds the control.
 * \param x is the horizontal coordinate, relative to the window's upper left
 * corner, to test.
 * \param y is the vertical coordinate, relative to the window's upper left
 * corner, to test.
 * \return SDL_TRUE if (x, y) is in the control and SDL_FALSE otherwise.
 */
SDL_bool sdlpui_is_in_control(const struct sdlpui_control *c,
		const struct sdlpui_dialog *d, Sint32 x, Sint32 y)
{
	if (x < d->rect.x + c->rect.x || y < d->rect.y + c->rect.y
			|| x >= d->rect.x + c->rect.x + c->rect.w
			|| y >= d->rect.y + c->rect.y + c->rect.h) {
		return SDL_FALSE;
	}
	return SDL_TRUE;
}


/**
 * Return whether a control is disabled.
 *
 * \param c is the control to query.
 * \return whether or not the control is disabled.  If the control does not
 * support being disabled/enabled, the return value will be SDL_FALSE.
 */
SDL_bool sdlpui_is_disabled(const struct sdlpui_control *c)
{
	return (c->ftb->is_disabled) ? (*c->ftb->is_disabled)(c) : SDL_FALSE;
}


/**
 * Change whether a control is disabled or not.
 *
 * \param c is the control to modify.
 * \param d is the dialog containing the control.
 * \param w is the window containing the dialog.
 * \param disabled is whether the control should be disabled or not.
 * \return whether or not the prior state of the control was disabled.  If
 * the control does not support changing the disabled/enabled state, the
 * return value will be SDL_FALSE.
 */
SDL_bool sdlpui_set_disabled(struct sdlpui_control *c, struct sdlpui_dialog *d,
		struct sdlpui_window *w, SDL_bool disabled)
{
	return (c->ftb->set_disabled) ?
		(*c->ftb->set_disabled)(c, d, w, disabled) : SDL_FALSE;
}


/**
 * Get the application-specified tag on a control, if it has one.
 *
 * \param c is the control to query.
 * \return the tag's value.  If the control does not have a tag, the
 * returned value will be zero.
 */
int sdlpui_get_tag(const struct sdlpui_control *c)
{
	return (c->ftb->get_tag) ? (*c->ftb->get_tag)(c) : 0;
}


/**
 * Set the application-specified tag on a control.
 *
 * \param c is the control to modify.
 * \param new_tag is new value for the tag.
 * \return the old value for the tag.  If the control does not have a tag,
 * the returned value will be zero and the new tag will not be applied.
 */
int sdlpui_set_tag(struct sdlpui_control *c, int new_tag)
{
	return (c->ftb->set_tag) ? (*c->ftb->set_tag)(c, new_tag) : 0;
}


/**
 * Get integer values associated with a control.
 *
 * \param c is the control to query.
 * \param d is the dialog containing the control.
 * \param w is the window containing the dialog.
 * \return the number of values retrieved; that will differ from the number
 * of code-value combinations in the variable part of the argument list if
 * c does not support returning some of the requested values.
 *
 * The variable part of the argument list must have zero or more code-value
 * combinations separated by commas and followed by a comma and a terminating
 * SDLPUI_VC_NULL.  A code-value combination is one of the following:
 *   - SDLPUI_VC_COUNT, pointer to integer :  Retrieves the count associated
 *     with the control and stores it at the given location.  Relevant for
 *     sdlpui_scrolled_list where the retrieved count is the number of elements
 *     in the list.
 *   - SDLPUI_VC_MAXIMUM, pointer to integer : Retrieves the maximum associated
 *     with the control and stores it at the given location.  Relevant for
 *     sdlpui_menu_button when it represents a range of integers.  Also
 *     relevant for sdlpui_scroll_bar.
 *   - SDLPUI_VC_MINIMUM, pointer to integer : Retrieves the minimum associated
 *     with the control and stores it at the given location.  Relevant for
 *     sdlpui_menu_button when it represents a range of integers.  Also
 *     relevant for sdlpui_scroll_bar.
 *   - SDLPUI_VC_SELECTION, pointer to integer :  Retrieves the index of
 *     the selection in the control (or -1 if there is no selection) and
 *     stores it at the given location.  Relevant for sdlpui_scroll_list.
 *   - SDLPUI_VC_SLIDER_SIZE, pointer to unsigned integer : Retrieves the
 *     number of values under the slider in the control minus one and stores
 *     it at the given location.  Relevant for sdlpui_scroll_bar.
 *   - SDLPUI_VC_VALUE, pointer to integer : Retrieves the value of the control
 *     and stores it at the given location.  Relevant for sdlpui_menu_button
 *     when it represents a range of integers, a toggle, or an indicator.  For
 *     the range of integers, the retrieved value is the current value in the
 *     range.  For a toggle or indicator, the retrieved value is zero if the
 *     state of the button is off or a non-zero value if the state of the
 *     button is on.  Also relevant for sdlpui_scroll_bar where the retrieved
 *     value is the starting position for the slider, as a value in
 *     [scroll bar's minimum, scroll bar's maximum - scroll bar's slider size].
 *   - SDLPUI_VC_VIEW_COUNT, pointer to integer :  Retrieves the number of
 *     items that can be fully in the view that the control presents from a
 *     a larger set and stores that value at the given location.  Relevant for
 *     sdlpui_scrolled_list (note that the value is read-only for that type of
 *     control and may not be modified with sdlpui_set_values()).
 *   - SDLPUI_VC_VIEW_START, pointer to integer :  Retrieves the starting
 *     point of the view that the control presents from a larger set and stores
 *     that value at the given location.  Relevant for sdlpui_scrolled_list
 *     where the retrieved value is the 0-based index of the first element
 *     currently in view.
 */
int sdlpui_get_values(const struct sdlpui_control *c,
		const struct sdlpui_dialog *d, const struct sdlpui_window *w,
		...)
{
	int count;

	if (c->ftb->get_values) {
		va_list vp;

		va_start(vp, w);
		count = (*c->ftb->get_values)(c, d, w, vp);
		va_end(vp);
	} else {
		count = 0;
	}
	return count;
}


/**
 * Change integer values associated with a control.
 *
 * \param c is the control to modify.
 * \param d is the dialog containing the control.
 * \param w is the window containing the dialog.
 * \param notify will, if not SDL_FALSE, cause the control's callbacks for a
 * change in the value to be invoked.  If notify is SDL_FALSE, the callbacks are
 * not invoked:  it is assumed the caller will handle what the callbacks would
 * do.  The callbacks in question are sdlpui_menu_button's callback if the
 * value of a ranged int or toggle menu button changes, sdlpui_scroll_bar's
 * callback for a change in the slider's position, and a sdlpui_scrolled_list's
 * callbacks for a change in the selection and for a change to the part of the
 * list in view.
 * \param hint specifies the type of event tha triggered the change.
 * \return SDL_FALSE if the changes were applied.  Return SDL_TRUE if the
 * requested changes were invalid or the control does not support one or more
 * of the requested changes.
 *
 * The variable part of the argument list must have zero or more code-value
 * combinations separated by commas and followed by a comma and a terminating
 * SDLPUI_VC_NULL.  A code-value combination is one of the following:
 *   - SDLPUI_VC_COUNT, integer :  Changes the count associated with the
 *     control.  Relevant for sdlpui_scrolled_list.  sdlpui_scrolled_list only
 *     accepts non-negative values for the count.  If the changes do not also
 *     affect SDLPUI_VC_SELECTION and the current selection is not in bounds
 *     with the new count, the current selection will be forgotten.  If the
 *     changes do not also affect SDLPUI_VC_VIEW_START and the starting point
 *     for the view is not in bounds with the new count, the view will be
 *     changed to start at the beginning of the list.
 *   - SDLPUI_VC_MAXIMUM, integer :  Changes the maximum for the control.
 *     Relevant for sdlpui_menu_button if it represents a range of integers.
 *     Also relevant for a sdlpui_scroll_bar.  If the control is a
 *     sdlpui_menu_button, the new maximum must be at least as large as the
 *     minimum (the new minimum if included in the changes otherwise the
 *     current minimum).  If the control is a sdlpui_scroll_bar, the new
 *     maximum must be at least as large as the minimum (the new minimum if
 *     included in the changes otherwise the current minimum) plus the slider
 *     size (the new slider size if included in the changes otherwise the
 *     the current slider size).  Changing the maximum without also changing
 *     the value associated with SDLPUI_VC_VALUE will cause that value to be
 *     coerced to the new range.  For a sdlpui_menu_button, the value will be
 *     coerced to the new maximum if it exceeds the new maximum.  For a
 *     sdlpui_scroll_bar, the value will be coerced to the new maximum minus
 *     the slider size (the new slider size if included in the changes
 *     otherwise the current slider size) if it exceeds that quantity.
 *   - SDLPUI_VC_MINIMUM, integer :  Changes the minimum for the control.
 *     Relevant for sdlpui_menu_button if it represents a range of integers.
 *     Also relevant for sdlpui_scroll_bar.  If the control is a
 *     sdlpui_menu_button, the new minimum must not be larger than the maximum
 *     (the new maximum if included in the changes otherwise the current
 *     maximum).  If the control is a sdlpui_scroll_bar, the new minimum must
 *     not be larger than the maximum (the new maximum if included in the
 *     changes otherwise the current maximum) minus the slider size (the new
 *     slider size if included in the changes otherwise the current slider
 *     size).  Changing the minimum without also changing the value associated
 *     with SDLPUI_VC_VALUE will cause that value to be the new minimum if
 *     that value is less than the new minimum.
 *   - SDLPUI_VC_SELECTION, integer :  Sets the index of the selection in the
 *     control (or -1 if there is no selection).  Relevant for
 *     sdlpui_scrolled_list.  The new selection must be -1 or, if the count
 *     (the new count if SDLPUI_VC_COUNT is in the changes otherwise the
 *     current count) is positive, [0, count - 1].
 *   - SDLPUI_VC_SLIDER_SIZE, unsigned integer : Sets the number of values
 *     under the slider minus one.  Relevant for a sdlpui_scroll_bar.  The new
 *     slider size must be less than or equal to the maximum (the new maximum
 *     if included in the changes otherwise the current maximum) minus the
 *     minimum (the new minimum if included in the changes otherwise the
 *     current minimum).
 *   - SDLPUI_VC_VALUE, integer :  Changes the value of the control.  Relevant
 *     for sdlpui_menu_button if it represents a range of integers, a toggle,
 *     or an indicator.  Also relevant for sdlpui_scroll_bar.  If the control
 *     is a sdlpui_menu_button that represents a toggle or an indicator, a
 *     non-zero new value puts the control in the "on" state and the a new
 *     value of zero puts the control in the "off" state.  If the control is a
 *     sdlpui_menu_button representing an integer range, the new value must
 *     fall in that range:  it must be greater than or equal to the minimum
 *     (the new minimum if included in the changes otherwise the current
 *     minimum) and less than or equal to the maximum (the new maximum if
 *     included in the changes otherwise the current maximum).  If the control
 *     is a sdlpui_scroll_bar, the new value must be greater than or equal to
 *     the minimum (the new minimum if included in the changes otherwise the
 *     current minimum) and less than or equal to the maximum (the new maximum
 *     if included in the changes otherwise the current maximum) minus the
 *     slider size (the new slider size if included in the changes otherwise
 *     the current slider size).
 *   - SDLPUI_VC_VIEW_START, integer :  Sets the starting point of the view
 *     that the control presents from a larger set.  Relevant for
 *     sdlpui_scrolled_list where the value is the 0-based index of the first
 *     element currently in view.
 *
 *     Changes with SDLPUI_VC_COUNT or SDLPUI_VC_VIEW_START for a
 *     sdlpui_scrolled_list control can have side effects on which components
 *     have key or mouse focus.  For the mouse focus, the policy is to have
 *     mouse events route to the element with the same position, relative to
 *     the start of the view port, as the current element with mouse focus.
 *     When that is not possible, mouse focus is lost.  For key focus, if it
 *     is the same as the mouse focus then it set to the same component as the
 *     mouse focus is set to.  Otherwise, if the element with key focus is no
 *     longer fully in view, the key focus is set to the first element in view,
 *     if any.
 */
SDL_bool sdlpui_set_values(struct sdlpui_control *c, struct sdlpui_dialog *d,
		struct sdlpui_window *w, SDL_bool notify,
		enum sdlpui_action_hint hint, ...)
{
	va_list vp;
	SDL_bool failed;

	va_start(vp, hint);
	if (c->ftb->set_values) {
		failed = (*c->ftb->set_values)(c, d, w, notify, hint, vp);
	} else {
		/*
		 * The control does not support changes, so anything other than
		 * an empty list of changes fails.
		 */
		int code = va_arg(vp, int);

		failed = (code != SDLPUI_VC_NULL);
	}
	va_end(vp);
	return failed;
}


/**
 * Change the caption for a control.
 *
 * \param c is the control to modify.
 * \param d is the dialog containing the control.
 * \param w is the window containing the dialog.
 * \param new_caption is the new caption for the control.
 *
 * If the control does not support changing the caption, has no effect.
 * The internals of the control are adjusted for the new caption, but the
 * external dimensions of the control remain unchanged.
 */
void sdlpui_change_caption(struct sdlpui_control *c, struct sdlpui_dialog *d,
		struct sdlpui_window *w, const char *new_caption)
{
	if (c->ftb->change_caption) {
		(*c->ftb->change_caption)(c, d, w, new_caption);
	}
}


/**
 * Handle a keyboard event for a simple control.
 *
 * \param c is the control receiving the event.  The events handled here
 * are appropriate if c is simple:  not a compound control and only having
 * at most one action (the default one; with the associated arming and
 * disarming).
 * \param d is the dialog containing the control.
 * \param w is the window containing the dialog.
 * \param e is the event to handle.
 * \return SDL_TRUE if the event is handled and does not need further
 * processing by the dialog; otherwise return SDL_FALSE.
 */
SDL_bool sdlpui_control_handle_key(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		const struct SDL_KeyboardEvent *e)
{
	if (!sdlpui_is_disabled(c) && e->keysym.sym == SDLK_RETURN
			&& e->state == SDL_PRESSED) {
		SDL_Keymod mods = sdlpui_get_interesting_keymods();

		if (mods == KMOD_NONE) {
			if (c->ftb->respond_default) {
				SDLPUI_EVENT_TRACER((*c->ftb->get_type_name)(c),
					c,
					(c->ftb->get_caption)
					? (*c->ftb->get_caption)(c) : "(none)",
					"invoking default reponse");
				(*c->ftb->respond_default)(c, d, w,
					SDLPUI_ACTION_HINT_KEY);
			} else if (d->ftb->respond_default) {
				SDLPUI_EVENT_TRACER("dialog", d,
					"(not extracted)",
					"invoking default reponse");
				(*d->ftb->respond_default)(d, w);
			}
		}
		return SDL_TRUE;
	}

	/* Let the containing dialog handle everything else. */
	return SDL_FALSE;
}


/**
 * Handle a mouse button event for a simple control.
 *
 * \param c is the control receiving the event.  The events handled here
 * are appropriate if c is simple:  not a compound control and only having
 * at most one action (the default one; with the associated arming and
 * disarming).
 * \param d is the dialog containing the control.
 * \param w is the window containing the dialog.
 * \param e is the event to handle.
 * \return SDL_TRUE if the event is handled and does not need further
 * processing by the dialog; otherwise return SDL_FALSE.
 */
SDL_bool sdlpui_control_handle_mouseclick(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		const struct SDL_MouseButtonEvent *e)
{
	if (sdlpui_is_disabled(c)) {
		return SDL_FALSE;
	}
	if (e->button == SDL_BUTTON_LEFT && e->state == SDL_PRESSED
			&& c->ftb->respond_default) {
		SDLPUI_EVENT_TRACER((*c->ftb->get_type_name)(c), c,
			(c->ftb->get_caption)
			? (*c->ftb->get_caption)(c) : "(none)",
			"invoking default response");
		(*c->ftb->respond_default)(c, d, w, SDLPUI_ACTION_HINT_MOUSE);
	}
	/* Swallow the event, even if nothing was done. */
	return SDL_TRUE;
}


/**
 * Handle a mouse motion event for a simple control.
 *
 * \param c is the control receiving the event.  The events handled here
 * are appropriate if c is simple:  not a compound control and only having
 * at most one action (the default one; with the associated arming and
 * disarming).
 * \param d is the dialog containing the control.
 * \param w is the window containing the dialog.
 * \param e is the event to handle.
 * \return SDL_TRUE if the event is handled and does not need further
 * processing by the dialog; otherwise return SDL_FALSE.
 */
SDL_bool sdlpui_control_handle_mousemove(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		const struct SDL_MouseMotionEvent *e)
{
	/* If the mouse is moving within the control, it does nothing. */
	if (sdlpui_is_in_control(c, d, e->x, e->y)) {
		return SDL_TRUE;
	}
	/*
	 * Otherwise, let the dialog handle the motion to see if it enters
	 * another control.
	 */
	return SDL_FALSE;
}


/**
 * Invoke the given dialog's default action.  Suitable for use as a callback
 * for buttons.
 *
 * \param c is the control which was activated.
 * \param d is the dialog containing the control.
 * \param w is the window containing the dialog.
 * \param hint specifies the type of input that triggered the action.  It is
 * ignored in this function.
 */
void sdlpui_invoke_dialog_default_action(struct sdlpui_control *c,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		enum sdlpui_action_hint hint)
{
	(void)hint;
	if (d->ftb->respond_default) {
		SDLPUI_EVENT_TRACER((*c->ftb->get_type_name)(c), c,
			(c->ftb->get_caption) ? (*c->ftb->get_caption)(c)
			: "(none)",
			"invoking containing dialog's default action");
		(*d->ftb->respond_default)(d, w);
	}
}


/**
 * Initializes the contents of c to be appropriate for an image control.
 *
 * \param c points to the control to be initialized.  Must not be NULL.
 * \param image is the texture holding the image to be used for the control.
 * The control will assume ownership of the texture and call
 * SDL_DestroyTexture() on it when the control is destroyed.
 * \param halign specifies how the image should be horizontally aligned within
 * the control's bounds if the control is wider than the image.
 * \param top_margin is the amount of space, in pixels, to leave between the
 * top of the control and the top of the image.  Must be non-negative.
 * \param bottom_margin is the amount of space, in pixels, to leave between the
 * bottom of the control and the bottom of the image.  Must be non-negative.
 * \param left_margin is the amount of space, in pixels to leave between the
 * left side of the control and the left side of the image.  Must be
 * non-negative.
 * \param right_margin is the amount of space, in pixels to leave between the
 * right side of the control and the right side of the image.  Must be
 * non-negative.
 *
 * Note that the bounding rectangle for the control is not set.  The caller
 * should use c->ftb->resize to set that (perhaps in conjunction with
 * c->ftb->query_natural_size) and set c->rect.x and c->rect.y directly to
 * position the control in a dialog.
 */
void sdlpui_create_image(struct sdlpui_control *c, SDL_Texture *image,
		enum sdlpui_hor_align halign, int top_margin, int bottom_margin,
		int left_margin, int right_margin)
{
	Uint32 id = sdlpui_reserve_id();
	struct sdlpui_image *ip;

	if (!id) {
		SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
			"could not acquire control ID in "
			"sdlpui_create_image()");
		sdlpui_force_quit();
	}
	ip = SDL_malloc(sizeof(*ip));
	if (!ip) {
		SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
			"out of memory in sdlpui_create_image()");
		sdlpui_force_quit();
	}
	ip->image = image;
	ip->halign = halign;
	ip->top_margin = (top_margin > 0) ? top_margin : 0;
	ip->bottom_margin = (bottom_margin > 0) ? bottom_margin : 0;
	ip->left_margin = (left_margin > 0) ? left_margin : 0;
	ip->right_margin = (right_margin > 0) ? right_margin : 0;
	c->ftb = &image_funcs;
	c->priv = ip;
	c->id = id;
	c->type_code = SDLPUI_CTRL_IMAGE;
}


/**
 * Initializes the contents of c to be appropriate for a label control.
 *
 * \param c points to the control to be initialized.  Must not be NULL.
 * \param caption is the null-terminated UTF-8 string to use as the label.
 * The contents of caption are copied, so the lifetime of what's passed is
 * independent of the lifetime of the control.
 * \param halign specifies how the label should be horizontally aligned within
 * the control's bounds if the control is wider than the label.
 *
 * Note that the bounding rectangle for the control is not set.  The caller
 * should use c->ftb->resize to set that (perhaps in conjunction with
 * c->ftb->query_natural_size) and set c->rect.x and c->rect.y directly to
 * position the control in a dialog.
 */
void sdlpui_create_label(struct sdlpui_control *c, const char *caption,
		enum sdlpui_hor_align halign)
{
	Uint32 id = sdlpui_reserve_id();
	struct sdlpui_label *lp;
	char *caption_copy;

	if (!id) {
		SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
			"could not acquire control ID in "
			"sdlpui_create_label()");
		sdlpui_force_quit();
	}
	lp = SDL_malloc(sizeof(*lp));
	caption_copy = SDL_strdup(caption);
	if (!lp || !caption_copy) {
		if (lp) {
			SDL_free(lp);
		}
		if (caption_copy) {
			SDL_free(caption_copy);
		}
		SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
			"out of memory in sdlpui_create_label()");
		sdlpui_force_quit();
	}
	lp->caption = caption_copy;
	lp->halign = halign;
	c->ftb = &label_funcs;
	c->priv = lp;
	c->id = id;
	c->type_code = SDLPUI_CTRL_LABEL;
}


/**
 * Initializes the contents of c to be appropriate for a push button control.
 *
 * \param c points to the control to be initialized.  Must not be NULL.
 * \param caption is the null-terminated UTF-8 string to use as the label.
 * The contents of caption are copied, so the lifetime of what's passed is
 * independent of the lifetime of the control.
 * \param halign specifies how the label should be horizontally aligned within
 * the control's bounds if the control is wider than the label.
 * \param callback is the function to invoke when the button is pressed.  It
 * may be NULL.
 * \param tag is a value the application can use as it wishes to have buttons
 * with the same callback act differently.
 * \param disabled will, if not SDL_FALSE, cause the button to ignore button or
 * keyboard events and be displayed with an altered appearance until the
 * button is reenabled.
 *
 * Note that the bounding rectangle for the control is not set.  The caller
 * should use c->ftb->resize to set that (perhaps in conjunction with
 * c->ftb->query_natural_size) and set c->rect.x and c->rect.y directly to
 * position the control in a dialog.
 */
void sdlpui_create_push_button(struct sdlpui_control *c, const char *caption,
		enum sdlpui_hor_align halign, void (*callback)(
		struct sdlpui_control*, struct sdlpui_dialog*,
		struct sdlpui_window*, enum sdlpui_action_hint), int tag,
		SDL_bool disabled)
{
	Uint32 id = sdlpui_reserve_id();
	struct sdlpui_push_button *pbp;
	char *caption_copy;

	if (!id) {
		SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
			"could not acquire control ID in "
			"sdlpui_create_push_button()");
		sdlpui_force_quit();
	}
	pbp = SDL_malloc(sizeof(*pbp));
	caption_copy = SDL_strdup(caption);
	if (!pbp || !caption_copy) {
		if (pbp) {
			SDL_free(pbp);
		}
		if (caption_copy) {
			SDL_free(caption_copy);
		}
		SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
			"out of memory in sdlpui_create_push_button()");
		sdlpui_force_quit();
	}
	pbp->caption = caption_copy;
	pbp->callback = callback;
	pbp->halign = halign;
	pbp->tag = tag;
	pbp->disabled = (disabled) ? SDL_TRUE : SDL_FALSE;
	c->ftb = &push_button_funcs;
	c->priv = pbp;
	c->id = id;
	c->type_code = SDLPUI_CTRL_PUSH_BUTTON;
}


/**
 * Initializes the contents of c to be appropriate for a scroll bar control.
 *
 * \param c points to the control to be initialized.  Must not be NULL.
 * \param callback is the function to invoke when the value represented by
 * the scroll bar changes.  It may be NULL.  When invoked the callback is passed
 * a pointer to the scroll bar, a pointer to the dialog containing the scroll
 * bar, a pointer to the window containing that dialog, an enum
 * sdlpui_action_hint which indicates the type of event that triggered the
 * callback, and an int that is the current value for the scroll bar.
 * \param tag is a value the application can use as it wishes to have scroll
 * bars with the same callback act differently.
 * \param disabled will, if not SDL_FALSE, cause the scroll bar to ignore
 * button or keyboard events and be displayed with an altered appearance until
 * the scroll bar is reenabled.
 * \param horizontal will, if not SDL_FALSE, cause the scroll bar to be
 * displayed horizontally.  Otherwise, the scroll bar will be displayed
 * vertically.
 * \param reversed will, if not SDL_FALSE, cause the top (if the scroll bar is
 * vertical) or left (if the scroll bar is horizontal) of the scroll bar to
 * correspond to the maximum value.  Otherwise, the bottom (if the scroll bar
 * is vertical) or right (if the scroll bar is horizontal) of the scroll bar
 * corresponds to the maximum value.
 * \param min_value is the minimum allowed for the value that the scroll bar
 * represents.
 * \param max_value is the maximum allowed for the value that the scroll bar
 * represents.  max_value must be greater than or equal to min_value.
 * \param curr_value is the current setting for the value that the scroll bar
 * represents.  curr_value must be greater than or equal to min_value and
 * less than or equal to max_value - slider_size.
 * \param slider_size is one less than the number of values that the slider
 * represents.  It must be less than or equal to max_value - min_value.
 *
 * Note that the bounding rectangle for the control is not set.  The caller
 * should set c->rect.width and c->rect.height (perhaps in conjunction with
 * c->ftb->query_natural_size) and set c->rect.x and c->rect.y directly to
 * position the control in a dialog.
 */
void sdlpui_create_scroll_bar(struct sdlpui_control *c,
		void (*callback)(
			struct sdlpui_control*, struct sdlpui_dialog*,
			struct sdlpui_window*, enum sdlpui_action_hint, int),
		int tag, SDL_bool disabled, SDL_bool horizontal,
		SDL_bool reversed, int curr_value, int min_value, int max_value,
		unsigned int slider_size)
{
	Uint32 id = sdlpui_reserve_id();
	struct sdlpui_scroll_bar *psb;
	unsigned int range, ucurr;

	if (!id) {
		SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
			"could not acquire control ID in "
			"sdlpui_create_scroll_bar()");
		sdlpui_force_quit();
	}
	if (max_value < min_value) {
		SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
			"maximum value, %d, is less than minimum value, %d, in "
			"sdlpui_create_scroll_bar()", max_value, min_value);
		sdlpui_force_quit();
	}
	if (curr_value < min_value) {
		SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
			"value is less than minimum value in "
			"sdlpui_create_scroll_bar()");
		sdlpui_force_quit();
	}
	if (min_value >= 0) {
		range = (unsigned int)(max_value - min_value);
		ucurr = (unsigned int)(curr_value - min_value);
	} else {
		if (max_value <= 0) {
			range = (unsigned int)(1 + max_value - (min_value + 1));
		} else {
			range = 1 + (unsigned int)max_value
				+ (unsigned int)(-(min_value + 1));
		}
		if (curr_value <= 0) {
			ucurr = (unsigned int)(1 + curr_value
				- (min_value + 1));
		} else {
			ucurr = 1 + (unsigned int)curr_value
				+ (unsigned int)(-(min_value + 1));
		}
	}
	if (slider_size > range) {
		SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
			"slider size exceeds the value range in "
			"sdlpui_create_scroll_bar()");
		sdlpui_force_quit();
	}
	if (ucurr > range - slider_size) {
		SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
			"value exceeds the maximum value minus the slider size "
			" in slpui_create_scroll_bar()");
		sdlpui_force_quit();
	}
	psb = SDL_malloc(sizeof(*psb));
	if (!psb) {
		SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
			"out of memory in sdlpui_create_scroll_bar()");
		sdlpui_force_quit();
	}
	psb->callback = callback;
	psb->parentd = 0;
	psb->parentw = 0;
	psb->drag_timer = 0;
	psb->stamp_motion = 0;
	psb->slsz = slider_size;
	psb->range = range;
	psb->curr = ucurr;
	psb->old = ucurr;
	psb->min = min_value;
	psb->max = max_value;
	psb->tag = tag;
	psb->disabled = (disabled) ? SDL_TRUE : SDL_FALSE;
	psb->hor = (horizontal) ? SDL_TRUE : SDL_FALSE;
	psb->reversed = (reversed) ? SDL_TRUE : SDL_FALSE;
	c->ftb = &scroll_bar_funcs;
	c->priv = psb;
	c->id = id;
	c->type_code = SDLPUI_CTRL_SCROLL_BAR;
}


/**
 * Initializes the contents of c to be appropriate for a scrolled list control.
 *
 * \param c points to the control to be initialized.  Must not be NULL.
 * \param renderer is the function to invoke to render one element of the
 * scrolled list.  It may be NULL.  The rectangle argument passed to the
 * function points to the destination for rendering.  There will be a clip
 * rectangle in place to limit what is rendered to the bounds of the scrolled
 * list.  The first integer argument passed to the function is the index,
 * [0, list count - 1], of the element to be rendered.  The second integer
 * argument passed to the function is non-zero if the item is selected and
 * zero if it is not selected.  The last argument passed to the function is
 * the closure argument passed to sdlpui_create_scrolled_list().
 * \param select_cb is the function to invoke when the selection for scrolled
 * list changes.  It may be NULL and then the user can not change the selection
 * with the mouse or keyboard.  The integer argument passed to the function
 * is the index, [0, list count - 1], of the new selection or -1 to indicate
 * no selection.  The last argument passed to the function is the closure
 * argument passed to sdlpui_create_scrolled_list().
 * \param view_cb is the function to invoke when the start of the view port
 * for the scrolled list changes.  It may be NULL.  The integer argument
 * passed to the function in the index, [0, list count - 1], of the new start
 * for the viewport.  The last argument passed to the function is the closure
 * argument passed to sdlpui_create_scrolled_list().
 * \param closure will be passed to the renderer, selection, and view port
 * callbacks.
 * \param tag is a value the application can use as it wishes to have scroll
 * bars with the same callback act differently.
 * \param disabled will, if not SDL_FALSE, cause the scrolled list to ignore
 * button or keyboard events and be displayed with an altered appearance until
 * the scrolled list is reenabled.
 * \param horizontal will, if not SDL_FALSE, cause the scrolled list to be
 * displayed horizontally.  Otherwise, the scrolled list will be displayed
 * vertically.
 * \param count is the number of elements in the list.  It must not be
 * negative.
 * \param ldim is the size, in pixels and in the direction of the list, of
 * the viewport into the list.
 * \param sdim is the natural size, in pixels, for each element of the list
 * in the direction of the list.
 * \param xdim is the natural size, in pixels, for each element of the list
 * in the other direction.
 * \param selection is the current selection for the list or -1 for no
 * current selection.  When not equal to -1, it must be in [0, count - 1].
 *
 * Note that the bounding rectangle for the control is not set to useful
 * values.  The caller should set c->rect.width and c->rect.height (perhaps
 * in conjunction with c->ftb->query_natural_size) and set c->rect.x and
 * c->rect.y directly to position the control in a dialog.
 */
void sdlpui_create_scrolled_list(struct sdlpui_control *c,
		void (*renderer)(
			struct sdlpui_control*, struct sdlpui_dialog*,
			struct sdlpui_window*, SDL_Renderer*, const SDL_Rect*,
			int, SDL_bool, void*),
		void (*select_cb)(struct sdlpui_control*,
			struct sdlpui_dialog*, struct sdlpui_window*,
			enum sdlpui_action_hint, int, void*),
		void (*view_cb)(struct sdlpui_control*,
			struct sdlpui_dialog*, struct sdlpui_window*,
			enum sdlpui_action_hint, int, void*),
		void *closure, int tag, SDL_bool disabled, SDL_bool horizontal,
		int count, int ldim, int sdim, int xdim, int selection)
{
	Uint32 id = sdlpui_reserve_id();
	struct sdlpui_scrolled_list *psl;

	if (!id) {
		SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
			"could not acquire control ID in "
			"sdlpui_create_scrolled_list()");
		sdlpui_force_quit();
	}
	if (count < 0) {
		SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
			"count, %d, is less than zero in "
			"sdlpui_create_scrolled_list()", count);
		sdlpui_force_quit();
	}
	if (selection < -1 || selection >= count) {
		SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
			"selection, %d, is less than -1 or greater than or "
			"equal to the count, %d, in "
			"sdlpui_create_scrolled_list()", selection, count);
		sdlpui_force_quit();
	}
	if (ldim <= 2) {
		SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
			"view port dimension, %d, is less than 3 in "
			"sdlpui_create_scrolled_list()", ldim);
		sdlpui_force_quit();
	}
	if (sdim <= 0 || xdim <= 0) {
		SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
			"element dimensions, %d x %d, take up no space in "
			"sdlpui_create_scrolled_list()", sdim, xdim);
		sdlpui_force_quit();
	}
	psl = SDL_malloc(sizeof(*psl));
	if (!psl) {
		SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
			"out of memory in sdlpui_create_scrolled_list()");
		sdlpui_force_quit();
	}
	psl->render_cb = renderer;
	psl->select_cb = select_cb;
	psl->view_cb = view_cb;
	psl->closure = closure;
	psl->tag = tag;
	psl->count = count;
	psl->ldim = ldim;
	/* Add two to leave space to indicate when an element has focus. */
	psl->sdim = sdim + 2;
	psl->xdim = xdim + 2;
	psl->ivis = 0;
	psl->selection = selection;
	psl->disabled = (disabled) ? SDL_TRUE : SDL_FALSE;
	psl->hor = (horizontal) ? SDL_TRUE : SDL_FALSE;
	c->ftb = &scrolled_list_funcs;
	c->priv = psl;
	/*
	 * Set so queries about the number of visible elements can be done
	 * reliably even before the caller first resizes the control.
	 */
	c->rect.h = 0;
	c->rect.w = 0;
	c->id = id;
	c->type_code = SDLPUI_CTRL_SCROLLED_LIST;
}


/**
 * Initializes the contents of c to be appropriate for a menu button control.
 *
 * \param c points to the control to be initialized.  Must not be NULL.
 * \param caption is the null-terminated UTF-8 string to use as the label.
 * The contents of caption are copied, so the lifetime of what's passed is
 * independent of the lifetime of the control.
 * \param halign specifies how the label should be horizontally aligned within
 * the control's bounds if the control is wider than the label.
 * \param callback is the function to invoke when the button is pressed.  It
 * may be NULL.
 * \param tag is a value the application can use as it wishes to have buttons
 * with the same callback act differently.
 * \param disabled will, if not SDL_FALSE, cause the button to ignore button or
 * keyboard events and be displayed with an altered appearance until the
 * button is reenabled.
 *
 * Note that the bounding rectangle for the control is not set.  The caller
 * should use c->ftb->resize to set that (perhaps in conjunction with
 * c->ftb->query_natural_size) and set c->rect.x and c->rect.y directly to
 * position the control in a dialog.
 */
void sdlpui_create_menu_button(struct sdlpui_control *c, const char *caption,
		enum sdlpui_hor_align halign, void (*callback)(
		struct sdlpui_control*, struct sdlpui_dialog*,
		struct sdlpui_window *w, enum sdlpui_action_hint), int tag,
		SDL_bool disabled)
{
	Uint32 id = sdlpui_reserve_id();
	struct sdlpui_menu_button *mbp;
	char *caption_copy;

	if (!id) {
		SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
			"could not acquire control ID in "
			"sdlpui_create_menu_button()");
		sdlpui_force_quit();
	}
	mbp = SDL_malloc(sizeof(*mbp));
	caption_copy = SDL_strdup(caption);
	if (!mbp || !caption_copy) {
		if (mbp) {
			SDL_free(mbp);
		}
		if (caption_copy) {
			SDL_free(caption_copy);
		}
		SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
			"out of memory in sdlpui_create_menu_button()");
		sdlpui_force_quit();
	}
	mbp->caption = caption_copy;
	mbp->callback = callback;
	mbp->halign = halign;
	mbp->tag = tag;
	mbp->disabled = (disabled) ? SDL_TRUE : SDL_FALSE;
	mbp->subtype_code = SDLPUI_MB_NONE;
	c->ftb = &menu_button_funcs;
	c->priv = mbp;
	c->id = id;
	c->type_code = SDLPUI_CTRL_MENU_BUTTON;
}


/**
 * Initializes the contents of c to be appropriate for a menu indicator control.
 *
 * \param c points to the control to be initialized.  Must not be NULL.
 * \param caption is the null-terminated UTF-8 string to use as the label.
 * The contents of caption are copied, so the lifetime of what's passed is
 * independent of the lifetime of the control.
 * \param halign specifies how the label should be horizontally aligned within
 * the control's bounds if the control is wider than the label.
 * \param tag is a value the application can use as it wishes to have otherwise
 * similar indicators act differently.
 * \param curr_value sets the initial state of the indicator.  If curr_value
 * is not SDL_FALSE, the indicator starts out on.  If curr_value is SDL_FALSE,
 * the indicator starts out off.
 *
 * Note that the bounding rectangle for the control is not set.  The caller
 * should use c->ftb->resize to set that (perhaps in conjunction with
 * c->ftb->query_natural_size) and set c->rect.x and c->rect.y directly to
 * position the control in a dialog.
 */
void sdlpui_create_menu_indicator(struct sdlpui_control *c, const char *caption,
		enum sdlpui_hor_align halign, int tag, SDL_bool curr_value)
{
	Uint32 id = sdlpui_reserve_id();
	struct sdlpui_menu_button *mbp;
	char *caption_copy;

	if (!id) {
		SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
			"could not acquire control ID in "
			"sdlpui_create_menu_indicator()");
		sdlpui_force_quit();
	}
	mbp = SDL_malloc(sizeof(*mbp));
	caption_copy = SDL_strdup(caption);
	if (!mbp || !caption_copy) {
		if (mbp) {
			SDL_free(mbp);
		}
		if (caption_copy) {
			SDL_free(caption_copy);
		}
		SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
			"out of memory in sdlpui_create_menu_indicator()");
		sdlpui_force_quit();
	}
	mbp->caption = caption_copy;
	mbp->callback = NULL;
	mbp->halign = halign;
	mbp->tag = tag;
	mbp->disabled = SDL_FALSE;
	mbp->subtype_code = SDLPUI_MB_INDICATOR;
	mbp->v.toggled = (curr_value) ? SDL_TRUE : SDL_FALSE;
	c->ftb = &menu_button_funcs;
	c->priv = mbp;
	c->id = id;
	c->type_code = SDLPUI_CTRL_MENU_BUTTON;
}


/**
 * Initializes the contents of c to be appropriate for a menu button
 * controlling an integer parameter limited to a fixed range.
 *
 * \param c points to the control to be initialized.  Must not be NULL.
 * \param caption is the null-terminated UTF-8 string to use as the label.
 * The contents of caption are copied, so the lifetime of what's passed is
 * independent of the lifetime of the control.
 * \param halign specifies how the label should be horizontally aligned within
 * the control's bounds if the control is wider than the label.
 * \param callback is the function to invoke when the value associated with
 * button changes due to a user interface event.  It may be NULL.
 * \param tag is a value the application can use as it wishes to have buttons
 * with the same callback act differently.
 * \param disabled will, if not SDL_FALSE, cause the button to ignore button or
 * keyboard events and be displayed with an altered appearance until the
 * button is reenabled.
 * \param curr_value is the current value for the integer associated with the
 * button.  It must be greater than or equal to min_value and less than or
 * equal to max_value.
 * \param min_value is the minimum value for the integer associated with the
 * button.
 * \param max_value is the maximum value for the integer associated with the
 * button.  max_value must be greater than or equal to min_value.
 *
 * Note that the bounding rectangle for the control is not set.  The caller
 * should use c->ftb->resize to set that (perhaps in conjunction with
 * c->ftb->query_natural_size) and set c->rect.x and c->rect.y directly to
 * position the control in a dialog.
 */
void sdlpui_create_menu_ranged_int(struct sdlpui_control *c,
		const char *caption, enum sdlpui_hor_align halign,
		void (*callback)(struct sdlpui_control*, struct sdlpui_dialog*,
		struct sdlpui_window*, enum sdlpui_action_hint), int tag,
		SDL_bool disabled, int curr_value, int min_value, int max_value)
{
	Uint32 id;
	struct sdlpui_menu_button *mbp;
	char *caption_copy;

	if (max_value < min_value) {
		SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
			"maximum value is less than the minimum value for "
			"sdlpui_create_menu_ranged_int()");
		sdlpui_force_quit();
	}
	if (curr_value < min_value || curr_value > max_value) {
		SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
			"current value is not between the minimum and "
			"maximum value for sdlpui_create_menu_ranged_int()");
		sdlpui_force_quit();
	}
	id = sdlpui_reserve_id();
	if (!id) {
		SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
			"could not acquire control ID in "
			"sdlpui_create_menu_ranged_int()");
		sdlpui_force_quit();
	}
	mbp = SDL_malloc(sizeof(*mbp));
	caption_copy = SDL_strdup(caption);
	if (!mbp || !caption_copy) {
		if (mbp) {
			SDL_free(mbp);
		}
		if (caption_copy) {
			SDL_free(caption_copy);
		}
		SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
			"out of memory in sdlpui_create_menu_ranged_int()");
		sdlpui_force_quit();
	}
	mbp->caption = caption_copy;
	mbp->callback = callback;
	mbp->halign = halign;
	mbp->tag = tag;
	mbp->disabled = (disabled) ? SDL_TRUE : SDL_FALSE;
	mbp->subtype_code = SDLPUI_MB_RANGED_INT;
	mbp->v.ranged_int.expanded_caption = NULL;
	mbp->v.ranged_int.min = min_value;
	mbp->v.ranged_int.max = max_value;
	mbp->v.ranged_int.curr = curr_value;
	mbp->v.ranged_int.old = curr_value;
	c->ftb = &menu_button_funcs;
	c->priv = mbp;
	c->id = id;
	c->type_code = SDLPUI_CTRL_MENU_BUTTON;
}


/**
 * Initializes the contents of c to be appropriate for a toggleable control
 * in a menu.
 *
 * \param c points to the control to be initialized.  Must not be NULL.
 * \param caption is the null-terminated UTF-8 string to use as the label.
 * The contents of caption are copied, so the lifetime of what's passed is
 * independent of the lifetime of the control.
 * \param halign specifies how the label should be horizontally aligned within
 * the control's bounds if the control is wider than the label.
 * \param callback is the function to invoke when the button is pressed.  It
 * may be NULL.
 * \param tag is a value the application can use as it wishes to have buttons
 * with the same callback act differently.
 * \param disabled will, if not SDL_FALSE, cause the button to ignore button or
 * keyboard events and be displayed with an altered appearance until the
 * button is reenabled.
 * \param curr_value is whether the toggle is currently on.
 *
 * Note that the bounding rectangle for the control is not set.  The caller
 * should use c->ftb->resize to set that (perhaps in conjunction with
 * c->ftb->query_natural_size) and set c->rect.x and c->rect.y directly to
 * position the control in a dialog.
 */
void sdlpui_create_menu_toggle(struct sdlpui_control *c, const char *caption,
		enum sdlpui_hor_align halign, void (*callback)(
		struct sdlpui_control*, struct sdlpui_dialog*,
		struct sdlpui_window*, enum sdlpui_action_hint hint), int tag,
		SDL_bool disabled, SDL_bool curr_value)
{
	Uint32 id = sdlpui_reserve_id();
	struct sdlpui_menu_button *mbp;
	char *caption_copy;

	if (!id) {
		SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
			"could not acquire control ID in "
			"sdlpui_create_menu_toggle()");
		sdlpui_force_quit();
	}
	mbp = SDL_malloc(sizeof(*mbp));
	caption_copy = SDL_strdup(caption);
	if (!mbp || !caption_copy) {
		if (mbp) {
			SDL_free(mbp);
		}
		if (caption_copy) {
			SDL_free(caption_copy);
		}
		SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
			"out of memory in sdlpui_create_menu_toggle()");
		sdlpui_force_quit();
	}
	mbp->caption = caption_copy;
	mbp->callback = callback;
	mbp->halign = halign;
	mbp->tag = tag;
	mbp->disabled = (disabled) ? SDL_TRUE : SDL_FALSE;
	mbp->subtype_code = SDLPUI_MB_TOGGLE;
	mbp->v.toggled = (curr_value) ? SDL_TRUE : SDL_FALSE;
	c->ftb = &menu_button_funcs;
	c->priv = mbp;
	c->id = id;
	c->type_code = SDLPUI_CTRL_MENU_BUTTON;
}


/**
 * Initializes the contents of c to be appropriate for a menu button that
 * leads to a nested menu.
 *
 * \param c points to the control to be initialized.  Must not be NULL.
 * \param caption is the null-terminated UTF-8 string to use as the label.
 * The contents of caption are copied, so the lifetime of what's passed is
 * independent of the lifetime of the control.
 * \param halign specifies how the label should be horizontally aligned within
 * the control's bounds if the control is wider than the label.
 * \param creator is the function to invoke to create the nested menu.  It must
 * not be NULL.  It takes five arguments:  a pointer to the parent control for
 * menu, a pointer to the parent dialog for that control, a pointer to the
 * window containing that dialog and control, the x coordinate (relative to
 * the window) for the upper right corner of the nested menu, and the y
 * coordinate (relative to the window) for the upper rgith corner of the
 * nested menu.
 * \param placement specifies how the nested menu will be placed relative to
 * the menu button.
 * \param tag is a value the application can use as it wishes to have otherwise
 * similar buttons act differently.
 * \param disabled will, if not SDL_FALSE, cause the button to ignore button or
 * keyboard events and be displayed with an altered appearance until the
 * button is reenabled.
 *
 * Note that the bounding rectangle for the control is not set.  The caller
 * should use c->ftb->resize to set that (perhaps in conjunction with
 * c->ftb->query_natural_size) and set c->rect.x and c->rect.y directly to
 * position the control in a dialog.
 */
void sdlpui_create_submenu_button(struct sdlpui_control *c, const char *caption,
		enum sdlpui_hor_align halign, struct sdlpui_dialog *(*creator)(
		struct sdlpui_control*, struct sdlpui_dialog*,
		struct sdlpui_window*, int ul_x_win, int ul_y_win),
		enum sdlpui_child_menu_placement placement, int tag,
		SDL_bool disabled)
{
	Uint32 id = sdlpui_reserve_id();
	struct sdlpui_menu_button *mbp;
	char *caption_copy;

	if (!id) {
		SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
			"could not acquire control ID in "
			"sdlpui_create_submenu_button()");
		sdlpui_force_quit();
	}
	mbp = SDL_malloc(sizeof(*mbp));
	caption_copy = SDL_strdup(caption);
	if (!mbp || !caption_copy) {
		if (mbp) {
			SDL_free(mbp);
		}
		if (caption_copy) {
			SDL_free(caption_copy);
		}
		SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
			"out of memory in sdlpui_create_submenu_button()");
		sdlpui_force_quit();
	}
	mbp->caption = caption_copy;
	mbp->callback = NULL;
	mbp->halign = halign;
	mbp->tag = tag;
	mbp->disabled = (disabled) ? SDL_TRUE : SDL_FALSE;
	mbp->subtype_code = SDLPUI_MB_SUBMENU;
	mbp->v.submenu.creator = creator;
	mbp->v.submenu.child = NULL;
	mbp->v.submenu.placement = placement;
	c->ftb = &menu_button_funcs;
	c->priv = mbp;
	c->id = id;
	c->type_code = SDLPUI_CTRL_MENU_BUTTON;
}


/**
 * Help a control implement the get_values hook.
 *
 * \param vals holds which values are relevant for the control.  If a value,
 * x, is relevant, vals.x.set should be non-zero and vals.x.val should hold the
 * control's current setting for that value.  If a value, x, is not relevant,
 * vals->x.set should be zero.  vals->x.val is not used in that case.  The
 * stereotypical way to prepare the contents of *vals prior to calling this
 * function is to use SDL_zero() to zero out the entire structure and then set
 * the val and set fields of the members that are relevant for the control.
 * \param vp is the variable argument list passed to the get_values hook.
 * \return the number of assignments made.
 */
int sdlpui_help_get_values(const struct sdlpui_values *vals, va_list vp)
{
	int count = 0;

	while (1) {
		int code = va_arg(vp, int);
		int *ptr;
		unsigned int *uptr;

		if (code == SDLPUI_VC_NULL) {
			return count;
		}
		switch (code) {
		case SDLPUI_VC_COUNT:
			ptr = va_arg(vp, int*);
			if (vals->count.set) {
				*ptr = vals->count.val;
				++count;
			}
			break;

		case SDLPUI_VC_MAXIMUM:
			ptr = va_arg(vp, int*);
			if (vals->maximum.set) {
				*ptr = vals->maximum.val;
				++count;
			}
			break;

		case SDLPUI_VC_MINIMUM:
			ptr = va_arg(vp, int*);
			if (vals->minimum.set) {
				*ptr = vals->minimum.val;
				++count;
			}
			break;

		case SDLPUI_VC_SELECTION:
			ptr = va_arg(vp, int*);
			if (vals->selection.set) {
				*ptr = vals->selection.val;
				++count;
			}
			break;

		case SDLPUI_VC_SLIDER_SIZE:
			uptr = va_arg(vp, unsigned int*);
			if (vals->slider_size.set) {
				*uptr = vals->slider_size.val;
				++count;
			}
			break;

		case SDLPUI_VC_VALUE:
			ptr = va_arg(vp, int*);
			if (vals->value.set) {
				*ptr = vals->value.val;
				++count;
			}
			break;

		case SDLPUI_VC_VIEW_COUNT:
			ptr = va_arg(vp, int*);
			if (vals->view_count.set) {
				*ptr = vals->view_count.val;
				++count;
			}
			break;

		case SDLPUI_VC_VIEW_START:
			ptr = va_arg(vp, int*);
			if (vals->view_start.set) {
				*ptr = vals->view_start.val;
				++count;
			}
			break;

		default:
			SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
				"sdlpui_help_get_values(): invalid type "
				"of value, %d, requested", code);
			sdlpui_force_quit();
			break;
		}
	}
	return count;
}


/**
 * Help a control implement the change_values hook.
 *
 * \param vals should, at entry, have the set field equal to zero for any
 * member that the control does not allow to be changed and equal to a
 * non-zero value (use something different than one if you want to tell what
 * is modified in this function).  The contents of the val field at entry will
 * not be used.  At exit, the set field for a member changed by the variable
 * argument list will be one, and the val field for that member will hold the
 * value extracted from the variable argument list for that member.  The set
 * and val fields for other members will remain unchanged between entry and
 * exit.  The stereotypical way to prepare the contents of *vals prior to
 * calling this function is to use SDL_zero() to zero out the entire structure
 * and then set the val and set fields of the members that can be modified
 * Set the val field for such a member to its current value, and the set field
 * to -1.
 * \param vp is the variable argument list passed to the change_values hook.
 * \return SDL_FALSE if vp only changed values the control allows to be changed.
 * Otherwise, return SDL_TRUE.
 */
SDL_bool sdlpui_help_set_values(struct sdlpui_values *vals, va_list vp)
{
	SDL_bool any_bad = SDL_FALSE;

	while (1) {
		int code = va_arg(vp, int), val;
		unsigned int uval;

		if (code == SDLPUI_VC_NULL) {
			break;
		}
		switch (code) {
		case SDLPUI_VC_COUNT:
			val = va_arg(vp, int);
			if (vals->count.set) {
				vals->count.val = val;
				vals->count.set = 1;
			} else {
				any_bad = SDL_TRUE;
			}
			break;

		case SDLPUI_VC_MAXIMUM:
			val = va_arg(vp, int);
			if (vals->maximum.set) {
				vals->maximum.val = val;
				vals->maximum.set = 1;
			} else {
				any_bad = SDL_TRUE;
			}
			break;

		case SDLPUI_VC_MINIMUM:
			val = va_arg(vp, int);
			if (vals->minimum.set) {
				vals->minimum.val = val;
				vals->minimum.set = 1;
			} else {
				any_bad = SDL_TRUE;
			}
			break;

		case SDLPUI_VC_SELECTION:
			val = va_arg(vp, int);
			if (vals->selection.set) {
				vals->selection.val = val;
				vals->selection.set = 1;
			} else {
				any_bad = SDL_TRUE;
			}
			break;

		case SDLPUI_VC_SLIDER_SIZE:
			uval = va_arg(vp, unsigned int);
			if (vals->slider_size.set) {
				vals->slider_size.val = uval;
				vals->slider_size.set = 1;
			} else {
				any_bad = SDL_TRUE;
			}
			break;

		case SDLPUI_VC_VALUE:
			val = va_arg(vp, int);
			if (vals->value.set) {
				vals->value.val = val;
				vals->value.set = 1;
			} else {
				any_bad = SDL_TRUE;
			}
			break;

		case SDLPUI_VC_VIEW_START:
			val = va_arg(vp, int);
			if (vals->view_start.set) {
				vals->view_start.val = val;
				vals->view_start.set = 1;
			} else {
				any_bad = SDL_TRUE;
			}
			break;

		default:
			SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION,
				"sdlpui_help_set_values():  invalid type, %d,"
				"of value modified", code);
			sdlpui_force_quit();
			any_bad = SDL_TRUE;
			break;
		}
	}
	return any_bad;
}
