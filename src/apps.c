/* Apps for Windows, Android, iPhone and Mac: running and building Flutter, Expo, React Native and Android projects, and the tools they need.
   Nothing of this is inside Klyntiq. The emulator and the USB tools come from Google, only when asked for, after a box that shows how much is downloaded and how much space it takes.
   The work is done by phones.cmd, which runs in the terminal, so everything can be seen and stopped there. Included by main.c. */

enum { AP_NONE, AP_FLUTTER, AP_EXPO, AP_NATIVE, AP_GRADLE };
#define MB_(n) ((__int64)(n) << 20)
#define AVD_NAME L"Klyntiq_Phone"
#define SDK_IMAGE L"system-images\\android-34\\default\\x86_64"
/* From Google's own list, dl.google.com/android/repository. unpacked: what the files take after install. */
static const struct { __int64 zip, unpacked; const WCHAR *sha1, *folder; } packs[3] = {
    { 8188601, 17857924, L"7fea85bc18d0480bc81d3603952d666f49496e5a", L"platform-tools" },
    { 456613348, MB_(1078), L"7599293267e61ce67423f87848ff8219da09258b", L"emulator" },
    { 720747116, MB_(1683), L"5f6a249f9bc3b1b4c459b13ce2eb646c9680bed1", SDK_IMAGE } };
#define PHONE_DATA MB_(2048)            /* what the phone itself may write later */
#define PHONE_RAM MB_(2560)

static const char phonesCmd[] =
"@echo off\n"
"rem Made by Klyntiq. It downloads and removes the Android tools and starts apps. The K_ values come from Klyntiq.\n"
"setlocal\n"
"set \"SYS=%SystemRoot%\\System32\"\n"
"if not defined ANDROID_HOME set \"ANDROID_HOME=%K_SDK%\"\n"
"if not defined JAVA_HOME if defined K_JAVA set \"JAVA_HOME=%K_JAVA%\"\n"
"goto %1\n"
"\n"
":get\n"
"set \"PROJECT=%CD%\"\n"
"if not exist \"%K_SDK%\\klyntiq-download\" mkdir \"%K_SDK%\\klyntiq-download\"\n"
"cd /d \"%K_SDK%\\klyntiq-download\" || goto bad\n"
"if defined K_S1 call :one platform-tools_r37.0.3-win.zip %K_S1% platform-tools platform-tools || goto bad\n"
"if defined K_S2 call :one emulator-windows_x64-16970787.zip %K_S2% emulator emulator || goto bad\n"
"if defined K_S3 call :one sys-img/android/x86_64-34_r04.zip %K_S3% x86_64 system-images\\android-34\\default\\x86_64 || goto bad\n"
"if not exist \"%K_SDK%\\platforms\" mkdir \"%K_SDK%\\platforms\"\n"
"cd /d \"%PROJECT%\"\n"
"rd /s /q \"%K_SDK%\\klyntiq-download\"\n"
"echo.\n"
"echo [OK] Installed in %K_SDK%\n"
"echo      Settings ^> Apps and phones shows how much space it takes now.\n"
"exit /b 0\n"
":bad\n"
"cd /d \"%PROJECT%\"\n"
"echo.\n"
"echo [X] Not finished. Try again and it goes on where it stopped.\n"
"exit /b 1\n"
"\n"
":one\n"
"if exist \"%K_SDK%\\%4\" exit /b 0\n"
"if exist %~nx1 call :check %~nx1 %2 && goto unpack\n"
"echo.\n"
"echo Downloading %~nx1\n"
"set /a LEFT=5\n"
":more\n"
"\"%SYS%\\curl.exe\" -f -L --proto-redir =https --connect-timeout 30 --speed-limit 1 --speed-time 60 -C - -o %~nx1 \"%K_URL%%1\" && goto got\n"
"set /a LEFT-=1\n"
"if %LEFT% leq 0 exit /b 1\n"
"echo The connection was lost. Going on from there.\n"
"\"%SYS%\\ping.exe\" -n 4 127.0.0.1 >nul\n"
"goto more\n"
":got\n"
"call :check %~nx1 %2 || (del %~nx1 & echo The file is damaged. & exit /b 1)\n"
":unpack\n"
"echo Unpacking %~nx1\n"
"if exist new rd /s /q new\n"
"mkdir new\n"
"pushd new\n"
"\"%SYS%\\tar.exe\" -xf ..\\%~nx1 || (popd & rd /s /q new & echo There may be too little free space. & exit /b 1)\n"
"popd\n"
"del %~nx1\n"
"mkdir \"%K_SDK%\\%4\" 2>nul\n"
"rd \"%K_SDK%\\%4\"\n"
"move new\\%3 \"%K_SDK%\\%4\" >nul || exit /b 1\n"
"echo Klyntiq put this folder here. Remove it in Settings, Apps and phones.>\"%K_SDK%\\%4\\klyntiq.txt\"\n"
"exit /b 0\n"
"\n"
":check\n"
"set \"H=\"\n"
"for /f \"skip=1 delims=\" %%h in ('%SYS%\\certutil.exe -hashfile %1 SHA1') do if not defined H set \"H=%%h\"\n"
"set \"H=%H: =%\"\n"
"if /i \"%H%\"==\"%2\" exit /b 0\n"
"exit /b 1\n"
"\n"
":remove\n"
"if defined K_S1 call :away platform-tools\n"
"if defined K_S2 call :away emulator\n"
"if defined K_S3 call :away system-images\\android-34\\default\\x86_64\n"
"if defined K_S2 if not exist \"%K_SDK%\\emulator\\klyntiq.txt\" if exist \"%K_AVDS%\\Klyntiq_Phone.avd\" rd /s /q \"%K_AVDS%\\Klyntiq_Phone.avd\" & del \"%K_AVDS%\\Klyntiq_Phone.ini\"\n"
"echo Done.\n"
"exit /b 0\n"
":away\n"
"if not exist \"%K_SDK%\\%1\\klyntiq.txt\" exit /b 0\n"
"if exist \"%K_SDK%\\%1\\adb.exe\" \"%K_SDK%\\%1\\adb.exe\" kill-server 2>nul\n"
"if exist \"%K_SDK%\\klyntiq-old\" rd /s /q \"%K_SDK%\\klyntiq-old\"\n"
"move \"%K_SDK%\\%1\" \"%K_SDK%\\klyntiq-old\" >nul 2>&1 || (echo %1 is in use. Close the emulator first, then try again. & exit /b 1)\n"
"rd /s /q \"%K_SDK%\\klyntiq-old\"\n"
"echo Removed %1\n"
"exit /b 0\n"
"\n"
":find\n"
"set \"ANDROID_SERIAL=\"\n"
"for /f \"skip=1 tokens=1,2\" %%a in ('^\"\"%K_ADB%\" devices^\"') do if \"%%b\"==\"device\" if not defined ANDROID_SERIAL set \"ANDROID_SERIAL=%%a\"\n"
"exit /b 0\n"
"\n"
":phone\n"
"call :find\n"
"if defined ANDROID_SERIAL goto ready\n"
"if not defined K_AVD (echo No phone was found. Connect one with a USB cable and turn on USB debugging, or get the emulator in Settings, Apps and phones. & exit /b 1)\n"
"echo Starting the emulator %K_AVD%. The first start takes a few minutes.\n"
"start \"\" /min \"%K_EMU%\" -avd %K_AVD%\n"
"set /a TRIES=0\n"
":wait\n"
"\"%SYS%\\ping.exe\" -n 3 127.0.0.1 >nul\n"
"call :find\n"
"if defined ANDROID_SERIAL goto boot\n"
"set /a TRIES+=1\n"
"if %TRIES% lss 90 goto wait\n"
"echo The emulator did not start. Its own window says why.\n"
"exit /b 1\n"
":boot\n"
"set \"UP=\"\n"
"for /f %%u in ('^\"\"%K_ADB%\" -s %ANDROID_SERIAL% shell getprop sys.boot_completed^\"') do set \"UP=%%u\"\n"
"if \"%UP%\"==\"1\" goto ready\n"
"set /a TRIES+=1\n"
"if %TRIES% geq 200 (echo The phone does not get ready. & exit /b 1)\n"
"\"%SYS%\\ping.exe\" -n 3 127.0.0.1 >nul\n"
"goto boot\n"
":ready\n"
"echo Using %ANDROID_SERIAL%\n"
"exit /b 0\n"
"\n"
":start\n"
"call :phone\n"
"exit /b\n"
":folders\n"
"if not exist %1 call flutter create --project-name %K_NAME% --platforms=%1 .\n"
"exit /b\n"
":packages\n"
"if not exist node_modules call npm install\n"
"exit /b\n"
"\n"
":flutter-android\n"
"call :phone || exit /b 1\n"
"call :folders android && flutter run -d %ANDROID_SERIAL%\n"
"exit /b\n"
":flutter-windows\n"
"call :folders windows && flutter run -d windows\n"
"exit /b\n"
":flutter-web\n"
"call :folders web && flutter run -d edge\n"
"exit /b\n"
":flutter-apk\n"
"call :folders android && flutter build apk\n"
"exit /b\n"
":flutter-exe\n"
"call :folders windows && flutter build windows\n"
"exit /b\n"
":expo-android\n"
"call :phone && call :packages && npx expo start --android\n"
"exit /b\n"
":expo-iphone\n"
"call :packages && npx expo start\n"
"exit /b\n"
":expo-web\n"
"call :packages && npx expo start --web\n"
"exit /b\n"
":expo-apk\n"
"call :packages && npx eas-cli build -p android --profile preview\n"
"exit /b\n"
":expo-apple\n"
"call :packages && npx eas-cli build -p ios\n"
"exit /b\n"
":native-android\n"
"call :phone && call :packages && npx react-native run-android\n"
"exit /b\n"
":native-apk\n"
"call :packages && cd android && .\\gradlew.bat assembleDebug\n"
"exit /b\n"
":gradle-android\n"
"call :phone && call .\\gradlew.bat installDebug && \"%K_ADB%\" shell monkey -p %K_NAME% -c android.intent.category.LAUNCHER 1 >nul && echo The app is open on the phone.\n"
"exit /b\n"
":gradle-apk\n"
".\\gradlew.bat assembleDebug\n"
"exit /b\n"
":devices\n"
"\"%K_ADB%\" devices -l\n"
"exit /b\n"
":log\n"
"call :find\n"
"if not defined ANDROID_SERIAL (echo No phone was found. & exit /b 1)\n"
"\"%K_ADB%\" logcat *:W\n"
"exit /b\n";

