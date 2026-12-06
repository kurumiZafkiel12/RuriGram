#include "extras/ui/components/floating_surface.h"

#include "extras/features/window_material/window_material.h"
#include "extras/ui/components/floating_surface_host.h"
#include "ui/chat/chat_theme_readability.h"
#include "ui/style/style_core_palette.h"
#include "window/section_widget.h"
#include "styles/palette.h"

#include <QtCore/QEvent>
#include <QtCore/QPointer>
#include <QtCore/QTimer>
#include <QtCore/QVariant>
#include <QtGui/QLinearGradient>
#include <QtGui/QPainter>
#include <QtGui/QPainterPath>
#include <QtGui/QRegion>
#include <QtWidgets/QWidget>
#include <algorithm>
#include <utility>

namespace ExtrasUi {
namespace {

constexpr auto kHoverOpacity = 0.08;

// 话题、回复等聊天分区的卡片浮在滚动的消息上方，没有磨砂背景源时不能透出材质。
[[nodiscard]] bool insideChatSection(const QWidget *widget) {
	for (auto parent = widget; parent; parent = parent->parentWidget()) {
		if (dynamic_cast<const Window::SectionWidget*>(parent)) {
			return true;
		}
		if (parent->isWindow()) {
			break;
		}
	}
	return false;
}

[[nodiscard]] qreal shapeRadius(const FloatingSurfaceShape &shape) {
	const auto &rect = shape.rect;
	const auto halfMin = std::min(rect.width(), rect.height()) / 2.;
	// Single-row bars/pills (height <= 72) become true sleek Apple capsules instead of boxy rectangles.
	if (shape.radius >= 12 && rect.height() <= 72) {
		return halfMin;
	}
	return std::min(qreal(shape.radius), halfMin);
}

} // namespace

QColor chatSurfaceBackground() {
	return st::historyComposeAreaBg->c;
}

QColor chatSurfaceBorder() {
	return st::windowDividerFg->c;
}

QColor hoverOverlay(bool dark) {
	auto result = dark ? QColor(Qt::white) : QColor(Qt::black);
	result.setAlphaF(kHoverOpacity);
	return result;
}

QColor chatSurfaceHover() {
	return hoverOverlay(Ui::IsDarkPalette(*style::main_palette::get()));
}

void FloatingSurface::attach(QWidget *widget, FloatingSurfaceStyle style) {
	Expects(widget != nullptr);
	Expects(bool(style.background));
	if (const auto previous = dynamic_cast<FloatingSurface*>(
			widget->graphicsEffect())) {
		if (previous->_style.maskInput && !style.maskInput) {
			widget->clearMask();
		}
	}
	auto surface = new FloatingSurface(widget, std::move(style));
	widget->setAttribute(Qt::WA_OpaquePaintEvent, false);
	widget->setGraphicsEffect(surface);
	if (surface->_style.windowMaterial) {
		ExtrasFeatures::WindowMaterial::changes(widget) | rpl::skip(1) | rpl::on_next([=] {
			surface->update();
		}, surface->_lifetime);
	}
	surface->rebind();
	surface->refreshGeometry();
}

FloatingSurface *FloatingSurface::find(QWidget *widget) {
	for (auto parent = widget; parent; parent = parent->parentWidget()) {
		if (const auto surface = dynamic_cast<FloatingSurface*>(
				parent->graphicsEffect())) {
			return surface;
		}
		if (parent->isWindow()) {
			break;
		}
	}
	return nullptr;
}

FloatingSurface::FloatingSurface(QWidget *widget, FloatingSurfaceStyle style)
: _widget(widget)
, _style(std::move(style)) {
}

FloatingSurface::~FloatingSurface() {
	if (_host) {
		_host->remove(this);
	}
}

QWidget *FloatingSurface::widget() const {
	return _widget.data();
}

bool FloatingSurface::hasBackdrop() const {
	return !_host.isNull();
}

bool FloatingSurface::usesWindowMaterial() const {
	return _style.windowMaterial
		&& !hasBackdrop()
		&& ExtrasFeatures::WindowMaterial::isActive(_widget)
		&& !insideChatSection(_widget);
}

void FloatingSurface::refreshGeometry() {
	if (!_widget) {
		return;
	}
	auto shapes = _style.shapes
		? _style.shapes()
		: std::vector<FloatingSurfaceShape>{
			{ _widget->rect(), _style.radius },
		};
	std::erase_if(shapes, [](const FloatingSurfaceShape &shape) {
		return shape.rect.isEmpty();
	});
	if (_shapes == shapes) {
		return;
	}
	_shapes = std::move(shapes);
	_mask = QPixmap();
	updateInputMask();
	if (_host) {
		_host->scheduleAreas();
	}
	_widget->update();
	update();
}

void FloatingSurface::setHost(FloatingSurfaceHost *host) {
	if (_host == host) {
		return;
	}
	if (_host) {
		_host->remove(this);
	}
	_host = host;
	if (_host) {
		_host->add(this);
	}
	// 接入或离开背景源时，子控件需要重新选择透明前景或纯色回退。
	if (_widget) {
		_widget->update();
	}
	update();
}

void FloatingSurface::rebind() {
	auto ancestors = std::vector<QPointer<QWidget>>();
	for (auto ancestor = widget(); ancestor; ancestor = ancestor->parentWidget()) {
		ancestors.push_back(ancestor);
		if (std::find(_ancestors.begin(), _ancestors.end(), ancestor)
				== _ancestors.end()) {
			ancestor->installEventFilter(this);
		}
		if (ancestor->isWindow()) {
			break;
		}
	}
	for (const auto &ancestor : _ancestors) {
		if (ancestor && std::find(ancestors.begin(), ancestors.end(), ancestor)
				== ancestors.end()) {
			ancestor->removeEventFilter(this);
		}
	}
	_ancestors = std::move(ancestors);
	setHost(FloatingSurfaceHost::find(widget()));
}

QRect FloatingSurface::visibleArea(QWidget *root) const {
	if (!_widget || !_widget->isVisibleTo(root)) {
		return {};
	}
	auto area = QRect(_widget->mapTo(root, QPoint()), _widget->size());
	// SlideWrap 动画会裁剪子控件，只采样实际露出的区域。
	for (auto parent = widget(); parent;
			parent = parent->parentWidget()) {
		area = area.intersected(QRect(parent->mapTo(root, QPoint()), parent->size()));
		if (parent == root) {
			break;
		}
	}
	return area;
}

bool FloatingSurface::eventFilter(QObject *watched, QEvent *event) {
	switch (event->type()) {
	case QEvent::ParentChange:
		rebind();
		break;
	case QEvent::Resize:
		if (watched == _widget.data()) {
			refreshGeometry();
		}
		break;
	case QEvent::Move:
	case QEvent::Show:
	case QEvent::Hide:
		break;
	default:
		return QGraphicsEffect::eventFilter(watched, event);
	}
	if (_host) {
		_host->scheduleAreas();
	}
	update();
	return QGraphicsEffect::eventFilter(watched, event);
}

void FloatingSurface::updateInputMask() {
	if (!_style.maskInput || !_widget) {
		return;
	}
	auto path = QPainterPath();
	path.setFillRule(Qt::WindingFill);
	for (const auto &shape : _shapes) {
		const auto radius = shapeRadius(shape);
		path.addRoundedRect(QRectF(shape.rect), radius, radius);
	}
	const auto mask = QRegion(path.toFillPolygon().toPolygon());
	if (_widget->mask() != mask) {
		_widget->setMask(mask);
	}
}

void FloatingSurface::updateMask(QSize size, qreal ratio) {
	if (_mask.size() == size && _mask.devicePixelRatio() == ratio) {
		return;
	}
	_mask = QPixmap(size);
	_mask.setDevicePixelRatio(ratio);
	_mask.fill(Qt::transparent);
	auto painter = QPainter(&_mask);
	painter.setRenderHint(QPainter::Antialiasing);
	painter.setPen(Qt::NoPen);
	painter.setBrush(Qt::white);
	for (const auto &shape : _shapes) {
		const auto radius = shapeRadius(shape);
		painter.drawRoundedRect(QRectF(shape.rect), radius, radius);
	}
}

void FloatingSurface::draw(QPainter *p) {
	if (!_widget || _widget->size().isEmpty()) {
		return;
	}
	const auto opacity = _style.opacity
		? std::clamp(_style.opacity(), qreal(0.), qreal(1.))
		: qreal(1.);
	if (!opacity) {
		return;
	}
	auto offset = QPoint();
	const auto source = sourcePixmap(Qt::LogicalCoordinates, &offset, NoPad);
	// 带遮罩时 QWidget::render 把遮罩外接矩形左上角画在取图原点，需移回控件坐标。
	if (const auto mask = _widget->mask(); !mask.isEmpty()) {
		offset += (mask & _widget->rect()).boundingRect().topLeft();
	}
	const auto ratio = source.isNull()
		? _widget->devicePixelRatioF()
		: source.devicePixelRatio();
	auto result = QPixmap(_widget->size() * ratio);
	result.setDevicePixelRatio(ratio);
	result.fill(Qt::transparent);
	updateMask(result.size(), ratio);
	{
		auto painter = QPainter(&result);
		const auto windowMaterial = usesWindowMaterial();
		const auto tint = windowMaterial
			? ExtrasFeatures::WindowMaterial::cardColor(_widget, _style.background())
			: _style.background();
		painter.fillRect(_widget->rect(), tint);
		if (_host) {
			_host->paint(painter, this, tint);
		}
		painter.drawPixmap(offset, source);
		painter.setCompositionMode(QPainter::CompositionMode_DestinationIn);
		painter.drawPixmap(0, 0, _mask);
		// True Apple Liquid Glass crystal finish: zero milky washout, iOS 27 dark inner hairline,
		// and 142-degree directional Fresnel specular rim.
		{
			const auto dark = Ui::IsDarkPalette(*style::main_palette::get());
			painter.setCompositionMode(QPainter::CompositionMode_SourceOver);
			painter.setRenderHint(QPainter::Antialiasing);
			for (const auto &shape : _shapes) {
				const auto fullRect = QRectF(shape.rect);
				if (fullRect.width() < 4. || fullRect.height() < 4.) {
					continue;
				}
				const auto baseRadius = shapeRadius(shape);

				// 1. Ultra-restrained top specular edge whisper (never clouds or washes out the center).
				auto sheen = QLinearGradient(fullRect.topLeft(), fullRect.bottomLeft());
				if (dark) {
					sheen.setColorAt(0.0, QColor(255, 255, 255, 12));
					sheen.setColorAt(0.20, QColor(255, 255, 255, 0));
					sheen.setColorAt(0.86, QColor(255, 255, 255, 0));
					sheen.setColorAt(1.0, QColor(255, 255, 255, 6));
				} else {
					sheen.setColorAt(0.0, QColor(255, 255, 255, 28));
					sheen.setColorAt(0.20, QColor(255, 255, 255, 0));
					sheen.setColorAt(0.86, QColor(255, 255, 255, 0));
					sheen.setColorAt(1.0, QColor(255, 255, 255, 12));
				}
				painter.setPen(Qt::NoPen);
				painter.setBrush(sheen);
				painter.drawRoundedRect(fullRect, baseRadius, baseRadius);

				// 2. iOS 27 crisp dark inner depth ring just inside the bevel.
				const auto darkRimRect = fullRect.adjusted(2.0, 2.0, -2.0, -2.0);
				const auto darkRimRadius = std::max(0., baseRadius - 2.0);
				painter.setBrush(Qt::NoBrush);
				painter.setPen(QPen(QColor(0, 0, 0, dark ? 72 : 34), 1.0));
				painter.drawRoundedRect(darkRimRect, darkRimRadius, darkRimRadius);

				// 3. Continuous Apple Liquid Glass 1.5px Fresnel rim (clearly visible all around, peaking brightly at top-left & bottom-right).
				const auto rimWidth = qreal(1.5);
				const auto half = rimWidth / 2.;
				const auto rimRect = fullRect.adjusted(half, half, -half, -half);
				const auto rimRadius = std::max(0., baseRadius - half);
				auto rimGrad = QLinearGradient(rimRect.topLeft(), rimRect.bottomRight());
				if (dark) {
					rimGrad.setColorAt(0.0, QColor(255, 255, 255, 235));
					rimGrad.setColorAt(0.24, QColor(255, 255, 255, 130));
					rimGrad.setColorAt(0.50, QColor(255, 255, 255, 88));
					rimGrad.setColorAt(0.76, QColor(255, 255, 255, 125));
					rimGrad.setColorAt(1.0, QColor(255, 255, 255, 205));
				} else {
					rimGrad.setColorAt(0.0, QColor(255, 255, 255, 250));
					rimGrad.setColorAt(0.24, QColor(255, 255, 255, 165));
					rimGrad.setColorAt(0.50, QColor(255, 255, 255, 115));
					rimGrad.setColorAt(0.76, QColor(255, 255, 255, 155));
					rimGrad.setColorAt(1.0, QColor(255, 255, 255, 225));
				}
				painter.setPen(QPen(QBrush(rimGrad), rimWidth));
				painter.drawRoundedRect(rimRect, rimRadius, rimRadius);
			}
		}
	}
	p->save();
	p->setOpacity(p->opacity() * opacity);
	p->drawPixmap(0, 0, result);
	p->restore();
}

} // namespace ExtrasUi
