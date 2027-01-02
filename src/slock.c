/* See LICENSE file for license details. */
#define _XOPEN_SOURCE 500
#if HAVE_SHADOW_H
#include <shadow.h>
#endif

#include <Imlib2.h>
#include <X11/XF86keysym.h>
#include <X11/XKBlib.h>
#include <X11/Xlib.h>
#include <X11/Xresource.h>
#include <X11/Xutil.h>
#include <X11/extensions/Xinerama.h>
#include <X11/extensions/Xrandr.h>
#include <X11/keysym.h>
#include <ctype.h>
#include <errno.h>
#include <grp.h>
#include <math.h>
#include <pwd.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#include "util.h"

char* argv0;

static struct timespec locktime;

enum {
  BACKGROUND,
  INIT,
  INPUT,
  INPUT_ALT,
  FAILED,
  CAPS,
  CAPS_ALT,
  BACKSPACE,
  BACKSPACE_ALT,
  NUMCOLS
};

/* Xresources preferences */
enum resource_type { STRING = 0, INTEGER = 1, FLOAT = 2 };

typedef struct {
  char* name;
  enum resource_type type;
  void* dst;
} ResourcePref;

typedef struct {
  unsigned int mask;
  KeySym keysym;
  const char* cmd;
} MediaKey;

typedef struct {
  int x, y, width, height, lightness;
} LogoRect;

#include "config.h"

static uid_t owner_uid, drop_uid;
static gid_t owner_gid, drop_gid;
static unsigned int numlockmask;
static char* owner_name;
static char* owner_home;

struct lock {
  int screen;
  Window root, win;
  Pixmap pmap, bgmap;
  unsigned long colors[NUMCOLS];
  int x, y;
  int xoff, yoff, mw, mh;
  GC gc;
  XRectangle rectangles[LEN(rectangles)];
};

struct xrandr {
  int active;
  int evbase;
  int errbase;
};

Imlib_Image image;

static void die(const char* errstr, ...) {
  va_list ap;

  va_start(ap, errstr);
  vfprintf(stderr, errstr, ap);
  va_end(ap);
  exit(1);
}

#ifdef __linux__
#include <fcntl.h>
#include <linux/oom.h>

static void dontkillme(void) {
  FILE* f;
  const char oomfile[] = "/proc/self/oom_score_adj";

  if (!(f = fopen(oomfile, "w"))) {
    if (errno == ENOENT) return;
    die("slock: fopen %s: %s\n", oomfile, strerror(errno));
  }
  fprintf(f, "%d", OOM_SCORE_ADJ_MIN);
  if (fclose(f)) die("slock: fclose %s: %s\n", oomfile, strerror(errno));
}
#endif

static const char* gethash(void) {
  const char* hash;
  struct passwd* pw;

  /* Check if the current user has a password entry */
  errno = 0;
  if (!(pw = getpwuid(getuid()))) {
    if (errno)
      die("slock: getpwuid: %s\n", strerror(errno));
    else
      die("slock: cannot retrieve password entry\n");
  }
  hash = pw->pw_passwd;

#if HAVE_SHADOW_H
  if (!strcmp(hash, "x")) {
    struct spwd* sp;
    if (!(sp = getspnam(pw->pw_name)))
      die(
        "slock: getspnam: cannot retrieve shadow entry. "
        "Make sure to suid or sgid slock.\n");
    hash = sp->sp_pwdp;
  }
#else
  if (!strcmp(hash, "*")) {
#ifdef __OpenBSD__
    if (!(pw = getpwuid_shadow(getuid())))
      die(
        "slock: getpwnam_shadow: cannot retrieve shadow entry. "
        "Make sure to suid or sgid slock.\n");
    hash = pw->pw_passwd;
#else
    die(
      "slock: getpwuid: cannot retrieve shadow entry. "
      "Make sure to suid or sgid slock.\n");
#endif /* __OpenBSD__ */
  }
#endif /* HAVE_SHADOW_H */

  return hash;
}

