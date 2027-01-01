/* The terminal: a real Windows console (ConPTY) running cmd.exe, and a small screen for what it prints. */

#define WM_OUT    (WM_APP + 5)
#define WM_ENDED  (WM_APP + 6)
#define OLD_LINES 2000
#define NOCOLOR   0xFF000000

typedef struct { WCHAR c; COLORREF f, b; } Cell;
typedef struct { Cell *c; int n; } Old;
typedef struct {
    int id, isRun, site, siteAt, sitePort, siteNew, cols, rows, cx, cy, wrap, bold, inverse, hide, view, top, bot; volatile LONG closing;
    void *pc; HANDLE in, out, proc; DWORD pid;
    Cell *g; COLORREF f, b; Old old[OLD_LINES]; int nOld, firstOld; LONG dropped;
    int state, arg[16], nArg, mark, nPend; BYTE pend[4];
    int kind, running, timed, marked, how, code, again, stopStep; DWORD since, took, shown, stopAt, endAt, brk; FILETIME born; WCHAR *cmd, *dir, *last;      /* how it ended: 0 well, 1 with an error, 2 stopped. last: the command that was typed */
    WCHAR title[80]; Pos sa, sp; int saveX, saveY;              /* selection: l counts from the oldest line ever printed */
} Term;
static Term *terms[8]; static int nTerms, termAt, termIds = 1;
static LONG (WINAPI *MakePc)(DWORD, HANDLE, HANDLE, DWORD, void **); static LONG (WINAPI *SizePc)(void *, DWORD); static void (WINAPI *ClosePc)(void *);
static const COLORREF pal[16] = { RGB(0,0,0), RGB(205,49,49), RGB(13,188,121), RGB(229,229,16), RGB(36,114,200), RGB(188,63,188), RGB(17,168,205), RGB(229,229,229),
    RGB(102,102,102), RGB(241,76,76), RGB(35,209,139), RGB(245,245,67), RGB(59,142,234), RGB(214,112,214), RGB(41,184,219), RGB(255,255,255) };

typedef struct { int id, n; char *b; } Chunk;
typedef struct { int id; HANDLE h; Term *t; } Wait;

static void term_typed(Term *t, const WCHAR *s, int n), term_seen(Term *t); static int is_wide(WCHAR c);
static Term *term_by(int id) { int i; for (i = 0; i < nTerms; i++) if (terms[i]->id == id) return terms[i]; return 0; }

static DWORD WINAPI term_read(void *arg)
{
    Wait w = *(Wait *)arg; char b[8192]; DWORD n; Chunk c; free(arg);
    while (ReadFile(w.h, b, sizeof b, &n, 0) && n) if (!w.t->closing) { c.id = w.id; c.n = n; c.b = b; SendMessageW(wnd, WM_OUT, 0, (LPARAM)&c); }
    CloseHandle(w.h); InterlockedIncrement(&w.t->closing); return 0;
}
static DWORD WINAPI term_wait(void *arg) { Wait w = *(Wait *)arg; free(arg); WaitForSingleObject(w.h, INFINITE); CloseHandle(w.h); Sleep(50); PostMessageW(wnd, WM_ENDED, w.id, 0); return 0; }

/* closing waits until the console has printed everything, so it never runs on the window's own thread */
static DWORD WINAPI term_close(void *arg)
{
    Term *t = arg; int i; ClosePc(t->pc); CloseHandle(t->in);
    for (i = 0; i < 100 && t->closing < 2; i++) Sleep(20);
    if (t->closing >= 2) { for (i = 0; i < OLD_LINES; i++) free(t->old[i].c); free(t->g); free(t->cmd); free(t->dir); free(t->last); free(t); }
    return 0;
}
static HANDLE end_term(int i)
{
    Term *t = terms[i]; DWORD id;
    InterlockedIncrement(&t->closing);
    for (nTerms--; i < nTerms; i++) terms[i] = terms[i + 1];
    if (termAt >= nTerms) termAt = nTerms ? nTerms - 1 : 0;
    return CreateThread(0, 65536, term_close, t, 0, &id);
}

