/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uichartsfunctiondisplayserver.h"
#include "uichartsdirectionalplot.h"
#include "uichartsfunctiondisplay.h"
#include "uichartshistogramdisplay.h"
#include "uichartspolardiagram.h"

uiChartsFunctionDisplayServer::uiChartsFunctionDisplayServer()
    : uiFunctionDisplayServer()
{}


uiChartsFunctionDisplayServer::~uiChartsFunctionDisplayServer()
{}


uiFuncDispBase*
	uiChartsFunctionDisplayServer::createFunctionDisplay( uiParent* p,
					const uiFuncDispBase::Setup& su )
{
    return new uiChartsFunctionDisplay( p, su );
}


uiFuncDrawerBase*
	uiChartsFunctionDisplayServer::createFunctionDrawer( uiParent* p,
					const uiFuncDrawerBase::Setup& su )
{
    return new uiChartsFunctionDrawer( p, su );
}


uiMultiFuncDispBase*
	uiChartsFunctionDisplayServer::createMultiFunctionDisplay( uiParent* p,
					const uiMultiFuncDispBase::Setup& su )
{
    return new uiChartsMultiFunctionDisplay( p, su );
}


uiPolarDiagramBase*
	uiChartsFunctionDisplayServer::createPolarDiagram( uiParent* p )
{
    return new uiChartsPolarDiagram( p );
}


uiDirectionalPlotBase* uiChartsFunctionDisplayServer::createDirectionalPlot(
		uiParent* p, const uiDirectionalPlotBase::Setup& su )
{
    return new uiChartsDirectionalPlot( p, su );
}


uiHistogramDisplayBase* uiChartsFunctionDisplayServer::createHistogramDisplay(
		uiParent* p, const uiFuncDispBase::Setup& su, bool withheader )
{
    return new uiChartsHistogramDisplay( p, su, withheader );
}
