/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uichartshistogramdisplay.h"

#include "mousecursor.h"

#include "uichart.h"
#include "uichartaxes.h"
#include "uichartcolorbar.h"
#include "uichartlabel.h"
#include "uichartpolygon.h"
#include "uichartseries.h"
#include "uifont.h"

static const float sLineTextHeight = 0.66f;
static const int sMargin = 5;
static const int sTopMargin = 10;
static const int sRightMargin = 15;


uiChartsHistogramDisplay::uiChartsHistogramDisplay( uiParent* p,
					const uiFuncDispBase::Setup& su,
					bool withheader )
    : uiChartsFunctionDisplay(p,getHistogramSetup(su))
    , uiHistogramDisplayBase(this,*this,withheader)
    , bars_(*new uiBarSeries)
{
    chart()->setMargins( sMargin, sTopMargin, sRightMargin, sMargin );
    chart()->setTitleFontSize( FontList().get().fontData().pointSize() );
    bars_.setFillColor( OD::Color(200,160,140) );
    chart()->addSeries( &bars_ );
    bars_.attachAxis( xAxis()->axis() );
    bars_.attachAxis( yAxis(false)->axis() );
    setHoverToolTip( false );

    mAttachCB( mousePress, uiChartsHistogramDisplay::leftPressedCB );
    mAttachCB( mouseRelease, uiChartsHistogramDisplay::leftReleasedCB );
    mAttachCB( doubleClick, uiChartsHistogramDisplay::doubleClickedCB );
    mAttachCB( mouseMove, uiChartsHistogramDisplay::cursorCB );
}


uiChartsHistogramDisplay::~uiChartsHistogramDisplay()
{
    detachAllNotifiers();
    for ( auto* series : verticallineseries_ )
    {
	delete series->label_;
	delete series->line_;
    }

    deepErase( verticallineseries_ );
    deepErase( shades_ );
    delete cornerlabel_;
    delete colorbar_;
    delete xmarkline_;
    delete ymarkline_;
    delete &bars_;
}


Geom::PointF uiChartsHistogramDisplay::mapToPosition( const Geom::PointF& pt,
						      bool )
{
    return chart()->mapToPosition( pt, &bars_ );
}


Geom::PointF uiChartsHistogramDisplay::mapToValue( const Geom::PointF& pt,
						   bool )
{
    return chart()->mapToValue( pt, &bars_ );
}


void uiChartsHistogramDisplay::draw()
{
    bars_.replace( size(), xVals().arr(), yVals().arr() );
    drawMarkLines();
    drawOverlays();
}


uiMarkerLineSeries* uiChartsHistogramDisplay::addLineSeries(
						const OD::LineStyle& linestyle,
						OD::Orientation orient )
{
    auto* series = new uiMarkerLineSeries( orient );
    series->setLineStyle( linestyle );
    series->setVisible( false );
    chart()->addSeries( series );
    if ( orient == OD::Vertical )
	series->attachAxis( xAxis()->axis() );
    else
	series->attachAxis( yAxis(false)->axis() );

    return series;
}


void uiChartsHistogramDisplay::drawMarkLines()
{
    drawMarkLine( xmarkline_, xmarklineval_, OD::Vertical );
    drawMarkLine( ymarkline_, ymarklineval_, OD::Horizontal );
}


void uiChartsHistogramDisplay::drawMarkLine( uiMarkerLineSeries*& series,
					     float value,
					     OD::Orientation orient )
{
    const bool isvisible = !mIsUdf(value);
    if ( !series && isvisible )
    {
	const OD::LineStyle linestyle( OD::LineStyle::Solid, 1,
				       OD::Color::stdDrawColor(0) );
	series = addLineSeries( linestyle, orient );
    }

    if ( !series )
	return;

    series->setValue( value );
    series->setVisible( isvisible );
}


void uiChartsHistogramDisplay::verticalLineAdded(
					const OD::LineStyle& linestyle )
{
    auto* series = new VerticalLineSeries;
    series->line_ = addLineSeries( linestyle, OD::Vertical );
    series->label_ = new uiChartLabel( chart(), uiString::empty(),
				       series->line_ );
    series->label_->setClipped( false );
    series->label_->show( false );
    verticallineseries_.add( series );
}


