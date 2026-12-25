/* user and group to drop privileges to */
static const char* user = "nobody";
static const char* group = "nogroup";

static const char* colorname[NUMCOLS] = {
  [BACKGROUND] = "#abb2bf", /* fallback screen background */
  [INIT] = "#14171c",       /* after initialization */
  [INPUT] = "#49919a",      /* during input */
  [INPUT_ALT] = "#56b6c2",  /* during input after a failed attempt */
  [FAILED] = "#be5046",     /* wrong password */
  [CAPS] = "#4889be",       /* CapsLock on */
  [CAPS_ALT] = "#61afef",   /* CapsLock on after a failed attempt */
};

/* Blur and pixelation (0 or 1, overridable via Xresources) */
static int blur = 1;
static int blurRadius = 5;
static int pixelation = 0;
static int pixelSize = 8;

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
  {"blur", INTEGER, &blur},
  {"blur_radius", INTEGER, &blurRadius},
  {"pixelation", INTEGER, &pixelation},
  {"pixel_size", INTEGER, &pixelSize},
};

/* treat a cleared input like a wrong password (color) */
static const int failonclear = 1;

/* dwm logo geometry (grid units) */
static const int logosize = 75;
static const int logow = 12; /* Grid width for center alignment */
static const int logoh = 6;  /* Grid height for center alignment */

static XRectangle rectangles[9] = {
  {0, 3, 1, 3}, {1, 3, 2, 1}, {0, 5, 8, 1}, {3, 0, 1, 5},  {5, 3, 1, 2},
  {7, 3, 1, 2}, {8, 3, 4, 1}, {9, 4, 1, 2}, {11, 4, 1, 2},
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
