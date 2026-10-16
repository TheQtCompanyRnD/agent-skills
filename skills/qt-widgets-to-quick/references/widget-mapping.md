# Widget → Qt Quick Controls mapping

All QML snippets assume:

```qml
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
```

Alternatives are separated by "or"; the first is the default choice *only when
it keeps everything the original showed and did*. If it drops something
(an icon, a button, a check box, a format), take the alternative that keeps it,
or report the loss. Never pick the first option just because it is first.

## Windows and containers

| QtWidgets | Qt Quick | Notes |
|---|---|---|
| `QMainWindow` | `ApplicationWindow` | `menuBar:`, `header:` (ToolBar), `footer:` (status bar), content as children. See application-structure.md |
| `QWidget` (top level, no parent) | `Window` (QtQuick) or `ApplicationWindow` | `Window` when no Controls/menus needed (analog clock) |
| `QWidget` (child, only a container) | `Item` / `Pane` | `Pane` paints the style background; `Item` is invisible |
| `QDialog` | `Dialog` or `Window` with `modality` | `Dialog { standardButtons: Dialog.Ok \| Dialog.Cancel; modal: true }`. By default (`popupType: Popup.Item`) a `Dialog` is drawn inside its parent window and clipped to it; a `QDialog` is its own top-level window. To keep that (not clipped to, and able to extend beyond, the main window), set **`popupType: Popup.Window`** (Qt 6.8+, desktop; falls back to `Popup.Item` where multiple windows are unsupported). Same property on `Popup`, `Menu`, `ToolTip` |
| `QFrame` | `Frame` | `QFrame::NoFrame` → `Pane`/`Item` |
| `QGroupBox` | `GroupBox { title: … }` | Child layout: `anchors.fill: parent`. Checkable group box → `GroupBox { label: CheckBox { … } }` |
| `QScrollArea` | `ScrollView` (or `Flickable` + `ScrollBar`) | `widgetResizable(true)` → `contentWidth: availableWidth` and content `width: scrollView.availableWidth` |
| `QSplitter` | `SplitView` | Child `SplitView.preferredWidth/minimumWidth/fillWidth` |
| `QTabWidget` | `TabBar` + `StackLayout` (or `SwipeView`) | `TabBar { TabButton { text: … } }`, `StackLayout { currentIndex: bar.currentIndex }`. **`TabBar` has no tab-switching keys**: `QTabWidget`'s built-in Ctrl+Tab / Ctrl+Shift+Tab and any app-defined next/previous/first/last tab actions must be rebuilt, e.g. `Shortcut { sequences: [StandardKey.NextChild]; onActivated: bar.currentIndex = (bar.currentIndex + 1) % bar.count }` (and `PreviousChild`, `0`, `bar.count - 1`) |
| `QStackedWidget` | `StackLayout` (index-driven) or `StackView` (push/pop navigation) | |
| `QToolBox` | `Frame`s in a `ColumnLayout` with visibility toggles | no built-in |
| `QDockWidget` | `SplitView` pane / `Drawer` | no built-in docking |
| `QMdiArea` | no equivalent (multiple `Window`s) | |
| `QStatusBar` | `ToolBar { Label {…} }` as `footer:` | |
| `QToolBar` | `ToolBar { RowLayout { ToolButton {…} } }` | `ToolBar` = window `header:` |
| `QMenuBar`/`QMenu` | `MenuBar { Menu { … } }` | `Menu { Action {…} MenuSeparator {} }` |
| `QStackedLayout` | `StackLayout` | |
| `QLayout` family | see layouts.md | |

## Buttons

| QtWidgets | Qt Quick | Notes |
|---|---|---|
| `QPushButton` | `Button { text }` | `setDefault/autoDefault` → `highlighted: true` or `DialogButtonBox` roles; `setFlat` → `flat: true` |
| `QToolButton` | `ToolButton` | icon-only: `icon.source`, `display: AbstractButton.IconOnly`; **coloured icons: `icon.color: "transparent"`**, else the style recolours them with `palette.buttonText`; `setAutoRepeat` → `autoRepeat`, `autoRepeatInterval`, `autoRepeatDelay` with `onClicked`; checkable exclusive groups → `ButtonGroup { buttons: [a, b] }`. Some styles draw tool buttons flat and the checked state grey, not accent coloured: a style difference, not a bug |
| `QCheckBox` | `CheckBox` | tri-state → `tristate: true`, `checkState` |
| `QRadioButton` | `RadioButton` | exclusive group: siblings in the same parent (or `ButtonGroup`) |
| `QButtonGroup` | `ButtonGroup { buttons: column.children }` | |
| `QCommandLinkButton` | `Button`/`ItemDelegate` with two-line content | |
| `QDialogButtonBox` | `DialogButtonBox` | or `Dialog.standardButtons` |