static void resizerectangles(struct lock* lock) {
  int i;

  for (i = 0; i < LEN(rectangles); i++) {
    lock->rectangles[i].x = (rectangles[i].x * logosize) + lock->xoff +
                            (lock->mw / 2) - (logow / 2 * logosize);
    lock->rectangles[i].y = (rectangles[i].y * logosize) + lock->yoff +
                            (lock->mh / 2) - (logoh / 2 * logosize);
    lock->rectangles[i].width = rectangles[i].width * logosize;
    lock->rectangles[i].height = rectangles[i].height * logosize;
  }
}

static void rgbtohsl(const XColor* color, double* h, double* s, double* l) {
  double r = color->red / 65535.0;
  double g = color->green / 65535.0;
  double b = color->blue / 65535.0;
  double max = fmax(r, fmax(g, b));
  double min = fmin(r, fmin(g, b));
  double delta = max - min;

  *l = (max + min) / 2.0;
  if (delta == 0.0) {
    *h = *s = 0.0;
    return;
  }
  *s = delta / (1.0 - fabs(2.0 * *l - 1.0));
  if (max == r)
    *h = fmod((g - b) / delta, 6.0);
  else if (max == g)
    *h = (b - r) / delta + 2.0;
  else
    *h = (r - g) / delta + 4.0;
  *h /= 6.0;
  if (*h < 0.0) *h += 1.0;
}

static void hsltorgb(double h, double s, double l, XColor* color) {
  double c = (1.0 - fabs(2.0 * l - 1.0)) * s;
  double x = c * (1.0 - fabs(fmod(h * 6.0, 2.0) - 1.0));
  double m = l - c / 2.0;
  double r, g, b;

  if (h < 1.0 / 6.0)
    r = c, g = x, b = 0.0;
  else if (h < 2.0 / 6.0)
    r = x, g = c, b = 0.0;
  else if (h < 3.0 / 6.0)
    r = 0.0, g = c, b = x;
  else if (h < 4.0 / 6.0)
    r = 0.0, g = x, b = c;
  else if (h < 5.0 / 6.0)
    r = x, g = 0.0, b = c;
  else
    r = c, g = 0.0, b = x;

  color->red = (unsigned short)((r + m) * 65535.0 + 0.5);
  color->green = (unsigned short)((g + m) * 65535.0 + 0.5);
  color->blue = (unsigned short)((b + m) * 65535.0 + 0.5);
  color->flags = DoRed | DoGreen | DoBlue;
}

static void drawlogo(Display* dpy, struct lock* lock, int color) {
  int i, j, ncolors = 0, allocated[LEN(rectangles)];
  int lightness[LEN(rectangles)];
  unsigned long pixels[LEN(rectangles)];
  XColor base;
  double h, s, l;
  Colormap cmap = DefaultColormap(dpy, lock->screen);

  base.pixel = lock->colors[color];
  XQueryColor(dpy, cmap, &base);
  rgbtohsl(&base, &h, &s, &l);
  for (i = 0; i < LEN(rectangles); i++) {
    for (j = 0; j < ncolors; j++)
      if (lightness[j] == rectangles[i].lightness) break;
    if (j == ncolors) {
      XColor segment = {0};
      double segment_l = l + rectangles[i].lightness / 255.0;

      if (segment_l < 0.0) segment_l = 0.0;
      if (segment_l > 1.0) segment_l = 1.0;
      if (rectangles[i].lightness == 0) {
        pixels[j] = lock->colors[color];
        allocated[j] = 0;
      } else {
        segment.flags = DoRed | DoGreen | DoBlue;
        hsltorgb(h, s, segment_l, &segment);
        if (XAllocColor(dpy, cmap, &segment)) {
          pixels[j] = segment.pixel;
          allocated[j] = 1;
        } else {
          pixels[j] = lock->colors[color];
          allocated[j] = 0;
        }
      }
      lightness[j] = rectangles[i].lightness;
      ncolors++;
    }
    XSetForeground(dpy, lock->gc, pixels[j]);
    XFillRectangle(dpy, lock->win, lock->gc, lock->rectangles[i].x,
                   lock->rectangles[i].y, lock->rectangles[i].width,
                   lock->rectangles[i].height);
  }
  for (i = 0; i < ncolors; i++)
    if (allocated[i]) XFreeColors(dpy, cmap, &pixels[i], 1, 0);
  XSync(dpy, False);
}

