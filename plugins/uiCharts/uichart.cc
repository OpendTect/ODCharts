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
#include "timer.h"
#include "uistring.h"

#include "jkqtplotter/jkqtpbaseplotter.h"
#include "jkqtplotter/jkqtpcoordinateaxes.h"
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


static void hideAxis( JKQTPCoordinateAxis& jkaxis )
{
    jkaxis.setDrawMode0( JKQTPCADMnone );
    jkaxis.setDrawMode1( JKQTPCADMnone );
    jkaxis.setDrawMode2( JKQTPCADMnone );
    jkaxis.setDrawGrid( false );
    jkaxis.setDrawMinorGrid( false );
}


//! JKQtPlotter leaves no room for the tick label at the end of an axis,
//! which is centred on the end of the axis

static int getTickLabelOverhang( const JKQTPlotter& plotwidget )
{
    const JKQTBasePlotter* plotter = plotwidget.getConstplotter();
    const double fontsize = plotter->getXAxis()->getTickLabelFontSize() *
			    plotter->getFontSizeMultiplier();
    return mNINT32( plotter->pt2px(fontsize,plotwidget.logicalDpiX()) );
}


uiChart::uiChart()
    : plotAreaChanged(this)
    , needsRedraw(this)
    , datastore_(*new JKQTPDatastore)
    , redrawtimer_(*new Timer("Chart redraw"))
{
    mAttachCB( redrawtimer_.tick, uiChart::redrawTimerCB );
}


uiChart::~uiChart()
{
    detachAllNotifiers();
    redrawtimer_.stop();
    const ObjectSet<uiChartSeries> allseries( series_ );
    for ( auto* series : allseries )
	series->detach();

    for ( auto* axis : axes_ )
    {
	axis->detach();
	axis->chart_ = nullptr;
    }

    delete msghandler_;
    if ( plotter_ )
	plotter_->useInternalDatastore();

    if ( plotwidget_ && redrawpending_ )
	plotwidget_->setPlotUpdateEnabled( true );

    deepErase( axes_ );
    delete &redrawtimer_;
    delete &datastore_;
}


void uiChart::attachPlotter( JKQTPlotter& plotwidget )
{
    detachPlotter();
    plotwidget_ = &plotwidget;
    plotter_ = plotwidget.getPlotter();
    requestRedraw();
    plotter_->useExternalDatastore( &datastore_ );
    msghandler_ = new i_chartMsgHandler( this, plotter_ );
    hideAxis( *plotter_->getXAxis() );
    hideAxis( *plotter_->getYAxis() );
    for ( auto* axis : axes_ )
	attachAxisToPlotter( *axis );

    for ( auto* series : series_ )
	series->attachGraph();

    applySettings();
    if ( axes_.isEmpty() )
	plotter_->zoomToFit();
}


void uiChart::detachPlotter()
{
    for ( auto* series : series_ )
	series->detachGraph();

    for ( auto* axis : axes_ )
	axis->detach();

    deleteAndNullPtr( msghandler_ );
    if ( plotter_ )
	plotter_->useInternalDatastore();

    redrawtimer_.stop();
    if ( plotwidget_ && redrawpending_ )
	plotwidget_->setPlotUpdateEnabled( true );

    redrawpending_ = false;
    plotter_ = nullptr;
    plotwidget_ = nullptr;
}


void uiChart::requestRedraw()
{
    if ( !plotwidget_ || redrawpending_ )
	return;

    redrawpending_ = true;
    plotwidget_->setPlotUpdateEnabled( false );
    redrawtimer_.start( 0, true );
}


void uiChart::redrawTimerCB( CallBacker* )
{
    redrawpending_ = false;
    if ( !plotwidget_ )
	return;

    plotwidget_->setPlotUpdateEnabled( true );
    plotwidget_->redrawPlot();
}


