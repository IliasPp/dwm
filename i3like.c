/* See LICENSE file for copyright and license details.
 *
 * i3-style behaviour on top of vanilla dwm: implementation.
 * Included by dwm.c just before main(). Keeping it here leaves only small
 * hooks in dwm.c, so merging a new dwm release stays easy. */

#define OVERLAP(a, al, b, bl)   ((a) < (b) + (bl) && (b) < (a) + (al))
#define ISMONOCLE(M)            ((M)->lt[(M)->sellt]->arrange == monocle)

/* ---- directions -------------------------------------------------------- */

/* signed distance from rect a to rect b along dir, 0 if b is not beside a */
static int
dirdist(int dir, int ax, int ay, int aw, int ah, int bx, int by, int bw, int bh_,
	int needoverlap)
{
	int dx = (2 * bx + bw) - (2 * ax + aw), dy = (2 * by + bh_) - (2 * ay + ah);

	if (dir == DirLeft || dir == DirRight) {
		if (needoverlap && !OVERLAP(ay, ah, by, bh_))
			return 0;
		return dir == DirRight ? dx : -dx;
	}
	if (needoverlap && !OVERLAP(ax, aw, bx, bw))
		return 0;
	return dir == DirDown ? dy : -dy;
}

/* Nearest window in a direction; among equals the last focused one wins.
 * With wrap, fall back to the window furthest away on the opposite side. */
Client *
clientindir(int dir, int wrap)
{
	Client *c, *s = selmon->sel, *near = NULL, *far = NULL;
	int d, dnear = 0, dfar = 0;

	for (c = selmon->stack; c; c = c->snext) {
		if (c == s || !ISVISIBLE(c) || c->isfloating != s->isfloating)
			continue;
		d = dirdist(dir, s->x, s->y, WIDTH(s), HEIGHT(s),
			c->x, c->y, WIDTH(c), HEIGHT(c), !s->isfloating);
		if (d > 0 && (!near || d < dnear)) {
			near = c;
			dnear = d;
		} else if (d < 0 && (!far || d < dfar)) {
			far = c;
			dfar = d;
		}
	}
	return near ? near : wrap ? far : NULL;
}

Monitor *
monindir(int dir)
{
	Monitor *m, *r = NULL;
	int d, best = 0;

	for (m = mons; m; m = m->next) {
		if (m == selmon)
			continue;
		d = dirdist(dir, selmon->mx, selmon->my, selmon->mw, selmon->mh,
			m->mx, m->my, m->mw, m->mh, 1);
		if (d > 0 && (!r || d < best)) {
			r = m;
			best = d;
		}
	}
	return r;
}

void
focusdir(const Arg *arg)
{
	Client *c, *s = selmon->sel;
	Monitor *m;
	Arg a = {.i = arg->i == DirRight || arg->i == DirDown ? +1 : -1};

	if (s && s->isfullscreen && lockfullscreen)
		return;
	if (s && !s->isfloating && ISMONOCLE(selmon)) {
		focusstack(&a);
		return;
	}
	if (s && (c = clientindir(arg->i, 0))) {
		focus(c);
		restack(selmon);
	} else if ((m = monindir(arg->i))) {
		unfocus(selmon->sel, 1);
		selmon = m;
		focus(NULL);
		if (m->sel)
			XWarpPointer(dpy, None, m->sel->win, 0, 0, 0, 0, m->sel->w / 2, m->sel->h / 2);
		else
			XWarpPointer(dpy, None, root, 0, 0, 0, 0, m->wx + m->ww / 2, m->wy + m->wh / 2);
	} else if (s && (c = clientindir(arg->i, 1))) {
		focus(c);
		restack(selmon);
	}
}

static void
swapclients(Client *a, Client *b)
{
	Client **pa, **pb, *t;

	for (pa = &a->mon->clients; *pa != a; pa = &(*pa)->next);
	for (pb = &b->mon->clients; *pb != b; pb = &(*pb)->next);
	*pa = b;
	*pb = a;
	t = a->next;
	a->next = b->next;
	b->next = t;
}

