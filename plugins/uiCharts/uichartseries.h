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
#include "draw.h"
#include "enums.h"
#include "geometry.h"
#include "odcommonenums.h"
#include "typeset.h"
#include "uistring.h"

#include <functional>

class uiChart;
class uiChartAxis;
class JKQTBasePlotter;
class JKQTPDatastore;
class JKQTPGeoInfiniteLine;
class JKQTPPlotElement;
class JKQTPXYGraph;


mExpClass(uiCharts) uiChartSeries : public CallBacker
{
public:
    virtual			~uiChartSeries();

    void			attachAxis(uiChartAxis*);
    int				axisRef(OD::Orientation) const;
				//<! -1 when no axis of this orientation
    BufferString		name() const;
    void			setName(const char*);

    bool			isVisible() const;
    void			setVisible(bool);

    virtual void		initCallBacks() = 0;

protected:
				uiChartSeries(bool graphatbottom=false);
				//<! At the bottom: drawn below the other graphs

    virtual void		attachTo(uiChart*);
    virtual void		detach();
    virtual void		attachGraph();
    virtual void		detachGraph();
    virtual JKQTPPlotElement*	graph();
    virtual void		makeGraph()			{}
    virtual void		clearGraph()			{}
    virtual void		applyStyle();
    virtual void		applyName();
    virtual void		applyVisibility();
    virtual void		applyAxes();
    void			styleChanged();
    JKQTBasePlotter*		plotter() const;
    void			requestRedraw();

    BufferString		name_;
    bool			visible_ = true;
    const bool			graphatbottom_;
    ObjectSet<uiChartAxis>	axes_;
    uiChart*			chart_ = nullptr;

    friend class		uiChart;
};


mExpClass(uiCharts) uiXYChartSeries : public uiChartSeries
{ mODTextTranslationClass(uiXYChartSeries)
public:
    virtual		~uiXYChartSeries();

    void		clear();
    void		append(float x,float y);
    void		append(int sz,float* xarr,float* yarr);
    float		x(int idx) const;
    float		y(int idx) const;
    void		replace(int sz,const float* xarr,const float* yarr,
				float xshift=0.f,float yshift=0.f);
    bool		replace_x(int sz,const float* arr,float xshift=0.f);
    bool		replace_y(int sz,const float* arr,float yshift=0.f);
    void		setAll_Y(float);
    int			size() const;
    bool		isEmpty() const;
    bool		validIdx(int) const;
    void		setCalloutTxt(const char*,int nrdecx=2,int nrdecy=2);
    void		setCalloutLines(
			    const std::function<BufferString(double,double)>&);
			//<! Fills %3 of the callout text, lines end with \n
    bool		calloutsEnabled() const;
    BufferString	getCalloutText(double x,double y) const;
			//<! Value lines of the callout, one per line

    void		setPointLabelsVisible(bool yn);
    void		setPointLabelsFormat(const char* fmt);
    virtual void	initCallBacks() override;

    CNotifier<uiXYChartSeries,const Geom::PointF&>	pressed;
    CNotifier<uiXYChartSeries,const Geom::PointF&>	released;
    CNotifier<uiXYChartSeries,const Geom::PointF&>	clicked;
    CNotifier<uiXYChartSeries,const Geom::PointF&>	doubleClicked;
    CNotifier<uiXYChartSeries,const Geom::PointF&>	hoverOn;
    CNotifier<uiXYChartSeries,const Geom::PointF&>	hoverOff;

protected:
			uiXYChartSeries();

    BufferString	calloutTitle() const;

    void		attachTo(uiChart*) override;
    JKQTPPlotElement*	graph() override;
    void		makeGraph() override;
    void		clearGraph() override;
    void		applyName() override;
    virtual JKQTPXYGraph*	createGraph() const = 0;
    JKQTPDatastore&	store();
    const JKQTPDatastore&	store() const;
    void		moveColumns(JKQTPDatastore& from,JKQTPDatastore& to);
    void		copyPointsFrom(const uiXYChartSeries&);
    void		dataChanged();

    JKQTPDatastore&	ownstore_;
    size_t		xcol_ = 0;
    size_t		ycol_ = 0;
    JKQTPXYGraph*	graph_ = nullptr;
    bool		calloutsenabled_ = false;
    BufferString	callouttxt_;
    std::function<BufferString(double,double)>	calloutlines_;
    int			nrdecx_ = 2;
    int			nrdecy_ = 2;
    bool		pointlabelsvisible_ = false;
    BufferString	pointlabelsformat_;

    friend class	uiAreaSeries;
    friend class	ODChartFillx;
};


