/* AurelWM - commands.c: everything a key or a mouse button can do.
 *
 * Every command takes a `const union arg *` so config.h can bind any of them
 * to anything. Commands change state and then call arrange(); they never
 * talk to the screen themselves. */
#include <wayland-server-core.h>

#include "aurelwm.h"
#include "util.h"

/* ---- small helpers ---- */

static bool
onselmon(const struct client *c)
{
	return c->mon == selmon && visible(c);
}

/* Exchange the list positions of two clients. */
static void
swapclients(struct client *a, struct client *b)
{
	struct client **pa = clientlink(a), **pb = clientlink(b), *tmp;

	if (a == b)
		return;
	if (a->next == b) {
		*pa = b;
		a->next = b->next;
		b->next = a;
	} else if (b->next == a) {
		*pb = a;
		b->next = a->next;
		a->next = b;
	} else {
		tmp = a->next;
		a->next = b->next;
		b->next = tmp;
		*pa = b;
		*pb = a;
	}
}

void
makefloating(struct client *c)
{
	if (c->floating)
		return;
	c->floating = true;
	c->placed = true;   /* keep the spot the tiler gave it */
	arrange(c->mon);
}

/* ---- running things ---- */

void
spawncmd(const union arg *a)
{
	spawn(a->v);
}

void
quit(const union arg *a)
{
	(void)a;
	wl_display_terminate(display);
}

void
killclient(const union arg *a)
{
	(void)a;
	if (sel)
		swc_window_close(sel->win);
}

/* ---- focus and order ---- */

void
focusstack(const union arg *a)
{
	struct client *c = NULL, *i;

	if (!sel)
		return;

	if (a->i > 0) {
		for (c = sel->next; c && !onselmon(c); c = c->next)
			;
		if (!c)
			for (c = clients; c && c != sel && !onselmon(c); c = c->next)
				;
	} else {
		for (i = clients; i && i != sel; i = i->next)
			if (onselmon(i))
				c = i;
		if (!c)
			for (; i; i = i->next)
				if (onselmon(i))
					c = i;
	}
	if (c)
		focus(c);
}

void
movestack(const union arg *a)
{
	struct client *c = NULL, *i;

	if (!sel || sel->floating || sel->fullscreen)
		return;

	if (a->i > 0) {
		c = nexttiled(sel->next, selmon);
		if (!c)
			c = nexttiled(clients, selmon);
	} else {
		for (i = nexttiled(clients, selmon); i && i != sel;
		     i = nexttiled(i->next, selmon))
			c = i;
		if (!c)
			for (i = sel; i; i = nexttiled(i->next, selmon))
				c = i;
	}
	if (c && c != sel) {
		swapclients(sel, c);
		arrange(selmon);
	}
}

/* Promote the focused window to master; if it already is, promote the next. */
void
zoom(const union arg *a)
{
	struct client *c = sel;

	(void)a;
	if (!c || c->floating || c->fullscreen)
		return;
	if (c == nexttiled(clients, selmon) &&
	    !(c = nexttiled(c->next, selmon)))
		return;

	*clientlink(c) = c->next;
	c->next = clients;
	clients = c;
	focus(c);
	arrange(selmon);
}

/* ---- layout tuning ---- */

void
setmfact(const union arg *a)
{
	float f;

	if (!selmon || !selmon->layout->arrange)
		return;
	f = selmon->mfact + a->f;
	if (f < 0.10f)
		f = 0.10f;
	if (f > 0.90f)
		f = 0.90f;
	selmon->mfact = f;
	arrange(selmon);
}

void
incnmaster(const union arg *a)
{
	if (!selmon)
		return;
	selmon->nmaster += a->i;
	if (selmon->nmaster < 0)
		selmon->nmaster = 0;
	arrange(selmon);
}

void
setlayout(const union arg *a)
{
	if (!selmon)
		return;
	selmon->layout = layout_at(a->i);
	arrange(selmon);
}

void
cyclelayout(const union arg *a)
{
	int i, n = layout_count();

	(void)a;
	if (!selmon)
		return;
	for (i = 0; i < n; i++)
		if (layout_at(i) == selmon->layout)
			break;
	selmon->layout = layout_at((i + 1) % n);
	arrange(selmon);
}

/* ---- window state ---- */

void
togglefloat(const union arg *a)
{
	(void)a;
	if (!sel || sel->fullscreen)
		return;
	sel->floating = !sel->floating;
	sel->placed = false;
	sel->mode = MODE_NONE;
	arrange(sel->mon);
}

void
togglefullscreen(const union arg *a)
{
	(void)a;
	if (!sel)
		return;
	sel->fullscreen = !sel->fullscreen;
	sel->mode = MODE_NONE;
	applygilds(sel);
	arrange(sel->mon);
}

/* ---- tags ---- */

void
view(const union arg *a)
{
	if (!selmon || !(a->ui & TAGMASK) || (a->ui & TAGMASK) == selmon->tagset)
		return;
	selmon->tagset = a->ui & TAGMASK;
	focus(NULL);
	arrange(selmon);
}

void
tagclient(const union arg *a)
{
	if (!sel || !(a->ui & TAGMASK))
		return;
	sel->tags = a->ui & TAGMASK;
	focus(NULL);
	arrange(sel->mon);
}

/* ---- monitors ---- */

static struct monitor *
dirmon(int dir)
{
	struct monitor *m;

	if (!monitors || !selmon)
		return NULL;
	if (dir > 0)
		return selmon->next ? selmon->next : monitors;
	for (m = monitors; m->next && m->next != selmon; m = m->next)
		;
	return m;
}

void
focusmon(const union arg *a)
{
	struct monitor *m = dirmon(a->i);

	if (!m || m == selmon)
		return;
	selmon = m;
	focus(NULL);
}

void
sendmon(const union arg *a)
{
	struct monitor *m = dirmon(a->i), *old;

	if (!sel || !m || m == sel->mon)
		return;
	old = sel->mon;
	sel->mon = m;
	sel->tags = m->tagset;
	sel->placed = false;
	sel->mode = MODE_NONE;
	arrange(old);
	arrange(m);
	focus(NULL);
}

/* ---- mouse: swc runs the actual drag, we only start and stop it ---- */

static struct client *grabbed;
static enum { GRAB_NONE, GRAB_MOVE, GRAB_RESIZE } grabkind;

void
grabmove(const union arg *a)
{
	(void)a;
	if (!sel || sel->fullscreen || grabbed)
		return;
	makefloating(sel);
	grabbed = sel;
	grabkind = GRAB_MOVE;
	swc_window_begin_move(sel->win);
}

void
grabresize(const union arg *a)
{
	(void)a;
	if (!sel || sel->fullscreen || grabbed)
		return;
	makefloating(sel);
	grabbed = sel;
	grabkind = GRAB_RESIZE;
	swc_window_begin_resize(sel->win,
	    SWC_WINDOW_EDGE_BOTTOM | SWC_WINDOW_EDGE_RIGHT);
}

void
grabend(const union arg *a)
{
	(void)a;
	if (!grabbed)
		return;
	if (grabkind == GRAB_MOVE)
		swc_window_end_move(grabbed->win);
	else if (grabkind == GRAB_RESIZE)
		swc_window_end_resize(grabbed->win);
	grabbed = NULL;
	grabkind = GRAB_NONE;
}

void
grabfloat(const union arg *a)
{
	togglefloat(a);
}

/* Called by the core when a client goes away mid-drag. */
void
grabdrop(const struct client *c)
{
	if (grabbed == c) {
		grabbed = NULL;
		grabkind = GRAB_NONE;
	}
}
