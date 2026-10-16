# Porting a large Widgets application

Lessons from staged ports of real multi-window apps. Read this before touching
an app that cannot be ported in one go.

## Strategy

- **Stage it; keep build and tests green at every commit.** Typical order:
  shell/main window → custom-painted views → secondary windows → overlays and
  menus → delete the Widgets leftovers → remove `Qt6::Widgets` from CMake.
- **Extract a widget-free controller first.** Move everything that is not
  drawing out of the window class into a plain `QObject` (model,
  `QItemSelectionModel` and `QUndoStack` — both are not QtWidgets — file I/O,
  edit operations, queries used by scripts/tests). Report status text, title and
  selection state as **signals**, never by touching widgets. The old window
  becomes a thin view over it, so tests keep running while the QML view is built;
  then delete the window.
- **Slots that both compute and touch widgets** (typical in a large
  `QMainWindow`): split them. The computation becomes a backend
  `Q_INVOKABLE` that takes and returns plain values; reading and writing the
  UI (current selection, current item, field text) moves to QML. Keep them on
  a checklist: they are reached only from actions and easily get lost.
- **Know what keeps Qt Widgets linked.** `QGraphicsScene`/`QGraphicsItem` are
  QtWidgets classes and need a `QApplication`. If the app's data lives in a
  `QGraphicsScene`, the Quick UI can keep using that scene as its model without
  showing any widget, but the app still links `Qt6::Widgets` until the scene is
  replaced by a model of its own. Make that replacement a separate stage
  (`graphics-view-to-canvaspainter.md`).
- **Check the rest with a grep, not by memory:** `QApplication::` (font and
  clipboard → `QGuiApplication`), `QToolTip::font()` (→ application font),
  `QPrinter` (→ `QPdfWriter`, QtGui, same output; drops PrintSupport which links
  Widgets), `QFileDialog::getOpenFileContent` (WebAssembly only — keep it behind
  `Q_OS_WASM`).

## Exceptions at the QML boundary

Qt does not support exceptions propagating through slots or meta-calls, so an
exception must not leave a `Q_INVOKABLE` or slot that QML calls. If the C++
code can throw, catch in each invokable and report the failure in a form QML
can handle: a return value (`bool`, or a `Q_GADGET` result with value and
error) or an `errorOccurred(QString)` signal. A small helper avoids repeating
the `try`/`catch`:

```cpp
template <typename F> bool Backend::guarded(F &&f)
{
    try { f(); return true; }
    catch (const std::exception &e) { emit errorOccurred(QString::fromUtf8(e.what())); return false; }
}
Q_INVOKABLE bool save(const QUrl &url) { return guarded([&] { m_doc.save(url.toLocalFile()); }); }
```

Keep the throwing C++ API for C++ callers and tests.

## Modal prompts in business code (`QMessageBox::question`, `exec()`)

QML dialogs are asynchronous: `open()` returns at once. Make the C++ flow
asynchronous too, instead of blocking until the user answers:

- **Split the function at the prompt.** The first part emits a request
  (`questionRequested(id, title, text, buttons)`) and returns; the rest runs in
  `respond(id, answer)`, which the QML dialog calls from `onAccepted` /
  `onRejected`. Keep the continuation per `id` (e.g. a `std::function`).
- **One dialog service singleton** owns the requests; a `DialogHost.qml`
  presents them. `QMessageBox(parent)` opened over its parent window, but a QML
  `Dialog` opens in the window that contains it, so with several windows put a
  host in each and route the request to the window it came from (fallback:
  the active one, `activeHost` set from `onActiveChanged`). A single-window app
  needs one host.
- **Headless default:** with no host connected, answer immediately with the
  caller's default button, so tests, CLI and scripts never wait. Tests connect
  a responder that answers immediately and records the messages.
- Error reports raised during event dispatch need no answer: show them with a
  non-blocking `post(icon, title, text)`; log when no UI is attached.
- **Avoid a nested event loop** (`QEventLoop::exec()` until QML answers) to
  keep a synchronous API: every other event runs inside it (repeated user
  actions, timers, `deleteLater`), so the caller may resume with its objects
  deleted or its state changed, and inside event dispatch it can hang. If a
  staged port uses one as a temporary bridge to `QDialog::exec()` semantics,
  mark it as such and remove it in a later stage.

## Custom painting that must also export

Write the drawing **once** against a small abstract painter interface
(`drawPath/drawText/drawImage/translate/save/restore`) with two backends:

| Backend | Used for |
|---|---|
| `QPainter` adapter | PNG/PDF export, previews, tests (render to `QImage`, inspect pixels) |
| recorder → display list | the live view: record on the GUI thread, replay with `QCanvasPainter` on the render thread |

