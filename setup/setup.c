/* The setup window of Klyntiq. With the program inside it installs; without it (Uninstall.exe) it removes.
   Everything is for the current user only, so Windows does not ask for an administrator.
   KlyntiqSetup.exe /quiet [/dir "folder"] [/desktop] [/menu]      installs without a window       /update: the same without new shortcuts, and starts Klyntiq again      Uninstall.exe /quiet [/all]      removes without a window */
#define UNICODE
#define _UNICODE
#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include "../src/missing.h"
#ifndef APP
#define APP L"Klyntiq"
#endif
#include "../src/version.h"
#define PATHS 600
#define HKCU ((HANDLE)(INT_PTR)(int)0x80000001)
#define UNKEY L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\" APP

enum { I_DIR = 100, I_BROWSE, I_START, I_DESK, I_MENU, I_GO, I_CANCEL, I_RUN, I_DATA };
static HINSTANCE me; static HWND wnd, ctl[200]; static HFONT normal, big; static int dpi = 96, removing, done, quiet; static WCHAR dir[PATHS], self[PATHS];
#define S(x) MulDiv((x), dpi, 96)

static void *from_dll(const WCHAR *dll, const char *name) { HMODULE m = LoadLibraryW(dll); return m ? (void *)GetProcAddress(m, name) : 0; }
static void join(WCHAR *out, const WCHAR *a, const WCHAR *b) { WCHAR t[PATHS]; int n; lstrcpynW(t, a, PATHS); n = lstrlenW(t); if (n && t[n - 1] == '\\') t[n - 1] = 0; _snwprintf(out, PATHS, L"%s\\%s", t, b); out[PATHS - 1] = 0; }
static int exists(const WCHAR *p) { return GetFileAttributesW(p) != 0xFFFFFFFF; }
static int fail(const WCHAR *what, const WCHAR *p) { WCHAR t[PATHS + 200]; _snwprintf(t, PATHS + 200, L"%s\n\n%s", what, p); t[PATHS + 199] = 0; if (!quiet) MessageBoxW(wnd, t, APP L" setup", MB_ICONERROR); return 0; }

/* ---------- registry, special folders, shortcuts ---------- */
static LONG (WINAPI *regMake)(HANDLE, const WCHAR *, DWORD, WCHAR *, DWORD, DWORD, void *, HANDLE *, DWORD *), (WINAPI *regPut)(HANDLE, const WCHAR *, DWORD, DWORD, const BYTE *, DWORD), (WINAPI *regClose)(HANDLE), (WINAPI *regDrop)(HANDLE, const WCHAR *), (WINAPI *regGet)(HANDLE, const WCHAR *, const WCHAR *, DWORD, DWORD *, void *, DWORD *);
static HRESULT (WINAPI *folderPath)(HWND, int, HANDLE, DWORD, WCHAR *);
static void load_parts(void)
{
    const WCHAR *a = L"advapi32.dll"; HRESULT (WINAPI *init)(void *) = from_dll(L"ole32.dll", "OleInitialize");
    regMake = from_dll(a, "RegCreateKeyExW"); regPut = from_dll(a, "RegSetValueExW"); regClose = from_dll(a, "RegCloseKey"); regDrop = from_dll(a, "RegDeleteTreeW"); regGet = from_dll(a, "RegGetValueW");
    folderPath = from_dll(L"shell32.dll", "SHGetFolderPathW"); if (init) init(0); LoadLibraryW(L"comctl32.dll");
}
static int reg_text(const WCHAR *key, const WCHAR *name, const WCHAR *v) { HANDLE k; int ok; if (regMake(HKCU, key, 0, 0, 0, KEY_WRITE, 0, &k, 0)) return 0; ok = !regPut(k, name, 0, REG_SZ, (BYTE *)v, 2 * lstrlenW(v) + 2); regClose(k); return ok; }
static void reg_number(const WCHAR *key, const WCHAR *name, DWORD v) { HANDLE k; if (regMake(HKCU, key, 0, 0, 0, KEY_WRITE, 0, &k, 0)) return; regPut(k, name, 0, REG_DWORD, (BYTE *)&v, 4); regClose(k); }

