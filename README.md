# QtLuna

QtLuna gives **Qt 6 Widgets** apps the blue Windows XP look, from buttons and menus to the title bar and window borders. You can also preview a form in Qt Creator.

**Can I use it with an app I already have?** If the app uses Qt 6 Widgets and accepts style plugins, you can [try Luna at startup](#install) without editing or rebuilding the app. Some apps override the style you choose.

QtLuna changes only the app you start. It leaves your desktop, non-Qt programs and Qt Quick controls unchanged.

![Luna Widget Explorer showing buttons, check boxes and the blue title bar](docs/luna-explorer.png)

## Try Luna Widget Explorer

Just want to see how it looks? The Explorer lets you try 67 controls on 14 pages. It includes everything you need from Qt. Download version 1.3.2 for your system and extract the entire archive.

| Download | How to start |
| --- | --- |
| [Windows x64](https://github.com/Alsweider/QtLuna/releases/download/v1.3.2/LunaWidgetExplorer-1.3.2-Windows-x64.zip) | Double-click `LunaWidgetExplorer.exe`. |
| [Ubuntu 24.04 x64](https://github.com/Alsweider/QtLuna/releases/download/v1.3.2/LunaWidgetExplorer-1.3.2-Ubuntu-24.04-x64.tar.gz) | Open a terminal in the extracted folder and run `./LunaWidgetExplorer`. |
| [macOS 15 on Apple Silicon](https://github.com/Alsweider/QtLuna/releases/download/v1.3.2/LunaWidgetExplorer-1.3.2-macOS-15-arm64.zip) | Open `LunaWidgetExplorer.app`. macOS may block it because Apple has not notarized it. |
| [macOS 15 on Intel](https://github.com/Alsweider/QtLuna/releases/download/v1.3.2/LunaWidgetExplorer-1.3.2-macOS-15-x86_64.zip) | Open `LunaWidgetExplorer.app`. macOS may block it because Apple has not notarized it. |

On a Mac, open **Apple menu → About This Mac**. Choose Apple Silicon if you see an Apple M-series chip, or Intel if you see an Intel processor.

On Ubuntu the Explorer uses X11 or XWayland. If it reports a missing `xcb-cursor` library, install `libxcb-cursor0`.

[Explorer checksums](https://github.com/Alsweider/QtLuna/releases/download/v1.3.2/LunaWidgetExplorer-SHA256SUMS.txt) · [Qt 6.5.3 source (LGPLv3)](https://download.qt.io/archive/qt/6.5/6.5.3/submodules/qtbase-everywhere-src-6.5.3.tar.xz)

## Choose a plugin for an existing app

The plugin lets you use Luna in another app. The downloads below are from [QtLuna 1.3.2](https://github.com/Alsweider/QtLuna/releases/tag/v1.3.2).

**Why are there two Windows downloads?** The plugin must match the compiler used to build the app, either MinGW or Microsoft Visual C++ (MSVC).

- **Your own app** — In Qt Creator, open **Projects** and look for **MinGW** or **MSVC** in the name of the selected build kit.
- **Someone else’s app** — Check the app’s About box or ask its developer which compiler and Qt version it uses.
- **Form preview** — Qt Creator loads the plugin itself. Open **Help → About Qt Creator** and look for **MSVC** or **MinGW** next to its Qt version. For example, if Creator says MSVC and your project uses MinGW, use MSVC for the preview and MinGW for your app.

| System | Download | Built with |
| --- | --- | --- |
| Windows x64 | [MinGW ZIP](https://github.com/Alsweider/QtLuna/releases/download/v1.3.2/QtLuna-1.3.2-Qt6.5.3-MinGW-x64.zip) | Qt 6.5.3, MinGW 11.2 |
| Windows x64 | [MSVC ZIP](https://github.com/Alsweider/QtLuna/releases/download/v1.3.2/QtLuna-1.3.2-Qt6.5.3-MSVC-x64.zip) | Qt 6.5.3, Microsoft Visual C++ |
| Ubuntu 24.04 x64 | [Linux ZIP](https://github.com/Alsweider/QtLuna/releases/download/v1.3.2/QtLuna-1.3.2-Qt6.4.2-Ubuntu-24.04-x64.zip) | Qt 6.4.2 |
| macOS 15 on Apple Silicon | [macOS ZIP](https://github.com/Alsweider/QtLuna/releases/download/v1.3.2/QtLuna-1.3.2-Qt6.12.1-macOS-15-arm64.zip) | Homebrew Qt 6.12.1 |
| macOS 15 on Intel | [macOS ZIP](https://github.com/Alsweider/QtLuna/releases/download/v1.3.2/QtLuna-1.3.2-Qt6.12.1-macOS-15-x86_64.zip) | Qt 6.12.1 |

Using a newer Qt 6 version? Both Windows downloads also worked with Qt 6.12.1. [See tested versions](docs/build.md#compatibility).

## Install

Close the app and unzip the plugin you chose.

- **Windows** — In the folder containing the app’s `.exe`, create a folder named `styles` if needed. Put `luna.dll` inside it.
- **Linux** — Copy the `styles` folder next to the file that starts the app.
- **macOS** — When building your own app, copy `styles` into `MyApp.app/Contents/PlugIns/` before signing it.

On Windows, open PowerShell in the app’s folder. Replace `MyApp.exe` with the actual filename.

```powershell
.\MyApp.exe -style luna-frame
```

Use `-style luna-frame` for the XP title bar and controls, or `-style luna` to keep the usual window frame. To go back, close the app and start it normally.

## Preview a form in Qt Creator on Windows

1. Close Qt Creator. Put the DLL you chose for the preview in Qt Creator’s `bin\plugins\styles` folder.
2. Restart Qt Creator and open a `.ui` form.
3. Choose **Tools → Form Editor → Preview in → Luna-Frame**. The style appears in the preview window. The editor itself stays the same.

## For developers

To select Luna in C++, add this line after creating `QApplication` and before opening the first window.

```cpp
QApplication::setStyle("luna-frame");
```

<details>
<summary>Example</summary>

```cpp
// Example main.cpp of a Qt Widgets application
#include "mainwindow.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    QApplication::setStyle("luna-frame"); // or "luna" for just the widgets
    MainWindow w;
    w.show();
    return QApplication::exec();
}
```
</details>

To build **QtLuna 1.3.2** from source, open `CMakeLists.txt` in Qt Creator, select a Qt 6 desktop kit with Widgets and run **LunaWidgetExplorer**.

[Download source (ZIP)](https://github.com/Alsweider/QtLuna/archive/refs/tags/v1.3.2.zip) · [Build instructions and tests](docs/build.md) · [Window frames and context help](docs/usage.md) · [Contributing](CONTRIBUTING.md)

[Plugin checksums](https://github.com/Alsweider/QtLuna/releases/download/v1.3.2/SHA256SUMS.txt) · [Report a problem](https://github.com/Alsweider/QtLuna/issues) · [BSD 3-Clause license](LICENSE) · [Third-party licenses](docs/dependencies.md)

QtLuna is an independent project. Windows and Windows XP are trademarks of Microsoft.
