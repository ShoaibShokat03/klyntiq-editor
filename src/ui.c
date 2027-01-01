/* Everything that is drawn. render() paints the whole window into a memory picture and notes, for every part that can be clicked, where it is. */

#define S(x) MulDiv((x), dpi, 96)
enum { F_UI, F_BOLD, F_SMALL, F_BADGE, F_ICON, F_TINY, F_CODE, F_BIG, F_MARK, F_HEAD, N_FONTS };
enum { AT_NONE, AT_TEXT, AT_TREE, AT_TERM, AT_FIELD };
enum { FD_FIND, FD_REPL, FD_SIDE, FD_SIDEREPL, FD_QUICK, FD_TREE, FD_NEWNAME, FD_NEWHOME, N_FIELDS };
enum { Z_NONE, Z_MENU, Z_MIN, Z_MAX, Z_CLOSE, Z_DEAD, Z_CMD, Z_ROW, Z_ROOT, Z_SPLIT, Z_TAB, Z_TABX, Z_TABS, Z_TEXT, Z_GUTTER, Z_VBAR, Z_HBAR, Z_MAP, Z_FIELD, Z_QUICK, Z_STAT, Z_TERM, Z_TERMTAB,
       Z_TERMX, Z_PSPLIT, Z_GROUP, Z_HIT, Z_SIDELIST, Z_SUGGEST, Z_RECENT, Z_OPT, Z_FEXPAND, Z_FCLOSE, Z_FPREV, Z_FNEXT, Z_FREPL, Z_FALL, Z_SREPL, Z_SBAR, Z_TBAR, Z_SET, Z_PV, Z_PVSPLIT, Z_NEW, Z_FEED, Z_OTHER, Z_HALF, Z_HALFX, Z_FOLD, Z_MARK, Z_PUTBACK, Z_TSTOP, Z_TAGAIN };
enum { V_FILES, V_SEARCH };

#define C_TITLE  RGB(60,60,60)
#define C_ACT    RGB(51,51,51)
#define C_SIDE   RGB(37,37,38)
#define C_EDIT   RGB(30,30,30)
#define C_TABS   RGB(37,37,38)
#define C_TAB    RGB(45,45,45)
#define C_STATUS RGB(0,122,204)
#define C_TEXT   RGB(204,204,204)
#define C_DIM    RGB(140,140,140)
#define C_INPUT  RGB(60,60,60)
#define C_FOCUS  RGB(0,127,212)
#define C_HOVER  RGB(42,45,46)
#define C_PICK   RGB(9,71,113)
#define C_PICKOFF RGB(55,55,61)
#define C_WHITE  RGB(255,255,255)
#define C_GROUP  RGB(55,55,58)                   /* buttons that belong together */

typedef struct { RECT r; int id, arg; const WCHAR *tip; } Zone;
typedef struct { WCHAR t[1024]; int n, a, p, off, x, w; const WCHAR *hint; } Field;
typedef struct { const WCHAR *label; WCHAR detail[300]; int kind, arg, score; } Pick;

enum { MARK_NEW = 1, MARK_CHANGED = 2, MARK_GONE = 4, MARK_GONE_END = 8, MARK_ALL = 15 };      /* Line.mark, see git.c */
static HDC back; static HBITMAP backBmp, backOld; static DWORD *px; static int W, H, dpi = 96, stale = 1, active = 1;
static HFONT font[N_FONTS]; static int cw, lh, codeSize = 14; static BYTE *wid;
static Zone zones[1500]; static int nZones; static Zone hot; static int tipOn; static POINT mouse;
static RECT cars[300]; static int nCars, caretOn = 1;
static int focusAt = AT_TEXT, focusField = -1; static Field fields[N_FIELDS];
static int sideOn = 1, sideW = 260, view = V_FILES, panelOn, panelH = 220, mapOn = 1, tabX, sideTop, treeAt = -1, treeEdit, treeEditRow;
static int newDepth, newIsDir, rowMoving, dropRow = -2, fileBusy; static WCHAR nameErr[200];
static int chkOn = 1, fmtOn, autoSave, sugAuto = 1, askDelete = 1, liveOn = 1, portWanted = 5500, srvPort, setOn, setAt, setKeys, setSection, setTop, welTop, pvOn, pvDev, pvW, newOn, portOpen, fbOn;
enum { UP_NONE, UP_CHECKING, UP_READY, UP_LOADING, UP_STARTING };
static int upState, upShare, upHour, upAuto = 1; static WCHAR upWhat[200] = L"You have Klyntiq " VERSION L".", upButton[20] = L"Check", upWas[20], newHome[PATHS];      /* updates; upWas: the newest version GitHub had */
static RECT portR, pvArea; static int pvHidden; static int server_on(void), srvLive(void), srv_php(void), server_port(void); static const WCHAR *srv_top(void);
static int findOn, replOn, optCase, optWord, sideCase, sideWord, sideRepl;
static int quickOn, nPicks, pickAt, pickTop; static Pick picks[512];
static int sugOn, nSug, sugAt, sugTop, sugFrom; static WCHAR *sug[60];
static RECT ed, termR, sideList, tabBar; static int gutterW, mapW, sideRows;
static RECT ed2; static int paneW2, gutterW2, mapW2, dRight, halfAt = 500, halfX, halfW, inOther;      /* split view: D is the half you work in (dRight: the right one), E and these belong to the other one */ static Pos brA, brB; static int brOk;
static Pos *found; static int nFound, capFound, foundVer; static Doc *foundDoc; static WCHAR foundQ[1024]; static int foundOpt;
static WCHAR note[300], branch[200]; static DWORD noteUntil; static WCHAR *recent[10]; static int nRecent;
static const WCHAR *menuNames[] = { L"File", L"Edit", L"Selection", L"View", L"Go", L"Run", L"Terminal", L"Help" }; static int menuX[9], menuOpen = -1;

static void redraw(void) { stale = 1; if (wnd) InvalidateRect(wnd, 0, 0); }
static void say(const WCHAR *f, ...) { va_list v; va_start(v, f); _vsnwprintf(note, 299, f, v); va_end(v); noteUntil = GetTickCount() + 8000; redraw(); }

/* ---------- drawing ---------- */
static RECT rc(int x, int y, int w, int h) { RECT r; r.left = x; r.top = y; r.right = x + w; r.bottom = y + h; return r; }
static void box(int x, int y, int w, int h, COLORREF c) { RECT r = rc(x, y, w, h); if (w <= 0 || h <= 0) return; SetBkColor(back, c); ExtTextOutW(back, 0, 0, ETO_OPAQUE, &r, 0, 0, 0); }
static void frame(int x, int y, int w, int h, COLORREF c) { box(x, y, w, 1, c); box(x, y + h - 1, w, 1, c); box(x, y, 1, h, c); box(x + w - 1, y, 1, h, c); }
static void text(int f, COLORREF c, int x, int y, int w, int h, const WCHAR *s, int n, UINT how)
{
    RECT r = rc(x, y, w, h); if (w <= 0) return;
    SelectObject(back, font[f]); SetTextColor(back, c); DrawTextW(back, s, n, &r, how | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX);
}
static int width(int f, const WCHAR *s, int n) { SIZE z; SelectObject(back, font[f]); GetTextExtentPoint32W(back, s, n < 0 ? lstrlenW(s) : n, &z); return z.cx; }
static void shape(const char *path, COLORREF c, int x, int y, int size); static const char *icon_path(int code);
static void glyph(int f, COLORREF c, int x, int y, int w, int h, int code) { WCHAR s = code; const char *p = code < 0xE000 ? 0 : icon_path(code); if (p) { int z = f == F_ICON ? S(18) : S(16); shape(p, c, x + (w - z) / 2, y + (h - z) / 2, z); return; } text(f, c, x, y, w, h, &s, 1, DT_CENTER); }
static RECT clipR; static int clipped;           /* blend writes the picture itself, so it has to know the limits */
static void mix(int x, int y, int w, int h, COLORREF c, int k)              /* k of 255; blend() without waiting for Windows */
{
    int i, j, r = GetRValue(c), g = GetGValue(c), b = GetBValue(c);
    if (x < 0) { w += x; x = 0; } if (y < 0) { h += y; y = 0; } if (x + w > W) w = W - x; if (y + h > H) h = H - y;
    if (clipped) { if (x < clipR.left) { w -= clipR.left - x; x = clipR.left; } if (y < clipR.top) { h -= clipR.top - y; y = clipR.top; } if (x + w > clipR.right) w = clipR.right - x; if (y + h > clipR.bottom) h = clipR.bottom - y; }
    if (k == 255) { DWORD v = r << 16 | g << 8 | b; for (j = y; j < y + h; j++) { DWORD *p = px + j * W + x, *e = p + w; while (p < e) *p++ = v; } return; }
    for (j = y; j < y + h; j++) for (i = x; i < x + w; i++) { DWORD *p = px + j * W + i, v = *p; *p = (((v >> 16 & 255) * (255 - k) + r * k) / 255) << 16 | (((v >> 8 & 255) * (255 - k) + g * k) / 255) << 8 | ((v & 255) * (255 - k) + b * k) / 255; }
}
static void blend(int x, int y, int w, int h, COLORREF c, int k) { GdiFlush(); mix(x, y, w, h, c, k); }
static void soft(int x, int y, int w, int h, int r, COLORREF c, int k)      /* a box with round corners */
{
    int i, j, a, n; if (w <= 0 || h <= 0) return; if (2 * r > h) r = h / 2; if (2 * r > w) r = w / 2; blend(x, y + r, w, h - 2 * r, c, k);
    for (j = 0; j < r; j++) for (mix(x + r, y + j, w - 2 * r, 1, c, k), mix(x + r, y + h - 1 - j, w - 2 * r, 1, c, k), i = 0; i < r; i++) {
        for (a = n = 0; a < 16; a++) { int dx = 8 * (r - i) - 2 * (a & 3) - 1, dy = 8 * (r - j) - 2 * (a >> 2) - 1; n += dx * dx + dy * dy <= 64 * r * r; }
        if (n) { n = k * n / 16; mix(x + i, y + j, 1, 1, c, n); mix(x + w - 1 - i, y + j, 1, 1, c, n); mix(x + i, y + h - 1 - j, 1, 1, c, n); mix(x + w - 1 - i, y + h - 1 - j, 1, 1, c, n); }
    }
}
static void card(int x, int y, int w, int h, int r, COLORREF c, COLORREF edge) { soft(x, y, w, h, r, edge, 255); soft(x + 1, y + 1, w - 2, h - 2, r - 1, c, 255); }
static void shadow(int x, int y, int w, int h) { int i; for (i = 1; i <= 6; i++) blend(x - i, y - i + 3, w + 2 * i, h + 2 * i, 0, 16); }

static HICON app_icon(int size)                 /* from klyntiq.ico, or from the exe when that file is missing */
{
    static struct { int size; HICON i; } kept[6]; static int n; int i; WCHAR p[PATHS]; HICON h; for (i = 0; i < n; i++) if (kept[i].size == size) return kept[i].i;
    join(p, exeDir, L"klyntiq.ico"); h = LoadImageW(0, p, IMAGE_ICON, size, size, LR_LOADFROMFILE); if (!h) h = LoadImageW(GetModuleHandleW(0), (WCHAR *)1, IMAGE_ICON, size, size, 0);
    if (n < 6) { kept[n].size = size; kept[n++].i = h; } return h;
}
static void logo(int x, int y, int size) { HICON h = app_icon(size); if (h) DrawIconEx(back, x, y, h, size, size, 0, 0, DI_NORMAL); }

static int zone(int x, int y, int w, int h, int id, int arg)                /* returns whether the mouse is on it */
{
    if (nZones < 1500 && w > 0 && h > 0) { zones[nZones].r = rc(x, y, w, h); zones[nZones].id = id; zones[nZones].arg = arg; zones[nZones++].tip = 0; }
    return hot.id == id && hot.arg == arg && (id != Z_CMD || (mouse.x >= x && mouse.x < x + w && mouse.y >= y && mouse.y < y + h));      /* the same command can be in two places */
}
static void tip(const WCHAR *s) { if (nZones) zones[nZones - 1].tip = s; }
static void clip(int x, int y, int w, int h) { HRGN g = CreateRectRgn(x, y, x + w, y + h); SelectClipRgn(back, g); DeleteObject(g); clipR = rc(x, y, w, h); clipped = 1; }
static void unclip(void) { SelectClipRgn(back, 0); clipped = 0; }
static void caret(int x, int y, int w, int h) { if (nCars < 300) cars[nCars++] = rc(x, y, w, h); }