void uiChart::attachAxisToPlotter( uiChartAxis& axis )
{
    if ( !plotter_ )
	return;

    const bool ishor = axis.orientation() == OD::Horizontal;
    int ref = JKQTPPrimaryAxis;
    while ( isAxisRefUsed(axis.orientation(),ref) )
	ref++;

    JKQTPCoordinateAxisRef axisref = sCast(JKQTPCoordinateAxisRef,ref);
    const bool isprimary = axisref == JKQTPPrimaryAxis;
    JKQTPCoordinateAxis* jkaxis = nullptr;
    if ( ishor )
    {
	if ( !isprimary && !plotter_->hasXAxis(axisref) )
	{
	    auto* newaxis = new JKQTPHorizontalAxis( plotter_ );
	    axisref = plotter_->addSecondaryXAxis( newaxis );
	}

	jkaxis = plotter_->getXAxis( axisref );
    }
    else
    {
	if ( !isprimary && !plotter_->hasYAxis(axisref) )
	{
	    auto* newaxis = new JKQTPVerticalAxis( plotter_ );
	    axisref = plotter_->addSecondaryYAxis( newaxis );
	}

	jkaxis = plotter_->getYAxis( axisref );
    }

    ref = sCast(int,axisref);

    if ( jkaxis )
	axis.attachTo( *this, *jkaxis, ref );
}


bool uiChart::isAxisRefUsed( OD::Orientation orient, int ref ) const
{
    for ( const auto* axis : axes_ )
    {
	if ( axis->orientation()==orient && axis->axisref_==ref )
	    return true;
    }

    return false;
}


void uiChart::getJKAxes( const uiChartSeries* series,
			 JKQTPCoordinateAxis*& xaxis,
			 JKQTPCoordinateAxis*& yaxis ) const
{
    xaxis = plotter_ ? plotter_->getXAxis() : nullptr;
    yaxis = plotter_ ? plotter_->getYAxis() : nullptr;
    if ( !series )
	return;

    for ( const auto* axis : series->axes_ )
    {
	if ( !axis->jkaxis_ )
	    continue;

	if ( axis->orientation() == OD::Horizontal )
	    xaxis = axis->jkaxis_;
	else
	    yaxis = axis->jkaxis_;
    }
}


void uiChart::seriesDataChanged()
{
    if ( !plotter_ )
	return;

    requestRedraw();
    if ( axes_.isEmpty() )
	plotter_->zoomToFit();
}


void uiChart::seriesStyleChanged()
{
    needsRedraw.trigger();
    requestRedraw();
}


void uiChart::applySettings()
{
    applyTitle();
    applyLegend();
    applyLegendPos();
    applyMargins();
    applyBackground();
    applyEqualAspect();
}


void uiChart::applyTitle()
{
    if ( !plotter_ )
	return;

    requestRedraw();
    BufferString label( title_ );
    if ( titlebold_ && !label.isEmpty() )
	label.set( "\\textbf{" ).add( title_ ).add( "}" );

    plotter_->setPlotLabel( QString(label.buf()) );
    if ( !mIsUdf(titlefontsize_) )
    {
	plotter_->setPlotLabelFontSize( titlefontsize_ );
	plotter_->setPlotLabelOffset( titlefontsize_ );
    }
}


void uiChart::applyLegend()
{
    if ( !plotter_ )
	return;

    requestRedraw();
    plotter_->setShowKey( legendvisible_ );
}


void uiChart::applyLegendPos()
{
    if ( !plotter_ )
	return;

    requestRedraw();
    plotter_->setKeyPosition( getKeyPosition(legendpos_) );
}


void uiChart::applyMargins()
{
    if ( !plotter_ )
	return;

    requestRedraw();
    const int overhang = getTickLabelOverhang( *plotwidget_ );
    plotter_->setPlotBorder( margins_.left() + framewidth_,
			     margins_.right() + overhang + framewidth_,
			     margins_.top() + overhang/2 + framewidth_,
			     margins_.bottom() + overhang/2 + framewidth_ );
}


void uiChart::applyBackground()
{
    if ( !plotter_ )
	return;

    QColor qcol( Qt::transparent );
    if ( bgcolor_ != OD::Color::NoColor() )
	toQColor( qcol, bgcolor_ );

    requestRedraw();
    plotter_->setExportBackgroundColor( qcol );
    plotter_->setBackgroundColor( qcol );
    plotter_->setPlotBackgroundColor( qcol );
}


