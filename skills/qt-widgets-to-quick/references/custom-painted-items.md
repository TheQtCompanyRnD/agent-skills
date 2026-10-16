# Custom painted widgets → QCanvasPainterItem

A `QWidget` that overrides `paintEvent` becomes **two classes**:

| Class | Thread | Responsibility |
|---|---|---|
| `Foo : QCanvasPainterItem` | GUI | QML type (`QML_ELEMENT`), `Q_PROPERTY`s, timers, input, calls `update()` |
| `FooRenderer : QCanvasPainterItemRenderer` | render | `synchronizeData()` copies state, `paint()` draws |

`QCanvasPainterItem` derives from `QQuickRhiItem` (so inherits `sampleCount`,
`alphaBlending`, `mirrorVertically`, `antialiasing`, …) and adds `fillColor`
(background, cleared every frame; default black) and a read-only `debug` map.

## Skeleton (copy from `examples/analogclock_quick`)

foo.h
```cpp
#include <QCanvasPainterItem>
#include <QQmlEngine>

class Foo : public QCanvasPainterItem
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(qreal value READ value WRITE setValue NOTIFY valueChanged FINAL)
public:
    explicit Foo(QQuickItem *parent = nullptr);
    qreal value() const { return m_value; }
    void setValue(qreal v);
signals:
    void valueChanged();
protected:
    QCanvasPainterItemRenderer *createItemRenderer() const override;
private:
    friend class FooRenderer;       // lets the renderer read members in synchronizeData
    qreal m_value = 0;
};
```

foo.cpp
```cpp
void Foo::setValue(qreal v)
{
    if (qFuzzyCompare(m_value, v)) return;
    m_value = v;
    emit valueChanged();
    update();                       // schedule a new frame (QQuickItem::update)
}
QCanvasPainterItemRenderer *Foo::createItemRenderer() const { return new FooRenderer; }
```

foorenderer.h
```cpp
#include <QCanvasPainterItemRenderer>

class FooRenderer : public QCanvasPainterItemRenderer
{
public:
    void synchronizeData(QCanvasPainterItem *item) override;
    void paint(QCanvasPainter *p) override;
private:
    qreal m_value = 0;              // copies only
};
```

foorenderer.cpp
```cpp
void FooRenderer::synchronizeData(QCanvasPainterItem *item)
{
    auto *foo = static_cast<Foo *>(item);   // safe: createItemRenderer() created it for Foo
    m_value = foo->m_value;
}
void FooRenderer::paint(QCanvasPainter *p) { /* width(), height(), m_value only */ }
```

`createItemRenderer()` is `protected` in the base (`= 0`): override it in
`protected:` or `private:`; the item owns and deletes the renderer.

## Virtual functions of the renderer

| Function | Use |
|---|---|
| `synchronizeData(QCanvasPainterItem*)` | Called each frame the item was `update()`d; GUI thread is blocked, so **this is the only safe place to read item/GUI state**. Copy values; don't hold pointers to GUI objects |
| `paint(QCanvasPainter*)` | draw the frame. Painter state is reset every frame |
| `initializeResources(QCanvasPainter*)` | one-time: `addImage`, fonts, create offscreen canvases, build `QCanvasPath`s |
| `prePaint(QCanvasPainter*)` | draw into offscreen canvases (`beginCanvasPainting(canvas)` / `endCanvasPainting()`) before the main paint |
| `width()`, `height()` | item size in logical pixels (valid in `paint`) |
| `fillColor()` | the item's `fillColor` as synchronized |
| `painter()` | same painter as `paint()` argument |
| `setSharedPainter(true)` | share one painter among several items in a window (lower memory when many items) |
| `grabCanvas(canvas, ctx, cb)` | read an offscreen canvas back to a `QImage` |

## Thread rules

- `synchronizeData()` and `paint()` run on the render thread (when threaded
  rendering is active). Never emit signals into QML, call item methods, access
  `QQuickWindow`, or use non-thread-safe shared state from `paint()`.