void
movedir(const Arg *arg)
{
	Client *c, *p, *s = selmon->sel;
	Monitor *m;
	int dir = arg->i;

	if (!s || s->isfullscreen)
		return;
	if (s->isfloating) {
		resize(s, s->x + (dir == DirRight) * (int)movepx - (dir == DirLeft) * (int)movepx,
			s->y + (dir == DirDown) * (int)movepx - (dir == DirUp) * (int)movepx,
			s->w, s->h, 1);
		return;
	}
	if (ISMONOCLE(selmon)) {
		if (dir == DirRight || dir == DirDown)
			c = nexttiled(s->next);
		else
			for (c = NULL, p = nexttiled(selmon->clients); p && p != s; p = nexttiled(p->next))
				c = p;
	} else
		c = clientindir(dir, 0);
	if (c) {
		swapclients(s, c);
		arrange(selmon);
	} else if ((m = monindir(dir))) {
		sendmon(s, m);
		unfocus(selmon->sel, 1);
		selmon = m;
		focus(s);
		restack(m);
		XWarpPointer(dpy, None, s->win, 0, 0, 0, 0, s->w / 2, s->h / 2);
	}
}

void
focusmodetoggle(const Arg *arg)
{
	Client *c;

	if (!selmon->sel || selmon->sel->isfullscreen)
		return;
	for (c = selmon->stack; c; c = c->snext)
		if (ISVISIBLE(c) && c->isfloating != selmon->sel->isfloating) {
			focus(c);
			restack(selmon);
			return;
		}
}

void
togglefullscreen(const Arg *arg)
{
	if (selmon->sel)
		setfullscreen(selmon->sel, !selmon->sel->isfullscreen);
}

/* New windows open after the focused tiled one, as in i3 */
void
attachafter(Client *c)
{
	Client *s;

	for (s = c->mon->stack; s && (s == c || s->isfloating || !ISVISIBLE(s)); s = s->snext);
	if (!s) {
		attach(c);
		return;
	}
	c->next = s->next;
	s->next = c;
}

/* ---- layouts ----------------------------------------------------------- */

/* Master area and stack area. rows = 0: side by side (i3 split h),
 * rows = 1: one above the other (i3 split v). */
void
split(Monitor *m, int rows)
{
	unsigned int i, n, nm;
	int major = rows ? m->wh : m->ww, minor = rows ? m->ww : m->wh;
	int msize, pos, len, off, size;
	float fact[2] = { 0, 0 }, left;
	Client *c;

	for (n = 0, c = nexttiled(m->clients); c; c = nexttiled(c->next), n++)
		fact[n >= m->nmaster] += c->cfact;
	if (n == 0)
		return;
	nm = MIN(n, m->nmaster);
	msize = n > m->nmaster ? (m->nmaster ? major * m->mfact : 0) : major;
	left = fact[0];
	for (i = pos = 0, c = nexttiled(m->clients); c; c = nexttiled(c->next), i++) {
		if (i == nm) {
			pos = 0;
			left = fact[1];
		}
		len = (i + 1 == nm || i + 1 == n) ? minor - pos : (minor - pos) * (c->cfact / left);
		left -= c->cfact;
		off = i < nm ? 0 : msize;
		size = i < nm ? msize : major - msize;
		if (rows)
			resize(c, m->wx + pos, m->wy + off, len - 2 * c->bw, size - 2 * c->bw, 0);
		else
			resize(c, m->wx + off, m->wy + pos, size - 2 * c->bw, len - 2 * c->bw, 0);
		pos += len;
	}
}

void
bstack(Monitor *m)
{
	split(m, 1);
}

void
togglesplit(const Arg *arg)
{
	const Layout *l = selmon->lt[selmon->sellt];
	Arg a = {.v = l->arrange == layouts[0].arrange ? &layouts[1] : &layouts[0]};

	setlayout(&a);
}

/* i3 keeps the layout per workspace, vanilla dwm per monitor */
void
savetag(Monitor *m)
{
	m->tagstate[m->curtag].lt = m->lt[m->sellt];
	m->tagstate[m->curtag].mfact = m->mfact;
	m->tagstate[m->curtag].nmaster = m->nmaster;
}

void
loadtag(Monitor *m)
{
	unsigned int i, set = m->tagset[m->seltags];

	if (set & 1 << m->curtag)
		return;
	savetag(m);
	for (i = 0; i < LENGTH(tags) - 1 && !(set & 1 << i); i++);
	m->curtag = i;
	m->lt[m->sellt] = m->tagstate[i].lt;
	m->mfact = m->tagstate[i].mfact;
	m->nmaster = m->tagstate[i].nmaster;
	strncpy(m->ltsymbol, m->lt[m->sellt]->symbol, sizeof m->ltsymbol);
}

