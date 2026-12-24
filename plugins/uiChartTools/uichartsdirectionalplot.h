#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uicharttoolsmod.h"

#include "coltabsequence.h"
#include "uichartview.h"
#include "uidirectionalplotbase.h"

class uiChartLabel;
class uiChartSeries;
class uiImageSeries;
class uiLineSeries;
class uiPolygonSeries;
class uiScatterSeries;
class uiValueAxis;

/*!\brief JKQtPlotter version of the directional plot: rose diagrams, scatter
  and value plots around a compass */

mExpClass(uiChartTools) uiChartsDirectionalPlot : public uiChartView
						, public uiDirectionalPlotBase
{ mODTextTranslationClass(uiChartsDirectionalPlot)
public:
				uiChartsDirectionalPlot(uiParent*,const Setup&);
				~uiChartsDirectionalPlot();

    uiObject*			uiobj() override	{ return this; }
    void			showColTabItem(bool) override;
    void			showScaleItem(bool) override;
    const NotifierAccess&	mouseMovedNotifier() override
				{ return mouseMove; }

protected:

    void			dataChanged() override;
    void			highlightChanged() override { drawData(); }
    void			nrEquicirclesChanged() override { makeGrid(); }
    bool			getMousePolarPos(float& relradius,
						 float& azimuth) override;

    ColTab::Sequence		colseq_;
    Geom::PointF		mousepos_;
    bool			hasmousepos_ = false;

    uiValueAxis*		xaxis_ = nullptr;
    uiValueAxis*		yaxis_ = nullptr;
    uiLineSeries*		outercircle_ = nullptr;
    ObjectSet<uiLineSeries>	gridseries_;
    ObjectSet<uiPolygonSeries>	wedges_;
    uiPolygonSeries*		selwedge_ = nullptr;
    uiScatterSeries*		markers_ = nullptr;
    uiScatterSeries*		hlmarkers_ = nullptr;
    ObjectSet<uiChartLabel>	labels_;
    bool			showscale_ = true;
    ObjectSet<uiChartSeries>	scaleseries_;
    ObjectSet<uiChartLabel>	scalelabels_;
    bool			showcoltab_ = true;
    uiImageSeries*		coltabimg_ = nullptr;
    uiPolygonSeries*		coltabframe_ = nullptr;
    ObjectSet<uiLineSeries>	coltabticks_;
    ObjectSet<uiChartLabel>	coltablabels_;

    void			makeAxes();
    void			makeGrid();
    void			makeLabels();
    void			makeHeader();
    void			makeScale();
    void			drawColTab();
    void			updateAxisRange();
    uiChartLabel*		addLabel(const uiString&,const Geom::PointF&,
					 const Alignment&);
    void			drawData();
    void			drawSectorParts(bool isvals);
    void			drawScatter();
    void			drawSelection();
    void			setWedge(uiPolygonSeries&,int isect,
					 const Interval<float>& rrg) const;
    void			addSeries(uiChartSeries*);

    void			mouseMoveCB(CallBacker*);
    void			mouseReleaseCB(CallBacker*);
};
