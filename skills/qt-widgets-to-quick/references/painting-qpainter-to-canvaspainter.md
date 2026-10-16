# QPainter → QCanvasPainter

`QCanvasPainter` (module `Qt6::CanvasPainter`, headers `<QCanvasPainter>`,
Qt 6.12+) is an HTML-Canvas-style, **path based**, GPU-accelerated 2D painter.
It is *not* QPainter with a different name. The conceptual differences:

| QPainter | QCanvasPainter |
|---|---|
| Pen + brush state, `drawXxx()` does outline **and** fill | Explicit: build a path (or use `fillRect`/`strokeRect`), then `fill()` and/or `stroke()` |
| `setPen(Qt::NoPen)` | just don't call `stroke()` |
| Angles in **degrees** (`rotate`, `drawArc` 1/16°) | **Radians** everywhere (`rotate`, `arc`) |
| `setRenderHint(Antialiasing)` | Antialiased by default (`setAntialias(1.0)`; 0 = off; max 10). A Widgets view *without* the hint (the default) maps to `setAntialias(0)`: crisp, gap-free adjacent rectangles, where `1.0` shows seams between abutting fills |
| `drawEllipse(QRect)` | `ellipse(QRectF)` or `circle(cx, cy, r)`; `ellipse(cx, cy, rx, ry)` takes **centre + radii** |
| Integer overloads (`QPoint`, `QRect`) | `qreal`/`QPointF`/`QRectF` only — convert `QPoint` → `QPointF` |
| Painter lives as long as the paint event | Painter is handed to `paint(QCanvasPainter*)` each frame; do not store it |
| Canvas keeps old pixels until painted over | Cleared to `fillColor` **every frame** — draw everything every frame |
| Software raster or any backend | GPU via QRhi, runs on the render thread |
| Dashed pens, `QPainterPath::setClip` clip paths | **Not supported** (rect clip only, `setClipRect`) |
| `QPixmap`, `QImage` drawing | `QCanvasImage` obtained with `addImage(QImage)`, drawn with `drawImage` |

Default state: fill black, line width 1, cap Butt, join Miter, miter
limit 10, text align Start (left in LTR), baseline Alphabetic, antialias 1,
fill rule NonZero, global alpha 1, composite SourceOver.

## State and transforms

| QPainter | QCanvasPainter |
|---|---|
| `save()` / `restore()` | same names (stack of full state: transform, clip, styles, font, …) |
| `translate(dx, dy)` | `translate(dx, dy)` / `translate(QPointF)` |
| `scale(sx, sy)` | `scale(sx, sy)`; uniform `scale(s)` |
| `rotate(degrees)` | `rotate(qDegreesToRadians(degrees))` — **radians**. A `QTransform` built with `QTransform::rotate(deg)` needs no conversion: `setTransform(t)` takes it as is |
| `shear(sh, sv)` | `skew(angleX, angleY)` (angles, radians) |
| `setTransform(t)` / `setWorldTransform(t)` | `setTransform(QTransform)` |
| `setTransform(t, combine=true)` / `setWorldTransform(t, true)` | `transform(QTransform)` |
| `transform()` / `worldTransform()` | `getTransform()` |
| `resetTransform()` | `resetTransform()` |
| `setWindow()/setViewport()` | `translate` + `scale` |
| `setClipRect(r)` | `setClipRect(QRectF)`; undo with `resetClipping()` (clip is also state: `save()`/`restore()`) |
| `setClipPath/setClipRegion` | not available: restructure, or pre-render |
| `setOpacity(o)` | `setGlobalAlpha(o)` |
| `setCompositionMode` | `setGlobalCompositeOperation`: `SourceOver`, `SourceAtop`, `DestinationOut` only; needs `alphaBlending: true` + transparent `fillColor` on the item |
| `setRenderHint(SmoothPixmapTransform)` | `ImageFlag::GenerateMipmaps`; `Nearest` for no smoothing |
| `setBackground`, `eraseRect` | item `fillColor`; `clearRect()` (also needs alpha blending) |
| `device()->width()/height()` | `width()`/`height()` in the renderer (item size in logical px) |
| `QPainter::begin/end` | none; the framework calls `paint()` |

Typical "normalize to 200×200 units" widget code is unchanged:

```cpp
const qreal side = qMin(width(), height());
p->translate(width() / 2, height() / 2);
p->scale(side / 200.0);
```

Pixel ratio: coordinates are logical (device independent) — High-DPI works
without extra scaling; cosmetic one-pixel lines are `setLineWidth(1)`.

## Pen → stroke state

