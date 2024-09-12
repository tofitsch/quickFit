##################################################################################################
# Package: quickFit ##############################################################################
cmake_minimum_required( VERSION 3.1 )

# Declare the package name only if 'project()' has not been called yet.
if(NOT DEFINED PROJECT_NAME)
  project(quickFit)
  set(HAS_PARENT 0)
else()
  set(HAS_PARENT 1)
endif()

option(REQUIRE_ROOFITEXTENSIONS "Require RooFitExtensions (only disable if using the old HCombRoot releases)" ON)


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
FOREACH(incfile ${ROOT_USE_FILE})
  include(${incfile})
ENDFOREACH()

# require Boost
list(APPEND CMAKE_PREFIX_PATH $ENV{BOOST_HOME})
find_package( Boost REQUIRED COMPONENTS program_options )
include_directories(${Boost_INCLUDE_DIRS})

set(quickFitHeaders "")
set(quickFitSources "")
set(quickLinkDef ${CMAKE_CURRENT_SOURCE_DIR}/inc/LinkDef.h)

if(NOT EXISTS ${quickLinkDef})
  message(FATAL_ERROR "${quickLinkDef} not found")
endif()

file(GLOB incPaths RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} inc/*)
file(GLOB srcPaths RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} src/*)
file(GLOB exePaths RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} app/*)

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

# Loop over source code
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/inc)

# check if we are in an ATLAS environment
find_package( AnalysisBase QUIET)      
IF(${AnalysisBase_FOUND})
  IF(NOT ${HAS_PARENT})
    atlas_ctest_setup() # Set up the project:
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

  set(INSTTARG quickFitLib)
  # this section reflects the standard ASG way of configuring CMake
  # it is executed when compiling within an ASG environment
  set(CMAKE_INSTALL_PREFIX /InstallArea/${ATLAS_PLATFORM})
  atlas_add_root_dictionary( quickFitLib quickFitLibCintDict
    ROOT_HEADERS ${quickFitHeaders} ${quickLinkDef}
    EXTERNAL_PACKAGES ROOT )
  atlas_add_library( quickFitLib
    ${quickFitHeaders} ${quickFitSources} ${quickFitLibCintDict}
    PUBLIC_HEADERS inc
    PRIVATE_INCLUDE_DIRS ${ROOT_INCLUDE_DIRS}
    PRIVATE_LINK_LIBRARIES ${ROOT_LIBRARIES}
  )

  set(CONF_INCLUDE_DIRS "${CMAKE_CMAKE_CURRENT_SOURCE_DIR}" "${CMAKE_CMAKE_CURRENT_SOURCE_DIR}/quickFit" )
  set(CONF_LIBRARY_DIRS "${PROJECT_BINARY_DIR}/${ATLAS_PLATFORM}/lib")
  set(CONF_LIBRARIES    quickFitLib)

  foreach (_exePath ${exePaths})
    get_filename_component(_exeName ${_exePath} NAME_WE)
    get_filename_component(_exeFile ${_exePath} NAME)
    atlas_add_executable( ${_exeName} app/${_exeFile} LINK_LIBRARIES ${ROOT_LIBRARIES} quickFitLib Boost::program_options DESTINATION bin)
    list(APPEND quickApp ${_exeName})
  endforeach() 
  
else()
  if(REQUIRE_ROOFITEXTENSIONS)
    if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/RooFitExtensions)
      add_subdirectory(RooFitExtensions)
    endif()
    find_package(RooFitExtensions REQUIRED CONFIG PATHS ${PROJECT_SOURCE_DIR}/cmake ${CMAKE_BINARY_DIR} ${PROJECT_SOURCE_DIR}/RooFitExtensions)
    include_directories(${RooFitExtensions_INCLUDE_DIRS})
    link_directories(${RooFitExtensions_LIBRARY_DIRS})
  else()
    message(STATUS "Skipping RooFitExtensions.")
  endif()

  # generate the dictionary source code
  message(${quickLinkDef})
  message(G__quick ${quickFitHeaders} LINKDEF ${quickLinkDef})  
  ROOT_GENERATE_DICTIONARY(G__quick ${quickFitHeaders} LINKDEF ${quickLinkDef})
  
  add_library( quick SHARED ${quickFitSources} G__quick.cxx )
  
  # Build library
  target_link_libraries( quick ${ROOT_LIBRARIES} ${RooFitExtensions_LIBRARIES} )
  
  # Build executables  
  foreach (_exePath ${exePaths})
    get_filename_component(_exeName ${_exePath} NAME_WE)
    get_filename_component(_exeFile ${_exePath} NAME)
    add_executable( ${_exeName} app/${_exeFile} )
    set_target_properties( ${_exeName} PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
    target_link_libraries( ${_exeName} quick Boost::program_options )
    list(APPEND quickApp ${_exeName})
  endforeach() 

  install(TARGETS quick LIBRARY DESTINATION lib)
  
endif()

enable_testing()

install(TARGETS ${quickApp} DESTINATION bin)

