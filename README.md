<img src="klyntiq.svg" width="96" alt="Klyntiq icon">

# Klyntiq

A small, fast code editor for Windows that looks and works like VS Code. Written in pure C with the Windows API: under 1 MB, about 8 MB of RAM, no internet needed.

![Klyntiq](screenshot.png)

## Install

Download [KlyntiqSetup.exe](https://github.com/ShoaibShokat03/klyntiq-editor/releases/latest) and run it.

To build it yourself, download this repo and run one of these. The first time, both download the Tiny C Compiler (0.5 MB, checked).

- `installer.bat` makes **`KlyntiqSetup.exe`**: one file (1.1 MB) with a setup window. It installs Klyntiq for you without an administrator, and you can copy it to other PCs. Windows may warn about it there because it is not signed.
- `install.bat` builds `Klyntiq.exe` in this folder and adds a Start Menu shortcut. Use this one if you work on the source.

To remove Klyntiq, choose **Settings > About and uninstall**, or **Windows Settings > Apps** if you used the setup.

## Features

- File explorer: new, rename, duplicate, cut, copy, paste, drag to move, and delete to the Recycle Bin. Double-click a name (or press `F2`) to rename it. `Ctrl+Z` takes back a rename or a move. Typing `css/site.css` as a new name also makes the folder
- **Several windows**: `Ctrl+K N` opens a new window and `Ctrl+K O` opens a folder in one. You can also start Klyntiq again, right-click a folder in the explorer, or `Ctrl+Click` a recent folder. Each window has its own folder, files, terminals and server. Settings are the same in all of them. Windows that were open at the end come back at the next start
- **Auto Save** in the File menu saves one second after you stop typing
- **New project** (`Ctrl+Shift+N`): start blank or from a template for a website, PHP, a browser game, a Node.js server, a Flutter, Expo or phone web app, Python, TypeScript, C#, C, C++, Java, Go, Rust, Dart, Asaan, PowerShell or Batch. It shows which languages are installed.
- **Live preview**: `Ctrl+Shift+V` or the button next to Run shows the page beside the text, as on a desktop, or in a frame with the screen size of an iPhone, iPad, Galaxy, Pixel or Android tablet. It changes while you type, before you save. It uses the Edge engine (WebView2) that Windows already has, and only while it is open.
- **Markdown** (`.md`): the preview shows the finished page with tables, task lists and coloured code, and follows you while you type. `Ctrl+B` bold, `Ctrl+I` italic, `Alt+C` ticks a task, pasting a link on selected text makes a link, `Enter` continues a list, and `Shift+Alt+F` lines up tables
- **Apps for Android, iPhone, Windows and Mac** (`F5` or Terminal > Apps and Phones): run and build Flutter, Expo, React Native and Android projects with the tools you have installed. Flutter apps for iPhone and Mac are built on GitHub's Macs, Expo apps on Expo's. Putting an app on an iPhone or in the App Store needs an Apple developer account
- **Android emulator and USB phones**: not part of Klyntiq, so it stays small. Settings > Apps and phones downloads them from Google when you ask. It shows the size of the download, the size after install, and the free disk space and memory, and warns when they are low. The emulator is a 1.1 GB download and takes 2.7 GB, the tools for a phone with a USB cable are 8 MB and take 17 MB
- **HTTP server**: the Start button above the text, `Ctrl+F5`, or right-click a file or folder. The same button stops it. The number next to it is the port: click it to see which ports are free and to move the server. Only that folder is served, never the whole project. Pages open from `http://localhost` (http, not https) and reload when you save. A page that is already open in the browser is not opened a second time. `.php` files use your PHP. Only this PC can open them, and hidden files like `.env` are never sent
- Full-screen settings (`Ctrl+,`) with sections for files, editor, appearance, server, shortcuts and uninstall
- Tabs with unsaved marks. Unsaved text survives closing the editor
- Find and replace in the file and in all project files, with match case and whole words
- `Ctrl+P` go to file, `Ctrl+Shift+P` all commands, `Ctrl+G` go to line
- **Split view** (`Ctrl+\`): two files side by side, drag the line between them. `Ctrl+1` and `Ctrl+2` go to the left and the right one. Right-click a file or a tab for Open to the Side
- **Go to Symbol** (`Ctrl+Shift+O`, or `@` in `Ctrl+P`): jump to a function, class or heading in the file
- **Go to Definition** (`F12` or right-click): opens the place in the project where a function, class or type is written, or where a variable gets its value. `Alt+Left` goes back. It searches by name, so when there is more than one you pick from a list
- **Mistakes underlined in red** a moment after you stop typing, with what is wrong when you point at them. `F8` goes to the next one, `Ctrl+Shift+M` shows the list. JSON is checked by Klyntiq itself. PHP, JavaScript, TypeScript, Python, Go and Asaan need their program on your PC, which only reads a copy of your text and never runs it. It finds broken syntax, not wrong types (Asaan finds those too)
- **Folding**: the arrow beside a line number, or `Ctrl+Shift+[` and `Ctrl+Shift+]`, closes and opens a block. `Ctrl+K Ctrl+0` closes all, `Ctrl+K Ctrl+J` opens all. In Markdown it works on headings
- **Snippets**: type a short word like `fn`, `for`, `foreach`, `def` or `html5` and press `Tab`. `Tab` then goes from place to place. Edit > My Snippets is for your own
- **Word wrap** (`Alt+Z`)
- **Git**: marks beside new, changed and deleted lines, and the branch name at the bottom. Click it to commit, pull, push, see changes, or switch branch
- **Compare with the last commit** (`Ctrl+K D`, or click a mark): the old and new text side by side. You can go on typing on the new side. The arrow beside a change puts its old lines back, `Alt+F5` goes to the next change, `Esc` closes it
- **Docker and Redis** in the Terminal menu: containers, images, compose, building an image, the Redis command line, and starting a Redis server that only this PC can reach. These and the Git commands run in the terminal and use the programs you have installed
- Several cursors (`Ctrl+D`, `Alt+Click`), move and copy lines, comments, bracket pairs, automatic closing tags
- SQLite databases (`.db`, `.sqlite`) open as tables, only for reading
- Colouring for more than 45 languages and file types, Asaan (`.an`) too: also `.env`, Git, Docker, Make, CSV, log and diff files, and indentation formatting (`Shift+Alt+F`) for bracket languages, HTML and JSX
- **Prettier, Black, Ruff and gofmt**: `Shift+Alt+F` uses the one your project or PC has. Settings > Editor has a switch to format when you save, which is off at first because it runs the formatter inside the project folder
- Terminal (`Ctrl+J`) and `F5` to run C#, JavaScript, TypeScript, PHP, Python, C, Java, Go, Asaan, HTML and more. An Asaan website opens in the browser or the preview by itself
- **Stop, Restart and running time**: while a program runs, the Run button is a Stop button (`Shift+F5`), and Restart beside it (`Ctrl+Shift+F5`) starts the program again. The terminal shows how long the program has been running, and after that how long it took and whether it failed or was stopped. What it printed stays. This also works for commands you type yourself
- **Updates**: Klyntiq asks GitHub for a new release every few hours. The version you have is at the top right, and the **Check updates** button next to it looks for a new one right away. When there is a new version, it turns into a blue **Update** button in every window. One click and Klyntiq downloads the setup, checks that it is the right file (SHA-256), installs it and opens again with your files and unsaved text. It only asks first when a program in a terminal or the server would be stopped. Settings > About has a switch to turn the check off, and a button to check now
- **Feedback** button at the top right and in the left bar: write about a problem or an idea without leaving Klyntiq. Only when you press Send, it sends your text, your email if you gave one, and the Klyntiq and Windows versions to the maker's private Google Sheet. The maker's phone alert goes through ntfy.sh and only says that there is new feedback
- Keeps the encoding and line endings of every file, and warns when another program changed it

All keys: **Settings > Keyboard shortcuts**.

Not included: extensions, debugger, language servers.

## Source

| File | What it does |
|---|---|
| `src/buffer.c` | Text, cursors, undo, loading and saving |
| `src/lang.c` | Colouring and formatting |
| `src/dbview.c` | SQLite databases as tables, only for reading |
| `src/files.c` | Reading folders, search, Windows dialogs |
| `src/tree.c` | File explorer: new, rename, move, copy, delete |
| `src/icons.c` | Icons, drawn from lines and shapes |
| `src/markdown.c` | Markdown: the page for the preview, and the editing keys |
| `src/server.c` | HTTP server |
| `src/preview.c` | Live preview |
| `src/templates.c` | New project screen and templates |
| `src/settings.c` | Settings page |
| `src/feedback.c` | Feedback box |
| `src/update.c` | Looking for a new version and installing it |
| `src/net.c` | Web requests for feedback and updates |
| `src/version.h` | The version. Release it on GitHub with the same number, for example `v0.9` |
| `src/term.c` | Terminal |
| `src/running.c` | How long programs run, Stop and Restart |
| `src/git.c` | Git marks and the branch name |
| `src/tools.c` | Git, Docker and Redis commands |
| `src/apps.c` | Running and building apps, the Android emulator and USB tools |
| `src/wrap.c` | Word wrap, and which line is on which row |
| `src/fold.c` | Closing and opening blocks |
| `src/diff.c` | Comparing with the last commit |
| `src/check.c` | Mistakes underlined in red |
| `src/define.c` | Go to Definition |
| `src/format.c` | Prettier, Black, Ruff and gofmt |
| `src/snippets.c` | Snippets |
| `src/quiet.c` | Runs those programs without a window |
| `src/symbols.c` | Functions, classes and headings for Go to Symbol |
| `src/ui.c` | Drawing |
| `src/windows.c` | Several windows at the same time |
| `src/main.c` | Keys, mouse, commands, session |
| `setup/setup.c` | Setup and uninstall window |
| `setup/pack.c` | Puts the icon and files inside the setup |

`build.bat` only builds `Klyntiq.exe`. Settings and unsaved text are kept in the `data` folder next to it.

Tested on 64-bit Windows 10. Windows 11 has not been tested yet. The app commands were tested with stand-ins for Flutter, Expo and the Android tools, not yet with a real emulator, phone or Mac. Prettier and Black were tested with stand-ins too, and checking Python files has not been tested with a real Python.
