/* The settings page: sections on the left, the choices of one section on the right. */

enum { K_SWITCH, K_STEP, K_BUTTON, K_DANGER, K_FOLDER };
typedef struct { int section, kind, id; int *value; const WCHAR *name, *what, *button; } Setting;
static const struct { int glyph; const WCHAR *name, *what; } sections[] = {
    { 0xE7C3, L"Files", L"Saving and deleting" }, { 0xE70F, L"Editor", L"Text and typing" }, { 0xE790, L"Appearance", L"What is on the screen" }, { 0xE774, L"HTTP server", L"Open your pages in the browser from http://localhost" },
    { 0xE765, L"Keyboard shortcuts", L"Click one to run it" }, { 0xE946, L"About and uninstall", L"Klyntiq, a small and fast code editor" } };
enum { N_SECTIONS = 6, S_KEYS = 4, S_ABOUT = 5 };
static const Setting settings[] = {
    { 0, K_SWITCH, C_AUTOSAVE, &autoSave, L"Auto Save", L"Save a file one second after you stop typing, and when you leave the window. New files must be saved once with Ctrl+S." },
    { 0, K_SWITCH, 0, &askDelete, L"Ask before deleting", L"Ask before a file or folder goes to the Recycle Bin. Files with unsaved changes always ask." },
    { 0, K_FOLDER, 0, 0, L"Settings folder", L"Where Klyntiq keeps your settings and the text you have not saved yet.", L"Open" },
    { 1, K_STEP, 1, &codeSize, L"Text size", L"Size of the code. Ctrl and the mouse wheel do the same." },
    { 1, K_STEP, 2, &newTab, L"Indentation of new files", L"Spaces for each level. Files that already have indentation keep their own." },
    { 1, K_SWITCH, 0, &sugAuto, L"Suggestions while typing", L"Show words that fit. When this is off, Ctrl+Space still shows them." },
    { 2, K_SWITCH, 0, &mapOn, L"Minimap", L"A small picture of the whole file on the right side." },
    { 2, K_SWITCH, 0, &sideOn, L"Side bar", L"Explorer and search on the left side. Ctrl+B does the same." },
    { 3, K_SWITCH, 0, &liveOn, L"Reload pages when I save", L"Pages open in the browser load again after you save a file." },
    { 3, K_STEP, 3, &portWanted, L"Port", L"The number in the address. If it is busy, the next free one is used. It counts from the next start of the server." },
    { 3, K_BUTTON, C_SERVE, 0, L"Open the current file", L"The same as the globe button next to Run. Only this PC can open these pages.", L"Open" },
    { 3, K_BUTTON, C_STOPSERVE, 0, L"Stop the server", L"Pages that are open in the browser stop working.", L"Stop" },
    { 5, K_BUTTON, C_ABOUT, 0, L"About Klyntiq", L"Written in C with the Windows API. It never sends anything to the internet.", L"Show" },
    { 5, K_DANGER, C_UNINSTALL, 0, L"Uninstall Klyntiq", L"Removes the program and its shortcuts. Your projects, settings and unsaved text stay on this PC.", L"Uninstall" } };
enum { N_SETTINGS = sizeof settings / sizeof *settings };