static int fontGen;
static HFONT make_font(const WCHAR *name, int size, int weight) { return CreateFontW(-size, 0, 0, 0, weight, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, name); }
static void make_fonts(void)
{
    int i; SIZE z; TEXTMETRICW m;
    for (i = 0; i < N_FONTS; i++) if (font[i]) DeleteObject(font[i]);
    font[F_UI] = make_font(L"Segoe UI", S(13), 400); font[F_BOLD] = make_font(L"Segoe UI", S(11), 700); font[F_SMALL] = make_font(L"Segoe UI", S(12), 400);
    font[F_BADGE] = make_font(L"Segoe UI", S(10), 700); font[F_ICON] = make_font(L"Segoe MDL2 Assets", S(16), 400); font[F_TINY] = make_font(L"Segoe MDL2 Assets", S(10), 400);
    font[F_CODE] = make_font(L"Consolas", S(codeSize), 400); font[F_BIG] = make_font(L"Segoe UI Light", S(34), 400); font[F_HEAD] = make_font(L"Segoe UI", S(17), 400); font[F_MARK] = make_font(L"Segoe UI", S(9), 700);
    SelectObject(back, font[F_CODE]); GetTextExtentPoint32W(back, L"MMMMMMMMMM", 10, &z); cw = z.cx / 10; GetTextMetricsW(back, &m); lh = m.tmHeight + S(3);
    fontGen++; if (!wid) wid = malloc(65536); memset(wid, 0, 65536);
}
static void make_back(void)
{
    BITMAPINFO b; RECT r; GetClientRect(wnd, &r);
    if (r.right < 1 || r.bottom < 1 || (backBmp && r.right == W && r.bottom == H)) return;
    if (!back) { back = CreateCompatibleDC(0); SetBkMode(back, TRANSPARENT); }
    if (backBmp) { SelectObject(back, backOld); DeleteObject(backBmp); }
    W = r.right; H = r.bottom; memset(&b, 0, sizeof b);
    b.bmiHeader.biSize = sizeof b.bmiHeader; b.bmiHeader.biWidth = W; b.bmiHeader.biHeight = -H; b.bmiHeader.biPlanes = 1; b.bmiHeader.biBitCount = 32;
    backBmp = CreateDIBSection(0, &b, 0, (void **)&px, 0, 0); backOld = SelectObject(back, backBmp); stale = 1;
}

/* ---------- where characters are on a line ---------- */
static int complex_char(WCHAR c) { return (c >= 0x0590 && c < 0x1000) || c == 0x200C || c == 0x200D || (c >= 0xFB1D && c < 0xFE00) || (c >= 0xFE70 && c < 0xFF00); }
static int seg(Doc *d, Line *l, int i, int x, int *w)           /* a piece of the line drawn in one go: returns its length */
{
    WCHAR c = l->t[i]; int k = i; SIZE z;
    if (c < 0x7F && c != '\t') { while (k < l->n && l->t[k] < 0x7F && l->t[k] != '\t') k++; *w = (k - i) * cw; return k - i; }
    if (c == '\t') { int t = d->tab * cw; *w = (x / t + 1) * t - x; return 1; }
    if (complex_char(c)) {                                      /* Arabic, Urdu, Hindi...: letters join, so the run is measured as a whole */
        while (k < l->n && k < i + 400 && (complex_char(l->t[k]) || (l->t[k] == ' ' && k + 1 < l->n && complex_char(l->t[k + 1])))) k++;
        SelectObject(back, font[F_CODE]); GetTextExtentPoint32W(back, l->t + i, k - i, &z); *w = z.cx; return k - i;
    }
    if (c >= 0xD800 && c < 0xDC00 && i + 1 < l->n) { *w = 2 * cw; return 2; }
    if (!wid[c]) { SelectObject(back, font[F_CODE]); GetTextExtentPoint32W(back, &c, 1, &z); wid[c] = z.cx > 250 ? 251 : z.cx + 1; }
    *w = wid[c] - 1; return 1;
}
static int x_raw(Doc *d, Pos p)
{
    Line *l = d->L + p.l; int i = 0, x = 0, w, n;
    while (i < p.c && i < l->n) { n = seg(d, l, i, x, &w); if (i + n > p.c) return x + MulDiv(w, p.c - i, n); i += n; x += w; }
    return x;
}
static int col_at(Doc *d, int line, int want)
{
    Line *l = d->L + line; int i = 0, x = 0, w, n;
    while (i < l->n) { n = seg(d, l, i, x, &w); if (want < x + w) return i + (w ? ((want - x) * 2 * n + w) / (2 * w) : 0); i += n; x += w; }
    return l->n;
}

#include "fold.c"
#include "wrap.c"
#include "icons.c"

static void draw_field(int i, int x, int y, int w, int h)
{
    Field *f = fields + i; int on = focusAt == AT_FIELD && focusField == i, a = f->a < f->p ? f->a : f->p, b = f->a < f->p ? f->p : f->a, cx, in = S(6);
    if (i == FD_TREE) { box(x, y, w, h, C_INPUT); if (on) frame(x, y, w, h, C_FOCUS); } else card(x, y, w, h, S(4), C_INPUT, on ? C_FOCUS : RGB(75,75,78));
    zone(x, y, w, h, Z_FIELD, i); f->x = x + in; f->w = w;
    cx = width(F_UI, f->t, f->p); if (cx - f->off > w - 2 * in - 2) f->off = cx - w + 2 * in + 2; if (cx < f->off) f->off = cx;
    if (width(F_UI, f->t, f->n) < w - 2 * in) f->off = 0;
    clip(x + in - 1, y + 1, w - 2 * in + 2, h - 2);
    if (a != b && on) { int xa = width(F_UI, f->t, a), xb = width(F_UI, f->t, b); box(x + in + xa - f->off, y + S(4), xb - xa, h - S(8), RGB(38,79,120)); }
    if (f->n) { SelectObject(back, font[F_UI]); SetTextColor(back, C_TEXT); { RECT r = rc(x + in - f->off, y, 30000, h); DrawTextW(back, f->t, f->n, &r, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_NOCLIP); } }
    else if (f->hint) text(F_UI, C_DIM, x + in, y, w - 2 * in, h, f->hint, -1, DT_END_ELLIPSIS);
    unclip(); if (on) caret(x + in + cx - f->off, y + S(4), S(1), h - S(8));
}

static int icon_button(int x, int y, int s, int code, int id, int arg, const WCHAR *hint, int on, int f)
{
    int h = zone(x, y, s, s, id, arg); tip(hint);
    if (h) soft(x, y, s, s, S(5), C_WHITE, 28);
    if (on) soft(x, y, s, s, S(5), C_FOCUS, 120);
    if (code < 256) { WCHAR two[3] = { code == 'A' ? 'A' : 'a', code == 'A' ? 'a' : 'b', 0 }; text(F_SMALL, C_TEXT, x, y, s, s, two, 2, DT_CENTER); if (code == 'w') box(x + S(5), y + s - S(5), s - S(10), 1, C_TEXT); }
    else glyph(f, C_TEXT, x, y, s, s, code);
    return h;
}

static void push_button(int x, int y, int w, int h, int icon, const WCHAR *s, int over, int danger)
{
    int tw = width(F_UI, s, -1), all = tw + (icon ? S(22) : 0), at = x + (w - all) / 2; soft(x, y, w, h, S(4), danger == 2 ? (over ? RGB(72,72,76) : C_GROUP) : danger ? (over ? RGB(200,40,30) : RGB(161,38,13)) : over ? RGB(17,119,187) : RGB(14,99,156), 255);
    if (icon) glyph(F_TINY, C_WHITE, at, y, S(16), h, icon); text(F_UI, C_WHITE, at + (icon ? S(22) : 0), y, tw + 2, h, s, -1, 0);
}

/* ---------- title bar, activity bar, status bar ---------- */
static const WCHAR *doc_name(Doc *d) { static WCHAR s[4][40]; static int k; if (d->path) return leaf(d->path); if (d->title) return d->title; k = (k + 1) & 3; _snwprintf(s[k], 40, L"Untitled-%d", d->untitled); return s[k]; }

static void draw_title(void)
{
    int h = S(30), x = S(34), i, bw = S(46), more = 0, wide = W >= S(800), fw = wide ? width(F_UI, L"Feedback", -1) + S(36) : S(30), end = W - 3 * bw - fw - S(8), fx = end, uw = 0, vw = 0; WCHAR t[300], u[20]; COLORREF ink2 = active ? C_TEXT : C_DIM;
    int news = upState >= UP_READY, label = news ? wide : W >= S(1000);      /* always there: grey to look for a new version, blue when there is one */
    if (!news) { lstrcpyW(u, upState == UP_CHECKING ? L"Checking..." : L"Check updates"); uw = label ? width(F_UI, L"Check updates", -1) + S(36) : S(30); end -= uw + S(6); }
    else { if (upState == UP_LOADING) _snwprintf(u, 20, L"%d%%", upShare); else lstrcpyW(u, upState == UP_READY ? L"Update" : L"Wait..."); uw = wide ? width(F_UI, L"Update", -1) + S(36) : S(30); end -= uw + S(6); }
    if (W >= S(620)) { vw = width(F_UI, L"v" VERSION, -1) + S(12); end -= vw; }      /* the version you have */
    box(0, 0, W, h, active ? C_TITLE : RGB(50,50,51));
    logo(S(10), (h - S(16)) / 2, S(16));
    for (i = 0; i < 8; i++) {
        int w = width(F_UI, menuNames[i], -1) + S(16);
        if (more || x + w + (i < 7 ? S(30) : 0) > end) { more = 1; menuX[i] = -1; continue; }
        if (zone(x, 0, w, h, Z_MENU, i) || menuOpen == i) soft(x, S(3), w, h - S(6), S(5), C_WHITE, 28);
        text(F_UI, ink2, x, 0, w, h, menuNames[i], -1, DT_CENTER); menuX[i] = x; x += w;
    }
    if (more) { if (zone(x, 0, S(30), h, Z_MENU, 8)) soft(x, S(3), S(30), h - S(6), S(5), C_WHITE, 28); tip(L"More menus"); glyph(F_TINY, ink2, x, 0, S(30), h, 0xE712); menuX[8] = x; x += S(30); }
    _snwprintf(t, 300, L"%s%s%s%sKlyntiq", D && dirty(D) ? L"\x25CF " : L"", D ? doc_name(D) : L"", D ? L" - " : L"", *root ? leaf(root) : L""); t[299] = 0;
    if (*root) { int n = lstrlenW(t) - 7; memmove(t + n + 3, t + n, 16); t[n] = ' '; t[n + 1] = '-'; t[n + 2] = ' '; }
    if (setOn) lstrcpyW(t, L"Settings - Klyntiq");
    { int w = width(F_UI, t, -1), c = (W - w) / 2; if (c < x + S(12)) c = x + S(12); if (end - c > S(60)) text(F_UI, ink2, c, 0, end - c - S(8), h, t, -1, DT_END_ELLIPSIS); }
    if (vw) { i = zone(end, S(3), vw, h - S(6), Z_CMD, C_ABOUT); tip(L"The version of Klyntiq you have"); text(F_UI, i ? C_WHITE : C_DIM, end, 0, vw - S(4), h, L"v" VERSION, -1, DT_CENTER); end += vw; }
    if (!news) {
        i = zone(end, S(3), uw, h - S(6), Z_CMD, C_UPDATE) && upState == UP_NONE; tip(upState == UP_CHECKING ? L"Looking for a new version..." : L"Look for a new version of Klyntiq");
        if (label || i) soft(end, S(3), uw, h - S(6), S(5), i ? RGB(88,88,92) : RGB(74,74,78), 255); glyph(F_ICON, i ? C_WHITE : ink2, end + S(5), S(3), S(20), h - S(6), 0xE896); if (label) text(F_UI, i ? C_WHITE : ink2, end + S(28), 0, uw - S(28), h, u, -1, DT_NOCLIP);
    } else {
        i = zone(end, S(3), uw, h - S(6), Z_CMD, C_UPDATE); tip(upWhat); soft(end, S(3), uw, h - S(6), S(5), i && upState == UP_READY ? RGB(20,140,225) : C_STATUS, 255);
        if (wide) { glyph(F_ICON, C_WHITE, end + S(5), S(3), S(20), h - S(6), 0xE896); text(F_UI, C_WHITE, end + S(28), 0, uw - S(28), h, u, -1, DT_NOCLIP); } else if (upState == UP_LOADING) text(F_SMALL, C_WHITE, end, 0, uw, h, u, -1, DT_CENTER); else glyph(F_ICON, C_WHITE, end, S(3), uw, h - S(6), 0xE896);
    }
    end = fx; i = zone(end, S(3), fw, h - S(6), Z_CMD, C_FEEDBACK); tip(L"Send feedback about Klyntiq");
    if (wide || i || fbOn) soft(end, S(3), fw, h - S(6), S(5), fbOn || i ? RGB(88,88,92) : RGB(74,74,78), 255);
    shape(icon_path(G_CHAT), fbOn || i ? C_WHITE : ink2, end + S(wide ? 8 : 7), S(7), S(16)); if (wide) text(F_UI, fbOn || i ? C_WHITE : ink2, end + S(28), 0, fw - S(28), h, L"Feedback", -1, 0);
    for (i = 0; i < 3; i++) {
        int bx = W - (3 - i) * bw, on = zone(bx, 0, bw, h, Z_MIN + i, 0);
        if (on) { if (i == 2) box(bx, 0, bw, h, RGB(232,17,35)); else blend(bx, 0, bw, h, C_WHITE, 26); }
        { WCHAR q = i == 0 ? 0xE921 : i == 2 ? 0xE8BB : IsZoomed(wnd) ? 0xE923 : 0xE922; text(F_TINY, on && i == 2 ? C_WHITE : ink2, bx, 0, bw, h, &q, 1, DT_CENTER); }
    }
}

