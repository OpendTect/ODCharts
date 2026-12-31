/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uichartseries.h"

#include "uichart.h"
#include "uichartaxes.h"
#include "chartutils.h"
#include "uimain.h"

#include "jkqtcommon/jkqtpstringtools.h"
#include "jkqtplotter/jkqtpbaseplotter.h"
#include "jkqtplotter/jkqtpdatastorage.h"
#include "jkqtplotter/graphs/jkqtpbarchart.h"
#include "jkqtplotter/graphs/jkqtpfilledcurve.h"
#include "jkqtplotter/graphs/jkqtpgeolines.h"
#include "jkqtplotter/graphs/jkqtplines.h"
#include "jkqtplotter/graphs/jkqtpscatter.h"

static const float sBarBorderWidth = 0.4f;


template <class T>
class ODCalloutGraph : public T
{
public:

ODCalloutGraph( const uiXYChartSeries& series,
		JKQTBasePlotter* plotter=nullptr )
    : T(plotter)
    , series_(series)
{}


double hitTest( const QPointF& pos, QPointF* closestpos, QString* label,
		JKQTPPlotElement::HitTestMode mode ) const override
{
    const JKQTBasePlotter* plotter = this->getParent();
    if ( !series_.calloutsEnabled() || !plotter )
	return JKQTP_NAN;

    const JKQTPCoordinateAxis* mainx = plotter->getXAxis();
    const JKQTPCoordinateAxis* mainy = plotter->getYAxis();
    const JKQTPCoordinateAxis* ownx = this->getXAxis();
    const JKQTPCoordinateAxis* owny = this->getYAxis();
    if ( !ownx || !owny )
	return JKQTP_NAN;

    const QPointF ownpos( ownx->p2x(mainx->x2p(pos.x())),
			  owny->p2x(mainy->x2p(pos.y())) );
    QPointF ownclosest;
    const double dist = T::hitTest( ownpos, &ownclosest, label, mode );
    if ( closestpos )
	*closestpos = QPointF( mainx->p2x(ownx->x2p(ownclosest.x())),
			       mainy->p2x(owny->x2p(ownclosest.y())) );

    return dist;
}


QString formatHitTestDefaultLabel( double x, double y, int,
				   const JKQTPDatastore* ) const override
{
    BufferStringSet lines;
    lines.unCat( series_.getCalloutText(x,y) );
    const QString newline = QString( "}\\\\\\textcolor{%1}{" )
	.arg( jkqtp_QColor2String(this->getKeyLabelColor()) );
    QString label;
    for ( const auto* line : lines )
	label.append( newline ).append( toJKQTText(line->buf()) );

    return label;
}

protected:

    const uiXYChartSeries&	series_;
};


uiChartSeries::uiChartSeries( bool graphatbottom )
    : graphatbottom_(graphatbottom)
{
}


uiChartSeries::~uiChartSeries()
{
}


void uiChartSeries::attachAxis( uiChartAxis* axis )
{
    if ( !axis || axes_.isPresent(axis) )
	return;

    axes_ += axis;
    applyAxes();
    styleChanged();
}


void uiChartSeries::setName( const char* nm )
{
    if ( name_ == nm )
	return;

    name_ = nm;
    applyName();
    styleChanged();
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
    if ( visible_ == yn )
	return;

    visible_ = yn;
    applyVisibility();
    styleChanged();
}


void uiChartSeries::styleChanged()
{
    if ( chart_ )
	chart_->seriesStyleChanged();
}


JKQTBasePlotter* uiChartSeries::plotter() const
{
    return chart_ ? chart_->plotter_ : nullptr;
}


void uiChartSeries::requestRedraw()
{
    if ( chart_ )
	chart_->requestRedraw();
}


int uiChartSeries::axisRef( OD::Orientation orient ) const
{
    for ( const auto* axis : axes_ )
    {
	if ( axis->orientation() == orient )
	    return axis->axisref_;
    }

    return -1;
}


JKQTPPlotElement* uiChartSeries::graph()
{
    return nullptr;
}


