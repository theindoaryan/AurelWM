/* AurelWM - layout.c: tile, monocle and grid.
 *
 * A layout only decides where tiled windows go by calling place(); it never
 * touches focus, tags or the swc library directly. Floating windows and
 * fullscreen windows are ignored here and handled by arrange(). */
#include "aurelwm.h"
#include "theme.h"
#include "util.h"

static int
counttiled(const struct monitor *m)
{
	struct client *c;
	int n = 0;

	for (c = nexttiled(clients, m); c; c = nexttiled(c->next, m))
		n++;
	return n;
}

/* Usable area of the screen shrunk by the outer gap. */
static struct swc_rectangle
area(const struct monitor *m)
{
	struct swc_rectangle u = m->scr->usable_geometry;
	struct swc_rectangle r;

	r.x = u.x + GAP_PX;
	r.y = u.y + GAP_PX;
	r.width = u.width > 2 * GAP_PX + 1 ? u.width - 2 * GAP_PX : 1;
	r.height = u.height > 2 * GAP_PX + 1 ? u.height - 2 * GAP_PX : 1;
	return r;
}

/* Stack `count` tiled windows vertically in one column; returns the next
 * unplaced tiled window. */
static struct client *
fillcolumn(struct client *c, const struct monitor *m, int count,
           int x, int y, int w, int h)
{
	int k, remaining, cellh, ypos = y;

	for (k = 0; k < count && c; k++, c = nexttiled(c->next, m)) {
		remaining = count - k;
		cellh = (y + h - ypos - GAP_PX * (remaining - 1)) / remaining;
		place(c, x, ypos, w, cellh);
		ypos += cellh + GAP_PX;
	}
	return c;
}

/* Master column on the left, everything else stacked on the right. */
void
tile(struct monitor *m)
{
	struct swc_rectangle a;
	struct client *c;
	int n, nm, ns, mw, sw, sx;

	n = counttiled(m);
	if (n == 0)
		return;

	a = area(m);
	nm = m->nmaster < 0 ? 0 : (m->nmaster < n ? m->nmaster : n);
	ns = n - nm;

	if (nm && ns) {
		mw = clampi((int)(a.width * m->mfact), 1, (int)a.width - GAP_PX - 1);
		sw = (int)a.width - mw - GAP_PX;
		sx = a.x + mw + GAP_PX;
	} else {
		mw = sw = (int)a.width;
		sx = a.x;
	}

	c = nexttiled(clients, m);
	c = fillcolumn(c, m, nm, a.x, a.y, mw, a.height);
	fillcolumn(c, m, ns, sx, a.y, sw, a.height);
}

/* One window at a time, filling the screen. The others are occluded. */
void
monocle(struct monitor *m)
{
	struct swc_rectangle a;
	struct client *c, *top;

	if (counttiled(m) == 0)
		return;

	a = area(m);
	top = nexttiled(clients, m);
	if (sel && sel->mon == m && visible(sel) && !sel->floating && !sel->fullscreen)
		top = sel;

	for (c = nexttiled(clients, m); c; c = nexttiled(c->next, m)) {
		place(c, a.x, a.y, a.width, a.height);
		c->occluded = (c != top);
	}
}

/* Rows and columns as square as the window count allows. The last row
 * stretches so no cell is left empty. */
void
grid(struct monitor *m)
{
	struct swc_rectangle a;
	struct client *c;
	int n, i, cols, rows, row, col, inrow, cw, ch, x, y;

	n = counttiled(m);
	if (n == 0)
		return;

	a = area(m);
	for (cols = 1; cols * cols < n; cols++)
		;
	rows = (n + cols - 1) / cols;
	ch = ((int)a.height - GAP_PX * (rows - 1)) / rows;

	i = 0;
	for (c = nexttiled(clients, m); c; c = nexttiled(c->next, m), i++) {
		row = i / cols;
		col = i % cols;
		inrow = (row == rows - 1) ? n - row * cols : cols;
		cw = ((int)a.width - GAP_PX * (inrow - 1)) / inrow;
		x = a.x + col * (cw + GAP_PX);
		y = a.y + row * (ch + GAP_PX);
		place(c, x, y, cw, ch);
	}
}