static void draw_activity(int y, int h)
{
    static const struct { int code, cmd; const WCHAR *tip; } a[] = { { 0xE8A5, C_VIEWFILES, L"Explorer (Ctrl+Shift+E)" }, { 0xE721, C_VIEWSEARCH, L"Search (Ctrl+Shift+F)" }, { G_PROJECT, C_NEWPROJ, L"New project (Ctrl+Shift+N)" }, { 0xE756, C_TERMINAL, L"Terminal (Ctrl+`)" }, { G_CHAT, C_FEEDBACK, L"Send feedback" }, { 0xE713, C_SETTINGS, L"Settings (Ctrl+,)" } };
    int i, s = S(48);
    box(0, y, s, h, C_ACT); zone(0, y, s, h, Z_DEAD, 0);
    for (i = 0; i < 6; i++) {
        int by = i < 4 ? y + i * s : y + h - (6 - i) * s, over, on = i == 0 ? sideOn && view == V_FILES : i == 1 ? sideOn && view == V_SEARCH : i == 4 ? fbOn : i == 5 && setOn;
        if (i > 3 && h < (i == 4 ? 6 : 5) * s) continue;
        over = zone(0, by, s, s, Z_CMD, a[i].cmd); tip(a[i].tip);
        if (on) soft(S(5), by + S(5), s - S(10), s - S(10), S(7), C_WHITE, 34);
        shape(icon_path(a[i].code), on || over ? C_WHITE : RGB(140,140,140), (s - S(24)) / 2, by + (s - S(24)) / 2, S(24));
        if (!i) { int q, k = 0; WCHAR t[12]; for (q = 0; q < nDocs; q++) k += dirty(docs[q]) && (docs[q]->path || docs[q]->nL > 1 || docs[q]->L[0].n); if (k) { int bw; _snwprintf(t, 12, L"%d", k); bw = width(F_SMALL, t, -1) + S(8); if (bw < S(16)) bw = S(16); soft(s - S(6) - bw, by + S(25), bw, S(15), S(7), C_STATUS, 255); text(F_SMALL, C_WHITE, s - S(6) - bw, by + S(25), bw, S(15), t, -1, DT_CENTER); } }
    }
}

static int stat(int right, int y, int h, const WCHAR *s, int arg, const WCHAR *hint)
{
    int w = width(F_SMALL, s, -1) + S(14); right -= w;
    if (zone(right, y, w, h, Z_STAT, arg)) blend(right, y, w, h, C_WHITE, 40);
    tip(hint); text(F_SMALL, C_WHITE, right, y, w, h, s, -1, DT_CENTER); return right;
}
static void draw_status(int y, int h)
{
    static const WCHAR *enc[] = { L"UTF-8", L"UTF-8 with BOM", L"UTF-16 LE", L"UTF-16 BE", L"Windows (ANSI)" }; WCHAR s[80]; int x = W - S(6), i, sel = 0, left = S(10);
    box(0, y, W, h, *root ? C_STATUS : RGB(104,33,122)); zone(0, y, W, h, Z_DEAD, 0);
    if (D) {
        x = stat(x, y, h, langs[D->lang].name, 0, L"Choose the language");
        if (W > S(720)) x = stat(x, y, h, D->eol == LF ? L"LF" : L"CRLF", 1, L"Change the line endings");
        if (W > S(720)) x = stat(x, y, h, enc[D->enc], 2, L"Change the encoding used to save");
        _snwprintf(s, 80, D->spaces ? L"Spaces: %d" : L"Tab Size: %d", D->tab); if (W > S(560)) x = stat(x, y, h, s, 3, L"Change the indentation");
        for (i = 0; i < D->nCur; i++) { int n; if (has_sel(D->cur + i) && lo(D->cur + i).l == hi(D->cur + i).l) { n = hi(D->cur + i).c - lo(D->cur + i).c; sel += n; } else if (has_sel(D->cur + i)) { Pos a = lo(D->cur + i), b = hi(D->cur + i); int k; sel += D->L[a.l].n - a.c + b.c + 1; for (k = a.l + 1; k < b.l; k++) sel += D->L[k].n + 1; } }
        if (D->nCur > 1) _snwprintf(s, 80, L"%d cursors", D->nCur); else if (sel) _snwprintf(s, 80, L"Ln %d, Col %d (%d selected)", D->cur[0].p.l + 1, D->cur[0].p.c + 1, sel); else _snwprintf(s, 80, L"Ln %d, Col %d", D->cur[0].p.l + 1, D->cur[0].p.c + 1);
        x = stat(x, y, h, s, 4, L"Go to a line (Ctrl+G)");
        if (autoSave) x = stat(x, y, h, L"Auto Save", 5, L"Auto Save is on. Click to turn it off");
        if (D->nProb) { _snwprintf(s, 80, D->nProb == 1 ? L"1 problem" : D->nProb >= 50 ? L"50+ problems" : L"%d problems", D->nProb); x = stat(x, y, h, s, 8, L"Show what is wrong (F8 goes to the next one)"); }
        if (dfOld && (D == dfOld || D == dfNew)) x = stat(x, y, h, L"Close comparison", 9, L"Back to one file (Esc)");
    }
    if (server_on()) { if (srvLive()) _snwprintf(s, 80, L"Serving %.30s :%d", leaf(srv_top()), srvPort); else _snwprintf(s, 80, L"PHP server :%d", srv_php()); x = stat(x, y, h, s, 6, L"The HTTP server is running. Click to stop it"); }
    if (*branch) { i = width(F_SMALL, branch, -1); if (i > S(160)) i = S(160); if (zone(0, y, i + S(40), h, Z_STAT, 7)) blend(0, y, i + S(40), h, C_WHITE, 40); tip(L"The Git branch. Click for Git commands"); glyph(F_TINY, C_WHITE, S(8), y, S(16), h, G_BRANCH); text(F_SMALL, C_WHITE, S(28), y, i + 2, h, branch, -1, DT_END_ELLIPSIS); left = i + S(46); }
    if (GetTickCount() < noteUntil) text(F_SMALL, C_WHITE, left, y, x - S(10) - left, h, note, -1, DT_END_ELLIPSIS);
    else text(F_SMALL, C_WHITE, left, y, x - S(10) - left, h, D && D->path ? D->path : *root ? root : L"No folder opened", -1, DT_PATH_ELLIPSIS);
}

/* ---------- sidebar ---------- */
static void side_bar(int x, int y, int w, int h, int total, int row)
{
    int vis = h / row; if (total <= vis) { sideTop = 0; return; }
    { int bh = h * vis / total, by; if (bh < S(20)) bh = S(20); by = y + MulDiv(h - bh, sideTop, total - vis); zone(x + w - S(10), y, S(10), h, Z_SBAR, 0); blend(x + w - S(10), by, S(10), bh, RGB(121,121,121), hot.id == Z_SBAR ? 180 : 100); }
}

static WCHAR cutPath[PATHS], treePath[PATHS];
static void draw_files(int x, int y, int w, int h)
{
    int row = S(22), i, vis; WCHAR t[200]; int over;
    text(F_SMALL, RGB(187,187,187), x + S(20), y, w, S(35), L"EXPLORER", -1, 0); y += S(35); h -= S(35);
    if (!*root) {
        text(F_UI, C_TEXT, x + S(20), y + S(6), w - S(36), S(20), L"You have not opened a folder.", -1, DT_END_ELLIPSIS);
        over = zone(x + S(20), y + S(38), w - S(40), S(28), Z_CMD, C_OPENDIR); push_button(x + S(20), y + S(38), w - S(40), S(28), 0xE8B7, L"Open Folder", over, 0);
        over = zone(x + S(20), y + S(74), w - S(40), S(28), Z_CMD, C_NEWPROJ); push_button(x + S(20), y + S(74), w - S(40), S(28), G_PROJECT, L"New Project", over, 2); return;
    }
    over = mouse.x >= x && mouse.x < x + w && mouse.y >= y - S(35) && mouse.y < y + h;
    zone(x, y, w, row, Z_ROOT, 0); box(x, y, w, row, RGB(46,46,47));
    glyph(F_TINY, C_TEXT, x + S(2), y, S(18), row, tree && tree->open ? 0xE70D : 0xE76C);
    lstrcpynW(t, leaf(root), 200); CharUpperW(t); text(F_BOLD, C_TEXT, x + S(20), y, w - S(24) - (over ? S(92) : 0), row, t, -1, DT_END_ELLIPSIS);
    if (over) {
        static const struct { int g, c; const WCHAR *s; } b[] = { { 0xE7C3, C_NEWHERE, L"New File" }, { 0xE8F4, C_NEWDIR, L"New Folder" }, { 0xE72C, C_REFRESH, L"Refresh" }, { 0xE8C4, C_COLLAPSE, L"Collapse all folders" } };
        for (i = 0; i < 4; i++) icon_button(x + w - S(92) + i * S(22), y, row, b[i].g, Z_CMD, b[i].c, b[i].s, 0, F_TINY);
    }
    y += row; h -= row; sideList = rc(x, y, w, h); zone(x, y, w, h, Z_SIDELIST, 0); vis = h / row; sideRows = nRows + (treeEdit == 1);
    if (sideTop > sideRows - vis) sideTop = sideRows - vis; if (sideTop < 0) sideTop = 0;
    clip(x, y, w, h);
    for (i = sideTop; i < sideRows && i <= sideTop + vis; i++) {
        int k = treeEdit == 1 && i > treeEditRow ? i - 1 : i, ry = y + (i - sideTop) * row, editing = treeEdit && i == treeEditRow, dx; Node *nd; int isDir = 0, depth = 0, unsaved = 0; WCHAR path[PATHS];
        if (editing && treeEdit == 1) nd = 0;
        else nd = rows[k];
        if (nd) { isDir = nd->dir; depth = nd->depth; } else { isDir = newIsDir; depth = newDepth; }
        dx = x + S(8) + (depth - 1) * S(8);
        if (!editing) {
            over = zone(x, ry, w, row, Z_ROW, k);
            if (k == treeAt) { box(x, ry, w, row, focusAt == AT_TREE ? C_PICK : C_PICKOFF); if (focusAt == AT_TREE) frame(x, ry, w, row, C_FOCUS); } else if (over && !rowMoving) box(x, ry, w, row, C_HOVER);
            if (rowMoving && k == dropRow) { box(x, ry, w, row, C_PICK); frame(x, ry, w, row, C_FOCUS); }
        }
        { int g; for (g = 1; g < depth; g++) box(x + S(8) + (g - 1) * S(8) + S(8), ry, 1, row, RGB(64,64,64)); }
        if (isDir) { glyph(F_TINY, C_TEXT, dx - S(2), ry, S(16), row, nd && nd->open ? 0xE70D : 0xE76C); folder_icon(editing ? fields[FD_TREE].t : nd->name, nd && nd->open, dx + S(16), ry, row); } else badge(editing ? fields[FD_TREE].t : nd->name, dx + S(16), ry, row);
        if (editing) draw_field(FD_TREE, dx + S(36), ry, x + w - S(6) - dx - S(36), row), clip(x, y, w, h);
        else {                                  /* a file with unsaved changes, and the folders above it, stand out */
            int q, n, tw = x + w - S(8) - dx - S(38); *path = 0;
            for (q = 0; q < nDocs; q++) if (docs[q]->path && dirty(docs[q]) && !docs[q]->gone) { if (!*path) node_path(nd, path); n = lstrlenW(path); if (!_wcsnicmp(docs[q]->path, path, n) && (isDir ? docs[q]->path[n] == '\\' : !docs[q]->path[n])) unsaved = 1; }
            if (*cutPath) { node_path(nd, path); if (!lstrcmpiW(path, cutPath)) unsaved = 2; }
            text(F_UI, unsaved == 2 ? RGB(110,110,110) : unsaved ? RGB(226,192,141) : C_TEXT, dx + S(38), ry, tw - (unsaved == 1 ? S(16) : 0), row, nd->name, -1, DT_END_ELLIPSIS);
            if (unsaved == 1) glyph(F_SMALL, RGB(226,192,141), x + w - S(26), ry, S(14), row, 0x25CF);
        }
    }
    if (rowMoving && dropRow == -1) frame(x, y, w - 1, h, C_FOCUS);
    unclip(); side_bar(x, y, w, h, sideRows, row);
    if (!nRows && !treeEdit) text(F_UI, C_DIM, x + S(20), y + S(6), w - S(30), S(20), L"This folder is empty.", -1, DT_END_ELLIPSIS);
    if (treeEdit && *nameErr) {                 /* why the name is not possible, right under the box */
        int ey = y + (treeEditRow - sideTop + 1) * row, ew = width(F_SMALL, nameErr, -1) + S(18), ex = x + S(24); if (ew < w - S(30)) ew = w - S(30); if (ex + ew > W - S(8)) ew = W - S(8) - ex; if (ey + S(26) > y + h) ey -= row + S(26);
        frame(ex, ey - row, x + w - S(6) - ex, row, RGB(190,17,0)); box(ex, ey, ew, S(26), RGB(90,29,29)); frame(ex, ey, ew, S(26), RGB(190,17,0)); text(F_SMALL, C_WHITE, ex + S(8), ey, ew - S(12), S(26), nameErr, -1, DT_END_ELLIPSIS);
    }
}

