/* Git, Docker and Redis: menus with the commands that are used every day. They run in the terminal, so everything they say can be read there.
   In a command, $ is the program itself and # is docker. Included by main.c. */

enum { TL_GIT, TL_DOCKER, TL_REDIS, TL_APP, TL_PLAIN = 0, TL_COMMIT, TL_BRANCH, TL_INIT, TL_BUILD, TL_HASH, TL_SERVER };
typedef struct { int group, how; const WCHAR *name, *cmd; } Tool;
static const Tool tools[] = {
    { TL_GIT, 0, L"Git: Status", L"$ status" }, { TL_GIT, 0, L"Git: Show Changes", L"$ --no-pager diff HEAD" }, { TL_GIT, 0, L"Git: History", L"$ --no-pager log --graph --oneline --decorate -30" }, { TL_GIT, TL_COMMIT, L"Git: Commit All Changes...", 0 }, { TL_GIT, TL_BRANCH, L"Git: Switch or Create Branch...", 0 },
    { TL_GIT, 0, L"Git: Pull", L"$ pull" }, { TL_GIT, 0, L"Git: Push", L"$ -c push.autoSetupRemote=true push" }, { TL_GIT, TL_INIT, L"Git: Start Using Git Here", L"$ init" },
    { TL_DOCKER, 0, L"Docker: List Containers", L"$ ps -a" }, { TL_DOCKER, 0, L"Docker: List Images", L"$ images" }, { TL_DOCKER, 0, L"Docker: Compose Up", L"$ compose up -d && $ compose ps" }, { TL_DOCKER, 0, L"Docker: Compose Stop", L"$ compose stop" }, { TL_DOCKER, 0, L"Docker: Compose Logs", L"$ compose logs -f --tail 100" }, { TL_DOCKER, 0, L"Docker: Compose Rebuild and Up", L"$ compose up -d --build" }, { TL_DOCKER, TL_BUILD, L"Docker: Build Image From This Folder", 0 },
    { TL_REDIS, 0, L"Redis: Command Line", L"$" }, { TL_REDIS, 0, L"Redis: Server Info", L"$ info server" }, { TL_REDIS, 0, L"Redis: Count Keys", L"$ dbsize" }, { TL_REDIS, 0, L"Redis: List Keys", L"$ --scan" }, { TL_REDIS, 0, L"Redis: Watch Commands Live", L"$ monitor" },
    { TL_REDIS, TL_SERVER, L"Redis: Start Server", 0 }, { TL_REDIS, TL_HASH, L"Redis: Start in Docker", L"# start klyntiq-redis 2>nul || # run -d --name klyntiq-redis -p 127.0.0.1:6379:6379 redis" }, { TL_REDIS, TL_HASH, L"Redis: Stop in Docker", L"# stop klyntiq-redis" },
    { TL_APP, 1, L"App: Run on Android", 0 }, { TL_APP, 2, L"App: Run on Windows", 0 }, { TL_APP, 3, L"App: Run on iPhone", 0 }, { TL_APP, 4, L"App: Run in the Browser", 0 }, { TL_APP, 5, L"App: Build for Android", 0 }, { TL_APP, 6, L"App: Build for Windows", 0 }, { TL_APP, 7, L"App: Build for iPhone and Mac...", 0 },
    { TL_APP, 8, L"Android: Start Emulator", 0 }, { TL_APP, 9, L"Android: Show Connected Phones", 0 }, { TL_APP, 10, L"Android: Show Phone Log", 0 }, { TL_APP, 11, L"Apps and Phones: Tools and Sizes", 0 } };      /* these are in apps.c */
static void app_start(int how);
static int tool_pick(int i, const WCHAR **name) { if (i >= (int)(sizeof tools / sizeof *tools)) return 0; *name = tools[i].name; return 1; }
enum { N_TOOLS = sizeof tools / sizeof *tools };