/* ---------- what is on this PC ---------- */
typedef struct { __int64 usb, emu, flutter; WCHAR sdk[PATHS], avd[PATHS], fl[PATHS]; int full; } Sizes;
static volatile LONG phMeasuring; static __int64 phUsb, phEmu, phFlutter; static int phWaits; static DWORD phAt;

static void size_text(__int64 b, WCHAR *out) { int m = (int)((b + (1 << 19)) >> 20); if (m >= 1000) { int t = (int)((b * 10 + (1 << 29)) >> 30); _snwprintf(out, 30, L"%d.%d GB", t / 10, t % 10); } else _snwprintf(out, 30, L"%d MB", m || b <= 0 ? m : 1); }
static __int64 disk_free(const WCHAR *path)
{
    BOOL (WINAPI *get)(const WCHAR *, ULARGE_INTEGER *, ULARGE_INTEGER *, ULARGE_INTEGER *) = from_dll(L"kernel32.dll", "GetDiskFreeSpaceExW"); WCHAR p[PATHS], q[PATHS]; ULARGE_INTEGER a, b, c; WCHAR t[60]; if (testing && GetEnvironmentVariableW(L"KLYNTIQ_DISK", t, 60)) return MB_(_wtoi(t));
    lstrcpynW(p, path, PATHS); while (*p && !is_dir(p)) { folder_of(p, q); if (!lstrcmpiW(p, q)) break; lstrcpyW(p, q); } return get && get(p, &a, &b, &c) ? (__int64)a.QuadPart : -1;
}
static void pc_memory(__int64 *all, __int64 *left)
{
    struct { DWORD size, load; ULONGLONG total, avail, r[5]; } m; BOOL (WINAPI *get)(void *) = from_dll(L"kernel32.dll", "GlobalMemoryStatusEx"); WCHAR t[60], *e; m.size = sizeof m; *all = *left = 0; if (get && get(&m)) { *all = m.total; *left = m.avail; }
    if (testing && GetEnvironmentVariableW(L"KLYNTIQ_MEMORY", t, 60)) { *all = MB_(wcstol(t, &e, 10)); *left = MB_(wcstol(e, 0, 10)); }
}
static int fast_emulator(void)                  /* without help from Windows an emulator is too slow to use */
{
    static int known = -1; HRESULT (WINAPI *cap)(int, void *, UINT, UINT *) = from_dll(L"WinHvPlatform.dll", "WHvGetCapability"); int yes = 0; UINT n; HANDLE h; if (testing) return GetEnvironmentVariableW(L"KLYNTIQ_NOHYPER", 0, 0) == 0; if (known >= 0) return known; if (cap && cap(0, &yes, 4, &n) >= 0 && yes) return known = 1;
    h = CreateFileW(L"\\\\.\\AEHD", GENERIC_READ | GENERIC_WRITE, 0, 0, OPEN_EXISTING, 0, 0); if (h != INVALID_HANDLE_VALUE) { CloseHandle(h); return known = 1; } return known = 0;
}
static int phone_sdk(WCHAR *out)                /* the Android folder that all tools use, or where it goes */
{
    static const WCHAR *names[] = { L"KLYNTIQ_SDK", L"ANDROID_HOME", L"ANDROID_SDK_ROOT" }; int i; DWORD n; for (i = !testing; i < 3; i++) { n = GetEnvironmentVariableW(names[i], out, PATHS - 100); if (n && n < PATHS - 100 && (is_dir(out) || !i)) return is_dir(out); } n = GetEnvironmentVariableW(L"LOCALAPPDATA", out, PATHS - 100); if (!n || n >= PATHS - 100) { *out = 0; return 0; } lstrcatW(out, L"\\Android\\Sdk"); return is_dir(out);
}
static int sdk_file(const WCHAR *name, WCHAR *out) { WCHAR s[PATHS]; phone_sdk(s); if (*s && join(out, s, name) && is_file(out)) return 1; *out = 0; return 0; }
static int adb_exe(WCHAR *out) { return sdk_file(L"platform-tools\\adb.exe", out) || (!testing && on_path(L"adb.exe", out)); }
static int have_pack(int i) { WCHAR s[PATHS], p[PATHS]; phone_sdk(s); return *s && join(p, s, packs[i].folder) && is_dir(p); }
static int our_pack(int i) { WCHAR n[120], p[PATHS]; _snwprintf(n, 120, L"%s\\klyntiq.txt", packs[i].folder); return sdk_file(n, p); }
static void avd_home(WCHAR *out)
{
    DWORD n; if (testing) { join(out, dataDir, L"avd"); return; } n = GetEnvironmentVariableW(L"ANDROID_AVD_HOME", out, PATHS); if (n && n < PATHS) return; n = GetEnvironmentVariableW(L"USERPROFILE", out, PATHS - 50); if (!n || n >= PATHS - 50) *out = 0; else lstrcatW(out, L"\\.android\\avd");
}
static int flutter_home(WCHAR *out) { WCHAR p[PATHS]; if (!on_path(L"flutter.bat", p)) return 0; folder_of(p, out); folder_of(out, p); lstrcpyW(out, p); return 1; }
static int studio_home(WCHAR *out) { WCHAR p[PATHS]; DWORD n = GetEnvironmentVariableW(L"ProgramFiles", out, PATHS - 60); if (!n || n >= PATHS - 60) return 0; lstrcatW(out, L"\\Android\\Android Studio"); return join(p, out, L"bin\\studio64.exe") && is_file(p); }

