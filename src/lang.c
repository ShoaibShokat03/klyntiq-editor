/* Languages: which file is what, colouring line by line, and simple formatting.
   lex() colours one line and returns the state the next line starts in, so only changed lines are looked at again. */

enum { K_TEXT, K_WORD, K_FLOW, K_TYPE, K_FUNC, K_VAR, K_STR, K_NUM, K_REM, K_TAG, K_ATTR, K_ESC, K_HEAD, K_GONE, K_COUNT };
static const COLORREF ink[K_COUNT] = { RGB(212,212,212), RGB(86,156,214), RGB(197,134,192), RGB(78,201,176), RGB(220,220,170), RGB(156,220,254), RGB(206,145,120),
    RGB(181,206,168), RGB(106,153,85), RGB(86,156,214), RGB(156,220,254), RGB(215,186,125), RGB(86,156,214), RGB(241,110,100) };

enum { HASH = 1, SLASH = 2, BLOCK = 4, TICK = 8, TRIPLE = 16, DOLLAR = 32, NOCASE = 64, PREPROC = 128, REGEX = 256, DASH = 512, VERB = 1024, NOBACK = 2048, BRACES = 4096, ONEQUOTE = 8192, HOLES = 16384 };
enum { M_CODE, M_HTML, M_XML, M_CSS, M_JSON, M_MARK, M_KEY, M_PLAIN, M_IGNORE, M_DIFF, M_LOG, M_ROWS };      /* from M_MARK on: no program code */
typedef struct { const WCHAR *name, *ext; int mode, flags; const WCHAR *words, *flow, *rem, *names, *dbNames; } Lang;      /* names: ready-made functions, only for suggestions */

