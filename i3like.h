/* See LICENSE file for copyright and license details.
 *
 * i3-style behaviour on top of vanilla dwm: declarations.
 * Included by dwm.c just before config.h, so config.h can bind these. */

enum { DirLeft, DirDown, DirUp, DirRight };
enum { ModeDefault, ModeResize };
enum { TrayManager, TraySelection, TrayOpcode, TrayOrientation,
       XEmbed, XEmbedInfo, StateClient, StateRoot, XLast };

typedef struct Icon Icon;
struct Icon {
	Window win;
	Icon *next;
};

/* bindable from config.h */
static void focusdir(const Arg *arg);          /* i3: focus left|down|up|right */
static void movedir(const Arg *arg);           /* i3: move left|down|up|right */
static void resizedir(const Arg *arg);         /* i3: resize shrink|grow */
static void focusmodetoggle(const Arg *arg);   /* i3: focus mode_toggle */
static void togglefullscreen(const Arg *arg);  /* i3: fullscreen toggle */
static void togglesplit(const Arg *arg);       /* i3: layout toggle split */
static void setmode(const Arg *arg);           /* i3: mode "..." */
static void restart(const Arg *arg);           /* i3: restart */

/* layouts */
static void bstack(Monitor *m);
static void split(Monitor *m, int rows);

/* internal */
static void attachafter(Client *c);
static int barwidth(Monitor *m);
static const char *barsymbol(Monitor *m);
static Client *clientindir(int dir, int wrap);
static Monitor *monindir(int dir);
static void loadtag(Monitor *m);
static void savetag(Monitor *m);
static unsigned int showntags(Monitor *m);
static void restoreclient(Client *c);
static void restoreroot(void);
static void savestate(void);
static void traysetup(void);
static void traycleanup(void);
static void traydock(Window w);
static void trayremove(Window w);
static void trayupdate(void);
static void traymap(Window w);
static Icon *wintoicon(Window w);
static void reparentnotify(XEvent *e);

static Atom xatom[XLast];
static Window traywin;
static Icon *icons;
static int mode = ModeDefault;
static int restarting = 0;