| QPen | QCanvasPainter |
|---|---|
| `setPen(QColor)` | `setStrokeStyle(QColor)` |
| `setPen(QPen(brush, w))` | `setStrokeStyle(brush)`; `setLineWidth(w)` |
| `pen.setWidthF(w)` (width 0 = cosmetic) | `setLineWidth(w)`; for cosmetic effect divide by the current scale (`1.0 / scale`) |
| non-cosmetic pen thinner than 1 device pixel | the raster engine draws it 1 px wide **when antialiasing is off**: `setLineWidth(1.0 / scale)` if the original had no `Antialiasing` hint, plain `setLineWidth(w)` (sub-pixel, fainter) if it had |
| the pen of a fresh painter | `palette().windowText()` on a widget/viewport (white in dark mode), **not black**; `QCanvasPainter` strokes black. Items that draw without calling `setPen()` need a `penColor` property bound to `palette.windowText` |
| `Qt::FlatCap/SquareCap/RoundCap` | `LineCap::Butt/Square/Round` |
| `Qt::MiterJoin/BevelJoin/RoundJoin` | `LineJoin::Miter/Bevel/Round` |
| `setMiterLimit` | `setMiterLimit` |
| `Qt::DashLine`, `setDashPattern` | not supported — draw short segments manually, or `QCanvasGridPattern` |
| `Qt::NoPen` | omit `stroke()` |

## Brush → fill state

| QBrush | QCanvasPainter |
|---|---|
| `setBrush(QColor)` | `setFillStyle(QColor)` |
| `QLinearGradient(x1,y1,x2,y2)` + stops | `QCanvasLinearGradient g(x1,y1,x2,y2); g.setColorAt(pos, color); p->setFillStyle(g);` (`setStartColor/EndColor/setStops` also exist) |
| `QRadialGradient(c, r)` | `QCanvasRadialGradient(cx, cy, innerRadius, outerRadius)` (inner radius 0 = classic) |
| `QRadialGradient` with focal point | 6-argument constructor (inner centre + radius, outer centre + radius) |
| `QConicalGradient` | `QCanvasConicalGradient` (verify the sweep direction: clockwise) |
| `QBrush(QPixmap)` / texture | `QCanvasImagePattern` (+ `ImageFlag::Repeat` on `addImage`) |
| `Qt::NoBrush` | omit `fill()` |
| `Qt::OddEvenFill` | `fill(QCanvasPainter::FillRule::EvenOdd)` |
| `Qt::WindingFill` | default `NonZero` |
| (none) | `QCanvasBoxGradient`, `QCanvasGridPattern`, `QCanvasBoxShadow` — new, useful for buttons, shadows, grids |

Gradients live in the same coordinate space as the current transform at
the time of `fill()`; build them after the transforms you want.

## Primitives

All "draw" calls below assume the matching style is set. `P` = `QCanvasPainter*`.

