/* Snippets: a short word and Tab become a piece of code. Included by main.c.
   Yours are in snippets.txt in the settings folder and win over these. $1, $2 are the places Tab goes to, ${1:name} has a text to start with, $0 is the last one. */

static const WCHAR snipText[] =
L"== JavaScript, TypeScript, HTML: log\nconsole.log($1);\n== JavaScript, TypeScript, HTML: fn\nfunction ${1:name}($2) {\n\t$0\n}\n== JavaScript, TypeScript, HTML: afn\nconst ${1:name} = ($2) => {\n\t$0\n};\n"
L"== JavaScript, TypeScript, HTML: for\nfor (let ${1:i} = 0; $1 < ${2:list}.length; $1++) {\n\t$0\n}\n== JavaScript, TypeScript, HTML: forof\nfor (const ${1:item} of ${2:list}) {\n\t$0\n}\n== JavaScript, TypeScript: imp\nimport ${2:name} from '${1:module}';\n"
L"== JavaScript, TypeScript: fetch\nconst response = await fetch('${1:/api}');\nif (!response.ok) throw new Error(response.statusText);\nconst ${2:data} = await response.json();\n$0\n== JavaScript, TypeScript, Java, C#: class\nclass ${1:Name} {\n\t$0\n}\n"
L"== JavaScript, TypeScript, HTML: try\ntry {\n\t$1\n} catch (error) {\n\t${2:console.error(error);}\n}\n"
L"== JavaScript, TypeScript, HTML, PHP, C, C++, C#, Java, Dart: if\nif (${1:condition}) {\n\t$0\n}\n== JavaScript, TypeScript, HTML, PHP, C, C++, C#, Java, Dart: ife\nif (${1:condition}) {\n\t$2\n} else {\n\t$0\n}\n== JavaScript, TypeScript, HTML, PHP, C, C++, C#, Java, Dart: while\nwhile (${1:condition}) {\n\t$0\n}\n"
L"== PHP: fn\nfunction ${1:name}($2)\n{\n\t$0\n}\n== PHP: pubf\npublic function ${1:name}($2)\n{\n\t$0\n}\n== PHP: foreach\nforeach ($${1:items} as $${2:item}) {\n\t$0\n}\n== PHP: for\nfor ($${1:i} = 0; $$1 < ${2:10}; $$1++) {\n\t$0\n}\n== PHP: class\nclass ${1:Name}\n{\n\tpublic function __construct($2)\n\t{\n\t\t$0\n\t}\n}\n"
L"== PHP: try\ntry {\n\t$1\n} catch (Exception $e) {\n\t$0\n}\n== PHP: dump\necho '<pre>';\nvar_dump($1);\necho '</pre>';\n== PHP: pdo\n$statement = $pdo->prepare('${1:SELECT * FROM users WHERE id = ?}');\n$statement->execute([$2]);\n$rows = $statement->fetchAll();\n$0\n"
L"== Python: def\ndef ${1:name}($2):\n\t${0:pass}\n== Python: class\nclass ${1:Name}:\n\tdef __init__(self$2):\n\t\t${0:pass}\n== Python: for\nfor ${1:item} in ${2:items}:\n\t${0:pass}\n== Python: if\nif ${1:condition}:\n\t${0:pass}\n== Python: try\ntry:\n\t${1:pass}\nexcept ${2:Exception} as error:\n\t${0:print(error)}\n== Python: with\nwith open(${1:path}, encoding=\"utf-8\") as ${2:file}:\n\t${0:pass}\n== Python: main\nif __name__ == \"__main__\":\n\t${0:main()}\n"
L"== HTML, PHP: html5\n<!DOCTYPE html>\n<html lang=\"en\">\n<head>\n\t<meta charset=\"UTF-8\">\n\t<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">\n\t<title>${1:Page}</title>\n</head>\n<body>\n\t$0\n</body>\n</html>\n== HTML, PHP: css\n<link rel=\"stylesheet\" href=\"${1:style.css}\">\n== HTML, PHP: js\n<script src=\"${1:app.js}\"></script>\n== HTML, PHP: img\n<img src=\"$1\" alt=\"$2\">\n== HTML, PHP: a\n<a href=\"${1:#}\">$2</a>\n"
L"== HTML, PHP: form\n<form action=\"$1\" method=\"${2:post}\">\n\t$0\n\t<button>Send</button>\n</form>\n== HTML, PHP: ul\n<ul>\n\t<li>$1</li>\n\t<li>$2</li>\n</ul>\n== HTML, PHP: table\n<table>\n\t<tr>\n\t\t<th>$1</th>\n\t</tr>\n\t<tr>\n\t\t<td>$2</td>\n\t</tr>\n</table>\n"
L"== CSS: flex\ndisplay: flex;\nalign-items: ${1:center};\njustify-content: ${2:center};\n== CSS: grid\ndisplay: grid;\ngrid-template-columns: repeat(${1:3}, 1fr);\ngap: ${2:16px};\n== CSS: media\n@media (max-width: ${1:768px}) {\n\t$0\n}\n"
L"== C, C++: main\nint main(int argc, char **argv)\n{\n\t$0\n\treturn 0;\n}\n== C, C++, C#, Java, Dart: for\nfor (int ${1:i} = 0; $1 < ${2:n}; $1++) {\n\t$0\n}\n== C, C++: inc\n#include <${1:stdio.h}>\n== C, C++: struct\nstruct ${1:Name} {\n\t$0\n};\n"
L"== C#: cw\nConsole.WriteLine($1);\n== C#: prop\npublic ${1:string} ${2:Name} { get; set; }\n== C#: foreach\nforeach (var ${1:item} in ${2:items}) {\n\t$0\n}\n== C#, Java: try\ntry {\n\t$1\n} catch (Exception e) {\n\t$0\n}\n== Java: main\npublic static void main(String[] args) {\n\t$0\n}\n== Java: sout\nSystem.out.println($1);\n"
L"== Go: main\npackage main\n\nfunc main() {\n\t$0\n}\n== Go: func\nfunc ${1:name}($2) $3{\n\t$0\n}\n== Go: iferr\nif err != nil {\n\t${1:return err}\n}\n== Go: for\nfor ${1:i} := 0; $1 < ${2:n}; $1++ {\n\t$0\n}\n== Rust: fn\nfn ${1:name}($2) {\n\t$0\n}\n== Rust: for\nfor ${1:item} in ${2:items} {\n\t$0\n}\n"
L"== Asaan: fn\nfn ${1:name}($2) {\n\t$0\n}\n== Asaan: for\nfor ${1:item} in ${2:items} {\n\t$0\n}\n== Asaan: if\nif ${1:condition} {\n\t$0\n}\n== Dart: main\nvoid main() {\n\t$0\n}\n== SQL: sel\nSELECT ${1:*} FROM ${2:table} WHERE ${3:id = 1};\n== SQL: ins\nINSERT INTO ${1:table} (${2:name}) VALUES (${3:'value'});\n== SQL: upd\nUPDATE ${1:table} SET ${2:name = 'value'} WHERE ${3:id = 1};\n";
static WCHAR *ownSnips; static FILETIME ownStamp;