static void blank(Term *t, int at, int n) { while (n-- > 0) { t->g[at].c = ' '; t->g[at].f = NOCOLOR; t->g[at++].b = t->b; } }

static int new_term(const WCHAR *cmd, const WCHAR *dir, const WCHAR *title, int isRun, int cols, int rows)
{
    HANDLE inR, inW, outR, outW, th; Term *t; struct { STARTUPINFOW s; void *attr; } si; PROCESS_INFORMATION pi; SIZE_T size = 0; WCHAR line[4096]; Wait *w; DWORD id;
    BOOL (WINAPI *InitList)(void *, DWORD, DWORD, SIZE_T *) = (void *)GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "InitializeProcThreadAttributeList");
    BOOL (WINAPI *Attr)(void *, DWORD, DWORD_PTR, void *, SIZE_T, void *, void *) = (void *)GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "UpdateProcThreadAttribute");
    if (!MakePc || !InitList || nTerms == 8) return 0;
    if (cols < 20) cols = 20; if (rows < 3) rows = 3;
    if (!CreatePipe(&inR, &inW, 0, 0)) return 0;
    if (!CreatePipe(&outR, &outW, 0, 0)) { CloseHandle(inR); CloseHandle(inW); return 0; }
    t = calloc(1, sizeof *t); t->cols = cols; t->rows = rows; t->bot = rows - 1; t->f = t->b = NOCOLOR; t->id = termIds++; t->isRun = isRun; lstrcpynW(t->title, title, 80);
    t->g = malloc(cols * rows * sizeof(Cell)); blank(t, 0, cols * rows); t->in = inW; t->out = outR;
    if (MakePc(cols | rows << 16, inR, outW, 0, &t->pc) < 0) { CloseHandle(inR); CloseHandle(outW); CloseHandle(inW); CloseHandle(outR); free(t->g); free(t); return 0; }
    CloseHandle(inR); CloseHandle(outW);
    memset(&si, 0, sizeof si); si.s.cb = sizeof si; si.s.dwFlags = STARTF_USESTDHANDLES;
    InitList(0, 1, 0, &size); si.attr = calloc(1, size); InitList(si.attr, 1, 0, &size); Attr(si.attr, 0, 0x20016, t->pc, sizeof(void *), 0, 0);
    lstrcpynW(line, cmd, 4096); SetConsoleCtrlHandler(0, 0);      /* Ctrl+C works in the terminal, also when the program that started Klyntiq had turned it off */
    w = malloc(sizeof *w); w->id = t->id; w->h = outR; w->t = t;
    terms[nTerms++] = t; termAt = nTerms - 1;
    if ((th = CreateThread(0, 65536, term_read, w, 0, &id))) CloseHandle(th);
    if (!CreateProcessW(0, line, 0, 0, 0, 0x80000 | CREATE_UNICODE_ENVIRONMENT, 0, dir && *dir ? dir : 0, &si.s, &pi)) { free(si.attr); end_term(termAt); return 0; }
    free(si.attr); CloseHandle(pi.hThread); t->pid = pi.dwProcessId;
    w = malloc(sizeof *w); w->id = t->id; w->h = pi.hProcess; w->t = 0;
    if ((th = CreateThread(0, 65536, term_wait, w, 0, &id))) CloseHandle(th);
    return t->id;
}

static void term_send(Term *t, const char *b, int n) { DWORD did; if (t) { if (n == 1 && *b == 3) t->brk = GetTickCount(); WriteFile(t->in, b, n, &did, 0); t->view = 0; t->sa = t->sp; } }
static void term_send_w(Term *t, const WCHAR *s, int n)
{
    char *b; int k; if (!t) return; term_typed(t, s, n); b = malloc(n * 3 + 1); k = WideCharToMultiByte(CP_UTF8, 0, s, n, b, n * 3, 0, 0); term_send(t, b, k); free(b);
}