static unsigned int cleanmask(unsigned int mask) {
  return mask & ~(LockMask | numlockmask);
}

/* Keyboard grab blocks dwm's passive grabs. Run configured commands as user. */
static void run_media_cmd(Display* dpy, const char* cmd) {
  pid_t pid, child;
  int status, xfd = ConnectionNumber(dpy);

  if (!cmd || !*cmd) return;
  if (seteuid(0) < 0) return;
  pid = fork();
  if (pid == 0) {
    char runtime_dir[64];
    char bus_address[128];

    if (initgroups(owner_name, owner_gid) < 0 || setgid(owner_gid) < 0 ||
        setuid(owner_uid) < 0)
      _exit(1);
    if (owner_home) setenv("HOME", owner_home, 1);
    setenv("USER", owner_name, 1);
    setenv("LOGNAME", owner_name, 1);
    snprintf(runtime_dir, sizeof(runtime_dir), "/run/user/%u",
             (unsigned int)owner_uid);
    setenv("XDG_RUNTIME_DIR", runtime_dir, 1);
    snprintf(bus_address, sizeof(bus_address), "unix:path=%s/bus", runtime_dir);
    if (access(bus_address + sizeof("unix:path=") - 1, F_OK) == 0)
      setenv("DBUS_SESSION_BUS_ADDRESS", bus_address, 1);
    child = fork();
    if (child < 0) _exit(1);
    if (child > 0) _exit(0);
    close(xfd);
    execl("/bin/sh", "sh", "-c", cmd, (char*)NULL);
    _exit(127);
  }
  if (pid > 0)
    while (waitpid(pid, &status, 0) < 0 && errno == EINTR);
  if (seteuid(drop_uid) < 0) die("slock: seteuid: %s\n", strerror(errno));
}