/* ---- resize mode ------------------------------------------------------- */

void
setmode(const Arg *arg)
{
	mode = arg->i;
	grabkeys();
	drawbars();
}

/* DirLeft: shrink width, DirRight: grow width, DirUp: shrink height, DirDown: grow height */
void
resizedir(const Arg *arg)
{
	Client *c, *s = selmon->sel;
	int dir = arg->i, n, idx = 0, inmaster, rows;
	int grow = dir == DirRight || dir == DirDown;
	int horiz = dir == DirLeft || dir == DirRight;
	float sum = 0, p, step = (grow ? 1 : -1) * (int)resizeppt / 100.0;

	if (!s || s->isfullscreen)
		return;
	if (s->isfloating) {
		n = (grow ? 1 : -1) * (int)resizepx;
		resize(s, s->x, s->y, s->w + (horiz ? n : 0), s->h + (horiz ? 0 : n), 1);
		return;
	}
	if (ISMONOCLE(selmon))
		return;
	rows = selmon->lt[selmon->sellt]->arrange == bstack;
	for (n = 0, c = nexttiled(selmon->clients); c; c = nexttiled(c->next), n++)
		if (c == s)
			idx = n;
	inmaster = idx < selmon->nmaster;
	if (horiz != rows) { /* border between master and stack */
		if (n <= selmon->nmaster || !selmon->nmaster)
			return;
		p = selmon->mfact + (inmaster ? step : -step);
		if (p < 0.049 || p > 0.951)
			return;
		selmon->mfact = p;
	} else { /* share within the master or stack area */
		for (n = 0, c = nexttiled(selmon->clients); c; c = nexttiled(c->next), n++)
			if (c != s && (n < selmon->nmaster) == inmaster)
				sum += c->cfact;
		if (sum <= 0)
			return;
		p = s->cfact / (sum + s->cfact) + step;
		if (p < 0.049 || p > 0.951)
			return;
		s->cfact = sum * p / (1 - p);
	}
	arrange(selmon);
}

/* ---- bar --------------------------------------------------------------- */

/* only tags that are in use or being viewed are drawn */
unsigned int
showntags(Monitor *m)
{
	Client *c;
	unsigned int t = m->tagset[m->seltags];

	for (c = m->clients; c; c = c->next)
		t |= c->tags;
	return t;
}

const char *
barsymbol(Monitor *m)
{
	return mode == ModeResize ? "resize" : m->ltsymbol;
}

static int
traywidth(void)
{
	Icon *i;
	int w = 0;

	for (i = icons; i; i = i->next)
		w += bh;
	return w;
}

/* bar width left of the tray, which sits on the first monitor */
int
barwidth(Monitor *m)
{
	return m->ww - (m == mons ? traywidth() : 0);
}

/* ---- system tray ------------------------------------------------------- */

void
traysetup(void)
{
	XSetWindowAttributes wa = {
		.background_pixel = scheme[SchemeBar][ColBg].pixel,
		.event_mask = SubstructureNotifyMask|SubstructureRedirectMask,
		.override_redirect = True
	};
	XEvent ev = {0};
	char sel[32];
	long horizontal = 0;

	snprintf(sel, sizeof sel, "_NET_SYSTEM_TRAY_S%d", screen);
	xatom[TraySelection] = XInternAtom(dpy, sel, False);
	if (!showtray || XGetSelectionOwner(dpy, xatom[TraySelection]) != None)
		return;
	traywin = XCreateWindow(dpy, mons->barwin, 0, 0, 1, bh, 0, CopyFromParent,
		InputOutput, CopyFromParent, CWBackPixel|CWEventMask|CWOverrideRedirect, &wa);
	XChangeProperty(dpy, traywin, xatom[TrayOrientation], XA_CARDINAL, 32,
		PropModeReplace, (unsigned char *)&horizontal, 1);
	XSetSelectionOwner(dpy, xatom[TraySelection], traywin, CurrentTime);
	if (XGetSelectionOwner(dpy, xatom[TraySelection]) != traywin) {
		XDestroyWindow(dpy, traywin);
		traywin = None;
		return;
	}
	/* tell running applets that a tray has appeared */
	ev.xclient.type = ClientMessage;
	ev.xclient.window = root;
	ev.xclient.message_type = xatom[TrayManager];
	ev.xclient.format = 32;
	ev.xclient.data.l[0] = CurrentTime;
	ev.xclient.data.l[1] = xatom[TraySelection];
	ev.xclient.data.l[2] = traywin;
	XSendEvent(dpy, root, False, StructureNotifyMask, &ev);
}