- Everything `paint()` needs must be a **member of the renderer** that was
  filled in `synchronizeData()`. Time-of-day, palette, random seeds: also sync
  them (the clock reads `QTime::currentTime()` and the palette in
  `synchronizeData`, so one frame is consistent and `paint()` is pure).
- Static data (polygon tables, constants) can be `static const` in the
  renderer.
- `synchronizeData()` is called only after `update()`. Properties that change
  must call `update()` in the setter (or connect their `NOTIFY` to `update`).

## Recording the frame in `updatePolish()`

When the data to draw lives in GUI-thread objects (a model, a scene) or needs
more than a few members, do not copy it in `synchronizeData()`. Build the
frame in the item's `updatePolish()` (culled to the visible area, colours
resolved) into a `QList<Draw>` member, and in `synchronizeData()` only assign it
to the renderer's member: implicitly shared lists copy in O(1) and are safe
across threads, so no hand-rolled swapping. Request a frame with
`polish(); update();` (both are needed). If several items show one model, have
the model emit a dirty rect and let each item repolish only when it intersects
what it shows.

## Triggering repaint

| Widget code | Item code |
|---|---|
| `update()` / `repaint()` | `QQuickItem::update()` |
| `connect(&timer, &QTimer::timeout, this, QOverload<>::of(&QWidget::update))` | `connect(&m_timer, &QTimer::timeout, this, &QQuickItem::update)` |
| animation by `QPropertyAnimation` on a widget property | `NumberAnimation on value { … }` in QML (property setter calls `update()`), or `FrameAnimation` |
| every-frame animation | `FrameAnimation { running: true; onTriggered: item.t = elapsedTime }` bound to a property, or `QQuickWindow::frameSwapped → update` in C++ |
| `resizeEvent` | nothing: item size changes trigger a new frame; if state depends on the size (scroll clamping, centring) override `geometryChange()` |

`QTimer` members of the item are fine (and keep working when the item is not
visible — pause them: `connect(this, &QQuickItem::visibleChanged, …)` or in
QML `visible`-aware code).

## Property names that clash with QQuickItem

`QCanvasPainterItem` is a `QQuickItem`, so a widget `Q_PROPERTY`/accessor named
`rotation`, `scale`, `x`, `y`, `width`, `height`, `opacity`, `visible`, `enabled`,
`state`, `focus`, `clip`, `z` or `transform` hides or conflicts with the
built-in one. Rename them and mention it in the report. The same holds for
**methods**: a `mapToScene()`/`mapFromScene()` (or `contains()`, `childAt()`, ...)
of your own hides the `QQuickItem` one, which Qt itself calls, and events then
land in the wrong place with no warning. Use distinct names (`viewToScene()`).

## Colors and the palette

`QWidget::palette()` is not available in the renderer. Options, best first:

1. Properties on the item: `Q_PROPERTY(QColor handColor …)`; QML binds
   `handColor: palette.text` / `palette.highlight`. Most flexible, follows
   Controls style/theme and per-control overrides.
2. Read `qGuiApp->palette()` in `synchronizeData()` (what the clock example
   does): matches the application palette (`QPalette::Text`, `Accent` …).
3. Hard-coded constants for domain colors (chart series).

Role mapping: `QPalette::Window` → `palette.window`, `WindowText` →
`palette.windowText`, `Base` → `palette.base`, `Text` → `palette.text`,
`Button`, `ButtonText`, `Highlight`, `HighlightedText`, `Mid`, `Dark`, `Light`,
`Accent` (6.6+; QML: `palette.accent`).
Item background: `fillColor: palette.window` in QML, or in the item
constructor `setFillColor(qGuiApp->palette().window().color())` (static).

## Using the item in QML

```qml
import QtQuick
import myapp

Window {
    width: 320; height: 320; visible: true
    color: palette.window
    AnalogClock {
        anchors.fill: parent
        fillColor: palette.window
    }
}
```

