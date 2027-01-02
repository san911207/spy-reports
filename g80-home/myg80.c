/* myg80.c - "My G80": a clean, large-type home screen for the G80 Apps launcher (libg80app).
 *
 * Screens: home, theater (video files on the card), fireplace, sketchpad.
 * Rule: everything except the home screen works only in Park. Unknown counts as not parked, and leaving
 * Park closes the screen at once.
 */
#include "g80app.h"

#include <dirent.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

enum { SCR_HOME, SCR_THEATER, SCR_FIRE, SCR_SKETCH };
enum { CARD_THEATER, CARD_FIRE, CARD_SKETCH, CARD_THEME, NCARDS };

#define LEFT_W   470
#define MAXPTS   6000
#define MAXVID   40
#define VID_ROWS 5
#define NFLAME   46

typedef struct { short x, y; unsigned char start, col; } pt;

typedef struct {
    int screen, focus, pressed, dark;
    int nvid, row;
    char vid[MAXVID][128];
    pt pts[MAXPTS];
    int npts, col, drawing;
    int fire_timer;
} app;

typedef struct { uint32_t bg, panel, text, dim, line, accent; } theme;

static const theme LIGHT = { 0xf3f4f6ff, 0xffffffff, 0x171a20ff, 0x6b7280ff, 0xdfe2e7ff, 0x3e6ae1ff };
static const theme DARK  = { 0x0c0d10ff, 0x1b1d22ff, 0xf4f5f7ff, 0x9aa1acff, 0x2c2f36ff, 0x5b85f5ff };
static const uint32_t INK[5] = { 0x171a20ff, 0xe5484dff, 0xf5a623ff, 0x2fa36bff, 0x3e6ae1ff };

static const theme *T(const app *d) { return d->dark ? &DARK : &LIGHT; }

/* ------------------------------------------------------------------ small helpers */
static void fill_rr(cairo_t *cr, double x, double y, double w, double h, double r, uint32_t c)
{
    g80_round_rect(cr, x, y, w, h, r);
    g80_set_color(cr, c);
    cairo_fill(cr);
}

static void text_c(cairo_t *cr, g80_font f, double px, double cx, double y, uint32_t c, const char *s)
{
    g80_text(cr, f, px, cx - g80_text_width(cr, f, px, s) / 2, y, c, s);
}

static void clear(cairo_t *cr, uint32_t c)
{
    g80_set_color(cr, c);
    cairo_paint(cr);
}

/* ------------------------------------------------------------------ home */
static void draw_wheel(cairo_t *cr, double x, double y, double r)
{
    g80_set_color(cr, 0x17181bff);
    cairo_arc(cr, x, y, r, 0, 2 * M_PI);
    cairo_fill(cr);
    g80_set_color(cr, 0xb9bec7ff);
    cairo_arc(cr, x, y, r * 0.70, 0, 2 * M_PI);
    cairo_fill(cr);
    g80_set_color(cr, 0x5a606bff);
    cairo_set_line_width(cr, r * 0.10);
    for (int i = 0; i < 10; i++) {
        double a = i * M_PI / 5;
        cairo_move_to(cr, x + cos(a) * r * 0.16, y + sin(a) * r * 0.16);
        cairo_line_to(cr, x + cos(a) * r * 0.62, y + sin(a) * r * 0.62);
        cairo_stroke(cr);
    }
}

