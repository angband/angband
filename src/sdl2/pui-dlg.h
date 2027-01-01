/**
 * \file sdl2/pui-dlg.h
 * \brief Declare the interface for menus and dialogs created by the primitive
 * UI toolkit for SDL2.
 */
#ifndef INCLUDED_SDL2_SDLPUI_DIALOG_H
#define INCLUDED_SDL2_SDLPUI_DIALOG_H

#include "pui-ctrl.h"

struct sdlpui_panel;
struct sdlpui_dialog;
struct sdlpui_window;

/**
 * Set out predefined values for the type_code field of struct sdlpui_dialog.
 * These are initialized by sdlpui_init().  For custom dialogs, you can get
 * a code with sdlpui_register_code().
 */
extern Uint32 SDLPUI_DIALOG_SIMPLE_MENU;
extern Uint32 SDLPUI_DIALOG_SIMPLE_INFO;

/** Set out possible flags that can be set for buttons in a simple menu. */
enum sdlpui_menu_flags {
	SDLPUI_MFLG_NONE = 0,
	/**
	 * When the menu is bigger than needed for the buttons, the button
	 * prefers to have its position stack from the end of the menu.
	 */
	SDLPUI_MFLG_END_GRAVITY = 1,
	/**
	 * If the menu is smaller than its natural size, this button can be
	 * hidden.
	 */
	SDLPUI_MFLG_CAN_HIDE = 2,
};