- Size: items get their size from anchors/layout. If the widget had a size hint
  (`sizeHint()`, `minimumSizeHint()`), set `implicitWidth/implicitHeight`
  (C++ `setImplicitSize`) and `Layout.minimumWidth` in QML.
- Transparent background: `fillColor: "transparent"` **and** `alphaBlending: true`.
- Aliasing: `antialiasing: false` on the item turns AA off globally.
- MSAA: `sampleCount` is available but usually unnecessary; the painter has its
  own AA.
- Several items: each item has its own renderer and painter; `setSharedPainter`
  reduces overhead.

## Input

| Widget | Item |
|---|---|
| `mousePressEvent` etc. | Pointer handlers in QML on the item: `TapHandler`, `DragHandler`, `HoverHandler`, `WheelHandler`, `PinchHandler` that change properties (`item.angle`) → item calls `update()` |
| mouse tracking | `HoverHandler { onPointChanged: item.cursor = point.position }` |
| `keyPressEvent` | `Keys.onPressed` in QML with `focus: true`; or `setFocus`/`keyPressEvent` override in the item (call `forceActiveFocus`) |
| `setCursor` | `HoverHandler { cursorShape: … }` |
| hit test in widget coordinates | the item's coordinates are logical item coordinates — same numbers |
| `QToolTip` | `ToolTip.text/visible` in QML on a wrapping Item |

If the C++ item must handle input itself: `setAcceptedMouseButtons(Qt::LeftButton)`,
override `mousePressEvent(QMouseEvent*)` etc. (inherited from `QQuickItem`), call
`update()`; set `setAcceptHoverEvents(true)` for hover (`hoverMoveEvent` repeats
with an unchanged position: ignore it); Prefer handlers, except for modal
interaction (select / pan / rubber band / drag) that must follow the exact rules
of the original: keep that in one place in C++.

## Hit testing with painted geometry

`QCanvasPainter` offers no `isPointInPath`. Do the geometry in C++ (the same
math the painting used) in the item, with the state in item members, and let
the renderer copy it.

## Resources lifetime

- Resources created in `initializeResources()` or lazily in `paint()` belong to
  the painter; images become invalid when the graphics device is lost (window
  re-created). Test `QCanvasImage::isNull()` and re-add when needed.
- Release: `removeImage()`, `cleanupResources()`, `removePathGroup(id)`,
  `destroyCanvas()`; all are freed with the painter anyway.

## Debugging

- `QCPAINTER_DEBUG_COLLECT=1` → `item.debug` map (draw calls, triangle counts,
  image memory); `QCPAINTER_DEBUG_RENDER=1` → on-screen overlay.
- A blank item: check `Qt6::CanvasPainter` is linked and the item has a size;
  `fillColor` default is opaque black (black-on-black text looks blank!).
- Crash/black on exit: don't keep `QCanvasPainter*`/`QCanvasImage` members of
  the renderer beyond its lifetime.

## Widget variant (hybrid ports)

`QCanvasPainterWidget` (QRhiWidget based, header
`<QtCanvasPainter/QCanvasPainterWidget>`) has the same virtuals
(`paint()`, `initializeResources()`, `prePaint()`, `graphicsResourcesInvalidated()`)
and lets a QtWidgets app swap `QPainter` for `QCanvasPainter` before the rest of
the UI is ported. Painting code written for it moves to a
`QCanvasPainterItemRenderer` with only the thread-sync restructuring.

## Not for: other drawing needs

- Mostly static vector art / icons → QML `Shape` or `Image` (SVG).
- Plots of data → Qt Graphs; or QCanvasPainter if custom.
- 3D / shaders → `QQuickRhiItem` directly, `ShaderEffect`, Quick 3D.
- Prototyping drawing in QML (no C++): `Canvas2D` (see the `qt-canvas2d` skill).
  Same engine, same drawing calls; the QML context properties mirror the C++
  setters.
