/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uichartfillx.h"
#include "uichart.h"
#include "uichartseries.h"
#include "uigradientimg.h"
#include "chartutils.h"

#include "jkqtplotter/jkqtpbaseplotter.h"
#include "jkqtplotter/jkqtpcoordinateaxes.h"
#include "jkqtplotter/jkqtpdatastorage.h"
#include "jkqtplotter/graphs/jkqtpfilledcurve.h"

#include <QImage>
#include <QPainterPath>
#include <QTransform>

mDefineEnumUtils( uiChartFillx, FillDir, "Fill direction" )
    { "Left", "Right", nullptr };

mDefineEnumUtils( uiChartFillx, FillType, "Fill type" )
    { "None", "Color", "Gradient", nullptr };


class ODChartFillxSeries;

class ODChartFillx
{
public:
				ODChartFillx()		{}
				~ODChartFillx();

    static const JKQTPXYGraph*	graphOf(const uiLineSeries&);

    uiChart*			chart_ = nullptr;
    ObjectSet<uiLineSeries>	lines_;
    ObjectSet<uiLineSeries>	baselines_;
    ODChartFillxSeries*		series_ = nullptr;
    uiVertGradientImg*		gradientimg_ = nullptr;
    float			baseline_ = mUdf(float);
    OD::Color			color_ = OD::Color::NoColor();
    uiChartFillx::FillDir	filldir_ = uiChartFillx::Left;
    uiChartFillx::FillType	filltype_ = uiChartFillx::NoFill;
};


//! Fills all parts of a log to the track edge, a value or other logs

class ODChartFillxGraph : public JKQTPFilledCurveYGraph
{
public:

ODChartFillxGraph( ODChartFillx& fillx )
    : fillx_(fillx)
{
    setDrawLine( false );
}


double hitTest( const QPointF&, QPointF*, QString*,
		JKQTPPlotElement::HitTestMode ) const override
{
    return JKQTP_NAN;
}


void draw( JKQTPEnhancedPainter& painter ) override
{
    if ( !parent || fillx_.lines_.isEmpty() )
	return;

    const JKQTPXYGraph* firstgraph =
		ODChartFillx::graphOf( *fillx_.lines_.first() );
    if ( !firstgraph )
	return;

    setXAxis( firstgraph->getXAxisRef() );
    setYAxis( firstgraph->getYAxisRef() );
    QBrush brush;
    if ( !getBrush(brush) )
	return;

    const bool isleft = fillx_.filldir_ == uiChartFillx::Left;
    const double leftpx = parent->getInternalPlotBorderLeft();
    const double rightpx = leftpx + parent->getPlotWidth();
    const JKQTPCoordinateAxis* xaxis = getXAxis();
    const float baseval = fillx_.baseline_;
    const bool usebaseval = !mIsUdf(baseval) &&
			    baseval >= xaxis->getMin() &&
			    baseval <= xaxis->getMax();
    painter.save();
    if ( usebaseval )
    {
	setBaseline( baseval );
	setFillMode( TwoColorFilling );
	setFillBrush( isleft ? brush : QBrush(Qt::NoBrush) );
	fillStyleBelow().setFillBrush( isleft ? QBrush(Qt::NoBrush) : brush );
    }
    else
    {
	setBaseline( xaxis->p2x(isleft ? leftpx : rightpx) );
	setFillMode( SingleFilling );
	setFillBrush( brush );
	if ( !fillx_.baselines_.isEmpty() )
	    painter.setClipPath( otherSide(isleft ? rightpx : leftpx),
				 Qt::IntersectClip );
    }

    for ( const auto* line : fillx_.lines_ )
    {
	const JKQTPXYGraph* linegraph = ODChartFillx::graphOf( *line );
	if ( !linegraph )
	    continue;

	setXColumn( linegraph->getXColumn() );
	setYColumn( linegraph->getYColumn() );
	JKQTPFilledCurveYGraph::draw( painter );
    }

    painter.restore();
}

protected:

bool getBrush( QBrush& brush )
{
    if ( fillx_.filltype_ == uiChartFillx::ColorFill )
    {
	if ( fillx_.color_ == OD::Color::NoColor() )
	    return false;

	QColor qcol;
	toQColor( qcol, fillx_.color_ );
	brush = QBrush( qcol );
	return true;
    }

    uiVertGradientImg* gradientimg = fillx_.gradientimg_;
    const double height = parent->getPlotHeight();
    if ( fillx_.filltype_ != uiChartFillx::GradientFill || !gradientimg ||
	 height < 1. )
	return false;

    const double toppx = parent->getInternalPlotBorderTop();
    const JKQTPCoordinateAxis* yaxis = getYAxis();
    StepInterval<float> zrg( yaxis->p2x(toppx), yaxis->p2x(toppx+height),
			     0.f );
    zrg.sort();
    zrg.step_ = zrg.width() / height;
    gradientimg->updateImg( zrg );
    brush = QBrush( gradientimg->qImage() );
    brush.setTransform( QTransform::fromTranslate(0.,toppx) );
    return true;
}


QPainterPath otherSide( double edgepx ) const
{
    QPainterPath path;
    const JKQTPDatastore* ds = parent->getDatastore();
    for ( const auto* line : fillx_.baselines_ )
    {
	const JKQTPXYGraph* graph = ODChartFillx::graphOf( *line );
	if ( !graph )
	    continue;

	const JKQTPCoordinateAxis* xaxis = graph->getXAxis();
	const JKQTPCoordinateAxis* yaxis = graph->getYAxis();
	const size_t xcol = graph->getXColumn();
	const size_t ycol = graph->getYColumn();
	const size_t nrrows = ds->getRows( xcol );
	if ( nrrows < 2 )
	    continue;

	for ( size_t idx=0; idx<nrrows; idx++ )
	{
	    const QPointF pt( xaxis->x2p(ds->get(xcol,idx)),
			      yaxis->x2p(ds->get(ycol,idx)) );
	    if ( idx == 0 )
		path.moveTo( pt );
	    else
		path.lineTo( pt );
	}

	const double lastpx = yaxis->x2p( ds->get(ycol,nrrows-1) );
	const double firstpx = yaxis->x2p( ds->get(ycol,0) );
	path.lineTo( edgepx, lastpx );
	path.lineTo( edgepx, firstpx );
	path.closeSubpath();
    }

    return path;
}

