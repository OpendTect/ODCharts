/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uichartpolygon.h"

#include "chartutils.h"
#include "uichart.h"

#include "jkqtplotter/graphs/jkqtpgeoshapes.h"

#include <QColor>
#include <QPen>
#include <QPolygonF>


uiPolygonSeries::uiPolygonSeries()
    : uiChartSeries(false)
    , fillcolor_(OD::Color::Black())
{
}


uiPolygonSeries::~uiPolygonSeries()
{
    detachAllNotifiers();
    if ( chart_ )
	chart_->removeSeries( this );

    delete graph_;
}


void uiPolygonSeries::setPoints( const TypeSet<Geom::PointF>& pts )
{
    points_ = pts;
    applyPoints();
}


void uiPolygonSeries::setFillColor( const OD::Color& col )
{
    fillcolor_ = col;
    applyStyle();
}


void uiPolygonSeries::setBorderStyle( const OD::LineStyle& ls )
{
    borderstyle_ = ls;
    borderwidth_ = sCast(float,ls.width_);
    applyStyle();
}


void uiPolygonSeries::setBorderWidth( float width )
{
    borderwidth_ = width;
    applyStyle();
}


JKQTPPlotElement* uiPolygonSeries::graph()
{
    return graph_;
}


void uiPolygonSeries::makeGraph()
{
    graph_ = new JKQTPGeoPolygon( sCast(JKQTBasePlotter*,nullptr) );
    applyPoints();
    applyStyle();
}


void uiPolygonSeries::clearGraph()
{
    deleteAndNullPtr( graph_ );
}


void uiPolygonSeries::applyStyle()
{
    if ( !graph_ )
	return;

    uiChartSeries::applyStyle();
    QColor qcol;
    toQColor( qcol, fillcolor_, true );
    graph_->setFillColor( qcol );
    QPen qpen;
    toQPen( qpen, borderstyle_ );
    graph_->setLineColor( qpen.color() );
    graph_->setLineWidth( borderwidth_ );
    graph_->setLineStyle( qpen.style() );
    requestRedraw();
}


void uiPolygonSeries::applyPoints()
{
    if ( !graph_ )
	return;

    QPolygonF qpoly;
    for ( const auto& pt : points_ )
	qpoly.append( QPointF(pt.x_,pt.y_) );

    graph_->setPoints( qpoly );
    requestRedraw();
}
