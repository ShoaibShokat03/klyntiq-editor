/* Git marks beside the line numbers and the branch name at the bottom. Included by main.c.
   The branch comes from the files in .git. Only the last committed text of an open file is asked from git.exe, in the background; the comparing is done here. */

enum { WM_GIT = WM_APP + 25 };
typedef struct { WCHAR path[PATHS]; unsigned *h; int n, ok, want, len; WCHAR *text; } GitBase;      /* want: the text itself is needed too, see diff.c */
typedef struct { int o, no, n, nn; } Hunk;      /* no old lines at o became nn new lines at n */
static void diff_got(GitBase *g), diff_ask(Doc *d);
static WCHAR gitExe[PATHS]; static int gitLooked; static unsigned gitSig;

static int on_path(const WCHAR *name, WCHAR *out)            /* only from the PATH, never from the project folder */
{
    WCHAR *all, *s, *e; DWORD n; *out = 0; n = GetEnvironmentVariableW(L"PATH", 0, 0); if (!n || !(all = calloc(n + 2, 2))) return 0; GetEnvironmentVariableW(L"PATH", all, n + 1);
    for (s = all; *s; s = e) {
        WCHAR c; for (e = s; *e && *e != ';'; e++) ; c = *e; *e = 0; if (*s == '"') { s++; if (e > s && e[-1] == '"') e[-1] = 0; }
        if (lstrlenW(s) > 2 && s[1] == ':' && s[2] == '\\' && join(out, s, name) && is_file(out)) break; *out = 0; if (c) e++;
    }
    free(all); return *out != 0;
}
static const WCHAR *git_exe(void) { if (!gitLooked) { gitLooked = 1; on_path(L"git.exe", gitExe); } return *gitExe ? gitExe : 0; }
static int git_dir(const WCHAR *from, WCHAR *out)             /* the .git folder that belongs to a folder */
{
    WCHAR d[PATHS], up[PATHS], p[PATHS]; char b[PATHS]; FILE *f; int n; lstrcpynW(d, from, PATHS);
    for (;;) {
        if (join(p, d, L".git")) {
            if (is_dir(p)) { lstrcpyW(out, p); return 1; }
            if (is_file(p) && (f = _wfopen(p, L"rb"))) {      /* a worktree or submodule: "gitdir: path" */
                n = (int)fread(b, 1, PATHS - 1, f); fclose(f); b[n] = 0; while (n && (b[n - 1] == '\n' || b[n - 1] == '\r')) b[--n] = 0; if (strncmp(b, "gitdir: ", 8)) return 0;
                if (!MultiByteToWideChar(CP_UTF8, 0, b + 8, -1, up, PATHS)) return 0; for (n = 0; up[n]; n++) if (up[n] == '/') up[n] = '\\'; if (up[1] == ':') lstrcpyW(out, up); else if (!join(out, d, up)) return 0; return is_dir(out);
            }
        }
        folder_of(d, up); if (!*up || !lstrcmpiW(up, d)) return 0; lstrcpyW(d, up);
    }
}
static void read_branch(void)
{
    WCHAR g[PATHS], p[PATHS], from[PATHS]; char b[300]; FILE *f; int n; *branch = 0; if (D && D->path) folder_of(D->path, from); else lstrcpyW(from, root); if (!*from || !git_dir(from, g) || !join(p, g, L"HEAD") || !(f = _wfopen(p, L"rb"))) return;
    n = (int)fread(b, 1, 299, f); fclose(f); b[n] = 0; while (n && (b[n - 1] == '\n' || b[n - 1] == '\r')) b[--n] = 0;
    if (!strncmp(b, "ref: refs/heads/", 16)) MultiByteToWideChar(CP_UTF8, 0, b + 16, -1, branch, 200); else { b[n > 7 ? 7 : n] = 0; MultiByteToWideChar(CP_UTF8, 0, b, -1, branch, 200); } branch[199] = 0;
}

