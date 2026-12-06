#include "extras/ui/components/chat_frosted_background.h"

#include "ui/image/image_prepare.h"
#include "ui/painter.h"

#include <QtGui/QPainterPath>
#include <QtWidgets/QWidget>
#include <algorithm>
#include <utility>

namespace ExtrasUi {
namespace {

constexpr auto kDownsample = 4;
constexpr auto kBlurRadius = 5;
constexpr auto kBlurPadding = kDownsample * kBlurRadius;
constexpr auto kFrameInterval = 16;
constexpr auto kTintOpacity = 0.34;

} // namespace

ChatFrostedBackground::ChatFrostedBackground(
		QWidget *root,
		Capture capture,
		Fn<void()> changed)
: QObject(root)
, _root(root)
, _capture(std::move(capture))
, _changed(std::move(changed)) {
	_timer.setSingleShot(true);
	connect(&_timer, &QTimer::timeout, this, [=] { refresh(); });
}

void ChatFrostedBackground::setAreas(std::vector<QRect> areas) {
	auto expanded = std::vector<QRect>();
	for (const auto area : areas) {
		if (area.isEmpty()) {
			continue;
		}
		const auto padded = area.marginsAdded({
			kBlurPadding, kBlurPadding, kBlurPadding, kBlurPadding
		}).intersected(_root->rect());
		if (!padded.isEmpty()
			&& std::find(expanded.begin(), expanded.end(), padded) == expanded.end()) {
			expanded.push_back(padded);
		}
	}
	if (expanded.size() == _tiles.size()
		&& std::equal(expanded.begin(), expanded.end(), _tiles.begin(),
			[](QRect area, const Tile &tile) { return area == tile.area; })) {
		return;
	}
	auto tiles = std::vector<Tile>();
	for (const auto area : expanded) {
		const auto i = std::find_if(_tiles.begin(), _tiles.end(),
			[=](const Tile &tile) { return tile.area == area; });
		tiles.push_back(i != _tiles.end() ? std::move(*i) : Tile{ area });
	}
	_tiles = std::move(tiles);
	invalidate();
}

void ChatFrostedBackground::invalidate(QRect area) {
	auto dirty = false;
	for (auto &tile : _tiles) {
		tile.dirty |= area.isEmpty() || tile.area.intersects(area);
		dirty |= tile.dirty;
	}
	if (dirty && !_timer.isActive() && _root->isVisible()) {
		_timer.start(kFrameInterval);
	}
}

void ChatFrostedBackground::clear() {
	_timer.stop();
	for (auto &tile : _tiles) {
		tile.sample = QImage();
		tile.blurred = QImage();
	}
	_changed();
	invalidate();
}

void ChatFrostedBackground::refresh() {
	if (!_root->isVisible()) {
		return;
	}
	auto changed = false;
	for (auto &tile : _tiles) {
		changed |= refreshTile(tile);
	}
	// 只有未随本帧绘制的区域会走到这里，需要主动重绘表面。
	if (changed) {
		_changed();
	}
}

bool ChatFrostedBackground::refreshTile(Tile &tile) {
	if (!std::exchange(tile.dirty, false)) {
		return false;
	}
	const auto size = QSize(
		(tile.area.width() + kDownsample - 1) / kDownsample,
		(tile.area.height() + kDownsample - 1) / kDownsample);
	auto sample = QImage(size, QImage::Format_RGB32);
	sample.fill(Qt::black);
	{
		auto p = Painter(&sample);
		p.scale(double(size.width()) / tile.area.width(),
			double(size.height()) / tile.area.height());
		p.translate(-tile.area.topLeft());
		if (!_capture(p, tile.area)) {
			const auto changed = !tile.blurred.isNull();
			tile.sample = QImage();
			tile.blurred = QImage();
			return changed;
		}
	}
	// 表面重绘可能连带重绘下层；相同采样不再刷新，避免形成绘制循环。
	if (sample == tile.sample) {
		return false;
	}
	tile.sample = sample;
	tile.blurred = Images::BlurLargeImage(std::move(sample), kBlurRadius);
	return true;
}

void ChatFrostedBackground::paint(QPainter &p, QRect area, QColor tint) {
	const auto i = std::find_if(_tiles.begin(), _tiles.end(),
		[=](const Tile &tile) { return tile.area.contains(area); });
	if (i != _tiles.end() && i->dirty && _root->isVisible()) {
		[[maybe_unused]] const auto changed = refreshTile(*i);
		if (std::none_of(_tiles.begin(), _tiles.end(),
				[](const Tile &tile) { return tile.dirty; })) {
			_timer.stop();
		}
	}
	if (i == _tiles.end() || i->blurred.isNull()) {
		p.fillRect(area, tint);
		return;
	}
	p.save();
	p.setClipRect(area, Qt::IntersectClip);
	p.setRenderHint(QPainter::SmoothPixmapTransform);
	p.setRenderHint(QPainter::Antialiasing);

	// 1. Subtle convex lens magnification (~2.5%) for the frosted glass core.
	const auto tileRect = QRectF(i->area);
	const auto zoomX = tileRect.width() * 0.0125;
	const auto zoomY = tileRect.height() * 0.0125;
	p.drawImage(tileRect.adjusted(-zoomX, -zoomY, zoomX, zoomY), i->blurred);

	// 2. Apple Liquid Glass convex rim refraction: clearer pulled-in backdrop along the outer ~7px edge.
	if (!i->sample.isNull() && area.width() > 20 && area.height() > 20) {
		const auto rimBand = std::min(7.0, std::min(area.width(), area.height()) * 0.22);
		const auto outerRect = QRectF(area);
		const auto innerRect = outerRect.adjusted(rimBand, rimBand, -rimBand, -rimBand);
		const auto outerR = std::min(outerRect.width(), outerRect.height()) * 0.5;
		const auto innerR = std::max(0.0, outerR - rimBand);
		QPainterPath rimRing;
		rimRing.setFillRule(Qt::OddEvenFill);
		rimRing.addRoundedRect(outerRect, outerR, outerR);
		rimRing.addRoundedRect(innerRect, innerR, innerR);
		p.save();
		p.setClipPath(rimRing, Qt::IntersectClip);
		p.setOpacity(0.42);
		const auto bendX = tileRect.width() * 0.032;
		const auto bendY = tileRect.height() * 0.032;
		p.drawImage(tileRect.adjusted(-bendX, -bendY, bendX, bendY), i->sample);
		p.restore();
	}

	// 3. Neutral translucent glass veil preserving text readability.
	tint.setAlphaF(tint.alphaF() * kTintOpacity);
	p.fillRect(area, tint);
	p.restore();
}

} // namespace ExtrasUi
