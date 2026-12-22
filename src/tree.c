/* The file explorer: new, rename, delete, move, copy, paste and drag. Included by main.c. */

static WCHAR editOld[PATHS], undoFrom[PATHS], undoTo[PATHS], dropDir[PATHS], seek[40]; static int nSeek; static DWORD seekAt;

static void refreshed(void) { WCHAR keep[PATHS]; if (treeEdit) { treeWaiting = 1; return; } lstrcpyW(keep, treePath); refresh_tree(); treeAt = *keep ? find_row(keep) : -1; redraw(); }
static int under(const WCHAR *p, const WCHAR *dir) { int n = lstrlenW(dir); return !_wcsnicmp(p, dir, n) && (!p[n] || p[n] == '\\' || (n && dir[n - 1] == '\\')); }     /* the same, or inside it */
static void show_path(const WCHAR *p) { refresh_tree(); open_to(p); pick_row(find_row(p)); focusAt = AT_TREE; focusField = -1; redraw(); }

static void make_dirs(const WCHAR *dir) { WCHAR up[PATHS]; if (is_dir(dir)) return; folder_of(dir, up); if (lstrlenW(up) < lstrlenW(dir)) make_dirs(up); CreateDirectoryW(dir, 0); }

/* ---------- typing a name right in the tree ---------- */
static const WCHAR *bad_name(const WCHAR *t, int n)       /* what is wrong with one name, or 0 */
{
    static const WCHAR *no[] = { L"con", L"prn", L"aux", L"nul", 0 }; int i, k = 0;
    if (!n) return L"Type a name.";
    if (n > 240) return L"This name is too long.";
    for (i = 0; i < n; i++) if (t[i] < ' ' || wcschr(L"<>:\"/\\|?*", t[i])) return L"A name can't contain  < > : \" / \\ | ? *";
    if (t[n - 1] == ' ' || t[n - 1] == '.') return L"A name can't end with a space or a dot.";
    while (k < n && t[k] != '.') k++;
    for (i = 0; no[i]; i++) if (k == 3 && !_wcsnicmp(t, no[i], 3)) return L"Windows does not allow this name.";
    if (k == 4 && digit(t[3]) && (!_wcsnicmp(t, L"com", 3) || !_wcsnicmp(t, L"lpt", 3))) return L"Windows does not allow this name.";
    return 0;
}
/* The full path for what was typed. A new file may be "folder/name.js". */
static const WCHAR *typed_path(WCHAR *out)
{
    WCHAR t[1024], *s = t, *e; const WCHAR *bad; int n;
    lstrcpynW(t, fields[FD_TREE].t, 1024); while (*s == ' ') s++; n = lstrlenW(s); while (n && s[n - 1] == ' ') s[--n] = 0;
    node_path(editUp, out);
    if (treeEdit == 1) for (e = s; *e; e++) if (*e == '/') *e = '\\';
    for (;;) {
        e = treeEdit == 1 ? wcschr(s, '\\') : 0; if (e) *e = 0;
        if ((bad = bad_name(s, lstrlenW(s)))) return bad;
        if (!join(out, out, s)) return L"This path is too long.";
        if (!e) break;
        if (is_file(out)) return L"A file with that folder name already exists.";
        s = e + 1;
    }
    if (GetFileAttributesW(out) != INVALID_FILE_ATTRIBUTES && !(treeEdit == 2 && !lstrcmpiW(out, editOld))) return is_dir(out) ? L"A folder with this name already exists here." : L"A file with this name already exists here.";
    return 0;
}
static void check_name(void) { WCHAR p[PATHS]; const WCHAR *bad = fields[FD_TREE].n ? typed_path(p) : 0; lstrcpynW(nameErr, bad ? bad : L"", 200); }