Signal mapping: `clicked` → `onClicked`; `toggled(bool)` → `onToggled` /
`onCheckedChanged`; `pressed/released` → `onPressed/onReleased`.

## Input widgets

| QtWidgets | Qt Quick | Notes |
|---|---|---|
| `QLineEdit` | `TextField` | `setPlaceholderText` → `placeholderText`; `setEchoMode(Password)` → `echoMode: TextInput.Password`; `setValidator` → `validator:`; `setMaxLength` → `maximumLength`; `setReadOnly` → `readOnly`; `returnPressed` → `onAccepted`; `textChanged` (any change, also from code) → `onTextChanged`; `textEdited` (user edits only) → `onTextEdited`; `setInputMask` → `inputMask` |
| `QTextEdit` / `QPlainTextEdit` | `ScrollView { TextArea { wrapMode: TextEdit.Wrap } }` | `setPlainText` → `text`; rich text → `textFormat: TextEdit.RichText`; `clear()` exists; `setReadOnly` → `readOnly` |
| `QTextBrowser` | `ScrollView { TextArea { readOnly: true; textFormat: TextEdit.RichText; onLinkActivated: Qt.openUrlExternally(link) } }` | |
| `QSpinBox` | `SpinBox { from; to; value; stepSize }` | integer only |
| `QDoubleSpinBox` | `DoubleSpinBox` (Qt 6.11+; on older Qt use `SpinBox` with integer scaling + `textFromValue`/`valueFromText`) | `decimals`, `from`, `to`, `stepSize` |
| `QComboBox` | `ComboBox { model: [...] }` | `currentIndex`, `currentText`, `activated(int)` → `onActivated`; editable → `editable: true`; item data → model with `textRole`/`valueRole` + `currentValue` |
| `QSlider` | `Slider { from; to; stepSize; orientation }` | `valueChanged` → `onValueChanged`; `sliderMoved` / `actionTriggered` → `onMoved` (user only, but unlike `sliderMoved` also fires for keys and wheel: check `pressed` if only drags count); `sliderPressed`/`sliderReleased` → `onPressedChanged`; `setTracking(false)` → `live: false`. **No tick marks** (`setTickPosition`): add a small `TickedSlider.qml` (a `Repeater` of 1 px rectangles placed from `handle.width/height` and `availableWidth/Height`; `QSlider`'s default interval is the page step). A property named `vertical` in a derived component fails ("Cannot override FINAL property"): use `isVertical` |
| `QScrollBar` | `ScrollBar` | usually attached: `ScrollBar.vertical: ScrollBar {}`; for a custom item see large-app-porting.md |
| `QDial` | `Dial` | |
| `QDateEdit` / `QTimeEdit` / `QDateTimeEdit` | no built-in → `SpinBox`es/`Tumbler`s or a custom component (e.g. `TextField` + `Date` value) | `Tumbler` is the usual touch replacement. **Displayed text must use the widget's format, never raw ISO / `Date.toString()`**: default `displayFormat` is the locale's short format → `value.toLocaleString(Qt.locale(), Locale.ShortFormat)` (`toLocaleDateString` / `toLocaleTimeString` for `QDateEdit` / `QTimeEdit`; same text as the widget in every locale); explicit `setDisplayFormat("dd.MM.yyyy")` → `Qt.formatDateTime(value, "dd.MM.yyyy")` (same pattern syntax). **Never `Qt.formatDateTime(value, Locale.ShortFormat)`**: `Locale.ShortFormat` and `Qt.ISODate` are both `1`, so it prints ISO text (`2026-11-20T09:06:01`). A `Locale` format needs the locale as well: `Qt.formatDateTime(value, Qt.locale(), Locale.ShortFormat)`. `toLocaleString(Qt.locale())` without a format gives the *long* format |
| `QCalendarWidget` | `MonthGrid` + `DayOfWeekRow` + `WeekNumberColumn` (+ `CalendarModel` for month paging) | no ready-made calendar control; months are 0-based like JS `Date` |
| `QKeySequenceEdit` | custom with `Keys.onPressed` | |
| `QFontComboBox` | `ComboBox { model: Qt.fontFamilies() }` | |
| `QProgressBar` | `ProgressBar { from; to; value }` | indeterminate → `indeterminate: true` |
| `QLCDNumber` | `Label` with a monospace font, or custom Item | |

## Display widgets

| QtWidgets | Qt Quick | Notes |
|---|---|---|
| `QLabel` (text) | `Label { text }` | **Use `Label`, not `Text`**, it follows the style's font/palette. `setWordWrap(true)` → `wrapMode: Text.WordWrap` (+ `Layout.fillWidth`) |
| `QLabel` (pixmap) | `Image { source; fillMode: Image.PreserveAspectFit }` | `setScaledContents(true)` → `Image.Stretch` |
| `QLabel` (rich text) | `Label { textFormat: Text.RichText }` | links: `onLinkActivated` |
| `QLabel` buddy (`&Name:`) | `Label { text: qsTr("Name:") }` | buddy mnemonics are not supported; drop the `&` |
| `QFrame` line (HLine/VLine) | `ToolSeparator { orientation }` or `Rectangle { height: 1; color: palette.mid }` | |
| `QSplashScreen` | separate `Window` with `flags: Qt.SplashScreen` | |
| `QToolTip` | `ToolTip.visible: hovered; ToolTip.text: …` (attached on any Control) | |
| `QWhatsThis` | none | |
| busy spinner (no widget) | `BusyIndicator { running }` | |

## Item views

| QtWidgets | Qt Quick | Notes |
|---|---|---|
| `QListView` / `QListWidget` | `ListView { model; delegate; currentIndex: -1 }` | delegates: `ItemDelegate`, `CheckDelegate`, `RadioDelegate`, `SwitchDelegate`, `SwipeDelegate`; selection → `ListView.currentIndex`, `highlight` / `highlighted: ListView.isCurrentItem`. **`ListView` makes row 0 current by default; the widgets start with nothing selected**: set `currentIndex: -1` unless the original called `setCurrentRow`/`setCurrentIndex`, and make the delegate set `ListView.view.currentIndex = index` on click |
| `QTableView` / `QTableWidget` | `TableView` + `HorizontalHeaderView` / `VerticalHeaderView` | delegate: **`TableViewDelegate`** (Qt 6.9+, `QtQuick.Controls`) gives styled cells with current/selected states and editing (`edit` triggers + `TableView.editDelegate`) without a hand-made `Rectangle` + `Label`. Column widths default to the widest *loaded* delegate's `implicitWidth` (recomputed when a column scrolls back into view, so it can change); fixed widths → `setColumnWidth()` (`QHeaderView::resizeSection`); anything computed (`setStretchLastSection`, `ResizeMode::Stretch`, stable widths) → `columnWidthProvider`; selection via `ItemSelectionModel` |
| `QTreeView` / `QTreeWidget` | `TreeView` (+ `TreeViewDelegate`) | model must be a `QAbstractItemModel` (tree) |
| `QHeaderView` | `HorizontalHeaderView`/`VerticalHeaderView` | `syncView: tableView` |
| `QStyledItemDelegate` | QML `delegate:` component | `required property` for roles |
| `QItemSelectionModel` | `ItemSelectionModel` (QtQml.Models) | |
| `QSortFilterProxyModel` | still C++ (`QSortFilterProxyModel` works as-is) or QML `SortFilterProxyModel` (`import QtQml.Models`, Qt 6.10+, technology preview) | |
| `QLineEdit` + `QCompleter` | `SearchField { suggestionModel; textRole }` (Qt 6.10+) or a custom `Popup`/`ListView` under a `TextField` | `SearchField` shows the suggestions in a popup (`onActivated(index)`, `onAccepted`), but **does not filter**: what `QCompleter` matched itself (prefix, case-insensitive by default; `setFilterMode`, `setCaseSensitivity`) you filter in the model, e.g. a C++ `QSortFilterProxyModel` whose filter follows `text`, or QML `SortFilterProxyModel`. It also draws search and clear indicators a plain `QLineEdit` lacks: a visible difference to accept or mention. On Qt < 6.10 use the custom popup |

## Default state differences

Controls defaults are not always the widget defaults. Port the *widget's*
initial state, not the QML type's:

| Widget default | QML default | Port as |
|---|---|---|
| `QListWidget`/`QListView`: no current row | `ListView.currentIndex` = 0 (first row highlighted) | `currentIndex: -1` |
| `QDateTimeEdit` & co.: locale short format text | no control; JS `Date` prints long/ISO-like text | `v.toLocaleString(Qt.locale(), Locale.ShortFormat)` (not `Qt.formatDateTime(v, Locale.ShortFormat)`: that is ISO) |
| `QComboBox`: index 0 | `ComboBox.currentIndex` = 0 | nothing to do |
| `QTabWidget`: tab 0 | `TabBar.currentIndex` = 0 | nothing to do |

Row/Column roles: widget views use `Qt::DisplayRole`; QML delegates need role
names: override `roleNames()` or use `model.display` (default role name
`display`). See cpp-qml-integration.md.

## Menus, actions, shortcuts

| QtWidgets | Qt Quick |
|---|---|
| `QAction` | `Action { text; icon.source; shortcut; checkable; onTriggered }` |
| `QActionGroup` | `ActionGroup { Action{} … }` |
| `QMenu::addAction/addSeparator/addMenu` | `Menu { Action{} MenuSeparator{} Menu { title: … } }` |
| `QMenu::exec(pos)` (context menu) | `Menu { id: ctx }` + `TapHandler { acceptedButtons: Qt.RightButton; onTapped: ctx.popup() }` or `ContextMenu.menu` attached |
| `QShortcut` | `Shortcut { sequence: StandardKey.Save; onActivated: … }` |
| `QKeySequence::StandardKey` | `StandardKey.*` (same names) |
| `QAction::setShortcuts(list)` / several sequences | `Action { shortcut: first }` + `Shortcut { sequences: [rest…]; onActivated: act.trigger() }` (`Action.shortcut` holds one sequence) |
| `.ui` `<action>` with `<property name="shortcut"><string>Ctrl+Shift+U</string>` | `Action { shortcut: "Ctrl+Shift+U" }`: copy the literal string unchanged |
| action only added to the window (no menu/toolbar) | `Action`/`Shortcut` declared in the window; it still needs to exist |

**Shortcuts**: keep explicit sequences exactly as written; keep `StandardKey`s
as `StandardKey.*` rather than writing out what they resolve to on your
machine. They resolve per platform and some are empty on some platforms (e.g.
`Preferences` and `Quit` have no Windows binding; `NextChild` is Ctrl+Tab and
Ctrl+F6 on Windows but Ctrl+} and Ctrl+Tab on macOS; see the `QKeySequence`
docs table). If the original relied on a key a `StandardKey`
lacks on a target platform, it had a literal sequence too: port both. User-
editable shortcuts (stored in `QSettings`) → bind `shortcut:` to a backend
property.
| `QSystemTrayIcon` | `SystemTrayIcon` (`import Qt.labs.platform`, labs = no compatibility guarantee) |