static const WCHAR *docker_exe(void) { static WCHAR p[PATHS]; if (!*p && !on_path(L"docker.exe", p)) *p = 0; return *p ? p : 0; }
static int redis_server(WCHAR *p) { return on_path(L"redis-server.exe", p) || on_path(L"memurai.exe", p); }
static int tool_exe(int group, WCHAR *out)      /* the program with quotes, ready for a command */
{
    WCHAR p[PATHS]; const WCHAR *e; *out = 0;
    if (group == TL_GIT) e = git_exe(); else if (group == TL_DOCKER) e = docker_exe(); else e = on_path(L"redis-cli.exe", p) || on_path(L"memurai-cli.exe", p) ? p : 0;
    if (e) _snwprintf(out, PATHS + 60, L"\"%s\"", e); else if (group == TL_REDIS && docker_exe()) _snwprintf(out, PATHS + 60, L"\"%s\" exec -it klyntiq-redis redis-cli", docker_exe()); return *out != 0;
}
static int tool_dir(int group, WCHAR *dir)      /* Git: the folder of the open file when that is in Git, as the branch at the bottom */
{
    WCHAR g[PATHS]; *dir = 0; if (group == TL_GIT && D && D->path) { folder_of(D->path, dir); if (git_dir(dir, g)) return 1; }
    if (*root) lstrcpyW(dir, root); else if (D && D->path) folder_of(D->path, dir); else if (group == TL_REDIS) GetEnvironmentVariableW(L"USERPROFILE", dir, PATHS); return *dir && (group != TL_GIT || git_dir(dir, g));
}

static int has_child(DWORD pid)                 /* is a command still running in that terminal? */
{
    struct { DWORD size, use, id; ULONG_PTR heap; DWORD module, threads, parent; LONG base; DWORD flags; WCHAR name[260]; } e; HANDLE (WINAPI *snap)(DWORD, DWORD) = from_dll(L"kernel32.dll", "CreateToolhelp32Snapshot"); BOOL (WINAPI *first)(HANDLE, void *) = from_dll(L"kernel32.dll", "Process32FirstW"), (WINAPI *next)(HANDLE, void *) = from_dll(L"kernel32.dll", "Process32NextW"); HANDLE h; int ok, hit = 0;
    if (!snap || !first || !next || (h = snap(2, 0)) == INVALID_HANDLE_VALUE) return 1; e.size = sizeof e; for (ok = first(h, &e); ok && !hit; ok = next(h, &e)) hit = e.parent == pid; CloseHandle(h); return hit;
}
static void tool_open(int group, const WCHAR *c, const WCHAR *dir)      /* the last command there is done? Then its place is used again */
{
    static const WCHAR *names[] = { L"Git", L"Docker", L"Redis", L"Apps" }; int i; for (i = 0; i < nTerms; i++) if (!lstrcmpW(terms[i]->title, names[group]) && !has_child(terms[i]->pid)) { HANDLE h = end_term(i); if (h) CloseHandle(h); break; } open_terminal(c, dir, names[group], 0);
}
static void tool_run(int group, const WCHAR *cmd, const WCHAR *dir)
{
    WCHAR *c = malloc(8000 * 2), exe[PATHS + 60], dk[PATHS + 10]; int n; if (!c) return; tool_exe(group, exe); _snwprintf(dk, PATHS + 10, L"\"%s\"", docker_exe() ? docker_exe() : L"docker");
    n = _snwprintf(c, 100, L"cmd.exe /s /k \""); for (; *cmd && n < 4000; cmd++) if (*cmd == '$' || *cmd == '#') { const WCHAR *e = *cmd == '$' ? exe : dk; if (n + lstrlenW(e) > 4000) break; lstrcpyW(c + n, e); n += lstrlenW(e); } else c[n++] = *cmd; c[n++] = '"'; c[n] = 0;
    if (n > 4000) say(L"That command is too long."); else tool_open(group, c, dir); free(c);
}

