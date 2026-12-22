/* New projects: the templates, and the screen where one is chosen.
   In the files {{name}} is the project name, {{id}} is the same in small letters with dashes, {{under}} with underscores. */

typedef struct { const char *path, *text; } Part;
typedef struct { int group; const WCHAR *name, *what, *icon, *folder, *tool, *toolName, *next; Part part[9]; } Template;      /* part[0] is opened first */

#define PAGE_TOP(title) "<!DOCTYPE html>\n<html lang=\"en\">\n<head>\n  <meta charset=\"UTF-8\">\n  <meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">\n  <title>" title "</title>\n  <link rel=\"stylesheet\" href=\"css/style.css\">\n</head>\n<body>\n"
#define SITE_CSS "* { box-sizing: border-box; }\n\nbody {\n  margin: 0;\n  font: 17px/1.6 \"Segoe UI\", Arial, sans-serif;\n  color: #1d2433;\n  background: #f6f8fb;\n}\n\nheader {\n  display: flex;\n  flex-wrap: wrap;\n  gap: 8px 24px;\n  align-items: center;\n  padding: 16px 24px;\n  background: #0f766e;\n}\n\nheader strong { color: #fff; font-size: 20px; margin-right: auto; }\nheader a { color: #d7f3ef; text-decoration: none; }\nheader a:hover { color: #fff; }\n\nmain { max-width: 960px; margin: 0 auto; padding: 40px 24px; }\nh1 { font-size: 40px; line-height: 1.2; margin: 0 0 12px; }\n\nbutton {\n  font: inherit;\n  color: #fff;\n  background: #0f766e;\n  border: 0;\n  border-radius: 8px;\n  padding: 10px 20px;\n  cursor: pointer;\n}\nbutton:hover { background: #115e59; }\n\n.cards {\n  display: grid;\n  grid-template-columns: repeat(3, 1fr);\n  gap: 20px;\n  margin-top: 40px;\n}\n.card { background: #fff; border: 1px solid #dfe5ee; border-radius: 12px; padding: 20px; }\n.card h2 { margin: 0 0 6px; font-size: 20px; }\n\nlabel { display: block; margin-bottom: 16px; }\ninput, textarea { display: block; width: 100%; font: inherit; padding: 10px; border: 1px solid #c5cedb; border-radius: 8px; }\n\nfooter { text-align: center; padding: 24px; color: #5b6678; }\n\n/* phones and small tablets */\n@media (max-width: 700px) {\n  h1 { font-size: 30px; }\n  .cards { grid-template-columns: 1fr; }\n}\n"
#define NODE_IGNORE "node_modules/\n*.log\n.env\n"
#define NAV "<header>\n  <strong>{{name}}</strong>\n  <a href=\"index.html\">Home</a>\n  <a href=\"about.html\">About</a>\n  <a href=\"contact.html\">Contact</a>\n</header>\n\n"