static void edit_name(int how)                  /* 1 new file, 2 new folder, 3 rename */
{
    Node *n = treeAt >= 0 && treeAt < nRows ? rows[treeAt] : 0;
    if (!*root) { run_command(how == 2 ? C_OPENDIR : how == 1 ? C_NEW : C_NONE); return; }
    if (!sideOn || view != V_FILES) { sideOn = 1; view = V_FILES; sideTop = 0; }
    *nameErr = 0;
    if (how == 3) {
        const WCHAR *dot; if (!n) { say(L"Pick a file or folder in the Explorer first."); return; }
        pick_row(treeAt); node_path(n, editOld); treeEdit = 2; treeEditRow = treeAt; editUp = n->up; set_field(FD_TREE, n->name); focus_field(FD_TREE);
        dot = n->dir ? 0 : wcsrchr(n->name, '.'); if (dot && dot > n->name) fields[FD_TREE].p = (int)(dot - n->name); return;
    }
    if (n && !n->dir) n = n->up; if (!n) n = tree; if (!n->read) read_dir(n); n->open = 1; tree->open = 1; list_rows(); editUp = n; treeEdit = 1; newIsDir = how == 2; newDepth = n->depth + 1; treeEditRow = 0;
    if (n != tree) { int i; for (i = 0; i < nRows; i++) if (rows[i] == n) treeEditRow = i + 1; }
    if (treeEditRow < sideTop) sideTop = treeEditRow; { int vis = (sideList.bottom - sideList.top) / S(22); if (vis > 2 && treeEditRow >= sideTop + vis) sideTop = treeEditRow - vis + 1; }
    set_field(FD_TREE, L""); fields[FD_TREE].hint = how == 2 ? L"Folder name" : L"File name"; focus_field(FD_TREE);
}

static void renamed(const WCHAR *from, const WCHAR *to)     /* open files follow a rename or a move */
{
    int i, n = lstrlenW(from); WCHAR p[PATHS];
    for (i = 0; i < nDocs; i++) { Doc *d = docs[i]; if (d->path && under(d->path, from) && lstrlenW(to) + lstrlenW(d->path + n) < PATHS) { int l = lang_of(d->path); lstrcpyW(p, to); lstrcatW(p, d->path + n); free(d->path); d->path = dup(p); if (d->lang == l) d->lang = lang_of(p); d->stOk = 0; } }
    for (i = 0; i < nClosed; i++) if (under(closedPaths[i], from) && lstrlenW(to) + lstrlenW(closedPaths[i] + n) < PATHS) { lstrcpyW(p, to); lstrcatW(p, closedPaths[i] + n); lstrcpyW(closedPaths[i], p); }
    SetTimer(wnd, T_IDLE, 1000, 0);
}
static void remember_move(const WCHAR *from, const WCHAR *to) { lstrcpynW(undoFrom, from, PATHS); lstrcpynW(undoTo, to, PATHS); }

static void stop_naming(void)
{
    treeEdit = 0; *nameErr = 0; if (focusAt == AT_FIELD && focusField == FD_TREE) { focusAt = AT_TREE; focusField = -1; }
    if (treeWaiting) { treeWaiting = 0; refreshed(); } redraw();
}
static void end_name(int ok)                    /* when the name is not possible the box stays open and says why */
{
    WCHAR p[PATHS], e[200], up[PATHS]; const WCHAR *bad; int how = treeEdit, isDir = newIsDir, good = 1; HANDLE h;
    if (!how) return;
    if (!ok || !fields[FD_TREE].n) { stop_naming(); return; }
    if ((bad = typed_path(p))) { lstrcpynW(nameErr, bad, 200); redraw(); return; }
    if (how == 2) { if (lstrcmpW(editOld, p)) { good = MoveFileW(editOld, p); if (good) { renamed(editOld, p); remember_move(editOld, p); } } }
    else {
        folder_of(p, up); make_dirs(up);
        if (isDir) good = CreateDirectoryW(p, 0);
        else {
            h = CreateFileW(p, GENERIC_WRITE, 0, 0, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, 0); good = h != INVALID_HANDLE_VALUE;
            if (good) { const char *s = template_for(p); DWORD did; for (; *s; s++) { if (*s == '\n') WriteFile(h, "\r\n", 2, &did, 0); else WriteFile(h, s, 1, &did, 0); } CloseHandle(h); }
        }
    }
    if (!good) { DWORD code = GetLastError(); if (code == ERROR_SHARING_VIOLATION || (code == ERROR_ACCESS_DENIED && how == 2)) lstrcpyW(nameErr, L"Another program is using it. Close that program first."); else { error_text(code, e, 200); lstrcpynW(nameErr, e, 200); } redraw(); return; }
    treeWaiting = 0; stop_naming(); show_path(p);
    if (how == 1 && !isDir) { open_file(p, 0); focus_text(); }
}
/* A click or a command somewhere else keeps a good name and drops a bad one. */
static void leave_name(void) { if (treeEdit) end_name(1); if (treeEdit) end_name(0); }

