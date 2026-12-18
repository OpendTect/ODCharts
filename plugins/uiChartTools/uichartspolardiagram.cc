/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uichartspolardiagram.h"

#include "angles.h"
#include "uichart.h"
#include "uichartaxes.h"
#include "uichartimage.h"
#include "uichartlabel.h"
#include "uichartseries.h"
#include "uirgbarray.h"

static const float sAxisMax = 1.45f;
static const int sNrCirclePts = 361;
static const OD::Color sCompassColor( 30, 80, 180 );
static const int sShadingSize = 160;
static const float sShadeDark = 150.f;
static const float sShadeBright = 245.f;


static Geom::PointF getPolarPos( float azimuth, float radius )
{
    const float rad = Angle::convert( Angle::UsrDeg, azimuth, Angle::Rad );
    return Geom::PointF( radius*cos(rad), radius*sin(rad) );
}


uiChartsPolarDiagram::uiChartsPolarDiagram( uiParent* p )
    : uiChartView(p,"Polar diagram")
    , valueChanged(this)
    , shadingimg_(*new uiRGBArray(true))
{
    shadingimg_.setSize( sShadingSize, sShadingSize );
    setPrefWidth( 250 );
    setPrefHeight( 250 );

    auto* chart = new uiChart;
    chart->displayLegend( false );
    chart->setMargins( 0, 0, 0, 0 );
    chart->setEqualAspect( true );
    setChart( chart );

    makeAxes();

    shading_ = new uiImageSeries;
    shading_->setRange( Interval<float>(-1.f,1.f), Interval<float>(-1.f,1.f) );
    chart->addSeries( shading_ );
    shading_->attachAxis( xaxis_ );
    shading_->attachAxis( yaxis_ );

    makeGrid();

    const OD::Color pointercol( 220, 40, 40 );
    ray_ = new uiLineSeries;
    ray_->setLineStyle( OD::LineStyle(OD::LineStyle::Solid,2,pointercol) );
    ray_->setPointsVisible( false );
    chart->addSeries( ray_ );
    ray_->attachAxis( xaxis_ );
    ray_->attachAxis( yaxis_ );

    pointer_ = new uiScatterSeries;
    pointer_->setShape( uiScatterSeries::Circle );
    pointer_->setColor( pointercol );
    pointer_->setBorderColor( OD::Color::White() );
    pointer_->setMarkerSize( 7.f );
    chart->addSeries( pointer_ );
    pointer_->attachAxis( xaxis_ );
    pointer_->attachAxis( yaxis_ );

    makeLabels();
    updatePointer();

    mAttachCB( mousePress, uiChartsPolarDiagram::mousePressCB );
    mAttachCB( mouseMove, uiChartsPolarDiagram::mouseMoveCB );
    mAttachCB( mouseRelease, uiChartsPolarDiagram::mouseReleaseCB );
}


uiChartsPolarDiagram::~uiChartsPolarDiagram()
{
    detachAllNotifiers();
    deepErase( labels_ );
    deepErase( gridseries_ );
    deleteAndNullPtr( pointer_ );
    deleteAndNullPtr( ray_ );
    deleteAndNullPtr( shading_ );
    delete &shadingimg_;

    uiChart* polarchart = chart();
    setChart( nullptr );
    delete polarchart;
}


void uiChartsPolarDiagram::makeAxes()
{
    xaxis_ = new uiValueAxis;
    yaxis_ = new uiValueAxis;
    for ( auto* axis : { xaxis_, yaxis_ } )
    {
	axis->setRange( -sAxisMax, sAxisMax );
	axis->setLineVisible( false );
	axis->setLabelsVisible( false );
	axis->setGridLineVisible( false );
	axis->setMinorGridLineVisible( false );
    }

    chart()->addAxis( xaxis_, OD::Edge::Bottom );
    chart()->addAxis( yaxis_, OD::Edge::Left );
}


void uiChartsPolarDiagram::makeGrid()
{
    const OD::LineStyle ls( OD::LineStyle::Solid, 1, OD::Color(200,200,200) );
    const OD::LineStyle mainls( OD::LineStyle::Solid, 1,
				OD::Color(150,150,150) );
    const OD::LineStyle horizonls( OD::LineStyle::Solid, 2,
				   OD::Color(80,80,80) );
    TypeSet<float> xvals, yvals;
    for ( int iring=1; iring<=3; iring++ )
    {
	const float radius = iring / 3.f;
	xvals.setEmpty();
	yvals.setEmpty();
	for ( int idx=0; idx<sNrCirclePts; idx++ )
	{
	    const float azimuth = idx * 360.f / (sNrCirclePts-1);
	    const Geom::PointF pos = getPolarPos( azimuth, radius );
	    xvals += pos.x_;
	    yvals += pos.y_;
	}

	auto* ring = new uiLineSeries;
	ring->replace( xvals.size(), xvals.arr(), yvals.arr() );
	ring->setLineStyle( iring==3 ? horizonls : ls );
	ring->setCompressed( false );
	gridseries_ += ring;
    }

    for ( int azimuth=0; azimuth<360; azimuth+=30 )
    {
	const Geom::PointF pos = getPolarPos( sCast(float,azimuth), 1.f );
	auto* spoke = new uiLineSeries;
	spoke->append( 0.f, 0.f );
	spoke->append( pos.x_, pos.y_ );
	spoke->setLineStyle( azimuth%90==0 ? mainls : ls );
	gridseries_.insertAt( spoke, 0 );
    }

    for ( auto* series : gridseries_ )
    {
	series->setPointsVisible( false );
	chart()->addSeries( series );
	series->attachAxis( xaxis_ );
	series->attachAxis( yaxis_ );
    }
}


