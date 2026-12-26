<img src="klyntiq.svg" width="96" alt="Klyntiq icon">

# Klyntiq

A small, fast code editor for Windows that looks and works like VS Code. Written in pure C with the Windows API: under 0.7 MB, about 8 MB of RAM, no internet needed.

![Klyntiq](screenshot.png)

## Install

Download [KlyntiqSetup.exe](https://github.com/ShoaibShokat03/klyntiq-editor/releases/latest) and run it.

To build it yourself, download this repo and run one of these. The first time, both download the Tiny C Compiler (0.5 MB, checked).

- `installer.bat` makes **`KlyntiqSetup.exe`**: one file (0.7 MB) with a setup window. It installs Klyntiq for you without an administrator, and you can copy it to other PCs. Windows may warn about it there because it is not signed.
- `install.bat` builds `Klyntiq.exe` in this folder and adds a Start Menu shortcut. Use this one if you work on the source.

To remove Klyntiq, choose **Settings > About and uninstall**, or **Windows Settings > Apps** if you used the setup.

## Features

- File explorer: new, rename, duplicate, cut, copy, paste, drag to move, and delete to the Recycle Bin. Double-click a name (or press `F2`) to rename it. `Ctrl+Z` takes back a rename or a move. Typing `css/site.css` as a new name also makes the folder
- **Several windows**: `Ctrl+K N` opens a new window and `Ctrl+K O` opens a folder in one. You can also start Klyntiq again, right-click a folder in the explorer, or `Ctrl+Click` a recent folder. Each window has its own folder, files, terminals and server. Settings are the same in all of them. Windows that were open at the end come back at the next start
- **Auto Save** in the File menu saves one second after you stop typing
- **New project** (`Ctrl+Shift+N`): start blank or from a template for a website, PHP, a browser game, a Node.js server, Python, TypeScript, C#, C, C++, Java, Go, Rust, Dart, Asaan, PowerShell or Batch. It shows which languages are installed.
- **Live preview**: `Ctrl+Shift+V` or the button next to Run shows the page beside the text, as on a desktop, a tablet or a phone. It changes while you type, before you save. It uses the Edge engine (WebView2) that Windows already has, and only while it is open.
- **HTTP server**: the Start button above the text, `Ctrl+F5`, or right-click a file or folder. The same button stops it. The number next to it is the port: click it to see which ports are free and to move the server. Only that folder is served, never the whole project. Pages open from `http://localhost` (http, not https) and reload when you save. A page that is already open in the browser is not opened a second time. `.php` files use your PHP. Only this PC can open them, and hidden files like `.env` are never sent
- Full-screen settings (`Ctrl+,`) with sections for files, editor, appearance, server, shortcuts and uninstall
- Tabs with unsaved marks. Unsaved text survives closing the editor
- Find and replace in the file and in all project files, with match case and whole words
- `Ctrl+P` go to file, `Ctrl+Shift+P` all commands, `Ctrl+G` go to line
- **Split view** (`Ctrl+\`): two files side by side, drag the line between them. `Ctrl+1` and `Ctrl+2` go to the left and the right one. Right-click a file or a tab for Open to the Side
- **Go to Symbol** (`Ctrl+Shift+O`, or `@` in `Ctrl+P`): jump to a function, class or heading in the file
- **Word wrap** (`Alt+Z`)
- **Git**: marks beside new, changed and deleted lines, and the branch name at the bottom. Click it to commit, pull, push, see changes, or switch branch
- **Docker and Redis** in the Terminal menu: containers, images, compose, building an image, the Redis command line, and starting a Redis server that only this PC can reach. These and the Git commands run in the terminal and use the programs you have installed
- Several cursors (`Ctrl+D`, `Alt+Click`), move and copy lines, comments, bracket pairs, automatic closing tags
- SQLite databases (`.db`, `.sqlite`) open as tables, only for reading
- Colouring for more than 45 languages and file types, Asaan (`.an`) too: also `.env`, Git, Docker, Make, CSV, log and diff files, and indentation formatting (`Shift+Alt+F`) for bracket languages, HTML and JSX
- Terminal (`Ctrl+J`) and `F5` to run C#, JavaScript, TypeScript, PHP, Python, C, Java, Go, Asaan, HTML and more. An Asaan website opens in the browser or the preview by itself; `Shift+F5` stops it
- **Updates**: Klyntiq asks GitHub for a new release twice a day. The **Check updates** button next to Feedback looks right away. When there is a new version, it turns into a blue **Update** button in every window. Press it and Klyntiq downloads the setup, checks that it is the right file (SHA-256), installs it and opens again with your files and unsaved text. Settings > About has a switch to turn the check off, and a button to check now
- **Feedback** button at the top right and in the left bar: write about a problem or an idea without leaving Klyntiq. Only when you press Send, it sends your text, your email if you gave one, and the Klyntiq and Windows versions to the maker's private Google Sheet. The maker's phone alert goes through ntfy.sh and only says that there is new feedback
- Keeps the encoding and line endings of every file, and warns when another program changed it

All keys: **Settings > Keyboard shortcuts**.

Not included: extensions, debugger, language servers, folding.

## Source

| File | What it does |
|---|---|
| `src/buffer.c` | Text, cursors, undo, loading and saving |
| `src/lang.c` | Colouring and formatting |
| `src/dbview.c` | SQLite databases as tables, only for reading |
| `src/files.c` | Reading folders, search, Windows dialogs |
| `src/tree.c` | File explorer: new, rename, move, copy, delete |
| `src/icons.c` | Icons, drawn from lines and shapes |
| `src/server.c` | HTTP server |
| `src/preview.c` | Live preview |
| `src/templates.c` | New project screen and templates |
| `src/settings.c` | Settings page |
| `src/feedback.c` | Feedback box |
| `src/update.c` | Looking for a new version and installing it |
| `src/net.c` | Web requests for feedback and updates |
| `src/version.h` | The version. Release it on GitHub with the same number, for example `v0.6` |
| `src/term.c` | Terminal |
| `src/git.c` | Git marks and the branch name |
| `src/tools.c` | Git, Docker and Redis commands |
| `src/wrap.c` | Word wrap |
| `src/symbols.c` | Functions, classes and headings for Go to Symbol |
| `src/ui.c` | Drawing |
| `src/windows.c` | Several windows at the same time |
| `src/main.c` | Keys, mouse, commands, session |
| `setup/setup.c` | Setup and uninstall window |
| `setup/pack.c` | Puts the icon and files inside the setup |

`build.bat` only builds `Klyntiq.exe`. Settings and unsaved text are kept in the `data` folder next to it.

Tested on 64-bit Windows 10. Windows 11 has not been tested yet.
