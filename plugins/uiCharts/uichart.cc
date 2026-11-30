/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uichart.h"
#include "uichartaxes.h"
#include "uichartseries.h"
#include "uistring.h"


uiChart::uiChart()
    : plotAreaChanged(this)
    , needsRedraw(this)
{
}


uiChart::~uiChart()
{
    deepErase( axes_ );
    detachAllNotifiers();
}


void uiChart::addAxis( uiChartAxis* axis, OD::Edge edge )
{
    if ( !axis )
	return;

    const bool isvertical = edge==OD::Edge::Left || edge==OD::Edge::Right;
    axis->setOrientation( isvertical ? OD::Vertical : OD::Horizontal );
    axes_ += axis;
    mAttachCB( axis->rangeChanged, uiChart::axisRangeChgCB );
}


void uiChart::addSeries( uiChartSeries* series )
{
    if ( series )
	series_.addIfNew( series );
}


OD::Color uiChart::backgroundColor() const
{
    return bgcolor_;
}


void uiChart::displayLegend( bool yn )
{
    legendvisible_ = yn;
}


void uiChart::setLegendPos( OD::Edge edge )
{
    legendpos_ = edge;
}


Geom::RectI uiChart::margins() const
{
    return margins_;
}


Geom::PointF uiChart::mapToPosition( const Geom::PointF& value,
				     uiChartSeries* )
{
    return value;
}


Geom::PointF uiChart::mapToValue( const Geom::PointF& pos, uiChartSeries* )
{
    return pos;
}


int uiChart::numAxes( OD::Orientation orient ) const
{
    int nraxes = 0;
    for ( const auto* axis : axes_ )
    {
	if ( axis->orientation()==orient )
	    nraxes++;
    }

    return nraxes;
}


Geom::RectF uiChart::plotArea() const
{
    return plotarea_;
}


uiChartAxis* uiChart::getAxis( OD::Orientation orient, int idx )
{
    int iax = 0;
    for ( auto* axis : axes_ )
    {
	if ( axis->orientation()==orient )
	{
	    if ( iax==idx )
		return axis;

	    iax++;
	}
    }

    return nullptr;
}


void uiChart::removeAllAxes( OD::Orientation, uiChartSeries* )
{
}


void uiChart::removeAllSeries()
{
    series_.erase();
}


void uiChart::removeAxis( uiChartAxis* axis )
{
    if ( !axis )
	return;

    mDetachCB( axis->rangeChanged, uiChart::axisRangeChgCB );
}


void uiChart::removeSeries( uiChartSeries* series )
{
    if ( series )
	series_ -= series;
}


void uiChart::setAcceptHoverEvents( bool )
{
}


void uiChart::setBackgroundColor( const OD::Color& col )
{
    bgcolor_ = col;
}


void uiChart::setPlotArea( const Geom::RectF& rect )
{
    plotarea_ = rect;
}


void uiChart::setMargins( int left, int top, int right, int bottom )
{
    margins_ = Geom::RectI( left, top, right, bottom );
}


void uiChart::setTitle( const char* title )
{
    title_ = title;
}


void uiChart::setTitle( const uiString& title )
{
    title_ = title.getString();
}


void uiChart::setTitleBold( bool yn )
{
    titlebold_ = yn;
}


BufferString uiChart::title() const
{
    return title_;
}


void uiChart::axisRangeChgCB( CallBacker* )
{
    needsRedraw.trigger();
}
