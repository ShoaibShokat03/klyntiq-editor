/* Klyntiq: a code editor in plain C and the Windows API. No runtime, no libraries, one small exe.
   buffer.c  text, cursors, undo, loading and saving      lang.c  colouring and formatting
   files.c   project tree, search, Windows dialogs        term.c  the terminal
   ui.c      drawing                                      tree.c  the file explorer
   icons.c   icons drawn from lines and shapes
   server.c  web server for this PC                     settings.c  the settings page
   windows.c several windows at the same time           main.c    keys, mouse, commands, session */

#define UNICODE
#define _UNICODE
#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include <wchar.h>
#include "missing.h"
#ifndef WM_DPICHANGED
#define WM_DPICHANGED 0x02E0
#endif

typedef BOOL (WINAPI *ReplaceFile_t)(const WCHAR *, const WCHAR *, const WCHAR *, DWORD, void *, void *);
static ReplaceFile_t pReplaceFile; static HWND wnd;

enum { C_NONE, C_NEW, C_OPEN, C_OPENDIR, C_CLOSEDIR, C_SAVE, C_SAVEAS, C_SAVEALL, C_CLOSETAB, C_CLOSEALL, C_REOPEN, C_EXIT, C_UNDO, C_REDO, C_CUT, C_COPY, C_PASTE, C_FIND, C_REPLACE, C_FINDFILES, C_REPLFILES,
    C_COMMENT, C_FORMAT, C_ALL, C_ADDNEXT, C_ADDALL, C_ADDUP, C_ADDDOWN, C_COPYUP, C_COPYDOWN, C_MOVEUP, C_MOVEDOWN, C_DELLINE, C_PICKLINE, C_BRACKET, C_INDENT, C_OUTDENT, C_BELOW, C_ABOVE, C_UPPER, C_LOWER, C_TRIM,
    C_PALETTE, C_VIEWFILES, C_VIEWSEARCH, C_SIDEBAR, C_PANEL, C_TERMINAL, C_MINIMAP, C_BIGGER, C_SMALLER, C_NORMAL, C_QUICK, C_GOTO, C_NEXTTAB, C_PREVTAB, C_NEXT, C_PREV, C_RUN, C_STOP, C_NEWTERM, C_LANG, C_KEYS, C_ABOUT, C_UNINSTALL,
    C_NEWHERE, C_NEWDIR, C_REFRESH, C_COLLAPSE, C_RENAME, C_DELETE, C_REVEAL, C_COPYPATH, C_SETTINGS, C_MORE, C_CLOSEOTHERS, C_TERMHERE, C_SUGGEST, C_AUTOSAVE, C_DUPLICATE, C_COPYREL, C_SERVE, C_STOPSERVE, C_PORTS, C_PREVIEW, C_NEWPROJ, C_FEEDBACK, C_UPDATE, C_NEWWINDOW, C_DIRWINDOW, C_ROWWINDOW, C_WRAP, C_SYMBOL, C_SPLIT, C_SIDEOPEN, C_LEFTHALF, C_RIGHTHALF, C_GITMENU, C_DOCKERMENU, C_REDISMENU, C_APPMENU, C_MDBOLD, C_MDITALIC, C_MDLINK, C_MDTASK, C_MDTABLE, C_PHONES, C_USBTOOLS, C_EMULATOR, C_FLUTTER, C_STUDIO,
    C_FOLD, C_UNFOLD, C_FOLDALL, C_UNFOLDALL, C_NEXTPROB, C_PROBLEMS, C_CHECK, C_DIFF, C_NEXTCHANGE, C_PREVCHANGE, C_PUTBACK, C_DEFINE, C_BACK, C_FMTSAVE, C_SNIPPETS, C_AGAIN };
#include "version.h"

#include "buffer.c"
#include "lang.c"
#include "files.c"
#include "term.c"
#include "ui.c"

enum { CTRL = 1, SHIFT = 2, ALT = 4, AFTERK = 8 };
typedef struct { int id; const WCHAR *name, *keys; int vk, mods, needDoc; } Command;
static const Command commands[] = {
    { C_NEW, L"New File", L"Ctrl+N", 'N', CTRL }, { C_NEWPROJ, L"New Project...", L"Ctrl+Shift+N", 'N', CTRL | SHIFT }, { C_NEWWINDOW, L"New Window", L"Ctrl+K N", 'N', AFTERK }, { C_OPEN, L"Open File...", L"Ctrl+O", 'O', CTRL }, { C_OPENDIR, L"Open Folder...", L"Ctrl+K Ctrl+O", 'O', CTRL | AFTERK }, { C_DIRWINDOW, L"Open Folder in New Window...", L"Ctrl+K O", 'O', AFTERK }, { C_CLOSEDIR, L"Close Folder", L"Ctrl+K F", 'F', AFTERK },
    { C_SAVE, L"Save", L"Ctrl+S", 'S', CTRL, 1 }, { C_SAVEAS, L"Save As...", L"Ctrl+Shift+S", 'S', CTRL | SHIFT, 1 }, { C_SAVEALL, L"Save All", L"Ctrl+K S", 'S', AFTERK, 1 }, { C_AUTOSAVE, L"Auto Save", L"", 0, 0 },
    { C_CLOSETAB, L"Close File", L"Ctrl+W", 'W', CTRL, 1 }, { C_CLOSEOTHERS, L"Close Other Files", L"", 0, 0, 1 }, { C_CLOSEALL, L"Close All Files", L"Ctrl+K W", 'W', AFTERK, 1 }, { C_REOPEN, L"Reopen Closed File", L"Ctrl+Shift+T", 'T', CTRL | SHIFT }, { C_EXIT, L"Exit", L"Alt+F4", 0, 0 },
    { C_UNDO, L"Undo", L"Ctrl+Z", 'Z', CTRL, 1 }, { C_REDO, L"Redo", L"Ctrl+Y", 'Y', CTRL, 1 }, { C_CUT, L"Cut", L"Ctrl+X", 'X', CTRL, 1 }, { C_COPY, L"Copy", L"Ctrl+C", 'C', CTRL, 1 }, { C_PASTE, L"Paste", L"Ctrl+V", 'V', CTRL, 1 },
    { C_FIND, L"Find", L"Ctrl+F", 'F', CTRL, 1 }, { C_REPLACE, L"Replace", L"Ctrl+H", 'H', CTRL, 1 }, { C_FINDFILES, L"Find in Files", L"Ctrl+Shift+F", 'F', CTRL | SHIFT }, { C_REPLFILES, L"Replace in Files", L"Ctrl+Shift+H", 'H', CTRL | SHIFT },
    { C_COMMENT, L"Toggle Comment", L"Ctrl+/", VK_OEM_2, CTRL, 1 }, { C_FORMAT, L"Format Document", L"Shift+Alt+F", 'F', SHIFT | ALT, 1 },
    { C_ALL, L"Select All", L"Ctrl+A", 'A', CTRL, 1 }, { C_ADDNEXT, L"Add Next Occurrence", L"Ctrl+D", 'D', CTRL, 1 }, { C_ADDALL, L"Select All Occurrences", L"Ctrl+Shift+L", 'L', CTRL | SHIFT, 1 },
    { C_ADDUP, L"Add Cursor Above", L"Ctrl+Alt+Up", VK_UP, CTRL | ALT, 1 }, { C_ADDDOWN, L"Add Cursor Below", L"Ctrl+Alt+Down", VK_DOWN, CTRL | ALT, 1 },
    { C_COPYUP, L"Copy Line Up", L"Shift+Alt+Up", VK_UP, SHIFT | ALT, 1 }, { C_COPYDOWN, L"Copy Line Down", L"Shift+Alt+Down", VK_DOWN, SHIFT | ALT, 1 }, { C_MOVEUP, L"Move Line Up", L"Alt+Up", VK_UP, ALT, 1 }, { C_MOVEDOWN, L"Move Line Down", L"Alt+Down", VK_DOWN, ALT, 1 },
    { C_DELLINE, L"Delete Line", L"Ctrl+Shift+K", 'K', CTRL | SHIFT, 1 }, { C_PICKLINE, L"Select Line", L"Ctrl+L", 'L', CTRL, 1 }, { C_BRACKET, L"Go to Matching Bracket", L"Ctrl+Shift+\\", VK_OEM_5, CTRL | SHIFT, 1 },
    { C_INDENT, L"Indent Line", L"Ctrl+]", VK_OEM_6, CTRL, 1 }, { C_OUTDENT, L"Outdent Line", L"Ctrl+[", VK_OEM_4, CTRL, 1 }, { C_BELOW, L"Insert Line Below", L"Ctrl+Enter", VK_RETURN, CTRL, 1 }, { C_ABOVE, L"Insert Line Above", L"Ctrl+Shift+Enter", VK_RETURN, CTRL | SHIFT, 1 },
    { C_UPPER, L"Transform to UPPERCASE", L"", 0, 0, 1 }, { C_LOWER, L"Transform to lowercase", L"", 0, 0, 1 }, { C_TRIM, L"Remove Spaces at Line Ends", L"Ctrl+K Ctrl+X", 'X', CTRL | AFTERK, 1 }, { C_SUGGEST, L"Show Suggestions", L"Ctrl+Space", VK_SPACE, CTRL, 1 },
    { C_PALETTE, L"All Commands", L"Ctrl+Shift+P", 'P', CTRL | SHIFT }, { C_VIEWFILES, L"Show Explorer", L"Ctrl+Shift+E", 'E', CTRL | SHIFT }, { C_VIEWSEARCH, L"Show Search", L"", 0, 0 }, { C_SIDEBAR, L"Show or Hide Side Bar", L"Ctrl+B", 'B', CTRL }, { C_PANEL, L"Show or Hide Panel", L"Ctrl+J", 'J', CTRL },
    { C_TERMINAL, L"Terminal", L"Ctrl+`", VK_OEM_3, CTRL }, { C_MINIMAP, L"Show or Hide Minimap", L"", 0, 0 }, { C_WRAP, L"Word Wrap", L"Alt+Z", 'Z', ALT }, { C_SPLIT, L"Split View", L"Ctrl+\\", VK_OEM_5, CTRL, 1 }, { C_SIDEOPEN, L"Open to the Side", L"", 0, 0 }, { C_LEFTHALF, L"Go to Left Half", L"Ctrl+1", '1', CTRL, 1 }, { C_RIGHTHALF, L"Go to Right Half", L"Ctrl+2", '2', CTRL, 1 }, { C_BIGGER, L"Bigger Text", L"Ctrl+=", VK_OEM_PLUS, CTRL }, { C_SMALLER, L"Smaller Text", L"Ctrl+-", VK_OEM_MINUS, CTRL }, { C_NORMAL, L"Normal Text Size", L"Ctrl+0", '0', CTRL },
    { C_QUICK, L"Go to File...", L"Ctrl+P", 'P', CTRL }, { C_SYMBOL, L"Go to Symbol...", L"Ctrl+Shift+O", 'O', CTRL | SHIFT, 1 }, { C_GOTO, L"Go to Line...", L"Ctrl+G", 'G', CTRL, 1 }, { C_NEXTTAB, L"Next Tab", L"Ctrl+Tab", VK_TAB, CTRL, 1 }, { C_PREVTAB, L"Previous Tab", L"Ctrl+Shift+Tab", VK_TAB, CTRL | SHIFT, 1 }, { C_NEXT, L"Next Match", L"F3", VK_F3, 0, 1 }, { C_PREV, L"Previous Match", L"Shift+F3", VK_F3, SHIFT, 1 },
    { C_RUN, L"Run This File", L"F5", VK_F5, 0, 1 }, { C_STOP, L"Stop", L"Shift+F5", VK_F5, SHIFT }, { C_AGAIN, L"Restart", L"Ctrl+Shift+F5", VK_F5, CTRL | SHIFT }, { C_NEWTERM, L"New Terminal", L"Ctrl+Shift+`", VK_OEM_3, CTRL | SHIFT }, { C_GITMENU, L"Git...", L"", 0, 0 }, { C_DOCKERMENU, L"Docker...", L"", 0, 0 }, { C_REDISMENU, L"Redis...", L"", 0, 0 }, { C_APPMENU, L"Apps and Phones...", L"", 0, 0 }, { C_LANG, L"Change Language...", L"Ctrl+K M", 'M', AFTERK, 1 },
    { C_SERVE, L"Open with HTTP Server", L"Ctrl+F5", VK_F5, CTRL }, { C_STOPSERVE, L"Stop HTTP Server", L"", 0, 0 }, { C_PORTS, L"Change Server Port...", L"", 0, 0 }, { C_PREVIEW, L"Live Preview to the Side", L"Ctrl+Shift+V", 'V', CTRL | SHIFT },
    { C_ROWWINDOW, L"Open This Folder in New Window", L"", 0, 0 }, { C_REVEAL, L"Show in Windows Explorer", L"", 0, 0 }, { C_COPYPATH, L"Copy Path", L"Shift+Alt+C", 'C', SHIFT | ALT }, { C_COPYREL, L"Copy Relative Path", L"", 0, 0 }, { C_RENAME, L"Rename...", L"F2", 0, 0 }, { C_DUPLICATE, L"Duplicate", L"", 0, 0 }, { C_DELETE, L"Delete", L"Del", 0, 0 }, { C_TERMHERE, L"Open in Terminal", L"", 0, 0 }, { C_NEWHERE, L"New File in Project...", L"", 0, 0 }, { C_NEWDIR, L"New Folder in Project...", L"", 0, 0 }, { C_REFRESH, L"Refresh Explorer", L"", 0, 0 }, { C_COLLAPSE, L"Collapse Folders in Explorer", L"", 0, 0 },
    { C_SETTINGS, L"Settings", L"Ctrl+,", VK_OEM_COMMA, CTRL }, { C_KEYS, L"Keyboard Shortcuts", L"Ctrl+K Ctrl+S", 'S', CTRL | AFTERK }, { C_FEEDBACK, L"Send Feedback...", L"", 0, 0 }, { C_UPDATE, L"Check for Updates...", L"", 0, 0 }, { C_ABOUT, L"About Klyntiq", L"", 0, 0 }, { C_UNINSTALL, L"Uninstall Klyntiq...", L"", 0, 0 },
    { C_MDBOLD, L"Markdown: Bold", L"Ctrl+B", 0, 0, 1 }, { C_MDITALIC, L"Markdown: Italic", L"Ctrl+I", 0, 0, 1 }, { C_MDLINK, L"Markdown: Link", L"Ctrl+K L", 'L', AFTERK, 1 }, { C_MDTASK, L"Markdown: Task On or Off", L"Alt+C", 'C', ALT, 1 }, { C_MDTABLE, L"Markdown: New Table", L"", 0, 0, 1 },
    { C_FOLD, L"Close Block", L"Ctrl+Shift+[", VK_OEM_4, CTRL | SHIFT, 1 }, { C_UNFOLD, L"Open Block", L"Ctrl+Shift+]", VK_OEM_6, CTRL | SHIFT, 1 }, { C_FOLDALL, L"Close All Blocks", L"Ctrl+K Ctrl+0", '0', CTRL | AFTERK, 1 }, { C_UNFOLDALL, L"Open All Blocks", L"Ctrl+K Ctrl+J", 'J', CTRL | AFTERK, 1 },
    { C_NEXTPROB, L"Next Problem", L"F8", VK_F8, 0, 1 }, { C_PROBLEMS, L"Show Problems", L"Ctrl+Shift+M", 'M', CTRL | SHIFT, 1 }, { C_CHECK, L"Check for Mistakes", L"", 0, 0 }, { C_DIFF, L"Compare with Last Commit", L"Ctrl+K D", 'D', AFTERK, 1 }, { C_NEXTCHANGE, L"Next Change", L"Alt+F5", VK_F5, ALT, 1 }, { C_PREVCHANGE, L"Previous Change", L"Shift+Alt+F5", VK_F5, SHIFT | ALT, 1 }, { C_PUTBACK, L"Undo This Change", L"Ctrl+K R", 'R', AFTERK, 1 },
    { C_DEFINE, L"Go to Definition", L"F12", VK_F12, 0, 1 }, { C_BACK, L"Go Back", L"Alt+Left", VK_LEFT, ALT }, { C_FMTSAVE, L"Format When I Save", L"", 0, 0 }, { C_SNIPPETS, L"My Snippets", L"", 0, 0 },
    /* second keys for the same thing, not shown in lists */
    { C_REDO, 0, 0, 'Z', CTRL | SHIFT, 1 }, { C_PALETTE, 0, 0, VK_F1, 0 }, { C_CLOSETAB, 0, 0, VK_F4, CTRL, 1 }, { C_NEXTTAB, 0, 0, VK_NEXT, CTRL, 1 }, { C_PREVTAB, 0, 0, VK_PRIOR, CTRL, 1 }, { C_BIGGER, 0, 0, VK_ADD, CTRL }, { C_SMALLER, 0, 0, VK_SUBTRACT, CTRL }, { C_NORMAL, 0, 0, VK_NUMPAD0, CTRL },
    { C_COPY, 0, 0, VK_INSERT, CTRL, 1 }, { C_PASTE, 0, 0, VK_INSERT, SHIFT, 1 }, { C_CUT, 0, 0, VK_DELETE, SHIFT, 1 }, { C_COMMENT, 0, 0, 'C', CTRL | AFTERK, 1 }, { C_COMMENT, 0, 0, 'U', CTRL | AFTERK, 1 }, { 0 } };

static const int menus[8][24] = {
    { C_NEWPROJ, C_NEW, C_NEWWINDOW, C_OPEN, C_OPENDIR, C_DIRWINDOW, 0, C_NEWHERE, C_NEWDIR, 0, C_SAVE, C_SAVEAS, C_SAVEALL, C_AUTOSAVE, 0, C_CLOSETAB, C_CLOSEALL, C_REOPEN, C_CLOSEDIR, 0, C_SETTINGS, C_EXIT, -1 },
    { C_UNDO, C_REDO, 0, C_CUT, C_COPY, C_PASTE, 0, C_FIND, C_REPLACE, 0, C_FINDFILES, C_REPLFILES, 0, C_COMMENT, C_FORMAT, C_TRIM, C_SNIPPETS, -1 },
    { C_ALL, C_PICKLINE, 0, C_COPYUP, C_COPYDOWN, C_MOVEUP, C_MOVEDOWN, C_DELLINE, 0, C_ADDUP, C_ADDDOWN, C_ADDNEXT, C_ADDALL, -1 },
    { C_PALETTE, 0, C_VIEWFILES, C_VIEWSEARCH, C_TERMINAL, 0, C_SIDEBAR, C_PANEL, C_MINIMAP, C_WRAP, C_SPLIT, C_PREVIEW, 0, C_BIGGER, C_SMALLER, C_NORMAL, 0, C_FOLDALL, C_UNFOLDALL, 0, C_LANG, -1 },
    { C_QUICK, C_SYMBOL, C_DEFINE, C_BACK, 0, C_GOTO, C_BRACKET, 0, C_PROBLEMS, C_NEXTPROB, 0, C_DIFF, C_NEXTCHANGE, C_PREVCHANGE, 0, C_NEXTTAB, C_PREVTAB, 0, C_NEXT, C_PREV, -1 }, { C_RUN, C_STOP, C_AGAIN, C_APPMENU, 0, C_SERVE, C_STOPSERVE, C_PORTS, -1 }, { C_NEWTERM, C_TERMINAL, C_STOP, C_AGAIN, 0, C_GITMENU, C_DOCKERMENU, C_REDISMENU, C_APPMENU, -1 }, { C_KEYS, C_PALETTE, 0, C_FEEDBACK, C_UPDATE, 0, C_ABOUT, C_UNINSTALL, -1 } };

enum { T_BLINK = 1, T_GLIDE, T_IDLE, T_TREE, T_TIP, T_SEARCH, T_DRAG, T_URL, T_PV, T_UPDATE, T_GIT, T_MARKS, T_CHECK, T_RUN };
enum { DR_NONE, DR_TEXT, DR_SPLIT, DR_PANEL, DR_VBAR, DR_HBAR, DR_MAP, DR_FIELD, DR_TERM, DR_TAB, DR_SBAR, DR_TBAR, DR_ROW, DR_PV, DR_HALF };
static int drag, dragUnit, dragGrab, afterK, testing, menuNext, treeWaiting; static Pos dragA, dragB;
static Doc *preview; static WCHAR closedPaths[10][PATHS]; static int nClosed;
static Node *editUp; static int clicks; static DWORD clickAt, clipSeq; static POINT clickPos;
static WCHAR high;

static void run_command(int c);
static void suggest(int force);
static void saved_file(const WCHAR *p);
enum { WM_PHONES = WM_APP + 27, WM_CHECK, WM_DEFINE, WM_FORMAT }; static void app_menu(int x, int y), phone_button(int c), phone_timer(void); static int app_file(void);
static void fb_open(void), fb_close(void); enum { WM_FEEDBACK = WM_APP + 22, WM_UPDATE }; static void up_go(void), save_session(void);
static int sideNext; static void run_command(int c), port_note(int port, WCHAR *out, int *busy), change_port(int port), menu_icon(HMENU m, int code), menu_look(HMENU m, int code, int kind), open_quick(int how, const WCHAR *start); static int show_menu(HMENU m, int x, int y);
static int mods_now(void), md_enter(void), md_tab(int back), md_here(void), md_is_url(const WCHAR *s, int n), live_script(char *out);
static unsigned dfVer; static void make_dirs(const WCHAR *dir), diff_end(void), drop_problems(Doc *d); static int format_with(Doc *d, int save), snip_start(void), step_stop(int back);
static void pick_section(int s);

/* ---------- view ---------- */
static void show_caret(void) { caretOn = 1; SetTimer(wnd, T_BLINK, 530, 0); }
static void limit_scroll(void)
{
    double top = (rows_all(D) - 1) * (double)lh, side = D->ww ? 0 : D->wide + 4 * cw - (ed.right - ed.left);
    if (D->ty > top) D->ty = top; if (D->ty < 0) D->ty = 0; if (D->tx > side) D->tx = side; if (D->tx < 0) D->tx = 0;
}
static void jump(void) { D->sx = D->tx; D->sy = D->ty; redraw(); }
static void reveal(int centre)
{
    Cur *c = D->cur + D->nCur - 1; int h = ed.bottom - ed.top, w = ed.right - ed.left, x, y; wrap_fit(D); y = row_of(D, c->p) * lh;
    if (h < lh) h = lh * 20; if (w < cw * 10) w = cw * 80;
    if (centre && (y < D->sy + lh || y > D->sy + h - 3 * lh)) D->ty = y - h / 2; else if (y < D->ty) D->ty = y; else if (y + lh + S(12) > D->ty + h) D->ty = y + lh + S(12) - h;
    x = x_of(D, c->p); if (D->ww) D->tx = 0; else if (x < D->tx) D->tx = x - 4 * cw; else if (x + 4 * cw > D->tx + w) D->tx = x + 4 * cw - w;
    if (D->ty < 0) D->ty = 0; if (D->tx < 0) D->tx = 0; if (D->ty > (rows_all(D) - 1) * (double)lh) D->ty = (rows_all(D) - 1) * (double)lh;
    jump(); show_caret();
}
static void moved_caret(void) { tidy(D); D->groupKind = G_OTHER; sugOn = 0; reveal(0); }
static void edited(void) { int i; if (D->view) for (i = 0; i < D->nCur; i++) { D->cur[i].a = fix(D, D->cur[i].a); D->cur[i].p = fix(D, D->cur[i].p); } tidy(D); if (preview == D) preview = 0; reveal(0); SetTimer(wnd, T_IDLE, 1000, 0); }
static void glide(void) { limit_scroll(); SetTimer(wnd, T_GLIDE, 10, 0); }

/* ---------- fields ---------- */
static void set_field(int i, const WCHAR *s) { Field *f = fields + i; lstrcpynW(f->t, s, 1024); f->n = lstrlenW(f->t); f->a = 0; f->p = f->n; f->off = 0; }
static void focus_field(int i) { focusAt = AT_FIELD; focusField = i; fields[i].a = 0; fields[i].p = fields[i].n; sugOn = 0; show_caret(); redraw(); }
static void focus_text(void) { focusAt = AT_TEXT; focusField = -1; show_caret(); redraw(); }

#include "windows.c"

/* ---------- documents ---------- */
static void add_recent(const WCHAR *p)
{
    int i; WCHAR *s;
    for (i = 0; i < nRecent; i++) if (!lstrcmpiW(recent[i], p)) break;
    if (i == nRecent) { if (nRecent == 10) free(recent[--i]); else nRecent++; s = dup(p); } else s = recent[i];
    memmove(recent + 1, recent, i * sizeof *recent); recent[0] = s;
}
static int find_row(const WCHAR *p) { int i; WCHAR q[PATHS]; for (i = 0; i < nRows; i++) if (!lstrcmpiW(rows[i]->name, leaf(p)) && node_path(rows[i], q) && !lstrcmpiW(q, p)) return i; return -1; }
static void pick_row(int i) { int vis = (sideList.bottom - sideList.top) / S(22); treeAt = i; if (i < 0) { *treePath = 0; return; } node_path(rows[i], treePath); if (vis < 3) vis = 15; if (i < sideTop) sideTop = i; if (i >= sideTop + vis) sideTop = i - vis + 1; }

