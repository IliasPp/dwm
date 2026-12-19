/* See LICENSE file for copyright and license details.
 *
 * Port of ~/.config/i3/config. Comments of the form "i3: ..." name the line
 * each setting comes from. After editing: Mod+Shift+c, then Mod+Shift+r. */

#include <X11/XF86keysym.h>

/* appearance: i3's default colours */
static const unsigned int borderpx  = 2;        /* border pixel of windows */
static const unsigned int snap      = 10;       /* snap pixel */
static const int showbar            = 1;        /* 0 means no bar */
static const int topbar             = 0;        /* i3: bar {} sits at the bottom */
static const int showtray           = 1;        /* system tray (nm-applet etc.) */
static const char *fonts[]          = { "monospace:size=8" };  /* i3: font pango:monospace 8 */
static const char *colors[][3]      = {
	/*               fg         bg         border   */
	[SchemeNorm] = { "#888888", "#222222", "#222222" }, /* other tags, unfocused windows */
	[SchemeSel]  = { "#ffffff", "#285577", "#285577" }, /* current tag, focused window */
	[SchemeUrg]  = { "#ffffff", "#900000", "#900000" }, /* urgent tag, resize mode */
	[SchemeBar]  = { "#ffffff", "#000000", "#000000" }, /* title and status text */
};

/* tagging (i3: $ws1 .. $ws10) */
static const char *tags[] = { "1", "2", "3", "4", "5", "6", "7", "8", "9", "10" };

static const Rule rules[] = {
	/* xprop(1):
	 *	WM_CLASS(STRING) = instance, class
	 *	WM_NAME(STRING) = title
	 */
	/* class      instance    title       tags mask     isfloating   monitor */
	{ NULL,       NULL,       NULL,       0,            0,           -1 },
	/* example:
	{ "Signal",   NULL,       NULL,       1 << 8,       0,           -1 }, */
};

/* layout(s) */
static const float mfact     = 0.5;  /* i3 splits 50/50 */
static const int nmaster     = 1;    /* number of clients in master area */
static const int resizehints = 0;    /* 0: tiled windows fill their space, as in i3 */
static const int lockfullscreen = 1; /* 1 will force focus on the fullscreen window */
static const int refreshrate = 120;  /* refresh rate (per second) for client move/resize */
static const unsigned int resizeppt = 10; /* i3: resize ... 10 px or 10 ppt (tiled) */
static const unsigned int resizepx  = 10; /* same, floating windows */
static const unsigned int movepx    = 10; /* step for moving floating windows */

static const Layout layouts[] = {
	/* symbol     arrange function */
	{ "[]=",      tile },    /* i3: split h. togglesplit() needs the first two here */
	{ "TTT",      bstack },  /* i3: split v */
	{ "[M]",      monocle }, /* i3: tabbed / stacking */
};

/* key definitions */
#define MODKEY Mod4Mask  /* i3: set $mod Mod4 */
#define TAGKEYS(KEY,TAG) \
	{ MODKEY,                       KEY,      view,           {.ui = 1 << TAG} }, \
	{ MODKEY|ControlMask,           KEY,      toggleview,     {.ui = 1 << TAG} }, \
	{ MODKEY|ShiftMask,             KEY,      tag,            {.ui = 1 << TAG} }, \
	{ MODKEY|ControlMask|ShiftMask, KEY,      toggletag,      {.ui = 1 << TAG} },

/* helper for spawning shell commands in the pre dwm-5.0 fashion */
#define SHCMD(cmd) { .v = (const char*[]){ "/bin/sh", "-c", cmd, NULL } }

/* runs bin/dwm-volume from the repo, so edits to it need no rebuild */
#define VOLUME(what) SHCMD("exec sh \"${XDG_CONFIG_HOME:-$HOME/.config}/dwm/bin/dwm-volume\" " what)