static const WCHAR *snip_in(const WCHAR *s, const WCHAR *lang, const WCHAR *w, int n, int *len)      /* "== Language, Language: word", then the text up to the next == */
{
    while (s && *s) {
        const WCHAR *e, *body, *end, *c; int hit = 0, k = lstrlenW(lang); for (e = s; *e && *e != '\n'; e++) ; body = *e ? e + 1 : e; if (wcsncmp(s, L"== ", 3)) { s = body; continue; }
        for (end = body; *end && wcsncmp(end, L"== ", 3); ) { while (*end && *end != '\n') end++; if (*end) end++; }
        for (c = s + 3; c < e && *c != ':'; ) { const WCHAR *a = c; while (c < e && *c != ',' && *c != ':') c++; if ((c - a == k && !_wcsnicmp(a, lang, k)) || (c - a == 3 && !_wcsnicmp(a, L"all", 3))) hit = 1; while (c < e && (*c == ',' || *c == ' ')) c++; }
        if (hit && c < e) { const WCHAR *z = e; c++; while (c < z && *c == ' ') c++; while (z > c && z[-1] <= ' ') z--; if (z - c == n && !wcsncmp(c, w, n)) { while (end > body && (end[-1] == '\n' || end[-1] == '\r')) end--; *len = (int)(end - body); return *len ? body : 0; } } s = end;
    }
    return 0;
}
static const WCHAR *snip_find(const WCHAR *w, int n, int *len)
{
    WCHAR p[PATHS]; FILETIME t; const WCHAR *r, *lang = langs[D->lang].name; int k; if (join(p, dataDir, L"snippets.txt") && disk_stamp(p, &t)) { if (!ownSnips || CompareFileTime(&t, &ownStamp)) { WCHAR *a, *b; free(ownSnips); ownSnips = read_text(p, &k); ownStamp = t; if (ownSnips) { for (a = b = ownSnips; *a; a++) if (*a != '\r') *b++ = *a; *b = 0; } } } else { free(ownSnips); ownSnips = 0; }
    r = snip_in(ownSnips, lang, w, n, len); return r ? r : snip_in(snipText, lang, w, n, len);
}
static int snip_here(int *from)                 /* the word before the cursor, when it is a snippet */
{
    Pos p; Line *l; int s, len; if (!D || D->view || D->nCur != 1 || has_sel(D->cur)) return 0; p = D->cur[0].p; l = D->L + p.l; if (p.c < l->n && is_word(l->t[p.c])) return 0; for (s = p.c; s && is_word(l->t[s - 1]); s--) ; if (s == p.c || p.c - s > 40 || (s && (l->t[s - 1] == '.' || l->t[s - 1] == '>' || l->t[s - 1] == '-'))) return 0;
    if (!snip_find(l->t + s, p.c - s, &len)) return 0; if (line_tint(D, p.l) && !kept(tint[p.c - 1])) return 0; *from = s; return 1;
}
static void go_stop(int k)
{
    int i, first = 1; for (i = 0; i < nStops; i++) if (stops[i].k == k) { if (first) one_cur(D, stops[i].a, stops[i].b); else add_cur(D, stops[i].a, stops[i].b); first = 0; } stopAt = k; if (!k) nStops = 0; moved_caret();
}
static int step_stop(int back)
{
    int i, best = -1, in = 0; if (!nStops) return 0; if (stopDoc != D) { nStops = 0; return 0; } for (i = 0; i < nStops; i++) if (stops[i].k == stopAt && cmp(D->cur[0].p, stops[i].a) >= 0 && cmp(D->cur[0].p, stops[i].b) <= 0) in = 1; if (!in) { nStops = 0; return 0; }
    for (i = 0; i < nStops; i++) { int k = stops[i].k; if (k && (back ? k < stopAt && k > best : k > stopAt && (best < 0 || k < best))) best = k; } if (best < 0) { if (back) return 1; best = 0; } go_stop(best); return 1;
}
static int snip_start(void)
{
    int from, len, i, n = 0, cap = 0, k, l0, in, q, at0 = 0; const WCHAR *b, *def[10]; int nDef[10]; WCHAR *o = 0; Line *l; Pos p, a; Stop st[40]; int ns = 0; if (!snip_here(&from)) return 0; p = D->cur[0].p; l = D->L + p.l; l0 = p.l; b = snip_find(l->t + from, p.c - from, &len); in = indent_of(p.l); if (in > from) in = from; memset(nDef, 0, sizeof nDef);
    for (i = 0; i + 3 < len; i++) if (b[i] == '$' && b[i + 1] == '{' && digit(b[i + 2]) && b[i + 3] == ':') { int e = i + 4; while (e < len && b[e] != '}') e++; def[b[i + 2] - '0'] = b + i + 4; nDef[b[i + 2] - '0'] = e - i - 4; }
    a = pos(p.l, from);
#define PUT(c) (o = grow(o, n + 2, &cap, 2), o[n++] = (c))
    for (i = 0; i < len; i++) {
        if (b[i] == '\\' && i + 1 < len && b[i + 1] == '$') { PUT('$'); i++; continue; }
        if (b[i] == '$' && i + 1 < len && (digit(b[i + 1]) || (b[i + 1] == '{' && i + 2 < len && digit(b[i + 2])))) {
            k = digit(b[i + 1]) ? b[i + 1] - '0' : b[i + 2] - '0'; if (digit(b[i + 1])) i++; else while (i < len && b[i] != '}') i++; if (ns < 40) { st[ns].k = k; st[ns].a = after(a, o ? o : L"", n); } for (q = 0; q < nDef[k]; q++) PUT(def[k][q]); if (ns < 40) st[ns++].b = after(a, o ? o : L"", n); if (!k) at0 = 1; continue;
        }
        if (b[i] == '\t' && D->spaces) { for (q = 0; q < D->tab; q++) PUT(' '); continue; } PUT(b[i]); if (b[i] == '\n') for (q = 0; q < in; q++) PUT(D->L[l0].t[q]);
    }
    if (!at0 && ns < 40) { st[ns].k = 0; st[ns].a = st[ns].b = after(a, o ? o : L"", n); ns++; }
    nStops = 0; sugOn = 0; begin(D, G_OTHER); change(D, 0, a, p, o ? o : L"", n); finish(D); edited(); sugOn = 0; free(o); memcpy(stops, st, ns * sizeof *st); nStops = ns; stopDoc = D; stopAt = 0; for (i = k = 0; i < ns; i++) if (st[i].k && (!k || st[i].k < k)) k = st[i].k; go_stop(k); return 1;
}
static void edit_snippets(void)
{
    static const char start[] = "Your own snippets. Type the short word in a file and press Tab.\r\n\r\nEvery snippet starts with a line like the one below: two =, the languages (or all), a colon and the word.\r\n$1 and $2 are the places Tab goes to, ${1:text} has a text to start with, and $0 is where it ends.\r\nWhat you write here wins over the snippets of Klyntiq.\r\n\r\n== JavaScript, TypeScript: hello\r\nconsole.log('Hello ${1:name}');\r\n$0\r\n";
    WCHAR p[PATHS]; if (!join(p, dataDir, L"snippets.txt")) return; if (!is_file(p)) put_file(p, (const BYTE *)start, sizeof start - 1); if (open_file(p, 0)) focus_text();
}