/** Holds a function table to be used for a class of dialogs. */
struct sdlpui_dialog_funcs {
	/**
	 * Respond to a key event.  Return SDL_TRUE if the event was handled
	 * and should not be passed on to another handler.  Otherwise, return
	 * SDL_FALSE.  Can be NULL if the dialog and the controls it contains
	 * do not do anything with a key event and want the window to handle it.
	 */
	SDL_bool (*handle_key)(struct sdlpui_dialog *d,
		struct sdlpui_window *w, const SDL_KeyboardEvent *e);
	/**
	 * Respond to a text input event.  Return SDL_TRUE if the event was
	 * handled and should not be passed on to another handler.  Otherwise,
	 * return SDL_FALSE.  Can be NULL if the dialog and the controls it
	 * contains do not do anything with a text input event and want the
	 * window to handle it.
	 */
	SDL_bool (*handle_textin)(struct sdlpui_dialog *d,
		struct sdlpui_window *w, const SDL_TextInputEvent *e);
	/**
	 * Respond to a text edit event.  Return SDL_TRUE if the event was
	 * handled and should not be passed on to another handler.  Otherwise,
	 * return SDL_FALSE.  Can be NULL if the dialog and the controls it
	 * contains do not do anything with a text edit event and want the
	 * window to handle it.
	 */
	SDL_bool (*handle_textedit)(struct sdlpui_dialog *d,
		struct sdlpui_window *w, const SDL_TextEditingEvent *e);
	/**
	 * Respond to a mouse button event.  Return SDL_TRUE if the event was
	 * handled and should not be passed on to another handler.  Otherwise,
	 * return SDL_FALSE.  Can be NULL if the dialog and the controls it
	 * contains do not do anything with a mouse button event and want the
	 * window to handle it.
	 */
	SDL_bool (*handle_mouseclick)(struct sdlpui_dialog *d,
		struct sdlpui_window *w, const SDL_MouseButtonEvent *e);
	/**
	 * Respond to a mouse motion event.  Return SDL_TRUE if the event was
	 * handled and should not be passed on to another handler.  Otherwise,
	 * return SDL_FALSE.  Can be NULL if the dialog and the controls it
	 * contains do not do anything with a mouse motion event and want the
	 * window to handle it.
	 */
	SDL_bool (*handle_mousemove)(struct sdlpui_dialog *d,
		struct sdlpui_window *w, const SDL_MouseMotionEvent *e);
	/**
	 * Respond to a mouse wheel event.  Return SDL_TRUE if the event was
	 * handled and should not be passed on to another handler.  Otherwise,
	 * return SDL_FALSE.  Can be NULL if the dialog and the controls it
	 * contains do not do anything with a mouse wheel event and want the
	 * window to handle it.
	 */
	SDL_bool (*handle_mousewheel)(struct sdlpui_dialog *d,
		struct sdlpui_window *w, const SDL_MouseWheelEvent *e);
	/**
	 * Respond to the mouse focus being taken by another dialog.  May not
	 * be NULL.  new_c is the control taking focus; it may be NULL.  new_ind
	 * is the zero-based index of the component in new_c taking focus; it
	 * is ignored if new_c is NULL.  new_d is the dialog taking focus; it
	 * may be NULL.
	 */
	void (*handle_loses_mouse)(struct sdlpui_dialog *d,
		struct sdlpui_window *w, struct sdlpui_control *new_c,
		int new_ind, struct sdlpui_dialog *new_d);
	/**
	 * Respond to the key focus being taken by another dialog.  May not be
	 * NULL.  new_c is the control taking focus; it may be NULL.  new_ind
	 * is the zero-based index of the component in new_c taking focus; it
	 * is ignored if new_c is NULL.  new_d is the dialog taking focus; it
	 * may be NULL.
	 */
	void (*handle_loses_key)(struct sdlpui_dialog *d,
		struct sdlpui_window *w, struct sdlpui_control *new_c,
		int new_ind, struct sdlpui_dialog *new_d);
	/**
	 * Respond to the mouse leaving the containing window if the dialog
	 * had mouse focus when that happened.  May not be NULL.  Only for
	 * use by the routines in pui_foc.h.
	 */
	void (*handle_window_loses_mouse)(struct sdlpui_dialog *d,
		struct sdlpui_window *w);
	/**
	 * Respond to the containing window losing key focus if the dialog
	 * had key focus when that happened.  May not be NULL.  Only for
	 * use by the routines in pui_foc.h.
	 */
	void (*handle_window_loses_key)(struct sdlpui_dialog *d,
		struct sdlpui_window *w);
	/**
	 * Redraw for the current state of the dialog/menu.  Can be NULL,
	 * but then the dialog is not redrawn by standard event handling.
	 */
	void (*render)(struct sdlpui_dialog *d, struct sdlpui_window *w);
	/** Do the default action for a dialog or menu.  Can be NULL. */
	void (*respond_default)(struct sdlpui_dialog *d,
		struct sdlpui_window *w);
	/**
	 * Go to the dialog's primary (or first) control that can accept
	 * focus and give it key focus.  Return a pointer to that control or
	 * NULL if there is no such control.  May be NULL if there is nothing
	 * in the dialog that can accept focus.
	 */
	struct sdlpui_control* (*goto_first_control)(struct sdlpui_dialog *d,
		struct sdlpui_window *w);
	/**
	 * If forward is not SDL_FALSE, go to the dialog's next (with wrap
	 * around) control after c that can accept focus.  If forward is
	 * SDL_FALSE, go to the dialog's previous (with wrap around) control
	 * before c that can accept focus.  May be NULL if the dialog never
	 * accepts focus (goto_first_control is NULL or never switches focus
	 * to a control in the dialog and find_control_containing is NULL
	 * or always returns NULL) or if it only has one, simple, control
	 * that can accept focus.
	 */
	void (*step_control)(struct sdlpui_dialog *d, struct sdlpui_window *w,
		struct sdlpui_control *c, SDL_bool forward);
	/**
	 * Find the dialog's control that's willing to accept focus and
	 * contains the given coordinate, relative to the window.  If no
	 * control is found or the control is simple, set *comp_ind to zero.
	 * If the control is compound, set *comp_ind to the zero-based index
	 * of the component in the control that accepts focus.  May be NULL:
	 * then mouse motion will never cause the dialog to accept focus.
	 */
	struct sdlpui_control *(*find_control_containing)(
		struct sdlpui_dialog *d, struct sdlpui_window *w, Sint32 x,
		Sint32 y, int *comp_ind);
	/**
	 * Return the parent for a dialog.  May be NULL for a dialog that is
	 * never a child of another.
	 */
	struct sdlpui_dialog *(*get_parent)(struct sdlpui_dialog *d);
	/**
	 * Return the number of active child dialogs.  May be NULL for a
	 * dialog that never has child dialogs.
	 */
	int (*get_child_dialog_count)(const struct sdlpui_dialog *d);
	/**
	 * Return the child at the given index or NULL if no such child exists.
	 * May be NULL for a dialog that never has child dialogs.
	 */
	struct sdlpui_dialog *(*get_child_dialog_by_index)(
		struct sdlpui_dialog *d, int ind);
	/**
	 * Add a child dialog.  Returns the zero-based index of the child if
	 * successful.  Otherwise returns -1.  May be NULL for a dialog that
	 * never has child dialogs.
	 */
	int (*add_child_dialog)(struct sdlpui_dialog *d,
		struct sdlpui_dialog *child);
	/**
	 * Remove a child dialog.  May be NULL for a dialog that never has
	 * child dialogs.  Return SDL_TRUE if child was among the children of
	 * d; otherwise returns SDL_FALSE.
	 */
	SDL_bool (*remove_child_dialog)(struct sdlpui_dialog *d,
		struct sdlpui_dialog *child);
	/**
	 * For a nested menu, get the parent control for the menu.  May be
	 * NULL for a dialog that is not a nested menu.
	 */
	struct sdlpui_control *(*get_parent_ctrl)(struct sdlpui_dialog *d);
	/**
	 * Resize the dialog so it has the given dimensions.  May be NULL
	 * if resizing the dialog is as simple as setting d->rect.w and
	 * d->rect.h to the desired dimensions.  The caller will set
	 * d->rect.x and d->rect.y, and this function must not modify them.
	 */
	void (*resize)(struct sdlpui_dialog *d, struct sdlpui_window *w,
		int width, int height);
	/** Get the natural size for the dialog.  May not be NULL. */
	void (*query_natural_size)(struct sdlpui_dialog *d,
		struct sdlpui_window *w, int *width, int *height);
	/**
	 * Get the minimum size for the dialog.  May be NULL:  the caller
	 * will assume the minimum size is the natural size.
	 */
	void (*query_minimum_size)(struct sdlpui_dialog *d,
		struct sdlpui_window *w, int *width, int *height);
	/**
	 * Reassign IDs for the dialog and the controls it contains so the
	 * first is start and the rest follow consecutively from there.
	 * Return the number of IDs reassigned if successful.  Otherwise,
	 * return zero.  May not be NULL.
	 */
	Uint32 (*reassign_ids)(struct sdlpui_dialog *d, Uint32 start);
	/**
	 * Handle releasing resources for the private data, if any.  May
	 * be NULL to have no special cleanup done.
	 */
	void (*cleanup)(struct sdlpui_dialog *d);
};


