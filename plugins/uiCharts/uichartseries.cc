/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uichartseries.h"

#include "uicallout.h"
#include "uichartaxes.h"


uiChartSeries::uiChartSeries()
{
}


uiChartSeries::~uiChartSeries()
{
}


void uiChartSeries::attachAxis( uiChartAxis* axis )
{
    if ( axis )
	axes_.addIfNew( axis );
}


void uiChartSeries::setName( const char* nm )
{
    name_ = nm;
}


BufferString uiChartSeries::name() const
{
    return name_;
}


bool uiChartSeries::isVisible() const
{
    return visible_;
}


void uiChartSeries::setVisible( bool yn )
{
    visible_ = yn;
}


// uiXYChartSeries
uiXYChartSeries::uiXYChartSeries()
    : pressed(this)
    , released(this)
    , clicked(this)
    , doubleClicked(this)
    , hoverOn(this)
    , hoverOff(this)
    , callouttxt_("X: %1\nY:%2")
{
}


uiXYChartSeries::~uiXYChartSeries()
{
    detachAllNotifiers();
    delete callout_;
}


void uiXYChartSeries::initCallBacks()
{
    mAttachCB( this->hoverOn, uiXYChartSeries::showCallout );
    mAttachCB( this->hoverOff, uiXYChartSeries::hideCallout );
}


void uiXYChartSeries::clear()
{
    xs_.erase();
    ys_.erase();
}


bool uiXYChartSeries::validIdx( int idx ) const
{
    return idx>=0 && idx<size();
}


void uiXYChartSeries::append( float x, float y )
{
    if ( mIsUdf(x) || mIsUdf(y) )
	return;

    xs_ += x;
    ys_ += y;
}


void uiXYChartSeries::append( int num, float* xarr, float* yarr )
{
    for ( int idx=0; idx<num; idx++ )
	append( xarr[idx], yarr[idx] );
}


float uiXYChartSeries::x( int idx ) const
{
    return validIdx(idx) ? xs_[idx] : mUdf(float);
}


float uiXYChartSeries::y( int idx ) const
{
    return validIdx(idx) ? ys_[idx] : mUdf(float);
}


void uiXYChartSeries::replace( int sz, const float* xarr, const float* yarr,
			       float xshift, float yshift )
{
    clear();
    for ( int idx=0; idx<sz; idx++ )
    {
	if ( mIsUdf(xarr[idx]) || mIsUdf(yarr[idx]) )
	    continue;

	xs_ += xarr[idx] + xshift;
	ys_ += yarr[idx] + yshift;
    }
}


bool uiXYChartSeries::replace_x( int sz, const float* xarr, float xshift )
{
    if ( sz != size() )
	return false;

    for ( int idx=0; idx<sz; idx++ )
	xs_[idx] = xarr[idx] + xshift;

    return true;
}


bool uiXYChartSeries::replace_y( int sz, const float* yarr, float yshift )
{
    if ( sz != size() )
	return false;

    for ( int idx=0; idx<sz; idx++ )
	ys_[idx] = yarr[idx] + yshift;

    return true;
}


void uiXYChartSeries::setAll_Y( float newy )
{
    ys_.setAll( newy );
}


int uiXYChartSeries::size() const
{
    return xs_.size();
}


bool uiXYChartSeries::isEmpty() const
{
    return size() == 0;
}


void uiXYChartSeries::setCalloutTxt( const char* txt, int nrdecx, int nrdecy )
{
    callouttxt_ = txt;
    nrdecx_ = nrdecx;
    nrdecy_ = nrdecy;
}


void uiXYChartSeries::setPointLabelsVisible( bool yn )
{
    pointlabelsvisible_ = yn;
}


void uiXYChartSeries::setPointLabelsFormat( const char* fmt )
{
    pointlabelsformat_ = fmt;
}


void uiXYChartSeries::showCallout( CallBacker* cb )
{
    if ( !callout_ )
	callout_ = new uiCallout( this );

    mCBCapsuleUnpack(const Geom::PointF&,pos,cb);
    if ( callouttxt_.find("%1") && callouttxt_.find("%2") )
    {
	const uiString xtxt = toUiString( pos.x_, 0, 'f', nrdecx_ );
	const uiString ytxt = toUiString( pos.y_, 0, 'f', nrdecy_ );
	callout_->setText( tr(callouttxt_).arg( xtxt ).arg( ytxt ) );
    }
    else if ( callouttxt_.find("%1") )
    {
	const uiString xtxt = toUiString( pos.x_, 0, 'f', nrdecx_ );
	callout_->setText( tr(callouttxt_).arg( xtxt ) );
    }
    else if ( callouttxt_.find("%2") )
    {
	const uiString ytxt = toUiString( pos.y_, 0, 'f', nrdecy_ );
	callout_->setText( tr(callouttxt_).arg( ytxt ) );
    }
    else
	callout_->setText( tr(callouttxt_) );

    callout_->setAnchor( pos, this );
    callout_->setZValue( 11 );
    callout_->update();
    callout_->show();
}


