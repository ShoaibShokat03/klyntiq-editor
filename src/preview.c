/* The live preview next to the text. It shows the page with the Edge engine (WebView2) that Windows already has, and what you type is shown before it is saved.
   The engine runs only while the preview is open. */

typedef struct { void **vt; int kind; } Hook;                        /* the engine calls these back */
enum { H_NONE, H_ENV, H_CTL, H_READY, H_NAV };
#define COM(o, i, args) ((HRESULT (WINAPI *) args)(*(void ***)(o))[i])
static void *pvEnv, *pvCtl, *pvWeb; static int pvReady, pvHidden, pvTurn, pvGo, pvPick[3] = { 1, 0, 1 }; static WCHAR pvUrl[3 * PATHS], pvPath[PATHS], pvAt[300], pvError[120]; static RECT pvArea, pvSizeR, pvWas; static double pvZoom; static int pvSig; static DWORD pvSaved;
static const struct { int w, h; const WCHAR *name; int apple; } screens[3][7] = {
    { { 1280, 720, L"Small laptop" }, { 1366, 768, L"Laptop" }, { 1536, 864, L"Large laptop" }, { 1920, 1080, L"Full HD screen" } },
    { { 744, 1133, L"iPad mini", 1 }, { 820, 1180, L"iPad Air", 1 }, { 1032, 1376, L"iPad Pro 13", 1 }, { 800, 1280, L"Android tablet" } },
    { { 375, 667, L"iPhone SE", 1 }, { 393, 852, L"iPhone 16", 1 }, { 440, 956, L"iPhone 16 Pro Max", 1 }, { 360, 800, L"Small Android phone" }, { 360, 780, L"Galaxy S24" }, { 412, 923, L"Pixel 9" }, { 412, 915, L"Large Android phone" } } };

/* ---------- starting the engine ---------- */
static HRESULT WINAPI hook_ask(Hook *me, const GUID *id, void **out)
{
    static const BYTE tail[8] = { 0xC0, 0, 0, 0, 0, 0, 0, 0x46 }; if ((!memcmp(id->Data4, tail, 8) && id->Data1) || id->Data1 == 0x94EA2B94 || id->Data1 == 0xECC8691B) { *out = 0; return 0x80004002; } *out = me; return 0;
}
static ULONG WINAPI hook_ref(Hook *me) { return 1; }
static HRESULT WINAPI hook_call(Hook *me, void *a, void *b);
static void *hookTable[] = { hook_ask, hook_ref, hook_ref, hook_call }; static Hook hooks[] = { { hookTable, H_NONE }, { hookTable, H_ENV }, { hookTable, H_CTL }, { hookTable, H_READY }, { hookTable, H_NAV } };
static void drop(void **o) { if (*o) COM(*o, 2, (void *))(*o); *o = 0; }

