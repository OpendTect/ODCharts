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

mExpClass(uiChartTools) uiChartsDirectionalPlot : public uiDirectionalPlotBase
						, public uiChartView
{ mODTextTranslationClass(uiChartsDirectionalPlot)
public:
				uiChartsDirectionalPlot(uiParent*,const Setup&);
				~uiChartsDirectionalPlot();

    uiObject*			uiobj() override	{ return this; }
    void			setData(const Stats::DirectionalData&) override;
    Setup&			setup() override	{ return setup_; }
    const Stats::DirectionalData& data() const override	{ return data_; }
    void			setNrEquicircles(int) override;
    void			showColTabItem(bool) override;
    void			showScaleItem(bool) override;
    void			setHighlighted(const TypeSet<int>&) override;
    int				curSector() const override
				{ return cursector_; }
    void			getMousePosInfo(int& count,float& angle,
						float& pos) override;
    const NotifierAccess&	sectorPickedNotifier() override
				{ return sectorPicked; }
    const NotifierAccess&	mouseMovedNotifier() override
				{ return mouseMove; }

    Notifier<uiChartsDirectionalPlot> sectorPicked;

protected:

    Setup			setup_;
    Stats::DirectionalData	data_;
    TypeSet<int>		highlightidxs_;
    ColTab::Sequence		colseq_;
    int				maxcount_ = 0;
    Interval<float>		valrg_;
    int				nrequicircles_ = 3;
    int				cursector_ = -1;
    int				selsector_ = -1;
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
    void			gatherInfo();
    void			drawData();
    void			drawSectorParts(bool isvals);
    void			drawScatter();
    void			drawSelection();
    void			setWedge(uiPolygonSeries&,int isect,
					 const Interval<float>& rrg) const;
    void			addSeries(uiChartSeries*);
    bool			getPolarPos(const Geom::PointF& pixpos,
					    float& r,float& azimuth);

    void			mouseMoveCB(CallBacker*);
    void			mouseReleaseCB(CallBacker*);
};