static void draw_search(int x, int y, int w, int h)
{
    int row = S(22), fx = x + S(20), fw = w - S(32), i, k, vis, at = 0; WCHAR t[300];
    text(F_SMALL, RGB(187,187,187), fx, y, w, S(35), L"SEARCH", -1, 0); y += S(35); h -= S(35);
    if (zone(x + S(2), y, S(16), S(26), Z_OPT, 5)) blend(x + S(2), y, S(16), S(26), C_WHITE, 26); tip(L"Show replace"); glyph(F_TINY, C_TEXT, x + S(2), y, S(16), S(26), sideRepl ? 0xE70D : 0xE76C);
    draw_field(FD_SIDE, fx, y, fw - S(50), S(26)); icon_button(fx + fw - S(46), y + S(2), S(22), 'A', Z_OPT, 3, L"Match case", sideCase, 0); icon_button(fx + fw - S(22), y + S(2), S(22), 'w', Z_OPT, 4, L"Whole words only", sideWord, 0); y += S(32); h -= S(32);
    if (sideRepl) { draw_field(FD_SIDEREPL, fx, y, fw - S(26), S(26)); icon_button(fx + fw - S(22), y + S(2), S(22), 0xE8AB, Z_SREPL, 0, L"Replace in all files", 0, F_TINY); y += S(32); h -= S(32); }
    if (searching && !nHits) lstrcpyW(t, L"Searching..."); else if (!fields[FD_SIDE].n) lstrcpyW(t, *root ? L"Type to search in all files." : L"Open a folder to search in all files.");
    else if (!nHits) lstrcpyW(t, L"No results found."); else _snwprintf(t, 300, L"%d%s result%s in %d file%s", nHits, nHits >= 10000 ? L"+" : L"", nHits == 1 ? L"" : L"s", nGroups, nGroups == 1 ? L"" : L"s");
    text(F_UI, C_DIM, fx, y, fw, row, t, -1, DT_END_ELLIPSIS); y += S(26); h -= S(26);
    sideList = rc(x, y, w, h); zone(x, y, w, h, Z_SIDELIST, 0); vis = h / row; sideRows = 0;
    for (i = 0; i < nGroups; i++) sideRows += 1 + (groups[i]->open ? groups[i]->n : 0);
    if (sideTop > sideRows - vis) sideTop = sideRows - vis; if (sideTop < 0) sideTop = 0;
    clip(x, y, w, h);
    for (i = 0; i < nGroups && at <= sideTop + vis; i++) {
        Group *g = groups[i]; int n = g->open ? g->n : 0, ry = y + (at - sideTop) * row;
        if (at >= sideTop) {
            WCHAR dir[PATHS]; int nw = width(F_UI, leaf(g->path), -1), cx;
            if (zone(x, ry, w, row, Z_GROUP, i)) box(x, ry, w, row, C_HOVER);
            glyph(F_TINY, C_TEXT, x + S(4), ry, S(16), row, g->open ? 0xE70D : 0xE76C); badge(g->path, x + S(22), ry, row);
            _snwprintf(t, 20, L"%d", g->n); cx = width(F_SMALL, t, -1) + S(10);
            text(F_UI, C_TEXT, x + S(44), ry, w - S(54) - cx, row, leaf(g->path), -1, DT_END_ELLIPSIS);
            lstrcpynW(dir, inside_root(g->path), PATHS); { WCHAR *s = wcsrchr(dir, '\\'); if (s) *s = 0; else *dir = 0; } text(F_SMALL, C_DIM, x + S(50) + nw, ry, w - S(62) - cx - nw, row, dir, -1, DT_END_ELLIPSIS);
            soft(x + w - S(12) - cx, ry + S(3), cx, row - S(6), S(8), RGB(77,77,77), 255); text(F_SMALL, C_WHITE, x + w - S(12) - cx, ry, cx, row, t, -1, DT_CENTER);
        }
        at++;
        for (k = sideTop > at ? sideTop - at : 0; k < n && at + k <= sideTop + vis; k++) {
            Hit *q = g->h + k; int qn = fields[FD_SIDE].n, hx = x + S(36), pre; ry = y + (at + k - sideTop) * row;
            if (zone(x, ry, w, row, Z_HIT, i << 16 | k)) box(x, ry, w, row, C_HOVER);
            pre = width(F_UI, q->text, q->at); { int hw = width(F_UI, q->text + q->at, qn < lstrlenW(q->text + q->at) ? qn : -1); if (hx + pre < x + w - S(12)) box(hx + pre, ry + S(2), hw, row - S(4), RGB(98,51,21)); }
            text(F_UI, C_TEXT, hx, ry, x + w - S(12) - hx, row, q->text, -1, DT_END_ELLIPSIS | DT_EXPANDTABS);
        }
        at += n;
    }
    unclip(); side_bar(x, y, w, h, sideRows, row);
}

/* ---------- start or stop the server, and its port ---------- */
static int server_w(int room) { return room < S(300) ? S(30) : (room < S(460) ? S(28) : S(66)) + S(72) + ((D && D->lang == L_ASAAN ? site_port() : server_on()) ? S(34) : 0); }
static void draw_server(int x, int y, int room)
{
    int site = D && D->lang == L_ASAAN, on = site ? site_port() : server_on(), stop = site ? C_STOP : C_STOPSERVE, h = S(26), a = room < S(460) ? S(28) : S(66), ox, ov, whole = room >= S(300); const WCHAR *start = site ? L"Start the website (F5) and open it in the browser" : L"Start the HTTP server and open this in the browser (Ctrl+F5)", *end = site ? L"Stop the website (Shift+F5)" : L"Stop the HTTP server"; WCHAR s[12]; COLORREF tone = on ? RGB(244,135,113) : RGB(137,209,133);
    if (!whole) { icon_button(x, y, h, on ? G_STOP : 0xE774, Z_CMD, on ? stop : C_SERVE, on ? end : start, 0, F_ICON); return; }
    if (on) { icon_button(x, y, h, G_OUT, Z_CMD, C_SERVE, L"Open in the browser (Ctrl+F5)", 0, F_ICON); x += S(34); }
    soft(x, y, a + S(72), h, S(6), C_GROUP, 255);
    ov = zone(x, y, a, h, Z_CMD, on ? stop : C_SERVE); tip(on ? end : start); if (ov) soft(x + S(2), y + S(2), a - S(4), h - S(4), S(4), C_WHITE, 28);
    shape(icon_path(on ? G_STOP : 0xE774), tone, x + S(6), y + (h - S(16)) / 2, S(16)); if (a > S(30)) text(F_UI, C_WHITE, x + S(27), y, a - S(27), h, on ? L"Stop" : L"Start", -1, 0);
    ox = x + a; box(ox, y + S(6), 1, h - S(12), RGB(88,88,92)); if (site) { if (on) shape("D 12 12 5", RGB(115,201,145), ox + S(7), y + (h - S(12)) / 2, S(12)); _snwprintf(s, 12, L"%d", on ? on : 8080); text(F_UI, on ? C_WHITE : C_TEXT, ox + S(on ? 23 : 18), y, S(46), h, s, -1, 0); return; }      /* the website chooses its own port */
    portR = rc(ox, y, S(72), h); ov = zone(ox, y, S(72), h, Z_CMD, C_PORTS); tip(L"Port of the HTTP server. Click to choose another one"); if (ov || portOpen) soft(ox + S(2), y + S(2), S(72) - S(4), h - S(4), S(4), C_WHITE, 28);
    if (on) shape("D 12 12 5", RGB(115,201,145), ox + S(5), y + (h - S(12)) / 2, S(12)); _snwprintf(s, 12, L"%d", server_port()); text(F_UI, on ? C_WHITE : C_TEXT, ox + S(on ? 18 : 12), y, S(42), h, s, -1, 0); glyph(F_TINY, C_DIM, ox + S(54), y, S(14), h, 0xE70D);
}

/* ---------- tabs ---------- */
static int tab_w(Doc *d) { int w = width(F_UI, doc_name(d), -1) + S(66); return w < S(120) ? S(120) : w > S(260) ? S(260) : w; }
static int run_term(void), start_again(int i);
static void red_stop(int x, int y, int s, int id, int arg, const WCHAR *hint) { if (zone(x, y, s, s, id, arg)) soft(x, y, s, s, S(5), C_WHITE, 28); tip(hint); shape(icon_path(G_STOP), RGB(244,135,113), x + (s - S(16)) / 2, y + (s - S(16)) / 2, S(16)); }
static void grey_button(int x, int y, int s, int code, int f, const WCHAR *hint) { zone(x, y, s, s, Z_DEAD, 5); tip(hint); glyph(f, RGB(92,92,92), x, y, s, s, code); }      /* there, but nothing to do now */
static void draw_tabs(int x, int y, int w, int h)
{
    int i, tx, total = 0, run = run_term(), busy = run >= 0 && terms[run]->running, tools = S(144) + server_w(w); static int lastW;
    box(x, y, w, h, C_TABS); tabBar = rc(x, y, w - tools, h); zone(x, y, w, h, Z_TABS, 0);
    for (i = 0; i < nDocs; i++) total += tab_w(docs[i]);
    if (w != lastW && D) { int at = 0; lastW = w; for (i = 0; docs[i] != D; i++) at += tab_w(docs[i]); if (at + tab_w(D) - tabX > w - tools) tabX = at + tab_w(D) - w + tools; if (at < tabX) tabX = at; }      /* the open file stays in view */
    if (tabX > total - (w - tools)) tabX = total - (w - tools); if (tabX < 0) tabX = 0;
    clip(x, y, w - tools, h); tx = x - tabX;
    for (i = 0; i < nDocs; i++) {
        Doc *d = docs[i]; int tw = tab_w(d), on = d == D, over, ox;
        if (tx + tw > x && tx < x + w - tools) {
            int vx = tx < x ? x : tx, vr = tx + tw < x + w - tools ? tx + tw : x + w - tools;
            over = zone(vx, y, vr - vx, h, Z_TAB, i); tip(d->gone ? L"This file was deleted or moved by another program. Save it to put it back." : d->path); box(tx, y, tw - 1, h, on ? C_EDIT : C_TAB);
            badge(doc_name(d), tx + S(10), y, h); text(F_UI, d->gone ? RGB(240,120,110) : on ? C_WHITE : d == E ? RGB(205,205,205) : RGB(150,150,150), tx + S(32), y, tw - S(62), h, doc_name(d), -1, DT_END_ELLIPSIS); if (d->gone) { int nw = width(F_UI, doc_name(d), -1); box(tx + S(32), y + h / 2 + 1, nw < tw - S(62) ? nw : tw - S(62), 1, RGB(240,120,110)); }
            ox = tx + tw - S(27);
            if (ox < x + w - tools - S(20)) {
                int cl = zone(ox, y + (h - S(20)) / 2, S(20), S(20), Z_TABX, i); tip(L"Close (Ctrl+W)"); if (cl) blend(ox, y + (h - S(20)) / 2, S(20), S(20), C_WHITE, 36);
                if (dirty(d) && !cl) glyph(F_SMALL, C_TEXT, ox, y, S(20), h, 0x25CF); else if (on || over || cl) glyph(F_TINY, C_TEXT, ox, y, S(20), h, 0xE8BB);
            }
        }
        tx += tw;
    }
    unclip();
    if (D) { draw_server(x + w - tools + S(4), y + (h - S(26)) / 2, w); icon_button(x + w - S(132), y + (h - S(26)) / 2, S(26), G_SIDE, Z_CMD, C_PREVIEW, L"Live preview to the side (Ctrl+Shift+V)", pvOn, F_ICON); if (!busy) { icon_button(x + w - S(100), y + (h - S(26)) / 2, S(26), 0xE768, Z_CMD, C_RUN, L"Run this file (F5)", 0, F_ICON); grey_button(x + w - S(68), y + (h - S(26)) / 2, S(26), 0xE72C, F_ICON, L"Restart. No program is running now"); } else { icon_button(x + w - S(68), y + (h - S(26)) / 2, S(26), 0xE72C, Z_TAGAIN, run, L"Restart the program (Ctrl+Shift+F5)", 0, F_ICON); red_stop(x + w - S(100), y + (h - S(26)) / 2, S(26), Z_TSTOP, run, terms[run]->stopAt ? L"Stopping. Click again to end it at once" : L"Stop the program (Shift+F5)"); } icon_button(x + w - S(36), y + (h - S(26)) / 2, S(26), 0xE712, Z_CMD, C_MORE, L"More", 0, F_ICON); }
}

