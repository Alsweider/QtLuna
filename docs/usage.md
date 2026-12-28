# Using QtLuna

## Use it in your own program

Choose the style after creating `QApplication` and before creating the first window.

```cpp
#include <QApplication>
#include "mainwindow.h"

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    if (!QApplication::setStyle("luna-frame"))
        return 1;

    MainWindow w;
    w.show();
    return a.exec();
}
```

`setStyle` returns `nullptr` if the plugin cannot be loaded. Use `luna` to keep the
system title bar. Applications that leave the style selection to Qt also accept
a command-line argument or the `QT_STYLE_OVERRIDE` environment variable.

    myprogram.exe -style luna
    set QT_STYLE_OVERRIDE=luna

### Choosing the plugin

An older copy in the Qt installation can win over the copy in the application's
`styles` directory. Only keep one installation for each Qt kit. When developing
with several builds, set `QT_PLUGIN_PATH` to the absolute path of that build's
`plugins` directory in the **run environment** of the application in Qt Creator.
Do this before starting the process. Do not set it globally.

The examples use `example/localstyle.h` to load the exact file next to the executable
with `QPluginLoader`. CMake stages it even when only the plugin is rebuilt.
For a Windows application that ships its own copy, add this header and the CMake
definition `LUNA_LIBRARY="luna.dll"` to your own target, then call
`useLocalStyle("luna-frame")` after constructing QApplication. Set `LUNA_FRAME_DEBUG=1`
in an example to print its plugin path and version on startup. `QT_DEBUG_PLUGINS=1` shows Qt's
loader diagnostics. Frame diagnostics also go to `%TEMP%\luna-frame-debug.log`.

`LunaExample -style luna` runs without the XP frame. `LunaExampleManual` explicitly
attaches its frame in C++.

## Preview a form in Qt Creator

Open a `.ui` file such as [Diashow.ui](../example/Diashow.ui) in Design mode.
Choose **Tools → Form Editor → Preview in** (German **Extras → Formulareditor → Vorschau in**).

* **Luna-Frame** adds the XP title bar and borders to the preview. Designer can polish
  the form as a child, embed it in a zoomable view or apply a style sheet. Luna waits
  for the final preview window before attaching the frame. The preview also offsets
  manually positioned children when a form has no top-level layout.
* **Luna** keeps the standard window frame.

Qt Designer adds a localized suffix such as “Style” or “-Stil” to these keys.
Close older preview windows and reopen the preview after switching builds. The editor
canvas and the main Qt Creator window retain their own window decorations.

This applies to the preview window only. Editing the form and running the application
are independent of this choice. The plugin recognizes Designer previews by Qt's internal
`_q_custom_style_disabled` property. Recheck preview behavior after Qt Creator upgrades.

## The window frame

The `luna` style leaves the title bar to the operating system.
There are two ways to get the XP frame:

**A. Automatic frames with `luna-frame`.** The plugin decorates top-level main windows,
layout-based standalone widgets and Qt dialogs, including message boxes. Popups,
tools, existing frameless windows and native platform dialogs are left alone.
For a Qt file dialog, set `QFileDialog::DontUseNativeDialog` before showing it.
Set the dynamic property `lunaNoFrame` to true **before polishing** to opt out
on any particular window. This is especially useful for custom-painted windows.

The window remains the real top-level widget. Luna reserves additional space
for the caption and border and uses a stepped mask for the corners. The caption
is hidden in full screen. On Windows, native hit testing handles dragging and
resizing. Right-click on the title bar or press Alt+Space for the window menu.
Switching away from the style removes automatic frames and restores the former
application font if the application has not replaced it.

**B. Manual frames.** Use `add_subdirectory(frame)` and link to `LunaFrame`, or
include both pairs of source and header files from `frame/` in your project.

```cpp
MainWindow w;
auto *frame = LunaFrame::attach(&w);
w.show();
// To restore the native frame later, call frame->detach() once.
```

Manual frames are owned by the window and survive style switches. The buttons use
painted glyphs and do not require Marlett. See `example/main_manual.cpp`.

### Context help and language

Run **LunaControls** and click **?** followed by the dial, slider or another control.
Press Escape to leave help mode. This example changes only its own sample values.
In a dialog, enable the context help flag and omit the minimize and maximize buttons.
Enter per-widget text in Designer's `whatsThis` property or set it in code.

```cpp
dialog.setWindowFlags(Qt::Dialog | Qt::WindowTitleHint | Qt::WindowSystemMenuHint
                      | Qt::WindowCloseButtonHint | Qt::WindowContextHelpButtonHint);
dial->setWhatsThis(QObject::tr("Turn the dial to adjust the volume."));
```

The style keys are language-independent. The window menu, caption tooltips and
accessible names use English source text in the `LunaTitleBar` translation context.
Applications can install translations through Qt. The plugin leaves application
strings, dates, number formatting and Qt Creator's own language unchanged.

![Interactive controls](luna-controls.png)
![Tree view and scrollbar](luna-sounds.png)

## Luna Widget Explorer

![Luna Widget Explorer showing button states](luna-explorer.png)

[Download the standalone Explorer](../README.md#try-luna-widget-explorer) or
[build it from source](build.md).

* Press **Ctrl+F** to search the 14 pages by topic or Qt class. A complete class
  name such as `QDial` takes precedence over partial matches. Use **Alt+Left**
  and **Alt+Right** to step through the matches.
* Use **Disabled** and **Right to left** to compare page states. Press **Ctrl+R**
  to reset the current page and clear both switches. Turn off Disabled before
  opening a sample dialog. Use Tab, the mouse and the arrow keys to explore
  focus, hover, pressed, checked, partial, selected and read-only states.
* The first row shows static button states drawn by the plugin. The controls
  below it are live. The sample dialogs do not save files or apply system settings.
* `--check` verifies navigation and the presence of the 67 catalogued Qt Widgets
  classes, opens the sample dialogs and tests rendering in both directions and
  while disabled. `--screenshots` also writes Explorer-01.png through Explorer-14.png
  in the current directory. These switches are for testing and exit automatically.

The catalogue covers the Qt 6.5 Widgets module. It excludes abstract base classes,
non-widget helpers, Qt Quick and optional modules such as WebEngine, Charts and
Print Support. The controls present representative states, not every combination.
