#________________________________________________________________________
#
# Copyright:	(C) 1995-2026 dGB Beheer B.V.
# License:	https://dgbes.com/licensing
#________________________________________________________________________
#

include_guard( GLOBAL )

# Finds a prebuilt, static JKQtPlotter installation. Set JKQTPLOTTER_ROOT to the
# installation folder.
macro( OD_FIND_JKQTPLOTTER )

    if( NOT QT_DIR )
	message( FATAL_ERROR "QT_DIR is not set; required to find JKQtPlotter" )
    endif()
    if( NOT QT_VERSION_MAJOR )
	message( FATAL_ERROR
		 "QT_VERSION_MAJOR is not set; required to find JKQtPlotter" )
    endif()

    set( JKQTPLOTTER_ROOT "" CACHE PATH "JKQtPlotter installation root" )

    set( _jkqt_pkg "JKQTPlotter${QT_VERSION_MAJOR}" )
    if( NOT TARGET ${_jkqt_pkg}::${_jkqt_pkg} )
	set( Qt${QT_VERSION_MAJOR}_DIR "${QT_DIR}" CACHE PATH
	     "Qt${QT_VERSION_MAJOR} config dir" FORCE )
	get_filename_component( _odcharts_qt_prefix "${QT_DIR}/../../.." ABSOLUTE )
	list( PREPEND CMAKE_PREFIX_PATH "${_odcharts_qt_prefix}" )
	unset( _odcharts_qt_prefix )

	find_package( ${_jkqt_pkg} CONFIG REQUIRED GLOBAL
		      HINTS "${JKQTPLOTTER_ROOT}" )

	foreach( _jkqt_base JKQTCommon JKQTMath JKQTMathText JKQTPlotter )
	    set( _jkqt_tgt "${_jkqt_pkg}::${_jkqt_base}${QT_VERSION_MAJOR}" )
	    if( NOT TARGET ${_jkqt_tgt} )
		continue()
	    endif()
	    # OpendTect defines NOMINMAX itself (msvcdefs.h)
	    get_target_property( _jkqt_defs ${_jkqt_tgt}
				 INTERFACE_COMPILE_DEFINITIONS )
	    if ( _jkqt_defs )
		list( REMOVE_ITEM _jkqt_defs NOMINMAX )
		set_target_properties( ${_jkqt_tgt} PROPERTIES
				INTERFACE_COMPILE_DEFINITIONS "${_jkqt_defs}" )
	    endif()
	    unset( _jkqt_defs )
	    unset( _jkqt_tgt )
	endforeach()
	unset( _jkqt_base )
    endif()

    if( NOT TARGET ODCharts_JKQTPlotter )
	add_library( ODCharts_JKQTPlotter INTERFACE )
	target_link_libraries( ODCharts_JKQTPlotter
			       INTERFACE ${_jkqt_pkg}::${_jkqt_pkg} )
    endif()
    if( NOT TARGET ODCharts::JKQTPlotter )
	add_library( ODCharts::JKQTPlotter ALIAS ODCharts_JKQTPlotter )
    endif()
    unset( _jkqt_pkg )

endmacro( OD_FIND_JKQTPLOTTER )

macro( OD_SETUP_JKQTPLOTTER )

    OD_FIND_JKQTPLOTTER()

    if ( TARGET ODCharts::JKQTPlotter )
	list( APPEND OD_MODULE_EXTERNAL_LIBS ODCharts::JKQTPlotter )
    endif()

endmacro( OD_SETUP_JKQTPLOTTER )
