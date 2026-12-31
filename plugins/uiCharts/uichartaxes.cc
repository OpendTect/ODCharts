/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uichartaxes.h"

#include "chartutils.h"
#include "uichart.h"
#include "uimain.h"

#include "jkqtplotter/jkqtpbaseplotter.h"
#include "jkqtplotter/jkqtpcoordinateaxes.h"
#include "jkqtplotter/jkqtpgraphsbase.h"

#include <QApplication>

static const OD::Color cGridColor( 226, 226, 226 );
static const OD::Color cZeroLineColor( 130, 130, 130 );
static constexpr int cZeroLineWidth = 1;
static constexpr double cRangePad = 1e-6;


static void applyPrintfFormat( JKQTPCoordinateAxis& jkaxis, const char* fmt )
{
    BufferString format( fmt );
    if ( format.isEmpty() )
    {
	jkaxis.setTickLabelType( JKQTPCALTdefault );
	return;
    }

    format.replace( "%d", "%.0f" );
    jkaxis.setTickLabelType( JKQTPCALTprintf );
    jkaxis.setTickPrintfFormat( QString(format.buf()) );
}


static QString formatTickLabel( const char* fmt, double val )
{
    BufferString format( fmt );
    if ( format.isEmpty() )
	return QString::number( val );

    format.replace( "%d", "%.0f" );
    return QString::asprintf( format.buf(), val );
}


//! Grid lines of an axis with fixed ticks, major and minor in their own style
class ODChartAxisGrid : public JKQTPPlotElement
{
public:

ODChartAxisGrid()
{
}


void draw( JKQTPEnhancedPainter& painter ) override
{
    if ( !parent || !axis_ )
	return;

    painter.save();
    drawLines( painter, minorpos_, minorpen_ );
    drawLines( painter, majorpos_, majorpen_ );
    if ( drawteeth_ )
    {
	drawTeeth( painter, minorpos_, ticklen_/2. );
	drawTeeth( painter, majorpos_, ticklen_ );
    }

    painter.restore();
}


void drawKeyMarker( JKQTPEnhancedPainter&, const QRectF& ) override
{
}


QColor getKeyLabelColor() const override
{
    return QColor();
}


bool getXMinMax( double&, double&, double& ) override
{
    return false;
}


bool getYMinMax( double&, double&, double& ) override
{
    return false;
}


static QPen makePen( const OD::LineStyle& ls, bool visible )
{
    if ( !visible || ls.type_==OD::LineStyle::None )
	return QPen( Qt::NoPen );

    QColor qcol;
    toQColor( qcol, ls.color_, true );
    QPen pen( qcol );
    pen.setWidthF( uiMain::getNrPointsFromPixels(ls.width_) );
    pen.setStyle( sCast(Qt::PenStyle,ls.type_) );
    return pen;
}

    JKQTPCoordinateAxis*	axis_ = nullptr;
    bool			ishor_ = true;
    QVector<double>		majorpos_;
    QVector<double>		minorpos_;
    QPen			majorpen_ = QPen( Qt::NoPen );
    QPen			minorpen_ = QPen( Qt::NoPen );
    OD::Edge			edge_ = OD::Edge::Top;
    double			ticklen_ = 0.;
    bool			drawteeth_ = false;

protected:

void drawTeeth( JKQTPEnhancedPainter& painter, const QVector<double>& pos,
		double lenpt )
{
    if ( pos.isEmpty() || lenpt<=0. )
	return;

    QPen pen( Qt::black );
    pen.setWidthF( parent->pt2px(painter,1.) );
    painter.setPen( pen );
    const double len = parent->pt2px( painter, lenpt );
    const double left = parent->getInternalPlotBorderLeft();
    const double top = parent->getInternalPlotBorderTop();
    const double right = left + parent->getPlotWidth();
    const double bottom = top + parent->getPlotHeight();
    double edge = top;
    double dir = 1.;
    if ( edge_==OD::Edge::Bottom )
    {
	edge = bottom;
	dir = -1.;
    }
    else if ( edge_==OD::Edge::Left )
	edge = left;
    else if ( edge_==OD::Edge::Right )
    {
	edge = right;
	dir = -1.;
    }

    const double axmin = axis_->getMin();
    const double axmax = axis_->getMax();
    const double eps = (axmax - axmin) * 1e-6;
    for ( const double val : pos )
    {
	if ( val<=axmin+eps || val>=axmax-eps )
	    continue;

	const double px = axis_->x2p( val );
	if ( ishor_ )
	    painter.drawLine( QLineF(px,edge,px,edge+dir*len) );
	else
	    painter.drawLine( QLineF(edge,px,edge+dir*len,px) );
    }
}



void drawLines( JKQTPEnhancedPainter& painter, const QVector<double>& pos,
		const QPen& ptpen )
{
    if ( ptpen.style()==Qt::NoPen || pos.isEmpty() )
	return;

    QPen pen( ptpen );
    pen.setWidthF( parent->pt2px(painter,ptpen.widthF()) );
    const double left = parent->getInternalPlotBorderLeft();
    const double top = parent->getInternalPlotBorderTop();
    const double right = left + parent->getPlotWidth();
    const double bottom = top + parent->getPlotHeight();
    const double axmin = axis_->getMin();
    const double axmax = axis_->getMax();
    const double eps = (axmax - axmin) * 1e-6;
    painter.save();
    painter.setPen( pen );
    painter.setClipRect( QRectF(left,top,right-left,bottom-top) );
    for ( const double val : pos )
    {
	if ( val<axmin-eps || val>axmax+eps )
	    continue;

	const double px = axis_->x2p( val );
	if ( ishor_ )
	    painter.drawLine( QLineF(px,top,px,bottom) );
	else
	    painter.drawLine( QLineF(left,px,right,px) );
    }

    painter.restore();
}

};


