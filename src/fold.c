/* Folding: hides the lines that belong to a line, and the empty rows that keep both halves of a comparison level. Included by ui.c.
   A block is everything below a line that is indented more, or in Markdown everything below a heading. Line.mark remembers which lines are closed. */

static int lead(Doc *d, int l); static void diff_fit(void), lay_out(Doc *d);
static int may_fold(Doc *d) { return !d->view && d != dfNew; }
static int is_fence(Line *l) { int i = 0; while (i < l->n && i < 3 && l->t[i] == ' ') i++; return i + 2 < l->n && (l->t[i] == '`' || l->t[i] == '~') && l->t[i + 1] == l->t[i] && l->t[i + 2] == l->t[i]; }
static int head_level(Doc *d, int l) { Line *q = d->L + l; int k = 0; if (langs[d->lang].mode != M_MARK) return 0; while (k < q->n && q->t[k] == '#') k++; if (!k || k > 6 || k >= q->n || q->t[k] != ' ') return 0; states(d, l); return d->L[l].st & 0xFFF ? 0 : k; }
static int skip_line(Doc *d, int l) { Line *q = d->L + l; return lead(d, l) < 0 || (langs[d->lang].flags & PREPROC && q->t[0] == '#'); }      /* empty lines, and #if at the left edge, do not end a block */
static int fold_end(Doc *d, int l)              /* the last line of the block, or l when there is none */
{
    int i, k = head_level(d, l), last = l, base, in = 0;
    if (k) { for (i = l + 1; i < d->nL; i++) { Line *q = d->L + i; int n = 0; if (is_fence(q)) in = !in; while (n < q->n && q->t[n] == '#') n++; if (!in && n && n <= k && n < q->n && q->t[n] == ' ') break; if (lead(d, i) >= 0) last = i; } return last; }
    if (skip_line(d, l)) return l; base = lead(d, l); for (i = l + 1; i < d->nL; i++) { if (skip_line(d, i)) continue; if (lead(d, i) <= base) break; last = i; } return last;
}
static int can_fold(Doc *d, int l)              /* the same question, but quick, for every line on the screen */
{
    int i, k; if (!may_fold(d)) return 0; k = head_level(d, l); if (!k && skip_line(d, l)) return 0;
    for (i = l + 1; i < d->nL && i < l + 100; i++) { if (k ? lead(d, i) < 0 : skip_line(d, i)) continue; if (k) { int n = 0; while (n < d->L[i].n && d->L[i].t[n] == '#') n++; return !n || n > k; } return lead(d, i) > lead(d, l); } return 0;
}
static void fold_fit(Doc *d)                    /* which lines are hidden now? */
{
    int i, e, k; d->nFold = 0; for (i = 0; i < d->nL; i++) d->L[i].mark &= ~LN_HIDE;
    for (i = 0; i < d->nL; i++) if (d->L[i].mark & LN_FOLD) { if ((e = fold_end(d, i)) <= i) { d->L[i].mark &= ~LN_FOLD; continue; } d->nFold++; if (d->L[i].mark & LN_HIDE && d->L[e].mark & LN_HIDE) continue; for (k = i + 1; k <= e; k++) d->L[k].mark |= LN_HIDE; }
}
static void fold_changed(Doc *d) { d->nFold = 1; d->topN = -1; lay_out(d); d->topN = -1; }
static void fold_line(Doc *d, int l, int close)
{
    int i, e; if (!may_fold(d) || l < 0 || l >= d->nL) return; if (!close) { d->L[l].mark &= ~LN_FOLD; fold_changed(d); return; }
    if ((e = fold_end(d, l)) <= l) return; for (i = 0; i < d->nCur; i++) if ((d->cur[i].p.l > l && d->cur[i].p.l <= e) || (d->cur[i].a.l > l && d->cur[i].a.l <= e)) d->cur[i].a = d->cur[i].p = pos(l, d->L[l].n);
    tidy(d); d->L[l].mark |= LN_FOLD; fold_changed(d);
}
static int fold_owner(Doc *d, int l) { int i; for (i = l - 1; i >= 0; i--) if (d->L[i].mark & LN_FOLD && fold_end(d, i) >= l) return i; return -1; }
static void fold_show(Doc *d)                   /* no cursor may stand on a hidden line */
{
    int i, h; if (!d->nFold) return; lay_out(d);
    for (i = 0; i < d->nCur; i++) while (d->L[d->cur[i].p.l].mark & LN_HIDE && (h = fold_owner(d, d->cur[i].p.l)) >= 0) { d->L[h].mark &= ~LN_FOLD; fold_changed(d); lay_out(d); }
}
static void fold_here(Doc *d, int close)        /* the block at the cursor, or the one around it */
{
    int l = d->cur[0].p.l, i, base; if (!close) { fold_line(d, l, 0); return; }
    if (can_fold(d, l) && !(d->L[l].mark & LN_FOLD)) { fold_line(d, l, 1); return; } base = lead(d, l);
    for (i = l - 1; i >= 0; i--) if ((head_level(d, i) || (!skip_line(d, i) && (base < 0 || lead(d, i) < base))) && fold_end(d, i) >= l) { fold_line(d, i, 1); return; }
}
static void fold_all(Doc *d, int close)         /* only the outer blocks are closed */
{
    int i, e; if (!may_fold(d)) return; for (i = 0; i < d->nL; i++) d->L[i].mark &= ~LN_FOLD;
    if (close) for (i = 0; i < d->nL; i++) if (can_fold(d, i) && (e = fold_end(d, i)) > i) { int c; for (c = 0; c < d->nCur; c++) if ((d->cur[c].p.l > i && d->cur[c].p.l <= e) || (d->cur[c].a.l > i && d->cur[c].a.l <= e)) d->cur[c].a = d->cur[c].p = pos(i, d->L[i].n); d->L[i].mark |= LN_FOLD; if (!head_level(d, i)) i = e; }
    tidy(d); fold_changed(d);
}
