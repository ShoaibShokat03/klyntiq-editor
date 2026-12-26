/* Go to Definition: where a function, class or type is written, in this file or anywhere in the project. Included by main.c.
   A thread looks for files that may have it; read_symbols then says for sure. Alt+Left goes back. */

typedef struct { WCHAR word[90], root[PATHS], **p; int n, wn, cap, lang; LONG gen; } Seek;
typedef struct { WCHAR *path, label[120]; const WCHAR *kind; int line; Doc *d; } Def;
typedef struct { WCHAR path[PATHS]; Pos p; } Place;
static Def defs[60]; static int nDefs; static volatile LONG defGen; static Place places[30]; static int nPlaces;

static void push_place(void) { Place *q; if (!D || !D->path) return; if (nPlaces == 30) { memmove(places, places + 1, 29 * sizeof *places); nPlaces--; } q = places + nPlaces++; lstrcpynW(q->path, D->path, PATHS); q->p = D->cur[0].p; }
static void go_back(void) { Place q; if (!nPlaces) { say(L"There is no earlier place to go back to."); return; } q = places[--nPlaces]; if (open_file(q.path, 0)) { focus_text(); go_line(q.p.l, q.p.c, 0); } }
static int family(int l) { return l == L_TS || l == L_HTML ? L_JS : !lstrcmpW(langs[l].name, L"C++") || !lstrcmpW(langs[l].name, L"Objective-C") ? lang_named(L"C") : l; }
static int may_define(const WCHAR *t, int n, int at, int wn)      /* a quick look, so that most files need no real reading */
{
    static const WCHAR *w[] = { L"function", L"def", L"fn", L"func", L"fun", L"sub", L"class", L"struct", L"interface", L"enum", L"trait", L"type", L"typedef", L"namespace", L"module", L"object", L"record", L"union", L"procedure", L"contract", L"mixin", L"protocol", L"table", L"message", L"model", L"defmodule", L"defp", L"create" }; int i = 0, s, k, e = at + wn;
    while (i < at) { if (!is_word(t[i])) { i++; continue; } for (s = i; i < at && is_word(t[i]); i++) ; for (k = 0; k < 28; k++) if (lstrlenW(w[k]) == i - s && !_wcsnicmp(t + s, w[k], i - s)) return 1; if (i - s == 6 && !wcsncmp(t + s, L"return", 6)) return 0; }
    while (e < n && t[e] == ' ') e++; if (e >= n) return 0; if (t[0] == '}' && t[e] == ';') return 1; if (t[e] == '=' || t[e] == ':') return 1; if (t[e] != '(' || (at && (t[at - 1] == '.' || t[at - 1] == '>'))) return 0;
    for (i = 0; i < at; i++) if (t[i] == '=' || t[i] == '(' || t[i] == '"') return 0; for (k = n; k && t[k - 1] <= ' '; k--) ; return k && t[k - 1] != ';' && (t[k - 1] == '{' || t[k - 1] == ')' || t[k - 1] == ',' || t[k - 1] == '(' || wcschr(L"}:>", t[k - 1]) || is_word(t[k - 1]));
}
static int seek_one(const WCHAR *path, DWORD size, void *ctx)
{
    Seek *s = ctx; BYTE *b; int n, enc, len, i, a = 0, hit = 0; WCHAR *t; if (s->gen != defGen) return 0; if (!size || size > 3 << 20 || family(lang_of(path)) != s->lang || !(b = read_file(path, &n, 0))) return 1; if (looks_binary(b, n)) { free(b); return 1; } t = decode(b, n, &enc, &len); free(b);
    for (i = 0; i <= len && !hit; i++) if (i == len || t[i] == '\n') { Line l; int at = 0; l.t = t + a; l.n = i - a; if (l.n && l.t[l.n - 1] == '\r') l.n--; if (l.n < 3000) while (!hit && (at = find_in(&l, at, s->word, s->wn, 1, 1)) >= 0) { hit = may_define(l.t, l.n, at, s->wn); at += s->wn; } a = i + 1; }
    free(t); if (hit) { s->p = grow(s->p, s->n + 1, &s->cap, sizeof *s->p); s->p[s->n++] = dup(path); } return s->n < 150;
}
static void free_seek(Seek *s) { int i; for (i = 0; i < s->n; i++) free(s->p[i]); free(s->p); free(s); }
static DWORD WINAPI seek_thread(void *arg) { Seek *s = arg; WCHAR *p = malloc(PATHS * 2); lstrcpyW(p, s->root); walk(p, 0, seek_one, s); free(p); if (!PostMessageW(wnd, WM_DEFINE, 0, (LPARAM)s)) free_seek(s); return 0; }