static void draw_car(cairo_t *cr, const theme *t, double ox, double oy, double s)
{
    cairo_pattern_t *g;
    cairo_save(cr);
    cairo_translate(cr, ox, oy);
    cairo_scale(cr, s, s);
    /* shadow */
    cairo_save(cr);
    cairo_translate(cr, 200, 118);
    cairo_scale(cr, 200, 9);
    cairo_arc(cr, 0, 0, 1, 0, 2 * M_PI);
    cairo_restore(cr);
    cairo_set_source_rgba(cr, 0, 0, 0, t == &DARK ? 0.55 : 0.16);
    cairo_fill(cr);
    /* body: long bonnet, fastback roof */
    cairo_move_to(cr, 8, 96);
    cairo_curve_to(cr, 4, 78, 8, 64, 26, 58);
    cairo_curve_to(cr, 58, 50, 90, 47, 118, 45);
    cairo_curve_to(cr, 146, 24, 170, 11, 212, 10);
    cairo_curve_to(cr, 258, 9, 292, 20, 330, 42);
    cairo_curve_to(cr, 356, 44, 378, 47, 388, 53);
    cairo_curve_to(cr, 396, 64, 396, 82, 392, 96);
    cairo_curve_to(cr, 388, 104, 380, 105, 370, 105);
    cairo_line_to(cr, 26, 105);
    cairo_curve_to(cr, 16, 105, 10, 102, 8, 96);
    cairo_close_path(cr);
    g = cairo_pattern_create_linear(0, 10, 0, 106);
    cairo_pattern_add_color_stop_rgb(g, 0.0, 0.93, 0.94, 0.96);
    cairo_pattern_add_color_stop_rgb(g, 0.55, 0.74, 0.77, 0.81);
    cairo_pattern_add_color_stop_rgb(g, 1.0, 0.45, 0.48, 0.53);
    cairo_set_source(cr, g);
    cairo_fill(cr);
    cairo_pattern_destroy(g);
    /* windows */
    cairo_move_to(cr, 134, 46);
    cairo_curve_to(cr, 156, 28, 178, 18, 214, 17);
    cairo_curve_to(cr, 254, 17, 282, 27, 306, 43);
    cairo_close_path(cr);
    g80_set_color(cr, 0x20242cff);
    cairo_fill(cr);
    g80_set_color(cr, 0xc3c8d0ff);
    cairo_set_line_width(cr, 4);
    cairo_move_to(cr, 216, 16);
    cairo_line_to(cr, 220, 45);
    cairo_stroke(cr);
    /* character line, doors, handles, lamps */
    cairo_set_source_rgba(cr, 0.15, 0.17, 0.2, 0.45);
    cairo_set_line_width(cr, 1.4);
    cairo_move_to(cr, 24, 66);
    cairo_curve_to(cr, 120, 56, 280, 56, 384, 64);
    cairo_stroke(cr);
    cairo_move_to(cr, 140, 48); cairo_line_to(cr, 138, 98); cairo_stroke(cr);
    cairo_move_to(cr, 221, 46); cairo_line_to(cr, 222, 99); cairo_stroke(cr);
    cairo_move_to(cr, 302, 46); cairo_curve_to(cr, 304, 64, 296, 76, 290, 84); cairo_stroke(cr);
    g80_set_color(cr, 0xf4f6f9ff);
    cairo_rectangle(cr, 192, 65, 18, 2.6);
    cairo_rectangle(cr, 268, 65, 18, 2.6);
    cairo_fill(cr);
    fill_rr(cr, 12, 65, 34, 4, 2, 0xffffffff);
    fill_rr(cr, 12, 72, 30, 4, 2, 0xffffffff);
    fill_rr(cr, 362, 58, 28, 4, 2, 0xd9363eff);
    fill_rr(cr, 364, 65, 27, 4, 2, 0xd9363eff);
    draw_wheel(cr, 78, 96, 25);
    draw_wheel(cr, 322, 96, 25);
    cairo_restore(cr);
}

static void card_rect(int i, double *x, double *y, double *w, double *h)
{
    *w = 372;
    *h = 276;
    *x = LEFT_W + 20 + (i % 2) * 392;
    *y = 28 + (i / 2) * 294;
}

static void icon(cairo_t *cr, int i, double x, double y, const theme *t, int dark)
{
    fill_rr(cr, x, y, 72, 72, 20, i == CARD_THEATER ? 0xe5484dff : i == CARD_FIRE ? 0xf07a24ff
                                 : i == CARD_SKETCH ? 0x2fa36bff : t->accent);
    g80_set_color(cr, 0xffffffff);
    cairo_set_line_width(cr, 5);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    cairo_set_line_join(cr, CAIRO_LINE_JOIN_ROUND);
    if (i == CARD_THEATER) {
        cairo_move_to(cr, x + 28, y + 22);
        cairo_line_to(cr, x + 28, y + 50);
        cairo_line_to(cr, x + 52, y + 36);
        cairo_close_path(cr);
        cairo_fill(cr);
    } else if (i == CARD_FIRE) {
        cairo_move_to(cr, x + 36, y + 14);
        cairo_curve_to(cr, x + 40, y + 28, x + 55, y + 32, x + 54, y + 44);
        cairo_curve_to(cr, x + 52, y + 62, x + 20, y + 62, x + 18, y + 44);
        cairo_curve_to(cr, x + 18, y + 36, x + 25, y + 34, x + 26, y + 27);
        cairo_curve_to(cr, x + 32, y + 30, x + 36, y + 24, x + 36, y + 14);
        cairo_fill(cr);
    } else if (i == CARD_SKETCH) {
        cairo_move_to(cr, x + 18, y + 48);
        cairo_curve_to(cr, x + 28, y + 14, x + 38, y + 66, x + 54, y + 22);
        cairo_stroke(cr);
    } else {
        cairo_arc(cr, x + 36, y + 36, 17, 0, 2 * M_PI);
        cairo_stroke(cr);
        cairo_arc(cr, x + 36, y + 36, 17, dark ? M_PI / 2 : -M_PI / 2, dark ? 3 * M_PI / 2 : M_PI / 2);
        cairo_fill(cr);
    }
}

