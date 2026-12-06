# Changelog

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