static unsigned line_hash(const WCHAR *t, int n) { unsigned h = 2166136261u; while (n--) h = (h ^ *t++) * 16777619u; return h; }
static DWORD WINAPI git_thread(void *arg)
{
    GitBase *g = arg; WCHAR dir[PATHS], *c = malloc((3 * PATHS + 100) * 2); SECURITY_ATTRIBUTES sa; HANDLE r = 0, w = 0, nul = 0; STARTUPINFOW s; PROCESS_INFORMATION p; BYTE *b = 0; int n = 0, cap = 0, i, a, enc, len; DWORD got, code = 1; WCHAR *t;
    folder_of(g->path, dir); sa.nLength = sizeof sa; sa.lpSecurityDescriptor = 0; sa.bInheritHandle = 1; memset(&s, 0, sizeof s); s.cb = sizeof s;
    if (c && CreatePipe(&r, &w, &sa, 0)) {
        SetHandleInformation(r, 1, 0); nul = CreateFileW(L"NUL", GENERIC_READ | GENERIC_WRITE, 3, &sa, OPEN_EXISTING, 0, 0); s.dwFlags = STARTF_USESTDHANDLES; s.hStdOutput = w; s.hStdInput = s.hStdError = nul;
        _snwprintf(c, 3 * PATHS + 100, L"\"%s\" --no-pager --no-optional-locks cat-file blob \"HEAD:./%s\"", gitExe, leaf(g->path)); c[3 * PATHS + 99] = 0;
        if (CreateProcessW(gitExe, c, 0, 0, 1, 0x08000000, 0, dir, &s, &p)) {      /* no window */
            CloseHandle(w); w = 0; b = grow(b, 65536, &cap, 1); while (n < 20 << 20 && ReadFile(r, b + n, cap - n - 2, &got, 0) && got) { n += got; if (cap - n < 32768) b = grow(b, cap * 2, &cap, 1); }
            if (n >= 20 << 20) TerminateProcess(p.hProcess, 1); WaitForSingleObject(p.hProcess, 10000); GetExitCodeProcess(p.hProcess, &code); CloseHandle(p.hThread); CloseHandle(p.hProcess);
        }
    }
    if (r) CloseHandle(r); if (w) CloseHandle(w); if (nul && nul != INVALID_HANDLE_VALUE) CloseHandle(nul); free(c);
    if (!code && b) {
        t = decode(b, n, &enc, &len); cap = 0; for (i = a = 0; i <= len; i++) if (i == len || t[i] == '\n') { int e = i; if (e > a && t[e - 1] == '\r') e--; g->h = grow(g->h, g->n + 1, &cap, 4); g->h[g->n++] = line_hash(t + a, e - a); a = i + 1; } if (g->want) { g->text = t; g->len = len; } else free(t); g->ok = 1;
    }
    free(b); if (!PostMessageW(wnd, WM_GIT, 0, (LPARAM)g)) { free(g->text); free(g->h); free(g); } return 0;
}
static void git_ask(Doc *d)
{
    GitBase *g; WCHAR dir[PATHS], x[PATHS]; if (!d || !d->path || d->view || d->gitAsked == gitSig || lstrlenW(d->path) > 1000) return; d->gitAsked = gitSig; folder_of(d->path, dir);
    if (!git_dir(dir, x) || !git_exe() || !(g = calloc(1, sizeof *g))) { free(d->gitH); d->gitH = 0; d->gitN = 0; d->gitVer = 0; return; } lstrcpyW(g->path, d->path); start_thread(git_thread, g);
}