/* ---------- delete, move and copy, done by Windows itself so its Undo and Recycle Bin work ---------- */
static int shell_op(UINT what, const WCHAR *from, const WCHAR *to, WORD flags)
{
    int (WINAPI *f)(SHOP *) = from_dll(L"shell32.dll", "SHFileOperationW"); SHOP op; WCHAR a[PATHS + 2], b[PATHS + 2]; int r;
    memset(&op, 0, sizeof op); lstrcpynW(a, from, PATHS); a[lstrlenW(a) + 1] = 0; if (to) { lstrcpynW(b, to, PATHS); b[lstrlenW(b) + 1] = 0; op.to = b; }
    op.owner = wnd; op.what = what; op.from = a; op.flags = 0x40 | flags; if (!f) return 0;
    fileBusy++; r = f(&op); fileBusy--; return !r && !op.aborted;
}

static void delete_row(void)
{
    WCHAR p[PATHS], m[700]; int i, n, isDir, lost = 0;
    if (treeAt < 0 || treeAt >= nRows || !node_path(rows[treeAt], p)) return; isDir = rows[treeAt]->dir;
    for (i = 0; i < nDocs; i++) lost += docs[i]->path && dirty(docs[i]) && under(docs[i]->path, p);
    if (askDelete || lost) {
        _snwprintf(m, 700, isDir ? L"Move the folder \"%.200s\" and everything in it to the Recycle Bin?%s" : L"Move \"%.200s\" to the Recycle Bin?%s", leaf(p), lost ? L"\n\nIt has changes that are not saved. They will be lost." : L""); m[699] = 0;
        if (MessageBoxW(wnd, m, L"Klyntiq", MB_OKCANCEL | MB_ICONWARNING) != IDOK) return;
    }
    shell_op(3, p, 0, 0x10 | 0x4000);           /* Windows still asks if it can't go to the Recycle Bin */
    if (is_file(p) || is_dir(p)) { say(L"Could not delete %.200s. Another program may be using it.", leaf(p)); refreshed(); return; }
    for (i = nDocs - 1; i >= 0; i--) if (docs[i]->path && under(docs[i]->path, p)) remove_doc(docs[i]);
    n = treeAt; refresh_tree(); pick_row(n < nRows ? n : nRows - 1); focusAt = AT_TREE; focusField = -1; say(L"Moved %.150s to the Recycle Bin", leaf(p)); redraw();
}

