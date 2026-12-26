/* Updates: asks GitHub for the newest release, downloads its setup, checks it and starts it. The setup closes Klyntiq, replaces it and opens it again. */
#define REPO L"https://github.com/ShoaibShokat03/klyntiq-editor/releases"
#define REPO_API L"https://api.github.com/repos/ShoaibShokat03/klyntiq-editor/releases/latest"
enum { MAX_SETUP = 60000000 };
typedef struct { WCHAR version[20], url[400]; char hash[65]; int size, status, asked; } Release;
static Release upNew;

static int hour_now(void) { FILETIME f; GetSystemTimeAsFileTime(&f); return (int)((((ULONGLONG)f.dwHighDateTime << 32) | f.dwLowDateTime) / 36000000000ULL); }
static int newer(const WCHAR *a, const WCHAR *b)          /* 1.10 is newer than 1.9 */
{
    while (*a || *b) { WCHAR *x, *y; unsigned long m = wcstoul(a, &x, 10), n = wcstoul(b, &y, 10); if (m != n) return m > n; if (x == a && y == b) return 0; a = *x == '.' ? x + 1 : L""; b = *y == '.' ? y + 1 : L""; }
    return 0;
}
static const char *value_of(const char *s, const char *key)      /* the value that follows "key": */
{
    char q[60]; sprintf(q, "\"%s\"", key); while (s && (s = strstr(s, q))) { s += strlen(q); while (*s == ' ' || *s == '\n' || *s == '\r') s++; if (*s == ':') { s++; while (*s == ' ' || *s == '\n' || *s == '\r') s++; return s; } } return 0;
}
static int quoted(const char *s, char *out, int size) { int n = 0; *out = 0; if (!s || *s != '"') return 0; for (s++; *s && *s != '"'; s++) { if (*s == '\\' || n >= size - 1) return *out = 0; out[n++] = *s; } out[n] = 0; return n; }
static const WCHAR *up_base(void) { static WCHAR u[300]; return testing && GetEnvironmentVariableW(L"KLYNTIQ_UPDATE", u, 300) ? u : 0; }      /* a server on this PC, for the tests */

static void read_release(char *b, Release *r)
{
    char t[400], name[60]; const char *a = b, *v; int i; if (!quoted(value_of(b, "tag_name"), t, 20)) return; v = *t == 'v' ? t + 1 : t; for (i = 0; v[i]; i++) if (!(v[i] >= '0' && v[i] <= '9') && v[i] != '.') return;
    if (!*v) return; _snwprintf(r->version, 20, L"%S", v);
    while ((a = value_of(a, "name"))) {
        if (!quoted(a, name, 60) || strcmp(name, "KlyntiqSetup.exe")) continue;
        v = value_of(a, "size"); r->size = v ? atoi(v) : 0; if (quoted(value_of(a, "digest"), t, 90) == 71 && !strncmp(t, "sha256:", 7)) strcpy(r->hash, t + 7);
        if (quoted(value_of(a, "browser_download_url"), t, 390)) _snwprintf(r->url, 400, L"%S", t);
        if (wcsncmp(r->url, up_base() ? up_base() : REPO L"/download/", up_base() ? lstrlenW(up_base()) : lstrlenW(REPO L"/download/")) || r->size < 1000 || r->size > MAX_SETUP) *r->url = 0;
        break;
    }
    if (!*r->url) *r->version = 0;          /* a release without its setup is not offered */
}
static DWORD WINAPI check_thread(void *arg)
{
    Release *r = arg; WCHAR u[340]; char *b = malloc(400000); lstrcpyW(u, REPO_API); if (up_base()) { lstrcpyW(u, up_base()); lstrcatW(u, L"/latest"); }
    if (b) { r->status = net(L"GET", u, L"Accept: application/vnd.github+json", 0, 20000, b, 400000, 0, 0); if (r->status == 200) read_release(b, r); free(b); }
    PostMessageW(wnd, WM_UPDATE, 0, (LPARAM)r); return 0;
}
static void up_text(const WCHAR *s) { lstrcpynW(upWhat, s, 200); lstrcpyW(upButton, upState == UP_READY ? L"Update" : upState == UP_NONE ? L"Check" : L"Wait..."); redraw(); }
static void up_check(int asked)
{
    Release *r; if (upState != UP_NONE || !(r = calloc(1, sizeof *r))) return; r->asked = asked; upState = UP_CHECKING; if (asked) { up_text(L"Looking for a new version..."); say(L"Looking for a new version..."); } start_thread(check_thread, r);
}
static void up_checked(Release *r)
{
    WCHAR t[200]; upState = UP_NONE;
    if (!*r->version) { up_text(r->asked ? L"Klyntiq " VERSION L". GitHub did not answer. Check your internet and try again later." : L"You have Klyntiq " VERSION L"."); if (r->asked) say(L"Could not look for a new version. Check your internet and try again later."); }
    else {
        upHour = hour_now(); lstrcpyW(upWas, r->version); if (newer(r->version, VERSION)) { upNew = *r; upState = UP_READY; _snwprintf(t, 200, L"Klyntiq %s is ready. You have " VERSION L".", r->version); up_text(t); if (r->asked) { say(L"Klyntiq %s is ready. Press Update at the top.", r->version); } }
        else { up_text(L"You have the newest version, " VERSION L"."); if (r->asked) say(L"You have the newest version, " VERSION L"."); }
        SetTimer(wnd, T_IDLE, 1000, 0);
    }
    free(r);
}