- Record the frame in **`updatePolish()`** when the data lives in GUI-thread
  objects (a model, a scene); `synchronizeData()` then only takes the finished
  list over. Querying GUI-thread objects from the render thread causes warnings
  and races.
- A `QTableView::grab()` export disappears with the view: render the same
  painter to a `QImage` at the table's full size instead.
- **Large tables:** draw cells, headers and selection on **one**
  `QCanvasPainterItem` that culls to the viewport, rather than per-cell
  delegates/`Shape`s. Headers drawn on the canvas stay in sync with scroll and
  zoom for free. The item owns scroll offset and zoom, turns mouse input into
  selections on a shared `QItemSelectionModel`, and keeps the cell under the
  cursor fixed when the wheel zooms.
- **Scrollbars:** the attached `ScrollBar.horizontal/vertical` only auto-wire on
  `Flickable`/`ScrollView`. For a custom item use sibling `ScrollBar`s whose
  `size` is bound to visible/content and `position` to offset/content, and
  write the offset back in `onPositionChanged: if (pressed) …`.
- Move view-independent state (zoom level, fit scale, column width) out of
  widget-bound helpers into a pure class; a closed-form "fit" (`min(availW/cols,
  availH/rows)`) beats iterating against header/scrollbar feedback.

## Overlays, tours, "spotlight a widget"

- Replace `findChild`/`objectName` lookups by an **attached property** that
  registers the item in a weak registry: `Foo.name: "canvasArea"`. (`id` is a
  reserved word in QML — use `name`.) The overlay asks the registry for the
  rectangle mapped into its own coordinates; return a null rect when the item is
  hidden or in another window.
- One overlay instance **per window**, each with a `role`; the controller says
  which window currently shows the step, falling back to the main one when the
  other window is not open.
- Run a step's side actions (switch tab, open a window) **before** publishing the
  new step, so the target exists when the overlay measures it.

## Menus built from data

`Menu { Instantiator { model: items; delegate: MenuItem {…}
onObjectAdded: (i, o) => menu.insertItem(i + fixedCount, o)
onObjectRemoved: (i, o) => menu.removeItem(o) } }`, refreshing `items` in
`onAboutToShow` (content that appears on disk while the app runs). Escape a
literal `&` as `&&` in `text`. Do not name a `Menu` component's id `menu`
(`id-shadows-member` lint).

## Translations

Reuse existing `.ts` entries: `qsTranslate("OldContextName", "same source
text")` keeps old translations working after `tr()` moves to QML. Do not
rewrite source strings during the port. Regenerate `.ts` at the end with the
project's own target.

## Testing a QML port

- **Widget polling helpers die with the widgets.** `topLevelWidgets()` +
  `QMessageBox` dismisser timers → the responder object above; widget-only tests
  (window title, close events, table-view zoom) are dropped, their behaviour
  re-tested on the QML side. For tests that triggered `QAction`s, a tiny shim
  that maps action names to the backend invokables ports them cheaply.
- **Send input through a shown window**, as the app gets it: show the
  `QQuickWindow`, `QTest::qWaitForWindowExposed()`, then `QTest::mouseClick()`
  & co. on the window (Qt Quick Test: `mouseClick()` in a `TestCase`). Use
  `QT_QPA_PLATFORM=offscreen` on CI. Events sent straight to an item with
  `sendEvent` bypass the window's delivery: Pointer Handlers (`TapHandler`,
  `DragHandler`, …) never see them.
- **Load the real QML:** `QQmlComponent(&engine, "Uri", "Window")
  .createWithInitialProperties({...})` in a test catches missing types and
  required properties; optional collaborators should be non-required properties
  defaulting to `null`. Find actions by `text` among children and `trigger()`.
- **Look at real frames too.** Tests passing under `offscreen` prove behaviour,
  not looks: also run the app on the real platform and inspect a
  `grabWindow()` screenshot of each new window or overlay (SKILL.md step 8).
- Persisted state (tour progress, settings) leaks between tests: reset it per
  test or use unique ids, and redirect `QSettings` to a temp dir.

## Build gotchas

- `qmltyperegistrar` includes each `QML_ELEMENT` header by **file name only**:
  add the header's folder to the include directories of the generated
  `*_qmltyperegistrations.cpp`.
- New `.cpp`/`.h` files must be added to explicit source lists; QML files to the
  module's `QML_FILES`.
- Unity builds merge anonymous namespaces: constants with the same name in two
  `.cpp` files collide — prefix them.
- Detect dark mode in QML with `Application.styleHints.colorScheme ===
  Qt.ColorScheme.Dark` (`Qt.styleHints` is not understood by qmllint).
- MSVC + ccache can leave a corrupt precompiled-header object
  (`LNK1236 cmake_pch.cxx.obj`): delete that object and rebuild.
- Run qmllint as the build's lint target after every QML change; keep it at
  zero warnings.
