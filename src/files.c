/* Files on disk: the project tree, searching through a project, the file list for Ctrl+P, and the Windows file dialogs. */

#define WM_LIST   (WM_APP + 1)
#define WM_HITS   (WM_APP + 2)
#define WM_FOUND  (WM_APP + 3)
#define WM_TREE   (WM_APP + 4)
#define PATHS     1100

static WCHAR root[PATHS], exeDir[PATHS], dataDir[PATHS];

static const WCHAR *leaf(const WCHAR *p) { const WCHAR *s = p ? wcsrchr(p, '\\') : 0; return s && s[1] ? s + 1 : p; }
static int is_dir(const WCHAR *p) { DWORD a = GetFileAttributesW(p); return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY); }
static int is_file(const WCHAR *p) { DWORD a = GetFileAttributesW(p); return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY); }
static int join(WCHAR *out, const WCHAR *dir, const WCHAR *name)
{
    int n = lstrlenW(dir), k = lstrlenW(name);
    if (n + k + 2 > PATHS) return 0;
    if (out != dir) lstrcpyW(out, dir);
    if (n && out[n - 1] != '\\') out[n++] = '\\';
    lstrcpyW(out + n, name); return 1;
}
static void folder_of(const WCHAR *path, WCHAR *out) { WCHAR *s; lstrcpynW(out, path, PATHS); s = wcsrchr(out, '\\'); if (s) s[s > out && s[-1] == ':' ? 1 : 0] = 0; }
static const WCHAR *inside_root(const WCHAR *p) { int n = lstrlenW(root); return n && !_wcsnicmp(p, root, n) && (p[n] == '\\' || root[n - 1] == '\\') ? p + n + (p[n] == '\\') : p; }

/* ---------- project tree: folders are read when they are opened ---------- */
typedef struct Node { WCHAR *name; struct Node *up, **kid; int n, dir, open, read, depth; } Node;
static Node *tree, **rows; static int nRows, capRows;

static int node_path(Node *x, WCHAR *out) { if (!x->up) { lstrcpyW(out, root); return 1; } return node_path(x->up, out) && join(out, out, x->name); }
static void free_node(Node *x) { int i; if (!x) return; for (i = 0; i < x->n; i++) free_node(x->kid[i]); free(x->kid); free(x->name); free(x); }
static void *from_dll(const WCHAR *dll, const char *name) { HMODULE m = LoadLibraryW(dll); return m ? (void *)GetProcAddress(m, name) : 0; }
static int (WINAPI *natural)(const WCHAR *, const WCHAR *);
static int by_name(const void *a, const void *b)
{
    Node *x = *(Node **)a, *y = *(Node **)b; int c;
    if (x->dir != y->dir) return y->dir - x->dir;
    if (!natural && !(natural = from_dll(L"shlwapi.dll", "StrCmpLogicalW"))) natural = (void *)lstrcmpiW;
    c = natural(x->name, y->name);         /* file2 before file10 */ return c ? c : lstrcmpW(x->name, y->name);
}

static void read_dir(Node *x)
{
    WCHAR p[PATHS]; WIN32_FIND_DATAW f; HANDLE h; Node **kid = 0, **old = x->kid; int n = 0, cap = 0, i, was = x->n;
    if (!node_path(x, p) || !join(p, p, L"*")) return;
    h = FindFirstFileW(p, &f);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            Node key, *k = &key, **hit;
            if (!lstrcmpW(f.cFileName, L".") || !lstrcmpW(f.cFileName, L"..") || !lstrcmpiW(f.cFileName, L".git")) continue;
            key.name = f.cFileName; key.dir = (f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
            hit = was ? bsearch(&k, old, was, sizeof *old, by_name) : 0;
            kid = grow(kid, n + 1, &cap, sizeof *kid);
            if (hit && (*hit)->depth >= 0) { kid[n] = calloc(1, sizeof key); *kid[n] = **hit; (*hit)->depth = -1; }
            else { kid[n] = calloc(1, sizeof key); kid[n]->name = dup(f.cFileName); kid[n]->dir = key.dir; kid[n]->up = x; kid[n]->depth = x->depth + 1; }
            n++;
        } while (FindNextFileW(h, &f));
        FindClose(h);
    }
    for (i = 0; i < was; i++) if (old[i]->depth == -1) free(old[i]); else free_node(old[i]);
    free(old); x->kid = kid; x->n = n; x->read = 1;
    if (n) qsort(kid, n, sizeof *kid, by_name);
    for (i = 0; i < n; i++) { int j; for (j = 0; j < kid[i]->n; j++) kid[i]->kid[j]->up = kid[i]; if (kid[i]->dir && kid[i]->open) read_dir(kid[i]); else kid[i]->read = 0; }      /* closed folders are read again when they open */
}

