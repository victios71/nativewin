/* nwin serve — SDL2 persistent runtime for Whale (Love2D-inspired)
 *
 * Start:  nwin serve [fifo_in] [fifo_out]
 * Default fifos: /tmp/nwin.in  /tmp/nwin.out
 *
 * Protocol (line commands on fifo_in, replies on fifo_out):
 *   OPEN title w h       -> OK id
 *   CLEAR r g b
 *   COLOR r g b [a]
 *   RECT x y w h
 *   RECTLINE x y w h
 *   CIRCLE x y r
 *   LINE x1 y1 x2 y2
 *   PRESENT
 *   PUMP ms              -> multi-line events, ends with END
 *   KEY name             -> 0|1
 *   MOUSE                -> x y buttons
 *   TITLE text
 *   CLOSE
 *   QUIT                 -> stops daemon
 */
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

static SDL_Window *win;
static SDL_Renderer *ren;
static Uint8 cr = 255, cg = 255, cb = 255, ca = 255;
static FILE *outf;

static void reply(const char *s) {
  if (!outf) return;
  fputs(s, outf);
  fputc('\n', outf);
  fflush(outf);
}

static int open_window(const char *title, int w, int h) {
  if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_TIMER) != 0) {
    reply("ERR SDL_Init");
    return 0;
  }
  if (w < 1) w = 640; if (h < 1) h = 480;
  if (win) { SDL_DestroyRenderer(ren); SDL_DestroyWindow(win); }
  win = SDL_CreateWindow(title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                         w, h, SDL_WINDOW_SHOWN);
  if (!win) { reply("ERR window"); return 0; }
  ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
  if (!ren) ren = SDL_CreateRenderer(win, -1, 0);
  SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
  SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
  SDL_RenderClear(ren);
  SDL_RenderPresent(ren);
  reply("OK 1");
  return 1;
}

static SDL_Keycode name_to_key(const char *n) {
  if (!n || !*n) return SDLK_UNKNOWN;
  if (strlen(n) == 1) return (SDL_Keycode)tolower((unsigned char)n[0]);
  if (!strcasecmp(n, "space")) return SDLK_SPACE;
  if (!strcasecmp(n, "return") || !strcasecmp(n, "enter")) return SDLK_RETURN;
  if (!strcasecmp(n, "escape") || !strcasecmp(n, "esc")) return SDLK_ESCAPE;
  if (!strcasecmp(n, "left")) return SDLK_LEFT;
  if (!strcasecmp(n, "right")) return SDLK_RIGHT;
  if (!strcasecmp(n, "up")) return SDLK_UP;
  if (!strcasecmp(n, "down")) return SDLK_DOWN;
  return SDLK_UNKNOWN;
}

