/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uichartlabel.h"
#include "uichart.h"
#include "uichartseries.h"
#include "chartutils.h"
#include "uistring.h"

#include "jkqtmathtext/jkqtmathtext.h"
#include "jkqtplotter/jkqtpbaseplotter.h"
#include "jkqtplotter/graphs/jkqtpgeoannotations.h"

#include <QApplication>


//! Draws the label text in the axes of its series. Without an axis, the
//! anchor is a fraction of the plot (0 = left or bottom, 1 = right or top).

class ODChartLabelGraph : public JKQTPGeoText
{
public:

ODChartLabelGraph( JKQTBasePlotter* plt, const uiChartSeries* series )
    : JKQTPGeoText(plt,0.,0.,QString())
    , series_(series)
{
    setTextFontSize( QApplication::font().pointSizeF() );
}


void setAnchor( const QPointF& anchor, const Alignment& align )
{
    anchor_ = anchor;
    align_ = align;
}


void setClipped( bool yn )
{
    clipped_ = yn;
}


void draw( JKQTPEnhancedPainter& painter ) override
{
    const int xref = series_ ? series_->axisRef( OD::Horizontal ) : -1;
    const int yref = series_ ? series_->axisRef( OD::Vertical ) : -1;
    setXAxis( sCast(JKQTPCoordinateAxisRef,mMAX(xref,0)) );
    setYAxis( sCast(JKQTPCoordinateAxisRef,mMAX(yref,0)) );
    const JKQTPCoordinateAxis* xaxis = getXAxis();
    const JKQTPCoordinateAxis* yaxis = getYAxis();
    const double leftpx = parent->getInternalPlotBorderLeft();
    const double bottompx = parent->getInternalPlotBorderTop() +
			    parent->getPlotHeight();
    double xpx = xref < 0 ? leftpx + anchor_.x()*parent->getPlotWidth()
			  : xaxis->x2p( anchor_.x() );
    double ypx = yref < 0 ? bottompx - anchor_.y()*parent->getPlotHeight()
			  : yaxis->x2p( anchor_.y() );

    JKQTMathText* mathtext = parent->getMathText();
    mathtext->setFontSpecial( getTextFontName() );
    mathtext->setFontSize( getTextFontSize()*parent->getFontSizeMultiplier() );
    mathtext->parse( "\\;" + getText() );
    double width, ascent, descent, strikeoutpos;
    mathtext->getSizeDetail( painter, width, ascent, descent, strikeoutpos );
    if ( align_.hPos() == Alignment::HCenter )
	xpx -= width / 2.;
    else if ( align_.hPos() == Alignment::Right )
	xpx -= width;

    if ( align_.vPos() == Alignment::Top )
	ypx += ascent;
    else if ( align_.vPos() == Alignment::VCenter )
	ypx += (ascent-descent) / 2.;
    else
	ypx -= descent;

    setP( QPointF(xaxis->p2x(xpx),yaxis->p2x(ypx)) );
    painter.save();
    if ( !clipped_ )
	painter.setClipping( false );

    JKQTPGeoText::draw( painter );
    painter.restore();
}

protected:

    const uiChartSeries*	series_;
    QPointF			anchor_;
    Alignment			align_ = mAlignment(Left,Bottom);
    bool			clipped_ = true;
};


//! Keeps the label text in the chart, like a series

class ODChartLabel : public uiChartSeries
{
public:

ODChartLabel( const uiChartSeries* series )
    : series_(series)
{
}


~ODChartLabel()
{
    detachAllNotifiers();
    if ( chart_ )
	chart_->removeSeries( this );

    delete graph_;
}


void initCallBacks() override
{
}


void setText( const uiString& uistr )
{
    const QString text = toJKQTText( uistr.getString().buf() );
    if ( text == text_ )
	return;

    text_ = text;
    requestRedraw();
    if ( graph_ )
	graph_->setText( text_ );
}


void setAnchor( const Geom::PointF& pos, const Alignment& align )
{
    const QPointF anchor( pos.x_, pos.y_ );
    if ( anchor == anchor_ && align.uiValue() == align_.uiValue() )
	return;

    anchor_ = anchor;
    align_ = align;
    requestRedraw();
    if ( graph_ )
	graph_->setAnchor( anchor_, align_ );
}


void setTextColor( const OD::Color& col )
{
    QColor qcol;
    toQColor( qcol, col );
    if ( qcol == color_ )
	return;

    color_ = qcol;
    applyStyle();
}


void setClipped( bool yn )
{
    if ( clipped_ == yn )
	return;

    clipped_ = yn;
    requestRedraw();
    if ( graph_ )
	graph_->setClipped( clipped_ );
}


void redraw()
{
    requestRedraw();
}

protected:

void applyStyle() override
{
    if ( !graph_ )
	return;

    requestRedraw();
    graph_->setTextColor( color_ );
}


JKQTPPlotElement* graph() override
{
    return graph_;
}


void attachGraph() override
{
    JKQTBasePlotter* plt = plotter();
    if ( !graph_ && plt )
    {
	graph_ = new ODChartLabelGraph( plt, series_ );
	graph_->setText( text_ );
	graph_->setAnchor( anchor_, align_ );
	graph_->setClipped( clipped_ );
	applyStyle();
    }

    uiChartSeries::attachGraph();
}

    const uiChartSeries*	series_;
    ODChartLabelGraph*		graph_ = nullptr;
				//<! Needs the plotter, made at the first attach
    QString			text_;
    QColor			color_ = Qt::black;
    QPointF			anchor_;
    Alignment			align_ = mAlignment(Left,Bottom);
    bool			clipped_ = true;
};


uiChartLabel::uiChartLabel( uiChart* chart, const uiString& uistr,
			    uiChartSeries* series )
    : odlabel_(new ODChartLabel(series))
{
    setText( uistr );
    if ( chart )
	chart->addSeries( odlabel_ );
}


uiChartLabel::~uiChartLabel()
{
    detachAllNotifiers();
    delete odlabel_;
}


void uiChartLabel::show( bool yn )
{
    odlabel_->setVisible( yn );
}


void uiChartLabel::setText( const uiString& uistr )
{
    odlabel_->setText( uistr );
}


void uiChartLabel::setTextColor( const OD::Color& col )
{
    odlabel_->setTextColor( col );
}


void uiChartLabel::setAnchor( Geom::PointF pos, Alignment all )
{
    odlabel_->setAnchor( pos, all );
}


void uiChartLabel::setClipped( bool yn )
{
    odlabel_->setClipped( yn );
}


void uiChartLabel::updateCB( CallBacker* )
{
    odlabel_->redraw();
}