static void link_name(int desktop, WCHAR *out) { WCHAR p[MAX_PATH] = L""; folderPath(0, desktop ? 0x10 : 2, 0, 0, p); if (*p) join(out, p, APP L".lnk"); else *out = 0; }
typedef struct { void **f; } Com;
static int make_link(const WCHAR *link, const WCHAR *exe)
{
    static const GUID cls = { 0x21401, 0, 0, { 0xC0, 0, 0, 0, 0, 0, 0, 0x46 } }, one = { 0x214F9, 0, 0, { 0xC0, 0, 0, 0, 0, 0, 0, 0x46 } }, two = { 0x10B, 0, 0, { 0xC0, 0, 0, 0, 0, 0, 0, 0x46 } };
    HRESULT (WINAPI *create)(const GUID *, void *, DWORD, const GUID *, void **) = from_dll(L"ole32.dll", "CoCreateInstance"); Com *s = 0, *p = 0; HRESULT r;
    if (!*link || !create || create(&cls, 0, 1, &one, (void **)&s) < 0) return 0;
    ((HRESULT (WINAPI *)(Com *, const WCHAR *))s->f[20])(s, exe); ((HRESULT (WINAPI *)(Com *, const WCHAR *))s->f[9])(s, dir); ((HRESULT (WINAPI *)(Com *, const WCHAR *))s->f[7])(s, L"Small, fast code editor"); ((HRESULT (WINAPI *)(Com *, const WCHAR *, int))s->f[17])(s, exe, 0);
    r = ((HRESULT (WINAPI *)(Com *, const GUID *, void **))s->f[0])(s, &two, (void **)&p);
    if (r >= 0) { r = ((HRESULT (WINAPI *)(Com *, const WCHAR *, BOOL))p->f[6])(p, link, 1); ((ULONG (WINAPI *)(Com *))p->f[2])(p); }
    ((ULONG (WINAPI *)(Com *))s->f[2])(s); return r >= 0;
}
/* A shortcut is removed only when it starts the program in this folder, so another copy keeps its own. */
static void drop_link(const WCHAR *link)
{
    HANDLE f = CreateFileW(link, GENERIC_READ, 7, 0, OPEN_EXISTING, 0, 0); BYTE *b; DWORD n = 0; WCHAR exe[PATHS]; int i, len, mine = 0; if (f == INVALID_HANDLE_VALUE) return;
    b = calloc(1, 65536); ReadFile(f, b, 65536, &n, 0); CloseHandle(f); join(exe, dir, L"Klyntiq.exe"); len = lstrlenW(exe);
    for (i = 0; i + 2 * len <= (int)n && !mine; i++) mine = !_wcsnicmp((WCHAR *)(b + i), exe, len);
    if (!mine) { char s[PATHS * 2]; len = WideCharToMultiByte(0, 0, exe, -1, s, sizeof s, 0, 0) - 1; for (i = 0; i + len <= (int)n && !mine; i++) mine = !_strnicmp((char *)b + i, s, len); }
    free(b); if (mine) DeleteFileW(link);
}

/* ---------- closing a running Klyntiq from this folder. It keeps unsaved text by itself ---------- */
static WCHAR busyExe[PATHS]; static int busy;
static BOOL CALLBACK close_one(HWND h, LPARAM ask)
{
    static BOOL (WINAPI *image)(HANDLE, DWORD, WCHAR *, DWORD *); WCHAR c[40], p[PATHS], a[PATHS], b[PATHS]; DWORD id, n = PATHS; HANDLE q; if (!GetClassNameW(h, c, 40) || wcsncmp(c, L"Klyntiq.", 8)) return 1;
    if (!image) image = from_dll(L"kernel32.dll", "QueryFullProcessImageNameW"); GetWindowThreadProcessId(h, &id); if (!image || !(q = OpenProcess(0x1000, 0, id))) return 1;
    if (image(q, 0, p, &n)) { if (!GetLongPathNameW(p, a, PATHS)) lstrcpynW(a, p, PATHS); if (!GetLongPathNameW(busyExe, b, PATHS)) lstrcpynW(b, busyExe, PATHS); if (!lstrcmpiW(a, b)) { busy = 1; if (ask) PostMessageW(h, WM_CLOSE, 0, 0); } } CloseHandle(q); return 1;
}
static int close_app(void)
{
    int i; join(busyExe, dir, L"Klyntiq.exe"); if (!exists(busyExe)) return 1;
    for (i = 0; i < 100; i++) { busy = 0; EnumWindows(close_one, i == 0); if (!busy) break; Sleep(100); } if (i == 100) return 0;
    for (i = 0; i < 50; i++) { HANDLE f = CreateFileW(busyExe, GENERIC_WRITE, 7, 0, OPEN_EXISTING, 0, 0); if (f != INVALID_HANDLE_VALUE) { CloseHandle(f); return 1; } if (GetLastError() != ERROR_SHARING_VIOLATION && GetLastError() != ERROR_ACCESS_DENIED) return 1; Sleep(100); }
    return 0;
}