#define JSW L"const let var function class extends implements interface type enum new this super true false null undefined typeof instanceof in of void delete async static get set public private protected readonly abstract declare namespace as is keyof number string boolean any unknown never object symbol"
#define FLOW L"if else for while do switch case default break continue return try catch finally throw await yield import export from goto foreach"
enum { L_PLAIN, L_CS, L_JS, L_TS, L_PHP, L_HTML, L_CSS, L_JSON, L_PY };
static const Lang langs[] = {
    { L"Plain Text", L"txt", M_PLAIN, 0, L"", L"", 0 },
    { L"C#", L"cs csx", M_CODE, SLASH|BLOCK|PREPROC|VERB|BRACES, L"abstract as base bool byte char checked class const decimal delegate double enum event explicit extern false fixed float implicit in int interface internal is lock long namespace new null object operator out override params private protected public readonly record ref sbyte sealed short sizeof stackalloc static string struct this true typeof uint ulong unchecked unsafe ushort using var virtual void volatile async get set init partial where nameof dynamic required", FLOW L" when", L"//" },
    { L"JavaScript", L"js jsx mjs cjs es6", M_CODE, SLASH|BLOCK|TICK|REGEX|BRACES, JSW, FLOW, L"//" },
    { L"TypeScript", L"ts tsx mts cts", M_CODE, SLASH|BLOCK|TICK|REGEX|BRACES, JSW, FLOW, L"//" },
    { L"PHP", L"php phtml", M_HTML, BRACES|DOLLAR|SLASH|HASH|BLOCK|NOCASE, L"function class extends implements interface trait abstract final public private protected static const var new clone echo print true false null this self parent array int float string bool void mixed callable iterable namespace use as instanceof global isset empty unset list fn match enum readonly and or xor", FLOW L" elseif endif endforeach endfor endwhile require require_once include include_once exit die", L"//" },
    { L"HTML", L"html htm xhtml vue svelte astro hbs handlebars mustache ejs erb njk twig liquid jsp cshtml aspx", M_HTML, 0, L"", L"", L"<!--" },
    { L"CSS", L"css scss sass less pcss styl", M_CSS, BRACES, L"", L"", L"/*" },
    { L"JSON", L"json jsonc json5 webmanifest map ipynb geojson har arb avsc code-workspace babelrc eslintrc prettierrc", M_JSON, SLASH|BLOCK|BRACES, L"true false null", L"", L"//" },
    { L"Python", L"py pyw pyi", M_CODE, HASH|TRIPLE, L"def class lambda global nonlocal and or not in is True False None self cls int str float bool list dict set tuple bytes object", L"if elif else for while break continue return try except finally raise with as import from pass yield assert del async await match case", L"#" },
    { L"C", L"c h", M_CODE, SLASH|BLOCK|PREPROC|BRACES, L"auto char const double enum extern float inline int long register restrict short signed sizeof static struct typedef union unsigned void volatile bool true false NULL", L"if else for while do switch case default break continue return goto", L"//" },
    { L"C++", L"cpp cc cxx c++ hpp hxx hh ipp tpp ino cu", M_CODE, SLASH|BLOCK|PREPROC|BRACES, L"auto bool char class const constexpr delete double enum explicit extern false float friend inline int long mutable namespace new noexcept nullptr operator override private protected public short signed sizeof static struct template this true typedef typename union unsigned using virtual void volatile NULL", FLOW, L"//" },
    { L"Java", L"java", M_CODE, SLASH|BLOCK|BRACES, L"abstract boolean byte char class const double enum extends final float implements instanceof int interface long native new null package private protected public record short static strictfp super synchronized this throws transient true false var void volatile String", FLOW, L"//" },
    { L"Kotlin", L"kt kts", M_CODE, SLASH|BLOCK|TRIPLE|BRACES, L"class object interface fun val var data sealed enum open override private public internal protected companion init constructor this super true false null is in as by lateinit suspend package", FLOW L" when", L"//" },
    { L"Dart", L"dart", M_CODE, SLASH|BLOCK|TRIPLE|BRACES, L"abstract class const dynamic enum extends extension external factory final implements is late library mixin new null operator part required static super this true false typedef var void with int double num bool String List Map Set Future async get set", FLOW L" on rethrow", L"//" },
    { L"Go", L"go", M_CODE, SLASH|BLOCK|TICK|BRACES, L"chan const defer func go interface map package range select struct type var true false nil int int64 int32 uint8 string bool byte rune error float64 any make new len append", FLOW L" fallthrough", L"//" },
    { L"Rust", L"rs", M_CODE, SLASH|BLOCK|ONEQUOTE|BRACES, L"as const crate dyn enum extern false fn impl let mod move mut pub ref self Self static struct super trait true type unsafe use where i32 i64 u8 u32 u64 usize f32 f64 bool char str String", L"if else for while loop match break continue return async await", L"//" },
    { L"SQL", L"sql", M_CODE, DASH|BLOCK|NOCASE|NOBACK, L"select from where insert into values update set delete create alter drop table index view database primary key foreign references not null default unique auto_increment and or in is like between exists join left right inner outer full on as group by order having limit offset union all distinct case when then else end int varchar text date datetime decimal begin commit rollback engine charset if", L"", L"--" },
    { L"PowerShell", L"ps1 psm1 psd1", M_CODE, HASH|DOLLAR|NOCASE|NOBACK|BRACES, L"function param filter class enum using begin process end", L"if elseif else for foreach while do until switch break continue return try catch finally throw exit in", L"#" },
    { L"Batch", L"bat cmd", M_PLAIN, 0, L"", L"", L"rem " },
    { L"Shell", L"sh bash zsh ksh", M_CODE, HASH|DOLLAR, L"echo export local readonly function source alias set unset cd test", L"if then elif else fi for in do done while until case esac break continue return exit", L"#" },
    { L"XML", L"xml svg xaml csproj vbproj fsproj vcxproj props targets nuspec config manifest resx plist xsd xsl xslt wsdl rss atom gpx kml storyboard xib axml dtd", M_XML, 0, L"", L"", L"<!--" },
    { L"YAML", L"yml yaml", M_KEY, HASH, L"true false null yes no", L"", L"#" },
    { L"INI", L"ini conf cfg cnf properties editorconfig desktop service inf reg url", M_KEY, HASH, L"true false", L"", L"#" },
    { L"Markdown", L"md markdown mdx mdown mkd rmd", M_MARK, 0, L"", L"", 0 },
    { L"Asaan", L"an", M_CODE, SLASH|BLOCK|TRIPLE|BRACES|HOLES, L"let var fn class interface enum extends implements override private secret this super true false null async server page view api table of theme style state computed watch allow public fails test GET POST PUT PATCH DELETE int float decimal bool string bytes", L"if else for while in match break continue return try catch fail await import from export", L"//",
        L"heading text title link raw goTo print expect html sql PublicError db.all db.one db.insert db.run", L"all one insert run" },      /* new languages go to the end: the session file keeps their numbers */
    { L"Env", L"env", M_KEY, HASH, L"true false", L"", L"#" },
    { L"TOML", L"toml", M_KEY, HASH, L"true false", L"", L"#" },
    { L"Git", L"gitignore gitattributes gitkeep dockerignore npmignore eslintignore prettierignore vercelignore gcloudignore hgignore", M_IGNORE, HASH, L"", L"", L"#" },
    { L"Diff", L"diff patch rej", M_DIFF, 0, L"", L"", 0 },
    { L"Log", L"log", M_LOG, 0, L"", L"", 0 },
    { L"CSV", L"csv tsv", M_ROWS, 0, L"", L"", 0 },
    { L"Database", L"db sqlite sqlite3 db3", M_ROWS, 0, L"", L"", 0 },
    { L"Dockerfile", L"dockerfile containerfile", M_CODE, HASH|DOLLAR, L"AS as", L"FROM RUN CMD LABEL EXPOSE ENV ADD COPY ENTRYPOINT VOLUME USER WORKDIR ARG ONBUILD STOPSIGNAL HEALTHCHECK SHELL MAINTAINER", L"#" },
    { L"Makefile", L"mk mak make", M_CODE, HASH|DOLLAR, L"PHONY SUFFIXES DEFAULT export unexport override define endef vpath", L"ifeq ifneq ifdef ifndef else endif include", L"#" },
    { L"CMake", L"cmake", M_CODE, HASH|DOLLAR|NOCASE, L"cmake_minimum_required project add_executable add_library add_subdirectory add_custom_command add_custom_target add_definitions add_test target_link_libraries target_include_directories target_compile_options target_compile_definitions target_sources set unset option message find_package find_library find_path include include_directories link_directories install configure_file file string list math on off true false public private interface static shared required version languages", L"if elseif else endif foreach endforeach while endwhile function endfunction macro endmacro return break", L"#" },
    { L"Ruby", L"rb rake gemspec ru", M_CODE, HASH, L"def class module self super nil true false and or not in alias undef attr_accessor attr_reader attr_writer private protected public new lambda proc require require_relative include extend puts print", L"if elsif else unless case when then while until for do end begin rescue ensure raise return break next redo retry yield", L"#" },
    { L"Swift", L"swift", M_CODE, SLASH|BLOCK|TRIPLE|BRACES, L"actor any associatedtype class deinit enum extension fileprivate func import indirect init inout internal let mutating nonmutating open operator override private protocol public rethrows some static struct subscript super self Self typealias var weak unowned lazy final convenience required true false nil is as in Int Double Float Bool String Character Array Dictionary Set Optional Void Any", L"if else guard for while repeat switch case default break continue fallthrough return throw throws try catch do defer async await where", L"//" },
    { L"Lua", L"lua luau", M_CODE, DASH, L"function local nil true false and or not self require print pairs ipairs type tostring tonumber table string math", L"if then elseif else end for in do while repeat until break return goto", L"--" },
    { L"Perl", L"pl pm t", M_CODE, HASH|DOLLAR, L"my our local sub use no package require undef defined ref bless print printf say push pop shift unshift keys values each open close chomp join split map grep sort strict warnings and or not eq ne lt gt le ge cmp", L"if elsif else unless while until for foreach do last next redo return die eval", L"#" },
    { L"R", L"r", M_CODE, HASH, L"function TRUE FALSE NULL NA NaN Inf library require c list matrix data.frame factor print paste", L"if else for while repeat in next break return", L"#" },
    { L"Scala", L"scala sc sbt", M_CODE, SLASH|BLOCK|TRIPLE|BRACES, L"abstract class def enum extends extension final given implicit import lazy new null object override package private protected sealed super this trait true false type using val var with Int Long Double Float Boolean String Char Unit Any List Map Set Option Seq", L"if then else for while do match case try catch finally throw return yield end", L"//" },
    { L"Groovy", L"groovy gradle gvy", M_CODE, SLASH|BLOCK|TRIPLE|BRACES, L"abstract as boolean byte char class def double enum extends final float implements import in instanceof int interface long new null package private protected public short static super this trait true false var void String pipeline agent stages stage steps environment post plugins dependencies repositories", FLOW, L"//" },
    { L"Objective-C", L"m mm", M_CODE, SLASH|BLOCK|PREPROC|BRACES, L"interface implementation property protocol end class selector synthesize dynamic autoreleasepool synchronized self super nil Nil YES NO BOOL id instancetype nonatomic atomic strong weak copy assign readonly readwrite auto char const double enum extern float int long short signed sizeof static struct typedef union unsigned void NSString NSArray NSDictionary NSInteger", FLOW, L"//" },
    { L"Elixir", L"ex exs", M_CODE, HASH|TRIPLE, L"def defp defmodule defstruct defmacro defimpl defprotocol alias import require use true false nil and or not in fn when", L"if else unless cond case do end for with receive after try rescue catch raise throw", L"#" },
    { L"Haskell", L"hs", M_CODE, DASH|ONEQUOTE, L"module import qualified as hiding data type newtype class instance deriving where let in infix infixl infixr forall True False Int Integer Double Bool Char String Maybe Either IO", L"if then else case of do return", L"--" },
    { L"Zig", L"zig", M_CODE, SLASH|BRACES, L"const var fn pub struct enum union error comptime inline extern export packed align test undefined null true false usize isize u8 u16 u32 u64 i8 i16 i32 i64 f32 f64 bool void type anytype and or", L"if else for while switch break continue return try catch defer errdefer orelse unreachable async await", L"//" },
    { L"Solidity", L"sol", M_CODE, SLASH|BLOCK|BRACES, L"pragma solidity contract interface library abstract is using import struct enum event error modifier function constructor fallback receive mapping address bool string bytes bytes32 uint uint8 uint256 int int256 public private internal external view pure payable virtual override memory storage calldata constant immutable indexed returns true false this super new delete emit", L"if else for while do break continue return try catch revert require assert throw", L"//" },
    { L"GraphQL", L"graphql gql", M_CODE, HASH|TRIPLE|BRACES, L"type input interface union enum scalar schema directive extend implements query mutation subscription fragment on true false null Int Float String Boolean ID", L"", L"#" },
    { L"Protobuf", L"proto", M_CODE, SLASH|BLOCK|BRACES, L"syntax package import option message enum service rpc returns stream repeated optional required oneof map reserved extend extensions to max public weak true false double float int32 int64 uint32 uint64 sint32 sint64 fixed32 fixed64 bool string bytes", L"", L"//" },
    { L"Prisma", L"prisma", M_CODE, SLASH|BRACES, L"model enum datasource generator type provider url env true false String Int BigInt Float Decimal Boolean DateTime Json Bytes id unique default relation map updatedAt now autoincrement uuid cuid", L"", L"//" },
    { L"Terraform", L"tf tfvars hcl", M_CODE, HASH|SLASH|BLOCK|BRACES, L"resource data variable output module provider terraform locals backend required_providers required_version source version count depends_on lifecycle true false null string number bool list map set object any var local each self", L"for for_each in if dynamic", L"#" },
};
#define N_LANGS (sizeof langs / sizeof *langs)
#define L_ASAAN 24
#define L_DB 31
static int lang_named(const WCHAR *name) { int i; for (i = 0; i < (int)N_LANGS; i++) if (!lstrcmpW(langs[i].name, name)) return i; return 0; }