static int engine_path(WCHAR *out)
{
    LONG (WINAPI *open)(HKEY, const WCHAR *, DWORD, DWORD, HKEY *) = from_dll(L"advapi32.dll", "RegOpenKeyExW"), (WINAPI *get)(HKEY, const WCHAR *, DWORD *, DWORD *, void *, DWORD *) = from_dll(L"advapi32.dll", "RegQueryValueExW"), (WINAPI *shut)(HKEY) = from_dll(L"advapi32.dll", "RegCloseKey");
    WCHAR v[100], d[PATHS]; int i; HKEY k; if (!open || !get || !shut) return 0;
    for (i = 0; i < 2; i++) {
        DWORD n = sizeof v - 2, m = sizeof d - 2; int ok; if (open(i ? (HKEY)(ULONG_PTR)0x80000001 : (HKEY)(ULONG_PTR)0x80000002, L"Software\\Microsoft\\EdgeUpdate\\Clients\\{F3017226-FE2A-4295-8BDF-00C3A9A7E4C5}", 0, 0x20219, &k)) continue;
        memset(v, 0, sizeof v); memset(d, 0, sizeof d); ok = !get(k, L"pv", 0, 0, v, &n) && !get(k, L"location", 0, 0, d, &m); shut(k); if (!ok) continue;
        _snwprintf(out, PATHS, L"%s\\%s\\EBWebView\\x64\\EmbeddedBrowserWebView.dll", d, v); out[PATHS - 1] = 0; if (is_file(out)) return 1;
    } return 0;
}
static void pv_fail(const WCHAR *s) { lstrcpynW(pvError, s, 120); redraw(); }
static void start_engine(void)
{
    static HRESULT (WINAPI *make)(BYTE, int, const WCHAR *, void *, void *); static int com; WCHAR p[PATHS], d[PATHS]; HRESULT (WINAPI *init)(void *) = from_dll(L"ole32.dll", "OleInitialize"); HRESULT r;
    *pvError = 0; if (!com && init) { init(0); com = 1; }
    if (!make && (!engine_path(p) || !(make = from_dll(p, "CreateWebViewEnvironmentWithOptionsInternal")))) { pv_fail(L"The preview needs Microsoft Edge WebView2. It was not found on this PC."); return; }
    join(d, dataDir, L"preview"); if ((r = make(1, 0, d, 0, &hooks[H_ENV])) < 0) pv_fail(L"The preview could not be started.");
}
static void devtools(const WCHAR *what, const WCHAR *how, int hook) { if (pvWeb) COM(pvWeb, 36, (void *, const WCHAR *, const WCHAR *, void *))(pvWeb, what, how, &hooks[hook]); }
static void be_device(void)                     /* pages see a phone, a tablet or a computer */
{
    WCHAR s[400]; static const WCHAR *who[] = { L"Windows NT 10.0; Win64; x64", L"Linux; Android 14; Tablet", L"Linux; Android 14; Pixel 8" }; int apple = screens[pvDev][pvPick[pvDev]].apple;
    devtools(L"Emulation.setScrollbarsHidden", pvDev ? L"{\"hidden\":true}" : L"{\"hidden\":false}", H_NONE); devtools(L"Emulation.setTouchEmulationEnabled", pvDev ? L"{\"enabled\":true}" : L"{\"enabled\":false}", H_NONE);
    if (apple) _snwprintf(s, 400, L"{\"platform\":\"%s\",\"userAgent\":\"Mozilla/5.0 (%s 18_5 like Mac OS X) AppleWebKit/605.1.15 (KHTML, like Gecko) Version/18.5 Mobile/15E148 Safari/604.1 KlyntiqPreview\"}", pvDev == 2 ? L"iPhone" : L"iPad", pvDev == 2 ? L"iPhone; CPU iPhone OS" : L"iPad; CPU OS");
    else _snwprintf(s, 400, L"{\"userAgent\":\"Mozilla/5.0 (%s) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/130.0.0.0 %sSafari/537.36 KlyntiqPreview\"}", who[pvDev], pvDev == 2 ? L"Mobile " : L""); devtools(L"Emulation.setUserAgentOverride", s, H_READY);
}
static void pv_reload(void) { if (pvReady && !pvGo) COM(pvWeb, 31, (void *))(pvWeb); }
static void pv_place(void)                      /* moves the page to its place in the window */
{
    static int shown; int show = pvOn && !pvHidden && pvArea.right > pvArea.left; if (!pvCtl) { shown = 0; return; }
    if (show && (memcmp(&pvWas, &pvArea, sizeof pvWas) || !shown)) { pvWas = pvArea; COM(pvCtl, 11, (void *, RECT, double))(pvCtl, pvArea, pvZoom); }
    if (show != shown) { shown = show; COM(pvCtl, 4, (void *, BOOL))(pvCtl, show); }
}
static void pv_close(void)
{
    if (!pvOn) return; pvOn = pvReady = 0; *pvPath = *pvUrl = *pvAt = 0; SetRectEmpty(&pvWas); if (pvCtl) COM(pvCtl, 24, (void *))(pvCtl); drop(&pvWeb); drop(&pvCtl); drop(&pvEnv); share_text(0); SetFocus(wnd); redraw();
}
static HRESULT WINAPI hook_call(Hook *me, void *a, void *b)
{
    HRESULT r = (HRESULT)(LONG_PTR)a; void *set = 0; __int64 token; WCHAR *s = 0; void (WINAPI *release)(void *);
    switch (me->kind) {
    case H_ENV: if (!pvOn) break; if (r < 0 || !b) { pv_fail(L"The preview could not be started."); break; } drop(&pvEnv); pvEnv = b; COM(b, 1, (void *))(b); if (COM(b, 3, (void *, HWND, void *))(b, wnd, &hooks[H_CTL]) < 0) pv_fail(L"The preview could not be started."); break;
    case H_CTL:
        if (r < 0 || !b) { if (pvOn) pv_fail(L"The preview could not be started."); break; } if (!pvOn || pvCtl) { COM(b, 24, (void *))(b); break; }
        pvCtl = b; COM(b, 1, (void *))(b); if (COM(b, 25, (void *, void **))(b, &pvWeb) < 0 || !pvWeb) { pv_fail(L"The preview could not be started."); break; }
        if (COM(pvWeb, 3, (void *, void **))(pvWeb, &set) >= 0 && set) { COM(set, 10, (void *, BOOL))(set, 0); COM(set, 18, (void *, BOOL))(set, 0); drop(&set); }
        COM(pvWeb, 15, (void *, void *, __int64 *))(pvWeb, &hooks[H_NAV], &token); COM(pvCtl, 4, (void *, BOOL))(pvCtl, 0); pvGo = 1; be_device(); redraw(); break;
    case H_READY: if (!pvWeb) break; pvReady = 1; if (pvGo && *pvUrl) { pvGo = 0; COM(pvWeb, 5, (void *, const WCHAR *))(pvWeb, pvUrl); } else pv_reload(); break;
    case H_NAV: if (!pvWeb) break; COM(pvWeb, 4, (void *, WCHAR **))(pvWeb, &s); if (s) { lstrcpynW(pvAt, s, 300); if ((release = from_dll(L"ole32.dll", "CoTaskMemFree"))) release(s); } redraw(); break;
    } return 0;
}
static void pv_go(const WCHAR *url) { lstrcpynW(pvUrl, url, 3 * PATHS); lstrcpynW(pvAt, url, 300); if (pvReady) { pvGo = 0; COM(pvWeb, 5, (void *, const WCHAR *))(pvWeb, pvUrl); } else pvGo = 1; redraw(); }

