# Pointora

A small, single-file cursor customizer for Windows. Pick a style, change its colors and shape, apply it, and close the app. Your cursor stays, and nothing runs in the background.

![Pointora window](docs/ekran.png)

## Animated styles

The arrow really moves on your desktop. Windows plays the animation itself, so the app does not need to stay open.

![Eight animated cursor styles: Rainbow, Pulse, Aurora, Gold, Ember, Electric, Chrome, and Disco](docs/efektler.gif)

## Features

- 24 ready-made styles: simple, colorful, and animated
- Change the arrow shape, colors, edge, glow, and animation
- Four cursor sizes
- Save your own styles by name
- Use your own `.cur`, `.ani`, or `.png` file
- Go back to your previous cursor or the Windows cursor with one click
- Light and dark theme, full keyboard support
- English and Turkish: the app opens in English, and you can switch under **Language**

<details>
<summary>All styles</summary>

![All styles and cursors](docs/stiller.png)

</details>

## Installation

No installation needed. Download `Pointora.exe` from **Releases** and run it. It does not ask for administrator rights.

The app is not digitally signed, so Windows may show a "Windows protected your PC" warning the first time you open it. To check that your download matches the published file, compare the output of this PowerShell command with `SHA256.txt`:

```powershell
Get-FileHash .\Pointora.exe
```

Tested on Windows 11.

## Privacy

- The app never connects to the internet. It collects no data, sends no statistics, and does not check for updates.
- Everything it writes stays on your computer, in your own user account:

| Location | Contents |
| --- | --- |
| `%LOCALAPPDATA%\Pointora` | Generated cursors, plus a cursor copy of your own file if you chose one |
| `HKCU\Software\Pointora` | Last selection, language, saved styles, and a backup of your previous cursor settings |
| `HKCU\Control Panel\Cursors`, `HKCU\Software\Microsoft\Accessibility` | Windows' own cursor and cursor size settings |

- After every build, `tools/gizlilik.py` checks that the exe does not contain the builder's folder paths, user name, or computer name.

## Uninstalling

1. In the app, click **Windows cursor** or **Previous cursor**.
2. Delete `Pointora.exe` and the `%LOCALAPPDATA%\Pointora` folder.
3. Optionally, delete the saved settings too:

```powershell
Remove-Item HKCU:\Software\Pointora -Recurse
```

## Building from source

You only need Python 3. If the compiler (`ziglang`) is missing, `build.bat` installs it with pip.

| Command | Result |
| --- | --- |
| `build.bat` | `build\Pointora.exe` |
| `build.bat test` | Runs the checks (does not touch your cursor settings) |
| `build.bat onizleme` | Image of all styles: `build\onizleme.png` |
| `build.bat gif` | Recreates the animated styles image: `docs\efektler.gif` (installs Pillow if missing) |
| `build.bat yayin` | Release files: `build\yayin` |

When a tag such as `v1.0.0` is pushed, GitHub Actions builds the app, runs the checks, and adds the files to Releases.