void uiXYChartSeries::hideCallout( CallBacker* )
{
    if ( callout_ )
	callout_->hide();
}


// uiLineSeries
uiLineSeries::uiLineSeries()
{
}


uiLineSeries::~uiLineSeries()
{
}


void uiLineSeries::setLineStyle( const OD::LineStyle& ls, bool )
{
    linestyle_ = ls;
}


OD::LineStyle uiLineSeries::lineStyle() const
{
    return linestyle_;
}


void uiLineSeries::copyPoints( const uiLineSeries& other )
{
    xs_ = other.xs_;
    ys_ = other.ys_;
}


bool uiLineSeries::pointsVisible() const
{
    return pointsvisible_;
}


void uiLineSeries::setPointsVisible( bool yn )
{
    pointsvisible_ = yn;
}


bool uiLineSeries::lineVisible() const
{
    return linestyle_.type_ != OD::LineStyle::None;
}


void uiLineSeries::setLineVisible( bool yn )
{
    if ( yn && !lineVisible() )
	linestyle_.type_ = savedlinetype_;
    else if ( !yn && lineVisible() )
    {
	savedlinetype_ = linestyle_.type_;
	linestyle_.type_ = OD::LineStyle::None;
    }
}


// uiScatterSeries
uiScatterSeries::uiScatterSeries()
{
}


uiScatterSeries::~uiScatterSeries()
{
}


uiScatterSeries::MarkerShape uiScatterSeries::shape() const
{
    return shape_;
}


OD::Color uiScatterSeries::color() const
{
    return color_;
}


OD::Color uiScatterSeries::borderColor() const
{
    return bordercolor_;
}


float uiScatterSeries::markerSize() const
{
    return markersize_;
}


void uiScatterSeries::setShape( MarkerShape shp )
{
    shape_ = shp;
}


void uiScatterSeries::setColor( OD::Color color )
{
    color_ = color;
}


void uiScatterSeries::setBorderColor( OD::Color color )
{
    bordercolor_ = color;
}


void uiScatterSeries::setMarkerSize( float size )
{
    markersize_ = size;
}


void uiScatterSeries::copyPoints( const uiScatterSeries& other )
{
    xs_ = other.xs_;
    ys_ = other.ys_;
}


// uiAreaSeries
uiAreaSeries::uiAreaSeries( uiLineSeries* upper, uiLineSeries* lower )
    : upperseries_(upper)
    , lowerseries_(lower)
{
}


uiAreaSeries::~uiAreaSeries()
{
}


OD::Color uiAreaSeries::color() const
{
    return color_;
}


OD::LineStyle uiAreaSeries::borderStyle() const
{
    return borderstyle_;
}


void uiAreaSeries::setColor( OD::Color color )
{
    color_ = color;
}


void uiAreaSeries::setBorderStyle( const OD::LineStyle& ls, bool )
{
    borderstyle_ = ls;
}


uiLineSeries* uiAreaSeries::upperSeries() const
{
    return upperseries_;
}


uiLineSeries* uiAreaSeries::lowerSeries() const
{
    return lowerseries_;
}


void uiAreaSeries::setUpperSeries( uiLineSeries* series )
{
    upperseries_ = series;
}


void uiAreaSeries::setLowerSeries( uiLineSeries* series )
{
    lowerseries_ = series;
}


bool uiAreaSeries::pointsVisible() const
{
    return pointsvisible_;
}


void uiAreaSeries::setPointsVisible( bool yn )
{
    pointsvisible_ = yn;
}


bool uiAreaSeries::linesVisible() const
{
    return borderstyle_.type_ != OD::LineStyle::None;
}


void uiAreaSeries::setLinesVisible( bool yn )
{
    if ( yn && !linesVisible() )
	borderstyle_.type_ = savedlinetype_;
    else if ( !yn && linesVisible() )
    {
	savedlinetype_ = borderstyle_.type_;
	borderstyle_.type_ = OD::LineStyle::None;
    }
}


void uiAreaSeries::initCallBacks()
{
}