static void draw_home(g80_app *a, cairo_t *cr, const app *d)
{
    static const char *NAME[NCARDS] = { "영화관", "벽난로", "그림판", "화면 모드" };
    static const char *WDAY[7] = { "일", "월", "화", "수", "목", "금", "토" };
    const theme *t = T(d);
    char s[96];
    struct tm tm;
    time_t now = time(NULL);
    const char *fix = g80_headless(a) ? getenv("MYG80_TIME") : NULL;   /* fixed time for pictures */
    if (fix) now = (time_t)atol(fix);
    localtime_r(&now, &tm);
    int parked = g80_is_parked(a);

    clear(cr, t->bg);
    /* left: clock, state, car */
    int h12 = tm.tm_hour % 12 ? tm.tm_hour % 12 : 12;
    snprintf(s, sizeof s, "%d:%02d", h12, tm.tm_min);
    g80_text(cr, G80_FONT_BOLD, 112, 40, 136, t->text, s);
    snprintf(s, sizeof s, "%d월 %d일 %s요일 %s", tm.tm_mon + 1, tm.tm_mday, WDAY[tm.tm_wday],
             tm.tm_hour < 12 ? "오전" : "오후");
    g80_text(cr, G80_FONT_REGULAR, 28, 44, 186, t->dim, s);
    draw_car(cr, t, 30, 262, 1.02);
    fill_rr(cr, 40, 476, 396, 104, 24, t->panel);
    fill_rr(cr, 58, 494, 68, 68, 18, parked == 1 ? t->accent : t->line);
    text_c(cr, G80_FONT_BOLD, 40, 92, 543, parked == 1 ? 0xffffffff : t->dim, "P");
    g80_text(cr, G80_FONT_BOLD, 29, 146, 524, t->text,
             parked == 1 ? "주차됨" : parked == 0 ? "주행 중" : "상태 확인 중");
    g80_text(cr, G80_FONT_REGULAR, 21, 146, 556, t->dim,
             parked == 1 ? "모든 기능을 쓸 수 있습니다" : "일부 기능이 잠겨 있습니다");

    for (int i = 0; i < NCARDS; i++) {
        double x, y, w, h;
        int lock = i != CARD_THEME && parked != 1;
        card_rect(i, &x, &y, &w, &h);
        fill_rr(cr, x, y, w, h, 28, d->pressed == i ? t->line : t->panel);
        cairo_push_group(cr);
        icon(cr, i, x + 28, y + 28, t, d->dark);
        g80_text(cr, G80_FONT_BOLD, 38, x + 28, y + 180, t->text, NAME[i]);
        switch (i) {
        case CARD_THEATER: snprintf(s, sizeof s, d->nvid ? "SD카드 영상 %d개" : "SD카드에 영상 없음", d->nvid); break;
        case CARD_FIRE:    snprintf(s, sizeof s, "쉴 때 켜 두는 화면"); break;
        case CARD_SKETCH:  snprintf(s, sizeof s, "손가락으로 그리기"); break;
        default:           snprintf(s, sizeof s, d->dark ? "지금: 어둡게" : "지금: 밝게"); break;
        }
        g80_text(cr, G80_FONT_REGULAR, 25, x + 28, y + 222, t->dim, lock ? "주차하면 열립니다" : s);
        cairo_pop_group_to_source(cr);
        cairo_paint_with_alpha(cr, lock ? 0.42 : 1.0);
        if (d->focus == i) {
            g80_round_rect(cr, x + 2, y + 2, w - 4, h - 4, 26);
            g80_set_color(cr, t->accent);
            cairo_set_line_width(cr, 4);
            cairo_stroke(cr);
        }
    }
}

