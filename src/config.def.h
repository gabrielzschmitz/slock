/* user and group to drop privileges to */
static const char* user = "nobody";
static const char* group = "nogroup";

static const char* colorname[NUMCOLS] = {
  [BACKGROUND] = "#abb2bf",    /* fallback screen background */
  [INIT] = "#abb2bf",          /* after initialization */
  [INPUT] = "#49919a",         /* during input */
  [INPUT_ALT] = "#56b6c2",     /* during input after a failed attempt */
  [FAILED] = "#be5046",        /* wrong password */
  [CAPS] = "#4889be",          /* CapsLock on */
  [CAPS_ALT] = "#61afef",      /* CapsLock on after a failed attempt */
  [BACKSPACE] = "#7560d3",     /* Backspace */
  [BACKSPACE_ALT] = "#8677cf", /* Alt+Backspace */
};

/* Blur and pixelation (0 or 1, overridable via Xresources) */
static int blur = 0;
static int blurRadius = 10;
static int pixelation = 1;
static int pixelSize = 24;
/* Background darkening: 0 disables, 255 gives black. */
static int darkFilter = 85;

/*
 * Xresources preferences to load at startup
 */
ResourcePref resources[] = {
  {"background", STRING, &colorname[BACKGROUND]},
  {"init", STRING, &colorname[INIT]},
  {"input", STRING, &colorname[INPUT]},
  {"input_alt", STRING, &colorname[INPUT_ALT]},
  {"failed", STRING, &colorname[FAILED]},
  {"caps", STRING, &colorname[CAPS]},
  {"caps_alt", STRING, &colorname[CAPS_ALT]},
  {"backspace", STRING, &colorname[BACKSPACE]},
  {"backspace_alt", STRING, &colorname[BACKSPACE_ALT]},
  {"blur", INTEGER, &blur},
  {"blur_radius", INTEGER, &blurRadius},
  {"pixelation", INTEGER, &pixelation},
  {"pixel_size", INTEGER, &pixelSize},
  {"dark_filter", INTEGER, &darkFilter},
};

/* treat a cleared input like a wrong password (color) */
static const int failonclear = 1;

/* time in seconds to cancel lock with mouse movement */
static const int timetocancel = 5;

/* Custom GZS logo geometry (grid units) */
static const int logosize = 50;
static const int logow = 23; /* Grid width for center alignment */
static const int logoh = 12; /* Grid height for center alignment */

/* Per-segment HSL lightness offset from the active logo color (-255 to 255). */
/* Subtle shades: █=0, ▓=-8, ▒=-16, ░=-24. */
/* LOGO :=
+----------------------+
|      █▓▒░            |
|     █░               |
|     █░ ▓█            |
|      █▓▒░            |
|          █▓▒░        |
|            ▓         |
|           ▒          |
|          █▓▒░        |
|              █▓▒     |
|             █▒       |
|               ▒░     |
|             █▓▒      |
+----------------------+
*/
static LogoRect rectangles[] = {
  {7, 0, 1, 1, 0},     {8, 0, 1, 1, 0},    {9, 0, 1, 1, -16},
  {10, 0, 1, 1, -24},  {6, 1, 1, 1, 0},    {7, 1, 1, 1, -24},
  {6, 2, 1, 1, 0},     {7, 2, 1, 1, -24},  {9, 2, 1, 1, -8},
  {10, 2, 1, 1, 0},    {7, 3, 1, 1, 0},    {8, 3, 1, 1, -8},
  {9, 3, 1, 1, -16},   {10, 3, 1, 1, -24}, {11, 4, 1, 1, 0},
  {12, 4, 1, 1, -8},   {13, 4, 1, 1, -16}, {14, 4, 1, 1, -24},
  {13, 5, 1, 1, -8},   {12, 6, 1, 1, -16}, {11, 7, 1, 1, 0},
  {12, 7, 1, 1, -8},   {13, 7, 1, 1, -16}, {14, 7, 1, 1, -24},
  {15, 8, 1, 1, 0},    {16, 8, 1, 1, -8},  {17, 8, 1, 1, -16},
  {14, 9, 1, 1, 0},    {15, 9, 1, 1, -16}, {16, 10, 1, 1, -16},
  {17, 10, 1, 1, -24}, {14, 11, 1, 1, 0},  {15, 11, 1, 1, -8},
  {16, 11, 1, 1, -16},
};

/* Media keys handled while locked (masks match dwm keybindings) */
static MediaKey media_keys[] = {
  {0, XF86XK_AudioLowerVolume, "pamixer --allow-boost -d 5"},
  {0, XF86XK_AudioMute, "pamixer -t"},
  {0, XF86XK_AudioRaiseVolume, "pamixer --allow-boost -i 5"},
  {0, XF86XK_MonBrightnessUp, "brightnessctl set 10%+"},
  {0, XF86XK_MonBrightnessDown, "brightnessctl set 10%-"},
  {0, XF86XK_AudioPlay, "mediatoggle play-pause"},
  {0, XF86XK_AudioPause, "mediatoggle play-pause"},
  {0, XF86XK_AudioNext, "mediatoggle next"},
  {0, XF86XK_AudioPrev, "mediatoggle previous"},
  {Mod4Mask, XF86XK_AudioLowerVolume, "mediatoggle volume-down"},
  {Mod4Mask, XF86XK_AudioMute, "mediatoggle mute"},
  {Mod4Mask, XF86XK_AudioRaiseVolume, "mediatoggle volume-up"},
};