/* ---------- the text ---------- */
static int bracket_kind(WCHAR c) { switch (c) { case '(': return 1; case '[': return 2; case '{': return 3; case ')': return -1; case ']': return -2; case '}': return -3; } return 0; }
static int line_tint(Doc *d, int l) { states(d, l); lex(d->lang, d->L[l].st & 0xFFF, d->L[l].t, d->L[l].n, tint); return d->L[l].n < 20000; }
static int match_bracket(Doc *d, Pos p, Pos *out)
{
    int k, dir, deep = 0, l = p.l, c = p.c, seen = 0;
    if (p.c >= d->L[p.l].n || !(k = bracket_kind(d->L[p.l].t[p.c])) || !line_tint(d, l) || tint[c] != K_TEXT) return 0;
    dir = k > 0 ? 1 : -1;
    for (;;) {
        for (; c >= 0 && c < d->L[l].n; c += dir) if (tint[c] == K_TEXT) { int b = bracket_kind(d->L[l].t[c]); if (b == k) deep++; else if (b == -k && !--deep) { *out = pos(l, c); return 1; } }
        l += dir; if (l < 0 || l >= d->nL || ++seen > 3000) return 0;
        if (!line_tint(d, l)) return 0;
        c = dir > 0 ? 0 : d->L[l].n - 1;
    }
}
static void find_brackets(void)
{
    static Doc *od; static unsigned ov; static Pos op; Pos p = D->cur[0].p;
    if (od == D && ov == D->ver && !cmp(op, p)) return;
    od = D; ov = D->ver; op = p; brA = p; brOk = match_bracket(D, p, &brB);
    if (!brOk && p.c) { brA.c--; brOk = match_bracket(D, brA, &brB); }
}

static void refind(void)                        /* all matches of the find box */
{
    Field *f = fields + FD_FIND; int i, at, opt = optCase | optWord << 1;
    if (!findOn || !D) { nFound = 0; foundDoc = 0; return; }
    if (foundDoc == D && foundVer == (int)D->ver && foundOpt == opt && !lstrcmpW(foundQ, f->t)) return;
    foundDoc = D; foundVer = D->ver; foundOpt = opt; lstrcpyW(foundQ, f->t); nFound = 0;
    if (f->n) for (i = 0; i < D->nL && nFound < 50000; i++) for (at = 0; (at = find_in(D->L + i, at, f->t, f->n, optCase, optWord)) >= 0; at += f->n) { found = grow(found, nFound + 1, &capFound, sizeof *found); found[nFound++] = pos(i, at); }
}
static int first_found(int line) { int a = 0, b = nFound; while (a < b) { int m = (a + b) / 2; if (found[m].l < line) a = m + 1; else b = m; } return a; }

static int lead(Doc *d, int l) { Line *q = d->L + l; int i, x = 0; for (i = 0; i < q->n; i++) if (q->t[i] == ' ') x++; else if (q->t[i] == '\t') x = (x / d->tab + 1) * d->tab; else return x; return -1; }
static int guide(Doc *d, int l) { int a = lead(d, l), i, b = -1; if (a >= 0) return a; a = -1; for (i = l; i >= 0 && i > l - 200 && a < 0; i--) a = lead(d, i); for (i = l; i < d->nL && i < l + 200 && b < 0; i++) b = lead(d, i); return a > b ? a : b < 0 ? 0 : b; }

static void draw_map(int x, int y, int w, int h)
{
    int per = S(2), vis = h / per, first = 0, i, k, top = line_at(D, (int)(D->sy / lh)), rowsOn = laid(D) ? line_at(D, (int)(D->sy / lh) + (ed.bottom - ed.top) / lh - 1) - top + 1 : (ed.bottom - ed.top) / lh, sy, x1 = x + w;
    if (D->nL > vis) { int reach = D->nL - 1; first = MulDiv(D->nL - vis, top, reach > 0 ? reach : 1); if (first > D->nL - vis) first = D->nL - vis; }
    states(D, first + vis); GdiFlush();
    for (i = first; i < D->nL && i < first + vis; i++) {
        Line *l = D->L + i; int col = 0, n = l->n < 200 ? l->n : 200, yy = y + (i - first) * per; DWORD *p = px + yy * W; if (!n) continue;
        lex(D->lang, l->st & 0xFFF, l->t, n, tint);
        for (k = 0; k < n && x + S(6) + col < x1; k++) {
            WCHAR c = l->t[k]; if (c == '\t') { col += D->tab; continue; }
            if (c > ' ') { COLORREF q = ink[tint[k]]; int j, a = 75; for (j = 0; j < per - (per > 1); j++) p[W * j + x + S(6) + col] = (30 + (GetRValue(q) - 30) * a / 100) << 16 | (30 + (GetGValue(q) - 30) * a / 100) << 8 | (30 + (GetBValue(q) - 30) * a / 100); }
            col++;
        }
    }
    sy = y + (top - first) * per; zone(x, y, w, h, Z_MAP, first);
    if (mouse.x >= x && mouse.x < x + w && mouse.y >= y && mouse.y < y + h) blend(x, sy, w, rowsOn * per, RGB(121,121,121), 60); else if (D->nL > rowsOn) blend(x, sy, w, rowsOn * per, RGB(121,121,121), 28);
}