/* ------------------------------------------------------------------ theater */
static int is_video(const char *n)
{
    const char *e = strrchr(n, '.');
    return n[0] != '.' && e && (!strcasecmp(e, ".mp4") || !strcasecmp(e, ".m4v"));
}

static int by_name(const void *a, const void *b) { return strcasecmp(a, b); }

static void scan_videos(g80_app *a, app *d)
{
    char p[512];
    d->nvid = 0;
    if (!g80_save_path(a, "videos", p, sizeof p)) return;
    mkdir(p, 0755);
    DIR *f = opendir(p);
    if (!f) return;
    struct dirent *e;
    while (d->nvid < MAXVID && (e = readdir(f)))
        if (is_video(e->d_name)) snprintf(d->vid[d->nvid++], sizeof d->vid[0], "%s", e->d_name);
    closedir(f);
    qsort(d->vid, (size_t)d->nvid, sizeof d->vid[0], by_name);
    if (d->row >= d->nvid) d->row = d->nvid ? d->nvid - 1 : 0;
}

/* The unit's readdir does not give UTF-8 for Korean names: those must not be drawn as they are. */
static int is_utf8(const char *s)
{
    const unsigned char *p = (const unsigned char *)s;
    while (*p) {
        int n = *p < 0x80 ? 0 : (*p & 0xe0) == 0xc0 ? 1 : (*p & 0xf0) == 0xe0 ? 2 : (*p & 0xf8) == 0xf0 ? 3 : -1;
        if (n < 0) return 0;
        for (p++; n; n--, p++)
            if ((*p & 0xc0) != 0x80) return 0;
    }
    return 1;
}

static int first_row(const app *d)
{
    int f = d->row - VID_ROWS / 2;
    if (f > d->nvid - VID_ROWS) f = d->nvid - VID_ROWS;
    return f < 0 ? 0 : f;
}

static void draw_theater(cairo_t *cr, const app *d)
{
    clear(cr, 0x0c0d10ff);
    g80_text(cr, G80_FONT_BOLD, 42, 56, 78, DARK.text, "영화관");
    if (!d->nvid) {
        g80_text_box(cr, G80_FONT_REGULAR, 30, 22, 140, 190, 1000, 220, G80_ALIGN_CENTER, DARK.dim,
                     "SD카드의 Documents / myg80 / videos 폴더에\nMP4 영상을 넣으면 여기에 나옵니다.");
        return;
    }
    for (int i = 0, r = first_row(d); i < VID_ROWS && r < d->nvid; i++, r++) {
        double y = 112 + i * 100;
        fill_rr(cr, 56, y, 1168, 88, 20, r == d->row ? 0x2a3a66ff : DARK.panel);
        cairo_move_to(cr, 90, y + 28);
        cairo_line_to(cr, 90, y + 60);
        cairo_line_to(cr, 116, y + 44);
        cairo_close_path(cr);
        g80_set_color(cr, r == d->row ? 0xffffffff : DARK.dim);
        cairo_fill(cr);
        char alt[32];
        snprintf(alt, sizeof alt, "영상 %d", r + 1);
        g80_text_box(cr, G80_FONT_REGULAR, 30, 20, 146, y, 1040, 88, G80_ALIGN_LEFT, DARK.text,
                     is_utf8(d->vid[r]) ? d->vid[r] : alt);
    }
}

static void play(g80_app *a, const app *d)
{
    if (!d->nvid) return;
    /* Playback needs the car's own decoder and sound routing; it is not in this version. */
    g80_toast(a, "영상 재생은 다음 버전에서 됩니다", 2500);
    g80_log("theater: picked row %d, playback not in this version", d->row);
}

/* ------------------------------------------------------------------ fireplace */
static double noise(int i, double t)
{
    return 0.5 + 0.28 * sin(t * (1.9 + i * 0.13) + i * 1.7) + 0.22 * sin(t * (3.7 + (i % 7) * 0.31) + i * 4.1);
}

