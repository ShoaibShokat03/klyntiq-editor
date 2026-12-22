/* One request to a web address, for the feedback box and the updates. */
static int net(const WCHAR *verb, const WCHAR *url, const WCHAR *head, char *body, int wait, char *got, int size, int *have, void (*step)(int))      /* the answer's status, 0: no answer, -1: this PC can't do it */
{
    const WCHAR *p = wcsstr(url, L"://"); WCHAR host[200]; int secure = !wcsncmp(url, L"https://", 8), port = secure ? 443 : 80, i = 0, n = body ? strlen(body) : 0, len = 0; void *s = 0, *c = 0, *r = 0; DWORD k, status = -1, z = 4;
    void *(WINAPI *Open)(const WCHAR *, DWORD, const WCHAR *, const WCHAR *, DWORD) = from_dll(L"winhttp.dll", "WinHttpOpen"), *(WINAPI *Connect)(void *, const WCHAR *, WORD, DWORD) = from_dll(L"winhttp.dll", "WinHttpConnect");
    void *(WINAPI *Request)(void *, const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR *, const WCHAR **, DWORD) = from_dll(L"winhttp.dll", "WinHttpOpenRequest"); BOOL (WINAPI *Times)(void *, int, int, int, int) = from_dll(L"winhttp.dll", "WinHttpSetTimeouts");
    BOOL (WINAPI *Send)(void *, const WCHAR *, DWORD, void *, DWORD, DWORD, DWORD_PTR) = from_dll(L"winhttp.dll", "WinHttpSendRequest"), (WINAPI *Answer)(void *, void *) = from_dll(L"winhttp.dll", "WinHttpReceiveResponse");
    BOOL (WINAPI *Read)(void *, void *, DWORD, DWORD *) = from_dll(L"winhttp.dll", "WinHttpReadData"), (WINAPI *Info)(void *, DWORD, const WCHAR *, void *, DWORD *, DWORD *) = from_dll(L"winhttp.dll", "WinHttpQueryHeaders"), (WINAPI *Close)(void *) = from_dll(L"winhttp.dll", "WinHttpCloseHandle");
    *got = 0; if (have) *have = 0; if (!Open || !Connect || !Request || !Times || !Send || !Answer || !Read || !Info || !Close || !p) return -1;
    for (p += 3; *p && *p != '/' && *p != ':' && i < 199; ) host[i++] = *p++; host[i] = 0; if (*p == ':') { port = _wtoi(p + 1); while (*p && *p != '/') p++; }
    if ((s = Open(L"Klyntiq", 0, 0, 0, 0)) && Times(s, 10000, 10000, 15000, wait) && (c = Connect(s, host, port, 0)) && (r = Request(c, verb, p, 0, 0, 0, secure ? 0x00800000 : 0))) {
        status = 0; if (Send(r, head, head ? -1 : 0, body, n, n, 0) && Answer(r, 0)) { Info(r, 19 | 0x20000000, 0, &status, &z, 0); while (len < size - 1 && Read(r, got + len, size - 1 - len < 65536 ? size - 1 - len : 65536, &k) && k) { len += k; if (step) step(len); } got[len] = 0; if (have) *have = len; }
    }
    if (r) Close(r); if (c) Close(c); if (s) Close(s); return status;
}