void uiChartSeries::attachTo( uiChart* chart )
{
    detach();
    if ( !chart )
	return;

    chart_ = chart;
    makeGraph();
    applyStyle();
    attachGraph();
}


void uiChartSeries::detach()
{
    if ( !chart_ )
	return;

    detachGraph();
    clearGraph();
    chart_ = nullptr;
}


void uiChartSeries::attachGraph()
{
    JKQTBasePlotter* plt = plotter();
    JKQTPPlotElement* elem = graph();
    if ( !plt || !elem )
	return;

    requestRedraw();
    applyAxes();
    if ( graphatbottom_ )
	plt->addGraphAtBottom( elem );
    else
	plt->addGraph( elem );
}


void uiChartSeries::detachGraph()
{
    JKQTBasePlotter* plt = plotter();
    JKQTPPlotElement* elem = graph();
    if ( !plt || !elem )
	return;

    requestRedraw();
    plt->deleteGraph( elem, false );
    elem->setParent( sCast(JKQTBasePlotter*,nullptr) );
}


void uiChartSeries::applyStyle()
{
    applyName();
    applyVisibility();
}


void uiChartSeries::applyName()
{
    JKQTPPlotElement* elem = graph();
    if ( elem )
	elem->setTitle( toJKQTText(name_.buf()) );
}


void uiChartSeries::applyVisibility()
{
    JKQTPPlotElement* elem = graph();
    if ( elem )
	elem->setVisible( visible_ );
}


void uiChartSeries::applyAxes()
{
    JKQTPPlotElement* elem = graph();
    if ( !elem )
	return;

    for ( const auto* axis : axes_ )
    {
	if ( axis->axisref_ < 0 )
	    continue;

	const JKQTPCoordinateAxisRef ref =
	    sCast(JKQTPCoordinateAxisRef,axis->axisref_);
	if ( axis->orientation() == OD::Horizontal )
	    elem->setXAxis( ref );
	else
	    elem->setYAxis( ref );
    }
}


// uiXYChartSeries
uiXYChartSeries::uiXYChartSeries()
    : pressed(this)
    , released(this)
    , clicked(this)
    , doubleClicked(this)
    , hoverOn(this)
    , hoverOff(this)
    , ownstore_(*new JKQTPDatastore)
    , callouttxt_("X: %1\nY:%2")
{
    xcol_ = ownstore_.addColumn( 0, "x" );
    ycol_ = ownstore_.addColumn( 0, "y" );
}


uiXYChartSeries::~uiXYChartSeries()
{
    detachAllNotifiers();
    if ( chart_ )
	chart_->removeSeries( this );

    delete &ownstore_;
}


JKQTPDatastore& uiXYChartSeries::store()
{
    return chart_ ? chart_->datastore_ : ownstore_;
}


const JKQTPDatastore& uiXYChartSeries::store() const
{
    return chart_ ? chart_->datastore_ : ownstore_;
}


void uiXYChartSeries::moveColumns( JKQTPDatastore& from, JKQTPDatastore& to )
{
    const size_t nrrows = from.getRows( xcol_ );
    const size_t newxcol = to.addCopiedColumn( from.getColumnPointer(xcol_),
					       nrrows, "x" );
    const size_t newycol = to.addCopiedColumn( from.getColumnPointer(ycol_),
					       nrrows, "y" );
    from.deleteColumn( xcol_ );
    from.deleteColumn( ycol_ );
    xcol_ = newxcol;
    ycol_ = newycol;
}


void uiXYChartSeries::attachTo( uiChart* chart )
{
    uiChartSeries::attachTo( chart );
    if ( chart_ )
	chart_->seriesDataChanged();
}


JKQTPPlotElement* uiXYChartSeries::graph()
{
    return graph_;
}


void uiXYChartSeries::makeGraph()
{
    moveColumns( ownstore_, chart_->datastore_ );
    graph_ = createGraph();
    graph_->setXColumn( xcol_ );
    graph_->setYColumn( ycol_ );
}


void uiXYChartSeries::clearGraph()
{
    deleteAndNullPtr( graph_ );
    moveColumns( chart_->datastore_, ownstore_ );
}