## Dialogs

| QtWidgets | Qt Quick |
|---|---|
| `QMessageBox` | **decide per message box, see below**: `MessageDialog` (QtQuick.Dialogs) only when nothing it lacks is used; otherwise `Dialog` + icon + `Label` |
| `QFileDialog` | `FileDialog` / `FolderDialog` (QtQuick.Dialogs) |
| `QColorDialog` | `ColorDialog` |
| `QFontDialog` | `FontDialog` |
| `QInputDialog` | `Dialog { contentItem: TextField/SpinBox/ComboBox }` |
| `QProgressDialog` | `Dialog`/`Popup` with `ProgressBar`, `closePolicy: Popup.NoAutoClose` |
| `QWizard` | `StackView`/`StackLayout` + `Button`s (Back/Next) in a `Dialog` |
| `QErrorMessage` | `Dialog` with `Label` + `CheckBox` ("Show this message again"); `MessageDialog` has no check box |

Modal blocking calls (`dlg.exec()`) have no QML equivalent: restructure to
`dlg.open()` and react to `onAccepted/onRejected/onClosed`.

### `QMessageBox`: `MessageDialog` or `Dialog`

`MessageDialog` has only `text`, `informativeText`, `detailedText` and
standard `buttons`. It has **no icon**, no custom buttons, no check box and no
escape/default button control. It is a native dialog only on Android, iOS and
macOS; on Windows and Linux it is a Qt Quick fallback that shows no icon.