static const Template templates[] = {
    { 0, L"Blank project", L"An empty folder", 0, L"my-project", 0, 0, L"Right-click in the Explorer to add files.", { { 0 } } },
    { 1, L"Website", L"One page: HTML, CSS, JS", L"a.html", L"my-website", 0, 0, L"Press Ctrl+Shift+V to see the page.", {
        { "index.html", PAGE_TOP("{{name}}") "\n<header>\n  <strong>{{name}}</strong>\n</header>\n\n<main>\n  <h1>Welcome to {{name}}</h1>\n  <p>Change this text in index.html. The page changes while you type.</p>\n  <button id=\"hello\">Click me</button>\n\n  <section class=\"cards\">\n    <div class=\"card\"><h2>First</h2><p>Say what you do.</p></div>\n    <div class=\"card\"><h2>Second</h2><p>Say why it is good.</p></div>\n    <div class=\"card\"><h2>Third</h2><p>Say how to start.</p></div>\n  </section>\n</main>\n\n<script src=\"js/script.js\"></script>\n</body>\n</html>\n" },
        { "css/style.css", SITE_CSS }, { "js/script.js", "const button = document.getElementById('hello');\nlet clicks = 0;\n\nbutton.addEventListener('click', () => {\n  clicks++;\n  button.textContent = `Clicked ${clicks} times`;\n});\n" } } },
    { 1, L"Website with pages", L"Home, about and contact", L"a.html", L"my-site", 0, 0, L"Press Ctrl+Shift+V to see the pages.", {
        { "index.html", PAGE_TOP("{{name}}") "\n" NAV "<main>\n  <h1>Welcome to {{name}}</h1>\n  <p>This is the home page.</p>\n\n  <section class=\"cards\">\n    <div class=\"card\"><h2>Fast</h2><p>Plain HTML loads at once.</p></div>\n    <div class=\"card\"><h2>Simple</h2><p>One style file for all pages.</p></div>\n    <div class=\"card\"><h2>Ready for phones</h2><p>The layout changes with the screen.</p></div>\n  </section>\n</main>\n\n<footer>{{name}}</footer>\n</body>\n</html>\n" },
        { "about.html", PAGE_TOP("About - {{name}}") "\n" NAV "<main>\n  <h1>About</h1>\n  <p>Write about yourself or your company here.</p>\n</main>\n\n<footer>{{name}}</footer>\n</body>\n</html>\n" },
        { "contact.html", PAGE_TOP("Contact - {{name}}") "\n" NAV "<main>\n  <h1>Contact</h1>\n  <!-- The form needs a server that receives it. -->\n  <form>\n    <label>Name <input name=\"name\" required></label>\n    <label>Email <input name=\"email\" type=\"email\" required></label>\n    <label>Message <textarea name=\"message\" rows=\"5\" required></textarea></label>\n    <button>Send</button>\n  </form>\n</main>\n\n<footer>{{name}}</footer>\n</body>\n</html>\n" },
        { "css/style.css", SITE_CSS } } },
    { 1, L"PHP website", L"Shared header and footer", L"a.php", L"my-php-site", L"php", L"PHP", L"Press Ctrl+Shift+V to see the page.", {
        { "index.php", "<?php\n$title = 'Home';\nrequire __DIR__ . '/includes/header.php';\n?>\n\n<h1>Welcome to {{name}}</h1>\n<p>Today is <?= date('l, j F Y') ?>.</p>\n\n<form method=\"get\">\n  <label>Your name <input name=\"visitor\"></label>\n  <button>Say hello</button>\n</form>\n\n<?php if (!empty($_GET['visitor'])): ?>\n  <p>Hello, <?= htmlspecialchars($_GET['visitor']) ?>!</p>\n<?php endif; ?>\n\n<?php require __DIR__ . '/includes/footer.php'; ?>\n" },
        { "about.php", "<?php\n$title = 'About';\nrequire __DIR__ . '/includes/header.php';\n?>\n\n<h1>About</h1>\n<p>Write about your project here.</p>\n\n<?php require __DIR__ . '/includes/footer.php'; ?>\n" },
        { "includes/header.php", "<!DOCTYPE html>\n<html lang=\"en\">\n<head>\n  <meta charset=\"UTF-8\">\n  <meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">\n  <title><?= htmlspecialchars($title ?? '') ?> - {{name}}</title>\n  <link rel=\"stylesheet\" href=\"css/style.css\">\n</head>\n<body>\n<header>\n  <strong>{{name}}</strong>\n  <a href=\"index.php\">Home</a>\n  <a href=\"about.php\">About</a>\n</header>\n<main>\n" },
        { "includes/footer.php", "</main>\n<footer>&copy; <?= date('Y') ?> {{name}}</footer>\n</body>\n</html>\n" }, { "css/style.css", SITE_CSS } } },
    { 1, L"Browser game", L"A small canvas game", L"a.js", L"my-game", 0, 0, L"Press Ctrl+Shift+V to play.", {
        { "game.js", "const canvas = document.getElementById('game');\nconst ctx = canvas.getContext('2d');\nconst keys = {};\nconst player = { x: 280, y: 180, size: 30, speed: 260 };\nlet coin = newCoin();\nlet score = 0;\nlet last = performance.now();\n\naddEventListener('keydown', e => { keys[e.key] = true; if (e.key.startsWith('Arrow')) e.preventDefault(); });\naddEventListener('keyup', e => { keys[e.key] = false; });\n\nfunction newCoin() {\n  return { x: 20 + Math.random() * 560, y: 20 + Math.random() * 360 };\n}\n\nfunction update(seconds) {\n  const step = player.speed * seconds;\n  if (keys.ArrowLeft) player.x -= step;\n  if (keys.ArrowRight) player.x += step;\n  if (keys.ArrowUp) player.y -= step;\n  if (keys.ArrowDown) player.y += step;\n  player.x = Math.max(0, Math.min(canvas.width - player.size, player.x));\n  player.y = Math.max(0, Math.min(canvas.height - player.size, player.y));\n\n  const dx = player.x + player.size / 2 - coin.x;\n  const dy = player.y + player.size / 2 - coin.y;\n  if (Math.hypot(dx, dy) < player.size / 2 + 10) {\n    score++;\n    coin = newCoin();\n  }\n}\n\nfunction draw() {\n  ctx.clearRect(0, 0, canvas.width, canvas.height);\n  ctx.fillStyle = '#ffd54a';\n  ctx.beginPath();\n  ctx.arc(coin.x, coin.y, 10, 0, Math.PI * 2);\n  ctx.fill();\n  ctx.fillStyle = '#4fc3f7';\n  ctx.fillRect(player.x, player.y, player.size, player.size);\n  ctx.fillStyle = '#fff';\n  ctx.font = '20px Segoe UI';\n  ctx.fillText('Score: ' + score, 14, 28);\n}\n\nfunction frame(now) {\n  update(Math.min(0.05, (now - last) / 1000));\n  last = now;\n  draw();\n  requestAnimationFrame(frame);\n}\nrequestAnimationFrame(frame);\n" },
        { "index.html", "<!DOCTYPE html>\n<html lang=\"en\">\n<head>\n  <meta charset=\"UTF-8\">\n  <meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">\n  <title>{{name}}</title>\n  <style>\n    body { margin: 0; min-height: 100vh; display: grid; place-content: center; text-align: center; background: #12161f; color: #cbd5e1; font: 16px Segoe UI, sans-serif; }\n    canvas { background: #1e2636; border-radius: 12px; max-width: 95vw; }\n  </style>\n</head>\n<body>\n  <h1>{{name}}</h1>\n  <canvas id=\"game\" width=\"600\" height=\"400\"></canvas>\n  <p>Move with the arrow keys and collect the coins.</p>\n  <script src=\"game.js\"></script>\n</body>\n</html>\n" } } },
    { 1, L"Node.js web server", L"Pages and a small API", L"a.js", L"my-server", L"node", L"Node.js", L"Press F5 to start the server.", {
        { "server.js", "const http = require('http');\nconst fs = require('fs');\nconst path = require('path');\n\nconst port = process.env.PORT || 3000;\nconst page = path.join(__dirname, 'public', 'index.html');\n\nconst server = http.createServer((req, res) => {\n  const url = req.url.split('?')[0];\n\n  if (url === '/api/time') {\n    res.writeHead(200, { 'Content-Type': 'application/json' });\n    res.end(JSON.stringify({ time: new Date().toISOString() }));\n    return;\n  }\n  if (url === '/') {\n    res.writeHead(200, { 'Content-Type': 'text/html; charset=utf-8' });\n    fs.createReadStream(page).pipe(res);\n    return;\n  }\n  res.writeHead(404, { 'Content-Type': 'text/plain' });\n  res.end('Not found');\n});\n\nserver.on('error', error => console.error('The server could not start:', error.message));\n// only this PC can open it\nserver.listen(port, '127.0.0.1', () => {\n  console.log(`Open http://localhost:${port}  (Ctrl+C stops the server)`);\n});\n" },
        { "public/index.html", "<!DOCTYPE html>\n<html lang=\"en\">\n<head>\n  <meta charset=\"UTF-8\">\n  <title>{{name}}</title>\n</head>\n<body style=\"font: 18px Segoe UI, sans-serif; margin: 40px\">\n  <h1>{{name}}</h1>\n  <p>The time on the server: <b id=\"time\">...</b></p>\n  <script>\n    fetch('/api/time').then(r => r.json()).then(d => { document.getElementById('time').textContent = d.time; });\n  </script>\n</body>\n</html>\n" },
        { "package.json", "{\n  \"name\": \"{{id}}\",\n  \"version\": \"1.0.0\",\n  \"private\": true,\n  \"main\": \"server.js\",\n  \"scripts\": {\n    \"start\": \"node server.js\"\n  }\n}\n" }, { ".gitignore", NODE_IGNORE } } },
    { 2, L"Python", L"For the command line", L"a.py", L"my-python-app", L"python", L"Python", L"Press F5 to run it.", {
        { "main.py", "\"\"\"{{name}}\"\"\"\n\n\ndef greet(name):\n    return f\"Hello, {name}!\"\n\n\ndef main():\n    name = input(\"What is your name? \").strip() or \"World\"\n    print(greet(name))\n\n\nif __name__ == \"__main__\":\n    main()\n" },
        { "requirements.txt", "# One package on each line. Install them with:\n#   python -m venv .venv\n#   .venv\\Scripts\\pip install -r requirements.txt\n" }, { ".gitignore", ".venv/\n__pycache__/\n*.pyc\n.env\n" } } },
    { 2, L"Python window app", L"A window with a button", L"a.py", L"my-window-app", L"python", L"Python", L"Press F5 to run it.", {
        { "main.py", "\"\"\"{{name}}\"\"\"\nimport tkinter as tk\nfrom tkinter import ttk\n\n\nclass App(tk.Tk):\n    def __init__(self):\n        super().__init__()\n        self.title(\"{{name}}\")\n        self.geometry(\"360x200\")\n        self.count = 0\n        self.label = ttk.Label(self, text=\"Click the button\", font=(\"Segoe UI\", 14))\n        self.label.pack(expand=True)\n        ttk.Button(self, text=\"Click\", command=self.click).pack(pady=20)\n\n    def click(self):\n        self.count += 1\n        self.label.config(text=f\"Clicked {self.count} times\")\n\n\nif __name__ == \"__main__\":\n    App().mainloop()\n" }, { ".gitignore", ".venv/\n__pycache__/\n*.pyc\n" } } },
    { 2, L"Node.js", L"A JavaScript program", L"a.js", L"my-node-app", L"node", L"Node.js", L"Press F5 to run it.", {
        { "index.js", "const { greet } = require('./lib/greet');\n\nconst name = process.argv[2] || 'World';\nconsole.log(greet(name));\n" }, { "lib/greet.js", "function greet(name) {\n  return `Hello, ${name}!`;\n}\n\nmodule.exports = { greet };\n" },
        { "package.json", "{\n  \"name\": \"{{id}}\",\n  \"version\": \"1.0.0\",\n  \"private\": true,\n  \"main\": \"index.js\",\n  \"scripts\": {\n    \"start\": \"node index.js\"\n  }\n}\n" }, { ".gitignore", NODE_IGNORE } } },
    { 2, L"TypeScript", L"JavaScript with types", L"a.ts", L"my-ts-app", L"tsc", L"TypeScript", L"Press F5 to build and run it.", {
        { "src/index.ts", "interface Person {\n  name: string;\n  age: number;\n}\n\nfunction describe(person: Person): string {\n  return `${person.name} is ${person.age} years old.`;\n}\n\nconst people: Person[] = [\n  { name: 'Sara', age: 31 },\n  { name: 'Ali', age: 27 },\n];\n\nfor (const person of people) {\n  console.log(describe(person));\n}\n" },
        { "tsconfig.json", "{\n  \"compilerOptions\": {\n    \"target\": \"ES2020\",\n    \"module\": \"commonjs\",\n    \"rootDir\": \"src\",\n    \"outDir\": \"dist\",\n    \"strict\": true\n  },\n  \"include\": [\"src\"]\n}\n" },
        { "package.json", "{\n  \"name\": \"{{id}}\",\n  \"version\": \"1.0.0\",\n  \"private\": true,\n  \"scripts\": {\n    \"build\": \"tsc\",\n    \"start\": \"tsc && node dist/index.js\"\n  }\n}\n" }, { ".gitignore", NODE_IGNORE "dist/\nsrc/*.js\n" } } },
    { 2, L"C#", L"For the command line", L"a.cs", L"MyApp", L"csc", L".NET Framework", L"Press F5 to build and run it.", {
        { "Program.cs", "using System;\nusing System.Collections.Generic;\n\nclass Program\n{\n    static void Main()\n    {\n        Console.WriteLine(\"{{name}}\");\n\n        var numbers = new List<int> { 4, 8, 15, 16, 23, 42 };\n        int total = 0;\n        foreach (int number in numbers) total += number;\n\n        Console.WriteLine(\"The total is \" + total);\n    }\n}\n" }, { ".gitignore", "*.exe\nbin/\nobj/\n" } } },
    { 2, L"C# window app", L"A window with a button", L"a.cs", L"MyWindowApp", L"csc", L".NET Framework", L"Press F5 to build and run it.", {
        { "Program.cs", "using System;\nusing System.Drawing;\nusing System.Windows.Forms;\n\nclass MainForm : Form\n{\n    int clicks;\n\n    MainForm()\n    {\n        Text = \"{{name}}\";\n        ClientSize = new Size(360, 180);\n        StartPosition = FormStartPosition.CenterScreen;\n        Font = new Font(\"Segoe UI\", 11);\n\n        var label = new Label { Text = \"Click the button\", Dock = DockStyle.Top, Height = 90, TextAlign = ContentAlignment.MiddleCenter };\n        var button = new Button { Text = \"Click\", Size = new Size(120, 36), Location = new Point(120, 110) };\n        button.Click += delegate { clicks++; label.Text = \"Clicked \" + clicks + \" times\"; };\n\n        Controls.Add(button);\n        Controls.Add(label);\n    }\n\n    [STAThread]\n    static void Main()\n    {\n        Application.EnableVisualStyles();\n        Application.Run(new MainForm());\n    }\n}\n" }, { ".gitignore", "*.exe\nbin/\nobj/\n" } } },
    { 2, L"C", L"For the command line", L"a.c", L"my-c-app", L"cc", L"a C compiler", L"Press F5 to build and run it.", {
        { "main.c", "#include <stdio.h>\n\nstatic int add(int a, int b)\n{\n    return a + b;\n}\n\nint main(void)\n{\n    printf(\"{{name}}\\n\");\n    printf(\"2 + 3 = %d\\n\", add(2, 3));\n    return 0;\n}\n" }, { ".gitignore", "*.exe\n*.o\n*.obj\n" } } },
    { 2, L"C++", L"A program with a class", L"a.cpp", L"my-cpp-app", L"g++", L"g++", L"Press F5 to build and run it.", {
        { "main.cpp", "#include <iostream>\n#include <string>\n#include <vector>\n\nclass Task {\npublic:\n    explicit Task(std::string name) : name(std::move(name)) {}\n    void finish() { done = true; }\n    void print() const { std::cout << (done ? \"[x] \" : \"[ ] \") << name << '\\n'; }\n\nprivate:\n    std::string name;\n    bool done = false;\n};\n\nint main()\n{\n    std::cout << \"{{name}}\\n\";\n    std::vector<Task> tasks{Task(\"Write code\"), Task(\"Test it\")};\n    tasks[0].finish();\n    for (const Task &task : tasks) task.print();\n    return 0;\n}\n" }, { ".gitignore", "*.exe\n*.o\n*.obj\n" } } },
    { 2, L"Java", L"A program with one class", L"a.java", L"MyJavaApp", L"java", L"Java", L"Press F5 to run it.", {
        { "Main.java", "import java.util.List;\n\npublic class Main {\n    static int total(List<Integer> numbers) {\n        int sum = 0;\n        for (int number : numbers) sum += number;\n        return sum;\n    }\n\n    public static void main(String[] args) {\n        System.out.println(\"{{name}}\");\n        System.out.println(\"The total is \" + total(List.of(4, 8, 15, 16, 23, 42)));\n    }\n}\n" }, { ".gitignore", "*.class\nout/\n" } } },
    { 2, L"Go", L"A module with one program", L"a.go", L"my-go-app", L"go", L"Go", L"Press F5 to run it.", {
        { "main.go", "package main\n\nimport \"fmt\"\n\nfunc total(numbers []int) int {\n\tsum := 0\n\tfor _, n := range numbers {\n\t\tsum += n\n\t}\n\treturn sum\n}\n\nfunc main() {\n\tfmt.Println(\"{{name}}\")\n\tfmt.Println(\"The total is\", total([]int{4, 8, 15, 16, 23, 42}))\n}\n" }, { "go.mod", "module {{id}}\n\ngo 1.21\n" }, { ".gitignore", "*.exe\n" } } },
    { 2, L"Rust", L"A Cargo project", L"a.rs", L"my-rust-app", L"cargo", L"Rust", L"Press F5 to build and run it.", {
        { "src/main.rs", "fn total(numbers: &[i32]) -> i32 {\n    numbers.iter().sum()\n}\n\nfn main() {\n    println!(\"{}\", \"{{name}}\");\n    println!(\"The total is {}\", total(&[4, 8, 15, 16, 23, 42]));\n}\n" }, { "Cargo.toml", "[package]\nname = \"{{under}}\"\nversion = \"0.1.0\"\nedition = \"2021\"\n\n[dependencies]\n" }, { ".gitignore", "target/\n" } } },
    { 2, L"Dart", L"For the command line", L"a.dart", L"my_dart_app", L"dart", L"Dart", L"Press F5 to run it.", {
        { "bin/main.dart", "int total(List<int> numbers) => numbers.fold(0, (sum, n) => sum + n);\n\nvoid main() {\n  print('{{name}}');\n  print('The total is ${total([4, 8, 15, 16, 23, 42])}');\n}\n" }, { "pubspec.yaml", "name: {{under}}\nversion: 1.0.0\n\nenvironment:\n  sdk: '>=3.0.0 <4.0.0'\n" }, { ".gitignore", ".dart_tool/\nbuild/\n" } } },
    { 2, L"Asaan", L"A program with a test", L"a.an", L"my-asaan-app", L"asaan", L"Asaan", L"Press F5 to run it. \"asaan test main.an\" runs the test.", {
        { "main.an", "// {{name}}\n\nfn total(price: decimal, quantity: int = 1): decimal {\n  return price * decimal(quantity)\n}\n\nfn main() {\n  let shop = \"{{name}}\"\n  print(\"Welcome to {shop}\")\n\n  for i in 1..3 {\n    print(\"{i} for {total(4.50, quantity: i)}\")\n  }\n}\n\ntest \"total counts every item\" {\n  expect(total(5) == 5)\n  expect(total(4.50, quantity: 2) == 9)\n}\n" }, { ".gitignore", "*.exe\n" } } },
    { 3, L"PowerShell script", L"Lists the biggest files", L"a.ps1", L"my-script", L"powershell", L"PowerShell", L"Press F5 to run it.", {
        { "script.ps1", "# {{name}}\nparam([string]$Folder = $PSScriptRoot)\n\nWrite-Host \"The biggest files in $Folder\" -ForegroundColor Cyan\n\nGet-ChildItem -LiteralPath $Folder -File -Recurse |\n    Sort-Object Length -Descending |\n    Select-Object -First 10 @{ Name = 'KB'; Expression = { [math]::Round($_.Length / 1KB, 1) } }, Name |\n    Format-Table -AutoSize\n" } } },
    { 3, L"Batch file", L"A command line menu", L"a.bat", L"my-batch", 0, 0, L"Press F5 to run it.", {
        { "run.bat", "@echo off\ntitle {{name}}\n\n:menu\necho.\necho  {{name}}\necho  1. Show the date\necho  2. Show the files\necho  3. Exit\necho.\nchoice /c 123 /n /m \"Choose 1, 2 or 3: \"\nif errorlevel 3 exit /b\nif errorlevel 2 goto files\necho %date%\ngoto menu\n\n:files\ndir /b \"%~dp0\"\ngoto menu\n" } } } };
#define N_TEMPLATES ((int)(sizeof templates / sizeof *templates))
static const WCHAR *groupNames[] = { L"Start empty", L"Web", L"Programs", L"Scripts" };

static int newAt = 1, newTop, newShow, newReady[40]; static WCHAR newHome[PATHS], newAuto[80], newErr[160]; static RECT newList;

/* ---------- making the project ---------- */
static int has_tool(const WCHAR *t)
{
    WCHAR p[PATHS], *f; if (!t) return 1; if (!lstrcmpW(t, L"csc")) { GetWindowsDirectoryW(p, MAX_PATH); lstrcatW(p, L"\\Microsoft.NET\\Framework64\\v4.0.30319\\csc.exe"); return is_file(p); }
    if (!lstrcmpW(t, L"cc")) { join(p, exeDir, L"tcc\\tcc.exe"); return is_file(p) || SearchPathW(0, L"gcc.exe", 0, PATHS, p, &f); }
    if (!lstrcmpW(t, L"asaan")) return find_asaan(p);
    return SearchPathW(0, t, L".exe", PATHS, p, &f) || SearchPathW(0, t, L".cmd", PATHS, p, &f);
}
static int new_path(WCHAR *out)                 /* the folder for the project; the reason in newErr when it can't be used */
{
    const WCHAR *n = fields[FD_NEWNAME].t, *h = fields[FD_NEWHOME].t, *bad = bad_name(n, lstrlenW(n)); WCHAR up[PATHS]; int k; *newErr = 0;
    if (bad) { lstrcpynW(newErr, bad, 160); return 0; } if (!((h[0] && h[1] == ':' && (h[2] == '\\' || h[2] == '/')) || (h[0] == '\\' && h[1] == '\\'))) { lstrcpyW(newErr, L"Choose a folder for the project."); return 0; }
    lstrcpynW(up, h, PATHS); for (k = 0; up[k]; k++) if (up[k] == '/') up[k] = '\\'; if (k > 3 && up[k - 1] == '\\') up[k - 1] = 0; if (k + lstrlenW(n) > 200 || !join(out, up, n)) { lstrcpyW(newErr, L"This path is too long."); return 0; }
    if (GetFileAttributesW(out) != INVALID_FILE_ATTRIBUTES) { WCHAR q[PATHS]; WIN32_FIND_DATAW f; HANDLE s; int used = !is_dir(out); if (!used && join(q, out, L"*") && (s = FindFirstFileW(q, &f)) != INVALID_HANDLE_VALUE) { do used |= lstrcmpW(f.cFileName, L".") && lstrcmpW(f.cFileName, L".."); while (FindNextFileW(s, &f)); FindClose(s); } if (used) { lstrcpyW(newErr, L"There is already a folder with this name."); return 0; } }
    return 1;
}
static void auto_name(void)                     /* suggests a name that is free, unless a name was typed */
{
    Field *f = fields + FD_NEWNAME; WCHAR s[80], p[PATHS], why[160]; int i; if (f->n && lstrcmpW(f->t, newAuto)) return; lstrcpyW(s, templates[newAt].folder);
    for (i = 2; i < 100; i++) { set_field(FD_NEWNAME, s); if (new_path(p) || lstrcmpW(newErr, L"There is already a folder with this name.")) break; _snwprintf(s, 80, L"%s-%d", templates[newAt].folder, i); }
    lstrcpyW(newAuto, s); f->a = 0; f->p = f->n; *why = 0; *newErr = 0;
}
static void pick_template(int i) { newAt = (i + N_TEMPLATES) % N_TEMPLATES; newShow = 1; auto_name(); redraw(); }
static void new_open(void)
{
    int i; HRESULT (WINAPI *docsDir)(HWND, int, HANDLE, DWORD, WCHAR *) = from_dll(L"shell32.dll", "SHGetFolderPathW"); WCHAR p[PATHS]; for (i = 0; i < N_TEMPLATES; i++) newReady[i] = has_tool(templates[i].tool);
    if (!*newHome) { if (docsDir && docsDir(0, 5, 0, 0, p) >= 0) join(newHome, p, L"KlyntiqProjects"); else lstrcpyW(newHome, L"C:\\KlyntiqProjects"); }
    newOn = 1; setOn = 0; sugOn = 0; newTop = 0; set_field(FD_NEWHOME, newHome); set_field(FD_NEWNAME, L""); fields[FD_NEWNAME].hint = L"Project name"; fields[FD_NEWHOME].hint = L"Folder"; pick_template(newAt); newTop = newShow = 0; focus_field(FD_NEWNAME); fields[FD_NEWNAME].a = 0; redraw();
}
static void new_close(void) { newOn = 0; *newErr = 0; focusField = -1; focusAt = D ? AT_TEXT : AT_NONE; redraw(); }
static int write_part(const WCHAR *dir, const Part *t, const char *name, const char *id, const char *under)
{
    WCHAR rel[200], p[PATHS], up[PATHS]; const char *s; char *b; int n = 0, i, cap = 0, ok, crlf, bom = 0; for (i = 0; t->path[i] && i < 199; i++) rel[i] = t->path[i] == '/' ? '\\' : t->path[i]; rel[i] = 0; if (!join(p, dir, rel)) return 0; folder_of(p, up); make_dirs(up);
    crlf = strstr(t->path, ".bat") || strstr(t->path, ".ps1"); for (s = name; *s; s++) if (*s & 0x80) bom = strstr(t->path, ".cs") && !strstr(t->path, ".css") || strstr(t->path, ".ps1"); b = grow(0, 100, &cap, 1); if (bom) { memcpy(b, "\xEF\xBB\xBF", 3); n = 3; }
    for (s = t->text; *s; ) {
        const char *put = 0; if (!strncmp(s, "{{name}}", 8)) { put = name; s += 8; } else if (!strncmp(s, "{{id}}", 6)) { put = id; s += 6; } else if (!strncmp(s, "{{under}}", 9)) { put = under; s += 9; }
        b = grow(b, n + 1100, &cap, 1); if (put) { i = (int)strlen(put); memcpy(b + n, put, i); n += i; } else { if (*s == '\n' && crlf) b[n++] = '\r'; b[n++] = *s++; }
    }
    ok = put_file(p, (BYTE *)b, n); free(b); return ok;
}
static void new_make(void)
{
    const Template *t = templates + newAt; WCHAR dir[PATHS], p[PATHS], clean[300], rel[200]; char name[1000], id[300], under[300]; int i, k = 0, ok = 1; const WCHAR *n = fields[FD_NEWNAME].t;
    if (!new_path(dir)) { redraw(); return; }
    for (i = 0; n[i] && k < 299; i++) if (!wcschr(L"'\"\\&<>$`%{}^!", n[i])) clean[k++] = n[i]; clean[k] = 0; if (!k) lstrcpyW(clean, L"Project"); WideCharToMultiByte(CP_UTF8, 0, clean, -1, name, sizeof name, 0, 0);
    for (i = k = 0; n[i] && k < 200; i++) { WCHAR c = n[i] >= 'A' && n[i] <= 'Z' ? n[i] + 32 : n[i]; if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) { if (!k && c <= '9') { id[k++] = 'p'; id[k++] = '-'; } id[k++] = (char)c; } else if (k && id[k - 1] != '-') id[k++] = '-'; } while (k && id[k - 1] == '-') k--; id[k] = 0; if (!k) strcpy(id, "my-project");
    for (i = 0; (under[i] = id[i] == '-' ? '_' : id[i]); i++) ;
    make_dirs(dir); if (!is_dir(dir)) { lstrcpyW(newErr, L"The folder could not be made here. Choose another place."); redraw(); return; }
    for (i = 0; i < 9 && t->part[i].path; i++) ok &= write_part(dir, t->part + i, name, id, under);
    lstrcpynW(newHome, fields[FD_NEWHOME].t, PATHS); *newAuto = 0; new_close(); set_root(dir); sideOn = 1; view = V_FILES;
    if (t->part[0].path) { for (i = 0; t->part[0].path[i]; i++) rel[i] = t->part[0].path[i] == '/' ? '\\' : t->part[0].path[i]; rel[i] = 0; if (join(p, dir, rel) && is_file(p)) { open_file(p, 0); focus_text(); } }
    if (!ok) say(L"Some files of the project could not be written."); else if (!newReady[newAt]) say(L"The project is ready. Install %s to run it.", t->toolName); else say(L"The project is ready. %s", t->next);
}
static void new_click(int a)
{
    WCHAR p[PATHS]; if (a < N_TEMPLATES) { pick_template(a); if (focusAt != AT_FIELD) focus_field(FD_NEWNAME); if (clicks == 2) new_make(); }
    else if (a == 100) { if (folder_dialog(p)) { set_field(FD_NEWHOME, p); auto_name(); redraw(); } } else if (a == 101) new_make(); else if (a == 102) new_close();
}
static int new_key(int vk, int field)           /* keys in the two fields */
{
    if (vk == VK_ESCAPE) new_close(); else if (vk == VK_RETURN) new_make(); else if (vk == VK_TAB) { field = field == FD_NEWNAME ? FD_NEWHOME : FD_NEWNAME; focus_field(field); fields[field].a = 0; fields[field].p = fields[field].n; redraw(); }
    else if (vk == VK_UP || vk == VK_DOWN) pick_template(newAt + (vk == VK_UP ? -1 : 1)); return 1;
}

/* ---------- drawing ---------- */
static void big_badge(const WCHAR *name, int x, int y, int s)
{
    const WCHAR *dot = name ? wcsrchr(name, '.') : 0; int i; if (!name) { shape(P_FOLDER, RGB(220,180,103), x, y, s); return; } for (i = 0; marks[i].ext; i++) if (dot && list_has(marks[i].ext, dot + 1, lstrlenW(dot + 1), 1)) break;
    shape(marks[i].a, marks[i].ca, x, y, s); if (marks[i].b) shape(marks[i].b, marks[i].cb, x, y, s); if (marks[i].t) text(lstrlenW(marks[i].t) > 2 ? F_SMALL : F_BOLD, marks[i].ct, x - S(4), y, s + S(8), s, marks[i].t, -1, DT_CENTER | DT_NOCLIP);
}
static void draw_new(void)
{
    int top = S(30), low = W < S(720), pw = low ? W : W < S(900) ? S(290) : S(340), ph = low ? S(156) : H - top, lw = low ? W : W - pw, lb = low ? H - ph : H, pad = S(low ? 16 : 32), ly = top + S(H < S(480) ? 58 : 92), cols, cw1, ch = S(62), gap = S(10), i, g, y, x, at, over, need, px, py, fw; const Template *t = templates + newAt; WCHAR s[PATHS], p[PATHS];
    box(0, top, W, H - top, C_EDIT); zone(0, top, W, H - top, Z_DEAD, 9);
    text(F_BIG, C_WHITE, pad, top + S(8), lw - 2 * pad, S(46), L"New project", -1, DT_END_ELLIPSIS); if (ly > top + S(60)) text(F_UI, C_DIM, pad + S(2), top + S(54), lw - 2 * pad, S(22), L"Choose a template, or start with an empty folder", -1, DT_END_ELLIPSIS);
    /* the cards */
    newList = rc(0, ly, lw, lb - ly); cols = (lw - 2 * pad + gap) / S(230); if (cols < 1) cols = 1; if (cols > 4) cols = 4; cw1 = (lw - 2 * pad - (cols - 1) * gap) / cols;
    for (need = 0, g = 0; g < 4; g++) { int n = 0; for (i = 0; i < N_TEMPLATES; i++) n += templates[i].group == g; need += S(34); y = need; if (newShow) for (at = i = 0; i < N_TEMPLATES; i++) if (templates[i].group == g) { if (i == newAt) { int cy = y + at / cols * (ch + gap); if (cy - (at < cols ? S(34) : 0) < newTop) newTop = cy - (at < cols ? S(34) : 0); if (cy + ch + gap > newTop + lb - ly) newTop = cy + ch + gap - (lb - ly); } at++; } need += (n + cols - 1) / cols * (ch + gap) + S(8); }
    newShow = 0; newTop = within(newTop, 0, need + S(10) > lb - ly ? need + S(10) - (lb - ly) : 0); clip(0, ly, lw, lb - ly); y = ly - newTop;
    for (g = 0; g < 4; g++) {
        text(F_HEAD, C_WHITE, pad, y, lw, S(26), groupNames[g], -1, 0); y += S(34);
        for (at = i = 0; i < N_TEMPLATES; i++) if (templates[i].group == g) {
            int on = i == newAt, tw = 0; x = pad + at % cols * (cw1 + gap); py = y + at / cols * (ch + gap); at++; if (py > lb || py + ch < ly) continue; over = welcome_zone(ly, lb - ly, x, py, cw1, ch, Z_NEW, i); card(x, py, cw1, ch, S(8), on ? RGB(30,48,66) : over ? RGB(50,50,54) : RGB(38,38,40), on ? C_FOCUS : over ? RGB(84,84,88) : RGB(54,54,57));
            big_badge(templates[i].icon, x + S(14), py + (ch - S(28)) / 2, S(28)); if (!newReady[i]) { tip(L"Not found on this PC. You can still make the project."); tw = width(F_SMALL, L"Not installed", -1) + S(16); soft(x + cw1 - tw - S(10), py + S(11), tw, S(20), S(10), RGB(229,192,123), 34); text(F_SMALL, RGB(229,192,123), x + cw1 - tw - S(10), py + S(11), tw, S(20), L"Not installed", -1, DT_CENTER); tw += S(8); }
            text(F_UI, C_WHITE, x + S(56), py + S(11), cw1 - S(66) - tw, S(20), templates[i].name, -1, DT_END_ELLIPSIS); text(F_SMALL, RGB(160,160,160), x + S(56), py + S(32), cw1 - S(66), S(18), templates[i].what, -1, DT_END_ELLIPSIS);
        }
        y += (at + cols - 1) / cols * (ch + gap) + S(8);
    }
    unclip(); if (need + S(10) > lb - ly) { int vh = lb - ly, bh = vh * vh / (need + S(10)); box(lw - S(7), ly + MulDiv(vh - bh, newTop, need + S(10) - vh), S(5), bh, RGB(90,90,90)); }
    /* the choices */
    px = low ? 0 : lw; py = low ? lb : top; box(px, py, pw, ph, C_SIDE); zone(px, py, pw, ph, Z_DEAD, 9); px += S(low ? 16 : 24); fw = pw - S(low ? 32 : 48);
    if (!low) {
        big_badge(t->icon, px, py + S(26), S(32)); text(F_HEAD, C_WHITE, px + S(46), py + S(20), fw - S(80), S(24), t->name, -1, DT_END_ELLIPSIS); text(F_SMALL, C_DIM, px + S(46), py + S(44), fw - S(46), S(18), t->what, -1, DT_END_ELLIPSIS); py += S(84);
        text(F_SMALL, RGB(180,180,180), px, py, fw, S(18), L"Project name", -1, 0); py += S(20); draw_field(FD_NEWNAME, px, py, fw, S(28)); py += S(40);
        text(F_SMALL, RGB(180,180,180), px, py, fw, S(18), L"Folder", -1, 0); py += S(20); draw_field(FD_NEWHOME, px, py, fw - S(34), S(28)); icon_button(px + fw - S(28), py, S(28), 0xE8B7, Z_NEW, 100, L"Choose a folder", 0, F_ICON); py += S(42);
        push_button(px, py, fw, S(32), G_PROJECT, L"Create project", zone(px, py, fw, S(32), Z_NEW, 101), 0); py += S(40);
        { RECT m = rc(px, py, fw, S(36)); if (*newErr) lstrcpynW(s, newErr, 160); else if (!newReady[newAt]) _snwprintf(s, 160, L"%s was not found on this PC. Install it to run the project.", t->toolName); else lstrcpynW(s, t->next, 160); SelectObject(back, font[F_SMALL]); SetTextColor(back, *newErr ? RGB(244,135,113) : !newReady[newAt] ? RGB(229,192,123) : C_DIM); DrawTextW(back, s, -1, &m, DT_WORDBREAK | DT_NOPREFIX); } py += S(48);
        if (t->part[0].path && py + S(60) < H) { text(F_SMALL, RGB(180,180,180), px, py, fw, S(18), L"Files", -1, 0); py += S(22); for (i = 0; i < 9 && t->part[i].path && py + S(22) < H; i++, py += S(22)) { MultiByteToWideChar(CP_UTF8, 0, t->part[i].path, -1, p, 200); badge(p, px, py, S(22)); text(F_SMALL, C_TEXT, px + S(24), py, fw - S(24), S(22), p, -1, DT_END_ELLIPSIS); } }
    } else {
        int lab = S(52); text(F_SMALL, RGB(180,180,180), px, py + S(12), lab, S(28), L"Name", -1, 0); draw_field(FD_NEWNAME, px + lab, py + S(12), fw - lab, S(28)); text(F_SMALL, RGB(180,180,180), px, py + S(48), lab, S(28), L"Folder", -1, 0); draw_field(FD_NEWHOME, px + lab, py + S(48), fw - lab - S(34), S(28)); icon_button(px + fw - S(28), py + S(48), S(28), 0xE8B7, Z_NEW, 100, L"Choose a folder", 0, F_ICON);
        push_button(px, py + S(86), fw, S(32), G_PROJECT, L"Create project", zone(px, py + S(86), fw, S(32), Z_NEW, 101), 0); text(F_SMALL, *newErr ? RGB(244,135,113) : C_DIM, px, py + S(124), fw, S(20), *newErr ? newErr : t->next, -1, DT_END_ELLIPSIS);
    }
    icon_button(W - S(42), top + S(12), S(30), 0xE8BB, Z_NEW, 102, L"Close (Esc)", 0, F_TINY);
}