/* Klyntiq's own phone, made when the emulator is here. A small screen, 2 GB of memory and no saved states keep it light. */
static void make_phone(void)
{
    WCHAR h[PATHS], d[PATHS], p[PATHS]; char u[3 * PATHS], *b; int n; if (!have_pack(1) || !our_pack(2)) return; avd_home(h); if (!*h || !join(p, h, AVD_NAME L".ini") || is_file(p) || !join(d, h, AVD_NAME L".avd")) return; make_dirs(d); if (!is_dir(d) || !(b = malloc(4 * PATHS + 1500))) return;
    WideCharToMultiByte(CP_UTF8, 0, d, -1, u, sizeof u, 0, 0); { WCHAR c[PATHS]; if (join(c, d, L"config.ini")) { n = sprintf(b, "AvdId=Klyntiq_Phone\navd.ini.displayname=Klyntiq Phone\navd.ini.encoding=UTF-8\nPlayStore.enabled=false\nabi.type=x86_64\ndisk.dataPartition.size=2G\nfastboot.forceColdBoot=yes\nfastboot.forceFastBoot=no\nhw.accelerometer=yes\nhw.audioInput=no\nhw.battery=yes\nhw.camera.back=none\nhw.camera.front=none\nhw.cpu.arch=x86_64\nhw.cpu.ncore=2\nhw.gpu.enabled=yes\nhw.gpu.mode=auto\nhw.keyboard=yes\nhw.lcd.density=320\nhw.lcd.height=1520\nhw.lcd.width=720\nhw.mainKeys=no\nhw.ramSize=2048\nhw.sdCard=no\nimage.sysdir.1=system-images\\android-34\\default\\x86_64\\\nshowDeviceFrame=no\nskin.dynamic=yes\nskin.name=720x1520\nskin.path=_no_skin\ntag.display=Default\ntag.id=default\nvm.heapSize=256\n"); put_file(c, (BYTE *)b, n); } }
    n = sprintf(b, "avd.ini.encoding=UTF-8\npath=%s\npath.rel=avd\\Klyntiq_Phone.avd\ntarget=android-34\n", u); put_file(p, (BYTE *)b, n); free(b);
}
static int phone_list(WCHAR names[][60], int max)       /* the emulators that exist */
{
    WCHAR h[PATHS], p[PATHS]; WIN32_FIND_DATAW f; HANDLE s; int n = 0, i, k; make_phone(); avd_home(h); if (!*h || !join(p, h, L"*.ini") || (s = FindFirstFileW(p, &f)) == INVALID_HANDLE_VALUE) return 0;
    do { k = lstrlenW(f.cFileName) - 4; if (k < 1 || k > 59) continue; for (i = 0; i < k; i++) if (f.cFileName[i] >= 0x80 || !(letter(f.cFileName[i]) || digit(f.cFileName[i]) || f.cFileName[i] == '-' || f.cFileName[i] == '.')) break; if (i < k || f.cFileName[0] == '-') continue; lstrcpynW(names[n++], f.cFileName, k + 1); } while (n < max && FindNextFileW(s, &f)); FindClose(s); return n;
}