void uiXYChartSeries::applyName()
{
    if ( !graph_ )
	return;

    const BufferString title = name_.isEmpty() ? calloutTitle() : name_;
    graph_->setTitle( toJKQTText(title.buf()) );
}


void uiXYChartSeries::dataChanged()
{
    if ( chart_ )
	chart_->seriesDataChanged();
}


void uiXYChartSeries::copyPointsFrom( const uiXYChartSeries& other )
{
    const JKQTPDatastore& otherstore = other.store();
    const size_t nrrows = otherstore.getRows( other.xcol_ );
    JKQTPDatastore& ds = store();
    ds.setColumnCopiedData( xcol_, otherstore.getColumnPointer(other.xcol_),
			    nrrows );
    ds.setColumnCopiedData( ycol_, otherstore.getColumnPointer(other.ycol_),
			    nrrows );
    dataChanged();
}


void uiXYChartSeries::initCallBacks()
{
    if ( calloutsenabled_ )
	return;

    calloutsenabled_ = true;
    applyName();
    styleChanged();
}


void uiXYChartSeries::clear()
{
    JKQTPDatastore& ds = store();
    ds.resizeColumn( xcol_, 0 );
    ds.resizeColumn( ycol_, 0 );
    dataChanged();
}


bool uiXYChartSeries::validIdx( int idx ) const
{
    return idx>=0 && idx<size();
}


void uiXYChartSeries::append( float x, float y )
{
    if ( mIsUdf(x) || mIsUdf(y) )
	return;

    store().appendToColumns( xcol_, ycol_, sCast(double,x), sCast(double,y) );
    dataChanged();
}


void uiXYChartSeries::append( int num, float* xarr, float* yarr )
{
    JKQTPDatastore& ds = store();
    for ( int idx=0; idx<num; idx++ )
    {
	if ( mIsUdf(xarr[idx]) || mIsUdf(yarr[idx]) )
	    continue;

	ds.appendToColumns( xcol_, ycol_, sCast(double,xarr[idx]),
			    sCast(double,yarr[idx]) );
    }

    dataChanged();
}


float uiXYChartSeries::x( int idx ) const
{
    return validIdx(idx) ? sCast(float,store().get(xcol_,idx)) : mUdf(float);
}


float uiXYChartSeries::y( int idx ) const
{
    return validIdx(idx) ? sCast(float,store().get(ycol_,idx)) : mUdf(float);
}


void uiXYChartSeries::replace( int sz, const float* xarr, const float* yarr,
			       float xshift, float yshift )
{
    TypeSet<double> xvals, yvals;
    for ( int idx=0; idx<sz; idx++ )
    {
	if ( mIsUdf(xarr[idx]) || mIsUdf(yarr[idx]) )
	    continue;

	xvals += xarr[idx] + xshift;
	yvals += yarr[idx] + yshift;
    }

    JKQTPDatastore& ds = store();
    ds.setColumnCopiedData( xcol_, xvals.arr(), xvals.size() );
    ds.setColumnCopiedData( ycol_, yvals.arr(), yvals.size() );
    dataChanged();
}


bool uiXYChartSeries::replace_x( int sz, const float* xarr, float xshift )
{
    if ( sz != size() )
	return false;

    double* xvals = store().getColumnPointer( xcol_ );
    if ( !xvals )
	return false;

    for ( int idx=0; idx<sz; idx++ )
	xvals[idx] = xarr[idx] + xshift;

    dataChanged();
    return true;
}


bool uiXYChartSeries::replace_y( int sz, const float* yarr, float yshift )
{
    if ( sz != size() )
	return false;

    double* yvals = store().getColumnPointer( ycol_ );
    if ( !yvals )
	return false;

    for ( int idx=0; idx<sz; idx++ )
	yvals[idx] = yarr[idx] + yshift;

    dataChanged();
    return true;
}


void uiXYChartSeries::setAll_Y( float newy )
{
    store().setAll( ycol_, newy );
    dataChanged();
}


int uiXYChartSeries::size() const
{
    return sCast(int,store().getRows(xcol_));
}


bool uiXYChartSeries::isEmpty() const
{
    return size() == 0;
}


