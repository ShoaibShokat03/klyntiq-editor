/* Go to Symbol: the functions, classes and headings of the open file. Included by main.c.
   It reads the text line by line with the same colouring as the editor, so words in comments and strings do not count. */

typedef struct { WCHAR name[90]; const WCHAR *kind; int line; } Symbol;
static Symbol *syms; static int nSyms, capSyms; static Doc *symDoc; static unsigned symVer; static int symLang;

static int is_lang(int l, const WCHAR *list) { const WCHAR *n = langs[l].name, *p = list; int k = lstrlenW(n); while ((p = wcsstr(p, n))) { if (p > list && p[-1] == '|' && p[k] == '|') return 1; p += k; } return 0; }
static int kept(int k) { return k != K_STR && k != K_REM; }
static void add_symbol(int line, const WCHAR *t, int n, const WCHAR *kind)
{
    Symbol *s; while (n && (*t == ' ' || *t == '\t')) { t++; n--; } while (n && (t[n - 1] == ' ' || t[n - 1] == '\t')) n--; if (n < 1 || nSyms >= 20000) return;
    syms = grow(syms, nSyms + 1, &capSyms, sizeof *syms); s = syms + nSyms++; if (n > 89) n = 89; memcpy(s->name, t, n * 2); s->name[n] = 0; s->kind = kind; s->line = line;
}

/* "fn name", "class Name", "resource "a" "b"" */
static int by_keyword(Doc *d, int line, const WCHAR *t, int n, int cLike, int sql)
{
    static const struct { const WCHAR *w, *kind; } defs[] = { { L"function", L"function" }, { L"def", L"function" }, { L"fn", L"function" }, { L"func", L"function" }, { L"fun", L"function" }, { L"sub", L"function" }, { L"defp", L"function" }, { L"defmacro", L"macro" }, { L"modifier", L"modifier" }, { L"procedure", L"procedure" }, { L"trigger", L"trigger" },
        { L"class", L"class" }, { L"struct", L"struct" }, { L"interface", L"interface" }, { L"enum", L"enum" }, { L"union", L"union" }, { L"trait", L"trait" }, { L"impl", L"impl" }, { L"type", L"type" }, { L"typealias", L"type" }, { L"newtype", L"type" }, { L"data", L"type" }, { L"record", L"record" }, { L"namespace", L"namespace" }, { L"module", L"module" }, { L"defmodule", L"module" }, { L"protocol", L"protocol" }, { L"extension", L"extension" }, { L"mixin", L"mixin" }, { L"object", L"object" }, { L"contract", L"contract" }, { L"library", L"library" },
        { L"message", L"message" }, { L"service", L"service" }, { L"rpc", L"rpc" }, { L"model", L"model" }, { L"input", L"input" }, { L"table", L"table" }, { L"view", L"view" }, { L"page", L"page" }, { L"api", L"api" }, { L"server", L"server" }, { L"resource", L"resource" }, { L"variable", L"variable" }, { L"output", L"output" }, { L"event", L"event" }, { 0, 0 } };
    int i = 0, a, b, e, k, words = 0;
    for (;;) {
        while (i < n && (t[i] == ' ' || t[i] == '\t')) i++; if (i >= n || !is_word(t[i]) || !kept(tint[i]) || ++words > 8) return 0;
        a = i; while (i < n && is_word(t[i])) i++;
        for (k = 0; defs[k].w; k++) if (lstrlenW(defs[k].w) == i - a && !(sql ? _wcsnicmp : wcsncmp)(defs[k].w, t + a, i - a)) break;
        if (defs[k].w && (sql ? words > 1 : tint[a] == K_WORD || tint[a] == K_FLOW) && !(!lstrcmpW(defs[k].w, L"object") && !is_lang(d->lang, L"|Kotlin|Scala|")) && !(!lstrcmpW(defs[k].w, L"data") && !is_lang(d->lang, L"|Haskell|Terraform|"))) break;
        if (i < n && t[i] == '(' && i - a == 3 && !wcsncmp(t + a, L"pub", 3)) { while (i < n && t[i] != ')') i++; i++; }      /* pub(crate) fn */
        if (sql && words == 1 && _wcsnicmp(t + a, L"create", 6) && _wcsnicmp(t + a, L"alter", 5)) return 0;
    }
    if (sql && !_wcsnicmp(t + a, L"table", 5) && _wcsnicmp(t, L"create", 6)) return 0;
    if (i < n && t[i] == '<') { int deep = 0; while (i < n) { deep += (t[i] == '<') - (t[i] == '>'); i++; if (!deep) break; } }      /* impl<T> */
    while (i < n && (t[i] == ' ' || t[i] == '*' || t[i] == '&' || t[i] == '\t')) i++;
    if (i < n && t[i] == '(' && !lstrcmpW(defs[k].w, L"func")) { while (i < n && t[i] != ')') i++; i++; while (i < n && t[i] == ' ') i++; }      /* Go: func (s *Server) Name */
    if (sql) for (;;) { static const WCHAR *skip[] = { L"if ", L"not ", L"exists " }; int q, hit = 0; for (q = 0; q < 3; q++) if (at_text(t, n, i, skip[q])) { i += lstrlenW(skip[q]); hit = 1; } if (!hit) break; }
    if (i >= n) return 0; b = i;
    if (t[i] == '"' || t[i] == '\'' || t[i] == '`' || t[i] == '[') { e = b; while (e < n && t[e] != '{' && t[e] != '(') e++; add_symbol(line, t + b, e - b, defs[k].kind); return 1; }
    if (!letter(t[i]) && t[i] != '$') return 0;
    while (i < n && (is_word(t[i]) || t[i] == '.' || t[i] == '?' || t[i] == '!' || (t[i] == ':' && i + 1 < n && (t[i + 1] == ':' || t[i - 1] == ':')) || (t[i] == '-' && i + 1 < n && letter(t[i + 1])))) i++;
    e = i; if (!lstrcmpW(defs[k].w, L"impl")) { while (e < n && t[e] != '{') e++; } while (i < n && t[i] == ' ') i++;
    if (cLike && *defs[k].kind != 'f' && i < n && t[i] != '{' && t[i] != ':' && t[i] != '<' && t[i] != '(' && !letter(t[i])) return 0;      /* struct point p; is no new type */
    if (is_lang(d->lang, L"|C|C++|Objective-C|") && i < n && t[i] != '{' && t[i] != ':' && t[i] != '/') return 0;
    if (!lstrcmpW(defs[k].w, L"type") && i < n && t[i] != '=' && t[i] != '{' && t[i] != '<' && t[i] != '@' && !letter(t[i])) return 0;
    add_symbol(line, t + b, e - b, defs[k].kind); return 1;
}

