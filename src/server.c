/* A small web server for the page you are working on. It listens on this PC only (127.0.0.1), and pages reload when a file is saved. */

typedef UINT_PTR Sock;
typedef struct { short family; WORD port; DWORD addr; char zero[8]; } Addr;
static int (WINAPI *wsStart)(WORD, void *), (WINAPI *wsBind)(Sock, Addr *, int), (WINAPI *wsListen)(Sock, int), (WINAPI *wsRecv)(Sock, char *, int, int), (WINAPI *wsSend)(Sock, const char *, int, int), (WINAPI *wsClose)(Sock), (WINAPI *wsOpt)(Sock, int, int, const void *, int), (WINAPI *wsShut)(Sock, int), (WINAPI *wsMode)(Sock, long, unsigned long *), (WINAPI *wsError)(void);
static Sock (WINAPI *wsSocket)(int, int, int), (WINAPI *wsAccept)(Sock, void *, int *);
static volatile Sock listener; static WCHAR *volatile srvRoot; static int phpTerm, phpPort; static WCHAR phpRoot[PATHS], openUrl[3 * PATHS]; static volatile LONG liveGen;

static const char *mime(const WCHAR *path)
{
    static const struct { const WCHAR *ext; const char *type; } a[] = {
        { L"html htm", "text/html" }, { L"css", "text/css; charset=utf-8" }, { L"js mjs cjs", "text/javascript; charset=utf-8" }, { L"json map", "application/json; charset=utf-8" }, { L"xml", "text/xml" }, { L"svg", "image/svg+xml" },
        { L"png", "image/png" }, { L"jpg jpeg", "image/jpeg" }, { L"gif", "image/gif" }, { L"webp", "image/webp" }, { L"avif", "image/avif" }, { L"ico", "image/x-icon" }, { L"bmp", "image/bmp" },
        { L"mp4 m4v", "video/mp4" }, { L"webm", "video/webm" }, { L"mp3", "audio/mpeg" }, { L"wav", "audio/wav" }, { L"ogg", "audio/ogg" }, { L"m4a", "audio/mp4" },
        { L"woff", "font/woff" }, { L"woff2", "font/woff2" }, { L"ttf", "font/ttf" }, { L"otf", "font/otf" }, { L"pdf", "application/pdf" }, { L"wasm", "application/wasm" }, { L"webmanifest", "application/manifest+json" }, { L"zip", "application/zip" }, { 0, 0 } };
    const WCHAR *e = wcsrchr(leaf(path), '.'); BYTE b[1024]; DWORD n = 0; HANDLE h; int i;
    if (e) for (e++, i = 0; a[i].ext; i++) if (list_has(a[i].ext, e, lstrlenW(e), 1)) return a[i].type;
    h = CreateFileW(path, GENERIC_READ, 7, 0, OPEN_EXISTING, 0, 0); if (h != INVALID_HANDLE_VALUE) { ReadFile(h, b, sizeof b, &n, 0); CloseHandle(h); }
    return looks_binary(b, n) ? "application/octet-stream" : "text/plain; charset=utf-8";
}

static int send_all(Sock s, const char *b, int n) { while (n > 0) { int k = wsSend(s, b, n > 65536 ? 65536 : n, 0); if (k <= 0) return 0; b += k; n -= k; } return 1; }
static void answer(Sock s, const char *status, const char *type, const char *body, int n, int head, const char *more)
{
    char h[4 * PATHS + 400]; int k = _snprintf(h, sizeof h, "HTTP/1.1 %s\r\nContent-Type: %s\r\nContent-Length: %d\r\nCache-Control: no-store\r\nX-Content-Type-Options: nosniff\r\nConnection: close\r\n%s\r\n", status, type, n, more);
    if (k > 0 && send_all(s, h, k) && !head) send_all(s, body, n);
}
static int url_part(const WCHAR *w, char *out, int max)      /* a path as it is written in an address */
{
    char u[4 * PATHS]; int i, k = 0, n = WideCharToMultiByte(CP_UTF8, 0, w, -1, u, sizeof u, 0, 0) - 1;
    for (i = 0; i < n && k < max - 4; i++) { BYTE c = u[i]; if (c == '\\') c = '/'; if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || (c && strchr("/-_.~", c))) out[k++] = c; else k += sprintf(out + k, "%%%02X", c); }
    out[k] = 0; return k;
}
static int share_text(int on); static void pv_go(const WCHAR *url), pv_close(void), pv_reload(void); static int urlQuiet, timerQuiet; static DWORD pvSaved;
static int live_script(char *out) { return liveOn ? sprintf(out, "<script>(function(){var v='%ld';function p(){fetch('/__klyntiq_live?v='+v+'&p='+location.pathname).then(function(r){return r.text()}).then(function(t){if(t!=v)location.reload();else p()}).catch(function(){setTimeout(p,1500)})}p()})()</script>", liveGen) : (*out = 0); }

