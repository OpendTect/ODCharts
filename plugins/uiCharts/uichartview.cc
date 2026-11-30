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

#include <QMouseEvent>
#include <QPalette>
#include <QWidget>


class ODChartView : public uiObjBodyImpl<uiChartView,QWidget>
{
public:

ODChartView( uiChartView& hndle, uiParent* p, const char* nm )
    : uiObjBodyImpl<uiChartView,QWidget>(hndle,p,nm)
{
}


~ODChartView()
{
}

    Qt::MouseButton		lastmousebut_ = Qt::NoButton;
    Qt::KeyboardModifiers	lastkeymod_ = Qt::NoModifier;

protected:
    void		mouseMoveEvent(QMouseEvent*) override;
    void		mouseReleaseEvent(QMouseEvent*) override;
    void		mousePressEvent(QMouseEvent*) override;
    void		mouseDoubleClickEvent(QMouseEvent*) override;
};


void ODChartView::mouseMoveEvent( QMouseEvent* ev )
{
    lastmousebut_ = ev->button();
    lastkeymod_ = ev->modifiers();
    handle_.mouseMove.trigger( Geom::PointF(ev->pos().x(), ev->pos().y()) );
    QWidget::mouseMoveEvent( ev );
}


void ODChartView::mouseReleaseEvent( QMouseEvent* ev )
{
    lastmousebut_ = ev->button();
    lastkeymod_ = ev->modifiers();
    handle_.mouseRelease.trigger( Geom::PointF(ev->pos().x(), ev->pos().y()) );
    QWidget::mouseReleaseEvent( ev );
}


void ODChartView::mousePressEvent( QMouseEvent* ev )
{
    lastmousebut_ = ev->button();
    lastkeymod_ = ev->modifiers();
    handle_.mousePress.trigger( Geom::PointF(ev->pos().x(), ev->pos().y()) );
    QWidget::mousePressEvent( ev );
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
    delete odchartview_;
}


void uiChartView::setChart( uiChart* chart )
{
    uichart_ = chart;
}


ODChartView& uiChartView::mkbody( uiParent* p, const char* nm )
{
    odchartview_ = new ODChartView( *this, p, nm );
    return *odchartview_;
}


void uiChartView::setBackgroundColor( const OD::Color& col )
{
    QPalette pal = odchartview_->palette();
    if ( col==OD::Color::NoColor() )
	odchartview_->setAutoFillBackground( false );
    else
    {
	QColor qcol;
	toQColor( qcol, col );
	pal.setColor( QPalette::Window, qcol );
	odchartview_->setPalette( pal );
	odchartview_->setAutoFillBackground( true );
    }
}


void uiChartView::setMinimumSize( int w, int h )
{
    odchartview_->setMinimumSize( w, h );
}


void uiChartView::setZoomStyle( ZoomStyle )
{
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