static void keep_line(Term *t)                      /* the top line leaves the screen and joins the history */
{
    int n = t->cols; Old *o;
    while (n && t->g[n - 1].c == ' ' && t->g[n - 1].b == NOCOLOR) n--;
    if (t->nOld == OLD_LINES) { o = t->old + t->firstOld; free(o->c); t->firstOld = (t->firstOld + 1) % OLD_LINES; t->dropped++; }
    else o = t->old + t->nOld++;
    o->n = n; o->c = malloc(n * sizeof(Cell) + 1); memcpy(o->c, t->g, n * sizeof(Cell));
    if (t->view && t->view < t->nOld) t->view++;
}
static void term_scroll(Term *t, int n)             /* n > 0: up */
{
    int w = t->cols, h = t->bot - t->top + 1, i; Cell *g = t->g + t->top * w;
    if (n > h) n = h; if (n < -h) n = -h;
    if (n > 0) { if (!t->top) for (i = 0; i < n; i++) { keep_line(t); memmove(g, g + w, (h - 1) * w * sizeof(Cell)); blank(t, t->bot * w, w); }
        else { memmove(g, g + n * w, (h - n) * w * sizeof(Cell)); blank(t, (t->bot - n + 1) * w, n * w); } }
    else if (n) { n = -n; memmove(g + n * w, g, (h - n) * w * sizeof(Cell)); blank(t, t->top * w, n * w); }
}
static void term_down(Term *t) { if (t->cy == t->bot) term_scroll(t, 1); else if (t->cy < t->rows - 1) t->cy++; }
static int is_wide(WCHAR c) { return (c >= 0x1100 && c < 0x1160) || (c >= 0x2E80 && c < 0xA4D0) || (c >= 0xAC00 && c < 0xD7A4) || (c >= 0xF900 && c < 0xFB00) || (c >= 0xFF00 && c < 0xFF61); }

static void put_char(Term *t, WCHAR c)
{
    Cell *p; int wide = is_wide(c);
    if (t->wrap || (wide && t->cx == t->cols - 1)) { t->cx = 0; term_down(t); t->wrap = 0; }
    p = t->g + t->cy * t->cols + t->cx; p->c = c; p->f = t->inverse ? (t->b == NOCOLOR ? RGB(30,30,30) : t->b) : t->f; p->b = t->inverse ? (t->f == NOCOLOR ? RGB(204,204,204) : t->f) : t->b;
    if (wide) { p[1] = p[0]; p[1].c = ' '; t->cx++; }
    if (t->cx >= t->cols - 1) { t->cx = t->cols - 1; t->wrap = 1; } else t->cx++;
}

static COLORREF color256(int n) { int v[6] = { 0, 95, 135, 175, 215, 255 }; if (n < 16) return pal[n & 15]; if (n > 231) { n = 8 + (n - 232) * 10; return RGB(n, n, n); } n -= 16; return RGB(v[n / 36 % 6], v[n / 6 % 6], v[n % 6]); }
static void paint_code(Term *t)
{
    int i, a;
    for (i = 0; i < t->nArg; i++) {
        a = t->arg[i];
        if (!a) { t->f = t->b = NOCOLOR; t->bold = t->inverse = 0; }
        else if (a == 1) t->bold = 1; else if (a == 22) t->bold = 0; else if (a == 7) t->inverse = 1; else if (a == 27) t->inverse = 0;
        else if (a >= 30 && a < 38) t->f = pal[a - 30 + (t->bold ? 8 : 0)]; else if (a >= 90 && a < 98) t->f = pal[a - 82];
        else if (a >= 40 && a < 48) t->b = pal[a - 40]; else if (a >= 100 && a < 108) t->b = pal[a - 92];
        else if (a == 39) t->f = NOCOLOR; else if (a == 49) t->b = NOCOLOR;
        else if ((a == 38 || a == 48) && i + 1 < t->nArg) {
            COLORREF c = NOCOLOR;
            if (t->arg[i + 1] == 5 && i + 2 < t->nArg) { c = color256(t->arg[i + 2] & 255); i += 2; }
            else if (t->arg[i + 1] == 2 && i + 4 < t->nArg) { c = RGB(t->arg[i + 2], t->arg[i + 3], t->arg[i + 4]); i += 4; }
            if (a == 38) t->f = c; else t->b = c;
        }
    }
}

