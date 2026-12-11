#________________________________________________________________________
#
# Copyright:	(C) 1995-2026 dGB Beheer B.V.
# License:	https://dgbes.com/licensing
#________________________________________________________________________
#

macro( DGB_SETUP_JKQTPLOTTER_TARGETS )
    foreach( _jkqt_base JKQTPlotter JKQTCommon JKQTMath JKQTMathText )
	set( _jkqt_tgt "${_jkqt_pkg}::${_jkqt_base}${QT_VERSION_MAJOR}" )
	if( NOT TARGET ${_jkqt_tgt} )
	    message( WARNING "JKQTPlotter target not found: ${_jkqt_tgt}" )
	    continue()
	endif()
	
	if ( WIN32 )
	    #OpendTect defines NOMINMAX itself (msvcdefs.h)
            get_target_property( _jkqt_defs ${_jkqt_tgt}
			    INTERFACE_COMPILE_DEFINITIONS )
	    if ( _jkqt_defs )
	        list( REMOVE_ITEM _jkqt_defs NOMINMAX )
	        set_target_properties( ${_jkqt_tgt} PROPERTIES
				   INTERFACE_COMPILE_DEFINITIONS "${_jkqt_defs}" )
	    endif()
	    unset( _jkqt_defs )
	endif()
	od_map_configurations( ${_jkqt_tgt} )
    endforeach()
    
    if( NOT TARGET ODCharts_JKQTPlotter )
    	add_library( ODCharts_JKQTPlotter INTERFACE )
	target_link_libraries( ODCharts_JKQTPlotter
			       INTERFACE ${_jkqt_pkg}::${_jkqt_pkg} )
    endif()
    if( NOT TARGET ODCharts::JKQTPlotter )
	add_library( ODCharts::JKQTPlotter ALIAS ODCharts_JKQTPlotter )
	od_map_configurations( ODCharts::JKQTPlotter )
    endif()
endmacro(DGB_SETUP_JKQTPLOTTER_TARGETS)

macro( OD_FIND_JKQTPLOTTER )

    if( NOT QT_DIR )
	message( FATAL_ERROR "QT_DIR is not set; required to find JKQTPlotter" )
    endif()
    if( NOT QT_VERSION_MAJOR )
	message( FATAL_ERROR
		 "QT_VERSION_MAJOR is not set; required to find JKQTPlotter" )
    endif()

    set( Qt${QT_VERSION_MAJOR}_DIR "${QT_DIR}" CACHE PATH
	     "Qt${QT_VERSION_MAJOR} config dir" FORCE )
    get_filename_component( _odcharts_qt_prefix "${QT_DIR}/../../.." ABSOLUTE )
    list( PREPEND CMAKE_PREFIX_PATH "${_odcharts_qt_prefix}" )
    unset( _odcharts_qt_prefix )

    set( _jkqt_pkg "JKQTPlotter${QT_VERSION_MAJOR}" )
    find_package( ${_jkqt_pkg} REQUIRED GLOBAL CONFIG PATHS "${${_jkqt_pkg}_ROOT}" HINT "${CMAKE_PREFIX_PATH}" NO_DEFAULT_PATH )
		      
    if ( TARGET ${_jkqt_pkg}::${_jkqt_pkg} )
	DGB_SETUP_JKQTPLOTTER_TARGETS()
	unset( ${_jkqt_pkg}_ROOT CACHE )
    else()
    	unset( ${_jkqt_pkg}_DIR CACHE )
	set( ${_jkqt_pkg}_ROOT "" CACHE PATH "${_jkqt_pkg} installation root" )
	message( SEND_ERROR "Cannot find the ${_jkqt_pkg} installation" )
    endif()

endmacro( OD_FIND_JKQTPLOTTER )

macro( OD_USE_JKQTPLOTTER )

    OD_FIND_JKQTPLOTTER()

    if ( TARGET ODCharts::JKQTPlotter )
	list( APPEND OD_MODULE_EXTERNAL_LIBS ODCharts::JKQTPlotter )
    else()
	message( SEND_ERROR "Cannnot use the ${_jkqt_pkg} installation" )
    endif()

endmacro( OD_USE_JKQTPLOTTER )
