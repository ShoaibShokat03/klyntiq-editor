/* Markdown: the page for the preview and the browser, and the keys that help while writing. Included by main.c.
   md_page() runs in the threads of the web server. It uses nothing that changes, except the word table of lex(), which the window fills first (WM_WORDS). */

enum { WM_WORDS = WM_APP + 26, MD_MAX = 3000000 };
static int is_md(const WCHAR *p) { const WCHAR *e = p ? wcsrchr(leaf(p), '.') : 0; return e && list_has(L"md markdown mdown mkd", e + 1, lstrlenW(e + 1), 1); }

typedef struct { const WCHAR *t; int n, no; } ML;                       /* a line: its text, length and number in the file */
typedef struct { const WCHAR *key, *url, *title; int nKey, nUrl, nTitle; } MdLink;
typedef struct { Out o; MdLink *links; int nLinks, capLinks; } Md;

static void md_put(Out *o, const WCHAR *s) { put(o, s, -1); }
static void md_safe(Out *o, const WCHAR *t, int n)                     /* text as it is, also good inside "..." */
{
    int i, s = 0; for (i = 0; i <= n; i++) { const WCHAR *r = i == n ? 0 : t[i] == '<' ? L"&lt;" : t[i] == '>' ? L"&gt;" : t[i] == '&' ? L"&amp;" : t[i] == '"' ? L"&quot;" : 0; if (r || i == n) { if (i > s) put(o, t + s, i - s); if (r) md_put(o, r); s = i + 1; } }
}
static int md_blank(const ML *l) { int i; for (i = 0; i < l->n; i++) if (l->t[i] != ' ' && l->t[i] != '\t') return 0; return 1; }
static int md_indent(const ML *l) { int i = 0; while (i < l->n && l->t[i] == ' ') i++; return i; }
static int md_punct(WCHAR c) { return c > ' ' && c < 0x7F && !(c >= '0' && c <= '9') && !(c >= 'a' && c <= 'z') && !(c >= 'A' && c <= 'Z'); }
static int md_space(WCHAR c) { return !c || c == ' ' || c == '\t' || c == '\n' || c == 0xA0; }
static int md_entity(const WCHAR *t, int n)                             /* &amp; or &#39; : its length */
{
    int i = 1; if (n < 3 || *t != '&') return 0; if (t[1] == '#') i = 2; while (i < n && i < 32 && ((t[i] >= '0' && t[i] <= '9') || (t[i] >= 'a' && t[i] <= 'z') || (t[i] >= 'A' && t[i] <= 'Z'))) i++; return i > (t[1] == '#' ? 2 : 1) && i < n && t[i] == ';' ? i + 1 : 0;
}

/* ---------- inside a paragraph ---------- */
typedef struct { int at, n, left, open, close; WCHAR c; char pre[16], post[16]; int nPre, nPost; } MdMark;      /* a run of * _ or ~ and the tags it became */
static void md_inline(Md *m, Out *o, const WCHAR *t, int n, int deep);

static int md_tag(const WCHAR *t, int n)                                /* the length of <b class="x">, </b> or a comment, or 0 */
{
    int i = 1; if (n < 3 || *t != '<') return 0; if (n > 6 && !wcsncmp(t, L"<!--", 4)) { for (i = 4; i + 2 < n; i++) if (t[i] == '-' && t[i + 1] == '-' && t[i + 2] == '>') return i + 3; return 0; }
    if (t[i] == '/') i++; if (i >= n || !((t[i] >= 'a' && t[i] <= 'z') || (t[i] >= 'A' && t[i] <= 'Z'))) return 0; while (i < n && (is_word(t[i]) || t[i] == '-')) i++; if (i < n && !md_space(t[i]) && t[i] != '>' && t[i] != '/') return 0;
    for (; i < n && i < 4000; i++) { if (t[i] == '>') return i + 1; if (t[i] == '<') return 0; if (t[i] == '"' || t[i] == '\'') { WCHAR q = t[i++]; while (i < n && t[i] != q) i++; } } return 0;
}
static int md_bracket(const WCHAR *t, int n, int i)                     /* the ] that belongs to the [ at i, or -1 */
{
    int deep = 0, end = i + 4000 < n ? i + 4000 : n; for (; i < end; i++) {
        if (t[i] == '\\') { i++; continue; } if (t[i] == '`') { int k = 0, j, r; while (i + k < end && t[i + k] == '`') k++; for (j = i + k; j < end; j += r ? r : 1) { for (r = 0; j + r < end && t[j + r] == '`'; r++) ; if (r == k) break; } i = j < end ? j + k - 1 : i + k - 1; continue; }
        if (t[i] == '[') deep++; else if (t[i] == ']' && !--deep) return i;
    } return -1;
}
static const MdLink *md_find(Md *m, const WCHAR *k, int n)
{
    int i; while (n && md_space(*k)) { k++; n--; } while (n && md_space(k[n - 1])) n--; if (!n) return 0; for (i = 0; i < m->nLinks; i++) if (m->links[i].nKey == n && !_wcsnicmp(m->links[i].key, k, n)) return m->links + i; return 0;
}
static int md_target(const WCHAR *t, int n, int i, MdLink *l)           /* url "title" from i on; gives the place after it */
{
    int s, deep = 0; memset(l, 0, sizeof *l); while (i < n && md_space(t[i])) i++;
    if (i < n && t[i] == '<') { s = ++i; while (i < n && t[i] != '>' && t[i] != '\n') i++; if (i >= n || t[i] != '>') return -1; l->url = t + s; l->nUrl = i++ - s; }
    else { s = i; while (i < n && t[i] > ' ') { if (t[i] == '\\' && i + 1 < n) i++; else if (t[i] == '(') deep++; else if (t[i] == ')' && --deep < 0) break; i++; } l->url = t + s; l->nUrl = i - s; }
    s = i; while (i < n && md_space(t[i])) i++;
    if (i < n && i > s && (t[i] == '"' || t[i] == '\'' || t[i] == '(')) { WCHAR q = t[i] == '(' ? ')' : t[i]; int k = ++i; while (i < n && t[i] != q) i += t[i] == '\\' ? 2 : 1; if (i >= n) return s; l->title = t + k; l->nTitle = i++ - k; while (i < n && (t[i] == ' ' || t[i] == '\t')) i++; }
    return i;
}
static void md_url(Out *o, const WCHAR *u, int n) { int i; for (i = 0; i < n; i++) { if (u[i] == '\\' && i + 1 < n && md_punct(u[i + 1])) i++; if (u[i] == ' ') md_put(o, L"%20"); else if (md_entity(u + i, n - i)) put(o, u + i, 1); else md_safe(o, u + i, 1); } }
static int md_far(const WCHAR *u, int n) { return (n > 7 && !_wcsnicmp(u, L"http://", 7)) || (n > 8 && !_wcsnicmp(u, L"https://", 8)); }
static void md_link(Md *m, Out *o, const MdLink *l, const WCHAR *t, int n, int image, int deep)
{
    int i; if (image) { md_put(o, L"<img src=\""); md_url(o, l->url, l->nUrl); md_put(o, L"\" alt=\""); for (i = 0; i < n; i++) if (!wcschr(L"*_`[]!", t[i])) md_safe(o, t + i, 1); md_put(o, L"\""); } else { md_put(o, L"<a href=\""); md_url(o, l->url, l->nUrl); md_put(o, md_far(l->url, l->nUrl) ? L"\" target=\"_blank\" rel=\"noopener noreferrer\"" : L"\""); }
    if (l->nTitle) { md_put(o, L" title=\""); md_safe(o, l->title, l->nTitle); md_put(o, L"\""); } md_put(o, L">"); if (!image) { md_inline(m, o, t, n, deep + 1); md_put(o, L"</a>"); }
}
static void md_plain_url(Out *o, const WCHAR *u, int n, const WCHAR *before) { md_put(o, L"<a href=\""); md_put(o, before); md_safe(o, u, n); md_put(o, *before == 'm' ? L"\">" : L"\" target=\"_blank\" rel=\"noopener noreferrer\">"); md_safe(o, u, n); md_put(o, L"</a>"); }

