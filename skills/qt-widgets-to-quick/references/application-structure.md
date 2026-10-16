# Application structure

## main.cpp

```cpp
// Before
#include <QApplication>
#include "mainwindow.h"
int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    MainWindow w;
    w.show();
    return app.exec();
}
```

```cpp
// After
#include <QGuiApplication>
#include <QQmlApplicationEngine>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);

    QQmlApplicationEngine engine;
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed,
        &app, []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);
    engine.loadFromModule("myapp", "Main");   // URI of qt_add_qml_module

    return app.exec();
}
```

- **Carry over every `QApplication::setAttribute(Qt::AA_…)` call** as
  `QGuiApplication::setAttribute(…)`, in the same place (before the app object
  when the original did so). Most attributes still apply to Qt Quick; e.g.
  `Qt::AA_DontUseNativeMenuBar` is what keeps `MenuBar` inside the window on
  macOS (see the menu bar notes below). Dropping it changes the app's look.
- Keep `QCoreApplication::setOrganizationName/ApplicationName` (QSettings,
  paths, StandardPaths).
- Keep `QTranslator` installation before loading the engine; call
  `engine.retranslate()` after switching language at runtime.
- `QApplication::setStyle("Fusion")` is irrelevant now; Controls style is
  selected by `qtquickcontrols2.conf` or `QQuickStyle::setStyle()` (styling.md).
- `QApplication::setWindowIcon(QIcon)` → `QGuiApplication::setWindowIcon(QIcon)`
  (same call, different class).
- Command-line parsing, `QSettings`, logging → unchanged.
- `qApp`/`qGuiApp`: `QApplication`-specific API (`activeWindow`, `allWidgets`,
  `setStyleSheet`) has no Quick counterpart. `qGuiApp` is fine.
- If the Widgets app created `MainWindow` with constructor arguments or injected
  objects, create them in `main()` and give them to QML via
  `engine.setInitialProperties({{"backend", QVariant::fromValue(&backend)}})` or
  `qmlRegisterSingletonInstance` / `QML_SINGLETON` + `QML_ELEMENT`.

### Compile-time macros in UI text

QML cannot see preprocessor macros. `QT_VERSION_STR`, `APP_VERSION`,
`PROJECT_VERSION`-style `target_compile_definitions`, `__DATE__`, `NDEBUG`, …
used in titles, About boxes or labels must come from C++. Decide this up front;
do not try a QML-only workaround first.

```cpp
// main.cpp: QT_VERSION_STR is a string literal (compile-time Qt version)
engine.setInitialProperties({{"qtVersion", QStringLiteral(QT_VERSION_STR)}});
engine.loadFromModule("myapp", "Main");
```

```qml
// Main.qml
ApplicationWindow {
    required property string qtVersion
    title: qsTr("My App (Qt %1)").arg(qtVersion)
}
```

- Components other than `Main` need the value too → a `CONSTANT` `Q_PROPERTY`
  on a `QML_SINGLETON` backend instead of an initial property.
- `qVersion()` is the *runtime* Qt version; not the same as `QT_VERSION_STR`
  (compile-time) when the app runs against a newer Qt. Keep what the original
  used.
- Equivalents that already exist in QML: `QCoreApplication::applicationName/
  applicationVersion/organizationName` → `Qt.application.name/version/
  organization`; `Q_OS_*` checks for UI decisions → `Qt.platform.os`.

## QMainWindow → ApplicationWindow

| QMainWindow | ApplicationWindow |
|---|---|
| `setMenuBar` | `menuBar: MenuBar { … }` |
| `addToolBar` | `header: ToolBar { RowLayout { ToolButton { action: … } } }` |
| `statusBar()->showMessage(msg)` | `footer: ToolBar { Label { text: window.statusText } }` and a `property string statusText`; timeouts via `Timer` |
| `setCentralWidget(w)` | content as the window's children (`anchors.fill: parent`) |
| `setWindowTitle` | `title:` |
| `setWindowIcon` | `QGuiApplication::setWindowIcon()` in C++ (QML `Window` has no icon property) |
| `showFullScreen/Maximized` | `visibility: Window.FullScreen / Maximized`; `visible: true` |
| `QDockWidget` | no direct equivalent (see SKILL.md Hard cases) |
| `closeEvent` | `onClosing: (close) => { close.accepted = canClose }` |

