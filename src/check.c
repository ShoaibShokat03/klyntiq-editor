/* Error checking: red lines under mistakes, found by the languages you have installed. Included by main.c.
   A copy of the text is only read by them, never run. Programs that come with a project are not used here, because opening a folder must not start anything from it. */

typedef struct { Doc *d; WCHAR path[PATHS], ext[8], *t; int n, lang, how, nProb, none; unsigned ver; Prob *prob; } Check;
enum { HOW_JSON = 1, HOW_PHP, HOW_NODE, HOW_TS, HOW_PY, HOW_GO, HOW_ASAAN };
static int checking; static const WCHAR *lacks[8];

static void add_prob(Check *c, int l, int col, int end, const WCHAR *s, int n)
{
    Prob *p; if (c->nProb >= 50 || l < 0) return; if (!c->prob && !(c->prob = calloc(50, sizeof *p))) return; while (n && s[n - 1] <= ' ') n--; if (n > 249) n = 249; p = c->prob + c->nProb++; p->l = l; p->c = col; p->e = end; memcpy(p->s, s, n * 2); p->s[n] = 0;
}

/* ---------- JSON, checked here ---------- */
typedef struct { const WCHAR *t; int n, i, soft, deep; const WCHAR *bad; } Js;
static void js_space(Js *j)
{
    for (;;) {
        while (j->i < j->n && (j->t[j->i] == ' ' || j->t[j->i] == '\t' || j->t[j->i] == '\n' || j->t[j->i] == '\r')) j->i++; if (j->i + 1 >= j->n || j->t[j->i] != '/' || (j->t[j->i + 1] != '/' && j->t[j->i + 1] != '*')) return;
        if (!j->soft) { j->bad = L"JSON has no comments"; return; } if (j->t[j->i + 1] == '/') while (j->i < j->n && j->t[j->i] != '\n') j->i++; else { int s = j->i; for (j->i += 2; j->i + 1 < j->n && !(j->t[j->i] == '*' && j->t[j->i + 1] == '/'); j->i++) ; if (j->i + 1 >= j->n) { j->i = s; j->bad = L"This comment has no end"; return; } j->i += 2; }
    }
}
static int js_text(Js *j)
{
    int s = j->i++, k; for (; j->i < j->n; j->i++) { WCHAR c = j->t[j->i]; if (c == '"') { j->i++; return 1; } if (c < ' ') break; if (c == '\\') { c = ++j->i < j->n ? j->t[j->i] : 0; if (c == 'u') { for (k = 1; k < 5; k++) if (j->i + k >= j->n || !(digit(j->t[j->i + k]) || (low(j->t[j->i + k]) >= 'a' && low(j->t[j->i + k]) <= 'f'))) { j->bad = L"\\u needs four digits after it"; return 0; } } else if (!c || !wcschr(L"\"\\/bfnrt", c)) { j->bad = L"Write \\\\ for a backslash"; return 0; } } }
    j->i = s; j->bad = L"This text has no closing \""; return 0;
}
static int js_value(Js *j)
{
    WCHAR c; js_space(j); if (j->bad) return 0; if (j->i >= j->n) { j->bad = L"Something is missing at the end"; return 0; } c = j->t[j->i];
    if (c == '{' || c == '[') {
        int s = j->i++, first = 1, comma = 0; WCHAR z = c == '{' ? '}' : ']'; if (++j->deep > 400) { j->bad = L"Too many levels"; return 0; }
        for (;;) {
            js_space(j); if (j->bad) return 0; if (j->i >= j->n) { j->i = s; j->bad = c == '{' ? L"This { is never closed" : L"This [ is never closed"; return 0; }
            if (j->t[j->i] == z) { if (!first && comma >= 0 && !j->soft) { j->i = comma; j->bad = L"No comma after the last entry"; return 0; } j->i++; j->deep--; return 1; }
            if (!first && comma < 0) { j->bad = L"A comma is missing before this"; return 0; }
            if (c == '{') { if (j->t[j->i] != '"') { j->bad = L"A name in double quotes must be here"; return 0; } if (!js_text(j)) return 0; js_space(j); if (j->bad) return 0; if (j->i >= j->n || j->t[j->i] != ':') { j->bad = L"A : is missing before this"; return 0; } j->i++; }
            if (!js_value(j)) return 0; js_space(j); if (j->bad) return 0; first = 0; comma = -1; if (j->i < j->n && j->t[j->i] == ',') comma = j->i++;
        }
    }
    if (c == '"') return js_text(j);
    if (c == '-' || digit(c)) { int s = j->i; if (c == '-') j->i++; if (j->i < j->n && j->t[j->i] == '0' && j->i + 1 < j->n && digit(j->t[j->i + 1])) { j->i = s; j->bad = L"A number can't start with 0"; return 0; } if (j->i >= j->n || !digit(j->t[j->i])) { j->i = s; j->bad = L"This is not a number"; return 0; } while (j->i < j->n && (digit(j->t[j->i]) || wcschr(L".eE+-", j->t[j->i]))) j->i++; return 1; }
    { static const WCHAR *w[] = { L"true", L"false", L"null" }; int k, m; for (k = 0; k < 3; k++) { m = lstrlenW(w[k]); if (j->i + m <= j->n && !wcsncmp(j->t + j->i, w[k], m) && !(j->i + m < j->n && is_word(j->t[j->i + m]))) { j->i += m; return 1; } } }
    j->bad = c == '\'' ? L"Use double quotes, not single ones" : c == '}' || c == ']' || c == ',' ? L"A value is missing here" : L"Text must be in double quotes"; return 0;
}
static void check_json(Check *c)
{
    Js j; int i, l = 0, a = 0; const WCHAR *f = leaf(c->path); memset(&j, 0, sizeof j); j.t = c->t; j.n = c->n; j.soft = !lstrcmpiW(c->ext, L".jsonc") || !*c->ext || !_wcsnicmp(f, L"tsconfig", 8) || !_wcsnicmp(f, L"jsconfig", 8) || !_wcsnicmp(f, L".", 1) || !_wcsnicmp(f, L"devcontainer", 12) || !lstrcmpiW(c->ext, L".code-w") || wcsstr(c->path, L"\\.vscode\\") != 0;
    js_space(&j); if (!j.bad && (j.i >= j.n || (*f == '.' && !wcschr(L"{[", j.t[j.i])))) return;      /* .prettierrc and the like may be YAML */ if (!j.bad && js_value(&j)) { js_space(&j); if (!j.bad && j.i < j.n) j.bad = L"There is more text after the end"; }
    if (j.bad) { for (i = 0; i < j.i && i < j.n; i++) if (j.t[i] == '\n') { l++; a = i + 1; } add_prob(c, l, j.i - a, -1, j.bad, lstrlenW(j.bad)); }
}