static void md_inline(Md *m, Out *o, const WCHAR *t, int n, int deep)
{
    Out b; MdMark *k = 0; int nk = 0, cap = 0, i = 0, j, e, s; MdLink l; memset(&b, 0, sizeof b); if (n <= 0) return; if (deep > 12) { md_safe(o, t, n); return; }
    while (i < n) {
        WCHAR c = t[i];
        if (c == '\\' && i + 1 < n) { if (t[i + 1] == '\n') { md_put(&b, L"<br>\n"); i += 2; continue; } if (md_punct(t[i + 1])) { md_safe(&b, t + i + 1, 1); i += 2; continue; } }
        if (c == '`') {
            int w = 0, r; while (i + w < n && t[i + w] == '`') w++; for (j = i + w; j < n && j < i + 20000; j += r ? r : 1) { for (r = 0; j + r < n && t[j + r] == '`'; r++) ; if (r == w) break; }
            if (j < n && j < i + 20000) { s = i + w; e = j; if (e - s > 2 && t[s] == ' ' && t[e - 1] == ' ') { s++; e--; } md_put(&b, L"<code>"); md_safe(&b, t + s, e - s); md_put(&b, L"</code>"); i = j + w; } else { put(&b, t + i, w); i += w; } continue;
        }
        if (c == '[' || (c == '!' && i + 1 < n && t[i + 1] == '[')) {
            int image = c == '!', a = i + image; if ((e = md_bracket(t, n, a)) > 0) {
                const MdLink *f = 0; int end = 0; s = a + 1; if (e + 1 < n && t[e + 1] == '(' && (end = md_target(t, n, e + 2, &l)) > 0 && end < n && t[end] == ')') { f = &l; end++; }
                else if (e + 1 < n && t[e + 1] == '[' && (j = md_bracket(t, n, e + 1)) > 0) { f = j > e + 2 ? md_find(m, t + e + 2, j - e - 2) : md_find(m, t + s, e - s); end = j + 1; } else if ((f = md_find(m, t + s, e - s))) end = e + 1;
                if (f) { md_link(m, &b, f, t + s, e - s, image, deep); i = end; continue; }
            } if (image) { md_put(&b, L"!"); i++; } md_put(&b, L"["); i++; continue;
        }
        if (c == '<') {
            for (e = i + 1; e < n && t[e] > ' ' && t[e] != '>' && t[e] != '<'; e++) ; if (e < n && t[e] == '>') { if (md_far(t + i + 1, e - i - 1)) { md_plain_url(&b, t + i + 1, e - i - 1, L""); i = e + 1; continue; } for (j = i + 1; j < e && t[j] != '@'; j++) ; if (j < e && j > i + 1 && !wcschr(L"/!", t[i + 1])) { md_plain_url(&b, t + i + 1, e - i - 1, L"mailto:"); i = e + 1; continue; } }
            if ((e = md_tag(t + i, n - i))) { put(&b, t + i, e); i += e; continue; } md_put(&b, L"&lt;"); i++; continue;
        }
        if (c == '&') { if ((e = md_entity(t + i, n - i))) { put(&b, t + i, e); i += e; } else { md_put(&b, L"&amp;"); i++; } continue; }
        if (c == 'h' && (!i || !is_word(t[i - 1])) && md_far(t + i, n - i)) {
            for (e = i; e < n && t[e] > ' ' && t[e] != '<' && t[e] != '"' && t[e] != '`'; e++) ; while (e > i && wcschr(L".,;:!?'*_~", t[e - 1])) e--; if (t[e - 1] == ')') { int up = 0; for (j = i; j < e; j++) up += t[j] == '(' ? 1 : t[j] == ')' ? -1 : 0; while (up++ < 0 && t[e - 1] == ')') e--; }
            md_plain_url(&b, t + i, e - i, L""); i = e; continue;
        }
        if (c == '*' || c == '_' || c == '~') {
            int w = 1, before, after, left, right; MdMark *q; WCHAR p, x; while (i + w < n && t[i + w] == c) w++; if (c == '~' && w > 2) { put(&b, t + i, w); i += w; continue; }
            p = i ? t[i - 1] : 0; x = i + w < n ? t[i + w] : 0; before = md_punct(p); after = md_punct(x); left = !md_space(x) && (!after || md_space(p) || before); right = !md_space(p) && (!before || md_space(x) || after);
            k = grow(k, nk + 1, &cap, sizeof *k); q = k + nk++; memset(q, 0, sizeof *q); q->at = b.n; q->n = q->left = w; q->c = c; q->open = c == '_' ? left && (!right || before) : left; q->close = c == '_' ? right && (!left || after) : right; i += w; continue;
        }
        if (c == '\n') { for (s = 0; b.n && b.t[b.n - 1] == ' '; s++) b.n--; if (b.t) b.t[b.n] = 0; md_put(&b, s > 1 ? L"<br>\n" : L"\n"); for (i++; i < n && t[i] == ' '; i++) ; continue; }
        for (s = i++; i < n && !wcschr(L"\\`[!<&h*_~\n", t[i]); i++) ; md_safe(&b, t + s, i - s);
    }
    for (i = 0; i < nk; i++) if (k[i].close) while (k[i].left) {                                       /* pairs, the inner ones first */
        int w; for (j = i - 1; j >= 0 && j > i - 200; j--) if (k[j].c == k[i].c && k[j].open && k[j].left && !((k[j].close || k[i].open) && (k[j].n + k[i].n) % 3 == 0 && (k[j].n % 3 || k[i].n % 3)) && (k[i].c != '~' || k[j].n == k[i].n)) break;
        if (j < 0 || j <= i - 200) break; w = k[i].c == '~' ? k[i].left : k[i].left > 1 && k[j].left > 1 ? 2 : 1; if (k[i].nPre == 16 || k[j].nPost == 16) break;
        k[i].pre[k[i].nPre++] = k[j].post[k[j].nPost++] = k[i].c == '~' ? 'd' : w == 2 ? 's' : 'e'; k[i].left -= w; k[j].left -= w; for (e = j + 1; e < i; e++) k[e].open = 0;
    }
    for (i = s = 0; i < nk; i++) {
        MdMark *q = k + i; put(o, b.t + s, q->at - s); s = q->at; for (j = 0; j < q->nPre; j++) md_put(o, q->pre[j] == 'd' ? L"</del>" : q->pre[j] == 's' ? L"</strong>" : L"</em>");
        for (j = 0; j < q->left; j++) put(o, &q->c, 1); for (j = q->nPost - 1; j >= 0; j--) md_put(o, q->post[j] == 'd' ? L"<del>" : q->post[j] == 's' ? L"<strong>" : L"<em>");
    }
    if (b.n > s) put(o, b.t + s, b.n - s); free(b.t); free(k);
}