static int first_of(int section) { int i; for (i = 0; i < N_SETTINGS; i++) if (settings[i].section == section) return i; return -1; }
static void pick_section(int s) { setSection = (s + N_SECTIONS) % N_SECTIONS; setAt = first_of(setSection); setTop = 0; redraw(); }
static void zoom(int size);
static void use_setting(int i, int by)
{
    static const int tabs[] = { 2, 4, 8 }, ports[] = { 3000, 5000, 5500, 8000, 8080, 8888 }; const Setting *s = settings + i; const int *list; int n, k; if (i < 0 || i >= N_SETTINGS) return; setAt = i;
    switch (s->kind) {
    case K_SWITCH: if (s->id) run_command(s->id); else *s->value = !*s->value; break;
    case K_STEP: if (s->id == 1) { zoom(codeSize + by); break; } list = s->id == 2 ? tabs : ports; n = s->id == 2 ? 3 : 6; for (k = 0; k < n - 1 && list[k] < *s->value; k++) ; *s->value = list[within(k + by, 0, n - 1)]; break;
    case K_FOLDER: shell_open(0, dataDir, 0); break;
    default: run_command(s->id);
    }
    SetTimer(wnd, T_IDLE, 1000, 0); redraw();
}
static int settings_key(int vk)
{
    int by = vk == VK_UP ? -1 : 1, k;
    switch (vk) {
    case VK_ESCAPE: setOn = 0; redraw(); break;
    case VK_TAB: pick_section(setSection + (GetKeyState(VK_SHIFT) < 0 ? -1 : 1)); break;
    case VK_PRIOR: case VK_NEXT: if (setSection == S_KEYS) { setTop += vk == VK_NEXT ? 10 : -10; redraw(); } else pick_section(setSection + (vk == VK_NEXT ? 1 : -1)); break;
    case VK_UP: case VK_DOWN: if (setSection == S_KEYS) setTop += by; else { k = setAt + by; if (k >= 0 && k < N_SETTINGS && settings[k].section == setSection) setAt = k; } redraw(); break;
    case VK_LEFT: case VK_RIGHT: if (setAt >= 0 && settings[setAt].kind == K_STEP) use_setting(setAt, vk == VK_LEFT ? -1 : 1); break;
    case VK_RETURN: case VK_SPACE: if (setAt >= 0 && settings[setAt].kind != K_STEP) use_setting(setAt, 1); break;
    }
    return 1;
}