static void handle_line(char *line) {
  while (*line == ' ' || *line == '\t') line++;
  char *nl = strchr(line, '\n'); if (nl) *nl = 0;
  if (!*line) return;

  if (!strncasecmp(line, "OPEN ", 5)) {
    char title[256]; int w = 640, h = 480;
    if (sscanf(line + 5, "%255s %d %d", title, &w, &h) >= 1)
      open_window(title, w, h);
    else reply("ERR args");
    return;
  }
  if (!strcasecmp(line, "CLOSE") || !strcasecmp(line, "QUIT")) {
    if (ren) SDL_DestroyRenderer(ren);
    if (win) SDL_DestroyWindow(win);
    ren = NULL; win = NULL;
    SDL_Quit();
    reply("OK");
    if (!strcasecmp(line, "QUIT")) exit(0);
    return;
  }
  if (!ren || !win) { reply("ERR no window"); return; }

  if (!strncasecmp(line, "CLEAR ", 6)) {
    int r, g, b;
    if (sscanf(line + 6, "%d %d %d", &r, &g, &b) == 3) {
      SDL_SetRenderDrawColor(ren, r, g, b, 255);
      SDL_RenderClear(ren);
      reply("OK");
    } else reply("ERR args");
    return;
  }
  if (!strncasecmp(line, "COLOR ", 6)) {
    int r, g, b, a = 255;
    int n = sscanf(line + 6, "%d %d %d %d", &r, &g, &b, &a);
    if (n >= 3) {
      cr = (Uint8)r; cg = (Uint8)g; cb = (Uint8)b; ca = (Uint8)a;
      SDL_SetRenderDrawColor(ren, cr, cg, cb, ca);
      reply("OK");
    } else reply("ERR args");
    return;
  }
  if (!strncasecmp(line, "RECT ", 5)) {
    int x, y, w, h;
    if (sscanf(line + 5, "%d %d %d %d", &x, &y, &w, &h) == 4) {
      SDL_SetRenderDrawColor(ren, cr, cg, cb, ca);
      SDL_Rect rc = { x, y, w, h };
      SDL_RenderFillRect(ren, &rc);
      reply("OK");
    } else reply("ERR args");
    return;
  }
  if (!strncasecmp(line, "RECTLINE ", 9)) {
    int x, y, w, h;
    if (sscanf(line + 9, "%d %d %d %d", &x, &y, &w, &h) == 4) {
      SDL_SetRenderDrawColor(ren, cr, cg, cb, ca);
      SDL_Rect rc = { x, y, w, h };
      SDL_RenderDrawRect(ren, &rc);
      reply("OK");
    } else reply("ERR args");
    return;
  }
  if (!strncasecmp(line, "LINE ", 5)) {
    int x1, y1, x2, y2;
    if (sscanf(line + 5, "%d %d %d %d", &x1, &y1, &x2, &y2) == 4) {
      SDL_SetRenderDrawColor(ren, cr, cg, cb, ca);
      SDL_RenderDrawLine(ren, x1, y1, x2, y2);
      reply("OK");
    } else reply("ERR args");
    return;
  }
  if (!strncasecmp(line, "CIRCLE ", 7)) {
    int cx, cy, rad;
    if (sscanf(line + 7, "%d %d %d", &cx, &cy, &rad) == 3) {
      SDL_SetRenderDrawColor(ren, cr, cg, cb, ca);
      for (int dy = -rad; dy <= rad; dy++)
        for (int dx = -rad; dx <= rad; dx++)
          if (dx * dx + dy * dy <= rad * rad)
            SDL_RenderDrawPoint(ren, cx + dx, cy + dy);
      reply("OK");
    } else reply("ERR args");
    return;
  }
  if (!strcasecmp(line, "PRESENT")) {
    SDL_RenderPresent(ren);
    reply("OK");
    return;
  }
  if (!strncasecmp(line, "TITLE ", 6)) {
    SDL_SetWindowTitle(win, line + 6);
    reply("OK");
    return;
  }
  if (!strncasecmp(line, "PUMP ", 5) || !strcasecmp(line, "PUMP")) {
    int ms = 16;
    sscanf(line, "PUMP %d", &ms);
    if (ms < 0) ms = 0;
    SDL_Event e;
    Uint32 start = SDL_GetTicks();
    do {
      while (SDL_PollEvent(&e)) {
        if (e.type == SDL_QUIT) fprintf(outf, "QUIT\n");
        else if (e.type == SDL_KEYDOWN)
          fprintf(outf, "KEYDOWN %s\n", SDL_GetKeyName(e.key.keysym.sym));
        else if (e.type == SDL_KEYUP)
          fprintf(outf, "KEYUP %s\n", SDL_GetKeyName(e.key.keysym.sym));
        else if (e.type == SDL_MOUSEBUTTONDOWN)
          fprintf(outf, "BTNDOWN %d %d %d\n", e.button.button, e.button.x, e.button.y);
        else if (e.type == SDL_MOUSEBUTTONUP)
          fprintf(outf, "BTNUP %d %d %d\n", e.button.button, e.button.x, e.button.y);
        else if (e.type == SDL_MOUSEMOTION)
          fprintf(outf, "MOVE %d %d\n", e.motion.x, e.motion.y);
      }
      if (ms == 0) break;
      SDL_Delay(1);
    } while ((int)(SDL_GetTicks() - start) < ms);
    fprintf(outf, "END\n");
    fflush(outf);
    return;
  }
  if (!strncasecmp(line, "KEY ", 4)) {
    const Uint8 *st = SDL_GetKeyboardState(NULL);
    SDL_Scancode sc = SDL_GetScancodeFromKey(name_to_key(line + 4));
    fprintf(outf, "%d\n", (st && sc < SDL_NUM_SCANCODES && st[sc]) ? 1 : 0);
    fflush(outf);
    return;
  }
  if (!strcasecmp(line, "MOUSE")) {
    int x, y; Uint32 b = SDL_GetMouseState(&x, &y);
    fprintf(outf, "%d %d %u\n", x, y, (unsigned)b);
    fflush(outf);
    return;
  }
  reply("ERR unknown");
}

int main(int argc, char **argv) {
  if (argc >= 2 && strcmp(argv[1], "serve") == 0) {
    const char *path_in = argc >= 3 ? argv[2] : "/tmp/nwin.in";
    const char *path_out = argc >= 4 ? argv[3] : "/tmp/nwin.out";
    unlink(path_in); unlink(path_out);
    if (mkfifo(path_in, 0666) && errno != EEXIST) { perror("mkfifo in"); return 1; }
    if (mkfifo(path_out, 0666) && errno != EEXIST) { perror("mkfifo out"); return 1; }
    /* open out read-write so we don't block if no reader yet */
    int outfd = open(path_out, O_RDWR | O_NONBLOCK);
    if (outfd < 0) { perror("open out"); return 1; }
    outf = fdopen(outfd, "w");
    reply("READY");
    for (;;) {
      int infd = open(path_in, O_RDONLY);
      if (infd < 0) { perror("open in"); return 1; }
      FILE *inf = fdopen(infd, "r");
      char buf[512];
      while (fgets(buf, sizeof buf, inf)) handle_line(buf);
      fclose(inf);
      /* writer closed — loop to accept next */
    }
  }
  fprintf(stderr, "usage: nwin serve [in_fifo] [out_fifo]\n");
  return 1;
}