static int copy_name(const WCHAR *dir, const WCHAR *from, WCHAR *out)        /* "a.js" becomes "a copy.js", "a copy 2.js"... */
{
    WCHAR base[PATHS], name[PATHS + 40], ext[PATHS]; WCHAR *dot; int i;
    lstrcpynW(base, leaf(from), PATHS); *ext = 0; if (!is_dir(from) && (dot = wcsrchr(base, '.')) && dot > base) { lstrcpyW(ext, dot); *dot = 0; }
    for (i = 1; i < 1000; i++) { if (i == 1) _snwprintf(name, PATHS + 40, L"%s copy%s", base, ext); else _snwprintf(name, PATHS + 40, L"%s copy %d%s", base, i, ext); if (!join(out, dir, name)) return 0; if (GetFileAttributesW(out) == INVALID_FILE_ATTRIBUTES) return 1; }
    return 0;
}
static int put_into(const WCHAR *from, const WCHAR *dir, int copying)       /* returns whether it is there now */
{
    WCHAR up[PATHS], to[PATHS]; int ok; folder_of(from, up);
    if (!join(to, dir, leaf(from))) { say(L"This path is too long."); return 0; }
    if (GetFileAttributesW(from) == INVALID_FILE_ATTRIBUTES) { say(L"%.200s is not there any more.", leaf(from)); return 0; }
    if (is_dir(from) && under(dir, from) && (lstrcmpiW(up, dir) || !copying)) { say(L"A folder can't be put into itself."); return 0; }
    if (!lstrcmpiW(up, dir)) { if (!copying) return 0; if (!copy_name(dir, from, to)) return 0; ok = shell_op(2, from, to, 0x200) && GetFileAttributesW(to) != INVALID_FILE_ATTRIBUTES; }
    else {
        int there = GetFileAttributesW(to) != INVALID_FILE_ATTRIBUTES; ok = shell_op(copying ? 2 : 1, from, dir, 0);
        if (!copying) { ok = GetFileAttributesW(from) == INVALID_FILE_ATTRIBUTES; if (ok) { renamed(from, to); if (!there) remember_move(from, to); } }
    }
    if (ok) show_path(to); else refreshed();
    if (!fileBusy) check_disk(); return ok;
}
static void row_folder(int i, WCHAR *out) { Node *n = i >= 0 && i < nRows ? rows[i] : tree; if (n && !n->dir) n = n->up; if (n) node_path(n, out); else *out = 0; }
static void duplicate_row(void) { WCHAR p[PATHS], up[PATHS]; if (treeAt < 0 || treeAt >= nRows || !node_path(rows[treeAt], p)) return; folder_of(p, up); if (put_into(p, up, 1)) edit_name(3); }

static void undo_move(void)
{
    if (!*undoTo) { say(L"There is no rename or move to undo."); return; }
    if (GetFileAttributesW(undoFrom) != INVALID_FILE_ATTRIBUTES && lstrcmpiW(undoFrom, undoTo)) { say(L"Can't undo: %.150s exists again.", leaf(undoFrom)); return; }
    if (!MoveFileW(undoTo, undoFrom)) { say(L"Could not undo the rename or move."); return; }
    renamed(undoTo, undoFrom); show_path(undoFrom); say(L"%.120s is back", leaf(undoFrom)); *undoTo = 0;
}

/* ---------- files on the clipboard, in the form Windows Explorer uses ---------- */
static UINT effect_format(void) { static UINT f; if (!f) f = RegisterClipboardFormatW(L"Preferred DropEffect"); return f; }
static void clip_row(int cut)
{
    WCHAR p[PATHS]; int n; HGLOBAL g, e; BYTE *b;
    if (treeAt < 0 || treeAt >= nRows || !node_path(rows[treeAt], p)) return; n = lstrlenW(p);
    g = GlobalAlloc(GMEM_MOVEABLE | GMEM_ZEROINIT, 20 + (n + 2) * 2); e = GlobalAlloc(GMEM_MOVEABLE, 4); if (!g || !e) return;
    b = GlobalLock(g); *(DWORD *)b = 20; *(DWORD *)(b + 16) = 1; memcpy(b + 20, p, n * 2); GlobalUnlock(g); *(DWORD *)GlobalLock(e) = cut ? 2 : 5; GlobalUnlock(e);
    if (!OpenClipboard(wnd)) { GlobalFree(g); GlobalFree(e); say(L"Another program is using the clipboard. Try again."); return; }
    EmptyClipboard(); SetClipboardData(CF_HDROP, g); SetClipboardData(effect_format(), e); CloseClipboard();
    lstrcpyW(cutPath, cut ? p : L""); say(cut ? L"Cut %.150s. Pick a folder and press Ctrl+V." : L"Copied %.150s. Pick a folder and press Ctrl+V.", leaf(p));
}
static void paste_row(void)
{
    WCHAR dir[PATHS], *all = 0, *s; HGLOBAL g; int cut = 0, done = 0;
    row_folder(treeAt, dir); if (!*dir) return;
    if (OpenClipboard(wnd)) {
        if ((g = GetClipboardData(CF_HDROP))) { SIZE_T z = GlobalSize(g); BYTE *b = GlobalLock(g); if (b && *(DWORD *)(b + 16)) { DWORD at = *(DWORD *)b; all = calloc(z + 8, 1); memcpy(all, b + at, z - at); } GlobalUnlock(g); }
        if (all && (g = GetClipboardData(effect_format()))) { cut = *(DWORD *)GlobalLock(g) & 2; GlobalUnlock(g); }
        CloseClipboard();
    }
    if (!all) { say(L"There is no copied file to paste."); return; }
    for (s = all; *s; s += lstrlenW(s) + 1) done += put_into(s, dir, !cut);
    free(all); if (cut && done) { *cutPath = 0; if (OpenClipboard(wnd)) { EmptyClipboard(); CloseClipboard(); } }
    if (done) say(done == 1 ? L"Pasted 1 item" : L"Pasted %d items", done);
}