/* commands */
static char dmenumon[2] = "0"; /* component of dmenucmd, manipulated in spawn() */
static const char *dmenucmd[]  = { "dmenu_run", "-m", dmenumon, NULL };
static const char *termcmd[]   = { "alacritty", NULL };
static const char *exitcmd[]   = { "dwm-exit", NULL };
static const char *reloadcmd[] = { "alacritty", "-e", "dwm-rebuild", NULL };
static const char *redshift[]   = { "pkill", "-USR1", "-x", "redshift", NULL }; /* toggles it */
static const char *brightdown[] = { "brightnessctl", "set", "5%-", NULL };
static const char *brightup[]   = { "brightnessctl", "set", "5%+", NULL };

static const Key keys[] = {
	/* modifier                     key        function        argument */
	/* volume and brightness */
	{ 0, XF86XK_AudioRaiseVolume,   spawn, VOLUME("up") },
	{ 0, XF86XK_AudioLowerVolume,   spawn, VOLUME("down") },
	{ 0, XF86XK_AudioMute,          spawn, VOLUME("mute") },
	{ 0, XF86XK_AudioMicMute,       spawn, VOLUME("micmute") },
	{ 0, XK_F5,                     spawn, {.v = brightdown } },
	{ 0, XK_F6,                     spawn, {.v = brightup } },
	{ 0, XF86XK_MonBrightnessDown,  spawn, {.v = brightdown } },
	{ 0, XF86XK_MonBrightnessUp,    spawn, {.v = brightup } },
	{ MODKEY, XK_n,                 spawn, {.v = redshift } }, /* night colours off/on */

	/* programs */
	{ MODKEY,                       XK_Return, spawn,          {.v = termcmd } },
	{ MODKEY,                       XK_d,      spawn,          {.v = dmenucmd } },
	{ MODKEY|ShiftMask,             XK_q,      killclient,     {0} },

	/* focus */
	{ MODKEY,                       XK_j,         focusdir,    {.i = DirLeft } },
	{ MODKEY,                       XK_k,         focusdir,    {.i = DirDown } },
	{ MODKEY,                       XK_l,         focusdir,    {.i = DirUp } },
	{ MODKEY,                       XK_semicolon, focusdir,    {.i = DirRight } },
	{ MODKEY,                       XK_Left,      focusdir,    {.i = DirLeft } },
	{ MODKEY,                       XK_Down,      focusdir,    {.i = DirDown } },
	{ MODKEY,                       XK_Up,        focusdir,    {.i = DirUp } },
	{ MODKEY,                       XK_Right,     focusdir,    {.i = DirRight } },

	/* move */
	{ MODKEY|ShiftMask,             XK_j,         movedir,     {.i = DirLeft } },
	{ MODKEY|ShiftMask,             XK_k,         movedir,     {.i = DirDown } },
	{ MODKEY|ShiftMask,             XK_l,         movedir,     {.i = DirUp } },
	{ MODKEY|ShiftMask,             XK_semicolon, movedir,     {.i = DirRight } },
	{ MODKEY|ShiftMask,             XK_Left,      movedir,     {.i = DirLeft } },
	{ MODKEY|ShiftMask,             XK_Down,      movedir,     {.i = DirDown } },
	{ MODKEY|ShiftMask,             XK_Up,        movedir,     {.i = DirUp } },
	{ MODKEY|ShiftMask,             XK_Right,     movedir,     {.i = DirRight } },

	/* layout */
	{ MODKEY,                       XK_h,      setlayout,      {.v = &layouts[0]} },
	{ MODKEY,                       XK_v,      setlayout,      {.v = &layouts[1]} },
	{ MODKEY,                       XK_s,      setlayout,      {.v = &layouts[2]} },
	{ MODKEY,                       XK_w,      setlayout,      {.v = &layouts[2]} },
	{ MODKEY,                       XK_e,      togglesplit,    {0} },
	{ MODKEY,                       XK_f,      togglefullscreen, {0} },
	{ MODKEY|ShiftMask,             XK_space,  togglefloating, {0} },
	{ MODKEY,                       XK_space,  focusmodetoggle, {0} },
	{ MODKEY,                       XK_r,      setmode,        {.i = ModeResize } },

	/* workspaces */
	TAGKEYS(                        XK_1,                      0)
	TAGKEYS(                        XK_2,                      1)
	TAGKEYS(                        XK_3,                      2)
	TAGKEYS(                        XK_4,                      3)
	TAGKEYS(                        XK_5,                      4)
	TAGKEYS(                        XK_6,                      5)
	TAGKEYS(                        XK_7,                      6)
	TAGKEYS(                        XK_8,                      7)
	TAGKEYS(                        XK_9,                      8)
	TAGKEYS(                        XK_0,                      9)

	/* session */
	{ MODKEY|ShiftMask,             XK_c,      spawn,          {.v = reloadcmd } }, /* i3: reload */
	{ MODKEY|ShiftMask,             XK_r,      restart,        {0} },
	{ MODKEY|ShiftMask,             XK_e,      spawn,          {.v = exitcmd } },
	{ MODKEY|ControlMask|ShiftMask, XK_e,      quit,           {0} },        /* exit without asking */

	/* dwm only, on keys the i3 config leaves free */
	{ MODKEY,                       XK_z,      zoom,           {0} },        /* swap with master */
	{ MODKEY,                       XK_i,      incnmaster,     {.i = +1 } }, /* one more master */
	{ MODKEY|ShiftMask,             XK_i,      incnmaster,     {.i = -1 } },
	{ MODKEY,                       XK_minus,  setmfact,       {.f = -0.05} }, /* narrower master */
	{ MODKEY,                       XK_equal,  setmfact,       {.f = +0.05} },
	{ MODKEY,                       XK_Tab,    view,           {0} },        /* previous tag */
	{ MODKEY,                       XK_b,      togglebar,      {0} },
	{ MODKEY,                       XK_comma,  focusmon,       {.i = -1 } },
	{ MODKEY,                       XK_period, focusmon,       {.i = +1 } },
	{ MODKEY|ShiftMask,             XK_comma,  tagmon,         {.i = -1 } },
	{ MODKEY|ShiftMask,             XK_period, tagmon,         {.i = +1 } },
};

