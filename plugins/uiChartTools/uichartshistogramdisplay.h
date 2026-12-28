#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uicharttoolsmod.h"

#include "uichartsfunctiondisplay.h"
#include "uihistogramdisplay.h"

class uiBarSeries;
class uiChartLabel;
class uiColorBarSeries;
class uiMarkerLineSeries;
class uiPolygonSeries;

/*!\brief JKQtPlotter version of the histogram display */

mExpClass(uiChartTools) uiChartsHistogramDisplay
					: public uiChartsFunctionDisplay
					, public uiHistogramDisplayBase
{
public:
				uiChartsHistogramDisplay(uiParent*,
					const uiFuncDispBase::Setup&,
					bool withheader=false);
				~uiChartsHistogramDisplay();

    Geom::PointF		mapToPosition(const Geom::PointF&,
					      bool y2=false) override;
    Geom::PointF		mapToValue(const Geom::PointF&,
					   bool y2=false) override;

    void			addButton(uiToolButton* button) override;

    void			draw() override;

protected:

    struct VerticalLineSeries
    {
	uiMarkerLineSeries*	line_ = nullptr;
	uiChartLabel*		label_ = nullptr;
    };

    uiBarSeries&		bars_;
    ObjectSet<VerticalLineSeries> verticallineseries_;
    ObjectSet<uiPolygonSeries>	shades_;
    uiMarkerLineSeries*		xmarkline_ = nullptr;
    uiMarkerLineSeries*		ymarkline_ = nullptr;
    uiChartLabel*		cornerlabel_ = nullptr;
    uiColorBarSeries*		colorbar_ = nullptr;
    bool			onlinecursor_ = false;

    void			verticalLineAdded(
					const OD::LineStyle& linestyle)
				    override;
    void			drawVerticalLine(int lineidx) override;
    void			drawShadedRanges() override;
    void			drawColorBar() override;
    void			setCornerText(const uiString& text) override;
    void			drawMarkLines() override;
    void			drawMarkLine(uiMarkerLineSeries*& series,
					     float value,OD::Orientation);
    uiMarkerLineSeries*		addLineSeries(const OD::LineStyle& linestyle,
					      OD::Orientation);

    void			leftPressedCB(CallBacker*);
    void			leftReleasedCB(CallBacker*);
    void			doubleClickedCB(CallBacker*);
    void			cursorCB(CallBacker*);
};