/* name = (a) => ...   name = function ...   name: function ...   name <- function ... */
static int by_value(int line, const WCHAR *t, int n)
{
    static const WCHAR *lead1[] = { L"export ", L"default ", L"const ", L"let ", L"var ", L"static ", L"async ", L"public ", L"private ", L"protected ", L"readonly ", L"local ", L"this.", L"exports.", L"module." }; int i = 0, a, e, k, hit; if (n > 5000) return 0;
    while (i < n && (t[i] == ' ' || t[i] == '\t')) i++;
    do { hit = 0; for (k = 0; k < 15; k++) if (i + lstrlenW(lead1[k]) < n && !wcsncmp(t + i, lead1[k], lstrlenW(lead1[k]))) { i += lstrlenW(lead1[k]); while (i < n && t[i] == ' ') i++; hit = 1; } } while (hit);
    a = i; if (i >= n || (!letter(t[i]) && t[i] != '$') || !kept(tint[i])) return 0; while (i < n && (is_word(t[i]) || t[i] == '.')) i++; e = i;
    while (i < n && t[i] == ' ') i++; if (i + 2 >= n) return 0;
    if (t[i] == ':' ) { for (k = i + 1; k < n && t[k] == ' '; k++) ; if (!(k + 8 <= n && !wcsncmp(t + k, L"function", 8)) && t[k] != '(' && !(k + 6 < n && !wcsncmp(t + k, L"async ", 6))) { while (k < n && !(t[k] == '=' && t[k + 1 < n ? k + 1 : k] != '>')) k++; if (k >= n) return 0; } i = k - (t[k] != '='); }
    else if (t[i] == '<' && t[i + 1] == '-') i++; else if (t[i] != '=' || t[i + 1] == '=') return 0;
    i++; while (i < n && t[i] == ' ') i++; if (i + 6 < n && !wcsncmp(t + i, L"async ", 6)) i += 6;
    if (i + 8 <= n && !wcsncmp(t + i, L"function", 8) && (i + 8 == n || !is_word(t[i + 8]))) { add_symbol(line, t + a, e - a, L"function"); return 1; }
    if (i < n && t[i] == '(') { int deep = 0; for (; i < n; i++) { deep += (t[i] == '(') - (t[i] == ')'); if (!deep) break; } i++; for (; i + 1 < n && t[i] != ';' && t[i] != ',' && t[i] != '('; i++) if (t[i] == '=' && t[i + 1] == '>') { add_symbol(line, t + a, e - a, L"function"); return 1; } return 0; }
    if (i < n && letter(t[i])) { while (i < n && is_word(t[i])) i++; while (i < n && t[i] == ' ') i++; if (i + 1 < n && t[i] == '=' && t[i + 1] == '>') { add_symbol(line, t + a, e - a, L"function"); return 1; } }
    return 0;
}

