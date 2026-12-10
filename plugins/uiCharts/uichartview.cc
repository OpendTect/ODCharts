/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uichartview.h"
#include "uichart.h"
#include "uiobjbodyimpl.h"
#include "chartutils.h"

#include "jkqtplotter/jkqtplotter.h"

#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>


class ODChartView : public uiObjBodyImpl<uiChartView,JKQTPlotter>
{
public:

ODChartView( uiChartView& hndle, uiParent* p, const char* nm )
    : uiObjBodyImpl<uiChartView,JKQTPlotter>(hndle,p,nm)
{
    setToolbarEnabled( false );
    setMousePositionShown( false );
    setContextMenuMode( jkqtpcmmNoContextMenu );
    clearAllRegisteredMouseDragActions();
    clearAllMouseWheelActions();
    registerMouseDragAction( Qt::MiddleButton, Qt::NoModifier,
			     jkqtpmdaPanPlotOnMove );
    setMouseMoveActionAsToolTip( true );
}


~ODChartView()
{
}


    Qt::MouseButton		lastmousebut_ = Qt::NoButton;
    Qt::KeyboardModifiers	lastkeymod_ = Qt::NoModifier;
    int				framewidth_ = 0;
    QColor			framecolor_;

protected:
    void		paintEvent(QPaintEvent*) override;
    void		mouseMoveEvent(QMouseEvent*) override;
    void		mouseReleaseEvent(QMouseEvent*) override;
    void		mousePressEvent(QMouseEvent*) override;
    void		mouseDoubleClickEvent(QMouseEvent*) override;
};


void ODChartView::paintEvent( QPaintEvent* ev )
{
    JKQTPlotter::paintEvent( ev );
    if ( framewidth_ < 1 )
	return;

    const QColor col = framecolor_.alpha()>0 ? framecolor_
				: palette().color( QPalette::Window );
    QPainterPath outer;
    outer.addRect( rect() );
    QPainterPath inner;
    const int fw = framewidth_;
    const QRectF innerrect = QRectF( rect() ).adjusted( fw, fw, -fw, -fw );
    inner.addRoundedRect( innerrect, fw, fw );
    QPainter painter( this );
    painter.setRenderHint( QPainter::Antialiasing );
    painter.fillPath( outer.subtracted(inner), col );
}


void ODChartView::mouseMoveEvent( QMouseEvent* ev )
{
    lastmousebut_ = ev->button();
    lastkeymod_ = ev->modifiers();
    handle_.mouseMove.trigger( Geom::PointF(ev->pos().x(), ev->pos().y()) );
    JKQTPlotter::mouseMoveEvent( ev );
}


void ODChartView::mouseReleaseEvent( QMouseEvent* ev )
{
    lastmousebut_ = ev->button();
    lastkeymod_ = ev->modifiers();
    handle_.mouseRelease.trigger( Geom::PointF(ev->pos().x(), ev->pos().y()) );
    if ( ev->button() == Qt::RightButton &&
	 handle_.zoomStyle() != uiChartView::NoZoom )
	zoomOut();

    JKQTPlotter::mouseReleaseEvent( ev );
}


void ODChartView::mousePressEvent( QMouseEvent* ev )
{
    lastmousebut_ = ev->button();
    lastkeymod_ = ev->modifiers();
    handle_.mousePress.trigger( Geom::PointF(ev->pos().x(), ev->pos().y()) );
    JKQTPlotter::mousePressEvent( ev );
}


void ODChartView::mouseDoubleClickEvent( QMouseEvent* ev )
{
    lastmousebut_ = ev->button();
    lastkeymod_ = ev->modifiers();
    handle_.doubleClick.trigger();
}


// uiChartView
uiChartView::uiChartView( uiParent* p, const char* nm )
    : uiObject(p,nm,mkbody(p,nm))
    , doubleClick(this)
    , mouseMove(this)
    , mousePress(this)
    , mouseRelease(this)
{
}


uiChartView::~uiChartView()
{
    if ( uichart_ )
	uichart_->detachPlotter();

    delete odchartview_;
}


void uiChartView::setChart( uiChart* chart )
{
    if ( uichart_ )
	uichart_->detachPlotter();

    uichart_ = chart;
    if ( uichart_ )
    {
	uichart_->framewidth_ = framewidth_;
	uichart_->attachPlotter( *odchartview_ );
    }

    applyZoomStyle();
}


ODChartView& uiChartView::mkbody( uiParent* p, const char* nm )
{
    odchartview_ = new ODChartView( *this, p, nm );
    return *odchartview_;
}


void uiChartView::setBackgroundColor( const OD::Color& col )
{
    QColor qcol( Qt::transparent );
    if ( col != OD::Color::NoColor() )
	toQColor( qcol, col );

    if ( framewidth_ > 0 )
    {
	odchartview_->framecolor_ = qcol;
	odchartview_->update();
    }
    else
	odchartview_->getPlotter()->setBackgroundColor( qcol );
}


void uiChartView::setFrameWidth( int width )
{
    if ( framewidth_ == width )
	return;

    framewidth_ = width;
    odchartview_->framewidth_ = width;
    if ( uichart_ )
    {
	uichart_->framewidth_ = width;
	uichart_->applyMargins();
    }

    odchartview_->update();
}


void uiChartView::setMinimumSize( int w, int h )
{
    odchartview_->setMinimumSize( w, h );
}


void uiChartView::setZoomStyle( ZoomStyle style )
{
    if ( zoomstyle_ == style )
	return;

    zoomstyle_ = style;
    applyZoomStyle();
}


uiChartView::ZoomStyle uiChartView::zoomStyle() const
{
    return zoomstyle_;
}


void uiChartView::applyZoomStyle()
{
    if ( zoomstyle_ == NoZoom )
	odchartview_->deregisterMouseDragAction( Qt::LeftButton,
						 Qt::NoModifier );
    else
	odchartview_->registerMouseDragAction( Qt::LeftButton, Qt::NoModifier,
					       jkqtpmdaZoomByRectangle );

    if ( uichart_ )
	uichart_->setRangeFixed( zoomstyle_ == VerticalZoom,
				 zoomstyle_ == HorizontalZoom );
}


OD::ButtonState uiChartView::mouseButton() const
{
    if ( odchartview_->lastmousebut_ & OD::LeftButton ||
	 odchartview_->lastmousebut_ & OD::MidButton ||
	 odchartview_->lastmousebut_ & OD::RightButton )
	return (OD::ButtonState) odchartview_->lastmousebut_;

    return OD::NoButton;
}


OD::ButtonState uiChartView::keyModifier() const
{
    if ( odchartview_->lastkeymod_ == Qt::ShiftModifier )
	return OD::ShiftButton;
    if ( odchartview_->lastkeymod_ == Qt::ControlModifier )
	return OD::ControlButton;
    if ( odchartview_->lastkeymod_ == Qt::MetaModifier )
	return OD::MetaButton;
    if ( odchartview_->lastkeymod_ == Qt::AltModifier )
	return OD::AltButton;
    if ( odchartview_->lastkeymod_ == Qt::KeypadModifier )
	return OD::Keypad;

    return OD::NoButton;
}