static int within(int v, int a, int b) { return v < a ? a : v > b ? b : v; }
static void do_code(Term *t, WCHAR c)
{
    int a = t->arg[0], n = a ? a : 1, w = t->cols, at = t->cy * w + t->cx, i;
    if (c == 'm') { paint_code(t); return; }
    if (c == 'h' || c == 'l') {
        if (t->mark == '?' && a == 25) t->hide = c == 'l';
        if (t->mark == '?' && a == 1049) { blank(t, 0, w * t->rows); t->cx = t->cy = 0; }
        return;
    }
    if (c == 'n') { char b[32]; if (a == 6) { int k = sprintf(b, "\x1b[%d;%dR", t->cy + 1, t->cx + 1); DWORD did; WriteFile(t->in, b, k, &did, 0); } return; }
    t->wrap = 0;
    switch (c) {
    case 'A': t->cy = within(t->cy - n, 0, t->rows - 1); break;
    case 'B': t->cy = within(t->cy + n, 0, t->rows - 1); break;
    case 'C': t->cx = within(t->cx + n, 0, w - 1); break;
    case 'D': t->cx = within(t->cx - n, 0, w - 1); break;
    case 'E': t->cx = 0; t->cy = within(t->cy + n, 0, t->rows - 1); break;
    case 'F': t->cx = 0; t->cy = within(t->cy - n, 0, t->rows - 1); break;
    case 'G': t->cx = within(n - 1, 0, w - 1); break;
    case 'd': t->cy = within(n - 1, 0, t->rows - 1); break;
    case 'H': case 'f': t->cy = within(n - 1, 0, t->rows - 1); t->cx = within((t->nArg > 1 && t->arg[1] ? t->arg[1] : 1) - 1, 0, w - 1); break;
    case 'J': if (a == 0) blank(t, at, w * t->rows - at); else if (a == 1) blank(t, 0, at + 1); else if (a == 2) blank(t, 0, w * t->rows);
        else if (a == 3) { for (i = 0; i < OLD_LINES; i++) { free(t->old[i].c); t->old[i].c = 0; } t->dropped += t->nOld; t->nOld = t->firstOld = t->view = 0; } break;
    case 'K': if (a == 0) blank(t, at, w - t->cx); else if (a == 1) blank(t, t->cy * w, t->cx + 1); else blank(t, t->cy * w, w); break;
    case 'X': blank(t, at, n < w - t->cx ? n : w - t->cx); break;
    case 'P': n = within(n, 0, w - t->cx); memmove(t->g + at, t->g + at + n, (w - t->cx - n) * sizeof(Cell)); blank(t, (t->cy + 1) * w - n, n); break;
    case '@': n = within(n, 0, w - t->cx); memmove(t->g + at + n, t->g + at, (w - t->cx - n) * sizeof(Cell)); blank(t, at, n); break;
    case 'L': case 'M': i = t->top; t->top = t->cy; if (c == 'L') term_scroll(t, -n); else if (t->cy) term_scroll(t, n); else { memmove(t->g, t->g + within(n, 0, t->rows) * w, (t->rows - within(n, 0, t->rows)) * w * sizeof(Cell)); blank(t, (t->rows - within(n, 0, t->rows)) * w, within(n, 0, t->rows) * w); } t->top = i; break;
    case 'S': term_scroll(t, n); break;
    case 'T': term_scroll(t, -n); break;
    case 'r': t->top = within(n - 1, 0, t->rows - 2); t->bot = within((t->nArg > 1 && t->arg[1] ? t->arg[1] : t->rows) - 1, t->top + 1, t->rows - 1); t->cx = t->cy = 0; break;
    case 's': t->saveX = t->cx; t->saveY = t->cy; break;
    case 'u': t->cx = within(t->saveX, 0, w - 1); t->cy = within(t->saveY, 0, t->rows - 1); break;
    }
}

