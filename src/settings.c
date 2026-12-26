/* The settings page: sections on the left, the choices of one section on the right. */

enum { K_SWITCH, K_STEP, K_BUTTON, K_DANGER, K_FOLDER, K_PORT };
typedef struct { int section, kind, id; int *value; const WCHAR *name, *what, *button; } Setting;
static const struct { int glyph; const WCHAR *name, *what; } sections[] = {
    { 0xE8A5, L"Files", L"Saving and deleting" }, { 0xE70F, L"Editor", L"Text and typing" }, { 0xE790, L"Appearance", L"What is on the screen" }, { 0xE774, L"HTTP server", L"Open your pages in the browser from http://localhost" },
    { G_PHONE, L"Apps and phones", L"Tools for Android, iPhone, Windows and Mac apps, and their sizes" }, { 0xE765, L"Keyboard shortcuts", L"Click one to run it" }, { 0xE946, L"About and uninstall", L"Klyntiq, a small and fast code editor" } };
static WCHAR pcWhat[300], usbWhat[300], emuWhat[400], flutWhat[300], studWhat[300], usbButton[20] = L"Download", emuButton[20] = L"Download"; static void phone_measure(int full), phone_texts(void);      /* from apps.c */
enum { N_SECTIONS = 7, S_PHONES = 4, S_KEYS = 5, S_ABOUT = 6 };
static const Setting settings[] = {
    { 0, K_SWITCH, C_AUTOSAVE, &autoSave, L"Auto Save", L"Save a file one second after you stop typing, and when you leave the window. New files must be saved once with Ctrl+S." },
    { 0, K_SWITCH, 0, &askDelete, L"Ask before deleting", L"Ask before a file or folder goes to the Recycle Bin. Files with unsaved changes always ask." },
    { 0, K_FOLDER, 0, 0, L"Settings folder", L"Where Klyntiq keeps your settings and the text you have not saved yet.", L"Open" },
    { 1, K_STEP, 1, &codeSize, L"Text size", L"Size of the code. Ctrl and the mouse wheel do the same." },
    { 1, K_STEP, 2, &newTab, L"Indentation of new files", L"Spaces for each level. Files that already have indentation keep their own." },
    { 1, K_SWITCH, 0, &sugAuto, L"Suggestions while typing", L"Show words that fit. When this is off, Ctrl+Space still shows them." },
    { 1, K_SWITCH, C_WRAP, &wrapOn, L"Word wrap", L"Long lines go on in the next row, so nothing is hidden at the right. Alt+Z does the same." },
    { 1, K_SWITCH, C_CHECK, &chkOn, L"Check for mistakes", L"A red line under what is wrong, a moment after you stop typing. PHP, Node.js, Python, Go or Asaan must be on this PC. JSON always works." },
    { 1, K_SWITCH, C_FMTSAVE, &fmtOn, L"Format when I save", L"Uses the Prettier, Black or Ruff of the project, or gofmt. Runs the formatter that is inside the project folder." },
    { 1, K_BUTTON, C_SNIPPETS, 0, L"My snippets", L"A short word and Tab become a piece of code. Klyntiq has some for most languages, and you can write your own.", L"Edit" },
    { 2, K_SWITCH, 0, &mapOn, L"Minimap", L"A small picture of the whole file on the right side." },
    { 2, K_SWITCH, 0, &sideOn, L"Side bar", L"Explorer and search on the left side. Ctrl+B does the same." },
    { 3, K_SWITCH, 0, &liveOn, L"Reload pages when I save", L"Pages open in the browser load again after you save a file." },
    { 3, K_PORT, C_PORTS, &portWanted, L"Port", L"The number in the address. Click it to see which ports are free. If it is busy at the start, the next free one is used." },
    { 3, K_BUTTON, C_SERVE, 0, L"Open the current file", L"The same as the Start button above the text. The address starts with http, not https. Only this PC can open it.", L"Open" },
    { 3, K_BUTTON, C_STOPSERVE, 0, L"Stop the server", L"Pages that are open in the browser stop working.", L"Stop" },
    { 4, K_BUTTON, C_PHONES, 0, L"This PC", pcWhat, L"Check again" },
    { 4, K_BUTTON, C_USBTOOLS, 0, L"USB phone tools", usbWhat, usbButton },
    { 4, K_BUTTON, C_EMULATOR, 0, L"Android emulator", emuWhat, emuButton },
    { 4, K_BUTTON, C_FLUTTER, 0, L"Flutter", flutWhat, L"Web page" },
    { 4, K_BUTTON, C_STUDIO, 0, L"Android Studio", studWhat, L"Web page" },
    { 6, K_BUTTON, C_UPDATE, 0, L"Updates", upWhat, upButton },
    { 6, K_SWITCH, 0, &upAuto, L"Look for updates by itself", L"Asks GitHub for the newest version every few hours. An Update button then appears at the top. Nothing is installed until you press it." },
    { 6, K_BUTTON, C_FEEDBACK, 0, L"Send feedback", L"Tell us about a problem or an idea, without leaving Klyntiq.", L"Write" },
    { 6, K_BUTTON, C_ABOUT, 0, L"About Klyntiq", L"Written in C with the Windows API. Your files and text are never sent.", L"Show" },
    { 6, K_DANGER, C_UNINSTALL, 0, L"Uninstall Klyntiq", L"Removes the program and its shortcuts. Your projects, settings and unsaved text stay on this PC.", L"Uninstall" } };
