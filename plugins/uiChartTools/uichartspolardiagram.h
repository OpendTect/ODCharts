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
#include "uipolardiagrambase.h"

class uiChartLabel;
class uiImageSeries;
class uiRGBArray;
class uiLineSeries;
class uiScatterSeries;
class uiValueAxis;

/*!\brief JKQtPlotter version of the polar diagram: the angle around the
  center sets the azimuth, the distance to the center sets the dip */

mExpClass(uiChartTools) uiChartsPolarDiagram : public uiPolarDiagramBase
					     , public uiChartView
{ mODTextTranslationClass(uiChartsPolarDiagram);
public:
				uiChartsPolarDiagram(uiParent*);
				~uiChartsPolarDiagram();

    void			setValues(float azimuth,float dip) override;
    void			getValues(float*,float*) const override;
    uiObject*			uiobj() override	{ return this; }
    const NotifierAccess&	valueChangedNotifier() override
				{ return valueChanged; }

    Notifier<uiChartsPolarDiagram> valueChanged;

protected:

    uiValueAxis*		xaxis_ = nullptr;
    uiValueAxis*		yaxis_ = nullptr;
    ObjectSet<uiLineSeries>	gridseries_;
    ObjectSet<uiChartLabel>	labels_;
    uiImageSeries*		shading_ = nullptr;
    uiRGBArray&			shadingimg_;
				//<! Dome lit from the current direction
    uiLineSeries*		ray_ = nullptr;
    uiScatterSeries*		pointer_ = nullptr;
    float			azimuth_ = 0.f;
    float			dip_ = 90.f;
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
