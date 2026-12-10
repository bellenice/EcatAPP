# EtCapp + Qt Advanced Docking System

ADS is vendored under `third_party/Qt-Advanced-Docking-System` and is built as a
static library by the top-level CMake project. Configure and build EtCapp from
this directory with Qt 5 or Qt 6:

```bash
cmake -S . -B build
cmake --build build
```

## Current layout

The main window follows an RTSys-style industrial software layout:

- Right: `轴参数`, backed by an editable parameter table.
- Bottom: `输出`, a read-only log view (no command input).
- Center: a dynamic document workspace. Tools opened from the ribbon create
  closable tabs only when the user opens them.

The ADS layout supports docking, tabbing, floating, closing, auto-hide,
reordering and middle-click tab closing. New industrial tools can be added by
calling `createDocument()` from a ribbon or menu action and replacing the
placeholder `ToolPage` with a dedicated widget.

## UI forms (`.ui`)

Panel and tool layouts live under `ui/` and are edited in Qt Designer.
Matching widget classes under `widgets/` call `setupUi()` and own the logic:

| Form | Widget class | Role |
|------|--------------|------|
| `ui/AxisParameters.ui` | `AxisParameters` | Right parameter table |
| `ui/OutputPanel.ui` | `OutputPanel` | Bottom output log |
| `ui/ToolPage.ui` | `ToolPage` | Placeholder document page |

`MainWindow` stays code-driven for the ADS shell and ribbon. Open any `.ui`
file in Qt Creator to drag-and-drop controls; rebuild after saving.

## Stylesheet

Application look-and-feel lives in `resources/styles/app.qss` and is loaded
from `main.cpp` via `resources/resources.qrc` (`:/styles/app.qss`). Edit the
`.qss` file to change colors and spacing; rebuild so the resource is updated.

## RTSys-style top function area

The top area is now organized as a three-level light ribbon:

1. The normal menu bar keeps the application-level drop-down menus `文件` and
   `窗口`.
2. On that same menu-bar row, `常用`, `控制器`, `编辑`, `视图`, `工具` and
   `调试` are embedded as clickable tabs rather than drop-down menus.
3. The area below the menu bar switches to a page of large icon buttons.
   The icons currently use Qt standard line-style icons as temporary assets.

Switching a category only changes the button page below it; it does not open a
menu. Each page is divided into labeled groups, with vertical separators between
groups. The buttons currently open the existing dynamic document pages, so the
real device features can be added later without changing the layout structure.