static void readpw(Display* dpy, struct xrandr* rr, struct lock** locks,
                   int nscreens, const char* hash) {
  XRRScreenChangeNotifyEvent* rre;
  char buf[32], passwd[256], *inputhash;
  int caps, num, screen, running, failure, oldc, input_alt, keycolor;
  unsigned int len, color, indicators;
  KeySym ksym;
  XEvent ev;

  len = 0;
  color = INIT;
  caps = 0;
  input_alt = 0;
  running = 1;
  failure = 0;
  oldc = INIT;

  if (XkbGetIndicatorState(dpy, XkbUseCoreKbd, &indicators))
    caps = indicators & 1;

  while (running && !XNextEvent(dpy, &ev)) {
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    running = !((now.tv_sec - locktime.tv_sec < timetocancel) &&
                (ev.type == MotionNotify));
    if (ev.type == KeyPress) {
      keycolor = -1;
      explicit_bzero(&buf, sizeof(buf));
      num = XLookupString(&ev.xkey, buf, sizeof(buf), &ksym, 0);
      if (IsKeypadKey(ksym)) {
        if (ksym == XK_KP_Enter)
          ksym = XK_Return;
        else if (ksym >= XK_KP_0 && ksym <= XK_KP_9)
          ksym = (ksym - XK_KP_0) + XK_0;
      }
      if (IsFunctionKey(ksym) || IsKeypadKey(ksym) || IsMiscFunctionKey(ksym) ||
          IsPFKey(ksym) || IsPrivateKeypadKey(ksym))
        continue;
      {
        int m;
        for (m = 0; m < LEN(media_keys); m++) {
          if (ksym == media_keys[m].keysym &&
              cleanmask(ev.xkey.state) == media_keys[m].mask) {
            run_media_cmd(dpy, media_keys[m].cmd);
            break;
          }
        }
        if (m < LEN(media_keys)) continue;
      }
      switch (ksym) {
        case XK_Return:
          passwd[len] = '\0';
          errno = 0;
          if (!(inputhash = crypt(passwd, hash)))
            fprintf(stderr, "slock: crypt: %s\n", strerror(errno));
          else
            running = !!strcmp(inputhash, hash);
          if (running) {
            XBell(dpy, 100);
            failure = 1;
            input_alt = !input_alt;
          }
          explicit_bzero(&passwd, sizeof(passwd));
          len = 0;
          break;
        case XK_Escape:
          explicit_bzero(&passwd, sizeof(passwd));
          len = 0;
          break;
        case XK_BackSpace:
          if (len) {
            passwd[--len] = '\0';
            keycolor = (ev.xkey.state & Mod1Mask) ? BACKSPACE_ALT : BACKSPACE;
          } else {
            keycolor = FAILED;
          }
          break;
        case XK_Caps_Lock:
          caps = !caps;
          break;
        default:
          if (num && !iscntrl((unsigned char)buf[0]) &&
              (len + num < sizeof(passwd))) {
            memcpy(passwd + len, buf, num);
            len += num;
          } else if (buf[0] == '\025') { /* ctrl-u clears input */
            explicit_bzero(&passwd, sizeof(passwd));
            len = 0;
          }
          break;
      }
      color = keycolor >= 0 ? keycolor
              : len         ? (caps ? (input_alt ? CAPS_ALT : CAPS)
                                    : (input_alt ? INPUT_ALT : INPUT))
                            : ((failure || failonclear) ? FAILED : INIT);
      if (running && oldc != color) {
        for (screen = 0; screen < nscreens; screen++) {
          if (locks[screen]->bgmap)
            XSetWindowBackgroundPixmap(dpy, locks[screen]->win,
                                       locks[screen]->bgmap);
          else {
            XSetWindowBackground(dpy, locks[screen]->win,
                                 locks[screen]->colors[BACKGROUND]);
            XClearWindow(dpy, locks[screen]->win);
          }
          drawlogo(dpy, locks[screen], color);
        }
        oldc = color;
      }
    } else if (rr->active && ev.type == rr->evbase + RRScreenChangeNotify) {
      rre = (XRRScreenChangeNotifyEvent*)&ev;
      for (screen = 0; screen < nscreens; screen++) {
        if (locks[screen]->win == rre->window) {
          int w =
            (rre->rotation == RR_Rotate_90 || rre->rotation == RR_Rotate_270)
              ? rre->height
              : rre->width;
          int h =
            (rre->rotation == RR_Rotate_90 || rre->rotation == RR_Rotate_270)
              ? rre->width
              : rre->height;

          XResizeWindow(dpy, locks[screen]->win, w, h);
          if (locks[screen]->bgmap)
            XSetWindowBackgroundPixmap(dpy, locks[screen]->win,
                                       locks[screen]->bgmap);
          else
            XSetWindowBackground(dpy, locks[screen]->win,
                                 locks[screen]->colors[BACKGROUND]);
          XClearWindow(dpy, locks[screen]->win);
          locks[screen]->x = locks[screen]->mw = w;
          locks[screen]->y = locks[screen]->mh = h;
          locks[screen]->xoff = locks[screen]->yoff = 0;
          resizerectangles(locks[screen]);
          drawlogo(dpy, locks[screen], color);
          break;
        }
      }
    } else {
      for (screen = 0; screen < nscreens; screen++)
        XRaiseWindow(dpy, locks[screen]->win);
    }
  }
}

static struct lock* lockscreen(Display* dpy, struct xrandr* rr, int screen) {
  char curs[] = {0, 0, 0, 0, 0, 0, 0, 0};
  int i, ptgrab, kbgrab, n;
  XineramaScreenInfo* info;
  struct lock* lock;
  XColor color, dummy;
  XSetWindowAttributes wa;
  Cursor invisible;

  if (dpy == NULL || screen < 0 || !(lock = malloc(sizeof(struct lock))))
    return NULL;

  lock->screen = screen;
  lock->root = RootWindow(dpy, lock->screen);
  lock->bgmap = None;