/* a website started with F5 (Asaan) says "ready: http://localhost:8080". It is read as it is printed, so a small or hidden terminal does not matter.
   Windows prints the whole screen again when the size changes, so the same address again is not a new website. */
static void site_char(Term *t, WCHAR c)
{
    static const WCHAR key[] = L"ready: http://localhost:"; int n = lstrlenW(key);
    if (t->siteAt < n) { if (c < ' ') return; t->siteAt = c == key[t->siteAt] ? t->siteAt + 1 : c == 'r'; t->sitePort = 0; return; }
    if (digit(c) && t->sitePort < 65536) { t->sitePort = t->sitePort * 10 + c - '0'; return; }
    if (t->sitePort > 0 && t->sitePort < 65536) { t->siteNew |= t->site != t->sitePort; t->site = t->sitePort; } t->siteAt = 0;
}
static int site_port(void) { int i; for (i = nTerms - 1; i >= 0; i--) if (terms[i]->isRun && terms[i]->site) return terms[i]->site; return 0; }
static int prompt_row(Term *t)                 /* the row where the prompt C:\...> of the shell starts, when the cursor is behind it. -1: it is not there */
{
    int w = t->cols, l = t->cy, i; Cell *r; while (l && t->g[l * w - 1].c != ' ') l--; r = t->g + l * w; if (!letter(r[0].c) || r[1].c != ':' || r[2].c != '\\') return -1;
    for (i = l * w; i < t->cy * w + t->cx + (t->wrap != 0); i++) if (t->g[i].c == '>') return l; return -1;
}
static int prompt_back(Term *t) { return t->cx && t->g[t->cy * t->cols + t->cx - (t->wrap ? 0 : 1)].c == '>' && prompt_row(t) >= 0; }
static int site_ready(Term *t)                  /* 1 once, when the address was printed. When the prompt is back, the website has ended */
{
    if (t->siteNew) { t->siteNew = 0; return 1; } if (t->site && prompt_back(t)) { t->site = t->siteAt = 0; t->isRun = 1; } return 0;
}

static void term_char(Term *t, WCHAR c)             /* state: 0 text, 1 after ESC, 2 in ESC [, 3 in ESC ], 4 ESC inside that, 5 one more char */
{
    switch (t->state) {
    case 0:
        if (t->isRun == 2 && c != 27) site_char(t, c);
        if (c == 27) t->state = 1; else if (c == '\r') { t->cx = 0; t->wrap = 0; } else if (c == '\n') { term_down(t); t->wrap = 0; }
        else if (c == 8) { if (t->cx) t->cx--; t->wrap = 0; } else if (c == 9) { t->cx = within((t->cx / 8 + 1) * 8, 0, t->cols - 1); } else if (c >= ' ' && c != 127) put_char(t, c);
        return;
    case 1:
        t->state = 0;
        if (c == '[') { t->state = 2; t->nArg = 1; memset(t->arg, 0, sizeof t->arg); t->mark = 0; }
        else if (c == ']' || c == 'P') t->state = 3; else if (c == '(' || c == ')' || c == '#') t->state = 5;
        else if (c == 'M') { if (t->cy == t->top) term_scroll(t, -1); else if (t->cy) t->cy--; }
        else if (c == '7') { t->saveX = t->cx; t->saveY = t->cy; } else if (c == '8') { t->cx = within(t->saveX, 0, t->cols - 1); t->cy = within(t->saveY, 0, t->rows - 1); }
        return;
    case 2:
        if (c >= '0' && c <= '9') { if (t->arg[t->nArg - 1] < 100000) t->arg[t->nArg - 1] = t->arg[t->nArg - 1] * 10 + c - '0'; }
        else if (c == ';' || c == ':') { if (t->nArg < 16) t->nArg++; } else if (c >= '<' && c <= '?') t->mark = c;
        else if (c >= '@') { t->state = 0; if (c <= '~') do_code(t, c); }
        return;
    case 3: if (c == 7) t->state = 0; else if (c == 27) t->state = 4; return;
    default: t->state = 0;
    }
}