enum { N_SETTINGS = sizeof settings / sizeof *settings };

static int first_of(int section) { int i; for (i = 0; i < N_SETTINGS; i++) if (settings[i].section == section) return i; return -1; }
static void pick_section(int s) { setSection = (s + N_SECTIONS) % N_SECTIONS; setAt = first_of(setSection); setTop = 0; if (setSection == S_PHONES) { phone_texts(); phone_measure(1); } redraw(); }
static void zoom(int size);
static void use_setting(int i, int by)
{
    static const int tabs[] = { 2, 4, 8 }; const Setting *s = settings + i; const int *list; int n, k; if (i < 0 || i >= N_SETTINGS) return; setAt = i;
    switch (s->kind) {
    case K_SWITCH: if (s->id) run_command(s->id); else *s->value = !*s->value; break;
    case K_STEP: if (s->id == 1) { zoom(codeSize + by); break; } list = tabs; n = 3; for (k = 0; k < n - 1 && list[k] < *s->value; k++) ; *s->value = list[within(k + by, 0, n - 1)]; break;
    case K_FOLDER: shell_open(0, dataDir, 0); break;
    default: run_command(s->id);
    }
    SetTimer(wnd, T_IDLE, 1000, 0); redraw();
}
static int settings_key(int vk)
{
    int by = vk == VK_UP ? -1 : 1, k; setKeys = vk != VK_ESCAPE;
    switch (vk) {
    case VK_ESCAPE: setOn = 0; redraw(); break;
    case VK_TAB: pick_section(setSection + (GetKeyState(VK_SHIFT) < 0 ? -1 : 1)); break;
    case VK_PRIOR: case VK_NEXT: if (setSection == S_KEYS) { setTop += vk == VK_NEXT ? 10 : -10; redraw(); } else pick_section(setSection + (vk == VK_NEXT ? 1 : -1)); break;
    case VK_UP: case VK_DOWN: if (setSection == S_KEYS) setTop += by; else { k = setAt + by; if (k >= 0 && k < N_SETTINGS && settings[k].section == setSection) { setAt = k; setTop = k - first_of(setSection) - 1; } } redraw(); break;
    case VK_LEFT: case VK_RIGHT: if (setAt >= 0 && settings[setAt].kind == K_STEP) use_setting(setAt, vk == VK_LEFT ? -1 : 1); break;
    case VK_RETURN: case VK_SPACE: if (setAt >= 0 && settings[setAt].kind != K_STEP) use_setting(setAt, 1); break;
    }
    return 1;
}

