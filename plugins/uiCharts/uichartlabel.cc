/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uichartlabel.h"
#include "uichart.h"
#include "uichartseries.h"
#include "uistring.h"


class ODChartLabel
{
public:
		ODChartLabel()		{}

    uiChartSeries*	series_ = nullptr;
    uiString		text_;
    Geom::PointF	anchor_;
    Alignment		align_;
    bool		visible_ = true;
};


uiChartLabel::uiChartLabel( uiChart* chart, const uiString& uistr,
			    uiChartSeries* series )
    : odlabel_(new ODChartLabel)
{
    setText( uistr );
    odlabel_->series_ = series;

    mAttachCB( chart->plotAreaChanged, uiChartLabel::updateCB );
    mAttachCB( chart->needsRedraw, uiChartLabel::updateCB );
}


uiChartLabel::~uiChartLabel()
{
    detachAllNotifiers();
    delete odlabel_;
}


void uiChartLabel::show( bool yn )
{
    odlabel_->visible_ = yn;
}


void uiChartLabel::setText( const uiString& uistr )
{
    odlabel_->text_ = uistr;
}


void uiChartLabel::setAnchor( Geom::PointF pos, Alignment all )
{
    odlabel_->anchor_ = pos;
    odlabel_->align_ = all;
}


void uiChartLabel::updateCB( CallBacker* )
{
}
