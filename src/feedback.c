/* The feedback box: Help > Send Feedback. The text goes to a Google Sheet through its Apps Script, and only when Send is pressed. */
#define FEEDBACK_URL L"https://script.google.com/macros/s/AKfycbzgmpo5h8HztKjmiNGRVDwU2RsTYDcvcBRprGcjiye5I-a1Sd0qWfwhVenUi_077lK9/exec"

enum { FB_WRITE, FB_SENDING, FB_SENT };
static HWND fbEdit[2]; static WNDPROC fbOld; static HBRUSH fbBrush; static HFONT fbFont; static RECT fbR[2]; static WCHAR *fbKept[2]; static const WCHAR *fbError = L""; static int fbState, fbType; static LONG volatile fbBusy;
static const WCHAR *fbTypes[] = { L"Problem", L"Idea", L"Other" };

static const WCHAR *fb_url(void) { static WCHAR u[600]; if (testing && GetEnvironmentVariableW(L"KLYNTIQ_FEEDBACK", u, 600)) return u; return FEEDBACK_URL; }
static WCHAR *fb_text(int i) { int n = GetWindowTextLengthW(fbEdit[i]); WCHAR *t = calloc(n + 2, 2); if (t) GetWindowTextW(fbEdit[i], t, n + 1); return t; }
static void fb_windows(WCHAR *out)
{
    DWORD v[80]; LONG (WINAPI *f)(void *) = from_dll(L"ntdll.dll", "RtlGetVersion"); memset(v, 0, sizeof v); v[0] = 276; lstrcpyW(out, L"Windows"); if (f && !f(v)) _snwprintf(out, 40, L"Windows %u (%u)", v[1] == 10 && v[3] >= 22000 ? 11 : v[1], v[3]);
}
static char *fb_add(char *b, int *n, int *cap, const char *name, const WCHAR *w)      /* one more name=value for the request */
{
    int k = WideCharToMultiByte(CP_UTF8, 0, w, -1, 0, 0, 0, 0), i; char *u = calloc(k + 1, 1); if (!u) return b; WideCharToMultiByte(CP_UTF8, 0, w, -1, u, k, 0, 0);
    b = grow(b, *n + 3 * k + 40, cap, 1); *n += sprintf(b + *n, "%s%s=", *n > 1 ? "&" : "", name);
    for (i = 0; u[i]; i++) { BYTE c = u[i]; if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) b[(*n)++] = c; else *n += sprintf(b + *n, "%%%02X", c); } b[*n] = 0; free(u); return b;
}
static int fb_post(const WCHAR *url, const WCHAR *head, char *body, int wait, char *got, int size)      /* the answer's status, 0: no answer, -1: this PC can't do it */
{
    const WCHAR *p = wcsstr(url, L"://"); WCHAR host[200]; int secure = !wcsncmp(url, L"https://", 8), port = secure ? 443 : 80, i = 0, n = strlen(body), len = 0; void *s = 0, *c = 0, *r = 0; DWORD k, status = -1, z = 4;
    void *(WINAPI *Open)(const WCHAR *, DWORD, const WCHAR *, const WCHAR *, DWORD) = from_dll(L"winhttp.dll", "WinHttpOpen"), *(WINAPI *Connect)(void *, const WCHAR *, WORD, DWORD) = from_dll(L"winhttp.dll", "WinHttpConnect");
    void *(WINAPI *Request)(void *, const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR **, DWORD) = from_dll(L"winhttp.dll", "WinHttpOpenRequest"); BOOL (WINAPI *Times)(void *, int, int, int, int) = from_dll(L"winhttp.dll", "WinHttpSetTimeouts");
    BOOL (WINAPI *Send)(void *, const WCHAR *, DWORD, void *, DWORD, DWORD, DWORD_PTR) = from_dll(L"winhttp.dll", "WinHttpSendRequest"), (WINAPI *Answer)(void *, void *) = from_dll(L"winhttp.dll", "WinHttpReceiveResponse");
    BOOL (WINAPI *Read)(void *, void *, DWORD, DWORD *) = from_dll(L"winhttp.dll", "WinHttpReadData"), (WINAPI *Info)(void *, DWORD, const WCHAR *, void *, DWORD *, DWORD *) = from_dll(L"winhttp.dll", "WinHttpQueryHeaders"), (WINAPI *Close)(void *) = from_dll(L"winhttp.dll", "WinHttpCloseHandle");
    *got = 0; if (!Open || !Connect || !Request || !Times || !Send || !Answer || !Read || !Info || !Close || !p) return -1;
    for (p += 3; *p && *p != '/' && *p != ':' && i < 199; ) host[i++] = *p++; host[i] = 0; if (*p == ':') { port = _wtoi(p + 1); while (*p && *p != '/') p++; }
    if ((s = Open(L"Klyntiq", 0, 0, 0, 0)) && Times(s, 10000, 10000, 15000, wait) && (c = Connect(s, host, port, 0)) && (r = Request(c, L"POST", p, 0, 0, 0, secure ? 0x00800000 : 0))) {
        status = 0; if (Send(r, head, -1, body, n, n, 0) && Answer(r, 0)) { Info(r, 19 | 0x20000000, 0, &status, &z, 0); while (len < size - 1 && Read(r, got + len, size - 1 - len, &k) && k) len += k; got[len] = 0; }
    }
    if (r) Close(r); if (c) Close(c); if (s) Close(s); return status;
}
static void fb_alert(const char *topic, int type)      /* tells the ntfy app that there is new feedback, never what it says */
{
    WCHAR url[400]; char body[40], got[8]; int i, n; lstrcpyW(url, L"https://ntfy.sh/"); if (testing && GetEnvironmentVariableW(L"KLYNTIQ_FEEDBACK", url, 300) && !GetEnvironmentVariableW(L"KLYNTIQ_NTFY", url, 300)) return;
    for (n = lstrlenW(url), i = 0; i < 64 && ((topic[i] | 32) >= 'a' && (topic[i] | 32) <= 'z' || topic[i] >= '0' && topic[i] <= '9' || topic[i] == '-' || topic[i] == '_'); i++) url[n++] = topic[i]; url[n] = 0;
    if (i) { sprintf(body, "New feedback: %S", fbTypes[type]); fb_post(url, L"Title: Klyntiq", body, 15000, got, sizeof got); }
}
static DWORD WINAPI fb_send(void *arg)          /* the first letter is the type, the request comes after it */
{
    char *body = arg, got[300], *ok; int type = *body - '0', status = fb_post(fb_url(), L"Content-Type: application/x-www-form-urlencoded; charset=utf-8", body + 1, 90000, got, sizeof got); const WCHAR *why = 0;
    free(body); ok = strstr(got, "klyntiq:ok");
    if (status < 0) why = L"This PC can't send feedback."; else if (!status) why = L"Not sent. Check your internet and try again."; else if (strstr(got, "klyntiq:busy")) why = L"Many messages right now. Try again later."; else if (status != 200 || !ok) why = L"Not sent. Please try again later.";
    PostMessageW(wnd, WM_FEEDBACK, 0, (LPARAM)why); if (!why && ok[10] == ':') fb_alert(ok + 11, type); InterlockedDecrement(&fbBusy); return 0;
}

