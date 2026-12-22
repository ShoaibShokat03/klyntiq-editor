/* Puts an icon, a manifest and files inside an exe. Used by installer.bat:
   tcc -run pack.c target.exe icon.ico app.manifest [file1 file2 ...]        The files get the numbers 1, 2, ... */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#ifndef LANG_NEUTRAL
#define LANG_NEUTRAL 0
#endif

static BYTE *load(const char *name, int *n)
{
    FILE *f = fopen(name, "rb"); BYTE *b; if (!f) { printf("Can't read %s\n", name); exit(1); }
    fseek(f, 0, 2); *n = ftell(f); rewind(f); b = malloc(*n + 1); if ((int)fread(b, 1, *n, f) != *n) { printf("Can't read %s\n", name); exit(1); } fclose(f); return b;
}
static void put(HANDLE h, int type, int id, void *b, int n) { if (!UpdateResourceW(h, (WCHAR *)(INT_PTR)type, (WCHAR *)(INT_PTR)id, 1033, b, n)) { printf("Can't add part %d (error %d)\n", id, (int)GetLastError()); exit(1); } }

int main(int argc, char **argv)
{
    HANDLE h; BYTE *b, group[6 + 14 * 32]; int n, i, count; if (argc < 4) return 1;
    h = BeginUpdateResourceA(argv[1], FALSE); if (!h) { printf("Can't open %s\n", argv[1]); return 1; }
    b = load(argv[2], &n); count = *(WORD *)(b + 4); if (count > 32) return 1; memcpy(group, b, 6);
    for (i = 0; i < count; i++) { BYTE *e = b + 6 + 16 * i; memcpy(group + 6 + 14 * i, e, 12); *(WORD *)(group + 6 + 14 * i + 12) = i + 1; put(h, 3, i + 1, b + *(DWORD *)(e + 12), *(DWORD *)(e + 8)); }
    put(h, 14, 1, group, 6 + 14 * count);
    b = load(argv[3], &n); put(h, 24, 1, b, n);
    for (i = 4; i < argc; i++) { b = load(argv[i], &n); put(h, 10, i - 3, b, n); }
    if (!EndUpdateResourceW(h, FALSE)) { printf("Can't write %s (error %d)\n", argv[1], (int)GetLastError()); return 1; }
    return 0;
}
