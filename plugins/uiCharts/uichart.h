#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uichartsmod.h"

#include "bufstring.h"
#include "callback.h"
#include "color.h"
#include "commondefs.h"
#include "geometry.h"
#include "odcommonenums.h"

class uiChartAxis;
class uiChartSeries;
class i_chartMsgHandler;
class JKQTBasePlotter;
class JKQTPCoordinateAxis;
class JKQTPDatastore;
class JKQTPlotter;
class Timer;

mExpClass(uiCharts) uiChart : public CallBacker
{
public:
				uiChart();
    virtual			~uiChart();

    void			addAxis(uiChartAxis*,OD::Edge);
    void			addSeries(uiChartSeries*);
    OD::Color			backgroundColor() const;
    void			displayLegend(bool);
    void			setLegendPos(OD::Edge);
    Geom::PointF		mapToPosition(const Geom::PointF&,
					      uiChartSeries* series=nullptr);
    Geom::PointF		mapToValue(const Geom::PointF&,
					   uiChartSeries* series=nullptr);
    Geom::RectI			margins() const;
    int				numAxes(OD::Orientation) const;
    Geom::RectF			plotArea() const;
    uiChartAxis*		getAxis(OD::Orientation,int);
    void			removeAllAxes(OD::Orientation,
					      uiChartSeries* series=nullptr);
    void			removeAllSeries();
    void			removeAxis(uiChartAxis*);
    void			removeSeries(uiChartSeries*);
    void			setAcceptHoverEvents(bool);
    void			setBackgroundColor(const OD::Color&);
    void			setBottomLine(bool yn);
				//<! Line along the bottom of the plot area
    bool			hasBottomLine() const	{ return bottomline_; }
    void			setEqualAspect(bool yn);
				//<! Same scale on X and Y
    void			setAspectRatio(double);
    void			setMargins(int l,int t,int r,int b);
    void			setPlotArea(const Geom::RectF&);
    void			setTitle(const char*);
    void			setTitle(const uiString&);
    void			setTitleBold(bool);
    void			setTitleFontSize(int nrpoints);
    BufferString		title() const;

    Notifier<uiChart>		plotAreaChanged;
    Notifier<uiChart>		needsRedraw;

protected:
    ObjectSet<uiChartAxis>	axes_;
    ObjectSet<uiChartSeries>	series_;
    JKQTPDatastore&		datastore_;
    JKQTPlotter*		plotwidget_ = nullptr;
    JKQTBasePlotter*		plotter_ = nullptr;

    void			axisRangeChgCB(CallBacker*);
    void			attachPlotter(JKQTPlotter&);
    void			detachPlotter();
    void			applySettings();
    void			seriesDataChanged();
    void			seriesStyleChanged();
    void			requestRedraw();
				//<! One redraw when back in the event loop
    void			redrawTimerCB(CallBacker*);
    void			attachAxisToPlotter(uiChartAxis&);
    bool			isAxisRefUsed(OD::Orientation,int ref) const;
    void			getJKAxes(const uiChartSeries*,
					  JKQTPCoordinateAxis*& xaxis,
					  JKQTPCoordinateAxis*& yaxis) const;
    void			setRangeFixed(bool hor,bool ver);
				//<! Axes the mouse may not zoom or pan
    bool			isRangeFixed(OD::Orientation) const;
    void			zoomChangedInPlot();
				//<! After the user zoomed or panned

    friend class		i_chartMsgHandler;
    friend class		uiChartView;
    friend class		uiChartAxis;
    friend class		uiChartSeries;
    friend class		uiXYChartSeries;

private:
    void			applyTitle();
    void			applyLegend();
    void			applyLegendPos();
    void			applyMargins();
    void			applyBackground();
    void			applyEqualAspect();

    i_chartMsgHandler*		msghandler_ = nullptr;
    Timer&			redrawtimer_;
    bool			redrawpending_ = false;
    bool			fixedhor_ = false;
    bool			fixedver_ = false;
    BufferString		title_;
    bool			titlebold_ = false;
    int				titlefontsize_ = mUdf(int);
    OD::Color			bgcolor_ = OD::Color::White();
    bool			legendvisible_ = true;
    bool			bottomline_ = false;
    bool			equalaspect_ = false;
    double			aspectratio_ = 1.;
    OD::Edge			legendpos_ = OD::Edge::Top;
    Geom::RectI			margins_;
    int				framewidth_ = 0;
    Geom::RectF			plotarea_;
};