/** Represents a menu or dialog displayed on top of a window. */
struct sdlpui_dialog {
	const struct sdlpui_dialog_funcs *ftb;
	/**
	 * Called with up not SDL_FALSE when popping the dialog up.  Called
	 * with up set to SDL_FALSE when popping the dialog down.
	 */
	void (*pop_callback)(struct sdlpui_dialog *d, struct sdlpui_window *w,
		SDL_bool up);
	/**
	 * If not NULL, used by a controlling application to recreate
	 * textures in response to a SDL_RENDER_TARGETS_RESET (all set to
	 * SDL_FALSE to request that all non-static textures be recreated) or
	 * SDL_RENDER_DEVICE_RESET (all not SDL_FALSE to request all textures
	 * be recreated) event.
	 */
	void (*recreate_textures_callback)(struct sdlpui_dialog *d,
		struct sdlpui_window *w, SDL_bool all);
	/**
	 * Managed by the containing window so it can keep a stack of its
	 * menus and dialogs.
	 */
	struct sdlpui_dialog *next, *prev;
	/**
	 * Managed by sdlpui_register_dialog() and sdlpui_unregister_dialog()
	 * to use when reassigning IDs.
	 */
	struct sdlpui_dialog *next_r, *prev_r;
	/**
	 * Holds the rendered contents of the dialog/menu.  May be NULL to
	 * directly render to the window's backing buffer.
	 */
	SDL_Texture *texture;
	/** Holds menu/dialog-specific data. */
	void *priv;
	/**
	 * Holds the position, relative to the window's upper left corner,
	 * and size of the dialog/menu.
	 */
	SDL_Rect rect;
	/**
	 * Holds a number from sdlpui_reserve_id() to use in identity checks.
	 */
	Uint32 id;
	/** Allow for a check before casting priv to another type. */
	Uint32 type_code;
	/**
	 * Allow for different behavior for different dialogs with the same
	 * callback.
	 */
	int tag;
	/**
	 * If not SDL_FALSE, the dialog/menu is pinned and should not be
	 * automatically removed when popping down itself or a child.
	 */
	SDL_bool pinned;
	/**
	 * Access with sdlpui_dialog_mark_for_redraw() or
	 * sdlpui_dialog_should_redraw().  If its value is equal to SDL_TRUE,
	 * what is shown on the screen or stored in the dialog's texture is
	 * out of date with the dialog's current state.
	 */
	SDL_atomic_t dirty;
};


