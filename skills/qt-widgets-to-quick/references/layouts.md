# Layouts: QLayout → Qt Quick Layouts

```qml
import QtQuick.Layouts
```

## Class mapping

| QtWidgets | QML | Notes |
|---|---|---|
| `QVBoxLayout` | `ColumnLayout` | |
| `QHBoxLayout` | `RowLayout` | |
| `QGridLayout` | `GridLayout` | `columns:`/`rows:` + `Layout.row/column/rowSpan/columnSpan` |
| `QFormLayout` | `GridLayout { columns: 2 }` | add label, field, label, field …; fields `Layout.fillWidth: true`; labels `Layout.alignment: Qt.AlignRight` if the style is right-aligned |
| `QStackedLayout` | `StackLayout` | `currentIndex` |
| `QLayout::addStretch()` | `Item { Layout.fillWidth: true }` (Row) / `Item { Layout.fillHeight: true }` (Column) | spacer item |
| `QSpacerItem` | `Item { Layout.preferredWidth/Height }` | |
| `QBoxLayout::addLayout` | nested `RowLayout`/`ColumnLayout` | |
| `QLayout::addWidget(w, row, col, rowSpan, colSpan)` | `Layout.row/column/rowSpan/columnSpan` | `QGridLayout` has explicit cells, `GridLayout` auto-flows: if the original skips a cell (`addLayout(l, 0, 2)` with nothing in (0,1)) set `Layout.row` **and** `Layout.column` on *every* child, or all following items shift |
| `addWidget(w, 0, Qt::AlignRight)` | `Layout.alignment: Qt.AlignRight` | |
| `QGridLayout::setColumnStretch(c, n)` | `Layout.horizontalStretchFactor: n` on items in that column (+ `Layout.fillWidth: true`) | stretch factors in GridLayout are per item (Qt 6.5+) |
| `QBoxLayout::addWidget(w, stretch)` | `Layout.fillWidth: true; Layout.horizontalStretchFactor: n` (Row) or `Layout.fillHeight/verticalStretchFactor` (Column) | |
| `setSpacing(n)` | `spacing: n` (Row/Column) / `columnSpacing`, `rowSpacing` (Grid) | style default spacing is used if not set |
| `setContentsMargins(l,t,r,b)` | `Layout.margins`/`leftMargin`… on the **child**, or padding on the container (`Pane { padding: … }`), or `anchors.margins` on the layout | there is no margin on the layout itself |
| `setSizeConstraint` | `Layout.minimum*/maximum*` | |
| `setAlignment` | `Layout.alignment` | |

`QLayout` automatically gives every widget `sizeHint`; Qt Quick Layouts use each
item's `implicitWidth/implicitHeight` as preferred size — Controls set these
from their content, so the same text yields comparable sizes.

## Size policy → Layout attached properties

| `QSizePolicy` | Qt Quick |
|---|---|
| `Fixed` | `Layout.preferredWidth: n; Layout.minimumWidth: n; Layout.maximumWidth: n` (and fillWidth false) |
| `Minimum` (can grow, hint is minimum) | `Layout.minimumWidth: implicitWidth` and `Layout.fillWidth: true` |
| `Maximum` (can shrink) | `Layout.maximumWidth: implicitWidth` |
| `Preferred` (default) | default, `fillWidth: false`: preferred size, keeps its size |
| `Expanding` | `Layout.fillWidth: true` (and/or `fillHeight`) |
| `MinimumExpanding` | `Layout.fillWidth: true; Layout.minimumWidth: implicitWidth` |
| `Ignored` | `Layout.preferredWidth: 0; Layout.fillWidth: true` |
| `setMinimumSize(w,h)` | `Layout.minimumWidth/Height` |
| `setMaximumSize` | `Layout.maximumWidth/Height` |
| `setFixedSize` | `Layout.preferred* = minimum* = maximum*` |
| `setHeightForWidth` | none; wrap text with `Layout.fillWidth` + `wrapMode` |

Defaults to remember:

- In Qt Widgets **line edits, combo boxes, spin boxes have a horizontal policy
  of Expanding/Preferred and stretch in layouts**; in Qt Quick they do **not**
  stretch unless you set `Layout.fillWidth: true`. Forgetting this is the most
  common visual difference. Set it for every `TextField`, `ComboBox`,
  `SpinBox`, `TextArea` container and `Button` that stretched in the original.