    ODChartFillx&		fillx_;
};


//! Keeps the fill graph in the chart, like a series

class ODChartFillxSeries : public uiChartSeries
{
public:

ODChartFillxSeries( ODChartFillx& fillx )
    : uiChartSeries(true)
    , graph_(*new ODChartFillxGraph(fillx))
{
}


~ODChartFillxSeries()
{
    detachAllNotifiers();
    if ( chart_ )
	chart_->removeSeries( this );

    delete &graph_;
}


void initCallBacks() override
{
}


void redraw()
{
    requestRedraw();
}

protected:

JKQTPPlotElement* graph() override
{
    return &graph_;
}

    ODChartFillxGraph&		graph_;
};


ODChartFillx::~ODChartFillx()
{
    delete series_;
    delete gradientimg_;
}


const JKQTPXYGraph* ODChartFillx::graphOf( const uiLineSeries& line )
{
    return line.graph_;
}


uiChartFillx::uiChartFillx()
    : odfillx_(new ODChartFillx)
{
}


uiChartFillx::~uiChartFillx()
{
    detachAllNotifiers();
    delete odfillx_;
}


void uiChartFillx::addTo( uiChart* chart,
			  const ObjectSet<uiLineSeries>& lines,
			  FillDir fdir )
{
    deleteAndNullPtr( odfillx_->series_ );
    odfillx_->chart_ = chart;
    odfillx_->lines_ = lines;
    setFillDir( fdir, false );
    setBaseLine( mUdf(float), false );
    if ( !chart )
	return;

    odfillx_->series_ = new ODChartFillxSeries( *odfillx_ );
    chart->addSeries( odfillx_->series_ );
}


void uiChartFillx::addTo( uiChart* chart, const ObjectSet<uiLineSeries>& lines,
			  OD::Color col, FillDir fdir )
{
    addTo( chart, lines, fdir );
    setFillType( ColorFill, false );
    setColor( col );
}


void uiChartFillx::setFillDir( uiChartFillx::FillDir fdir, bool update )
{
    odfillx_->filldir_ = fdir;
    if ( update )
	updateCB( nullptr );
}


uiChartFillx::FillDir uiChartFillx::fillDir() const
{
    return odfillx_->filldir_;
}


void uiChartFillx::setFillType( FillType ftype, bool update )
{
    odfillx_->filltype_ = ftype;
    if ( update )
	updateCB( nullptr );
}


uiChartFillx::FillType uiChartFillx::fillType() const
{
    return odfillx_->filltype_;
}


void uiChartFillx::setColor( OD::Color col, bool update )
{
    odfillx_->color_ = col;
    if ( update )
	updateCB( nullptr );
}


OD::Color uiChartFillx::color() const
{
    return odfillx_->color_;
}


void uiChartFillx::setGradientImg( uiVertGradientImg* vimg, bool update )
{
    if ( vimg != odfillx_->gradientimg_ )
    {
	delete odfillx_->gradientimg_;
	odfillx_->gradientimg_ = vimg;
    }

    if ( update )
	updateCB( nullptr );
}


uiVertGradientImg* uiChartFillx::gradientImg() const
{
    return odfillx_->gradientimg_;
}


void uiChartFillx::setBaseLine( float base, bool update )
{
    odfillx_->baseline_ = base;
    odfillx_->baselines_.setEmpty();
    if ( update )
	updateCB( nullptr );
}


void uiChartFillx::setBaseLineSeriesEmpty( bool update )
{
    odfillx_->baselines_.setEmpty();
    if ( update )
	updateCB( nullptr );
}


float uiChartFillx::baseLineValue() const
{
    return odfillx_->baseline_;
}


void uiChartFillx::setBaseLine( const ObjectSet<uiLineSeries>& lines,
				bool update )
{
    if ( !lines.isEmpty() )
    {
	odfillx_->baseline_ = mUdf(float);
	odfillx_->baselines_ = lines;
    }

    if ( update )
	updateCB( nullptr );
}


bool uiChartFillx::hasBaseLineSeries() const
{
    return !odfillx_->baselines_.isEmpty();
}


void uiChartFillx::updateCB( CallBacker* )
{
    if ( odfillx_->series_ )
	odfillx_->series_->redraw();
}


// uiVertGradientImg
uiVertGradientImg::uiVertGradientImg()
    : qimg_(new QImage)
{}


uiVertGradientImg::~uiVertGradientImg()
{
    delete qimg_;
}