void uiXYChartSeries::setCalloutTxt( const char* txt, int nrdecx, int nrdecy )
{
    if ( callouttxt_ == txt && nrdecx_ == nrdecx && nrdecy_ == nrdecy )
	return;

    callouttxt_ = txt;
    nrdecx_ = nrdecx;
    nrdecy_ = nrdecy;
    applyName();
    styleChanged();
}


bool uiXYChartSeries::calloutsEnabled() const
{
    return calloutsenabled_;
}


BufferString uiXYChartSeries::calloutTitle() const
{
    BufferStringSet lines;
    lines.unCat( callouttxt_ );
    if ( !calloutsenabled_ || lines.size() < 2 )
	return BufferString::empty();

    const BufferString& firstline = lines.get( 0 );
    if ( firstline.find("%1") || firstline.find("%2") )
	return BufferString::empty();

    return firstline;
}


void uiXYChartSeries::setCalloutLines(
		const std::function<BufferString(double,double)>& linesfn )
{
    calloutlines_ = linesfn;
}


BufferString uiXYChartSeries::getCalloutText( double x, double y ) const
{
    BufferString callouttxt( callouttxt_ );
    if ( callouttxt.find("%3") )
    {
	const BufferString zlines = calloutlines_ ? calloutlines_( x, y )
						  : BufferString::empty();
	callouttxt.replace( "%3", zlines.buf() );
    }

    uiString txt = tr(callouttxt);
    if ( callouttxt_.find("%1") && callouttxt_.find("%2") )
    {
	const uiString xtxt = toUiString( x, 0, 'f', nrdecx_ );
	const uiString ytxt = toUiString( y, 0, 'f', nrdecy_ );
	txt.arg( xtxt ).arg( ytxt );
    }
    else if ( callouttxt_.find("%1") )
    {
	const uiString xtxt = toUiString( x, 0, 'f', nrdecx_ );
	txt.arg( xtxt );
    }
    else if ( callouttxt_.find("%2") )
    {
	const uiString ytxt = toUiString( y, 0, 'f', nrdecy_ );
	txt.arg( ytxt );
    }

    BufferStringSet lines;
    lines.unCat( txt.getString() );
    if ( name_.isEmpty() && !calloutTitle().isEmpty() )
	lines.removeSingle( 0 );

    return lines.cat();
}


void uiXYChartSeries::setPointLabelsVisible( bool yn )
{
    pointlabelsvisible_ = yn;
}


void uiXYChartSeries::setPointLabelsFormat( const char* fmt )
{
    pointlabelsformat_ = fmt;
}


// uiLineSeries
uiLineSeries::uiLineSeries()
{
}


uiLineSeries::~uiLineSeries()
{
}


JKQTPXYGraph* uiLineSeries::createGraph() const
{
    auto* graph = new ODCalloutGraph<JKQTPXYLineGraph>( *this );
    graph->setUseNonvisibleLineCompression( compressed_ );
    return graph;
}


void uiLineSeries::setCompressed( bool yn )
{
    if ( compressed_ == yn )
	return;

    compressed_ = yn;
    mDynamicCastGet(JKQTPXYLineGraph*,linegraph,graph_)
    if ( !linegraph )
	return;

    linegraph->setUseNonvisibleLineCompression( compressed_ );
    requestRedraw();
}


void uiLineSeries::applyStyle()
{
    uiXYChartSeries::applyStyle();
    applyLineStyle();
    applyPointStyle();
}


void uiLineSeries::applyLineStyle()
{
    mDynamicCastGet(JKQTPXYLineGraph*,linegraph,graph_)
    if ( !linegraph )
	return;

    QColor qcol;
    toQColor( qcol, linestyle_.color_, true );
    linegraph->setLineColor( qcol );
    linegraph->setLineWidth(
		uiMain::getNrPointsFromPixels(linestyle_.width_) );
    linegraph->setLineStyle( sCast(Qt::PenStyle,linestyle_.type_) );
    linegraph->setDrawLine( lineVisible() );
}


