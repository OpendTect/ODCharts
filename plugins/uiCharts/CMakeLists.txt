#________________________________________________________________________
#
# Copyright:	(C) 1995-2022 dGB Beheer B.V.
# License:	https://dgbes.com/licensing
#________________________________________________________________________
#

set( OD_MODULE_DEPS uiBase )
set( CMAKE_FOLDER "OpendTect Pro" )
set( OD_IS_PLUGIN yes )
set( OD_USEQT Widgets;Svg;Xml )
set( OD_MODULE_SOURCES
	uichartcolorbar.cc
	uichartfillx.cc
	uichartimage.cc
	uichartlabel.cc
	uichartpolygon.cc
	uichartspi.cc
	uichart.cc
	uichartaxes.cc
	uichartseries.cc
	uichartview.cc
	chartutils.cc
)

include( "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/ODJKQtPlotterUtils.cmake" )
OD_USE_JKQTPLOTTER()

if ( NOT TARGET ODCharts::JKQTPlotter )
    get_filename_component( OD_MODULE_NAME ${CMAKE_CURRENT_SOURCE_DIR} NAME )
    list( REMOVE_ITEM DGB_PLUGINS ${OD_MODULE_NAME} )
    set( DGB_PLUGINS ${DGB_PLUGINS} PARENT_SCOPE )
    return()
endif()

OD_INIT_MODULE()