static void add_rows(Node *x)
{
    int i;
    for (i = 0; i < x->n; i++) { rows = grow(rows, nRows + 1, &capRows, sizeof *rows); rows[nRows++] = x->kid[i]; if (x->kid[i]->open) add_rows(x->kid[i]); }
}
static void list_rows(void) { nRows = 0; if (tree && tree->open) add_rows(tree); }
static void refresh_tree(void) { if (tree) read_dir(tree); list_rows(); }
static void collapse(Node *x) { int i; for (i = 0; i < x->n; i++) { x->kid[i]->open = 0; collapse(x->kid[i]); } }

static Node *open_to(const WCHAR *path)         /* opens the folders above a file and returns its row */
{
    const WCHAR *p = inside_root(path); Node *x = tree;
    if (!tree || p == path) return 0;
    while (*p) {
        const WCHAR *e = p; int i, n; while (*e && *e != '\\') e++;
        n = (int)(e - p); if (!x->read) read_dir(x);
        for (i = 0; i < x->n; i++) if (lstrlenW(x->kid[i]->name) == n && !_wcsnicmp(x->kid[i]->name, p, n)) break;
        if (i == x->n) { read_dir(x); for (i = 0; i < x->n; i++) if (lstrlenW(x->kid[i]->name) == n && !_wcsnicmp(x->kid[i]->name, p, n)) break; }
        if (i == x->n) { list_rows(); return 0; }
        x->open = 1; x = x->kid[i]; p = *e ? e + 1 : e;
    }
    list_rows(); return x;
}

/* ---------- a background thread tells when something in the project changed ---------- */
static volatile LONG watchGen;
static DWORD WINAPI watch(void *arg)
{
    LONG gen = watchGen; HANDLE h; WCHAR *dir = arg;
    h = FindFirstChangeNotificationW(dir, 1, FILE_NOTIFY_CHANGE_FILE_NAME | FILE_NOTIFY_CHANGE_DIR_NAME | FILE_NOTIFY_CHANGE_LAST_WRITE);
    free(dir);
    if (h == INVALID_HANDLE_VALUE) return 0;
    while (gen == watchGen) {
        DWORD r = WaitForSingleObject(h, 1000);
        if (r == WAIT_OBJECT_0) { if (gen == watchGen) PostMessageW(wnd, WM_TREE, 0, 0); Sleep(400); if (!FindNextChangeNotification(h)) break; }
        else if (r != WAIT_TIMEOUT) break;
    }
    FindCloseChangeNotification(h); return 0;
}

/* slow: long work that may wait when the PC is busy. Never for something that is waited for: with all cores busy it can take many seconds to start. */
static void start_work(LPTHREAD_START_ROUTINE f, void *arg, int slow) { DWORD id; HANDLE t = CreateThread(0, 65536 * 4, f, arg, 0, &id); if (t) { if (slow) SetThreadPriority(t, THREAD_PRIORITY_BELOW_NORMAL); CloseHandle(t); } }
static void start_thread(LPTHREAD_START_ROUTINE f, void *arg) { start_work(f, arg, 0); }