void uiLineSeries::applyPointStyle()
{
    mDynamicCastGet(JKQTPXYLineGraph*,linegraph,graph_)
    if ( !linegraph )
	return;

    QColor qcol;
    toQColor( qcol, linestyle_.color_, true );
    const JKQTPGraphSymbols symbol = pointsvisible_ ? JKQTPFilledCircle
						    : JKQTPNoSymbol;
    linegraph->setSymbolType( symbol );
    linegraph->setSymbolColor( qcol );
    linegraph->setSymbolFillColor( qcol );
}


void uiLineSeries::setLineStyle( const OD::LineStyle& ls, bool )
{
    if ( linestyle_ == ls )
	return;

    linestyle_ = ls;
    applyLineStyle();
    applyPointStyle();
    styleChanged();
}


OD::LineStyle uiLineSeries::lineStyle() const
{
    return linestyle_;
}


void uiLineSeries::copyPoints( const uiLineSeries& other )
{
    copyPointsFrom( other );
}


bool uiLineSeries::pointsVisible() const
{
    return pointsvisible_;
}


void uiLineSeries::setPointsVisible( bool yn )
{
    if ( pointsvisible_ == yn )
	return;

    pointsvisible_ = yn;
    applyPointStyle();
    styleChanged();
}


bool uiLineSeries::lineVisible() const
{
    return linestyle_.type_ != OD::LineStyle::None;
}


void uiLineSeries::setLineVisible( bool yn )
{
    if ( lineVisible() == yn )
	return;

    if ( yn )
	linestyle_.type_ = savedlinetype_;
    else
    {
	savedlinetype_ = linestyle_.type_;
	linestyle_.type_ = OD::LineStyle::None;
    }

    applyLineStyle();
    styleChanged();
}


// uiScatterSeries
uiScatterSeries::uiScatterSeries()
{
}


uiScatterSeries::~uiScatterSeries()
{
}


JKQTPXYGraph* uiScatterSeries::createGraph() const
{
    return new ODCalloutGraph<JKQTPXYScatterGraph>( *this );
}


void uiScatterSeries::applyStyle()
{
    uiXYChartSeries::applyStyle();
    applyMarkerStyle();
}


void uiScatterSeries::applyMarkerStyle()
{
    mDynamicCastGet(JKQTPXYScatterGraph*,scattergraph,graph_)
    if ( !scattergraph )
	return;

    QColor qfillcol, qbordercol;
    toQColor( qfillcol, color_, true );
    toQColor( qbordercol, bordercolor_ );
    const JKQTPGraphSymbols symbol = shape_==Square ? JKQTPFilledRect
						    : JKQTPFilledCircle;
    scattergraph->setSymbolType( symbol );
    scattergraph->setSymbolSize( markersize_ );
    scattergraph->setSymbolColor( qbordercol );
    scattergraph->setSymbolFillColor( qfillcol );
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
    if ( shape_ == shp )
	return;

    shape_ = shp;
    applyMarkerStyle();
    styleChanged();
}


void uiScatterSeries::setColor( OD::Color color )
{
    if ( color_ == color )
	return;

    color_ = color;
    applyMarkerStyle();
    styleChanged();
}


void uiScatterSeries::setBorderColor( OD::Color color )
{
    if ( bordercolor_ == color )
	return;

    bordercolor_ = color;
    applyMarkerStyle();
    styleChanged();
}


void uiScatterSeries::setMarkerSize( float size )
{
    if ( mIsEqual(markersize_,size,mDefEpsF) )
	return;

    markersize_ = size;
    applyMarkerStyle();
    styleChanged();
}


void uiScatterSeries::copyPoints( const uiScatterSeries& other )
{
    copyPointsFrom( other );
}


// uiBarSeries
uiBarSeries::uiBarSeries()
{
}


uiBarSeries::~uiBarSeries()
{
}


JKQTPXYGraph* uiBarSeries::createGraph() const
{
    auto* graph = new ODCalloutGraph<JKQTPBarVerticalGraph>( *this,
							     plotter() );
    graph->setWidth( 1. );
    graph->setLineColor( Qt::black );
    graph->setLineWidth( uiMain::getNrPointsFromPixels(sBarBorderWidth) );
    return graph;
}