static void activate(Doc *d)
{
    int i, x = 0; sugOn = 0; setOn = 0; newOn = 0; fb_close(); if (E && d == E) { flip(); if (preview == E) preview = 0; } D = d; if (d) d->wide = 0;
    if (!d) { findOn = 0; redraw(); return; }
    for (i = 0; i < nDocs && docs[i] != d; i++) x += tab_w(docs[i]);
    if (tabBar.right) { int w = tabBar.right - tabBar.left, t = tab_w(d); if (x < tabX) tabX = x; else if (x + t > tabX + w) tabX = x + t - w; }
    if (d->path && !treeEdit && tree) { open_to(d->path); if ((i = find_row(d->path)) >= 0) pick_row(i); }
    SetTimer(wnd, T_GIT, 2000, 0); PostMessageW(wnd, WM_TIMER, T_GIT, 0);
    if (focusAt == AT_TREE || focusAt == AT_NONE) focusAt = AT_TEXT; d->tx = d->sx; d->ty = d->sy; show_caret(); redraw(); SetTimer(wnd, T_IDLE, 1000, 0);
}
static Doc *find_doc(const WCHAR *p) { int i; for (i = 0; i < nDocs; i++) if (docs[i]->path && !lstrcmpiW(docs[i]->path, p)) return docs[i]; return 0; }
static void add_doc(Doc *d, int at) { docs = grow(docs, nDocs + 1, &capDocs, sizeof *docs); if (at < 0 || at > nDocs) at = nDocs; memmove(docs + at + 1, docs + at, (nDocs - at) * sizeof *docs); docs[at] = d; nDocs++; }
static int doc_index(Doc *d) { int i; for (i = 0; i < nDocs; i++) if (docs[i] == d) return i; return -1; }

static void backup_name(int id, WCHAR *out) { WCHAR n[40]; if (slot > 1) _snwprintf(n, 40, L"backup\\%d-%d.txt", slot, id); else _snwprintf(n, 40, L"backup\\%d.txt", id); join(out, dataDir, n); }
static void drop_backup(Doc *d) { WCHAR p[PATHS]; if (d->backupId) { backup_name(d->backupId, p); DeleteFileW(p); d->backupId = 0; } }

static void remove_doc(Doc *d)
{
    int i; if (d == dfNew) diff_end(); else if (d == dfOld) { dfOld = 0; diff_end(); } if ((i = doc_index(d)) < 0) return; drop_problems(d);
    drop_backup(d); if (preview == d) preview = 0; if (foundDoc == d) foundDoc = 0;
    if (d->path) { memmove(closedPaths[1], closedPaths[0], 9 * sizeof closedPaths[0]); lstrcpynW(closedPaths[0], d->path, PATHS); if (nClosed < 10) nClosed++; }
    memmove(docs + i, docs + i + 1, (nDocs - i - 1) * sizeof *docs); nDocs--;
    if (E == d) E = 0;
    if (D == d) {                               /* the next file comes here, but not the one in the other half */
        Doc *n = 0; int k; D = 0; for (k = i < nDocs ? i : nDocs - 1; k >= 0 && !n; k--) if (docs[k] != E) n = docs[k]; for (k = i; k < nDocs && !n; k++) if (docs[k] != E) n = docs[k]; if (!n) { n = E; E = 0; } activate(n);
    }
    free_doc(d); redraw();
}

static int disk_stamp(const WCHAR *p, FILETIME *t);
#include "git.c"
#include "dbview.c"
static Doc *load(const WCHAR *path, int quiet)
{
    BYTE *b; int n, enc, len; FILETIME ft; Doc *d; WCHAR *t, e[200];
    if (is_database(path)) {
        db_stamp(path, &ft); if (!(t = db_text(path, &len, e))) { if (!quiet) say(L"Could not read %.120s. %.150s", leaf(path), e); return 0; }
        if (!(d = doc_from(t, len))) return 0; d->path = dup(path); d->stamp = ft; d->lang = L_DB; d->view = 1; return d;
    }
    if (!(b = read_file(path, &n, &ft))) { if (!quiet) { DWORD code = GetLastError(); if (code == ERROR_FILE_TOO_LARGE) lstrcpyW(e, L"It is larger than 200 MB."); else error_text(code, e, 200); say(L"Could not open %.120s. %.150s", leaf(path), e); } return 0; }
    if (looks_binary(b, n)) { free(b); if (!quiet) say(L"%.200s is not a text file.", leaf(path)); return 0; }
    t = decode(b, n, &enc, &len); free(b);
    d = doc_from(t, len); if (!d) return 0;
    d->path = dup(path); d->enc = enc; d->stamp = ft; d->lang = lang_of(path); return d;
}
static Doc *open_file(const WCHAR *name, int asPreview)
{
    WCHAR full[PATHS], *f; Doc *d; int at; DWORD n = GetFullPathNameW(name, PATHS, full, &f);
    if (!n || n >= PATHS) { say(L"That path is too long."); return 0; }
    if ((d = find_doc(full))) { if (!asPreview && preview == d) preview = 0; activate(d); return d; }
    if (!(d = load(full, 0))) return 0;
    at = D ? doc_index(D) + 1 : -1;
    if (asPreview && preview && !dirty(preview)) { Doc *old = preview; int o = doc_index(old); preview = 0; add_doc(d, o + 1); D = d; remove_doc(old); if (nClosed) { nClosed--; memmove(closedPaths[0], closedPaths[1], 9 * sizeof closedPaths[0]); } }
    else add_doc(d, at);
    if (asPreview) preview = d;
    activate(d); return d;
}
static void open_side(Doc *d, const WCHAR *path)              /* in the other half */
{
    int i; if (!D) { if (d) activate(d); else open_file(path, 0); return; }
    if (!d && !(d = find_doc(path))) { if (!(d = load(path, 0))) return; add_doc(d, doc_index(D) + 1); }
    if (d == D) { if (E) { say(L"This file is open in this half already."); return; } i = doc_index(D); if (nDocs < 2) { say(L"Open a second file first."); return; } E = docs[i ? i - 1 : 1]; dRight = 1; }
    else { if (!E) dRight = 0; E = d; activate(d); } if (preview == E || preview == D) preview = 0; *note = 0; focus_text(); SetTimer(wnd, T_IDLE, 1000, 0);
}
static void new_doc(void) { WCHAR *t = calloc(2, 2); Doc *d = doc_from(t, 0); int i, k = 1; for (i = 0; i < nDocs; i++) if (!docs[i]->path && docs[i]->untitled == k) { k++; i = -1; } d->untitled = k; d->savedAt = 0; add_doc(d, D ? doc_index(D) + 1 : -1); activate(d); focus_text(); }

static int disk_stamp(const WCHAR *p, FILETIME *t) { WIN32_FILE_ATTRIBUTE_DATA a; if (!GetFileAttributesExW(p, GetFileExInfoStandard, &a)) return 0; *t = a.ftLastWriteTime; return 1; }

