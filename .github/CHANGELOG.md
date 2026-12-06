# Changelog

## 0.0.4

- **In-App Real Liquid Glass (KurumiGram-inspired)**:
  - Upgraded `FloatingSurface` (top bar, pinned bar, compose capsule, search/floating cards) with KurumiGram-style convex optical glass sheen, inner edge refraction transition band, and directional top-left Fresnel specular rim highlight, and increased frosted background translucency.
  - Upgraded message bubbles (`message_bubble.cpp`) with Liquid Glass surface sheen, inner optical refraction transition, and directional gradient specular rim.
  - Added KurumiGram 5-blob liquid gradient default chat wallpaper (cached per size for 60fps rendering) while keeping optional Windows Acrylic window backdrop.
- **Installer & Onboarding Fixes**:
  - Added Simplified Chinese installer UI (`ChineseSimplified.isl`, default first language).
  - Auto-terminates running `RuriGram.exe` / `TelegramWidgetHelper.exe` before upgrading.
  - Unified install directory to `%LOCALAPPDATA%\Programs\RuriGram` so existing logins and `tdata` carry over seamlessly; removed `tdata` from uninstall deletion rules.
  - Defaulted first-launch UI language to Simplified Chinese (`zh-hans`).
- **Built-in Update Check & Slimmer Binary**:
  - Added in-app GitHub Release update checker in About RuriGram (checks `kurumiZafkiel12/RuriGram` latest release).
  - Re-enabled `/OPT:REF` linker dead-code stripping to dramatically shrink binary and installer footprint.

## 0.0.3

- Redesigned overall UI into KurumiGram-inspired Liquid Glass theme (Day & Night) and ported AstraGram v7.4.6.6–v7.4.6.10 updates.

## 0.0.2

- Removed unrelated third-party donation box, Afdian links, community channel invite popup, and upstream remote badge requests; rebuilt onto a clean single-author baseline.
