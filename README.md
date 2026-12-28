# QtLuna

Give Qt 6 Widgets apps the blue Windows XP look, including buttons, menus and window frames.

![QtLuna showing buttons, check boxes and the blue title bar](luna-explorer.png)

## Download QtLuna 1.3.0

Choose the package that matches the app you want to style.

| System | Built with | Download |
| --- | --- | --- |
| Windows x64 | Qt 6.5.3 with MinGW 11.2 | [MinGW ZIP](https://github.com/Alsweider/QtLuna/releases/download/v1.3.0/QtLuna-1.3.0-Qt6.5.3-MinGW-x64.zip) |
| Windows x64 | Qt 6.5.3 with Microsoft Visual C++ | [MSVC ZIP](https://github.com/Alsweider/QtLuna/releases/download/v1.3.0/QtLuna-1.3.0-Qt6.5.3-MSVC-x64.zip) |
| Ubuntu 24.04 x64 | Qt 6.4.2 | [Linux ZIP](https://github.com/Alsweider/QtLuna/releases/download/v1.3.0/QtLuna-1.3.0-Qt6.4.2-Ubuntu-24.04-x64.zip) |
| macOS 15 on Apple Silicon | Homebrew Qt 6.12.1 | [macOS ZIP](https://github.com/Alsweider/QtLuna/releases/download/v1.3.0/QtLuna-1.3.0-Qt6.12.1-macOS-15-arm64.zip) |

On Windows, check your Qt Creator kit for **MinGW** or **MSVC**. For the form preview, check **Help → About Qt Creator** instead.

## Install

1. Close the app and unzip the download.
2. **Windows** — Create a `styles` folder next to the app’s `.exe` and put `luna.dll` inside it.

   **Linux** — Copy the `styles` folder next to the app’s executable.

   **macOS** — When building your app, copy `styles` into `MyApp.app/Contents/PlugIns/` before signing.
3. Start the app with `-style luna-frame` for the full look or `-style luna` to keep the usual window frame.

In C++, call `QApplication::setStyle("luna-frame")` before creating your first window.

## Preview a form in Qt Creator on Windows

Close Qt Creator. Put the matching DLL in its `bin\plugins\styles` folder. Restart Qt Creator, open a `.ui` file and choose **Tools → Form Editor → Preview in → Luna-Frame**.

[Release notes](https://github.com/Alsweider/QtLuna/releases/tag/v1.3.0) · [SHA-256 checksums](https://github.com/Alsweider/QtLuna/releases/download/v1.3.0/SHA256SUMS.txt) · [Report a problem](https://github.com/Alsweider/QtLuna/issues) · [BSD 3-Clause license](LICENSE)