/* ---------- mouse ---------- */
static void row_clicked(const WCHAR *path, int times)       /* one click opens, two clicks rename */
{
    int i = find_row(path); Node *n; if (i < 0) return; n = rows[i]; pick_row(i);
    if (n->dir) { n->open = !n->open; if (n->open) read_dir(n); list_rows(); focusAt = AT_TREE; }      /* the second click puts the folder back as it was */
    else { Doc *d = open_file(path, times == 1); focusAt = times == 1 || times == 2 || !d ? AT_TREE : AT_TEXT; }
    focusField = -1; if (times == 2 && (i = find_row(path)) >= 0) { pick_row(i); edit_name(3); } redraw();
}
static int row_under(int x, int y) { int i; if (!sideOn || view != V_FILES || x < sideList.left || x >= sideList.right || y < sideList.top - S(22) || y >= sideList.bottom) return -2; i = y < sideList.top ? -1 : sideTop + (y - sideList.top) / S(22); return i < nRows ? i : -1; }
static void drag_row(int x, int y)
{
    int i = row_under(x, y); WCHAR up[PATHS]; if (!rowMoving && abs(x - clickPos.x) < 6 && abs(y - clickPos.y) < 6) return;
    rowMoving = 1; *dropDir = 0; dropRow = -2;
    if (i > -2) { row_folder(i, dropDir); dropRow = find_row(dropDir); folder_of(treePath, up); if (under(dropDir, treePath) || (!lstrcmpiW(dropDir, up) && !(mods_now() & CTRL))) { *dropDir = 0; dropRow = -2; } }
    if (i >= 0 && y < sideList.top + S(12) && sideTop) sideTop--; else if (y > sideList.bottom - S(12) && i > -2) sideTop++;
    SetCursor(LoadCursorW(0, *dropDir ? IDC_ARROW : IDC_NO)); redraw();
}
static void drop_row(void)
{
    WCHAR p[PATHS], dir[PATHS], m[600]; int copying = (mods_now() & CTRL) != 0, moving = rowMoving; rowMoving = 0; dropRow = -2; redraw(); lstrcpyW(p, treePath); lstrcpyW(dir, dropDir);
    if (!moving) { row_clicked(p, clicks); return; }
    if (!*dir) return;
    if (!copying) { _snwprintf(m, 600, L"Move \"%.200s\" to the folder \"%.200s\"?", leaf(p), leaf(dir)); m[599] = 0; if (MessageBoxW(wnd, m, L"Klyntiq", MB_OKCANCEL | MB_ICONQUESTION) != IDOK) return; }
    if (put_into(p, dir, copying)) say(copying ? L"Copied %.150s" : L"Moved %.150s. Ctrl+Z in the Explorer puts it back.", leaf(p));
}

static void seek_row(WCHAR c)                   /* typing letters in the tree jumps to a name */
{
    int i, k; DWORD now = GetTickCount(); if (now - seekAt > 900) nSeek = 0; seekAt = now; if (nSeek < 39) seek[nSeek++] = c;
    for (k = 0; k < nRows; k++) { i = (treeAt + (nSeek == 1) + k + nRows) % nRows; if (lstrlenW(rows[i]->name) >= nSeek && !_wcsnicmp(rows[i]->name, seek, nSeek)) { pick_row(i); redraw(); return; } }
}