Menu bar:

```qml
menuBar: MenuBar {
    Menu {
        title: qsTr("&File")               // keep mnemonics
        Action { text: qsTr("&New…"); shortcut: StandardKey.New; onTriggered: … }
        MenuSeparator { }
        Action { text: qsTr("E&xit"); shortcut: StandardKey.Quit; onTriggered: Qt.quit() }
    }
}
```

- `Action` declared directly inside a `Menu` works (used in examples/basiclayouts_quick); `MenuItem { action: act }` also
  works for an action declared elsewhere (shared with a toolbar button).
- `QAction::setCheckable/setChecked` → `checkable: true; checked: …`.
- `QAction::setShortcut(QKeySequence::Quit)` → `shortcut: StandardKey.Quit`
  (portable keys are the same set). Literal sequences: `shortcut: "Ctrl+S"`.
- `QAction::setEnabled(false)` → `enabled: false`.
- `QAction::setIcon` → `icon.source: "qrc:/…"` / `icon.name` (theme icon).
- `QAction::triggered` → `onTriggered`.
- Since Qt 6.8 `MenuBar` is a native menu bar on macOS (like `QMenuBar`), and
  custom `delegate`s on menus are then not used. If the original set
  `Qt::AA_DontUseNativeMenuBar` (or `menuBar()->setNativeMenuBar(false)`), the
  menus were inside the window: keep that with
  `QGuiApplication::setAttribute(Qt::AA_DontUseNativeMenuBar)` in `main.cpp`
  (it is a runtime attribute, not a CMake setting). Grep for both before
  porting the menu bar.

## Dialogs

Modal `exec()` becomes `open()` + signals.

```cpp
// Before
QMessageBox::StandardButton r = QMessageBox::question(this, tr("Quit"), tr("Save changes?"),
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
if (r == QMessageBox::Save) save();
```

```qml
// After
MessageDialog {
    id: quitDialog
    title: qsTr("Quit")
    text: qsTr("Save changes?")
    buttons: MessageDialog.Save | MessageDialog.Discard | MessageDialog.Cancel
    onButtonClicked: (button, role) => { if (button === MessageDialog.Save) backend.save() }
}
// quitDialog.open()
```

This shows the `open()` + signal pattern only. `MessageDialog` has no icon, so
the question mark of `QMessageBox::question` is lost on Windows and Linux; when
the icon matters, use a `Dialog` with an icon instead (decision table in
widget-mapping.md, "`QMessageBox`: `MessageDialog` or `Dialog`").

```qml
// QDialog subclass
Dialog {
    id: dlg
    title: qsTr("Settings")
    modal: true
    anchors.centerIn: Overlay.overlay
    standardButtons: Dialog.Ok | Dialog.Cancel
    onAccepted: backend.apply(nameField.text)
    ColumnLayout { TextField { id: nameField } }
}
```

`QDialog::accept()/reject()` → `dlg.accept()/reject()`; result codes → signals.
`QFileDialog::getOpenFileName` → `FileDialog { onAccepted: backend.load(selectedFile) }`
(`selectedFile` is a `QUrl` → `toLocalFile()` in C++).

For `QDialog` classes that were reused with data in/out, create a QML component
`SettingsDialog.qml` with `property` aliases and `signal applied(...)`.

## Qt Designer `.ui` files

There is no `.ui` loader for Quick. For each `.ui`:

