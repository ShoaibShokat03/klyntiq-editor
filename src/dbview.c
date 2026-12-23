/* SQLite databases (.db, .sqlite): shown as tables, only for reading. The reader is winsqlite3.dll, which is part of Windows 10 and 11. */

#define DB_ROWS 200
#define DB_COLS 60
#define DB_WIDE 40
#define SQ(t, args, name) t (*name) args = (void *)GetProcAddress(dll, "sqlite3_" #name)

typedef struct { WCHAR *t; int n, cap; } Out;
static void put(Out *o, const WCHAR *s, int n) { if (n < 0) n = lstrlenW(s); o->t = grow(o->t, o->n + n + 2, &o->cap, 2); memcpy(o->t + o->n, s, n * 2); o->n += n; o->t[o->n] = 0; }
static void put_many(Out *o, WCHAR c, int n) { while (n-- > 0) put(o, &c, 1); }

static int is_database(const WCHAR *path)
{
    char b[16]; DWORD n = 0; HANDLE h = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, 0, OPEN_EXISTING, 0, 0); if (h == INVALID_HANDLE_VALUE) return 0;
    ReadFile(h, b, 16, &n, 0); CloseHandle(h); return n == 16 && !memcmp(b, "SQLite format 3", 16);
}
/* The time of the last change. New rows may still be in the "-wal" file next to the database. */
static int db_stamp(const WCHAR *path, FILETIME *t)
{
    WCHAR p[PATHS + 8]; FILETIME w; if (!disk_stamp(path, t)) return 0; lstrcpyW(p, path); lstrcatW(p, L"-wal"); if (disk_stamp(p, &w) && CompareFileTime(&w, t) > 0) *t = w; return 1;
}