/**
 * Holds the private data for a sdlpui_dialog used to represent a simple menu
 * (either a standalone popup menu, a vertical menu pane that's part of a
 * system of nested menus, or a horizontal menu bar).  The corresponding
 * type_code value is SDLPUI_DIALOG_SIMPLE_MENU.
 */
struct sdlpui_simple_menu {
	struct sdlpui_dialog *parent;
	struct sdlpui_dialog *children[3];
					/**< Normally have at most two children,
						one with key focus and one with
						mouse focus.  Allow for a third
						as a new child is popped up
						but the old one remains until
						focus changes.  NULLs are
						packed tightly at the end to
						indicate unused children. */
	struct sdlpui_control *parent_ctrl;
	struct sdlpui_control *controls;
					/**< flat array of the menu buttons */
	struct sdlpui_control **v_ctrls;
					/**< flat array referring to the subset
						of buttons that are visible */
	int *control_flags;		/**< flat array of flags
						(SDLPUI_MFLG_END_GRAVITY and
						SDLPUI_MFLG_CAN_HIDE) for each
						button */
	int size, number, n_vis;	/**< allocated number of buttons for
						controls, a_ctrls, and
						control_flags; the number of
						buttons in controls and
						control_flags; the number of
						buttons in v_ctrls */
	SDL_bool vertical;
	SDL_bool border;		/**< is it rendered with a border */
};


/**
 * Holds the private data for a sdlpui_dialog used to a dialog with zero or
 * more labels or images and a button that dismisses the dialog.  The
 * corresponding type_code value is SDLPUI_DIALOG_SIMPLE_INFO.
 */
struct sdlpui_simple_info {
	struct sdlpui_control *labels;	/**< flat array of controls like labels
						or images that don't accept
						focus */
	struct sdlpui_control button;	/**< single button to dismiss the
						dialog */
	int size, number;		/**< allocated number of controls for
						labels; the number of
						controls in labels */
};


/** Holds a function table to be used for a class of panels. */
struct sdlpui_panel_funcs {
	/**
	 * Render the panel.  Can be NULL, but then the panel will be
	 * invisible.  Must not affect parts of the screen outside of the
	 * bounds of p->rect.  Can assume the renderer's target has been set
	 * to d->texture.  If it modifies the renderer's target, it must
	 * restore it to d->texture before returning.  Can not assume
	 * anything about the drawing color in the renderer and does not
	 * need to restore the prior drawing color before returning.  Can
	 * assume that the blending mode in the renderer is SDL_BLENDMODE_NONE.
	 * Must restore the blending mode to SDL_BLENDMODE_NONE before
	 * returning.  If it changes the clipping rectangle, scale, integer
	 * scale, logical size, or viewport in the renderer, must restore
	 * the prior state before returning.  Must not alter the VSync of the
	 * renderer.
	 */
	void (*render)(struct sdlpui_panel *p, struct sdlpui_dialog *d,
		struct sdlpui_window *w, SDL_Renderer *r);
	/**
	 * Go to the panel's primary (or first) control that can accept focus
	 * and give it key focus.  Returns a pointer to the control that got
	 * focus or NULL if there is no such control.  May be NULL if there
	 * is nothing in the panel that can accept focus.
	 */
	struct sdlpui_control *(*goto_first_control)(struct sdlpui_panel *p,
		struct sdlpui_dialog *d, struct sdlpui_window *w);
	/**
	 * Go to the panel's last control that can accept foocus and give it
	 * key focus.  Returns a pointer to the control that got focus or NULL
	 * if there is no such control.  May be NULL if there is no control
	 * or only one control that can accept focus.
	 */
	struct sdlpui_control *(*goto_last_control)(struct sdlpui_panel *p,
		struct sdlpui_dialog *d, struct sdlpui_window *w);
	/**
	 * If forward is not SDL_FALSE, go to the panel's next (no wrap around)
	 * control after c that can accept focus.  If forward is SDL_FALSE, go
	 * to the panel's previous (no wrap around) control before c that can
	 * accept focus.  Returns NULL if there is no such control.  May be
	 * NULL if the panel never accepts focus (goto_first_control is NULL
	 * or never switches focus to a control in the panel and
	 * find_control_containing is NULL or always returns NULL) or if it
	 * only has one, simple, control that can accept focus.
	 */
	struct sdlpui_control *(*step_control)(struct sdlpui_panel *p,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		struct sdlpui_control *c, SDL_bool forward);
	/**
	 * Find the panel's control that is willing to accept focus and
	 * contains the given coordinate, relative to the window.  For simple
	 * controls, set *comp_ind to zero.  For compound controls, set
	 * *comp_ind to the index of the control, in the compound control, that
	 * accepts focus and holds the coordinate.  May be NULL:  then mouse
	 * motion will never cause the dialog to accept focus.
	 */
	struct sdlpui_control *(*find_control_containing)(
		struct sdlpui_panel *p, struct sdlpui_dialog *d,
		struct sdlpui_window *w, Sint32 x, Sint32 y, int *comp_ind);
	/**
	 * Resize the panel so it has the given dimensions.  May be NULL
	 * if resizing the panel is as simple as setting p->rect.w and
	 * p->rect.h to the desired dimensions.  The caller will set
	 * p->rect.x and p->rect.y, and this function must not modify them.
	 */
	void (*resize)(struct sdlpui_panel *p, struct sdlpui_dialog *d,
		struct sdlpui_window *w, int width, int height);
	/** Get the natural size for the panel.  May not be NULL. */
	void (*query_natural_size)(struct sdlpui_panel *p,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		int *width, int *height);
	/**
	 * Reassign IDs for the panel and the controls it contains so the
	 * first is start and the rest follow consecutively from there.
	 * Return the number of IDs reassigned if successful.  Otherwise,
	 * return zero.  May not be NULL.
	 */
	Uint32 (*reassign_ids)(struct sdlpui_panel *p, Uint32 start);
	/**
	 * Handle releasing resources for the panel.  May be NULL to have no
	 * special cleanup done.
	 */
	void (*cleanup)(struct sdlpui_panel *p);
};