static void push_button(int x, int y, int w, const WCHAR *s, int over, int danger) { box(x, y, w, S(28), danger ? (over ? RGB(200,40,30) : RGB(161,38,13)) : over ? RGB(17,119,187) : RGB(14,99,156)); text(F_UI, C_WHITE, x, y, w, S(28), s, -1, DT_CENTER); }
static void draw_settings(void)
{
    int top = S(30), nav = W < S(760) ? S(170) : S(240), x = nav + (W < S(760) ? S(20) : S(48)), w = W - x - S(32), y, i, row, bottom = H - S(16); WCHAR t[80];
    if (w > S(760)) w = S(760); box(0, top, W, H - top, C_EDIT); box(0, top, nav, H - top, C_SIDE); zone(0, top, W, H - top, Z_DEAD, 7);
    text(F_BIG, C_WHITE, S(20), top + S(14), nav - S(24), S(44), L"Settings", -1, DT_END_ELLIPSIS);
    for (i = 0; i < N_SECTIONS; i++) {
        int ny = top + S(74) + i * S(38), over = zone(0, ny, nav, S(36), Z_SET, 1000 + i), on = i == setSection;
        if (on) { box(0, ny, nav, S(36), C_PICKOFF); box(0, ny, S(3), S(36), C_FOCUS); } else if (over) box(0, ny, nav, S(36), C_HOVER);
        glyph(F_ICON, on ? C_WHITE : C_DIM, S(14), ny, S(26), S(36), sections[i].glyph); text(F_UI, on ? C_WHITE : C_TEXT, S(48), ny, nav - S(54), S(36), sections[i].name, -1, DT_END_ELLIPSIS);
    }
    icon_button(W - S(46), top + S(18), S(30), 0xE8BB, Z_CMD, C_SETTINGS, L"Close settings (Esc)", 0, F_TINY);
    y = top + S(14); text(F_BIG, C_WHITE, x, y, w - S(20), S(44), sections[setSection].name, -1, DT_END_ELLIPSIS); y += S(44);
    lstrcpynW(t, sections[setSection].what, 80); if (setSection == 3) { if (listener) _snwprintf(t, 80, L"Running at http://localhost:%d", srvPort); else if (server_on()) _snwprintf(t, 80, L"PHP server running at http://localhost:%d", phpPort); }
    text(F_UI, setSection == 3 && server_on() ? RGB(115,201,145) : C_DIM, x, y, w, S(22), t, -1, DT_END_ELLIPSIS); y += S(38); box(x, y - S(8), w, 1, RGB(60,60,60));
    if (setSection == S_KEYS) {
        int n = 0, at = 0, vis; row = S(28); vis = (bottom - y) / row; for (i = 0; commands[i].id; i++) n += commands[i].name && *commands[i].keys;
        setTop = within(setTop, 0, n > vis ? n - vis : 0);
        for (i = 0; commands[i].id; i++) {
            int kw, ry; if (!commands[i].name || !*commands[i].keys) continue; if (at < setTop || at >= setTop + vis) { at++; continue; } ry = y + (at - setTop) * row;
            if (zone(x, ry, w, row, Z_SET, 2000 + i)) box(x, ry, w, row, C_HOVER); else if (at & 1) box(x, ry, w, row, RGB(34,34,35)); text(F_UI, C_TEXT, x + S(10), ry, w - S(170), row, commands[i].name, -1, DT_END_ELLIPSIS);
            kw = width(F_SMALL, commands[i].keys, -1) + S(14); box(x + w - kw - S(18), ry + S(4), kw, row - S(8), RGB(58,61,65)); text(F_SMALL, C_WHITE, x + w - kw - S(18), ry, kw, row, commands[i].keys, -1, DT_CENTER); at++;
        }
        if (n > vis) { int sh = vis * row, bh = sh * vis / n; box(x + w - S(6), y + MulDiv(sh - bh, setTop, n - vis), S(6), bh, RGB(90,90,90)); }
        return;
    }
    if (setSection == S_ABOUT) { if (icon16) DrawIconEx(back, x + S(12), y + S(10), icon16, S(32), S(32), 0, 0, DI_NORMAL); text(F_BOLD, C_WHITE, x + S(58), y + S(6), w - S(60), S(22), L"Klyntiq", -1, 0); text(F_SMALL, C_DIM, x + S(58), y + S(26), w - S(60), S(20), exeDir, -1, DT_PATH_ELLIPSIS); y += S(64); }
    for (i = 0; i < N_SETTINGS; i++) {
        const Setting *s = settings + i; int over, right = x + w - S(14), by, wide = w - S(170), on; RECT r, m; if (s->section != setSection) continue;
        r = rc(x + S(14), 0, wide, 1000); m = r; SelectObject(back, font[F_SMALL]); DrawTextW(back, s->what, -1, &m, DT_WORDBREAK | DT_NOPREFIX | DT_CALCRECT); row = S(44) + m.bottom - m.top; if (row < S(62)) row = S(62);
        over = zone(x, y, w, row, Z_SET, i); if (over) box(x, y, w, row, RGB(38,38,40)); if (i == setAt) box(x, y, S(3), row, C_FOCUS);
        text(F_UI, C_WHITE, x + S(14), y + S(10), wide, S(22), s->name, -1, DT_END_ELLIPSIS); r.top = y + S(32); r.bottom = y + row; SelectObject(back, font[F_SMALL]); SetTextColor(back, RGB(160,160,160)); DrawTextW(back, s->what, -1, &r, DT_WORDBREAK | DT_NOPREFIX);
        by = y + (row - S(28)) / 2;
        if (s->kind == K_SWITCH) { on = *s->value; text(F_SMALL, on ? C_WHITE : C_DIM, right - S(90), y, S(40), row, on ? L"On" : L"Off", -1, DT_RIGHT); box(right - S(42), by + S(4), S(42), S(20), on ? C_STATUS : RGB(85,85,85)); box(right - (on ? S(18) : S(40)), by + S(6), S(16), S(16), C_WHITE); }
        else if (s->kind == K_STEP) { box(right - S(116), by, S(116), S(28), C_INPUT); icon_button(right - S(116), by, S(28), 0xE738, Z_SET, 200 + i, L"Less", 0, F_TINY); icon_button(right - S(28), by, S(28), 0xE710, Z_SET, 300 + i, L"More", 0, F_TINY); _snwprintf(t, 80, L"%d", *s->value); text(F_UI, C_WHITE, right - S(88), by, S(60), S(28), t, -1, DT_CENTER); }
        else push_button(right - S(100), by, S(100), s->button, over, s->kind == K_DANGER);
        y += row + S(6);
    }
}
static void settings_click(int a)
{
    if (a >= 2000) { setOn = 0; focusAt = D ? AT_TEXT : AT_NONE; run_command(commands[a - 2000].id); } else if (a >= 1000) pick_section(a - 1000);
    else if (a >= 300) use_setting(a - 300, 1); else if (a >= 200) use_setting(a - 200, -1); else if (settings[a].kind == K_STEP) { setAt = a; redraw(); } else use_setting(a, 1);
}
