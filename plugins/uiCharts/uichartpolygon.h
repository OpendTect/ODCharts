#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uichartsmod.h"

#include "draw.h"
#include "uichartseries.h"

class JKQTPGeoPolygon;

/*!\brief Closed polygon in axis values, filled and with a border */

mExpClass(uiCharts) uiPolygonSeries : public uiChartSeries
{
public:
				uiPolygonSeries();
				~uiPolygonSeries();

    void			setPoints(const TypeSet<Geom::PointF>&);
    void			setFillColor(const OD::Color&);
    void			setBorderStyle(const OD::LineStyle&);
    void			setBorderWidth(float);
				//<! In points, also below 1

    void			initCallBacks() override	{}

protected:
    JKQTPPlotElement*		graph() override;
    void			makeGraph() override;
    void			clearGraph() override;
    void			applyStyle() override;
    void			applyPoints();

    JKQTPGeoPolygon*		graph_ = nullptr;
    TypeSet<Geom::PointF>	points_;
    OD::Color			fillcolor_;
    OD::LineStyle		borderstyle_;
    float			borderwidth_ = 1.f;
};
