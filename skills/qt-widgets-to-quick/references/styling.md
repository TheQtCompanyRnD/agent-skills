# Styling, palette, fonts, icons

## Choose the Controls style once, outside QML

Widgets had `QApplication::setStyle("Fusion")` / platform styles. Controls have
styles selected at startup, **not by importing** a style module in QML
(`import QtQuick.Controls.Universal` hard-wires that style and breaks
`QT_QUICK_CONTROLS_STYLE`/conf overrides). Use one of:

1. `qtquickcontrols2.conf` as a resource (preferred, no C++):

   ```ini
   [Controls]
   Style=Fusion
   ```
   ```cmake
   qt_add_resources(myapp "controls_conf" PREFIX "/" FILES qtquickcontrols2.conf)
   ```
2. C++ before the engine is created (needs `Qt6::QuickControls2`):
   `QQuickStyle::setStyle("Fusion");`
3. Environment, for experiments: `QT_QUICK_CONTROLS_STYLE=Fusion`.

### Mirror the original's style choice

The goal is the look the Widgets app has, so the style follows from what the
original did. No question to the user is needed when you follow this table;
state the choice in the report.

| The Widgets app… | Qt Quick port |
|---|---|
| sets a style (`QApplication::setStyle("Fusion")`, `-style`, `QT_STYLE_OVERRIDE` in its launcher) | the same style in the conf (`Style=Fusion`) |
| sets no style | the platform default, **except on Windows**: see below |

Platform defaults when nothing is set:

