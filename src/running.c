/* Running programs in the terminal: how long they take, stopping one without losing what it printed, and starting it again. Included by main.c.
   The shell writes down how the program of Run has ended, in a small file in data\tmp. For a command you type, the prompt that comes back tells it. */

static void begin_run(Term *t) { t->running = 1; t->timed = 1; t->how = t->code = 0; t->stopAt = t->endAt = t->brk = 0; t->since = GetTickCount(); GetSystemTimeAsFileTime(&t->born); SetTimer(wnd, T_RUN, 250, 0); redraw(); }
static void type_last(Term *t) { WCHAR *s = malloc((lstrlenW(t->last) + 2) * 2); int n; lstrcpyW(s, t->last); n = lstrlenW(s); s[n++] = '\r'; term_send_w(t, s, n); free(s); }
static void end_run(Term *t, DWORD at)
{
    t->running = 0; t->took = at - t->since; t->how = t->stopAt || t->brk || t->code == (int)0xC000013A ? 2 : t->code ? 1 : 0; t->stopAt = t->endAt = 0; redraw();
    if (t->again) { t->again = 0; type_last(t); }
}

/* Enter was pressed at the prompt: what stands there starts now */
static void term_typed(Term *t, const WCHAR *s, int n)
{
    int l, i, k = 0, w = t->cols, cut = 0, from = 0; WCHAR *c; if (t->running) return;
    while (cut < n && s[cut] != '\r') cut++; if (cut == n || (l = prompt_row(t)) < 0) return;
    c = malloc((w * (t->cy - l + 1) + cut + 1) * 2); for (i = l * w; i < (t->cy + 1) * w; i++) { c[k++] = t->g[i].c; if (is_wide(t->g[i].c)) i++; } while (k && c[k - 1] == ' ') k--;
    while (from < k && c[from] != '>') from++; if (from < k) from++; if (cut) { memcpy(c + k, s, cut * 2); k += cut; } while (from < k && c[from] == ' ') from++; while (k > from && c[k - 1] == ' ') k--;
    if (from < k) { c[k] = 0; free(t->last); t->last = dup(c + from); begin_run(t); } free(c);
}
static WCHAR runCode[PATHS];                    /* the file for the exit code */
static int run_code(Term *t)                    /* 1 when the program of Run has ended */
{
    BYTE *b; int n; if (!t->isRun || t->marked || !*runCode || !is_file(runCode) || !(b = read_file(runCode, &n, 0))) return 0; if (n > 20) n = 20; if (n && b[n - 1] == '\n') { b[n - 1] = 0; t->code = atoi((char *)b); t->marked = 1; DeleteFileW(runCode); } free(b); return t->marked;
}
static void term_seen(Term *t)                  /* something was printed */
{
    if (!t->running) return; if (prompt_back(t)) { if (run_code(t)) { end_run(t, GetTickCount()); return; } t->endAt = GetTickCount(); SetTimer(wnd, T_RUN, 70, 0); } else t->endAt = 0;      /* a batch file can show its lines behind a prompt too, so wait a moment */
}

/* Ends what was started in this terminal since the command began, but not the shell. The parents go first, so a batch file does not go on with its next line. */
static int has_child(DWORD pid); static void run_file(void);
static WCHAR runPath[PATHS];                    /* the file that Run started */
static int kill_tree(Term *t)
{
    typedef struct { DWORD size, use, id; ULONG_PTR heap; DWORD module, threads, parent; LONG base; DWORD flags; WCHAR name[260]; } Proc;
    HANDLE (WINAPI *snap)(DWORD, DWORD) = from_dll(L"kernel32.dll", "CreateToolhelp32Snapshot"), h; BOOL (WINAPI *first)(HANDLE, void *) = from_dll(L"kernel32.dll", "Process32FirstW"), (WINAPI *next)(HANDLE, void *) = from_dll(L"kernel32.dll", "Process32NextW"), (WINAPI *times)(HANDLE, FILETIME *, FILETIME *, FILETIME *, FILETIME *) = from_dll(L"kernel32.dll", "GetProcessTimes");
    Proc e; DWORD *p = 0, tree[512]; int n = 0, cap = 0, k = 1, i, j, ok, hit = 0; if (!snap || !first || !next || !times || (h = snap(2, 0)) == INVALID_HANDLE_VALUE) return 0;
    e.size = sizeof e; for (ok = first(h, &e); ok; ok = next(h, &e)) { p = grow(p, n + 2, &cap, sizeof *p); p[n++] = e.id; p[n++] = e.parent; } CloseHandle(h); tree[0] = t->pid;
    for (i = 0; i < k; i++) for (j = 0; j < n && k < 512; j += 2) if (p[j + 1] == tree[i] && p[j] && p[j] != tree[i]) {
        FILETIME a, b, c, d; int seen = 0, q; for (q = 0; q < k; q++) seen |= tree[q] == p[j]; if (seen || !(h = OpenProcess(0x1001, 0, p[j]))) continue;
        if (times(h, &a, &b, &c, &d) && CompareFileTime(&a, &t->born) >= 0) { tree[k++] = p[j]; hit += TerminateProcess(h, 1) != 0; } CloseHandle(h);      /* an older program with that parent is not ours */
    }
    free(p); return hit;
}
static void stop_term(Term *t)                  /* asks first, as Ctrl+C does. A second click, or 1.5 seconds, ends it at once */
{
    DWORD now = GetTickCount(); if (!t->running) return; if (!t->stopAt) { t->stopAt = now ? now : 1; t->stopStep = 0; term_send(t, "\x03", 1); } else if (now - t->stopAt > 800) kill_tree(t);
    SetTimer(wnd, T_RUN, 250, 0); redraw();
}
static void run_tick(void)
{
    int i, on = 0, soon = 0; DWORD now = GetTickCount();
    for (i = 0; i < nTerms; i++) { Term *t = terms[i]; if (!t->running) continue;
        if (run_code(t)) { end_run(t, t->endAt ? t->endAt : now); continue; }
        if (t->endAt && now - t->endAt >= (t->isRun && !t->marked && !t->brk ? 1500 : 60)) { end_run(t, t->endAt); on |= t->running; continue; } if (t->endAt) soon = 1; on = 1;
        if (t->stopAt && now - t->stopAt > 1500) { if (!kill_tree(t) && !t->stopStep && now - t->stopAt > 2000) { t->stopStep = 1; term_send(t, "Y\r", 2); }      /* a batch file asks whether to end */
            if (now - t->stopAt > 3000 && !has_child(t->pid)) { end_run(t, now); continue; } }
        else if (t->brk && !t->stopAt && now - t->brk > 3000 && t->isRun && !has_child(t->pid)) { end_run(t, t->brk); continue; }
        if ((now - t->since) / 1000 != t->shown) { t->shown = (now - t->since) / 1000; redraw(); }
    }
    if (on) SetTimer(wnd, T_RUN, soon ? 70 : 250, 0); else KillTimer(wnd, T_RUN);
}