/* ---------- what to show ---------- */
static int is_page(const WCHAR *p) { const WCHAR *e = p ? wcsrchr(leaf(p), '.') : 0; return is_md(p) || (e && list_has(L"html htm php svg", e + 1, lstrlenW(e + 1), 1)); }
static void pv_js(const WCHAR *s) { if (pvReady && !pvGo) COM(pvWeb, 29, (void *, const WCHAR *, void *))(pvWeb, s, &hooks[H_NONE]); }
static void pv_sync(void)                       /* a Markdown page shows the same place as the text */
{
    static int was; static Doc *who; int top, end; WCHAR s[80]; if (!pvOn || !pvReady || !D || !is_md(pvPath) || !D->path || lstrcmpiW(D->path, pvPath)) { who = 0; return; }
    top = line_at(D, (int)(D->sy / lh)) + 1; end = top > 1 && D->sy + (ed.bottom - ed.top) >= (double)rows_all(D) * lh; if (who == D && was == top * 2 + end) return; who = D; was = top * 2 + end; _snwprintf(s, 80, L"window.K&&K.go(%d,%d)", top, end); pv_js(s);
}
static void pv_show(const WCHAR *p) { lstrcpynW(pvPath, p, PATHS); urlQuiet = 1; open_served(p); urlQuiet = 0; if (!server_on()) { pv_close(); return; } pvSig = share_text(1); }
static void pv_toggle(const WCHAR *from)
{
    WCHAR p[PATHS]; if (pvOn) { pv_close(); return; } lstrcpynW(p, from, PATHS); if (D && !D->path && focusAt != AT_TREE) { say(L"Save the file first, then its preview can be shown."); return; } if (!*p) { say(L"Open a page or a folder first."); return; }
    if (is_file(p) && lang_of(p) == L_ASAAN) {      /* an Asaan website runs by itself */
        if (!site_port()) { say(L"Press F5 to start the website first, then open the preview."); return; } _snwprintf(openUrl, 3 * PATHS, L"http://localhost:%d/", site_port()); lstrcpyW(pvPath, p); pvOn = 1; pvHidden = 0; pv_go(openUrl); start_engine(); return;
    }
    if (is_file(p) && !is_page(p)) site_of(from, p); pvOn = 1; pvGo = 1; pvHidden = 0; pv_show(p); if (pvOn) start_engine();
}
static void pv_update(void)                     /* a moment after typing, or after another file came to the front */
{
    int sig; const WCHAR *e; if (!pvOn) return; if (D && is_page(D->path) && lstrcmpiW(D->path, pvPath) && is_file(D->path)) { pv_show(D->path); return; }
    sig = share_text(1); if (sig == pvSig) return; pvSig = sig; e = D && D->path ? wcsrchr(leaf(D->path), '.') : 0; if (!listener) return;      /* the PHP server reads files from the disk, so it waits for saving */
    if (is_md(pvPath)) { if (D && D->path && !lstrcmpiW(D->path, pvPath)) pv_js(L"window.K?K.up():location.reload()"); return; }
    if (e && !lstrcmpiW(e, L".css") && pvReady) COM(pvWeb, 29, (void *, const WCHAR *, void *))(pvWeb, L"document.querySelectorAll('link[rel~=stylesheet]').forEach(function(l){var u=new URL(l.href);if(u.origin!=location.origin)return;u.searchParams.set('_k',Date.now());var n=l.cloneNode();n.href=u;n.onload=n.onerror=function(){l.remove()};l.after(n)})", &hooks[H_NONE]);      /* new styles without loading the page again */
    else pv_reload();
}
static void pv_device(int d) { if (d == pvDev) return; pvDev = d; if (pvReady) be_device(); SetTimer(wnd, T_IDLE, 1000, 0); redraw(); }
static void pv_sizes(void)
{
    HMENU m = CreatePopupMenu(); int i, k, c; WCHAR s[80]; static const int g[] = { G_DESKTOP, G_TABLET, G_PHONE };
    for (k = 0; k < 3; k++) { if (k) AppendMenuW(m, MF_SEPARATOR, 0, 0); for (i = 0; i < 7 && screens[k][i].w; i++) { _snwprintf(s, 80, L"%s\t%d x %d", screens[k][i].name, screens[k][i].w, screens[k][i].h); AppendMenuW(m, MF_STRING | (k == pvDev && i == pvPick[k] ? MF_CHECKED : 0), 1 + k * 8 + i, s); if (!(k == pvDev && i == pvPick[k])) menu_icon(m, g[k]); } }
    c = show_menu(m, pvSizeR.left, pvSizeR.bottom + S(4)); if (c) { int was = screens[pvDev][pvPick[pvDev]].apple; c--; pvPick[c / 8] = c % 8; if (c / 8 == pvDev && was != screens[pvDev][c % 8].apple && pvReady) be_device(); pv_device(c / 8); SetTimer(wnd, T_IDLE, 1000, 0); } redraw();
}
static void pv_click(int a)
{
    if (a < 3) pv_device(a); else if (a == 3) { pvTurn = !pvTurn; redraw(); } else if (a == 4) pv_reload(); else if (a == 5) { if (*pvAt && open_page(pvAt) == 2) say(L"This page is already open in your browser."); } else if (a == 6) pv_close(); else pv_sizes();
}

