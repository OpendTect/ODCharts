#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uichartsmod.h"

#include "uichartseries.h"

class JKQTPImage;
class uiRGBArray;

/*!\brief Image in a chart, stretched over a range of axis values and drawn
  below the other series */

mExpClass(uiCharts) uiImageSeries : public uiChartSeries
{
public:
				uiImageSeries();
				~uiImageSeries();

    void			setImage(const uiRGBArray&);
    void			setRange(const Interval<float>& xrg,
					 const Interval<float>& yrg);

    void			initCallBacks() override	{}

protected:
    JKQTPPlotElement*		graph() override;
    void			makeGraph() override;
    void			clearGraph() override;
    void			applyImage();

    JKQTPImage*			graph_ = nullptr;
    uiRGBArray&			image_;
    Interval<float>		xrg_;
    Interval<float>		yrg_;
};
