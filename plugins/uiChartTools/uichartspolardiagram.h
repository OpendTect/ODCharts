#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uicharttoolsmod.h"

#include "draw.h"
#include "uichartview.h"
#include "uipolardiagram.h"

class uiChartLabel;
class uiImageSeries;
class uiRGBArray;
class uiLineSeries;
class uiScatterSeries;
class uiValueAxis;

/*!\brief JKQtPlotter version of the polar diagram: the angle around the
  center sets the azimuth, the distance to the center sets the dip */

mExpClass(uiChartTools) uiChartsPolarDiagram : public uiChartView
					     , public uiPolarDiagramBase
{ mODTextTranslationClass(uiChartsPolarDiagram);
public:
				uiChartsPolarDiagram(uiParent*);
				~uiChartsPolarDiagram();

    uiObject*			uiobj() override	{ return this; }

protected:

    void			showValues() override	{ updatePointer(); }

    uiValueAxis*		xaxis_ = nullptr;
    uiValueAxis*		yaxis_ = nullptr;
    ObjectSet<uiLineSeries>	gridseries_;
    ObjectSet<uiChartLabel>	labels_;
    uiImageSeries*		shading_ = nullptr;
    uiRGBArray&			shadingimg_;
				//<! Dome lit from the current direction
    uiLineSeries*		ray_ = nullptr;
    uiScatterSeries*		pointer_ = nullptr;
    bool			mousedown_ = false;

    void			makeAxes();
    void			makeGrid();
    void			makeLabels();
    void			addLabel(const uiString&,const Geom::PointF&,
					 const Alignment&,const OD::Color&);
    void			updatePointer();
    void			updateShading();
    void			setFromPosition(const Geom::PointF&);

    void			mousePressCB(CallBacker*);
    void			mouseMoveCB(CallBacker*);
    void			mouseReleaseCB(CallBacker*);
};