/* ---------- install ---------- */
static const void *part(int id, DWORD *n) { HRSRC r = FindResourceW(0, (WCHAR *)(INT_PTR)id, (WCHAR *)10); HGLOBAL g = r ? LoadResource(0, r) : 0; *n = r ? SizeofResource(0, r) : 0; return g ? LockResource(g) : 0; }
static int put_part(int id, const WCHAR *name)      /* first next to the old file, so a full disk never leaves a broken program */
{
    WCHAR p[PATHS], t[PATHS]; DWORD n, k = 0; const void *b = part(id, &n); HANDLE f; int ok; join(p, dir, name); join(t, dir, L"new-file.tmp"); if (!b) return 0;
    f = CreateFileW(t, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0); if (f == INVALID_HANDLE_VALUE) return 0; ok = WriteFile(f, b, n, &k, 0) && k == n; CloseHandle(f);
    if (ok) ok = MoveFileExW(t, p, MOVEFILE_REPLACE_EXISTING); if (!ok) DeleteFileW(t); return ok;
}
static int make_dirs(WCHAR *p) { WCHAR *s; for (s = p + 3; *s; s++) if (*s == '\\') { *s = 0; CreateDirectoryW(p, 0); *s = '\\'; } CreateDirectoryW(p, 0); return (GetFileAttributesW(p) & 0xFFFFFFFF) != 0xFFFFFFFF && (GetFileAttributesW(p) & FILE_ATTRIBUTE_DIRECTORY); }
static const WCHAR *shellKeys[] = { L"Software\\Classes\\*\\shell\\" APP, L"Software\\Classes\\Directory\\shell\\" APP, L"Software\\Classes\\Directory\\Background\\shell\\" APP };
static void tell_windows(void) { void (WINAPI *f)(LONG, UINT, const void *, const void *) = from_dll(L"shell32.dll", "SHChangeNotify"); if (f) f(0x08000000, 0, 0, 0); }

static int install(int start, int desk, int menu)
{
    WCHAR exe[PATHS], p[PATHS], t[PATHS + 40], full[PATHS]; int i, n;
    if (!GetFullPathNameW(dir, PATHS, full, 0) || !*full || full[1] != ':' || full[2] != '\\' || !full[3] || lstrlenW(full) > 200) return fail(L"Choose a folder on a drive, for example:", L"C:\\Programs\\Klyntiq"); lstrcpyW(dir, full); n = lstrlenW(dir); if (dir[n - 1] == '\\') dir[n - 1] = 0;
    join(p, dir, L"src\\main.c"); if (exists(p)) return fail(L"This is the folder with the source code of Klyntiq. Choose another folder.", dir);
    if (!make_dirs(dir)) return fail(L"This folder can't be made. Choose another one.", dir);
    if (!close_app()) return fail(L"Klyntiq is still open. Close it and try again.", dir);
    if (!put_part(1, L"Klyntiq.exe") || !put_part(2, L"klyntiq.ico") || !put_part(3, L"Uninstall.exe")) return fail(L"The files can't be written here. Choose another folder, or check that the disk is not full.", dir);
    join(exe, dir, L"Klyntiq.exe"); join(p, dir, L"Uninstall.exe");
    reg_text(UNKEY, L"DisplayName", APP); reg_text(UNKEY, L"DisplayVersion", VERSION); reg_text(UNKEY, L"Publisher", L"Klyntiq"); reg_text(UNKEY, L"DisplayIcon", exe); reg_text(UNKEY, L"InstallLocation", dir); reg_text(UNKEY, L"URLInfoAbout", L"https://github.com/ShoaibShokat03/klyntiq-editor");
    _snwprintf(t, PATHS + 40, L"\"%s\"", p); n = reg_text(UNKEY, L"UninstallString", t); lstrcatW(t, L" /quiet"); reg_text(UNKEY, L"QuietUninstallString", t); reg_number(UNKEY, L"NoModify", 1); reg_number(UNKEY, L"NoRepair", 1); reg_number(UNKEY, L"EstimatedSize", 600);
    if (start) { link_name(0, p); if (!make_link(p, exe)) fail(L"Klyntiq is installed, but the Start Menu shortcut could not be made.", p); } if (desk) { link_name(1, p); if (!make_link(p, exe)) fail(L"Klyntiq is installed, but the Desktop shortcut could not be made.", p); }
    for (i = 0; i < 3; i++) if (menu) { WCHAR k[300]; reg_text(shellKeys[i], 0, L"Open with " APP); reg_text(shellKeys[i], L"Icon", exe); _snwprintf(k, 300, L"%s\\command", shellKeys[i]); _snwprintf(t, PATHS + 40, i == 2 ? L"\"%s\" \"%%V\"" : L"\"%s\" \"%%1\"", exe); reg_text(k, 0, t); }
    if (menu) tell_windows(); return 1;
}