static __int64 folder_size(const WCHAR *dir, int deep)
{
    WCHAR *p = malloc(PATHS * 2); WIN32_FIND_DATAW f; HANDLE h; __int64 n = 0; if (!p) return 0; if (deep > 30 || !*dir || !join(p, dir, L"*") || (h = FindFirstFileW(p, &f)) == INVALID_HANDLE_VALUE) { free(p); return 0; }
    do { if (!lstrcmpW(f.cFileName, L".") || !lstrcmpW(f.cFileName, L"..") || f.dwFileAttributes & 0x400) continue; if (f.dwFileAttributes & 0x10) { if (join(p, dir, f.cFileName)) n += folder_size(p, deep + 1); } else n += (__int64)f.nFileSizeHigh << 32 | f.nFileSizeLow; } while (FindNextFileW(h, &f)); FindClose(h); free(p); return n;
}
static DWORD WINAPI measure(void *arg)
{
    Sizes *s = arg; WCHAR p[PATHS]; if (*s->sdk) { if (join(p, s->sdk, packs[0].folder)) s->usb = folder_size(p, 0); if (join(p, s->sdk, packs[1].folder)) s->emu = folder_size(p, 0); if (join(p, s->sdk, L"system-images")) s->emu += folder_size(p, 0); } s->emu += folder_size(s->avd, 0); if (s->full) s->flutter = folder_size(s->fl, 0);
    PostMessageW(wnd, WM_PHONES, 0, (LPARAM)s); return 0;
}
static void phone_texts(void)
{
    WCHAR a[30], b[30], c[30], d[30], p[PATHS], sdk[PATHS], fl[PATHS]; __int64 all, left, disk; int k; phone_sdk(sdk); disk = disk_free(sdk); pc_memory(&all, &left); size_text(disk, a); size_text(all, b); size_text(left, c);
    _snwprintf(pcWhat, 300, L"Free on the disk: %s. Memory: %s, %s of it free now.%s%s", a, b, c, disk >= 0 && disk < MB_(8000) ? L" Low disk space for an emulator." : L"", left < PHONE_RAM + MB_(500) ? L" Low memory for an emulator: close other programs first." : L"");
    size_text(packs[0].zip, a); size_text(packs[0].unpacked, b); size_text(phUsb, c);
    if (adb_exe(p)) { if (have_pack(0)) _snwprintf(usbWhat, 300, L"Installed, takes %s. Connect a phone with a cable and turn on USB debugging in its developer options.", c); else lstrcpyW(usbWhat, L"Installed. Connect a phone with a cable and turn on USB debugging in its developer options."); } else _snwprintf(usbWhat, 300, L"Run apps on your own phone. The best choice for a PC with little memory. Download %s, takes %s after install.", a, b);
    lstrcpyW(usbButton, !have_pack(0) ? adb_exe(p) ? L"Show phones" : L"Download" : our_pack(0) ? L"Remove" : L"Show phones");
    size_text(packs[1].zip + packs[2].zip + (have_pack(0) ? 0 : packs[0].zip), a); size_text(packs[1].unpacked + packs[2].unpacked + (have_pack(0) ? 0 : packs[0].unpacked), b); size_text(PHONE_DATA, c); size_text(phEmu, d);
    if (have_pack(1)) _snwprintf(emuWhat, 400, L"Installed, takes %s with its phones. It uses about 2.5 GB of memory while it runs.%s", d, fast_emulator() ? L"" : L" Windows Hypervisor Platform is off, so it can't run yet."); else _snwprintf(emuWhat, 400, L"An Android phone on the screen. Not part of Klyntiq: download %s, takes %s after install and up to %s more when used. It needs about 2.5 GB of free memory.", a, b, c);
    lstrcpyW(emuButton, !have_pack(1) || (our_pack(1) && !have_pack(2)) ? L"Download" : our_pack(1) || our_pack(2) ? L"Remove" : L"Start");
    k = flutter_home(fl); size_text(phFlutter, a); if (k) { if (phFlutter) _snwprintf(flutWhat, 300, L"Installed, takes %s. One project for Windows, Android, iPhone and Mac.", a); else lstrcpyW(flutWhat, L"Installed. One project for Windows, Android, iPhone and Mac."); } else lstrcpyW(flutWhat, L"One project for Windows, Android, iPhone and Mac. Download about 1.8 GB, takes about 3.3 GB after install. Building Android apps also needs Android Studio.");
    k = studio_home(p); lstrcpyW(studWhat, k ? L"Installed. It has Java and the Android tools for building apps on this PC." : L"Has Java and the Android tools for building apps on this PC. Download about 1.5 GB, takes several GB after install."); redraw();
}
static void phone_measure(int full)
{
    Sizes *s; if (InterlockedExchange(&phMeasuring, 1)) return; phAt = GetTickCount(); if (!(s = calloc(1, sizeof *s))) { phMeasuring = 0; return; } phone_sdk(s->sdk); avd_home(s->avd); s->full = full && flutter_home(s->fl); start_thread(measure, s);
}
static void phone_sizes(Sizes *s)
{
    WCHAR a[30], b[30], sdk[PATHS]; phUsb = s->usb; phEmu = s->emu; if (s->full) phFlutter = s->flutter; free(s); phMeasuring = 0; phone_texts();
    if (phWaits && have_pack(phWaits - 1) && our_pack(phWaits - 1) && phone_sdk(sdk)) { size_text(phWaits == 1 ? phUsb : phEmu, a); size_text(disk_free(sdk), b); say(L"%s installed. It takes %s now, and %s is free on the disk.", phWaits == 1 ? L"USB phone tools" : L"Android emulator", a, b); phWaits = 0; }
}
static void phone_timer(void)                   /* while something is being installed, and while the page is open */
{
    static int quiet; int i, busy = 0; if (phWaits) { for (i = 0; i < nTerms; i++) if (!lstrcmpW(terms[i]->title, L"Apps") && has_child(terms[i]->pid)) busy = 1; quiet = busy ? 0 : quiet + 1; if (quiet >= 2) { quiet = 0; if (!our_pack(phWaits - 1) || (phWaits == 2 && !have_pack(2))) phWaits = 0; phone_measure(0); return; } }      /* twice: there are short gaps between the steps */
    if (setOn && setSection == S_PHONES && GetTickCount() - phAt > 4000) phone_measure(0);
}

