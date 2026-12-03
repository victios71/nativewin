/* nwin — minimal X11 window helper for Sea/Whale nativewin package
 * Protocol: argv commands, optional persistent mode via FIFO later.
 * Usage:
 *   nwin open TITLE W H          -> prints WINID on stdout
 *   nwin fill WINID R G B        -> fill window
 *   nwin rect WINID X Y W H R G B
 *   nwin title WINID TITLE
 *   nwin pump WINID MS           -> pump events up to MS ms; prints KEY/BTN/CLOSE lines
 *   nwin close WINID
 */
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdint.h>

static Display *dpy;
static int screen;
static GC gc;

static int ensure_dpy(void) {
  if (dpy) return 1;
  dpy = XOpenDisplay(NULL);
  if (!dpy) { fprintf(stderr, "nwin: cannot open display\n"); return 0; }
  screen = DefaultScreen(dpy);
  gc = DefaultGC(dpy, screen);
  return 1;
}

static Window parse_win(const char *s) {
  return (Window)strtoull(s, NULL, 0);
}

int main(int argc, char **argv) {
  if (argc < 2) {
    fprintf(stderr, "nwin open|fill|rect|title|pump|close ...\n");
    return 1;
  }
  const char *cmd = argv[1];
  if (strcmp(cmd, "open") == 0) {
    if (argc < 5) return 1;
    if (!ensure_dpy()) return 2;
    const char *title = argv[2];
    int w = atoi(argv[3]), h = atoi(argv[4]);
    if (w < 1) w = 320; if (h < 1) h = 240;
    Window win = XCreateSimpleWindow(dpy, RootWindow(dpy, screen),
      40, 40, (unsigned)w, (unsigned)h, 1,
      BlackPixel(dpy, screen), WhitePixel(dpy, screen));
    XStoreName(dpy, win, title);
    XSelectInput(dpy, win, ExposureMask | KeyPressMask | ButtonPressMask |
      StructureNotifyMask | PointerMotionMask);
    XMapWindow(dpy, win);
    XFlush(dpy);
    printf("%lu\n", (unsigned long)win);
    fflush(stdout);
    return 0;
  }
  if (!ensure_dpy()) return 2;
  if (strcmp(cmd, "fill") == 0 && argc >= 6) {
    Window win = parse_win(argv[2]);
    XColor col; col.red = atoi(argv[3])*257; col.green = atoi(argv[4])*257; col.blue = atoi(argv[5])*257;
    col.flags = DoRed|DoGreen|DoBlue;
    XAllocColor(dpy, DefaultColormap(dpy, screen), &col);
    XSetForeground(dpy, gc, col.pixel);
    XWindowAttributes wa; XGetWindowAttributes(dpy, win, &wa);
    XFillRectangle(dpy, win, gc, 0, 0, wa.width, wa.height);
    XFlush(dpy);
    return 0;
  }
  if (strcmp(cmd, "rect") == 0 && argc >= 10) {
    Window win = parse_win(argv[2]);
    int x=atoi(argv[3]), y=atoi(argv[4]), w=atoi(argv[5]), h=atoi(argv[6]);
    XColor col; col.red=atoi(argv[7])*257; col.green=atoi(argv[8])*257; col.blue=atoi(argv[9])*257;
    col.flags = DoRed|DoGreen|DoBlue;
    XAllocColor(dpy, DefaultColormap(dpy, screen), &col);
    XSetForeground(dpy, gc, col.pixel);
    XFillRectangle(dpy, win, gc, x, y, (unsigned)w, (unsigned)h);
    XFlush(dpy);
    return 0;
  }
  if (strcmp(cmd, "title") == 0 && argc >= 4) {
    Window win = parse_win(argv[2]);
    XStoreName(dpy, win, argv[3]);
    XFlush(dpy);
    return 0;
  }
  if (strcmp(cmd, "pump") == 0 && argc >= 3) {
    Window win = parse_win(argv[2]);
    int ms = argc >= 4 ? atoi(argv[3]) : 16;
    if (ms < 1) ms = 1;
    int fd = ConnectionNumber(dpy);
    fd_set fds; FD_ZERO(&fds); FD_SET(fd, &fds);
    struct timeval tv; tv.tv_sec = ms/1000; tv.tv_usec = (ms%1000)*1000;
    select(fd+1, &fds, NULL, NULL, &tv);
    while (XPending(dpy)) {
      XEvent ev; XNextEvent(dpy, &ev);
      if (ev.type == KeyPress) {
        KeySym ks; char buf[16]={0};
        XLookupString(&ev.xkey, buf, sizeof(buf)-1, &ks, NULL);
        printf("KEY %lu %s\n", (unsigned long)ks, buf);
      } else if (ev.type == ButtonPress) {
        printf("BTN %d %d %d\n", ev.xbutton.button, ev.xbutton.x, ev.xbutton.y);
      } else if (ev.type == ClientMessage || (ev.type == DestroyNotify && ev.xdestroywindow.window == win)) {
        printf("CLOSE\n");
      } else if (ev.type == MotionNotify) {
        printf("MOVE %d %d\n", ev.xmotion.x, ev.xmotion.y);
      }
    }
    fflush(stdout);
    return 0;
  }
  if (strcmp(cmd, "close") == 0 && argc >= 3) {
    Window win = parse_win(argv[2]);
    XDestroyWindow(dpy, win);
    XFlush(dpy);
    return 0;
  }
  fprintf(stderr, "nwin: unknown command\n");
  return 1;
}