static WCHAR *db_text(const WCHAR *path, int *len, WCHAR *why)      /* 0 and the reason, when it could not be read */
{
    static HMODULE dll; Out o = { 0 }; char u[4 * PATHS], p8[3 * PATHS], *w = u; const char *s; WCHAR q[600], side[PATHS + 12]; void *db = 0, *list = 0, *st; int tables = 0, views = 0, quiet, got; WIN32_FILE_ATTRIBUTE_DATA a;
    if (!dll) dll = LoadLibraryW(L"winsqlite3.dll"); if (!dll) { lstrcpyW(why, L"This Windows has no SQLite reader."); return 0; }
    {
        SQ(int, (const char *, void **, int, const char *), open_v2); SQ(int, (void *), close); SQ(int, (void *, int), busy_timeout); SQ(const WCHAR *, (void *), errmsg16); SQ(int, (void *, const WCHAR *, int, void **, const void **), prepare16_v2); SQ(int, (void *), step); SQ(int, (void *), finalize);
        SQ(int, (void *), column_count); SQ(const WCHAR *, (void *, int), column_name16); SQ(int, (void *, int), column_type); SQ(const WCHAR *, (void *, int), column_text16); SQ(int, (void *, int), column_bytes); SQ(int, (void *, int), column_bytes16);
        if (!open_v2 || !close || !busy_timeout || !errmsg16 || !prepare16_v2 || !step || !finalize || !column_count || !column_name16 || !column_type || !column_text16 || !column_bytes || !column_bytes16) { lstrcpyW(why, L"This Windows has no SQLite reader."); return 0; }
        lstrcpyW(side, path); lstrcatW(side, L"-wal"); quiet = !GetFileAttributesExW(side, GetFileExInfoStandard, &a) || !a.nFileSizeLow; lstrcpyW(side, path); lstrcatW(side, L"-journal"); if (GetFileAttributesExW(side, GetFileExInfoStandard, &a) && a.nFileSizeLow) quiet = 0;
        WideCharToMultiByte(CP_UTF8, 0, path, -1, p8, sizeof p8, 0, 0); w += sprintf(w, *path == '\\' ? "file://" : "file:///");      /* \\server\share becomes file:////server/share */
        for (s = p8; *s; s++) if (*s == '\\') *w++ = '/'; else if ((*s >= 'a' && *s <= 'z') || (*s >= 'A' && *s <= 'Z') || (*s >= '0' && *s <= '9') || strchr(":._-", *s)) *w++ = *s; else w += sprintf(w, "%%%02X", (BYTE)*s);
        strcpy(w, quiet ? "?immutable=1" : "");             /* nobody has it open: then no helper files are made next to it */
        if (open_v2(u, &db, 1 | 0x40, 0)) goto bad; busy_timeout(db, 800);
        put(&o, L"Tables of ", -1); put(&o, leaf(path), -1); put(&o, L". Only for reading: nothing here changes the database.\n", -1);
        if (prepare16_v2(db, L"select name, type from sqlite_master where type in ('table', 'view') and name not like 'sqlite~_%' escape '~' order by type, name", -1, &list, 0)) goto bad;
        while ((got = step(list)) == 100 && tables + views < 200) {
            WCHAR *cell[DB_ROWS + 1][DB_COLS], name[260]; int wide[DB_COLS], right[DB_COLS], rows = 1, cols, i, j, more = 0; const WCHAR *nm = column_text16(list, 0), *ty = column_text16(list, 1), *c;
            lstrcpynW(name, nm ? nm : L"", 260); put(&o, L"\n", 1); put(&o, L"# ", 2); put(&o, name, -1);
            if (ty && *ty == 'v') { views++; put(&o, L"  (view)\n", -1); continue; }
            tables++; lstrcpyW(q, L"select * from \""); i = lstrlenW(q); for (c = name; *c; c++) { q[i++] = *c; if (*c == '"') q[i++] = '"'; } _snwprintf(q + i, 40, L"\" limit %d", DB_ROWS + 1);
            if (prepare16_v2(db, q, -1, &st, 0)) { put(&o, L"  (cannot be shown: ", -1); put(&o, errmsg16(db), -1); put(&o, L")\n", -1); continue; }
            cols = column_count(st); if (cols > DB_COLS) cols = DB_COLS;
            for (j = 0; j < cols; j++) { const WCHAR *h = column_name16(st, j); cell[0][j] = dup_n(h ? h : L"", h && lstrlenW(h) > DB_WIDE ? DB_WIDE : h ? lstrlenW(h) : 0); wide[j] = lstrlenW(cell[0][j]); right[j] = 1; }
            while ((got = step(st)) == 100) {
                if (rows > DB_ROWS) { more = 1; break; }
                for (j = 0; j < cols; j++) {
                    WCHAR t[DB_WIDE + 1]; int k = 0, n, type = column_type(st, j);
                    if (type == 5) lstrcpyW(t, L"NULL"); else if (type == 4) _snwprintf(t, DB_WIDE, L"(%d bytes)", column_bytes(st, j));
                    else { const WCHAR *v = column_text16(st, j); n = v ? column_bytes16(st, j) / 2 : 0; for (; k < n && k < DB_WIDE; k++) t[k] = v[k] < ' ' || v[k] == 0x2028 || v[k] == 0x2029 ? ' ' : v[k]; if (n > DB_WIDE) t[DB_WIDE - 1] = 0x2026; t[k] = 0; }
                    if (type != 1 && type != 2 && type != 5) right[j] = 0; cell[rows][j] = dup(t); if (lstrlenW(t) > wide[j]) wide[j] = lstrlenW(t);
                }
                rows++;
            }
            if (got != 100 && got != 101) { put(&o, L"  (damaged, some rows cannot be read: ", -1); put(&o, errmsg16(db), -1); put(&o, L")", 1); }
            finalize(st);
            _snwprintf(q, 100, more ? L"  (the first %d rows)\n" : rows == 2 ? L"  (%d row)\n" : L"  (%d rows)\n", rows - 1); put(&o, q, -1);
            for (i = 0; i < rows; i++) {
                for (j = 0; j < cols; j++) { int pad = wide[j] - lstrlenW(cell[i][j]), r = right[j] && rows > 1; if (j) put(&o, L" \x2502 ", 3); if (r) put_many(&o, ' ', pad); put(&o, cell[i][j], -1); if (!r && j < cols - 1) put_many(&o, ' ', pad); free(cell[i][j]); }
                put(&o, L"\n", 1); if (!i) { for (j = 0; j < cols; j++) { if (j) put(&o, L"\x2500\x253C\x2500", 3); put_many(&o, 0x2500, wide[j]); } put(&o, L"\n", 1); }
            }
        }
        if (got != 100 && got != 101) { if (!tables && !views) goto bad; put(&o, L"\nMore tables could not be read: ", -1); put(&o, errmsg16(db), -1); put(&o, L"\n", 1); }
        finalize(list); if (!tables && !views) put(&o, L"\nThere are no tables yet.\n", -1); close(db); *len = o.n; return o.t;
bad:    lstrcpynW(why, db ? errmsg16(db) : L"It could not be opened.", 200); if (list) finalize(list); if (db) close(db); free(o.t); return 0;
    }
}
