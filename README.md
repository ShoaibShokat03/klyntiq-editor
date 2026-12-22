# Klyntiq

A small, fast code editor for Windows that looks and works like VS Code. Written in pure C with the Windows API: 0.3 MB, about 8 MB of RAM, no internet needed.

![Klyntiq](screenshot.png)

## Install

Download this repo and run `install.bat`. The first time, it downloads the Tiny C Compiler (0.5 MB, checked), then builds `Klyntiq.exe` and adds a Start Menu shortcut. To remove it, choose **Help > Uninstall Klyntiq** or run `uninstall.bat`.

## Features

- Project tree: open a folder, make, rename and delete files (deleted files go to the Recycle Bin)
- Tabs with unsaved marks. Unsaved text survives closing the editor
- Find and replace in the file and in all project files, with match case and whole words
- `Ctrl+P` go to file, `Ctrl+Shift+P` all commands, `Ctrl+G` go to line
- Several cursors (`Ctrl+D`, `Alt+Click`), move and copy lines, comments, bracket pairs, automatic closing tags
- Colouring for 23 languages, and indentation formatting (`Shift+Alt+F`) for bracket languages, HTML and JSX
- Terminal (`Ctrl+J`) and `F5` to run C#, JavaScript, TypeScript, PHP, Python, C, Java, Go, HTML and more
- Keeps the encoding and line endings of every file, and warns when another program changed it

All keys: **Help > Keyboard Shortcuts**.

Not included: extensions, debugger, Git view, language servers, folding, split view, word wrap.

## Source

| File | What it does |
|---|---|
| `src/buffer.c` | Text, cursors, undo, loading and saving |
| `src/lang.c` | Colouring and formatting |
| `src/files.c` | Project tree, search, Windows dialogs |
| `src/term.c` | Terminal |
| `src/ui.c` | Drawing |
| `src/main.c` | Keys, mouse, commands, session |

`build.bat` only builds `Klyntiq.exe`. Settings and unsaved text are kept in the `data` folder next to it.

Tested on 64-bit Windows 10. Windows 11 has not been tested yet.
