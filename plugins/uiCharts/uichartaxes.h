#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uichartsmod.h"

#include "bufstring.h"
#include "draw.h"
#include "odcommonenums.h"
#include "uistring.h"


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

    OD::Orientation	orientation() const;

    void		setRange(const Interval<float>&);
    void		setRange(float min,float max);
    Interval<float>	range() const;

    void		setReverse(bool yn);
    bool		reversed() const;

    void		setMinorTickCount(int);
    int			getMinorTickCount() const;

    void		setTickCount(int);
    int			getTickCount() const;

    void		setDynamicTicks(float step,float anchor=0.f);
    float		getTickAnchor() const;
    float		getTickInterval() const;

    AxisType		type() const;

    CNotifier<uiChartAxis,const Interval<float>&>	rangeChanged;

protected:
			uiChartAxis(AxisType);

    void		setOrientation(OD::Orientation);

    AxisType		type_;
    OD::Orientation	orientation_ = OD::Horizontal;
    uiString		title_;
    OD::Color		titlecolor_ = OD::Color::Black();
    OD::LineStyle	linestyle_;
    OD::LineStyle	gridstyle_;
    OD::LineStyle	minorgridstyle_;
    bool		linevisible_ = true;
    bool		labelsvisible_ = true;
    bool		gridvisible_ = true;
    bool		minorgridvisible_ = false;
    Interval<float>	range_;
    bool		reversed_ = false;
    int			tickcount_ = 5;
    int			minortickcount_ = 0;
    float		tickinterval_ = mUdf(float);
    float		tickanchor_ = mUdf(float);

    friend class	uiChart;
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

    void		setAxisLimits(const Interval<float>&,bool include=true);
    void		setAxisLimits(float min,float max,bool include=true);

    void		snapRange(float min,float max);
    Interval<float>	getAxisLimits() const;
    void		applyNiceNumbers();

protected:
    Interval<float>	axislimits_;
    BufferString	labelformat_;
    TickType		ticktype_ = TicksFixed;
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
    BufferString	labelformat_;
    float		base_ = 10.f;
};
