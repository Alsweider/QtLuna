# Contributing to QtLuna

## Report a problem

Include your operating system, Qt version, compiler, display scale and the style
key (`luna` or `luna-frame`). Describe how to reproduce the problem and what
you expected. For a form preview, include the Qt Creator version from its About dialog.
A small example or a screenshot of the affected control helps.

## Make a change

1. [Build the project and run the tests](docs/build.md).
2. Keep the change focused. Use the existing C++17 conventions and the supplied
   `.clang-format` for the code you touch.
3. For a painting change, compare the affected Explorer page before and after.
   Check focus, hover, disabled and right-to-left states. For a window change,
   test maximizing, restoring and dragging on a desktop.
4. Describe the affected controls, the systems you tested and any remaining limitations.
   Add a regression test when fixing a reproducible defect.

## Where to look

| Task | Files |
| --- | --- |
| Plugin keys and loading | `style/lunastyleplugin.cpp`, `style/luna.json.in` |
| Palette, fonts and form previews | `style/lunastyle.cpp` |
| Measurements and hit areas | `style/lunametrics.cpp` |
| Shared colors, gradients and button faces | `style/lunapaint.h`, `style/lunapaint.cpp` |
| Qt drawing overrides | `style/lunaprimitives.cpp`, `style/lunacontrols.cpp`, `style/lunacomplexcontrols.cpp` |
| Window selection, borders and captions | `style/lunaautoframe.cpp`, `frame/` |
| Explorer catalogue and sample pages | `example/explorer/pages.cpp` and the four page groups in that folder |
| Window and preview tests | `tests/framecheck.cpp` |

For a new sample, add the widget to the appropriate page and list its Qt class in
the catalogue. The Explorer test verifies the listed classes at runtime.

Public pull requests that touch the build, examples, tests or plugin run the Ubuntu
checks. The macOS and packaging jobs are started manually. Keep contributions
compatible with the [BSD 3-Clause license](LICENSE).
