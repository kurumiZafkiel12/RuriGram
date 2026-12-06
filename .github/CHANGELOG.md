# Changelog

## 0.1.1

- **Comprehensive Desktop Rendering & Scrolling Performance Optimization**:
  - **Precomputed Bezel-Only SDF LUT & Tile Cache (`ChatFrostedBackground`)**: Eliminated per-frame `std::hypot`/`std::exp`/`std::pow`/5x-SDF math during 60fps scrolling via a precomputed bezel lookup table, fixed-point interior scanline pass, and per-tile refracted `QImage` cache (zero heap allocation & zero pixel math when unchanged).
  - **Pre-Scaled Scrim-Baked `QPixmap` Cache (`SidebarWallpaper`)**: Eliminated per-frame CPU 4K/2K `SmoothPixmapTransform` rescaling while scrolling the chat list; now performs a single O(1) dirty-rect `QPixmap` blit.
  - **Single-Path Glass Message Bubbles (`PaintSolidBubble`)**: Reduced per-bubble `BubbleOutlinePath` curve constructions from 3 to 1 (3x fewer path allocations during fast chat scrolling).
  - **Dirty-Rect Clipped Chat Top Bar (`TopBarWidget`)**: Restricted wallpaper & glass veil repaints strictly to `e->rect()` instead of the full bar width on hover/status updates.

## 0.1.0

- **Eliminated Opaque Black Surfaces Across Search, Chat Header, and Popups**:
  - Upgraded `Dialogs::Suggestions` (search view) to paint the shared/custom `SidebarWallpaper` seamlessly instead of a solid black overlay.
  - Upgraded `HistoryView::TopBarWidget` (chat top bar) to paint the continuous chat wallpaper with a translucent Liquid Glass veil (`46%`) and crisp `1px` Fresnel bottom highlight instead of an opaque dark bar.
  - Scoped `SidebarWallpaper` inside `Dialogs::InnerWidget` strictly to the main sidebar (`!_savedSublists && !_openedForum`), fixing the half-wallpaper / half-black split inside Saved Messages sublist popups.

## 0.0.9

- **Fixed Sidebar Desktop Bleed-Through Bug**:
  - Painted the fixed sidebar wallpaper directly inside `Dialogs::InnerWidget::paintEvent` (keeping `WA_OpaquePaintEvent = true` on `_scroll` and `_inner`) so Windows desktop / background windows can never bleed through the chat list.
  - Applied consistent readability scrim to `_dialogsGlassHost` so the Plan A bottom floating Liquid Glass Tab Island and circular Settings orb stay balanced over bright wallpapers.
- **Interactive Sidebar Wallpaper Crop & Zoom Selector**:
  - Added **「RuriGram 设置 → 界面定制 → 调整侧栏壁纸显示范围」** (also opens automatically after picking a custom image): drag with mouse inside the live sidebar preview frame to position the exact crop region, adjust zoom (`100%–250%`), or reset to center.

## 0.0.8

- **Shared / Custom Sidebar Wallpaper & Crash-Free Bottom Dock Glass**:
  - Added `SidebarWallpaper` (`RuriGram Settings -> Appearance -> 侧栏背景`): defaults to **Shared with Chat Wallpaper**, with options to pick any **Custom Image** or turn **Off**.
  - Wired a 100% pure-`QPainter` `FloatingSurfaceHost` backdrop for the Plan A bottom floating Liquid Glass Tab Island and circular Settings orb (zero `QWidget::render()` crash risk) so the left dock refracts your wallpaper seamlessly.
- **Translucent Liquid Glass Message Bubbles**:
  - Upgraded `PaintSolidBubble` to single-path translucent glass fill (`0.56` outgoing / `0.48` incoming) with iOS 27 dark inner hairline and 142-degree directional Fresnel specular rim so the chat wallpaper shines cleanly through every message bubble.
- **Sharper Crystal-Clear Floating Glass Optics**:
  - Removed double-drawn downsampled white rim halo from `ChatFrostedBackground` and lowered glass veil opacity (`0.08` dark / `0.12` light), leaving pure SDF Snell edge refraction + HiDPI 1.0px Fresnel rim.

## 0.0.7

- **Hotfix for v0.0.6 Startup Crash**:
  - Removed re-entrant `QWidget::render()` call inside `Dialogs::Widget`'s `FloatingSurfaceHost` paint pass and broke the `widthValue()` / `sizeValue()` recursive layout loop on the Plan A bottom floating folder island.
  - Added 32-bit image & empty-size safety guards in `ChatFrostedBackground::sampleBilinear`.

## 0.0.6

- **Plan A Layout Redesign (Floating Bottom Liquid Glass Dock)**:
  - Eliminated the cramped far-left vertical folder strip (and fixed the unread badge / folder label clipping bug).
  - Relocated folder tabs to a sleek full-pill floating Liquid Glass Tab Island at the bottom of the chat list, paired with a detached circular Liquid Glass Settings orb on the bottom-right.
  - Added a live `FloatingSurfaceHost` backdrop sampler behind the bottom dock so scrolling chat items and avatars glide and refract transparently underneath.
- **Global True SDF Physical Refraction Liquid Glass**:
  - Upgraded `ChatFrostedBackground` and `FloatingSurface` globally across all floating bars, compose capsules, tab islands, and circular orbs to a real-time SDF rounded-capsule optical refraction renderer (`kDownsample=2`, `kBlurRadius=2`, cubic Snell edge bending, subtle RGB dispersion, iOS 27 dark inner hairline, and 142-degree directional Fresnel specular rim).
  - Enforced true full-pill capsule geometry (`radius = height / 2`) for single-row floating bars and controls instead of boxy rectangles, with crystal-clear interior translucency (`0.14` dark / `0.18` light).

## 0.0.5

- **Floating Rounded Apple Liquid Glass Layout**:
  - Redesigned main window multi-column layout into floating 18px-rounded cards with 8px breathing margins/gaps and crisp 1px Apple-style Fresnel rims across the left folder Dock, chat list card, chat panel, and collapsible right info card.
- **Authentic Apple-native Liquid Glass Optics**:
  - Replaced purple/blue painted borders and 5-blob background with true Apple-style neutral Liquid Glass: enhanced frosted backdrop clarity (`kDownsample=4`, `kTintOpacity=0.34`), subtle convex lens magnification, ~7px clear refracted outer rim band, and crisp 1px pure-white directional Fresnel edge highlight.
  - Cleaned up message bubble outlines to crisp 1px neutral/white Apple-style specular rim.
- **Fixed Accent Colors & Unified Theme Surfaces**:
  - Removed hardcoded color overrides that broke accent color dots and caused left/right panel color mismatch; all accent colors and custom themes now respond immediately and consistently across the entire window.
- **Cleaner Defaults & Unified Appearance Navigation**:
  - Defaulted Window Background (Acrylic transparency) to `Off` so desktop clutter doesn't bleed through by default (still toggleable anytime).
  - Unlocked Ghost Mode, Message Archive, and Keyword/Regex Filters by default in RuriGram Settings (removed the hidden 20-click gate).
  - Added "Theme, Accent Color & Wallpaper" shortcut and "Window Background" directly at the top of RuriGram Settings -> Appearance.

## 0.0.4

- Added Simplified Chinese installer with auto-kill and `%LOCALAPPDATA%\Programs\RuriGram` login preservation, default Simplified Chinese UI, About-page GitHub update checker, and `/OPT:REF` binary slimming.