static void flip(void)                          /* the two halves change places: the other one becomes the one you work in */
{
    Doc *d = D; RECT e = ed; int i; D = E; E = d; ed = ed2; ed2 = e; i = paneW; paneW = paneW2; paneW2 = i; i = gutterW; gutterW = gutterW2; gutterW2 = i; i = mapW; mapW = mapW2; mapW2 = i; dRight = !dRight;
}
static int diff_part(Doc *d, int l, int *a, int *b), diff_first(int l);
static void draw_text(int x, int y, int w, int h)
{
    static int dx[1024]; static const COLORREF pairs[3] = { RGB(255,215,0), RGB(218,112,214), RGB(23,159,255) };
    int bar = S(14), i, k, q0, q1, digits = 3, first, last, tx, ox, right, on = focusAt == AT_TEXT && active && !inOther, web, fi; WCHAR num[16]; Cur *c0 = D->cur; WCHAR *w0 = 0; int wn = 0, wholeWord = 1; Pos wa, wb;
    for (i = 1000; i <= D->nL; i *= 10) digits++;
    gutterW = S(26) + digits * cw + S(20); mapW = mapOn && w > S(500) ? S(90) : 0; box(x, y, w, h, C_EDIT);
    tx = x + gutterW; right = x + w - bar - mapW; ed = rc(tx, y, right - tx, h); if (!dx[0] || dx[0] != cw) for (i = 0; i < 1024; i++) dx[i] = cw;
    zone(x, y, gutterW, h, Z_GUTTER, 0); zone(tx, y, right - tx, h, Z_TEXT, 0);
    paneW = w; wrap_fit(D); q0 = (int)(D->sy / lh); q1 = (int)((D->sy + h) / lh); first = line_at(D, q0); last = line_at(D, q1);
    states(D, last); if (!inOther) { find_brackets(); refind(); } fi = first_found(first); ox = tx - (int)D->sx; web = langs[D->lang].mode == M_HTML || langs[D->lang].mode == M_XML || langs[D->lang].mode >= M_MARK;
    if (D->nCur == 1 && D != dfOld && D != dfNew) {      /* mark the other places of the same word */
        if (has_sel(c0) && c0->a.l == c0->p.l) { w0 = D->L[c0->p.l].t + lo(c0).c; wn = hi(c0).c - lo(c0).c; wholeWord = 0; for (i = 0; i < wn && w0[i] == ' '; i++) ; if (i == wn || wn > 200) wn = 0; }
        else if (!has_sel(c0)) { word_at(D, c0->p, &wa, &wb); if (wb.c > wa.c && letter(D->L[wa.l].t[wa.c])) { w0 = D->L[wa.l].t + wa.c; wn = wb.c - wa.c; } }
    }
    clip(x, y, right - x, h);
    for (i = first; i <= last; i++) {
        if (D->L[i].mark & LN_HIDE) { while (fi < nFound && found[fi].l <= i) fi++; continue; } {
        Line *l = D->L + i, v = *l; int nr = breaks(D, i), row0 = line_row(D, i), r, hx = nr > 1 ? hang(D, l) : 0, fi0 = fi, sw, n, here = 0, g, depth = l->st >> 12, colour, c1 = 0, c2 = l->n; Pos p0 = pos(i, 0);
        if (l->n > 500 && nr < 2) { c1 = col_at(D, i, (int)D->sx) - 200; c2 = col_at(D, i, (int)D->sx + right - tx) + 1; if (c1 < 0) c1 = 0; }      /* in a very long line only the part on the screen counts */
        for (k = 0; k < D->nCur && !here; k++) here = D->cur[k].p.l == i;
        lex(D->lang, l->st & 0xFFF, l->t, l->n, tint); colour = l->n < 20000 && (!web || (langs[D->lang].mode == M_HTML && (l->st >> 4 & 15) >= H_JS));
        for (r = 0; r < nr; r++) {              /* the rows of this line; only one without word wrap */
        int ly = y + (int)((row0 + r) * (double)lh - D->sy), ty = ly + S(1), s0 = nr > 1 ? brk[r] : 0, e0 = nr > 1 ? brk[r + 1] : l->n, end = r == nr - 1, at = s0, xx = r ? hx : 0;
        if (row0 + r > q1) break;
        if (row0 + r < q0) { if (colour && l->n < 3000) for (k = s0; k < e0; k++) if (tint[k] == K_TEXT) { int b = bracket_kind(l->t[k]); if (b > 0) depth = depth == 2 ? 0 : depth + 1; else if (b < 0) depth = depth ? depth - 1 : 2; } continue; }
        if (nr > 1) { c1 = s0; c2 = e0; v.n = e0; }
#define AT_X(q) (nr > 1 ? x_part(D, l, r, (q) < s0 ? s0 : (q)) : (p0.c = (q), x_raw(D, p0)))
        if (l->mark & LN_DIFF) box(tx, ly, right - tx, lh, D == dfOld ? RGB(58,32,34) : RGB(30,52,36));
        if (here && D->nCur == 1 && !has_sel(c0)) { if (!r) box(x + gutterW - S(4), ly, right - x, 1, RGB(48,48,48)); if (end) box(x + gutterW - S(4), ly + lh - 1, right - x, 1, RGB(48,48,48)); }
        if (l->mark & 3) box(x + gutterW - S(23), ly, S(3), lh, l->mark & MARK_NEW ? RGB(72,126,2) : RGB(27,129,168)); if (l->mark & MARK_GONE && !r) shape("F M 0 0 L 12 12 L 0 24 L 0 0", RGB(241,76,76), x + gutterW - S(23), ly - S(5), S(10)); if (l->mark & MARK_GONE_END && end) shape("F M 0 0 L 12 12 L 0 24 L 0 0", RGB(241,76,76), x + gutterW - S(23), ly + lh - S(6), S(10));
        if (!r && l->mark & MARK_ALL && D != dfNew) { zone(x + gutterW - S(25), ly, S(8), lh, Z_MARK, i); tip(L"Changed since the last commit. Click to compare"); }
        if (!r && D == dfNew) { if ((k = diff_first(i)) >= 0) { int on1 = zone(x + gutterW - S(18), ly, S(16), lh, Z_PUTBACK, k); tip(L"Put the old lines back"); glyph(F_TINY, on1 ? C_WHITE : RGB(190,190,190), x + gutterW - S(18), ly, S(16), lh, G_UNDO); } }
        else if (!r && (l->mark & LN_FOLD || can_fold(D, i))) { int shut = l->mark & LN_FOLD, on1 = zone(x + gutterW - S(17), ly, S(15), lh, Z_FOLD, i); tip(shut ? L"Open this block (Ctrl+Shift+])" : L"Close this block (Ctrl+Shift+[)"); if (shut || (mouse.x >= x && mouse.x < tx && mouse.y >= y && mouse.y < y + h)) glyph(F_TINY, on1 ? C_WHITE : RGB(150,150,150), x + gutterW - S(17), ly, S(15), lh, shut ? 0xE76C : 0xE70D); }
        if (!r) _snwprintf(num, 16, L"%d", i + 1); SelectObject(back, font[F_CODE]); SetTextColor(back, here ? RGB(198,198,198) : RGB(133,133,133)); n = lstrlenW(num); if (!r) ExtTextOutW(back, x + S(20) + (digits - n) * cw, ty, 0, 0, num, n, dx);
        clip(tx - S(1), y, right - tx + S(1), h); if (l->mark & LN_DIFF) { int a, b; if (diff_part(D, i, &a, &b)) { int x1 = AT_X(a), x2 = AT_X(b); box(ox + x1, ly, x2 - x1, lh, D == dfOld ? RGB(110,44,48) : RGB(40,94,54)); } }
        if (wn) for (k = nr > 1 && c1 >= wn ? c1 - wn + 1 : c1; (k = find_in(l, k, w0, wn, 1, wholeWord)) >= 0 && k <= c2; k += wn) { int a; if (!wholeWord && i == c0->p.l && k == lo(c0).c) continue; a = AT_X(k); box(ox + a, ly, AT_X(k + wn) - a, lh, wholeWord ? RGB(62,62,62) : RGB(52,58,64)); }
        for (fi = fi0; fi < nFound && found[fi].l == i; fi++) { int a, b, c = found[fi].c, m = lstrlenW(foundQ); if (nr > 1 ? c + m <= c1 || c >= c2 : c < c1 || c > c2) continue; a = AT_X(c); b = AT_X(c + m); box(ox + a, ly, b - a, lh, RGB(98,51,21)); }
        for (k = 0; k < D->nCur; k++) if (has_sel(D->cur + k)) {
            Pos a = lo(D->cur + k), b = hi(D->cur + k); int x1, x2; if (a.l > i || b.l < i || (a.l == i && a.c >= e0 && !end) || (b.l == i && b.c <= s0)) continue;
            x1 = AT_X(a.l == i ? a.c : 0); x2 = b.l == i ? AT_X(b.c) : AT_X(l->n) + (end ? cw / 2 : 0); box(ox + x1, ly, x2 - x1, lh, on || (findOn && focusAt == AT_FIELD) ? RGB(38,79,120) : RGB(58,61,65));
        }
        for (g = D->tab, k = guide(D, i); g < k + (lead(D, i) < 0); g += D->tab) box(ox + g * cw, ly, 1, lh, RGB(64,64,64));
        if (brOk && (brA.l == i || brB.l == i)) { Pos q = brA; if (q.l == i && q.c >= s0 && q.c < e0) frame(ox + x_of(D, q), ly, cw + 1, lh, RGB(136,136,136)); if (brB.l == i && brB.c >= s0 && brB.c < e0) frame(ox + x_of(D, brB), ly, cw + 1, lh, RGB(136,136,136)); }
        SelectObject(back, font[F_CODE]);
        while (at < e0 && ox + xx < right) {
            n = seg(D, &v, at, xx, &sw);
            if (ox + xx + sw > tx) {
                if (l->t[at] == '\t') ;
                else if (l->t[at] < 0x7F) {
                    int a = at, e = at + n, skip = (tx - ox - xx) / cw; if (skip > 0) a += skip; if (e > at + (right - ox - xx) / cw + 1) e = at + (right - ox - xx) / cw + 1;
                    if (colour && l->n < 3000) for (k = at; k < a; k++) if (tint[k] == K_TEXT) { int b = bracket_kind(l->t[k]); if (b > 0) depth = depth == 2 ? 0 : depth + 1; else if (b < 0) depth = depth ? depth - 1 : 2; }
                    while (a < e) {
                        int s = a, t = a < 20000 ? tint[a] : 0, b = colour && t == K_TEXT ? bracket_kind(l->t[a]) : 0; COLORREF q = ink[t];
                        if (b) { a++; if (b < 0) depth = depth ? depth - 1 : 2; q = pairs[depth]; if (b > 0) depth = depth == 2 ? 0 : depth + 1; }
                        else while (a < e && a - s < 1000 && (a < 20000 ? tint[a] : 0) == t && !(colour && t == K_TEXT && bracket_kind(l->t[a]))) a++;
                        SetTextColor(back, q); ExtTextOutW(back, ox + xx + (s - at) * cw, ty, 0, 0, l->t + s, a - s, dx);
                    }
                } else { SetTextColor(back, ink[at < 20000 ? tint[at] : 0]); TextOutW(back, ox + xx, ty, l->t + at, n); }
            } else if (colour && l->t[at] < 0x7F && l->n < 3000) for (k = at; k < at + n; k++) if (tint[k] == K_TEXT) { int b = bracket_kind(l->t[k]); if (b > 0) depth = depth == 2 ? 0 : depth + 1; else if (b < 0) depth = depth ? depth - 1 : 2; }
            at += n; xx += sw;
        }
        if (!D->ww) { p0.c = l->n; k = l->n < 3000 ? (at == l->n ? xx : x_raw(D, p0)) : l->n * cw; if (k > D->wide) D->wide = k; }
        if (on) for (k = 0; k < D->nCur; k++) if (D->cur[k].p.l == i && D->cur[k].p.c >= s0 && (D->cur[k].p.c < e0 || end)) { int cx = ox + x_of(D, D->cur[k].p); if (cx >= tx - 1 && cx < right) caret(cx, ly, S(2), lh); }
        for (k = 0; k < D->nProb; k++) if (D->prob[k].l == i || (end && i == D->nL - 1 && D->prob[k].l > i)) {      /* a red line under a mistake, with what is wrong as its tip */
            Prob *p = D->prob + k; int a = p->l > i ? l->n : p->c, b, x1, x2, j; if (a < 0) for (a = 0; a < l->n && (l->t[a] == ' ' || l->t[a] == '\t'); a++) ; if (a > l->n) a = l->n; b = p->e > a ? p->e : p->c < 0 ? l->n : a; if (b == a) while (b < l->n && is_word(l->t[b])) b++; if (b == a && b < l->n) b++; if (b > l->n) b = l->n;
            if (nr > 1 && (a >= e0 && !end)) continue; if (nr > 1 && b <= s0 && a < s0) continue; if (nr > 1 && b > e0) b = e0; x1 = ox + AT_X(a); x2 = b > a ? ox + AT_X(b) : x1 + cw; if (x1 < tx) x1 = tx; if (x2 > right) x2 = right; if (x2 <= x1) continue;
            for (j = 0; x1 + j * S(2) < x2; j++) box(x1 + j * S(2), ly + lh - S(3) + (j & 1 ? S(1) : 0), S(2), S(1), RGB(241,76,76)); zone(x1, ly, x2 - x1, lh, Z_TEXT, 1); tip(p->s);
        }
        if (end && l->mark & LN_FOLD && ox + xx + cw / 2 < right) { int fx = ox + xx + cw / 2, on1; if (fx >= tx) { on1 = zone(fx, ly + S(3), S(22), lh - S(6), Z_FOLD, i); tip(L"Open this block (Ctrl+Shift+])"); box(fx, ly + S(3), S(22), lh - S(6), on1 ? RGB(80,80,85) : RGB(55,55,60)); text(F_SMALL, C_TEXT, fx, ly + S(1), S(22), lh - S(6), L"\x2026", -1, DT_CENTER | DT_NOCLIP); } }
        clip(x, y, right - x, h);
        } }
    }
    if (D->pad && D->padN == D->nL) { if (D->padTop) box(tx, y - (int)D->sy, right - tx, D->padTop * lh, RGB(40,40,42)); for (i = first; i <= last; i++) if (D->pad[i]) box(tx, y + (int)((D->top[i + 1] - D->pad[i]) * (double)lh - D->sy), right - tx, D->pad[i] * lh, RGB(40,40,42)); }      /* the other side has more lines here */
    unclip();
    if (D->sx > 0) for (i = 0; i < S(6); i++) blend(tx + i - S(2), y, 1, h, 0, 60 - i * 60 / S(6));
    if (mapW) draw_map(right, y, mapW, h);
    {   /* scrollbar, with marks for matches and the cursor */
        int bx = x + w - bar, all = rows_all(D), total = (all - 1) * lh + h, bh = MulDiv(h, h, total), by; if (bh < S(20)) bh = S(20); by = y + (int)((h - bh) * (D->sy / (total - h > 0 ? total - h : 1)));
        box(bx, y, 1, h, RGB(50,50,50)); zone(bx, y, bar, h, Z_VBAR, bh);
        for (i = 0; i < nFound && i < 3000; i++) box(bx + bar / 3, y + (int)((double)line_row(D, found[i].l) * h / all), bar / 3, S(3), RGB(209,134,22));
        for (i = 0; i < D->nProb; i++) box(bx + bar * 2 / 3, y + (int)((double)line_row(D, D->prob[i].l < D->nL ? D->prob[i].l : D->nL - 1) * h / all), bar / 3, S(3), RGB(241,76,76));
        box(bx + 1, y + (int)((double)row_of(D, c0->p) * h / all), bar - 1, S(2), RGB(160,160,160));
        if (all > 1) blend(bx + 1, by, bar - 1, bh, RGB(121,121,121), hot.id == Z_VBAR ? 170 : 100);
    }
    if (!D->ww && (D->wide + 3 * cw > right - tx || D->sx > 0)) { int vw = right - tx, total = D->wide + 4 * cw, bw; if (total < vw + D->sx) total = vw + (int)D->sx; bw = MulDiv(vw, vw, total); if (bw < S(20)) bw = S(20); zone(tx, y + h - S(12), vw, S(12), Z_HBAR, bw); blend(tx + (int)((vw - bw) * (D->sx / (total - vw > 0 ? total - vw : 1))), y + h - S(11), bw, S(10), RGB(121,121,121), hot.id == Z_HBAR ? 170 : 80); }
}

static void draw_find(void)
{
    int room = ed.right - ed.left + gutterW - S(16), w = room < S(420) ? room : S(420), x = ed.right - w - S(8), y = ed.top, h = S(replOn ? 66 : 34), i, cur = 0, count = w > S(330), small = w < S(250), fw = w - S(count ? 250 : small ? 114 : 162), bx = x + fw + S(28); WCHAR t[60];
    shadow(x, y, w, h); card(x, y, w, h, S(6), C_SIDE, RGB(69,69,69)); zone(x, y, w, h, Z_DEAD, 1);
    if (zone(x + S(3), y + S(3), S(18), h - S(6), Z_FEXPAND, 0)) blend(x + S(3), y + S(3), S(18), h - S(6), C_WHITE, 26); tip(L"Show or hide replace (Ctrl+H)"); glyph(F_TINY, C_TEXT, x + S(3), y, S(18), h, replOn ? 0xE70D : 0xE76C);
    draw_field(FD_FIND, x + S(24), y + S(4), fw, S(26));
    if (!small) { icon_button(bx, y + S(6), S(22), 'A', Z_OPT, 0, L"Match case", optCase, 0); icon_button(bx + S(24), y + S(6), S(22), 'w', Z_OPT, 1, L"Whole words only", optWord, 0); }
    if (nFound) { Pos p = lo(D->cur); for (i = 0; i < nFound; i++) if (!cmp(found[i], p)) { cur = i + 1; break; } if (cur && has_sel(D->cur)) _snwprintf(t, 60, L"%d of %d", cur, nFound); else _snwprintf(t, 60, L"%d found", nFound); } else lstrcpyW(t, L"No results");
    if (count) text(F_SMALL, nFound || !fields[FD_FIND].n ? C_TEXT : RGB(244,135,113), bx + S(52), y + S(4), S(88), S(26), t, -1, DT_END_ELLIPSIS);
    icon_button(x + w - S(80), y + S(6), S(22), 0xE74A, Z_FPREV, 0, L"Previous match (Shift+Enter)", 0, F_TINY); icon_button(x + w - S(56), y + S(6), S(22), 0xE74B, Z_FNEXT, 0, L"Next match (Enter)", 0, F_TINY); icon_button(x + w - S(30), y + S(6), S(22), 0xE8BB, Z_FCLOSE, 0, L"Close (Esc)", 0, F_TINY);
    if (replOn) {
        if (fw > w - S(small ? 122 : count ? 230 : 180)) fw = w - S(small ? 122 : count ? 230 : 180); draw_field(FD_REPL, x + S(24), y + S(36), fw, S(26));
        for (i = 0; i < 2; i++) { int bx = x + fw + S(28) + i * S(small ? 46 : count ? 88 : 66), bw = small ? S(42) : i ? S(count ? 108 : 82) : S(count ? 84 : 62), over = zone(bx, y + S(36), bw, S(26), i ? Z_FALL : Z_FREPL, 0); tip(i ? L"Replace every match (Ctrl+Alt+Enter)" : L"Replace this match (Enter)"); push_button(bx, y + S(36), bw, S(26), count ? (i ? G_LINES : 0xE8AB) : 0, i ? (small ? L"All" : L"Replace All") : small ? L"One" : L"Replace", over, 0); }
    }
}

