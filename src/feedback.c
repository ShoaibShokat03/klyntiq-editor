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
static void fb_alert(const char *topic, int type)      /* tells the ntfy app that there is new feedback, never what it says */
{
    WCHAR url[400]; char body[40], got[8]; int i, n; lstrcpyW(url, L"https://ntfy.sh/"); if (testing && GetEnvironmentVariableW(L"KLYNTIQ_FEEDBACK", url, 300) && !GetEnvironmentVariableW(L"KLYNTIQ_NTFY", url, 300)) return;
    for (n = lstrlenW(url), i = 0; i < 64 && ((topic[i] | 32) >= 'a' && (topic[i] | 32) <= 'z' || topic[i] >= '0' && topic[i] <= '9' || topic[i] == '-' || topic[i] == '_'); i++) url[n++] = topic[i]; url[n] = 0;
    if (i) { sprintf(body, "New feedback: %S", fbTypes[type]); net(L"POST", url, L"Title: Klyntiq", body, 15000, got, sizeof got, 0, 0); }
}
static DWORD WINAPI fb_send(void *arg)          /* the first letter is the type, the request comes after it */
{
    char *body = arg, got[300], *ok; int type = *body - '0', status = net(L"POST", fb_url(), L"Content-Type: application/x-www-form-urlencoded; charset=utf-8", body + 1, 90000, got, sizeof got, 0, 0); const WCHAR *why = 0;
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

static void fb_box(int i, int x, int y, int w, int h) { card(x, y, w, h, S(4), C_INPUT, GetFocus() == fbEdit[i] ? C_FOCUS : RGB(75,75,78)); zone(x, y, w, h, Z_FEED, 6 + i); fbR[i] = i ? rc(x + S(6), y + S(5), w - S(12), h - S(9)) : rc(x + S(8), y + S(6), w - S(10), h - S(12)); }
static void draw_feedback(void)                 /* the same places, sizes and colours as the New project screen */
{
    static const int icons[] = { 0xE946, G_IDEA, 0xE712 }; static const WCHAR *what[] = { L"Broken or wrong", L"Something to add", L"Anything else" };
    int top = S(30), low = W < S(720), tight = low || H < S(520), pw = low ? W : W < S(900) ? S(290) : S(340), ph = low ? S(122) : H - top, lw = low ? W : W - pw, lb = low ? H - ph : H, pad = S(low ? 16 : 32), y = top + S(H < S(480) ? 58 : 92), wide = lw - 2 * pad, gap = S(10), ch = S(tight ? 34 : 62), i, x, cw1, over, px, py, fw, mh, busy = fbState == FB_SENDING; WCHAR win[60], s[200];
    if (wide > S(960)) wide = S(960); cw1 = (wide - 2 * gap) / 3;
    box(0, top, W, H - top, C_EDIT); zone(0, top, W, H - top, Z_DEAD, 9);
    text(F_BIG, C_WHITE, pad, top + S(8), lw - 2 * pad - (low ? S(30) : 0), S(46), L"Send feedback", -1, DT_END_ELLIPSIS);
    if (fbState == FB_SENT) {
        int m = top + (H - top) / 2 - S(80); soft((W - S(52)) / 2, m, S(52), S(52), S(26), RGB(115,201,145), 40); glyph(F_ICON, RGB(115,201,145), (W - S(52)) / 2, m, S(52), S(52), 0xE73E); text(F_HEAD, C_WHITE, 0, m + S(66), W, S(28), L"Thank you", -1, DT_CENTER); text(F_UI, C_DIM, 0, m + S(94), W, S(22), L"Your feedback was sent.", -1, DT_CENTER);
        push_button(W / 2 - S(125), m + S(132), S(120), S(32), 0, L"Write another", zone(W / 2 - S(125), m + S(132), S(120), S(32), Z_FEED, 5), 2); push_button(W / 2 + S(5), m + S(132), S(120), S(32), 0, L"Close", zone(W / 2 + S(5), m + S(132), S(120), S(32), Z_FEED, 4), 0);
        icon_button(W - S(42), top + S(12), S(30), 0xE8BB, Z_FEED, 4, L"Close (Esc)", 0, F_TINY); PostMessageW(wnd, WM_FEEDBACK, 2, 0); return;
    }
    if (H >= S(480)) text(F_UI, C_DIM, pad + S(2), top + S(54), lw - 2 * pad, S(22), L"Tell us what went wrong, or what you would like to have", -1, DT_END_ELLIPSIS);
    if (!tight) { text(F_HEAD, C_WHITE, pad, y, wide, S(26), L"What is it about?", -1, 0); y += S(34); }
    for (i = 0; i < 3; i++) {
        int on = i == fbType, is = S(tight ? 16 : 28); x = pad + i * (cw1 + gap); over = zone(x, y, cw1, ch, Z_FEED, i); card(x, y, cw1, ch, S(8), on ? RGB(30,48,66) : over ? RGB(50,50,54) : RGB(38,38,40), on ? C_FOCUS : over ? RGB(84,84,88) : RGB(54,54,57));
        if (tight) { int tw = width(F_UI, fbTypes[i], -1), at = x + (cw1 - tw - S(24)) / 2; glyph(F_TINY, on ? RGB(86,170,255) : C_DIM, at, y, is, ch, icons[i]); text(F_UI, C_WHITE, at + S(24), y, tw + 2, ch, fbTypes[i], -1, 0); }
        else { glyph(F_ICON, on ? RGB(86,170,255) : C_TEXT, x + S(14), y + (ch - is) / 2, is, is, icons[i]); text(F_UI, C_WHITE, x + S(56), y + S(11), cw1 - S(66), S(20), fbTypes[i], -1, DT_END_ELLIPSIS); text(F_SMALL, RGB(160,160,160), x + S(56), y + S(32), cw1 - S(66), S(18), what[i], -1, DT_END_ELLIPSIS); }
    }
    y += ch + gap; if (!tight) { y += S(8); text(F_HEAD, C_WHITE, pad, y, wide, S(26), L"Message", -1, 0); y += S(34); }
    mh = lb - y - S(low ? 10 : 32); if (mh > S(360)) mh = S(360); fb_box(0, pad, y, wide, mh);
    /* the right side */
    px = low ? 0 : lw; py = low ? lb : top; box(px, py, pw, ph, C_SIDE); zone(px, py, pw, ph, Z_DEAD, 9); px += S(low ? 16 : 24); fw = pw - S(low ? 32 : 48); fb_windows(win); _snwprintf(s, 200, L"Also sends: Klyntiq %s, %s. Never your files.", VERSION, win);
    if (!low) {
        glyph(F_ICON, RGB(86,170,255), px, py + S(26), S(32), S(32), icons[fbType]); text(F_HEAD, C_WHITE, px + S(46), py + S(20), fw - S(80), S(24), fbTypes[fbType], -1, DT_END_ELLIPSIS); text(F_SMALL, C_DIM, px + S(46), py + S(44), fw - S(46), S(18), what[fbType], -1, DT_END_ELLIPSIS); py += S(84);
        text(F_SMALL, RGB(180,180,180), px, py, fw, S(18), L"Your email, if you want an answer (optional)", -1, DT_END_ELLIPSIS); py += S(20); fb_box(1, px, py, fw, S(28)); py += S(42);
    } else { text(F_SMALL, RGB(180,180,180), px, py + S(12), S(100), S(28), L"Email (optional)", -1, 0); fb_box(1, px + S(100), py + S(12), fw - S(100), S(28)); py += S(50); }
    over = zone(px, py, fw, S(32), Z_FEED, 3); tip(L"Ctrl+Enter"); push_button(px, py, fw, S(32), busy ? 0 : G_SEND, busy ? L"Sending..." : L"Send feedback", over && !busy, busy ? 2 : 0); py += S(low ? 34 : 40);
    { RECT m = rc(px, py, fw, S(low ? 30 : 54)); SelectObject(back, font[F_SMALL]); SetTextColor(back, *fbError ? RGB(244,135,113) : C_DIM); DrawTextW(back, *fbError ? fbError : s, -1, &m, DT_WORDBREAK | DT_NOPREFIX); }
    icon_button(W - S(42), top + S(12), S(30), 0xE8BB, Z_FEED, 4, L"Close (Esc)", 0, F_TINY); PostMessageW(wnd, WM_FEEDBACK, 2, 0);
}
