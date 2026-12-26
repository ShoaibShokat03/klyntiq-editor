/* Runs a program without a window, for checking and formatting. The text goes in and out through files in the settings folder, which are deleted right after. Included by main.c. */

typedef struct { WCHAR *out, *err; int nOut, nErr; DWORD code; } Ran;
static volatile LONG quietNo;
static int temp_file(WCHAR *out, const WCHAR *ext) { WCHAR d[PATHS], n[80]; if (!join(d, dataDir, L"tmp")) return 0; CreateDirectoryW(d, 0); _snwprintf(n, 80, L"%d-%ld%s", (int)GetCurrentProcessId(), InterlockedIncrement(&quietNo), ext); return join(out, d, n); }
static WCHAR *read_text(const WCHAR *p, int *n) { BYTE *b; int k, enc; WCHAR *t; *n = 0; if (!(b = read_file(p, &k, 0))) return 0; t = decode(b, k, &enc, n); free(b); t[*n] = 0; return t; }
static int put_text(const WCHAR *p, const WCHAR *t, int n) { char *b = malloc(n * 3 + 1); int k, ok; if (!b) return 0; k = n ? WideCharToMultiByte(CP_UTF8, 0, t, n, b, n * 3, 0, 0) : 0; ok = put_file(p, (BYTE *)b, k); free(b); return ok; }
static int run_quiet(const WCHAR *exe, const WCHAR *args, const WCHAR *dir, const WCHAR *in, int ms, Ran *r)     /* in: a file for its input, or 0 */
{
    WCHAR o[PATHS], e[PATHS], *c = malloc((lstrlenW(args) + PATHS + 10) * 2); HANDLE h[3]; SECURITY_ATTRIBUTES sa; STARTUPINFOW s; PROCESS_INFORMATION p; int i, ok = 0; memset(r, 0, sizeof *r); if (!c || !temp_file(o, L".out") || !temp_file(e, L".err")) { free(c); return 0; }
    sa.nLength = sizeof sa; sa.lpSecurityDescriptor = 0; sa.bInheritHandle = 1; h[0] = CreateFileW(in ? in : L"NUL", GENERIC_READ, 7, &sa, OPEN_EXISTING, 0, 0); h[1] = CreateFileW(o, GENERIC_WRITE, 7, &sa, CREATE_ALWAYS, 0, 0); h[2] = CreateFileW(e, GENERIC_WRITE, 7, &sa, CREATE_ALWAYS, 0, 0);
    memset(&s, 0, sizeof s); s.cb = sizeof s; s.dwFlags = STARTF_USESTDHANDLES; s.hStdInput = h[0]; s.hStdOutput = h[1]; s.hStdError = h[2]; wsprintfW(c, L"\"%s\" ", exe); lstrcatW(c, args);
    if (h[0] != INVALID_HANDLE_VALUE && h[1] != INVALID_HANDLE_VALUE && h[2] != INVALID_HANDLE_VALUE && CreateProcessW(exe, c, 0, 0, 1, 0x08000000 | BELOW_NORMAL_PRIORITY_CLASS, 0, dir, &s, &p)) {
        if (WaitForSingleObject(p.hProcess, ms) == WAIT_OBJECT_0) ok = GetExitCodeProcess(p.hProcess, &r->code); else { TerminateProcess(p.hProcess, 1); WaitForSingleObject(p.hProcess, 2000); } CloseHandle(p.hThread); CloseHandle(p.hProcess);
    }
    for (i = 0; i < 3; i++) if (h[i] != INVALID_HANDLE_VALUE) CloseHandle(h[i]); if (ok) { r->out = read_text(o, &r->nOut); r->err = read_text(e, &r->nErr); } DeleteFileW(o); DeleteFileW(e); free(c); return ok;
}
static void free_ran(Ran *r) { free(r->out); free(r->err); }
static int find_up(const WCHAR *file, const WCHAR *name, WCHAR *out)     /* next to the file or in a folder above it, but not outside the project */
{
    WCHAR d[PATHS], up[PATHS]; int in = *root && under(file, root); folder_of(file, d);
    for (;;) { if (join(out, d, name) && is_file(out)) return 1; if (!in || !lstrcmpiW(d, root)) break; folder_of(d, up); if (!lstrcmpiW(up, d)) break; lstrcpyW(d, up); } *out = 0; return 0;
}
static int file_has(const WCHAR *p, const WCHAR *what) { int n, yes; WCHAR *t = read_text(p, &n); if (!t) return 0; yes = wcsstr(t, what) != 0; free(t); return yes; }