/* ---------- asking ---------- */
static int phone_ask(const WCHAR *t, int kind)  /* the tests answer through a file */
{
    WCHAR p[PATHS]; char b[6000]; int n; if (!testing) return MessageBoxW(wnd, t, L"Klyntiq", kind) == IDYES; if (join(p, dataDir, L"asked.txt")) { n = WideCharToMultiByte(CP_UTF8, 0, t, -1, b, sizeof b, 0, 0); put_file(p, (BYTE *)b, n - 1); } return (kind & 15) != MB_OK && join(p, dataDir, L"yes.txt") && is_file(p);
}
static void phone_run(const WCHAR *what, const WCHAR *dir, const WCHAR *avd, const WCHAR *name, int parts)       /* starts phones.cmd. parts: which packs it is about */
{
    WCHAR p[PATHS], sdk[PATHS], adb[PATHS], emu[PATHS], home[PATHS], java[PATHS], url[200], sha[200], *c; int n, i; if (!join(p, dataDir, L"phones.cmd")) return;
    { int k = sizeof phonesCmd - 1, m = 0; char *b = malloc(2 * k); if (!b) return; for (i = 0; i < k; i++) { if (phonesCmd[i] == '\n') b[m++] = '\r'; b[m++] = phonesCmd[i]; } i = put_file(p, (BYTE *)b, m); free(b); if (!i) { say(L"Klyntiq could not write phones.cmd to its settings folder."); return; } }
    if (!(c = malloc(8000 * 2))) return; phone_sdk(sdk); if (!adb_exe(adb)) join(adb, sdk, L"platform-tools\\adb.exe"); if (!sdk_file(L"emulator\\emulator.exe", emu)) *emu = 0; avd_home(home); if (studio_home(java)) lstrcatW(java, L"\\jbr"); else *java = 0;
    n = _snwprintf(c, 7000, L"cmd.exe /s /k \"set \"K_SDK=%s\"&set \"K_ADB=%s\"&set \"K_EMU=%s\"&set \"K_AVDS=%s\"&set \"K_AVD=%s\"&set \"K_NAME=%s\"&set \"K_JAVA=%s\"", sdk, adb, emu, home, avd ? avd : L"", name ? name : L"", java); if (n < 0) { free(c); return; }
    if (parts) {
        const WCHAR *h[3]; for (i = 0; i < 3; i++) h[i] = packs[i].sha1; lstrcpyW(url, L"https://dl.google.com/android/repository/"); if (testing && GetEnvironmentVariableW(L"KLYNTIQ_PKGS", url, 200) && GetEnvironmentVariableW(L"KLYNTIQ_SHA", sha, 200) && lstrlenW(sha) >= 122) { sha[40] = sha[81] = sha[122] = 0; h[0] = sha; h[1] = sha + 41; h[2] = sha + 82; }
        n += _snwprintf(c + n, 300, L"&set \"K_URL=%s\"", url); for (i = 0; i < 3; i++) n += _snwprintf(c + n, 80, L"&set \"K_S%d=%s\"", i + 1, parts >> i & 1 ? h[i] : L"");
    }
    n += _snwprintf(c + n, PATHS + 60, L"&call \"%s\" %s\"", p, what); if (n > 4000) say(L"The paths are too long for this command."); else tool_open(TL_APP, c, dir && *dir ? dir : dataDir); free(c);
}
static int phone_get(int emulator)              /* shows sizes and warnings, then downloads */
{
    WCHAR sdk[PATHS], t[2500], a[30], b[30], c[30], d[30], e[30], f[30]; __int64 zip = 0, after = 0, need = 0, big, all, left, disk; int i, parts = 0, warn = 0, n; phone_sdk(sdk); if (!*sdk) return 0; if (nTerms == 8) { say(L"Close a terminal first."); return 0; } if (phWaits) { say(L"The download is running in the terminal."); panelOn = 1; redraw(); return 0; }
    for (i = 0; i < (emulator ? 3 : 1); i++) if (!have_pack(i)) { parts |= 1 << i; zip += packs[i].zip; big = after + packs[i].zip + packs[i].unpacked; if (big > need) need = big; after += packs[i].unpacked; } if (!parts) return 0;
    disk = disk_free(sdk); pc_memory(&all, &left); size_text(zip, a); size_text(after, b); size_text(disk, c); size_text(disk - after, d); size_text(all, e); size_text(left, f);
    if (disk >= 0 && disk < need + MB_(500)) { WCHAR g[30]; size_text(need + MB_(500), g); _snwprintf(t, 2500, L"There is not enough free space.\n\nDownload: %s\nAfter install: %s\nNeeded while installing: %s\nFree on the disk: %s\n\nMake some space first.%s", a, b, g, c, emulator ? L" Or use your own phone with a cable: the USB phone tools take only 17 MB." : L""); phone_ask(t, MB_OK | MB_ICONWARNING); return 0; }
    n = _snwprintf(t, 900, emulator ? L"The Android emulator is not part of Klyntiq. It comes from Google.\n\nDownload: %s\nAfter install: %s, and up to 2.0 GB more when the phone is used\nFree on the disk: %s now, %s after install\nMemory: %s, %s of it free now. The emulator uses about 2.5 GB while it runs.\nFolder: %.300s\n" : L"The USB phone tools are not part of Klyntiq. They come from Google.\n\nDownload: %s\nAfter install: %s\nFree on the disk: %s now, %s after install\nMemory: %s, %s of it free now\nFolder: %.300s\n", a, b, c, d, e, f, sdk);
    if (emulator) {
        if (disk >= 0 && disk - after < MB_(5120)) { n += _snwprintf(t + n, 300, L"\nWARNING, low disk space: only %s stays free. Windows needs some space too.\n", d); warn = 1; }
        if (left < PHONE_RAM + MB_(500) || all < MB_(8400)) { n += _snwprintf(t + n, 300, L"\nWARNING, low memory: the emulator will be slow on this PC. Your own phone with a USB cable is faster and needs only 8 MB.\n"); warn = 1; }
        if (!fast_emulator()) { n += _snwprintf(t + n, 300, L"\nWARNING: \"Windows Hypervisor Platform\" is off. Without it the emulator does not start. Turn it on in \"Turn Windows features on or off\", then restart the PC.\n"); warn = 1; }
    }
    _snwprintf(t + n, 300, L"\nBy choosing Yes you accept Google's Android SDK license: developer.android.com/studio/terms\n\nDownload it now?"); if (!phone_ask(t, MB_YESNO | (warn ? MB_ICONWARNING | MB_DEFBUTTON2 : MB_ICONINFORMATION))) return 0;
    setOn = 0; phWaits = emulator ? 2 : 1; phone_run(L"get", 0, 0, 0, parts); return 1;
}
static void phone_away(int emulator)
{
    WCHAR t[600], a[30]; int parts = emulator ? 6 : 1; size_text(emulator ? phEmu : phUsb, a); _snwprintf(t, 600, emulator ? L"Remove the Android emulator and its phone \"Klyntiq Phone\"?\n\nThis frees up to %s. Apps and files on that phone are lost. Other Android tools and phones stay." : L"Remove the USB phone tools?\n\nThis frees %s. The emulator needs them too.", a);
    if (!phone_ask(t, MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2)) return; setOn = 0; phone_run(L"remove", 0, 0, 0, parts); phAt = 0;
}

