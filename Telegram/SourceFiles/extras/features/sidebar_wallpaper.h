#pragma once

#include "base/basic_types.h"
#include "rpl/event_stream.h"
#include "ui/chat/chat_theme_readability.h"
#include "ui/painter.h"
#include "ui/style/style_core_palette.h"
#include "window/section_widget.h"
#include "window/window_session_controller.h"
#include "styles/palette.h"

#include <QtCore/QFileInfo>
#include <QtCore/QSettings>
#include <QtCore/QStandardPaths>
#include <QtGui/QImage>
#include <QtGui/QPixmap>
#include <algorithm>

namespace ExtrasFeatures::SidebarWallpaper {

enum class Mode : int {
	SharedWithChat = 0,
	CustomImage = 1,
	Off = 2,
};

struct State {
	Mode mode = Mode::SharedWithChat;
	QString customPath;
	QImage customImage;
	bool loaded = false;
	rpl::event_stream<> changes;
};

[[nodiscard]] inline State &state() {
	static State instance;
	if (!instance.loaded) {
		instance.loaded = true;
		const auto ini = QStandardPaths::writableLocation(
			QStandardPaths::AppDataLocation) + u"/rurigram_sidebar_bg.ini"_q;
		QSettings s(ini, QSettings::IniFormat);
		const auto m = s.value(u"mode"_q, 0).toInt();
		if (m >= 0 && m <= 2) {
			instance.mode = static_cast<Mode>(m);
		}
		instance.customPath = s.value(u"customPath"_q).toString();
		if (!instance.customPath.isEmpty() && QFileInfo::exists(instance.customPath)) {
			instance.customImage.load(instance.customPath);
		}
	}
	return instance;
}

inline void save() {
	const auto &st = state();
	const auto ini = QStandardPaths::writableLocation(
		QStandardPaths::AppDataLocation) + u"/rurigram_sidebar_bg.ini"_q;
	QSettings s(ini, QSettings::IniFormat);
	s.setValue(u"mode"_q, int(st.mode));
	s.setValue(u"customPath"_q, st.customPath);
	s.sync();
}

[[nodiscard]] inline Mode mode() {
	return state().mode;
}

[[nodiscard]] inline QString customPath() {
	return state().customPath;
}

[[nodiscard]] inline bool isActive() {
	const auto &st = state();
	if (st.mode == Mode::SharedWithChat) {
		return true;
	}
	if (st.mode == Mode::CustomImage) {
		return !st.customImage.isNull();
	}
	return false;
}

inline void setMode(Mode value) {
	auto &st = state();
	if (st.mode == value) {
		return;
	}
	st.mode = value;
	save();
	st.changes.fire({});
}

inline bool setCustomImage(const QString &path) {
	QImage img;
	if (!img.load(path)) {
		return false;
	}
	auto &st = state();
	st.customPath = path;
	st.customImage = std::move(img);
	st.mode = Mode::CustomImage;
	save();
	st.changes.fire({});
	return true;
}

[[nodiscard]] inline rpl::producer<> changes() {
	return state().changes.events();
}

[[nodiscard]] inline QString modeLabel() {
	switch (mode()) {
	case Mode::SharedWithChat: return u"共用聊天背景"_q;
	case Mode::CustomImage: return u"自定义图片"_q;
	case Mode::Off: return u"关闭（纯色）"_q;
	}
	return u"共用聊天背景"_q;
}

inline bool paint(
		Painter &p,
		not_null<Window::SessionController*> controller,
		QSize hostSize,
		QRect area,
		bool addReadabilityScrim = true) {
	if (!isActive() || hostSize.isEmpty() || area.isEmpty()) {
		return false;
	}
	const auto &st = state();
	p.save();
	p.setClipRect(area, Qt::IntersectClip);

	if (st.mode == Mode::CustomImage && !st.customImage.isNull()) {
		const auto imgSize = st.customImage.size();
		const auto scale = std::max(
			qreal(hostSize.width()) / std::max(1, imgSize.width()),
			qreal(hostSize.height()) / std::max(1, imgSize.height()));
		const auto drawW = imgSize.width() * scale;
		const auto drawH = imgSize.height() * scale;
		const auto drawX = (hostSize.width() - drawW) * 0.5;
		const auto drawY = (hostSize.height() - drawH) * 0.5;
		p.setRenderHint(QPainter::SmoothPixmapTransform);
		p.drawImage(QRectF(drawX, drawY, drawW, drawH), st.customImage);
	} else {
		Window::SectionWidget::PaintBackground(
			p,
			controller->currentChatTheme(),
			hostSize,
			area,
			controller->isGifPausedAtLeastFor(Window::GifPauseReason::Any));
	}

	if (addReadabilityScrim) {
		const auto dark = Ui::IsDarkPalette(*style::main_palette::get());
		p.fillRect(area, dark ? QColor(10, 12, 18, 108) : QColor(255, 255, 255, 108));
	}
	p.restore();
	return true;
}

} // namespace ExtrasFeatures::SidebarWallpaper