/* ---------- blocks ---------- */
static int md_rule(const ML *l) { int i, n = 0; WCHAR c = 0; for (i = 0; i < l->n; i++) { if (l->t[i] == ' ') continue; if (!c && wcschr(L"-*_", l->t[i])) c = l->t[i]; if (!c || l->t[i] != c) return 0; n++; } return n > 2 && md_indent(l) < 4; }
static int md_fence(const ML *l, WCHAR *c) { int i = md_indent(l), n = 0, k; if (i > 3 || i >= l->n || (l->t[i] != '`' && l->t[i] != '~')) return 0; *c = l->t[i]; while (i + n < l->n && l->t[i + n] == *c) n++; if (n < 3) return 0; if (*c == '`') for (k = i + n; k < l->n; k++) if (l->t[k] == '`') return 0; return n; }
static int md_head(const ML *l) { int i = md_indent(l), n = 0; if (i > 3) return 0; while (i + n < l->n && l->t[i + n] == '#') n++; return n && n < 7 && (i + n == l->n || l->t[i + n] == ' ') ? n : 0; }
static int md_item(const ML *l, WCHAR *c, int *number)                  /* "- ", "* ", "1. ": where the text of the item starts, or 0 */
{
    int i = md_indent(l), s = i, k; if (i > 3 || i >= l->n) return 0; if (l->t[i] == '-' || l->t[i] == '*' || l->t[i] == '+') { *c = l->t[i++]; *number = -1; if (md_rule(l)) return 0; }
    else { *number = 0; while (i < l->n && i < s + 9 && l->t[i] >= '0' && l->t[i] <= '9') *number = *number * 10 + l->t[i++] - '0'; if (i == s || i >= l->n || (l->t[i] != '.' && l->t[i] != ')')) return 0; *c = l->t[i++]; }
    if (i == l->n) return i + 1; if (l->t[i] != ' ') return 0; for (k = i; k < l->n && l->t[k] == ' '; k++) ; return k == l->n || k - i > 4 ? i + 1 : k;
}
static int md_cells(const WCHAR *t, int n, int *at, int max)            /* the cells of a table row, from and to */
{
    int i = 0, k = 0, s; while (n && md_space(t[n - 1])) n--; while (i < n && t[i] == ' ') i++; if (i < n && t[i] == '|') i++; if (n > i && t[n - 1] == '|' && !(n > 1 && t[n - 2] == '\\')) n--;
    for (s = i; i <= n && k < max; i++) { if (i < n && t[i] == '\\') { i++; continue; } if (i >= n || t[i] == '|') { int a = s, b = i < n ? i : n; while (a < b && t[a] == ' ') a++; while (b > a && t[b - 1] == ' ') b--; at[k * 2] = a; at[k++ * 2 + 1] = b; s = i + 1; } }
    return k;
}
static int md_table(const ML *l, int n, int *side)                      /* the number of columns when a table starts here */
{
    int a[128], b[128], i, k, bar = 0; if (n < 2 || md_indent(l) > 3 || md_indent(l + 1) > 3) return 0; for (i = 0; i < l->n; i++) bar |= l->t[i] == '|'; if (!bar) return 0; for (i = 0; i < l[1].n; i++) if (!wcschr(L"|-: ", l[1].t[i])) return 0;
    k = md_cells(l[1].t, l[1].n, b, 64); if (md_cells(l->t, l->n, a, 64) != k) return 0;
    for (i = 0; i < k; i++) { const WCHAR *t = l[1].t + b[i * 2]; int w = b[i * 2 + 1] - b[i * 2], left, right, j; if (w < 1) return 0; left = t[0] == ':'; right = t[w - 1] == ':' && w > 1; if (w - left - right < 1) return 0; for (j = left; j < w - right; j++) if (t[j] != '-') return 0; side[i] = left && right ? 2 : right ? 3 : left ? 1 : 0; } return k;
}
static int md_html(const ML *l)                                         /* 1: ends at an empty line, 2: at </script> and the like, 3: at --> */
{
    int i = md_indent(l), s; if (i > 3 || i >= l->n || l->t[i] != '<') return 0; if (at_text(l->t, l->n, i, L"<!--")) return 3; if (++i < l->n && l->t[i] == '/') i++; for (s = i; i < l->n && is_word(l->t[i]); i++) ; if (i == s || (i < l->n && !md_space(l->t[i]) && l->t[i] != '>' && l->t[i] != '/')) return 0;
    if (list_has(L"script pre style textarea", l->t + s, i - s, 1)) return 2; return list_has(L"address article aside blockquote body br center dd details dialog dir div dl dt fieldset figcaption figure footer form h1 h2 h3 h4 h5 h6 header hr html iframe img kbd legend li link main menu nav ol p picture section source summary sup table tbody td tfoot th thead title tr ul video audio", l->t + s, i - s, 1);
}
static int md_stops(const ML *l) { WCHAR c; int k; return md_blank(l) || md_head(l) || md_fence(l, &c) || md_rule(l) || (md_indent(l) < 4 && l->t[md_indent(l)] == '>') || (md_item(l, &c, &k) && k < 2 && md_item(l, &c, &k) < l->n) || md_html(l); }      /* a paragraph can't go on with this line */
static int md_ref(const ML *l, MdLink *r)                               /* [name]: address "title" */
{
    int i = md_indent(l), e; if (i > 3 || i + 1 >= l->n || l->t[i] != '[' || l->t[i + 1] == '^' || (e = md_bracket(l->t, l->n, i)) < 0 || e + 1 >= l->n || l->t[e + 1] != ':' || e == i + 1) return 0; if ((i = md_target(l->t, l->n, e + 2, r)) < 0 || !r->nUrl) return 0; while (i < l->n && l->t[i] == ' ') i++; if (i < l->n) return 0;
    r->key = l->t + md_indent(l) + 1; r->nKey = e - md_indent(l) - 1; return 1;
}
static void md_open(Out *o, const WCHAR *tag, int line, const WCHAR *more) { WCHAR s[80]; _snwprintf(s, 80, L"<%s data-l=\"%d\"", tag, line); md_put(o, s); md_put(o, more); md_put(o, L">"); }

