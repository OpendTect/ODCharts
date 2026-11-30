/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uicallout.h"
#include "uichartseries.h"
#include "uistring.h"


class ODCallout
{
public:
		ODCallout()		{}

    uiString		text_;
    Geom::PointF	anchor_;
    OD::Color		linecolor_ = OD::Color::Black();
    int			linewidth_ = 1;
    OD::Color		bgcolor_ = OD::Color( 200, 200, 200, 105 );
    int			zvalue_ = 0;
    bool		visible_ = false;
};


uiCallout::uiCallout( uiChartSeries* )
    : odcallout_(new ODCallout)
{
}


uiCallout::~uiCallout()
{
    delete odcallout_;
}


void uiCallout::hide()
{
    odcallout_->visible_ = false;
}


void uiCallout::setText( const uiString& uistr )
{
    odcallout_->text_ = uistr;
}


void uiCallout::setAnchor( Geom::PointF pos, uiChartSeries* )
{
    odcallout_->anchor_ = pos;
}


void uiCallout::setLine( const OD::Color& col, int width )
{
    odcallout_->linecolor_ = col;
    odcallout_->linewidth_ = width;
}


void uiCallout::setBackground( const OD::Color& col )
{
    odcallout_->bgcolor_ = col;
}


void uiCallout::setZValue( int lvl )
{
    odcallout_->zvalue_ = lvl;
}


void uiCallout::show()
{
    odcallout_->visible_ = true;
}


void uiCallout::update()
{
}