| The original uses… | Port to |
|---|---|
| plain text + standard buttons, and the icon is not important to the app (e.g. `QMessageBox::about`, which shows no standard icon) | `MessageDialog` |
| `QMessageBox::information/question/warning/critical`, `setIcon(…)`, `setIconPixmap` | `Dialog` with `RowLayout { Image { icon } Label { text } }` + `standardButtons` |
| `addButton(text, role)`, custom button text, `setDefaultButton`, `setEscapeButton`, `setCheckBox` | `Dialog` with a `DialogButtonBox` (`DialogButtonBox.buttonRole`) / `CheckBox` |

The icon is part of the message (warning vs. information), so losing it is a
behaviour change, not a style detail. Qt Quick has no `QStyle` standard
pixmaps: ship small SVGs in `qt_add_qml_module(RESOURCES …)`, or serve
`QIcon::fromTheme(QIcon::ThemeIcon::DialogWarning/DialogError/DialogInformation/DialogQuestion)`
through a `QQuickImageProvider` (platform icons, Qt 6.7+). Wrap it once as a
reusable `MessageBox.qml` with an `icon` enum property, not per call site. If
you do choose `MessageDialog` where the original had an icon, say so in the
report.

## Mapping properties common to all widgets

| `QWidget` | `Item` / `Control` |
|---|---|
| `setEnabled(b)` | `enabled` |
| `setVisible/show/hide` | `visible` |
| `setToolTip` | `ToolTip.text` + `ToolTip.visible: hovered` |
| `setFocusPolicy` | `focusPolicy: Qt.StrongFocus` etc.; `activeFocusOnTab` |
| `setTabOrder` | `KeyNavigation.tab: other` (or declaration order) |
| `setFixedSize/minimumSize/maximumSize` | `Layout.preferredWidth` (+`minimumWidth`/`maximumWidth`); outside layouts `implicitWidth` |
| `setSizePolicy` | `Layout.fillWidth/fillHeight`, `Layout.preferred*` |
| `setStyleSheet` | see styling.md |
| `setFont` | `font.pixelSize/family/bold`, or `font: …` |
| `setPalette` | `palette.window: …` (Control/Window) |
| `setCursor` | `HoverHandler { cursorShape: Qt.PointingHandCursor }` |
| `setAcceptDrops` | `DropArea` |
| `setContextMenuPolicy` | `ContextMenu.menu` attached or `TapHandler` |
| `update()` / `repaint()` | nothing — bindings update automatically; for QCanvasPainterItem call `update()` |
| `setWindowTitle` | `Window.title` |
| `setObjectName` | `objectName` |
| `parentWidget` | `parent` |
| `mapToGlobal` | `item.mapToGlobal(x, y)` |
| `window()->close()` | `Window.close()` / `Qt.quit()` |