/* ---------- branches ---------- */
static int plain_name(const WCHAR *s)           /* a branch name that means nothing special to the command line */
{
    int i; if (!*s || *s == '-' || *s == '/' || *s == '.') return 0; for (i = 0; s[i]; i++) if (!(letter(s[i]) || digit(s[i]) || wcschr(L"-./#+@", s[i])) || s[i] == 0x2028 || s[i] == 0x2029 || (s[i] >= 0x80 && s[i] < 0xC0)) return 0;
    return i < 100 && s[i - 1] != '/' && s[i - 1] != '.' && !wcsstr(s, L"..") && !wcsstr(s, L"//") && !wcsstr(s, L"@{") && !(i > 5 && !lstrcmpW(s + i - 5, L".lock"));
}
static void add_branch(const WCHAR *s) { int i; if (nBranches == 300 || !plain_name(s)) return; for (i = 0; i < nBranches; i++) if (!lstrcmpW(branches[i], s)) return; lstrcpyW(branches[nBranches++], s); }
static void branch_files(const WCHAR *dir, const WCHAR *before, int deep)
{
    WIN32_FIND_DATAW f; WCHAR p[PATHS], n[PATHS]; HANDLE h; if (deep > 8 || !join(p, dir, L"*") || (h = FindFirstFileW(p, &f)) == INVALID_HANDLE_VALUE) return;
    do { if (*f.cFileName == '.') continue; if (_snwprintf(n, 100, L"%s%s", before, f.cFileName) < 0) continue; n[99] = 0; if (f.dwFileAttributes & 0x10) { if (join(p, dir, f.cFileName) && lstrlenW(n) < 98) { lstrcatW(n, L"/"); branch_files(p, n, deep + 1); } } else add_branch(n); } while (FindNextFileW(h, &f)); FindClose(h);
}
static void read_branches(void)
{
    WCHAR dir[PATHS], g[PATHS], p[PATHS], n[200]; char b[PATHS]; FILE *f; int k; nBranches = 0; if (!tool_dir(TL_GIT, dir) || !git_dir(dir, g)) return;
    if (join(p, g, L"commondir") && (f = _wfopen(p, L"rb"))) { k = (int)fread(b, 1, PATHS - 1, f); fclose(f); b[k] = 0; while (k && b[k - 1] <= ' ') b[--k] = 0; MultiByteToWideChar(CP_UTF8, 0, b, -1, p, PATHS); for (k = 0; p[k]; k++) if (p[k] == '/') p[k] = '\\'; if (p[1] == ':') lstrcpyW(g, p); else if (join(dir, g, p)) lstrcpyW(g, dir); }      /* a worktree */
    if (join(p, g, L"refs\\heads")) branch_files(p, L"", 0);
    if (join(p, g, L"packed-refs") && (f = _wfopen(p, L"rb"))) { while (fgets(b, 400, f)) { char *s = strstr(b, " refs/heads/"); if (!s) continue; k = lstrlenA(s); while (k && s[k - 1] <= ' ') s[--k] = 0; if (MultiByteToWideChar(CP_UTF8, 0, s + 12, -1, n, 200)) add_branch(n); } fclose(f); }
}