/* how: 0 Save, 1 Save As, 2 by itself (Auto Save: never asks anything) */
static int save_doc(Doc *d, int how)
{
    WCHAR p[PATHS], e[200], m[PATHS + 200]; int utf8 = 0; FILETIME now; DWORD attr;
    if (d->view) { if (how < 2) say(d->title ? L"This is the text of the last commit, so there is nothing to save." : L"The database is only shown here, so there is nothing to save."); return 1; }
    if (how == 2 && (!d->path || d->gone)) return 0;
    if (how == 1 || !d->path) {
        WCHAR ext[16], dir[PATHS], name[60]; const WCHAR *x = langs[d->lang].ext; int n = 0; Doc *other;
        while (x[n] && x[n] != ' ' && n < 15) { ext[n] = x[n]; n++; } ext[n] = 0;
        if (d->path) lstrcpynW(p, d->path, PATHS);
        else {                                  /* a new file starts in the folder picked in the Explorer */
            *dir = 0; if (treeAt >= 0 && treeAt < nRows) { Node *q = rows[treeAt]->dir ? rows[treeAt] : rows[treeAt]->up; node_path(q, dir); } if (!*dir) lstrcpyW(dir, root);
            _snwprintf(name, 60, L"%s.%s", doc_name(d), ext); if (!*dir || !join(p, dir, name)) lstrcpyW(p, name);
        }
        if (!file_dialog(1, p, PATHS - 20, 0)) return 0;
        if (!wcschr(leaf(p), '.') && *ext) {    /* no ending was typed */
            lstrcatW(p, L"."); lstrcatW(p, ext); _snwprintf(m, PATHS + 200, L"\"%s\" already exists.\n\nReplace it?", leaf(p));
            if (is_file(p) && MessageBoxW(wnd, m, L"Klyntiq", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES) return 0;
        }
        if ((other = find_doc(p)) && other != d) { if (dirty(other)) { say(L"%.200s is open in another tab with unsaved changes. Save it under another name.", leaf(p)); return 0; } remove_doc(other); }
        if (!write_doc(d, p, &utf8)) goto bad;
        n = !d->path || d->lang == lang_of(d->path); free(d->path); d->path = dup(p); if (n && lang_of(p)) d->lang = lang_of(p); d->stOk = 0;
    } else {
        lstrcpynW(p, d->path, PATHS);
        if (dirty(d) && !d->gone && disk_stamp(p, &now) && CompareFileTime(&now, &d->stamp)) {
            if (how == 2) { say(L"%.120s was changed by another program, so Auto Save left it alone. Press Ctrl+S to choose.", leaf(p)); return 0; }
            _snwprintf(m, PATHS + 200, L"\"%s\" was changed by another program after you opened it.\n\nReplace it with your version?", leaf(p));
            if (MessageBoxW(wnd, m, L"Klyntiq", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES) return 0;
        }
        attr = GetFileAttributesW(p);
        if (attr != INVALID_FILE_ATTRIBUTES && attr & FILE_ATTRIBUTE_READONLY) {
            if (how == 2) { say(L"%.120s is read-only, so Auto Save left it alone.", leaf(p)); return 0; }
            _snwprintf(m, PATHS + 200, L"\"%s\" is read-only.\n\nSave it anyway?", leaf(p));
            if (MessageBoxW(wnd, m, L"Klyntiq", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES) return 0;
            SetFileAttributesW(p, attr & ~FILE_ATTRIBUTE_READONLY);
        }
        if (attr == INVALID_FILE_ATTRIBUTES) { WCHAR up[PATHS]; folder_of(p, up); make_dirs(up); }
        if (!write_doc(d, p, &utf8)) goto bad;
    }
    d->savedAt = d->at; d->groupKind = G_OTHER; d->backedUp = d->ver; d->gone = 0; drop_backup(d); saved_file(p); if (preview == d) preview = 0;
    if (how != 2 && tree && !treeEdit && inside_root(p) != p) { refresh_tree(); if (D == d) { open_to(p); pick_row(find_row(p)); } else treeAt = *treePath ? find_row(treePath) : -1; }
    if (fmtOn && how != 2) format_with(d, 1);
    if (utf8) say(L"Saved %.100s as UTF-8, because some characters don't fit the old encoding.", leaf(p)); else if (how != 2) say(L"Saved %.200s", leaf(p));
    redraw(); return 1;
bad:
    error_text(GetLastError(), e, 200); if (how == 2) { say(L"Auto Save could not save %.100s. %.150s", leaf(p), e); return 0; }
    _snwprintf(m, PATHS + 200, L"Could not save \"%.250s\".\n\n%s\n\nYour text is still open here. Save it in another place?", leaf(p), e); m[PATHS + 199] = 0;
    return MessageBoxW(wnd, m, L"Klyntiq", MB_YESNO | MB_ICONERROR) == IDYES ? save_doc(d, 1) : 0;
}
static void auto_save(void) { int i; if (autoSave && !fileBusy) for (i = 0; i < nDocs; i++) if (dirty(docs[i]) && docs[i]->path) save_doc(docs[i], 2); }
static int close_doc(Doc *d)
{
    if (autoSave && dirty(d)) save_doc(d, 2);
    if (dirty(d) && (d->path || d->nL > 1 || d->L[0].n)) {
        WCHAR m[500]; int r; activate(d); UpdateWindow(wnd);
        _snwprintf(m, 500, L"Do you want to save the changes to \"%.300s\"?\n\nYour changes will be lost if you don't save them.", doc_name(d)); m[499] = 0;
        r = MessageBoxW(wnd, m, L"Klyntiq", MB_YESNOCANCEL | MB_ICONWARNING); if (r == IDCANCEL || (r == IDYES && !save_doc(d, 0))) return 0;
    }
    remove_doc(d); return 1;
}

static void check_disk(void)                    /* files another program changed: loaded again when nothing would be lost */
{
    int i; FILETIME t; if (fileBusy) return;
    for (i = 0; i < nDocs; i++) {
        Doc *d = docs[i], *n; DWORD e; if (!d->path) continue;
        if (!(d->view ? db_stamp : disk_stamp)(d->path, &t)) {         /* deleted or moved away: the text stays, marked as not saved */
            e = GetLastError(); if (!d->gone && (e == ERROR_FILE_NOT_FOUND || e == ERROR_PATH_NOT_FOUND)) { int was = dirty(d); d->gone = 1; d->savedAt = -1; d->ver++; d->goneVer = was ? d->ver - 1 : d->ver; if (preview == d) preview = 0; SetTimer(wnd, T_IDLE, 1000, 0); redraw(); }
            continue;
        }
        if (d->gone) { d->gone = 0; redraw(); if (d->ver != d->goneVer) continue; }     /* it is back */
        else if (dirty(d) || !CompareFileTime(&t, &d->stamp)) continue;
        if (!(n = load(d->path, 1))) continue;
        n->sx = n->tx = d->sx; n->sy = n->ty = line_at(d, (int)(d->sy / lh)) * (double)lh; n->lang = d->lang; n->untitled = d->untitled; one_cur(n, d->cur[0].p, d->cur[0].p); n->gitH = d->gitH; n->gitN = d->gitN; n->gitAsked = d->gitAsked; d->gitH = 0; n->ver = d->ver + 1; n->backedUp = n->ver; drop_backup(d);
        docs[i] = n; if (D == d) { D = n; wrap_fit(D); limit_scroll(); D->sy = D->ty; sugOn = 0; } if (E == d) E = n; if (preview == d) preview = n; if (foundDoc == d) foundDoc = 0; if (dfNew == d) dfNew = n; dfVer = 0; drop_problems(d); free_doc(d); redraw();
    }
}

/* ---------- project ---------- */
static void pv_close(void), pv_toggle(const WCHAR *from), new_open(void), new_close(void);
static void set_root(const WCHAR *p)
{
    pv_close();
    InterlockedIncrement(&watchGen); clear_search(); treeEdit = 0; treeAt = -1; *treePath = 0; sideTop = 0; free_node(tree); tree = 0; nRows = 0; InterlockedIncrement(&listGen); free_list(files); files = 0;
    lstrcpynW(root, p, PATHS - 300); { int n = lstrlenW(root); if (n > 3 && root[n - 1] == '\\') root[n - 1] = 0; }
    if (*root) { tree = calloc(1, sizeof *tree); tree->dir = tree->open = 1; tree->name = dup(leaf(root)); refresh_tree(); start_thread(watch, dup(root)); add_recent(root); sideOn = 1; view = V_FILES; if (D && D->path) { open_to(D->path); pick_row(find_row(D->path)); } }
    SetTimer(wnd, T_IDLE, 1000, 0); redraw();
}
#include "tree.c"

/* ---------- typing ---------- */
static WCHAR closer(WCHAR c) { switch (c) { case '(': return ')'; case '[': return ']'; case '{': return '}'; case '"': case '\'': case '`': return c; } return 0; }
static WCHAR char_at(Pos p) { return p.c >= 0 && p.c < D->L[p.l].n ? D->L[p.l].t[p.c] : 0; }
static int indent_of(int l) { int i = 0; while (i < D->L[l].n && (D->L[l].t[i] == ' ' || D->L[l].t[i] == '\t')) i++; return i; }

static void type_char(WCHAR c)
{
    int i, prose = langs[D->lang].mode >= M_PLAIN || langs[D->lang].mode == M_MARK, quote = c == '"' || c == '\'' || c == '`'; WCHAR two[2]; two[0] = c; two[1] = closer(c); if (prose && quote) two[1] = 0;
    begin(D, G_TYPE);
    for (i = D->nCur - 1; i >= 0; i--) {
        Cur *q = D->cur + i; Pos p = q->p; WCHAR next, prev;
        if (has_sel(q)) {
            Pos a = lo(q), b = hi(q); int back = cmp(q->p, q->a) < 0;
            if (!two[1]) { change(D, i, a, b, &c, 1); continue; }
            change(D, -1, b, b, two + 1, 1); change(D, -1, a, a, two, 1); a.c++; if (b.l == a.l) b.c++; q = D->cur + i; q->a = back ? b : a; q->p = back ? a : b; continue;
        }
        next = char_at(p); prev = p.c ? D->L[p.l].t[p.c - 1] : 0;
        if (next == c && (c == ')' || c == ']' || c == '}' || (quote && two[1] && prev != '\\'))) { q->p.c++; q->a = q->p; continue; }
        if (two[1] && (!next || next == ' ' || next == '\t' || wcschr(L")]}>;,:<", next)) && !(quote && (is_word(prev) || prev == c || prev == '\\'))) { change(D, i, p, p, two, 2); q = D->cur + i; q->p.c--; q->a = q->p; continue; }
        if (c == '}' && p.c && indent_of(p.l) >= p.c && !(D->lang == L_PLAIN)) { int k = D->spaces ? (p.c % D->tab ? p.c % D->tab : D->tab) : 1; if (k > p.c) k = p.c; change(D, i, pos(p.l, p.c - k), p, &c, 1); continue; }
        change(D, i, p, p, &c, 1);
        if (c == '>' && (langs[D->lang].mode == M_HTML || langs[D->lang].mode == M_XML || (D->path && wcsrchr(D->path, '.') && list_has(L"jsx tsx", wcsrchr(D->path, '.') + 1, 3, 1)))) {      /* <div> gets its </div> */
            Line *l = D->L + p.l; int s = p.c - 1, e; WCHAR t[80]; p = D->cur[i].p; if (s >= 0 && (l->t[s] == '/' || l->t[s] == '=' || l->t[s] == '-' || l->t[s] == '?')) continue;
            while (s >= 0 && l->t[s] != '<' && l->t[s] != '>') s--;
            if (s < 0 || l->t[s] != '<' || !letter(l->t[s + 1]) || (s && is_word(l->t[s - 1]) && D->lang != L_HTML)) continue;
            for (e = s + 1; is_word(l->t[e]) || l->t[e] == '-' || l->t[e] == ':' || l->t[e] == '.'; e++) ;
            if (e - s > 60 || list_has(L"area base br col embed hr img input link meta param source track wbr", l->t + s + 1, e - s - 1, 1)) continue;
            t[0] = '<'; t[1] = '/'; memcpy(t + 2, l->t + s + 1, (e - s - 1) * 2); t[e - s + 1] = '>'; change(D, -1, p, p, t, e - s + 2);
        }
    }
    finish(D); edited(); if (is_word(c)) suggest(0); else sugOn = 0;
}

static void press_enter(void)
{
    int i; if (md_enter()) return; begin(D, G_OTHER);
    for (i = D->nCur - 1; i >= 0; i--) {
        Cur *q = D->cur + i; Pos a = lo(q), b = hi(q); Line *l = D->L + a.l; int in = indent_of(a.l), n = 0, e = a.c, more; WCHAR s[600], prev, next;
        if (in > a.c) in = a.c; if (in > 250) in = 250;
        while (e && (l->t[e - 1] == ' ' || l->t[e - 1] == '\t')) e--; prev = e ? l->t[e - 1] : 0; next = char_at(b);
        more = D->lang != L_PLAIN && (prev == '{' || prev == '(' || prev == '[' || (prev == ':' && D->lang == L_PY));
        if (prev == '>' && next == '<' && char_at(pos(b.l, b.c + 1)) == '/' && (langs[D->lang].mode == M_HTML || langs[D->lang].mode == M_XML || D->lang == L_JS || D->lang == L_TS)) more = 2;
        s[n++] = '\n'; memcpy(s + n, l->t, in * 2); n += in;
        if (more) { int k; if (D->spaces) for (k = 0; k < D->tab; k++) s[n++] = ' '; else s[n++] = '\t'; }
        if (more == 2 || (more && next && next == closer(prev))) { int keep = n; s[n++] = '\n'; memcpy(s + n, l->t, in * 2); n += in; change(D, i, a, b, s, n); D->cur[i].p = D->cur[i].a = pos(a.l + 1, keep - 1); }
        else change(D, i, a, b, s, n);
    }
    finish(D); sugOn = 0; edited();
}

static void erase(int forward, int word)
{
    int i; begin(D, word ? G_OTHER : G_ERASE);
    for (i = D->nCur - 1; i >= 0; i--) {
        Cur *q = D->cur + i; Pos a = lo(q), b = hi(q);
        if (!has_sel(q)) {
            if (forward) b = word ? word_right(D, a) : step_right(D, a);
            else {
                WCHAR prev = a.c ? D->L[a.l].t[a.c - 1] : 0, next = char_at(a); b = a; a = word ? word_left(D, a) : step_left(D, a);
                if (!word && prev && next && closer(prev) == next) b.c++;
                else if (!word && D->spaces && b.c > 1 && prev == ' ' && indent_of(b.l) >= b.c) { int k = b.c % D->tab ? b.c % D->tab : D->tab; a = b; while (k-- && a.c && D->L[a.l].t[a.c - 1] == ' ') a.c--; }
            }
        }
        change(D, i, a, b, L"", 0);
    }
    finish(D); edited(); if (sugOn) suggest(0);
}

/* lines touched by the cursors, as separate blocks */
typedef struct { int a, b; } Block;
static Block *blocks(int *n)
{
    static Block *r; static int cap; int i, k = 0; tidy(D);
    for (i = 0; i < D->nCur; i++) { int a = lo(D->cur + i).l, b = hi(D->cur + i).l; if (b > a && !hi(D->cur + i).c) b--; r = grow(r, k + 1, &cap, sizeof *r); if (k && a <= r[k - 1].b + 1) { if (b > r[k - 1].b) r[k - 1].b = b; } else { r[k].a = a; r[k++].b = b; } }
    *n = k; return r;
}
static void shift_cursors(int a, int b, int by) { int i; for (i = 0; i < D->nCur; i++) { if (D->cur[i].a.l >= a && D->cur[i].a.l <= b) D->cur[i].a.l += by; if (D->cur[i].p.l >= a && D->cur[i].p.l <= b) D->cur[i].p.l += by; D->cur[i].want = -1; } }

static void move_lines(int dir)
{
    if (D->view) { say(L"This shows what is in the database. It can only be read here."); return; } {
    int n, i, k, len; Block *b = blocks(&n);
    if ((dir < 0 && !b[0].a) || (dir > 0 && b[n - 1].b == D->nL - 1)) return;
    begin(D, G_OTHER);
    for (k = 0; k < n; k++) {
        Block q; WCHAR *t; i = dir < 0 ? k : n - 1 - k; q = b[i];
        if (dir < 0) { t = get_text(D, pos(q.a - 1, 0), pos(q.a, 0), &len); memmove(t + 1, t, (len - 1) * 2); t[0] = '\n'; edit(D, pos(q.b, D->L[q.b].n), pos(q.b, D->L[q.b].n), t, len); edit(D, pos(q.a - 1, 0), pos(q.a, 0), L"", 0); }
        else { t = get_text(D, pos(q.b + 1, 0), pos(q.b + 1, D->L[q.b + 1].n), &len); edit(D, pos(q.b, D->L[q.b].n), pos(q.b + 1, D->L[q.b + 1].n), L"", 0); t = realloc(t, (len + 2) * 2); t[len] = '\n'; edit(D, pos(q.a, 0), pos(q.a, 0), t, len + 1); }
        free(t); shift_cursors(q.a, q.b + 1, dir);
    }
    for (i = 0; i < D->nCur; i++) { D->cur[i].a = fix(D, D->cur[i].a); D->cur[i].p = fix(D, D->cur[i].p); }
    finish(D); edited();
    }
}
static void copy_lines(int down)
{
    if (D->view) { say(L"This shows what is in the database. It can only be read here."); return; } {
    int n, i, len; Block *b = blocks(&n); begin(D, G_OTHER);
    for (i = n - 1; i >= 0; i--) { WCHAR *t = get_text(D, pos(b[i].a, 0), pos(b[i].b, D->L[b[i].b].n), &len); int h = b[i].b - b[i].a + 1; t = realloc(t, (len + 2) * 2); t[len] = '\n'; edit(D, pos(b[i].a, 0), pos(b[i].a, 0), t, len + 1); free(t); shift_cursors(b[i].b + 2, D->nL, h); if (down) shift_cursors(b[i].a, b[i].b + 1, h); }
    finish(D); edited();
    }
}
static void delete_lines(void)
{
    int n, i, k; Block *b = blocks(&n); begin(D, G_OTHER);
    for (i = n - 1; i >= 0; i--) { Pos p = pos(b[i].a, 0), q = pos(b[i].b + 1, 0); if (b[i].b == D->nL - 1) { q = pos(b[i].b, D->L[b[i].b].n); if (b[i].a) p = pos(b[i].a - 1, D->L[b[i].a - 1].n); } change(D, -1, p, q, L"", 0); }
    for (k = 0; k < D->nCur; k++) D->cur[k].a = D->cur[k].p; finish(D); edited();
}
static void indent_lines(int out)
{
    int n, i, l, k; Block *b = blocks(&n); WCHAR pad[16]; for (k = 0; k < 16; k++) pad[k] = D->spaces ? ' ' : '\t'; k = D->spaces ? D->tab : 1; begin(D, G_OTHER);
    for (i = 0; i < n; i++) for (l = b[i].a; l <= b[i].b; l++) {
        if (!out) { int j; if (!D->L[l].n) continue; change(D, -1, pos(l, 0), pos(l, 0), pad, k); for (j = 0; j < D->nCur; j++) { Cur *c = D->cur + j; if (c->a.l == l && !c->a.c && !has_sel(c)) c->a.c = c->p.c = k; } }
        else { int m = 0; while (m < D->tab && m < D->L[l].n && D->L[l].t[m] == ' ') m++; if (m < D->tab && m < D->L[l].n && D->L[l].t[m] == '\t') m++; if (m) change(D, -1, pos(l, 0), pos(l, m), L"", 0); }
    }
    finish(D); edited();
}
static void press_tab(int back)
{
    int i, many = 0; if (step_stop(back)) return; for (i = 0; i < D->nCur; i++) if (D->cur[i].a.l != D->cur[i].p.l) many = 1;
    if (back || many) { indent_lines(back); return; } if (snip_start() || md_tab(back)) return;
    begin(D, G_TYPE);
    for (i = D->nCur - 1; i >= 0; i--) { Cur *q = D->cur + i; Pos a = lo(q), b = hi(q); WCHAR pad[16]; int k, n = 1; pad[0] = '\t'; if (D->spaces) { n = D->tab - x_raw(D, a) / cw % D->tab; for (k = 0; k < n; k++) pad[k] = ' '; } change(D, i, a, b, pad, n); }
    finish(D); edited();
}

static void toggle_comment(void)
{
    int n, i, l, all = 1, min = 9999, any = 0, k; Block *b = blocks(&n); const WCHAR *rem = langs[D->lang].rem, *end = 0; states(D, b[0].a);
    if (langs[D->lang].mode == M_HTML) { int at = D->L[b[0].a].st >> 4 & 15; if (at == H_JS || at == H_PHP) rem = L"//"; else if (at == H_CSS) rem = L"/*"; else rem = L"<!--"; }
    if (!rem) { say(L"This language has no comments."); return; }
    if (rem[0] == '<') end = L"-->"; else if (rem[1] == '*') end = L"*/"; k = lstrlenW(rem);
    for (i = 0; i < n; i++) for (l = b[i].a; l <= b[i].b; l++) { int in = indent_of(l); if (in == D->L[l].n) continue; any = 1; if (in < min) min = in; if (!at_text(D->L[l].t, D->L[l].n, in, rem)) all = 0; }
    if (!any) { min = indent_of(b[0].a); all = 0; }
    begin(D, G_OTHER);
    for (i = 0; i < n; i++) for (l = b[i].a; l <= b[i].b; l++) {
        int in = indent_of(l); WCHAR s[12]; if (in == D->L[l].n && any) continue;
        if (all) {
            int m = in + k; if (rem[k - 1] != ' ' && m < D->L[l].n && D->L[l].t[m] == ' ') m++;
            if (end) { int e = D->L[l].n, q = lstrlenW(end); while (e && D->L[l].t[e - 1] == ' ') e--; if (e - q >= m && !wcsncmp(D->L[l].t + e - q, end, q)) { int f = e - q; if (f > m && D->L[l].t[f - 1] == ' ') f--; change(D, -1, pos(l, f), pos(l, e), L"", 0); } }
            change(D, -1, pos(l, in), pos(l, m), L"", 0);
        } else {
            if (end) { lstrcpyW(s, L" "); lstrcatW(s, end); change(D, -1, pos(l, D->L[l].n), pos(l, D->L[l].n), s, lstrlenW(s)); }
            lstrcpyW(s, rem); if (rem[k - 1] != ' ') lstrcatW(s, L" "); { int j, m = lstrlenW(s); change(D, -1, pos(l, min), pos(l, min), s, m); for (j = 0; j < D->nCur; j++) { Cur *c = D->cur + j; if (!has_sel(c) && c->p.l == l && c->p.c == min) c->a.c = c->p.c = min + m; } }
        }
    }
    finish(D); edited();
}

static void new_line(int below)
{
    int i; begin(D, G_OTHER);
    for (i = D->nCur - 1; i >= 0; i--) { int l = D->cur[i].p.l, in = indent_of(l); WCHAR s[260]; if (in > 250) in = 250; if (below) { s[0] = '\n'; memcpy(s + 1, D->L[l].t, in * 2); change(D, i, pos(l, D->L[l].n), pos(l, D->L[l].n), s, in + 1); } else { memcpy(s, D->L[l].t, in * 2); s[in] = '\n'; change(D, i, pos(l, 0), pos(l, 0), s, in + 1); D->cur[i].a = D->cur[i].p = pos(l, in); } }
    finish(D); edited();
}
static void change_case(int up)
{
    int i, n; begin(D, G_OTHER);
    for (i = D->nCur - 1; i >= 0; i--) { Pos a = lo(D->cur + i), b = hi(D->cur + i); WCHAR *t; int fresh = !has_sel(D->cur + i); if (fresh) word_at(D, a, &a, &b); t = get_text(D, a, b, &n); if (up) CharUpperBuffW(t, n); else CharLowerBuffW(t, n); if (n) { change(D, i, a, b, t, n); D->cur[i].a = a; } free(t); }
    finish(D); edited();
}
static void trim_lines(void) { int i; begin(D, G_OTHER); for (i = 0; i < D->nL; i++) { int n = D->L[i].n, k = n; while (k && (D->L[i].t[k - 1] == ' ' || D->L[i].t[k - 1] == '\t')) k--; if (k < n) change(D, -1, pos(i, k), pos(i, n), L"", 0); } finish(D); edited(); }

/* ---------- clipboard ---------- */
static void to_clip(const WCHAR *s, int n)
{
    int i, k = 0; HGLOBAL g; WCHAR *o; for (i = 0; i < n; i++) k += s[i] == '\n';
    g = GlobalAlloc(GMEM_MOVEABLE, (n + k + 1) * 2); if (!g) return; o = GlobalLock(g);
    for (i = k = 0; i < n; i++) { if (s[i] == '\n') o[k++] = '\r'; o[k++] = s[i]; } o[k] = 0; GlobalUnlock(g);
    for (i = 0; i < 5; i++) { if (OpenClipboard(wnd)) { EmptyClipboard(); if (!SetClipboardData(CF_UNICODETEXT, g)) GlobalFree(g); CloseClipboard(); return; } Sleep(20); }
    GlobalFree(g); say(L"Another program is using the clipboard. Try again.");
}
static WCHAR *from_clip(int *n)
{
    HGLOBAL g; WCHAR *s = 0, *p; int i, k = 0;
    if (!OpenClipboard(wnd)) return 0;
    if ((g = GetClipboardData(CF_UNICODETEXT)) && (p = GlobalLock(g))) { int len = lstrlenW(p); s = malloc((len + 1) * 2); for (i = 0; i < len; i++) if (p[i] == '\r') { s[k++] = '\n'; if (p[i + 1] == '\n') i++; } else s[k++] = p[i]; s[k] = 0; GlobalUnlock(g); }
    CloseClipboard(); *n = k; return s;
}
static void copy(int cut)
{
    int i, any = 0, n = 0, cap = 0, len; WCHAR *s = 0, *t; tidy(D);
    for (i = 0; i < D->nCur; i++) any |= has_sel(D->cur + i);
    if (!any) { int k; Block *b = blocks(&k); for (i = 0; i < k; i++) { t = get_text(D, pos(b[i].a, 0), pos(b[i].b, D->L[b[i].b].n), &len); s = grow(s, n + len + 2, &cap, 2); memcpy(s + n, t, len * 2); n += len; s[n++] = '\n'; free(t); } to_clip(s, n); clipSeq = GetClipboardSequenceNumber(); if (cut) delete_lines(); }
    else { for (i = 0; i < D->nCur; i++) if (has_sel(D->cur + i)) { t = get_text(D, lo(D->cur + i), hi(D->cur + i), &len); s = grow(s, n + len + 2, &cap, 2); if (n) s[n++] = '\n'; memcpy(s + n, t, len * 2); n += len; free(t); } to_clip(s, n); clipSeq = 0; if (cut) { begin(D, G_OTHER); insert_all(D, L"", 0); finish(D); edited(); } }
    free(s);
}
static void paste(void)
{
    int n, i, k = 1; WCHAR *s = from_clip(&n); if (!s) return; if (!n) { free(s); return; } tidy(D);
    if (md_here() && D->nCur == 1 && has_sel(D->cur) && D->cur->a.l == D->cur->p.l && (i = md_is_url(s, n))) {      /* an address on selected text makes a link */
        int m; Pos a = lo(D->cur), b = hi(D->cur); WCHAR *t = get_text(D, a, b, &m), *q; if (!md_is_url(t, m) && (q = malloc((m + i + 4) * 2))) { q[0] = '['; memcpy(q + 1, t, m * 2); q[m + 1] = ']'; q[m + 2] = '('; memcpy(q + m + 3, s, i * 2); q[m + 3 + i] = ')'; begin(D, G_OTHER); change(D, 0, a, b, q, m + i + 4); finish(D); free(q); free(t); free(s); sugOn = 0; edited(); return; } free(t);
    }
    begin(D, G_OTHER);
    if (clipSeq && clipSeq == GetClipboardSequenceNumber() && D->nCur == 1 && !has_sel(D->cur)) { int l = D->cur[0].p.l, add; int c = D->cur[0].p.c; for (add = i = 0; i < n; i++) add += s[i] == '\n'; change(D, 0, pos(l, 0), pos(l, 0), s, n); D->cur[0].a = D->cur[0].p = pos(l + add, c); }
    else {
        for (i = 0; i < n; i++) k += s[i] == '\n' && i + 1 < n;
        if (D->nCur > 1 && k == D->nCur) { int e = n; if (s[e - 1] == '\n') e--; for (i = D->nCur - 1; i >= 0; i--) { int a = e; while (a && s[a - 1] != '\n') a--; change(D, i, lo(D->cur + i), hi(D->cur + i), s + a, e - a); e = a - 1; } }
        else insert_all(D, s, n);
    }
    finish(D); free(s); sugOn = 0; edited();
}

/* ---------- moving ---------- */
static void go(int vk, int ctrl, int shift)
{
    int i, page = (ed.bottom - ed.top) / lh - 1, n; if (page < 1) page = 1;
    for (i = 0; i < D->nCur; i++) {
        Cur *q = D->cur + i; Pos p = q->p; int want = -1;
        switch (vk) {
        case VK_LEFT: p = !shift && has_sel(q) && !ctrl ? lo(q) : ctrl ? word_left(D, p) : step_left(D, p); break;
        case VK_RIGHT: p = !shift && has_sel(q) && !ctrl ? hi(q) : ctrl ? word_right(D, p) : step_right(D, p); break;
        case VK_HOME: if (ctrl) p = pos(0, 0); else { int k = sub_row(D, p); n = indent_of(p.l); if (k && p.c != brk[k]) p.c = brk[k]; else p.c = p.c == n ? 0 : n; } break;
        case VK_END: if (ctrl) p.l = D->nL - 1; { int k = sub_row(D, p); if (!ctrl && breaks(D, p.l) > 1 && k < nBrk - 1 && p.c < brk[k + 1] - 1) p = fix(D, pos(p.l, brk[k + 1] - 1)); else p.c = D->L[p.l].n; } break;      /* first the end of the row, then of the line */
        case VK_UP: case VK_DOWN: case VK_PRIOR: case VK_NEXT:
            want = q->want >= 0 ? q->want : x_of(D, p); if (!shift && has_sel(q)) p = vk == VK_UP || vk == VK_PRIOR ? lo(q) : hi(q);
            n = row_of(D, p) + (vk == VK_UP ? -1 : vk == VK_DOWN ? 1 : vk == VK_PRIOR ? -page : page);
            p = at_row(D, n, want); if (D->pad && vk == VK_DOWN && row_of(D, p) < n && p.l + 1 < D->nL) p = at_row(D, line_row(D, p.l + 1), want); break;      /* over the empty rows of a comparison */
        }
        if (D->nFold && (vk == VK_LEFT || vk == VK_RIGHT)) { lay_out(D); if (D->L[p.l].mark & LN_HIDE) { for (n = p.l; n > 0 && n < D->nL && D->L[n].mark & LN_HIDE; n += vk == VK_LEFT ? -1 : 1) ; p = n < D->nL ? pos(n, vk == VK_LEFT ? D->L[n].n : 0) : q->p; } }      /* past a closed block */
        q->p = p; if (!shift) q->a = p; q->want = want;
    }
    if (vk == VK_PRIOR) D->ty -= page * lh; if (vk == VK_NEXT) D->ty += page * lh;
    if (D->ty < 0) D->ty = 0; moved_caret();
}
static void go_line(int l, int c, int n) { if (!D) return; one_cur(D, pos(l, c), pos(l, c + n)); moved_caret(); reveal(1); }

static void find_step(int dir)
{
    Pos p; int i; if (!D) return;
    if (!findOn) { if (!fields[FD_FIND].n) { run_command(C_FIND); return; } findOn = 1; } refind();
    if (!nFound) { redraw(); return; }
    p = dir > 0 ? hi(D->cur) : lo(D->cur);
    if (dir > 0) { for (i = 0; i < nFound && cmp(found[i], p) < 0; i++) ; if (i == nFound) i = 0; } else { for (i = nFound - 1; i >= 0 && cmp(pos(found[i].l, found[i].c + fields[FD_FIND].n), p) > 0; i--) ; if (i < 0) i = nFound - 1; }
    go_line(found[i].l, found[i].c, fields[FD_FIND].n);
}
static void find_typed(void)            /* jump to the first match while the word is typed */
{
    int i; Pos p; if (!D) return; p = lo(D->cur); refind(); if (!nFound) { one_cur(D, p, p); redraw(); return; }
    for (i = 0; i < nFound && cmp(found[i], p) < 0; i++) ; if (i == nFound) i = 0; go_line(found[i].l, found[i].c, fields[FD_FIND].n);
}
static int replace_in(Doc *d, const WCHAR *q, int n, const WCHAR *r, int rn, int exact, int whole)
{
    int l, count = 0, *at = 0, cap = 0, k, i; if (d->view) return 0; begin(d, G_OTHER);
    for (l = 0; l < d->nL; l++) {
        for (k = 0, i = 0; (i = find_in(d->L + l, i, q, n, exact, whole)) >= 0; i += n) { at = grow(at, k + 1, &cap, sizeof *at); at[k++] = i; }
        count += k; while (k--) change(d, -1, pos(l, at[k]), pos(l, at[k] + n), r, rn);
    }
    free(at); finish(d); tidy(d); return count;
}
static void replace_one(void)
{
    Field *f = fields + FD_FIND, *r = fields + FD_REPL; Pos a; if (!D || !f->n) return; a = lo(D->cur);
    if (D->cur[0].a.l == D->cur[0].p.l && hi(D->cur).c - a.c == f->n && match_at(D->L + a.l, a.c, f->t, f->n, optCase, optWord)) { D->nCur = 1; begin(D, G_OTHER); change(D, 0, a, hi(D->cur), r->t, r->n); finish(D); edited(); }
    find_step(1);
}
static void replace_all(void) { int n; if (!D || !fields[FD_FIND].n) return; n = replace_in(D, fields[FD_FIND].t, fields[FD_FIND].n, fields[FD_REPL].t, fields[FD_REPL].n, optCase, optWord); edited(); say(L"Replaced %d", n); }

static void start_search(void) { KillTimer(wnd, T_SEARCH); sideTop = 0; search_project(fields[FD_SIDE].t, fields[FD_SIDE].n, sideCase, sideWord); redraw(); }
static void replace_files(void)
{
    WCHAR m[400]; int i, k, total = 0, nf = 0, failed = 0, utf8; Field *f = fields + FD_SIDE, *r = fields + FD_SIDEREPL;
    if (!nHits || searching) { if (searching) say(L"The search is still running. Try again in a moment."); return; }
    _snwprintf(m, 400, L"Replace \"%.60s\" with \"%.60s\" in %d files?\n\nFiles that are not open are saved right away. This can't be undone for them.", f->t, r->t, nGroups); m[399] = 0;
    if (MessageBoxW(wnd, m, L"Klyntiq", MB_OKCANCEL | MB_ICONWARNING) != IDOK) return;
    for (i = 0; i < nGroups; i++) {
        Doc *d = 0; for (k = 0; k < nDocs; k++) if (!lstrcmpiW(docs[k]->path ? docs[k]->path : doc_name(docs[k]), groups[i]->path)) d = docs[k];
        if (d) { total += replace_in(d, f->t, f->n, r->t, r->n, sideCase, sideWord); nf++; continue; }
        if (!(d = load(groups[i]->path, 1))) { failed++; continue; }
        k = replace_in(d, f->t, f->n, r->t, r->n, sideCase, sideWord); if (k && !write_doc(d, d->path, &utf8)) failed++; else { total += k; nf++; } free_doc(d);
    }
    if (D) edited(); start_search(); if (failed) say(L"Replaced %d in %d files. %d files could not be changed.", total, nf, failed); else say(L"Replaced %d in %d files", total, nf);
}

static void add_next(int all)
{
    Cur *c = D->cur + D->nCur - 1; Pos a, b; WCHAR *t; int n, l, k, i, whole = 0; static int wasWord; static Pos wordAt;
    if (!has_sel(c)) { word_at(D, c->p, &a, &b); if (b.c == a.c || !is_word(D->L[a.l].t[a.c])) return; c->a = a; c->p = b; wasWord = 1; wordAt = a; if (!all) { redraw(); return; } }
    else if (D->nCur == 1 && cmp(lo(c), wordAt)) wasWord = 0;
    whole = wasWord; a = lo(c); b = hi(c); if (a.l != b.l) return;
    t = get_text(D, a, b, &n);
    if (all) { D->nCur = 0; for (l = 0; l < D->nL && D->nCur < 10000; l++) for (k = 0; (k = find_in(D->L + l, k, t, n, 1, whole)) >= 0; k += n) add_cur(D, pos(l, k), pos(l, k + n)); redraw(); }
    else {
        l = b.l; k = b.c;
        for (i = 0; i <= D->nL; i++) {
            while ((k = find_in(D->L + l, k, t, n, 1, whole)) >= 0) { int j, have = 0; for (j = 0; j < D->nCur; j++) have |= !cmp(lo(D->cur + j), pos(l, k)); if (!have) { add_cur(D, pos(l, k), pos(l, k + n)); D->groupKind = G_OTHER; reveal(1); free(t); return; } k += n; }
            l = (l + 1) % D->nL; k = 0;
        }
    }
    free(t);
}
static void add_line_cursor(int dir)
{
    int i, best = 0; Cur c; for (i = 1; i < D->nCur; i++) if (dir < 0 ? cmp(D->cur[i].p, D->cur[best].p) < 0 : cmp(D->cur[i].p, D->cur[best].p) > 0) best = i;
    c = D->cur[best]; best = row_of(D, c.p) + dir; if (best < 0 || best >= rows_all(D)) return; i = c.want >= 0 ? c.want : x_of(D, c.p);
    { Pos p = at_row(D, best, i); add_cur(D, p, p); D->cur[D->nCur - 1].want = i; } reveal(0); tidy(D);
}

/* ---------- suggestions: words of this file and of the language ---------- */
static void offer(const WCHAR *w, int n, const WCHAR *pre, int pn)
{
    int i; if (n <= pn || n > 60 || _wcsnicmp(w, pre, pn) || nSug >= 60) return;
    for (i = 0; i < nSug; i++) if (!wcsncmp(sug[i], w, n) && !sug[i][n]) return;
    sug[nSug++] = dup_n(w, n);
}
static WCHAR sugPre[64];
static int by_sug(const void *x, const void *y) { const WCHAR *a = *(WCHAR **)x, *b = *(WCHAR **)y; int n = lstrlenW(sugPre), c = !wcsncmp(b, sugPre, n) - !wcsncmp(a, sugPre, n); return c ? c : lstrcmpiW(a, b); }
static void suggest(int force)
{
    Pos p; Line *l; int s, i, from, to, k; const WCHAR *w; sugOn = 0; if (!force && !sugAuto) return; if (D->nCur != 1 || has_sel(D->cur) || (langs[D->lang].mode >= M_PLAIN && !force)) return;
    p = D->cur[0].p; l = D->L + p.l; if (p.c < l->n && is_word(l->t[p.c])) return;
    for (s = p.c; s && is_word(l->t[s - 1]); s--) ;
    if (p.c - s < (force ? 0 : 2) || p.c - s > 60 || (p.c > s && digit(l->t[s]))) return;
    if (!force && line_tint(D, p.l) && p.c && (tint[p.c - 1] == K_REM || tint[p.c - 1] == K_STR)) return;
    while (nSug) free(sug[--nSug]); lstrcpynW(sugPre, l->t + s, p.c - s + 1);
    from = p.l - 3000; to = p.l + 3000; if (from < 0) from = 0; if (to > D->nL) to = D->nL;
    for (k = 0; k < 2; k++) for (w = k ? langs[D->lang].flow : langs[D->lang].words; *w; ) { const WCHAR *e = w; while (*e && *e != ' ') e++; offer(w, (int)(e - w), sugPre, p.c - s); w = *e ? e + 1 : e; }
    if (D->lang == L_HTML || D->lang == L_PHP) for (w = L"div span class style script href section header footer button input label table form image title style"; *w; ) { const WCHAR *e = w; while (*e && *e != ' ') e++; offer(w, (int)(e - w), sugPre, p.c - s); w = *e ? e + 1 : e; }
    for (i = from; i < to && nSug < 60; i++) { Line *q = D->L + i; int a = 0, b; if (q->n > 5000) continue; while (a < q->n) { if (!is_word(q->t[a])) { a++; continue; } for (b = a; b < q->n && is_word(q->t[b]); b++) ; if (!digit(q->t[a]) && !(i == p.l && a == s)) offer(q->t + a, b - a, sugPre, p.c - s); a = b; } }
    if (langs[D->lang].names) for (w = s > 2 && !wcsncmp(l->t + s - 3, L"db.", 3) ? langs[D->lang].dbNames : langs[D->lang].names; *w; ) { const WCHAR *e = w; while (*e && *e != ' ') e++; offer(w, (int)(e - w), sugPre, p.c - s); w = *e ? e + 1 : e; }
    if (!nSug) return; qsort(sug, nSug, sizeof *sug, by_sug); sugOn = 1; sugAt = sugTop = 0; sugFrom = s; redraw();
}
static void take_suggestion(void) { Pos p = D->cur[0].p; WCHAR *w = sug[sugAt]; sugOn = 0; begin(D, G_OTHER); change(D, 0, pos(p.l, sugFrom), p, w, lstrlenW(w)); finish(D); edited(); sugOn = 0; }

/* ---------- Ctrl+P and the command list ---------- */
static int fuzzy(const WCHAR *q, const WCHAR *s)            /* letters in order; -1 = no */
{
    int score = 0, run = 0, i, first = 1;
    for (i = 0; s[i] && *q; i++) { if (*q == ' ') { q++; if (!*q) break; } if (low(s[i]) == low(*q)) { run++; score += run * 3; if (!i || !is_word(s[i - 1]) || (s[i] >= 'A' && s[i] <= 'Z')) score += 8; if (first) { score += i < 15 ? 15 - i : 0; first = 0; } q++; } else run = 0; }
    while (*q == ' ') q++;
    return *q ? -1 : score * 4 - lstrlenW(s) / 4 + 100;
}
static int by_score(const void *x, const void *y) { return ((Pick *)y)->score - ((Pick *)x)->score; }
static Pick *add_pick(const WCHAR *label, int kind, int arg, int score)
{
    Pick *p; if (nPicks == 512) { int i, low1 = 0; for (i = 1; i < 512; i++) if (picks[i].score < picks[low1].score) low1 = i; if (picks[low1].score >= score) return 0; p = picks + low1; } else p = picks + nPicks++;
    p->label = label; p->kind = kind; p->arg = arg; p->score = score; p->detail[0] = 0; return p;
}
#include "symbols.c"
#include "quiet.c"
#include "diff.c"
#include "check.c"
#include "define.c"
#include "format.c"
#include "snippets.c"
static int tool_pick(int i, const WCHAR **name), nBranches; static WCHAR branches[300][100]; static int plain_name(const WCHAR *s); static void tool_start(int i), commit_all(const WCHAR *message), go_branch(const WCHAR *name, int make);
static void fill_picks(void)
{
    static WCHAR line[80]; static const WCHAR *enc[] = { L"UTF-8", L"UTF-8 with BOM", L"UTF-16 LE", L"UTF-16 BE", L"Windows (ANSI)" }, *ind[] = { L"Spaces: 2", L"Spaces: 4", L"Spaces: 8", L"Tabs: 4", L"Tabs: 8" };
    WCHAR *q = fields[FD_QUICK].t; int i, s; Pick *p; nPicks = 0; pickAt = pickTop = 0; while (*q == ' ') q++;
    if (quickOn == 1 && *q == '>') { q++; while (*q == ' ') q++; for (i = 0; commands[i].id; i++) if (commands[i].name && (s = fuzzy(q, commands[i].name)) >= 0 && (p = add_pick(commands[i].name, 2, commands[i].id, *q ? s : 1000 - i))) lstrcpynW(p->detail, commands[i].keys, 300); { const WCHAR *n; for (i = 0; tool_pick(i, &n); i++) if ((s = fuzzy(q, n)) >= 0) add_pick(n, 10, i, *q ? s : 500 - i); } }
    else if (quickOn == 1 && *q == '@') {
        int best = -1; q++; while (*q == ' ') q++; if (D) { read_symbols(D); for (i = 0; i < nSyms; i++) if ((s = fuzzy(q, syms[i].name)) >= 0) { if (!*q && syms[i].line <= D->cur[0].p.l) best = i; if ((p = add_pick(syms[i].name, 9, syms[i].line, *q ? s : 1000000 - i))) _snwprintf(p->detail, 300, L"%s  %d", syms[i].kind, syms[i].line + 1); } }
        if (best >= 0 && best < 512) pickAt = best;      /* starts at the place where the cursor is */
    }
    else if (quickOn == 1 && *q == ':') { int l = wcstol(q + 1, 0, 10); if (D) { if (l > D->nL) l = D->nL; if (l > 0) _snwprintf(line, 80, L"Go to line %d", l); else _snwprintf(line, 80, L"Type a line number from 1 to %d", D->nL); add_pick(line, 3, l, 1); } }
    else if (quickOn == 1) {
        for (i = 0; i < nDocs; i++) if ((s = fuzzy(q, doc_name(docs[i]))) >= 0 && (!docs[i]->path || !*q) && (p = add_pick(doc_name(docs[i]), docs[i]->path ? 1 : 7, -1 - i, 100000 - i - (docs[i] == D ? 500 : 0)))) if (docs[i]->path) lstrcpynW(p->detail, inside_root(docs[i]->path), 300);
        if (files) for (i = 0; i < files->n; i++) { const WCHAR *n = leaf(files->p[i]); WCHAR full[PATHS]; if (*q) { s = fuzzy(q, n); if (s >= 0) s += 1000; else s = fuzzy(q, files->p[i]); if (s < 0) continue; } else { s = 1; if (nPicks > 200) break; if (join(full, root, files->p[i]) && find_doc(full)) continue; } if ((p = add_pick(n, 1, i, s))) lstrcpynW(p->detail, files->p[i], 300); }
    }
    else if (quickOn == 2) { for (i = 0; i < (int)N_LANGS; i++) if ((s = fuzzy(q, langs[i].name)) >= 0) add_pick(langs[i].name, 4, i, *q ? s : 100 - i); }
    else if (quickOn == 5) {
        int port = wcstol(q, 0, 10), busy = 0; WCHAR t[60]; if (port < 1024 || port > 65000) lstrcpyW(line, L"Type a number from 1024 to 65000"); else { port_note(port, t, &busy); _snwprintf(line, 80, L"Port %d is %s%s", port, t, busy ? L"" : L". Press Enter to use it"); }
        add_pick(line, 8, port < 1024 || port > 65000 || busy ? 0 : port, 1);
    }
    else if (quickOn == 6) { if (*q) { _snwprintf(line, 80, L"Commit all changes to %.50s", branch); add_pick(line, 11, 0, 1); } else add_pick(L"Type a short message about your changes", 11, 1, 1); }
    else if (quickOn == 7) {
        int same = 0; for (i = 0; i < nBranches; i++) { same |= !lstrcmpW(q, branches[i]); if ((s = fuzzy(q, branches[i])) >= 0 && (p = add_pick(branches[i], 12, i, *q ? s + 10 : 1000 - i)) && !lstrcmpW(branches[i], branch)) lstrcpyW(p->detail, L"you are here"); }
        if (*q && !same) { if (plain_name(q)) { _snwprintf(line, 80, L"Create branch %.60s", q); add_pick(line, 13, 0, 1); } else if (!nPicks) add_pick(L"Use letters, numbers, - and / for a branch name", 11, 1, 1); }
    }
    else if (quickOn == 8) { if (D) for (i = 0; i < D->nProb; i++) if ((s = fuzzy(q, D->prob[i].s)) >= 0 && (p = add_pick(D->prob[i].s, 14, i, *q ? s : 1000 - i))) _snwprintf(p->detail, 300, L"line %d", D->prob[i].l + 1); }
    else if (quickOn == 9) { for (i = 0; i < nDefs; i++) if ((s = fuzzy(q, defs[i].label)) >= 0 && (p = add_pick(defs[i].label, 15, i, *q ? s : 1000 - i))) _snwprintf(p->detail, 300, L"%s  %.250s", defs[i].kind, defs[i].path ? inside_root(defs[i].path) : L""); }
    else for (i = 0; i < 5; i++) if (fuzzy(q, quickOn == 3 ? enc[i] : ind[i]) >= 0) add_pick(quickOn == 3 ? enc[i] : ind[i], quickOn == 3 ? 5 : 6, i, 100 - i);
    qsort(picks, nPicks, sizeof *picks, by_score); redraw();
}
static void open_quick(int how, const WCHAR *start)
{
    static const WCHAR *hints[] = { L"", L"File name, > for commands, @ for a symbol, : for a line", L"Choose the language", L"Choose the encoding used when saving", L"Choose the indentation", L"Port number from 1024 to 65000", L"What did you change? Then press Enter", L"Branch to switch to, or a new name", L"What is wrong in this file", L"Written in more than one place. Which one?" };
    sideNext = 0; quickOn = how; set_field(FD_QUICK, start); fields[FD_QUICK].hint = hints[how]; focus_field(FD_QUICK); fields[FD_QUICK].a = fields[FD_QUICK].p; if (how == 1) want_list(); fill_picks();
}
static void close_quick(void) { quickOn = 0; focusField = -1; focusAt = D ? AT_TEXT : AT_NONE; show_caret(); redraw(); }
static void take_pick(int i)
{
    Pick p; WCHAR full[PATHS]; if (i < 0 || i >= nPicks) return; p = picks[i];
    if (p.kind == 1 && p.arg >= 0 && !join(full, root, files->p[p.arg])) return;
    close_quick(); if ((p.kind == 1 || p.kind == 7) && sideNext) { open_side(p.arg < 0 ? docs[-1 - p.arg] : 0, full); return; }
    switch (p.kind) {
    case 1: case 7: if (p.arg < 0) activate(docs[-1 - p.arg]); else open_file(full, 0); break;
    case 2: run_command(p.arg); break;
    case 3: if (p.arg > 0) go_line(p.arg - 1, 0, 0); break;
    case 10: tool_start(p.arg); break;
    case 11: if (!p.arg) commit_all(fields[FD_QUICK].t); break;
    case 12: if (lstrcmpW(branches[p.arg], branch)) go_branch(branches[p.arg], 0); break;
    case 13: { const WCHAR *q = fields[FD_QUICK].t; while (*q == ' ') q++; go_branch(q, 1); break; }
    case 9: go_line(p.arg, indent_of(p.arg), 0); break;
    case 14: if (D && p.arg < D->nProb) { Prob *b = D->prob + p.arg; i = within(b->l, 0, D->nL - 1); go_line(i, b->c < 0 ? indent_of(i) : b->c, 0); say(L"%s", b->s); } break;
    case 15: if (p.arg < nDefs) open_def(p.arg, defWord); break;
    case 4: D->lang = p.arg; D->stOk = 0; D->chkVer = 0; if (D->nFold) fold_all(D, 0); break;
    case 8: if (p.arg) change_port(p.arg); else open_quick(5, L""); break;
    case 5: if (D->enc != p.arg) { D->enc = p.arg; if (D->savedAt == D->at) D->savedAt = -1; D->ver++; say(L"The file will be saved with this encoding."); SetTimer(wnd, T_IDLE, 1000, 0); } break;
    case 6: D->spaces = p.arg < 3; D->tab = p.arg == 0 ? 2 : p.arg == 1 || p.arg == 3 ? 4 : 8; break;
    }
    redraw();
}

/* ---------- running ---------- */
static void begin_run(Term *t);
static int open_terminal(const WCHAR *cmd, const WCHAR *dir, const WCHAR *title, int isRun)
{
    int cols = 100, rowsN = panelH / lh - 2, id; if (panelOn && termR.right > termR.left) { cols = (termR.right - termR.left) / cw; rowsN = (termR.bottom - termR.top) / lh; } else cols = (W - S(82) - (sideOn ? sideW : 0)) / cw;
    if (!MakePc) { shell_open(0, L"cmd.exe", cmd[7] ? cmd + 8 : 0); return 0; }
    if (nTerms == 8) { say(L"Close a terminal first. Eight are open."); return 0; }
    id = new_term(cmd, dir, title, isRun, cols, rowsN); if (!id) { say(L"Could not start the terminal."); return 0; }
    { Term *t = terms[nTerms - 1]; t->kind = isRun; t->cmd = dup(cmd); t->dir = dup(dir); if (lstrcmpW(cmd, L"cmd.exe")) begin_run(t); }
    panelOn = 1; focusAt = AT_TERM; focusField = -1; show_caret(); redraw(); return id;
}
static void close_term(int i) { HANDLE h = end_term(i); if (h) CloseHandle(h); if (!nTerms) { panelOn = 0; if (focusAt == AT_TERM) focusAt = AT_TEXT; } redraw(); }

#include "markdown.c"
#include "server.c"
static WCHAR siteFile[PATHS]; static DWORD siteRunAt; static int siteAgain;
/* Does this .an file belong to the website that runs? A file with its own main, or in another folder, is another program. */
static int of_site(const WCHAR *p)
{
    WCHAR dir[PATHS], *t; BYTE *raw; int n, enc, len; if (!lstrcmpiW(siteFile, p)) return 1; folder_of(siteFile, dir); if (!under(p, dir) || !(raw = read_file(p, &n, 0))) return 0;
    t = decode(raw, n, &enc, &len); free(raw); t[len] = 0; n = wcsstr(t, L"fn main(") != 0; free(t); return !n;
}
static void open_site(int port, int again)      /* again: F5 started it once more, so its page is open already */
{
    int k; no_url(); srvSince = GetTickCount();
    _snwprintf(openUrl, 3 * PATHS, L"http://localhost:%d/", port); if (pvOn) pv_go(openUrl); else if (again) { say(L"Your website started again at %s  Load the page again to see it, or press Ctrl+F5 to open it.", openUrl); return; }
    else if (!(k = open_page(openUrl))) { say(L"Could not open the browser. The address is %s", openUrl); return; } else if (k == 2) { say(L"Your website is already open in your browser: %s", openUrl); return; }
    say(L"Your website is open at %s  Shift+F5 stops it, F5 starts it again.", openUrl);
}

/* A TypeScript file in a project with a tsconfig.json: builds the project with its own settings and gives the file that comes out. */
static int json_text(const WCHAR *t, const WCHAR *key, WCHAR *out)
{
    const WCHAR *s = wcsstr(t, key); int n = 0; *out = 0; if (!s) return 0; s += lstrlenW(key); while (*s == ' ' || *s == ':') s++; if (*s++ != '"') return 0;
    while (*s && *s != '"' && n < 250) { out[n++] = *s == '/' ? '\\' : *s; s++; } while (n && out[n - 1] == '\\') n--; out[n] = 0; if (out[0] == '.' && out[1] == '\\') memmove(out, out + 2, (n - 1) * 2); return *out && lstrcmpW(out, L".");
}
static int ts_project(const WCHAR *file, WCHAR *q)
{
    WCHAR cfg[PATHS], f[PATHS], up[PATHS], from[PATHS], to[PATHS], js[PATHS], a[260], b[260], *t, *dot; const WCHAR *r; BYTE *raw; int n, enc, len;
    folder_of(file, cfg); while (!join(f, cfg, L"tsconfig.json") || !is_file(f)) { if (!lstrcmpiW(cfg, root)) return 0; folder_of(cfg, up); if (!lstrcmpiW(up, cfg)) return 0; lstrcpyW(cfg, up); }
    if (!(raw = read_file(f, &n, 0))) return 0; t = decode(raw, n, &enc, &len); free(raw); t[len] = 0; n = json_text(t, L"\"outDir\"", a); if (!json_text(t, L"\"rootDir\"", b)) *b = 0; free(t);
    lstrcpyW(to, cfg); if (n && !join(to, cfg, a)) return 0; lstrcpyW(from, cfg); if (*b) join(from, cfg, b); else if (n && join(up, cfg, L"src") && under(file, up)) lstrcpyW(from, up);
    if (!under(file, from)) return 0; r = file + lstrlenW(from); while (*r == '\\') r++; if (!join(js, to, r)) return 0; if ((dot = wcsrchr(js, '.'))) lstrcpyW(dot, L".js");
    _snwprintf(q, 3 * PATHS, L"tsc -p \"%s\" && node \"%s\"", cfg, js); return 1;
}
#include "running.c"
static void run_file(void)
{
    WCHAR c[4000], q[3 * PATHS], dir[PATHS], base[PATHS], win[MAX_PATH], tcc[PATHS], *dot, title[80]; const WCHAR *p; int l;
    if (!D || !save_doc(D, 0) || !D) return; p = D->path; l = D->lang; folder_of(p, dir); lstrcpyW(base, p); if ((dot = wcsrchr(base, '.')) && dot > wcsrchr(base, '\\')) *dot = 0; else dot = 0; *q = 0;
    if (lstrlenW(p) > 1000) { say(L"That path is too long to run."); return; }
    if (is_md(p)) { if (!pvOn) pv_toggle(p); return; } if (app_file()) { app_menu(-(W - S(40)), S(66)); return; }
    if (l == L_HTML) { if (!open_page(p)) say(L"Could not open the browser."); return; }
    if (l == L_CS) { GetWindowsDirectoryW(win, MAX_PATH); _snwprintf(q, 3 * PATHS, L"\"%s\\Microsoft.NET\\Framework64\\v4.0.30319\\csc.exe\" /nologo /platform:x64 /out:\"%s.exe\" \"%s\" && \"%s.exe\"", win, base, p, base); }
    else if (l == L_JS && dot && lstrcmpiW(p + (dot - base), L".jsx")) _snwprintf(q, 3 * PATHS, L"node \"%s\"", p);
    else if (l == L_JS) _snwprintf(q, 3 * PATHS, L"tsc --allowJs --target ES2020 --module commonjs --jsx react \"%s\"", p);
    else if (l == L_TS && ts_project(p, q)) ;
    else if (l == L_TS && dot && !lstrcmpiW(p + (dot - base), L".tsx")) _snwprintf(q, 3 * PATHS, L"tsc --target ES2020 --module commonjs --jsx react \"%s\"", p);
    else if (l == L_TS) _snwprintf(q, 3 * PATHS, L"tsc --target ES2020 --module commonjs \"%s\" && node \"%s.js\"", p, base);
    else if (l == L_PHP) _snwprintf(q, 3 * PATHS, L"php \"%s\"", p); else if (l == L_PY) _snwprintf(q, 3 * PATHS, L"python \"%s\"", p);
    else if (!lstrcmpW(langs[l].name, L"C")) { join(tcc, exeDir, L"tcc\\tcc.exe"); if (is_file(tcc)) _snwprintf(q, 3 * PATHS, L"\"%s\" -run \"%s\"", tcc, p); else _snwprintf(q, 3 * PATHS, L"gcc -o \"%s.exe\" \"%s\" && \"%s.exe\"", base, p, base); }
    else if (!lstrcmpW(langs[l].name, L"C++")) _snwprintf(q, 3 * PATHS, L"g++ -o \"%s.exe\" \"%s\" && \"%s.exe\"", base, p, base);
    else if (!lstrcmpW(langs[l].name, L"Java")) _snwprintf(q, 3 * PATHS, L"java \"%s\"", p); else if (!lstrcmpW(langs[l].name, L"Go")) _snwprintf(q, 3 * PATHS, L"go run \"%s\"", p);
    else if (!lstrcmpW(langs[l].name, L"Rust")) lstrcpyW(q, L"cargo run"); else if (!lstrcmpW(langs[l].name, L"Batch")) _snwprintf(q, 3 * PATHS, L"cmd /c @\"%s\"", p);      /* its own shell, so Stop ends all of it */ else if (!lstrcmpW(langs[l].name, L"PowerShell")) _snwprintf(q, 3 * PATHS, L"powershell -NoProfile -ExecutionPolicy Bypass -File \"%s\"", p); else if (!lstrcmpW(langs[l].name, L"Asaan")) { if (!find_asaan(tcc)) { say(L"Asaan was not found on this PC. Install Asaan to run .an files."); return; } _snwprintf(q, 3 * PATHS, L"\"%s\" run \"%s\"", tcc, p); } else if (!lstrcmpW(langs[l].name, L"Dart")) _snwprintf(q, 3 * PATHS, L"dart run \"%s\"", p);
    if (!*q) { static const WCHAR *with[][2] = { { L"Ruby", L"ruby" }, { L"Perl", L"perl" }, { L"Lua", L"lua" }, { L"R", L"Rscript" }, { L"Swift", L"swift" }, { L"Groovy", L"groovy" }, { L"Elixir", L"elixir" }, { L"Haskell", L"runghc" }, { L"Zig", L"zig run" } }; int i; for (i = 0; i < 9; i++) if (!lstrcmpW(langs[l].name, with[i][0])) _snwprintf(q, 3 * PATHS, L"%s \"%s\"", with[i][1], p); }
    if (!*q) { say(L"%s files can't be run. Open a C#, JavaScript, TypeScript, PHP, Python, C, Asaan or HTML file.", langs[l].name); return; }
    siteAgain = l == L_ASAAN && !lstrcmpiW(siteFile, p) ? site_port() : 0; if (l == L_ASAAN) { lstrcpynW(siteFile, p, PATHS); siteRunAt = GetTickCount(); }
    lstrcpynW(runPath, p, PATHS); end_runs(); *note = 0; noteUntil = 0;
    if (*runCode) DeleteFileW(runCode); if (!temp_file(runCode, L".code")) *runCode = 0;
    _snwprintf(c, 4000, L"cmd.exe /s /k \"%s & >\"%s\" call echo %%^errorlevel%%\"", q, *runCode ? runCode : L"nul"); c[3999] = 0; _snwprintf(title, 80, L"Run: %.60s", leaf(p)); open_terminal(c, dir, title, l == L_ASAAN ? 2 : 1); srvSince = GetTickCount();
}

static const WCHAR about[] = L"Klyntiq " VERSION L"\n\nA small, fast code editor written in C.\nYour files and text are never sent. Klyntiq only asks GitHub for a new version (you can turn this off in Settings), and sends what you write in Send Feedback when you press Send.";
static void show_keys(void)
{
    WCHAR *t = calloc(8000, 2); int i, n = 0; Doc *d; n += _snwprintf(t, 200, L"Klyntiq keyboard shortcuts\n\n");
    for (i = 0; commands[i].id; i++) if (commands[i].name && *commands[i].keys) n += _snwprintf(t + n, 200, L"%-20s %s\n", commands[i].keys, commands[i].name);
    n += _snwprintf(t + n, 400, L"%-20s %s\n%-20s %s\n%-20s %s\n", L"Alt+Click", L"Add another cursor", L"Ctrl+Click", L"Pick a whole word", L"Ctrl+Mouse wheel", L"Bigger or smaller text");
    d = doc_from(t, n); d->untitled = 1000; for (i = 0; i < nDocs; i++) if (docs[i]->untitled == d->untitled) d->untitled++; add_doc(d, -1); activate(d); focus_text();
}

/* ---------- menus ---------- */
static HHOOK menuHook;
static LRESULT CALLBACK menu_hook(int code, WPARAM w, LPARAM l)      /* moving along the menu bar while a menu is open */
{
    MSG *m = (MSG *)l; int i;
    if (code == MSGF_MENU && menuOpen >= 0) {
        if (m->message == WM_MOUSEMOVE) { POINT p; GetCursorPos(&p); ScreenToClient(wnd, &p); if (p.y >= 0 && p.y < S(30)) for (i = 0; i < 8; i++) if (i != menuOpen && menuX[i] >= 0 && p.x >= menuX[i] && p.x < menuX[i] + width(F_UI, menuNames[i], -1) + S(16)) { menuNext = i; EndMenu(); } }
        if (m->message == WM_KEYDOWN && (m->wParam == VK_LEFT || m->wParam == VK_RIGHT)) { menuNext = (menuOpen + (m->wParam == VK_LEFT ? 7 : 1)) % 8; EndMenu(); }
    }
    return CallNextHookEx(menuHook, code, w, l);
}
static int ticked(int c) { return (c == C_AUTOSAVE && autoSave) || (c == C_MINIMAP && mapOn) || (c == C_WRAP && wrapOn) || (c == C_SPLIT && E) || (c == C_SIDEBAR && sideOn) || (c == C_PANEL && panelOn) || (c == C_CHECK && chkOn) || (c == C_FMTSAVE && fmtOn) || (c == C_DIFF && dfOld); }
static WCHAR menuText[64][200]; static HWND menuWnd;
static void menu_look(HMENU m, int code, int kind)          /* the icon and kind of the last line. Kinds: 1 green dot, 2 grey dot, 3 a small title */
{
    MENUITEMINFOW f; memset(&f, 0, sizeof f); f.cbSize = sizeof f; f.fMask = 0x20; f.dwItemData = code | kind << 16; SetMenuItemInfoW(m, GetMenuItemCount(m) - 1, 1, &f);
}
static void menu_icon(HMENU m, int code) { menu_look(m, code, 0); }
static void menu_size(MEASUREITEMSTRUCT *q)
{
    int k = q->itemData >> 24 & 63; const WCHAR *t = menuText[k], *key = wcschr(t, '\t'); if (!*t) { q->itemHeight = S(9); q->itemWidth = S(40); return; }
    q->itemHeight = S((q->itemData >> 16 & 15) == 3 ? 24 : 28); q->itemWidth = S(56) + width(F_UI, t, key ? (int)(key - t) : -1) + (key && key[1] ? S(36) + width(F_SMALL, key + 1, -1) : 0) - GetSystemMetrics(SM_CXMENUCHECK);
}
static void menu_frame(void)                /* round corners and a soft edge for the menu window */
{
    HWND p = 0; DWORD id; RECT q; HDC dc; HPEN pen; HGDIOBJ a, c; int k = S(8);
    while ((p = FindWindowExW(0, p, L"#32768", 0))) { GetWindowThreadProcessId(p, &id); if (id == GetCurrentProcessId() && IsWindowVisible(p)) break; } if (!p) return;
    GetWindowRect(p, &q); q.right -= q.left; q.bottom -= q.top; if (p != menuWnd) { menuWnd = p; SetWindowRgn(p, CreateRoundRectRgn(0, 0, q.right + 1, q.bottom + 1, k, k), 0); }
    dc = GetWindowDC(p); pen = CreatePen(PS_SOLID, 4, C_SIDE); a = SelectObject(dc, pen); c = SelectObject(dc, GetStockObject(NULL_BRUSH)); Rectangle(dc, 2, 2, q.right - 1, q.bottom - 1); SelectObject(dc, a); DeleteObject(pen);
    pen = CreatePen(PS_SOLID, 1, RGB(69,69,69)); SelectObject(dc, pen); RoundRect(dc, 0, 0, q.right, q.bottom, k, k); SelectObject(dc, a); SelectObject(dc, c); DeleteObject(pen); ReleaseDC(p, dc);
}
static void menu_line(DRAWITEMSTRUCT *q)                    /* drawn with the same shapes as the rest of the window */
{
    int k = q->itemData >> 24 & 63, kind = q->itemData >> 16 & 15, code = q->itemData & 0xFFFF, w = q->rcItem.right - q->rcItem.left, h = q->rcItem.bottom - q->rcItem.top, dim = q->itemState & 2, on = (q->itemState & 1) && !dim, W0 = W, H0 = H, cl = clipped, n, kw; const WCHAR *t = menuText[k], *key = wcschr(t, '\t');
    HDC back0 = back; DWORD *px0 = px; HBITMAP bm; HGDIOBJ old; BITMAPINFO b; if (w <= 0 || h <= 0) return;
    memset(&b, 0, sizeof b); b.bmiHeader.biSize = sizeof b.bmiHeader; b.bmiHeader.biWidth = w; b.bmiHeader.biHeight = -h; b.bmiHeader.biPlanes = 1; b.bmiHeader.biBitCount = 32;
    back = CreateCompatibleDC(q->hDC); if (!(bm = CreateDIBSection(0, &b, 0, (void **)&px, 0, 0))) { DeleteDC(back); back = back0; px = px0; return; } old = SelectObject(back, bm); SetBkMode(back, TRANSPARENT); W = w; H = h; clipped = 0;
    box(0, 0, w, h, C_SIDE);
    if (!*t) box(S(10), h / 2, w - S(20), 1, RGB(62,62,65));
    else if (kind == 3) text(F_SMALL, C_DIM, S(12), 0, w - S(20), h, t, -1, 0);
    else {
        n = key ? (int)(key - t) : lstrlenW(t); if (on) soft(S(4), S(1), w - S(8), h - S(2), S(5), C_PICK, 255);
        if (q->itemState & 8) glyph(F_ICON, dim ? RGB(100,100,100) : RGB(86,170,255), S(10), 0, S(18), h, 0xE73E); else if (code) glyph(F_ICON, dim ? RGB(90,90,90) : on ? C_WHITE : RGB(190,190,190), S(10), 0, S(18), h, code);
        text(F_UI, dim ? RGB(110,110,110) : on ? C_WHITE : C_TEXT, S(38), 0, w - S(38), h, t, n, 0);
        if (key && key[1]) { kw = width(F_SMALL, key + 1, -1); text(F_SMALL, dim ? RGB(110,110,110) : on ? RGB(215,225,235) : C_DIM, w - S(14) - kw, 0, kw + S(4), h, key + 1, -1, 0); if (kind) shape("D 12 12 5", kind == 1 ? RGB(115,201,145) : RGB(110,110,110), w - S(28) - kw, (h - S(12)) / 2, S(12)); }
    }
    GdiFlush(); BitBlt(q->hDC, q->rcItem.left, q->rcItem.top, w, h, back, 0, 0, SRCCOPY); SelectObject(back, old); DeleteObject(bm); DeleteDC(back); back = back0; px = px0; W = W0; H = H0; clipped = cl; menu_frame();
}
static int menu_letter(HMENU m, WCHAR c) { int i, n = GetMenuItemCount(m); for (i = 0; i < n && i < 64; i++) if (*menuText[i] && !_wcsnicmp(menuText[i], &c, 1) && !(GetMenuState(m, i, MF_BYPOSITION) & MF_GRAYED)) return i; return -1; }
static int show_menu(HMENU m, int x, int y)                 /* gives what was picked. With x below 0 its right side is at -x */
{
    int i, n = GetMenuItemCount(m), c; POINT p; MENUINFO q; HBRUSH b = CreateSolidBrush(C_SIDE);
    for (i = 0; i < n && i < 64; i++) { MENUITEMINFOW f; memset(&f, 0, sizeof f); f.cbSize = sizeof f; f.fMask = 0x120; GetMenuItemInfoW(m, i, 1, &f); if (f.fType & MF_SEPARATOR || !GetMenuStringW(m, i, menuText[i], 200, MF_BYPOSITION)) *menuText[i] = 0; f.fType |= MF_OWNERDRAW; f.dwItemData = (f.dwItemData & 0xFFFFFF) | i << 24; SetMenuItemInfoW(m, i, 1, &f); }
    memset(&q, 0, sizeof q); q.cbSize = sizeof q; q.fMask = 2; q.hbrBack = b; SetMenuInfo(m, &q); p.x = abs(x); p.y = y; ClientToScreen(wnd, &p); hot.id = 0; tipOn = 0; menuWnd = 0;
    c = TrackPopupMenu(m, TPM_RETURNCMD | TPM_NONOTIFY | (x < 0 ? TPM_RIGHTALIGN : 0), p.x, p.y, 0, wnd, 0); DestroyMenu(m); DeleteObject(b); return c;
}
static int command_icon(int c)
{
    static const int a[][2] = { { C_FEEDBACK, G_CHAT }, { C_UPDATE, 0xE896 }, { C_NEWPROJ, G_PROJECT }, { C_NEW, 0xE7C3 }, { C_NEWWINDOW, G_DESKTOP }, { C_DIRWINDOW, 0xE8B7 }, { C_ROWWINDOW, G_DESKTOP }, { C_NEWHERE, 0xE7C3 }, { C_NEWDIR, 0xE8F4 }, { C_OPEN, 0xE8E5 }, { C_OPENDIR, 0xE8B7 }, { C_SAVE, G_SAVE }, { C_SAVEAS, G_SAVE }, { C_SAVEALL, G_SAVE }, { C_CLOSETAB, 0xE8BB }, { C_SETTINGS, 0xE713 }, { C_UNDO, G_UNDO }, { C_REDO, G_REDO }, { C_CUT, G_CUT }, { C_COPY, G_COPY }, { C_PASTE, G_PASTE },
        { C_FIND, 0xE721 }, { C_FINDFILES, 0xE721 }, { C_REPLACE, 0xE8AB }, { C_REPLFILES, 0xE8AB }, { C_FORMAT, G_LINES }, { C_DIFF, G_BRANCH }, { C_DEFINE, 0xE721 }, { C_BACK, G_UNDO }, { C_SNIPPETS, 0xE70F }, { C_COMMENT, G_NOTE }, { C_PALETTE, G_LINES }, { C_VIEWFILES, 0xE8A5 }, { C_VIEWSEARCH, 0xE721 }, { C_TERMINAL, 0xE756 }, { C_NEWTERM, 0xE710 }, { C_TERMHERE, 0xE756 }, { C_QUICK, 0xE721 }, { C_SYMBOL, G_LINES }, { C_GITMENU, G_BRANCH }, { C_SPLIT, G_SIDE }, { C_SIDEOPEN, G_SIDE }, { C_BIGGER, 0xE710 }, { C_SMALLER, 0xE738 },
        { C_RUN, 0xE768 }, { C_STOP, G_STOP }, { C_AGAIN, 0xE72C }, { C_SERVE, 0xE774 }, { C_STOPSERVE, G_STOP }, { C_PREVIEW, G_SIDE }, { C_APPMENU, G_PHONE }, { C_DUPLICATE, G_COPY }, { C_RENAME, 0xE70F }, { C_DELETE, G_BIN }, { C_REVEAL, 0xE8B7 }, { C_REFRESH, 0xE72C }, { C_KEYS, 0xE765 }, { C_ABOUT, 0xE946 }, { C_UNINSTALL, G_BIN }, { C_NEXT, 0xE74B }, { C_PREV, 0xE74A }, { C_MOVEUP, 0xE74A }, { C_MOVEDOWN, 0xE74B }, { 0, 0 } };
    int i; for (i = 0; a[i][0]; i++) if (a[i][0] == c) return a[i][1]; return 0;
}
static int pop_menu(const int *ids, int x, int y)
{
    HMENU m = CreatePopupMenu(); int i, k, inTree = focusAt == AT_TREE; WCHAR s[200];
    for (i = 0; ids[i] >= 0; i++) { if (!ids[i]) { AppendMenuW(m, MF_SEPARATOR, 0, 0); continue; } for (k = 0; commands[k].id && (commands[k].id != ids[i] || !commands[k].name); k++) ; if (!commands[k].id) continue; _snwprintf(s, 200, L"%s\t%s", commands[k].name, commands[k].keys); AppendMenuW(m, MF_STRING | (inTree && ids[i] == C_PASTE ? (IsClipboardFormatAvailable(CF_HDROP) ? 0 : MF_GRAYED) : commands[k].needDoc && !D && !(inTree && (ids[i] == C_CUT || ids[i] == C_COPY)) ? MF_GRAYED : 0) | (ticked(ids[i]) ? MF_CHECKED : 0) | (ids[i] == C_STOPSERVE && !server_on() ? MF_GRAYED : 0), ids[i], s); menu_icon(m, command_icon(ids[i])); }
    return show_menu(m, x, y);
}
static void open_menu(int i)
{
    int c; DWORD id = GetCurrentThreadId(); menuHook = SetWindowsHookExW(WH_MSGFILTER, menu_hook, 0, id);
    do { menuOpen = i; menuNext = -1; redraw(); UpdateWindow(wnd); c = pop_menu(menus[i], menuX[i] < 0 ? menuX[8] : menuX[i], S(30)); i = menuNext; } while (i >= 0);
    UnhookWindowsHookEx(menuHook); menuOpen = -1; redraw(); if (c) run_command(c);
}
static void more_menus(void)                    /* in a small window: the menus that have no room in the title bar */
{
    HMENU m = CreatePopupMenu(); int i; for (i = 0; i < 8; i++) if (menuX[i] < 0) AppendMenuW(m, MF_STRING, i + 1, menuNames[i]);
    i = show_menu(m, menuX[8], S(30)); if (i) open_menu(i - 1);
}

#include "tools.c"

/* ---------- commands ---------- */
static void step_tab(int by) { if (nDocs > 1) activate(docs[(doc_index(D) + by + nDocs) % nDocs]); }
static void zoom(int size) { double top; if (size < 8 || size > 40) return; int i, was = lh; codeSize = size; for (i = 0; i < nDocs; i++) if (docs[i]->sy >= 0) { set_wrap(docs[i], 0); docs[i]->sx = docs[i]->tx = 0; docs[i]->wide = 0; } make_fonts(); for (i = 0; i < nDocs; i++) if (docs[i]->sy >= 0) { top = docs[i]->sy / was; docs[i]->sy = docs[i]->ty = top * lh; } SetTimer(wnd, T_IDLE, 1000, 0); redraw(); }
static void target_path(WCHAR *p) { *p = 0; if (focusAt == AT_TREE && tree) { if (treeAt >= 0 && treeAt < nRows) node_path(rows[treeAt], p); else lstrcpyW(p, root); } else if (D && D->path) lstrcpynW(p, D->path, PATHS); else lstrcpyW(p, root); }

static int is_page(const WCHAR *p);
static void web_path(WCHAR *p)                  /* the same, but an open Asaan file wins over a file or folder that is no page */
{
    WCHAR q[PATHS]; target_path(p); if (!D || !D->path || D->lang != L_ASAAN || is_page(p) || (is_dir(p) && ((join(q, p, L"index.html") && is_file(q)) || (join(q, p, L"index.php") && is_file(q))))) return; lstrcpynW(p, D->path, PATHS);
}

static void run_command(int c)
{
    static WCHAR many[16000]; WCHAR p[PATHS + 20]; int i;
    if (treeEdit && focusAt == AT_FIELD && (c == C_UNDO || c == C_REDO)) return;
    if (c != C_COPY && c != C_PASTE && c != C_CUT && c != C_ALL && treeEdit) leave_name();
    if (fbOn && c && c != C_FEEDBACK && c != C_EXIT) { fb_close(); if (c == C_CLOSETAB) return; }
    if (setOn && !(c >= C_PHONES && c <= C_STUDIO) && c != C_SETTINGS && c != C_AUTOSAVE && c != C_MINIMAP && c != C_WRAP && c != C_CHECK && c != C_FMTSAVE && c != C_BIGGER && c != C_SMALLER && c != C_NORMAL && c != C_ABOUT && c != C_UNINSTALL && c != C_STOPSERVE && c != C_PORTS && c != C_EXIT) { setOn = 0; focusAt = D ? AT_TEXT : AT_NONE; redraw(); if (c == C_CLOSETAB) return; }
    if (newOn && c != C_NEWPROJ && c != C_COPY && c != C_PASTE && c != C_CUT && c != C_ALL && c != C_UNDO && c != C_REDO && c != C_EXIT) { new_close(); if (c == C_CLOSETAB) return; }
    if (focusAt == AT_TREE && (c == C_CUT || c == C_COPY)) { clip_row(c == C_CUT); return; }
    if (focusAt == AT_TREE && c == C_PASTE) { paste_row(); return; }
    if (focusAt == AT_TREE && c == C_UNDO) { undo_move(); return; }
    for (i = 0; commands[i].id; i++) if (commands[i].id == c && commands[i].needDoc && !D && !(focusAt == AT_FIELD && (c == C_ALL || c == C_COPY || c == C_CUT || c == C_PASTE))) return;
    if (focusAt == AT_FIELD && focusField >= 0 && (c == C_COPY || c == C_CUT || c == C_PASTE || c == C_ALL)) {
        Field *f = fields + focusField; int a = f->a < f->p ? f->a : f->p, b = f->a < f->p ? f->p : f->a, n; WCHAR *s;
        if (c == C_ALL) { f->a = 0; f->p = f->n; redraw(); return; }
        if (c != C_PASTE) { if (b > a) { to_clip(f->t + a, b - a); if (c == C_CUT) SendMessageW(wnd, WM_CHAR, 8, 0); } return; }
        if ((s = from_clip(&n))) { for (i = 0; i < n && s[i] != '\n'; i++) SendMessageW(wnd, WM_CHAR, s[i], 1); free(s); } return;
    }
    if (focusAt == AT_TERM && nTerms && (c == C_COPY || c == C_PASTE)) {
        Term *t = terms[termAt]; int n; WCHAR *s;
        if (c == C_COPY) { s = term_selected(t, &n); if (n) to_clip(s, n); free(s); t->sa = t->sp; redraw(); } else if ((s = from_clip(&n))) { for (i = 0; i < n; i++) if (s[i] == '\n') s[i] = '\r'; term_send_w(t, s, n); free(s); } return;
    }
    if (quickOn && c != C_QUICK && c != C_PALETTE && c != C_GOTO && c != C_SYMBOL) close_quick();
    switch (c) {
    case C_NEW: new_doc(); break;
    case C_OPEN: *many = 0; if (file_dialog(0, many, 16000, 0)) { WCHAR *s = many + lstrlenW(many) + 1; if (!*s) open_file(many, 0); else for (; *s; s += lstrlenW(s) + 1) if (join(p, many, s)) open_file(p, 0); focus_text(); } break;
    case C_OPENDIR: if (folder_dialog(p)) set_root(p); break;
    case C_NEWWINDOW: new_window(0); break;
    case C_DIRWINDOW: if (folder_dialog(p)) new_window(p); break;
    case C_ROWWINDOW: target_path(p); if (*p && !is_dir(p)) { WCHAR q[PATHS]; lstrcpynW(q, p, PATHS); folder_of(q, p); } if (*p) new_window(p); else say(L"Open a file or a folder first."); break;
    case C_CLOSEDIR: set_root(L""); break;
    case C_SAVE: save_doc(D, 0); break;
    case C_SAVEAS: save_doc(D, 1); break;
    case C_SAVEALL: for (i = 0; i < nDocs; i++) if (dirty(docs[i])) { if (!docs[i]->path) activate(docs[i]); if (!save_doc(docs[i], 0)) break; } break;
    case C_CLOSETAB: close_doc(D); break;
    case C_CLOSEOTHERS: { Doc *keep = D; for (i = nDocs - 1; i >= 0; i--) if (docs[i] != keep && !close_doc(docs[i])) break; activate(keep); break; }
    case C_CLOSEALL: for (i = nDocs - 1; i >= 0; i--) if (!close_doc(docs[i])) break; break;
    case C_REOPEN: while (nClosed) { lstrcpyW(p, closedPaths[0]); memmove(closedPaths[0], closedPaths[1], 9 * sizeof closedPaths[0]); nClosed--; if (is_file(p) && !find_doc(p)) { open_file(p, 0); break; } } break;
    case C_EXIT: PostMessageW(wnd, WM_CLOSE, 0, 0); break;
    case C_UNDO: if (undo(D)) edited(); sugOn = 0; break;
    case C_REDO: if (redo(D)) edited(); sugOn = 0; break;
    case C_CUT: copy(1); break;
    case C_COPY: copy(0); break;
    case C_PASTE: paste(); break;
    case C_FIND: case C_REPLACE: case C_FINDFILES: case C_REPLFILES: {
        int f = c == C_FIND || c == C_REPLACE ? FD_FIND : FD_SIDE; if (D && has_sel(D->cur) && D->cur[0].a.l == D->cur[0].p.l && hi(D->cur).c - lo(D->cur).c < 500) { int n; WCHAR *s = get_text(D, lo(D->cur), hi(D->cur), &n); set_field(f, s); free(s); }
        if (f == FD_FIND) { findOn = 1; if (c == C_REPLACE) replOn = 1; refind(); } else { sideOn = 1; view = V_SEARCH; sideTop = 0; if (c == C_REPLFILES) sideRepl = 1; if (fields[FD_SIDE].n) start_search(); }
        focus_field(f); break; }
    case C_COMMENT: toggle_comment(); break;
    case C_MDBOLD: md_wrap(L"**"); break;
    case C_MDITALIC: md_wrap(L"*"); break;
    case C_MDLINK: md_make_link(); break;
    case C_MDTASK: md_task(); break;
    case C_MDTABLE: md_new_table(); break;
    case C_FOLD: fold_here(D, 1); redraw(); break;
    case C_UNFOLD: fold_here(D, 0); redraw(); break;
    case C_FOLDALL: case C_UNFOLDALL: fold_all(D, c == C_FOLDALL); reveal(0); break;
    case C_NEXTPROB: next_problem(1); break;
    case C_PROBLEMS: if (D->nProb) open_quick(8, L""); else next_problem(1); break;
    case C_CHECK: chkOn = !chkOn; for (i = 0; i < nDocs; i++) docs[i]->chkVer = 0; say(chkOn ? L"Mistakes are underlined in red." : L"Mistakes are not looked for."); SetTimer(wnd, T_IDLE, 1000, 0); break;
    case C_FMTSAVE: fmtOn = !fmtOn; say(fmtOn ? L"Files are formatted when you save them, if their project has a formatter." : L"Saving does not format any more."); SetTimer(wnd, T_IDLE, 1000, 0); break;
    case C_DIFF: diff_toggle(-1); break;
    case C_NEXTCHANGE: case C_PREVCHANGE: if (D == dfOld && E) activate(E); next_change(c == C_NEXTCHANGE ? 1 : -1); break;
    case C_PUTBACK: if (!dfOld) { diff_toggle(-1); break; } if (D == dfOld && E) activate(E); diff_fit(); i = diff_near(D->cur[0].p.l); if (i < 0) say(L"Put the cursor on a changed line first."); else diff_undo(i); break;
    case C_DEFINE: define(); break;
    case C_BACK: go_back(); break;
    case C_SNIPPETS: edit_snippets(); break;
    case C_FORMAT: if (format_with(D, 0)) break; if (md_here()) { i = md_format(); if (i) edited(); say(i ? L"Tables lined up" : L"The tables are lined up already, or there are none."); break; } i = format_doc(D); if (!i) say(L"There is no formatter for %s.", langs[D->lang].name); else if (i < 0) say(L"This file is too long to format."); else { edited(); say(L"Formatted"); } break;
    case C_ALL: one_cur(D, pos(0, 0), pos(D->nL - 1, D->L[D->nL - 1].n)); D->groupKind = G_OTHER; redraw(); break;
    case C_ADDNEXT: add_next(0); break;
    case C_ADDALL: add_next(1); break;
    case C_ADDUP: add_line_cursor(-1); break;
    case C_ADDDOWN: add_line_cursor(1); break;
    case C_COPYUP: copy_lines(0); break;
    case C_COPYDOWN: copy_lines(1); break;
    case C_MOVEUP: move_lines(-1); break;
    case C_MOVEDOWN: move_lines(1); break;
    case C_DELLINE: delete_lines(); break;
    case C_PICKLINE: for (i = 0; i < D->nCur; i++) { Pos a = lo(D->cur + i), b = hi(D->cur + i); D->cur[i].a = pos(a.l, 0); D->cur[i].p = b.l + 1 < D->nL ? pos(b.l + 1, 0) : pos(b.l, D->L[b.l].n); } moved_caret(); break;
    case C_BRACKET: find_brackets(); if (brOk) go_line(brB.l, brB.c, 0); break;
    case C_INDENT: indent_lines(0); break;
    case C_OUTDENT: indent_lines(1); break;
    case C_BELOW: new_line(1); break;
    case C_ABOVE: new_line(0); break;
    case C_UPPER: change_case(1); break;
    case C_LOWER: change_case(0); break;
    case C_TRIM: trim_lines(); break;
    case C_SUGGEST: suggest(1); break;
    case C_PALETTE: open_quick(1, L">"); break;
    case C_SERVE: if (focusAt != AT_TREE && D) { if ((dirty(D) || !D->path) && !save_doc(D, 0)) break; } web_path(p); if (*p) { Doc *d = find_doc(p); if (d && dirty(d) && !save_doc(d, 0)) break; if (is_file(p) && lang_of(p) == L_ASAAN) { if (site_port() && of_site(p)) open_site(site_port(), 0); else if (!lstrcmpiW(siteFile, p) && GetTickCount() - siteRunAt < 3000) say(L"The website is starting..."); else { open_file(p, 0); run_file(); } break; } open_served(p); } else say(L"Open a file or a folder first."); break;
    case C_STOPSERVE: if (server_on()) stop_server(); else say(L"The server is not running."); break;
    case C_PORTS: port_menu(); break;
    case C_NEWPROJ: if (newOn) new_close(); else new_open(); break;
    case C_PREVIEW: web_path(p); pv_toggle(p); break;
    case C_SETTINGS: newOn = 0; setOn = !setOn; if (setOn) { focusField = -1; focusAt = D ? AT_TEXT : AT_NONE; pick_section(setSection); } sugOn = 0; redraw(); break;
    case C_AUTOSAVE: autoSave = !autoSave; if (autoSave) auto_save(); say(autoSave ? L"Auto Save is on. Files are saved one second after you stop typing." : L"Auto Save is off"); SetTimer(wnd, T_IDLE, 1000, 0); break;
    case C_DUPLICATE: duplicate_row(); break;
    case C_QUICK: open_quick(1, L""); break;
    case C_GOTO: open_quick(1, L":"); break;
    case C_SPLIT: if (E) { E = 0; redraw(); } else if (nDocs > 1) { i = doc_index(D); open_side(docs[i + 1 < nDocs ? i + 1 : i - 1], 0); } else { open_quick(1, L""); sideNext = 1; say(L"Pick the file for the other half."); } SetTimer(wnd, T_IDLE, 1000, 0); break;
    case C_SIDEOPEN: target_path(p); if (is_file(p)) open_side(0, p); else if (focusAt != AT_TREE && D) open_side(D, 0); else say(L"Pick a file in the Explorer first."); break;
    case C_LEFTHALF: case C_RIGHTHALF: if (E && dRight != (c == C_RIGHTHALF)) activate(E); focus_text(); break;
    case C_GITMENU: case C_DOCKERMENU: case C_REDISMENU: tool_menu(c - C_GITMENU, S(400) < W - S(320) ? S(400) : S(60), S(30)); break;
    case C_APPMENU: app_menu(S(400) < W - S(320) ? S(400) : S(60), S(30)); break;
    case C_PHONES: case C_USBTOOLS: case C_EMULATOR: case C_FLUTTER: case C_STUDIO: phone_button(c); break;
    case C_SYMBOL: open_quick(1, L"@"); break;
    case C_LANG: open_quick(2, L""); break;
    case C_VIEWFILES: if (sideOn && view == V_FILES && focusAt == AT_TREE) sideOn = 0; else { sideOn = 1; view = V_FILES; sideTop = 0; focusAt = AT_TREE; focusField = -1; if (treeAt < 0 && nRows) pick_row(0); else if (treeAt >= 0) pick_row(treeAt); } if (!sideOn) focusAt = AT_TEXT; redraw(); break;
    case C_VIEWSEARCH: if (sideOn && view == V_SEARCH && focusField == FD_SIDE) { sideOn = 0; focus_text(); } else { sideOn = 1; view = V_SEARCH; sideTop = 0; focus_field(FD_SIDE); } break;
    case C_SIDEBAR: sideOn = !sideOn; if (!sideOn && (focusAt == AT_TREE || focusField == FD_SIDE || focusField == FD_SIDEREPL)) focus_text(); redraw(); break;
    case C_PANEL: if (panelOn) { panelOn = 0; if (focusAt == AT_TERM) focusAt = AT_TEXT; redraw(); break; } if (nTerms) { panelOn = 1; focusAt = AT_TERM; focusField = -1; redraw(); break; } /* fall through */
    case C_TERMINAL: case C_NEWTERM: case C_TERMHERE:
        if (c == C_TERMINAL && panelOn && focusAt == AT_TERM) { panelOn = 0; focus_text(); break; }
        if (c == C_TERMINAL && nTerms) { panelOn = 1; focusAt = AT_TERM; focusField = -1; redraw(); break; }
        p[0] = 0; if (c == C_TERMHERE) { target_path(p); if (!is_dir(p)) folder_of(p, p); } else if (*root) lstrcpyW(p, root); else if (D && D->path) folder_of(D->path, p); else GetEnvironmentVariableW(L"USERPROFILE", p, PATHS);
        open_terminal(L"cmd.exe", p, L"cmd", 0); break;
    case C_MINIMAP: mapOn = !mapOn; SetTimer(wnd, T_IDLE, 1000, 0); redraw(); break;
    case C_WRAP: wrapOn = !wrapOn; say(wrapOn ? L"Word wrap is on. Alt+Z turns it off." : L"Word wrap is off"); SetTimer(wnd, T_IDLE, 1000, 0); break;
    case C_BIGGER: zoom(codeSize + 1); break;
    case C_SMALLER: zoom(codeSize - 1); break;
    case C_NORMAL: zoom(14); break;
    case C_NEXTTAB: step_tab(1); break;
    case C_PREVTAB: step_tab(-1); break;
    case C_NEXT: find_step(1); break;
    case C_PREV: find_step(-1); break;
    case C_RUN: run_file(); break;
    case C_STOP: stop_run(); break;
    case C_AGAIN: run_again(); break;
    case C_KEYS: show_keys(); break;
    case C_FEEDBACK: if (fbOn) fb_close(); else fb_open(); break;
    case C_UPDATE: up_go(); break;
    case C_ABOUT: MessageBoxW(wnd, about, L"About Klyntiq", MB_ICONINFORMATION); break;
    case C_UNINSTALL: join(p, exeDir, L"Uninstall.exe"); if (is_file(p)) { shell_open(0, p, 0); break; } join(p, exeDir, L"uninstall.bat"); if (!is_file(p)) say(L"uninstall.bat was not found next to Klyntiq.exe."); else if (MessageBoxW(wnd, L"Remove Klyntiq and its shortcuts?\n\nYour projects, settings and unsaved text stay where they are.", L"Uninstall Klyntiq", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) == IDYES) { shell_open(0, p, 0); PostMessageW(wnd, WM_CLOSE, 0, 0); } break;
    case C_NEWHERE: edit_name(1); break;
    case C_NEWDIR: edit_name(2); break;
    case C_RENAME: edit_name(3); break;
    case C_DELETE: delete_row(); break;
    case C_REFRESH: refreshed(); break;
    case C_COLLAPSE: if (tree) { collapse(tree); list_rows(); pick_row(-1); sideTop = 0; redraw(); } break;
    case C_REVEAL: { WCHAR q[PATHS + 30]; target_path(p); if (*p) { _snwprintf(q, PATHS + 30, L"/select,\"%s\"", p); shell_open(0, L"explorer.exe", q); } break; }
    case C_COPYREL: target_path(p); if (*p) { const WCHAR *q = inside_root(p); to_clip(q, lstrlenW(q)); say(L"Path copied"); } break;
    case C_COPYPATH: target_path(p); if (*p) { to_clip(p, lstrlenW(p)); say(L"Path copied"); } break;
    case C_MORE: { static const int md[] = { C_MDBOLD, C_MDITALIC, C_MDLINK, C_MDTASK, C_MDTABLE, C_FORMAT, 0, C_PREVIEW, C_LANG, 0, C_REVEAL, C_COPYPATH, 0, C_CLOSEOTHERS, C_CLOSEALL, -1 }, m[] = { C_FORMAT, C_COMMENT, C_LANG, 0, C_REVEAL, C_COPYPATH, 0, C_CLOSEOTHERS, C_CLOSEALL, -1 }; i = pop_menu(md_here() ? md : m, W - S(260), S(66)); if (i) { focusAt = AT_TEXT; run_command(i); } break; }
    }
}

#include "preview.c"
static Doc *open_file(const WCHAR *path, int look);
#include "templates.c"
#include "settings.c"
#include "apps.c"
#include "net.c"
#include "feedback.c"
#include "update.c"

/* ---------- keys ---------- */
static void field_changed(int i)
{
    if (i == FD_FIND) find_typed(); else if (i == FD_SIDE) SetTimer(wnd, T_SEARCH, 300, 0); else if (i == FD_QUICK) fill_picks(); else if (i == FD_TREE) check_name(); else if (i == FD_NEWNAME || i == FD_NEWHOME) *newErr = 0; redraw();
}
static void field_insert(Field *f, WCHAR c) { int a = f->a < f->p ? f->a : f->p, b = f->a < f->p ? f->p : f->a; if (f->n - (b - a) > 1000) return; memmove(f->t + a + 1, f->t + b, (f->n - b + 1) * 2); f->t[a] = c; f->n += 1 - (b - a); f->a = f->p = a + 1; }
static void field_erase(Field *f, int a, int b) { memmove(f->t + a, f->t + b, (f->n - b + 1) * 2); f->n -= b - a; f->a = f->p = a; }
static int field_word(Field *f, int p, int dir) { if (dir < 0) { while (p && !is_word(f->t[p - 1])) p--; while (p && is_word(f->t[p - 1])) p--; } else { while (p < f->n && !is_word(f->t[p])) p++; while (p < f->n && is_word(f->t[p])) p++; } return p; }

static int field_key(int vk, int ctrl, int shift, int alt)
{
    int i = focusField, p; Field *f = fields + i; show_caret();
    if ((i == FD_NEWNAME || i == FD_NEWHOME) && (vk == VK_ESCAPE || vk == VK_RETURN || vk == VK_TAB || vk == VK_UP || vk == VK_DOWN)) return new_key(vk, i);
    switch (vk) {
    case VK_LEFT: p = !shift && f->a != f->p ? (f->a < f->p ? f->a : f->p) : ctrl ? field_word(f, f->p, -1) : f->p ? f->p - 1 : 0; break;
    case VK_RIGHT: p = !shift && f->a != f->p ? (f->a > f->p ? f->a : f->p) : ctrl ? field_word(f, f->p, 1) : f->p < f->n ? f->p + 1 : f->n; break;
    case VK_HOME: p = 0; break;
    case VK_END: p = f->n; break;
    case VK_DELETE: if (f->a != f->p) field_erase(f, f->a < f->p ? f->a : f->p, f->a < f->p ? f->p : f->a); else if (f->p < f->n) field_erase(f, f->p, f->p + 1); field_changed(i); return 1;
    case VK_ESCAPE: if (i == FD_QUICK) close_quick(); else if (i == FD_TREE) end_name(0); else if (i == FD_FIND || i == FD_REPL) { findOn = 0; nFound = 0; focus_text(); } else focus_text(); return 1;
    case VK_RETURN:
        if (i == FD_FIND) find_step(shift ? -1 : 1); else if (i == FD_REPL) { if (ctrl && alt) replace_all(); else replace_one(); } else if (i == FD_SIDE) start_search(); else if (i == FD_SIDEREPL) replace_files(); else if (i == FD_QUICK) take_pick(pickAt); else end_name(1);
        return 1;
    case VK_TAB: if (i == FD_FIND) { if (replOn) focus_field(FD_REPL); } else if (i == FD_REPL) focus_field(FD_FIND); else if (i == FD_SIDE && sideRepl) focus_field(FD_SIDEREPL); else if (i == FD_SIDEREPL) focus_field(FD_SIDE); return 1;
    case VK_UP: case VK_DOWN: case VK_PRIOR: case VK_NEXT: if (i == FD_QUICK && nPicks) { int by = vk == VK_UP ? -1 : vk == VK_DOWN ? 1 : vk == VK_PRIOR ? -12 : 12; pickAt += by; if (pickAt < 0) pickAt = by == -1 ? nPicks - 1 : 0; if (pickAt >= nPicks) pickAt = by == 1 ? 0 : nPicks - 1; redraw(); } return 1;
    default: return 0;
    }
    f->p = p; if (!shift) f->a = p; redraw(); return 1;
}

static int tree_key(int vk, int ctrl)
{
    Node *n = treeAt >= 0 && treeAt < nRows ? rows[treeAt] : 0; WCHAR p[PATHS]; int i;
    switch (vk) {
    case VK_UP: if (nRows) pick_row(treeAt > 0 ? treeAt - 1 : 0); break;
    case VK_DOWN: if (nRows) pick_row(treeAt + 1 < nRows ? treeAt + 1 : nRows - 1); break;
    case VK_HOME: if (nRows) pick_row(0); break;
    case VK_END: if (nRows) pick_row(nRows - 1); break;
    case VK_RIGHT: if (n && n->dir) { if (!n->open) { if (!n->read) read_dir(n); n->open = 1; list_rows(); } else if (n->n) pick_row(treeAt + 1); } break;
    case VK_LEFT: if (n && n->dir && n->open) { n->open = 0; list_rows(); } else if (n && n->up && n->up != tree) for (i = 0; i < nRows; i++) if (rows[i] == n->up) { pick_row(i); break; } break;
    case VK_RETURN: case VK_SPACE: if (n && n->dir) { n->open = !n->open; if (n->open && !n->read) read_dir(n); list_rows(); } else if (n && node_path(n, p)) { open_file(p, vk == VK_SPACE); focusAt = vk == VK_SPACE ? AT_TREE : AT_TEXT; } break;
    case VK_F2: edit_name(3); break;
    case VK_DELETE: delete_row(); break;
    case VK_ESCAPE: focus_text(); break;
    default: return 0;
    }
    redraw(); return 1;
}

static int term_key(Term *t, int vk, int ctrl, int shift, int alt)
{
    const char *s = 0; char b[16]; int m = 1 + shift + alt * 2 + ctrl * 4; char end = 0;
    if (ctrl && !alt) { if (vk == 'C' && cmp(t->sa, t->sp)) { run_command(C_COPY); return 1; } if (vk == 'V') { run_command(C_PASTE); return 1; } }
    if (shift && !ctrl && (vk == VK_PRIOR || vk == VK_NEXT)) { t->view = within(t->view + (vk == VK_PRIOR ? t->rows - 1 : 1 - t->rows), 0, t->nOld); redraw(); return 1; }
    switch (vk) {
    case VK_UP: end = 'A'; break; case VK_DOWN: end = 'B'; break; case VK_RIGHT: end = 'C'; break; case VK_LEFT: end = 'D'; break; case VK_HOME: end = 'H'; break; case VK_END: end = 'F'; break;
    case VK_DELETE: s = "\x1b[3~"; break; case VK_INSERT: s = "\x1b[2~"; break; case VK_PRIOR: s = "\x1b[5~"; break; case VK_NEXT: s = "\x1b[6~"; break;
    case VK_F1: s = "\x1bOP"; break; case VK_F2: s = "\x1bOQ"; break; case VK_F3: s = "\x1bOR"; break; case VK_F4: s = "\x1bOS"; break;
    case VK_F6: s = "\x1b[17~"; break; case VK_F7: s = "\x1b[18~"; break; case VK_F8: s = "\x1b[19~"; break; case VK_F9: s = "\x1b[20~"; break; case VK_F10: s = "\x1b[21~"; break; case VK_F12: s = "\x1b[24~"; break;
    case VK_TAB: if (shift) s = "\x1b[Z"; break;
    default: return 0;
    }
    if (end) { if (m > 1) sprintf(b, "\x1b[1;%d%c", m, end); else sprintf(b, "\x1b[%c", end); s = b; }
    if (!s) return 0;
    term_send(t, s, lstrlenA(s)); show_caret(); redraw(); return 1;
}

static int key_down(int vk, int mods)
{
    int ctrl = (mods & CTRL) != 0, shift = (mods & SHIFT) != 0, alt = (mods & ALT) != 0, i, k = afterK ? AFTERK : 0;
    if (vk == VK_CONTROL || vk == VK_SHIFT || vk == VK_MENU || vk == VK_LWIN || vk == VK_RWIN) return 0;
    tipOn = 0;
    if (!k && vk == 'K' && mods == CTRL && focusAt != AT_TERM) { afterK = 1; say(L"Ctrl+K was pressed. Waiting for the second key..."); return 1; }
    if (k) { afterK = 0; noteUntil = 0; for (i = 0; commands[i].id; i++) if (commands[i].vk == vk && commands[i].mods == (mods | AFTERK)) { run_command(commands[i].id); return 1; } say(L"There is no command for those keys."); return 1; }
    if (vk == VK_ESCAPE && drag == DR_ROW) { drag = rowMoving = 0; dropRow = -2; ReleaseCapture(); redraw(); return 1; }
    if (fbOn && !ctrl && !alt) { if (vk == VK_ESCAPE) fb_close(); else if (fbState != FB_SENT) SetFocus(fbEdit[0]); return 1; }
    if (setOn && !ctrl && !alt && vk != VK_F5) return settings_key(vk);
    if (newOn && focusAt != AT_FIELD && !ctrl && !alt) return new_key(vk, FD_NEWHOME);
    if (vk == VK_ESCAPE && quickOn && focusField != FD_QUICK) { close_quick(); return 1; }
    if (sugOn && focusAt == AT_TEXT && !ctrl && !alt) {
        if (vk == VK_UP || vk == VK_DOWN) { sugAt = (sugAt + (vk == VK_UP ? nSug - 1 : 1)) % nSug; redraw(); return 1; }
        if (vk == VK_ESCAPE) { sugOn = 0; redraw(); return 1; } if ((vk == VK_TAB || vk == VK_RETURN) && !shift && !(vk == VK_TAB && !sugAt && !(nStops && stopDoc == D) && snip_here(&i))) { take_suggestion(); return 1; }
    }
    if (focusAt == AT_FIELD && !(ctrl && vk >= '0' && vk <= 'Z') && field_key(vk, ctrl, shift, alt)) return 1;
    if (focusAt == AT_TERM && nTerms && !(mods == CTRL && (vk == VK_TAB || vk == VK_OEM_3)) && vk != VK_F5) { if (term_key(terms[termAt], vk, ctrl, shift, alt)) return 1; if ((mods == CTRL && vk != 'P' && vk != 'J' && vk != 'B' && vk != VK_TAB && vk != VK_OEM_3 && vk != VK_OEM_PLUS && vk != VK_OEM_MINUS) || !mods || mods == SHIFT) return 0; }
    if (mods == CTRL && (vk == 'B' || vk == 'I') && focusAt == AT_TEXT && md_here()) { run_command(vk == 'B' ? C_MDBOLD : C_MDITALIC); return 1; }
    if (alt && !ctrl && !shift && vk >= 'A' && vk <= 'Z') for (i = 0; i < 8; i++) if (menuNames[i][0] == vk) { open_menu(i); return 1; }
    for (i = 0; commands[i].id; i++) if (commands[i].vk == vk && commands[i].mods == mods && !(focusAt == AT_TREE && vk == VK_DELETE)) {
        if ((focusAt == AT_FIELD || focusAt == AT_TREE) && ((commands[i].id == C_UNDO && focusAt == AT_FIELD) || commands[i].id == C_REDO || commands[i].id == C_COMMENT || commands[i].id == C_ADDNEXT || commands[i].id == C_PICKLINE || commands[i].id == C_BELOW || commands[i].id == C_ABOVE)) return 1;
        if (focusAt == AT_TREE && commands[i].id == C_ALL) return 1;
        run_command(commands[i].id); return 1;
    }
    if (focusAt == AT_TREE && !alt) return tree_key(vk, ctrl);
    if (focusAt != AT_TEXT || !D || alt) return 0;
    switch (vk) {
    case VK_LEFT: case VK_RIGHT: case VK_HOME: case VK_END: go(vk, ctrl, shift); return 1;
    case VK_UP: case VK_DOWN: if (ctrl) { D->ty += vk == VK_UP ? -lh : lh; glide(); } else go(vk, 0, shift); return 1;
    case VK_PRIOR: case VK_NEXT: go(vk, 0, shift); return 1;
    case VK_BACK: erase(0, ctrl); return 1;
    case VK_DELETE: erase(1, ctrl); return 1;
    case VK_RETURN: press_enter(); return 1;
    case VK_TAB: press_tab(shift); return 1;
    case VK_ESCAPE: if (D->nCur > 1) { one_cur(D, D->cur[0].a, D->cur[0].p); redraw(); } else if (has_sel(D->cur)) { D->cur[0].a = D->cur[0].p; redraw(); } else if (findOn) { findOn = nFound = 0; redraw(); } else if (nStops) nStops = 0; else if (dfOld) { diff_end(); redraw(); } return 1;
    }
    return 0;
}

static void char_typed(WCHAR c)
{
    if (fbOn || setOn || (newOn && focusAt != AT_FIELD)) return;
    if (focusAt == AT_FIELD && focusField >= 0) {
        Field *f = fields + focusField; int i = focusField; show_caret();
        if (c == 8) { if (f->a != f->p) field_erase(f, f->a < f->p ? f->a : f->p, f->a < f->p ? f->p : f->a); else if (f->p) field_erase(f, f->p - (f->p > 1 && is_low(f->t[f->p - 1]) ? 2 : 1), f->p); field_changed(i); }
        else if (c == 127) { if (f->p) field_erase(f, field_word(f, f->p, -1), f->p); field_changed(i); } else if (c >= ' ') { field_insert(f, c); field_changed(i); }
        return;
    }
    if (focusAt == AT_TERM && nTerms) { if (c == 8) c = 127; else if (c == 127) c = 8; if (c >= 0xD800 && c < 0xDC00) { high = c; return; } if (is_low(c) && high) { WCHAR two[2]; two[0] = high; two[1] = c; high = 0; term_send_w(terms[termAt], two, 2); } else term_send_w(terms[termAt], &c, 1); show_caret(); redraw(); return; }
    if (focusAt == AT_TREE && c > ' ' && c != 127 && nRows) { seek_row(c); return; }
    if (focusAt != AT_TEXT || !D || c < ' ' || c == 127) return;
    if (c >= 0xD800 && c < 0xDC00) { high = c; return; }
    if (is_low(c)) { WCHAR two[2]; if (!high) return; two[0] = high; two[1] = c; high = 0; begin(D, G_TYPE); insert_all(D, two, 2); finish(D); edited(); return; }
    type_char(c);
}

/* ---------- mouse ---------- */
static Zone *zone_at(int x, int y) { int i; for (i = nZones - 1; i >= 0; i--) if (x >= zones[i].r.left && x < zones[i].r.right && y >= zones[i].r.top && y < zones[i].r.bottom) return zones + i; return 0; }
static Pos text_at(int x, int y)
{
    if (y - ed.top + D->sy < 0) return pos(0, 0); return at_row(D, (int)((y - ed.top + D->sy) / lh), x - ed.left + (int)D->sx);
}
static Pos term_at(Term *t, int x, int y) { return pos(t->nOld - t->view + within((y - termR.top) / lh, 0, t->rows - 1) + t->dropped, within((x - termR.left + cw / 2) / cw, 0, t->cols)); }
static int field_at(Field *f, int x) { int i, best = 0, d = 99999; for (i = 0; i <= f->n; i++) { int q = f->x - f->off + width(F_UI, f->t, i) - x; if (q < 0) q = -q; if (q < d) { d = q; best = i; } } return best; }

static void drag_to(int x, int y)
{
    int h = ed.bottom - ed.top; double total;
    switch (drag) {
    case DR_TEXT: {
        Pos p = text_at(x, y), a = p, b = p; Cur *c = D->cur + D->nCur - 1;
        if (dragUnit == 2) word_at(D, p, &a, &b); if (dragUnit == 3) { a = pos(p.l, 0); b = p.l + 1 < D->nL ? pos(p.l + 1, 0) : pos(p.l, D->L[p.l].n); }
        if (dragUnit > 1) { if (cmp(a, dragA) < 0) { c->a = dragB; c->p = a; } else { c->a = dragA; c->p = b; } } else c->p = p; c->want = -1;
        if (y < ed.top) D->ty -= lh + (ed.top - y) / 2; else if (y > ed.bottom) D->ty += lh + (y - ed.bottom) / 2; if (x < ed.left) D->tx -= 2 * cw; else if (x > ed.right) D->tx += 2 * cw; limit_scroll(); jump(); show_caret(); break; }
    case DR_ROW: drag_row(x, y); break;
    case DR_SPLIT: sideW = within(x - S(48), S(150), W - S(300) > S(150) ? W - S(300) : S(150)); redraw(); break;
    case DR_HALF: if (halfW) halfAt = within(MulDiv(x - halfX, 1000, halfW), 100, 900); redraw(); break;
    case DR_PV: pvW = within(W - x, S(260), W - S(240)); redraw(); break;
    case DR_PANEL: panelH = within(H - S(22) - y, S(80), H - S(200) > S(80) ? H - S(200) : S(80)); redraw(); break;
    case DR_VBAR: { int rowsN = rows_all(D), bh = MulDiv(h, h, (rowsN - 1) * lh + h); if (bh < S(20)) bh = S(20); total = (rowsN - 1) * (double)lh; if (h > bh) D->ty = (y - ed.top - dragGrab) * total / (h - bh); limit_scroll(); jump(); break; }
    case DR_HBAR: { int w = ed.right - ed.left; D->tx = (x - ed.left - dragGrab) * (double)(D->wide + 4 * cw) / (w ? w : 1); limit_scroll(); jump(); break; }
    case DR_MAP: { int per = S(2), vis = h / per; if (D->nL > vis) { int reach = vis - h / lh; D->ty = (double)(y - ed.top - dragGrab) / per / (reach > 0 ? reach : 1) * (D->nL - 1) * lh; } else D->ty = ((y - ed.top - dragGrab) / per) * (double)lh; if (laid(D)) D->ty = line_row(D, within((int)(D->ty / lh), 0, D->nL - 1)) * (double)lh; limit_scroll(); jump(); break; }
    case DR_FIELD: if (focusField >= 0) { fields[focusField].p = field_at(fields + focusField, x); redraw(); } break;
    case DR_TERM: if (nTerms) { Term *t = terms[termAt]; if (y < termR.top) t->view = within(t->view + 1, 0, t->nOld); else if (y > termR.bottom) t->view = within(t->view - 1, 0, t->nOld); t->sp = term_at(t, x, y); redraw(); } break;
    case DR_TAB: { int i, tx = tabBar.left - tabX, at = doc_index(D); for (i = 0; i < nDocs; i++) { int w = tab_w(docs[i]); if (i != at && x >= tx && x < tx + w && (i > at ? x > tx + w - tab_w(D) : x < tx + tab_w(D))) { Doc *d = D; memmove(docs + at, docs + at + 1, (nDocs - at - 1) * sizeof *docs); memmove(docs + i + 1, docs + i, (nDocs - 1 - i) * sizeof *docs); docs[i] = d; redraw(); break; } tx += w; } break; }
    case DR_SBAR: { int row = S(22), sh = sideList.bottom - sideList.top, vis = sh / row; if (sideRows > vis) { int bh = sh * vis / sideRows; if (bh < S(20)) bh = S(20); sideTop = within(MulDiv(y - sideList.top - dragGrab, sideRows - vis, sh - bh > 0 ? sh - bh : 1), 0, sideRows - vis); redraw(); } break; }
    case DR_TBAR: if (nTerms) { Term *t = terms[termAt]; int th = termR.bottom - termR.top; t->view = within(t->nOld - MulDiv(y - termR.top - dragGrab, t->nOld, th - dragUnit > 0 ? th - dragUnit : 1), 0, t->nOld); redraw(); } break;
    }
}
static void start_drag(int what) { drag = what; SetCapture(wnd); if (what == DR_TEXT || what == DR_TERM) SetTimer(wnd, T_DRAG, 40, 0); }

static void click(int x, int y, int mods)
{
    Zone *q = zone_at(x, y), z; DWORD now = GetTickCount(); WCHAR p[PATHS]; int near1 = abs(x - clickPos.x) < 4 && abs(y - clickPos.y) < 4; Pos t;
    clicks = near1 && now - clickAt < GetDoubleClickTime() ? clicks % 3 + 1 : 1; clickAt = now; clickPos.x = x; clickPos.y = y; tipOn = 0; if (!q) return; z = *q;
    if (z.id == Z_OTHER) { activate(E); focus_text(); UpdateWindow(wnd); if (!(q = zone_at(x, y)) || q->id == Z_OTHER) return; z = *q; }
    if (treeEdit && !(z.id == Z_FIELD && z.arg == FD_TREE)) {      /* the name is kept; what was clicked may have a new place in the list */
        Doc *d = z.id == Z_TAB || z.id == Z_TABX ? docs[z.arg] : 0; *p = 0; if (z.id == Z_ROW && z.arg < nRows) node_path(rows[z.arg], p);
        leave_name(); if (d) z.arg = doc_index(d); if (*p) z.arg = find_row(p); if (z.arg < 0) return;
    }
    if (quickOn && !(z.id == Z_QUICK || (z.id == Z_FIELD && z.arg == FD_QUICK) || (z.id == Z_DEAD && z.arg == 4))) { close_quick(); if (z.id != Z_TEXT && z.id != Z_STAT && z.id != Z_CMD) return; }
    if (z.id != Z_SUGGEST) sugOn = 0;
    switch (z.id) {
    case Z_MENU: if (z.arg == 8) more_menus(); else open_menu(z.arg); break;
    case Z_MIN: ShowWindow(wnd, SW_MINIMIZE); break;
    case Z_MAX: ShowWindow(wnd, IsZoomed(wnd) ? SW_RESTORE : SW_MAXIMIZE); break;
    case Z_CLOSE: PostMessageW(wnd, WM_CLOSE, 0, 0); break;
    case Z_CMD: if ((z.arg == C_STOPSERVE || z.arg == C_STOP) && now - srvSince < 800) break;      /* the second click of a double-click on Start */
        if (z.arg == C_SERVE && D) focusAt = AT_TEXT; if (z.arg == C_RUN || z.arg == C_VIEWFILES) focusAt = focusAt == AT_TREE ? AT_TREE : AT_TEXT; if (z.arg == C_VIEWFILES && sideOn && view == V_FILES) { sideOn = 0; redraw(); } else if (z.arg == C_VIEWSEARCH && sideOn && view == V_SEARCH) { sideOn = 0; focus_text(); } else run_command(z.arg); break;
    case Z_ROOT: if (tree) { tree->open = !tree->open; list_rows(); } focusAt = AT_TREE; focusField = -1; redraw(); break;
    case Z_ROW: if (z.arg >= nRows) break; pick_row(z.arg); focusAt = AT_TREE; focusField = -1; rowMoving = 0; dropRow = -2; start_drag(DR_ROW); redraw(); break;     /* it opens when the button goes up */
    case Z_SET: settings_click(z.arg); break;
    case Z_SIDELIST: if (view == V_FILES) { pick_row(-1); focusAt = AT_TREE; focusField = -1; if (clicks == 2) edit_name(1); redraw(); } break;
    case Z_SPLIT: start_drag(DR_SPLIT); break;
    case Z_PSPLIT: start_drag(DR_PANEL); break;
    case Z_PVSPLIT: start_drag(DR_PV); break;
    case Z_HALF: start_drag(DR_HALF); break;
    case Z_HALFX: if (!E) break; if (!z.arg) activate(E); E = 0; focus_text(); SetTimer(wnd, T_IDLE, 1000, 0); break;
    case Z_PV: pv_click(z.arg); break;
    case Z_NEW: new_click(z.arg); break;
    case Z_FEED: fb_click(z.arg); break;
    case Z_TAB: activate(docs[z.arg]); if (clicks == 2 && preview == D) preview = 0; focus_text(); start_drag(DR_TAB); break;
    case Z_TABX: close_doc(docs[z.arg]); break;
    case Z_TABS: if (clicks == 2) new_doc(); break;
    case Z_FOLD: focus_text(); fold_line(D, z.arg, !(D->L[z.arg].mark & LN_FOLD)); limit_scroll(); redraw(); break;
    case Z_MARK: focus_text(); diff_toggle(z.arg); break;
    case Z_PUTBACK: focus_text(); diff_undo(z.arg); break;
    case Z_GUTTER: t = text_at(ed.left, y); focus_text(); dragUnit = 3; dragA = pos(t.l, 0); dragB = t.l + 1 < D->nL ? pos(t.l + 1, 0) : pos(t.l, D->L[t.l].n); one_cur(D, dragA, dragB); D->groupKind = G_OTHER; start_drag(DR_TEXT); redraw(); break;
    case Z_TEXT:
        t = text_at(x, y); focus_text(); D->groupKind = G_OTHER; dragUnit = clicks; if (mods & CTRL) dragUnit = 2;
        if (mods & ALT) { int i; for (i = 0; i < D->nCur; i++) if (!has_sel(D->cur + i) && !cmp(D->cur[i].p, t) && D->nCur > 1) { D->cur[i] = D->cur[--D->nCur]; redraw(); return; } add_cur(D, t, t); start_drag(DR_TEXT); redraw(); break; }
        if (mods & SHIFT) { Pos a = D->cur[D->nCur - 1].a; one_cur(D, a, t); dragUnit = 1; }
        else { dragA = dragB = t; if (dragUnit == 2) word_at(D, t, &dragA, &dragB); if (dragUnit == 3) { dragA = pos(t.l, 0); dragB = t.l + 1 < D->nL ? pos(t.l + 1, 0) : pos(t.l, D->L[t.l].n); } one_cur(D, dragA, dragB); }
        start_drag(DR_TEXT); redraw(); break;
    case Z_VBAR: { int h = ed.bottom - ed.top, by = z.r.top + (int)((h - z.arg) * (D->sy / ((rows_all(D) - 1) * (double)lh + (rows_all(D) < 2)))); dragGrab = y >= by && y < by + z.arg ? y - by : z.arg / 2; start_drag(DR_VBAR); drag_to(x, y); break; }
    case Z_HBAR: { int w = ed.right - ed.left, bx = z.r.left + (int)(D->sx * w / (D->wide + 4 * cw)); dragGrab = x >= bx && x < bx + z.arg ? x - bx : z.arg / 2; start_drag(DR_HBAR); drag_to(x, y); break; }
    case Z_MAP: { int per = S(2), top = z.r.top + (line_at(D, (int)(D->sy / lh)) - z.arg) * per, sh = (ed.bottom - ed.top) / lh * per; if (y >= top && y < top + sh) { dragGrab = y - top; start_drag(DR_MAP); } else { D->ty = line_row(D, within(z.arg + (y - z.r.top) / per, 0, D->nL - 1)) * (double)lh - (ed.bottom - ed.top) / 2; glide(); } break; }
    case Z_FIELD: { Field *f = fields + z.arg; focusAt = AT_FIELD; focusField = z.arg; f->p = f->a = field_at(f, x); if (clicks == 2) { f->a = 0; f->p = f->n; } else start_drag(DR_FIELD); show_caret(); redraw(); break; }
    case Z_QUICK: take_pick(z.arg); break;
    case Z_STAT: if (z.arg == 6) { stop_server(); break; } if (z.arg == 7) { tool_menu(TL_GIT, S(4), H - S(22)); break; } if (!D) break; if (z.arg == 0) open_quick(2, L""); else if (z.arg == 1) { int i; D->eol = D->eol == LF ? CRLF : LF; for (i = 0; i < D->nL - 1; i++) D->L[i].eol = D->eol; if (D->savedAt == D->at) D->savedAt = -1; D->ver++; say(L"Line endings changed for the whole file."); SetTimer(wnd, T_IDLE, 1000, 0); } else if (z.arg == 2) open_quick(3, L""); else if (z.arg == 3) open_quick(4, L""); else if (z.arg == 5) run_command(C_AUTOSAVE); else if (z.arg == 8) run_command(C_PROBLEMS); else if (z.arg == 9) { diff_end(); redraw(); } else open_quick(1, L":"); break;
    case Z_TERM: if (nTerms) { Term *m = terms[termAt]; focusAt = AT_TERM; focusField = -1; m->sa = m->sp = term_at(m, x, y); if (clicks == 2) { int n; Cell *c = term_line(m, m->sa.l - m->dropped, &n); while (m->sa.c && m->sa.c <= n && c[m->sa.c - 1].c > ' ') m->sa.c--; while (m->sp.c < n && c[m->sp.c].c > ' ') m->sp.c++; } else start_drag(DR_TERM); show_caret(); redraw(); } break;
    case Z_TBAR: { Term *m = terms[termAt]; int th = termR.bottom - termR.top, by = termR.top + MulDiv(th - z.arg, m->nOld - m->view, m->nOld); dragUnit = z.arg; dragGrab = y >= by && y < by + z.arg ? y - by : z.arg / 2; start_drag(DR_TBAR); drag_to(x, y); break; }
    case Z_SBAR: { int sh = sideList.bottom - sideList.top, vis = sh / S(22), bh = sh * vis / (sideRows ? sideRows : 1), by; if (bh < S(20)) bh = S(20); by = sideList.top + MulDiv(sh - bh, sideTop, sideRows - vis > 0 ? sideRows - vis : 1); dragGrab = y >= by && y < by + bh ? y - by : bh / 2; start_drag(DR_SBAR); drag_to(x, y); break; }
    case Z_TERMTAB: termAt = z.arg; focusAt = AT_TERM; focusField = -1; redraw(); break;
    case Z_TERMX: close_term(z.arg); break;
    case Z_TSTOP: if (now - srvSince >= 800) stop_at(z.arg); break;      /* not the second click of a double-click on Run */
    case Z_TAGAIN: if (now - srvSince >= 800) again_at(z.arg); break;
    case Z_GROUP: groups[z.arg]->open = !groups[z.arg]->open; redraw(); break;
    case Z_HIT: { Group *g = groups[z.arg >> 16]; Hit h = g->h[z.arg & 0xFFFF]; Doc *d = 0; int i, n = fields[FD_SIDE].n; for (i = 0; i < nDocs; i++) if (!docs[i]->path && !lstrcmpW(doc_name(docs[i]), g->path)) d = docs[i]; if (d) activate(d); else d = open_file(g->path, clicks == 1); if (d) { focus_text(); go_line(h.line, h.col, n); } break; }
    case Z_SUGGEST: sugAt = z.arg; take_suggestion(); break;
    case Z_RECENT: { WCHAR r[PATHS]; lstrcpynW(r, recent[z.arg], PATHS); if (is_dir(r)) { if (mods & CTRL) new_window(r); else set_root(r); } else say(L"That folder is not there any more."); break; }
    case Z_OPT: if (z.arg == 0) optCase = !optCase; else if (z.arg == 1) optWord = !optWord; else if (z.arg == 3) sideCase = !sideCase; else if (z.arg == 4) sideWord = !sideWord; else sideRepl = !sideRepl; if (z.arg == 3 || z.arg == 4) start_search(); redraw(); break;
    case Z_FEXPAND: replOn = !replOn; redraw(); break;
    case Z_FCLOSE: findOn = nFound = 0; focus_text(); break;
    case Z_FPREV: find_step(-1); break;
    case Z_FNEXT: find_step(1); break;
    case Z_FREPL: replace_one(); break;
    case Z_FALL: replace_all(); break;
    case Z_SREPL: replace_files(); break;
    }
}
static void right_click(int x, int y)
{
    static const int inText[] = { C_CUT, C_COPY, C_PASTE, 0, C_DEFINE, C_DIFF, 0, C_RUN, C_SERVE, 0, C_COMMENT, C_FORMAT, C_ADDALL, 0, C_PALETTE, -1 }, onRow[] = { C_SIDEOPEN, C_SERVE, C_PREVIEW, 0, C_NEWHERE, C_NEWDIR, 0, C_CUT, C_COPY, C_PASTE, C_DUPLICATE, 0, C_RENAME, C_DELETE, 0, C_COPYPATH, C_COPYREL, C_REVEAL, C_TERMHERE, C_ROWWINDOW, -1 }, noRow[] = { C_SERVE, C_PREVIEW, 0, C_NEWHERE, C_NEWDIR, C_PASTE, 0, C_REVEAL, C_TERMHERE, C_REFRESH, -1 }, onTab[] = { C_CLOSETAB, C_CLOSEOTHERS, C_CLOSEALL, 0, C_SIDEOPEN, C_SERVE, C_REVEAL, C_COPYPATH, -1 }, inTerm[] = { C_COPY, C_PASTE, 0, C_NEWTERM, -1 };
    Zone *q = zone_at(x, y), z; int c = 0; WCHAR path[PATHS]; if (!q || quickOn || setOn || fbOn || (newOn && q->id != Z_FIELD)) return; z = *q; if (z.id == Z_OTHER) { activate(E); focus_text(); UpdateWindow(wnd); if (!(q = zone_at(x, y)) || q->id == Z_OTHER) return; z = *q; } if (treeEdit) { *path = 0; if (z.id == Z_ROW && z.arg < nRows) node_path(rows[z.arg], path); leave_name(); if (*path && (z.arg = find_row(path)) < 0) return; UpdateWindow(wnd); }
    if (z.id == Z_TEXT) { Pos t = text_at(x, y); int i, in = 0; focus_text(); for (i = 0; i < D->nCur; i++) in |= has_sel(D->cur + i) && cmp(t, lo(D->cur + i)) >= 0 && cmp(t, hi(D->cur + i)) <= 0; if (!in) one_cur(D, t, t); redraw(); c = pop_menu(inText, x, y); }
    else if (z.id == Z_ROW || z.id == Z_ROOT || (z.id == Z_SIDELIST && view == V_FILES)) { pick_row(z.id == Z_ROW ? z.arg : -1); focusAt = AT_TREE; focusField = -1; redraw(); UpdateWindow(wnd); c = pop_menu(z.id == Z_ROW ? onRow : noRow, x, y); if (z.id != Z_ROW && c == C_REVEAL) {  shell_open(0, root, 0); return; } if (z.id != Z_ROW && c == C_TERMHERE) c = C_NEWTERM; }
    else if (z.id == Z_TAB || z.id == Z_TABX) { activate(docs[z.arg]); focus_text(); c = pop_menu(onTab, x, y); }
    else if (z.id == Z_TERM) { focusAt = AT_TERM; c = pop_menu(inTerm, x, y); }
    else if (z.id == Z_FIELD) { static const int m[] = { C_CUT, C_COPY, C_PASTE, C_ALL, -1 }; focusAt = AT_FIELD; focusField = z.arg; redraw(); c = pop_menu(m, x, y); }
    if (c) run_command(c);
}
static void wheel(int x, int y, int d, int mods, int sideways)
{
    static int rest; Zone *z = zone_at(x, y); int id = z ? z->id : 0, lines = 3, n; SystemParametersInfoW(SPI_GETWHEELSCROLLLINES, 0, &lines, 0); if (lines < 1 || lines > 30) lines = 3;
    if (fbOn) return;
    if (newOn) { newTop -= d * S(60) / 120; redraw(); return; }
    if (setOn) { setTop -= setSection == S_KEYS ? d / 40 : d / 120; redraw(); return; }
    if (mods & CTRL) { zoom(codeSize + (d > 0 ? 1 : -1)); return; }
    rest += d; n = rest / 40; rest -= n * 40; n = n * lines / 3; tipOn = 0;
    if (id == Z_QUICK || (quickOn && id == Z_DEAD)) { pickAt = within(pickAt - n, 0, nPicks - 1); redraw(); return; }
    if (id == Z_SUGGEST) { sugAt = within(sugAt - n, 0, nSug - 1); redraw(); return; }
    if (id == Z_TAB || id == Z_TABX || id == Z_TABS) { tabX -= n * S(30); if (tabX < 0) tabX = 0; redraw(); return; }
    if (x >= S(48) && sideOn && x < sideList.right) { sideTop -= n; if (sideTop < 0) sideTop = 0; redraw(); return; }
    if (id == Z_TERM || id == Z_TBAR) { if (nTerms) { Term *t = terms[termAt]; t->view = within(t->view + n, 0, t->nOld); redraw(); } return; }
    if (!D) { welTop -= n * S(20); redraw(); return; }
    if (id == Z_OTHER) flip(); if (y < ed.top || y > ed.bottom) { if (id == Z_OTHER) flip(); return; }
    if (sideways || (mods & SHIFT)) D->tx += (sideways ? 1 : -1) * n * 3 * cw; else D->ty -= n * lh; glide(); if (id == Z_OTHER) flip();
}

/* ---------- session: what was open comes back, unsaved text included ---------- */
static void save_session(void)
{
    WCHAR *s = 0, p[PATHS], tmp[PATHS]; int n = 0, cap = 0, i, x, keep = 0; WINDOWPLACEMENT w;
    w.length = sizeof w; GetWindowPlacement(wnd, &w); s = grow(s, 600, &cap, 2); s[n++] = 0xFEFF;
    n += _snwprintf(s + n, 500, L"W %d %d %d %d %d %d %d %d %d %d\n", w.rcNormalPosition.left, w.rcNormalPosition.top, w.rcNormalPosition.right, w.rcNormalPosition.bottom, w.showCmd == SW_SHOWMAXIMIZED || (w.flags & WPF_RESTORETOMAXIMIZED && w.showCmd == SW_SHOWMINIMIZED), sideOn, MulDiv(sideW, 96, dpi), MulDiv(panelH, 96, dpi), mapOn, codeSize);
    n += _snwprintf(s + n, 90, L"S %d %d %d %d %d %d %d %d %d %d %d\n", autoSave, sugAuto, askDelete, liveOn, portWanted, newTab, pvDev, pvW, wrapOn, !chkOn, fmtOn);      /* !chkOn: it is on when an older version wrote this */
    n += _snwprintf(s + n, 60, L"U %d %d %s\n", upAuto, upHour, upWas);
    for (i = nRecent - 1; i >= 0; i--) { s = grow(s, n + PATHS + 10, &cap, 2); n += _snwprintf(s + n, PATHS + 9, L"C %s\n", recent[i]); }
    s = grow(s, n + PATHS + 10, &cap, 2); n += _snwprintf(s + n, PATHS + 9, L"R %s\n", root); if (*newHome) { s = grow(s, n + PATHS + 10, &cap, 2); n += _snwprintf(s + n, PATHS + 9, L"N %s\n", newHome); }
    for (i = 0; i < nDocs; i++) {
        Doc *d = docs[i]; int saved = dirty(d) || !d->path; if (d->title) continue; keep |= dirty(d);
        if (saved && d->backedUp != d->ver) {
            int len, lossy, enc = d->enc; BYTE *b; WCHAR q[PATHS]; if (!d->backupId) { d->backupId = nextBackup++; }
            d->enc = UTF8BOM; b = encode(d, &len, &lossy); d->enc = enc; backup_name(d->backupId, p); lstrcpyW(q, p); lstrcatW(q, L"~"); if (put_file(q, b, len) && MoveFileExW(q, p, MOVEFILE_REPLACE_EXISTING)) d->backedUp = d->ver; free(b);
        }
        x = saved ? d->backupId : 0; if (saved && !x && !d->path) continue;
        s = grow(s, n + PATHS + 200, &cap, 2); n += _snwprintf(s + n, PATHS + 199, L"T %d %d %d %d %d %d %d %d %d %u %u %d %d %s\n", d == D ? 1 : d == E ? 2 : 0, x, d->lang, d->enc, d->eol, d->untitled, d->cur[0].p.l, d->cur[0].p.c, d->sy < 0 ? (int)(-1 - d->sy) : line_at(d, (int)(d->sy / lh)), d->stamp.dwHighDateTime, d->stamp.dwLowDateTime, d->tab, d->spaces, d->path ? d->path : L"");
    }
    if (E) { s = grow(s, n + 60, &cap, 2); n += _snwprintf(s + n, 59, L"Y %d %d\n", halfAt, dRight); }
    if (parting && !keep) { s = grow(s, n + 10, &cap, 2); n += _snwprintf(s + n, 9, L"X \n"); }      /* closed by hand while other windows stay open: it does not come back, unless it has unsaved text */
    session_file(slot, p); lstrcpyW(tmp, p); lstrcatW(tmp, L"~"); if (put_file(tmp, (BYTE *)s, n * 2) && MoveFileExW(tmp, p, MOVEFILE_REPLACE_EXISTING)) share_settings(); free(s);
}
static int num(WCHAR **s) { return (int)wcstoul(*s, s, 10); }
static int snum(WCHAR **s) { return (int)wcstol(*s, s, 10); }
static void load_session(int k, int how, RECT *r, int *max, WCHAR *folder)      /* how: 0 all, 1 a new window with the looks of window k, 2 only the settings that all windows share */
{
    WCHAR p[PATHS], *t, *s, *e; int n, enc, len; BYTE *b; Doc *on = 0;
    session_file(k, p); if (!(b = read_file(p, &n, 0))) return; t = decode(b, n, &enc, &len); free(b); t[len] = 0;
    for (s = t; *s; s = e) {
        WCHAR *a = s + 2; for (e = s; *e && *e != '\n'; e++) ; if (*e) *e++ = 0; if (!*s || !s[1]) continue;
        if (how && (*s == 'R' || *s == 'T' || *s == 'Y')) continue;
        if (how == 2 && *s == 'W') { for (n = 0; n < 8; n++) snum(&a); mapOn = snum(&a); codeSize = within(snum(&a), 8, 40); }
        else if (*s == 'W') { r->left = snum(&a); r->top = snum(&a); r->right = snum(&a); r->bottom = snum(&a); *max = snum(&a); sideOn = snum(&a); sideW = S(snum(&a)); panelH = S(snum(&a)); mapOn = snum(&a); codeSize = within(snum(&a), 8, 40); }
        else if (*s == 'S') { autoSave = snum(&a); sugAuto = snum(&a); askDelete = snum(&a); liveOn = snum(&a); portWanted = within(snum(&a), 1024, 65000); newTab = within(snum(&a), 1, 8); { int v = snum(&a), pw = snum(&a); wrapOn = snum(&a) == 1; chkOn = snum(&a) != 1; fmtOn = snum(&a) == 1; if (how == 2) continue; pvDev = within(v, 0, 2); pvW = within(pw, 0, 5000); } }
        else if (*s == 'Y') { halfAt = within(snum(&a), 100, 900); dRight = snum(&a) == 1; }
        else if (*s == 'U') { upAuto = snum(&a); upHour = snum(&a); if (*a == ' ') a++; lstrcpynW(upWas, a, 20); }
        else if (*s == 'C') add_recent(a); else if (*s == 'R') lstrcpynW(folder, a, PATHS - 300); else if (*s == 'N') lstrcpynW(newHome, a, PATHS - 300);
        else if (*s == 'T') {
            int act = num(&a), back1 = num(&a), lang = num(&a), en = num(&a), eol = num(&a), unt = num(&a), l = num(&a), c = num(&a), top = num(&a); unsigned hi1 = num(&a), lo1 = num(&a); int tab = num(&a), sp = num(&a); Doc *d = 0; if (*a == ' ') a++;
            if (back1) {
                backup_name(back1, p); if ((b = read_file(p, &n, 0))) { WCHAR *w = decode(b, n, &enc, &len); free(b); d = doc_from(w, len); d->path = *a ? dup(a) : 0; d->savedAt = -1; if (!d->path && !len) d->savedAt = 0; d->backupId = back1; d->stamp.dwHighDateTime = hi1; d->stamp.dwLowDateTime = lo1; d->enc = within(en, 0, 4); if (eol == LF || eol == CRLF) d->eol = eol; if (back1 >= nextBackup) nextBackup = back1 + 1; }
            }
            if (!d && *a) d = load(a, 1); if (!d) continue;
            d->lang = within(lang, 0, N_LANGS - 1); if ((!d->lang || d->lang == 22) && lang_of(d->path) >= L_ASAAN) d->lang = lang_of(d->path);      /* .an files were plain text in 1.0 */
            d->untitled = unt; if (tab > 0 && tab < 17) { d->tab = tab; d->spaces = sp; } one_cur(d, pos(l, c), pos(l, c)); d->sy = d->ty = -1 - top; add_doc(d, -1); if (act == 1) on = d; else if (act == 2) E = d;
        }
    }
    free(t); if (how) return; D = on ? on : nDocs ? docs[0] : 0; if (E == D) E = 0;
}

static void open_any(const WCHAR *p) { if (is_dir(p)) set_root(p); else if (is_file(p)) { open_file(p, 0); focus_text(); } else say(L"Not found: %.200s", p); }
static int next_arg(WCHAR **s, WCHAR *out) { WCHAR *p = *s; int n = 0, q = 0; while (*p == ' ') p++; if (!*p) return 0; for (; *p && (q || *p != ' '); p++) if (*p == '"') q = !q; else if (n < PATHS - 1) out[n++] = *p; out[n] = 0; *s = p; return 1; }

/* ---------- window ---------- */
static int mods_now(void) { return (GetKeyState(VK_CONTROL) < 0 ? CTRL : 0) | (GetKeyState(VK_SHIFT) < 0 ? SHIFT : 0) | (GetKeyState(VK_MENU) < 0 ? ALT : 0); }
static void ime_place(void)
{
    static HANDLE (WINAPI *get)(HWND); static BOOL (WINAPI *set)(HANDLE, void *); static BOOL (WINAPI *rel)(HWND, HANDLE); struct { DWORD style; POINT p; RECT r; } f; HANDLE h;
    if (!get) { get = from_dll(L"imm32.dll", "ImmGetContext"); set = from_dll(L"imm32.dll", "ImmSetCompositionWindow"); rel = from_dll(L"imm32.dll", "ImmReleaseContext"); }
    if (!get || !set || !rel || !nCars || !(h = get(wnd))) return; memset(&f, 0, sizeof f); f.style = 2; f.p.x = cars[0].left; f.p.y = cars[0].top; set(h, &f); rel(wnd, h);
}

static int pointer_for(int id, int arg)        /* 0 arrow, 1 text, 2 hand, 3 left-right, 4 up-down */
{
    switch (id) {
    case Z_TEXT: case Z_FIELD: case Z_TERM: case Z_OTHER: return 1;
    case Z_SPLIT: case Z_PVSPLIT: case Z_HALF: return 3; case Z_PSPLIT: return 4;
    case Z_SET: return arg < 200 && settings[arg].kind == K_STEP ? 0 : 2;
    case Z_NONE: case Z_DEAD: case Z_TABS: case Z_SIDELIST: case Z_GUTTER: case Z_VBAR: case Z_HBAR: case Z_MAP: case Z_SBAR: case Z_TBAR: return 0;
    } return 2;
}

static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    int x = (short)LOWORD(l), y = (short)HIWORD(l), i; POINT pt;
    switch (m) {
    case WM_NCCALCSIZE: if (w) { NCCALCSIZE_PARAMS *p = (void *)l; int top = p->rgrc[0].top; DefWindowProcW(h, m, w, l); p->rgrc[0].top = top; if (IsZoomed(h)) p->rgrc[0].top += GetSystemMetrics(SM_CYSIZEFRAME) + GetSystemMetrics(92); return 0; } break;
    case WM_NCHITTEST: {
        LRESULT r = DefWindowProcW(h, m, w, l); Zone *z; if (r != HTCLIENT && r != HTCAPTION && r != HTSYSMENU && r != HTMINBUTTON && r != HTMAXBUTTON && r != HTCLOSE) return r;
        pt.x = x; pt.y = y; ScreenToClient(h, &pt); z = zone_at(pt.x, pt.y);
        if (!IsZoomed(h) && pt.y < S(5)) return pt.x < S(8) ? HTTOPLEFT : pt.x > W - S(8) ? HTTOPRIGHT : HTTOP;
        return pt.y < S(30) && !z ? HTCAPTION : HTCLIENT; }
    case WM_ERASEBKGND: return 1;
    case WM_SETTEXT: { LONG_PTR s = GetWindowLongPtrW(h, GWL_STYLE); LRESULT r; if (!(s & WS_VISIBLE)) break; SetWindowLongPtrW(h, GWL_STYLE, s & ~WS_VISIBLE); r = DefWindowProcW(h, m, w, l); SetWindowLongPtrW(h, GWL_STYLE, s); return r; }      /* Windows would draw its own title bar over ours */
    case WM_SETTINGS: take_settings((int)w); return 1;
    case WM_SIZE: if (w != SIZE_MINIMIZED) { make_back(); redraw(); } return 0;
    case WM_GETMINMAXINFO: ((MINMAXINFO *)l)->ptMinTrackSize.x = S(420); ((MINMAXINFO *)l)->ptMinTrackSize.y = S(320); return 0;
    case WM_DPICHANGED: { RECT *r = (RECT *)l; int old = dpi; dpi = HIWORD(w); sideW = MulDiv(sideW, dpi, old); panelH = MulDiv(panelH, dpi, old); make_fonts(); for (i = 0; i < nDocs; i++) docs[i]->wide = 0; SetWindowPos(h, 0, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE); redraw(); return 0; }
    case WM_PAINT: {
        PAINTSTRUCT p; HDC dc; if (stale) window_title(); dc = BeginPaint(h, &p); if (stale) { render(); if ((D && D->gitH && D->gitVer != D->ver) || (E && E->gitH && E->gitVer != E->ver)) SetTimer(h, T_MARKS, 250, 0); if (!checking && check_wanted(D)) SetTimer(h, T_CHECK, 700, 0); if (pvOn) { static Doc *d; static int v; PostMessageW(h, WM_APP + 21, 0, 0); if (D && (D != d || D->ver != v)) { d = D; v = D->ver; SetTimer(h, T_PV, 250, 0); } } } BitBlt(dc, p.rcPaint.left, p.rcPaint.top, p.rcPaint.right - p.rcPaint.left, p.rcPaint.bottom - p.rcPaint.top, back, p.rcPaint.left, p.rcPaint.top, SRCCOPY);
        if (caretOn && active) { HBRUSH b = CreateSolidBrush(RGB(174,175,173)); for (i = 0; i < nCars; i++) FillRect(dc, cars + i, b); DeleteObject(b); } EndPaint(h, &p); return 0; }
    case WM_ACTIVATE: active = LOWORD(w) != 0; if (active) { check_disk(); show_caret(); } else { KillTimer(h, T_BLINK); caretOn = 0; tipOn = 0; SetTimer(h, T_IDLE, 200, 0); } redraw(); return 0;
    case WM_TIMER:
        switch (w) {
        case T_BLINK: caretOn = !caretOn; for (i = 0; i < nCars; i++) InvalidateRect(h, cars + i, 0); break;
        case T_GLIDE: if (!D) { KillTimer(h, w); break; } { Doc *q = D; int moving = 0; for (i = 0; i < 2 && q; i++, q = E) { double dx = q->tx - q->sx, dy = q->ty - q->sy; if (dx * dx + dy * dy < 1) { q->sx = q->tx; q->sy = q->ty; } else { q->sx += dx * 0.35; q->sy += dy * 0.35; moving = 1; } } if (!moving) KillTimer(h, T_GLIDE); redraw(); UpdateWindow(h); } break;
        case T_IDLE: KillTimer(h, T_IDLE); auto_save(); save_session(); break;
        case T_URL: no_url(); if (pvOn) pv_go(openUrl); if (!timerQuiet) tell_page(); break;
        case T_UPDATE: up_timer(); break;
        case T_GIT: phone_timer(); if (!IsIconic(h)) git_look(); break;
        case T_MARKS: KillTimer(h, T_MARKS); if (D) git_compare(D); if (E) git_compare(E); redraw(); break;
        case T_RUN: run_tick(); break;
        case T_CHECK: KillTimer(h, T_CHECK); check_start(); break;
        case T_PV: KillTimer(h, T_PV); pv_update(); break;
        case T_TREE: KillTimer(h, T_TREE); refreshed(); if (listener && !under(dataDir, root)) { InterlockedIncrement(&liveGen); if (pvOn && GetTickCount() - pvSaved > 2000) pv_reload(); } if (active || testing) check_disk(); break;
        case T_TIP: KillTimer(h, T_TIP); if (hot.tip && !drag) { tipOn = 1; redraw(); } break;
        case T_SEARCH: start_search(); break;
        case T_DRAG: GetCursorPos(&pt); ScreenToClient(h, &pt); if (drag == DR_TEXT && (pt.y < ed.top || pt.y > ed.bottom || pt.x > ed.right) && GetAsyncKeyState(GetSystemMetrics(SM_SWAPBUTTON) ? VK_RBUTTON : VK_LBUTTON) < 0) drag_to(pt.x, pt.y); else if (drag == DR_TERM && (pt.y < termR.top || pt.y > termR.bottom)) drag_to(pt.x, pt.y); else if (!drag) KillTimer(h, T_DRAG); break;
        } return 0;
    case WM_MOUSEMOVE: {
        Zone *z, no; TRACKMOUSEEVENT t; if (x == mouse.x && y == mouse.y) return 0; mouse.x = x; mouse.y = y; t.cbSize = sizeof t; t.dwFlags = TME_LEAVE; t.hwndTrack = h; TrackMouseEvent(&t);
        if (drag) { if (drag != DR_TAB || abs(x - clickPos.x) > 6) drag_to(x, y); return 0; }
        memset(&no, 0, sizeof no); z = zone_at(x, y); if (!z) z = &no;
        if (z->id != hot.id || z->arg != hot.arg || memcmp(&z->r, &hot.r, sizeof(RECT))) { hot = *z; tipOn = 0; if (hot.tip) SetTimer(h, T_TIP, 600, 0); redraw(); } return 0; }
    case WM_MOUSELEAVE: case WM_NCMOUSEMOVE: if (hot.id || tipOn || mouse.x != -1) { memset(&hot, 0, sizeof hot); mouse.x = mouse.y = -1; tipOn = 0; redraw(); } break;
    case WM_SETCURSOR: if (LOWORD(l) == HTCLIENT) { static const int shapes[] = { 32512, 32513, 32649, 32644, 32645 }; Zone *z; GetCursorPos(&pt); ScreenToClient(h, &pt); z = zone_at(pt.x, pt.y); SetCursor(LoadCursorW(0, (WCHAR *)(INT_PTR)shapes[drag == DR_SPLIT || drag == DR_PV || drag == DR_HALF ? 3 : drag == DR_PANEL ? 4 : drag == DR_TEXT || drag == DR_TERM || drag == DR_FIELD ? 1 : drag ? 0 : z ? pointer_for(z->id, z->arg) : 0])); return 1; } break;
    case WM_UPDATE: if (!w) up_checked((Release *)l); else if (w == 1) redraw(); else up_loaded((const WCHAR *)l); return 0;
    case WM_GIT: git_got((GitBase *)l); return 0;
    case WM_CHECK: check_done((Check *)l); return 0;
    case WM_DEFINE: seek_done((Seek *)l); return 0;
    case WM_FORMAT: format_done((Fmt *)l); return 0;
    case WM_PHONES: phone_sizes((Sizes *)l); return 0;
    case WM_WORDS: if (w < N_LANGS) { word_kind((int)w, L"x", 1); if (langs[w].mode == M_HTML) { word_kind(L_PHP, L"x", 1); word_kind(L_JS, L"x", 1); } if (w == L_ASAAN) word_kind(lang_named(L"SQL"), L"x", 1); } return 0;
    case WM_FEEDBACK: if (!w) fb_done((const WCHAR *)l); else if (w == 1) fb_close(); else if (fbOn) fb_layout(); return 0;
    case WM_CTLCOLOREDIT: case WM_CTLCOLORSTATIC: SetTextColor((HDC)w, C_TEXT); SetBkColor((HDC)w, C_INPUT); return (LRESULT)fbBrush;
    case WM_SETFOCUS: if (fbOn && fbState != FB_SENT) SetFocus(fbEdit[0]); return 0;
    case WM_APP + 21: if (setOn || newOn || fbOn) pvHidden = 1; pv_place(); pv_sync(); return 0;
    case WM_MOVE: if (pvCtl) COM(pvCtl, 23, (void *))(pvCtl); break;
    case WM_APP + 20: say(L"This server uses http, not https. Open http://localhost:%d", srvPort); return 0;
    case WM_LBUTTONDOWN: if (stale) UpdateWindow(h); click(x, y, mods_now()); return 0;
    case WM_LBUTTONUP: if (drag == DR_ROW) { drag = 0; ReleaseCapture(); drop_row(); return 0; } if (drag) { int was = drag; drag = 0; KillTimer(h, T_DRAG); ReleaseCapture(); if (was == DR_TEXT && D) tidy(D); if (was == DR_SPLIT || was == DR_PANEL || was == DR_PV || was == DR_HALF || was == DR_TAB) SetTimer(h, T_IDLE, 1000, 0); redraw(); } return 0;
    case WM_CAPTURECHANGED: if (drag == DR_ROW) { rowMoving = 0; dropRow = -2; redraw(); } drag = 0; return 0;
    case WM_MBUTTONDOWN: { Zone *z = zone_at(x, y); if (z && (z->id == Z_TAB || z->id == Z_TABX)) close_doc(docs[z->arg]); return 0; }
    case WM_RBUTTONDOWN: return 0;
    case WM_RBUTTONUP: if (stale) UpdateWindow(h); right_click(x, y); return 0;
    case WM_MOUSEWHEEL: case 0x020E: pt.x = x; pt.y = y; ScreenToClient(h, &pt); wheel(pt.x, pt.y, (short)HIWORD(w), mods_now(), m == 0x020E); return 0;
    case WM_KEYDOWN: case WM_SYSKEYDOWN: if (m == WM_SYSKEYDOWN && (w == VK_F4 || w == VK_SPACE)) break; key_down((int)w, mods_now()); return 0;
    case WM_SYSKEYUP: if (w == VK_MENU) return 0; break;
    case WM_SYSCHAR: return 0;
    case WM_CHAR: if ((mods_now() & (CTRL | ALT)) == CTRL && focusAt != AT_TERM && w != 127) return 0; if (w == 8 && focusAt == AT_TEXT) return 0; char_typed((WCHAR)w); return 0;
    case WM_IME_STARTCOMPOSITION: ime_place(); break;
    case WM_LIST: { List *n = (List *)l; if (n->gen != listGen) { free_list(n); return 0; } { List *old = files; int at = pickAt; files = n; if (quickOn == 1) { fill_picks(); pickAt = at < nPicks ? at : 0; } free_list(old); } return 0; }
    case WM_HITS: { Group *g = (Group *)l; if (g->gen != searchGen) free_group(g); else { add_group(g); redraw(); } return 0; }
    case WM_FOUND: if ((LONG)w == searchGen) { searching = 0; redraw(); } return 0;
    case WM_TREE: SetTimer(h, T_TREE, 300, 0); return 0;
    case WM_OUT: { Chunk *c = (Chunk *)l; Term *t = term_by(c->id); static DWORD last; if (t) { term_out(t, c->b, c->n); if (t->isRun == 2 && site_ready(t)) open_site(t->site, t->site == siteAgain); term_seen(t); redraw(); if (GetTickCount() - last > 60) { last = GetTickCount(); UpdateWindow(h); } } return 0; }
    case WM_ENDED: for (i = 0; i < nTerms; i++) if (terms[i]->id == (int)w) { close_term(i); break; } return 0;
    case WM_DROPFILES: { UINT (WINAPI *q)(HANDLE, UINT, WCHAR *, UINT) = from_dll(L"shell32.dll", "DragQueryFileW"); void (WINAPI *f)(HANDLE) = from_dll(L"shell32.dll", "DragFinish"); WCHAR p[PATHS]; BOOL (WINAPI *where)(HANDLE, POINT *) = from_dll(L"shell32.dll", "DragQueryPoint"); int n = q((HANDLE)w, 0xFFFFFFFF, 0, 0), row = -2; WCHAR dir[PATHS];
        if (where && where((HANDLE)w, &pt) && tree) row = row_under(pt.x, pt.y); if (row > -2) row_folder(row, dir);
        for (i = 0; i < n && i < 50; i++) if (q((HANDLE)w, i, p, PATHS)) { if (row > -2 && is_file(p)) put_into(p, dir, 1); else open_any(p); }      /* a file dropped on the Explorer is copied there */
        f((HANDLE)w); SetForegroundWindow(h); return 0; }
    case WM_MEASUREITEM: if (((MEASUREITEMSTRUCT *)l)->CtlType == 1) { menu_size((MEASUREITEMSTRUCT *)l); return 1; } break;
    case WM_DRAWITEM: if (((DRAWITEMSTRUCT *)l)->CtlType == 1) { menu_line((DRAWITEMSTRUCT *)l); return 1; } break;
    case WM_MENUCHAR: { int k = menu_letter((HMENU)l, LOWORD(w)); return k < 0 ? MAKELONG(0, 1) : MAKELONG(k, 3); }
    case WM_COPYDATA: { COPYDATASTRUCT *c = (COPYDATASTRUCT *)l; const WCHAR *p = c->lpData; if (c->cbData < 2 || p[c->cbData / 2 - 1]) return 0; if (c->dwData == 9) return *root && (is_dir(p) ? !lstrcmpiW(p, root) : under(p, root)) ? 2 : 1;      /* does this path belong to this window? */
        if (IsIconic(h)) ShowWindow(h, SW_RESTORE); SetForegroundWindow(h); if (c->dwData == 7 && *p) open_any(p); return 1; }
    case WM_QUERYENDSESSION: auto_save(); save_session(); return 1;
    case WM_ENDSESSION: if (w) save_session(); return 0;
    case WM_CLOSE: { int unsafe = 0; auto_save(); parting = others_open(); save_session(); for (i = 0; i < nDocs; i++) unsafe |= dirty(docs[i]) && docs[i]->backedUp != docs[i]->ver;
        if (unsafe) for (i = nDocs - 1; i >= 0; i--) if (dirty(docs[i]) && docs[i]->backedUp != docs[i]->ver && !close_doc(docs[i])) { parting = 0; return 0; }       /* the backup could not be written, so ask */
        pv_close(); ShowWindow(h, SW_HIDE); { HANDLE t[8]; int n = 0; while (nTerms) { HANDLE q = end_term(nTerms - 1); if (q) t[n++] = q; } if (n) WaitForMultipleObjects(n, t, 1, 3000); } DestroyWindow(h); return 0; }
    case WM_DESTROY: if (slotLock) { CloseHandle(slotLock); slotLock = 0; } PostQuitMessage(0); return 0;
    }
    if (testing) {
        if (m == WM_APP + 8) return key_down((int)w, (int)l);
        if (m == WM_APP + 9) { run_command((int)w); return 1; }
        if (m == WM_APP + 10) switch (w) { case 0: return D ? D->cur[0].p.l : -1; case 1: return D ? D->cur[0].p.c : -1; case 2: return D ? D->nL : -1; case 3: return nDocs; case 4: return D ? D->nCur : 0; case 5: return D ? dirty(D) : 0; case 6: return nHits; case 7: return searching; case 8: return nFound; case 9: return nRows; case 10: return focusAt; case 11: return D ? D->lang : -1; case 12: return nPicks; case 13: return nTerms; case 14: return (int)(D ? D->sy / lh : 0); case 15: return autoSave; case 16: return treeEdit; case 17: return treeAt; case 18: return setOn; case 19: return D ? D->gone : 0; case 20: return sideTop; case 21: return listener ? srvPort : 0; case 22: return phpTerm ? phpPort : 0; case 23: return setSection; case 25: return pvReady; case 27: return newAt; case 28: return newOn; case 29: return fbOn; case 30: return fbState; case 31: return upState; case 32: return upShare; case 33: return site_port(); case 34: return nOpened; case 35: return slot; case 36: return codeSize; case 37: return nRecent; case 38: return D ? rows_all(D) : 0; case 39: return D ? row_of(D, D->cur[0].p) : 0; case 40: return D ? x_of(D, D->cur[0].p) : 0; case 41: return D ? D->ww : 0; case 43: { int k, a = 0; if (D) for (k = 0; k < D->nL; k++) a = a * 31 + (D->L[k].mark & MARK_ALL); return a; } case 52: return D ? D->nProb : 0; case 53: return D && D->nProb ? D->prob[0].l : -1; case 54: return D && D->nProb ? D->prob[0].c : -1; case 55: return D ? D->nFold : 0; case 56: return dfOld ? nDfB : -1; case 57: return nDefs; case 58: return nStops; case 59: return checking || formatting; case 60: { WCHAR n[PATHS]; BYTE *b; int k, y; if (!D || !join(n, dataDir, L"text.txt")) return 0; k = D->enc; D->enc = UTF8; b = encode(D, &y, &(int){0}); D->enc = k; k = put_file(n, b, y); free(b); return k; } case 61: { FILE *f; WCHAR n[PATHS]; join(n, dataDir, L"note.txt"); if ((f = _wfopen(n, L"wb"))) { fprintf(f, "%S", note); for (i = 0; D && i < D->nProb; i++) fprintf(f, "\n%d:%d:%d %S", D->prob[i].l + 1, D->prob[i].c + 1, D->prob[i].e, D->prob[i].s); fclose(f); } return 1; } case 63: return nTerms ? terms[termAt]->running : -1; case 64: return nTerms && terms[termAt]->timed ? terms[termAt]->how : -1; case 65: return nTerms ? terms[termAt]->code : -1; case 66: return nTerms ? (int)terms[termAt]->took : -1; case 67: return termAt; case 68: { FILE *f; WCHAR n[PATHS]; int a, b, c; Term *t; if (!nTerms) return 0; t = terms[termAt]; join(n, dataDir, L"term.txt"); if (!(f = _wfopen(n, L"wb"))) return 0; for (a = 0; a < t->nOld + t->rows; a++) { Cell *r = term_line(t, a, &c); while (c && r[c - 1].c == ' ') c--; for (b = 0; b < c; b++) fputc(r[b].c < 128 ? r[b].c : '?', f); fputc('\n', f); } fclose(f); return 1; } case 62: return D && has_sel(D->cur) ? hi(D->cur).c - lo(D->cur).c : 0; case 44: return D ? D->gitN : 0; case 45: return E != 0; case 46: return dRight; case 47: return E ? line_at(E, (int)(E->sy / lh)) : -1; case 48: return D ? doc_index(D) : -1; case 49: return E ? doc_index(E) : -1; case 50: return MAKELONG(ed.left, ed.right); case 51: return MAKELONG(ed2.left, ed2.right); case 42: { FILE *f; int k; WCHAR n[PATHS]; if (!D) return 0; symDoc = 0; read_symbols(D); join(n, dataDir, L"symbols.txt"); if (!(f = _wfopen(n, L"wb"))) return 0; for (k = 0; k < nSyms; k++) { char b[400]; int c = WideCharToMultiByte(CP_UTF8, 0, syms[k].name, -1, b, 400, 0, 0); if (c > 1) fwrite(b, c - 1, 1, f); fprintf(f, "|%S|%d\n", syms[k].kind, syms[k].line + 1); } fclose(f); return nSyms; } case 26: return MAKELONG(pvArea.right - pvArea.left, pvArea.bottom - pvArea.top); case 24: return pointer_for((int)l & 0xFF, (int)l >> 8); }
        if (m == WM_APP + 13) { tool_start((int)w); return 1; }
        if (m == WM_APP + 14) return tool_exe((int)w, (WCHAR[PATHS + 60]){0});
        if (m == WM_APP + 12) return D && (int)w < D->nL ? D->L[w].mark & (l ? 255 : MARK_ALL) : -1;
        if (m == WM_APP + 11) for (i = nZones - 1; i >= 0; i--) if (zones[i].id == (int)w && zones[i].arg == (int)l) return MAKELONG((zones[i].r.left + zones[i].r.right) / 2, (zones[i].r.top + zones[i].r.bottom) / 2);
    }
    return DefWindowProcW(h, m, w, l);
}

int WINAPI WinMain(HINSTANCE inst, HINSTANCE prev, LPSTR args, int show)
{
    static WCHAR arg[PATHS], first[PATHS], folder[PATHS]; WCHAR *cl = GetCommandLineW(), *cut, *name = winName; WNDCLASSW c; MSG m; RECT r, area; int max = 0, i, wanted = 0, blank = 0, cold; unsigned hash = 7; HMODULE k32 = GetModuleHandleW(L"kernel32.dll"), ux, dwm; UINT (WINAPI *dpiFor)(HWND) = (void *)GetProcAddress(GetModuleHandleW(L"user32.dll"), "GetDpiForWindow");
    pReplaceFile = (ReplaceFile_t)GetProcAddress(k32, "ReplaceFileW"); MakePc = (void *)GetProcAddress(k32, "CreatePseudoConsole"); SizePc = (void *)GetProcAddress(k32, "ResizePseudoConsole"); ClosePc = (void *)GetProcAddress(k32, "ClosePseudoConsole");
    GetModuleFileNameW(0, exeDir, PATHS); if ((cut = wcsrchr(exeDir, '\\'))) *cut = 0; join(dataDir, exeDir, L"data");
    next_arg(&cl, arg);
    while (next_arg(&cl, arg)) { if (!lstrcmpW(arg, L"--data")) { if (next_arg(&cl, arg)) GetFullPathNameW(arg, PATHS - 50, dataDir, &cut); } else if (!lstrcmpW(arg, L"--test")) testing = 1; else if (!lstrcmpW(arg, L"--slot")) { if (next_arg(&cl, arg)) wanted = within((int)wcstol(arg, 0, 10), 1, MAX_WINDOWS); } else if (*arg && !*first) GetFullPathNameW(arg, PATHS, first, &cut); }
    for (i = 0; dataDir[i]; i++) hash = hash * 31 + low(dataDir[i]); _snwprintf(name, 80, L"Klyntiq.%08x", hash);
    i = lstrlenW(first); if (i > 3 && first[i - 1] == '\\') first[i - 1] = 0; cold = !others_open();
    if (wanted) { if (!take_slot(wanted)) return 0; } else { if (!cold && *first && hand_over(first)) return 0; if (!choose_slot(first, &blank)) { MessageBoxW(0, L"Too many Klyntiq windows are open. Close one first.", L"Klyntiq", MB_ICONINFORMATION); return 0; } }
    CreateDirectoryW(dataDir, 0); join(arg, dataDir, L"backup"); CreateDirectoryW(arg, 0);
    if ((ux = LoadLibraryW(L"uxtheme.dll"))) { int (WINAPI *mode)(int) = (void *)GetProcAddress(ux, (char *)135); void (WINAPI *flush)(void) = (void *)GetProcAddress(ux, (char *)136); if (GetProcAddress(k32, "CreatePseudoConsole") && mode && flush) { mode(2); flush(); } }       /* dark menus */
    memset(&c, 0, sizeof c); c.lpfnWndProc = proc; c.hInstance = inst; c.lpszClassName = name; c.hIcon = app_icon(GetSystemMetrics(SM_CXICON)); RegisterClassW(&c);
    wnd = CreateWindowExW(0, name, L"Klyntiq", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, CW_USEDEFAULT, CW_USEDEFAULT, 200, 200, 0, 0, inst, 0); SendMessageW(wnd, WM_SETICON, ICON_SMALL, (LPARAM)app_icon(GetSystemMetrics(SM_CXSMICON)));
    if (dpiFor) dpi = dpiFor(wnd); sideW = S(260); panelH = S(220); SystemParametersInfoW(SPI_GETWORKAREA, 0, &area, 0);
    i = area.right - area.left - S(80); if (i > S(1280)) i = S(1280); r.left = area.left + (area.right - area.left - i) / 2; r.right = r.left + i; i = area.bottom - area.top - S(50); if (i > S(820)) i = S(820); r.top = area.top + (area.bottom - area.top - i) / 2; r.bottom = r.top + i;
    if ((dwm = LoadLibraryW(L"dwmapi.dll"))) { HRESULT (WINAPI *set)(HWND, DWORD, void *, DWORD) = (void *)GetProcAddress(dwm, "DwmSetWindowAttribute"); BOOL on = 1; if (set) { set(wnd, 20, &on, 4); set(wnd, 19, &on, 4); } }
    fields[FD_FIND].hint = L"Find"; fields[FD_REPL].hint = L"Replace"; fields[FD_SIDE].hint = L"Search"; fields[FD_SIDEREPL].hint = L"Replace";
    make_back(); { RECT was = r; FILETIME t; int last = newest_slot(&t); if (blank) { if (last) { load_session(last, 1, &r, &max, folder); if (!cold) { OffsetRect(&r, S(30), S(30)); if (r.bottom > area.bottom + S(60)) OffsetRect(&r, 0, area.top - r.top); } } } else { load_session(slot, 0, &r, &max, folder); if (last && last != slot) load_session(last, 2, 0, 0, 0); } lastSig = settings_sig(); { HMONITOR (WINAPI *mon)(const RECT *, DWORD) = (void *)GetProcAddress(GetModuleHandleW(L"user32.dll"), "MonitorFromRect"); if (r.right - r.left < S(300) || r.bottom - r.top < S(200) || (mon && !mon(&r, 0))) r = was; } } make_fonts();
    for (i = 0; i < nDocs; i++) if (docs[i]->sy < 0) docs[i]->sy = docs[i]->ty = (-1 - docs[i]->sy) * lh;
    SetWindowPos(wnd, 0, r.left, r.top, r.right - r.left, r.bottom - r.top, SWP_NOZORDER | SWP_FRAMECHANGED | SWP_NOACTIVATE);
    if (cold && !max && !*folder && !nRecent && GetEnvironmentVariableW(L"USERPROFILE", arg, PATHS - 50)) { lstrcatW(arg, L"\\Documents\\KlyntiqProjects"); if (is_dir(arg) && !testing) lstrcpyW(folder, arg); }      /* first start: the project folder of the earlier version */
    if (*folder && is_dir(folder)) { int keep = sideOn; set_root(folder); sideOn = keep; }
    if (D) activate(D); if (*first) open_any(first); { void (WINAPI *acc)(HWND, BOOL) = from_dll(L"shell32.dll", "DragAcceptFiles"); if (acc) acc(wnd, 1); }
    ShowWindow(wnd, max ? SW_SHOWMAXIMIZED : show == SW_SHOWMINIMIZED || show == SW_SHOWMINNOACTIVE ? show : SW_SHOWNORMAL); UpdateWindow(wnd); SetProcessWorkingSetSize(GetCurrentProcess(), (SIZE_T)-1, (SIZE_T)-1); SetTimer(wnd, T_UPDATE, testing ? 300 : 4000, 0); SetTimer(wnd, T_GIT, 2000, 0); git_look();
    while (GetMessageW(&m, 0, 0, 0) > 0) {
        if (m.message == WM_KEYDOWN && m.wParam == VK_F5 && m.lParam & 0x40000000) continue;      /* F5 held down starts things only once */
        if (m.hwnd == wnd && (m.message == WM_KEYDOWN || m.message == WM_SYSKEYDOWN) && m.wParam != VK_PROCESSKEY && !(m.message == WM_SYSKEYDOWN && (m.wParam == VK_F4 || m.wParam == VK_SPACE)) && key_down((int)m.wParam, mods_now())) continue;
        if (m.hwnd == wnd && (m.message == WM_KEYDOWN || m.message == WM_SYSKEYDOWN)) { TranslateMessage(&m); if (m.message == WM_SYSKEYDOWN && (m.wParam == VK_F4 || m.wParam == VK_SPACE)) DispatchMessageW(&m); continue; }
        TranslateMessage(&m); DispatchMessageW(&m);
    }
    for (i = 0; fbBusy && i < 400; i++) Sleep(50);      /* the window is gone, feedback on its way is still sent */
    return 0;
}