static int md_lang(const WCHAR *w, int n)
{
    static const WCHAR *also[][2] = { { L"csharp dotnet", L"C#" }, { L"console shell-session shellscript terminal", L"Shell" }, { L"golang", L"Go" }, { L"powershell pwsh posh", L"PowerShell" }, { L"cplusplus", L"C++" }, { L"objc objectivec", L"Objective-C" }, { L"docker", L"Dockerfile" }, { L"node", L"JavaScript" } }; int i; if (n < 1) return -1;
    for (i = 0; i < (int)N_LANGS; i++) if ((lstrlenW(langs[i].name) == n && !_wcsnicmp(langs[i].name, w, n)) || list_has(langs[i].ext, w, n, 1)) return i; for (i = 0; i < 8; i++) if (list_has(also[i][0], w, n, 1)) return lang_named(also[i][1]); return -1;
}
static void md_code(Md *m, const ML *l, int n, int cut, const WCHAR *info, int nInfo, int line)
{
    int i, j, s, st = 0, w = 0, lang; BYTE *o = 0; while (w < nInfo && info[w] > ' ' && info[w] != '{' && info[w] != ',') w++; lang = md_lang(info, w); if (lang >= 0 && (langs[lang].mode == M_MARK || langs[lang].mode == M_PLAIN)) lang = -1;
    if (lang >= 0) { DWORD_PTR r; SendMessageTimeoutW(wnd, WM_WORDS, lang, 0, SMTO_ABORTIFHUNG, 1000, &r); o = malloc(20001); } md_open(&m->o, L"pre", line, L""); md_put(&m->o, L"<code>");
    for (i = 0; i < n; i++) {
        const WCHAR *t = l[i].t; int k = l[i].n, c = md_indent(l + i); if (c > cut) c = cut; t += c; k -= c;
        if (o && k <= 20000) { st = lex(lang, st, t, k, o); for (j = 0; j < k; j = s) { for (s = j + 1; s < k && o[s] == o[j]; s++) ; if (o[j] == K_TEXT) md_safe(&m->o, t + j, s - j); else { WCHAR q[24]; _snwprintf(q, 24, L"<i class=\"k%d\">", o[j]); md_put(&m->o, q); md_safe(&m->o, t + j, s - j); md_put(&m->o, L"</i>"); } } } else md_safe(&m->o, t, k);
        md_put(&m->o, L"\n");
    } md_put(&m->o, L"</code></pre>\n"); free(o);
}
static void md_heading(Md *m, int level, const WCHAR *t, int n, int line)
{
    WCHAR id[100], s[180]; int i, k = 0; while (n && *t == ' ') { t++; n--; } while (n && t[n - 1] == ' ') n--; for (i = n; i && t[i - 1] == '#'; i--) ; if (i < n && (!i || t[i - 1] == ' ')) { n = i; while (n && t[n - 1] == ' ') n--; }
    for (i = 0; i < n && k < 99; i++) { WCHAR c = low(t[i]); if (c == ']' && i + 1 < n && t[i + 1] == '(') { while (i < n && t[i] != ')') i++; continue; } if (c == ' ') id[k++] = '-'; else if ((c >= 'a' && c <= 'z') || digit(c) || c == '-' || c == '_' || c >= 0xC0) id[k++] = c; } id[k] = 0;
    _snwprintf(s, 180, L"<h%d data-l=\"%d\" id=\"%s\">", level, line, id); md_put(&m->o, s); md_inline(m, &m->o, t, n, 0); _snwprintf(s, 180, L"</h%d>\n", level); md_put(&m->o, s);
}
static WCHAR *md_lines(const ML *l, int n, int *len) { Out b; int i; memset(&b, 0, sizeof b); put(&b, L"", 0); for (i = 0; i < n; i++) { int k = md_indent(l + i); if (i) md_put(&b, L"\n"); put(&b, l[i].t + k, l[i].n - k); } while (b.n && b.t[b.n - 1] == ' ') b.t[--b.n] = 0; *len = b.n; return b.t; }