/* ---------- drawing ---------- */
static void draw_preview(int x, int y, int w, int h)
{
    static const struct { int g; const WCHAR *name, *tip; } b[] = { { G_DESKTOP, L"Desktop", L"Show as on a computer" }, { G_TABLET, L"Tablet", L"Show as on a tablet" }, { G_PHONE, L"Mobile", L"Show as on a phone" } };
    int i, names = w >= S(500), bw = names ? S(86) : S(32), bx = x + S(10), by = y + S(4), bh = S(27), right = x + w - S(8), vw, vh, aw, ah, gap = pvDev ? S(14) : 0, edge = pvDev ? S(7) : 0, over = 0, below = 0, tw; double k, d = dpi / 96.0; WCHAR s[60];
    box(x, y, w, h, C_SIDE); zone(x, y, w, h, Z_DEAD, 8);
    soft(bx, by, 3 * bw + 2, bh, S(6), C_GROUP, 255);
    for (i = 0; i < 3; i++) {
        int cx = bx + 1 + i * bw, hit = zone(cx, by, bw, bh, Z_PV, i), on = i == pvDev; COLORREF c = on || hit ? C_WHITE : RGB(170,170,170); tip(b[i].tip); if (on || hit) soft(cx + S(2), by + S(2), bw - S(4), bh - S(4), S(4), on ? C_STATUS : RGB(70,70,74), 255);
        if (names) { glyph(F_TINY, c, cx + S(8), by, S(16), bh, b[i].g); text(F_UI, c, cx + S(29), by, bw - S(30), bh, b[i].name, -1, 0); } else glyph(F_TINY, c, cx, by, bw, bh, b[i].g);
    }
    icon_button(right - S(26), y + S(5), S(26), 0xE8BB, Z_PV, 6, L"Close the preview", 0, F_TINY); icon_button(right - S(54), y + S(5), S(26), G_OUT, Z_PV, 5, L"Open in the browser", 0, F_TINY); icon_button(right - S(82), y + S(5), S(26), 0xE72C, Z_PV, 4, L"Load the page again", 0, F_TINY);
    /* the size of the screen, made smaller when it does not fit */
    vw = screens[pvDev][pvPick[pvDev]].w; vh = screens[pvDev][pvPick[pvDev]].h; if (pvDev && pvTurn) { i = vw; vw = vh; vh = i; }
    if (pvDev == 2 && !pvTurn) { over = S(17); below = S(11); }      /* a phone has a camera above and a bar below its screen */
    aw = w - 2 * gap - 2 * edge; ah = h - S(57) - 2 * gap - 2 * edge - over - below; if (aw < 20) aw = 20; if (ah < 20) ah = 20;
    if (!pvDev && is_md(pvPath)) { aw -= S(1); k = 1; vw = (int)(aw / d); vh = (int)(ah / d); pvArea = rc(x + S(1), y + S(57), aw, ah); }      /* text to read is never made smaller */
    else if (!pvDev) { aw -= S(1); k = aw / (vw * d); if (k > 1) { k = 1; vw = (int)(aw / d); } if (k < 0.25) k = 0.25; vh = (int)(ah / (k * d)); pvArea = rc(x + S(1), y + S(57), aw, ah); }
    else { k = aw / (vw * d); if (ah / (vh * d) < k) k = ah / (vh * d); if (k > 1) k = 1; if (k < 0.25) k = 0.25; i = (int)(vw * k * d + 0.5); pvArea = rc(x + (w - i) / 2, y + S(57) + gap + edge + over + (ah - (int)(vh * k * d)) / 2, i, (int)(vh * k * d + 0.5)); }
    pvZoom = k; _snwprintf(s, 60, L"%d x %d", vw, vh); tw = width(F_SMALL, s, -1); i = bx + 3 * bw + S(10);
    if (i + tw + S(26) < right - S(pvDev ? 114 : 86)) { int over = zone(i, by, tw + S(26), bh, Z_PV, 7); tip(L"Choose a screen size"); pvSizeR = rc(i, by, tw + S(26), bh); if (over) soft(i, by, tw + S(26), bh, S(5), C_WHITE, 28); text(F_SMALL, C_TEXT, i + S(6), by, tw + 2, bh, s, -1, 0); glyph(F_TINY, C_DIM, i + tw + S(8), by, S(14), bh, 0xE70D); }
    if (pvDev && i < right - S(110)) icon_button(right - S(110), y + S(5), S(26), G_TURN, Z_PV, 3, L"Turn the screen", pvTurn, F_TINY);
    /* address */
    shape("D 12 12 5", pvReady ? RGB(115,201,145) : RGB(229,192,123), x + S(11), y + S(40), S(12)); text(F_SMALL, RGB(169,169,169), x + S(28), y + S(35), w - S(100), S(22), pvAt, -1, DT_END_ELLIPSIS); _snwprintf(s, 60, L"%d%%", (int)(k * 100 + 0.5)); text(F_SMALL, C_DIM, right - S(60), y + S(35), S(56), S(22), s, -1, DT_RIGHT);
    clip(x, y + S(57), w, h - S(57)); box(x, y + S(57), w, h - S(57), C_EDIT); if (pvDev) { int px0 = pvArea.left, pw0 = pvArea.right - px0, mid = px0 + pw0 / 2; card(px0 - edge, pvArea.top - edge - over, pw0 + 2 * edge, pvArea.bottom - pvArea.top + 2 * edge + over + below, S(over ? 22 : 12), RGB(12,12,13), RGB(90,90,94));
        if (over) { if (screens[2][pvPick[2]].apple && pvPick[2]) soft(mid - S(24), pvArea.top - S(17), S(48), S(12), S(6), RGB(52,52,56), 255); else if (pvPick[2]) soft(mid - S(5), pvArea.top - S(16), S(10), S(10), S(5), RGB(52,52,56), 255); else soft(mid - S(20), pvArea.top - S(12), S(40), S(4), S(2), RGB(52,52,56), 255); soft(mid - S(34), pvArea.bottom + S(7), S(68), S(4), S(2), RGB(120,120,126), 255); } }
    unclip();
    if (pvArea.bottom > y + h) pvArea.bottom = y + h;
    { RECT m = rc(x + S(24), y + h / 2 - S(20), w - S(48), S(60)); SelectObject(back, font[F_UI]); SetTextColor(back, C_DIM); if (*pvError || !pvReady) DrawTextW(back, *pvError ? pvError : L"Starting the preview...", -1, &m, DT_CENTER | DT_WORDBREAK | DT_NOPREFIX); }
    if (*pvError) SetRectEmpty(&pvArea);
}
