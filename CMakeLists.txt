##################################################################################################
# Package: quickFit ##############################################################################
cmake_minimum_required( VERSION 3.1 )

# Declare the package name:
project( quickFit )

set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
  set(CMAKE_INSTALL_PREFIX ${PROJECT_SOURCE_DIR} CACHE PATH "..." FORCE)
endif()
set(CMAKE_INSTALL_LIBDIR ${CMAKE_INSTALL_PREFIX}/lib)

file(MAKE_DIRECTORY ${PROJECT_SOURCE_DIR}/lib)
file(MAKE_DIRECTORY ${PROJECT_SOURCE_DIR}/bin)

# You need to tell CMake where to find the ROOT installation. This can be done in a number of ways:
#   - ROOT built with classic configure/make use the provided $ROOTSYS/etc/cmake/FindROOT.cmake
#   - ROOT built with CMake. Add in CMAKE_PREFIX_PATH the installation prefix for ROOT
list(APPEND CMAKE_PREFIX_PATH $ENV{ROOTSYS})

# require ROOT
find_package( ROOT REQUIRED COMPONENTS RIO RooFitCore RooFit HistFactory RooStats MathCore Physics Minuit Foam XMLParser )
include(${ROOT_USE_FILE})

# check if we are in an ATLAS environment
find_package( AnalysisBase QUIET)

# require Boost
list(APPEND CMAKE_PREFIX_PATH $ENV{BOOST_HOME})
find_package( Boost REQUIRED COMPONENTS program_options )
include_directories(${Boost_INCLUDE_DIRS})

set(quickFitHeaders "")
set(quickFitSources "")

set(quickLinkDef ${PROJECT_SOURCE_DIR}/inc/LinkDef.h)
file(GLOB incPaths inc/*)
file(GLOB srcPaths src/*)
file(GLOB exePaths app/*)

IF(${AnalysisBase_FOUND})
  IF(NOT ${HAS_PARENT})
    atlas_project( quickFit 1.0.0
      USE AnalysisBase ${AnalysisBase_VERSION} )

    # Generate an environment setup script:
    lcg_generate_env( SH_FILE ${CMAKE_BINARY_DIR}/${ATLAS_PLATFORM}/env_setup.sh )
    install( FILES ${CMAKE_BINARY_DIR}/${ATLAS_PLATFORM}/env_setup.sh    DESTINATION . )

    # Set up the usage of CPack:
     set(CMAKE_INSTALL_PREFIX /InstallArea/${ATLAS_PLATFORM}/)
    atlas_cpack_setup()
  ENDIF()

  # register this as a package to ASG
  atlas_subdir( quickFit )
ENDIF()

foreach (_incPath ${incPaths})
	get_filename_component(_incName ${_incPath} NAME)
    	if(NOT ${_incName} MATCHES "LinkDef.h" AND NOT ${_incName} MATCHES "spdlog")
    	       list(APPEND quickFitHeaders ${_incName})
	endif()
endforeach()

foreach (_srcPath ${srcPaths})
	get_filename_component(_srcName ${_srcPath} NAME)
    	if(NOT ${_srcName} MATCHES "cintdictionary.cxx")
    	       list(APPEND quickFitSources "src/${_srcName}")
	endif()
endforeach()

set(quickApp "")

if(${AnalysisBase_FOUND})
  set(INSTTARG quickFitLib)
  # this section reflects the standard ASG way of configuring CMake
  # it is executed when compiling within an ASG environment
  set(CMAKE_INSTALL_PREFIX /InstallArea/${ATLAS_PLATFORM})
  atlas_add_root_dictionary( quickFitLib quickFitLibCintDict
    ROOT_HEADERS ${quickFitHeaders} ${quickFitLinkDef}
    EXTERNAL_PACKAGES ROOT )
  atlas_add_library( quickFitLib
    ${quickFitHeaders} ${quickFitSources} ${quickFitLibCintDict}
    PUBLIC_HEADERS quickFit
    PRIVATE_INCLUDE_DIRS ${ROOT_INCLUDE_DIRS}
    PRIVATE_LINK_LIBRARIES ${ROOT_LIBRARIES}
    )

  add_custom_target(quickFit-rootmap ALL
    COMMAND rootcling -f tmp.cxx -rml ${CMAKE_CURRENT_BINARY_DIR}/${ATLAS_PLATFORM}/lib/libquickFitLib.so  -rmf libquickFitLib.rootmap -I${CMAKE_CURRENT_SOURCE_DIR} ${quickFitHeaders} ${quickFitLinkDef}
    DEPENDS quickFitLib)

  set(CONF_INCLUDE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}" "${CMAKE_CURRENT_SOURCE_DIR}/quickFit" )
  set(CONF_LIBRARY_DIRS "${PROJECT_BINARY_DIR}/${ATLAS_PLATFORM}/lib")
  set(CONF_LIBRARIES    quickFitLib)

  foreach (_exePath ${exePaths})
    get_filename_component(_exeName ${_exePath} NAME_WE)
    get_filename_component(_exeFile ${_exePath} NAME)
    atlas_add_executable( ${_exeName} app/${_exeFile} LINK_LIBRARIES ${ROOT_LIBRARIES} quickFitLib Boost::program_options)
    list(APPEND quickApp ${_exeName})
  endforeach() 
  
else()
  if(EXISTS ${PROJECT_SOURCE_DIR}/RooFitExtensions)
    add_subdirectory(RooFitExtensions)
  endif()


  # require RooFitExtensions
  find_package(RooFitExtensions REQUIRED CONFIG PATHS ${PROJECT_SOURCE_DIR}/cmake ${CMAKE_BINARY_DIR} ${PROJECT_SOURCE_DIR}/RooFitExtensions)
  include_directories(${RooFitExtensions_INCLUDE_DIRS})
  link_directories(${RooFitExtensions_LIBRARY_DIRS})
  
  # Loop over source code
  include_directories(${PROJECT_SOURCE_DIR}/inc)
  
  # generate the dictionary source code
  ROOT_GENERATE_DICTIONARY(G__quick ${quickFitHeaders} LINKDEF ${quickLinkDef})
  
  add_library( quick SHARED ${quickFitSources} G__quick.cxx )
  
  # Build library
  target_link_libraries( quick ${ROOT_LIBRARIES} ${RooFitExtensions_LIBRARIES} )
  
  # Build executables  
  foreach (_exePath ${exePaths})
    get_filename_component(_exeName ${_exePath} NAME_WE)
    get_filename_component(_exeFile ${_exePath} NAME)
    add_executable( ${_exeName} app/${_exeFile} )
    target_link_libraries( ${_exeName} quick Boost::program_options )
    list(APPEND quickApp ${_exeName})
  endforeach() 
    
endif()


install(TARGETS ${quickApp} DESTINATION bin)
install(TARGETS quick LIBRARY DESTINATION lib)
