#include "extras/ui/components/avatar_corners_preview.h"

#include "apiwrap.h"
#include "data/data_peer.h"
#include "data/data_peer_id.h"
#include "data/data_session.h"
#include "data/data_user.h"
#include "main/main_session.h"
#include "styles/style_extras_icons.h"
#include "styles/style_dialogs.h"
#include "styles/style_settings.h"
#include "ui/empty_userpic.h"
#include "ui/painter.h"
#include "ui/userpic_view.h"
#include "ui/effects/ripple_animation.h"
#include "window/window_session_controller.h"
#include "window/window_session_controller_link_info.h"

AvatarCornersPreview::AvatarCornersPreview(
	QWidget *parent,
	not_null<Window::SessionController*> controller)
: RpWidget(parent)
, _controller(controller)
, _emptyUserpic(
	Ui::EmptyUserpic::UserpicColor(
		Data::DecideColorIndex(
			peerFromChannel(ChannelId(2331068091)))),
	u"RuriGram"_q) {
	setObjectName(u"extras/avatarCornersPreview"_q);
	const auto &row = st::defaultDialogRow;
	setFixedHeight(row.height);
	resolveChannel();
}

void AvatarCornersPreview::paintEvent(QPaintEvent *e) {
	auto p = Painter(this);

	const auto &row = st::defaultDialogRow;
	const auto photoSize = row.photoSize;
	const auto xShift = st::settingsButtonNoIcon.padding.left()
		- row.padding.left();
	const auto userpicX = row.padding.left() + xShift;
	const auto userpicY = (height() - photoSize) / 2;

	if (_ripple) {
		_ripple->paint(p, 0, 0, width());
		if (_ripple->empty()) {
			_ripple.reset();
		}
	}

	if (_peer) {
		_peer->paintUserpicLeft(
			p, _userpicView, userpicX, userpicY, width(), photoSize);
	} else {
		_emptyUserpic.paintCircle(p, userpicX, userpicY, width(), photoSize);
	}

	const auto nameText = u"RuriGram"_q;
	p.setPen(st::dialogsNameFg);
	p.setFont(st::semiboldFont);
	p.drawText(row.nameLeft + xShift, row.nameTop + st::semiboldFont->ascent, nameText);

	const auto nameWidth = st::semiboldFont->width(nameText);
	const auto &badge = st::dialogsExteraOfficialIcon.icon;
	badge.paint(p, row.nameLeft + xShift + nameWidth, row.nameTop, width());

	p.setPen(st::dialogsTextFg);
	p.setFont(st::dialogsTextFont);
	p.drawText(row.textLeft + xShift, row.textTop + st::dialogsTextFont->ascent, u"Better late than never"_q);
}

void AvatarCornersPreview::mousePressEvent(QMouseEvent *e) {
	if (e->button() != Qt::LeftButton) {
		return;
	}
	if (!_ripple) {
		auto mask = Ui::RippleAnimation::RectMask(size());
		_ripple = std::make_unique<Ui::RippleAnimation>(
			st::defaultRippleAnimation,
			std::move(mask),
			[=] { update(); });
	}
	_ripple->add(e->pos());
}

void AvatarCornersPreview::mouseReleaseEvent(QMouseEvent *e) {
	if (_ripple) {
		_ripple->lastStop();
	}
}

void AvatarCornersPreview::resolveChannel() {
	const auto session = &_controller->session();
	_peer = session->user().get();
	if (_peer) {
		_peer->loadUserpic();
		subscribeToUpdates();
	}
}

void AvatarCornersPreview::subscribeToUpdates() {
	if (!_peer) return;
	_peer->session().downloaderTaskFinished(
	) | rpl::on_next([=] {
		update();
	}, lifetime());
}