1. Read the XML (`uic` is not needed): widget tree → QML tree; `<layout class=…>`
   → layouts.md; `<property name="…">` → QML property of the same meaning;
   `<connection>` → signal handlers; `<tabstops>` → `KeyNavigation`/order.
2. Names (`objectName` such as `pushButton_ok`) → `id` (lower camel case);
   keep `objectName` only when C++ looks it up (avoid; prefer properties).
3. `<widget class="QWidget" name="…" ><customwidgets>` promoted widgets → your
   `QML_ELEMENT` item types.
4. Delete the `.ui` and `AUTOUIC` usage; `set(CMAKE_AUTOUIC …)` / `qt_standard_project_setup`
   keeps harmless.
5. Translate strings: `<string>` → `qsTr("…")` with the same source text so
   existing `.ts` entries still match (context becomes the QML file name).

## Resources

- `.qrc` containing images/fonts: either keep `qt_add_resources` or move files
  to `qt_add_qml_module(… RESOURCES a.png b.svg)`. In QML reference them
  relatively (`source: "images/a.png"`) when in the module or `"qrc:/…"`.
- Icons from the theme: `icon.name: "document-new"`.
- Fonts: `QFontDatabase::addApplicationFont()` in C++ before loading the engine,
  or `FontLoader { source: … }` in QML.

## Settings, persistence

`QSettings` remains the same in C++; expose via a backend. QML-only option:
`Settings` (`import QtCore`) with `property` bindings:

```qml
import QtCore
Settings { category: "window"; property alias x: window.x; property alias y: window.y }
```

## Timers, threads, async

A `QTimer` (or `startTimer`/`timerEvent`) in a widget is ported by **what it
drives**, not by where it was declared:

| The timer… | Port to | Why |
|---|---|---|
| calls `update()` on a custom-painted widget (clock tick, blink) | `QTimer` member of the `QCanvasPainterItem` → `QQuickItem::update()` (custom-painted-items.md) | state lives in the item; pause it when not visible |
| steps an animation (interpolates a value every few ms) | QML `NumberAnimation`/`Behavior` on a property, or `FrameAnimation` for per-frame work | synced to the frame; no fixed interval to tune |
| runs application logic (polling, autosave, timeouts, retries, simulation steps, data refresh) | C++ backend `QObject` with a `QTimer`; QML binds to the resulting properties | it was only in the widget by accident; keeps working headless and testable |
| does UI-only behaviour (clear a status message, debounce typing, delay a tooltip) | QML `Timer { interval; repeat; running; onTriggered }` | no C++ round trip |
| `QTimer::singleShot(0, …)` "after the event loop" | `Qt.callLater(fn)` in QML, unchanged in C++ | |

QML `Timer` is driven by the animation timer: **its resolution is about 16 ms
at best** and it ticks only while the event loop runs. A timer with an interval
below ~16 ms, or one whose period matters (sampling, protocol timeouts), stays
a C++ `QTimer`. When unsure whether a slot is logic or UI, ask whether it would
still have to run with no window shown; if yes, it is logic.

`QThread`/`QtConcurrent`: keep in C++; deliver results via signals (queued) to
the QObject exposed to QML. Never touch QML objects from a worker thread.

## Window management

| Widgets | Quick |
|---|---|
| multiple top-level `QWidget`s | `Window { … }` instances (declared in the root or created by `Loader`/`Component.createObject`) |
| `QWidget::activateWindow/raise` | `window.requestActivate()`, `window.raise()` |
| `QDesktopWidget`/`QScreen` | `Screen` attached property, `Qt.application.screens` |
| `QWidget::grab()` | `item.grabToImage(callback)`; window: `QQuickWindow::grabWindow()` |
| `QApplication::clipboard()` | `QGuiApplication::clipboard()` in C++, or `TextEdit.copy()/paste()` |
| `QDesktopServices::openUrl` | unchanged (C++) or `Qt.openUrlExternally(url)` |
| `QApplication::quit` | `Qt.quit()` or `Qt.exit(code)` |