static void fb_layout(void)                     /* puts the two text boxes where they were drawn */
{
    int i; for (i = 0; i < 2; i++) if (fbEdit[i]) { RECT r = fbR[i]; int show = fbState != FB_SENT && r.right > r.left; if (show) SetWindowPos(fbEdit[i], 0, r.left, r.top, r.right - r.left, r.bottom - r.top, SWP_NOZORDER | SWP_NOACTIVATE); if (!IsWindowVisible(fbEdit[i]) == show) ShowWindow(fbEdit[i], show ? SW_SHOWNA : SW_HIDE); }
}
static void fb_close(void)                      /* what was written stays for the next time */
{
    int i; if (!fbOn) return; for (i = 0; i < 2; i++) { free(fbKept[i]); fbKept[i] = fb_text(i); } fbOn = 0; for (i = 0; i < 2; i++) { DestroyWindow(fbEdit[i]); fbEdit[i] = 0; } if (fbFont) DeleteObject(fbFont); fbFont = 0;
    if (fbState == FB_SENT) fbState = FB_WRITE; SetFocus(wnd); focusField = -1; focusAt = D ? AT_TEXT : AT_NONE; redraw();
}
static void fb_go(void)
{
    WCHAR *t, *m, win[60]; char *b = 0; int n = 0, cap = 0, i, k; if (fbState != FB_WRITE) return; t = fb_text(0); m = fb_text(1); if (!t || !m) { free(t); free(m); return; }
    for (i = 0; t[i] && t[i] <= ' '; i++) ; for (k = 0; m[k] && m[k] != '@'; k++) ;
    if (!t[i]) { fbError = L"Write your message first."; SetFocus(fbEdit[0]); } else if (*m && (!m[k] || !k || !wcschr(m + k, '.'))) { fbError = L"This email address is not complete."; SetFocus(fbEdit[1]); } else if (!*fb_url()) fbError = L"This version can't send feedback yet.";
    else {
        fb_windows(win); if (!(b = calloc(cap = 200, 1))) { free(t); free(m); return; } *b = '0' + fbType; n = 1; b = fb_add(b, &n, &cap, "type", fbTypes[fbType]); b = fb_add(b, &n, &cap, "message", t); b = fb_add(b, &n, &cap, "email", m); b = fb_add(b, &n, &cap, "app", VERSION); b = fb_add(b, &n, &cap, "windows", win);
        fbError = L""; fbState = FB_SENDING; for (i = 0; i < 2; i++) SendMessageW(fbEdit[i], 0xCF, 1, 0); InterlockedIncrement(&fbBusy); start_thread(fb_send, b);      /* 0xCF: read only while it is sent */
    }
    free(t); free(m); redraw();
}
static void fb_done(const WCHAR *why)           /* the thread has finished; why is empty when it worked */
{
    int i; fbState = why ? FB_WRITE : FB_SENT; fbError = why ? why : L"";
    if (!why) { free(fbKept[0]); fbKept[0] = 0; if (fbOn) { SetWindowTextW(fbEdit[0], L""); SetFocus(wnd); } else fbState = FB_WRITE; }
    if (fbOn) for (i = 0; i < 2; i++) SendMessageW(fbEdit[i], 0xCF, 0, 0); else say(why ? L"Your feedback was not sent. It is still in Help > Send Feedback." : L"Thank you. Your feedback was sent."); redraw();
}
static LRESULT CALLBACK fb_proc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    int ctrl = GetKeyState(VK_CONTROL) < 0;
    if (m == WM_KEYDOWN) { if (w == VK_ESCAPE) { PostMessageW(wnd, WM_FEEDBACK, 1, 0); return 0; } if (w == VK_TAB) { SetFocus(fbEdit[h == fbEdit[0]]); return 0; } if (w == VK_RETURN && (ctrl || h == fbEdit[1])) { fb_go(); return 0; } if (w == 'A' && ctrl) { SendMessageW(h, EM_SETSEL, 0, -1); return 0; } }
    if (m == WM_CHAR && (w == 27 || w == 9 || w == 1 || w == 127 || w == 10 || (w == 13 && h == fbEdit[1]))) return 0;
    if (m == WM_SETFOCUS || m == WM_KILLFOCUS) redraw(); return CallWindowProcW(fbOld, h, m, w, l);
}
static void fb_open(void)
{
    int i; HRESULT (WINAPI *theme)(HWND, const WCHAR *, const WCHAR *) = from_dll(L"uxtheme.dll", "SetWindowTheme"); if (fbOn) return;
    setOn = 0; newOn = 0; sugOn = 0; fbOn = 1; fbError = L""; focusAt = AT_NONE; focusField = -1; SetRectEmpty(fbR); SetRectEmpty(fbR + 1); if (!fbBrush) fbBrush = CreateSolidBrush(C_INPUT); fbFont = make_font(L"Segoe UI", S(13), 400);
    for (i = 0; i < 2; i++) {
        fbEdit[i] = CreateWindowExW(0, L"EDIT", fbKept[i] ? fbKept[i] : L"", WS_CHILD | (i ? 0x80 : 0x1004 | 0x40), 0, 0, 10, 10, wnd, 0, GetModuleHandleW(0), 0); fbOld = (WNDPROC)SetWindowLongPtrW(fbEdit[i], -4, (LONG_PTR)fb_proc);
        SendMessageW(fbEdit[i], WM_SETFONT, (WPARAM)fbFont, 0); SendMessageW(fbEdit[i], 0xC5, i ? 200 : 4000, 0); if (theme) theme(fbEdit[i], L"DarkMode_Explorer", 0); if (fbState == FB_SENDING) SendMessageW(fbEdit[i], 0xCF, 1, 0);
    }
    redraw(); UpdateWindow(wnd); fb_layout(); SetFocus(fbEdit[0]); SendMessageW(fbEdit[0], EM_SETSEL, 4000, 4000);
}
static void fb_click(int a)
{
    if (a < 3) { if (fbState == FB_WRITE) fbType = a; SetFocus(fbEdit[0]); redraw(); } else if (a == 3) fb_go(); else if (a == 4) fb_close(); else if (a == 5) { fbState = FB_WRITE; redraw(); UpdateWindow(wnd); fb_layout(); SetFocus(fbEdit[0]); } else SetFocus(fbEdit[a - 6]);
}

