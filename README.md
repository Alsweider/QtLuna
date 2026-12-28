# QtLuna · Luna Blue for Qt 6 Widgets

Give a Windows desktop application the blue Windows XP look. Use `luna` for the
controls or `luna-frame` to include a custom title bar and window borders.

[Download the latest Windows x64 release](https://github.com/Alsweider/QtLuna/releases/latest) ·
[Report a problem](https://github.com/Alsweider/QtLuna/issues)

![Luna Blue buttons and window frame in the development gallery](luna-explorer.png)

## Choose a download · v1.3.0

This repository distributes the style plugin and documentation. The Widget Explorer
shown above is a demonstration. Each package includes `luna.dll`, installation
instructions and the license. The plugin source code, demo application, Qt runtime
and fonts are excluded. GitHub's automatic “Source code” archives contain only
the public repository snapshot. Choose a named ZIP below to get the plugin.

| Host application | Download | Destination for luna.dll |
| --- | --- | --- |
| Qt 6.5.3 MinGW 11.2 x64, Release | [MinGW x64 ZIP](https://github.com/Alsweider/QtLuna/releases/download/v1.3.0/QtLuna-1.3.0-Qt6.5.3-MinGW-x64.zip) | The application's `styles` folder |
| Qt 6.5.3 MSVC x64, Release | [MSVC x64 ZIP](https://github.com/Alsweider/QtLuna/releases/download/v1.3.0/QtLuna-1.3.0-Qt6.5.3-MSVC-x64.zip) | The application's `styles` folder |
| Qt Creator using a compatible MSVC x64 Qt 6 runtime | [MSVC x64 ZIP](https://github.com/Alsweider/QtLuna/releases/download/v1.3.0/QtLuna-1.3.0-Qt6.5.3-MSVC-x64.zip) | The style plugin folder of Qt Creator |

Match the compiler and architecture of the **program loading the plugin**.
Qt Creator can use MSVC even if the project uses MinGW. Check Help → About Qt Creator.
These packages target Windows x64 with Qt 6 Widgets. Windows XP describes the visual
design. There is no Windows XP runtime support. Qt Quick uses different styling.
See [Qt plugin compatibility](https://doc.qt.io/qt-6/deployment-plugins.html).

## Try it without rebuilding

1. Close the application. Compare the SHA-256 of your ZIP with [SHA256SUMS.txt](https://github.com/Alsweider/QtLuna/releases/download/v1.3.0/SHA256SUMS.txt).
2. Extract `luna.dll` to `styles` next to the executable, for example
   `MyApp\styles\luna.dll`. Keep the license with your distribution.
3. Run `MyApp.exe -style luna-frame` or `MyApp.exe -style luna`.
4. To remove the plugin, close the application, remove its Luna DLL and undo the style selection.

To use one copy for an entire Qt kit, install it in that kit's `plugins\styles`
directory instead. Avoid duplicate copies. Applications that explicitly set a
style at startup may override the command-line choice.

In your own Qt application, call `QApplication::setStyle("luna-frame")` after
creating the application object and before creating any windows. For controls
only, use `QApplication::setStyle("luna")`.

## Preview a form in Qt Creator

Close Qt Creator. On a compatible MSVC installation place the MSVC build in
`C:\Qt\Tools\QtCreator\bin\plugins\styles` and restart the editor. Open a
`.ui` file and use **Tools → Form Editor → Preview in → Luna-Frame**.
Only the preview window receives the frame. The editor canvas keeps its own appearance.

## Troubleshooting

* If the style is missing, verify the host Qt version, compiler, architecture and build mode.
  Set `QT_DEBUG_PLUGINS=1` for a single launch to inspect loading errors.
* For context help, use a dialog with a help button and enter text in the
  `whatsThis` property of each control.
* Native system dialogs, custom painting and application style sheets may bypass
  Luna. Text rendering depends on installed fonts and display scaling.
* When reporting a problem, include the package name, Qt and Windows versions,
  display scale, style key and a cropped screenshot without private information.

[See the example window](QtLuna_Example.jpg) · [See the slideshow dialog](luna-blue.png)

## License and credits

[BSD 3-Clause](LICENSE) · Copyright 2026 Alsweider.
Visual references include the [Windows XP Task Manager](https://guidebookgallery.org/pics/gui/system/managers/tasks/winxppro-1-1.png)
and [Date and Time Properties](https://guidebookgallery.org/pics/gui/settings/timedate/winxppro-1-1.png)
archived by GUIdebook. This independent project is unaffiliated with Microsoft and The Qt Company.
