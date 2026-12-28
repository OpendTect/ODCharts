#________________________________________________________________________
#
# Copyright:	(C) 1995-2022 dGB Beheer B.V.
# License:	https://dgbes.com/licensing
#________________________________________________________________________
#

if ( NOT TARGET uiWellCharts )
    get_filename_component( OD_MODULE_NAME ${CMAKE_CURRENT_SOURCE_DIR} NAME )
    list( REMOVE_ITEM DGB_PLUGINS ${OD_MODULE_NAME} )
    set( DGB_PLUGINS ${DGB_PLUGINS} PARENT_SCOPE )
    return()
endif()

set( OD_MODULE_DEPS uiWellCharts )
set( CMAKE_FOLDER "OpendTect Pro" )
set( OD_IS_PLUGIN yes )
set( OD_MODULE_SOURCES
	uicharttoolspi.cc
	uichartsfunctiondisplay.cc
	uichartsfunctiondisplayserver.cc
	uichartshistogramdisplay.cc
	uichartslogdisplaygrp.cc
	uichartsdirectionalplot.cc
	uichartspolardiagram.cc
	uiwellchartsdisplayserver.cc
)

set( OD_PLUGIN_ALO_EXEC ${OD_MAIN_EXEC} )

OD_INIT_MODULE()
