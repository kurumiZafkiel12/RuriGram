#pragma once

#include "base/basic_types.h"

#include <QtCore/QObject>
#include <QtCore/QRect>
#include <QtCore/QTimer>
#include <QtGui/QColor>
#include <QtGui/QImage>
#include <vector>

class Painter;
class QPainter;
class QWidget;

namespace ExtrasUi {

class ChatFrostedBackground final : public QObject {
public:
	using Capture = Fn<bool(Painter &, QRect)>;

	ChatFrostedBackground(QWidget *root, Capture capture, Fn<void()> changed);
	void setAreas(std::vector<QRect> areas);
	void invalidate(QRect area = {});
	void clear();
	// 绘制前同步刷新对应区域，模糊层与本帧内容一致。
	void paint(QPainter &p, QRect area, QColor tint);

private:
	struct BezelEntry {
		uint16_t x = 0;
		uint16_t y = 0;
		float dxR = 0.0f;
		float dyR = 0.0f;
		float dxG = 0.0f;
		float dyG = 0.0f;
		float dxB = 0.0f;
		float dyB = 0.0f;
		float mixW = 0.0f;
		float darkRingDark = 0.0f;
		float darkRingLight = 0.0f;
	};

	struct Tile {
		QRect area;
		QImage sample;
		QImage blurred;
		QImage refracted;
		QRect refractedArea;
		QRgb refractedTint = 0;
		uint64_t generation = 0;
		uint64_t refractedGeneration = 0;
		QSize lutSize;
		bool lutFullPill = true;
		std::vector<BezelEntry> bezelLut;
		bool dirty = true;
	};

	void refresh();
	[[nodiscard]] bool refreshTile(Tile &tile);

	QWidget *const _root;
	Capture _capture;
	Fn<void()> _changed;
	QTimer _timer;
	std::vector<Tile> _tiles;
};

} // namespace ExtrasUi
