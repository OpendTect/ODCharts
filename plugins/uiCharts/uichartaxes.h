#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uichartsmod.h"

#include "bufstring.h"
#include "bufstringset.h"
#include "draw.h"
#include "odcommonenums.h"
#include "uistring.h"

class uiChart;
class JKQTPCoordinateAxis;
class ODChartAxisGrid;


mExpClass(uiCharts) uiChartAxis : public CallBacker
{
public:
    virtual		~uiChartAxis();

    enum AxisType	{ NoAxis, Value, BarCategory, Category, DateTime,
			  LogValue };

    void		setTitleText(const char*);
    BufferString	titleText() const;
    void		setTitle(const uiString&);
    uiString		title() const;
    void		setTitleColor(OD::Color);

    void		setLineStyle(const OD::LineStyle&,bool usetransp=false);
    void		setGridStyle(const OD::LineStyle&,bool usetransp=false);
    void		setMinorGridStyle(const OD::LineStyle&,
					  bool usetransp=false);
    bool		lineVisible() const;
    void		setLineVisible(bool);
    bool		labelsVisible() const;
    void		setLabelsVisible(bool);

    OD::LineStyle	lineStyle() const;
    OD::LineStyle	getGridStyle() const;
    OD::LineStyle	getMinorGridStyle() const;

    bool		gridVisible() const;
    void		setGridLineVisible(bool);
    bool		minorGridVisible() const;
    void		setMinorGridLineVisible(bool);
    void		setZeroLineVisible(bool);

    OD::Orientation	orientation() const;

    void		setRange(const Interval<float>&);
    void		setRange(float min,float max);
    Interval<float>	range(bool fromplot=false) const;

    void		setReverse(bool yn);
    bool		reversed() const;

    void		setMinorTickCount(int);
    int			getMinorTickCount() const;

    void		setTickCount(int);
    int			getTickCount() const;

    virtual void	setDynamicTicks(float step,float anchor=0.f);
    float		getTickAnchor() const;
    float		getTickInterval() const;

    AxisType		type() const;

    CNotifier<uiChartAxis,const Interval<float>&>	rangeChanged;

protected:
			uiChartAxis(AxisType);

    void		setEdge(OD::Edge);
    void		attachTo(uiChart&,JKQTPCoordinateAxis&,int axisref);
    virtual void	detach();
    void		applySettings();
    virtual void	applyScale();
    virtual void	applyRange();
    void		setPaddedRange(const Interval<float>& rg,bool absolute);
    void		applyRangeFixed();
    virtual void	applyTicks();
    virtual void	applyLabelFormat()		{}
    void		applyTitle();
    void		applyDrawMode();
    void		applyLine();
    virtual void	applyGrid();
    void		applyZeroLine();
    void		removeZeroLine();
    void		requestRedraw();

    AxisType		type_;
    OD::Edge		edge_ = OD::Edge::Bottom;
    OD::Orientation	orientation_ = OD::Horizontal;
    uiChart*		chart_ = nullptr;
    JKQTPCoordinateAxis*	jkaxis_ = nullptr;
    int			axisref_ = -1;
    uiString		title_;
    OD::Color		titlecolor_ = OD::Color::Black();
    OD::LineStyle	linestyle_;
    OD::LineStyle	gridstyle_;
    OD::LineStyle	minorgridstyle_;
    bool		linevisible_ = true;
    bool		labelsvisible_ = true;
    bool		gridvisible_ = true;
    bool		minorgridvisible_ = true;
    bool		zerolinevisible_ = false;
    ODChartAxisGrid*	zeroline_ = nullptr;
    Interval<float>	range_;
    bool		reversed_ = false;
    int			tickcount_ = 5;
    int			minortickcount_ = 0;
    float		tickinterval_ = mUdf(float);
    float		tickanchor_ = mUdf(float);

    friend class	uiChart;
    friend class	uiChartSeries;
};


mExpClass(uiCharts) uiValueAxis : public uiChartAxis
{
public:
			uiValueAxis();
			~uiValueAxis();

    enum TickType	{ TicksDynamic, TicksFixed };

    void 		setLabelFormat(const char*);
    BufferString	labelFormat() const;

    void 		setTickType(TickType);
    void		setTickInterval(float);
    void		setDynamicTicks(float step,float anchor=0.f) override;
    void		setTickPositions(const TypeSet<float>&,
					 const BufferStringSet& labels);

    void		setAxisLimits(const Interval<float>&,bool include=true);
    void		setAxisLimits(float min,float max,bool include=true);

    void		snapRange(float min,float max);
    Interval<float>	getAxisLimits() const;
    void		applyNiceNumbers();

protected:
    void		detach() override;
    void		applyRange() override;
    void		applyTicks() override;
    void		applyLabelFormat() override;
    void		applyGrid() override;
    bool		hasFixedTicks() const;
    void		removeFixedGrid();

    Interval<float>	axislimits_;
    BufferString	labelformat_;
    TickType		ticktype_ = TicksFixed;
    TypeSet<float>	tickpos_;
    BufferStringSet	ticklabels_;
			//<! Explicit major ticks, override the tick type
    ODChartAxisGrid*	fixedgrid_ = nullptr;
			//<! Grid lines of the fixed ticks, owned
};


mExpClass(uiCharts) uiLogValueAxis : public uiChartAxis
{
public:
			uiLogValueAxis();
			~uiLogValueAxis();

    void 		setLabelFormat(const char*);
    BufferString	labelFormat() const;

    void		setBase(float);

protected:
    void		detach() override;
    void		applyScale() override;
    void		applyLabelFormat() override;

    BufferString	labelformat_;
    float		base_ = 10.f;
};
