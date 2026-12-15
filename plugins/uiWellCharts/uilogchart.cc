/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uilogchart.h"

#include "uichartaxes.h"
#include "uichartseries.h"
#include "uistring.h"

#include "draw.h"
#include "keystrs.h"
#include "logcurve.h"
#include "markerline.h"
#include "math2.h"
#include "multiid.h"
#include "separstr.h"
#include "survinfo.h"
#include "unitofmeasure.h"
#include "welltrack.h"


uiLogChart::uiLogChart( uiWellCharts::ZType ztype, uiWellCharts::Scale scale )
    : logChange(this)
    , markerChange(this)
    , ztype_(ztype)
    , scale_(scale)
{
    makeZaxis();
    setBottomLine( true );
    mAttachCB( zaxis_->rangeChanged, uiLogChart::zRangeChgCB );
    mAttachCB( logChange, uiLogChart::zRangeChgCB );
}


uiLogChart::~uiLogChart()
{
    detachAllNotifiers();
    deepErase( logcurves_ );
    deepErase( markers_ );
}


bool uiLogChart::hasLogCurve( const MultiID& wellid, const char* lognm )
{
    bool found = false;
    for ( auto* logcurve : logcurves_ )
    {
	if ( logcurve->wellID()==wellid && logcurve->logName()==lognm )
	{
	    found = true;
	    break;
	}
    }

    return found;
}


LogCurve* uiLogChart::getLogCurve( const MultiID& wellid, const char* lognm )
{
    for ( auto* logcurve : logcurves_ )
    {
	if ( logcurve->wellID()==wellid && logcurve->logName()==lognm )
	    return logcurve;
    }

    return nullptr;
}


LogCurve* uiLogChart::getLogCurve( const char* lognm )
{
    for ( auto* logcurve : logcurves_ )
    {
	if ( logcurve->logName()==lognm )
	    return logcurve;
    }

    return nullptr;
}


void uiLogChart::addLogCurve( LogCurve* lc, bool show_wellnm, bool show_uom )
{
    if ( !lc )
	return;

    lc->addTo( *this, show_wellnm, show_uom );
    logcurves_ += lc;
    logChange.trigger();
}


void uiLogChart::addLogCurve( LogCurve* lc, const OD::LineStyle& lstyle,
			      bool show_wellnm, bool show_uom )
{
    if ( !lc )
	return;

    lc->addTo( *this, lstyle, show_wellnm, show_uom );
    logcurves_ += lc;
    logChange.trigger();
}


void uiLogChart::addLogCurves( ObjectSet<LogCurve>& lcs, bool show_wellnm,
			       bool show_uom)
{
    for ( auto* lc : lcs )
    {
	lc->addTo( *this, show_wellnm, show_uom );
	logcurves_ += lc;
    }

    logChange.trigger();
}


void uiLogChart::addLogCurve( const MultiID& wellid, const char* lognm )
{
    auto* logcurve = new LogCurve( wellid, lognm );
    logcurve->addTo( *this );
    logcurves_ += logcurve;
    logChange.trigger();
}


void uiLogChart::addLogCurve( const MultiID& wellid, const char* lognm,
			      const OD::LineStyle& lstyle )
{
    auto* logcurve = new LogCurve( wellid, lognm );
    logcurve->addTo( *this, lstyle );
    logcurves_ += logcurve;
    logChange.trigger();
}


void uiLogChart::addLogCurve( const MultiID& wellid, const char* lognm,
			      const OD::LineStyle& lstyle,
			      float min, float max, bool reverse,
			      bool show_wellnm, bool show_uom )
{
    auto* logcurve = new LogCurve( wellid, lognm );
    logcurve->addTo( *this, lstyle, min, max, reverse, show_wellnm, show_uom );
    logcurves_ += logcurve;
    logChange.trigger();
}


void uiLogChart::removeLogCurve( const char* lognm )
{
    for ( int idx=0; idx<logcurves_.size(); idx++ )
    {
	if ( logcurves_[idx]->logName()==lognm )
	{
	    LogCurve* tbremoved = logcurves_.removeSingle( idx );
	    tbremoved->removeFrom( *this );
	    delete tbremoved;
	    break;
	}
    }

    logChange.trigger();
}