static int setting_h(int i, int w) { RECT m = rc(0, 0, w - S(170), 1000); int h; SelectObject(back, font[F_SMALL]); DrawTextW(back, settings[i].what, -1, &m, DT_WORDBREAK | DT_NOPREFIX | DT_CALCRECT); h = S(44) + m.bottom; return h < S(62) ? S(62) : h; }
static void draw_settings(void)
{
    int top = S(30), thin = W < S(640), nav = thin ? S(52) : W < S(800) ? S(190) : S(240), x = nav + (W < S(800) ? S(20) : S(48)), w = W - x - S(W < S(800) ? 20 : 32), nr = H - top < S(368) ? (H - top - S(82)) / N_SECTIONS : S(38), y, i, row, bottom = H - S(16); WCHAR t[80];
    if (w > S(760)) w = S(760); box(0, top, W, H - top, C_EDIT); box(0, top, nav, H - top, C_SIDE); zone(0, top, W, H - top, Z_DEAD, 7);
    if (!thin) text(F_BIG, C_WHITE, S(20), top + S(14), nav - S(24), S(44), L"Settings", -1, DT_END_ELLIPSIS);
    for (i = 0; i < N_SECTIONS; i++) {
        int ny = top + S(74) + i * nr, over = zone(0, ny, nav, nr - S(2), Z_SET, 1000 + i), on = i == setSection; if (thin) tip(sections[i].name);
        if (on || over) soft(S(6), ny, nav - S(12), nr - S(2), S(5), on ? C_PICKOFF : C_HOVER, 255);
        glyph(F_ICON, on ? C_WHITE : C_DIM, S(14), ny, S(26), nr - S(2), sections[i].glyph); text(F_UI, on ? C_WHITE : C_TEXT, S(48), ny, nav - S(54), nr - S(2), sections[i].name, -1, DT_END_ELLIPSIS);
    }
    icon_button(W - S(46), top + S(18), S(30), 0xE8BB, Z_CMD, C_SETTINGS, L"Close settings (Esc)", 0, F_TINY);
    y = top + S(14); text(F_BIG, C_WHITE, x, y, w - S(20), S(44), sections[setSection].name, -1, DT_END_ELLIPSIS); y += S(44);
    lstrcpynW(t, sections[setSection].what, 80); if (setSection == 3) { if (listener) _snwprintf(t, 80, L"Serving \"%.24s\" at http://localhost:%d", leaf(srv_top()), srvPort); else if (server_on()) _snwprintf(t, 80, L"PHP server running at http://localhost:%d", phpPort); }
    text(F_UI, setSection == 3 && server_on() ? RGB(115,201,145) : C_DIM, x, y, w, S(22), t, -1, DT_END_ELLIPSIS); y += S(38); box(x, y - S(8), w, 1, RGB(60,60,60));
    if (setSection == S_KEYS) {
        int n = 0, at = 0, vis; row = S(28); vis = (bottom - y) / row; for (i = 0; commands[i].id; i++) n += commands[i].name && *commands[i].keys;
        setTop = within(setTop, 0, n > vis ? n - vis : 0);
        for (i = 0; commands[i].id; i++) {
            int kw, ry; if (!commands[i].name || !*commands[i].keys) continue; if (at < setTop || at >= setTop + vis) { at++; continue; } ry = y + (at - setTop) * row;
            if (zone(x, ry, w, row, Z_SET, 2000 + i)) box(x, ry, w, row, C_HOVER); else if (at & 1) box(x, ry, w, row, RGB(34,34,35)); text(F_UI, C_TEXT, x + S(10), ry, w - S(170), row, commands[i].name, -1, DT_END_ELLIPSIS);
            kw = width(F_SMALL, commands[i].keys, -1) + S(14); soft(x + w - kw - S(18), ry + S(4), kw, row - S(8), S(4), RGB(58,61,65), 255); text(F_SMALL, C_WHITE, x + w - kw - S(18), ry, kw, row, commands[i].keys, -1, DT_CENTER); at++;
        }
        if (n > vis) { int sh = vis * row, bh = sh * vis / n; box(x + w - S(6), y + MulDiv(sh - bh, setTop, n - vis), S(6), bh, RGB(90,90,90)); }
        return;
    }
    if (setSection == S_ABOUT) { logo(x + S(12), y + S(10), S(32)); text(F_BOLD, C_WHITE, x + S(58), y + S(6), w - S(60), S(22), L"Klyntiq", -1, 0); text(F_SMALL, C_DIM, x + S(58), y + S(26), w - S(60), S(20), exeDir, -1, DT_PATH_ELLIPSIS); y += S(64); }
    {   /* in a low window the list scrolls */
        int k = first_of(setSection), n = 0, room = bottom - y, need = 0, least; for (i = k; i < N_SETTINGS && settings[i].section == setSection; i++) n++;
        for (least = n; least > 0; least--) { need += setting_h(k + least - 1, w) + S(6); if (need > room + S(6)) break; } if (least >= n) least = n - 1; setTop = within(setTop, 0, least);
        if (least) text(F_SMALL, C_DIM, x, H - S(18), w, S(16), L"Scroll for more", -1, DT_CENTER);
    }
    for (i = first_of(setSection) + setTop; i < N_SETTINGS; i++) {
        const Setting *s = settings + i; int over, right = x + w - S(14), by, wide = w - S(170), on; RECT r; if (s->section != setSection || (i > first_of(setSection) + setTop && y + setting_h(i, w) > H - S(18))) break;
        r = rc(x + S(14), 0, wide, 1000); row = setting_h(i, w);
        over = zone(x, y, w, row, Z_SET, i); card(x, y, w, row, S(6), over ? RGB(46,46,49) : RGB(38,38,40), i == setAt && setKeys ? C_FOCUS : RGB(54,54,57));
        text(F_UI, C_WHITE, x + S(14), y + S(10), wide, S(22), s->name, -1, DT_END_ELLIPSIS); r.top = y + S(32); r.bottom = y + row; SelectObject(back, font[F_SMALL]); SetTextColor(back, RGB(160,160,160)); DrawTextW(back, s->what, -1, &r, DT_WORDBREAK | DT_NOPREFIX);
        by = y + (row - S(28)) / 2;
        if (s->kind == K_SWITCH) { on = *s->value; text(F_SMALL, on ? C_WHITE : C_DIM, right - S(90), y, S(40), row, on ? L"On" : L"Off", -1, DT_RIGHT); soft(right - S(40), by + S(4), S(40), S(20), S(10), on ? C_STATUS : RGB(90,90,94), 255); soft(right - (on ? S(17) : S(37)), by + S(7), S(14), S(14), S(7), C_WHITE, 255); }
        else if (s->kind == K_STEP) { card(right - S(116), by, S(116), S(28), S(4), C_INPUT, RGB(80,80,84)); icon_button(right - S(116), by, S(28), 0xE738, Z_SET, 200 + i, L"Less", 0, F_TINY); icon_button(right - S(28), by, S(28), 0xE710, Z_SET, 300 + i, L"More", 0, F_TINY); _snwprintf(t, 80, L"%d", *s->value); text(F_UI, C_WHITE, right - S(88), by, S(60), S(28), t, -1, DT_CENTER); }
        else if (s->kind == K_PORT) { portR = rc(right - S(116), by, S(116), S(28)); card(right - S(116), by, S(116), S(28), S(4), over ? RGB(75,75,78) : C_INPUT, RGB(80,80,84)); _snwprintf(t, 80, L"%d", server_port()); text(F_UI, C_WHITE, right - S(104), by, S(70), S(28), t, -1, 0); glyph(F_TINY, C_TEXT, right - S(26), by, S(20), S(28), 0xE70D); }
        else push_button(right - S(110), by, S(110), S(28), s->kind == K_FOLDER ? 0xE8B7 : s->id == C_SERVE ? G_OUT : command_icon(s->id), s->button, over, s->kind == K_DANGER);
        y += row + S(6);
    }
}
static void settings_click(int a)
{
    setKeys = 0;
    if (a >= 2000) { setOn = 0; focusAt = D ? AT_TEXT : AT_NONE; run_command(commands[a - 2000].id); } else if (a >= 1000) pick_section(a - 1000);
    else if (a >= 300) use_setting(a - 300, 1); else if (a >= 200) use_setting(a - 200, -1); else if (settings[a].kind == K_STEP) { setAt = a; redraw(); } else use_setting(a, 1);
}
