/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#pragma once

#include "base/const_string.h"

// 版本数值由 Telegram/build/version 在配置阶段生成。
#include "extras_app_version.h"

#define TDESKTOP_REQUESTED_ALPHA_VERSION (0ULL)

#ifdef TDESKTOP_ALLOW_CLOSED_ALPHA
#define TDESKTOP_ALPHA_VERSION TDESKTOP_REQUESTED_ALPHA_VERSION
#else // TDESKTOP_ALLOW_CLOSED_ALPHA
#define TDESKTOP_ALPHA_VERSION (0ULL)
#endif // TDESKTOP_ALLOW_CLOSED_ALPHA

// used in Updater.cpp and Setup.iss for Windows
constexpr auto AppId = "{3E2C4F77-436C-4253-897D-561F0FDDF6F1}"_cs;
constexpr auto AppNameOld = "RuriGram for Windows"_cs;
constexpr auto AppName = "RuriGram"_cs;
constexpr auto AppFile = "RuriGram"_cs;
constexpr auto AppVersion = EXTRAS_APP_VERSION;
constexpr auto AppUpdateVersion = EXTRAS_APP_UPDATE_VERSION;
constexpr auto AppStorageReadVersion = EXTRAS_APP_STORAGE_READ_VERSION;
constexpr auto AppVersionStr = EXTRAS_APP_VERSION_STR;
constexpr auto AppBetaVersion = EXTRAS_APP_BETA_VERSION;
constexpr auto AppAlphaVersion = TDESKTOP_ALPHA_VERSION;