void uiBarSeries::applyStyle()
{
    uiXYChartSeries::applyStyle();
    applyFillColor();
}


void uiBarSeries::applyFillColor()
{
    mDynamicCastGet(JKQTPBarVerticalGraph*,bargraph,graph_)
    if ( !bargraph )
	return;

    QColor qfillcol;
    toQColor( qfillcol, fillcolor_, true );
    bargraph->setFillColor( qfillcol );
}


void uiBarSeries::setFillColor( OD::Color color )
{
    if ( fillcolor_ == color )
	return;

    fillcolor_ = color;
    applyFillColor();
    styleChanged();
}


// uiAreaSeries
class ODAreaGraph : public JKQTPFilledCurveXGraph
{
public:

double hitTest( const QPointF&, QPointF*, QString*,
		JKQTPPlotElement::HitTestMode ) const override
{
    return JKQTP_NAN;
}


void draw( JKQTPEnhancedPainter& painter ) override
{
    const Interval<double> yrg( getYAxis()->getMin(), getYAxis()->getMax() );
    setBaseline( mIsUdf(fixedbase_) ? yrg.start_ : yrg.limitValue(fixedbase_) );
    JKQTPFilledCurveXGraph::draw( painter );
}

float	fixedbase_ = mUdf(float);

};


class ODAreaRangeGraph : public JKQTPFilledVerticalRangeGraph
{
public:

double hitTest( const QPointF&, QPointF*, QString*,
		JKQTPPlotElement::HitTestMode ) const override
{
    return JKQTP_NAN;
}

};


uiAreaSeries::uiAreaSeries( uiLineSeries* upper, uiLineSeries* lower )
    : uiChartSeries(true)
    , upperseries_(upper)
    , lowerseries_(lower)
{
}


uiAreaSeries::~uiAreaSeries()
{
    detachAllNotifiers();
    if ( chart_ )
	chart_->removeSeries( this );

    delete upperseries_;
    delete lowerseries_;
}


JKQTPPlotElement* uiAreaSeries::graph()
{
    return graph_;
}


void uiAreaSeries::makeGraph()
{
    chart_->addSeries( upperseries_ );
    if ( lowerseries_ )
    {
	chart_->addSeries( lowerseries_ );
	graph_ = new ODAreaRangeGraph;
    }
    else
    {
	auto* areagraph = new ODAreaGraph;
	areagraph->fixedbase_ = baseline_;
	graph_ = areagraph;
    }

    applyColumns();
}


void uiAreaSeries::clearGraph()
{
    deleteAndNullPtr( graph_ );
    chart_->removeSeries( upperseries_ );
    if ( lowerseries_ )
	chart_->removeSeries( lowerseries_ );
}


void uiAreaSeries::applyStyle()
{
    uiChartSeries::applyStyle();
    applyColor();
}


void uiAreaSeries::applyColumns()
{
    if ( !graph_ )
	return;

    graph_->setXColumn( upperseries_->xcol_ );
    graph_->setYColumn( upperseries_->ycol_ );
    mDynamicCastGet(JKQTPFilledVerticalRangeGraph*,rangegraph,graph_)
    if ( rangegraph && lowerseries_ )
	rangegraph->setYColumn2( lowerseries_->ycol_ );
}


void uiAreaSeries::applyVisibility()
{
    upperseries_->setVisible( visible_ );
    if ( lowerseries_ )
	lowerseries_->setVisible( visible_ );

    uiChartSeries::applyVisibility();
}


void uiAreaSeries::applyAxes()
{
    for ( auto* axis : axes_ )
    {
	upperseries_->attachAxis( axis );
	if ( lowerseries_ )
	    lowerseries_->attachAxis( axis );
    }

    uiChartSeries::applyAxes();
}


void uiAreaSeries::applyColor()
{
    mDynamicCastGet(JKQTPGraphLineAndFillStyleMixin*,fillstyle,graph_)
    if ( !fillstyle )
	return;

    fillstyle->setDrawLine( false );
    if ( color_ == OD::Color::NoColor() )
	return;

    QColor qcol;
    toQColor( qcol, color_, true );
    fillstyle->setFillColor( qcol );
}