/* files that are known by their whole name */
static const struct { const WCHAR *files, *lang; } known[] = {
    { L"dockerfile containerfile", L"Dockerfile" }, { L"makefile gnumakefile", L"Makefile" }, { L"cmakelists.txt", L"CMake" }, { L"gemfile rakefile podfile vagrantfile fastfile brewfile", L"Ruby" }, { L"jenkinsfile", L"Groovy" }, { L"go.mod go.work", L"Go" },
    { L".prettierrc .babelrc .eslintrc .stylelintrc .swcrc .jshintrc .watchmanconfig .firebaserc composer.lock pipfile.lock deno.lock bun.lock flake.lock", L"JSON" }, { L"cargo.lock poetry.lock uv.lock pdm.lock pipfile", L"TOML" }, { L".clang-format .clang-tidy .clangd .gemrc yarn.lock pubspec.lock procfile", L"YAML" },
    { L".npmrc .yarnrc .nvmrc .gitconfig .gitmodules .editorconfig .htaccess .flake8 .pylintrc .coveragerc .curlrc .wgetrc config hosts requirements.txt constraints.txt", L"INI" }, { L".bashrc .bash_profile .bash_aliases .bash_logout .profile .zshrc .zprofile .zshenv .envrc gradlew pre-commit pre-push commit-msg post-merge", L"Shell" },
    { L"commit_editmsg merge_msg tag_editmsg codeowners robots.txt", L"Git" }, { L"readme changelog contributing", L"Markdown" },
};

static int list_has(const WCHAR *list, const WCHAR *w, int n, int nocase)
{
    while (*list) {
        const WCHAR *e = list; while (*e && *e != ' ') e++;
        if (e - list == n && !(nocase ? _wcsnicmp(list, w, n) : wcsncmp(list, w, n))) return 1;
        list = *e ? e + 1 : e;
    }
    return 0;
}

static int lang_of(const WCHAR *path)
{
    const WCHAR *dot, *name; int i;
    if (!path) return L_PLAIN;
    name = wcsrchr(path, '\\'); name = name ? name + 1 : path; dot = wcsrchr(name, '.');
    for (i = 0; i < (int)(sizeof known / sizeof *known); i++) if (list_has(known[i].files, name, lstrlenW(name), 1)) return lang_named(known[i].lang);
    if (!_wcsnicmp(name, L".env.", 5) || !_wcsnicmp(name, L".env-", 5)) return lang_named(L"Env");          /* .env.local, .env.production */
    if (!_wcsnicmp(name, L"dockerfile.", 11) && lstrcmpiW(dot, L".dockerignore")) return lang_named(L"Dockerfile"); if (!_wcsnicmp(name, L"makefile.", 9)) return lang_named(L"Makefile");
    if (!dot) return L_PLAIN;
    for (i = 0; i < (int)N_LANGS; i++) if (list_has(langs[i].ext, dot + 1, lstrlenW(dot + 1), 1)) return i;
    return L_PLAIN;
}

/* every language's words in one small hash table, built on first use */
typedef struct { const WCHAR *w; int n, lang, kind; } Word;
static Word words[4096]; static BYTE wordsReady[N_LANGS];
static unsigned hash_word(const WCHAR *w, int n, int lang) { unsigned h = lang * 7919; while (n--) { WCHAR c = *w++; if (c >= 'A' && c <= 'Z') c += 32; h = h * 31 + c; } return h & 4095; }
static void add_words(int lang, const WCHAR *s, int kind)
{
    while (*s) {
        const WCHAR *e = s; unsigned h; while (*e && *e != ' ') e++;
        h = hash_word(s, (int)(e - s), lang); while (words[h].w) h = (h + 1) & 4095;
        words[h].w = s; words[h].n = (int)(e - s); words[h].lang = lang; words[h].kind = kind;
        s = *e ? e + 1 : e;
    }
}
static int word_kind(int lang, const WCHAR *w, int n)
{
    unsigned h; int nc = langs[lang].flags & NOCASE;
    if (!wordsReady[lang]) { wordsReady[lang] = 1; add_words(lang, langs[lang].flow, K_FLOW); add_words(lang, langs[lang].words, K_WORD); }
    for (h = hash_word(w, n, lang); words[h].w; h = (h + 1) & 4095)
        if (words[h].lang == lang && words[h].n == n && !(nc ? _wcsnicmp(words[h].w, w, n) : wcsncmp(words[h].w, w, n))) return words[h].kind;
    return 0;
}