/* ---------- walking a project ---------- */
typedef int (*Visit)(const WCHAR *path, DWORD size, void *ctx);
static int skip_dir(const WCHAR *n)
{
    static const WCHAR *no[] = { L".git", L".vs", L".idea", L"node_modules", L"bin", L"obj", L"packages", L".venv", L"venv", L"__pycache__", L".next", L".dart_tool", 0 }; int i;
    for (i = 0; no[i]; i++) if (!lstrcmpiW(n, no[i])) return 1;
    return 0;
}
static int walk(WCHAR *path, int depth, Visit see, void *ctx)
{
    WIN32_FIND_DATAW *f; HANDLE h; int n = lstrlenW(path), ok = 1;
    if (depth > 40 || !join(path, path, L"*")) { path[n] = 0; return 1; }
    f = malloc(sizeof *f); h = FindFirstFileW(path, f); path[n] = 0;
    if (h != INVALID_HANDLE_VALUE) {
        do {
            if (f->cFileName[0] == '.' && (!f->cFileName[1] || (f->cFileName[1] == '.' && !f->cFileName[2]))) continue;
            if (!join(path, path, f->cFileName)) continue;
            if (f->dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) { if (!(f->dwFileAttributes & 0x400) && !skip_dir(f->cFileName)) ok = walk(path, depth + 1, see, ctx); }
            else ok = see(path, f->nFileSizeHigh ? 0xFFFFFFFF : f->nFileSizeLow, ctx);
            path[n] = 0;
        } while (ok && FindNextFileW(h, f));
        FindClose(h);
    }
    free(f); return ok;
}

/* ---------- the list for Ctrl+P ---------- */
typedef struct { WCHAR **p; int n, cap; LONG gen; int skip; WCHAR root[PATHS]; } List;
static List *files; static volatile LONG listGen;
static void free_list(List *l) { int i; if (!l) return; for (i = 0; i < l->n; i++) free(l->p[i]); free(l->p); free(l); }
static int list_one(const WCHAR *path, DWORD size, void *ctx)
{
    List *l = ctx;
    l->p = grow(l->p, l->n + 1, &l->cap, sizeof *l->p); l->p[l->n++] = dup(path + l->skip);
    return l->n < 60000 && l->gen == listGen;
}
static DWORD WINAPI list_files(void *arg)
{
    List *l = arg; WCHAR *p = malloc(PATHS * 2);
    lstrcpyW(p, l->root); l->skip = lstrlenW(p) + (p[lstrlenW(p) - 1] != '\\');
    walk(p, 0, list_one, l); free(p);
    if (!PostMessageW(wnd, WM_LIST, 0, (LPARAM)l)) free_list(l);
    return 0;
}
static void want_list(void) { List *l; if (!*root) return; l = calloc(1, sizeof *l); InterlockedIncrement(&listGen); l->gen = listGen;      /* the compiler's own return value is only a sign */ lstrcpyW(l->root, root); start_thread(list_files, l); }

/* ---------- search in files ---------- */
typedef struct { int line, col, at; WCHAR *text; } Hit;             /* at: where the match starts inside the shown text */
typedef struct { WCHAR *path; Hit *h; int n, cap, open; LONG gen; } Group;
typedef struct { WCHAR q[512], root[PATHS]; int n, exact, whole, total, files; LONG gen; WCHAR **skip; int nSkip; } Job;
static Group **groups; static int nGroups, capGroups, nHits, searching; static volatile LONG searchGen;

static void free_group(Group *g) { int i; for (i = 0; i < g->n; i++) free(g->h[i].text); free(g->h); free(g->path); free(g); }
static void add_hit(Group *g, Line *l, int line, int col, int n)
{
    Hit *h; int from = 0, len;
    while (from < l->n && from < col && (l->t[from] == ' ' || l->t[from] == '\t')) from++;
    if (col - from > 40) from = col - 40;
    len = l->n - from; if (len > n + 160) len = n + 160;
    g->h = grow(g->h, g->n + 1, &g->cap, sizeof *g->h); h = g->h + g->n++;
    h->line = line; h->col = col; h->at = col - from; h->text = dup_n(l->t + from, len);
}
static Group *new_group(const WCHAR *path, LONG gen) { Group *g = calloc(1, sizeof *g); g->path = dup(path); g->open = 1; g->gen = gen; return g; }

