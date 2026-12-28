/* Taken from https://github.com/djpohly/dwl/issues/466 */
#define COLOR(hex)    { ((hex >> 24) & 0xFF) / 255.0f, \
                        ((hex >> 16) & 0xFF) / 255.0f, \
                        ((hex >> 8) & 0xFF) / 255.0f, \
                        (hex & 0xFF) / 255.0f }
/* appearance */
static const int sloppyfocus               = 1;  /* focus follows mouse */
static const int bypass_surface_visibility = 0;  /* 1 means idle inhibitors will disable idle tracking even if it's surface isn't visible  */
static const unsigned int borderpx         = 2;  /* border pixel of windows */
static const unsigned int snap             = 32; /* snap pixel */
static const float rootcolor[]             = COLOR(0x222222ff);
static const float bordercolor[]           = COLOR(0x40494255);
static const float focuscolor[]            = COLOR(0xa7ebc0ee);
static const float urgentcolor[]           = COLOR(0xff0000ff);
/* This conforms to the xdg-protocol. Set the alpha to zero to restore the old behavior */
static const float fullscreen_bg[]         = {0.0f, 0.0f, 0.0f, 1.0f}; /* You can also use glsl colors */

/* tagging - TAGCOUNT must be no greater than 31 */
#define TAGCOUNT (10)

/* logging */
static int log_level = WLR_ERROR;

static const Rule rules[] = {
    { "green.impala", NULL, 0, 1, -1 },
    { "green.bluetui", NULL, 0, 1, -1 },
    { "green.scratchpad", NULL, 0, 1, -1 },
    { "waypaper", NULL, 0, 1, -1 },
    { "com.mullvad.tui", NULL, 0, 1, -1 },
};

/* Matching Mango's equal-sized default layout and dropdown controls. */
static void fair(Monitor *m);
static void cyclesetlayout(const Arg *arg);
static void togglescratch(const Arg *arg);
static void movefloating(const Arg *arg);
/* layout(s) */
static const Layout layouts[] = {
	/* symbol     arrange function */
	{ " Fair", fair },
	{ " Tile", tile },
	{ " Float", NULL },    /* no layout function means floating behavior */
	{ " Monocle", monocle },
};

/* monitors */
/* (x=-1, y=-1) is reserved as an "autoconfigure" monitor position indicator
 * WARNING: negative values other than (-1, -1) cause problems with Xwayland clients due to
 * https://gitlab.freedesktop.org/xorg/xserver/-/issues/899 */
static const MonitorRule monrules[] = {
   /* name        mfact  nmaster scale layout       rotate/reflect                x    y
    * example of a HiDPI laptop monitor:
    { "eDP-1",    0.5f,  1,      2,    &layouts[0], WL_OUTPUT_TRANSFORM_NORMAL,   -1,  -1 }, */
	{ "eDP-1",    0.5f, 1, 1.35f, &layouts[0], WL_OUTPUT_TRANSFORM_NORMAL, -1, -1 },
	{ NULL,       0.5f, 1,      1,    &layouts[0], WL_OUTPUT_TRANSFORM_NORMAL,   -1,  -1 },
	/* default monitor rule: can be changed but cannot be eliminated; at least one monitor rule must exist */
};

/* keyboard */
static const struct xkb_rule_names xkb_rules = {
	/* can specify fields: rules, model, layout, variant, options */
	/* example:
	.options = "ctrl:nocaps",
	*/
	.layout = "us",
	.options = NULL,
};

static const int repeat_rate = 25;
static const int repeat_delay = 600;

/* Trackpad */
static const int tap_to_click = 1;
static const int tap_and_drag = 1;
static const int drag_lock = 1;
static const int natural_scrolling = 0;
static const int disable_while_typing = 1;
static const int left_handed = 0;
static const int middle_button_emulation = 0;
/* You can choose between:
LIBINPUT_CONFIG_SCROLL_NO_SCROLL
LIBINPUT_CONFIG_SCROLL_2FG
LIBINPUT_CONFIG_SCROLL_EDGE
LIBINPUT_CONFIG_SCROLL_ON_BUTTON_DOWN
*/
static const enum libinput_config_scroll_method scroll_method = LIBINPUT_CONFIG_SCROLL_2FG;

