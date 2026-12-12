<div align="center">

<img src="Telegram/Resources/art/icon512.png" width="112" height="112" alt="RuriGram icon">

# RuriGram

**English** | [简体中文](README.zh-CN.md)

<br>

[![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C?logo=cplusplus&logoColor=white&style=flat-square)](https://en.cppreference.com/w/cpp/20)
[![Qt](https://img.shields.io/badge/Qt-41CD52?logo=qt&logoColor=white&style=flat-square)](https://www.qt.io)
[![Windows](https://img.shields.io/badge/Windows-0078D6?logo=windows&logoColor=white&style=flat-square)](#-download)
[![GPL v3](https://img.shields.io/badge/License-GPL%20v3-blue?style=flat-square)](https://www.gnu.org/licenses/gpl-3.0.html)

</div>

<br>

## About

RuriGram is an unofficial Telegram desktop client based on [AstraGram Desktop](https://github.com/Kindness-Kismet/AstraGram-Desktop).
It uses the Telegram API and inherits AstraGram Desktop’s customization features.

The whole point of this fork is making the client look and behave the way *you*
want. Corner radii, bubble shapes, which buttons appear in the
compose area, which entries live in the side drawer, how emoji are rendered,
how Chinese and English text sit next to each other — all of it is a toggle
away. The night theme uses flat surface colours with distinct panels, controls
and borders.

On top of that, RuriGram carries an Apple Liquid Glass visual layer: a
floating glass folder island and round settings button at the bottom of the
chat list, translucent glass message bubbles with a Fresnel rim highlight,
SDF-based edge refraction on floating surfaces, and a sidebar wallpaper that
can be shared with the chat background or cropped interactively. Ghost Mode,
message archive (anti-recall) and keyword/regex filters are built in and
unlocked by default.

It is also built to be worked on quickly. The repository carries a specification
written for AI coding assistants, a debug server inside Debug builds, and build
scripts for compiling dependencies and verifying changes.

<br>

---

## 📦 Download

[**RuriGram 0.1.1**](https://github.com/kurumiZafkiel12/RuriGram/releases/tag/v0.1.1) is available for Windows x64.

| Edition | Download | How to run |
|---|---|---|
| Installer | [Download EXE](https://github.com/kurumiZafkiel12/RuriGram/releases/download/v0.1.1/RuriGram-v0.1.1-win-x64-setup.exe) | Run the installer. No administrator rights are required. |
| Portable | [Download ZIP](https://github.com/kurumiZafkiel12/RuriGram/releases/download/v0.1.1/RuriGram-v0.1.1-win-x64.zip) | Extract the entire archive and run `RuriGram.exe`. |

The installer is unsigned. Download new versions from GitHub Releases.

## Navigation

- [About](#about)
- [Customization](#-customization)
- [Download](#-download)
- [Building from Source](#-building-from-source)
  - [Windows](#windows)
  - [Linux (Docker)](#linux-docker)
  - [macOS](#macos)
- [AI-Assisted Development](#-ai-assisted-development)
- [Repository Layout](#-repository-layout)
- [License](#-license)
- [Acknowledgements](#-acknowledgements)

<br>

---

## ✨ Customization

<sub>[↑ Back to Navigation](#navigation)</sub>

Everything below lives under **Settings → RuriGram Preferences**. Most options
apply the moment you flip them; the few that cannot (avatar corners, bubble
radius, wide-message multiplier, stories, the Zalgo filter and spacing on
receive) offer to restart for you. No config file editing either way.

### Appearance

| What you can change | Details |
|---|---|
| Avatar corners | Free slider from circle to square, applied everywhere avatars appear |
| Message bubbles | Corner radius, tail on/off, sticker scale |
| Night theme | Flat surfaces with distinct panel, control and border colours |
| App icon | Choose the icon used for the desktop and taskbar |
| Monospace font | Pick the font used for code blocks and monospace text |
| Window | Optional wider default window and wide-message multipliers |

### Chat list and side drawer

| What you can change | Details |
|---|---|
| Folder tabs | Hide the "All chats" tab, show or hide per-tab unread counters |
| Taskbar badge | Hide the unread counter drawn on the app icon in the taskbar and tray |
| Drawer entries | Choose which of My Profile, Saved Messages, Archive, Contacts, Calls, Bots, New Group, New Channel and Night Mode appear in the main menu |

### Messages and compose area

| What you can change | Details |
|---|---|
| Compose buttons | Show or hide the attach, emoji, commands, gift and auto-delete buttons individually |
| Recording | Start voice and video message recording from the attachment menu |
| Popups | Turn the attach and emoji hover popups on or off |
| Reply blocks | Simple quotes and replies, or the full colourful style |
| Edited marker | Keep the text, swap it for an icon, or write your own marker |
| Bottom info | Replace the text row under a message with compact icons |
| Timestamps | Show seconds, show message IDs, show peer IDs and DC numbers |
| Context menu | Add the entries you want: message details, view list, reactions panel, repeat message, add to folder |
| Stickers | Recent sticker count, panel scale, hide the greeting sticker |

### Text handling

| What you can change | Details |
|---|---|
| CJK–Latin spacing | Insert spaces between Chinese/Japanese/Korean text and Latin words or digits — on send, on receive, or while editing. Mentions, links, e-mail addresses and code blocks are left untouched |
| Zalgo filter | Strip abusive stacks of combining characters from incoming text |
| Link previews | Improved preview handling, optional warning before opening external links |
| Translation | Choose the translation provider used by the built-in translator |

### Emoji packs

Emoji fonts are downloaded on demand instead of being baked into the binary, so
the installer stays small and you only fetch what you pick:

| Pack | Size |
|---|---|
| Apple | ~111 MB |
| JoyPixels | ~13 MB |
| Samsung One UI | ~20 MB |

Each download is checked against a pinned SHA-256 while it streams, so a
truncated or tampered file never gets installed. You can also point the picker
at any colour emoji font on disk and import that instead. Telegram Desktop's own
sets stay where they were, and the built-in set remains the default.

### Languages

English and Simplified Chinese ship with the binary; the rest of Telegram
Desktop's cloud language packs keep working as usual.

<br>

---

## 🛠 Building from Source

<sub>[↑ Back to Navigation](#navigation)</sub>

On Windows, `prebuild.py` compiles the third-party dependencies and
`build.py` configures and builds the app. Linux and macOS use the platform
commands below.

### Windows

**Prerequisites**

- Visual Studio 2026 (Community is fine) with the **Desktop development with
  C++** workload, including the v145 toolset (MSVC 14.52.37025 or later),
  ATL/MFC headers and CMake.
- Windows 10 SDK 10.0.26100.0 or later (tick it in the installer if missing).
- [Python](https://www.python.org/downloads/) 3.10+ and
  [Git](https://git-scm.com/download/win).
- About 60 GB of free disk space: roughly 10 GB for dependencies, the rest for
  build intermediates and output.

```bash
git clone --recursive https://github.com/kurumiZafkiel12/RuriGram
cd RuriGram

# One-time: build the third-party stack (~30 stages, cached under build/tmp)
python scripts/prebuild.py
python scripts/prebuild.py --list    # see the stage list first

# Build the app
python scripts/build.py              # Release
python scripts/build.py --dev        # Debug
python scripts/build.py --dev --pdb  # Debug with a freshly linked PDB (toggling recompiles everything)
python scripts/build.py --jobs 8     # fewer parallel jobs, see the memory note
```

Output lands in `build/RuriGram-v<version>-win-x64-{release|dev}/`. Adding
`--pack` also produces `build/RuriGram-v<version>-win-x64.zip` with just the
executables; `--clean-pack` clears runtime leftovers (tdata, logs) from the
output directory first.

Worth knowing:

- `prebuild.py` rebuilds dependencies when their recipes or toolchain inputs
  change. Day-to-day edits just run `build.py`.
- Set `RURIGRAM_API_ID` and `RURIGRAM_API_HASH` to supply your Telegram API
  credentials, or pass `--api-id` and `--api-hash`.
- The build defaults to 12 parallel jobs and accepts `--jobs 1` through
  `--jobs 128`. Memory use depends on the files being compiled, other running
  applications and available commit memory; lower the job count when needed.
- The `cmake` submodule is upstream `desktop-app/cmake_helpers`; local patches
  are applied at configure time by `scripts/build_support/cmake_patch.py`, so
  git reporting "modified content" on that submodule is expected.

### Linux (Docker)

The reference Linux build runs in the same Rocky Linux 8 container as CI, so
your host distribution does not matter.

**Prerequisites**: [Docker Engine](https://docs.docker.com/engine/install/) 20+,
[Poetry](https://python-poetry.org/docs/#installation), Python 3.8+, and about
60 GB of free space (the dependency image alone is roughly 20 GB).

```bash
git clone --recursive https://github.com/kurumiZafkiel12/RuriGram
cd RuriGram/Telegram/build/docker/centos_env

# Generate a Release Dockerfile (empty DEBUG= and LTO= disable those flags)
poetry install
DEBUG= LTO= poetry run gen_dockerfile > Dockerfile

# Build the dependency image (first run takes 1-2 hours)
docker build -t rurigram:centos_env .

cd ../../../..   # back to the repository root

docker run --rm \
  -v "$PWD":/usr/src/tdesktop \
  -e CONFIG=Release \
  rurigram:centos_env \
  /usr/src/tdesktop/Telegram/build/docker/centos_env/build.sh \
  -D CMAKE_CONFIGURATION_TYPES=Release \
  -D TDESKTOP_API_ID=2040 \
  -D TDESKTOP_API_HASH=b18441a1ff607e10a989891a5462e627
```

The binary lands in `out/Release/RuriGram` inside the mounted volume. Rerun the
same `docker run` for incremental builds — objects live in the mounted `out/`
directory, so only what changed is recompiled.

### macOS

Dependencies are built natively (Qt 6.12.0, Release) into `Libraries/` next to
the checkout.

**Prerequisites**: Xcode 14+, [Homebrew](https://brew.sh), Python 3 (from
`xcode-select --install`), and about 40 GB of free space.

```bash
brew install automake libtool meson nasm ninja pkg-config
sudo xcode-select -s /Applications/Xcode.app/Contents/Developer

git clone --recursive https://github.com/kurumiZafkiel12/RuriGram
cd RuriGram

# One-time: build dependencies (drop 'silent' to see all output)
./Telegram/build/prepare/mac.sh silent

cd Telegram
./configure.sh \
  -D CMAKE_CONFIGURATION_TYPES=Release \
  -D TDESKTOP_API_ID=2040 \
  -D TDESKTOP_API_HASH=b18441a1ff607e10a989891a5462e627 \
  -D CMAKE_XCODE_ATTRIBUTE_CODE_SIGNING_ALLOWED=NO
cmake --build ../out --config Release --parallel
```

The bundle lands in `out/Release/RuriGram.app`. As on Windows, dependencies only
need rebuilding when submodule pointers or `Telegram/build/version` change.

<br>

---

## 🤖 AI-Assisted Development

<sub>[↑ Back to Navigation](#navigation)</sub>

This repository is set up so an assistant — or a human who would rather not
click through a debugger — can get from a code change to a verified running
build without leaving the terminal.

### One specification

imports it. It covers where each kind of change belongs, naming rules, the
reactive (rpl) and threading conventions, build knowledge, and a review
checklist. Keeping it accurate is part of every change.

### Skills

that Claude Code, Codex CLI and similar harnesses pick up automatically:

| Skill | What it does |
|---|---|
| `app-debug` | Drives a running Debug build: read and write settings, send real messages, take screenshots, click widgets, inject a local session |
| `upstream-sync` | Checks for new official stable releases, reports what changed in tdesktop and every submodule since the adapted version, and records the new version once adapted |
| `version-bump` | Updates the app version in its single source file and writes the release notes |
| `commit` | Atomic, scoped commits with path-by-path staging |
| `pull-request` | PR structure, review checklist, scope control |

### A debug server inside Debug builds

Debug builds (guarded by `_DEBUG`, absent from Release binaries) listen on
`127.0.0.1:20100` and accept one-line text commands over TCP. Each connection
handles one command and replies with `OK` plus an optional payload, or `ERR`
plus a reason. Structured payloads use JSON.

- **Lifecycle** — start, restart and stop the app from the command line. The
  build script stops matching project executables before collecting output.
- **Settings** — list keys, dump everything, read and write any value through
  the same code path the settings UI uses.
- **Observation** — screenshot the active window, dump the widget tree,
  synthesize clicks that travel the real event path.
- **Diagnostics** — local storage usage, message rendering statistics and
  update-channel info. Unhandled crashes are written to `crash.log` in the
  working directory.

### The loop

```bash
python scripts/build.py --dev
```

Compile after a change and inspect the resulting interface. Build time
depends on the changed files and the machine.

<br>

---

## 📁 Repository Layout

<sub>[↑ Back to Navigation](#navigation)</sub>

```
scripts/                   prebuild.py, build.py and their support package
Telegram/
  SourceFiles/extras/         everything this fork adds, one directory per
                           feature under features/
  SourceFiles/…            upstream Telegram Desktop source
  lib_ui, lib_tl, codegen  forked submodules; the other lib_* modules are
                           upstream and treated as read-only
.github/
                           adapted to, and paths the sync report skips
  CHANGELOG.md             release notes for the current version
  workflows/               release pipeline and version tagging
```

<br>

---

## 📄 License

<sub>[↑ Back to Navigation](#navigation)</sub>

Licensed under [GNU GPL v3](https://www.gnu.org/licenses/gpl-3.0.html) or
later, the same as Telegram Desktop and AyuGram. See [`LICENSE`](LICENSE) for
the full text and [`LEGAL`](LEGAL) for third-party notices.

<br>

---

## 🙏 Acknowledgements

<sub>[↑ Back to Navigation](#navigation)</sub>

This fork stands on other people's work:

- **[AstraGram Desktop](https://github.com/Kindness-Kismet/AstraGram-Desktop)** is RuriGram’s direct upstream.
- **[re-zero001/AyuGramDesktop](https://github.com/re-zero001/AyuGramDesktop)** is the basis for AstraGram Desktop.
- **[AyuGram](https://github.com/AyuGram/AyuGramDesktop)** — the AyuGram line
  of forks and its customization work.
- **[Telegram Desktop](https://github.com/telegramdesktop/tdesktop)** — the
  official client the whole family is built on.

<br>