void uiChartsHistogramDisplay::drawVerticalLine( int lineidx )
{
    const VerticalLine* line = verticallines_.get( lineidx );
    const VerticalLineSeries* series = verticallineseries_.get( lineidx );
    if ( !line || !series )
	return;

    const bool isvisible = isLineVisible( *line );
    series->line_->setVisible( isvisible );
    series->label_->show( isvisible && !line->text_.isEmpty() );
    if ( !isvisible )
	return;

    series->line_->setValue( line->value_ );
    series->label_->setText( line->text_ );
    const Alignment::HPos textalign =
		line->textside_==Alignment::Left ? Alignment::Right
						 : Alignment::Left;
    series->label_->setAnchor( Geom::PointF(line->value_,sLineTextHeight),
			       Alignment(textalign,Alignment::VCenter) );
}


void uiChartsHistogramDisplay::drawShadedRanges()
{
    while ( shades_.size() > shadedrgs_.size() )
	delete shades_.pop();

    while ( shades_.size() < shadedrgs_.size() )
    {
	auto* shade = new uiPolygonSeries( true );
	shade->setFillColor( OD::Color(200,200,200,100) );
	shade->setBorderStyle( OD::LineStyle(OD::LineStyle::None) );
	chart()->addSeries( shade );
	shade->attachAxis( xAxis()->axis() );
	shade->attachAxis( yAxis(false)->axis() );
	shades_.add( shade );
    }

    const Interval<float> yrg = yAxis( false )->range();
    for ( int idx=0; idx<shadedrgs_.size(); idx++ )
    {
	const Interval<float>& xrg = shadedrgs_[idx];
	TypeSet<Geom::PointF> corners;
	corners.add( Geom::PointF(xrg.start_,yrg.start_) )
	       .add( Geom::PointF(xrg.stop_,yrg.start_) )
	       .add( Geom::PointF(xrg.stop_,yrg.stop_) )
	       .add( Geom::PointF(xrg.start_,yrg.stop_) );
	shades_.get( idx )->setPoints( corners );
    }
}


void uiChartsHistogramDisplay::drawColorBar()
{
    const bool isvisible = !colorbarrg_.isUdf();
    if ( !colorbar_ && isvisible )
    {
	colorbar_ = new uiColorBarSeries;
	chart()->addSeries( colorbar_ );
	colorbar_->attachAxis( xAxis()->axis() );
    }

    if ( !colorbar_ )
	return;

    colorbar_->setVisible( isvisible );
    if ( !isvisible )
	return;

    colorbar_->setSequence( colorbarseq_ );
    colorbar_->setColorRange( colorbarrg_ );
}


void uiChartsHistogramDisplay::addButton( uiToolButton* button )
{
    uiChartView::addButton( button );
}


void uiChartsHistogramDisplay::setCornerText( const uiString& text )
{
    if ( !cornerlabel_ )
    {
	cornerlabel_ = new uiChartLabel( chart() );
	cornerlabel_->setClipped( false );
	cornerlabel_->setAnchor( Geom::PointF(0.f,1.f) );
    }

    cornerlabel_->setText( text );
}


void uiChartsHistogramDisplay::leftPressedCB( CallBacker* cb )
{
    mCBCapsuleUnpack(const Geom::PointF&,pos,cb);
    if ( mouseButton() != OD::LeftButton )
	return;

    mousedown_ = true;
    mousePressed.trigger( pos );
}


void uiChartsHistogramDisplay::leftReleasedCB( CallBacker* cb )
{
    mCBCapsuleUnpack(const Geom::PointF&,pos,cb);
    if ( mouseButton() != OD::LeftButton )
	return;

    mousedown_ = false;
    mouseReleased.trigger( pos );
}


void uiChartsHistogramDisplay::doubleClickedCB( CallBacker* )
{
    if ( mouseButton() == OD::LeftButton )
	doubleClicked.trigger();
}


void uiChartsHistogramDisplay::cursorCB( CallBacker* cb )
{
    if ( mousedown_ )
	return;

    mCBCapsuleUnpack(const Geom::PointF&,pos,cb);
    bool isonline = false;
    for ( const auto* line : verticallines_ )
    {
	if ( !line->draggable_ || !isLineVisible(*line) ||
	     !isNearLine(pos,line->value_) )
	    continue;

	isonline = true;
	break;
    }

    if ( isonline == onlinecursor_ )
	return;

    onlinecursor_ = isonline;
    setCursor( MouseCursor(isonline ? MouseCursor::SizeHor
				    : MouseCursor::Arrow) );
}