  if (image) {
    lock->bgmap = XCreatePixmap(
      dpy, lock->root, DisplayWidth(dpy, lock->screen),
      DisplayHeight(dpy, lock->screen), DefaultDepth(dpy, lock->screen));
    imlib_context_set_image(image);
    imlib_context_set_display(dpy);
    imlib_context_set_visual(DefaultVisual(dpy, lock->screen));
    imlib_context_set_colormap(DefaultColormap(dpy, lock->screen));
    imlib_context_set_drawable(lock->bgmap);
    imlib_render_image_on_drawable(0, 0);
  }

  for (i = 0; i < NUMCOLS; i++) {
    XAllocNamedColor(dpy, DefaultColormap(dpy, lock->screen), colorname[i],
                     &color, &dummy);
    lock->colors[i] = color.pixel;
  }

  lock->x = DisplayWidth(dpy, lock->screen);
  lock->y = DisplayHeight(dpy, lock->screen);
  if ((info = XineramaQueryScreens(dpy, &n))) {
    lock->xoff = info[0].x_org;
    lock->yoff = info[0].y_org;
    lock->mw = info[0].width;
    lock->mh = info[0].height;
    XFree(info);
  } else {
    lock->xoff = lock->yoff = 0;
    lock->mw = lock->x;
    lock->mh = lock->y;
  }
  lock->gc = XCreateGC(dpy, lock->root, 0, NULL);
  XSetLineAttributes(dpy, lock->gc, 1, LineSolid, CapButt, JoinMiter);

  /* init */
  wa.override_redirect = 1;
  wa.background_pixel = lock->colors[BACKGROUND];
  lock->win = XCreateWindow(dpy, lock->root, 0, 0, lock->x, lock->y, 0,
                            DefaultDepth(dpy, lock->screen), CopyFromParent,
                            DefaultVisual(dpy, lock->screen),
                            CWOverrideRedirect | CWBackPixel, &wa);
  if (lock->bgmap) XSetWindowBackgroundPixmap(dpy, lock->win, lock->bgmap);
  lock->pmap = XCreateBitmapFromData(dpy, lock->win, curs, 8, 8);
  invisible =
    XCreatePixmapCursor(dpy, lock->pmap, lock->pmap, &color, &color, 0, 0);
  XDefineCursor(dpy, lock->win, invisible);

  resizerectangles(lock);

  /* Try to grab mouse pointer *and* keyboard for 600ms, else fail the lock */
  for (i = 0, ptgrab = kbgrab = -1; i < 6; i++) {
    if (ptgrab != GrabSuccess) {
      ptgrab = XGrabPointer(
        dpy, lock->root, False,
        ButtonPressMask | ButtonReleaseMask | PointerMotionMask, GrabModeAsync,
        GrabModeAsync, None, invisible, CurrentTime);
    }
    if (kbgrab != GrabSuccess) {
      kbgrab = XGrabKeyboard(dpy, lock->root, True, GrabModeAsync,
                             GrabModeAsync, CurrentTime);
    }

    /* input is grabbed: we can lock the screen */
    if (ptgrab == GrabSuccess && kbgrab == GrabSuccess) {
      XMapRaised(dpy, lock->win);
      if (rr->active) XRRSelectInput(dpy, lock->win, RRScreenChangeNotifyMask);

      XSelectInput(dpy, lock->root, SubstructureNotifyMask);
      clock_gettime(CLOCK_MONOTONIC, &locktime);
      drawlogo(dpy, lock, INIT);
      return lock;
    }

    /* retry on AlreadyGrabbed but fail on other errors */
    if ((ptgrab != AlreadyGrabbed && ptgrab != GrabSuccess) ||
        (kbgrab != AlreadyGrabbed && kbgrab != GrabSuccess))
      break;

    usleep(100000);
  }

  /* we couldn't grab all input: fail out */
  if (ptgrab != GrabSuccess)
    fprintf(stderr, "slock: unable to grab mouse pointer for screen %d\n",
            screen);
  if (kbgrab != GrabSuccess)
    fprintf(stderr, "slock: unable to grab keyboard for screen %d\n", screen);
  return NULL;
}

