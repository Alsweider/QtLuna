# Licenses and dependencies

QtLuna's plugin, frame code, examples and tests use the [BSD 3-Clause license](../LICENSE).
Keep its notices and conditions with redistributed source. For binary distributions,
include the license in the documentation or accompanying material.

## Building the plugin

QtLuna links to Qt 6 Widgets, GUI and Core. The plugin downloads contain the
QtLuna plugin and its license. They use the Qt runtime of the host application.
Building from source requires a compatible Qt kit.

QtLuna draws the controls and window frames itself, so you can use it without
installing a Windows theme. If Tahoma is installed, QtLuna uses it to match
Windows XP. Otherwise, the app keeps its usual font and text may look different
from the [screenshots](../README.md).

## Standalone Explorer

The 1.3.2 Explorer packages include dynamically linked Qt Base 6.5.3 libraries
and platform plugins under LGPLv3. See the [Qt notice](../packaging/explorer/Qt-NOTICE.txt),
[license texts and third-party notices](../packaging/explorer/licenses/) and
[corresponding Qt Base source](https://download.qt.io/archive/qt/6.5/6.5.3/submodules/qtbase-everywhere-src-6.5.3.tar.xz).

The Ubuntu package also includes ICU 56 and its [license](../packaging/explorer/ICU-license.html).
The Windows package includes MinGW runtime libraries and their notices.
When changing the packaged runtime, check the exact files, notices and corresponding source
for that version. See [Qt's distribution guidance](https://www.qt.io/development/open-source-lgpl-obligations).
