#________________________________________________________________________
#
# Copyright:	(C) 1995-2022 dGB Beheer B.V.
# License:	https://dgbes.com/licensing
#________________________________________________________________________
#

cmake_minimum_required (VERSION 3.24)
project(ODCharts)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

set ( OD_SUBSYSTEM "ODCharts" )
set ( OpendTect_DIR "" CACHE PATH "OpendTect directory" )

if( NOT DEFINED OpendTect_DIR OR NOT OpendTect_DIR OR
     "${OpendTect_DIR}" STREQUAL "" )
    get_filename_component( PARENT_DIR "${CMAKE_SOURCE_DIR}" DIRECTORY )
    get_filename_component( GRANDPARENT_DIR "${PARENT_DIR}" DIRECTORY )
    set( OpendTect_DIR "${GRANDPARENT_DIR}" )
    message( STATUS "Set OpendTect_DIR to: ${OpendTect_DIR}" )
endif()

set( OD_BINARY_BASEDIR "" CACHE PATH "OpendTect build directory" )
if ( "${OD_BINARY_BASEDIR}" STREQUAL "" )
    if ( DEFINED ENV{CONDA_PREFIX} )
	set( OD_BINARY_BASEDIR "${OpendTect_DIR}/inst" )
    else()
	set( OD_BINARY_BASEDIR "${OpendTect_DIR}" )
    endif()
endif()

#Find OpendTect
list( APPEND CMAKE_MODULE_PATH "${OpendTect_DIR}/CMakeModules" )
if ( NOT "${OD_BINARY_BASEDIR}" STREQUAL "${OpendTect_DIR}" )
    list( APPEND CMAKE_MODULE_PATH "${OD_BINARY_BASEDIR}/CMakeModules" )
endif()
find_package( OpendTect )
if ( DEFINED ENV{CONDA_PREFIX} )
    OD_FIND_ZLIB()
    if ( UNIX )
	OD_FIND_PNG()
	OD_FIND_Freetype()
	OD_FIND_Fontconfig()
    endif()
endif()

#Find Qt once in the main scope, as OpendTect does
if ( NOT QT_DIR AND QT_ROOT )
    set( QT_DIR "${QT_ROOT}/lib/cmake/Qt${QT_VERSION_MAJOR}" )
endif()
if ( NOT QT_ROOT AND QT_DIR )
    get_filename_component( QT_ROOT "${QT_DIR}/../../.." ABSOLUTE )
endif()
find_package( Qt${QT_VERSION_MAJOR} COMPONENTS Core CONFIG GLOBAL
	      PATHS "${QT_ROOT}" NO_DEFAULT_PATH )

include( "${CMAKE_CURRENT_SOURCE_DIR}/cmake/ODJKQtPlotterUtils.cmake" )
OD_FIND_JKQTPLOTTER()

#Setup the modules
set( PLUGINS
    uiCharts
    uiWellCharts
    uiChartTools
)

OD_ADD_MODULES( plugins ${PLUGINS} )