static int search_one(const WCHAR *path, DWORD size, void *ctx)
{
    Job *j = ctx; BYTE *b; int n, enc, len, i, start = 0, line = 0; WCHAR *t; Group *g = 0;
    if (j->gen != searchGen) return 0;
    if (size > 5 << 20 || !size) return 1;
    for (i = 0; i < j->nSkip; i++) if (!lstrcmpiW(j->skip[i], path)) return 1;
    if (!(b = read_file(path, &n, 0))) return 1;
    j->files++;
    if (looks_binary(b, n)) { free(b); return 1; }
    t = decode(b, n, &enc, &len); free(b);
    for (i = 0; i <= len; i++) if (i == len || t[i] == '\n') {
        Line l; int at = 0; l.t = t + start; l.n = i - start; if (l.n && l.t[l.n - 1] == '\r') l.n--;
        while ((at = find_in(&l, at, j->q, j->n, j->exact, j->whole)) >= 0) {
            if (!g) g = new_group(path, j->gen);
            add_hit(g, &l, line, at, j->n); j->total++; at += j->n;
            if (j->total >= 10000) { i = len; break; }
        }
        start = i + 1; line++;
    }
    free(t);
    if (g && !PostMessageW(wnd, WM_HITS, 0, (LPARAM)g)) free_group(g);
    return j->total < 10000;
}
static DWORD WINAPI search_thread(void *arg)
{
    Job *j = arg; WCHAR *p = malloc(PATHS * 2); int i;
    lstrcpyW(p, j->root); walk(p, 0, search_one, j); free(p);
    PostMessageW(wnd, WM_FOUND, j->gen, j->total);
    for (i = 0; i < j->nSkip; i++) free(j->skip[i]);
    free(j->skip); free(j); return 0;
}
static void clear_search(void) { int i; InterlockedIncrement(&searchGen); for (i = 0; i < nGroups; i++) free_group(groups[i]); nGroups = nHits = searching = 0; }
static void add_group(Group *g) { groups = grow(groups, nGroups + 1, &capGroups, sizeof *groups); groups[nGroups++] = g; nHits += g->n; }

static void search_project(const WCHAR *q, int n, int exact, int whole)
{
    Job *j; int i, k, at, cap = 0;
    clear_search();
    if (!n) return;
    j = calloc(1, sizeof *j); j->gen = searchGen; memcpy(j->q, q, n * 2); j->n = n; j->exact = exact; j->whole = whole; lstrcpyW(j->root, root);
    for (i = 0; i < nDocs; i++) if (docs[i]->path || !*root) {          /* open files: what is on the screen counts, not what is on the disk */
        Doc *d = docs[i]; Group *g; WCHAR name[40]; if (d->title) continue; if (!d->path) _snwprintf(name, 40, L"Untitled-%d", d->untitled);
        g = new_group(d->path ? d->path : name, searchGen);
        for (k = 0; k < d->nL && g->n < 5000; k++) for (at = 0; (at = find_in(d->L + k, at, q, n, exact, whole)) >= 0; at += n) add_hit(g, d->L + k, k, at, n);
        if (d->path) { j->skip = grow(j->skip, j->nSkip + 1, &cap, sizeof *j->skip); j->skip[j->nSkip++] = dup(d->path); }
        if (g->n) add_group(g); else free_group(g);
    }
    if (*root) { searching = 1; start_work(search_thread, j, 1); } else free(j);
}

/* ---------- Windows dialogs and shell, loaded when first used ---------- */
typedef struct { DWORD size; HWND owner; HINSTANCE inst; const WCHAR *filter; WCHAR *custom; DWORD maxCustom, index; WCHAR *file; DWORD maxFile; WCHAR *title; DWORD maxTitle;
    const WCHAR *dir, *caption; DWORD flags; WORD off, extOff; const WCHAR *defExt; LPARAM data; void *hook; const WCHAR *tmpl; void *r1; DWORD r2, flagsEx; } OFN;
typedef struct { HWND owner; UINT what; const WCHAR *from, *to; WORD flags; BOOL aborted; void *maps; const WCHAR *title; } SHOP;

