/* Formatters of the project: Prettier, Black, Ruff and gofmt. Included by main.c.
   Prettier is taken from the project, so it only runs after you press Format, or save with "Format when I save" turned on. */

typedef struct { Doc *d; WCHAR path[PATHS], exe[PATHS], args[2 * PATHS], dir[PATHS], *t, *out, err[200]; const WCHAR *name; int n, nOut, save; unsigned ver; } Fmt;
static int formatting;
static int find_formatter(Doc *d, Fmt *f)       /* 2: the project uses it, 1: it is on this PC */
{
    static const WCHAR *web = L"|JavaScript|TypeScript|HTML|CSS|JSON|YAML|Markdown|GraphQL|"; WCHAR p[PATHS]; int k; if (!d->path || d->view || wcschr(d->path, '"')) return 0;
    if (is_lang(d->lang, web) && ((k = find_up(d->path, L"node_modules\\prettier\\bin\\prettier.cjs", p)) || find_up(d->path, L"node_modules\\prettier\\bin-prettier.js", p)) && on_path(L"node.exe", f->exe)) { WCHAR *e; lstrcpyW(f->dir, p); if ((e = wcsstr(f->dir, L"\\node_modules\\"))) *e = 0; _snwprintf(f->args, 2 * PATHS, L"\"%s\" --stdin-filepath \"%s\"", p, d->path); f->name = L"Prettier"; return 2; }
    if (d->lang == L_PY) {
        static const WCHAR *in[] = { L".venv\\Scripts\\black.exe", L"venv\\Scripts\\black.exe", L".venv\\Scripts\\ruff.exe", L"venv\\Scripts\\ruff.exe" }; int ruff = 0, own = 0, i; WCHAR toml[PATHS]; folder_of(d->path, f->dir); *f->exe = 0;
        for (i = 0; i < 4 && !own; i++) if (find_up(d->path, in[i], f->exe)) { own = 2; ruff = i > 1; }
        if (!own) { int tb = 0, tr = 0; if (find_up(d->path, L"pyproject.toml", toml)) { tb = file_has(toml, L"[tool.black"); tr = file_has(toml, L"[tool.ruff"); } if (!tr && on_path(L"black.exe", f->exe)) own = tb ? 2 : 1; else if (on_path(L"ruff.exe", f->exe)) { ruff = 1; own = tr ? 2 : 1; } else if (on_path(L"black.exe", f->exe)) own = 1; }
        if (!own) return 0; f->name = ruff ? L"Ruff" : L"Black"; _snwprintf(f->args, 2 * PATHS, ruff ? L"format --stdin-filename \"%s\" -" : L"-q --stdin-filename \"%s\" -", d->path); return own;
    }
    if (!lstrcmpW(langs[d->lang].name, L"Go") && on_path(L"gofmt.exe", f->exe)) { folder_of(d->path, f->dir); *f->args = 0; f->name = L"gofmt"; return find_up(d->path, L"go.mod", p) ? 2 : 1; } return 0;
}
static DWORD WINAPI format_thread(void *arg)
{
    Fmt *f = arg; WCHAR in[PATHS]; Ran r; if (temp_file(in, L".in") && put_text(in, f->t, f->n)) {
        if (!run_quiet(f->exe, f->args, f->dir, in, 20000, &r)) lstrcpyW(f->err, L"it did not start or took too long");
        else { if (!r.code && r.out && (r.nOut || !f->n)) { f->out = r.out; f->nOut = r.nOut; r.out = 0; } else { int k; const WCHAR *s = r.err ? r.err : L""; while (*s && *s <= ' ') s++; for (k = 0; s[k] && s[k] != '\n' && s[k] != '\r' && k < 180; k++) f->err[k] = s[k]; f->err[k] = 0; if (!k) lstrcpyW(f->err, L"it gave no text back"); } free_ran(&r); } }
    else lstrcpyW(f->err, L"the settings folder can't be written"); DeleteFileW(in); if (!PostMessageW(wnd, WM_FORMAT, 0, (LPARAM)f)) { free(f->t); free(f->out); free(f); } return 0;
}
static int format_with(Doc *d, int save)        /* 0: there is no formatter for it */
{
    Fmt *f = calloc(1, sizeof *f); int k; if (!f) return 0; k = find_formatter(d, f); if (!k || (save && k < 2) || d->nL > 30000) { free(f); return 0; } if (formatting) { free(f); if (!save) say(L"Another file is being formatted. Try again in a moment."); return 1; }
    f->d = d; f->ver = d->ver; f->save = save; lstrcpyW(f->path, d->path); f->t = get_text(d, pos(0, 0), pos(d->nL - 1, d->L[d->nL - 1].n), &f->n); formatting = 1; if (!save) say(L"Formatting with %s...", f->name); start_thread(format_thread, f); return 1;
}
static void format_done(Fmt *f)                 /* only the lines that are different are changed, so the cursor and the marks stay */
{
    Doc *d = f->d, *q; Hunk *b = 0; unsigned *x, *y; int i, n; WCHAR *s; formatting = 0; if (doc_index(d) < 0 || !d->path || lstrcmpW(d->path, f->path)) goto out;
    if (*f->err) { say(L"%s: %s", f->name, f->err); goto out; } if (d->ver != f->ver) { if (!f->save) say(L"You typed while it was formatting. Press Shift+Alt+F again."); goto out; }
    q = doc_from(f->out, f->nOut); f->out = 0; if (!q) goto out; x = hash_all(d); y = hash_all(q); n = x && y ? compare(x, d->nL, y, q->nL, &b) : 0; free(x); free(y);
    if (n) {
        Pos p = d->cur[0].p; int by = 0; for (i = 0; i < n && b[i].o <= p.l; i++) if (b[i].o + b[i].no <= p.l) by = b[i].n + b[i].nn - b[i].o - b[i].no; else { int k = p.l - b[i].o; by = b[i].n + (k < b[i].nn ? k : b[i].nn ? b[i].nn - 1 : 0) - p.l; }
        begin(d, G_OTHER); for (i = n - 1; i >= 0; i--) { int k = 0; s = b[i].nn ? get_text(q, pos(b[i].n, 0), pos(b[i].n + b[i].nn - 1, q->L[b[i].n + b[i].nn - 1].n), &k) : 0; replace_lines(d, b[i].o, b[i].no, s ? s : L"", k, b[i].nn); free(s); }
        one_cur(d, pos(p.l + by, p.c), pos(p.l + by, p.c)); finish(d); if (d == D) edited(); if (f->save) save_doc(d, 2);
    }
    free(b); free_doc(q); say(n ? L"Formatted with %s" : L"Already formatted (%s)", f->name); redraw();
out: free(f->t); free(f->out); free(f);
}