void uiLogChart::removeLogCurve( const MultiID& wellid, const char* lognm )
{
    for ( int idx=0; idx<logcurves_.size(); idx++ )
    {
	if ( wellid==logcurves_[idx]->wellID() &&
		logcurves_[idx]->logName()==lognm )
	{
	    LogCurve* tbremoved = logcurves_.removeSingle( idx );
	    tbremoved->removeFrom( *this );
	    delete tbremoved;
	    break;
	}
    }

    logChange.trigger();
}


void uiLogChart::removeAllCurves()
{
    removeAllSeries();
    removeAllAxes( OD::Horizontal );
    deepErase( logcurves_ );
    logChange.trigger();
}


bool uiLogChart::hasMarker( const MultiID& wellid, const char* markernm )
{
    bool found = false;
    for ( auto* marker : markers_ )
    {
	if ( marker->wellID()==wellid && marker->markerName()==markernm )
	{
	    found = true;
	    break;
	}
    }

    return found;
}


void uiLogChart::addMarker( const MultiID& wellid, const char* markernm,
			    bool show_wellnm )
{
    auto* marker = new MarkerLine( wellid, markernm );
    marker->addTo( *this, show_wellnm );
    markers_ += marker;
    markerChange.trigger();
}


void uiLogChart::addMarker( const MultiID& wellid, const char* markernm,
			      const OD::LineStyle& lstyle, bool show_wellnm )
{
    addMarker( wellid, markernm, show_wellnm );
    markers_.last()->setLineStyle( lstyle );
}


void uiLogChart::removeMarker( const MultiID& wellid, const char* markernm )
{
    for ( int idx=0; idx<markers_.size(); idx++ )
    {
	if ( wellid==markers_[idx]->wellID() &&
			markers_[idx]->markerName()==markernm )
	{
	    MarkerLine* tbremoved = markers_.removeSingle( idx );
	    tbremoved->removeFrom( *this );
	    delete tbremoved;
	    break;
	}
    }

    markerChange.trigger();
}


void uiLogChart::removeAllMarkers()
{
    for ( int idx=markers_.size()-1; idx>=0; idx-- )
    {
	MarkerLine* tbremoved = markers_.removeSingle( idx );
	tbremoved->removeFrom( *this );
	delete tbremoved;
    }
}


float uiLogChart::getMarkerZ( const char* markernm ) const
{
    float res = mUdf(float);
    for ( const auto* marker : markers_ )
    {
	if ( marker->markerName()!=markernm )
	    continue;
	res = marker->getZ();
	break;
    }

    return res;
}


void uiLogChart::setZType( uiWellCharts::ZType ztype, bool force )
{
    if ( !force && ztype_==ztype )
	return;

    setZShift( 0.f );
    ztype_ = ztype;
    updateZAxisTitle();
    for ( auto* log : logcurves_ )
	log->setZType( ztype, false );

    for ( auto* marker : markers_ )
	marker->setZType( ztype, false );

    logChange.trigger();
    markerChange.trigger();
    updateExtraZAxes();
}


uiValueAxis* uiLogChart::getZAxis() const
{
    return zaxis_;
}


Interval<float> uiLogChart::getActualZRange() const
{
    Interval<float> range;
    range.setUdf();
    for ( const auto* logcurve : logcurves_ )
	range.include( logcurve->zRange() );

    range.shift( zshift_ );
    return range;
}


void uiLogChart::setZRange( float minz, float maxz )
{
    zaxis_->setRange( minz+zshift_, maxz+zshift_ );
}


BufferString uiLogChart::zAxisTitle( uiWellCharts::ZType ztype ) const
{
    BufferString axtitle( uiWellCharts::toString(ztype) );
    axtitle.addSpace();
    if ( ztype==uiWellCharts::ZType::TWT )
	axtitle.add( UnitOfMeasure::surveyDefTimeUnitAnnot(true,true) );
    else
	axtitle.add( UnitOfMeasure::surveyDefDepthUnitAnnot(true,true) );

    return axtitle;
}


