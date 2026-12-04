/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uichart.h"
#include "uichartaxes.h"
#include "uichartseries.h"
#include "chartutils.h"
#include "i_jkqtchart.h"
#include "uistring.h"

#include "jkqtplotter/jkqtpbaseplotter.h"
#include "jkqtplotter/jkqtpdatastorage.h"
#include "jkqtplotter/jkqtplotter.h"


static JKQTPKeyPosition getKeyPosition( OD::Edge edge )
{
    if ( edge == OD::Edge::Bottom )
	return JKQTPKeyOutsideBottomCenter;
    if ( edge == OD::Edge::Left )
	return JKQTPKeyOutsideLeftCenter;
    if ( edge == OD::Edge::Right )
	return JKQTPKeyOutsideRightCenter;

    return JKQTPKeyOutsideTopCenter;
}


uiChart::uiChart()
    : plotAreaChanged(this)
    , needsRedraw(this)
    , datastore_(*new JKQTPDatastore)
{
}


uiChart::~uiChart()
{
    detachAllNotifiers();
    for ( auto* series : series_ )
	series->detach();

    delete msghandler_;
    if ( plotter_ )
	plotter_->useInternalDatastore();

    deepErase( axes_ );
    delete &datastore_;
}


void uiChart::attachPlotter( JKQTPlotter& plotwidget )
{
    detachPlotter();
    plotwidget_ = &plotwidget;
    plotter_ = plotwidget.getPlotter();
    JKQTPlotterUpdateGuard guard( plotwidget_ );
    plotter_->useExternalDatastore( &datastore_ );
    msghandler_ = new i_chartMsgHandler( this, plotter_ );
    for ( auto* series : series_ )
	series->attachGraph();

    applySettings();
    plotter_->zoomToFit();
}


void uiChart::detachPlotter()
{
    for ( auto* series : series_ )
	series->detachGraph();

    deleteAndNullPtr( msghandler_ );
    if ( plotter_ )
	plotter_->useInternalDatastore();

    plotter_ = nullptr;
    plotwidget_ = nullptr;
}


void uiChart::seriesDataChanged()
{
    if ( !plotter_ )
	return;

    plotter_->zoomToFit();
    plotter_->redrawPlot();
}


void uiChart::seriesStyleChanged()
{
    needsRedraw.trigger();
    if ( plotter_ )
	plotter_->redrawPlot();
}


void uiChart::applySettings()
{
    applyTitle();
    applyLegend();
    applyLegendPos();
    applyMargins();
    applyBackground();
}


void uiChart::applyTitle()
{
    if ( !plotter_ )
	return;

    BufferString label( title_ );
    if ( titlebold_ && !label.isEmpty() )
	label.set( "\\textbf{" ).add( title_ ).add( "}" );

    plotter_->setPlotLabel( QString(label.buf()) );
}


void uiChart::applyLegend()
{
    if ( !plotter_ )
	return;

    plotter_->setShowKey( legendvisible_ );
    plotter_->redrawPlot();
}


void uiChart::applyLegendPos()
{
    if ( !plotter_ )
	return;

    plotter_->setKeyPosition( getKeyPosition(legendpos_) );
    plotter_->redrawPlot();
}


void uiChart::applyMargins()
{
    if ( !plotter_ )
	return;

    plotter_->setPlotBorder( margins_.left(), margins_.right(),
			     margins_.top(), margins_.bottom() );
}


void uiChart::applyBackground()
{
    if ( !plotter_ )
	return;

    QColor qcol( Qt::transparent );
    if ( bgcolor_ != OD::Color::NoColor() )
	toQColor( qcol, bgcolor_ );

    plotter_->setExportBackgroundColor( qcol );
    plotter_->setBackgroundColor( qcol );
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
    if ( !series || series_.isPresent(series) )
	return;

    if ( series->chart_ )
	series->chart_->removeSeries( series );

    series_ += series;
    series->attachTo( this );
}


OD::Color uiChart::backgroundColor() const
{
    return bgcolor_;
}


void uiChart::displayLegend( bool yn )
{
    if ( legendvisible_ == yn )
	return;

    legendvisible_ = yn;
    applyLegend();
}


void uiChart::setLegendPos( OD::Edge edge )
{
    if ( legendpos_ == edge )
	return;

    legendpos_ = edge;
    applyLegendPos();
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
    if ( !plotter_ )
	return plotarea_;

    const float left = plotter_->getInternalPlotBorderLeft();
    const float top = plotter_->getInternalPlotBorderTop();
    return Geom::RectF( left, top, left + plotter_->getPlotWidth(),
			top + plotter_->getPlotHeight() );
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
    for ( auto* series : series_ )
	series->detach();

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
    if ( !series || !series_.isPresent(series) )
	return;

    series->detach();
    series_ -= series;
}


void uiChart::setAcceptHoverEvents( bool )
{
}


void uiChart::setBackgroundColor( const OD::Color& col )
{
    if ( bgcolor_ == col )
	return;

    bgcolor_ = col;
    applyBackground();
}


void uiChart::setPlotArea( const Geom::RectF& rect )
{
    plotarea_ = rect;
}


void uiChart::setMargins( int left, int top, int right, int bottom )
{
    const Geom::RectI margins( left, top, right, bottom );
    if ( margins == margins_ )
	return;

    margins_ = margins;
    applyMargins();
}


void uiChart::setTitle( const char* title )
{
    if ( title_ == title )
	return;

    title_ = title;
    applyTitle();
}


void uiChart::setTitle( const uiString& title )
{
    setTitle( title.getString().buf() );
}


void uiChart::setTitleBold( bool yn )
{
    if ( titlebold_ == yn )
	return;

    titlebold_ = yn;
    applyTitle();
}


BufferString uiChart::title() const
{
    return title_;
}


void uiChart::axisRangeChgCB( CallBacker* )
{
    needsRedraw.trigger();
    if ( plotter_ )
	plotter_->redrawPlot();
}