/* ---------- Stop and Restart ---------- */
static void end_runs(void)                      /* waits until the programs have let go of their ports, so the new one can take them */
{
    int i; MSG m; for (i = nTerms - 1; i >= 0; i--) if (terms[i]->isRun) {
        int wait = terms[i]->running || terms[i]->site; HANDLE h; DWORD t = GetTickCount(); if (terms[i]->running) { term_send(terms[i], "\x03", 1); while (GetTickCount() - t < 500 && has_child(terms[i]->pid)) { Sleep(15); PeekMessageW(&m, 0, 0, 0, PM_NOREMOVE); } kill_tree(terms[i]); } if (!(h = end_term(i))) continue;
        while (wait && GetTickCount() - t < 6000 && MsgWaitForMultipleObjects(1, &h, 0, 1000, 0x40) != 0) PeekMessageW(&m, 0, 0, 0, PM_NOREMOVE); CloseHandle(h);
    }
}
static int start_again(int i)                   /* 1 when this terminal has something to start again */
{
    return i >= 0 && i < nTerms && (terms[i]->isRun || terms[i]->last || terms[i]->id == phpTerm || lstrcmpW(terms[i]->cmd, L"cmd.exe"));
}
static int run_term(void) { int i; for (i = nTerms - 1; i >= 0; i--) if (terms[i]->isRun) return i; return -1; }
static void stop_at(int i) { if (i < 0 || i >= nTerms) return; if (terms[i]->id == phpTerm) stop_server(); else stop_term(terms[i]); }
static void stop_run(void)
{
    int i = run_term(); if (i >= 0 && terms[i]->running && !(focusAt == AT_TERM && terms[termAt]->running)) { stop_at(i); return; }
    if (nTerms && terms[termAt]->running) { stop_at(termAt); return; } say(L"No program is running.");
}
static void again_at(int i)
{
    WCHAR *c, *dir, title[80], p[PATHS]; Term *t; int kind, k; if (!start_again(i)) return; t = terms[i]; srvSince = GetTickCount();
    if (t->id == phpTerm) { lstrcpyW(p, lastServed); close_php(); urlQuiet = 1; open_served(p); urlQuiet = 0; return; }
    if (!t->isRun && t->last) { if (t->running) { t->again = 1; stop_term(t); } else type_last(t); return; }
    for (k = 0; k < nDocs; k++) if (t->isRun && docs[k]->path && dirty(docs[k]) && (!lstrcmpiW(docs[k]->path, runPath) || (docs[k] == D && under(docs[k]->path, t->dir)))) { if (!save_doc(docs[k], 0)) return; }
    c = dup(t->cmd); dir = dup(t->dir); lstrcpyW(title, t->title); kind = t->kind; *note = 0; noteUntil = 0;
    if (kind) { siteAgain = kind == 2 ? site_port() : 0; if (kind == 2) siteRunAt = GetTickCount(); end_runs(); } else { HANDLE h; if (t->running) kill_tree(t); if ((h = end_term(i))) CloseHandle(h); }
    if (kind) DeleteFileW(runCode); open_terminal(c, dir, title, kind); free(c); free(dir); srvSince = GetTickCount();
}
static void run_again(void) { int i = run_term(); if (nTerms && focusAt == AT_TERM && start_again(termAt)) i = termAt; if (i >= 0) again_at(i); else if (nTerms && start_again(termAt)) again_at(termAt); else run_file(); }