static void draw_feedback(void)
{
    static const int icons[] = { 0xE946, G_IDEA, 0xE712 }; int top = S(30), low = H - top < S(430), w = W - S(32), h = H - top - S(low ? 16 : 32), x, y, i, cx, fw, mh, on, over; HWND f = GetFocus(); WCHAR win[60], s[200];
    if (w > S(560)) w = S(560); if (h > S(460)) h = S(460); x = (W - w) / 2; y = top + (H - top - h) / 2; cx = x + S(20); fw = w - S(40);
    box(0, top, W, H - top, C_EDIT); zone(0, top, W, H - top, Z_DEAD, 9); card(x, y, w, h, S(8), C_SIDE, RGB(69,69,69)); icon_button(x + w - S(38), y + S(10), S(28), 0xE8BB, Z_FEED, 4, L"Close (Esc)", 0, F_TINY);
    if (fbState == FB_SENT) {
        int m = y + h / 2 - S(80); soft((W - S(52)) / 2, m, S(52), S(52), S(26), RGB(115,201,145), 40); glyph(F_ICON, RGB(115,201,145), (W - S(52)) / 2, m, S(52), S(52), 0xE73E); text(F_HEAD, C_WHITE, x, m + S(66), w, S(28), L"Thank you", -1, DT_CENTER); text(F_UI, C_DIM, x, m + S(94), w, S(22), L"Your feedback was sent.", -1, DT_CENTER);
        push_button(W / 2 - S(125), m + S(132), S(120), S(32), 0, L"Write another", zone(W / 2 - S(125), m + S(132), S(120), S(32), Z_FEED, 5), 2); push_button(W / 2 + S(5), m + S(132), S(120), S(32), 0, L"Close", zone(W / 2 + S(5), m + S(132), S(120), S(32), Z_FEED, 4), 0); PostMessageW(wnd, WM_FEEDBACK, 2, 0); return;
    }
    text(F_HEAD, C_WHITE, cx, y + S(12), fw - S(30), S(26), L"Send feedback", -1, 0); y += S(12); h -= S(12); if (!low) text(F_UI, C_DIM, cx, y + S(28), fw, S(20), L"Tell us what went wrong or what you would like to have.", -1, DT_END_ELLIPSIS); i = S(low ? 34 : 60); y += i; h -= i;
    for (i = 0; i < 3; i++) { int bw = (fw - S(16)) / 3, bx = cx + i * (bw + S(8)), tw = width(F_UI, fbTypes[i], -1), at = bx + (bw - tw - S(24)) / 2; on = i == fbType; over = zone(bx, y, bw, S(30), Z_FEED, i); card(bx, y, bw, S(30), S(6), on ? RGB(30,48,66) : over ? RGB(50,50,54) : RGB(45,45,48), on ? C_FOCUS : over ? RGB(84,84,88) : RGB(62,62,65)); glyph(F_TINY, on ? RGB(86,170,255) : C_DIM, at, y, S(16), S(30), icons[i]); text(F_UI, on ? C_WHITE : C_TEXT, at + S(24), y, tw + 2, S(30), fbTypes[i], -1, 0); }
    y += S(40); h -= S(40); mh = h - S(low ? 128 : 134);
    card(cx, y, fw, mh, S(4), C_INPUT, f == fbEdit[0] ? C_FOCUS : RGB(75,75,78)); zone(cx, y, fw, mh, Z_FEED, 6); fbR[0] = rc(cx + S(8), y + S(6), fw - S(10), mh - S(12)); y += mh + S(10);
    text(F_SMALL, RGB(180,180,180), cx, y, S(110), S(28), L"Email (optional)", -1, 0); card(cx + S(110), y, fw - S(110), S(28), S(4), C_INPUT, f == fbEdit[1] ? C_FOCUS : RGB(75,75,78)); zone(cx + S(110), y, fw - S(110), S(28), Z_FEED, 7); fbR[1] = rc(cx + S(118), y + S(5), fw - S(126), S(19)); y += S(34);
    fb_windows(win); _snwprintf(s, 200, L"Also sends: Klyntiq %s, %s. Never your files.", VERSION, win); text(F_SMALL, C_DIM, cx, y, fw, S(20), s, -1, DT_END_ELLIPSIS); y += S(low ? 28 : 32);
    text(F_SMALL, RGB(244,135,113), cx, y, fw - S(110), S(32), fbError, -1, DT_END_ELLIPSIS); over = zone(cx + fw - S(100), y, S(100), S(32), Z_FEED, 3); tip(L"Ctrl+Enter"); push_button(cx + fw - S(100), y, S(100), S(32), fbState == FB_SENDING ? 0 : G_SEND, fbState == FB_SENDING ? L"Sending..." : L"Send", over && fbState == FB_WRITE, fbState == FB_SENDING ? 2 : 0);
    PostMessageW(wnd, WM_FEEDBACK, 2, 0);
}
