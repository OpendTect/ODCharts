/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uichartsdirectionalplot.h"

#include "angles.h"
#include "dataclipper.h"
#include "uichart.h"
#include "uichartaxes.h"
#include "uichartimage.h"
#include "uichartlabel.h"
#include "uichartpolygon.h"
#include "uichartseries.h"
#include "uirgbarray.h"
#include "uistrings.h"

static const float sAxisMax = 1.15f;
static const int sNrCirclePts = 361;
static const float sArcStep = 2.f;
static const float sWedgeBorderWidth = 0.5f;
static const int sMaxBorderedParts = 16;
static const float sScaleAzimuth = 135.f;
static const float sScaleStart = 1.1f;
static const float sScaleStop = M_SQRT2f - 0.1f;
static const int sColTabImgSize = 256;
static const int sNrColTabTicks = 5;
static const float sColTabX = 1.3f;
static const float sColTabWidth = 0.08f;
static const float sColTabHalfHeight = 0.9f;
static const float sColTabTickLength = 0.03f;
static const float sColTabAxisMax = 1.75f;


static Geom::PointF getUsrPos( float azimuth, float radius )
{
    const float rad = Angle::convert( Angle::UsrDeg, azimuth, Angle::Rad );
    return Geom::PointF( radius*cos(rad), radius*sin(rad) );
}


uiChartsDirectionalPlot::uiChartsDirectionalPlot( uiParent* p,
						  const Setup& su )
    : uiChartView(p,"Directional plot")
    , sectorPicked(this)
    , setup_(su)
{
    setPrefWidth( setup_.prefsize_.width() );
    setPrefHeight( setup_.prefsize_.height() );
    setStretch( 2, 2 );
    setHoverToolTip( false );
    const ColTab::Sequence* seq = ColTab::SM().getAny( "Directional Plot" );
    if ( seq )
	colseq_ = *seq;

    auto* chart = new uiChart;
    chart->displayLegend( false );
    chart->setMargins( 0, 0, 0, 0 );
    chart->setEqualAspect( true );
    setChart( chart );

    makeAxes();
    makeGrid();
    makeLabels();
    makeHeader();
    makeScale();

    mAttachCB( mouseMove, uiChartsDirectionalPlot::mouseMoveCB );
    mAttachCB( mouseRelease, uiChartsDirectionalPlot::mouseReleaseCB );
}


uiChartsDirectionalPlot::~uiChartsDirectionalPlot()
{
    detachAllNotifiers();
    deepErase( labels_ );
    deepErase( scalelabels_ );
    deepErase( coltablabels_ );
    deepErase( coltabticks_ );
    deepErase( scaleseries_ );
    deleteAndNullPtr( coltabimg_ );
    deleteAndNullPtr( coltabframe_ );
    deepErase( wedges_ );
    deepErase( gridseries_ );
    deleteAndNullPtr( selwedge_ );
    deleteAndNullPtr( markers_ );
    deleteAndNullPtr( hlmarkers_ );
    deleteAndNullPtr( outercircle_ );

    uiChart* plotchart = chart();
    setChart( nullptr );
    delete plotchart;
}


void uiChartsDirectionalPlot::makeAxes()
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


void uiChartsDirectionalPlot::addSeries( uiChartSeries* series )
{
    chart()->addSeries( series );
    series->attachAxis( xaxis_ );
    series->attachAxis( yaxis_ );
}


void uiChartsDirectionalPlot::makeGrid()
{
    deepErase( gridseries_ );
    TypeSet<float> xvals, yvals;
    const float dr = 1.f / (nrequicircles_+1);
    for ( int iring=0; iring<=nrequicircles_; iring++ )
    {
	const bool isouter = iring == nrequicircles_;
	const float radius = isouter ? 1.f : dr*(iring+1);
	xvals.setEmpty();
	yvals.setEmpty();
	for ( int idx=0; idx<sNrCirclePts; idx++ )
	{
	    const float azimuth = idx * 360.f / (sNrCirclePts-1);
	    const Geom::PointF pos = getUsrPos( azimuth, radius );
	    xvals += pos.x_;
	    yvals += pos.y_;
	}

	if ( isouter && outercircle_ )
	    continue;

	auto* ring = new uiLineSeries;
	ring->replace( xvals.size(), xvals.arr(), yvals.arr() );
	ring->setLineStyle( isouter ? setup_.circlels_ : setup_.equils_ );
	ring->setCompressed( false );
	ring->setPointsVisible( false );
	if ( isouter )
	    outercircle_ = ring;
	else
	    gridseries_ += ring;

	addSeries( ring );
    }

    if ( setup_.type_ == Setup::Scatter )
	return;

    for ( int isect=0; isect<data_.nrSectors(); isect++ )
    {
	const float azimuth = data_.angle( isect, Angle::UsrDeg, 1 );
	const Geom::PointF pos = getUsrPos( azimuth, 1.f );
	auto* spoke = new uiLineSeries;
	spoke->append( 0.f, 0.f );
	spoke->append( pos.x_, pos.y_ );
	spoke->setLineStyle( setup_.sectorls_ );
	spoke->setPointsVisible( false );
	gridseries_ += spoke;
	addSeries( spoke );
    }
}