int resource_load(XrmDatabase db, char* name, enum resource_type rtype,
                  void* dst) {
  char** sdst = dst;
  int* idst = dst;
  float* fdst = dst;

  char fullname[256];
  char fullclass[256];
  char* type;
  XrmValue ret;

  snprintf(fullname, sizeof(fullname), "%s.%s", "slock", name);
  snprintf(fullclass, sizeof(fullclass), "%s.%s", "Slock", name);
  fullname[sizeof(fullname) - 1] = fullclass[sizeof(fullclass) - 1] = '\0';

  XrmGetResource(db, fullname, fullclass, &type, &ret);
  if (ret.addr == NULL || type == NULL || strncmp("String", type, 64)) return 1;

  switch (rtype) {
    case STRING:
      *sdst = ret.addr;
      break;
    case INTEGER:
      *idst = (int)strtol(ret.addr, NULL, 10);
      break;
    case FLOAT:
      *fdst = strtof(ret.addr, NULL);
      break;
  }
  return 0;
}

void config_init(Display* dpy) {
  char* resm;
  XrmDatabase db;
  ResourcePref* p;

  XrmInitialize();
  resm = XResourceManagerString(dpy);
  if (!resm) return;

  db = XrmGetStringDatabase(resm);
  for (p = resources; p < resources + LEN(resources); p++)
    resource_load(db, p->name, p->type, p->dst);
}

static void usage(void) { die("usage: slock [-v]\n"); }

static void darken_image(int amount) {
  int i, count;
  uint32_t* pixels;
  unsigned int factor;

  if (!image || amount <= 0) return;
  if (amount > 255) amount = 255;
  imlib_context_set_image(image);
  count = imlib_image_get_width() * imlib_image_get_height();
  pixels = imlib_image_get_data();
  factor = 255 - amount;
  for (i = 0; i < count; i++) {
    uint32_t pixel = pixels[i];
    unsigned int alpha = pixel >> 24;
    unsigned int red = (pixel >> 16) & 0xff;
    unsigned int green = (pixel >> 8) & 0xff;
    unsigned int blue = pixel & 0xff;

    red = (red * factor + 127) / 255;
    green = (green * factor + 127) / 255;
    blue = (blue * factor + 127) / 255;
    pixels[i] = (alpha << 24) | (red << 16) | (green << 8) | blue;
  }
  imlib_image_put_back_data(pixels);
}