uiChartAxis::uiChartAxis( AxisType type )
    : rangeChanged(this)
    , type_(type)
    , gridstyle_(OD::LineStyle::Solid,1,cGridColor)
    , minorgridstyle_(OD::LineStyle::Dash,1,cGridColor)
    , range_(0.f,1.f)
{
}


uiChartAxis::~uiChartAxis()
{
    detachAllNotifiers();
    if ( chart_ )
	chart_->removeAxis( this );

    delete zeroline_;
}


void uiChartAxis::setTitleText( const char* title )
{
    setTitle( toUiString(title) );
}


BufferString uiChartAxis::titleText() const
{
    return BufferString( title_.getString() );
}


void uiChartAxis::setTitle( const uiString& uistr )
{
    if ( title_ == uistr )
	return;

    title_ = uistr;
    requestRedraw();
    applyTitle();
}


uiString uiChartAxis::title() const
{
    return title_;
}


void uiChartAxis::setTitleColor( OD::Color col )
{
    if ( titlecolor_ == col )
	return;

    titlecolor_ = col;
    requestRedraw();
    applyTitle();
}


void uiChartAxis::setLineStyle( const OD::LineStyle& ls, bool )
{
    if ( linestyle_ == ls )
	return;

    linestyle_ = ls;
    requestRedraw();
    applyLine();
}


void uiChartAxis::setGridStyle( const OD::LineStyle& ls, bool )
{
    if ( gridstyle_ == ls )
	return;

    gridstyle_ = ls;
    requestRedraw();
    applyGrid();
}


void uiChartAxis::setMinorGridStyle( const OD::LineStyle& ls, bool )
{
    if ( minorgridstyle_ == ls )
	return;

    minorgridstyle_ = ls;
    requestRedraw();
    applyGrid();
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
    if ( linevisible_ == yn )
	return;

    linevisible_ = yn;
    requestRedraw();
    applyDrawMode();
    applyTicks();
}


bool uiChartAxis::labelsVisible() const
{
    return labelsvisible_;
}


void uiChartAxis::setLabelsVisible( bool yn )
{
    if ( labelsvisible_ == yn )
	return;

    labelsvisible_ = yn;
    requestRedraw();
    applyDrawMode();
}


bool uiChartAxis::gridVisible() const
{
    return gridvisible_;
}


void uiChartAxis::setGridLineVisible( bool yn )
{
    if ( gridvisible_ == yn )
	return;

    gridvisible_ = yn;
    requestRedraw();
    applyGrid();
}


bool uiChartAxis::minorGridVisible() const
{
    return minorgridvisible_;
}


void uiChartAxis::setMinorGridLineVisible( bool yn )
{
    if ( minorgridvisible_ == yn )
	return;

    minorgridvisible_ = yn;
    requestRedraw();
    applyGrid();
}


