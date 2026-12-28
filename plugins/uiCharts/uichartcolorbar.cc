/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uichartcolorbar.h"

#include "chartutils.h"
#include "uichart.h"

#include "jkqtplotter/jkqtpbaseplotter.h"
#include "jkqtplotter/jkqtpcoordinateaxes.h"
#include "jkqtplotter/jkqtpgraphsbase.h"

#include <QLinearGradient>

static const int sBarHeight = 20;
static const int sBarSpacing = 4;
static const int sNrColorSteps = 255;


class ODColorBarGraph : public JKQTPPlotElement
{
public:

ODColorBarGraph( JKQTBasePlotter* plt, const uiColorBarSeries& series )
    : JKQTPPlotElement(plt)
    , series_(series)
{
}


void draw( JKQTPEnhancedPainter& ) override
{
}


void drawKeyMarker( JKQTPEnhancedPainter&, const QRectF& ) override
{
}


bool getXMinMax( double&, double&, double& ) override
{
    return false;
}


bool getYMinMax( double&, double&, double& ) override
{
    return false;
}


QColor getKeyLabelColor() const override
{
    return Qt::black;
}


void getOutsideSize( JKQTPEnhancedPainter&, int& left, int& right, int& top,
		     int& bottom ) override
{
    left = right = top = 0;
    bottom = sBarHeight + sBarSpacing;
}


void drawOutside( JKQTPEnhancedPainter& painter, QRect, QRect, QRect,
		  QRect bottomrect ) override
{
    const JKQTPCoordinateAxis* xaxis = getXAxis();
    const Interval<float>& colorrg = series_.colorRange();
    const double startpx = xaxis->x2p( colorrg.start_ );
    const double stoppx = xaxis->x2p( colorrg.stop_ );
    QLinearGradient gradient( startpx, 0., stoppx, 0. );
    for ( int idx=0; idx<=sNrColorSteps; idx++ )
    {
	const float pos = sCast(float,idx) / sNrColorSteps;
	QColor qcol;
	toQColor( qcol, series_.sequence().color(pos) );
	gradient.setColorAt( pos, qcol );
    }

    const QRect bar = bottomrect.adjusted( 0, sBarSpacing, 0, 0 );
    painter.save();
    painter.setClipRect( bar );
    painter.fillRect( bar, gradient );
    painter.setPen( QPen(Qt::green,2.) );
    painter.drawLine( QLineF(startpx,bar.top(),startpx,bar.bottom()) );
    painter.drawLine( QLineF(stoppx,bar.top(),stoppx,bar.bottom()) );
    painter.restore();
}

protected:

    const uiColorBarSeries&	series_;
};


uiColorBarSeries::uiColorBarSeries()
    : colorrg_(0.f,1.f)
{
}


uiColorBarSeries::~uiColorBarSeries()
{
    detachAllNotifiers();
    if ( chart_ )
	chart_->removeSeries( this );
}


void uiColorBarSeries::setSequence( const ColTab::Sequence& seq )
{
    sequence_ = seq;
    requestRedraw();
}


void uiColorBarSeries::setColorRange( const Interval<float>& colorrg )
{
    colorrg_ = colorrg;
    requestRedraw();
}


JKQTPPlotElement* uiColorBarSeries::graph()
{
    return graph_;
}


void uiColorBarSeries::makeGraph()
{
    graph_ = new ODColorBarGraph( plotter(), *this );
}


void uiColorBarSeries::clearGraph()
{
    deleteAndNullPtr( graph_ );
}
