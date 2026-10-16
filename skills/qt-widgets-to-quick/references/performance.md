# Performance of ported painting

A `paintEvent` translated 1:1 is **not** automatically as fast as the original.
`QPainter`/`QGraphicsView` repaint only the damaged region and scroll by blitting;
`QCanvasPainter` redraws the whole item every frame, and a Qt Quick frame has a
fixed cost (polish + sync + render + present) that is typically higher than a
small Widgets repaint. Small updates can therefore get slower, while operations
that touch many items at once (moving thousands of items) can get faster, since
there is no per-item object bookkeeping. Which one dominates depends on the
app: measure, do not assume.

## Order of work

1. **Measure first** (below). Optimize only what the numbers show.
2. **Batch** the drawing: usually the biggest win once many items are visible.
3. **Make model updates incremental** (e.g. diff a selection instead of
   rebuilding it).
4. Share per-frame work between views of one model, if profiling shows it.
5. Caches (path groups, offscreen canvas) only if a measurement says they pay;
   they often do not (see "Caches").

## Batching

Cost that grows with the item count is draw calls and path building per item.
Record state into a few shared objects instead:

- **One fill per colour** (a path with a `rect()` per item, then one `fill()`),
  **one stroke per kind of line** (outline, pins, grid lines: one path, one
  `stroke()`). Many segments in one path are cheap.
- Do it in `updatePolish()` while recording the frame, or in the renderer from
  the recorded list; keep per-item colours resolved there.
- **Batching is exact only for items that do not overlap.** Draw the batches
  first, then the items that overlap something one by one in paint order, each
  with its *fill and its strokes*, so its lines end up above the neighbours'
  fills. Find them with the spatial index (items whose bounds intersect another
  visible item); moved or dragged items are the usual overlappers.
- Level of detail: decide per frame from the scale (draw plain rectangles when
  items are a few pixels), not per item.
- Keep a `save()/restore()` per item only for the individually drawn ones.

## Incremental model updates

- A gesture that recomputes a set (rubber band selection) must **diff against
  the previous set** and mark only the changed items dirty. Clearing and
  reselecting everything made every step invalidate every selected item in every
  view.
- The model emits one coalesced dirty rect; each view repolishes only when it
  intersects what the view shows.
- Everything per frame must be proportional to the *visible* items: cull with
  the index, never iterate the whole model in `updatePolish()`.

## Caches (measure; they can be neutral or slower)

- **`QCanvasPath` + path group** (`fill/stroke(path, group)`): caches the GPU
  triangulation, useful for a complex path drawn many frames **at the same
  scale**.
- **Offscreen canvas as picture cache** (`createCanvas(size, 1, PreserveContents)`,
  painted in `prePaint()` between `beginCanvasPainting()/endCanvasPainting()`,
  drawn with `addImage(canvas, ImageFlag::Nearest)`) allows a partial redraw.
  Traps: size it with `effectiveColorBufferSize()` (not `size * dpr`; fractional
  scales differ), clear and clip in whole canvas pixels (the clip is *not* part of
  `save()/restore()`), do not clear with antialiasing on, and a damaged area that
  is redrawn over existing pixels leaves residue for overlapping or antialiased
  items. Invalidate on any transform, size, style or antialiasing change.
- `setSharedPainter(true)` is memory, not speed.

## Measuring

- **Release builds only**, other applications closed, windows unobscured.
- Render the real UI in both versions. Drive them with the same scripted
  scenarios (scroll, pan, zoom, rubber band, move 1, move many) by injecting
  events with `sendEvent`; one *step* = one event + the wait for the frame that
  shows it (Quick: `QQuickWindow::frameSwapped`; Widgets: `processEvents()` until
  the paint ran). Wait for the window to be quiet before each step.
- **Turn vsync off for Quick** (`QSurfaceFormat::setSwapInterval(0)`), or every
  step takes 16.7 ms. Give both versions the same pixel count (resize the Quick
  window so the view has the Widgets view's size).
- One warm-up run, then several runs; report the median of the run means plus p95
  and the process CPU time. Run the versions alternately and in two rounds.
- `QSG_RENDER_TIMING=1` splits polish / sync / render / swap per frame;
  temporary `QElapsedTimer` sums in `updatePolish()` and the model give the rest.
- **After every optimization compare pixels** against the previous stage: save
  `grabWindow()` at the end of each scenario *and* in the middle of a drag, count
  differing pixels. First diff two runs of the *same* build to learn the noise
  floor (antialiasing can differ by a channel level or so); anything above it
  is a regression.
- Keep a switch (environment variable bit mask) for the stages while comparing
  them, and remove the losers afterwards.
- Keep the harness out of the normal build (a CMake option) so the app has no
  test code in it.