| Platform | Widgets default | Qt Quick default | Match |
|---|---|---|---|
| Linux | `Fusion` (or the desktop's platform theme) | `Fusion` | default, nothing to set |
| macOS | `macos` | `macOS` | default, nothing to set |
| Windows 11 | `windows11` (Fluent look, Qt 6.7+) | `Windows` (older Vista-like look; can draw light controls on a dark palette) | **`FluentWinUI3`** |
| Windows 10 | `windowsvista` | `Windows` | default (or `FluentWinUI3` if Windows 11 is the main target) |

An app with no explicit style therefore gets a Windows-only conf through Qt's
file selector, and keeps the platform default elsewhere:

```
qtquickcontrols2.conf            # base: no Style= line → platform default
+windows/qtquickcontrols2.conf   # [Controls] Style=FluentWinUI3
```
```cmake
qt_add_resources(myapp "controls_conf" PREFIX "/"
    FILES qtquickcontrols2.conf +windows/qtquickcontrols2.conf)
```

**The base file must exist** (a comment line is enough); without it the
`+windows/` variant is not picked up (checked with Qt 6.12).

Notes:

- No `FallbackStyle=` line: built-in styles bring their own fallback
  (`FluentWinUI3` falls back to `Fusion` per control through its `qmldir`).
  `FallbackStyle` matters only for a custom style.
- **`Windows` and `macOS` cannot be customized** (Qt docs: "not suitable for
  customizing"): `background`/`contentItem` overrides do not work reliably. If
  the port needs such overrides (QSS look, custom controls), use a
  customizable style on that platform (`Fusion`; `FluentWinUI3` partly, it
  uses image assets) and report it as a deviation.
- Ask the user only when the original cannot be matched, or when they want
  something else (same look on all platforms → `Style=Fusion` in the base conf,
  no `+windows/`).
- Verify with a screenshot in **both light and dark** mode, beside the
  original.

Styles: `Basic`, `Fusion`, `Imagine`, `Material`, `Universal`, `Windows`,
`macOS`, `iOS`, `FluentWinUI3` (platform dependent), plus `Native` on desktop.

Which to pick when porting:

| Goal | Style |
|---|---|
| Windows app, modern native look, follows light/dark system palette | `FluentWinUI3` (**default on Windows when the original set no style**, see above) |
| Closest to a QtWidgets Fusion look on every platform; fallback style | `Fusion` (verified to look right on a dark Windows system) |
| Native look | `Windows`/`macOS` default. **Check dark mode**: on Windows, the `Windows` style may draw light controls on a dark palette (white text fields with unreadable text) |
| Touch / branded | `Material`, `Universal` (only on request) |
| Lightweight / full custom | `Basic` |

If a platform style looks wrong in dark mode, fix it by selecting another style
in the conf, never by importing a style module and forcing its theme in QML.

Expect visible style differences to the Widgets original and report them
instead of fixing them: `FluentWinUI3` text is larger than the Windows 11
Widgets style (9 pt), tool buttons are flat, checked tool buttons are grey.

Check the light scheme without touching Windows settings:
`QT_QPA_PLATFORM=windows:darkmode=0` (dark is the system setting).

Themes: light/dark follows the system through the palette; Material/Universal
also expose `Material.theme`, `Universal.theme` as attached properties (only
use them if the project is committed to that style).

## Palette

`QPalette` roles are available in QML as `palette.*` on every Control/Window:

| QPalette | QML |
|---|---|
| `Window` | `palette.window` |
| `WindowText` | `palette.windowText` |
| `Base` | `palette.base` |
| `AlternateBase` | `palette.alternateBase` |
| `Text` | `palette.text` |
| `Button` / `ButtonText` | `palette.button` / `palette.buttonText` |
| `Highlight` / `HighlightedText` | `palette.highlight` / `palette.highlightedText` |
| `Light`, `Mid`, `Midlight`, `Dark`, `Shadow` | `palette.light`, `.mid`, `.midlight`, `.dark`, `.shadow` |
| `ToolTipBase`/`ToolTipText` | `palette.toolTipBase`/`.toolTipText` |
| `PlaceholderText` | `palette.placeholderText` |
| `Accent` | `palette.accent` |

Override per subtree: `Pane { palette.window: "#202020" }`; widgets calling
`setPalette()` map to this. For disabled/inactive groups use
`palette.disabled.text`.

Use palette roles instead of hex values wherever the widget used
`palette()` roles or styled itself with defaults — it keeps dark/light working.

## QSS style sheets

QSS has no parser in Quick. Port by intent:

| QSS | Qt Quick |
|---|---|
| `QPushButton { background: …; border-radius: 4px; color: … }` | `Button { background: Rectangle { color: …; radius: 4 } contentItem: Text { … } }` — define once as a reusable component (`AppButton.qml`) |
| global font/color | `QGuiApplication::setFont()`; `ApplicationWindow { font.pixelSize: 14 }`; palette overrides |
| `:hover`, `:pressed`, `:disabled` | `control.hovered`, `control.down`, `control.enabled` inside `background` bindings |
| `QScrollBar:vertical { width: 20px }` (as in basiclayouts) | `ScrollBar.vertical: ScrollBar { implicitWidth: 20 }` attached to the `ScrollView`/`Flickable` |
| `QLabel#title { font-size: 20px }` | `Label { id: title; font.pixelSize: 20 }` / component |
| class-based rules over many widgets | a base QML component or a singleton `Theme { }` (`pragma Singleton`) with colors/sizes |
| `qproperty-…` | plain property |
| gradients `qlineargradient(...)` | `Rectangle { gradient: Gradient { GradientStop { position: 0; color: … } } }` |
| `border-image`, image backgrounds | `BorderImage`/`Image` in `background` |

Qt Quick Controls customization rules (summary): override `background`,
`contentItem`, `indicator`, `handle`, `label`, etc. — not by styling the
internal items. If many controls need a consistent custom look, consider
`Qt.labs.StyleKit` (experimental) or a custom style module.

## Fonts

| Widgets | Qt Quick |
|---|---|
| `QFont f; f.setPointSize(12)` | `font.pointSize: 12` (or `pixelSize`) |
| `setBold/setItalic` | `font.bold`, `font.italic` |
| `QApplication::setFont` | `QGuiApplication::setFont` (affects Controls through the palette/theme fonts) |
| custom font file | `QFontDatabase::addApplicationFont(":/…")` in main(), or `FontLoader` |
| `QFontMetrics` in C++ | `FontMetrics`/`TextMetrics` in QML |

## Icons and images

| Widgets | Qt Quick |
|---|---|
| `QIcon::fromTheme("document-new")` | `icon.name: "document-new"` |
| `QIcon(":/icons/x.png")` | `icon.source: "icons/x.png"` (or `qrc:/`) |
| `setIconSize` | `icon.width/height` |
| `QPixmap` in `QLabel` | `Image { source: "…"; sourceSize: … }` |
| monochrome icons | `icon.color: palette.buttonText` (default: the style recolours icons) |
| coloured icons (PNG artwork) | `icon.color: "transparent"` keeps the original colours |
| `@2x` assets | same naming convention works with `Image` |
| SVG | `Image` with `.svg` and explicit `sourceSize` for crispness |

## High-DPI

Qt 6 enables High-DPI scaling by default. QML sizes are logical pixels; do
not multiply by devicePixelRatio. For `QCanvasPainter`, coordinates are
logical too; render targets are scaled automatically.

## Layout direction, accessibility, tab order

- `LayoutMirroring.enabled`/`childrenInherit` for RTL.
- `Accessible.name`/`description` replace `setAccessibleName`.
- `KeyNavigation.tab/backtab` and `focus`/`activeFocusOnTab` replace
  `setTabOrder`; declaration order is the default.

## Translations

`tr("Text")` in QObject-derived C++ stays; QML uses `qsTr("Text")`,
`qsTrId`, `QT_TR_NOOP`. Use `qt_add_translations()` in CMake; run
`lupdate` over both C++ and QML. Source strings with identical text keep
existing translations when the translation context is the same class/file
(widget contexts change to the QML file name → translators may need a
migration; mention it).