/* You can choose between:
LIBINPUT_CONFIG_CLICK_METHOD_NONE
LIBINPUT_CONFIG_CLICK_METHOD_BUTTON_AREAS
LIBINPUT_CONFIG_CLICK_METHOD_CLICKFINGER
*/
static const enum libinput_config_click_method click_method = LIBINPUT_CONFIG_CLICK_METHOD_BUTTON_AREAS;

/* You can choose between:
LIBINPUT_CONFIG_SEND_EVENTS_ENABLED
LIBINPUT_CONFIG_SEND_EVENTS_DISABLED
LIBINPUT_CONFIG_SEND_EVENTS_DISABLED_ON_EXTERNAL_MOUSE
*/
static const uint32_t send_events_mode = LIBINPUT_CONFIG_SEND_EVENTS_ENABLED;

/* You can choose between:
LIBINPUT_CONFIG_ACCEL_PROFILE_FLAT
LIBINPUT_CONFIG_ACCEL_PROFILE_ADAPTIVE
*/
static const enum libinput_config_accel_profile accel_profile = LIBINPUT_CONFIG_ACCEL_PROFILE_ADAPTIVE;
static const double accel_speed = 0.0;

/* You can choose between:
LIBINPUT_CONFIG_TAP_MAP_LRM -- 1/2/3 finger tap maps to left/right/middle
LIBINPUT_CONFIG_TAP_MAP_LMR -- 1/2/3 finger tap maps to left/middle/right
*/
static const enum libinput_config_tap_button_map button_map = LIBINPUT_CONFIG_TAP_MAP_LRM;

/* If you want to use the windows key for MODKEY, use WLR_MODIFIER_LOGO */
#define MODKEY WLR_MODIFIER_LOGO

#define TAGKEYS(KEY,TAG) \
    { MODKEY, KEY, view, {.ui = 1 << TAG} }, \
    { MODKEY|WLR_MODIFIER_CTRL, KEY, tag, {.ui = 1 << TAG} }, \
    { MODKEY|WLR_MODIFIER_SHIFT, KEY, toggleview, {.ui = 1 << TAG} }, \
    { MODKEY|WLR_MODIFIER_CTRL|WLR_MODIFIER_SHIFT, KEY, toggletag, {.ui = 1 << TAG} }

/* helper for spawning shell commands in the pre dwm-5.0 fashion */
#define SHCMD(cmd) { .v = (const char*[]){ "/bin/sh", "-c", cmd, NULL } }