mExpClass(uiCharts) uiLineSeries : public uiXYChartSeries
{
public:
			uiLineSeries();
			~uiLineSeries();

    void		setLineStyle(const OD::LineStyle&,bool usetransp=false);
    OD::LineStyle	lineStyle() const;

    bool		pointsVisible() const;
    void		setPointsVisible(bool);

    bool		lineVisible() const;
    void		setLineVisible(bool);

    void		copyPoints(const uiLineSeries&);
    void		setCompressed(bool yn);
			//<! Skip points closer than a pixel, off for curves

protected:
    JKQTPXYGraph*	createGraph() const override;
    void		applyStyle() override;
    void		applyLineStyle();
    void		applyPointStyle();

    OD::LineStyle		linestyle_;
    bool			pointsvisible_ = false;
    bool			compressed_ = true;
    OD::LineStyle::Type		savedlinetype_ = OD::LineStyle::Solid;
};


mExpClass(uiCharts) uiScatterSeries : public uiXYChartSeries
{
public:
    enum MarkerShape	{ Circle, Square };
    mDeclareEnumUtils(MarkerShape)

			uiScatterSeries();
			~uiScatterSeries();

    MarkerShape		shape() const;
    OD::Color		color() const;
    OD::Color		borderColor() const;
    float		markerSize() const;

    void		setShape(MarkerShape);
    void		setColor(OD::Color);
    void		setBorderColor(OD::Color);
    void		setMarkerSize(float);

    void		copyPoints(const uiScatterSeries&);

protected:
    JKQTPXYGraph*	createGraph() const override;
    void		applyStyle() override;
    void		applyMarkerStyle();

    MarkerShape		shape_ = Circle;
    OD::Color		color_ = OD::Color::Black();
    OD::Color		bordercolor_ = OD::Color::Black();
    float		markersize_ = 5.f;
};


/*!\brief Vertical bars without space in between. The chart must be in a view
  before the series is added, as JKQTPlotter needs its plotter for the bars */

mExpClass(uiCharts) uiBarSeries : public uiXYChartSeries
{
public:
			uiBarSeries();
			~uiBarSeries();

    void		setFillColor(OD::Color);

protected:
    JKQTPXYGraph*	createGraph() const override;
    void		applyStyle() override;
    void		applyFillColor();

    OD::Color		fillcolor_ = OD::Color::Black();
};


mExpClass(uiCharts) uiAreaSeries : public uiChartSeries
{
public:
			uiAreaSeries(uiLineSeries*, uiLineSeries* lwr=nullptr);
			//<! Takes ownership of the line series
			~uiAreaSeries();

    void		setBorderStyle(const OD::LineStyle&,
				       bool usetransp=false);
    OD::LineStyle	borderStyle() const;

    OD::Color		color() const;
    void		setColor(OD::Color);
    void		setBaseline(float);

    uiLineSeries*	upperSeries() const;
    uiLineSeries*	lowerSeries() const;
    void		setUpperSeries(uiLineSeries*);
    void		setLowerSeries(uiLineSeries*);

    bool		pointsVisible() const;
    void		setPointsVisible(bool);

    bool		linesVisible() const;
    void		setLinesVisible(bool);

    void		initCallBacks() override;

protected:
    JKQTPPlotElement*	graph() override;
    void		makeGraph() override;
    void		clearGraph() override;
    void		applyStyle() override;
    void		applyVisibility() override;
    void		applyAxes() override;
    void		applyColor();
    void		applyColumns();

    uiLineSeries*		upperseries_;
    uiLineSeries*		lowerseries_;
    JKQTPXYGraph*		graph_ = nullptr;
    OD::Color			color_ = OD::Color::NoColor();
    float			baseline_ = mUdf(float);
};


//! Line over the whole plot width or height, at one value of the other axis

mExpClass(uiCharts) uiMarkerLineSeries : public uiChartSeries
{
public:
			uiMarkerLineSeries(
				OD::Orientation orient=OD::Horizontal);
			~uiMarkerLineSeries();

    void		setValue(float);
    float		value() const;

    void		setLineStyle(const OD::LineStyle&,bool usetransp=false);
    OD::LineStyle	lineStyle() const;

    void		initCallBacks() override;

protected:
    JKQTPPlotElement*	graph() override;
    void		makeGraph() override;
    void		clearGraph() override;
    void		applyStyle() override;
    void		applyValue();
    void		applyLineStyle();

    const OD::Orientation	orientation_;
    JKQTPGeoInfiniteLine*	graph_ = nullptr;
    float			value_ = 0.f;
    OD::LineStyle		linestyle_;
};