static void flame(cairo_t *cr, double x, double base, double w, double h, double lean)
{
    cairo_move_to(cr, x - w / 2, base);
    cairo_curve_to(cr, x - w * 0.62, base - h * 0.42, x + lean * 0.4 - w * 0.10, base - h * 0.55, x + lean, base - h);
    cairo_curve_to(cr, x + lean * 0.5 + w * 0.22, base - h * 0.55, x + w * 0.66, base - h * 0.38, x + w / 2, base);
    cairo_close_path(cr);
    cairo_fill(cr);
}

static void draw_fire(g80_app *a, cairo_t *cr)
{
    static const struct { double r, g, b, h, w, al; } L[3] = {
        { 0.93, 0.27, 0.06, 330, 150, 0.20 }, { 1.0, 0.55, 0.10, 240, 110, 0.26 }, { 1.0, 0.86, 0.42, 140, 74, 0.34 } };
    double t = (double)g80_now_ms(a) / 1000.0;
    clear(cr, 0x0b0605ff);
    cairo_pattern_t *g = cairo_pattern_create_radial(640, 560, 40, 640, 560, 720);
    cairo_pattern_add_color_stop_rgba(g, 0, 1.0, 0.42, 0.10, 0.50 + 0.08 * sin(t * 5));
    cairo_pattern_add_color_stop_rgba(g, 1, 0.2, 0.03, 0.0, 0);
    cairo_set_source(cr, g);
    cairo_paint(cr);
    cairo_pattern_destroy(g);
    for (int l = 0; l < 3; l++)
        for (int i = 0; i < NFLAME / 2; i++) {
            double u = (i + 0.5) / (NFLAME / 2.0), mid = 1 - pow(fabs(u - 0.5) * 2, 1.7);
            double n = noise(i + l * 23, t);
            cairo_set_source_rgba(cr, L[l].r, L[l].g, L[l].b, L[l].al);
            flame(cr, 330 + u * 620, 566, L[l].w * (0.7 + 0.4 * n), L[l].h * (0.35 + 0.95 * n) * (0.35 + 0.65 * mid),
                  46 * sin(t * 1.6 + i * 0.9));
        }
    for (int i = 0; i < 26; i++) {      /* sparks */
        double life = fmod(t * (0.22 + 0.02 * (i % 6)) + i * 0.137, 1.0);
        cairo_set_source_rgba(cr, 1, 0.7, 0.3, 0.8 * (1 - life));
        cairo_arc(cr, 380 + (i * 97) % 520 + 30 * sin(t + i), 520 - life * 470, 2.6, 0, 2 * M_PI);
        cairo_fill(cr);
    }
    for (int i = 0; i < 3; i++) {       /* logs */
        cairo_save(cr);
        cairo_translate(cr, 640, 566 + (i == 2 ? -26 : 8));
        cairo_rotate(cr, i == 0 ? 0.07 : i == 1 ? -0.07 : 0.0);
        double w = i == 2 ? 430 : 690;
        fill_rr(cr, -w / 2, -22, w, 46, 22, i == 2 ? 0x4a2a1aff : 0x35201500 | 0xff);
        cairo_set_source_rgba(cr, 1, 0.45, 0.12, 0.35 + 0.15 * sin(t * 3 + i));
        cairo_set_line_width(cr, 3);
        cairo_move_to(cr, -w / 2 + 40, -12);
        cairo_line_to(cr, w / 2 - 40, -12);
        cairo_stroke(cr);
        cairo_restore(cr);
    }
}

static void fire_tick(g80_app *a, void *ud) { (void)ud; g80_redraw(a); }