Icon *
wintoicon(Window w)
{
	Icon *i;

	for (i = icons; i && i->win != w; i = i->next);
	return i;
}

/* map or unmap an icon as its _XEMBED_INFO asks */
void
traymap(Window w)
{
	int format, mapped = 1;
	unsigned long n, extra;
	unsigned char *p = NULL;
	Atom real;

	if (XGetWindowProperty(dpy, w, xatom[XEmbedInfo], 0L, 2L, False, AnyPropertyType,
		&real, &format, &n, &extra, &p) == Success && p) {
		if (n >= 2 && format == 32)
			mapped = ((long *)p)[1] & 1;
		XFree(p);
	}
	if (mapped)
		XMapRaised(dpy, w);
	else
		XUnmapWindow(dpy, w);
}

void
traydock(Window w)
{
	Icon *i, **t;
	XEvent ev = {0};

	if (!w || wintoicon(w))
		return;
	i = ecalloc(1, sizeof(Icon));
	i->win = w;
	for (t = &icons; *t; t = &(*t)->next);
	*t = i;
	XSelectInput(dpy, w, StructureNotifyMask|PropertyChangeMask);
	XAddToSaveSet(dpy, w); /* survive us going away */
	XSetWindowBorderWidth(dpy, w, 0);
	XReparentWindow(dpy, w, traywin, 0, 0);
	ev.xclient.type = ClientMessage;
	ev.xclient.window = w;
	ev.xclient.message_type = xatom[XEmbed];
	ev.xclient.format = 32;
	ev.xclient.data.l[0] = CurrentTime;
	ev.xclient.data.l[1] = 0; /* XEMBED_EMBEDDED_NOTIFY */
	ev.xclient.data.l[3] = traywin;
	XSendEvent(dpy, w, False, NoEventMask, &ev);
	trayupdate();
	traymap(w);
	drawbar(mons);
}

void
trayremove(Window w)
{
	Icon **t, *i;

	for (t = &icons; *t && (*t)->win != w; t = &(*t)->next);
	if (!(i = *t))
		return;
	*t = i->next;
	free(i);
	trayupdate();
	drawbar(mons);
}

void
trayupdate(void)
{
	Icon *i;
	int x = 0, pad = 1;

	if (!traywin)
		return;
	for (i = icons; i; i = i->next, x += bh)
		XMoveResizeWindow(dpy, i->win, x + pad, pad, bh - 2 * pad, bh - 2 * pad);
	if (x) {
		XMoveResizeWindow(dpy, traywin, mons->ww - x, 0, x, bh);
		XMapRaised(dpy, traywin);
	} else
		XUnmapWindow(dpy, traywin);
}

/* hand the icons back, so that they can dock again after a restart */
void
traycleanup(void)
{
	Icon *i;

	while ((i = icons)) {
		XSelectInput(dpy, i->win, NoEventMask);
		XUnmapWindow(dpy, i->win);
		XReparentWindow(dpy, i->win, root, 0, 0);
		icons = i->next;
		free(i);
	}
	if (traywin)
		XDestroyWindow(dpy, traywin);
	traywin = None;
	XSync(dpy, False);
}

void
reparentnotify(XEvent *e)
{
	XReparentEvent *ev = &e->xreparent;

	if (ev->parent != traywin)
		trayremove(ev->window);
}

/* ---- restart in place -------------------------------------------------- */

void
restart(const Arg *arg)
{
	savestate();
	restarting = 1;
	running = 0;
}

static int
getlongs(Window w, Atom a, long *buf, unsigned long max)
{
	int format;
	unsigned long n = 0, extra, i;
	unsigned char *p = NULL;
	Atom real;

	if (XGetWindowProperty(dpy, w, a, 0L, max, True, XA_CARDINAL,
		&real, &format, &n, &extra, &p) != Success || !p)
		return 0;
	if (format != 32)
		n = 0;
	for (i = 0; i < n && i < max; i++)
		buf[i] = ((long *)p)[i];
	XFree(p);
	return i;
}

