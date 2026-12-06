#include "extras/ui/components/chat_frosted_background.h"

#include "ui/image/image_prepare.h"
#include "ui/painter.h"

#include <QtGui/QPainterPath>
#include <QtWidgets/QWidget>
#include <algorithm>
#include <cmath>
#include <utility>

namespace ExtrasUi {
namespace {

constexpr auto kDownsample = 2;
constexpr auto kBlurRadius = 2;
constexpr auto kBlurPadding = kDownsample * kBlurRadius + 10;
constexpr auto kFrameInterval = 16;
constexpr auto kDarkTintOpacity = 0.08;
constexpr auto kLightTintOpacity = 0.12;

[[nodiscard]] inline float sdRoundedBox(
		float px,
		float py,
		float bx,
		float by,
		float r) {
	const auto qx = std::fabs(px) - bx + r;
	const auto qy = std::fabs(py) - by + r;
	const auto ox = std::max(qx, 0.0f);
	const auto oy = std::max(qy, 0.0f);
	return std::hypot(ox, oy) + std::min(std::max(qx, qy), 0.0f) - r;
}

[[nodiscard]] inline QRgb sampleBilinear(
		const QImage &img,
		float x,
		float y) {
	const auto w = img.width();
	const auto h = img.height();
	if (w <= 0 || h <= 0 || img.depth() != 32) {
		return qRgb(0, 0, 0);
	}
	const auto cx = std::clamp(x, 0.0f, float(w - 1));
	const auto cy = std::clamp(y, 0.0f, float(h - 1));
	const auto ix = int(cx);
	const auto iy = int(cy);
	const auto ix1 = std::min(ix + 1, w - 1);
	const auto iy1 = std::min(iy + 1, h - 1);
	const auto fx = cx - ix;
	const auto fy = cy - iy;

	const auto *row0 = reinterpret_cast<const QRgb*>(img.constScanLine(iy));
	const auto *row1 = reinterpret_cast<const QRgb*>(img.constScanLine(iy1));
	const auto p00 = row0[ix];
	const auto p10 = row0[ix1];
	const auto p01 = row1[ix];
	const auto p11 = row1[ix1];

	const auto lerp = [](int a, int b, float t) {
		return a + (b - a) * t;
	};
	const auto r0 = lerp(qRed(p00), qRed(p10), fx);
	const auto r1 = lerp(qRed(p01), qRed(p11), fx);
	const auto g0 = lerp(qGreen(p00), qGreen(p10), fx);
	const auto g1 = lerp(qGreen(p01), qGreen(p11), fx);
	const auto b0 = lerp(qBlue(p00), qBlue(p10), fx);
	const auto b1 = lerp(qBlue(p01), qBlue(p11), fx);
	return qRgb(
		int(lerp(int(r0), int(r1), fy)),
		int(lerp(int(g0), int(g1), fy)),
		int(lerp(int(b0), int(b1), fy)));
}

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
	++tile.generation;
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