/* ---------- the project ---------- */
static int file_says(const WCHAR *dir, const WCHAR *name, const char *what, char *after)       /* does the file have this text? after: the word that follows it */
{
    WCHAR p[PATHS]; char *b, *s; int n = 0, k = 0, yes; FILE *f; if (!join(p, dir, name) || !(f = _wfopen(p, L"rb"))) return 0; if (!(b = malloc(300001))) { fclose(f); return 0; } n = (int)fread(b, 1, 300000, f); fclose(f); b[n] = 0; s = strstr(b, what);
    while (s && after) { char *q = s, e = s[strlen(what)]; while (q > b && (q[-1] == ' ' || q[-1] == '\t')) q--; if ((q == b || q[-1] == '\n') && !((e >= 'a' && e <= 'z') || (e >= 'A' && e <= 'Z'))) break; s = strstr(s + 1, what); }       /* first on its line, not in a comment */
    yes = s != 0;
    if (s && after) { s += strlen(what); while (*s && strchr(" \t=:\"'(", *s)) s++; while (k < 150 && ((*s >= 'a' && *s <= 'z') || (*s >= 'A' && *s <= 'Z') || (*s >= '0' && *s <= '9') || *s == '_' || *s == '.')) after[k++] = *s++; after[k] = 0; } free(b); return yes;
}
static int app_kind_of(const WCHAR *d)
{
    WCHAR p[PATHS]; if (file_says(d, L"pubspec.yaml", "sdk: flutter", 0)) return AP_FLUTTER; if (file_says(d, L"package.json", "\"expo\"", 0)) return AP_EXPO; if (file_says(d, L"package.json", "\"react-native\"", 0)) return AP_NATIVE;
    return join(p, d, L"gradlew.bat") && is_file(p) && (file_says(d, L"app\\build.gradle.kts", "applicationId", 0) || file_says(d, L"app\\build.gradle", "applicationId", 0)) ? AP_GRADLE : AP_NONE;
}
static int app_find(WCHAR *dir)                 /* the app the open file belongs to. The android folder inside a Flutter app is not an app of its own */
{
    WCHAR d[PATHS], up[PATHS]; int k, found = 0; *dir = 0; if (D && D->path && (!*root || under(D->path, root))) folder_of(D->path, d); else lstrcpyW(d, root);
    while (*d) { if ((k = app_kind_of(d))) { found = k; lstrcpyW(dir, d); if (k != AP_GRADLE) break; } if (!lstrcmpiW(d, root)) break; folder_of(d, up); if (!lstrcmpiW(d, up)) break; lstrcpyW(d, up); }
    return found;
}
static int app_file(void)                       /* F5 in a file of an app runs the app */
{
    WCHAR d[PATHS], q[PATHS]; const WCHAR *r; int k; if (!D || !D->path || !(k = app_find(d))) return 0; r = D->path + lstrlenW(d); while (*r == '\\') r++;
    if (k == AP_FLUTTER) return !lstrcmpW(langs[D->lang].name, L"Dart") && !_wcsnicmp(r, L"lib\\", 4); if (k == AP_GRADLE) return !lstrcmpW(langs[D->lang].name, L"Kotlin") || !lstrcmpW(langs[D->lang].name, L"Java");
    if (D->lang != L_JS && D->lang != L_TS) return 0; lstrcpynW(q, r, 6); return !_wcsnicmp(r, L"App.", 4) || !_wcsnicmp(r, L"index.", 6) || !_wcsnicmp(r, L"app\\", 4) || !_wcsnicmp(r, L"src\\", 4) || !_wcsnicmp(r, L"components\\", 11);
}