static void md_blocks(Md *m, ML *l, int n, int deep, int tight)
{
    int i = 0, j, k, w, len; WCHAR c, d, *t; MdLink r; if (deep > 16) return;
    while (i < n) {
        const ML *a = l + i; int in = md_indent(a); if (md_blank(a)) { i++; continue; }
        if (in > 3) { for (j = k = i; j < n && (md_blank(l + j) || md_indent(l + j) > 3); j++) if (!md_blank(l + j)) k = j; md_code(m, a, k - i + 1, 4, L"", 0, a->no); i = k + 1; continue; }
        if ((w = md_fence(a, &c))) { int s = in + w; while (s < a->n && a->t[s] == ' ') s++; for (j = i + 1; j < n; j++) if ((k = md_fence(l + j, &d)) >= w && d == c) { for (k += md_indent(l + j); k < l[j].n && l[j].t[k] == ' '; k++) ; if (k == l[j].n) break; } md_code(m, l + i + 1, j - i - 1, in, a->t + s, a->n - s, a->no); i = j + 1; continue; }
        if ((k = md_head(a))) { md_heading(m, k, a->t + in + k, a->n - in - k, a->no); i++; continue; }
        if (md_rule(a)) { md_open(&m->o, L"hr", a->no, L""); md_put(&m->o, L"\n"); i++; continue; }
        if (a->t[in] == '>') {
            static const WCHAR *kinds[] = { L"NOTE", L"TIP", L"IMPORTANT", L"WARNING", L"CAUTION" }, *names[] = { L"Note", L"Tip", L"Important", L"Warning", L"Caution" }; ML *q = malloc((n - i) * sizeof *q); int lazy = 0, x, alert = -1, kq = 0; if (!q) return;
            for (j = i; j < n; j++) { x = md_indent(l + j); if (x < 4 && x < l[j].n && l[j].t[x] == '>') { x++; if (x < l[j].n && l[j].t[x] == ' ') x++; q[kq] = l[j]; q[kq].t += x; q[kq].n -= x; lazy = !md_stops(q + kq) || md_item(q + kq, &c, &k); kq++; } else if (lazy && !md_stops(l + j)) q[kq++] = l[j]; else break; }
            for (x = 0; x < 5; x++) if (q->n > lstrlenW(kinds[x]) + 2 && q->t[0] == '[' && q->t[1] == '!' && !_wcsnicmp(q->t + 2, kinds[x], lstrlenW(kinds[x])) && q->t[2 + lstrlenW(kinds[x])] == ']') alert = x;
            if (alert < 0) md_open(&m->o, L"blockquote", a->no, L""); else { WCHAR s[60]; _snwprintf(s, 60, L" class=\"note n%d\"", alert); md_open(&m->o, L"blockquote", a->no, s); md_put(&m->o, L"<p class=\"name\">"); md_put(&m->o, names[alert]); md_put(&m->o, L"</p>"); }
            md_blocks(m, q + (alert >= 0), kq - (alert >= 0), deep + 1, 0); md_put(&m->o, L"</blockquote>\n"); free(q); i = j; continue;
        }
        if ((w = md_item(a, &c, &k))) {
            int start = k, loose = 0, end = i, x, num; WCHAR s[60]; ML *q = malloc((n - i) * sizeof *q); if (!q) return;
            /* where the list ends, and whether there are empty lines between its parts */
            for (j = i, x = w; j < n; j++) {
                if (md_blank(l + j)) continue; if (j > i && j > end + 1 && (md_indent(l + j) >= x || (md_item(l + j, &d, &num) && d == c && (num < 0) == (start < 0)))) { int up = md_indent(l + j); if (up < x || up < x + 2) loose = 1; }
                if (md_indent(l + j) >= x && j > i) { end = j; continue; } if ((k = md_item(l + j, &d, &num)) && d == c && (num < 0) == (start < 0)) { x = k; end = j; continue; } if (j == end + 1 && !md_stops(l + j)) { end = j; continue; } break;
            }
            if (start < 0) md_open(&m->o, L"ul", a->no, L""); else { _snwprintf(s, 60, start == 1 ? L"" : L" start=\"%d\"", start); md_open(&m->o, L"ol", a->no, s); }
            for (j = i; j <= end; ) {
                int kq = 0, box = 0; x = md_item(l + j, &d, &num); if (!x) { j++; continue; } q[0] = l[j]; if (x > q[0].n) x = q[0].n; q[0].t += x; q[0].n -= x; kq = 1; x = md_item(l + j, &d, &num);
                for (j++; j <= end; j++) { if (md_blank(l + j)) { q[kq] = l[j]; q[kq++].n = 0; continue; } if (md_indent(l + j) >= x) { q[kq] = l[j]; q[kq].t += x; q[kq++].n -= x; continue; } if (md_item(l + j, &d, &num) && d == c && (num < 0) == (start < 0)) break; q[kq++] = l[j]; }
                if (q[0].n > 3 && q[0].t[0] == '[' && q[0].t[2] == ']' && q[0].t[3] == ' ' && wcschr(L" xX", q[0].t[1])) { box = q[0].t[1] == ' ' ? 1 : 2; q[0].t += 4; q[0].n -= 4; }
                md_open(&m->o, L"li", q[0].no, box ? L" class=\"task\"" : L""); if (box) md_put(&m->o, box == 2 ? L"<input type=\"checkbox\" disabled checked> " : L"<input type=\"checkbox\" disabled> "); md_blocks(m, q, kq, deep + 1, !loose); md_put(&m->o, L"</li>\n");
            }
            md_put(&m->o, start < 0 ? L"</ul>\n" : L"</ol>\n"); free(q); i = end + 1; continue;
        }
        { int side[64], at[128], row, cols = md_table(a, n - i, side); static const WCHAR *sides[] = { L"", L" style=\"text-align:left\"", L" style=\"text-align:center\"", L" style=\"text-align:right\"" };
        if (cols) {
            md_open(&m->o, L"table", a->no, L""); md_put(&m->o, L"<thead>");
            for (j = i, row = 0; j < n && !(row && md_stops(l + j)); j++, row++) {
                if (row == 1) { md_put(&m->o, L"</thead><tbody>"); continue; } k = md_cells(l[j].t, l[j].n, at, 64); md_open(&m->o, L"tr", l[j].no, L"");
                for (w = 0; w < cols; w++) { md_put(&m->o, row ? L"<td" : L"<th"); md_put(&m->o, sides[side[w]]); md_put(&m->o, L">"); if (w < k) { Out x; int y, z = at[w * 2 + 1]; memset(&x, 0, sizeof x); put(&x, L"", 0); for (y = at[w * 2]; y < z; y++) if (!(l[j].t[y] == '\\' && y + 1 < z && l[j].t[y + 1] == '|')) put(&x, l[j].t + y, 1); md_inline(m, &m->o, x.t, x.n, 0); free(x.t); } md_put(&m->o, row ? L"</td>" : L"</th>"); }
                md_put(&m->o, L"</tr>\n");
            } md_put(&m->o, L"</tbody></table>\n"); i = j; continue;
        } }
        if ((k = md_html(a))) {
            for (j = i; j < n; j++) { if (k == 1 && md_blank(l + j)) break; if (j > i) md_put(&m->o, L"\n"); put(&m->o, l[j].t, l[j].n); if (k > 1) { int x, hit = 0; for (x = 0; x < l[j].n && !hit; x++) hit = k == 3 ? at_text(l[j].t, l[j].n, x, L"-->") : at_text(l[j].t, l[j].n, x, L"</script") || at_text(l[j].t, l[j].n, x, L"</pre") || at_text(l[j].t, l[j].n, x, L"</style") || at_text(l[j].t, l[j].n, x, L"</textarea"); if (hit) { j++; break; } } }
            md_put(&m->o, L"\n"); i = j; continue;
        }
        if (md_ref(a, &r)) { i++; continue; }
        for (j = i + 1, k = 0; j < n; j++) { int x = md_indent(l + j), y = l[j].n; while (y && l[j].t[y - 1] == ' ') y--; if (x < 4 && y > x && (l[j].t[x] == '=' || l[j].t[x] == '-')) { for (w = x; w < y && l[j].t[w] == l[j].t[x]; w++) ; if (w == y) { k = l[j].t[x] == '=' ? 1 : 2; break; } } if (md_stops(l + j)) break; if (md_table(l + j, n - j, (int[64]){0})) break; }
        t = md_lines(l + i, j - i, &len); if (k) { md_heading(m, k, t, len, a->no); j++; } else if (tight) { md_inline(m, &m->o, t, len, 0); md_put(&m->o, L"\n"); } else { md_open(&m->o, L"p", a->no, L""); md_inline(m, &m->o, t, len, 0); md_put(&m->o, L"</p>\n"); } free(t); i = j;
    }
}