void uiChartsDirectionalPlot::makeLabels()
{
    const uiString txts[] = { uiStrings::sNorth(true), uiStrings::sEast(true),
			      uiStrings::sSouth(true), uiStrings::sWest(true) };
    const Alignment als[] = { mAlignment(HCenter,Bottom),
			      mAlignment(Left,VCenter),
			      mAlignment(HCenter,Top),
			      mAlignment(Right,VCenter) };
    for ( int idx=0; idx<4; idx++ )
	labels_ += addLabel( txts[idx], getUsrPos(idx*90.f,1.04f), als[idx] );
}


uiChartLabel* uiChartsDirectionalPlot::addLabel( const uiString& txt,
						 const Geom::PointF& pos,
						 const Alignment& al )
{
    auto* label = new uiChartLabel( chart(), txt, outercircle_ );
    label->setAnchor( pos, al );
    return label;
}


void uiChartsDirectionalPlot::makeHeader()
{
    if ( !setup_.nameforval_.isEmpty() )
	labels_ += addLabel( toUiString(setup_.nameforval_),
			     Geom::PointF(-sAxisMax,sAxisMax),
			     mAlignment(Left,Top) );

    if ( !setup_.hdrannot_.isEmpty() )
	labels_ += addLabel( toUiString(setup_.hdrannot_),
			     Geom::PointF(sAxisMax,sAxisMax),
			     mAlignment(Right,Top) );
}


void uiChartsDirectionalPlot::makeScale()
{
    const Geom::PointF startpt = getUsrPos( sScaleAzimuth, sScaleStart );
    const Geom::PointF endpt = getUsrPos( sScaleAzimuth, sScaleStop );
    auto* line = new uiLineSeries;
    line->append( startpt.x_, startpt.y_ );
    line->append( endpt.x_, endpt.y_ );
    line->setPointsVisible( false );
    scaleseries_ += line;

    const float arcradius = sScaleStop - sScaleStart;
    auto* arc = new uiLineSeries;
    for ( float az=sScaleAzimuth-15.f; az<=sScaleAzimuth+15.f; az+=sArcStep )
    {
	const Geom::PointF pos = getUsrPos( az, arcradius );
	arc->append( startpt.x_+pos.x_, startpt.y_+pos.y_ );
    }

    arc->setPointsVisible( false );
    arc->setCompressed( false );
    scaleseries_ += arc;

    auto* origin = new uiScatterSeries;
    origin->setShape( uiScatterSeries::Circle );
    origin->setColor( OD::Color::Black() );
    origin->setMarkerSize( 5.f );
    origin->append( startpt.x_, startpt.y_ );
    scaleseries_ += origin;
    for ( auto* series : scaleseries_ )
	addSeries( series );

    const char* nm = setup_.nameforpos_.isEmpty() ? "Values"
					: setup_.nameforpos_.buf();
    scalelabels_ += addLabel( uiString::empty(),
			      Geom::PointF(startpt.x_+0.02f,startpt.y_),
			      mAlignment(Left,Bottom) );
    scalelabels_ += addLabel( uiString::empty(),
			      Geom::PointF(endpt.x_+0.02f,endpt.y_),
			      mAlignment(Left,Bottom) );
    scalelabels_ += addLabel( toUiString(nm),
			      Geom::PointF(endpt.x_,endpt.y_-0.08f),
			      mAlignment(Right,Top) );
}


