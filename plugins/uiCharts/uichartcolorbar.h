#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uichartsmod.h"

#include "coltabsequence.h"
#include "ranges.h"
#include "uichartseries.h"

class ODColorBarGraph;

/*!\brief Color bar below the horizontal axis. The color sequence covers the
  color range, the rest of the axis gets the first or the last color */

mExpClass(uiCharts) uiColorBarSeries : public uiChartSeries
{
public:
				uiColorBarSeries();
				~uiColorBarSeries();

    void			setSequence(const ColTab::Sequence&);
    void			setColorRange(const Interval<float>&);

    const ColTab::Sequence&	sequence() const	{ return sequence_; }
    const Interval<float>&	colorRange() const	{ return colorrg_; }

    void			initCallBacks() override	{}

protected:
    JKQTPPlotElement*		graph() override;
    void			makeGraph() override;
    void			clearGraph() override;

    ODColorBarGraph*		graph_ = nullptr;
    ColTab::Sequence		sequence_;
    Interval<float>		colorrg_;
};