/* i3: mode "resize" */
static const Key resizekeys[] = {
	{ 0,                            XK_j,         resizedir,   {.i = DirLeft } },  /* shrink width */
	{ 0,                            XK_k,         resizedir,   {.i = DirDown } },  /* grow height */
	{ 0,                            XK_l,         resizedir,   {.i = DirUp } },    /* shrink height */
	{ 0,                            XK_semicolon, resizedir,   {.i = DirRight } }, /* grow width */
	{ 0,                            XK_Left,      resizedir,   {.i = DirLeft } },
	{ 0,                            XK_Down,      resizedir,   {.i = DirDown } },
	{ 0,                            XK_Up,        resizedir,   {.i = DirUp } },
	{ 0,                            XK_Right,     resizedir,   {.i = DirRight } },
	{ 0,                            XK_Return,    setmode,     {.i = ModeDefault } },
	{ 0,                            XK_Escape,    setmode,     {.i = ModeDefault } },
	{ MODKEY,                       XK_r,         setmode,     {.i = ModeDefault } },
};

/* button definitions */
/* click can be ClkTagBar, ClkLtSymbol, ClkStatusText, ClkWinTitle, ClkClientWin, or ClkRootWin */
static const Button buttons[] = {
	/* click                event mask      button          function        argument */
	{ ClkLtSymbol,          0,              Button1,        togglesplit,    {0} },
	{ ClkLtSymbol,          0,              Button3,        setlayout,      {.v = &layouts[2]} },
	{ ClkWinTitle,          0,              Button2,        zoom,           {0} },
	{ ClkClientWin,         MODKEY,         Button1,        movemouse,      {0} }, /* i3: floating_modifier */
	{ ClkClientWin,         MODKEY,         Button2,        togglefloating, {0} },
	{ ClkClientWin,         MODKEY,         Button3,        resizemouse,    {0} },
	{ ClkTagBar,            0,              Button1,        view,           {0} },
	{ ClkTagBar,            0,              Button3,        toggleview,     {0} },
	{ ClkTagBar,            MODKEY,         Button1,        tag,            {0} },
	{ ClkTagBar,            MODKEY,         Button3,        toggletag,      {0} },
};