void uiChartsDirectionalPlot::drawColTab()
{
    deleteAndNullPtr( coltabimg_ );
    deleteAndNullPtr( coltabframe_ );
    deepErase( coltablabels_ );
    deepErase( coltabticks_ );
    updateAxisRange();
    if ( setup_.type_ != Setup::Vals )
	return;

    uiRGBArray img( false );
    img.setSize( 1, sColTabImgSize );
    for ( int idx=0; idx<sColTabImgSize; idx++ )
    {
	const float relpos = (idx+0.5f) / sColTabImgSize;
	img.set( 0, idx, colseq_.color(relpos) );
    }

    const Interval<float> xrg( sColTabX, sColTabX+sColTabWidth );
    const Interval<float> yrg( -sColTabHalfHeight, sColTabHalfHeight );
    coltabimg_ = new uiImageSeries;
    coltabimg_->setRange( xrg, yrg );
    coltabimg_->setImage( img );
    coltabimg_->setVisible( showcoltab_ );
    addSeries( coltabimg_ );

    TypeSet<Geom::PointF> pts;
    pts += Geom::PointF( xrg.start_, yrg.start_ );
    pts += Geom::PointF( xrg.stop_, yrg.start_ );
    pts += Geom::PointF( xrg.stop_, yrg.stop_ );
    pts += Geom::PointF( xrg.start_, yrg.stop_ );
    coltabframe_ = new uiPolygonSeries;
    coltabframe_->setPoints( pts );
    coltabframe_->setFillColor( OD::Color::NoColor() );
    coltabframe_->setBorderStyle( OD::LineStyle() );
    coltabframe_->setBorderWidth( sWedgeBorderWidth );
    coltabframe_->setVisible( showcoltab_ );
    addSeries( coltabframe_ );

    const OD::LineStyle tickls( OD::LineStyle::Solid, 1, OD::Color::Black() );
    for ( int idx=0; idx<sNrColTabTicks; idx++ )
    {
	const float relpos = sCast(float,idx) / (sNrColTabTicks-1);
	const float y = yrg.start_ + relpos*yrg.width();
	auto* tick = new uiLineSeries;
	tick->append( xrg.stop_, y );
	tick->append( xrg.stop_+sColTabTickLength, y );
	tick->setLineStyle( tickls );
	tick->setPointsVisible( false );
	tick->setVisible( showcoltab_ );
	coltabticks_ += tick;
	addSeries( tick );

	const float val = valrg_.start_ + relpos*valrg_.width();
	const Geom::PointF labelpos( xrg.stop_+2.f*sColTabTickLength, y );
	auto* label = addLabel( toUiString(val,0,'g',4), labelpos,
				mAlignment(Left,VCenter) );
	label->show( showcoltab_ );
	coltablabels_ += label;
    }
}


void uiChartsDirectionalPlot::updateAxisRange()
{
    const bool withcoltab = showcoltab_ && setup_.type_ == Setup::Vals;
    const float xmax = withcoltab ? sColTabAxisMax : sAxisMax;
    xaxis_->setRange( -sAxisMax, xmax );
    chart()->setAspectRatio( (xmax+sAxisMax) / (2.f*sAxisMax) );
}


void uiChartsDirectionalPlot::showScaleItem( bool yn )
{
    showscale_ = yn;
    for ( auto* series : scaleseries_ )
	series->setVisible( yn );

    for ( auto* label : scalelabels_ )
	label->show( yn );
}


void uiChartsDirectionalPlot::showColTabItem( bool yn )
{
    showcoltab_ = yn;
    if ( coltabimg_ )
	coltabimg_->setVisible( yn );

    if ( coltabframe_ )
	coltabframe_->setVisible( yn );

    for ( auto* tick : coltabticks_ )
	tick->setVisible( yn );

    for ( auto* label : coltablabels_ )
	label->show( yn );

    updateAxisRange();
}


void uiChartsDirectionalPlot::setNrEquicircles( int nrcircles )
{
    nrequicircles_ = nrcircles;
    makeGrid();
}


void uiChartsDirectionalPlot::setData( const Stats::DirectionalData& dird )
{
    data_ = dird;
    highlightidxs_.erase();
    cursector_ = selsector_ = -1;
    gatherInfo();
    makeGrid();
    drawData();
    drawSelection();
    drawColTab();
    if ( scalelabels_.size() > 1 )
    {
	scalelabels_[0]->setText(
			toUiString(data_.setup_.usrposrg_.start_) );
	scalelabels_[1]->setText(
			toUiString(data_.setup_.usrposrg_.stop_) );
    }
}