void uiLogChart::updateZAxisTitle()
{
    zaxis_->setTitleText( zAxisTitle(ztype_) );
}


void uiLogChart::addExtraZAxis( uiWellCharts::ZType ztype )
{
    auto* axis = new uiValueAxis;
    axis->setReverse( zaxis_->reversed() );
    axis->setGridLineVisible( false );
    axis->setMinorGridLineVisible( false );
    addAxis( axis, OD::Right );
    mAttachCB( axis->rangeChanged, uiLogChart::zRangeChgCB );
    extrazaxes_ += axis;
    extraztypes_ += ztype;
    updateExtraZAxis( *axis, ztype );
}


void uiLogChart::removeExtraZAxes()
{
    for ( auto* axis : extrazaxes_ )
    {
	mDetachCB( axis->rangeChanged, uiLogChart::zRangeChgCB );
	removeAxis( axis );
	delete axis;
    }

    extrazaxes_.erase();
    extraztypes_.erase();
}


void uiLogChart::setExtraZTypes( const TypeSet<uiWellCharts::ZType>& ztypes )
{
    if ( ztypes == extraztypes_ )
	return;

    removeExtraZAxes();
    for ( const auto ztype : ztypes )
	addExtraZAxis( ztype );
}


void uiLogChart::updateExtraZAxes()
{
    for ( int idx=0; idx<extrazaxes_.size(); idx++ )
	updateExtraZAxis( *extrazaxes_[idx], extraztypes_[idx] );
}


void uiLogChart::updateExtraZAxis( uiValueAxis& axis,
				   uiWellCharts::ZType ztype )
{
    Interval<float> rg( zaxis_->range() );
    rg.sort();
    axis.setRange( rg.start_, rg.stop_ );
    BufferString title = zAxisTitle( ztype );
    TypeSet<float> pos;
    BufferStringSet labels;
    const LogCurve* refwell = logcurves_.isEmpty() ? nullptr
						   : logcurves_.first();
    if ( refwell )
    {
	title.add( " - " ).add( refwell->wellName() );
	const ConstRefMan<Well::Data> wd = refwell->getWD();
	Interval<float> labelrg = Interval<float>::udf();
	if ( wd && !wd->track().isEmpty() )
	{
	    labelrg = refwell->dahToZ( wd->track().dahRange(), ztype_ );
	    if ( !labelrg.isUdf() )
	    {
		labelrg.sort();
		labelrg.limitTo( rg );
	    }
	}

	const bool hasrg = !labelrg.isUdf();
	const float startdah = hasrg ? refwell->zToDah( labelrg.start_, ztype_ )
				     : mUdf(float);
	const float stopdah = hasrg ? refwell->zToDah( labelrg.stop_, ztype_ )
				    : mUdf(float);
	const float zstart = refwell->dahToZ( startdah, ztype );
	const float zstop = refwell->dahToZ( stopdah, ztype );
	if ( !mIsUdf(zstart) && !mIsUdf(zstop) )
	{
	    const int nrticks = 8;
	    const float step = (zstop-zstart) / (nrticks-1);
	    for ( int idx=0; idx<nrticks; idx++ )
	    {
		const bool islast = idx==nrticks-1;
		const float zval = islast ? zstop : zstart + idx*step;
		float zpos = labelrg.start_;
		if ( islast )
		    zpos = labelrg.stop_;
		else if ( idx>0 )
		{
		    const float dah = refwell->zToDah( zval, ztype );
		    zpos = refwell->dahToZ( dah, ztype_ );
		    if ( mIsUdf(zpos) )
			continue;
		}

		pos += zpos;
		labels.add( toString(mNINT32(zval)) );
	    }
	}
    }

    axis.setTitleText( title );
    axis.setLabelsVisible( !pos.isEmpty() );
    axis.setTickPositions( pos, labels );
}


void uiLogChart::zRangeChgCB( CallBacker* )
{
    updateExtraZAxes();
}


