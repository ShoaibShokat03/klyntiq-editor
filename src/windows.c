/* Several windows: each one is a Klyntiq of its own, with its own folder, files, terminals and server.
   Every window has a number and keeps its things in session.txt (1) or session-N.txt. Settings go to all windows. */

enum { MAX_WINDOWS = 30, WM_SETTINGS = WM_APP + 24 };
static int slot = 1, parting; static HANDLE slotLock; static WCHAR winName[80];
static void load_session(int k, int how, RECT *r, int *max, WCHAR *folder);

static void session_file(int k, WCHAR *out) { WCHAR n[30]; if (k > 1) _snwprintf(n, 30, L"session-%d.txt", k); else lstrcpyW(n, L"session.txt"); join(out, dataDir, n); }
static void lock_name(int k, WCHAR *out) { if (k > 1) _snwprintf(out, 100, L"%s.%d", winName, k); else lstrcpyW(out, winName); }
static int slot_used(int k) { WCHAR n[100]; HANDLE h; lock_name(k, n); if (!(h = OpenMutexW(0x100000, 0, n))) return 0; CloseHandle(h); return 1; }
static int take_slot(int k)
{
    WCHAR n[100]; HANDLE h; lock_name(k, n); if (!(h = CreateMutexW(0, 0, n))) return 0; if (GetLastError() == ERROR_ALREADY_EXISTS) { CloseHandle(h); return 0; } slotLock = h; slot = k; return 1;
}
static int others_open(void) { int k; for (k = 1; k <= MAX_WINDOWS; k++) if (!(slotLock && k == slot) && slot_used(k)) return 1; return 0; }

/* 0 nothing kept, 1 kept, 2 closed while other windows stayed open */
static int slot_info(int k, WCHAR *folder, FILETIME *when)
{
    WCHAR p[PATHS], *t, *s, *e; int n, enc, len, r = 1; BYTE *b; *folder = 0; session_file(k, p); if (!is_file(p) || !(b = read_file(p, &n, when))) return 0; t = decode(b, n, &enc, &len); free(b); t[len] = 0;
    for (s = t; *s; s = e) { for (e = s; *e && *e != '\n'; e++) ; if (*e) *e++ = 0; if (*s == 'X') r = 2; else if (*s == 'R' && s[1]) lstrcpynW(folder, s + 2, PATHS - 300); }
    free(t); return r;
}
static int newest_slot(FILETIME *best) { WCHAR p[PATHS]; FILETIME t; int k, at = 0; WIN32_FILE_ATTRIBUTE_DATA a; for (k = 1; k <= MAX_WINDOWS; k++) { session_file(k, p); if (!GetFileAttributesExW(p, GetFileExInfoStandard, &a)) continue; t = a.ftLastWriteTime; if (!at || CompareFileTime(&t, best) > 0) { *best = t; at = k; } } return at; }

static int start_window(const WCHAR *folder, int k)          /* k: the number of a window that comes back, or 0 */
{
    STARTUPINFOW s; PROCESS_INFORMATION r; WCHAR *c = malloc((3 * PATHS + 100) * 2), e[PATHS], n[40] = L""; int ok; if (!c) return 0; GetModuleFileNameW(0, e, PATHS); if (k) _snwprintf(n, 40, L" --slot %d", k);
    _snwprintf(c, 3 * PATHS + 100, L"\"%s\" --data \"%s\"%s%s%s%s%s", e, dataDir, testing ? L" --test" : L"", n, folder && *folder ? L" \"" : L"", folder ? folder : L"", folder && *folder ? L"\"" : L""); c[3 * PATHS + 99] = 0;
    memset(&s, 0, sizeof s); s.cb = sizeof s; ok = CreateProcessW(e, c, 0, 0, 0, 0, 0, 0, &s, &r); free(c); if (!ok) return 0; AllowSetForegroundWindow(r.dwProcessId); CloseHandle(r.hThread); CloseHandle(r.hProcess); return 1;
}
static void new_window(const WCHAR *folder) { if (!start_window(folder, 0)) say(L"The new window could not be opened."); }

