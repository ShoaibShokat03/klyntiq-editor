/* What TinyCC's small Windows headers leave out. */
#ifndef CP_UTF8
#define CP_ACP  0
#define CP_UTF8 65001
int WINAPI MultiByteToWideChar(UINT, DWORD, const char *, int, WCHAR *, int);
int WINAPI WideCharToMultiByte(UINT, DWORD, const WCHAR *, int, char *, int, const char *, BOOL *);
#ifndef ERROR_FILE_TOO_LARGE
#define ERROR_FILE_TOO_LARGE 223
#endif
#endif