static int find_asaan(WCHAR *p)                 /* on the PATH, or where its setup puts it */
{
    WCHAR *f; if (SearchPathW(0, L"asaan.exe", 0, PATHS, p, &f)) return 1; if (!GetEnvironmentVariableW(L"LOCALAPPDATA", p, PATHS - 50)) return 0;
    lstrcatW(p, L"\\Programs\\Asaan\\asaan.exe"); return is_file(p);
}
static int shell_open(const WCHAR *verb, const WCHAR *file, const WCHAR *args)
{
    INT_PTR (WINAPI *f)(HWND, const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *, int) = from_dll(L"shell32.dll", "ShellExecuteW");
    return f && f(wnd, verb, file, args, 0, SW_SHOWNORMAL) > 32;
}
static const WCHAR filters[] = L"All files\0*.*\0Code files\0*.cs;*.html;*.htm;*.css;*.js;*.jsx;*.ts;*.tsx;*.php;*.json;*.py;*.c;*.h;*.cpp;*.java;*.sql;*.md;*.xml\0";
static int file_dialog(int save, WCHAR *out, int max, const WCHAR *defExt)
{
    BOOL (WINAPI *f)(OFN *) = from_dll(L"comdlg32.dll", save ? "GetSaveFileNameW" : "GetOpenFileNameW"); OFN o; WCHAR here[PATHS];
    if (!f) return 0;
    memset(&o, 0, sizeof o); o.size = sizeof o; o.owner = wnd; o.filter = filters; o.file = out; o.maxFile = max; o.defExt = defExt;
    if (!save && D && D->path) { folder_of(D->path, here); o.dir = here; } else if (*root) o.dir = root;
    o.flags = 0x80000 | 0x800 | 0x8 | 0x4 | (save ? 0x2 : 0x1000 | 0x200);
    return f(&o);
}

typedef HRESULT (WINAPI *Call0)(void *); typedef HRESULT (WINAPI *Call1)(void *, void *); typedef HRESULT (WINAPI *CallN)(void *, DWORD); typedef HRESULT (WINAPI *Call2)(void *, DWORD, void *);
#define VT(o, i) ((*(void ***)(o))[i])
static int folder_dialog(WCHAR *out)
{
    static const GUID cls = { 0xDC1C5A9C, 0xE88A, 0x4dde, { 0xA5, 0xA1, 0x60, 0xF8, 0x2A, 0x20, 0xAE, 0xF7 } }, iid = { 0xd57c7288, 0xd4ad, 0x4768, { 0xbe, 0x02, 0x9d, 0x96, 0x95, 0x32, 0xd9, 0x60 } };
    HRESULT (WINAPI *init)(void *) = from_dll(L"ole32.dll", "OleInitialize"), (WINAPI *make)(const GUID *, void *, DWORD, const GUID *, void **) = from_dll(L"ole32.dll", "CoCreateInstance");
    void (WINAPI *mfree)(void *) = from_dll(L"ole32.dll", "CoTaskMemFree"); static int ready; void *dlg = 0, *item = 0; WCHAR *p = 0; int ok = 0;
    if (!init || !make) return 0;
    if (!ready) { init(0); ready = 1; }
    if (make(&cls, 0, 1, &iid, &dlg) < 0 || !dlg) return 0;
    ((CallN)VT(dlg, 9))(dlg, 0x20 | 0x40 | 0x800); ((Call1)VT(dlg, 17))(dlg, L"Open Folder"); ((Call1)VT(dlg, 18))(dlg, L"Select Folder");
    if (((Call1)VT(dlg, 3))(dlg, wnd) >= 0 && ((Call1)VT(dlg, 20))(dlg, &item) >= 0 && item) {
        if (((Call2)VT(item, 5))(item, 0x80058000, &p) >= 0 && p) { if (lstrlenW(p) < PATHS - 300) { lstrcpyW(out, p); ok = 1; } mfree(p); }
        ((Call0)VT(item, 2))(item);
    }
    ((Call0)VT(dlg, 2))(dlg); return ok;
}

static void error_text(DWORD e, WCHAR *out, int max)
{
    int n = FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, 0, e, 0, out, max, 0);
    while (n && out[n - 1] <= ' ') out[--n] = 0;
    if (!n) _snwprintf(out, max, L"Error %lu", e);
}

/* first text of a new file, by its ending */
static const char *template_for(const WCHAR *path)
{
    switch (lang_of(path)) {
    case L_CS: return "using System;\n\nclass Program\n{\n    static void Main()\n    {\n        Console.WriteLine(\"Hello from Klyntiq!\");\n    }\n}\n";
    case L_HTML: return "<!doctype html>\n<html lang=\"en\">\n<head>\n    <meta charset=\"utf-8\">\n    <meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">\n    <title>New page</title>\n</head>\n<body>\n    <h1>Hello</h1>\n</body>\n</html>\n";
    case L_PHP: return "<?php\necho 'Hello from Klyntiq';\n";
    }
    return "";
}