void uiLogChart::setZRange( const Interval<float>& zrange )
{
    setZRange( zrange.start_, zrange.stop_ );
}


void uiLogChart::makeZaxis()
{
    zaxis_ = new uiValueAxis;
    zaxis_->setTickType( uiValueAxis::TicksDynamic );
    zaxis_->setTickInterval( ztype_==uiWellCharts::ZType::TWT ? 0.1 :
					(SI().depthsInFeet() ? 500 : 200) );
    zaxis_->setMinorTickCount( 4 );
    zaxis_->setLabelFormat( "%d" );
    zaxis_->setRange( 0, 1000 );
    // Depth increases downwards. uiValueAxis::setAxisLimits preserves this
    // reversal when the limits are updated from the loaded log curves.
    zaxis_->setReverse( true );
    updateZAxisTitle();
    addAxis( zaxis_, OD::Left );
}


uiChartAxis* uiLogChart::makeLogAxis( const BufferString& logtitle, float axmin,
				      float axmax, bool reverse )
{
    uiChartAxis* axis = nullptr;
    if ( scale_==uiWellCharts::Linear )
    {
	auto* vaxis = new uiValueAxis;
	vaxis->setTickType( uiValueAxis::TicksFixed );
	vaxis->setTickCount( 2 );
	vaxis->setMinorTickCount( 9 );
	vaxis->setLabelFormat( "%g" );
	vaxis->setRange( axmin, axmax );
	vaxis->setReverse( reverse );
	axis = vaxis;
    }
    else if ( scale_==uiWellCharts::Log10 )
    {
	auto* vaxis = new uiLogValueAxis;
	vaxis->setBase( 10 );
	vaxis->setMinorTickCount( 8 ); //TODO check
	vaxis->setLabelFormat( "%g" );
	if ( axmax<=0.f )
	    axmax = -axmax;

	if ( axmax<=0.f )
	    axmax = 1.f;

	if ( axmin<=0.f || axmin>=axmax )
	    axmin = axmax / 100.f;

	const float eps = 1e-4f;
	axmin = Math::PowerOf( 10.f, Math::Floor(Math::Log10(axmin)+eps) );
	axmax = Math::PowerOf( 10.f, Math::Ceil(Math::Log10(axmax)-eps) );
	vaxis->setRange( axmin, axmax );
	vaxis->setReverse( reverse );
	axis = vaxis;
    }

    if ( axis )
	axis->setTitleText( logtitle );

    return axis;
}


BufferStringSet uiLogChart::wellNames() const
{
    BufferStringSet res;
    for ( const auto* logcurve : logcurves_ )
	res.addIfNew( logcurve->wellName() );

    for ( const auto* marker : markers_ )
	res.addIfNew( marker->wellName() );

    return res;
}


DBKeySet uiLogChart::wellIDs() const
{
    DBKeySet res;
    for ( const auto* logcurve : logcurves_ )
	res.addIfNew( logcurve->wellID() );

    return res;
}


BufferStringSet uiLogChart::getDispLogsForID( const MultiID& wellid ) const
{
    BufferStringSet res;
    for ( const auto* logcurve : logcurves_ )
    {
	if ( wellid==logcurve->wellID() )
	    res.addIfNew( logcurve->logName() );
    }
    return res;
}


BufferStringSet uiLogChart::getDispMarkersForID( const MultiID& wellid ) const
{
    BufferStringSet res;
    for ( const auto* marker : markers_ )
    {
	if ( wellid==marker->wellID() )
	    res.addIfNew( marker->markerName() );
    }
    return res;
}


void uiLogChart::setScale( uiWellCharts::Scale scaletyp )
{
    if ( scale_==scaletyp )
	return;

    scale_ =scaletyp;
    for ( auto* logcurve : logcurves_ )
    {
	logcurve->removeFrom( *this );
	const Interval<float> dr = logcurve->dispRange();
        float min = dr.isRev() ? dr.stop_ : dr.start_;
        float max = dr.isRev() ? dr.start_ : dr.stop_;
	bool reverse = dr.isRev();
	logcurve->addTo( *this, logcurve->lineStyle(), min, max, reverse );
    }
    logChange.trigger();
}


