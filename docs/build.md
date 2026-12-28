# Building QtLuna

Use a C++17 compiler, CMake 3.16 or later and a Qt 6 desktop kit with Widgets.
Choose the same architecture and a compatible compiler and configuration as the host application.
For the form editor, the host is Qt Creator itself.

## Qt Creator

Open the top-level `CMakeLists.txt`, choose a desktop kit and select Release.
Build and run **LunaWidgetExplorer**. Each example loads the plugin from its own
`styles` directory. No system-wide installation is needed.

## Command line

Run from the project root with the compiler and Qt tools on your PATH.
If CMake cannot find Qt, add `-DCMAKE_PREFIX_PATH=/path/to/your/Qt/kit` to the first command.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DLUNA_BUILD_TESTS=ON
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

The plugin is in `build/plugins/styles/` and the examples are in `build/example/`.
With a multi-configuration generator, look in `build/plugins/Release/styles/`
and `build/example/Release/`. Set `-DLUNA_BUILD_EXAMPLE=OFF` to skip the examples.
Use a different build directory for each kit.

To stage a copy for an application, configure with
`-DLUNA_PLUGIN_DESTINATION=/absolute/path/to/app/styles` and run
`cmake --install build --config Release`. The default destination is the kit's
shared styles folder. [Installation and downloads](../README.md#install)

## Compatibility

The published 1.3.2 plugins were tested with the following Qt runtimes.

| System | Built with | Additional versions tested |
| --- | --- | --- |
| Windows x64, MinGW | Qt 6.5.3 | 6.12.1 |
| Windows x64, MSVC | Qt 6.5.3 | 6.8.7, 6.10.3, 6.12.1 |
| Ubuntu 24.04 x64 | Qt 6.4.2 | — |
| macOS 15 on Apple Silicon | Homebrew Qt 6.12.1 | — |
| macOS 15 on Intel | Qt 6.12.1 | — |

The standalone Explorer bundles Qt 6.5.3 on all three platforms.
These figures describe the published binaries. Source builds use your selected Qt kit.

Qt rejects plugins built for a higher minor version or a different major version.
For example, Qt 6.4 cannot load a Qt 6.5 plugin. Newer Qt 6 runtimes generally
accept older Qt 6 plugins when their binary interfaces match. On Windows, match
MinGW or MSVC, CPU architecture and Debug or Release configuration.
See [Qt plugin deployment](https://doc.qt.io/qt-6/deployment-plugins.html)
and [binary compatibility](https://doc.qt.io/qt-6/qt-releases.html#binary-compatibility).

### Install the preview plugin

Qt Creator loads styles with its own Qt runtime. The compiler used by the selected project
kit can differ from the one used to build Creator. For example, we tested Qt Creator 21.0.0
(Qt 6.12.1, MSVC x64) with a Release plugin built against Qt 6.5.3 MSVC x64, alongside
a separate Qt 6.5.3 MinGW x64 plugin for the application. To reproduce the MSVC build
with Visual Studio 2022 and an installed Qt MSVC kit, adjust the Qt path as needed.

```powershell
cmake -S . -B build/creator -G "Visual Studio 17 2022" -A x64 `
    -DCMAKE_PREFIX_PATH=C:/Qt/6.5.3/msvc2019_64 -DCMAKE_CXX_FLAGS=/utf-8 -DLUNA_BUILD_EXAMPLE=OFF
cmake --build build/creator --config Release
```

With Qt Creator closed, copy `build/creator/plugins/Release/styles/luna.dll` into
`C:\Qt\Tools\QtCreator\bin\plugins\styles` for this installation, then restart Qt Creator.
Keep the MinGW DLL in the MinGW kit or application directory.

See [form preview and troubleshooting](usage.md#preview-a-form-in-qt-creator).

## Tests

`LunaFrameCheck` checks frame geometry, style changes, input and form preview isolation.
On Windows it checks that dragging each edge and corner starts the matching resize operation.
`LunaExplorerCheck` exercises the 14 catalogue pages, including the font preview,
disabled controls and right-to-left layouts.
The second test requires the examples. Run both on a desktop to exercise the native window system.

On a headless machine, set `QT_QPA_PLATFORM=offscreen` for CTest. This skips native
Windows input checks, including double-clicking the title bar. Use the normal Windows
platform for those checks. The offscreen test exercises the fallback for systems
without native resizing. Set `QT_DEBUG_PLUGINS=1` to diagnose plugin loading.

For a visual comparison, run `LunaWidgetExplorer --screenshots` and
`LunaControls --screenshots` in an empty directory on a desktop with the same fonts,
locale and display scale. Expect 14 Explorer images plus `Audio.png` and `Sounds.png`.
Compare against a baseline generated the same way. Dates and focus states can vary.

[Visual references and limitations](appearance.md) · [Licenses and dependencies](dependencies.md)