void uiChartsPolarDiagram::makeLabels()
{
    const OD::Color azimuthcol( 100, 100, 100 );
    for ( int azimuth=0; azimuth<360; azimuth+=30 )
    {
	const Geom::PointF pos = getPolarPos( sCast(float,azimuth), 1.06f );
	Alignment::HPos hpos = Alignment::HCenter;
	if ( pos.x_ > 0.01f )
	    hpos = Alignment::Left;
	else if ( pos.x_ < -0.01f )
	    hpos = Alignment::Right;

	Alignment::VPos vpos = Alignment::VCenter;
	if ( pos.y_ > 0.01f )
	    vpos = Alignment::Bottom;
	else if ( pos.y_ < -0.01f )
	    vpos = Alignment::Top;

	const Alignment al( hpos, vpos );
	if ( azimuth == 0 )
	    addLabel( tr("N"), pos, al, sCompassColor );
	else if ( azimuth == 90 )
	    addLabel( tr("E"), pos, al, sCompassColor );
	else if ( azimuth == 180 )
	    addLabel( tr("S"), pos, al, sCompassColor );
	else if ( azimuth == 270 )
	    addLabel( tr("W"), pos, al, sCompassColor );
	else
	    addLabel( toUiString("%1°").arg(azimuth), pos, al, azimuthcol );
    }

    const OD::Color dipcol( 150, 50, 50 );
    for ( int iring=0; iring<=3; iring++ )
    {
	const Geom::PointF pos = getPolarPos( 135.f, iring/3.f );
	addLabel( toUiString("%1°").arg(90-iring*30),
		  Geom::PointF(pos.x_+0.02f,pos.y_-0.02f),
		  mAlignment(Left,Top), dipcol );
    }
}


void uiChartsPolarDiagram::addLabel( const uiString& txt,
				     const Geom::PointF& pos,
				     const Alignment& al, const OD::Color& col )
{
    auto* label = new uiChartLabel( chart(), txt, pointer_ );
    label->setAnchor( pos, al );
    label->setTextColor( col );
    labels_ += label;
}


void uiChartsPolarDiagram::setValues( float azimuth, float dip )
{
    if ( azimuth >= 0.f && azimuth <= 360.f )
	azimuth_ = azimuth;

    if ( dip >= 0.f && dip <= 90.f )
	dip_ = dip;

    updatePointer();
}


void uiChartsPolarDiagram::getValues( float* azimuth, float* dip ) const
{
    *azimuth = azimuth_;
    *dip = dip_;
}


void uiChartsPolarDiagram::updatePointer()
{
    const Geom::PointF pos = getPolarPos( azimuth_, 1.f - dip_/90.f );
    pointer_->replace( 1, &pos.x_, &pos.y_ );
    const float rayx[] = { 0.f, pos.x_ };
    const float rayy[] = { 0.f, pos.y_ };
    ray_->replace( 2, rayx, rayy );
    updateShading();
}


void uiChartsPolarDiagram::updateShading()
{
    const Geom::PointF azdir = getPolarPos( azimuth_, 1.f );
    const float diprad = Angle::convert( Angle::Deg, dip_, Angle::Rad );
    const float lx = cos(diprad) * azdir.x_;
    const float ly = cos(diprad) * azdir.y_;
    const float lz = sin(diprad);
    const float step = 2.f / sShadingSize;
    for ( int iy=0; iy<sShadingSize; iy++ )
    {
	const float y = 1.f - (iy+0.5f)*step;
	for ( int ix=0; ix<sShadingSize; ix++ )
	{
	    const float x = -1.f + (ix+0.5f)*step;
	    const float r = Math::Sqrt( x*x + y*y );
	    if ( r > 1.f )
	    {
		shadingimg_.set( ix, iy, OD::Color::NoColor() );
		continue;
	    }

	    const float elev = (1.f-r) * M_PI_2f;
	    const float hor = r > 0.f ? cos(elev) / r : 0.f;
	    const float lit = mMAX( hor*(x*lx+y*ly) + sin(elev)*lz, 0.f );
	    const float shade = sShadeDark + lit*(sShadeBright-sShadeDark);
	    const int gray = mNINT32( shade );
	    shadingimg_.set( ix, iy, OD::Color(gray,gray,gray) );
	}
    }

    shading_->setImage( shadingimg_ );
}


void uiChartsPolarDiagram::setFromPosition( const Geom::PointF& pixpos )
{
    const Geom::PointF pos = chart()->mapToValue( pixpos, pointer_ );
    const float radius = Math::Sqrt( pos.x_*pos.x_ + pos.y_*pos.y_ );
    if ( radius > 1.f )
	return;

    if ( radius > 0.f )
    {
	const float rad = Math::Atan2( pos.y_, pos.x_ );
	azimuth_ = Angle::convert( Angle::Rad, rad, Angle::UsrDeg );
    }

    dip_ = (1.f - radius) * 90.f;
    updatePointer();
    valueChanged.trigger();
}


void uiChartsPolarDiagram::mousePressCB( CallBacker* cb )
{
    if ( mouseButton() != OD::LeftButton || keyModifier() != OD::NoButton )
	return;

    mCBCapsuleUnpack(const Geom::PointF&,pos,cb);
    mousedown_ = true;
    setFromPosition( pos );
}


void uiChartsPolarDiagram::mouseMoveCB( CallBacker* cb )
{
    if ( !mousedown_ )
	return;

    mCBCapsuleUnpack(const Geom::PointF&,pos,cb);
    setFromPosition( pos );
}


void uiChartsPolarDiagram::mouseReleaseCB( CallBacker* )
{
    mousedown_ = false;
}
