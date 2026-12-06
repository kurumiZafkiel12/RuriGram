#pragma once

#include "base/basic_types.h"
#include "rpl/event_stream.h"
#include "ui/chat/chat_theme.h"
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
	qreal focusX = 0.5;
	qreal focusY = 0.5;
	qreal zoom = 1.0;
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
		instance.focusX = std::clamp(s.value(u"focusX"_q, 0.5).toDouble(), 0.0, 1.0);
		instance.focusY = std::clamp(s.value(u"focusY"_q, 0.5).toDouble(), 0.0, 1.0);
		instance.zoom = std::clamp(s.value(u"zoom"_q, 1.0).toDouble(), 1.0, 2.5);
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
	s.setValue(u"focusX"_q, st.focusX);
	s.setValue(u"focusY"_q, st.focusY);
	s.setValue(u"zoom"_q, st.zoom);
	s.sync();
}

[[nodiscard]] inline Mode mode() { return state().mode; }
[[nodiscard]] inline QString customPath() { return state().customPath; }
[[nodiscard]] inline qreal focusX() { return state().focusX; }
[[nodiscard]] inline qreal focusY() { return state().focusY; }
[[nodiscard]] inline qreal zoom() { return state().zoom; }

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

inline void setCrop(qreal fx, qreal fy, qreal z) {
	auto &st = state();
	st.focusX = std::clamp(fx, 0.0, 1.0);
	st.focusY = std::clamp(fy, 0.0, 1.0);
	st.zoom = std::clamp(z, 1.0, 2.5);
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
	st.focusX = 0.5;
	st.focusY = 0.5;
	st.zoom = 1.0;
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

inline void paintImageWithCrop(
		QPainter &p,
		const QImage &img,
		QSize hostSize,
		qreal fx,
		qreal fy,
		qreal z) {
	const auto imgSize = img.size();
	if (imgSize.isEmpty() || hostSize.isEmpty()) {
		return;
	}
	const auto baseScale = std::max(
		qreal(hostSize.width()) / std::max(1, imgSize.width()),
		qreal(hostSize.height()) / std::max(1, imgSize.height()));
	const auto scale = baseScale * std::clamp(z, 1.0, 2.5);
	const auto drawW = imgSize.width() * scale;
	const auto drawH = imgSize.height() * scale;
	const auto maxShiftX = std::max(0.0, drawW - hostSize.width());
	const auto maxShiftY = std::max(0.0, drawH - hostSize.height());
	const auto drawX = -maxShiftX * std::clamp(fx, 0.0, 1.0);
	const auto drawY = -maxShiftY * std::clamp(fy, 0.0, 1.0);
	p.setRenderHint(QPainter::SmoothPixmapTransform);
	p.drawImage(QRectF(drawX, drawY, drawW, drawH), img);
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
		paintImageWithCrop(p, st.customImage, hostSize, st.focusX, st.focusY, st.zoom);
	} else {
		const auto theme = controller->currentChatTheme();
		const auto &bgImg = theme->background().prepared;
		if (!bgImg.isNull()) {
			paintImageWithCrop(p, bgImg, hostSize, st.focusX, st.focusY, st.zoom);
		} else {
			Window::SectionWidget::PaintBackground(
				p,
				theme,
				hostSize,
				area,
				controller->isGifPausedAtLeastFor(Window::GifPauseReason::Any));
		}
	}

	if (addReadabilityScrim) {
		const auto dark = Ui::IsDarkPalette(*style::main_palette::get());
		p.fillRect(area, dark ? QColor(12, 14, 20, 118) : QColor(255, 255, 255, 96));
	}
	p.restore();
	return true;
}

} // namespace ExtrasFeatures::SidebarWallpaper
