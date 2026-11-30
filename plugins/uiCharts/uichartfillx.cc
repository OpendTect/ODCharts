/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uichartfillx.h"
#include "uichart.h"
#include "uichartseries.h"
#include "uigradientimg.h"

#include <QImage>

mDefineEnumUtils( uiChartFillx, FillDir, "Fill direction" )
    { "Left", "Right", nullptr };

mDefineEnumUtils( uiChartFillx, FillType, "Fill type" )
    { "None", "Color", "Gradient", nullptr };


class ODChartFillx
{
public:
				ODChartFillx()		{}
				~ODChartFillx()		{}

    uiChart*			chart_ = nullptr;
    ObjectSet<uiLineSeries>	lines_;
    ObjectSet<uiLineSeries>	baselines_;
    uiVertGradientImg*		gradientimg_ = nullptr;
    float			baseline_ = mUdf(float);
    OD::Color			color_ = OD::Color::NoColor();
    uiChartFillx::FillDir	filldir_ = uiChartFillx::Left;
    uiChartFillx::FillType	filltype_ = uiChartFillx::NoFill;
};


uiChartFillx::uiChartFillx()
    : odfillx_(new ODChartFillx)
{
}


uiChartFillx::~uiChartFillx()
{
    detachAllNotifiers();
    delete odfillx_;
}


void uiChartFillx::addTo( uiChart* chart,
			  const ObjectSet<uiLineSeries>& lines,
			  FillDir fdir )
{
    odfillx_->chart_ = chart;
    odfillx_->lines_ = lines;
    setFillDir( fdir, false );
    setBaseLine( mUdf(float), false );
    mAttachCB( chart->plotAreaChanged, uiChartFillx::updateCB );
    mAttachCB( chart->needsRedraw, uiChartFillx::updateCB );
}


void uiChartFillx::addTo( uiChart* chart, const ObjectSet<uiLineSeries>& lines,
			  OD::Color col, FillDir fdir )
{
    addTo( chart, lines, fdir );
    setFillType( ColorFill, false );
    setColor( col );
}


void uiChartFillx::setFillDir( uiChartFillx::FillDir fdir, bool update )
{
    odfillx_->filldir_ = fdir;
    if ( update )
	updateCB( nullptr );
}


uiChartFillx::FillDir uiChartFillx::fillDir() const
{
    return odfillx_->filldir_;
}


void uiChartFillx::setFillType( FillType ftype, bool update )
{
    odfillx_->filltype_ = ftype;
    if ( update )
	updateCB( nullptr );
}


uiChartFillx::FillType uiChartFillx::fillType() const
{
    return odfillx_->filltype_;
}


void uiChartFillx::setColor( OD::Color col, bool update )
{
    odfillx_->color_ = col;
    if ( update )
	updateCB( nullptr );
}


OD::Color uiChartFillx::color() const
{
    return odfillx_->color_;
}


void uiChartFillx::setGradientImg( uiVertGradientImg* vimg, bool update )
{
    deleteAndNullPtr( odfillx_->gradientimg_ );
    odfillx_->gradientimg_ = vimg;
    if ( update )
	updateCB( nullptr );
}


uiVertGradientImg* uiChartFillx::gradientImg() const
{
    return odfillx_->gradientimg_;
}


void uiChartFillx::setBaseLine( float base, bool update )
{
    odfillx_->baseline_ = base;
    odfillx_->baselines_.setEmpty();
    if ( update )
	updateCB( nullptr );
}


void uiChartFillx::setBaseLineSeriesEmpty( bool update )
{
    odfillx_->baselines_.setEmpty();
    if ( update )
	updateCB( nullptr );
}


float uiChartFillx::baseLineValue() const
{
    return odfillx_->baseline_;
}


void uiChartFillx::setBaseLine( const ObjectSet<uiLineSeries>& lines,
				bool update )
{
    if ( !lines.isEmpty() )
    {
	odfillx_->baseline_ = mUdf(float);
	odfillx_->baselines_ = lines;
    }

    if ( update )
	updateCB( nullptr );
}


bool uiChartFillx::hasBaseLineSeries() const
{
    return !odfillx_->baselines_.isEmpty();
}


void uiChartFillx::updateCB( CallBacker* )
{
}


// uiVertGradientImg
uiVertGradientImg::uiVertGradientImg()
    : qimg_(new QImage)
{}


uiVertGradientImg::~uiVertGradientImg()
{
    delete qimg_;
}