/**
 * Represents a non-overlapping part of a menu or dialog.
 */
struct sdlpui_panel {
	const struct sdlpui_panel_funcs *ftb;
	/**
	 * If not NULL, used by a controlling application to recreate
	 * textures in response to a SDL_RENDER_TARGETS_RESET (all set to
	 * SDL_FALSE to request that all non-static textures be recreated) or
	 * SDL_RENDER_DEVICE_RESET (all not SDL_FALSE to request all textures
	 * be recreated) event.
	 */
	void (*recreate_textures_callback)(struct sdlpui_panel *p,
		struct sdlpui_dialog *d, struct sdlpui_window *w,
		SDL_bool all);
	/** Holds panel-specific data. */
	void *priv;
	/**
	 * Holds the position, relative to the containing dialog/menu's upper
	 * left corner, and size of the panel.  Note that controls in the
	 * panel should have their coordinates specified relative to the
	 * upper left corner of the dialog containing the panel and not
	 * the upper left corner of the panel.
	 */
	SDL_Rect rect;
	/**
	 * Holds a number from sdlpui_reserve_id() to use in identity checks.
	 */
	Uint32 id;
	/** Allow for a check before casting priv to another type. */
	Uint32 type_code;
	/**
	 * Allow for different behavior for different panels with the same
	 * callbacks.
	 */
	int tag;
};

SDL_bool sdlpui_dialog_should_redraw(struct sdlpui_dialog *d);
SDL_bool sdlpui_is_in_dialog(const struct sdlpui_dialog *d, Sint32 x, Sint32 y);
SDL_bool sdlpui_is_descendant_dialog(struct sdlpui_dialog *ancestor,
		struct sdlpui_dialog *other);
struct sdlpui_dialog *sdlpui_shortest_dialog_tree_with(struct sdlpui_dialog *a,
		struct sdlpui_dialog *b);
void sdlpui_dialog_mark_for_redraw(struct sdlpui_dialog *d,
		struct sdlpui_window *w);
void sdlpui_popup_dialog(struct sdlpui_dialog *d, struct sdlpui_window *w,
		SDL_bool give_key_focus);
SDL_bool sdlpui_popdown_dialog(struct sdlpui_dialog *d, struct sdlpui_window *w,
		SDL_bool all_parents, SDL_bool exclude_mouse,
		SDL_bool exclude_key);
void sdlpui_dialog_give_key_focus_to_parent(struct sdlpui_dialog *d,
		struct sdlpui_window *w);
struct sdlpui_dialog *sdlpui_get_dialog_parent(struct sdlpui_dialog *d);
int sdlpui_get_child_dialog_count(const struct sdlpui_dialog *d);
struct sdlpui_dialog *sdlpui_get_child_dialog_by_index(struct sdlpui_dialog *d,
		int ind);
int sdlpui_add_child_dialog(struct sdlpui_dialog *d,
		struct sdlpui_dialog *child);
