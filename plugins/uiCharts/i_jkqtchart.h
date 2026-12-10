#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uichart.h"

#include "jkqtplotter/jkqtpbaseplotter.h"

//! Helper class for JKQTBasePlotter to relay Qt's messages.

QT_BEGIN_NAMESPACE

class i_chartMsgHandler : public QObject
{
Q_OBJECT
friend class uiChart;

protected:
i_chartMsgHandler( uiChart* chart, JKQTBasePlotter* plotter )
    : chart_(chart)
    , plotter_(plotter)
{
    connect( plotter_, &JKQTBasePlotter::plotScalingRecalculated,
	     this, &i_chartMsgHandler::plotScalingRecalculated );
    connect( plotter_, &JKQTBasePlotter::zoomChangedLocally,
	     this, &i_chartMsgHandler::zoomChangedLocally );
}

public:

~i_chartMsgHandler()
{}

private:

    uiChart*		chart_;
    JKQTBasePlotter*	plotter_;

private slots:

void plotScalingRecalculated()
{
    chart_->plotAreaChanged.trigger();
}


void zoomChangedLocally( double, double, double, double, JKQTBasePlotter* )
{
    chart_->zoomChangedInPlot();
}

};

QT_END_NAMESPACE
