# Graphics View Framework → Qt Quick + QCanvasPainter

For an app whose document *is* a `QGraphicsScene` (editor, diagram, CAD-like
canvas, or a view of many simple items). Lessons from replacing the scene, items
and input of such apps. Simple scenes need only the "Light variant" and "View
behaviour" sections; the rest is for full editors. Read `large-app-porting.md`
for the general staging rules, `painting-qpainter-to-canvaspainter.md` for the
painter API and `performance.md` before shipping.

## Target architecture

| Graphics View | Replacement |
|---|---|
| `QGraphicsView` | one `QCanvasPainterItem` that owns zoom/pan, culls to the viewport and forwards input |
| `QGraphicsScene` (storage, queries, selection) | a plain `QObject` model: items, spatial index, selection set, `changed(QList<QRectF>)` |
| `QGraphicsItem` | an own item base (`pos/rotation/transform/z/visible/flags/parent`) |
| stock items (`Path/Rect/SimpleText/Pixmap`) | tiny own classes with the same bounds/shape rules |
| `paint(QPainter*, option, widget)` | `paintItem(Painter&)` once, two backends (see large-app-porting.md) |
| `QGraphicsScene*Event`, grabber, hover, selection defaults | own value-type events and an input dispatcher |
| `scene->render()` | the model's `render(painter, target, source)` |

One item per `QQuickItem` does **not** scale (ties the model to a window and
render thread, breaks headless/CLI/tests). One canvas plus a model does.

## Light variant: many simple items, no hierarchy

If the scene has one item type, no parents, no per-item transforms, no stock
items and no `itemChange()`, skip the item base, the staged cutover and the
differential tests of everything below; this is enough:

1. **Scene as plain values**: `std::vector<Item>` (position, colour, flags, ink)
   plus a **uniform grid index** (cell about one item size; `QHash<qint64,
   QList<int>>`; a stamp array dedupes items that span several cells).
   `itemsIn(rect)` returns paint order (z, then insertion). No per-item objects.
2. **One `QCanvasPainterItem` per view**, all views sharing the scene.
3. **Record the frame in `updatePolish()`** (visible items with resolved colours
   into a `QList<Draw>`), take it over in `synchronizeData()` by assigning the
   implicitly shared list (O(1), thread-safe). The renderer never touches the
   scene. Schedule with `polish(); update();` (both are needed).
4. The scene emits `changed(QRectF dirty)`; a view repolishes only if the rect
   intersects the area it shows (else a hover change in one view rebuilds all).
5. Input in C++ in the item (`mousePressEvent` ...), forwarded to scene methods
   (`press/move/release/hover/leave`) in scene coordinates. The interaction is
   modal (select / hand drag / rubber band / item drag), so keep it in one place
   instead of Pointer Handlers.
6. Resolve `QStyleOptionGraphicsItem::state` in the model: `State_Selected` =
   selected, `State_MouseOver` = scene hover item, `State_Sunken` = the mouse
   grabber while a button is down.

Then apply `performance.md` (batching); a 1:1 translation of `paint()` can be slow.

## QGraphicsView behaviour to reproduce

Verified by running original and port side by side:

- **Zoom/rotate**: `QTransform` built with the same `scale()/rotate()` calls goes
  straight into `painter->setTransform()` (no radians). LOD
  (`levelOfDetailFromTransform`) is the scale factor; rotation does not change it.
- **Scroll model**: keep `origin` = top-left of the viewport in *matrix space*
  (scene after scale+rotate, before scrolling) = the scroll bar value. View
  transform = `matrix * translate(-origin)`. With `B = matrix.mapRect(sceneRect)`
  the range per axis is `[B.left, B.right - viewport]`; when `B` is smaller than
  the viewport the scene is centred (`origin = B.left - (viewport - B.width)/2`).
  `ScrollBar`: `size = viewport / B.width` (1 if it fits), `position = (origin -
  B.left) / B.width`.
- **`AnchorUnderMouse`**: on zoom/rotate the scene point under the cursor stays
  fixed if the cursor is inside the view, else the viewport centre does (buttons
  and sliders zoom about the centre, Ctrl+wheel about the cursor). Needs hover
  tracking in the item. Resize keeps the top-left (`NoAnchor`).