static void draw_suggest(void)
{
    int row = S(20), n = nSug < 10 ? nSug : 10, w = S(260), x, y, i; Pos p = D->cur[0].p; Pos q = pos(p.l, sugFrom);
    x = ed.left - (int)D->sx + x_of(D, q) - S(22); y = ed.top + (int)((row_of(D, q) + 1) * (double)lh - D->sy);
    if (y + n * row > ed.bottom) y -= lh + n * row + S(2); if (x + w > ed.right) x = ed.right - w; if (x < 0) x = 0;
    if (sugAt < sugTop) sugTop = sugAt; if (sugAt >= sugTop + n) sugTop = sugAt - n + 1;
    shadow(x, y, w, n * row + 2); box(x, y, w, n * row + 2, C_SIDE); frame(x, y, w, n * row + 2, RGB(69,69,69));
    for (i = sugTop; i < sugTop + n; i++) {
        int ry = y + 1 + (i - sugTop) * row, on = zone(x + 1, ry, w - 2, row, Z_SUGGEST, i), k = word_kind(D->lang, sug[i], lstrlenW(sug[i])), pn = p.c - sugFrom;
        if (i == sugAt) box(x + 1, ry, w - 2, row, C_PICK); else if (on) box(x + 1, ry, w - 2, row, C_HOVER);
        text(F_SMALL, k ? ink[K_WORD] : RGB(117,190,255), x + S(4), ry, S(16), row, k ? L"\x25C6" : L"ab", -1, DT_CENTER | DT_NOCLIP);
        text(F_UI, C_TEXT, x + S(24), ry, w - S(28), row, sug[i], -1, DT_END_ELLIPSIS); text(F_UI, RGB(24,163,255), x + S(24), ry, w - S(28), row, sug[i], pn, 0);
    }
}

static int welcome_zone(int y, int h, int x, int ry, int w, int rh, int id, int arg)      /* only the part that is in view can be clicked */
{
    int a = ry < y ? y : ry, b = ry + rh > y + h ? y + h : ry + rh; return zone(x, a, w, b - a, id, arg);
}
static void draw_welcome(int x, int y, int w, int h)
{
    static const struct { int cmd, g; const WCHAR *s, *keys; } a[] = { { C_NEWPROJ, G_PROJECT, L"New Project...", L"Ctrl+Shift+N" }, { C_NEW, 0xE7C3, L"New File", L"Ctrl+N" }, { C_OPEN, 0xE8E5, L"Open File...", L"Ctrl+O" }, { C_OPENDIR, 0xE8B7, L"Open Folder...", L"Ctrl+K Ctrl+O" }, { C_QUICK, 0xE721, L"Go to File...", L"Ctrl+P" }, { C_PALETTE, G_LINES, L"All Commands", L"Ctrl+Shift+P" } };
    static const struct { int cmd, g; COLORREF c; const WCHAR *s, *what; } b[] = {
        { C_SERVE, 0xE774, RGB(137,209,133), L"Open your site in the browser", L"Start the HTTP server for this folder" }, { C_VIEWSEARCH, 0xE721, RGB(86,170,255), L"Search in all files", L"Find and replace text in the whole folder" },
        { C_TERMINAL, 0xE756, RGB(229,192,123), L"Use the terminal", L"Run commands without leaving the editor" }, { C_SETTINGS, 0xE713, RGB(197,134,192), L"Make it yours", L"Auto Save, text size, server port and more" }, { C_KEYS, 0xE765, RGB(244,135,113), L"Learn the shortcuts", L"See every key in one list" } };
    int wide = w >= S(540), pad = S(w < S(400) ? 16 : 32), gap = S(w < S(800) ? 32 : 56), all = w - 2 * pad, lim = S(wide ? 900 : 460), row = S(32), step = S(66), head = S(96), title = S(34), nr = nRecent < 5 ? nRecent : 5;
    int lh1 = title + 6 * row, lh2 = title + (nr ? nr : 1) * row, rh = title + 5 * step, left = lh1 + S(24) + lh2, need, x0, cx, cy, cw1, i, on, k;
    if (all > lim) all = lim; x0 = x + (w - all) / 2; cw1 = wide ? (all - gap) / 2 : all; need = head + (wide ? (left > rh ? left : rh) : left + S(24) + rh);
    box(x, y, w, h, C_EDIT); zone(x, y, w, h, Z_DEAD, 2); clip(x, y, w, h);
    k = need + S(*root ? 72 : 48); welTop = within(welTop, 0, k > h ? k - h : 0); cy = k > h ? y + S(*root ? 48 : 24) - welTop : y + (h - need) * 2 / 5; if (k <= h && *root && cy < y + S(48)) cy = y + S(48);
    /* the name */
    logo(x0, cy - S(2), S(56));
    text(F_BIG, C_WHITE, x0 + S(68), cy - S(6), all - S(68), S(40), L"Klyntiq", -1, 0); text(F_UI, C_DIM, x0 + S(70), cy + S(34), all - S(70), S(22), L"Small, fast code editor", -1, DT_END_ELLIPSIS); cy += head;
    /* left: start, then recent folders */
    text(F_HEAD, C_WHITE, x0, cy, cw1, S(26), L"Start", -1, 0);
    for (i = 0; i < 6; i++) {
        int ry = cy + title + i * row, kw = cw1 < S(230) ? 0 : width(F_SMALL, a[i].keys, -1) + S(14); on = welcome_zone(y, h, x0 - S(8), ry, cw1 + S(16), row, Z_CMD, a[i].cmd); if (on) soft(x0 - S(8), ry, cw1 + S(16), row, S(5), C_HOVER, 255);
        glyph(F_ICON, RGB(86,170,255), x0, ry, S(20), row, a[i].g); text(F_UI, on ? C_WHITE : C_TEXT, x0 + S(32), ry, cw1 - S(36) - kw, row, a[i].s, -1, DT_END_ELLIPSIS);
        if (kw) soft(x0 + cw1 - kw, ry + S(6), kw, row - S(12), S(4), RGB(49,49,52), 255); text(F_SMALL, RGB(170,170,170), x0 + cw1 - kw, ry, kw, row, a[i].keys, -1, DT_CENTER);
    }
    k = cy + lh1 + S(24); text(F_HEAD, C_WHITE, x0, k, cw1, S(26), L"Recent", -1, 0);
    for (i = 0; i < nr; i++) {
        int ry = k + title + i * row, nw = width(F_UI, leaf(recent[i]), -1), px; WCHAR up[PATHS]; if (nw > cw1 / 2) nw = cw1 / 2; px = x0 + S(32) + nw + S(12); folder_of(recent[i], up);
        on = welcome_zone(y, h, x0 - S(8), ry, cw1 + S(16), row, Z_RECENT, i); tip(recent[i]); if (on) soft(x0 - S(8), ry, cw1 + S(16), row, S(5), C_HOVER, 255);
        folder_icon(L"", 0, x0 + S(2), ry, row); text(F_UI, on ? C_WHITE : C_TEXT, x0 + S(32), ry, nw + 2, row, leaf(recent[i]), -1, DT_END_ELLIPSIS); text(F_SMALL, C_DIM, px, ry, x0 + cw1 - px, row, up, -1, DT_PATH_ELLIPSIS);
    }
    if (!nr) text(F_UI, C_DIM, x0, k + title, cw1, row, L"Folders you open are shown here", -1, DT_END_ELLIPSIS);
    /* right: what you can do */
    cx = wide ? x0 + cw1 + gap : x0; k = wide ? cy : cy + left + S(24); text(F_HEAD, C_WHITE, cx, k, cw1, S(26), L"Get to know Klyntiq", -1, 0);
    for (i = 0; i < 5; i++) {
        int ry = k + title + i * step, ch = step - S(8), none = !*root && i < 2; on = welcome_zone(y, h, cx, ry, cw1, ch, Z_CMD, none ? C_OPENDIR : b[i].cmd); card(cx, ry, cw1, ch, S(8), on ? RGB(50,50,54) : RGB(38,38,40), on ? RGB(84,84,88) : RGB(54,54,57));
        soft(cx + S(12), ry + (ch - S(34)) / 2, S(34), S(34), S(8), b[i].c, 38); glyph(F_ICON, b[i].c, cx + S(12), ry, S(34), ch, b[i].g);
        text(F_UI, C_WHITE, cx + S(58), ry + S(9), cw1 - S(86), S(20), b[i].s, -1, DT_END_ELLIPSIS); text(F_SMALL, RGB(160,160,160), cx + S(58), ry + S(29), cw1 - S(86), S(18), none ? L"Open a folder first" : b[i].what, -1, DT_END_ELLIPSIS); glyph(F_TINY, on ? C_WHITE : C_DIM, cx + cw1 - S(26), ry, S(16), ch, 0xE76C);
    }
    unclip(); if (*root) { box(x, y, w, S(36), C_EDIT); zone(x, y, w, S(36), Z_DEAD, 2); draw_server(x + w - server_w(w) - S(8), y + S(5), w); }
}

/* ---------- terminal ---------- */
static void clock_text(DWORD ms, int whole, WCHAR *s)      /* 0.42 s, 12.3 s, 1:05, 1:02:03 */
{
    int n = ms / 1000; if (n >= 3600) _snwprintf(s, 20, L"%d:%02d:%02d", n / 3600, n / 60 % 60, n % 60); else if (whole || n >= 60) _snwprintf(s, 20, L"%d:%02d", n / 60, n % 60);
    else if (n >= 10) _snwprintf(s, 20, L"%d.%d s", n, (int)(ms / 100 % 10)); else _snwprintf(s, 20, L"%d.%02d s", n, (int)(ms / 10 % 100));
}
static int draw_clock(int x, int y, int w, int hh)      /* how long the program has been running, or took, with Stop and Restart. Gives its width */
{
    Term *t = terms[termAt]; WCHAR c[20], s[80]; int r = x + w - S(124), full, a, room = w - S(100) - S(120) - S(68); COLORREF q = t->running ? RGB(137,209,133) : t->how == 1 ? RGB(244,135,113) : C_DIM; const WCHAR *note = t->running ? L"How long this program has been running" : L"How long the last program ran";
    if (t->running) icon_button(r + S(28), y + S(6), S(24), 0xE72C, Z_TAGAIN, termAt, L"Restart (Ctrl+Shift+F5)", 0, F_TINY); else grey_button(r + S(28), y + S(6), S(24), 0xE72C, F_TINY, L"Restart. Nothing is running here now");
    if (!t->running) { if (start_again(termAt)) icon_button(r, y + S(6), S(24), 0xE768, Z_TAGAIN, termAt, L"Run it again (Ctrl+Shift+F5)", 0, F_TINY); else grey_button(r, y + S(6), S(24), 0xE768, F_TINY, L"Type a command first. This runs it again"); } else { red_stop(r, y + S(6), S(24), Z_TSTOP, termAt, t->stopAt ? L"Stopping. Click again to end it at once" : L"Stop (Shift+F5)"); }
    if (!t->timed) return x + w - S(68) - r;
    clock_text(t->running ? GetTickCount() - t->since : t->took, t->running, c);
    if (t->running) _snwprintf(s, 80, t->stopAt ? L"Stopping  %s" : L"Running  %s", c); else if (t->how == 1) _snwprintf(s, 80, L"Failed (code %d) after %s", t->code, c); else _snwprintf(s, 80, t->how ? L"Stopped after %s" : L"Finished in %s", c);
    full = width(F_SMALL, s, -1); if (full + S(40) + x + w - S(68) - r > room) { lstrcpyW(s, c); full = width(F_SMALL, s, -1); } a = full + S(24); r -= a + S(4); if (r < x + S(8)) return x + w - S(68) - r - a;
    zone(r, y, a, hh, Z_DEAD, 3); tip(note); soft(r + S(4), y + hh / 2 - S(4), S(8), S(8), S(4), q, 255); text(F_SMALL, t->how == 1 && !t->running ? q : C_TEXT, r + S(18), y, full + S(4), hh, s, -1, 0); return x + w - S(68) - r;
}
static void draw_panel(int x, int y, int w, int h)
{
    int i, tx, hh = S(35), first, k, side; Term *t; static int dx[600];
    box(x, y, w, h, C_EDIT); box(x, y, w, 1, RGB(80,80,80)); zone(x, y, w, h, Z_DEAD, 3); zone(x, y - S(3), w, S(6), Z_PSPLIT, 0);
    tx = x + S(100); side = nTerms ? draw_clock(x, y, w, hh) : 0; if (x + w - S(68) - side > x + S(95)) text(F_SMALL, C_TEXT, x + S(20), y, S(70), hh, L"TERMINAL", -1, 0);      /* in a small window the time is more useful */
    for (i = 0; i < nTerms; i++) {
        int tw = width(F_SMALL, terms[i]->title, -1) + S(34), on; if (tw > S(170)) tw = S(170); if (tx + tw > x + w - S(70) - side) break;
        on = zone(tx, y + S(6), tw, hh - S(12), Z_TERMTAB, i); if (i == termAt) soft(tx, y + S(6), tw, hh - S(12), S(5), C_PICKOFF, 255); else if (on) soft(tx, y + S(6), tw, hh - S(12), S(5), C_HOVER, 255);
        text(F_SMALL, i == termAt ? C_WHITE : C_DIM, tx + S(8), y, tw - S(30), hh, terms[i]->title, -1, DT_END_ELLIPSIS); icon_button(tx + tw - S(22), y + (hh - S(18)) / 2, S(18), 0xE8BB, Z_TERMX, i, L"Stop and close this terminal", 0, F_TINY); tx += tw + S(2);
    }
    icon_button(x + w - S(64), y + S(6), S(24), 0xE710, Z_CMD, C_NEWTERM, L"New terminal", 0, F_TINY); icon_button(x + w - S(36), y + S(6), S(24), 0xE8BB, Z_CMD, C_PANEL, L"Hide panel (Ctrl+J)", 0, F_TINY);
    termR = rc(x + S(20), y + hh, w - S(34), h - hh - S(4)); if (!nTerms) return;
    t = terms[termAt]; term_size(t, (termR.right - termR.left) / cw, (termR.bottom - termR.top) / lh); zone(termR.left - S(16), termR.top, w - S(18), termR.bottom - termR.top, Z_TERM, 0);
    if (!dx[0] || dx[0] != cw) for (i = 0; i < 600; i++) dx[i] = cw;
    if (t->view > t->nOld) t->view = t->nOld; first = t->nOld - t->view;
    { Pos a = cmp(t->sa, t->sp) < 0 ? t->sa : t->sp, b = cmp(t->sa, t->sp) < 0 ? t->sp : t->sa; WCHAR s[600];
    for (i = 0; i < t->rows; i++) {
        int n, ly = termR.top + i * lh, abs = first + i + t->dropped; Cell *c = term_line(t, first + i, &n); if (n > 600) n = 600;
        for (k = 0; k < n;) { int e = k; COLORREF q = c[k].b; while (e < n && c[e].b == q) e++; if (q != NOCOLOR) box(termR.left + k * cw, ly, (e - k) * cw, lh, q); k = e; }
        if (cmp(a, b) && abs >= a.l && abs <= b.l) { int s1 = abs == a.l ? a.c : 0, s2 = abs == b.l ? b.c : t->cols; box(termR.left + s1 * cw, ly, (s2 - s1) * cw, lh, RGB(38,79,120)); }
        SelectObject(back, font[F_CODE]);
        for (k = 0; k < n;) {
            int e = k, m = 0, blankRun = 1; COLORREF q = c[k].f;
            while (e < n && c[e].f == q && m < 599) { s[m] = c[e].c; if (s[m] != ' ') blankRun = 0; m++; if (is_wide(c[e].c)) { e++; if (m) break; } e++; }
            if (!blankRun) { SetTextColor(back, q == NOCOLOR ? C_TEXT : q); ExtTextOutW(back, termR.left + k * cw, ly + S(1), 0, 0, s, m, dx); } k = e;
        }
    } }
    if (focusAt == AT_TERM && active && !t->hide && !t->view) caret(termR.left + t->cx * cw, termR.top + t->cy * lh, S(2), lh);
    else if (!t->view && !t->hide) frame(termR.left + t->cx * cw, termR.top + t->cy * lh, cw, lh, RGB(120,120,120));
    if (t->nOld) { int th = termR.bottom - termR.top, total = t->nOld + t->rows, bh = MulDiv(th, t->rows, total); if (bh < S(20)) bh = S(20); zone(x + w - S(12), termR.top, S(12), th, Z_TBAR, bh); blend(x + w - S(11), termR.top + MulDiv(th - bh, t->nOld - t->view, t->nOld), S(10), bh, RGB(121,121,121), hot.id == Z_TBAR ? 170 : 90); }
}