## Events → handlers

| Widget event | QML |
|---|---|
| `mousePressEvent/ReleaseEvent` | `TapHandler { onTapped / onPressedChanged }` or `MouseArea` |
| `mouseMoveEvent` | `HoverHandler` (no button) / `DragHandler` (button down) / `PointHandler` |
| `mouseDoubleClickEvent` | `TapHandler { onDoubleTapped }` |
| `wheelEvent` | `WheelHandler` |
| `keyPressEvent` | `Keys.onPressed` (item needs `focus: true`) / `Shortcut` |
| `resizeEvent` | `onWidthChanged`/`onHeightChanged` or bindings |
| `closeEvent` | `ApplicationWindow.onClosing: close.accepted = confirm()` |
| `contextMenuEvent` | `TapHandler` right button / `ContextMenu` |
| `dragEnterEvent/dropEvent` | `DropArea { onEntered/onDropped }`, `Drag.active` |
| `enterEvent/leaveEvent` | `HoverHandler { onHoveredChanged }` |
| `focusInEvent/OutEvent` | `onActiveFocusChanged` |
| `eventFilter` | `Keys.priority`, `MouseArea.preventStealing`, or C++ `installEventFilter` on the item/window |
| `timerEvent`/`QTimer` | decide by what the timer drives (application-structure.md "Timers"): repaint/animation → `QTimer` in the painted item, or a QML animation / `FrameAnimation`; application logic living in the widget → move it with a C++ `QTimer` into the backend; UI-only behaviour (message timeout, debounce) → QML `Timer` (16 ms resolution at best) |