	// High-performance cached Apple Liquid Glass SDF optical refraction:
	// 1) Zero-allocation cached QImage blit when backdrop & geometry are unchanged;
	// 2) Precomputed bezel-only SDF LUT eliminates per-frame hypot/exp/pow/SDF calls during 60fps scrolling.
	const auto tileRect = QRectF(i->area);
	const auto darkTint = (tint.lightness() < 128);
	if (!i->sample.isNull() && area.width() >= 16 && area.height() >= 16) {
		const auto sw = std::max(1, (area.width() + kDownsample - 1) / kDownsample);
		const auto sh = std::max(1, (area.height() + kDownsample - 1) / kDownsample);
		const auto fullPill = (area.height() <= 72);
		const auto tintKey = tint.rgba();

		if (i->refractedGeneration != i->generation
			|| i->refractedArea != area
			|| i->refractedTint != tintKey
			|| i->refracted.size() != QSize(sw, sh)) {
			if (i->refracted.size() != QSize(sw, sh)) {
				i->refracted = QImage(sw, sh, QImage::Format_RGB32);
			}
			// Rebuild static bezel LUT only when capsule dimensions change.
			if (i->lutSize != QSize(sw, sh) || i->lutFullPill != fullPill) {
				i->lutSize = QSize(sw, sh);
				i->lutFullPill = fullPill;
				i->bezelLut.clear();
				const auto hx = sw * 0.5f;
				const auto hy = sh * 0.5f;
				const auto rad = fullPill
					? std::min(hx, hy)
					: std::min(std::min(hx, hy), 24.0f / kDownsample);
				const auto bevel = std::clamp(std::min(hx, hy) * 0.48f, 5.0f, 16.0f);
				const auto maxBend = 26.0f;
				i->bezelLut.reserve(size_t((sw + sh) * bevel));
				for (auto y = 0; y < sh; ++y) {
					const auto py = (y + 0.5f) - hy;
					for (auto x = 0; x < sw; ++x) {
						const auto px = (x + 0.5f) - hx;
						const auto d = sdRoundedBox(px, py, hx, hy, rad);
						const auto distIn = std::max(0.0f, -d);
						if (distIn >= bevel) {
							continue;
						}
						const auto eps = 0.75f;
						auto nx = sdRoundedBox(px + eps, py, hx, hy, rad)
							- sdRoundedBox(px - eps, py, hx, hy, rad);
						auto ny = sdRoundedBox(px, py + eps, hx, hy, rad)
							- sdRoundedBox(px, py - eps, hx, hy, rad);
						const auto nl = std::hypot(nx, ny);
						if (nl > 1e-4f) {
							nx /= nl;
							ny /= nl;
						}
						const auto t = std::clamp(1.0f - distIn / bevel, 0.0f, 1.0f);
						const auto bend = t * t * t * maxBend;
						const auto ringFactor = std::exp(-std::pow((distIn - 1.6f) / 1.0f, 2.0f));
						i->bezelLut.push_back(BezelEntry{
							.x = uint16_t(x),
							.y = uint16_t(y),
							.dxR = nx * bend * 1.06f,
							.dyR = ny * bend * 1.06f,
							.dxG = nx * bend,
							.dyG = ny * bend,
							.dxB = nx * bend * 0.94f,
							.dyB = ny * bend * 0.94f,
							.mixW = std::clamp(t * 1.35f, 0.0f, 1.0f),
							.darkRingDark = ringFactor * 16.0f,
							.darkRingLight = ringFactor * 12.0f,
						});
					}
				}
			}

			const auto scaleX = float(i->sample.width()) / std::max(1.0f, float(i->area.width()));
			const auto scaleY = float(i->sample.height()) / std::max(1.0f, float(i->area.height()));
			const auto offX = float(area.left() - i->area.left()) * scaleX;
			const auto offY = float(area.top() - i->area.top()) * scaleY;
			const auto hasBlur = !i->blurred.isNull()
				&& i->blurred.size() == i->sample.size();
			const auto &centerImg = hasBlur ? i->blurred : i->sample;

			// Fast flat interior pass (pure scanline copy + slight crystal lift, zero SDF math).
			const auto cw = centerImg.width();
			const auto ch = centerImg.height();
			const auto boostNum = darkTint ? 266 : 264; // ~1.04 / 1.03 fixed-point (/256)
			for (auto y = 0; y < sh; ++y) {
				auto *dst = reinterpret_cast<QRgb*>(i->refracted.scanLine(y));
				const auto sy = std::clamp(int(offY + y + 0.5f), 0, ch - 1);
				const auto *srcRow = reinterpret_cast<const QRgb*>(centerImg.constScanLine(sy));
				for (auto x = 0; x < sw; ++x) {
					const auto sx = std::clamp(int(offX + x + 0.5f), 0, cw - 1);
					const auto c = srcRow[sx];
					const auto r = std::min(255, ((qRed(c) * boostNum) >> 8) + 4);
					const auto g = std::min(255, ((qGreen(c) * boostNum) >> 8) + 4);
					const auto b = std::min(255, ((qBlue(c) * boostNum) >> 8) + 5);
					dst[x] = qRgb(r, g, b);
				}
			}

			// Bezel-only physical Snell refraction pass via precomputed LUT.
			for (const auto &e : i->bezelLut) {
				const auto sx0 = offX + e.x + 0.5f;
				const auto sy0 = offY + e.y + 0.5f;
				const auto cR = sampleBilinear(i->sample, sx0 - e.dxR, sy0 - e.dyR);
				const auto cG = sampleBilinear(i->sample, sx0 - e.dxG, sy0 - e.dyG);
				const auto cB = sampleBilinear(i->sample, sx0 - e.dxB, sy0 - e.dyB);
				const auto core = sampleBilinear(centerImg, sx0, sy0);
				const auto invW = 1.0f - e.mixW;
				const auto r = qRed(core) * invW + qRed(cR) * e.mixW;
				const auto g = qGreen(core) * invW + qGreen(cG) * e.mixW;
				const auto b = qBlue(core) * invW + qBlue(cB) * e.mixW;
				const auto darkRing = darkTint ? e.darkRingDark : e.darkRingLight;
				auto *dst = reinterpret_cast<QRgb*>(i->refracted.scanLine(e.y));
				dst[e.x] = qRgb(
					std::clamp(int(r * 1.04f + 2.0f - darkRing), 0, 255),
					std::clamp(int(g * 1.04f + 2.0f - darkRing), 0, 255),
					std::clamp(int(b * 1.05f + 3.0f - darkRing), 0, 255));
			}

			i->refractedGeneration = i->generation;
			i->refractedArea = area;
			i->refractedTint = tintKey;
		}
		p.drawImage(QRectF(area), i->refracted);
	} else {
		p.drawImage(tileRect, i->blurred);
	}

	// Ultra-light neutral veil so the glass stays crystal clear while preserving icon/text legibility.
	tint.setAlphaF(tint.alphaF() * (darkTint ? kDarkTintOpacity : kLightTintOpacity));
	p.fillRect(area, tint);
	p.restore();
}

} // namespace ExtrasUi