/* ---------- uninstall: only what the setup made is removed ---------- */
static int uninstall(int all)
{
    WCHAR p[PATHS], q[PATHS]; int i; DWORD n; WIN32_FIND_DATAW f; HANDLE h;
    if (!close_app()) return fail(L"Klyntiq is still open. Close it and try again.", dir);
    join(p, dir, L"Klyntiq.exe"); if (exists(p) && !DeleteFileW(p)) return fail(L"This file can't be removed.", p);
    join(p, dir, L"klyntiq.ico"); DeleteFileW(p); link_name(0, p); if (*p) drop_link(p); link_name(1, p); if (*p) drop_link(p);
    n = sizeof q; if (!regGet(HKCU, UNKEY, L"InstallLocation", 2, 0, q, &n) && !lstrcmpiW(q, dir)) { regDrop(HKCU, UNKEY); for (i = 0; i < 3; i++) regDrop(HKCU, shellKeys[i]); tell_windows(); }
    if (all) {
        join(p, dir, L"data\\backup\\*.txt"); h = FindFirstFileW(p, &f); if (h != INVALID_HANDLE_VALUE) { do { join(p, dir, L"data\\backup"); join(q, p, f.cFileName); DeleteFileW(q); } while (FindNextFileW(h, &f)); FindClose(h); }
        join(p, dir, L"data\\session*.txt*"); h = FindFirstFileW(p, &f); if (h != INVALID_HANDLE_VALUE) { do { join(p, dir, L"data"); join(q, p, f.cFileName); DeleteFileW(q); } while (FindNextFileW(h, &f)); FindClose(h); } join(p, dir, L"data\\backup"); RemoveDirectoryW(p); join(p, dir, L"data"); RemoveDirectoryW(p);
    }
    return 1;
}
static void leave_no_trace(void)                /* a running program can't delete itself, so a hidden command does it a moment later */
{
    STARTUPINFOW s; PROCESS_INFORMATION r; WCHAR c[600], t[PATHS]; memset(&s, 0, sizeof s); s.cb = sizeof s; SetEnvironmentVariableW(L"KLYNTIQ_EXE", self); SetEnvironmentVariableW(L"KLYNTIQ_DIR", dir); GetTempPathW(PATHS, t);
    lstrcpyW(c, L"cmd.exe /d /c for /l %i in (1,1,15) do @if exist \"%KLYNTIQ_EXE%\" (ping -n 2 127.0.0.1 >nul & del /f /q \"%KLYNTIQ_EXE%\") & rmdir \"%KLYNTIQ_DIR%\"");
    if (CreateProcessW(0, c, 0, 0, 0, 0x08000000, 0, t, &s, &r)) { CloseHandle(r.hThread); CloseHandle(r.hProcess); }
}