void uiChart::applyEqualAspect()
{
    if ( !plotter_ )
	return;

    requestRedraw();
    plotter_->setMaintainAspectRatio( equalaspect_ );
    plotter_->setAspectRatio( aspectratio_ );
    plotter_->setMaintainAxisAspectRatio( equalaspect_ );
    plotter_->setAxisAspectRatio( aspectratio_ );
}


void uiChart::addAxis( uiChartAxis* axis, OD::Edge edge )
{
    if ( !axis || axes_.isPresent(axis) )
	return;

    requestRedraw();
    axis->setEdge( edge );
    axis->chart_ = this;
    axes_ += axis;
    mAttachCB( axis->rangeChanged, uiChart::axisRangeChgCB );
    attachAxisToPlotter( *axis );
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
				     uiChartSeries* series )
{
    JKQTPCoordinateAxis* xaxis = nullptr;
    JKQTPCoordinateAxis* yaxis = nullptr;
    getJKAxes( series, xaxis, yaxis );
    if ( !xaxis || !yaxis )
	return value;

    return Geom::PointF( xaxis->x2p(value.x_), yaxis->x2p(value.y_) );
}


Geom::PointF uiChart::mapToValue( const Geom::PointF& pos,
				  uiChartSeries* series )
{
    JKQTPCoordinateAxis* xaxis = nullptr;
    JKQTPCoordinateAxis* yaxis = nullptr;
    getJKAxes( series, xaxis, yaxis );
    if ( !xaxis || !yaxis )
	return pos;

    return Geom::PointF( xaxis->p2x(pos.x_), yaxis->p2x(pos.y_) );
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


void uiChart::removeAllAxes( OD::Orientation orient, uiChartSeries* series )
{
    const ObjectSet<uiChartAxis> axes( axes_ );
    for ( auto* axis : axes )
    {
	if ( axis->orientation() != orient )
	    continue;

	if ( series && !series->axes_.isPresent(axis) )
	    continue;

	removeAxis( axis );
    }
}


void uiChart::removeAllSeries()
{
    const ObjectSet<uiChartSeries> allseries( series_ );
    for ( auto* series : allseries )
	series->detach();

    series_.erase();
}


void uiChart::removeAxis( uiChartAxis* axis )
{
    if ( !axis || !axes_.isPresent(axis) )
	return;

    mDetachCB( axis->rangeChanged, uiChart::axisRangeChgCB );
    requestRedraw();
    for ( auto* series : series_ )
	series->axes_ -= axis;

    axis->detach();
    axis->chart_ = nullptr;
    axes_ -= axis;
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


void uiChart::setBottomLine( bool yn )
{
    if ( bottomline_ == yn )
	return;

    bottomline_ = yn;
    if ( plotwidget_ )
	plotwidget_->update();
}


void uiChart::setEqualAspect( bool yn )
{
    if ( equalaspect_ == yn )
	return;

    equalaspect_ = yn;
    applyEqualAspect();
}


void uiChart::setAspectRatio( double ratio )
{
    if ( mIsEqual(aspectratio_,ratio,1e-6) )
	return;

    aspectratio_ = ratio;
    applyEqualAspect();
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


void uiChart::setTitleFontSize( int nrpoints )
{
    if ( titlefontsize_ == nrpoints )
	return;

    titlefontsize_ = nrpoints;
    applyTitle();
}


BufferString uiChart::title() const
{
    return title_;
}


void uiChart::setRangeFixed( bool hor, bool ver )
{
    if ( hor == fixedhor_ && ver == fixedver_ )
	return;

    fixedhor_ = hor;
    fixedver_ = ver;
    for ( auto* axis : axes_ )
	axis->applyRangeFixed();
}


bool uiChart::isRangeFixed( OD::Orientation orient ) const
{
    return orient == OD::Horizontal ? fixedhor_ : fixedver_;
}


void uiChart::zoomChangedInPlot()
{
    for ( auto* axis : axes_ )
    {
	if ( axis->jkaxis_ )
	    axis->setRange( sCast(float,axis->jkaxis_->getMin()),
			    sCast(float,axis->jkaxis_->getMax()) );
    }
}


void uiChart::axisRangeChgCB( CallBacker* )
{
    needsRedraw.trigger();
    requestRedraw();
}
