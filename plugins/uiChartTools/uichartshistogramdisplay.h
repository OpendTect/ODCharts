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

    int				addVerticalLine(const OD::LineStyle&,
						bool draggable=false) override;
    void			setVerticalLine(int lineidx,
						float value) override;
    void			setVerticalLineText(int lineidx,
						    const uiString& text,
						    Alignment::HPos) override;
    void			setShadedRanges(
				    const TypeSet<Interval<float>>&) override;
    void			setColorBar(const ColTab::Sequence&,
				    const Interval<float>& colorrg) override;
    void			addButton(uiToolButton*) override;

    void			draw() override;

protected:

    struct VerticalLine
    {
	uiMarkerLineSeries*	series_ = nullptr;
	uiChartLabel*		label_ = nullptr;
	Alignment::HPos		textside_ = Alignment::Left;
	bool			hastext_ = false;
	bool			draggable_ = false;
	float			value_ = mUdf(float);
    };

    uiBarSeries&		bars_;
    ObjectSet<VerticalLine>	verticallines_;
    ObjectSet<uiPolygonSeries>	shades_;
    TypeSet<Interval<float>>	shadedrgs_;
    uiMarkerLineSeries*		xmarkline_ = nullptr;
    uiMarkerLineSeries*		ymarkline_ = nullptr;
    uiChartLabel*		cornerlabel_ = nullptr;
    uiColorBarSeries*		colorbar_ = nullptr;
    bool			onlinecursor_ = false;

    void			setCornerText(const uiString&) override;
    void			drawMarkLines() override;
    void			drawMarkLine(uiMarkerLineSeries*&,float value,
					     OD::Orientation);
    void			drawVerticalLine(VerticalLine&);
    void			drawShadedRanges();
    uiMarkerLineSeries*		addLineSeries(const OD::LineStyle&,
					      OD::Orientation);

    void			leftPressedCB(CallBacker*);
    void			leftReleasedCB(CallBacker*);
    void			doubleClickedCB(CallBacker*);
    void			cursorCB(CallBacker*);
};