int main(int argc, char** argv) {
  struct xrandr rr;
  struct lock** locks;
  struct passwd* pwd;
  struct group* grp;
  XModifierKeymap* modmap;
  unsigned int i, j;
  int s, nlocks, nscreens;
  const char* hash;
  const char* sudo_uid;
  struct passwd* owner_pwd;
  Display* dpy;

  if (argc > 1 && !strcmp(argv[1], "-v")) {
    puts("slock-" VERSION);
    return 0;
  } else if (argc > 1) {
    usage();
  }

  owner_uid = getuid();
  owner_gid = getgid();
  sudo_uid = getenv("SUDO_UID");
  if (sudo_uid && *sudo_uid) {
    char* end;
    unsigned long uid = strtoul(sudo_uid, &end, 10);
    if (*end == '\0' && uid <= (unsigned long)(uid_t)-1) {
      owner_uid = (uid_t)uid;
      if (!(owner_pwd = getpwuid(owner_uid)))
        die("slock: getpwuid %lu: user entry not found\n", uid);
      owner_gid = owner_pwd->pw_gid;
    }
  }
  if (!(owner_pwd = getpwuid(owner_uid)))
    die("slock: getpwuid %u: user entry not found\n", (unsigned int)owner_uid);
  owner_gid = owner_pwd->pw_gid;
  owner_name = strdup(owner_pwd->pw_name);
  owner_home = strdup(owner_pwd->pw_dir);
  if (!owner_name || !owner_home) die("slock: out of memory\n");

  /* validate drop-user and -group */
  errno = 0;
  if (!(pwd = getpwnam(user)))
    die("slock: getpwnam %s: %s\n", user,
        errno ? strerror(errno) : "user entry not found");
  drop_uid = pwd->pw_uid;
  errno = 0;
  if (!(grp = getgrnam(group)))
    die("slock: getgrnam %s: %s\n", group,
        errno ? strerror(errno) : "group entry not found");
  drop_gid = grp->gr_gid;

#ifdef __linux__
  dontkillme();
#endif

  hash = gethash();
  errno = 0;
  if (!crypt("", hash)) die("slock: crypt: %s\n", strerror(errno));

  if (!(dpy = XOpenDisplay(NULL))) die("slock: cannot open display\n");

  numlockmask = 0;
  modmap = XGetModifierMapping(dpy);
  if (modmap) {
    for (i = 0; i < 8; i++)
      for (j = 0; j < modmap->max_keypermod; j++)
        if (modmap->modifiermap[i * modmap->max_keypermod + j] ==
            XKeysymToKeycode(dpy, XK_Num_Lock))
          numlockmask = 1U << i;
    XFreeModifiermap(modmap);
  }

  /* drop privileges */
  if (setgroups(0, NULL) < 0) die("slock: setgroups: %s\n", strerror(errno));
  if (setgid(drop_gid) < 0) die("slock: setgid: %s\n", strerror(errno));
  if (seteuid(drop_uid) < 0) die("slock: seteuid: %s\n", strerror(errno));

  config_init(dpy);

  /* Create screenshot image of the current desktop */
  {
    Screen* scr = ScreenOfDisplay(dpy, DefaultScreen(dpy));
    image = imlib_create_image(scr->width, scr->height);
    if (image) {
      imlib_context_set_image(image);
      imlib_context_set_display(dpy);
      imlib_context_set_visual(DefaultVisual(dpy, 0));
      imlib_context_set_drawable(RootWindow(dpy, XScreenNumberOfScreen(scr)));
      imlib_copy_drawable_to_image(0, 0, 0, scr->width, scr->height, 0, 0, 1);
      if (blur && blurRadius > 0) imlib_image_blur(blurRadius);
      if (pixelation && pixelSize > 0) {
        for (int y = 0; y < scr->height; y += pixelSize) {
          for (int x = 0; x < scr->width; x += pixelSize) {
            int red = 0, green = 0, blue = 0;
            Imlib_Color pixel, *pp = &pixel;

            for (int j = 0; j < pixelSize && y + j < scr->height; j++) {
              for (int i = 0; i < pixelSize && x + i < scr->width; i++) {
                imlib_image_query_pixel(x + i, y + j, pp);
                red += pixel.red;
                green += pixel.green;
                blue += pixel.blue;
              }
            }
            red /= pixelSize * pixelSize;
            green /= pixelSize * pixelSize;
            blue /= pixelSize * pixelSize;
            imlib_context_set_color(red, green, blue, pixel.alpha);
            imlib_image_fill_rectangle(x, y, pixelSize, pixelSize);
          }
        }
      }
      darken_image(darkFilter);
    }
  }

  /* check for Xrandr support */
  rr.active = XRRQueryExtension(dpy, &rr.evbase, &rr.errbase);

  /* get number of screens in display "dpy" and blank them */
  nscreens = ScreenCount(dpy);
  if (!(locks = calloc(nscreens, sizeof(struct lock*))))
    die("slock: out of memory\n");
  for (nlocks = 0, s = 0; s < nscreens; s++) {
    if ((locks[s] = lockscreen(dpy, &rr, s)) != NULL)
      nlocks++;
    else
      break;
  }

  if (image) {
    imlib_context_set_image(image);
    imlib_free_image();
    image = NULL;
  }
  XSync(dpy, 0);

  /* did we manage to lock everything? */
  if (nlocks != nscreens) return 1;

  /* everything is now blank. Wait for the correct password */
  readpw(dpy, &rr, locks, nscreens, hash);

  for (s = 0; s < nscreens; s++) {
    if (locks[s]->bgmap) XFreePixmap(dpy, locks[s]->bgmap);
    XFreeGC(dpy, locks[s]->gc);
  }

  XSync(dpy, 0);
  XCloseDisplay(dpy);
  return 0;
}