/* ---------- the whole page ---------- */
static const char mdStyle[] = ":root{color-scheme:light dark;--b:#fff;--t:#1f2328;--d:#59636e;--l:#0969da;--e:#d1d9e0;--c:#f6f8fa;--k1:#0550ae;--k2:#8250df;--k3:#1a7f64;--k4:#7a5a00;--k5:#24477a;--k6:#a3441a;--k7:#116329;--k8:#5f7a4f;--k11:#953800}"
    "@media(prefers-color-scheme:dark){:root:not(.x){--b:#1e1e1e;--t:#d4d4d4;--d:#9a9a9a;--l:#4daafc;--e:#3c3c3c;--c:#2a2a2b;--k1:#569cd6;--k2:#c586c0;--k3:#4ec9b0;--k4:#dcdcaa;--k5:#9cdcfe;--k6:#ce9178;--k7:#b5cea8;--k8:#6a9955;--k11:#d7ba7d}}"
    ".dark{color-scheme:dark;--b:#1e1e1e;--t:#d4d4d4;--d:#9a9a9a;--l:#4daafc;--e:#3c3c3c;--c:#2a2a2b;--k1:#569cd6;--k2:#c586c0;--k3:#4ec9b0;--k4:#dcdcaa;--k5:#9cdcfe;--k6:#ce9178;--k7:#b5cea8;--k8:#6a9955;--k11:#d7ba7d}"
    "body{margin:0;background:var(--b);color:var(--t);font:15px/1.6 'Segoe UI',system-ui,sans-serif;overflow-wrap:break-word}main{max-width:860px;margin:0 auto;padding:24px 28px 80px;position:relative}h1,h2,h3,h4,h5,h6{line-height:1.25;margin:26px 0 14px;font-weight:600}h1{font-size:2em}h2{font-size:1.5em}h3{font-size:1.25em}h5,h6{color:var(--d)}h1,h2{border-bottom:1px solid var(--e);padding-bottom:.3em}main>:first-child{margin-top:0}"
    "a{color:var(--l);text-decoration:none}a:hover{text-decoration:underline}p,ul,ol,table,pre,blockquote{margin:0 0 16px}ul,ol{padding-left:2em}li+li{margin-top:.25em}li>p{margin:.6em 0}li>ul,li>ol{margin:.25em 0 0}.task{list-style:none}.task>input{margin:0 .4em 0 -1.4em}"
    "code{background:var(--c);border-radius:5px;padding:.15em .4em;font:.9em Consolas,ui-monospace,monospace}pre{background:var(--c);border-radius:7px;padding:14px 16px;overflow:auto}pre code{padding:0;background:none;font-size:13.5px;line-height:1.45}pre i{font-style:normal}blockquote{border-left:4px solid var(--e);color:var(--d);padding:0 1em;margin-left:0}blockquote>:last-child{margin-bottom:0}"
    ".note{color:inherit;--n:#2f81f7;border-color:var(--n)}.note .name{color:var(--n);font-weight:600;margin-bottom:4px}.n1{--n:#2ea043}.n2{--n:#a371f7}.n3{--n:#d29922}.n4{--n:#f85149}table{border-collapse:collapse;display:block;overflow:auto;width:max-content;max-width:100%}th,td{border:1px solid var(--e);padding:6px 13px}th{font-weight:600}tr:nth-child(2n) td{background:var(--c)}img,video{max-width:100%}hr{border:0;border-top:3px solid var(--e);margin:24px 0}kbd{border:1px solid var(--e);border-radius:5px;padding:2px 5px;font:.85em Consolas,monospace}"
    ".k1,.k9,.k12{color:var(--k1)}.k2{color:var(--k2)}.k3{color:var(--k3)}.k4{color:var(--k4)}.k5,.k10{color:var(--k5)}.k6{color:var(--k6)}.k7{color:var(--k7)}.k8{color:var(--k8)}.k11{color:var(--k11)}.k13{color:#f16e64}@media print{main{max-width:none}}";
/* up(): takes only what changed from the server, so the place on the page and the pictures stay. go(): the same place as in the text. */
static const char mdScript[] = "(function(){if(/KlyntiqPreview/.test(navigator.userAgent))document.documentElement.className='dark';var M=document.querySelector('main'),run=0,more=0;function key(n){return(n.outerHTML||n.data||'').replace(/ data-l=\"\\d+\"/g,'')}"
    "function same(a,b){if(a.nodeType!=1)return;if(b.dataset.l)a.dataset.l=b.dataset.l;var x=a.querySelectorAll('[data-l]'),y=b.querySelectorAll('[data-l]');for(var i=0;i<x.length&&i<y.length;i++)x[i].dataset.l=y[i].dataset.l}"
    "window.K={up:function(){if(run){more=1;return}run=1;fetch(location.pathname,{headers:{Accept:'text/html'}}).then(function(r){return r.text()}).then(function(t){var N=new DOMParser().parseFromString(t,'text/html').querySelector('main');if(!N)return;var a=[].slice.call(M.childNodes),b=[].slice.call(N.childNodes),s=0,e=0;"
    "while(s<a.length&&s<b.length&&key(a[s])==key(b[s])){same(a[s],b[s]);s++}while(e<a.length-s&&e<b.length-s&&key(a[a.length-1-e])==key(b[b.length-1-e])){same(a[a.length-1-e],b[b.length-1-e]);e++}var at=a[a.length-e]||null;for(var i=s;i<a.length-e;i++)a[i].remove();for(i=s;i<b.length-e;i++)M.insertBefore(document.importNode(b[i],true),at)}).catch(function(){}).then(function(){run=0;if(more){more=0;K.up()}})},"
    "go:function(l,end){if(l<=1)return scrollTo(0,0);if(end)return scrollTo(0,document.body.scrollHeight);var x=document.querySelectorAll('[data-l]'),p=0,q=0,i,n;for(i=0;i<x.length;i++){n=+x[i].dataset.l;if(!n)continue;if(n<=l)p=x[i];else{q=x[i];break}}if(!p)return scrollTo(0,0);var y=p.getBoundingClientRect().top,z=q?q.getBoundingClientRect().top:p.getBoundingClientRect().bottom,k=+p.dataset.l,f=q?(l-k)/(+q.dataset.l-k):0;scrollTo(0,scrollY+y+(z-y)*f-12)}}})()";

