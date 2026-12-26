/* Word wrap: which part of a line is on which row of the screen. Without wrap a row is a line, but closed blocks (fold.c) and comparing (diff.c) change that too. Included by ui.c.
   Every line remembers how many rows it needs (Line.rows, 0: not measured), so only changed lines are measured again. */

static int wrapOn, fontGen, paneW;               /* paneW: width of the pane with the text, line numbers and scrollbar included */
static int *brk, nBrk, capBrk, brkL; static unsigned brkV;      /* where the rows of one line start. brkD is in buffer.c */

static int text_w(Doc *d, int w) { int i, digits = 3; for (i = 1000; i <= d->nL; i *= 10) digits++; return w - S(46) - digits * cw - S(14) - (mapOn && w > S(500) ? S(90) : 0); }
static int hang(Doc *d, Line *l)                /* the next rows of a line start under its first letter */
{
    int i, x = 0; for (i = 0; i < l->n && x <= d->ww; i++) if (l->t[i] == ' ') x += cw; else if (l->t[i] == '\t') x = (x / (d->tab * cw) + 1) * d->tab * cw; else break; return x > d->ww / 2 ? 0 : x;
}
static int row_end(Doc *d, Line *l, int s, int x)            /* a row starts at s: where does the next one start? */
{
    Line v = *l; int i = s, w, n, k, e, first = s; SIZE z; if (l->n > s + 4 * (d->ww / cw) + 400) v.n = s + 4 * (d->ww / cw) + 400;
    if (!s) while (first < v.n && kind_of(v.t[first]) == 0) first++;
    while (i < v.n) {
        n = seg(d, &v, i, x, &w); if (x + w <= d->ww) { i += n; x += w; continue; }
        k = i; if (v.t[i] < 0x7F && v.t[i] != '\t') k += (d->ww - x) / cw;
        else if (n > 2) { int fit = 0; SelectObject(back, font[F_CODE]); GetTextExtentExPointW(back, v.t + i, n, d->ww - x, &fit, 0, &z); k += fit; }
        if (k < v.n && kind_of(v.t[k]) == 0) return k + 1;       /* a space may stand over the edge */
        for (e = k; e > first; e--) if (kind_of(v.t[e - 1]) == 0 || (v.t[e - 1] >= 0x2E80 && v.t[e - 1] < 0xD800)) return e;
        if (k <= s) k = s + (n == 2 ? 2 : 1); if (k < l->n && is_low(l->t[k])) k--; return k > s ? k : s + 2;
    }
    return v.n;
}
static void set_wrap(Doc *d, int w);
static int laid(Doc *d) { return d->ww || d->nFold || d->pad; }      /* are rows and lines different? */
static void lay_out(Doc *d)
{
    int i, j, s, n, x, key = fontGen * 32 + d->tab; if (!laid(d) || (d->wver == d->ver && d->wkey == key && d->topN == d->nL)) return; if (d->nFold) fold_fit(d); if (d == dfOld || d == dfNew) diff_fit();
    if (d->wkey != key) { for (i = 0; i < d->nL; i++) d->L[i].rows = 0; d->wkey = key; }
    d->top = grow(d->top, d->nL + 1, &d->capTop, sizeof *d->top);
    for (i = 0, n = d->padTop; i < d->nL; i++) {
        Line *l = d->L + i; d->top[i] = n; if (!d->ww) l->rows = 1;
        if (!l->rows) { x = hang(d, l); for (j = s = 0;;) { s = row_end(d, l, s, s ? x : 0); j++; if (s >= l->n) break; } l->rows = j; }
        if (!(l->mark & LN_HIDE)) n += l->rows; if (d->pad && i < d->padN) n += d->pad[i];
    }
    d->top[i] = n; d->topN = d->nL; d->wver = d->ver; brkD = 0;
}
static int rows_all(Doc *d) { if (!laid(d)) return d->nL; lay_out(d); return d->top[d->nL]; }
static int line_row(Doc *d, int l) { if (!laid(d)) return l; lay_out(d); return d->top[l]; }
static int line_at(Doc *d, int row)             /* the line that row belongs to */
{
    int a = 0, b = d->nL - 1; if (!laid(d)) return row < 0 ? 0 : row > b ? b : row;
    lay_out(d); while (a < b) { int m = (a + b + 1) / 2; if (d->top[m] <= row) a = m; else b = m - 1; } return a;
}
static int breaks(Doc *d, int l)                /* fills brk with the rows of a line: row k goes from brk[k] to brk[k + 1] */
{
    Line *q = d->L + l; int s = 0, x; if (!d->ww) return 1; lay_out(d); if (q->rows == 1) return 1; if (brkD == d && brkL == l && brkV == d->ver) return nBrk;
    x = hang(d, q); nBrk = 0; brk = grow(brk, q->rows + 1, &capBrk, sizeof *brk); brk[0] = 0;
    while (nBrk < q->rows) { s = row_end(d, q, s, s ? x : 0); brk[++nBrk] = s; } brkD = d; brkL = l; brkV = d->ver; return nBrk;
}
static int sub_row(Doc *d, Pos p) { int n = breaks(d, p.l), a = 0, b = n - 1; if (n < 2) return 0; while (a < b) { int m = (a + b + 1) / 2; if (brk[m] <= p.c) a = m; else b = m - 1; } return a; }
static int row_of(Doc *d, Pos p) { return line_row(d, p.l) + sub_row(d, p); }
static int x_part(Doc *d, Line *l, int k, int c)             /* x of a character on row k; breaks() was called for this line */
{
    Line v = *l; int i = brk[k], x = k ? hang(d, l) : 0, w, n; v.n = brk[k + 1]; if (c > v.n) c = v.n;
    while (i < c) { n = seg(d, &v, i, x, &w); if (i + n > c) return x + MulDiv(w, c - i, n); i += n; x += w; } return x;
}
static int x_of(Doc *d, Pos p) { if (breaks(d, p.l) < 2) return x_raw(d, p); return x_part(d, d->L + p.l, sub_row(d, p), p.c); }
static Pos at_row(Doc *d, int row, int want)                 /* the character at x on a row */
{
    int l, k, i, x, w, n, c; Line v; if (row < 0) return pos(0, 0); if (row >= rows_all(d)) { for (l = d->nL - 1; l && d->L[l].mark & LN_HIDE; l--) ; return pos(l, d->L[l].n); }
    l = line_at(d, row); if (breaks(d, l) < 2) return fix(d, pos(l, col_at(d, l, want)));
    k = row - line_row(d, l); if (k < 0) k = 0; if (k > nBrk - 1) k = nBrk - 1; v = d->L[l]; i = brk[k]; x = k ? hang(d, &v) : 0; c = v.n = brk[k + 1];
    while (i < v.n) { n = seg(d, &v, i, x, &w); if (want < x + w) { c = i + (w && want > x ? ((want - x) * 2 * n + w) / (2 * w) : 0); break; } i += n; x += w; }
    if (k < nBrk - 1 && c >= v.n) c = v.n - 1;                   /* the end of this row is the start of the next one */
    return fix(d, pos(l, c));
}
static void set_wrap(Doc *d, int w)             /* the line at the top stays at the top */
{
    double part; int row, l, i; if (d->ww == w || d->sy < 0) return; row = (int)(d->sy / lh); part = d->sy - row * (double)lh; l = line_at(d, row);
    d->ww = w; brkD = 0; d->topN = -1; for (i = 0; i < d->nL; i++) d->L[i].rows = 0; if (w) d->sx = d->tx = 0; d->wide = 0; d->sy = d->ty = line_row(d, l) * (double)lh + part;
}
static void wrap_fit(Doc *d) { int w; if (!paneW) return; w = text_w(d, paneW) - cw - S(2); set_wrap(d, !wrapOn || d->view || d == dfNew ? 0 : w < 10 * cw ? 10 * cw : w); }