- Alternative: built-in size policies, app-wide with
  `QGuiApplication::setAttribute(Qt::AA_QtQuickUseDefaultSizePolicy)` (Qt 6.7+,
  set before loading QML) or per item/component with
  `Layout.useDefaultSizePolicy: Layout.SizePolicyImplicit` (Qt 6.8+). Then
  almost every control fills the width (buttons, check boxes, inputs, sliders,
  progress bars, containers; `TextArea`, `Dial` and containers also the
  height); `Label` does not. It is not an exact Widgets match: Widgets gives
  spare row space to `Expanding` widgets (line edits) before
  `Preferred`/`Minimum` ones (buttons), Quick shares it among all fillers. Set
  `Layout.fillWidth: false` where the original kept a size hint, and pick one
  approach per project.
- `QPushButton`s in a `QHBoxLayout` keep their size hint next to an `Expanding`
  widget, and share the space when all are buttons; for the latter (as in
  `basiclayouts`) use `Layout.fillWidth: true`.
- Labels keep their implicit width: do **not** set `fillWidth` on them unless
  they should wrap.

## Window sizes

| Widgets | QML |
|---|---|
| `resize(w, h)` | `width: w; height: h` on the window; a window shown without `resize()` gets its layout's size hint: measure the original's client size and use it |
| `setMinimumSize(w, h)` | `minimumWidth`, `minimumHeight` |
| `setMaximumSize` | `maximumWidth/Height` |
| `setFixedSize` | min = max = size |
| `adjustSize()` / layout drives size | `width: contentLayout.implicitWidth` (+ margins) |
| window with a layout as central widget | root content `ColumnLayout { anchors.fill: parent; anchors.margins: 10 }` |

`Window`/`ApplicationWindow` don't use layouts directly: place a layout
inside and `anchors.fill: parent`.

## Scroll areas

```cpp
scrollArea->setWidgetResizable(true);
scrollArea->setWidget(content);        // content has a layout
```

```qml
ScrollView {
    id: scrollArea
    anchors.fill: parent
    contentWidth: availableWidth                 // widgetResizable (horizontal)
    // no contentHeight: ScrollView takes it from the child's implicitHeight
    ScrollBar.horizontal.policy: ScrollBar.AlwaysOff

    ColumnLayout {
        id: content
        width: scrollArea.availableWidth
        // fill the viewport when the content is smaller, scroll when larger
        height: Math.max(implicitHeight, scrollArea.availableHeight)
        …
    }
}
```

Without the `height` line, items with `Layout.fillHeight` collapse to their
minimum. **Do not add `contentHeight: content.height`**: with the `height`
binding above it gives a `Binding loop detected for property "height"` at
startup (Qt 6.12, every style). Leaving it out, `ScrollView` scrolls exactly
when `implicitHeight` exceeds the viewport. `setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded)` is the
default (`ScrollBar.AsNeeded`); `ScrollBarAlwaysOff` → `ScrollBar.AlwaysOff`.

A `QTextEdit` inside the layout is a `ScrollView { TextArea {} }`; a
`ScrollView` containing a single `TextArea` scrolls the text itself. Give it
`Layout.fillWidth/fillHeight` and (if it should not collapse)
`Layout.minimumHeight`.

## Group boxes

```qml
GroupBox {
    Layout.fillWidth: true
    title: qsTr("Horizontal layout")
    RowLayout { anchors.fill: parent; … }
}
```

`GroupBox` computes its implicit size from its single child's implicit size, so
the child layout needs `anchors.fill: parent` (parent is the content item).
Never place several children directly inside a `GroupBox` — wrap them in a
layout.

## Splitters

```qml
SplitView {
    anchors.fill: parent
    orientation: Qt.Horizontal
    Pane { SplitView.preferredWidth: 200; SplitView.minimumWidth: 100 }
    Pane { SplitView.fillWidth: true }
}
```

`setSizes`/`saveState` → `SplitView.saveState()/restoreState()`.

`QSplitter` honoured the children's minimum size hints: set
`SplitView.minimumWidth/Height` explicitly. An equal split is one child with
`SplitView.preferredWidth: parent.width / 2` and the other `fillWidth: true`.
`SplitView` resizing is not proportional like `QSplitter` (the fill item absorbs
the change): report it as a difference.

## Checklist when comparing with the original

- Resize the window narrow and wide; both versions should keep the same
  stretch ratios.
- Shrink to `minimumSize`: nothing overlaps; scroll bar appears where the
  original had one.
- Each stretch item has `fillWidth/fillHeight` + the stretch factor.
- Spacing and margins are in the same range (Widgets default 6–11 px,
  depending on style; Controls default 6–10). If the original sets them
  explicitly, copy the numbers. Do not "improve" them silently.