void uiChartAxis::setZeroLineVisible( bool yn )
{
    if ( zerolinevisible_ == yn )
	return;

    zerolinevisible_ = yn;
    requestRedraw();
    applyZeroLine();
}


OD::Orientation uiChartAxis::orientation() const
{
    return orientation_;
}


void uiChartAxis::setEdge( OD::Edge edge )
{
    edge_ = edge;
    const bool isvertical = edge==OD::Edge::Left || edge==OD::Edge::Right;
    orientation_ = isvertical ? OD::Vertical : OD::Horizontal;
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
    if ( mIsUdf(min) || mIsUdf(max) )
	return;

    if ( mIsEqual(range_.start_,min,mDefEpsF) &&
	 mIsEqual(range_.stop_,max,mDefEpsF) )
	return;

    range_.set( min, max );
    requestRedraw();
    applyRange();
    applyTicks();
    applyZeroLine();
    Interval<float> rg( range() );
    rg.sort();
    rangeChanged.trigger( rg );
}


void uiChartAxis::setReverse( bool yn )
{
    if ( reversed_ == yn )
	return;

    reversed_ = yn;
    requestRedraw();
    applyRange();
}


Interval<float> uiChartAxis::range( bool fromplot ) const
{
    Interval<float> rg( range_ );
    if ( fromplot && jkaxis_ )
    {
	const double min = jkaxis_->getMin();
	const double max = jkaxis_->getMax();
	const double pad = cRangePad * (max-min) / (1. + 2.*cRangePad);
	rg.set( sCast(float,min+pad), sCast(float,max-pad) );
    }

    if ( reversed() )
	return Interval<float>( rg.stop_, rg.start_ );

    return rg;
}


bool uiChartAxis::reversed() const
{
    return reversed_;
}


void uiChartAxis::setMinorTickCount( int count )
{
    if ( minortickcount_ == count )
	return;

    minortickcount_ = count;
    requestRedraw();
    applyTicks();
}


int uiChartAxis::getMinorTickCount() const
{
    return minortickcount_;
}


void uiChartAxis::setTickCount( int count )
{
    if ( tickcount_ == count )
	return;

    tickcount_ = count;
    requestRedraw();
    applyTicks();
}


int uiChartAxis::getTickCount() const
{
    return tickcount_;
}