/* Pages that are open in a browser. The script in a page keeps asking for changes, so a page that asks is still open. */
static CRITICAL_SECTION pageLock; static int pageReady, nOpened, urlWaits; static DWORD srvSince; static struct { char path[600]; int asking; DWORD seen; } pages[40];
static int page_in(const char *path)
{
    int i, at = -1; if (!*path || strlen(path) > 599) return -1; EnterCriticalSection(&pageLock);
    for (i = 0; i < 40 && at < 0; i++) if (!pages[i].asking && !_stricmp(pages[i].path, path)) at = i; for (i = 0; i < 40 && at < 0; i++) if (!*pages[i].path) at = i; for (i = 0; i < 40 && at < 0; i++) if (!pages[i].asking) at = i;
    if (at >= 0) { strcpy(pages[at].path, path); pages[at].asking = 1; } LeaveCriticalSection(&pageLock); return at;
}
static void page_out(int at, int closed) { if (at < 0) return; EnterCriticalSection(&pageLock); pages[at].asking = 0; pages[at].seen = GetTickCount(); if (closed) *pages[at].path = 0; LeaveCriticalSection(&pageLock); }
static int page_open(const WCHAR *url, int before)            /* before: also a page that was open when the server stopped */
{
    char p[600]; const WCHAR *s; int i, yes = 0; if (!pageReady || !listener || wcsncmp(url, L"http://localhost:", 17) || wcstol(url + 17, 0, 10) != srvPort || !(s = wcschr(url + 17, '/')) || lstrlenW(s) > 599) return 0;
    for (i = 0; (p[i] = (char)s[i]); i++) ; EnterCriticalSection(&pageLock); for (i = 0; i < 40; i++) if (!_stricmp(pages[i].path, p)) yes |= pages[i].asking || before || GetTickCount() - pages[i].seen < 2000; LeaveCriticalSection(&pageLock); return yes;
}
static int hung_up(Sock s) { unsigned long on = 1; char c; int n, bad = 0; wsMode(s, (long)0x8004667E, &on); n = wsRecv(s, &c, 1, 2); if (n < 0) bad = wsError() != 10035; on = 0; wsMode(s, (long)0x8004667E, &on); return !n || bad; }
/* Opens an address or a file in the browser, but only once: not again while it is open there, or when the key or button is pressed many times. 1 opened, 2 open already, 0 failed */
static int open_page(const WCHAR *url)
{
    static WCHAR was[3 * PATHS]; static DWORD at; if (!lstrcmpiW(was, url) && GetTickCount() - at < 3000) { at = GetTickCount(); return 2; } if (page_open(url, 0)) return 2;
    if (!testing && !shell_open(0, url, 0)) return 0; nOpened++; lstrcpynW(was, url, 3 * PATHS); at = GetTickCount(); return 1;
}

