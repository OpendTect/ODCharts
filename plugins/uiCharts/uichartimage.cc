/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uichartimage.h"

#include "uichart.h"
#include "uirgbarray.h"

#include "jkqtplotter/graphs/jkqtpimage.h"

#include <QImage>


uiImageSeries::uiImageSeries()
    : uiChartSeries(true)
    , image_(*new uiRGBArray(true))
    , xrg_(0.f,1.f)
    , yrg_(0.f,1.f)
{
}


uiImageSeries::~uiImageSeries()
{
    detachAllNotifiers();
    if ( chart_ )
	chart_->removeSeries( this );

    delete graph_;
    delete &image_;
}


void uiImageSeries::setImage( const uiRGBArray& img )
{
    image_.qImage() = img.qImage();
    applyImage();
}


void uiImageSeries::setRange( const Interval<float>& xrg,
			      const Interval<float>& yrg )
{
    xrg_ = xrg;
    yrg_ = yrg;
    xrg_.sort();
    yrg_.sort();
    applyImage();
}


JKQTPPlotElement* uiImageSeries::graph()
{
    return graph_;
}


void uiImageSeries::makeGraph()
{
    graph_ = new JKQTPImage( plotter() );
    applyImage();
}


void uiImageSeries::clearGraph()
{
    deleteAndNullPtr( graph_ );
}


void uiImageSeries::applyImage()
{
    if ( !graph_ )
	return;

    graph_->setX( xrg_.start_ );
    graph_->setY( yrg_.start_ );
    graph_->setWidth( xrg_.width() );
    graph_->setHeight( yrg_.width() );
    graph_->setImage( image_.qImage() );
    requestRedraw();
}