/* ------------------------------------------------------------------ sketchpad */
#define BAR_Y 531
static void draw_sketch(cairo_t *cr, const app *d)
{
    clear(cr, 0xffffffff);
    cairo_set_line_width(cr, 9);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    cairo_set_line_join(cr, CAIRO_LINE_JOIN_ROUND);
    for (int i = 0; i < d->npts; i++) {
        const pt *p = &d->pts[i];
        if (p->start) {
            if (i) cairo_stroke(cr);
            g80_set_color(cr, INK[p->col]);
            cairo_move_to(cr, p->x, p->y);
        }
        cairo_line_to(cr, p->x, p->y);
    }
    if (d->npts) cairo_stroke(cr);
    else text_c(cr, G80_FONT_REGULAR, 32, 640, 270, LIGHT.dim, "손가락으로 그려 보세요");
    g80_set_color(cr, LIGHT.bg);
    cairo_rectangle(cr, 0, BAR_Y, G80_APP_W, G80_APP_H - BAR_Y);
    cairo_fill(cr);
    for (int i = 0; i < 5; i++) {
        g80_set_color(cr, INK[i]);
        cairo_arc(cr, 90 + i * 100, BAR_Y + 48, 28, 0, 2 * M_PI);
        cairo_fill(cr);
        if (i == d->col) {
            cairo_set_line_width(cr, 4);
            cairo_arc(cr, 90 + i * 100, BAR_Y + 48, 36, 0, 2 * M_PI);
            cairo_stroke(cr);
        }
    }
    fill_rr(cr, 1020, BAR_Y + 12, 220, 72, 20, LIGHT.panel);
    text_c(cr, G80_FONT_BOLD, 28, 1130, BAR_Y + 58, LIGHT.text, "모두 지우기");
}

static void sketch_add(app *d, int x, int y, int start)
{
    if (d->npts >= MAXPTS || y >= BAR_Y - 6) { d->drawing = 0; return; }
    if (!start) {
        const pt *q = &d->pts[d->npts - 1];
        if (abs(q->x - x) + abs(q->y - y) < 4) return;
    }
    pt *p = &d->pts[d->npts++];
    p->x = (short)x; p->y = (short)y; p->start = (unsigned char)start; p->col = (unsigned char)d->col;
    d->drawing = 1;
}

/* ------------------------------------------------------------------ state */
static void save(g80_app *a, const app *d)
{
    char p[512], b[48];
    if (!g80_save_path(a, "myg80.json", p, sizeof p)) return;
    int n = snprintf(b, sizeof b, "{\"dark\": %d}\n", d->dark);
    if (g80_write_atomic(p, b, (size_t)n)) g80_log("settings not saved");
}

static void go(g80_app *a, app *d, int scr)
{
    if (d->fire_timer) { g80_timer_cancel(a, d->fire_timer); d->fire_timer = 0; }
    if (scr == SCR_THEATER || scr == SCR_HOME) scan_videos(a, d);
    if (scr == SCR_FIRE) d->fire_timer = g80_timer_add(a, 66, 66, 0, fire_tick, d);
    d->screen = scr;
    d->pressed = -1;
    d->drawing = 0;
    g80_set_title(a, scr == SCR_THEATER ? "theater" : scr == SCR_FIRE ? "fireplace" : scr == SCR_SKETCH ? "sketchpad" : "home");
    g80_redraw(a);
}

static void open_card(g80_app *a, app *d, int i)
{
    if (i == CARD_THEME) {
        d->dark = !d->dark;
        save(a, d);
        g80_redraw(a);
    } else if (g80_is_parked(a) != 1) {
        g80_toast(a, "주차(P) 상태에서만 열 수 있습니다", 2500);
    } else {
        go(a, d, i == CARD_THEATER ? SCR_THEATER : i == CARD_FIRE ? SCR_FIRE : SCR_SKETCH);
    }
}

static int clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

/* ------------------------------------------------------------------ callbacks */
static void on_draw(g80_app *a, cairo_t *cr, void *ud)
{
    app *d = ud;
    switch (d->screen) {
    case SCR_THEATER: draw_theater(cr, d); break;
    case SCR_FIRE:    draw_fire(a, cr); break;
    case SCR_SKETCH:  draw_sketch(cr, d); break;
    default:          draw_home(a, cr, d); break;
    }
}

static void on_key(g80_app *a, g80_key k, g80_keystate st, int n, void *ud)
{
    app *d = ud;
    if (st != G80_PRESS) return;
    if (k == G80_KEY_BACK) {
        if (d->screen == SCR_HOME) g80_back_unhandled(a);
        else go(a, d, SCR_HOME);
        return;
    }
    int step = k == G80_KEY_JOG ? n : (k == G80_KEY_RIGHT) ? 1 : (k == G80_KEY_LEFT) ? -1 : 0;
    int vert = k == G80_KEY_DOWN ? 1 : k == G80_KEY_UP ? -1 : 0;
    if (d->screen == SCR_HOME) {
        if (k == G80_KEY_PUSH) { open_card(a, d, d->focus); return; }
        int f = d->focus + step;
        if (vert && d->focus + 2 * vert >= 0 && d->focus + 2 * vert < NCARDS) f = d->focus + 2 * vert;
        d->focus = clampi(f, 0, NCARDS - 1);
    } else if (d->screen == SCR_THEATER) {
        if (k == G80_KEY_PUSH) { play(a, d); return; }
        d->row = clampi(d->row + step + vert, 0, d->nvid ? d->nvid - 1 : 0);
    } else if (d->screen == SCR_SKETCH) {
        d->col = clampi(d->col + step, 0, 4);
    }
    g80_redraw(a);
}