void uiChartsDirectionalPlot::gatherInfo()
{
    maxcount_ = 0;
    TypeSet<float> vals;
    for ( int isect=0; isect<data_.nrSectors(); isect++ )
    {
	const Stats::SectorData& sd = *data_[isect];
	int curcount = 0;
	for ( int ipart=0; ipart<sd.size(); ipart++ )
	{
	    const Stats::SectorPartData& spd = sd[ipart];
	    if ( spd.count_ )
	    {
		vals += spd.val_;
		curcount += spd.count_;
	    }
	}

	if ( curcount > maxcount_ )
	    maxcount_ = curcount;
    }

    DataClipSampler dcs( vals.size() );
    dcs.add( vals.arr(), vals.size() );
    valrg_ = dcs.getRange( setup_.clipratio_ );
}


void uiChartsDirectionalPlot::drawData()
{
    deepErase( wedges_ );
    deleteAndNullPtr( markers_ );
    deleteAndNullPtr( hlmarkers_ );
    switch ( setup_.type_ )
    {
	case Setup::Scatter:
	    drawScatter();
	    break;
	case Setup::Vals:
	    drawSectorParts( true );
	    break;
	case Setup::Rose:
	    drawSectorParts( false );
	    break;
    }
}


void uiChartsDirectionalPlot::setWedge( uiPolygonSeries& wedge, int isect,
					const Interval<float>& rrg ) const
{
    const float az0 = data_.angle( isect, Angle::UsrDeg, -1 );
    float az1 = data_.angle( isect, Angle::UsrDeg, 1 );
    if ( az1 < az0 )
	az1 += 360.f;

    const int nrsteps = mMAX( mNINT32((az1-az0)/sArcStep), 1 );
    const float daz = (az1-az0) / nrsteps;
    TypeSet<Geom::PointF> pts;
    for ( int idx=0; idx<=nrsteps; idx++ )
	pts += getUsrPos( az0+idx*daz, rrg.stop_ );

    if ( rrg.start_ > 0.f )
    {
	for ( int idx=nrsteps; idx>=0; idx-- )
	    pts += getUsrPos( az0+idx*daz, rrg.start_ );
    }
    else
	pts += Geom::PointF( 0.f, 0.f );

    wedge.setPoints( pts );
}


void uiChartsDirectionalPlot::drawSectorParts( bool isvals )
{
    const bool usecount = !isvals || setup_.docount_;
    if ( usecount && maxcount_ < 1 )
	return;

    for ( int isect=0; isect<data_.nrSectors(); isect++ )
    {
	const Stats::SectorData& sd = *data_[isect];
	if ( sd.isEmpty() )
	    continue;

	const bool reversepos = sd.first().pos_ > sd.last().pos_;
	for ( int ipart=0; ipart<sd.size(); ipart++ )
	{
	    const Stats::SectorPartData& spd = sd[ipart];
	    if ( spd.count_ < 1 )
		continue;

	    Interval<float> rrg( 0.f, 1.f );
	    if ( usecount )
		rrg.stop_ = sCast(float,spd.count_) / maxcount_;
	    else
	    {
		const int previdx = reversepos ? ipart+1 : ipart-1;
		const int nextidx = reversepos ? ipart-1 : ipart+1;
		if ( sd.validIdx(previdx) )
		    rrg.start_ = (spd.pos_ + sd[previdx].pos_) * .5f;

		if ( sd.validIdx(nextidx) )
		    rrg.stop_ = (spd.pos_ + sd[nextidx].pos_) * .5f;
	    }

	    OD::Color col;
	    if ( isvals )
	    {
		float relpos = (spd.val_-valrg_.start_) / valrg_.width();
		relpos = mMAX( mMIN(relpos,1.f), 0.f );
		col = colseq_.color( relpos );
	    }
	    else
		col = OD::Color::stdDrawColor(
					ipart%OD::Color::nrStdDrawColors() );

	    auto* wedge = new uiPolygonSeries;
	    wedge->setFillColor( col );
	    if ( sd.size() > sMaxBorderedParts )
		wedge->setBorderStyle(
			OD::LineStyle(OD::LineStyle::Solid,1,col) );

	    wedge->setBorderWidth( sWedgeBorderWidth );
	    setWedge( *wedge, isect, rrg );
	    wedges_ += wedge;
	    addSeries( wedge );
	}
    }
}