static void list_folder(Sock s, const WCHAR *dir, const char *url, int head)
{
    char *b, u[4 * PATHS], live[600]; int n, cap = 0, pass; WCHAR p[PATHS]; WIN32_FIND_DATAW f; HANDLE h; const char *c; b = grow(0, 4000, &cap, 1);
    n = sprintf(b, "<!doctype html><meta charset=utf-8><meta name=viewport content='width=device-width'><title>Files</title><style>body{font:15px Segoe UI,sans-serif;background:#1e1e1e;color:#ccc;margin:40px auto;max-width:760px;padding:0 20px}a{display:block;padding:7px 10px;color:#4daafc;text-decoration:none;border-radius:4px}a:hover{background:#2a2d2e}h1{font-size:20px;font-weight:600}</style><h1>Files in this folder</h1>");
    if (url[1]) n += sprintf(b + n, "<a href='../'>../</a>");
    for (pass = 0; pass < 2; pass++) {
        if (!join(p, dir, L"*") || (h = FindFirstFileW(p, &f)) == INVALID_HANDLE_VALUE) break;
        do {
            int isDir = (f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0, i; if (isDir == pass || f.cFileName[0] == '.') continue;
            b = grow(b, n + 8 * PATHS, &cap, 1); url_part(f.cFileName, u, sizeof u); n += sprintf(b + n, "<a href='%s%s'>", u, isDir ? "/" : "");
            i = WideCharToMultiByte(CP_UTF8, 0, f.cFileName, -1, u, sizeof u, 0, 0); for (c = u; i-- > 1; c++) if (*c == '&') n += sprintf(b + n, "&amp;"); else if (*c == '<') n += sprintf(b + n, "&lt;"); else b[n++] = *c;
            n += sprintf(b + n, "%s</a>", isDir ? "/" : "");
        } while (FindNextFileW(h, &f)); FindClose(h);
    }
    b = grow(b, n + 700, &cap, 1); live_script(live); n += sprintf(b + n, "%s", live); answer(s, "200 OK", "text/html; charset=utf-8", b, n, head, ""); free(b);
}

/* What is typed but not saved yet, for the preview only. */
static CRITICAL_SECTION textLock; static struct { WCHAR *path; char *b; int n; } typed[60]; static int nTyped;
static int share_text(int on)                   /* returns a number that changes when some text changed */
{
    static int ready, count; int i, k, lossy; BYTE *b; if (!ready) { InitializeCriticalSection(&textLock); ready = 1; }
    EnterCriticalSection(&textLock);
    for (i = 0; i < nTyped; i++) { for (k = 0; k < nDocs && (!docs[k]->path || lstrcmpiW(docs[k]->path, typed[i].path)); k++) ; count += k == nDocs; free(typed[i].path); free(typed[i].b); } nTyped = 0;      /* closed without saving */
    for (i = 0; on && listener && i < nDocs; i++) {
        Doc *d = docs[i]; if (!d->path || !under(d->path, srvRoot)) continue; if (d->shown ? d->shown != d->ver + 1 : dirty(d)) count++; d->shown = d->ver + 1;
        if (!dirty(d) || d->nL > 60000 || nTyped == 60) continue; b = encode(d, &typed[nTyped].n, &lossy); if (typed[nTyped].n > 8 << 20) { free(b); continue; } typed[nTyped].b = (char *)b; typed[nTyped++].path = dup(d->path);
    }
    LeaveCriticalSection(&textLock); return count;
}
static char *typed_text(const WCHAR *path, int *n)
{
    int i; char *b = 0; EnterCriticalSection(&textLock); for (i = 0; i < nTyped; i++) if (!lstrcmpiW(typed[i].path, path)) { *n = typed[i].n; b = malloc(*n + 1); memcpy(b, typed[i].b, *n); break; } LeaveCriticalSection(&textLock); return b;
}

static void send_file(Sock s, const WCHAR *path, const char *req, int head)
{
    int mine = strstr(req, "klyntiqpreview") != 0, tn; char *tb = mine ? typed_text(path, &tn) : 0; const char *ask = is_md(path) ? strstr(req, "\r\naccept: ") : 0;
    if (ask && (ask = strstr(ask, "text/html")) && !memchr(strstr(req, "\r\naccept: ") + 2, '\r', ask - strstr(req, "\r\naccept: ") - 2)) {      /* a page is asked for, not the file itself */
        char *page = 0, more[300]; if (tb) page = md_page(path, (BYTE *)tb, tn, 0, &tn, more); else { BYTE *raw = read_file(path, &tn, 0); if (raw) page = md_page(path, raw, tn, !mine, &tn, more); free(raw); }
        if (page) { answer(s, "200 OK", "text/html; charset=utf-8", page, tn, head, more); free(page); free(tb); return; }
    }
    const char *type = mime(path), *r; char h[600], live[600], *b; LARGE_INTEGER z, at; __int64 from = 0, to; DWORD k; int n, part = 0;
    HANDLE f; if (tb) { if (!strcmp(type, "text/html") && MultiByteToWideChar(CP_UTF8, 8, tb, tn, 0, 0)) type = "text/html; charset=utf-8"; answer(s, "200 OK", type, tb, tn, head, ""); free(tb); return; }
    f = CreateFileW(path, GENERIC_READ, 7, 0, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, 0); SetLastError(0);
    if (f == INVALID_HANDLE_VALUE || GetFileType(f) != FILE_TYPE_DISK || ((z.LowPart = GetFileSize(f, (DWORD *)&z.HighPart)) == 0xFFFFFFFF && GetLastError())) { if (f != INVALID_HANDLE_VALUE) CloseHandle(f); answer(s, "403 Forbidden", "text/plain", "This file can't be read.", 24, head, ""); return; }
    if (!strcmp(type, "text/html") && z.QuadPart < 20 << 20) {      /* pages get the small script that reloads them */
        int extra = mine ? 0 : live_script(live), end; n = (int)z.QuadPart; b = malloc(n + extra + 1); if (!ReadFile(f, b, n, &k, 0)) k = 0; CloseHandle(f); n = k;
        if (n > 1 && ((BYTE)b[0] == 0xFF || (BYTE)b[0] == 0xFE)) extra = 0;
        for (end = n - 7; end >= 0 && _strnicmp(b + end, "</body>", 7); end--) ; if (end < 0) end = n;
        type = !n || MultiByteToWideChar(CP_UTF8, 8, b, n, 0, 0) ? "text/html; charset=utf-8" : "text/html";
        memmove(b + end + extra, b + end, n - end); memcpy(b + end, live, extra); answer(s, "200 OK", type, b, n + extra, head, ""); free(b); return;
    }
    to = z.QuadPart - 1;
    if ((r = strstr(req, "\r\nrange: bytes=")) && z.QuadPart) {     /* videos ask for a piece at a time */
        r += 15; part = 1; if (*r == '-') { from = z.QuadPart - _atoi64(r + 1); if (from < 0) from = 0; } else { from = _atoi64(r); while (*r >= '0' && *r <= '9') r++; if (*r == '-' && r[1] >= '0' && r[1] <= '9') to = _atoi64(r + 1); }
        if (to >= z.QuadPart) to = z.QuadPart - 1; if (from > to) { CloseHandle(f); answer(s, "416 Range Not Satisfiable", "text/plain", "", 0, head, ""); return; }
    }
    n = sprintf(h, "HTTP/1.1 %s\r\nContent-Type: %s\r\nContent-Length: %I64d\r\nAccept-Ranges: bytes\r\nCache-Control: no-store\r\nX-Content-Type-Options: nosniff\r\nConnection: close\r\n", part ? "206 Partial Content" : "200 OK", type, to - from + 1);
    if (part) n += sprintf(h + n, "Content-Range: bytes %I64d-%I64d/%I64d\r\n", from, to, z.QuadPart); n += sprintf(h + n, "\r\n");
    if (send_all(s, h, n) && !head) { b = malloc(65536); at.QuadPart = from; SetFilePointer(f, at.LowPart, &at.HighPart, FILE_BEGIN); while (from <= to && ReadFile(f, b, to - from + 1 > 65536 ? 65536 : (DWORD)(to - from + 1), &k, 0) && k && send_all(s, b, k)) from += k; free(b); }
    CloseHandle(f);
}

static int hex(char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; }
/* The file an address means. Nothing outside the folder, and no hidden names like .env or .git. */
static int file_for(const WCHAR *top, const char *url, WCHAR *out)
{
    char u[2048]; WCHAR w[2048], *s, *e; int i, k = 0;
    for (i = 0; url[i] && k < 2046; i++) { char c = url[i]; if (c == '%') { int a = hex(url[i + 1]), b = a < 0 ? -1 : hex(url[i + 2]); if (b < 0) return 0; c = (char)(a * 16 + b); i += 2; } if ((BYTE)c < ' ' || c == '\\' || c == ':') return 0; u[k++] = c; } u[k] = 0;
    if (!MultiByteToWideChar(CP_UTF8, 8, u, -1, w, 2048)) return 0;
    lstrcpynW(out, top, PATHS);
    for (s = w; *s; s = e) { while (*s == '/') s++; if (!*s) break; for (e = s; *e && *e != '/'; e++) ; if (*e) *e++ = 0; if ((*s == '.' && lstrcmpW(s, L".well-known")) || s[lstrlenW(s) - 1] == '.' || s[lstrlenW(s) - 1] == ' ' || !join(out, out, s)) return 0; }
    return 1;
}
static void handle(Sock s, char *req, char *lower)
{
    WCHAR p[PATHS], q[PATHS], top[PATHS]; char *url = strchr(req, ' '), *e, *host, more[4 * PATHS]; int head = !strncmp(req, "HEAD ", 5), n;
    if (!url || (!head && strncmp(req, "GET ", 4))) { answer(s, "405 Method Not Allowed", "text/plain", "Only pages and files can be opened here.", 40, 0, ""); return; }
    *url++ = 0; if (!(e = strpbrk(url, " \r\n"))) return; *e = 0;
    host = strstr(lower, "\r\nhost: "); host = host ? host + 8 : ""; n = !strncmp(host, "localhost", 9) || !strncmp(host, "127.0.0.1", 9) ? host[9] : 'x';
    if (n != ':' && n != '\r') { answer(s, "403 Forbidden", "text/plain", "Wrong address.", 14, head, ""); return; }      /* another web site must not read these files through a name of its own */
    if (!strncmp(url, "/__klyntiq_live", 15)) {
        LONG was = strchr(url, '=') ? strtol(strchr(url, '=') + 1, 0, 10) : 0; char v[20], *who = strstr(url, "&p="); int gone = 0, at = who && !strstr(lower, "klyntiqpreview") ? page_in(who + 3) : -1;
        for (n = 0; n < 130 && listener && was == liveGen && !(gone = hung_up(s)); n++) Sleep(150); page_out(at, gone); if (gone) return;
        n = sprintf(v, "%ld", liveGen); answer(s, "200 OK", "text/plain", v, n, head, ""); return;
    }
    if ((e = strpbrk(url, "?#"))) *e = 0; lstrcpynW(top, srvRoot, PATHS);
    if (*url != '/' || !file_for(top, url, p)) { answer(s, "404 Not Found", "text/plain", "Not found", 9, head, ""); return; }
    if (is_dir(p)) {
        n = (int)strlen(url); if (url[n - 1] != '/') { while (url[1] == '/') url++; _snprintf(more, sizeof more, "Location: %s/\r\n", url); more[sizeof more - 1] = 0; answer(s, "302 Found", "text/plain", "", 0, head, more); return; }
        if ((join(q, p, L"index.html") && is_file(q)) || (join(q, p, L"index.htm") && is_file(q))) send_file(s, q, lower, head); else list_folder(s, p, url, head);
    } else if (is_file(p)) send_file(s, p, lower, head);
    else answer(s, "404 Not Found", "text/plain", "Not found", 9, head, "");
}
static DWORD WINAPI serve_one(void *arg)
{
    Sock s = (Sock)arg; char *b = malloc(16384); int n = 0, k, i, wait = 10000; wsOpt(s, 0xFFFF, 0x1006, &wait, 4); wsOpt(s, 0xFFFF, 0x1005, &wait, 4);
    while (n < 8190 && (k = wsRecv(s, b + n, 8190 - n, 0)) > 0) { n += k; b[n] = 0; if (b[0] == 0x16) { PostMessageW(wnd, WM_APP + 20, 0, 0); wsClose(s); free(b); return 0; } if (strstr(b, "\r\n\r\n")) break; } b[n] = 0;
    if (strstr(b, "\r\n\r\n")) { for (i = 0; i <= n; i++) b[8192 + i] = b[i] >= 'A' && b[i] <= 'Z' ? b[i] + 32 : b[i]; handle(s, b, b + 8192); }
    wsShut(s, 1); while (wsRecv(s, b, 8000, 0) > 0) ; wsClose(s); free(b); return 0;
}
static DWORD WINAPI serve(void *arg) { Sock me = (Sock)arg, s; while (listener == me) { s = wsAccept(me, 0, 0); if (s == (Sock)-1) { if (listener != me) break; Sleep(50); continue; } start_thread(serve_one, (void *)s); } return 0; }

/* Who is listening on this PC: the port numbers and the programs. */
static int port_user(int port, DWORD *who)
{
    static DWORD (WINAPI *get)(void *, DWORD *, BOOL, ULONG, int, ULONG); static BYTE *t; static DWORD size; int six; if (!get && !(get = from_dll(L"iphlpapi.dll", "GetExtendedTcpTable"))) return 0;
    for (six = 0; six < 2; six++) {
        DWORD n = size, i, row = six ? 56 : 24; int tries = 0; while (get(t, &n, 0, six ? 23 : 2, 3, 0) == 122 && tries++ < 5) { size = n + 2000; t = realloc(t, size); n = size; } if (!t || !size) continue;
        for (i = 0; i < *(DWORD *)t; i++) {
            BYTE *b = t + 4 + i * row; DWORD p = *(DWORD *)(b + (six ? 20 : 8)); int k, here = six ? 1 : !*(DWORD *)(b + 4) || b[4] == 127; if (six) for (k = 0; k < 15; k++) if (b[k]) here = 0; if ((int)((p & 255) << 8 | (p >> 8 & 255)) != port || !here) continue;
            *who = *(DWORD *)(b + (six ? 52 : 20)); return 1;
        }
    }
    return 0;
}

static Sock take_port(int *port)                /* the wanted port, or the next one that is free */
{
    static int ready; DWORD who; char data[600]; const WCHAR *w = L"ws2_32.dll"; Addr a; Sock s; int i, one = 1;
    if (!ready) {
        wsStart = from_dll(w, "WSAStartup"); wsSocket = from_dll(w, "socket"); wsBind = from_dll(w, "bind"); wsListen = from_dll(w, "listen"); wsAccept = from_dll(w, "accept"); wsRecv = from_dll(w, "recv"); wsSend = from_dll(w, "send"); wsClose = from_dll(w, "closesocket"); wsOpt = from_dll(w, "setsockopt"); wsShut = from_dll(w, "shutdown"); wsMode = from_dll(w, "ioctlsocket"); wsError = from_dll(w, "WSAGetLastError");
        if (!wsStart || !wsShut || !wsMode || !wsError || wsStart(0x202, data)) return 0; InitializeCriticalSection(&pageLock); pageReady = ready = 1;
    }
    for (i = 0; i < 60; i++, ++*port) {
        if (port_user(*port, &who)) continue;
        if ((s = wsSocket(2, 1, 6)) == (Sock)-1) return 0; wsOpt(s, 0xFFFF, ~4, &one, 4); memset(&a, 0, sizeof a); a.family = 2; a.port = (WORD)(*port << 8 | (*port >> 8 & 255)); a.addr = 0x0100007F;
        if (!wsBind(s, &a, sizeof a) && !wsListen(s, 50)) return s; wsClose(s);
    }
    return 0;
}
static int srvLive(void) { return listener != 0; }
static int srv_php(void) { return phpPort; }
static const WCHAR *srv_top(void) { return srvRoot; }
static int server_on(void) { return listener || (phpTerm && term_by(phpTerm)); }
static int server_port(void) { return listener ? srvPort : server_on() ? phpPort : portWanted; }
static void no_url(void) { KillTimer(wnd, T_URL); urlWaits = 0; }
static void close_static(void) { Sock s = listener; listener = 0; if (s) { wsClose(s); no_url(); } }
static void close_php(void)
{
    int i, was = phpTerm != 0; DWORD who; if (was) no_url(); if (phpTerm) for (i = 0; i < nTerms; i++) if (terms[i]->id == phpTerm) { close_term(i); break; } phpTerm = 0; for (i = 0; was && i < 20 && port_user(phpPort, &who); i++) Sleep(50);
}
static void stop_server(void) { int was = server_on(); close_static(); close_php(); pv_close(); if (was) say(L"Server stopped"); redraw(); }
static void saved_file(const WCHAR *p) { pvSaved = GetTickCount(); if (pvOn && !listener && under(p, phpRoot)) pv_reload(); if (listener && under(p, srvRoot)) InterlockedIncrement(&liveGen); }

static void tell_page(void)
{
    int k = open_page(openUrl); if (!k) say(L"Could not open the browser. The address is %.200s", openUrl); else if (k == 2) say(L"This page is already open in your browser: %.200s", openUrl); else say(L"Serving the folder %.60s at %.200s", leaf(listener ? srvRoot : phpRoot), openUrl);
}
static void show_url(int port, const WCHAR *top, const WCHAR *path, int wait)      /* wait: until the server is ready. Below 0: the server was just started, so a page that was open before gets time to come back */
{
    static WCHAR last[3 * PATHS]; char u[4 * PATHS]; const WCHAR *r = path + lstrlenW(top); while (*r == '\\') r++; url_part(r, u, sizeof u); _snwprintf(openUrl, 3 * PATHS, L"http://localhost:%d/%S%s", port, u, *r && is_dir(path) ? L"/" : L""); openUrl[3 * PATHS - 1] = 0;
    if (!wait && urlWaits) { timerQuiet = urlQuiet && (timerQuiet || lstrcmpiW(last, openUrl)); lstrcpyW(last, openUrl); return; } lstrcpyW(last, openUrl);      /* it opens in a moment anyway */
    if (wait < 0) wait = !urlQuiet && page_open(openUrl, 1) ? 2300 : 0; timerQuiet = urlQuiet; if (wait) { urlWaits = 1; SetTimer(wnd, T_URL, wait, 0); return; } if (pvOn) pv_go(openUrl); if (!urlQuiet) tell_page();
}
/* The top of the site for a file: its own folder, or the folder above it that has the start page, so a page in "pages" still finds "../css". The folder with all your projects is not used. */
static void site_of(const WCHAR *file, WCHAR *top)
{
    static const WCHAR *start[] = { L"index.html", L"index.htm", L"index.php" }; WCHAR d[PATHS], q[PATHS]; int i; folder_of(file, top); lstrcpyW(d, top);
    while (*root && under(d, root)) { for (i = 0; i < 3; i++) if (join(q, d, start[i]) && is_file(q)) { lstrcpyW(top, d); break; } if (!lstrcmpiW(d, root)) break; lstrcpyW(q, d); folder_of(q, d); if (!lstrcmpiW(q, d)) break; }
}
static void md_top(const WCHAR *file, WCHAR *top)    /* for a Markdown file: the project it is in, so pictures and links above its folder work too */
{
    static const WCHAR *start[] = { L".git", L"README.md", L"index.html", L"package.json" }; WCHAR d[PATHS], q[PATHS]; int i; folder_of(file, top); lstrcpyW(d, top);
    while (*root && under(d, root)) { for (i = 0; i < 4; i++) if (join(q, d, start[i]) && GetFileAttributesW(q) != INVALID_FILE_ATTRIBUTES) { lstrcpyW(top, d); break; } if (!i || *leaf(d) == '.' || !lstrcmpiW(d, root)) break; lstrcpyW(q, d); folder_of(q, d); if (!lstrcmpiW(q, d)) break; }
}
static WCHAR lastServed[PATHS];
static void open_served(const WCHAR *path)      /* a file, or a folder which then is the top of the site */
{
    WCHAR top[PATHS], p[PATHS], php[PATHS], q[3 * PATHS], c[4 * PATHS], *f; int dir = is_dir(path), port, isPhp, started = 0; const WCHAR *e = wcsrchr(leaf(path), '.');
    lstrcpynW(p, path, PATHS); if (!dir && !is_file(p)) { say(L"Save the file first."); return; } lstrcpyW(lastServed, p);
    isPhp = dir ? join(q, p, L"index.php") && is_file(q) && !(join(q, p, L"index.html") && is_file(q)) : e && !lstrcmpiW(e, L".php");
    if (dir) lstrcpyW(top, p); else if (is_md(p)) md_top(p, top); else site_of(p, top);
    if (isPhp) {                                /* PHP needs its own server, shown in the terminal */
        if (!SearchPathW(0, L"php.exe", 0, PATHS, php, &f)) { lstrcpyW(php, L"C:\\xampp\\php\\php.exe"); if (!is_file(php)) { say(L"PHP was not found. Install PHP to serve .php files."); return; } }
        if (phpTerm && term_by(phpTerm) && !lstrcmpiW(phpRoot, top)) { show_url(phpPort, phpRoot, p, 0); return; }
        close_php(); close_static(); port = portWanted; { Sock s = take_port(&port); if (!s) { say(L"No free port was found for the server."); return; } wsClose(s); }
        lstrcpyW(phpRoot, top); phpPort = port; _snwprintf(c, 4 * PATHS, L"cmd.exe /s /k \"\"%s\" -S 127.0.0.1:%d -t \"%s\"\"", php, port, top); c[4 * PATHS - 1] = 0;
        phpTerm = open_terminal(c, top, L"PHP server", 0); if (phpTerm) { focusAt = D ? AT_TEXT : AT_NONE; show_url(port, top, p, 900); srvSince = GetTickCount(); } return;
    }
    if (phpTerm && term_by(phpTerm) && !lstrcmpiW(phpRoot, top) && !is_md(p)) { show_url(phpPort, phpRoot, p, 0); return; }      /* the PHP server can send this file too */
    close_php();
    if (!listener || lstrcmpiW(srvRoot, top)) {
        srvRoot = dup(top);                     /* the old text may still be read by a page being sent, so it is not freed */
        if (!listener) { Sock s; port = portWanted; s = take_port(&port); if (!s) { say(L"No free port was found for the server."); return; } srvPort = port; if (!liveGen) liveGen = (GetTickCount() & 0xFFFFFF) + 1; else InterlockedIncrement(&liveGen); listener = s; started = 1; start_thread(serve, (void *)s); }
        else InterlockedIncrement(&liveGen);    /* open pages now belong to another folder */
    }
    show_url(srvPort, srvRoot, p, started ? -1 : 0); if (started) srvSince = GetTickCount(); redraw();
}

/* ---------- choosing the port ---------- */
static void change_port(int port)               /* the server moves there, or starts there */
{
    WCHAR p[PATHS]; if (server_on() && port == server_port()) return; portWanted = port; SetTimer(wnd, T_IDLE, 1000, 0); redraw();
    if (server_on()) { lstrcpyW(p, lastServed); close_static(); close_php(); urlQuiet = pvOn; open_served(p); urlQuiet = 0; } else { setOn = 0; if (D) focusAt = AT_TEXT; run_command(C_SERVE); }
}
static void port_note(int port, WCHAR *out, int *busy)      /* "free", or which program uses it */
{
    static BOOL (WINAPI *image)(HANDLE, DWORD, WCHAR *, DWORD *); DWORD who, n = PATHS; WCHAR p[PATHS]; HANDLE h; *busy = 0; if (server_on() && port == server_port()) { lstrcpyW(out, L"running"); return; }
    if (!port_user(port, &who)) { lstrcpyW(out, L"free"); return; } *busy = 1; lstrcpyW(out, L"in use"); if (!image) image = from_dll(L"kernel32.dll", "QueryFullProcessImageNameW");
    if (image && (h = OpenProcess(0x1000, 0, who))) { if (image(h, 0, p, &n)) _snwprintf(out, 60, L"used by %.40s", leaf(p)); CloseHandle(h); }
}
static void port_menu(void)
{
    static const int usual[] = { 3000, 3001, 4000, 5000, 5173, 5500, 5501, 8000, 8080, 8888, 9000, 0 }; int list[14], n = 0, i, now = server_port(), on = server_on(), busy, c; HMENU m = CreatePopupMenu(); WCHAR s[120], t[60];
    for (i = 0; usual[i]; i++) { if (now < usual[i] && (!n || list[n - 1] < now)) list[n++] = now; list[n++] = usual[i]; } if (list[n - 1] < now) list[n++] = now;
    if (on) { AppendMenuW(m, MF_STRING, 1, L"Open in the browser\tCtrl+F5"); menu_icon(m, G_OUT); AppendMenuW(m, MF_STRING, 2, L"Copy the address"); menu_icon(m, G_COPY); AppendMenuW(m, MF_STRING, 3, L"Stop the server"); menu_icon(m, G_STOP); AppendMenuW(m, MF_SEPARATOR, 0, 0); }
    AppendMenuW(m, MF_STRING | MF_GRAYED, 0, on ? L"Move the server to port" : L"Start the server on port"); menu_look(m, 0, 3);
    for (i = 0; i < n; i++) { port_note(list[i], t, &busy); _snwprintf(s, 120, L"%d\t%s", list[i], t); AppendMenuW(m, MF_STRING | (busy ? MF_GRAYED : 0) | (list[i] == now ? MF_CHECKED : 0), 10 + i, s); menu_look(m, 0, busy ? 2 : 1); }
    AppendMenuW(m, MF_SEPARATOR, 0, 0); AppendMenuW(m, MF_STRING, 4, L"Another port..."); menu_icon(m, 0xE70F);
    portOpen = 1; redraw(); UpdateWindow(wnd); c = portR.right > portR.left ? show_menu(m, -portR.right, portR.bottom + S(4)) : show_menu(m, -(W - S(16)), S(66)); portOpen = 0; redraw();
    if (c == 1) { if (D) focusAt = AT_TEXT; setOn = 0; run_command(C_SERVE); } else if (c == 2) { _snwprintf(s, 120, L"http://localhost:%d/", now); to_clip(s, lstrlenW(s)); say(L"Address copied"); } else if (c == 3) stop_server(); else if (c == 4) { setOn = 0; open_quick(5, L""); } else if (c >= 10) change_port(list[c - 10]);
}