void uiChartAxis::setDynamicTicks( float step, float anchor )
{
    if ( mIsEqual(tickinterval_,step,mDefEpsF) &&
	 mIsEqual(tickanchor_,anchor,mDefEpsF) )
	return;

    tickinterval_ = step;
    tickanchor_ = anchor;
    requestRedraw();
    applyTicks();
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


void uiChartAxis::attachTo( uiChart& chart, JKQTPCoordinateAxis& jkaxis,
			    int axisref )
{
    chart_ = &chart;
    jkaxis_ = &jkaxis;
    axisref_ = axisref;
    requestRedraw();
    applySettings();
}


void uiChartAxis::detach()
{
    requestRedraw();
    removeZeroLine();
    if ( jkaxis_ )
    {
	jkaxis_->setDrawMode0( JKQTPCADMnone );
	jkaxis_->setDrawMode1( JKQTPCADMnone );
	jkaxis_->setDrawMode2( JKQTPCADMnone );
	jkaxis_->setDrawGrid( false );
	jkaxis_->setDrawMinorGrid( false );
    }

    jkaxis_ = nullptr;
    axisref_ = -1;
}


void uiChartAxis::applySettings()
{
    applyScale();
    applyRange();
    applyTicks();
    applyLabelFormat();
    applyTitle();
    applyDrawMode();
    applyLine();
    applyGrid();
    applyZeroLine();
}


void uiChartAxis::applyScale()
{
    if ( jkaxis_ )
	jkaxis_->setLogAxis( false );
}


void uiChartAxis::applyRange()
{
    if ( !jkaxis_ )
	return;

    Interval<float> rg( range_ );
    rg.sort();
    jkaxis_->setRangeFixed( false );
    jkaxis_->setInverted( reversed_ );
    setPaddedRange( rg, false );
    applyRangeFixed();
}


void uiChartAxis::setPaddedRange( const Interval<float>& rg, bool absolute )
{
    const double pad = cRangePad * rg.width();
    const double start = rg.start_ - pad;
    const double stop = rg.stop_ + pad;
    if ( absolute )
	jkaxis_->setAbsoluteRange( start, stop );
    else
	jkaxis_->setRange( start, stop );
}


void uiChartAxis::applyRangeFixed()
{
    if ( jkaxis_ && chart_ )
	jkaxis_->setRangeFixed( chart_->isRangeFixed(orientation_) );
}


void uiChartAxis::applyTicks()
{
    if ( !jkaxis_ )
	return;

    Interval<float> rg( range_ );
    rg.sort();
    const bool userticks =
	!mIsUdf(tickinterval_) && tickinterval_ > 0.f &&
	rg.width() >= 2.f*tickinterval_ &&
	rg.width() <= 100.f*tickinterval_;
    jkaxis_->setAutoAxisSpacing( !userticks );
    if ( userticks )
	jkaxis_->setUserTickSpacing( tickinterval_ );
    else
	jkaxis_->setMinTicks( mMAX(tickcount_,1) );

    jkaxis_->setMinorTicks( mMAX(minortickcount_,0) );
}


void uiChartAxis::applyTitle()
{
    if ( !jkaxis_ )
	return;

    QColor qcol;
    toQColor( qcol, titlecolor_ );
    QString label = toJKQTText( title_.getString().buf() );
    if ( !label.isEmpty() )
	label = QString( "\\textbf{%1}" ).arg( label );

    const double fontsize = QApplication::font().pointSizeF();
    jkaxis_->setAxisLabel( label );
    jkaxis_->setLabelColor( qcol );
    jkaxis_->setLabelFontSize( fontsize );
    jkaxis_->setTickLabelFontSize( fontsize );
}


void uiChartAxis::applyDrawMode()
{
    if ( !jkaxis_ )
	return;

    JKQTPCADrawMode mode( JKQTPCADMAxisLabel );
    if ( linevisible_ )
    {
	mode |= JKQTPCADMLine;
	mode |= JKQTPCADMTicks;
    }

    if ( labelsvisible_ )
	mode |= JKQTPCADMTickLabels;

    const bool atstart = edge_==OD::Edge::Bottom || edge_==OD::Edge::Left;
    jkaxis_->setDrawMode0( JKQTPCADMnone );
    jkaxis_->setDrawMode1( atstart ? mode : JKQTPCADrawMode(JKQTPCADMnone) );
    jkaxis_->setDrawMode2( atstart ? JKQTPCADrawMode(JKQTPCADMnone) : mode );
}


void uiChartAxis::applyLine()
{
    if ( !jkaxis_ )
	return;

    QColor qcol;
    toQColor( qcol, linestyle_.color_, true );
    jkaxis_->setAxisColor( qcol );
    jkaxis_->setTickColor( qcol );
    jkaxis_->setMinorTickColor( qcol );
    jkaxis_->setLineWidth(
		uiMain::getNrPointsFromPixels(linestyle_.width_) );
}


void uiChartAxis::applyGrid()
{
    if ( !jkaxis_ )
	return;

    QColor qcol;
    toQColor( qcol, gridstyle_.color_, true );
    jkaxis_->setDrawGrid( gridvisible_ &&
			  gridstyle_.type_!=OD::LineStyle::None );
    jkaxis_->setGridColor( qcol );
    jkaxis_->setGridWidth(
		uiMain::getNrPointsFromPixels(gridstyle_.width_) );
    jkaxis_->setGridStyle( sCast(Qt::PenStyle,gridstyle_.type_) );

    toQColor( qcol, minorgridstyle_.color_, true );
    jkaxis_->setDrawMinorGrid( minorgridvisible_ &&
			       minorgridstyle_.type_!=OD::LineStyle::None );
    jkaxis_->setMinorGridColor( qcol );
    jkaxis_->setMinorGridWidth(
		uiMain::getNrPointsFromPixels(minorgridstyle_.width_) );
    jkaxis_->setMinorGridStyle( sCast(Qt::PenStyle,minorgridstyle_.type_) );
}


void uiChartAxis::applyZeroLine()
{
    removeZeroLine();
    JKQTBasePlotter* plotter = jkaxis_ ? jkaxis_->getParent() : nullptr;
    const bool crosseszero = range_.start_<0.f && range_.stop_>0.f;
    if ( !plotter || !zerolinevisible_ || !crosseszero )
	return;

    if ( !zeroline_ )
    {
	const OD::LineStyle ls( OD::LineStyle::Solid, cZeroLineWidth,
				cZeroLineColor );
	zeroline_ = new ODChartAxisGrid;
	zeroline_->majorpos_.append( 0. );
	zeroline_->majorpen_ = ODChartAxisGrid::makePen( ls, true );
    }

    zeroline_->axis_ = jkaxis_;
    zeroline_->ishor_ = orientation_ == OD::Horizontal;
    plotter->addGraphAtBottom( zeroline_ );
}


void uiChartAxis::removeZeroLine()
{
    JKQTBasePlotter* plotter = jkaxis_ ? jkaxis_->getParent() : nullptr;
    if ( plotter && zeroline_ )
	plotter->deleteGraph( zeroline_, false );
}


void uiChartAxis::requestRedraw()
{
    if ( chart_ )
	chart_->requestRedraw();
}


// uiValueAxis
uiValueAxis::uiValueAxis()
    : uiChartAxis(Value)
    , axislimits_(Interval<float>::udf())
{
}


uiValueAxis::~uiValueAxis()
{
    detachAllNotifiers();
    removeFixedGrid();
    delete fixedgrid_;
}


void uiValueAxis::detach()
{
    removeFixedGrid();
    if ( jkaxis_ )
	jkaxis_->clearAxisTickLabels();

    uiChartAxis::detach();
}


void uiValueAxis::removeFixedGrid()
{
    JKQTBasePlotter* plotter = jkaxis_ ? jkaxis_->getParent() : nullptr;
    if ( plotter && fixedgrid_ && plotter->containsGraph(fixedgrid_) )
	plotter->deleteGraph( fixedgrid_, false );

    if ( fixedgrid_ )
	fixedgrid_->axis_ = nullptr;
}


bool uiValueAxis::hasFixedTicks() const
{
    Interval<float> rg( range_ );
    rg.sort();
    const bool haswidth = !mIsZero(rg.width(),mDefEpsF);
    return ticktype_==TicksFixed && tickcount_>=2 && haswidth;
}


void uiValueAxis::setTickPositions( const TypeSet<float>& pos,
				    const BufferStringSet& labels )
{
    if ( pos == tickpos_ && labels == ticklabels_ )
	return;

    tickpos_ = pos;
    ticklabels_ = labels;
    requestRedraw();
    applyTicks();
}


void uiValueAxis::setLabelFormat( const char* format )
{
    if ( labelformat_ == format )
	return;

    labelformat_ = format;
    requestRedraw();
    applyLabelFormat();
}


BufferString uiValueAxis::labelFormat() const
{
    return labelformat_;
}


void uiValueAxis::setTickType( TickType type )
{
    if ( ticktype_ == type )
	return;

    ticktype_ = type;
    requestRedraw();
    applyTicks();
}


void uiValueAxis::setTickInterval( float intv )
{
    if ( ticktype_ == TicksDynamic &&
	 mIsEqual(tickinterval_,intv,mDefEpsF) )
	return;

    tickinterval_ = intv;
    ticktype_ = TicksDynamic;
    requestRedraw();
    applyTicks();
}


void uiValueAxis::setDynamicTicks( float step, float anchor )
{
    tickanchor_ = anchor;
    setTickInterval( step );
}


void uiValueAxis::setAxisLimits( const Interval<float>& range, bool include )
{
    if ( include )
	axislimits_.include( range );
    else
	axislimits_ = range;

    setTickCount( 5 );
    applyRange();
    Interval<float> rg( axislimits_ );
    rg.sort();
    setRange( rg.start_, rg.stop_ );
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


void uiValueAxis::applyRange()
{
    if ( !jkaxis_ )
	return;

    if ( axislimits_.isUdf() )
	jkaxis_->setNoAbsoluteRange();
    else
    {
	Interval<float> limits( axislimits_ );
	limits.sort();
	setPaddedRange( limits, true );
    }

    uiChartAxis::applyRange();
}


void uiValueAxis::applyTicks()
{
    if ( !jkaxis_ )
	return;

    jkaxis_->clearAxisTickLabels();
    if ( !tickpos_.isEmpty() )
    {
	removeFixedGrid();
	for ( int idx=0; idx<tickpos_.size(); idx++ )
	{
	    const char* lbl = ticklabels_.validIdx(idx)
			    ? ticklabels_.get(idx).buf() : "";
	    jkaxis_->addAxisTickLabel( tickpos_[idx], QString(lbl) );
	}

	jkaxis_->setMinorTicks( 0 );
	applyGrid();
	return;
    }

    if ( !hasFixedTicks() )
    {
	removeFixedGrid();
	uiChartAxis::applyTicks();
	applyGrid();
	return;
    }

    if ( !fixedgrid_ )
	fixedgrid_ = new ODChartAxisGrid;

    JKQTBasePlotter* plotter = jkaxis_->getParent();
    if ( plotter && !plotter->containsGraph(fixedgrid_) )
	plotter->addGraphAtBottom( fixedgrid_ );

    fixedgrid_->axis_ = jkaxis_;
    fixedgrid_->ishor_ = orientation_ == OD::Horizontal;
    fixedgrid_->majorpos_.clear();
    fixedgrid_->minorpos_.clear();
    Interval<float> rg( range_ );
    rg.sort();
    const JKQTPCoordinateAxisStyle& style = jkaxis_->getCurrentAxisStyle();
    const double ticklen = mMAX(style.tickInsideLength,
				style.tickOutsideLength);
    jkaxis_->setTickOutsideLength( ticklen );
    jkaxis_->setTickInsideLength( 0 );
    const bool isprimary = axisref_==JKQTPPrimaryAxis;
    fixedgrid_->edge_ = edge_;
    fixedgrid_->ticklen_ = ticklen;
    fixedgrid_->drawteeth_ = isprimary && linevisible_;
    const int nrminor = isprimary ? mMAX(minortickcount_,0) : 0;
    const double majorstep = double(rg.width()) / (tickcount_-1);
    const double minorstep = majorstep / (nrminor+1);
    for ( int imajor=0; imajor<tickcount_; imajor++ )
    {
	const double majorpos = imajor==tickcount_-1
			      ? double(rg.stop_)
			      : rg.start_ + imajor*majorstep;
	jkaxis_->addAxisTickLabel( majorpos,
				   formatTickLabel(labelformat_,majorpos) );
	fixedgrid_->majorpos_.append( majorpos );
	if ( imajor==tickcount_-1 )
	    break;

	for ( int iminor=1; iminor<=nrminor; iminor++ )
	{
	    fixedgrid_->minorpos_.append( majorpos + iminor*minorstep );
	}
    }

    applyGrid();
}


void uiValueAxis::applyGrid()
{
    uiChartAxis::applyGrid();
    if ( !jkaxis_ || !fixedgrid_ || !fixedgrid_->axis_ )
	return;

    jkaxis_->setDrawGrid( false );
    jkaxis_->setDrawMinorGrid( false );
    ODChartAxisGrid& grid = *fixedgrid_;
    grid.majorpen_ = ODChartAxisGrid::makePen( gridstyle_, gridvisible_ );
    grid.minorpen_ = ODChartAxisGrid::makePen( minorgridstyle_,
					       minorgridvisible_ );
}


void uiValueAxis::applyLabelFormat()
{
    if ( !jkaxis_ )
	return;

    applyPrintfFormat( *jkaxis_, labelformat_ );
    if ( ticktype_ == TicksFixed )
	applyTicks();
}


// uiLogValueAxis
uiLogValueAxis::uiLogValueAxis()
    : uiChartAxis(LogValue)
{
}


uiLogValueAxis::~uiLogValueAxis()
{
    detachAllNotifiers();
}


void uiLogValueAxis::setBase( float baseval )
{
    if ( mIsEqual(base_,baseval,mDefEpsF) )
	return;

    base_ = baseval;
    requestRedraw();
    applyScale();
}


void uiLogValueAxis::setLabelFormat( const char* format )
{
    if ( labelformat_ == format )
	return;

    labelformat_ = format;
    requestRedraw();
    applyLabelFormat();
}


BufferString uiLogValueAxis::labelFormat() const
{
    return labelformat_;
}


void uiLogValueAxis::detach()
{
    if ( jkaxis_ )
	jkaxis_->setLogAxis( false );

    uiChartAxis::detach();
}


void uiLogValueAxis::applyScale()
{
    if ( !jkaxis_ )
	return;

    jkaxis_->setLogAxis( true );
    jkaxis_->setLogAxisBase( base_ );
}


void uiLogValueAxis::applyLabelFormat()
{
    if ( jkaxis_ )
	applyPrintfFormat( *jkaxis_, labelformat_ );
}