static char *md_page(const WCHAR *path, const BYTE *raw, int n, int live, int *size, char *more)      /* the text of a file as a page. more: a line for the answer that lets only our own script run */
{
    static volatile LONG turn; Md m; ML *l; WCHAR *t, *w, *s; char *out, name[1200], extra[800], nonce[40]; int enc, len, i, k = 0, no = 0, nl = 1, cap; LARGE_INTEGER z; Out safe; BYTE rnd[16]; LONG (WINAPI *random)(void *, BYTE *, ULONG, ULONG) = from_dll(L"bcrypt.dll", "BCryptGenRandom");
    if (n > MD_MAX) return 0; memset(&m, 0, sizeof m); memset(&safe, 0, sizeof safe); put(&m.o, L"", 0); t = decode(raw, n, &enc, &len); for (i = 0; i < len; i++) nl += t[i] == '\n' || t[i] == '\r'; l = malloc((nl + 1) * sizeof *l); w = s = malloc((len * 4 + nl + 2) * 2); if (!l || !w) { free(l); free(w); free(t); return 0; }
    for (i = 0; i <= len; ) {                      /* tabs at the start of a line count as spaces */
        int col = 0; no++; l[k].t = w; l[k].no = no; while (i < len && (t[i] == ' ' || t[i] == '\t')) { int a = t[i++] == '\t' ? 4 - col % 4 : 1; col += a; while (a--) *w++ = ' '; } while (i < len && t[i] != '\n' && t[i] != '\r') { *w++ = t[i] ? t[i] : 0xFFFD; i++; } l[k].n = (int)(w - l[k].t); *w++ = 0; k++; if (i < len && t[i] == '\r') i++; if (i < len && t[i] == '\n') i++; else if (i >= len) break;
    }
    i = 0; if (k > 2 && l->n == 3 && !wcsncmp(l->t, L"---", 3)) { for (i = 1; i < k && !(l[i].n == 3 && !wcsncmp(l[i].t, L"---", 3)); i++) ; if (i < k) { md_put(&m.o, L"<details><summary>Page settings</summary>"); md_code(&m, l + 1, i - 1, 0, L"yaml", 4, 1); md_put(&m.o, L"</details>"); i++; } else i = 0; }      /* the settings at the top of a page */
    { int f; WCHAR c, d; int in = 0; for (f = i; f < k; f++) { MdLink r; int w2 = md_fence(l + f, &d); if (w2 && (!in || (d == c && w2 >= in))) { in = in ? 0 : w2; c = d; continue; } if (!in && m.nLinks < 5000 && md_ref(l + f, &r) && !md_find(&m, r.key, r.nKey)) { m.links = grow(m.links, m.nLinks + 1, &m.capLinks, sizeof r); m.links[m.nLinks++] = r; } } }
    md_blocks(&m, l + i, k - i, 0, 0);
    if (!random || random(0, rnd, 16, 2)) { QueryPerformanceCounter(&z); memset(rnd, 0, 16); memcpy(rnd, &z, 8); *(LONG *)(rnd + 8) = InterlockedIncrement(&turn); } for (i = 0; i < 16; i++) sprintf(nonce + i * 2, "%02x", rnd[i]);
    md_safe(&safe, leaf(path), lstrlenW(leaf(path))); WideCharToMultiByte(CP_UTF8, 0, safe.t ? safe.t : L"", -1, name, sizeof name, 0, 0); name[sizeof name - 1] = 0; *extra = 0; if (live) { char b[700]; live_script(b); if (*b) _snprintf(extra, 799, "<script nonce=\"%s\">%s", nonce, b + 8); } extra[799] = 0;
    sprintf(more, "Content-Security-Policy: script-src 'nonce-%s'; object-src 'none'; base-uri 'none'; form-action 'none'; frame-src https:\r\n", nonce);
    cap = WideCharToMultiByte(CP_UTF8, 0, m.o.t, m.o.n, 0, 0, 0, 0); out = malloc(cap + sizeof mdStyle + sizeof mdScript + 3000);
    if (out) { i = sprintf(out, "<!doctype html><html><head><meta charset=\"utf-8\"><meta name=\"viewport\" content=\"width=device-width,initial-scale=1\"><title>%s</title><style>%s</style></head><body><main>", name, mdStyle); i += WideCharToMultiByte(CP_UTF8, 0, m.o.t, m.o.n, out + i, cap, 0, 0); i += sprintf(out + i, "</main><script nonce=\"%s\">%s</script>%s</body></html>", nonce, mdScript, extra); *size = i; }
    free(safe.t); free(m.o.t); free(m.links); free(l); free(s); free(t); return out;
}