static int card_at(int x, int y)
{
    for (int i = 0; i < NCARDS; i++) {
        double cx, cy, w, h;
        card_rect(i, &cx, &cy, &w, &h);
        if (x >= cx && x < cx + w && y >= cy && y < cy + h) return i;
    }
    return -1;
}

static void on_pointer(g80_app *a, g80_ptr kind, int x, int y, void *ud)
{
    app *d = ud;
    if (d->screen == SCR_SKETCH) {
        if (kind == G80_PTR_DOWN) sketch_add(d, x, y, 1);
        else if (kind == G80_PTR_MOVE && d->drawing) sketch_add(d, x, y, 0);
        else d->drawing = 0;
        g80_redraw(a);
    } else if (d->screen == SCR_HOME) {
        int p = kind == G80_PTR_UP ? -1 : card_at(x, y);
        if (p != d->pressed) { d->pressed = p; g80_redraw(a); }
    }
}

static void on_tap(g80_app *a, int x, int y, void *ud)
{
    app *d = ud;
    if (d->screen == SCR_HOME) {
        int i = card_at(x, y);
        if (i >= 0) { d->focus = i; open_card(a, d, i); }
    } else if (d->screen == SCR_THEATER) {
        int i = y >= 112 ? (y - 112) / 100 : -1;
        if (i >= 0 && i < VID_ROWS && (y - 112) % 100 < 88 && first_row(d) + i < d->nvid) {
            d->row = first_row(d) + i;
            play(a, d);
            g80_redraw(a);
        }
    } else if (d->screen == SCR_SKETCH && y >= BAR_Y) {
        if (x >= 1020 && x < 1240) d->npts = 0;
        else if (x >= 40 && x < 540) d->col = (x - 40) / 100;
        g80_redraw(a);
    }
}

static void on_parked(g80_app *a, int parked, void *ud)
{
    app *d = ud;
    if (parked != 1 && d->screen != SCR_HOME) {
        go(a, d, SCR_HOME);
        g80_toast(a, "주행 중에는 닫힙니다", 2500);
    }
    g80_redraw(a);
}

static void on_fg(g80_app *a, void *ud) { (void)ud; g80_redraw(a); }
static void clock_tick(g80_app *a, void *ud) { if (((app *)ud)->screen == SCR_HOME) g80_redraw(a); }
static void on_quit(g80_app *a, void *ud) { save(a, ud); }

int main(int argc, char **argv)
{
    static app d;
    char p[512];
    const char *dir = getenv("G80_APP_DIR");
    /* Korean letters: our own font, when it is in the app folder (the US unit's may have none). */
    snprintf(p, sizeof p, "%s/data/fonts", dir ? dir : ".");
    if (access(p, R_OK) == 0) setenv("G80_FONT_DIR", p, 1);

    g80_app *a = g80_init(&argc, argv, "myg80");
    if (!a) return 1;
    d.pressed = -1;
    if (g80_save_path(a, "myg80.json", p, sizeof p)) {
        size_t len;
        char *txt = g80_read_file(p, 4096, &len);
        if (txt) {
            g80j *j = g80j_parse(txt, len, NULL, 0);
            if (j) { d.dark = g80j_getn(j, "dark", 0) != 0; g80j_free(j); }
            free(txt);
        }
    }
    scan_videos(a, &d);
    g80_timer_add(a, 5000, 5000, 0, clock_tick, &d);
    g80_callbacks cb;
    memset(&cb, 0, sizeof cb);
    cb.on_draw = on_draw;
    cb.on_key = on_key;
    cb.on_pointer = on_pointer;
    cb.on_tap = on_tap;
    cb.on_fg = on_fg;
    cb.on_parked = on_parked;
    cb.on_quit = on_quit;
    return g80_run(a, &cb, &d);
}
