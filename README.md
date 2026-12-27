# Luna Style for Qt
A Windows XP [Luna look](QtLuna_Example.jpg) for **Qt 6 Widgets** applications. One plugin file, no changes to your
program required.

![Luna Blue preview](/luna-blue.png)

* **Style `luna`**: buttons, check boxes, scroll bars, combo boxes, progress bars, sliders,
  group boxes, menus, headers and more in the Luna look, plus the Tahoma 8 pt font.
* **Style `luna-frame`**: the same, and additionally the XP title bar and window
  borders for main windows, ordinary layout-based windows and Qt dialogs.

## Quick start

1. Copy the [luna.dll](https://github.com/Alsweider/QtLuna/releases/latest) into the `plugins\styles` folder of your Qt installation,
   for example `C:\Qt\6.5.3\mingw_64\plugins\styles`.
2. Start any Qt 6 Widgets program with:

       myprogram.exe -style luna-frame

   or, without the window frame: `myprogram.exe -style luna`.

## Use it in your own program

Set the style **first**, right after creating the `QApplication` and before any window exists:

```cpp
// main.cpp
#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    QApplication::setStyle("luna-frame");   // or "luna" for the widgets only

    MainWindow w;
    w.show();
    return a.exec();
}
```

`setStyle` returns `nullptr` and keeps the current style if the plugin is not found, so a missing
`luna.dll` is harmless. Other ways to select the style, without touching the code:

    myprogram.exe -style luna
    set QT_STYLE_OVERRIDE=luna

### Visual references

The active blue caption, frame edges and button placement follow the Windows XP Professional
screenshots of [Notepad](https://guidebookgallery.org/pics/gui/applications/office/notepad/winxppro.png)
and [Display Properties](https://guidebookgallery.org/pics/gui/settings/appearance/winxppro-1-1.png)
from GUIdebook. At 100% scale the main window has a 30 px caption and 4 px borders.
Dialogs use 29 px and 3 px. Caption buttons are 21 px square with a 2 px gap.
Font rasterization, rounded corners, highlights and inactive windows remain approximations.