SDL_bool sdlpui_remove_child_dialog(struct sdlpui_dialog *d,
		struct sdlpui_dialog *child);
struct sdlpui_control *sdlpui_get_dialog_parent_ctrl(struct sdlpui_dialog *d);

/* Standard event handlers for dialogs. */
SDL_bool sdlpui_dialog_handle_key(struct sdlpui_dialog *d,
		struct sdlpui_window *w, const struct SDL_KeyboardEvent *e);
SDL_bool sdlpui_dialog_handle_textin(struct sdlpui_dialog *d,
		struct sdlpui_window *w, const struct SDL_TextInputEvent *e);
SDL_bool sdlpui_dialog_handle_textedit(struct sdlpui_dialog *d,
		struct sdlpui_window *w, const struct SDL_TextEditingEvent *e);
SDL_bool sdlpui_dialog_handle_mouseclick(struct sdlpui_dialog *d,
		struct sdlpui_window *w, const struct SDL_MouseButtonEvent *e);
SDL_bool sdlpui_dialog_handle_mousemove(struct sdlpui_dialog *d,
		struct sdlpui_window *w, const struct SDL_MouseMotionEvent *e);
SDL_bool sdlpui_dialog_handle_mousewheel(struct sdlpui_dialog *d,
		struct sdlpui_window *w, const struct SDL_MouseWheelEvent *e);
void sdlpui_dismiss_dialog(struct sdlpui_dialog *d, struct sdlpui_window *w);
void sdlpui_dialog_handle_window_loses_mouse(struct sdlpui_dialog *d,
		struct sdlpui_window *w);
void sdlpui_menu_handle_window_loses_mouse(struct sdlpui_dialog *d,
		struct sdlpui_window *w);
void sdlpui_dialog_handle_window_loses_key(struct sdlpui_dialog *d,
		struct sdlpui_window *w);
void sdlpui_menu_handle_window_loses_key(struct sdlpui_dialog *d,
		struct sdlpui_window *w);
void sdlpui_dialog_handle_loses_mouse(struct sdlpui_dialog *d,
		struct sdlpui_window *w, struct sdlpui_control *new_c,
		int new_ind, struct sdlpui_dialog *new_d);
void sdlpui_menu_handle_loses_mouse(struct sdlpui_dialog *d,
		struct sdlpui_window *w, struct sdlpui_control *new_c,
		int new_ind, struct sdlpui_dialog *new_d);
void sdlpui_dialog_handle_loses_key(struct sdlpui_dialog *d,
		struct sdlpui_window *w, struct sdlpui_control *new_c,
		int new_ind, struct sdlpui_dialog *new_d);
void sdlpui_menu_handle_loses_key(struct sdlpui_dialog *d,
		struct sdlpui_window *w, struct sdlpui_control *new_c,
		int new_ind, struct sdlpui_dialog *new_d);

/* Construct a simple menu */
struct sdlpui_dialog *sdlpui_start_simple_menu(struct sdlpui_dialog *parent,
		struct sdlpui_control *parent_ctrl, int preallocated,
		SDL_bool vertical, SDL_bool border, void (*pop_callback)(
			struct sdlpui_dialog *d, struct sdlpui_window *w,
			SDL_bool up),
		void (*recreate_textures_callback)(struct sdlpui_dialog *d,
			struct sdlpui_window *w, SDL_bool all),
		int tag);
struct sdlpui_control *sdlpui_get_simple_menu_next_unused(
		struct sdlpui_dialog *d, int flags);
void sdlpui_complete_simple_menu(struct sdlpui_dialog *d,
		struct sdlpui_window *w);

/* Construct a simple information dialog. */
struct sdlpui_dialog *sdlpui_start_simple_info(const char *button_label,
		void (*pop_callback)(struct sdlpui_dialog *d,
			struct sdlpui_window *w, SDL_bool up),
		void (*recreate_textures_callback)(struct sdlpui_dialog *d,
			struct sdlpui_window *w, SDL_bool all),
		int tag);
void sdlpui_simple_info_add_image(struct sdlpui_dialog *d, SDL_Texture *image,
		enum sdlpui_hor_align halign, int top_margin, int bottom_margin,
		int left_margin, int right_margin);
void sdlpui_simple_info_add_label(struct sdlpui_dialog *d, const char *label,
		enum sdlpui_hor_align halign);
void sdlpui_complete_simple_info(struct sdlpui_dialog *d,
		struct sdlpui_window *w);

#endif /* INCLUDED_SDL2_SDLPUI_DIALOG_H */