/* Which window is this one going to be? Gives 0 when there is none left. blank: nothing comes back in it. */
static int choose_slot(const WCHAR *first, int *blank)
{
    WCHAR f[PATHS]; FILETIME t, best; int k, cold = !others_open(), mine = 0, back; *blank = 0;
    if (cold && newest_slot(&best)) {           /* the windows that were open at the end come back. An update and Windows close them all at once */
        ULONGLONG end = (ULONGLONG)best.dwHighDateTime << 32 | best.dwLowDateTime;
        for (k = 1; k <= MAX_WINDOWS; k++) {
            if (!(back = slot_info(k, f, &t)) || (back == 2 && end - ((ULONGLONG)t.dwHighDateTime << 32 | t.dwLowDateTime) > 50000000)) continue;
            if (!mine) mine = take_slot(k); else start_window(0, k);
        }
        if (mine) return 1;
    }
    for (k = 1; k <= MAX_WINDOWS; k++)          /* a closed window with unsaved text comes back first, so the text is never lost */
        if (!slot_used(k) && slot_info(k, f, &t) == 1 && (!*first || (is_dir(first) && !lstrcmpiW(f, first))) && take_slot(k)) return 1;
    *blank = 1; for (k = 1; k <= MAX_WINDOWS; k++) if (!slot_used(k) && slot_info(k, f, &t) != 1 && take_slot(k)) return 1; return 0;
}

/* ---------- talking to the other windows ---------- */
static HWND wins[MAX_WINDOWS]; static int nWindows;
static BOOL CALLBACK window_one(HWND h, LPARAM x) { WCHAR c[80]; if (h != wnd && nWindows < MAX_WINDOWS && GetClassNameW(h, c, 80) && !lstrcmpW(c, winName)) wins[nWindows++] = h; return 1; }
static void find_windows(void) { nWindows = 0; EnumWindows(window_one, 0); }      /* the one used last comes first */
static int send_path(HWND h, int what, const WCHAR *p) { COPYDATASTRUCT c; DWORD_PTR r = 0; c.dwData = what; c.cbData = (lstrlenW(p) + 1) * 2; c.lpData = (void *)p; return SendMessageTimeoutW(h, WM_COPYDATA, 0, (LPARAM)&c, 2, 5000, &r) ? (int)r : 0; }
static int hand_over(const WCHAR *p)            /* a file goes to the window with its folder, or the last one. A folder that is open already is shown */
{
    int i, tries, dir = is_dir(p); HWND to = 0; DWORD id; if (!*p) return 0;
    for (tries = 0; tries < 40; tries++) { find_windows(); if (nWindows || dir) break; Sleep(100); }
    for (i = 0; i < nWindows && !to; i++) if (send_path(wins[i], 9, p) == 2) to = wins[i]; if (!to && !dir && nWindows) to = wins[0]; if (!to) return 0;
    GetWindowThreadProcessId(to, &id); AllowSetForegroundWindow(id); return send_path(to, dir ? 8 : 7, p) != 0;
}

static unsigned lastSig;
static unsigned settings_sig(void)              /* changes when a setting that all windows share changes */
{
    int v[13], i, k; unsigned h = 7; const WCHAR *s; v[0] = autoSave; v[1] = sugAuto; v[2] = askDelete; v[3] = liveOn; v[4] = portWanted; v[5] = newTab; v[6] = upAuto; v[7] = upHour; v[8] = mapOn; v[9] = codeSize; v[10] = wrapOn; v[11] = chkOn; v[12] = fmtOn;
    for (i = 0; i < 13; i++) h = h * 31 + v[i]; for (i = 0; i < nRecent + 2; i++) { for (s = i < nRecent ? recent[i] : i == nRecent ? upWas : newHome, k = 0; s[k]; k++) h = h * 31 + s[k]; h = h * 31 + 1; } return h;
}
static void share_settings(void)                /* after they were written */
{
    unsigned s = settings_sig(); int i; DWORD_PTR r; if (s == lastSig) return; lastSig = s; find_windows(); for (i = 0; i < nWindows; i++) SendMessageTimeoutW(wins[i], WM_SETTINGS, slot, 0, 2, 500, &r);
}
static void zoom(int size);
static void take_settings(int k)
{
    int size = codeSize, now; WCHAR was[20]; lstrcpyW(was, upWas); load_session(k, 2, 0, 0, 0); now = codeSize; codeSize = size; if (now != size) zoom(now); lastSig = settings_sig(); redraw();
    if (lstrcmpW(was, upWas)) SetTimer(wnd, T_UPDATE, 1000, 0);      /* another window saw a new version, so the button turns blue here too */
}

static void window_title(void)                  /* the taskbar and Alt+Tab show which window is which */
{
    static WCHAR was[300]; WCHAR t[300]; _snwprintf(t, 300, L"%.120s%s%.120s%sKlyntiq", D ? doc_name(D) : L"", D ? L" - " : L"", *root ? leaf(root) : L"", *root ? L" - " : L""); t[299] = 0; if (lstrcmpW(t, was)) { lstrcpyW(was, t); SetWindowTextW(wnd, t); }
}