/* int name(int a) {      name(a) {      Type::name() : x(1) { */
static int by_shape(Doc *d, int line, const WCHAR *t, int n, int sameLine)
{
    int i, a, e, l, deep = 0, closed = 0, colon = 0, c, w; if (n > 5000) return 0;
    for (i = 0; i < n && !(t[i] == '(' && tint[i] == K_TEXT); i++) if (!kept(tint[i]) || (!is_word(t[i]) && !wcschr(L" \t*&<>[]:,.?~@#", t[i]))) return 0;
    if (i >= n) return 0; e = i; while (e && t[e - 1] == ' ') e--; a = e; while (a && is_word(t[a - 1])) a--; if (a == e || (!letter(t[a]) && t[a] != '$') || tint[a] == K_FLOW) return 0;
    if (tint[a] == K_WORD && wcsncmp(t + a, L"constructor", 11) && !(e - a == 3 && (t[a] == 'g' || t[a] == 's'))) return 0;
    for (w = 0; w < a;) if (is_word(t[w])) { int b = w; while (w < a && is_word(t[w])) w++; if (tint[b] == K_FLOW || (w - b == 3 && !wcsncmp(t + b, L"new", 3))) return 0; } else w++;
    while (a > 1 && ((t[a - 1] == ':' && t[a - 2] == ':') || t[a - 1] == '~')) { a -= t[a - 1] == '~' ? 1 : 2; while (a && is_word(t[a - 1])) a--; }
    for (l = line; l < d->nL && l < line + 30; l++, i = 0) for (t = d->L[l].t, n = d->L[l].n; i < n; i++) {
        c = t[i]; if (c == '/' && i + 1 < n && t[i + 1] == '/') break; if (c == '/' && i + 1 < n && t[i + 1] == '*') { for (i += 2; i + 1 < n && !(t[i] == '*' && t[i + 1] == '/'); i++) ; i++; continue; }
        if (!closed) { if (c == '(') deep++; else if (c == ')' && !--deep) { closed = 1; if (sameLine) { int k = i; while (k < n && t[k] != '{') k++; if (k == n) return 0; } } continue; }
        if (c == '{' || (c == '=' && i + 1 < n && t[i + 1] == '>')) { t = d->L[line].t; add_symbol(line, t + a, e - a, L"function"); return 1; }
        if (c == ':' || at_text(t, n, i, L"throws ")) colon = 1; if (c == ';' || c == '}' || c == '=' || c == '+' || c == '|' || c == '.' || (c == '&' && i + 1 < n && t[i + 1] == '&') || (!colon && (c == ',' || c == '(' || c == ')' || c == ']' || c == '?' || c == '"'))) return 0;
    }
    return 0;
}

