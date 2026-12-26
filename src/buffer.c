/* The text engine: lines, cursors, undo, loading and saving. Knows nothing about the screen. */

typedef struct { int l, c; } Pos;                       /* line, character */
typedef struct { Pos a, p; int want; } Cur;             /* anchor, caret, wanted x when moving up and down (-1 = none) */
typedef struct { WCHAR *t; int n, cap; WORD st; BYTE eol, mark; int rows; } Line;   /* cap 0 = text still lives in the loaded file block */
typedef struct { int l, c, e; WCHAR s[250]; } Prob;     /* a mistake: line, first and last character (-1: not known), what is wrong */
typedef struct { int k; Pos a, b; } Stop;               /* a place in a snippet that Tab goes to */
typedef struct { Pos a; WCHAR *del, *ins; int nd, ni, group; Cur *before, *after; int nb, na; } Op;
static int newTab = 4;                                  /* indentation of new files */
enum { UTF8, UTF8BOM, UTF16LE, UTF16BE, ANSI };
enum { LF = 1, CRLF = 2 };
enum { LN_FOLD = 16, LN_HIDE = 32, LN_DIFF = 64 };      /* Line.mark: closed block, hidden, different (fold.c, diff.c). The lower bits are for git.c */
enum { G_OTHER, G_TYPE, G_ERASE };

typedef struct {
    WCHAR *path; int untitled, lang, enc, eol, tab, spaces;
    Line *L; int nL, capL, stOk; WCHAR *base;
    Cur *cur; int nCur, capCur;
    Op *ops; int nOps, at, capOps, savedAt, group, groupKind; DWORD groupTime; Cur *stash; int nStash;
    unsigned ver, backedUp, goneVer, shown; int backupId, gone, view;             /* gone: its file was deleted or moved by another program */
    double sx, sy, tx, ty;                              /* scroll position and where it is gliding to */
    int nFold, *pad, padN, padTop; Prob *prob; int nProb; unsigned chkVer; WCHAR *title;      /* closed blocks (fold.c), empty rows (diff.c), mistakes (check.c), a name for text without a file */
    unsigned *gitH, gitVer, gitAsked; int gitN;                 /* the committed lines, see git.c */
    int wide, ww, wkey, topN, *top, capTop; unsigned wver;      /* widest line seen; word wrap, see wrap.c */
    FILETIME stamp;
} Doc;

static Doc **docs; static int nDocs, capDocs; static Doc *D, *E, *brkD;                        /* E: the file in the other half of a split view */
static Doc *dfOld, *dfNew;                              /* the two halves of a comparison, see diff.c */
static Stop stops[40]; static int nStops, stopAt; static Doc *stopDoc;
static int nextBackup = 1;

static void *grow(void *p, int need, int *cap, int size)
{
    int c = *cap ? *cap : 16;
    if (need <= *cap) return p;
    while (c < need) c += c / 2 + 8;
    p = realloc(p, (size_t)c * size);
    if (!p) { MessageBoxW(0, L"Klyntiq ran out of memory. Unsaved text was backed up a moment ago and comes back at the next start.", L"Klyntiq", MB_ICONERROR); ExitProcess(3); }
    *cap = c; return p;
}