void uiLogChart::setZShift( float zshift )
{
    const float rngshift = zshift - zshift_;
    zshift_ = zshift;
    Interval<float> zrange = zaxis_->range();
    zrange.shift( rngshift );
    zrange.sort();
    Interval<float> zlimits = zaxis_->getAxisLimits();
    zlimits.shift( rngshift );
    zaxis_->setAxisLimits( zlimits, false );
    zaxis_->setRange( zrange.start_, zrange.stop_ );
}


void uiLogChart::fillPar( IOPar& iop ) const
{
    BufferString colstr;
    backgroundColor().fill( colstr );
    iop.set( sKey::Color(), colstr );
    iop.set( sKey::Type(), ztype_ );
    iop.set( sKey::Scale(), scale_ );
    FileMultiString zfms;
    zfms.add( zaxis_->getTickInterval() );
    zfms.add( zaxis_->gridVisible() );
    iop.set( sKey::ZMajorGrid(), zfms );

    BufferString lsstr;
    zaxis_->getGridStyle().toString( lsstr );
    iop.set( sKey::ZMajorGridStyle(), lsstr );
    zfms.setEmpty();
    zfms.add( zaxis_->getMinorTickCount() );
    zfms.add( zaxis_->minorGridVisible() );
    iop.set( sKey::ZMinorGrid(), zfms );
    zaxis_->getMinorGridStyle().toString( lsstr );
    iop.set( sKey::ZMinorGridStyle(), lsstr );
    TypeSet<int> extraz;
    for ( const auto ztype : extraztypes_ )
	extraz += int(ztype);

    iop.set( sKey::ExtraZTypes(), extraz );

    int nitems = logcurves_.size();
    iop.set( sKey::NrItems(), nitems );
    if ( nitems<1 )
	return;

    uiChartAxis* laxis = logcurves_[0]->getAxis();
    if ( laxis )
    {
	FileMultiString lfms;
	lfms.add( laxis->getTickCount() );
	lfms.add( laxis->gridVisible() );
	iop.set( sKey::LogMajorGrid(), lfms );
	laxis->getGridStyle().toString( lsstr );
	iop.set( sKey::LogMajorGridStyle(), lsstr );

	lfms.setEmpty();
	lfms.add( laxis->getMinorTickCount() );
	lfms.add( laxis->minorGridVisible() );
	iop.set( sKey::LogMinorGrid(), lfms );
	laxis->getMinorGridStyle().toString( lsstr );
	iop.set( sKey::LogMinorGridStyle(), lsstr );
    }

    for ( int idx=0; idx<nitems; idx++ )
    {
	IOPar tmp;
	logcurves_[idx]->fillPar( tmp );
	iop.mergeComp( tmp, IOPar::compKey(sKey::Log(), idx) );
    }


    int nmrkrs = markers_.size();
    iop.set( sKey::NrValues(), nmrkrs );
    if ( nmrkrs<1 )
	return;

    for ( int idx=0; idx<nmrkrs; idx++ )
    {
	IOPar tmp;
	markers_[idx]->fillPar( tmp );
	iop.mergeComp( tmp, IOPar::compKey(sKey::Marker(), idx) );
    }

}