void uiChartsDirectionalPlot::drawScatter()
{
    markers_ = new uiScatterSeries;
    hlmarkers_ = new uiScatterSeries;
    for ( int idx=0; idx<2; idx++ )
    {
	uiScatterSeries* series = idx==0 ? markers_ : hlmarkers_;
	const MarkerStyle2D& ms = idx==0 ? setup_.markstyle_
					 : setup_.hlmarkstyle_;
	series->setShape( ms.type_==MarkerStyle2D::Square
			  ? uiScatterSeries::Square
			  : uiScatterSeries::Circle );
	series->setColor( ms.color_ );
	series->setBorderColor( ms.color_ );
	series->setMarkerSize( sCast(float,2*ms.size_+1) );
    }

    for ( int isect=0; isect<data_.nrSectors(); isect++ )
    {
	const Stats::SectorData& sd = *data_[isect];
	uiScatterSeries* series = highlightidxs_.isPresent(isect) ? hlmarkers_
								 : markers_;
	for ( int ipart=0; ipart<sd.size(); ipart++ )
	{
	    const Stats::SectorPartData& spd = sd[ipart];
	    if ( spd.count_ < 1 )
		continue;

	    const float azimuth = Angle::convert( data_.setup_.angletype_,
						  spd.val_, Angle::UsrDeg );
	    const Geom::PointF pos = getUsrPos( azimuth, spd.pos_ );
	    series->append( pos.x_, pos.y_ );
	}
    }

    addSeries( markers_ );
    addSeries( hlmarkers_ );
}


void uiChartsDirectionalPlot::setHighlighted( const TypeSet<int>& dataidxs )
{
    highlightidxs_ = dataidxs;
    drawData();
}


void uiChartsDirectionalPlot::drawSelection()
{
    deleteAndNullPtr( selwedge_ );
    if ( !data_.validIdx(selsector_) )
	return;

    selwedge_ = new uiPolygonSeries;
    selwedge_->setFillColor( OD::Color::Black() );
    setWedge( *selwedge_, selsector_, Interval<float>(1.01f,1.05f) );
    addSeries( selwedge_ );
}


bool uiChartsDirectionalPlot::getPolarPos( const Geom::PointF& pixpos,
					   float& r, float& azimuth )
{
    if ( !outercircle_ )
	return false;

    const Geom::PointF pos = chart()->mapToValue( pixpos, outercircle_ );
    r = Math::Sqrt( pos.x_*pos.x_ + pos.y_*pos.y_ );
    if ( r <= 0.f )
	return false;

    const float rad = Math::Atan2( pos.y_, pos.x_ );
    azimuth = Angle::convert( Angle::Rad, rad, Angle::UsrDeg );
    return true;
}


void uiChartsDirectionalPlot::getMousePosInfo( int& count, float& ang,
					       float& pos )
{
    count = 0;
    ang = pos = mUdf(float);
    float r, azimuth;
    if ( !hasmousepos_ || !getPolarPos(mousepos_,r,azimuth) || r > 1.f )
	return;

    const int sector = data_.sector( azimuth, Angle::UsrDeg );
    if ( !data_.validIdx(sector) )
	return;

    const int nrparts = data_.nrParts( sector );
    if ( nrparts < 1 )
	return;

    const int part = mMIN( mMAX(sCast(int,nrparts*r),0), nrparts-1 );
    count = data_.getPartData( sector, part ).count_;
    ang = azimuth;
    if ( nrparts > 1 )
	pos = data_.setup_.usrposrg_.start_ +
	      data_.setup_.usrposrg_.width() * r;
}


void uiChartsDirectionalPlot::mouseMoveCB( CallBacker* cb )
{
    mCBCapsuleUnpack(const Geom::PointF&,pixpos,cb);
    mousepos_ = pixpos;
    hasmousepos_ = true;
}


void uiChartsDirectionalPlot::mouseReleaseCB( CallBacker* cb )
{
    if ( mouseButton() != OD::LeftButton || keyModifier() != OD::NoButton )
	return;

    mCBCapsuleUnpack(const Geom::PointF&,pixpos,cb);
    float r, azimuth;
    if ( !getPolarPos(pixpos,r,azimuth) )
	return;

    cursector_ = data_.sector( azimuth, Angle::UsrDeg );
    if ( setup_.curissel_ )
    {
	selsector_ = cursector_ == selsector_ ? -1 : cursector_;
	drawSelection();
    }

    sectorPicked.trigger();
}