static void draw_quick(void)
{
    int w = W < S(640) ? W - S(20) : S(600), x = (W - w) / 2, y = S(30), row = S(24), room, n = nPicks < 13 ? nPicks : 13, i, h = S(38) + (n ? n * row + S(4) : S(26));
    if (pvOn) { room = pvArea.left - S(24); if (room - S(20) > S(300)) { if (w > room - S(20)) w = room - S(20); if (x + w > room) x = room - w; } else pvHidden = 1; }      /* the page is drawn above everything, so the box stays beside it */
    shadow(x, y, w, h); card(x, y, w, h, S(6), C_SIDE, RGB(69,69,69)); zone(0, 0, 0, 0, Z_DEAD, 4); zone(x, y, w, h, Z_DEAD, 4); draw_field(FD_QUICK, x + S(6), y + S(6), w - S(12), S(26));
    if (pickAt < pickTop) pickTop = pickAt; if (pickAt >= pickTop + n) pickTop = pickAt - n + 1; if (pickTop < 0) pickTop = 0;
    if (!n) text(F_UI, C_DIM, x + S(12), y + S(36), w - S(24), S(24), quickOn == 1 && *root && !files && !wcschr(L">@:", fields[FD_QUICK].t[0]) ? L"Reading the folder..." : quickOn == 1 && !*root && fields[FD_QUICK].t[0] != '>' && fields[FD_QUICK].t[0] != '@' ? L"Open a folder to find its files here. Type > for commands." : fields[FD_QUICK].t[0] == '@' && fields[FD_QUICK].n < 2 ? L"No symbols were found in this file" : L"Nothing found", -1, 0);
    for (i = pickTop; i < pickTop + n; i++) {
        Pick *p = picks + i; int ry = y + S(38) + (i - pickTop) * row, on = zone(x, ry, w, row, Z_QUICK, i), lx = x + S(12), lw;
        if (i == pickAt) soft(x + S(4), ry, w - S(8), row, S(4), C_PICK, 255); else if (on) soft(x + S(4), ry, w - S(8), row, S(4), C_HOVER, 255);
        if (p->kind == 1) { badge(p->label, lx, ry, row); lx += S(24); }
        lw = width(F_UI, p->label, -1); text(F_UI, C_TEXT, lx, ry, x + w - S(12) - lx, row, p->label, -1, DT_END_ELLIPSIS);
        if (p->kind == 1) text(F_SMALL, C_DIM, lx + lw + S(8), ry, x + w - S(20) - lx - lw, row, p->detail, -1, DT_PATH_ELLIPSIS); else text(F_SMALL, C_DIM, lx, ry, x + w - S(12) - lx, row, p->detail, -1, DT_RIGHT);
    }
}

static void draw_settings(void);
static void draw_tip(void)
{
    int w, h = S(24), x, y;
    if (!tipOn || !hot.tip) return;
    w = width(F_SMALL, hot.tip, -1) + S(16); if (w > W - S(8)) w = W - S(8);
    x = hot.r.left == 0 && hot.r.right == S(48) ? hot.r.right + S(4) : mouse.x; y = hot.r.left == 0 && hot.r.right == S(48) ? hot.r.top + S(12) : hot.r.bottom + S(4);
    if (x + w > W - S(4)) x = W - w - S(4); if (hot.id == Z_PV) y = hot.r.top - h - S(4); if (y + h > H) y = hot.r.top - h - S(4);
    shadow(x, y, w, h); card(x, y, w, h, S(4), C_SIDE, RGB(80,80,80)); text(F_SMALL, C_TEXT, x + S(8), y, w - S(12), h, hot.tip, -1, DT_END_ELLIPSIS);
}

static void draw_crumbs(int x, int y, int w, int h)
{
    WCHAR p[PATHS], *s = p; int cx = x + S(16);
    box(x, y, w, h, C_EDIT); zone(x, y, w, h, Z_DEAD, 5); if (!D->path) { text(F_SMALL, C_DIM, cx, y, w, h, doc_name(D), -1, 0); return; }
    lstrcpynW(p, inside_root(D->path), PATHS);
    while (s && *s && cx < x + w - S(20)) { WCHAR *e = wcschr(s, '\\'); int tw; if (e) *e = 0; if (!e) { badge(s, cx, y, h); cx += S(20); } tw = width(F_SMALL, s, -1); text(F_SMALL, RGB(169,169,169), cx, y, x + w - cx - S(4), h, s, -1, DT_END_ELLIPSIS); cx += tw + S(4); if (e) { glyph(F_TINY, C_DIM, cx, y, S(12), h, 0xE76C); cx += S(16); } s = e ? e + 1 : 0; }
}

static void draw_half(int x, int y, int w, int h, int other)            /* path, text and a close button */
{
    int top = S(22), n = nZones, f = nFound, b = brOk;
    if (other) { flip(); inOther = 1; nFound = brOk = 0; } draw_crumbs(x, y, w - (E ? S(26) : 0), top); if (E) box(x + w - S(26), y, S(26), top, C_EDIT); draw_text(x, y + top, w, h - top);
    if (other) { flip(); inOther = 0; nFound = f; brOk = b; nZones = n; zone(x, y, w, h, Z_OTHER, 0); }
    if (E) { icon_button(x + w - S(24), y + S(1), S(20), 0xE8BB, Z_HALFX, other, L"Close this half. The file stays open (Ctrl+\\)", 0, F_TINY); if (!other) box(x, y, w, S(2), C_FOCUS); }
}

static void draw_preview(int x, int y, int w, int h), draw_new(void), draw_feedback(void);
static void diff_check(void);
static void render(void)
{
    int th = S(30), sh = S(22), x = S(48), y = th, h = H - th - sh, w, ph = 0, k, pw = 0, all;
    diff_check(); if (D) fold_show(D); if (E) fold_show(E); nZones = 0; nCars = 0; SetRectEmpty(&portR); draw_title();
    if (fbOn) { draw_feedback(); draw_tip(); GdiFlush(); stale = 0; return; }
    if (setOn) { draw_settings(); draw_tip(); GdiFlush(); stale = 0; return; }
    if (newOn) { draw_new(); draw_tip(); GdiFlush(); stale = 0; return; }
    draw_activity(y, h); draw_status(H - sh, sh);
    if (sideOn) {
        int sw = sideW; if (sw > W - x - S(200)) sw = W - x - S(200); if (W < S(620) && sw > W * 2 / 5) sw = W * 2 / 5; if (sw < S(120)) sw = S(120);
        box(x, y, sw, h, C_SIDE); zone(x, y, sw, h, Z_DEAD, 6); if (view == V_FILES) draw_files(x, y, sw, h); else draw_search(x, y, sw, h);
        x += sw; zone(x - S(3), y, S(6), h, Z_SPLIT, 0); if (hot.id == Z_SPLIT) box(x - S(2), y, S(3), h, C_FOCUS);
    }
    all = w = W - x; pvHidden = 0;
    if (pvOn) { pw = pvW ? pvW : w / 2; if (pw > w - S(240)) pw = w - S(240); if (pw < S(260)) pw = S(260); if (w < S(500)) pw = w; else w -= pw; }      /* in a small window the preview covers the text */
    if (panelOn) { ph = panelH; if (ph > h - S(120)) ph = h - S(120); if (ph < S(80)) ph = S(80); }
    if (D) {
        draw_tabs(x, y, w, S(35)); k = S(35);
        if (E && w >= S(420)) {
            int a = MulDiv(w, halfAt, 1000), lim = S(180); if (a < lim) a = lim; if (a > w - lim) a = w - lim; halfX = x; halfW = w;
            draw_half(dRight ? x : x + a, y + k, dRight ? a : w - a, h - ph - k, 1); draw_half(dRight ? x + a : x, y + k, dRight ? w - a : a, h - ph - k, 0);
            zone(x + a - S(3), y + k, S(6), h - ph - k, Z_HALF, 0); box(x + a - 1, y + k, 1, h - ph - k, RGB(68,68,68)); if (hot.id == Z_HALF) box(x + a - S(2), y + k, S(3), h - ph - k, C_FOCUS);
        } else { Doc *keep = E; E = 0; draw_half(x, y + k, w, h - ph - k, 0); E = keep; }      /* no room for two halves in a small window */
        if (findOn) draw_find(); if (sugOn) draw_suggest(); }
    else draw_welcome(x, y, w, h - ph);
    if (pvOn) { if (pw == all) nCars = 0; draw_preview(x + all - pw, y, pw, h - ph); if (pw < all) { zone(x + w - S(3), y, S(6), h - ph, Z_PVSPLIT, 0); if (hot.id == Z_PVSPLIT) box(x + w - S(2), y, S(3), h - ph, C_FOCUS); } }
    if (panelOn) draw_panel(x, y + h - ph, all, ph);
    if (sideOn) zone(x - S(3), y, S(6), h, Z_SPLIT, 0);
    if (rowMoving) { const WCHAR *n = leaf(treePath); int nw = width(F_UI, n, -1) + S(16); shadow(mouse.x + S(12), mouse.y + S(8), nw, S(22)); box(mouse.x + S(12), mouse.y + S(8), nw, S(22), C_PICK); text(F_UI, C_WHITE, mouse.x + S(20), mouse.y + S(8), nw, S(22), n, -1, 0); }
    if (quickOn) draw_quick();
    draw_tip(); GdiFlush(); stale = 0;
}