static void term_out(Term *t, const char *b, int n)
{
    int i;
    for (i = 0; i < n; i++) {                       /* UTF-8, which may be cut anywhere */
        BYTE c = b[i];
        if (t->nPend) {
            int need = t->pend[0] >= 0xF0 ? 4 : t->pend[0] >= 0xE0 ? 3 : 2;
            if ((c & 0xC0) != 0x80) { t->nPend = 0; term_char(t, 0xFFFD); }
            else {
                t->pend[t->nPend++] = c;
                if (t->nPend == need) { WCHAR w[3]; int k = MultiByteToWideChar(CP_UTF8, 0, (char *)t->pend, need, w, 3), j; for (j = 0; j < k; j++) term_char(t, w[j]); t->nPend = 0; }
                continue;
            }
        }
        if (c < 0x80) term_char(t, c); else if (c >= 0xC2 && c < 0xF5) { t->pend[0] = c; t->nPend = 1; }
    }
}

static void term_size(Term *t, int cols, int rows)
{
    Cell *g; int r, k, cut;
    if (cols < 20) cols = 20; if (rows < 3) rows = 3;
    if (cols == t->cols && rows == t->rows) return;
    cut = t->cy - rows + 1;                          /* lines above the new screen move into the history */
    if (cut > 0) { t->top = 0; t->bot = t->rows - 1; for (r = 0; r < cut; r++) { keep_line(t); memmove(t->g, t->g + t->cols, (t->rows - 1) * t->cols * sizeof(Cell)); blank(t, (t->rows - 1) * t->cols, t->cols); } t->cy -= cut; }
    g = malloc(cols * rows * sizeof(Cell));
    for (r = 0; r < rows; r++) for (k = 0; k < cols; k++) { Cell *c = g + r * cols + k; if (r < t->rows && k < t->cols) *c = t->g[r * t->cols + k]; else { c->c = ' '; c->f = c->b = NOCOLOR; } }
    free(t->g); t->g = g; t->cols = cols; t->rows = rows; t->top = 0; t->bot = rows - 1; t->cx = within(t->cx, 0, cols - 1); t->cy = within(t->cy, 0, rows - 1); t->wrap = 0;
    SizePc(t->pc, cols | rows << 16);
}

/* line l of everything, history first */
static Cell *term_line(Term *t, int l, int *n)
{
    if (l < 0 || l >= t->nOld + t->rows) { *n = 0; return 0; }
    if (l < t->nOld) { Old *o = t->old + (t->firstOld + l) % OLD_LINES; *n = o->n; return o->c; }
    *n = t->cols; return t->g + (l - t->nOld) * t->cols;
}
static WCHAR *term_selected(Term *t, int *len)
{
    Pos a = cmp(t->sa, t->sp) < 0 ? t->sa : t->sp, b = cmp(t->sa, t->sp) < 0 ? t->sp : t->sa; WCHAR *s = 0; int cap = 0, n = 0, l, i, k;
    for (l = a.l; l <= b.l; l++) {
        Cell *c = term_line(t, l - t->dropped, &k); int from = l == a.l ? a.c : 0, to = l == b.l ? b.c : k, end;
        if (to > k) to = k; end = to; while (end > from && c[end - 1].c == ' ') end--;
        if (l < b.l || to == k) to = end;
        s = grow(s, n + k + 4, &cap, 2);
        for (i = from; i < to; i++) { s[n++] = c[i].c; if (is_wide(c[i].c)) i++; }
        if (l < b.l) s[n++] = '\n';
    }
    if (s) s[n] = 0; *len = n; return s;
}