/* ---------- writing ---------- */
static int md_here(void) { return D && !D->view && langs[D->lang].mode == M_MARK; }
static int md_lead(const WCHAR *t, int n, WCHAR *next, int *text)       /* what starts a line of a list or a quote, and what the next line starts with */
{
    int i = 0, k = 0, s; while (i < n && i < 60 && (t[i] == ' ' || t[i] == '\t')) next[k++] = t[i++]; while (i < n && k < 100 && t[i] == '>') { next[k++] = t[i++]; if (i < n && t[i] == ' ') next[k++] = t[i++]; while (i < n && k < 100 && t[i] == ' ' && i + 2 < n && wcschr(L" -*+", t[i + 1])) next[k++] = t[i++]; }
    s = i; if (i + 1 < n && (t[i] == '-' || t[i] == '*' || t[i] == '+') && t[i + 1] == ' ') { next[k++] = t[i++]; next[k++] = t[i++]; }
    else { int v = 0; while (i < n && i < s + 9 && t[i] >= '0' && t[i] <= '9') v = v * 10 + t[i++] - '0'; if (i > s && i + 1 < n && (t[i] == '.' || t[i] == ')') && t[i + 1] == ' ') { k += _snwprintf(next + k, 14, L"%d%c ", v + 1, t[i]); i += 2; } else i = s; }
    if (i > s && i + 3 < n + 1 && t[i] == '[' && i + 2 < n && t[i + 2] == ']' && wcschr(L" xX", t[i + 1])) { lstrcpyW(next + k, L"[ ] "); k += 4; i += 3; if (i < n && t[i] == ' ') i++; }
    next[k] = 0; *text = i; return i > s ? 2 : k && wcschr(next, '>') ? 1 : 0;
}
static int md_in_code(int line) { int i, in = 0; ML l; WCHAR c, d = 0; for (i = 0; i < line; i++) { int w; l.t = D->L[i].t; l.n = D->L[i].n; if ((w = md_fence(&l, &c)) && (!in || (c == d && w >= in))) { in = in ? 0 : w; d = c; } } return in; }
static int md_enter(void)                       /* the next item of a list; Enter on an empty one ends the list */
{
    WCHAR s[140]; int text, l; Pos p; Line *q; if (!md_here() || D->nCur != 1 || has_sel(D->cur)) return 0; p = D->cur->p; q = D->L + p.l; if (!md_lead(q->t, q->n, s + 1, &text) || p.c < text || md_in_code(p.l)) return 0;
    begin(D, G_OTHER); l = p.l; if (text >= q->n) change(D, 0, pos(l, 0), pos(l, q->n), L"", 0); else { *s = '\n'; change(D, 0, p, p, s, lstrlenW(s)); } finish(D); sugOn = 0; edited(); return 1;
}
static int md_tab(int back)                     /* Tab in front of a list item moves the item */
{
    WCHAR s[140]; int text; Pos p; Line *q; if (back || !md_here() || D->nCur != 1 || has_sel(D->cur)) return 0; p = D->cur->p; q = D->L + p.l; if (md_lead(q->t, q->n, s, &text) != 2 || p.c > text || md_in_code(p.l)) return 0; indent_lines(0); return 1;
}
static void md_wrap(const WCHAR *mark)          /* **bold** on and off, at every cursor */
{
    int i, k = lstrlenW(mark); if (!md_here()) { say(L"This works in Markdown files."); return; } begin(D, G_OTHER);
    for (i = D->nCur - 1; i >= 0; i--) {
        Cur *q = D->cur + i; Pos a = lo(q), b = hi(q); int n, had; WCHAR *t, *s; const WCHAR *la, *lb; if (!has_sel(q)) { while (a.c && is_word(D->L[a.l].t[a.c - 1])) a.c--; while (b.c < D->L[b.l].n && is_word(D->L[b.l].t[b.c])) b.c++; }
        la = D->L[a.l].t; lb = D->L[b.l].t; had = a.c >= k && b.c + k <= D->L[b.l].n && !wcsncmp(la + a.c - k, mark, k) && !wcsncmp(lb + b.c, mark, k); if (had && k == 1 && a.c > 1 && la[a.c - 2] == *mark && !(a.c > 2 && la[a.c - 3] == *mark)) had = 0;      /* ** is not two times * */
        t = get_text(D, a, b, &n); s = malloc((n + 2 * k + 1) * 2); if (!s) { free(t); continue; }
        if (had) { a.c -= k; b.c += k; memcpy(s, t, n * 2); change(D, i, a, b, s, n); q = D->cur + i; q->a = a; q->p.c = q->p.l == a.l ? a.c + n : q->p.c; }
        else if (n >= 2 * k && !wcsncmp(t, mark, k) && !wcsncmp(t + n - k, mark, k) && !(k == 1 && n > 2 && t[1] == *mark && t[2] != *mark)) { change(D, i, a, b, t + k, n - 2 * k); D->cur[i].a = a; }
        else { memcpy(s, mark, k * 2); memcpy(s + k, t, n * 2); memcpy(s + k + n, mark, k * 2); change(D, i, a, b, s, n + 2 * k); q = D->cur + i; q->p.c -= k; q->a = a; q->a.c += k; } free(t); free(s);
    } finish(D); sugOn = 0; edited();
}
static void push_cur(int l, int c, int by) { int i; for (i = 0; i < D->nCur; i++) { if (D->cur[i].p.l == l && D->cur[i].p.c == c) D->cur[i].p.c += by; if (D->cur[i].a.l == l && D->cur[i].a.c == c) D->cur[i].a.c += by; } }      /* a cursor right where text came in goes behind it */
static void md_task(void)                       /* a line gets [ ], then [x], then [ ] */
{
    int n, i, l; Block *b; if (!md_here()) { say(L"This works in Markdown files."); return; } b = blocks(&n); begin(D, G_OTHER);
    for (i = 0; i < n; i++) for (l = b[i].a; l <= b[i].b; l++) {
        WCHAR s[140]; int text, k; Line *q = D->L + l; const WCHAR *t = q->t; for (k = 0; k < q->n && (t[k] == ' ' || t[k] == '\t'); k++) ; if (k == q->n && b[i].b > b[i].a) continue;
        if (md_lead(t, q->n, s, &text) == 2) { int e = text; while (e && t[e - 1] == ' ') e--; if (e > 3 && t[e - 1] == ']' && t[e - 3] == '[') change(D, -1, pos(l, e - 2), pos(l, e - 1), t[e - 2] == ' ' ? L"x" : L" ", 1); else { change(D, -1, pos(l, text), pos(l, text), L"[ ] ", 4); push_cur(l, text, 4); } } else { change(D, -1, pos(l, k), pos(l, k), L"- [ ] ", 6); push_cur(l, k, 6); }
    } finish(D); edited();
}
static int md_is_url(const WCHAR *s, int n) { int i; while (n && s[n - 1] == '\n') n--; if (!md_far(s, n) || n > 2000) return 0; for (i = 0; i < n; i++) if (s[i] <= ' ' || s[i] == ')' || s[i] == '(') return 0; return n; }
static void md_make_link(void)                  /* [text](address), the address from the clipboard when there is one */
{
    int n = 0, k = 0, u = 0; WCHAR *t, *c, *s; Pos a, b; if (!md_here()) { say(L"This works in Markdown files."); return; } one_cur(D, D->cur->a, D->cur->p); a = lo(D->cur); b = hi(D->cur); if (a.l != b.l) { say(L"Select text in one line first."); return; }
    t = get_text(D, a, b, &n); c = from_clip(&k); u = c ? md_is_url(c, k) : 0; if (!(s = malloc((n + u + 20) * 2))) { free(t); free(c); return; }
    s[0] = '['; memcpy(s + 1, t, n * 2); s[n + 1] = ']'; s[n + 2] = '('; if (u) memcpy(s + n + 3, c, u * 2); s[n + 3 + u] = ')'; begin(D, G_OTHER); change(D, 0, a, b, s, n + u + 4); finish(D); D->cur->a = D->cur->p = pos(a.l, n ? (u ? a.c + n + u + 4 : a.c + n + 3) : a.c + 1); free(s); free(t); free(c); sugOn = 0; edited();
}
static void md_new_table(void)
{
    static const WCHAR t[] = L"| Name  | Value |\n| ----- | ----- |\n|       |       |\n"; WCHAR s[100]; Pos p; if (!md_here()) { say(L"This works in Markdown files."); return; } p = pos(D->cur->p.l, D->L[D->cur->p.l].n); _snwprintf(s, 100, L"%s%s", p.c ? L"\n\n" : L"", t);
    begin(D, G_OTHER); change(D, 0, p, p, s, lstrlenW(s)); finish(D); p.l += p.c ? 2 : 0; one_cur(D, pos(p.l, 2), pos(p.l, 6)); show_caret(); edited();
}
static int md_format(void)                      /* makes the columns of the tables equally wide */
{
    int i, j, k, w, done = 0, in = 0; WCHAR c, d = 0; begin(D, G_OTHER);
    for (i = 0; i + 1 < D->nL; i++) {
        ML l[2]; int side[64], at[128], wide[64], cols, end, pad; Out o; for (k = 0; k < 2; k++) { l[k].t = D->L[i + k].t; l[k].n = D->L[i + k].n; } if ((w = md_fence(l, &c)) && (!in || (c == d && w >= in))) { in = in ? 0 : w; d = c; continue; } if (in || !(cols = md_table(l, 2, side))) continue;
        pad = md_indent(l); for (j = 0; j < 64; j++) wide[j] = 3; for (end = i; end < D->nL; end++) { l[0].t = D->L[end].t; l[0].n = D->L[end].n; if (end > i + 1 && md_stops(l)) break; if (end == i + 1) continue; k = md_cells(l[0].t, l[0].n, at, 64); if (k > cols) { cols = 0; break; } for (j = 0; j < k; j++) if (at[j * 2 + 1] - at[j * 2] > wide[j]) wide[j] = at[j * 2 + 1] - at[j * 2]; } if (!cols) { i++; continue; }      /* a row with too many cells: nothing may get lost */
        for (k = i; k < end; k++) {
            const WCHAR *t = D->L[k].t; int q = md_cells(t, D->L[k].n, at, 64), x; memset(&o, 0, sizeof o); for (x = 0; x < pad; x++) md_put(&o, L" ");
            for (j = 0; j < cols; j++) {
                int n = j < q ? at[j * 2 + 1] - at[j * 2] : 0, more = wide[j] - n, left = k == i + 1 ? 0 : side[j] == 3 ? more : side[j] == 2 ? more / 2 : 0; md_put(&o, L"| ");
                if (k == i + 1) { for (x = 0; x < wide[j]; x++) md_put(&o, (!x && (side[j] == 1 || side[j] == 2)) || (x == wide[j] - 1 && side[j] > 1) ? L":" : L"-"); } else { for (x = 0; x < left; x++) md_put(&o, L" "); if (n) put(&o, t + at[j * 2], n); for (x = left; x < more; x++) md_put(&o, L" "); } md_put(&o, L" ");
            } md_put(&o, L"|"); if (o.n != D->L[k].n || wcsncmp(o.t, t, o.n)) { change(D, -1, pos(k, 0), pos(k, D->L[k].n), o.t, o.n); done++; } free(o.t);
        } i = end - 1;
    } finish(D); for (i = 0; i < D->nCur; i++) { D->cur[i].a = fix(D, D->cur[i].a); D->cur[i].p = fix(D, D->cur[i].p); } return done;
}