static void start_app(void) { STARTUPINFOW s; PROCESS_INFORMATION r; WCHAR c[PATHS + 4], e[PATHS]; memset(&s, 0, sizeof s); s.cb = sizeof s; join(e, dir, L"Klyntiq.exe"); _snwprintf(c, PATHS + 4, L"\"%s\"", e); if (CreateProcessW(e, c, 0, 0, 0, 0, 0, dir, &s, &r)) { AllowSetForegroundWindow(r.dwProcessId); CloseHandle(r.hThread); CloseHandle(r.hProcess); } }

/* ---------- window ---------- */
static HWND add(const WCHAR *cls, const WCHAR *s, DWORD how, int x, int y, int w, int h, int id) { HWND c = CreateWindowExW(!lstrcmpW(cls, L"EDIT") ? WS_EX_CLIENTEDGE : 0, cls, s, WS_CHILD | WS_VISIBLE | how, S(x), S(y), S(w), S(h), wnd, (HMENU)(INT_PTR)id, me, 0); SendMessageW(c, WM_SETFONT, (WPARAM)normal, 0); ctl[id] = c; return c; }
static void clear(void) { int i; for (i = 0; i < 200; i++) if (ctl[i]) { DestroyWindow(ctl[i]); ctl[i] = 0; } }
static int on(int id) { return ctl[id] && SendMessageW(ctl[id], BM_GETCHECK, 0, 0) == BST_CHECKED; }
static void tick(int id) { SendMessageW(ctl[id], BM_SETCHECK, BST_CHECKED, 0); }
static void page(void)
{
    WCHAR p[PATHS]; DWORD n; int again; clear();
    if (done) {
        ctl[1] = add(L"STATIC", removing ? L"Klyntiq is removed" : L"Klyntiq is ready", 0, 88, 24, 380, 34, 1); SendMessageW(ctl[1], WM_SETFONT, (WPARAM)big, 0);
        if (removing) { join(p, dir, L"data"); add(L"STATIC", exists(p) ? L"Your settings and unsaved text are kept in this folder:" : L"Nothing is left behind. Your projects were not touched.", 0, 24, 96, 450, 20, 2); if (exists(p)) add(L"STATIC", p, SS_PATHELLIPSIS | SS_NOPREFIX, 24, 120, 450, 20, 3); }
        else { add(L"STATIC", L"It is installed in:", 0, 24, 96, 450, 20, 2); add(L"STATIC", dir, SS_PATHELLIPSIS | SS_NOPREFIX, 24, 118, 450, 20, 3); add(L"BUTTON", L"&Start Klyntiq now", BS_AUTOCHECKBOX | WS_TABSTOP, 24, 156, 440, 22, I_RUN); tick(I_RUN); }
        add(L"BUTTON", L"Finish", BS_DEFPUSHBUTTON | WS_TABSTOP, 384, 282, 90, 28, I_GO); SetFocus(ctl[I_GO]); return;
    }
    ctl[1] = add(L"STATIC", removing ? L"Remove Klyntiq" : L"Install Klyntiq", 0, 88, 24, 380, 34, 1); SendMessageW(ctl[1], WM_SETFONT, (WPARAM)big, 0);
    if (removing) {
        add(L"STATIC", L"This removes Klyntiq and its shortcuts from:", 0, 24, 96, 450, 20, 2); add(L"STATIC", dir, SS_PATHELLIPSIS | SS_NOPREFIX, 24, 118, 450, 20, 3);
        add(L"STATIC", L"Your projects are not touched. If Klyntiq is open, it is closed.", 0, 24, 150, 450, 20, 4); add(L"BUTTON", L"&Also delete my settings and unsaved text", BS_AUTOCHECKBOX | WS_TABSTOP, 24, 184, 440, 22, I_DATA);
    } else {
        add(L"STATIC", L"&Folder:", 0, 24, 92, 200, 18, 2); add(L"EDIT", dir, ES_AUTOHSCROLL | WS_TABSTOP, 24, 112, 354, 26, I_DIR); add(L"BUTTON", L"&Browse...", WS_TABSTOP, 384, 111, 90, 28, I_BROWSE);
        add(L"BUTTON", L"Add to the &Start Menu", BS_AUTOCHECKBOX | WS_TABSTOP, 24, 156, 440, 22, I_START); add(L"BUTTON", L"Add a &Desktop shortcut", BS_AUTOCHECKBOX | WS_TABSTOP, 24, 182, 440, 22, I_DESK); 
        add(L"BUTTON", L"Add \"&Open with Klyntiq\" when I right-click files and folders", BS_AUTOCHECKBOX | WS_TABSTOP, 24, 208, 440, 22, I_MENU);
        n = sizeof p; again = !regGet(HKCU, UNKEY, L"InstallLocation", 2, 0, p, &n);        /* an update starts with the choices made before */
        link_name(0, p); if (!again || exists(p)) tick(I_START); link_name(1, p); if (!again || exists(p)) tick(I_DESK); n = sizeof p; if (!regGet(HKCU, shellKeys[0], L"Icon", 2, 0, p, &n)) tick(I_MENU);
        join(p, dir, L"Klyntiq.exe"); if (exists(p)) add(L"STATIC", L"Klyntiq is already here. It will be updated, and your settings are kept.", 0, 24, 242, 450, 20, 4); else add(L"STATIC", L"No administrator needed. Uses less than 1 MB.", 0, 24, 242, 450, 20, 4);
    }
    add(L"BUTTON", removing ? L"&Remove" : L"&Install", BS_DEFPUSHBUTTON | WS_TABSTOP, 288, 282, 90, 28, I_GO); add(L"BUTTON", L"Cancel", WS_TABSTOP, 384, 282, 90, 28, I_CANCEL); SetFocus(ctl[removing ? I_CANCEL : I_GO]);
}
static void browse(void)
{
    struct { HWND owner; void *root; WCHAR *name; const WCHAR *title; UINT flags; void *fn; LPARAM l; int image; } b; WCHAR p[MAX_PATH] = L"", *q; void *id; int n;
    void *(WINAPI *ask)(void *) = from_dll(L"shell32.dll", "SHBrowseForFolderW"); BOOL (WINAPI *get)(void *, WCHAR *) = from_dll(L"shell32.dll", "SHGetPathFromIDListW"); void (WINAPI *drop)(void *) = from_dll(L"ole32.dll", "CoTaskMemFree");
    memset(&b, 0, sizeof b); b.owner = wnd; b.name = p; b.title = L"Klyntiq gets its own folder inside the one you choose."; b.flags = 0x51; if (!ask || !get || !(id = ask(&b))) return; *p = 0; get(id, p); if (drop) drop(id); if (!*p) return;
    n = lstrlenW(p); q = wcsrchr(p, '\\'); if (n + 10 < MAX_PATH && (!q || lstrcmpiW(q + 1, L"Klyntiq"))) lstrcatW(p, p[n - 1] == '\\' ? L"Klyntiq" : L"\\Klyntiq"); SetWindowTextW(ctl[I_DIR], p);
}
static void go(void)
{
    int ok; if (done) { if (!removing && on(I_RUN)) start_app(); DestroyWindow(wnd); return; }
    if (!removing) GetWindowTextW(ctl[I_DIR], dir, PATHS); EnableWindow(ctl[I_GO], 0); SetCursor(LoadCursorW(0, IDC_WAIT)); ok = removing ? uninstall(on(I_DATA)) : install(on(I_START), on(I_DESK), on(I_MENU)); SetCursor(LoadCursorW(0, IDC_ARROW));
    if (ok) { done = 1; page(); } else { EnableWindow(ctl[I_GO], 1); SetFocus(ctl[I_GO]); }
}
static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    switch (m) {
    case WM_COMMAND: switch (LOWORD(w)) { case IDOK: case I_GO: go(); break; case IDCANCEL: case I_CANCEL: DestroyWindow(h); break; case I_BROWSE: browse(); break; } return 0;
    case WM_CTLCOLORSTATIC: SetBkColor((HDC)w, RGB(255,255,255)); SetTextColor((HDC)w, (HWND)l == ctl[4] ? RGB(96,96,96) : RGB(30,30,30)); return (LRESULT)GetStockObject(WHITE_BRUSH);
    case WM_PAINT: { PAINTSTRUCT p; HDC d = BeginPaint(h, &p); RECT r; HICON i = LoadImageW(me, (WCHAR *)1, IMAGE_ICON, S(48), S(48), 0); HBRUSH b = CreateSolidBrush(RGB(243,243,243)); GetClientRect(h, &r); r.top = S(268); FillRect(d, &r, b); DeleteObject(b); r.bottom = r.top + 1; b = CreateSolidBrush(RGB(223,223,223)); FillRect(d, &r, b); DeleteObject(b); if (i) { DrawIconEx(d, S(24), S(20), i, S(48), S(48), 0, 0, 3); DestroyIcon(i); } EndPaint(h, &p); return 0; }
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE x, WCHAR *line, int show)
{
    WCHAR *a = GetCommandLineW(), *s; MSG m; WNDCLASSW c; RECT r, area; DWORD n; int start = 1, desk = 0, menu = 0, all = 0, update = 0, given = 0, bad = 0, w, h; HDC dc = GetDC(0);
    me = GetModuleHandleW(0); dpi = GetDeviceCaps(dc, LOGPIXELSX); ReleaseDC(0, dc); load_parts(); GetModuleFileNameW(0, self, PATHS); if (!part(1, &n)) removing = 1;
    if (*a == '"') { a++; while (*a && *a != '"') a++; if (*a) a++; } else while (*a > ' ') a++;
    while (*a) {        /* the words after the program name */
        WCHAR q[PATHS]; int k = 0, in = 0; while (*a == ' ') a++; if (!*a) break; while (*a && (in || *a != ' ')) { if (*a == '"') in = !in; else if (k < PATHS - 1) q[k++] = *a; a++; } q[k] = 0;
        if (given == 1) { lstrcpyW(dir, q); given = 2; } else if (!lstrcmpiW(q, L"/quiet")) quiet = 1; else if (!lstrcmpiW(q, L"/update")) update = 1; else if (!lstrcmpiW(q, L"/dir")) given = 1; else if (!lstrcmpiW(q, L"/desktop")) desk = 1; else if (!lstrcmpiW(q, L"/menu")) menu = 1; else if (!lstrcmpiW(q, L"/all")) all = 1;
    }
    if (removing) { lstrcpyW(dir, self); if ((s = wcsrchr(dir, '\\'))) *s = 0; }
    else if (given != 2) { n = sizeof dir; if (regGet(HKCU, UNKEY, L"InstallLocation", 2, 0, dir, &n) || !*dir) { WCHAR p[MAX_PATH] = L""; folderPath(0, 0x1C, 0, 0, p); join(dir, p, L"Programs\\" APP); } }
    if (update && !removing) { bad = !install(0, 0, 0); start_app(); return bad; }      /* started by the Update button */
    if (quiet) { bad = !(removing ? uninstall(all) : install(start, desk, menu)); if (removing && !bad) leave_no_trace(); return bad; }
    normal = CreateFontW(-S(13), 0, 0, 0, 400, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI"); big = CreateFontW(-S(24), 0, 0, 0, 400, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    memset(&c, 0, sizeof c); c.lpfnWndProc = proc; c.hInstance = me; c.lpszClassName = L"KlyntiqSetup"; c.hCursor = LoadCursorW(0, IDC_ARROW); c.hbrBackground = GetStockObject(WHITE_BRUSH); c.hIcon = LoadIconW(me, (WCHAR *)1); RegisterClassW(&c);
    r.left = r.top = 0; r.right = S(498); r.bottom = S(324); AdjustWindowRect(&r, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, 0); w = r.right - r.left; h = r.bottom - r.top; SystemParametersInfoW(SPI_GETWORKAREA, 0, &area, 0);
    wnd = CreateWindowExW(0x10000, L"KlyntiqSetup", removing ? L"Uninstall Klyntiq" : L"Klyntiq setup", WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, area.left + (area.right - area.left - w) / 2, area.top + (area.bottom - area.top - h) / 2, w, h, 0, 0, me, 0); page(); ShowWindow(wnd, SW_SHOW); SetForegroundWindow(wnd);
    while (GetMessageW(&m, 0, 0, 0) > 0) if (!IsDialogMessageW(wnd, &m)) { TranslateMessage(&m); DispatchMessageW(&m); }
    if (removing && done) leave_no_trace(); return 0;
}