void uiLogChart::usePar( const IOPar& iop, bool styleonly )
{
    BufferString colstr;
    iop.get( sKey::Color(), colstr );
    OD::Color col;
    col.use( colstr );
    setBackgroundColor( col );
    int parval;
    iop.get( sKey::Type(), parval );
    uiWellCharts::ZType ztype =
			uiWellCharts::ZTypeDef().getEnumForIndex( parval );
    iop.get( sKey::Scale(), parval );
    uiWellCharts::Scale scale =
			uiWellCharts::ScaleDef().getEnumForIndex( parval );

    FileMultiString zfms_major( iop.find(sKey::ZMajorGrid()) );
    FileMultiString zfms_minor( iop.find(sKey::ZMinorGrid()) );
    OD::LineStyle ls_major, ls_minor;
    BufferString lsstr;

    zaxis_->setTickInterval( zfms_major.getFValue(0) );
    zaxis_->setMinorTickCount( zfms_minor.getIValue(0) );

    iop.get( sKey::ZMajorGridStyle(), lsstr );
    ls_major.fromString( lsstr );
    iop.get( sKey::ZMinorGridStyle(), lsstr );
    ls_minor.fromString( lsstr );

    zaxis_->setGridStyle( ls_major );
    zaxis_->setGridLineVisible( zfms_major.getYN(1) );
    zaxis_->setMinorGridStyle( ls_minor );
    zaxis_->setMinorGridLineVisible( zfms_minor.getYN(1) );

    TypeSet<int> extraz;
    iop.get( sKey::ExtraZTypes(), extraz );
    TypeSet<uiWellCharts::ZType> extraztypes;
    for ( const int zidx : extraz )
	extraztypes += uiWellCharts::ZTypeDef().getEnumForIndex( zidx );

    setExtraZTypes( extraztypes );

    int nlog;
    iop.get( sKey::NrItems(), nlog );
    if ( nlog<1 )
	return;

    FileMultiString lfms_major( iop.find(sKey::LogMajorGrid()) );
    FileMultiString lfms_minor( iop.find(sKey::LogMinorGrid()) );
    iop.get( sKey::LogMajorGridStyle(), lsstr );
    ls_major.fromString( lsstr );
    iop.get( sKey::LogMinorGridStyle(), lsstr );
    ls_minor.fromString( lsstr );

    if ( !styleonly )
    {
	removeAllMarkers();
	removeAllCurves();
	setScale( scale );
	setZType( ztype );
	for ( int idx=0; idx<nlog; idx++ )
	{
	    PtrMan<IOPar> tmp = iop.subselect( IOPar::compKey(sKey::Log(), idx) );
	    if ( !tmp )
		continue;

	    auto* logcurve = new LogCurve;
	    logcurve->addTo( *this, *tmp );
	    logcurves_ += logcurve;
	}
    }

    for ( int idx=0; idx<nlog; idx++ )
    {
	PtrMan<IOPar> tmp = iop.subselect( IOPar::compKey(sKey::Log(), idx) );
	if ( !tmp )
	    continue;

	BufferString logname;
	tmp->get( sKey::Log(), logname );
	for ( auto* logcurve : logcurves_ )
	{
	    if ( logname!=logcurve->logName() )
		continue;

	    if ( styleonly )
		logcurve->usePar( *tmp, true );

	    uiChartAxis* laxis = logcurve->getAxis();
	    if ( !laxis )
		continue;

	    laxis->setTickCount( lfms_major.getIValue(0) );
	    laxis->setGridStyle( ls_major );
	    laxis->setGridLineVisible( lfms_major.getYN(1) );
	    laxis->setMinorTickCount( lfms_minor.getIValue(0) );
	    laxis->setMinorGridStyle( ls_minor );
	    laxis->setMinorGridLineVisible( lfms_minor.getYN(1) );
	}
    }
//    logChange.trigger();

    for ( auto* logcurve : logcurves_ )
	logcurve->addCurveFillTo( *this, true );

    int nmrkrs;
    iop.get( sKey::NrValues(), nmrkrs );
    if ( nmrkrs<1 )
	return;

    if ( !styleonly )
    {
	for ( int idx=0; idx<nmrkrs; idx++ )
	{
	    PtrMan<IOPar> tmp = iop.subselect( IOPar::compKey(sKey::Marker(),
							      idx) );
	    auto* marker = new MarkerLine;
	    marker->addTo( *this, *tmp );
	    markers_ += marker;
	}
    }
    else
    {
	nmrkrs = nmrkrs>markers_.size() ? markers_.size() : nmrkrs;
	for ( int idx=0; idx<nmrkrs; idx++ )
	{
	    auto* marker = markers_[idx];
	    PtrMan<IOPar> tmp = iop.subselect( IOPar::compKey(sKey::Marker(),
							      idx) );
	    marker->usePar( *tmp, true );
	}
    }
//    markerChange.trigger();
}