static void read_symbols(Doc *d)
{
    int l, i, k, mode = langs[d->lang].mode, js = is_lang(d->lang, L"|JavaScript|TypeScript|HTML|PHP|"), cLike = is_lang(d->lang, L"|C|C++|C#|Java|Dart|Objective-C|Groovy|Shell|"), sql = is_lang(d->lang, L"|SQL|"), lua = is_lang(d->lang, L"|Lua|R|"), make = is_lang(d->lang, L"|Makefile|"), docker = is_lang(d->lang, L"|Dockerfile|"), hs = is_lang(d->lang, L"|Haskell|"), c = is_lang(d->lang, L"|C|C++|Objective-C|"), bat = is_lang(d->lang, L"|Batch|"), yaml = is_lang(d->lang, L"|YAML|");
    if (symDoc == d && symVer == d->ver && symLang == d->lang) return; symDoc = d; symVer = d->ver; symLang = d->lang; nSyms = 0; d->stOk = d->stOk > 1 && d->nL < 30000 ? d->stOk : 1;
    for (l = 0; l < d->nL; l++) {
        const WCHAR *t; int n; if (!line_tint(d, l)) continue; t = d->L[l].t; n = d->L[l].n; for (i = 0; i < n && (t[i] == ' ' || t[i] == '\t'); i++) ; if (i == n) continue;
        if (mode == M_MARK) { for (k = 0; k < n && t[k] == '#'; k++) ; if (k && k < 7 && k < n && t[k] == ' ' && tint[0] == K_HEAD) { static const WCHAR *h[] = { L"heading 1", L"heading 2", L"heading 3", L"heading 4", L"heading 5", L"heading 6" }; add_symbol(l, t + k, n - k, h[k - 1]); } continue; }
        if (mode == M_CSS) { for (k = i; k < n && t[k] != '{'; k++) ; if (k < n && k > i && kept(tint[i]) && kept(tint[k])) add_symbol(l, t + i, k - i, t[i] == '@' ? L"rule" : L"selector"); continue; }
        if (mode == M_JSON) { if (t[i] == '"' && lead(d, l) <= d->tab && lead(d, l) > 0) { for (k = i + 1; k < n && t[k] != '"'; k++) ; if (k + 1 < n && t[k + 1] == ':') add_symbol(l, t + i + 1, k - i - 1, L"key"); } continue; }
        if (mode == M_KEY) { if (t[i] == '[' && !yaml) { for (k = i; k < n && t[k] != ']'; k++) ; add_symbol(l, t + i + 1, k - i - 1, L"section"); } else if (yaml && !i && is_word(*t)) { for (k = 0; k < n && t[k] != ':'; k++) ; if (k < n) add_symbol(l, t, k, L"key"); } continue; }
        if (bat) { if (t[i] == ':' && i + 1 < n && t[i + 1] != ':') add_symbol(l, t + i + 1, n - i - 1, L"label"); continue; }
        if (make) { for (k = 0; k < n && t[k] != ':' && t[k] != '=' && t[k] != '#'; k++) ; if (!i && *t != '.' && k < n && t[k] == ':' && (k + 1 == n || t[k + 1] != '=')) add_symbol(l, t, k, L"target"); continue; }
        if (docker) { if (at_text(t, n, i, L"FROM ")) add_symbol(l, t + i, n - i, L"stage"); continue; }
        if (mode != M_CODE && mode != M_HTML) continue;
        if (hs && !i && letter(*t)) { for (k = 0; k < n && is_word(t[k]); k++) ; if (k + 3 < n && t[k] == ' ' && t[k + 1] == ':' && t[k + 2] == ':') { add_symbol(l, t, k, L"function"); continue; } }
        if (c && !i && *t == '}' && n > 3) { for (k = 1; k < n && t[k] == ' '; k++) ; i = k; while (k < n && is_word(t[k])) k++; if (k > i && k < n && t[k] == ';') { add_symbol(l, t + i, k - i, L"type"); continue; } }
        if (by_keyword(d, l, t, n, cLike, sql)) continue;
        if ((js || lua) && by_value(l, t, n)) continue;
        if (((js && d->lang != L_PHP) || cLike) && by_shape(d, l, t, n, js)) continue;
        if (mode == M_HTML) for (k = i; k + 4 < n; k++) if (t[k] == 'i' && t[k + 1] == 'd' && t[k + 2] == '=' && (t[k + 3] == '"' || t[k + 3] == '\'') && k && t[k - 1] == ' ' && tint[k] == K_ATTR) { int e = k + 4; while (e < n && t[e] != t[k + 3]) e++; add_symbol(l, t + k + 4, e - k - 4, L"id"); }
    }
}
