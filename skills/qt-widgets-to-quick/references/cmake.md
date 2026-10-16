# CMake changes

(The `qt-cmake-project` skill covers general CMake structure; this lists only
what changes for Widgets → Quick.)

## Minimal pair (from the examples)

Before (`analogclock_widgets`):

```cmake
find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)
qt_standard_project_setup()
qt_add_executable(analogclock analogclock.cpp analogclock.h main.cpp)
target_link_libraries(analogclock PRIVATE Qt6::Core Qt6::Gui Qt6::Widgets)
```

After (`analogclock_quick`):

```cmake
find_package(Qt6 REQUIRED COMPONENTS Core Gui Quick CanvasPainter)
qt_standard_project_setup()          # use REQUIRES 6.12 when QCanvasPainter is used

qt_add_executable(analogclock main.cpp)

qt_add_qml_module(analogclock
    URI analogclock
    SOURCES
        analogclock.cpp analogclock.h
        analogclockrenderer.cpp analogclockrenderer.h
    QML_FILES
        Main.qml
)

target_link_libraries(analogclock PRIVATE Qt6::Core Qt6::Gui Qt6::Quick Qt6::CanvasPainter)
```

## Rules

| Item                 | Rule                                                                                                                                                                                                                                                                                                             |
| -------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Components           | Remove `Widgets` (and `OpenGLWidgets`, `PrintSupport` if not needed). Add `Quick`; `CanvasPainter` only with `QCanvasPainterItem`; `QuickControls2` only if C++ calls `QQuickStyle`; `QuickLayouts`/`QuickControls2` are loaded at runtime by the QML imports, no link needed (but static builds must link them) |
| `Qt6::CanvasPainter` | needs Qt 6.12+ (6.11 was a tech preview with a different API); it is a separate module (`find_package(Qt6 COMPONENTS CanvasPainter)`)                                                                                                                                                                                                                      |
| QML module           | one `qt_add_qml_module` per target; `URI` is the import name used in `loadFromModule("URI", "Main")` and `import URI`                                                                                                                                                                                            |
| C++ types for QML    | list in `SOURCES` (headers with `QML_ELEMENT` must be listed so the registration is generated)                                                                                                                                                                                                                   |
| QML files            | `QML_FILES`; component files must start with an uppercase letter; singletons need `set_source_files_properties(Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)` *before* `qt_add_qml_module`                                                                                                                    |
| Resources            | `RESOURCES a.png fonts/x.ttf` in the module or `qt_add_resources`                                                                                                                                                                                                                                                |
| Style conf           | `qt_add_resources(<target> "controls_conf" PREFIX "/" FILES qtquickcontrols2.conf)`                                                                                                                                                                                                                              |
| AUTOMOC              | `qt_standard_project_setup()` turns it on; `.ui` → remove `AUTOUIC` inputs and `ui_*.h` includes                                                                                                                                                                                                                 |
| Policy               | Set `qt_policy(SET QTP0001 NEW)` (default resource prefix `/qt/qml/`) to silence the warning in older Qt                                                                                                                                                                                                         |
| Windows GUI          | `WIN32_EXECUTABLE TRUE`, `MACOSX_BUNDLE TRUE` stay                                                                                                                                                                                                                                                               |
| Install/deploy       | `qt_generate_deploy_app_script` stays; use `qt_generate_deploy_qml_app_script` when QML imports must be deployed                                                                                                                                                                                                 |
| Tests                | Qt Quick Test replaces QTest GUI tests of widgets (see the qt-qml-test skill)                                                                                                                                                                                                                                    |
| Translations         | `qt_add_translations(<target> TS_FILES …)`                                                                                                                                                                                                                                                                       |

Language-server hints: `qmllint`/`qmlls` need the build dir (`-I <build>`) with
the generated `.qmltypes`; run a build first.

## Other details from real ports

- Keep the original `qt_add_resources(<target> "name" PREFIX "/res/foo" FILES ...)`
  when C++ loads files as `:/res/foo/x.jpg`; moving them into
  `qt_add_qml_module(RESOURCES ...)` changes the path to `:/qt/qml/<URI>/x.jpg`.
- Add the `qtquickcontrols2.conf` resource
  (`qt_add_resources(<t> "controls_conf" PREFIX "/" FILES qtquickcontrols2.conf)`).

## Surprises in the output

- `Qt6::CanvasPainter` depends on Widgets (it contains `QCanvasPainterWidget`):
  the compile line gets `-DQT_WIDGETS_LIB` and the Widgets include path, and
  `Qt6CanvasPainter.dll` loads `Qt6Widgets.dll`. That is not Widgets code in
  your project; judge "no Widgets" by your sources and by the `Qt6::` libraries
  you link, not by the process's loaded DLLs.

## Keep `Widgets`?

Only if some widget code remains (hybrid, e.g. `QQuickWidget` hosting QML in a
Widgets app, or `QCanvasPainterWidget`). Then `QApplication` stays and both
`Widgets` and `Quick` (or `QuickWidgets`) are linked.

## Warnings seen when porting

- `Qt policy QTP0001 is not set` — add `qt_policy(SET QTP0001 NEW)`.
- `QML_ELEMENT` type missing in QML → header not in `SOURCES`, or module `URI`
  not imported in the QML file.