/* commands */
static const char *termcmd[] = { "foot", NULL };
static const char *scratchcmd[] = { "green.scratchpad", "foot", "--app-id", "green.scratchpad", NULL };
static const char *impalacmd[] = { "green.impala", "foot", "--app-id", "green.impala", "-e", "sudo", "-n", "impala", NULL };
static const char *bluetoothcmd[] = { "green.bluetui", "foot", "--app-id", "green.bluetui", "-e", "bluetui", NULL };
static const char *wallpapercmd[] = { "waypaper", "/home/green/.local/opt/desktop-tools/bin/waypaper", NULL };
static const Key keys[] = {
    { MODKEY, XKB_KEY_Return, spawn, {.v = termcmd} },
    { MODKEY, XKB_KEY_b, spawn, SHCMD("librewolf-open") },
    { MODKEY, XKB_KEY_e, spawn, SHCMD("thunar") },
    { MODKEY, XKB_KEY_c, spawn, SHCMD("pkill -x rofi || rofi-launcher") },
    { MODKEY, XKB_KEY_i, togglescratch, {.v = impalacmd} },
    { MODKEY, XKB_KEY_o, togglescratch, {.v = bluetoothcmd} },
    { MODKEY, XKB_KEY_Tab, togglescratch, {.v = scratchcmd} },
    { MODKEY, XKB_KEY_w, togglescratch, {.v = wallpapercmd} },
    { MODKEY, XKB_KEY_q, killclient, {0} },
    { MODKEY, XKB_KEY_m, togglefullscreen, {0} },
    { MODKEY, XKB_KEY_f, setlayout, {.v = &layouts[3]} },
    { MODKEY, XKB_KEY_t, togglefloating, {0} },
    { MODKEY, XKB_KEY_r, cyclesetlayout, {0} },
    { WLR_MODIFIER_ALT, XKB_KEY_Tab, focusstack, {.i = 1} },
    { MODKEY, XKB_KEY_Left, focusdir, {.ui = 0} },
    { MODKEY, XKB_KEY_Right, focusdir, {.ui = 1} },
    { MODKEY, XKB_KEY_Up, focusdir, {.ui = 2} },
    { MODKEY, XKB_KEY_Down, focusdir, {.ui = 3} },
    { MODKEY|WLR_MODIFIER_SHIFT, XKB_KEY_Left, movefloating, {.ui = 0} },
    { MODKEY|WLR_MODIFIER_SHIFT, XKB_KEY_Right, movefloating, {.ui = 1} },
    { MODKEY|WLR_MODIFIER_SHIFT, XKB_KEY_Up, movefloating, {.ui = 2} },
    { MODKEY|WLR_MODIFIER_SHIFT, XKB_KEY_Down, movefloating, {.ui = 3} },
    { MODKEY|WLR_MODIFIER_SHIFT, XKB_KEY_S, spawn, SHCMD("screenshot") },
    { MODKEY|WLR_MODIFIER_SHIFT, XKB_KEY_Q, quit, {0} },
    { MODKEY, XKB_KEY_l, spawn, SHCMD("/home/green/.local/libexec/gtklock --daemonize") },
    { 0, XKB_KEY_XF86AudioRaiseVolume, spawn, SHCMD("volume-osd raise") },
    { 0, XKB_KEY_XF86AudioLowerVolume, spawn, SHCMD("volume-osd lower") },
    { 0, XKB_KEY_XF86AudioMute, spawn, SHCMD("volume-osd mute-toggle") },
    { 0, XKB_KEY_XF86AudioMicMute, spawn, SHCMD("mic-mute-osd") },
    { 0, XKB_KEY_XF86MonBrightnessUp, spawn, SHCMD("brightness-osd raise") },
    { 0, XKB_KEY_XF86MonBrightnessDown, spawn, SHCMD("brightness-osd lower") },
    { 0, XKB_KEY_XF86AudioNext, spawn, SHCMD("playerctl next") },
    { 0, XKB_KEY_XF86AudioPlay, spawn, SHCMD("playerctl play-pause") },
    { 0, XKB_KEY_XF86AudioPrev, spawn, SHCMD("playerctl previous") },
    TAGKEYS(XKB_KEY_1,0), TAGKEYS(XKB_KEY_2,1), TAGKEYS(XKB_KEY_3,2),
    TAGKEYS(XKB_KEY_4,3), TAGKEYS(XKB_KEY_5,4), TAGKEYS(XKB_KEY_6,5),
    TAGKEYS(XKB_KEY_7,6), TAGKEYS(XKB_KEY_8,7), TAGKEYS(XKB_KEY_9,8), TAGKEYS(XKB_KEY_0,9),
#define CHVT(n) { WLR_MODIFIER_CTRL|WLR_MODIFIER_ALT, XKB_KEY_F##n, chvt, {.ui = n} }
    CHVT(1),CHVT(2),CHVT(3),CHVT(4),CHVT(5),CHVT(6),CHVT(7),CHVT(8),CHVT(9),CHVT(10),CHVT(11),CHVT(12),
};

static const Button buttons[] = {
	{ MODKEY, BTN_LEFT,   moveresize,     {.ui = CurMove} },
	{ MODKEY, BTN_MIDDLE, togglefloating, {0} },
	{ MODKEY, BTN_RIGHT,  moveresize,     {.ui = CurResize} },
};

static const Axis axes[] = {
	{ MODKEY, AxisUp,   spawn, SHCMD("volume-up_EXAMPLE") },
	{ MODKEY, AxisDown, spawn, SHCMD("volume-down_EXAMPLE") },
};
