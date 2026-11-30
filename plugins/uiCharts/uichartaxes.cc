/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uichartaxes.h"


uiChartAxis::uiChartAxis( AxisType type )
    : rangeChanged(this)
    , type_(type)
    , range_(0.f,1.f)
{
}


uiChartAxis::~uiChartAxis()
{
}


void uiChartAxis::setTitleText( const char* title )
{
    title_ = toUiString( title );
}


BufferString uiChartAxis::titleText() const
{
    return BufferString( title_.getString() );
}


void uiChartAxis::setTitle( const uiString& uistr )
{
    title_ = uistr;
}


uiString uiChartAxis::title() const
{
    return title_;
}


void uiChartAxis::setTitleColor( OD::Color col )
{
    titlecolor_ = col;
}


void uiChartAxis::setLineStyle( const OD::LineStyle& ls, bool )
{
    linestyle_ = ls;
}


void uiChartAxis::setGridStyle( const OD::LineStyle& ls, bool )
{
    gridstyle_ = ls;
}


void uiChartAxis::setMinorGridStyle( const OD::LineStyle& ls, bool )
{
    minorgridstyle_ = ls;
}


OD::LineStyle uiChartAxis::lineStyle() const
{
    return linestyle_;
}


OD::LineStyle uiChartAxis::getGridStyle() const
{
    return gridstyle_;
}


OD::LineStyle uiChartAxis::getMinorGridStyle() const
{
    return minorgridstyle_;
}


bool uiChartAxis::lineVisible() const
{
    return linevisible_;
}


void uiChartAxis::setLineVisible( bool yn )
{
    linevisible_ = yn;
}


bool uiChartAxis::labelsVisible() const
{
    return labelsvisible_;
}


void uiChartAxis::setLabelsVisible( bool yn )
{
    labelsvisible_ = yn;
}


bool uiChartAxis::gridVisible() const
{
    return gridvisible_;
}


void uiChartAxis::setGridLineVisible( bool yn )
{
    gridvisible_ = yn;
}


bool uiChartAxis::minorGridVisible() const
{
    return minorgridvisible_;
}


void uiChartAxis::setMinorGridLineVisible( bool yn )
{
    minorgridvisible_ = yn;
}


OD::Orientation uiChartAxis::orientation() const
{
    return orientation_;
}


void uiChartAxis::setOrientation( OD::Orientation orient )
{
    orientation_ = orient;
}


void uiChartAxis::setRange( const Interval<float>& range )
{
    if ( range.isRev() )
    {
	setReverse( true );
	setRange( range.stop_, range.start_ );
    }
    else
    {
	setReverse( false );
	setRange( range.start_, range.stop_ );
    }
}


void uiChartAxis::setRange( float min, float max )
{
    range_.set( min, max );
    Interval<float> rg( range() );
    rg.sort();
    rangeChanged.trigger( rg );
}


void uiChartAxis::setReverse( bool yn )
{
    reversed_ = yn;
}


Interval<float> uiChartAxis::range() const
{
    if ( reversed() )
	return Interval<float>( range_.stop_, range_.start_ );

    return range_;
}


bool uiChartAxis::reversed() const
{
    return reversed_;
}


void uiChartAxis::setMinorTickCount( int count )
{
    minortickcount_ = count;
}


int uiChartAxis::getMinorTickCount() const
{
    return minortickcount_;
}


void uiChartAxis::setTickCount( int count )
{
    tickcount_ = count;
}


int uiChartAxis::getTickCount() const
{
    return tickcount_;
}


void uiChartAxis::setDynamicTicks( float step, float anchor )
{
    tickinterval_ = step;
    tickanchor_ = anchor;
}


float uiChartAxis::getTickAnchor() const
{
    return tickanchor_;
}


float uiChartAxis::getTickInterval() const
{
    return tickinterval_;
}


uiChartAxis::AxisType uiChartAxis::type() const
{
    return type_;
}


// uiValueAxis
uiValueAxis::uiValueAxis()
    : uiChartAxis(Value)
    , axislimits_(Interval<float>::udf())
{
}


uiValueAxis::~uiValueAxis()
{
}


void uiValueAxis::setLabelFormat( const char* format )
{
    labelformat_ = format;
}


BufferString uiValueAxis::labelFormat() const
{
    return labelformat_;
}


void uiValueAxis::setTickType( TickType type )
{
    ticktype_ = type;
}


void uiValueAxis::setTickInterval( float intv )
{
    tickinterval_ = intv;
    ticktype_ = TicksDynamic;
}


void uiValueAxis::setAxisLimits( const Interval<float>& range, bool include )
{
    if ( include )
	axislimits_.include( range );
    else
	axislimits_ = range;

    setTickCount( 5 );
    setRange( axislimits_ );
}


void uiValueAxis::setAxisLimits( float min, float max, bool include )
{
    const Interval<float> range( min, max );
    setAxisLimits( range, include );
}


void uiValueAxis::snapRange( float min, float max )
{
    const Interval<float> rg( min, max );
    if ( axislimits_.isUdf() || axislimits_.includes(rg) )
	return;

    const float width = rg.width();
    if ( min<axislimits_.start_ )
    {
	min = axislimits_.start_;
	max = min + width;
    }

    if ( max>axislimits_.stop_ )
    {
	max = axislimits_.stop_;
	min = max-width<axislimits_.start_ ? axislimits_.start_ : max-width;
    }

    setRange( min, max );
}


Interval<float> uiValueAxis::getAxisLimits() const
{
    return axislimits_;
}


void uiValueAxis::applyNiceNumbers()
{
}


// uiLogValueAxis
uiLogValueAxis::uiLogValueAxis()
    : uiChartAxis(LogValue)
{
}


uiLogValueAxis::~uiLogValueAxis()
{
}


void uiLogValueAxis::setBase( float baseval )
{
    base_ = baseval;
}


void uiLogValueAxis::setLabelFormat( const char* format )
{
    labelformat_ = format;
}


BufferString uiLogValueAxis::labelFormat() const
{
    return labelformat_;
}