OD::Color uiAreaSeries::color() const
{
    return color_;
}


void uiAreaSeries::setColor( OD::Color color )
{
    if ( color_ == color )
	return;

    color_ = color;
    applyColor();
    styleChanged();
}


void uiAreaSeries::setBaseline( float base )
{
    baseline_ = base;
    mDynamicCastGet(ODAreaGraph*,areagraph,graph_)
    if ( areagraph )
	areagraph->fixedbase_ = base;

    styleChanged();
}


OD::LineStyle uiAreaSeries::borderStyle() const
{
    return upperseries_->lineStyle();
}


void uiAreaSeries::setBorderStyle( const OD::LineStyle& ls, bool usetransp )
{
    upperseries_->setLineStyle( ls, usetransp );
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
    if ( !series || series == upperseries_ )
	return;

    uiChart* chart = chart_;
    detach();
    delete upperseries_;
    upperseries_ = series;
    attachTo( chart );
}


void uiAreaSeries::setLowerSeries( uiLineSeries* series )
{
    if ( series == lowerseries_ )
	return;

    uiChart* chart = chart_;
    detach();
    delete lowerseries_;
    lowerseries_ = series;
    attachTo( chart );
}


bool uiAreaSeries::pointsVisible() const
{
    return upperseries_->pointsVisible();
}


void uiAreaSeries::setPointsVisible( bool yn )
{
    upperseries_->setPointsVisible( yn );
}


bool uiAreaSeries::linesVisible() const
{
    return upperseries_->lineVisible();
}


void uiAreaSeries::setLinesVisible( bool yn )
{
    upperseries_->setLineVisible( yn );
}


void uiAreaSeries::initCallBacks()
{
}


// uiMarkerLineSeries
uiMarkerLineSeries::uiMarkerLineSeries( OD::Orientation orient )
    : orientation_(orient)
{
}


uiMarkerLineSeries::~uiMarkerLineSeries()
{
    detachAllNotifiers();
    if ( chart_ )
	chart_->removeSeries( this );
}


JKQTPPlotElement* uiMarkerLineSeries::graph()
{
    return graph_;
}


void uiMarkerLineSeries::makeGraph()
{
    if ( orientation_ == OD::Horizontal )
	graph_ = new JKQTPGeoInfiniteLine( plotter(), 0., value_, 1., 0. );
    else
	graph_ = new JKQTPGeoInfiniteLine( plotter(), value_, 0., 0., 1. );

    graph_->setTwoSided( true );
}


void uiMarkerLineSeries::clearGraph()
{
    deleteAndNullPtr( graph_ );
}


void uiMarkerLineSeries::applyStyle()
{
    uiChartSeries::applyStyle();
    applyLineStyle();
}


void uiMarkerLineSeries::applyValue()
{
    if ( !graph_ )
	return;

    if ( orientation_ == OD::Horizontal )
	graph_->setY( value_ );
    else
	graph_->setX( value_ );
}


void uiMarkerLineSeries::applyLineStyle()
{
    if ( !graph_ )
	return;

    QColor qcol;
    toQColor( qcol, linestyle_.color_, true );
    graph_->setLineColor( qcol );
    graph_->setLineWidth( uiMain::getNrPointsFromPixels(linestyle_.width_) );
    graph_->setLineStyle( sCast(Qt::PenStyle,linestyle_.type_) );
}


void uiMarkerLineSeries::setValue( float val )
{
    if ( mIsUdf(val) || val == value_ )
	return;

    value_ = val;
    requestRedraw();
    applyValue();
}


float uiMarkerLineSeries::value() const
{
    return value_;
}


void uiMarkerLineSeries::setLineStyle( const OD::LineStyle& ls, bool )
{
    if ( linestyle_ == ls )
	return;

    linestyle_ = ls;
    applyLineStyle();
    styleChanged();
}


OD::LineStyle uiMarkerLineSeries::lineStyle() const
{
    return linestyle_;
}


void uiMarkerLineSeries::initCallBacks()
{
}