/* ---------- downloading and starting the setup ---------- */
static int right_file(BYTE *b, int n, const char *want)       /* the SHA-256 of the file is the one GitHub gives */
{
    LONG (WINAPI *open)(void **, const WCHAR *, const WCHAR *, ULONG) = from_dll(L"bcrypt.dll", "BCryptOpenAlgorithmProvider"), (WINAPI *hash)(void *, void *, ULONG, void *, ULONG, void *, ULONG) = from_dll(L"bcrypt.dll", "BCryptHash"), (WINAPI *shut)(void *, ULONG) = from_dll(L"bcrypt.dll", "BCryptCloseAlgorithmProvider");
    BYTE h[32]; char s[65]; void *a = 0; int i, ok; if (!open || !hash || !shut || open(&a, L"SHA256", 0, 0)) return 0; ok = !hash(a, 0, 0, b, n, h, 32); shut(a, 0); for (i = 0; i < 32; i++) sprintf(s + 2 * i, "%02x", h[i]); return ok && !_stricmp(s, want);
}
static void up_step(int n) { int p = (int)((LONGLONG)n * 100 / upNew.size); if (p != upShare) { upShare = p; PostMessageW(wnd, WM_UPDATE, 1, 0); } }
static void up_place(WCHAR *p) { GetTempPathW(PATHS - 60, p); lstrcatW(p, L"KlyntiqUpdate"); CreateDirectoryW(p, 0); lstrcatW(p, L"\\KlyntiqSetup.exe"); }
static DWORD WINAPI load_thread(void *x)
{
    BYTE *b = malloc(upNew.size + 2); WCHAR p[PATHS]; int n = 0, status = b ? net(L"GET", upNew.url, 0, 0, 30000, (char *)b, upNew.size + 2, &n, up_step) : 0; const WCHAR *why = 0;
    if (status != 200 || n < upNew.size) why = L"The update could not be downloaded. Check your internet and try again."; else if (n != upNew.size || b[0] != 'M' || !right_file(b, n, upNew.hash)) why = L"The downloaded file is not the right one, so it was not used. Try again later.";
    else { up_place(p); if (!put_file(p, b, n)) why = L"The update could not be saved. Check that the disk is not full."; }
    free(b); PostMessageW(wnd, WM_UPDATE, 2, (LPARAM)why); return 0;
}
static int up_can(void) { WCHAR p[PATHS]; join(p, exeDir, L"src\\main.c"); if (is_file(p)) return 0; join(p, exeDir, L"Uninstall.exe"); return is_file(p) && *upNew.url && upNew.hash[0] && from_dll(L"bcrypt.dll", "BCryptHash"); }      /* only a copy that the setup made */
static void up_go(void)                         /* the Update button, the menu and the settings. One click is enough; it only asks when something is running that would stop */
{
    WCHAR m[400]; int stops = server_on(), i; for (i = 0; i < nTerms; i++) if (has_child(terms[i]->pid)) stops = 1; if (upState == UP_NONE) { up_check(1); return; } if (upState != UP_READY) return;
    if (!up_can()) { if (testing) say(L"release page"); else if (shell_open(0, REPO L"/latest", 0)) say(L"Download the new setup from the page in your browser."); return; }
    _snwprintf(m, 400, L"Update Klyntiq from " VERSION L" to %s?\n\nThis stops the programs in your terminals and the HTTP server. Your open files, unsaved text and settings are kept.", upNew.version);
    if (stops && !testing && MessageBoxW(wnd, m, L"Update Klyntiq", MB_OKCANCEL | MB_ICONINFORMATION) != IDOK) return;
    upShare = 0; upState = UP_LOADING; up_text(L"Downloading the update..."); start_thread(load_thread, 0);
}
static void up_loaded(const WCHAR *why)
{
    STARTUPINFOW s; PROCESS_INFORMATION r; WCHAR p[PATHS], c[2 * PATHS + 40]; upState = UP_READY; if (why) { up_text(why); say(L"%s", why); return; }
    up_place(p); _snwprintf(c, 2 * PATHS + 40, L"\"%s\" /update /dir \"%s\"", p, exeDir); memset(&s, 0, sizeof s); s.cb = sizeof s; auto_save(); save_session();
    if (!CreateProcessW(p, c, 0, 0, 0, 0, 0, 0, &s, &r)) { up_text(L"The update could not be started. Try again."); say(L"The update could not be started. Windows or an antivirus program stopped it."); return; }
    AllowSetForegroundWindow(r.dwProcessId); CloseHandle(r.hThread); CloseHandle(r.hProcess); upState = UP_STARTING; up_text(L"Installing the update..."); SetTimer(wnd, T_UPDATE, 30000, 0);
}
static void up_timer(void)                      /* a few seconds after the start, then every hour */
{
    SetTimer(wnd, T_UPDATE, 3600000, 0); if (upState == UP_STARTING) { upState = UP_READY; up_text(L"The update was not installed. Try again."); return; }      /* the setup closes this window long before */
    if (upState == UP_NONE) { WCHAR p[PATHS]; up_place(p); DeleteFileW(p); }
    if (upAuto && upState == UP_NONE && (!testing || up_base()) && (hour_now() - upHour >= 3 || hour_now() < upHour || newer(upWas, VERSION))) up_check(0);
}