- **Wheel** (`QAbstractScrollArea`): 3 single steps per 120 units, single step =
  viewport size / 20 as `QGraphicsView` sets it, Shift = horizontal.
- **`ScrollHandDrag`**: pans by the mouse delta, the scene gets no events (no
  hover, no selection). **`RubberBandDrag`** starts only if nobody accepted the
  press, clears the selection first unless Ctrl, then `setSelectionArea`
  (replace/add) on every move. Test items against a possibly
  rotated band with a separating-axis test on the item's shape rect, which stays
  fast for tens of thousands of items.
- A press on empty space clears the selection unless Ctrl (scene rule).
  Hit-testing uses `shape()`, painting order z then insertion. Hover is a scene
  property shared by all views; leaving a view clears it.
- `ensureVisible(r)`: margin math is in matrix space; Qt's own code mixes viewport
  and scroll coordinates, so results may differ by a few pixels.

## Order of work (every step green)

1. Name the item base through an alias + `item_cast<T>()` and rename call sites
   mechanically. 2. Make `QGraphicsItem` a **private** base and re-export only
   what the app uses with `using` declarations: the compiler produces the exact
   API list. 3. Replace `itemChange()` overrides by virtual hooks. 4. Own item
   state with a debug cross-check against Qt. 5. Own event types and handlers
   (bridge Qt's events while the scene still exists). 6. Model container, then
   input dispatcher, each proven against `QGraphicsScene`. 7. Cut over; remove
   the base last.

**Prove each replacement by differential testing**, not from memory: build the
same random scene in `QGraphicsScene` and in the replacement, apply the same
random mutations / event scripts, compare results after every step (query
results *and order*, selection, positions, per-item event logs). Every
non-trivial rule below was found this way; memory-based specs were wrong in
about a dozen places. In debug builds also cross-check every own read
(`sceneTransform`, bounds, flags) against the Qt base while it still exists, and
skip the check while an own setter is running (Qt calls virtuals mid-change).

## Items

- **`itemChange()` → hooks** (`constrainPosition`, `geometryChanged`,
  `selectionAboutToChange/HasChanged`) fired by the item's own setters. Measure
  when Qt fires them and pin it as a table test. Observed: `setPos` notifies
  scene-position listeners of the item **and its descendants only while in a
  scene**; `setRotation` notifies the geometry listener, **no cascade** to
  children (elements must refresh child ports themselves); `setTransform`
  notifies the item whether in a scene or not and descendants only in a scene;
  origin change and detach notify nobody. Qt may fire twice; hooks should be
  idempotent and fire once.
- **Transform composition**: `x = transform; x.translate(o); x.rotate(r);
  x.translate(-o); x *= translate(pos)`, scene transform = `toParent *
  parent.sceneTransform` (cache, invalidate down the subtree). `scenePos()` is
  `mapToScene(0,0)` (includes the item's own transform). Item-to-item mapping =
  `a.sceneTransform * b.sceneTransform.inverted()`. `childrenBoundingRect` maps
  **each descendant's** rect (not one union per level).
- **Stock item geometry** (compare with the Qt class in a test):
  path item bounds = `controlPointRect` for a zero-width/no pen, else the
  stroked outline's; shape = stroked outline united with the path; rect item has
  **no** special case for an empty rect (the pen still has extent); text via
  `QTextLayout` needs `QChar::LineSeparator` for `'\n'`, `setLineWidth(huge)`
  and manual line positions; pixmap item shape = bounding rect. Keep Qt's
  `type()` values for stock items if code compares against `UserType`.
- **Own child list in attachment order.** `childItems()` is z-sorted and hides
  the sibling index, which breaks equal-z ties. Delete children first in the
  destructor so they can detach.
- `ItemIgnoresTransformations` items (zoom-independent labels) become a view
  overlay; until then keep them out of rectangle queries and always include
  them in the paint list.
- `setFocus()` on a non-focusable item and `DeviceCoordinateCache` are no-ops
  or irrelevant on a canvas: drop them.

## Model, queries, index

- **Spatial index**: uniform grid (128 units) plus a **side list for items that
  span many cells** (long wires: > 64 cells). Without the side list long items
  are stored in, and deduplicated from, every cell a query touches, so query
  cost grows with scene size; with it, query cost stays flat. Clamp cell indices to ±2³⁰ in
  64-bit, send non-finite rects to the side list, and when a query covers more
  cells than exist (whole-scene export, extreme rectangle) scan the occupied
  cells, or an extreme coordinate hangs.
- **Exact tests** follow `collidesWithPath`: bounding-rect precheck, then
  `queryPath.intersects(itemShape)` in item coordinates (touching counts). Zero
  size rects get a hair of extent. `QRectF::intersects` is strict.
- Rect and point queries skip hidden items and children of hidden items;
  unfiltered `items()` does not. Point queries in bounding-rect modes behave as
  a 1×1 rect at the point. Stacking: siblings by z then attachment order, a
  child above its parent whatever its z, subtrees contiguous.
- Re-index lazily: `prepareGeometryChange()` is called *before* the bounds
  change, so mark the item stale and re-bucket before the next query. Items
  must notify the model on move/rotate/transform/z/visibility/parent changes.
- Coalesce dirty rects into one queued `changed()`; cap the list (a simulation
  tick can recolour thousands of items).
- Ownership: the model owns top-level subtrees; delete **one at a time** in its
  destructor (deleting an element may delete attached wires, so a copy of the
  list holds dangling pointers). Make the model the **first member** of the
  scene wrapper so items are destroyed last, and make `item->scene()` null
  during teardown (that is what Qt did; items must not call back into
  half-destroyed members).

## Input

Replace the base-class fallthrough with an explicit dispatcher over small
value-type events (accept flag, scene position, per-item local position).
Rules measured against Qt:

- **Press**: items under the pointer, topmost first; skip items that do not
  accept the button; an item that *swallows* the event (e.g. Ctrl clicks) takes
  it without a handler; first item that leaves it accepted becomes the grabber.
  An ignored press falls to the item below. Nobody accepted → clear the last
  grabber and (without Ctrl) the selection. While a grabber exists it gets every
  event; it lets go after the release with no buttons left.
- **Default selection**: an unselected selectable item replaces the selection
  *on press*; clicking an already selected one keeps the group; a click without
  movement collapses to that item *on release*; Ctrl toggles *on release*.
- **Default drag**: capture the initial positions of the selection at the
  **first move**, then set every movable item to `initial + (pointer − pointer at
  button-down)` (absolute, not incremental, so grid snapping does not stall);
  moved selectable items become selected; skip items whose parent moves too.
- **Hover** is a chain: the topmost hover-accepting item under the pointer plus
  its hover-accepting ancestors. All get enter/leave, only the item under the
  pointer gets move. A press refreshes it; a release does only if a grabber got
  it and no button is left.
- **Double click**: delivered as a *press* unless the item is the last grabber;
  convert **before** the swallow check.
- Qt's local pointer position for a grabbed, snapping item lags one move behind;
  do not reproduce it, leave it out of comparisons.
- Mouse-modifier remaps (Shift = Ctrl) and clone-drag intercepts that lived in
  an event filter become a `filterMouseEvent()` called first by each handler.

## Qt Quick specifics

- Qt Quick delivers the second press of a double click *and* the double click:
  drop the press flagged `MouseEventCreatedDoubleClick`.
- Hover is re-delivered every frame at the same position: ignore unchanged
  positions or a continuously repainting canvas looks like endless mouse moves.
- `mouseUngrabEvent()` (popup/drag stole the mouse): synthesize a release.
- Key events: forward from the canvas item's `keyPressEvent`; ignore the event
  unless handled so shortcuts keep working.
- Tooltips: the scene emits `toolTipRequested(text, screenPos)`; show it from
  QML (a native `QToolTip` keeps Widgets alive).
- A canvas frame is recorded in `updatePolish()`; `scene->render()`-style export
  maps source→target at `target.topLeft()` (no centring), clips to the target,
  paints the background first through a hook. **Default background is "no
  brush"** or exports lose their transparent margin.

## Checklist after the cutover

`grep` for `QGraphicsScene|QGraphicsItem|QStyleOptionGraphicsItem|QToolTip|
QApplication::` in non-test code; run the app once and look at a real frame
(rendering, hover labels, tooltips, drag and drop) — tests cannot see those.