/* ---------- the others ---------- */
static const WCHAR *next_line(const WCHAR *s, int *n) { *n = 0; while (s[*n] && s[*n] != '\n') ++*n; s += *n + (s[*n] == '\n'); return s; }
static void node_says(Check *c, const WCHAR *s)              /* "file:3", the line, "   ^^^", "SyntaxError: ..." */
{
    int l = -1, col = -1, end = -1, n, k; for (; s && *s; ) {
        const WCHAR *t = s; s = next_line(s, &n); while (n && t[n - 1] == '\r') n--;
        if (l < 0) { for (k = n; k && digit(t[k - 1]); k--) ; if (k < n && k && t[k - 1] == ':') l = wcstol(t + k, 0, 10) - 1; continue; }
        for (k = 0; k < n && (t[k] == ' ' || t[k] == '\t'); k++) ; if (k < n && t[k] == '^' && col < 0) { int e = k; while (e < n && t[e] == '^') e++; if (e == n) { col = k; end = e - k > 1 ? e : -1; } continue; }
        if (n > 11 && !wcsncmp(t, L"SyntaxError", 11)) { for (k = 11; k < n && t[k] != ':'; k++) ; if (k + 2 < n && !(n - k > 20 && !wcsncmp(t + k + 2, L"Unexpected token '<'", 20))) add_prob(c, l, col, end, t + k + 2, n - k - 2); return; }      /* '<': a file with JSX, which node does not know */
    }
}
static void lines_say(Check *c, const WCHAR *s, const WCHAR *lead1)          /* "3:14: message" on every line, maybe with a name before it */
{
    int n, a = lstrlenW(lead1); WCHAR *e; for (; s && *s; ) { const WCHAR *t = s; int l, col; s = next_line(s, &n); if (n <= a || wcsncmp(t, lead1, a)) continue; l = wcstol(t + a, &e, 10); if (*e != ':') continue; col = wcstol(e + 1, &e, 10); if (*e != ':' || e >= t + n) continue; e++; while (*e == ' ') e++; if (c->nProb < 20 && !(c->nProb && c->prob[c->nProb - 1].l == l - 1)) add_prob(c, l - 1, col - 1, -1, e, (int)(t + n - e)); }
}
static void php_says(Check *c, const WCHAR *s)
{
    int n, k, a; for (; s && *s; ) { const WCHAR *t = s; s = next_line(s, &n); if (wcsncmp(t, L"Parse error: ", 13) && wcsncmp(t, L"Fatal error: ", 13)) continue; for (k = n - 9; k > 13 && wcsncmp(t + k, L" on line ", 9); k--) ; if (k <= 13) continue; for (a = k; a > 13 && wcsncmp(t + a, L" in ", 4); a--) ; add_prob(c, wcstol(t + k + 9, 0, 10) - 1, -1, -1, t + 13, (a > 13 ? a : k) - 13); return; }
}
static int json_num(const WCHAR *s, const WCHAR *e, const WCHAR *key) { const WCHAR *p = wcsstr(s, key); return p && p < e ? wcstol(p + lstrlenW(key), 0, 10) : 0; }
static int json_str(const WCHAR *s, const WCHAR *e, const WCHAR *key, WCHAR *out, int max) { const WCHAR *p = wcsstr(s, key); int n = 0; if (!p || p >= e) return 0; for (p += lstrlenW(key); *p && *p != '"' && n < max - 1; p++) { if (*p == '\\' && p[1]) { p++; if (*p == 'n' || *p == 't') { out[n++] = ' '; continue; } } out[n++] = *p; } out[n] = 0; return n; }
static void asaan_says(Check *c, const WCHAR *s)
{
    const WCHAR *w = wcsstr(s, L"\"warnings\":"), *p = s, *e; WCHAR f[PATHS], m[250], h[200]; if (!w) w = s + lstrlenW(s);
    while ((p = wcsstr(p, L"{\"file\":\"")) && p < w) { int l, a, el, b, n; e = wcsstr(p + 9, L"{\"file\":\""); if (!e || e > w) e = w; l = json_num(p, e, L"\"line\":"); a = json_num(p, e, L"\"column\":"); el = json_num(p, e, L"\"endLine\":"); b = json_num(p, e, L"\"endColumn\":"); json_str(p, e, L"\"file\":\"", f, PATHS); for (n = 0; f[n]; n++) if (f[n] == '/') f[n] = '\\';
        n = json_str(p, e, L"\"message\":\"", m, 250); if (n && n < 200 && json_str(p, e, L"\"help\":\"", h, 200)) n += _snwprintf(m + n, 249 - n, L". %.*s", 240 - n, h); if (n < 0 || n > 249) n = 249; m[n < 249 ? n : 249] = 0; if (l > 0 && !lstrcmpiW(leaf(f), leaf(c->path))) add_prob(c, l - 1, a - 1, el == l && b > a ? b - 1 : -1, m, lstrlenW(m)); p = e; }
}
static int helper(const WCHAR *name, const char *text, WCHAR *out) { WCHAR d[PATHS]; if (!join(d, dataDir, L"tmp")) return 0; CreateDirectoryW(d, 0); return join(out, d, name) && put_file(out, (BYTE *)text, lstrlenA(text)); }
static DWORD WINAPI check_thread1(void *arg)
{
    static const char ts[] = "const m = require('module');\nif (!m.stripTypeScriptTypes) process.exit(0);\nprocess.removeAllListeners('warning');\ntry { m.stripTypeScriptTypes(require('fs').readFileSync(process.argv[2], 'utf8'), { mode: 'transform' }); }\ncatch (e) { if (e.code === 'ERR_INVALID_TYPESCRIPT_SYNTAX') console.log(e.stack); }\n";
    static const char py[] = "import sys, warnings\nwarnings.simplefilter('ignore')\ntry:\n    compile(open(sys.argv[1], 'rb').read(), 'file', 'exec', dont_inherit=True)\nexcept SyntaxError as e:\n    print('%d:%d:%s' % (e.lineno or 1, e.offset or 0, e.msg))\nexcept ValueError as e:\n    print('1:0:%s' % e)\n";
    static const WCHAR *exes[] = { 0, 0, L"php.exe", L"node.exe", L"node.exe", L"python.exe", L"gofmt.exe", L"asaan.exe" };
    Check *c = arg; WCHAR exe[PATHS], f[PATHS], s[PATHS], a[3 * PATHS], dir[PATHS]; Ran r; int own = 0; *f = 0;
    if (c->how == HOW_JSON) check_json(c);
    else if (!(c->how == HOW_ASAAN ? find_asaan(exe) : on_path(exes[c->how], exe))) c->none = 1;
    else {
        if (c->how == HOW_ASAAN) { lstrcpyW(f, c->path); folder_of(f, dir); own = 1; } else { if (!temp_file(f, c->ext) || !put_text(f, c->t, c->n)) goto out; join(dir, dataDir, L"tmp"); } *a = 0;
        if (c->how == HOW_PHP) _snwprintf(a, 3 * PATHS, L"-n -d short_open_tag=0 -d display_errors=1 -d log_errors=0 -d html_errors=0 -l \"%s\"", f);
        else if (c->how == HOW_NODE) _snwprintf(a, 3 * PATHS, L"--check \"%s\"", f); else if (c->how == HOW_TS && helper(L"check.cjs", ts, s)) _snwprintf(a, 3 * PATHS, L"\"%s\" \"%s\"", s, f);
        else if (c->how == HOW_PY && helper(L"check.py", py, s)) _snwprintf(a, 3 * PATHS, L"-I \"%s\" \"%s\"", s, f); else if (c->how == HOW_GO) lstrcpyW(a, L"-e"); else if (c->how == HOW_ASAAN) _snwprintf(a, 3 * PATHS, L"check --json \"%s\"", f);
        if (*a && run_quiet(exe, a, dir, c->how == HOW_GO ? f : 0, 10000, &r)) {
            if (c->how == HOW_PHP) php_says(c, r.out); else if (c->how == HOW_NODE) { if (r.code) node_says(c, r.err); } else if (c->how == HOW_TS) node_says(c, r.out); else if (c->how == HOW_GO) lines_say(c, r.err, L"<standard input>:"); else if (c->how == HOW_ASAAN) asaan_says(c, r.out ? r.out : L"");
            else { if (r.err && wcsstr(r.err, L"Python was not found")) c->none = 1; else lines_say(c, r.out, L""); }      /* Windows has a python.exe that only opens the Store */
            free_ran(&r);
        }
        if (!own) DeleteFileW(f);
    }
out: if (!PostMessageW(wnd, WM_CHECK, 0, (LPARAM)c)) { free(c->prob); free(c->t); free(c); } return 0;
}
static int check_how(Doc *d)
{
    const WCHAR *x = d->path ? wcsrchr(leaf(d->path), '.') : 0; if (!chkOn || d->view || d->nL > 30000) return 0; if (!x) x = L"";
    if (d->lang == L_JSON) return lstrcmpiW(x, L".json5") && lstrcmpiW(x, L".geojsonl") ? HOW_JSON : 0; if (d->lang == L_PHP) return HOW_PHP; if (d->lang == L_JS) return !d->path || !lstrcmpiW(x, L".js") || !lstrcmpiW(x, L".mjs") || !lstrcmpiW(x, L".cjs") ? HOW_NODE : 0;
    if (d->lang == L_TS) return lstrcmpiW(x, L".tsx") ? HOW_TS : 0; if (d->lang == L_PY) return HOW_PY; if (d->lang == L_ASAAN) return d->path && !dirty(d) ? HOW_ASAAN : 0; return !lstrcmpW(langs[d->lang].name, L"Go") ? HOW_GO : 0;
}
static int is_module(Doc *d)                    /* import and export only work in a module */
{
    WCHAR p[PATHS]; int i; const WCHAR *x = d->path ? wcsrchr(leaf(d->path), '.') : 0; if (x && !lstrcmpiW(x, L".mjs")) return 1; if (x && !lstrcmpiW(x, L".cjs")) return 0;
    for (i = 0; i < d->nL; i++) { Line *l = d->L + i; if ((at_text(l->t, l->n, 0, L"import") && l->n > 6 && wcschr(L" {*\"'", l->t[6])) || (at_text(l->t, l->n, 0, L"export") && l->n > 6 && wcschr(L" {*", l->t[6]))) return 1; }
    return d->path && find_up(d->path, L"package.json", p) && (file_has(p, L"\"type\": \"module\"") || file_has(p, L"\"type\":\"module\""));
}
static void drop_problems(Doc *d) { int i; for (i = 0; i < nZones; i++) if (zones[i].id == Z_TEXT) zones[i].tip = 0; if (hot.id == Z_TEXT) { hot.tip = 0; tipOn = 0; } free(d->prob); d->prob = 0; d->nProb = 0; }
static int check_wanted(Doc *d) { return d && d->chkVer != d->ver + 1 && (check_how(d) || d->nProb); }
static void check_start(void)                   /* a moment after the last change */
{
    Check *c; Doc *d = D; const WCHAR *x; int how; if (!d || checking || !check_wanted(d)) return; how = check_how(d); if (!how) { if (d->lang == L_ASAAN && chkOn) return; drop_problems(d); redraw(); return; }
    if (!(c = calloc(1, sizeof *c))) return; c->d = d; c->ver = d->ver; c->lang = d->lang; c->how = how; if (d->path) lstrcpynW(c->path, d->path, PATHS); d->chkVer = d->ver + 1; x = d->path ? wcsrchr(leaf(d->path), '.') : 0;
    lstrcpynW(c->ext, how == HOW_NODE ? is_module(d) ? L".mjs" : L".cjs" : how == HOW_TS ? L".ts" : x ? x : L"", 8); c->t = get_text(d, pos(0, 0), pos(d->nL - 1, d->L[d->nL - 1].n), &c->n); checking = 1; start_work(check_thread1, c, 1);
}
static void check_done(Check *c)
{
    Doc *d = c->d; checking = 0; if (doc_index(d) >= 0 && d->ver == c->ver && d->lang == c->lang && !lstrcmpW(d->path ? d->path : L"", c->path)) { int had = d->nProb; drop_problems(d); d->prob = c->prob; d->nProb = c->nProb; c->prob = 0; if (had || d->nProb) redraw(); }
    if (c->none) lacks[c->how] = L"none"; free(c->prob); free(c->t); free(c); if (check_wanted(D)) SetTimer(wnd, T_CHECK, 300, 0);
}
static void next_problem(int dir)
{
    int i, best = -1; Pos p = D->cur[0].p; for (i = 0; i < D->nProb; i++) if (cmp(pos(D->prob[i].l, D->prob[i].c < 0 ? indent_of(within(D->prob[i].l, 0, D->nL - 1)) : D->prob[i].c), p) > 0) { best = i; break; } if (best < 0) best = 0;
    if (!D->nProb) { int how = check_how(D); say(how && lacks[how] ? L"%s can't be checked: its program was not found on this PC." : how ? L"No problems found." : chkOn ? L"%s files are not checked." : L"Checking is off. Turn it on in Settings > Editor.", langs[D->lang].name); return; }
    { Prob *q = D->prob + best; int l = within(q->l, 0, D->nL - 1); go_line(l, q->c < 0 ? indent_of(l) : q->c, 0); say(L"%s", q->s); }
}