/* ---------- starting one ---------- */
static void tool_start(int i)
{
    const Tool *t = tools + i; WCHAR dir[PATHS], exe[PATHS + 60], c[300], n[60]; static const WCHAR *missing[] = { L"Git was not found on this PC. Install it from git-scm.com, then start Klyntiq again.", L"Docker was not found on this PC. Install Docker Desktop, then start Klyntiq again.", L"redis-cli was not found on this PC. Install Redis or Memurai, or use Docker." }; int in, k, q = 0;
    if (t->group == TL_APP) { app_start(t->how); return; }
    if (t->how == TL_SERVER) {                   /* only for this PC; what it saves goes to the settings folder, not into the project */
        WCHAR p[PATHS], s[2 * PATHS + 200]; if (!redis_server(p)) { say(L"No Redis server was found on this PC. Install Redis or Memurai, or use Docker."); return; } if (!join(dir, dataDir, L"redis")) return; CreateDirectoryW(dir, 0);
        _snwprintf(s, 2 * PATHS + 200, L"cmd.exe /s /k \"\"%s\" --bind 127.0.0.1 --port 6379\"", p); tool_open(TL_REDIS, s, dir); return;
    }
    if (t->how == TL_HASH ? !docker_exe() : !tool_exe(t->group, exe)) { say(L"%s", missing[t->how == TL_HASH ? TL_DOCKER : t->group]); return; }
    in = tool_dir(t->group, dir); if (!*dir) { say(L"Open a folder first."); return; } if (t->group == TL_GIT && !in && t->how != TL_INIT) { say(L"This folder is not in Git yet. Choose Terminal > Git > Start Using Git Here."); return; }
    if (in && t->how == TL_INIT) { say(L"This folder is in Git already."); return; }
    if (in) read_branch(); if (t->how == TL_COMMIT) { open_quick(6, L""); return; } if (t->how == TL_BRANCH) { read_branches(); open_quick(7, L""); return; }
    if (t->how == TL_BUILD) {
        WCHAR p[PATHS]; if (!join(p, dir, L"Dockerfile") || !is_file(p)) { say(L"There is no Dockerfile in %.200s.", leaf(dir)); return; }
        for (k = 0; leaf(dir)[k] && q < 50; k++) { WCHAR x = low(leaf(dir)[k]); if ((x >= 'a' && x <= 'z') || digit(x)) n[q++] = x; else if (q && n[q - 1] != '-') n[q++] = '-'; } while (q && n[q - 1] == '-') q--; n[q] = 0; _snwprintf(c, 300, L"$ build -t %s .", q ? n : L"app"); tool_run(t->group, c, dir); return;
    }
    tool_run(t->group, t->cmd, dir);
}
static void commit_all(const WCHAR *message)    /* the message goes through a file, so any character may be in it */
{
    WCHAR dir[PATHS], g[PATHS], x[PATHS], p[PATHS], name[40], c[PATHS + 100]; char b[4000]; int i, n; if (!tool_dir(TL_GIT, dir) || !git_dir(dir, g)) return;
    for (i = 0; i < nDocs; i++) if (dirty(docs[i]) && docs[i]->path) { folder_of(docs[i]->path, p); if (git_dir(p, x) && !lstrcmpiW(x, g) && !save_doc(docs[i], 0)) return; }
    _snwprintf(name, 40, L"commit-%d.txt", slot); if (!join(p, dataDir, name)) return; n = WideCharToMultiByte(CP_UTF8, 0, message, -1, b, 4000, 0, 0) - 1; if (n < 1 || !put_file(p, (BYTE *)b, n)) { say(L"The commit message could not be written."); return; }
    _snwprintf(c, PATHS + 100, L"$ add -A && $ commit -F \"%s\"", p); if (wcschr(p, '$') || wcschr(p, '#') || wcschr(p, '%')) { WCHAR s[PATHS]; if (GetShortPathNameW(p, s, PATHS) && !wcschr(s, '$') && !wcschr(s, '#') && !wcschr(s, '%')) _snwprintf(c, PATHS + 100, L"$ add -A && $ commit -F \"%s\"", s); else { say(L"Klyntiq's settings folder has a $, # or %% in its name, so committing from here does not work."); return; } } tool_run(TL_GIT, c, dir);
}
static void go_branch(const WCHAR *name, int make)
{
    WCHAR dir[PATHS], g[PATHS], x[PATHS], p[PATHS], c[200]; int i; if (!plain_name(name) || !tool_dir(TL_GIT, dir) || !git_dir(dir, g)) return;
    if (!make) for (i = 0; i < nDocs; i++) if (dirty(docs[i]) && docs[i]->path) { folder_of(docs[i]->path, p); if (git_dir(p, x) && !lstrcmpiW(x, g)) { say(L"Save %.100s first. Switching changes the files on the disk.", doc_name(docs[i])); return; } }
    for (i = 0; name[i]; i++) if (name[i] == '#') { say(L"Use the terminal for a branch with # in its name."); return; }
    _snwprintf(c, 200, make ? L"$ switch -c %s" : L"$ switch %s", name); tool_run(TL_GIT, c, dir);
}
static void tool_menu(int group, int x, int y)
{
    HMENU m = CreatePopupMenu(); WCHAR dir[PATHS], exe[PATHS + 60]; int i, c, have = tool_exe(group, exe), in = tool_dir(group, dir); static const WCHAR *none[] = { L"Git was not found on this PC", L"Docker was not found on this PC", L"redis-cli was not found on this PC" };
    if (!have) { AppendMenuW(m, MF_STRING | MF_GRAYED, 900, none[group]); menu_look(m, 0, 3); } else if (group == TL_GIT && !in) { AppendMenuW(m, MF_STRING | MF_GRAYED, 900, *dir ? L"This folder is not in Git yet" : L"Open a folder first"); menu_look(m, 0, 3); }
    for (i = 0; i < N_TOOLS; i++) if (tools[i].group == group) {
        int on = tools[i].how == TL_HASH ? docker_exe() != 0 : tools[i].how == TL_SERVER ? redis_server(exe) : have && (group != TL_GIT || (tools[i].how == TL_INIT ? !in && *dir : in)) && (group != TL_DOCKER || *dir); if (tools[i].how == TL_INIT && in) continue;
        AppendMenuW(m, MF_STRING | (on ? 0 : MF_GRAYED), i + 1, wcschr(tools[i].name, ':') + 2); menu_icon(m, tools[i].how == TL_COMMIT ? 0xE73E : tools[i].how == TL_BRANCH ? G_BRANCH : 0);
    }
    c = show_menu(m, x, y); if (c > 0 && c < 900) tool_start(c - 1);
}