#define MONLONGS (2 + 3 * LENGTH(tags))

void
savestate(void)
{
	Monitor *m;
	Client *c;
	long d[6], r[MONLONGS];
	unsigned int i;

	XDeleteProperty(dpy, root, xatom[StateRoot]);
	for (m = mons; m; m = m->next) {
		savetag(m);
		r[0] = m->tagset[m->seltags];
		r[1] = m == selmon;
		for (i = 0; i < LENGTH(tags); i++) {
			r[2 + 3 * i] = m->tagstate[i].lt - layouts;
			r[3 + 3 * i] = m->tagstate[i].mfact * 1000 + 0.5;
			r[4 + 3 * i] = m->tagstate[i].nmaster;
		}
		XChangeProperty(dpy, root, xatom[StateRoot], XA_CARDINAL, 32,
			PropModeAppend, (unsigned char *)r, MONLONGS);
		for (i = 1, c = m->stack; c; c = c->snext, i++)
			c->rank = i;
		for (i = 1, c = m->clients; c; c = c->next, i++) {
			d[0] = c->tags;
			d[1] = c->isfullscreen ? c->oldstate : c->isfloating;
			d[2] = m->num;
			d[3] = i;
			d[4] = c->cfact * 1000 + 0.5;
			d[5] = c->rank;
			XChangeProperty(dpy, c->win, xatom[StateClient], XA_CARDINAL, 32,
				PropModeReplace, (unsigned char *)d, 6);
		}
	}
}

/* called from manage(), after the rules have been applied */
void
restoreclient(Client *c)
{
	long d[6];
	Monitor *m;

	if (getlongs(c->win, xatom[StateClient], d, 6) != 6)
		return;
	for (m = mons; m && m->num != d[2]; m = m->next);
	if (m)
		c->mon = m;
	if (d[0] & TAGMASK)
		c->tags = d[0] & TAGMASK;
	c->isfloating = d[1];
	c->order = d[3];
	c->cfact = MAX(d[4], 1) / 1000.0;
	c->rank = d[5];
}

/* called once all existing windows are managed again */
void
restoreroot(void)
{
	static long r[16 * MONLONGS], *p = r;
	int n = getlongs(root, xatom[StateRoot], r, LENGTH(r));
	unsigned int i;
	Monitor *m, *s = NULL;
	Client *c, *next, *sorted, **t;

	for (m = mons; m && n >= (int)MONLONGS; m = m->next, n -= MONLONGS, p += MONLONGS) {
		for (i = 0; i < LENGTH(tags); i++) {
			if (p[2 + 3 * i] >= 0 && p[2 + 3 * i] < (long)LENGTH(layouts))
				m->tagstate[i].lt = &layouts[p[2 + 3 * i]];
			m->tagstate[i].mfact = p[3 + 3 * i] / 1000.0;
			m->tagstate[i].nmaster = p[4 + 3 * i];
		}
		if (p[0] & TAGMASK)
			m->tagset[m->seltags] = p[0] & TAGMASK;
		for (i = 0; i < LENGTH(tags) - 1 && !(m->tagset[m->seltags] & 1 << i); i++);
		m->curtag = i;
		m->lt[m->sellt] = m->tagstate[i].lt;
		m->mfact = m->tagstate[i].mfact;
		m->nmaster = m->tagstate[i].nmaster;
		for (sorted = NULL, c = m->clients; c; c = next) {
			next = c->next;
			for (t = &sorted; *t && (*t)->order <= c->order; t = &(*t)->next);
			c->next = *t;
			*t = c;
		}
		m->clients = sorted;
		for (sorted = NULL, c = m->stack; c; c = next) { /* focus history */
			next = c->snext;
			for (t = &sorted; *t && (*t)->rank <= c->rank; t = &(*t)->snext);
			c->snext = *t;
			*t = c;
		}
		m->stack = sorted;
		for (m->sel = m->stack; m->sel && !ISVISIBLE(m->sel); m->sel = m->sel->snext);
		if (p[1])
			s = m;
	}
	if (s) {
		unfocus(selmon->sel, 0);
		selmon = s;
		focus(NULL);
		arrange(NULL);
	}
}