static int same_name(const WCHAR *name, const WCHAR *w, int n) { const WCHAR *p, *e = name + lstrlenW(name); for (p = e; p > name && is_word(p[-1]); p--) ; return e - p == n && !wcsncmp(p, w, n); }
static void take_defs(Doc *d, const WCHAR *w, int n)
{
    int i; static const WCHAR *no[] = { L"impl", L"id", L"key", L"selector", L"rule", L"section", L"variable", L"output" }; if (langs[d->lang].mode != M_CODE && langs[d->lang].mode != M_HTML) return; read_symbols(d);
    for (i = 0; i < nSyms && nDefs < 60; i++) { int k; if (!same_name(syms[i].name, w, n)) continue; for (k = 0; k < 8; k++) if (!lstrcmpW(syms[i].kind, no[k])) break; if (k < 8) continue; { Def *q = defs + nDefs++; q->path = d->path ? dup(d->path) : 0; q->d = d->path ? 0 : d; q->line = syms[i].line; q->kind = syms[i].kind; _snwprintf(q->label, 119, L"%.90s : %d", doc_name(d), q->line + 1); q->label[119] = 0; } }
}
static void open_def(int i, const WCHAR *w)
{
    Def *q = defs + i; Doc *d; int at, n = lstrlenW(w); push_place(); d = q->path ? open_file(q->path, 0) : q->d; if (!d || doc_index(d) < 0) return; if (d != D) activate(d); focus_text(); at = q->line < D->nL ? find_in(D->L + q->line, 0, w, n, 1, 1) : 0; go_line(q->line, at > 0 ? at : 0, 0);
}
static WCHAR defWord[90];
static int show_defs(void)
{
    int i, k, here = -1; for (i = 0; i < nDefs; i++) if (D && D->cur[0].p.l == defs[i].line && (defs[i].path ? D->path && !lstrcmpiW(defs[i].path, D->path) : defs[i].d == D)) here = i;
    if (here >= 0 && nDefs > 1) { free(defs[here].path); for (k = here; k < nDefs - 1; k++) defs[k] = defs[k + 1]; nDefs--; here = -1; }
    if (!nDefs) return 0; if (here >= 0) { say(L"This is the place where %.80s is written.", defWord); return 1; } if (nDefs == 1) open_def(0, defWord); else open_quick(9, L""); return 1;
}
static void clear_defs(void) { while (nDefs) free(defs[--nDefs].path); }
static int near_value(void)                     /* a variable: the nearest line above that gives it a value */
{
    int l, at, e, n = lstrlenW(defWord); Pos p = D->cur[0].p; for (l = p.l; l >= 0 && l > p.l - 20000; l--) { Line *q = D->L + l; if (q->n > 3000) continue; for (at = 0; (at = find_in(q, at, defWord, n, 1, 1)) >= 0; at += n) {
        if (l == p.l && at + n >= p.c) break; if (at && (q->t[at - 1] == '.' || q->t[at - 1] == '>')) continue; line_tint(D, l); if (at < 20000 && !kept(tint[at])) continue; e = at + n; while (e < q->n && q->t[e] == ' ') e++; if (e < q->n && ((q->t[e] == '=' && !(e + 1 < q->n && (q->t[e + 1] == '=' || q->t[e + 1] == '>'))) || (q->t[e] == ':' && e + 1 < q->n && q->t[e + 1] == '='))) { push_place(); go_line(l, at, 0); return 1; } } }
    return 0;
}
static void define(void)
{
    Pos a, b; Seek *s; int i, n; if (!D || D->view) return; word_at(D, D->cur[0].p, &a, &b); n = b.c - a.c; if (n < 1 || n > 89 || !(letter(D->L[a.l].t[a.c]) || D->L[a.l].t[a.c] == '$')) { say(L"Put the cursor on a name first."); return; } lstrcpynW(defWord, D->L[a.l].t + a.c, n + 1);
    clear_defs(); InterlockedIncrement(&defGen); take_defs(D, defWord, n); if (nDefs && show_defs()) return; if (near_value()) return; for (i = 0; i < nDocs; i++) if (docs[i] != D && !docs[i]->title && family(docs[i]->lang) == family(D->lang)) take_defs(docs[i], defWord, n);
    if (!*root) { if (!show_defs()) say(L"No definition of %.80s was found.", defWord); return; } if (!(s = calloc(1, sizeof *s))) return; lstrcpyW(s->word, defWord); s->wn = n; s->lang = family(D->lang); s->gen = defGen; lstrcpyW(s->root, root); say(L"Looking for %.80s...", defWord); start_work(seek_thread, s, 0);
}
static void seek_done(Seek *s)
{
    int i; DWORD t = GetTickCount(); if (s->gen != defGen || !D) { free_seek(s); return; }
    for (i = 0; i < s->n && nDefs < 60 && GetTickCount() - t < 2000; i++) { BYTE *b; int n, enc, len; WCHAR *x; Doc *d; if (find_doc(s->p[i]) || !(b = read_file(s->p[i], &n, 0))) continue; x = decode(b, n, &enc, &len); free(b); if (!(d = doc_from(x, len))) continue; d->path = dup(s->p[i]); d->lang = lang_of(d->path); take_defs(d, s->word, s->wn); symDoc = 0; free_doc(d); }
    free_seek(s); *note = 0; noteUntil = 0; if (!show_defs()) say(L"No definition of %.80s was found in this project.", defWord); redraw();
}