enum { AC_ANDROID = 1, AC_WINDOWS, AC_IPHONE, AC_WEB, AC_APK, AC_EXE, AC_APPLE, AC_START, AC_DEVICES, AC_LOG, AC_TOOLS };
static const Part cloudPart = { ".github/workflows/apps.yml", CLOUD_YML };

static int pick_phone(WCHAR *out)               /* which emulator; 0: none, or nothing was picked */
{
    static WCHAR last[60]; WCHAR names[12][60]; int n = phone_list(names, 12), i, c = 0; HMENU m; *out = 0; if (!n || !have_pack(1)) return 0; if (n > 1 && !testing) { m = CreatePopupMenu(); AppendMenuW(m, MF_STRING | MF_GRAYED, 900, L"Which emulator?"); menu_look(m, 0, 3); for (i = 0; i < n; i++) { AppendMenuW(m, MF_STRING | (!lstrcmpW(names[i], last) ? MF_CHECKED : 0), i + 1, names[i]); if (lstrcmpW(names[i], last)) menu_icon(m, G_PHONE); } c = show_menu(m, -(W - S(16)), S(66)); if (c < 1 || c > n) return -1; c--; } lstrcpyW(out, names[c]); lstrcpyW(last, out); return 1;
}
static int phone_room(void)                     /* the alert before an emulator starts */
{
    __int64 all, left, disk; WCHAR t[900], a[30], b[30], h[PATHS]; int n = 0; pc_memory(&all, &left); avd_home(h); disk = disk_free(h);
    if (!fast_emulator()) { if (phone_ask(L"The emulator can't start: \"Windows Hypervisor Platform\" is off.\n\nTick it in \"Turn Windows features on or off\" and restart the PC. Open that window now?", MB_YESNO | MB_ICONWARNING) && !testing) shell_open(0, L"OptionalFeatures.exe", 0); return 0; }
    size_text(left, a); size_text(disk, b); if (left < PHONE_RAM) n += _snwprintf(t + n, 300, L"Low memory: %s is free, and the emulator uses about 2.5 GB. The whole PC may get slow. Close other programs first, or use your own phone with a USB cable.\n\n", a); if (disk >= 0 && disk < MB_(3072)) n += _snwprintf(t + n, 300, L"Low disk space: %s is free, and the phone may write up to 2 GB.\n\n", b); if (!n) return 1; lstrcpyW(t + n, L"Start the emulator anyway?"); return phone_ask(t, MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2);
}
static void app_save(const WCHAR *dir) { int i; for (i = 0; i < nDocs; i++) if (docs[i]->path && dirty(docs[i]) && under(docs[i]->path, dir)) save_doc(docs[i], 0); }