/* Which lines are different? Gives the number of blocks. Myers' way of comparing, on the part between the equal start and end. */
static int compare(const unsigned *o, int no, const unsigned *q, int nq, Hunk **out)
{
    int i, j, a = 0, n, m, max, k, dd = 0, found = 0, *v = 0, **trail = 0, nT = 0, nB = 0, cap = 0; BYTE *x, *y; Hunk *b = 0;
    n = no; m = nq; while (a < n && a < m && o[a] == q[a]) a++; while (n > a && m > a && o[n - 1] == q[m - 1]) { n--; m--; } o += a; n -= a; m -= a;
    x = calloc(n + 1, 1); y = calloc(m + 1, 1);              /* 1: this line stayed */
    max = n + m < 1500 ? n + m : 1500; v = calloc(2 * max + 3, 4); trail = calloc(max + 1, sizeof *trail);
    if (x && y && v && trail && n && m) for (dd = 0; dd <= max && !found; dd++) {
        if (!(trail[nT] = malloc((2 * dd + 3) * 4))) break; memcpy(trail[nT++], v + max + 1 - dd - 1, (2 * dd + 3) * 4);      /* what was known before this step */
        for (k = -dd; k <= dd; k += 2) {
            int *z = v + max + 1; i = k == -dd || (k != dd && z[k - 1] < z[k + 1]) ? z[k + 1] : z[k - 1] + 1; j = i - k; while (i < n && j < m && o[i] == q[a + j]) { i++; j++; } z[k] = i; if (i >= n && j >= m) { found = 1; break; }
        }
    }
    if (found) for (i = n, j = m, dd = nT - 1; dd >= 0; dd--) {
        int *z = trail[dd] + dd + 1, pk, pi, pj; k = i - j; pk = k == -dd || (k != dd && z[k - 1] < z[k + 1]) ? k + 1 : k - 1; pi = dd ? z[pk] : 0; pj = dd ? pi - pk : 0;
        while (i > pi && j > pj) { i--; j--; x[i] = y[j] = 1; } if (dd) { i = pi; j = pj; }
    }
    if (x && y) for (i = j = 0; i < n || j < m;) {               /* a block without equal lines: gone, new, or both */
        int gone = 0, came = j; while (i < n && !x[i]) { i++; gone++; } while (j < m && !y[j]) j++;
        if (gone || j > came) { b = grow(b, nB + 1, &cap, sizeof *b); b[nB].o = a + i - gone; b[nB].no = gone; b[nB].n = a + came; b[nB++].nn = j - came; }
        while (i < n && j < m && x[i] && y[j]) { i++; j++; } if (i < n && j >= m && x[i]) break;
    }
    for (i = 0; i < nT; i++) free(trail[i]); free(trail); free(v); free(x); free(y); *out = b; return nB;
}
static void git_compare(Doc *d)                 /* lines that are new, changed, or have deleted lines above them */
{
    int i, k, n; unsigned *q; Hunk *b = 0; if (d->gitVer == d->ver) return; d->gitVer = d->ver; for (i = 0; i < d->nL; i++) d->L[i].mark &= ~MARK_ALL; if (!d->gitH || d->nL > 200000 || !(q = malloc(d->nL * 4))) return;
    for (i = 0; i < d->nL; i++) q[i] = line_hash(d->L[i].t, d->L[i].n); n = compare(d->gitH, d->gitN, q, d->nL, &b); free(q);
    for (i = 0; i < n; i++) { for (k = 0; k < b[i].nn; k++) d->L[b[i].n + k].mark |= b[i].no ? MARK_CHANGED : MARK_NEW; if (!b[i].nn) { if (b[i].n < d->nL) d->L[b[i].n].mark |= MARK_GONE; else d->L[d->nL - 1].mark |= MARK_GONE_END; } }
    free(b);
}

static void git_got(GitBase *g)
{
    Doc *d; if (g->want) { diff_got(g); return; } d = find_doc(g->path); if (!d) { free(g->h); free(g); return; } free(d->gitH); d->gitH = g->ok ? g->h : 0; d->gitN = g->ok ? g->n : 0; if (!g->ok) free(g->h); free(g); d->gitVer = 0; git_compare(d); if (d == dfNew) diff_ask(d); redraw();
}
static void git_look(void)                      /* every two seconds: another branch or a new commit? */
{
    static WCHAR was[200]; static Doc *wasD; WCHAR from[PATHS], g[PATHS], p[PATHS]; static const WCHAR *f[] = { L"HEAD", L"logs\\HEAD", L"index" }; WIN32_FILE_ATTRIBUTE_DATA q; unsigned s = 7; int i;
    if (D && D->path) folder_of(D->path, from); else lstrcpyW(from, root); if (*from && git_dir(from, g)) { for (i = 0; g[i]; i++) s = s * 31 + g[i]; for (i = 0; i < 3; i++) if (join(p, g, f[i]) && GetFileAttributesExW(p, GetFileExInfoStandard, &q)) s = s * 31 + q.ftLastWriteTime.dwLowDateTime;
        _snwprintf(from, PATHS, L"refs\\heads\\%s", branch); for (i = 0; from[i]; i++) if (from[i] == '/') from[i] = '\\'; if (*branch && join(p, g, from) && GetFileAttributesExW(p, GetFileExInfoStandard, &q)) s = s * 31 + q.ftLastWriteTime.dwLowDateTime; }      /* git moves the branch last, so looking a moment too early is made good */
    if (!s) s = 1; if (s != gitSig || D != wasD) { gitSig = s; wasD = D; read_branch(); if (lstrcmpW(was, branch)) { lstrcpyW(was, branch); redraw(); } } git_ask(D); if (E) git_ask(E);
}
