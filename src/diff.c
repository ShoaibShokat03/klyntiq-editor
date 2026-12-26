/* Compare with the last commit: the old text on the left, the file itself on the right, line by line level. Included by main.c.
   The right side stays the normal file, so it can be changed while comparing. The empty rows are drawn by ui.c; fold.c and wrap.c know about them. */

static Hunk *dfB; static int nDfB, dfLine;
static unsigned *hash_all(Doc *d) { unsigned *h = malloc((d->nL + 1) * 4); int i; if (h) for (i = 0; i < d->nL; i++) h[i] = line_hash(d->L[i].t, d->L[i].n); return h; }
static void pads(Doc *d, int on) { int i; free(d->pad); d->pad = 0; d->padN = d->padTop = 0; if (on && (d->pad = calloc(d->nL + 1, 4))) d->padN = d->nL; for (i = 0; i < d->nL; i++) d->L[i].mark &= ~LN_DIFF; d->topN = -1; }
static void add_pad(Doc *d, int l, int k) { if (!d->pad || k < 1) return; if (l < 0) d->padTop += k; else d->pad[l] += k; }
static void diff_fit(void)
{
    unsigned *a, *b; int i, k; if (!dfOld || !dfNew || (dfVer == dfNew->ver + 1 && dfOld->pad)) return; dfVer = dfNew->ver + 1; a = hash_all(dfOld); b = hash_all(dfNew); free(dfB); dfB = 0; nDfB = 0; pads(dfOld, 1); pads(dfNew, 1);
    if (a && b) nDfB = compare(a, dfOld->nL, b, dfNew->nL, &dfB); free(a); free(b);
    for (i = 0; i < nDfB; i++) { Hunk *q = dfB + i; for (k = 0; k < q->no; k++) dfOld->L[q->o + k].mark |= LN_DIFF; for (k = 0; k < q->nn; k++) dfNew->L[q->n + k].mark |= LN_DIFF; add_pad(dfOld, q->o + q->no - 1, q->nn - q->no); add_pad(dfNew, q->n + q->nn - 1, q->no - q->nn); }
}
static int diff_at(Doc *d, int l) { int i; for (i = 0; i < nDfB; i++) { Hunk *q = dfB + i; if (d == dfOld ? l >= q->o && l < q->o + q->no : l >= q->n && l < q->n + q->nn) return i; } return -1; }
static int diff_first(int l) { int i; for (i = 0; i < nDfB; i++) if ((dfB[i].n < dfNew->nL ? dfB[i].n : dfNew->nL - 1) == l) return i; return -1; }      /* the change that starts on this line */
static int diff_near(int l) { int i = diff_at(dfNew, l); return i < 0 ? diff_first(l) : i; }
static int diff_part(Doc *d, int l, int *a, int *b)          /* which letters of a changed line are different? */
{
    int i = diff_at(d, l), k, e; Line *x, *y; Hunk *q; if (i < 0) return 0; q = dfB + i; if (q->no != q->nn) return 0; k = d == dfOld ? l - q->o : l - q->n; if (q->o + k >= dfOld->nL || q->n + k >= dfNew->nL) return 0; x = dfOld->L + q->o + k; y = dfNew->L + q->n + k; if (x->n > 3000 || y->n > 3000) return 0;
    for (k = 0; k < x->n && k < y->n && x->t[k] == y->t[k]; k++) ; for (e = 0; e < x->n - k && e < y->n - k && x->t[x->n - 1 - e] == y->t[y->n - 1 - e]; e++) ; *a = k; *b = (d == dfOld ? x->n : y->n) - e; return *b > *a;
}
static void diff_end(void)
{
    Doc *o = dfOld, *n = dfNew; if (n && doc_index(n) >= 0) { int l = line_at(n, (int)(n->sy / lh)); dfNew = 0; pads(n, 0); n->sy = n->ty = l * (double)lh; } dfOld = dfNew = 0; free(dfB); dfB = 0; nDfB = 0; if (o && doc_index(o) >= 0) { if (D == o && n && doc_index(n) >= 0) activate(n); remove_doc(o); }
}
static void diff_check(void)                    /* before every drawing: still both on the screen? Then they scroll together */
{
    static double y; if (!dfOld) return; if (!dfNew || !E || !((D == dfNew && E == dfOld) || (D == dfOld && E == dfNew))) { diff_end(); return; }
    diff_fit(); if (D->sy == y && E->sy != y) { D->sy = D->ty = E->sy; D->sx = D->tx = E->sx; } else { E->sy = E->ty = D->sy; E->sx = E->tx = D->sx; } y = D->sy;
}
static void diff_ask(Doc *d)
{
    GitBase *g; WCHAR dir[PATHS], x[PATHS]; if (!d->path || d->view) { say(L"Save the file first."); return; } folder_of(d->path, dir); if (!git_exe()) { say(L"Git was not found on this PC. Install it from git-scm.com, then start Klyntiq again."); return; } if (!git_dir(dir, x)) { say(L"This file is not in Git."); return; }
    if (!(g = calloc(1, sizeof *g))) return; lstrcpynW(g->path, d->path, PATHS); g->want = 1; start_thread(git_thread, g);
}
static void diff_toggle(int line) { if (!D) return; if (dfOld) { diff_end(); redraw(); return; } dfLine = line >= 0 ? line : D->cur[0].p.l; diff_ask(D); }
static void diff_got(GitBase *g)
{
    Doc *d = find_doc(g->path), *o; WCHAR t[300]; if (!d || !g->ok || !(o = doc_from(g->text, g->len))) { if (d && !g->ok) { say(L"%.150s is new: it is not in the last commit.", leaf(g->path)); if (dfNew == d) diff_end(); } free(g->h); free(g); return; }
    free(g->h); free(g); _snwprintf(t, 300, L"%.200s (last commit)", leaf(d->path)); o->title = dup(t); o->view = 1; o->lang = d->lang; o->tab = d->tab; o->spaces = d->spaces;
    if (dfOld && dfNew == d) { Doc *w = dfOld; int i = doc_index(w); o->sy = o->ty = w->sy; docs[i] = o; if (D == w) D = o; if (E == w) E = o; dfOld = o; free_doc(w); dfVer = 0; redraw(); return; }      /* a new commit while comparing */
    diff_end(); E = 0; if (D != d) activate(d); if (preview == d) preview = 0; fold_all(d, 0); add_doc(o, doc_index(d)); E = o; dRight = 1; dfOld = o; dfNew = d; dfVer = 0; set_wrap(d, 0); diff_fit();
    if (!nDfB) say(L"Nothing has changed since the last commit."); else say(nDfB == 1 ? L"1 change since the last commit. Alt+F5 goes to it, Esc closes the comparison." : L"%d changes since the last commit. Alt+F5 goes to the next one, Esc closes the comparison.", nDfB);
    { int i, best = 0; for (i = 0; i < nDfB; i++) if (abs(dfB[i].n - dfLine) < abs(dfB[best].n - dfLine)) best = i; if (nDfB && !d->ww) { D->ty = (line_row(D, within(dfB[best].n, 0, D->nL - 1)) - 4) * (double)lh; if (dfB[best].n < D->nL) one_cur(D, pos(dfB[best].n, 0), pos(dfB[best].n, 0)); limit_scroll(); jump(); } } focus_text(); redraw();
}
static void replace_lines(Doc *d, int at, int cnt, const WCHAR *s, int n, int lines)        /* cnt lines become other lines, each without its line end */
{
    Pos end = pos(d->nL - 1, d->L[d->nL - 1].n);
    if (cnt && lines) change(d, -1, pos(at, 0), pos(at + cnt - 1, d->L[at + cnt - 1].n), s, n);
    else if (cnt) { if (at + cnt < d->nL) change(d, -1, pos(at, 0), pos(at + cnt, 0), L"", 0); else change(d, -1, at ? pos(at - 1, d->L[at - 1].n) : pos(0, 0), end, L"", 0); }
    else if (lines) { WCHAR *t = malloc((n + 1) * 2); if (!t) return; if (at < d->nL) { memcpy(t, s, n * 2); t[n] = '\n'; change(d, -1, pos(at, 0), pos(at, 0), t, n + 1); } else { t[0] = '\n'; memcpy(t + 1, s, n * 2); change(d, -1, end, end, t, n + 1); } free(t); }
}
static void diff_undo(int i)                    /* puts the old lines of one change back */
{
    Hunk q; WCHAR *s = 0; int n = 0; diff_fit(); if (!dfNew || D != dfNew || i < 0 || i >= nDfB) return; q = dfB[i]; if (q.no) s = get_text(dfOld, pos(q.o, 0), pos(q.o + q.no - 1, dfOld->L[q.o + q.no - 1].n), &n);
    begin(D, G_OTHER); one_cur(D, pos(q.n, 0), pos(q.n, 0)); replace_lines(D, q.n, q.nn, s ? s : L"", n, q.no); one_cur(D, pos(q.n, 0), pos(q.n, 0)); finish(D); free(s); edited(); say(L"The old lines are back. Ctrl+Z takes that back.");
}
static void next_change(int dir)                /* from one change to the next, also without comparing */
{
    int l = D->cur[0].p.l, i, m = MARK_NEW | MARK_CHANGED | MARK_GONE | MARK_GONE_END; git_compare(D); if (!D->gitH) { say(L"This file is not in the last commit."); return; }
    for (i = l; i >= 0 && i < D->nL && D->L[i].mark & m; i += dir) ; for (; i >= 0 && i < D->nL && !(D->L[i].mark & m); i += dir) ; if (i < 0 || i >= D->nL) { for (i = dir > 0 ? 0 : D->nL - 1; i >= 0 && i < D->nL && !(D->L[i].mark & m); i += dir) ; }
    if (i < 0 || i >= D->nL) { say(L"Nothing has changed since the last commit."); return; } if (dir < 0) while (i && D->L[i - 1].mark & m) i--; go_line(i, indent_of(i), 0);
}