static void app_start(int how)
{
    static const WCHAR *kinds[] = { L"", L"flutter", L"expo", L"native", L"gradle" }; WCHAR dir[PATHS], p[PATHS], what[40], avd[60], name[160]; char nm[160]; const WCHAR *end; int kind = app_find(dir), r; *avd = *name = 0;
    if (how == AC_TOOLS) { run_command(C_PHONES); return; }
    if (how == AC_START || how == AC_DEVICES || how == AC_LOG) {
        if (how == AC_START && !have_pack(1)) { phone_get(1); return; } if (how != AC_START && !adb_exe(p)) { phone_get(0); return; }
        if (how == AC_START) { r = pick_phone(avd); if (r < 0) return; if (!r) { if (our_pack(1) && !have_pack(2)) { phone_get(1); return; } say(L"There is no emulator phone yet. Make one in Android Studio: Device Manager > Create."); return; } if (!phone_room()) return; } phone_run(how == AC_START ? L"start" : how == AC_LOG ? L"log" : L"devices", *dir ? dir : root, avd, 0, 0); return;
    }
    if (!kind) { say(L"Open a Flutter, Expo, React Native or Android project first. File > New Project has templates."); return; }
    if (kind == AP_FLUTTER && how != AC_APPLE && how != AC_IPHONE && !on_path(L"flutter.bat", p)) { say(L"Flutter was not found on this PC. Settings > Apps and phones shows its size and its web page."); return; } if ((kind == AP_EXPO || kind == AP_NATIVE) && !on_path(L"npx.cmd", p)) { say(L"Node.js was not found on this PC. Install it from nodejs.org, then start Klyntiq again."); return; }
    if ((how == AC_WINDOWS || how == AC_EXE) && kind != AP_FLUTTER) { say(L"Only Flutter projects can be made into Windows apps here."); return; } if (how == AC_WEB && kind != AP_FLUTTER && kind != AP_EXPO) { say(L"This kind of project has no version for the browser."); return; }
    if (how == AC_IPHONE && kind != AP_EXPO) { say(kind == AP_GRADLE ? L"This is an Android project. For an iPhone, make a Flutter or Expo project." : L"Apple lets only a Mac put this app on an iPhone. \"Build for iPhone and Mac\" builds it on GitHub's Macs."); return; }
    if (how == AC_APPLE && kind != AP_FLUTTER && kind != AP_EXPO) { say(L"Building for Apple from here works for Flutter and Expo projects."); return; }
    if (kind == AP_FLUTTER ? file_says(dir, L"pubspec.yaml", "name", nm) : kind == AP_GRADLE && (file_says(dir, L"app\\build.gradle.kts", "applicationId", nm) || file_says(dir, L"app\\build.gradle", "applicationId", nm))) MultiByteToWideChar(CP_UTF8, 0, nm, -1, name, 160); if ((kind == AP_FLUTTER || kind == AP_GRADLE) && !*name) { say(L"The name of the app was not found in %s.", kind == AP_FLUTTER ? L"pubspec.yaml" : L"app\\build.gradle"); return; }
    app_save(dir);
    if (how == AC_APPLE && kind == AP_FLUTTER) {     /* the file that lets GitHub's Macs build it */
        WCHAR g[PATHS], top[PATHS]; if (git_dir(dir, g)) { folder_of(g, top); if (is_dir(g) && *leaf(g) == '.' && lstrcmpiW(top, dir)) { say(L"The app must be the top folder of its Git project for this."); return; } }
        if (!join(p, dir, L".github\\workflows\\apps.yml")) return; if (!is_file(p)) { if (!phone_ask(L"Apple's tools run only on a Mac. GitHub has Macs that can build the app for you.\n\nKlyntiq adds one file to the project: .github/workflows/apps.yml. Nothing is sent now. After you commit and push it, open your project on GitHub: Actions > Build apps > Run workflow.\n\nTo put the app on an iPhone or in the App Store you also need an Apple developer account.\n\nAdd the file?", MB_YESNO | MB_ICONINFORMATION)) return; if (!write_part(dir, &cloudPart, nm, nm, nm)) { say(L"The file could not be written."); return; } }
        open_file(p, 0); focus_text(); say(L"Commit and push this file, then on GitHub: Actions > Build apps > Run workflow."); return;
    }
    if (kind == AP_EXPO && (how == AC_APK || how == AC_APPLE) && !phone_ask(how == AC_APK ? L"Expo builds the app on its own computers.\n\nYour project is sent to expo.dev, and you need a free Expo account. The terminal asks you to sign in.\n\nGo on?" : L"Expo builds the app on its own Macs.\n\nYour project is sent to expo.dev. You need a free Expo account and a paid Apple developer account. The terminal asks you to sign in.\n\nGo on?", MB_YESNO | MB_ICONINFORMATION)) return;
    if (how == AC_ANDROID) { if (!adb_exe(p)) { phone_get(0); return; } r = pick_phone(avd); if (r < 0) return; }
    end = how == AC_ANDROID ? L"android" : how == AC_WINDOWS ? L"windows" : how == AC_IPHONE ? L"iphone" : how == AC_WEB ? L"web" : how == AC_APK ? L"apk" : how == AC_EXE ? L"exe" : L"apple"; _snwprintf(what, 40, L"%s-%s", kinds[kind], end); phone_run(what, dir, avd, name, 0);
    if (how == AC_IPHONE) say(L"Install the app \"Expo Go\" on your iPhone, then scan the code in the terminal with its camera. Both must use the same Wi-Fi.");
}
static void app_menu(int x, int y)
{
    static const WCHAR *kinds[] = { L"No app project is open", L"Flutter app", L"Expo app", L"React Native app", L"Android app" }; WCHAR dir[PATHS], s[200], p[PATHS], a[30]; int kind = app_find(dir), adb = adb_exe(p), emu = have_pack(1), c, i; HMENU m = CreatePopupMenu();
    static const struct { int how; const WCHAR *name; int icon, kinds; } it[] = { { AC_ANDROID, L"Run on Android", G_PHONE, 30 }, { AC_IPHONE, L"Run on iPhone", G_PHONE, 14 }, { AC_WINDOWS, L"Run on Windows", G_DESKTOP, 2 }, { AC_WEB, L"Run in the Browser", 0xE774, 6 }, { 0, 0, 0, 0 }, { AC_APK, L"Build for Android", 0, 30 }, { AC_EXE, L"Build for Windows", 0, 2 }, { AC_APPLE, L"Build for iPhone and Mac...", 0, 6 }, { 0, 0, 0, 0 } };
    if (kind) _snwprintf(s, 200, L"%s: %.80s", kinds[kind], leaf(dir)); else lstrcpyW(s, kinds[0]); AppendMenuW(m, MF_STRING | MF_GRAYED, 900, s); menu_look(m, 0, 3);
    for (i = 0; i < 9; i++) if (!it[i].how) AppendMenuW(m, MF_SEPARATOR, 0, 0); else { AppendMenuW(m, MF_STRING | (it[i].kinds >> kind & kind != 0 ? 0 : MF_GRAYED), it[i].how, it[i].name); menu_icon(m, it[i].icon); }
    if (emu) lstrcpyW(s, L"Start Emulator"); else { size_text(packs[1].zip + packs[2].zip + (have_pack(0) ? 0 : packs[0].zip), a); _snwprintf(s, 200, L"Get the Android Emulator...\t%s", a); } AppendMenuW(m, MF_STRING, AC_START, s); menu_icon(m, G_PHONE);
    if (adb) lstrcpyW(s, L"Show Connected Phones"); else { size_text(packs[0].zip, a); _snwprintf(s, 200, L"Get the USB Phone Tools...\t%s", a); } AppendMenuW(m, MF_STRING, AC_DEVICES, s); menu_icon(m, 0); if (adb) { AppendMenuW(m, MF_STRING, AC_LOG, L"Show Phone Log"); menu_icon(m, 0); }
    AppendMenuW(m, MF_STRING, AC_TOOLS, L"Tools and Sizes..."); menu_icon(m, 0xE713); c = show_menu(m, x, y); if (c && c < 900) app_start(c);
}
static void phone_button(int c)                 /* the buttons in Settings > Apps and phones */
{
    WCHAR p[PATHS]; switch (c) {
    case C_PHONES: if (!setOn || setSection != S_PHONES) { newOn = 0; setOn = 1; focusField = -1; focusAt = D ? AT_TEXT : AT_NONE; sugOn = 0; pick_section(S_PHONES); } else phone_measure(1); break;
    case C_USBTOOLS: if (!adb_exe(p)) phone_get(0); else if (have_pack(0) && our_pack(0)) phone_away(0); else { setOn = 0; app_start(AC_DEVICES); } break;
    case C_EMULATOR: if (!have_pack(1) || (our_pack(1) && !have_pack(2))) phone_get(1); else if (our_pack(1) || our_pack(2)) phone_away(1); else { setOn = 0; app_start(AC_START); } break;
    case C_FLUTTER: shell_open(0, L"https://docs.flutter.dev/install", 0); break;
    case C_STUDIO: shell_open(0, L"https://developer.android.com/studio", 0); break;
    } redraw();
}
