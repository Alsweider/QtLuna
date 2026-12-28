# Visual references

The active blue caption, frame edges and button placement follow the Windows XP Professional
screenshots of [Notepad](https://guidebookgallery.org/pics/gui/applications/office/notepad/winxppro.png)
and [Display Properties](https://guidebookgallery.org/pics/gui/settings/appearance/winxppro-1-1.png)
from GUIdebook. At 100% scale the main window has a 30 px caption and 4 px borders.
Dialogs use 29 px and 3 px. Caption buttons are 21 px square with a 2 px gap.
The [screen saver](https://guidebookgallery.org/pics/gui/settings/screensaver/winxppro.png)
and [desktop](https://guidebookgallery.org/pics/gui/desktop/full/winxppro.png) captures
also inform the buttons, tab surfaces, scrollbars, selection fields and inactive frames.
The [download dialog](https://www.supergeek.cl/noticias/site/artic/20250121/imag/foto_0000000420250121172259/barraprogreso.jpg)
provides a visual reference for the green progress blocks. It is a compressed image.
Rounding, lighting, text rasterization and interactive states remain approximations.

`QDial` and `QLCDNumber` use the Luna palette for Qt-specific controls. Their appearance
is an interpretation. QLCDNumber retains its own segment drawing. An explicit palette
takes precedence over the default LCD colors. The test suite also renders lists, tables,
trees, date and time editors, calendar, toolbox, text editors, splitters and other
composite widgets. These combine Luna primitives with Qt's own painting.

Further references include [Task Manager](https://guidebookgallery.org/pics/gui/system/managers/tasks/winxppro-1-1.png)
for header and status bar details, [Internet Explorer](https://guidebookgallery.org/pics/gui/applications/internet/browser/winxppro.png)
for toolbar surfaces and grip details and [Date and Time Properties](https://guidebookgallery.org/pics/gui/settings/timedate/winxppro-1-1.png)
for calendar colours. Qt retains its own date layout and locale. The calendar
view is identified by its Qt internal object name. Recheck it after Qt upgrades.
The standard document and folder icons are drawn by the plugin.