static void paint(BYTE *o, int a, int b, int k) { while (a < b) o[a++] = k; }
static int at_text(const WCHAR *t, int n, int i, const WCHAR *s) { int k = lstrlenW(s); return i + k <= n && !_wcsnicmp(t + i, s, k); }
static int letter(WCHAR c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' || c >= 0x80; }
static int digit(WCHAR c) { return c >= '0' && c <= '9'; }

/* Asaan: a value inside text, "Hello {name}". Gives the place of the closing bracket, or -1. */
static int hole_end(const WCHAR *t, int i, int n)
{
    int depth = 1, in = 0, k;
    for (; i < n; i++) {
        if (t[i] == '\\') { i++; continue; }
        if (in) { if (t[i] == '"') in = 0; else if (t[i] == '{' && (k = hole_end(t, i + 1, n)) >= 0) i = k; continue; }
        if (t[i] == '"') in = 1; else if (t[i] == '{') depth++; else if (t[i] == '}' && !--depth) return i;
    }
    return -1;
}
static int code(int lang, int *mode, const WCHAR *t, int i, int n, BYTE *o, const WCHAR *stop);
static int in_text(int lang, const WCHAR *t, int i, int n, BYTE *o)      /* one step inside text that can hold values */
{
    int e, m = 0; if (t[i] == '\\' && i + 1 < n) { o[i] = o[i + 1] = K_ESC; return i + 2; }
    if (t[i] == '{' && (e = hole_end(t, i + 1, n)) >= 0) { o[i] = o[e] = K_ESC; code(lang, &m, t, i + 1, e, o, 0); return e + 1; }
    o[i] = K_STR; return i + 1;
}

/* one step inside html"..." (kind 6) or sql"..." (kind 7). in: 0 between tags, 1 comment, 2 inside a tag, 3 and 4 a value in quotes there */
static int rich_text(int lang, int kind, int *in, const WCHAR *t, int i, int n, BYTE *o)
{
    int s = i, k; if (t[i] == '\\' || (t[i] == '{' && hole_end(t, i + 1, n) >= 0)) return in_text(lang, t, i, n, o);
    if (kind == 7) {
        if (letter(t[i])) { while (i < n && is_word(t[i])) i++; k = lang_named(L"SQL"); paint(o, s, i, word_kind(k, t + s, i - s) ? K_WORD : K_STR); return i; }
        if (digit(t[i])) { while (i < n && (digit(t[i]) || t[i] == '.')) i++; paint(o, s, i, K_NUM); return i; }
    } else if (*in == 1 || (!*in && at_text(t, n, i, L"<!--"))) { *in = 1; if (at_text(t, n, i, L"-->")) { paint(o, i, i + 3, K_REM); *in = 0; return i + 3; } o[i] = K_REM; return i + 1; }
    else if (!*in && t[i] == '<' && i + 1 < n && (letter(t[i + 1]) || t[i + 1] == '/' || t[i + 1] == '!')) { i += 2; while (i < n && (is_word(t[i]) || t[i] == '-')) i++; paint(o, s, i, K_TAG); *in = 2; return i; }
    else if (*in == 2) {
        if (t[i] == '>') { o[i] = K_TAG; *in = 0; return i + 1; } if (t[i] == '"' || t[i] == '\'') *in = t[i] == '"' ? 3 : 4;
        else if (letter(t[i])) { while (i < n && (is_word(t[i]) || t[i] == '-' || t[i] == ':')) i++; paint(o, s, i, K_ATTR); return i; }
    } else if (*in > 2 && t[i] == (*in == 3 ? '"' : '\'')) *in = 2;
    o[i] = K_STR; return i + 1;
}
static int text_kind(const WCHAR *t, int i)     /* the word before the quote at i: html"...", sql"...", sql.postgres"..." */
{
    int s = i, n; while (s && is_word(t[s - 1])) s--; n = i - s;
    return n == 4 && !wcsncmp(t + s, L"html", 4) ? 6 : n && list_has(L"sql postgres mysql sqlite", t + s, n, 0) ? 7 : 3;
}

/* code. mode: 0 normal, 1 in a block comment, 2 `...`, 3 and 4 triple quotes, 5 C# @"...", 6 and 7 Asaan html""" and sql""" with the place in the page in the bits above. Stops at `stop` if given. */
static int code(int lang, int *mode, const WCHAR *t, int i, int n, BYTE *o, const WCHAR *stop)
{
    int f = langs[lang].flags, s; WCHAR last = 0;
    while (i < n) {
        WCHAR c = t[i]; s = i;
        if (stop && *mode < 2 && at_text(t, n, i, stop)) return i;
        if (*mode == 1) { while (i < n && !(t[i] == '*' && i + 1 < n && t[i + 1] == '/')) i++; if (i < n) { i += 2; *mode = 0; } paint(o, s, i, K_REM); continue; }
        if (*mode == 2) { while (i < n && t[i] != '`') i += t[i] == '\\' ? 2 : 1; if (i > n) i = n; if (i < n) { i++; *mode = 0; } paint(o, s, i, K_STR); last = '"'; continue; }
        if ((*mode & 15) > 5) { int kind = *mode & 15, in = *mode >> 4; while (i < n && !at_text(t, n, i, L"\"\"\"")) i = rich_text(lang, kind, &in, t, i, n, o); *mode = kind | in << 4; if (i < n) { paint(o, i, i + 3, K_STR); i += 3; *mode = 0; } last = '"'; continue; }
        if (*mode == 3 || *mode == 4) { WCHAR q = *mode == 3 ? '"' : '\''; while (i < n && !(t[i] == q && i + 2 < n && t[i + 1] == q && t[i + 2] == q)) if (f & HOLES) s = i = in_text(lang, t, i, n, o); else i++; if (i < n) { i += 3; *mode = 0; } paint(o, s, i, K_STR); last = '"'; continue; }
        if (*mode == 5) { while (i < n) { if (t[i] == '"') { if (i + 1 < n && t[i + 1] == '"') i++; else { i++; *mode = 0; break; } } i++; } if (i > n) i = n; paint(o, s, i, K_STR); last = '"'; continue; }
        if (c == ' ' || c == '\t') { o[i++] = K_TEXT; continue; }
        if (((f & SLASH) && c == '/' && i + 1 < n && t[i + 1] == '/') || ((f & HASH) && c == '#' && !(lang == L_PHP && i + 1 < n && t[i + 1] == '[')) || ((f & DASH) && c == '-' && i + 1 < n && t[i + 1] == '-')) {
            while (i < n && !(stop && at_text(t, n, i, stop))) i++;
            paint(o, s, i, K_REM); continue;
        }
        if ((f & BLOCK) && c == '/' && i + 1 < n && t[i + 1] == '*') { *mode = 1; o[i] = o[i + 1] = K_REM; i += 2; continue; }
        if ((f & PREPROC) && c == '#' && !last) { i++; while (i < n && (t[i] == ' ' || letter(t[i]))) i++; paint(o, s, i, K_FLOW); last = 'a'; continue; }
        if ((f & TICK) && c == '`') { *mode = 2; o[i++] = K_STR; continue; }
        if ((f & VERB) && (c == '@' || c == '$') && i + 1 < n && (t[i + 1] == '"' || ((t[i + 1] == '@' || t[i + 1] == '$') && i + 2 < n && t[i + 2] == '"'))) {
            int verbatim = c == '@' || t[i + 1] == '@'; i += t[i + 1] == '"' ? 1 : 2; paint(o, s, i, K_STR);
            if (verbatim) { *mode = 5; o[i++] = K_STR; continue; }
            c = '"'; s = i;
        }
        if (c == '"' || c == '\'') {
            if ((f & TRIPLE) && i + 2 < n && t[i + 1] == c && t[i + 2] == c) { *mode = c != '"' ? 4 : f & HOLES ? text_kind(t, i) : 3; paint(o, i, i + 3, K_STR); i += 3; continue; }
            if (c == '\'' && (f & ONEQUOTE) && !(i + 2 < n && (t[i + 1] == '\\' || t[i + 2] == '\''))) { o[i++] = K_TEXT; continue; }      /* Rust lifetime */
            { int kind = f & HOLES ? text_kind(t, i) : 3, in = 0; o[i++] = K_STR; if (kind > 5) while (i < n && t[i] != c) i = rich_text(lang, kind, &in, t, i, n, o); }
            while (i < n && t[i] != c) {
                if (f & HOLES) { i = in_text(lang, t, i, n, o); continue; }
                if (t[i] == '\\' && !(f & NOBACK) && i + 1 < n) { o[i] = o[i + 1] = K_ESC; i += 2; } else o[i++] = K_STR;
            }
            if (i < n) o[i++] = K_STR;
            last = '"'; continue;
        }
        if (digit(c) || (c == '.' && i + 1 < n && digit(t[i + 1]))) { while (i < n && (is_word(t[i]) || t[i] == '.')) i++; paint(o, s, i, K_NUM); last = '0'; continue; }
        if ((f & DOLLAR) && c == '$') { i++; while (i < n && is_word(t[i])) i++; paint(o, s, i, K_VAR); last = 'a'; continue; }
        if (c == '@' && i + 1 < n && letter(t[i + 1])) { i++; while (i < n && is_word(t[i])) i++; paint(o, s, i, K_FUNC); last = 'a'; continue; }
        if (letter(c) || c == '$') {
            int k, e; while (i < n && is_word(t[i])) i++; if (c == '$' && (f & DOLLAR) && i == s + 1 && i < n && t[i] == '#') while (++i < n && is_word(t[i])) ;      /* $# and $#list */
            k = last == '.' ? 0 : word_kind(lang, t + s, i - s);
            for (e = i; e < n && t[e] == ' '; e++) ;
            if (!k) k = e < n && t[e] == '(' ? K_FUNC : c >= 'A' && c <= 'Z' && last != '.' && !(f & NOCASE) ? K_TYPE : K_VAR;
            paint(o, s, i, k); last = k == K_FLOW ? '(' : 'a'; continue;
        }
        if ((f & REGEX) && c == '/' && last != 'a' && last != '0' && last != '"' && last != ')' && last != ']') {
            int e = i + 1, set = 0; while (e < n && (t[e] != '/' || set)) { if (t[e] == '\\') e++; else if (t[e] == '[') set = 1; else if (t[e] == ']') set = 0; e++; }
            if (e < n) { e++; while (e < n && letter(t[e])) e++; paint(o, i, e, K_ESC); i = e; last = '"'; continue; }
        }
        if ((f & REGEX) && c == '<' && i + 1 < n && (t[i + 1] == '/' ? i + 2 < n && (letter(t[i + 2]) || t[i + 2] == '>') : letter(t[i + 1]) && ((last != 'a' && last != '0' && last != ')') || t[i - 1] == ' '))) {   /* JSX */
            o[i++] = K_TEXT; if (t[i] == '/') o[i++] = K_TEXT; s = i;
            while (i < n && (is_word(t[i]) || t[i] == '.' || t[i] == '-')) i++;
            paint(o, s, i, s < i && t[s] >= 'A' && t[s] <= 'Z' ? K_TYPE : K_TAG); last = 'a'; continue;
        }
        o[i++] = K_TEXT; last = c;
    }
    return i;
}

/* CSS. mode: 0 selectors, 1 comment there, 2 inside { }, 3 comment there */
static int css(int *mode, const WCHAR *t, int i, int n, BYTE *o, const WCHAR *stop)
{
    int value = 0, s;
    while (i < n) {
        WCHAR c = t[i]; s = i;
        if (stop && at_text(t, n, i, stop)) return i;
        if (*mode & 1) { while (i < n && !(t[i] == '*' && i + 1 < n && t[i + 1] == '/')) i++; if (i < n) { i += 2; *mode &= ~1; } paint(o, s, i, K_REM); continue; }
        if (c == '/' && i + 1 < n && t[i + 1] == '*') { *mode |= 1; o[i] = o[i + 1] = K_REM; i += 2; continue; }
        if (c == '{') { *mode = 2; value = 0; o[i++] = K_TEXT; continue; }
        if (c == '}') { *mode = 0; value = 0; o[i++] = K_TEXT; continue; }
        if (c == ';') { value = 0; o[i++] = K_TEXT; continue; }
        if (c == '"' || c == '\'') { i++; while (i < n && t[i] != c) i += t[i] == '\\' ? 2 : 1; if (i > n) i = n; if (i < n) i++; paint(o, s, i, K_STR); continue; }
        if (c == '@') { i++; while (i < n && (is_word(t[i]) || t[i] == '-')) i++; paint(o, s, i, K_FLOW); value = 1; continue; }
        if (c == ':' && *mode == 2) { value = 1; o[i++] = K_TEXT; continue; }
        if (*mode == 2 || value) {
            if (c == '#' || digit(c)) { i++; while (i < n && (is_word(t[i]) || t[i] == '.' || t[i] == '%')) i++; paint(o, s, i, K_NUM); continue; }
            if (letter(c) || c == '-') { int e; i++; while (i < n && (is_word(t[i]) || t[i] == '-')) i++; for (e = i; e < n && t[e] == ' '; e++) ; paint(o, s, i, value ? (e < n && t[e] == '(' ? K_FUNC : K_STR) : e < n && t[e] == ':' ? K_ATTR : K_ESC); continue; }
            o[i++] = K_TEXT; continue;
        }
        o[i++] = c == ',' || c == '>' || c == ' ' ? K_TEXT : K_ESC;
    }
    return i;
}

/* HTML. state: bits 0-3 mode of the inner language, bits 4-7 region, bits 8-9 open quote */
enum { H_TEXT, H_REM, H_TAG, H_TAG_JS, H_TAG_CSS, H_JS, H_CSS, H_PHP };
static int html(int xml, int st, const WCHAR *t, int n, BYTE *o)
{
    int i = 0, mode = st & 15, at = st >> 4 & 15, quote = st >> 8 & 3, s, back = H_TEXT;
    while (i < n) {
        s = i;
        if (at == H_REM) { while (i < n && !at_text(t, n, i, L"-->")) i++; if (i < n) { i += 3; at = H_TEXT; } paint(o, s, i, K_REM); continue; }
        if (at == H_PHP) { i = code(L_PHP, &mode, t, i, n, o, L"?>"); if (i < n) { o[i] = o[i + 1] = K_TAG; i += 2; at = back; mode = 0; back = H_TEXT; } continue; }
        if (at == H_JS) { i = code(L_JS, &mode, t, i, n, o, L"</script"); if (i < n) { at = H_TEXT; mode = 0; } continue; }
        if (at == H_CSS) { i = css(&mode, t, i, n, o, L"</style"); if (i < n) { at = H_TEXT; mode = 0; } continue; }
        if (!xml && (at_text(t, n, i, L"<?php") || at_text(t, n, i, L"<?="))) { back = quote ? H_TEXT : at; i += t[i + 2] == '=' ? 3 : 5; paint(o, s, i, K_TAG); at = H_PHP; mode = 0; quote = 0; continue; }
        if (at == H_TEXT) {
            if (at_text(t, n, i, L"<!--")) { at = H_REM; continue; }
            if (t[i] == '<' && i + 1 < n && (letter(t[i + 1]) || t[i + 1] == '/' || t[i + 1] == '!' || t[i + 1] == '?')) {
                i++; while (i < n && !is_word(t[i])) i++;
                paint(o, s, i, K_TEXT); at = H_TAG; s = i;
                if (!xml && t[s - 1] != '/') { if (at_text(t, n, s, L"script")) at = H_TAG_JS; else if (at_text(t, n, s, L"style")) at = H_TAG_CSS; }
                while (i < n && (is_word(t[i]) || t[i] == '-' || t[i] == ':' || t[i] == '.')) i++;
                paint(o, s, i, K_TAG); continue;
            }
            if (t[i] == '&') { int e = i; while (e < n && e < i + 10 && t[e] != ';' && t[e] != ' ') e++; if (e < n && t[e] == ';') { i = e + 1; paint(o, s, i, K_ESC); continue; } }
            o[i++] = K_TEXT; continue;
        }
        if (quote) { WCHAR q = quote == 1 ? '"' : '\''; while (i < n && t[i] != q && !(!xml && at_text(t, n, i, L"<?"))) i++; if (i < n && t[i] == q) { i++; quote = 0; } paint(o, s, i, K_STR); if (i == s) o[i++] = K_STR; continue; }
        if (t[i] == '>') { o[i] = K_TEXT; at = at == H_TAG_JS && !(i && t[i - 1] == '/') ? H_JS : at == H_TAG_CSS ? H_CSS : H_TEXT; mode = 0; i++; continue; }
        if (t[i] == '"' || t[i] == '\'') { quote = t[i] == '"' ? 1 : 2; o[i++] = K_STR; continue; }
        if (is_word(t[i]) || t[i] == '@' || t[i] == ':') { while (i < n && (is_word(t[i]) || t[i] == '-' || t[i] == ':' || t[i] == '@' || t[i] == '.')) i++; paint(o, s, i, K_ATTR); continue; }
        o[i++] = K_TEXT;
    }
    return mode | at << 4 | quote << 8;
}

static int lex(int lang, int st, const WCHAR *t, int n, BYTE *o)
{
    const Lang *g = langs + lang; int i = 0, s;
    if (n > 20000) { memset(o, 0, 20000); return st; }              /* a minified line: colouring it would only slow things down */
    switch (g->mode) {
    case M_CODE: code(lang, &st, t, 0, n, o, 0); return st;
    case M_HTML: return html(0, st, t, n, o);
    case M_XML: return html(1, st, t, n, o);
    case M_CSS: css(&st, t, 0, n, o, 0); return st;
    case M_JSON:
        code(lang, &st, t, 0, n, o, 0);
        for (i = 0; i < n; i++) if (o[i] == K_STR && t[i] == '"') { int e = i + 1, k; while (e < n && t[e] != '"') e += t[e] == '\\' ? 2 : 1; for (k = e + 1; k < n && t[k] == ' '; k++) ; if (e < n && k < n && t[k] == ':') paint(o, i, e + 1, K_ATTR); i = e; }
        return st;
    case M_MARK:
        paint(o, 0, n, K_TEXT); while (i < n && t[i] == ' ') i++;
        if (st != 2 && at_text(t, n, i, L"```")) { paint(o, 0, n, K_STR); return !st; } if (st != 1 && at_text(t, n, i, L"~~~")) { paint(o, 0, n, K_STR); return st ? 0 : 2; }
        if (st) { paint(o, 0, n, K_STR); return st; }
        if (i < n && t[i] == '#') { paint(o, 0, n, K_HEAD); return 0; }
        if (i < n && t[i] == '>') { paint(o, 0, n, K_REM); return 0; }
        if (i + 1 < n && (t[i] == '-' || t[i] == '*' || t[i] == '+') && t[i + 1] == ' ') { o[i] = K_WORD; i++; }
        else { for (s = i; s < n && s < i + 9 && digit(t[s]); s++) ; if (s > i && s + 1 < n && (t[s] == '.' || t[s] == ')') && t[s + 1] == ' ') { paint(o, i, s + 1, K_WORD); i = s + 1; } }
        if (i + 3 < n && t[i] == ' ' && t[i + 1] == '[' && t[i + 3] == ']' && wcschr(L" xX", t[i + 2])) { paint(o, i + 1, i + 4, K_FLOW); i += 4; }
        for (; i < n; i++) {
            if (t[i] == '`') { s = i++; while (i < n && t[i] != '`') i++; paint(o, s, i < n ? i + 1 : n, K_STR); }
            else if (at_text(t, n, i, L"**")) { s = i; i += 2; while (i < n && !at_text(t, n, i, L"**")) i++; i++; paint(o, s, i < n ? i + 1 : n, K_WORD); }
            else if ((t[i] == '*' || t[i] == '_') && i + 1 < n && t[i + 1] != ' ' && t[i + 1] != t[i] && !(i && is_word(t[i - 1]))) { WCHAR q = t[i]; for (s = i + 1; s < n && !(t[s] == q && t[s - 1] != ' ' && !(s + 1 < n && is_word(t[s + 1]))); s++) ; if (s < n) { paint(o, i, s + 1, K_FLOW); i = s; } }
            else if (t[i] == '[') { for (s = i; s < n && t[s] != ']'; s++) ; if (s + 1 < n && (t[s + 1] == '(' || t[s + 1] == '[' || t[s + 1] == ':')) { paint(o, i, s + 1, K_TYPE); i = s + 1; while (i < n && t[i] != ')' && t[i] != ']') o[i++] = K_ATTR; if (i < n) o[i] = K_ATTR; } }
            else if (at_text(t, n, i, L"http")) { s = i; while (i < n && t[i] != ' ' && t[i] != ')' && t[i] != '>') i++; paint(o, s, i, K_ATTR); i--; }
        }
        return 0;
    case M_KEY:
        paint(o, 0, n, K_TEXT); while (i < n && (t[i] == ' ' || t[i] == '-')) i++;
        if (i < n && (t[i] == '#' || t[i] == ';')) { paint(o, i, n, K_REM); return 0; }
        if (i < n && t[i] == '[') { paint(o, i, n, K_TYPE); return 0; }
        for (s = i; s < n && t[s] != ':' && t[s] != '=' && t[s] != '#'; s++) ;
        if (s < n && t[s] != '#') { paint(o, i, s, K_ATTR); if (at_text(t, n, i, L"export ")) paint(o, i, i + 6, K_WORD); i = s + 1; }
        for (; i < n; i++) {
            if (t[i] == '$' && i + 1 < n && (t[i + 1] == '{' || letter(t[i + 1]))) { s = i++; if (t[i] == '{') { while (i < n && t[i] != '}') i++; if (i < n) i++; } else while (i < n && is_word(t[i])) i++; paint(o, s, i, K_VAR); i--; continue; }
            if (t[i] == '#' && i && t[i - 1] == ' ') { paint(o, i, n, K_REM); return 0; }
            if (t[i] == '"' || t[i] == '\'') { WCHAR q = t[i]; s = i++; while (i < n && t[i] != q) i++; paint(o, s, i < n ? i + 1 : n, K_STR); }
            else if (digit(t[i])) o[i] = K_NUM; else if (t[i] != ' ') o[i] = K_STR;
        }
        return 0;
    case M_IGNORE:                              /* .gitignore: comments, ! brings back, * and ? stand for anything */
        paint(o, 0, n, K_TEXT); if (n && t[0] == '#') { paint(o, 0, n, K_REM); return 0; } for (; i < n; i++) if ((t[i] == '!' && !i) || t[i] == '*' || t[i] == '?' || t[i] == '[' || t[i] == ']') o[i] = t[i] == '!' ? K_GONE : K_FLOW; else if (t[i] == '/') o[i] = K_WORD; return 0;
    case M_DIFF:
        paint(o, 0, n, at_text(t, n, 0, L"+++") || at_text(t, n, 0, L"---") || at_text(t, n, 0, L"diff ") || at_text(t, n, 0, L"index ") ? K_HEAD : at_text(t, n, 0, L"@@") ? K_TYPE : n && (t[0] == '+' || t[0] == '>') ? K_REM : n && (t[0] == '-' || t[0] == '<') ? K_GONE : K_TEXT); return 0;
    case M_LOG:
        paint(o, 0, n, K_TEXT);
        while (i < n) {
            s = i;
            if (letter(t[i])) { while (i < n && is_word(t[i])) i++; if (at_text(t, n, s, L"http") && i < n && t[i] == ':') { while (i < n && t[i] != ' ' && t[i] != '"' && t[i] != ')') i++; paint(o, s, i, K_ATTR); } else if (list_has(L"error errors err fatal critical crit severe exception fail failed failure panic emerg alert", t + s, i - s, 1)) paint(o, s, i, K_GONE); else if (list_has(L"warn warning warnings", t + s, i - s, 1)) paint(o, s, i, K_ESC); else if (list_has(L"info notice success ok done passed", t + s, i - s, 1)) paint(o, s, i, K_TYPE); else if (list_has(L"debug trace verbose", t + s, i - s, 1)) paint(o, s, i, K_REM); }
            else if (digit(t[i])) { while (i < n && (digit(t[i]) || ((t[i] == ':' || t[i] == '-' || t[i] == '.' || t[i] == '/' || t[i] == 'T') && i + 1 < n && digit(t[i + 1])))) i++; paint(o, s, i, K_NUM); }
            else if (t[i] == '"') { i++; while (i < n && t[i] != '"') i++; if (i < n) i++; paint(o, s, i, K_STR); } else i++;
        }
        return 0;
    case M_ROWS: {                              /* every column has its own colour. st: 1 in a quoted value that goes on in the next line, the column in the bits above */
        static const BYTE inks[] = { K_ATTR, K_STR, K_NUM, K_FUNC, K_FLOW, K_TYPE, K_WORD }; int col = st >> 1 & 63, in = st & 1, a = 0, b = 0, c = 0, base = lang == L_DB; WCHAR sep;
        if (base && (!n || t[0] == '#' || t[0] == 0x2500 || at_text(t, n, 0, L"Tables of "))) { paint(o, 0, n, n && t[0] == '#' ? K_HEAD : K_REM); return 0; }
        for (s = 0; s < n; s++) { a += t[s] == ','; b += t[s] == ';'; c += t[s] == '\t'; } sep = base ? 0x2502 : c ? '\t' : b > a ? ';' : ',';
        for (; i < n; i++) { if (!base && t[i] == '"' && (in || !i || t[i - 1] == sep || t[i - 1] == '"')) in = !in; if (t[i] == sep && !in) { o[i] = K_REM; col++; } else o[i] = inks[col % 7]; }
        return in ? 1 | (col & 63) << 1 : 0; }
    }
    paint(o, 0, n, K_TEXT);
    if (g->rem && *g->rem == 'r') {                                     /* batch files */
        while (i < n && (t[i] == ' ' || t[i] == '@')) i++;
        if (at_text(t, n, i, L"rem ") || at_text(t, n, i, L"::")) { paint(o, 0, n, K_REM); return 0; }
        if (i < n && t[i] == ':') { paint(o, 0, n, K_FUNC); return 0; }
        for (s = i; i < n && letter(t[i]); i++) ;
        paint(o, s, i, K_FLOW);
        for (; i < n; i++) if (t[i] == '%') { s = i++; if (i < n && t[i] == '~') i++; while (i < n && is_word(t[i])) i++; paint(o, s, i < n && t[i] == '%' ? i + 1 : i, K_VAR); if (i < n && t[i] != '%') i--; }
            else if (t[i] == '"') { s = i++; while (i < n && t[i] != '"') i++; paint(o, s, i < n ? i + 1 : n, K_STR); }
    }
    return 0;
}

static BYTE tint[20004];
/* a line's stored state: 12 bits for lex(), then the bracket depth (mod 3) for the bracket colours */
static int next_state(Doc *d, Line *l)
{
    int st = lex(d->lang, l->st & 0xFFF, l->t, l->n, tint), depth = l->st >> 12, i, n = l->n < 20000 ? l->n : 0;
    for (i = 0; i < n; i++) if (tint[i] == K_TEXT) switch (l->t[i]) { case '(': case '[': case '{': depth = depth == 2 ? 0 : depth + 1; break; case ')': case ']': case '}': depth = depth ? depth - 1 : 2; }
    return st | depth << 12;
}
static void states(Doc *d, int upto)        /* makes sure line `upto` knows the state it starts in */
{
    if (upto >= d->nL) upto = d->nL - 1;
    if (d->stOk < 1) d->stOk = 1;
    if (d->stOk == 1) d->L[0].st = 0;
    if (upto - d->stOk > 30000) { d->stOk = upto - 3000; d->L[d->stOk - 1].st = 0; }      /* a jump in a huge file: start close to the target */
    for (; d->stOk <= upto; d->stOk++) d->L[d->stOk].st = next_state(d, d->L + d->stOk - 1);
}

/* ---------- formatting: indentation only, words are never changed ---------- */
typedef struct { unsigned kind; int own, lab, line, cased; } Open;     /* kind: bracket or hash of a tag name */
static Open opened[600]; static int nOpen;
static int level(void) { int i, n = 0; for (i = 0; i < nOpen; i++) n += opened[i].own + opened[i].lab; return n; }
static void push(unsigned kind, int line, int cased) { if (nOpen < 600) { Open *o = opened + nOpen++; o->kind = kind; o->own = o->lab = 0; o->line = line; o->cased = cased; } }
static int pop(unsigned kind) { int i; for (i = nOpen - 1; i >= 0; i--) if (opened[i].kind == kind) { nOpen = i; return opened[i].cased; } return 0; }

static int format_doc(Doc *d)               /* 0: no rules for this language, -1: too long */
{
    static const WCHAR voids[] = L"area base br col embed hr img input link meta param source track wbr";
    int i, mode = langs[d->lang].mode, web = mode == M_HTML || mode == M_XML, jsx = d->lang == L_JS || d->lang == L_TS, pending = 0;
    if (d->view || (!(langs[d->lang].flags & BRACES) && !web)) return 0;
    if (d->nL > 30000) return -1;
    begin(d, G_OTHER); states(d, d->nL); nOpen = 0;
    for (i = 0; i < d->nL; i++) {
        Line *l = d->L + i; int a = 0, b = l->n, k, st = l->st & 0xFFF, at = web ? st >> 4 & 15 : 0, inner, want = -1, label = 0, less = 0; WCHAR pad[260];
        if (web) inner = at == H_JS || at == H_PHP ? (st & 15) != 0 : at == H_CSS ? st & 1 : at == H_REM || (st >> 8 & 3);
        else inner = mode == M_CSS ? st & 1 : st != 0;
        lex(d->lang, st, l->t, b, tint);
        while (a < b && (l->t[a] == ' ' || l->t[a] == '\t')) a++;
        if (mode != M_CSS && mode != M_JSON && nOpen && tint[a] == K_FLOW && (at_text(l->t, b, a, L"case ") || at_text(l->t, b, a, L"default:"))) { opened[nOpen - 1].lab = 0; label = 1; want = level(); opened[nOpen - 1].lab = 1; }
        for (k = a; k < b && k < 20000; k++) {
            WCHAR c = l->t[k]; int plain = tint[k] == K_TEXT;
            if (plain && (c == '}' || c == ')' || c == ']')) { int cased = pop(c == '}' ? '{' : c == ')' ? '(' : '['); if (want < 0 && cased) less = 1; continue; }
            if (plain && (web || jsx) && c == '<' && k + 1 < b && l->t[k + 1] == '/') {
                int s = k + 2, e = s; while (e < b && (is_word(l->t[e]) || l->t[e] == '-' || l->t[e] == ':')) e++;
                pop(hash_word(l->t + s, e - s, 31) | 0x10000); while (e < b && l->t[e] != '>') e++; k = e; continue;
            }
            if (plain && pending && nOpen && (opened[nOpen - 1].kind & 0x10000) && (c == '>' || (c == '/' && k + 1 < b && l->t[k + 1] == '>'))) {           /* end of a tag that started on an earlier line */
                if (want < 0) want = level() - 1;
                if (c == '/' || pending == 2) nOpen--;
                pending = 0; if (c == '/') k++; continue;
            }
            if (want < 0) want = level();
            if (plain && (c == '{' || c == '(' || c == '[')) push(c, i, label);
            if (plain && jsx && c == '<' && k + 1 < b && l->t[k + 1] == '>' && !(k && is_word(l->t[k - 1]))) { push(hash_word(L"", 0, 31) | 0x10000, i, 0); k++; continue; }
            if (plain && c == '<' && k + 1 < b && letter(l->t[k + 1]) && (web || (jsx && (tint[k + 1] == K_TAG || tint[k + 1] == K_TYPE) && !(k && (is_word(l->t[k - 1]) || l->t[k - 1] == ')'))))) {
                int s = k + 1, e = s, q, isVoid, in = 0; while (e < b && (is_word(l->t[e]) || l->t[e] == '-' || l->t[e] == ':')) e++;
                for (q = e; q < b && !(l->t[q] == '>' && tint[q] == K_TEXT && !in); q++) if (jsx && tint[q] == K_TEXT) in += l->t[q] == '{' ? 1 : l->t[q] == '}' ? -1 : 0;
                isVoid = web && mode != M_XML && list_has(voids, l->t + s, e - s, 1);
                if (q == b) { push(hash_word(l->t + s, e - s, 31) | 0x10000, i, 0); pending = isVoid ? 2 : 1; k = e - 1; continue; }
                else if (l->t[q - 1] != '/' && !isVoid) push(hash_word(l->t + s, e - s, 31) | 0x10000, i, 0);
                k = q;
            }
        }
        if (want < 0) want = level();
        if (nOpen && opened[nOpen - 1].line == i && !opened[nOpen - 1].cased) opened[nOpen - 1].own = 1;      /* one step per line, however many brackets it opens */
        want -= less; if (want < 0) want = 0;
        if (inner) continue;
        if (a == b) { if (b) change(d, -1, pos(i, 0), pos(i, b), L"", 0); continue; }
        if (l->t[a] == '#' && (langs[d->lang].flags & PREPROC)) continue;
        if (!web && mode == M_CODE && ((l->t[a] == '.' && a + 1 < b && (letter(l->t[a + 1]) || l->t[a + 1] == '.')) || l->t[a] == '?' || at_text(l->t, b, a, L"&&") || at_text(l->t, b, a, L"||") || at_text(l->t, b, a, L": "))) want++;
        if (d->spaces) want *= d->tab;
        if (want > 250) want = 250;
        for (k = 0; k < want; k++) pad[k] = d->spaces ? ' ' : '\t';
        if (a != want || (a && memcmp(l->t, pad, a * 2))) change(d, -1, pos(i, 0), pos(i, a), pad, want);
        l = d->L + i; k = l->n; while (k && (l->t[k - 1] == ' ' || l->t[k - 1] == '\t')) k--;
        if (k < l->n && lex(d->lang, st, l->t, l->n, tint) == (i + 1 < d->nL ? d->L[i + 1].st & 0xFFF : st) && tint[k < 20000 ? k : 0] != K_STR) change(d, -1, pos(i, k), pos(i, l->n), L"", 0);
    }
    finish(d); return 1;
}
