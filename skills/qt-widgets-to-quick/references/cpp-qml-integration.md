# C++ ↔ QML integration

Widgets code mixes UI and logic: `MainWindow` owns widgets *and* handlers. In
Qt Quick the UI is declarative; C++ keeps data and logic and is **observed** by
QML. Split every ported window like this:

| Was in the widget class | Goes to |
|---|---|
| widget creation, layout, `connect(widget…)` | QML |
| handler that only changes UI (clear a field, enable a button) | QML handler, inline |
| handler that calls business logic / I/O | `Q_INVOKABLE`/slot on a C++ `QObject`, called from QML |
| state shown in several widgets | `Q_PROPERTY` with `NOTIFY` on a C++ `QObject`; QML binds to it |
| widget pointers held as members (`QLabel *label`) | removed; replaced by properties |

## Registering C++ types

Use declarative registration (type must be in a `qt_add_qml_module` target):

```cpp
#include <QObject>
#include <QQmlEngine>

class AppBackend : public QObject
{
    Q_OBJECT
    QML_ELEMENT                       // instantiable:  AppBackend { }
    // QML_SINGLETON                  // one shared instance (global service)
    // QML_UNCREATABLE("provided by C++")
    Q_PROPERTY(int count READ count WRITE setCount NOTIFY countChanged FINAL)
public:
    explicit AppBackend(QObject *parent = nullptr);
    int count() const { return m_count; }
    void setCount(int c) { if (m_count == c) return; m_count = c; emit countChanged(); }
    Q_INVOKABLE void exitApplication();
signals:
    void countChanged();
private:
    int m_count = 0;
};
```

```cmake
qt_add_qml_module(myapp URI myapp
    QML_FILES Main.qml
    SOURCES appbackend.h appbackend.cpp)
```

```qml
import myapp
AppBackend { id: backend }
Button { text: backend.count; onClicked: backend.count++ }
```

Rules:
- A property needs a `NOTIFY` signal for bindings to update.
- Header must `#include <QQmlEngine>` for `QML_ELEMENT`.
- Prefer `Q_INVOKABLE` over `public slots` for methods QML calls (both work).
- Singletons with constructor arguments: `QML_SINGLETON` + static `create()`
  factory, or `engine.rootContext()->setContextProperty` only as last resort
  (not type-safe, avoid).
- Provide an existing object from `main()`: `engine.setInitialProperties(...)`
  with a `required property` in the root QML.
- Enums for QML: `Q_ENUM` in a `QML_ELEMENT` class, or `QML_NAMED_ELEMENT` +
  `Q_NAMESPACE`/`QML_ELEMENT` + `Q_ENUM_NS`.
- Value types (`QPoint`, `QRectF`, `QColor`, `QSize`, `QFont`, `QUrl`) map to
  QML basic types; `QString` ↔ `string`; `QStringList` ↔ `list<string>`;
  `QVariantMap` ↔ `var` object; `QObject*` ↔ object.
- Ownership: objects returned to QML by raw pointer from a function are owned by
  the JS engine unless they have a parent / `QQmlEngine::setObjectOwnership`.

Signals/slots → handlers:

```cpp
connect(ui->okButton, &QPushButton::clicked, this, &Dialog::accept);   // before
```
```qml
Button { text: qsTr("OK"); onClicked: dlg.accept() }                   // after
```
```qml
Connections { target: backend; function onDataLoaded(n) { … } }        // C++ signal → QML
```

Never keep a `QObject*` to a QML item in C++ (`findChild`, `rootObjects()[0]`
pokes). If C++ really needs to trigger UI, add a signal on the backend and
handle it in QML.

## Models

Existing `QAbstractItemModel` subclasses work in views unchanged.

```cpp
class TodoModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
public:
    enum Roles { TitleRole = Qt::UserRole + 1, DoneRole };
    QHash<int, QByteArray> roleNames() const override
    { return { {TitleRole, "title"}, {DoneRole, "done"} }; }
    …
};
```

```qml
ListView {
    model: TodoModel { }
    delegate: ItemDelegate {
        required property string title
        required property bool done
        text: title
        // writing back: model.done = … (use `required property var model` or ListView.view.model.setData)
    }
}
```

- Widgets used the display role; QML exposes it as `display` (and
  `decoration`, `edit`, `toolTip`) by default. Roles you read in C++ with
  `Qt::UserRole+n` need `roleNames()`.
- `QStandardItemModel`: works; roles via `setItemRoleNames()`.
- `QStringListModel`/`QStringList` → `model: ["a","b"]` is enough.
- Selection: `ItemSelectionModel` (QtQml.Models) attached to the view
  (`TableView.selectionModel`, `TreeView.selectionModel`); `ListView.currentIndex`
  replaces `QListView::currentIndex()` for the simple case.
- `TableView`: set `clip: true`; use `columnWidthProvider` / `rowHeightProvider`
  when the default implicit sizes are not what the widget showed.
- `QSortFilterProxyModel` keeps working as a C++ proxy (expose it with a
  `QML_ELEMENT` wrapper), or use the QML `SortFilterProxyModel`
  (`import QtQml.Models`, Qt 6.10+, technology preview).
- Editing: delegates create `TextField` editors and call `model.edit = …`
  (`TableView.onCommit` with `TableView.editDelegate`).
- Changes must be signaled (`beginInsertRows`, `dataChanged`) — views don't
  poll.
- Item-based convenience widgets (`QListWidget`, `QTableWidget`,
  `QTreeWidget`) have no QML counterpart: replace by a model class.

## Properties of the old QWidget API worth turning into Q_PROPERTYs

When a custom widget had setters like `setValue(int)`, `setColor(QColor)`,
expose them as `Q_PROPERTY(... NOTIFY)` so QML can bind (`value: slider.value`).
For `QCanvasPainterItem` also call `update()` in the setter
(custom-painted-items.md).

## Two-way widget wiring (slider <-> view) becomes one property

Widgets code often wires `slider.valueChanged -> view.setX` **and**
`view.xChanged(int) -> slider.setValue`, with integer scaling (`/10`, `/1000`),
sometimes with quirks from the round trip (truncation feeding back into the
view). In QML make the C++ property the single source of truth and bind the
control to it:

```qml
Slider { from: 0; to: 360; stepSize: 0.1; value: view.angle
         onMoved: view.angle = value }          // onMoved: user input only
```

## Threads and timing

- QML runs on the GUI thread; the scene graph renders on the render thread
  (on most platforms). That is why `QCanvasPainterItemRenderer` copies data in
  `synchronizeData()`.
- Long-running work stays in `QThread`/`QtConcurrent`/`QPromise`; return by
  signal.
- `QTimer::singleShot(0, …)` patterns → `Qt.callLater(fn)` in QML.

## Debugging help

- Missing type → "X is not a type": module not imported, header not in
  `SOURCES`, or `QML_ELEMENT` without `Q_OBJECT`/`#include <QQmlEngine>`.
- "Cannot assign to non-existent property": Q_PROPERTY missing or private.
- "ReferenceError: x is not defined": id not visible; ids are scoped to the QML
  file.
- Run with `QT_LOGGING_TO_CONSOLE=1` (Windows GUI apps hide stderr).
- `QML_ELEMENT` types register automatically only with `qt_add_qml_module`
  (not `qt_add_executable` alone).