static WCHAR *dup_n(const WCHAR *s, int n) { int cap = 0; WCHAR *r = grow(0, n + 1, &cap, 2); memcpy(r, s, n * 2); r[n] = 0; return r; }
static WCHAR *dup(const WCHAR *s) { return dup_n(s, lstrlenW(s)); }
static Pos pos(int l, int c) { Pos p; p.l = l; p.c = c; return p; }
static int cmp(Pos a, Pos b) { return a.l != b.l ? a.l - b.l : a.c - b.c; }
static Pos lo(Cur *c) { return cmp(c->a, c->p) < 0 ? c->a : c->p; }
static Pos hi(Cur *c) { return cmp(c->a, c->p) < 0 ? c->p : c->a; }
static int has_sel(Cur *c) { return cmp(c->a, c->p) != 0; }
static int dirty(Doc *d) { return !d->view && d->at != d->savedAt; }
static int is_word(WCHAR c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' || c == '$' || c >= 0x80; }
static int is_low(WCHAR c) { return c >= 0xDC00 && c < 0xE000; }       /* second half of an emoji and the like */

static Pos fix(Doc *d, Pos p)
{
    if (p.l < 0) return pos(0, 0);
    if (p.l >= d->nL) return pos(d->nL - 1, d->L[d->nL - 1].n);
    if (p.c < 0) p.c = 0;
    if (p.c > d->L[p.l].n) p.c = d->L[p.l].n;
    if (p.c > 0 && p.c < d->L[p.l].n && is_low(d->L[p.l].t[p.c])) p.c--;
    return p;
}

/* ---------- raw changes ---------- */
static void room(Line *l, int need)
{
    if (l->cap >= need && l->cap) return;
    if (!l->cap) { WCHAR *old = l->t; int cap = 0; l->t = grow(0, need + 8, &cap, 2); l->cap = cap; memcpy(l->t, old, l->n * 2); }
    else l->t = grow(l->t, need, &l->cap, 2);
}

static Pos raw_insert(Doc *d, Pos a, const WCHAR *s, int n)
{
    int i, k = 0, start = 0; Line *l = d->L + a.l; l->rows = 0;
    for (i = 0; i < n; i++) k += s[i] == '\n';
    if (!k) {
        room(l, l->n + n);
        memmove(l->t + a.c + n, l->t + a.c, (l->n - a.c) * 2); memcpy(l->t + a.c, s, n * 2);
        l->n += n; return pos(a.l, a.c + n);
    }
    {
        int tail = l->n - a.c, eol = l->eol; WCHAR *rest = dup_n(l->t + a.c, tail);
        d->L = grow(d->L, d->nL + k, &d->capL, sizeof *d->L);
        memmove(d->L + a.l + 1 + k, d->L + a.l + 1, (d->nL - a.l - 1) * sizeof *d->L);
        memset(d->L + a.l + 1, 0, k * sizeof *d->L); d->nL += k;
        l = d->L + a.l; l->n = a.c;
        for (i = 0; i <= n; i++) if (i == n || s[i] == '\n') {
            room(l, l->n + i - start + (i == n ? tail : 0));
            memcpy(l->t + l->n, s + start, (i - start) * 2); l->n += i - start;
            if (i == n) { a = pos((int)(l - d->L), l->n); memcpy(l->t + l->n, rest, tail * 2); l->n += tail; l->eol = eol; if (tail && d->L[a.l - k].mark & LN_FOLD) { d->L[a.l - k].mark &= ~LN_FOLD; l->mark |= LN_FOLD; } }
            else l->eol = d->eol;
            start = i + 1; l++;
        }
        free(rest); return a;
    }
}

static void raw_delete(Doc *d, Pos a, Pos b)
{
    Line *x = d->L + a.l, *y = d->L + b.l; int i; x->rows = 0;
    if (a.l == b.l) { if (a.c == b.c) return; room(x, x->n); memmove(x->t + a.c, x->t + b.c, (x->n - b.c) * 2); x->n -= b.c - a.c; return; }
    x->n = a.c; room(x, a.c + y->n - b.c);
    memcpy(x->t + a.c, y->t + b.c, (y->n - b.c) * 2); x->n += y->n - b.c; x->eol = y->eol; x->mark |= y->mark & LN_FOLD;
    for (i = a.l + 1; i <= b.l; i++) if (d->L[i].cap) free(d->L[i].t);
    memmove(d->L + a.l + 1, d->L + b.l + 1, (d->nL - b.l - 1) * sizeof *d->L); d->nL -= b.l - a.l;
}

static WCHAR *get_text(Doc *d, Pos a, Pos b, int *len)     /* lines joined with \n */
{
    int i, n = 0, cap = 0; WCHAR *s;
    if (a.l == b.l) n = b.c - a.c;
    else { n = d->L[a.l].n - a.c + 1 + b.c; for (i = a.l + 1; i < b.l; i++) n += d->L[i].n + 1; }
    s = grow(0, n + 1, &cap, 2); n = 0;
    for (i = a.l; i <= b.l; i++) {
        int from = i == a.l ? a.c : 0, to = i == b.l ? b.c : d->L[i].n;
        memcpy(s + n, d->L[i].t + from, (to - from) * 2); n += to - from;
        if (i < b.l) s[n++] = '\n';
    }
    s[n] = 0; if (len) *len = n; return s;
}

static Pos after(Pos a, const WCHAR *s, int n) { int i; for (i = 0; i < n; i++) if (s[i] == '\n') { a.l++; a.c = 0; } else a.c++; return a; }

/* where a position ends up when the text a..b became something that ends at e */
static Pos moved(Pos p, Pos a, Pos b, Pos e)
{
    if (cmp(p, a) <= 0) return p;
    if (cmp(p, b) <= 0) return e;
    if (p.l == b.l) return pos(e.l, e.c + p.c - b.c);
    return pos(p.l + e.l - b.l, p.c);
}

/* ---------- undo ---------- */
static Cur *copy_cur(Doc *d, int *n) { int cap = 0; Cur *c = grow(0, d->nCur, &cap, sizeof *c); memcpy(c, d->cur, d->nCur * sizeof *c); *n = d->nCur; return c; }
static void free_op(Op *o) { free(o->del); free(o->ins); free(o->before); free(o->after); }
static void touched(Doc *d, int line) { d->ver++; if (d->stOk > line + 1) d->stOk = line + 1; }

static void begin(Doc *d, int kind)
{
    DWORD now = GetTickCount();
    if (kind != G_OTHER && kind == d->groupKind && now - d->groupTime < 1200 && d->at == d->nOps && d->nOps && d->at != d->savedAt) { d->groupTime = now; return; }
    d->group++; d->groupKind = kind; d->groupTime = now;
    free(d->stash); d->stash = copy_cur(d, &d->nStash);
}

static void edit(Doc *d, Pos a, Pos b, const WCHAR *s, int n)
{
    Op *o; int nd;
    if (d->view || (!n && !cmp(a, b))) return;
    while (d->nOps > d->at) free_op(&d->ops[--d->nOps]);
    if (d->savedAt > d->at) d->savedAt = -1;
    d->ops = grow(d->ops, d->nOps + 1, &d->capOps, sizeof *d->ops);
    o = d->ops + d->nOps++; memset(o, 0, sizeof *o); d->at = d->nOps;
    o->a = a; o->del = get_text(d, a, b, &nd); o->nd = nd; o->ins = dup_n(s, n); o->ni = n; o->group = d->group;
    o->before = d->stash; o->nb = d->nStash; d->stash = 0;
    raw_delete(d, a, b); raw_insert(d, a, s, n); touched(d, a.l);
}

static void finish(Doc *d) { if (d->nOps && d->at == d->nOps) { Op *o = d->ops + d->nOps - 1; free(o->after); o->after = copy_cur(d, &o->na); } }
static void set_cur(Doc *d, Cur *c, int n) { int i; if (!c) return; d->cur = grow(d->cur, n, &d->capCur, sizeof *c); memcpy(d->cur, c, n * sizeof *c); d->nCur = n; for (i = 0; i < n; i++) { d->cur[i].a = fix(d, d->cur[i].a); d->cur[i].p = fix(d, d->cur[i].p); } }

static int undo(Doc *d)
{
    int g; if (!d->at) return 0; nStops = 0;
    g = d->ops[d->at - 1].group; d->groupKind = G_OTHER;
    while (d->at && d->ops[d->at - 1].group == g) {
        Op *o = d->ops + --d->at;
        raw_delete(d, o->a, after(o->a, o->ins, o->ni)); raw_insert(d, o->a, o->del, o->nd); touched(d, o->a.l);
        if (o->before) set_cur(d, o->before, o->nb);
    }
    return 1;
}

static int redo(Doc *d)
{
    int g; if (d->at == d->nOps) return 0; nStops = 0;
    g = d->ops[d->at].group; d->groupKind = G_OTHER;
    while (d->at < d->nOps && d->ops[d->at].group == g) {
        Op *o = d->ops + d->at++;
        raw_delete(d, o->a, after(o->a, o->del, o->nd)); raw_insert(d, o->a, o->ins, o->ni); touched(d, o->a.l);
        if (o->after) set_cur(d, o->after, o->na);
    }
    return 1;
}

/* ---------- cursors ---------- */
static int by_place(const void *x, const void *y) { return cmp(lo((Cur *)x), lo((Cur *)y)); }
static void tidy(Doc *d)            /* sort, and join cursors that touch */
{
    int i, k = 0;
    if (d->nCur < 2) return;
    qsort(d->cur, d->nCur, sizeof *d->cur, by_place);
    for (i = 1; i < d->nCur; i++) {
        Cur *x = d->cur + k, *y = d->cur + i; int over = cmp(lo(y), hi(x));
        if (over < 0 || (over == 0 && (!has_sel(x) || !has_sel(y)))) {
            Pos a = lo(x), b = cmp(hi(y), hi(x)) > 0 ? hi(y) : hi(x); int back = has_sel(y) ? cmp(y->p, y->a) < 0 : cmp(x->p, x->a) < 0;
            x->a = back ? b : a; x->p = back ? a : b;
        } else d->cur[++k] = *y;
    }
    d->nCur = k + 1;
}

static void one_cur(Doc *d, Pos a, Pos p) { d->cur = grow(d->cur, 1, &d->capCur, sizeof *d->cur); d->nCur = 1; d->cur[0].a = fix(d, a); d->cur[0].p = fix(d, p); d->cur[0].want = -1; }
static void add_cur(Doc *d, Pos a, Pos p) { d->cur = grow(d->cur, d->nCur + 1, &d->capCur, sizeof *d->cur); d->cur[d->nCur].a = fix(d, a); d->cur[d->nCur].p = fix(d, p); d->cur[d->nCur++].want = -1; }

/* replaces a..b and keeps every cursor in place; cursor i (if any) goes to the end of the new text */
static void say(const WCHAR *f, ...);
static void move_stops(Pos a, Pos b, Pos e)             /* the place you type in grows, the others move along */
{
    int i, at = -1; for (i = 0; i < nStops && at < 0; i++) if (stops[i].k == stopAt && cmp(stops[i].a, a) <= 0 && cmp(stops[i].b, b) >= 0) at = i;
    for (i = 0; i < nStops; i++) { Stop *s = stops + i; if (i == at) s->b = cmp(s->b, b) ? moved(s->b, a, b, e) : e; else if (i > at && at >= 0 && !cmp(s->a, b)) { s->b = cmp(s->b, b) ? moved(s->b, a, b, e) : e; s->a = e; } else { s->a = moved(s->a, a, b, e); s->b = moved(s->b, a, b, e); } }
}
static Pos change(Doc *d, int i, Pos a, Pos b, const WCHAR *s, int n)
{
    int j; Pos e = after(a, s, n); if (d->view) { say(d->title ? L"This is the text of the last commit. It can only be read here." : L"This shows what is in the database. It can only be read here."); return a; }
    edit(d, a, b, s, n); if (nStops && d == stopDoc) move_stops(a, b, e);
    for (j = 0; j < d->nCur; j++) if (j != i) { d->cur[j].a = moved(d->cur[j].a, a, b, e); d->cur[j].p = moved(d->cur[j].p, a, b, e); }
    if (i >= 0) { d->cur[i].a = d->cur[i].p = e; d->cur[i].want = -1; }
    return e;
}

static void insert_all(Doc *d, const WCHAR *s, int n)
{
    int i; for (i = d->nCur - 1; i >= 0; i--) change(d, i, lo(d->cur + i), hi(d->cur + i), s, n);
}

static Pos step_left(Doc *d, Pos p) { if (p.c > 0) return fix(d, pos(p.l, p.c - 1)); return p.l ? pos(p.l - 1, d->L[p.l - 1].n) : p; }
static Pos step_right(Doc *d, Pos p)
{
    Line *l = d->L + p.l;
    if (p.c < l->n) { p.c++; if (p.c < l->n && is_low(l->t[p.c])) p.c++; return p; }
    return p.l + 1 < d->nL ? pos(p.l + 1, 0) : p;
}
static int kind_of(WCHAR c) { return c == ' ' || c == '\t' ? 0 : is_word(c) ? 1 : 2; }
static Pos word_left(Doc *d, Pos p)
{
    WCHAR *t = d->L[p.l].t; int k;
    if (!p.c) return step_left(d, p);
    while (p.c && !kind_of(t[p.c - 1])) p.c--;
    if (p.c) { k = kind_of(t[p.c - 1]); while (p.c && kind_of(t[p.c - 1]) == k) p.c--; }
    return p;
}
static Pos word_right(Doc *d, Pos p)
{
    Line *l = d->L + p.l; int k;
    if (p.c == l->n) return step_right(d, p);
    while (p.c < l->n && !kind_of(l->t[p.c])) p.c++;
    if (p.c < l->n) { k = kind_of(l->t[p.c]); while (p.c < l->n && kind_of(l->t[p.c]) == k) p.c++; }
    return p;
}
static void word_at(Doc *d, Pos p, Pos *a, Pos *b)
{
    Line *l = d->L + p.l; int k, x = p.c;
    *a = *b = p; if (!l->n) return;
    if (x == l->n || (x && !is_word(l->t[x]) && is_word(l->t[x - 1]))) x--;
    k = kind_of(l->t[x]); a->c = x; b->c = x + 1;
    while (a->c && kind_of(l->t[a->c - 1]) == k) a->c--;
    while (b->c < l->n && kind_of(l->t[b->c]) == k) b->c++;
}

/* ---------- finding ---------- */
static WCHAR low(WCHAR c) { return c < 0x80 ? (c >= 'A' && c <= 'Z' ? c + 32 : c) : (WCHAR)(ULONG_PTR)CharLowerW((WCHAR *)(ULONG_PTR)c); }
static int match_at(Line *l, int at, const WCHAR *s, int n, int exact, int whole)
{
    int i;
    if (at + n > l->n) return 0;
    for (i = 0; i < n; i++) if (exact ? l->t[at + i] != s[i] : low(l->t[at + i]) != low(s[i])) return 0;
    if (whole && ((at && is_word(l->t[at - 1]) && is_word(s[0])) || (at + n < l->n && is_word(l->t[at + n]) && is_word(s[n - 1])))) return 0;
    return 1;
}
static int find_in(Line *l, int from, const WCHAR *s, int n, int exact, int whole)
{
    WCHAR a, b;
    if (!n) return -1;
    a = s[0]; b = low(a);
    for (; from + n <= l->n; from++) if ((l->t[from] == a || (!exact && low(l->t[from]) == b)) && match_at(l, from, s, n, exact, whole)) return from;
    return -1;
}

/* ---------- loading and saving ---------- */
static void free_doc(Doc *d)
{
    int i;
    for (i = 0; i < d->nL; i++) if (d->L[i].cap) free(d->L[i].t);
    for (i = 0; i < d->nOps; i++) free_op(d->ops + i);
    if (brkD == d) brkD = 0;
    free(d->gitH); free(d->pad); free(d->prob); free(d->title); if (stopDoc == d) { nStops = 0; stopDoc = 0; } free(d->top); free(d->ops); free(d->stash); free(d->cur); free(d->L); free(d->base); free(d->path); free(d);
}

static void guess_indent(Doc *d)
{
    int i, tabs = 0, two = 0, four = 0;
    for (i = 0; i < d->nL && i < 3000; i++) {
        Line *l = d->L + i; int n = 0;
        if (l->n && l->t[0] == '\t') tabs++;
        while (n < l->n && l->t[n] == ' ') n++;
        if (n == 2 || n == 6) two++; else if (n == 4) four++;
    }
    d->spaces = tabs <= two + four; d->tab = two * 2 > four && two ? 2 : 4;
    if (!tabs && !two && !four) d->tab = newTab;
    if (!d->spaces) d->tab = 4;
}

static Doc *doc_from(WCHAR *text, int n)        /* takes ownership of text */
{
    Doc *d = calloc(1, sizeof *d); int i, start = 0, crlf = 0, lf = 0;
    if (!d) { free(text); return 0; }
    d->base = text;
    for (i = 0; i <= n; i++) if (i == n || text[i] == '\n') {
        Line *l; int end = i, cr = i < n && i > start && text[i - 1] == '\r';
        d->L = grow(d->L, d->nL + 1, &d->capL, sizeof *d->L); l = d->L + d->nL++;
        l->t = text + start; l->n = end - start - cr; l->cap = 0; l->st = 0; l->rows = 0; l->mark = 0; l->eol = i == n ? 0 : cr ? CRLF : LF;
        if (cr) crlf++; else if (i < n) lf++;
        start = i + 1;
    }
    d->eol = lf > crlf ? LF : CRLF; d->stOk = 1; d->ver = 1; d->backedUp = 1;
    one_cur(d, pos(0, 0), pos(0, 0)); guess_indent(d); return d;
}

static WCHAR *decode(const BYTE *b, int n, int *enc, int *len)
{
    WCHAR *t; int cap = 0, i;
    if (n >= 2 && ((b[0] == 0xFF && b[1] == 0xFE) || (b[0] == 0xFE && b[1] == 0xFF))) {
        *enc = b[0] == 0xFF ? UTF16LE : UTF16BE; *len = (n - 2) / 2; t = grow(0, *len + 1, &cap, 2); memcpy(t, b + 2, *len * 2);
        if (*enc == UTF16BE) for (i = 0; i < *len; i++) t[i] = t[i] << 8 | t[i] >> 8;
        return t;
    }
    *enc = UTF8; if (n >= 3 && b[0] == 0xEF && b[1] == 0xBB && b[2] == 0xBF) { *enc = UTF8BOM; b += 3; n -= 3; }
    t = grow(0, n + 1, &cap, 2); *len = 0; if (!n) return t;
    *len = MultiByteToWideChar(CP_UTF8, 8, (char *)b, n, t, n);
    if (!*len) { if (*enc == UTF8BOM) { b -= 3; n += 3; t = grow(t, n + 1, &cap, 2); } *enc = ANSI; *len = MultiByteToWideChar(CP_ACP, 0, (char *)b, n, t, n); }
    return t;
}

static BYTE *read_file(const WCHAR *path, int *n, FILETIME *stamp)
{
    HANDLE h = CreateFileW(path, GENERIC_READ, 7, 0, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, 0); DWORD hiw = 0, size, got; BYTE *b;
    if (h == INVALID_HANDLE_VALUE) return 0;
    size = GetFileSize(h, &hiw);
    if (hiw || size > 200u << 20) { CloseHandle(h); SetLastError(ERROR_FILE_TOO_LARGE); return 0; }
    b = malloc(size + 2);
    if (!b || !ReadFile(h, b, size, &got, 0)) { DWORD e = GetLastError(); free(b); CloseHandle(h); SetLastError(e); return 0; }
    if (stamp) GetFileTime(h, 0, 0, stamp);
    CloseHandle(h); *n = (int)got; return b;
}

static int looks_binary(const BYTE *b, int n)
{
    int i;
    if (n >= 2 && ((b[0] == 0xFF && b[1] == 0xFE) || (b[0] == 0xFE && b[1] == 0xFF))) return 0;
    for (i = 0; i < n && i < 8192; i++) if (!b[i]) return 1;
    return 0;
}

/* the whole document as bytes in its own encoding, with every line keeping its own line ending */
static BYTE *encode(Doc *d, int *len, int *lossy)
{
    BYTE *out = 0; int cap = 0, n = 0, i, cp = d->enc == ANSI ? CP_ACP : CP_UTF8; BOOL bad = 0; *lossy = 0;
    out = grow(out, 64, &cap, 1);
    if (d->enc == UTF8BOM) { out[0] = 0xEF; out[1] = 0xBB; out[2] = 0xBF; n = 3; }
    if (d->enc == UTF16LE) { out[0] = 0xFF; out[1] = 0xFE; n = 2; }
    if (d->enc == UTF16BE) { out[0] = 0xFE; out[1] = 0xFF; n = 2; }
    for (i = 0; i < d->nL; i++) {
        Line *l = d->L + i; int eol = i + 1 < d->nL ? (l->eol ? l->eol : d->eol) : 0;
        out = grow(out, n + l->n * 4 + 8, &cap, 1);
        if (d->enc == UTF16LE || d->enc == UTF16BE) {
            WCHAR *w = (WCHAR *)(out + n); int k = l->n, j;
            memcpy(w, l->t, k * 2);
            if (eol == CRLF) w[k++] = '\r';
            if (eol) w[k++] = '\n';
            if (d->enc == UTF16BE) for (j = 0; j < k; j++) w[j] = w[j] << 8 | w[j] >> 8;
            n += k * 2;
        } else {
            if (l->n) n += WideCharToMultiByte(cp, cp == CP_UTF8 ? 0 : 0x400, l->t, l->n, (char *)out + n, l->n * 4, 0, cp == CP_UTF8 ? 0 : &bad);
            if (bad) *lossy = 1;
            if (eol == CRLF) out[n++] = '\r';
            if (eol) out[n++] = '\n';
        }
    }
    *len = n; return out;
}

static int put_file(const WCHAR *path, const BYTE *b, int n)
{
    HANDLE h = CreateFileW(path, GENERIC_WRITE, FILE_SHARE_READ, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0); DWORD did = 0, e; int ok;
    if (h == INVALID_HANDLE_VALUE) return 0;
    ok = (!n || WriteFile(h, b, n, &did, 0)) && did == (DWORD)n && FlushFileBuffers(h);
    e = GetLastError(); CloseHandle(h); SetLastError(e); return ok;
}

/* writes a copy next to the file first, so a full disk or a crash can't leave a half-written file */
static int write_doc(Doc *d, const WCHAR *path, int *becameUtf8)
{
    if (d->view) return 0;                      /* never write the text over a database */
    int n, lossy, ok, linked; WCHAR temp[1100]; DWORD e, attr = GetFileAttributesW(path); BYTE *b = encode(d, &n, &lossy); HANDLE h;
    *becameUtf8 = 0;
    if (lossy) { free(b); d->enc = UTF8; *becameUtf8 = 1; b = encode(d, &n, &lossy); }
    linked = attr != INVALID_FILE_ATTRIBUTES && (attr & 0x400);
    _snwprintf(temp, 1100, L"%s.klyntiq-tmp", path);
    if (attr == INVALID_FILE_ATTRIBUTES || linked) ok = put_file(path, b, n);
    else {
        ok = !(attr & FILE_ATTRIBUTE_READONLY) && put_file(temp, b, n);
        if (attr & FILE_ATTRIBUTE_READONLY) SetLastError(ERROR_ACCESS_DENIED);
        else if (!ok) { e = GetLastError(); DeleteFileW(temp); SetLastError(e); if (e == ERROR_ACCESS_DENIED) ok = put_file(path, b, n); }
        else if (!pReplaceFile(path, temp, 0, 2, 0, 0)) { ok = MoveFileExW(temp, path, MOVEFILE_REPLACE_EXISTING); if (!ok) { e = GetLastError(); DeleteFileW(temp); SetLastError(e); } }
    }
    free(b);
    if (ok && (h = CreateFileW(path, 0x80, 7, 0, OPEN_EXISTING, 0, 0)) != INVALID_HANDLE_VALUE) { GetFileTime(h, 0, 0, &d->stamp); CloseHandle(h); }
    return ok;
}