| QPainter | QCanvasPainter |
|---|---|
| `drawRect(x,y,w,h)` filled, no pen | `P->fillRect(x,y,w,h)` |
| `drawRect` with pen only | `P->strokeRect(x,y,w,h)` |
| `drawRect` with pen + brush | `P->beginPath(); P->rect(r); P->fill(); P->stroke();` |
| `fillRect(r, color)` | `P->setFillStyle(color); P->fillRect(r)` |
| `eraseRect(r)` | `P->clearRect(r)` |
| `drawRoundedRect(r, rx, ry)` | `P->beginPath(); P->roundRect(r, radius); P->fill();` (one radius, or four corner radii; elliptical corners are not supported; `Qt::RelativeSize` → compute `radius = pct/100 * min(w,h)/2`) |
| `drawLine(x1,y1,x2,y2)` | `P->beginPath(); P->moveTo(x1,y1); P->lineTo(x2,y2); P->stroke();` |
| `drawLines(...)` / repeated `drawLine` | **one** `beginPath()`, many `moveTo/lineTo`, one `stroke()` (the clock's 60 ticks are one call) |
| `drawPolyline(pts, n)` | `moveTo(pts[0]); lineTo(pts[i])…; stroke()` |
| `drawPolygon / drawConvexPolygon(pts, n)` | `beginPath(); moveTo; lineTo…; closePath(); fill()` (+`stroke()`); wrap in a helper `fillPolygon(p, pts, n)` |
| `drawEllipse(x,y,w,h)` / `drawEllipse(QRectF)` | `beginPath(); ellipse(QRectF(x,y,w,h)); fill()` (the `QRectF` overload converts to centre+radii) |
| `drawEllipse(center, rx, ry)` | `ellipse(center, rx, ry)` |
| circle | `circle(cx, cy, r)` |
| several shapes, same style | one path: `beginPath(); circle(..); circle(..); fill();` |
| `drawArc(rect, a, len)` (1/16°, CCW from 3 o'clock) | `beginPath(); arc(cx, cy, r, a0, a1, direction)` with `a0 = -startRad`, `a1 = -(startRad+spanRad)`, `direction = span > 0 ? CounterClockWise : ClockWise`; then `stroke()`. QCanvasPainter angles are radians, 0 at 3 o'clock, **clockwise positive** (y-down) |
| `drawPie` | `moveTo(center); arc(..., Connected); closePath(); fill()` |
| `drawChord` | `arc(...); closePath(); fill()` |
| `drawPoint(s)` | `fillRect(x - 0.5, y - 0.5, 1, 1)` or `circle(x, y, w/2); fill()` |
| `drawPath(QPainterPath)` | `beginPath(); addPath(painterPath); fill(); stroke();` (`addPath(const QPainterPath&)` exists) |
| static complex path drawn each frame | `QCanvasPath` (built once) and `fill(path, groupId)` / `stroke(path, groupId)` with `groupId >= 0` → GPU-cached triangulation; **only at a constant scale**, see `performance.md` |
| `QPainterPath::addText` | text via `fillText`; outline text not supported |
| `drawPixmap/drawImage(x,y,img)` | see Images |
| `drawText` | see Text |
| `drawTiledPixmap` | `QCanvasImagePattern` with `Repeat` |
| `strokePath(path, pen)` / `fillPath(path, brush)` | set styles, then `stroke(path)`/`fill(path)` |

Path building methods exist with identical names on `QCanvasPainter` and
`QCanvasPath`: `moveTo, lineTo, bezierCurveTo (cubic), quadraticCurveTo, arcTo,
arc, rect, roundRect, ellipse, circle, closePath, addPath`, plus
`beginSolidSubPath()/beginHoleSubPath()` (holes) and `setPathWinding()`.
`QPainterPath::cubicTo` → `bezierCurveTo`, `quadTo` → `quadraticCurveTo`,
`arcTo(rect, start, sweep)` → `arc()` (radians, see above), `addRoundedRect` →
`roundRect`, `addEllipse` → `ellipse`, `closeSubpath` → `closePath`.
SVG path strings: `QCanvasPath::addPath(QStringView svgPath)`.

Hole/winding: a `QPainterPath` with overlapping sub-paths under
`OddEvenFill` → `fill(QCanvasPainter::FillRule::EvenOdd)`; otherwise
`beginHoleSubPath()` for cut-outs.

## Text

```cpp
// QPainter
p.setFont(font); p.setPen(color);
p.drawText(QRect(x, y, w, h), Qt::AlignCenter | Qt::TextWordWrap, text);
p.drawText(QPointF(x, baselineY), text);
```
```cpp
// QCanvasPainter
P->setFont(font);                              // QFont, size in points/pixels as QFont says
P->setFillStyle(color);                        // text uses the FILL style
P->setTextAlign(QCanvasPainter::TextAlign::Center);
P->setTextBaseline(QCanvasPainter::TextBaseline::Middle);
P->setTextWrapMode(QCanvasPainter::WrapMode::WordWrap);
P->fillText(text, QRectF(x, y, w, h));         // box version (width = wrap width)
P->fillText(text, x, baselineY);               // point version, default Alphabetic baseline
```

| QPainter text | QCanvasPainter |
|---|---|
| `Qt::AlignLeft/Right/HCenter` | `TextAlign::Left/Right/Center` (Start/End for RTL aware) |
| `Qt::AlignTop/VCenter/Bottom` | `TextBaseline::Top/Middle/Bottom` (use with the rect overload) |
| `Qt::TextWordWrap` | `setTextWrapMode(WordWrap)` (also `Wrap`, `WrapAnywhere`) |
| point `drawText(x,y)` (y = baseline) | `fillText(text, x, y)` with the default Alphabetic baseline |
| `drawText(rect, flags, text, &bounding)` | `textBoundingBox(text, rect)` |
| `fontMetrics().horizontalAdvance(s)` | `textBoundingBox(s, 0, 0).width()` (needs the painter state: font set) or `QFontMetricsF(font)` in `synchronizeData` |
| `setPen(color)` for text | `setFillStyle(color)` — text is filled, never stroked |
| `QTextLayout`, rich text `QTextDocument::drawContents` | not supported. Rich text → a QML `Label`/`Text` laid over the item, or pre-render |
| `QFont` | `QFont` (same class); load custom fonts with `QFontDatabase::addApplicationFont` before use. Set `setTextAntialias()` for tweaking |
| `setLayoutDirection` | `setTextDirection(LeftToRight / RightToLeft / Inherit / Auto)` |
| line spacing | `setTextLineHeight(multiplier)` |

If the text is static or UI-like (labels beside a drawing), prefer QML `Label`
over drawing text in the canvas. Draw text on the canvas when it moves,
rotates, or belongs inside the graphic.

## Images

```cpp
// in the renderer, member:  QCanvasImage m_image;   QImage m_sourceImage;
// synchronizeData():       m_sourceImage = item->image();    (QImage is cheap, implicitly shared)
// initializeResources(p) or the first paint():
if (m_image.isNull() && !m_sourceImage.isNull())
    m_image = p->addImage(m_sourceImage, QCanvasPainter::ImageFlag::GenerateMipmaps);
p->drawImage(m_image, QRectF(0, 0, 100, 100));
```

- `addImage(QImage)` returns a cache handle; calling it again with the same
  image is cheap (cache hit). Re-add after the graphics resources were lost
  (window changed, `releaseResources`), and prefer to check
  `m_image.isNull()` each frame.
- Source rect version: `drawImage(image, sourceRect, destRect)` replaces
  `drawPixmap(target, pixmap, source)`.
- Flags: `RepeatX/RepeatY/Repeat`, `FlipY`, `Premultiplied`, `Nearest`,
  `GenerateMipmaps`.
- `QPixmap` → convert at load time (`pixmap.toImage()`); `QIcon::pixmap(size)` →
  `QImage`; SVG: render with `QSvgRenderer` into a `QImage` of the needed size
  (at `devicePixelRatio`), then `addImage`.
- Tinting: `image.setTintColor(color)` (monochrome icons).
- Don't load images in `paint()` every frame; create resources once, remove with
  `removeImage()` if you replace them, and `cleanupResources()` if the app
  stops using many.
- If the image is only decoration and static, a QML `Image` in the scene is
  simpler than drawing it on the canvas.

## Shadows, effects (new capabilities)

- `QCanvasBoxShadow s(rect); s.setRadius(r); s.setBlur(b); s.setSpread(sp);
  s.setColor(c); P->drawBoxShadow(s);` — fast rounded-rect shadow; replaces
  `QGraphicsDropShadowEffect` / manual blur. Draw it **before** the shape.
- `setGlobalBrightness/Contrast/Saturation` apply to everything afterwards.
- `setAntialias(x)` per fill/stroke for soft edges; `setHighQualityStroking(true)`
  for overlapping semi-transparent strokes.

## Performance equivalents

| QPainter habit | Better with QCanvasPainter |
|---|---|
| many `drawLine` calls | one path, one `stroke()` |
| many items, one `drawRect`/`drawPath` each | one fill per colour, one stroke per line kind (batching; most important) |
| `drawPath` of unchanged complex path each frame | `QCanvasPath` + `pathGroup >= 0` (constant scale only; measure) |
| caching into a `QPixmap` | `QCanvasOffscreenCanvas` (`createCanvas`, `beginCanvasPainting/endCanvasPainting` in the renderer) or just redraw (measure) |
| repainting the dirty region only | not possible: every frame redraws the item; reduce the work per frame instead |
| repainting on a timer | `update()` only when something changed |
| `QStaticText` | not needed |

Batching, caches and measuring: `performance.md`.

## Pitfall list

1. **Radians.** `painter->rotate(30.0)` is 30 radians. Always `qDegreesToRadians`
   (not needed for `setTransform(QTransform)`).
2. **Missing `beginPath()`** between shapes makes them join the previous one
   and be re-filled.
3. **Style order.** Set `setFillStyle()` before `fill()`; text uses fill style.
   After `stroke()` the fill style doesn't change, but in loops reset what you
   need.
4. **Rotation accumulates** unless you `save()/restore()` or loop a full 360°
   (the clock's 12 ticks rotate 12×30° = 360°, which leaves the transform as
   it was).
5. **Integer types**: `moveTo(QPoint)`/`fillRect(QRect)` compile (implicit
   conversion to `QPointF`/`QRectF`), but declare new constant tables as
   `QPointF`/`QRectF` and use `qreal` math (`/ 2.0`).
6. **No pen outlines by default**: a QPainter shape with the default pen shows a
   1 px outline that you must replicate (`setStrokeStyle`; `stroke()`), in the
   colour of the *default pen* (`palette.windowText`, see Pen). The widgets
   examples use `Qt::NoPen`, so nothing to add there.
   Also look for **pen leaks**: with `DontSavePainterState` (or a `paint()` that
   sets a pen and never restores it) later items inherit it, and the result
   depends on repaint regions. Do not reproduce it; pick one colour per
   condition and report the difference.
7. **Coordinates are floating-point**: pixel snapping isn't applied; place
   1 px lines on `+0.5` if they must be crisp.
8. **Item size**: use `width()`/`height()` of the renderer, never
   `item->width()` in `paint()`.
9. **Palette**: `QWidget::palette()` is gone in `paint()`. Read colors in
   `synchronizeData()` (see custom-painted-items.md).
10. **No `QPainter::end()` / destructors**; don't store `QCanvasPainter*`
    across frames.
11. **Background**: `fillColor` clears each frame; with transparency set
    `alphaBlending: true` in QML (or `setAlphaBlending(true)`) and
    `fillColor: "transparent"`.
