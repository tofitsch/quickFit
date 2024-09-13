##################################################################################################
# Package: quickFit ##############################################################################
cmake_minimum_required( VERSION 3.1 )
set(CMAKE_MACOSX_RPATH 1)
cmake_policy(SET CMP0028 NEW)

# Declare the package name only if 'project()' has not been called yet.
if(NOT DEFINED PROJECT_NAME)
  project(quickFit)
  set(HAS_PARENT 0)
else()
  set(HAS_PARENT 1)
endif()

option(REQUIRE_ROOFITEXTENSIONS "Require RooFitExtensions (only disable if using the old HCombRoot releases)" ON)

# You need to tell CMake where to find the ROOT installation. This can be done in a number of ways:
#   - ROOT built with classic configure/make use the provided $ROOTSYS/etc/cmake/FindROOT.cmake
#   - ROOT built with CMake. Add in CMAKE_PREFIX_PATH the installation prefix for ROOT
list(APPEND CMAKE_PREFIX_PATH $ENV{ROOTSYS})

# require ROOT
find_package( ROOT REQUIRED COMPONENTS RIO RooFitCore RooFit HistFactory RooStats MathCore Physics Minuit Foam XMLParser )
include(${ROOT_USE_FILE})
message("using ROOT use file ${ROOT_USE_FILE}")
# Ensure ROOT_GENERATE_DICTIONARY is available
if(NOT COMMAND ROOT_GENERATE_DICTIONARY)
  message(FATAL_ERROR "ROOT_GENERATE_DICTIONARY macro not found.")
endif()

# set include directories
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/inc ${CMAKE_CURRENT_SOURCE_DIR}/src ${CMAKE_CURRENT_SOURCE_DIR} ${Boost_INCLUDE_DIRS})
get_directory_property(incdirs INCLUDE_DIRECTORIES)

# require Boost
list(APPEND CMAKE_PREFIX_PATH $ENV{BOOST_HOME})
find_package( Boost REQUIRED COMPONENTS program_options )

# glob the sources
set(quickApp "")
file(GLOB quickFitHeaders RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} inc/*.h)
file(GLOB quickFitSources RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} src/*.cxx)
file(GLOB quickFitExecs RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} app/*.cxx)

# set and check the linkdef file
set(quickLinkDef "src/LinkDef.h")
find_file(linkFile ${quickLinkDef} HINTS ${incdirs})
if(NOT EXISTS ${linkFile})
  message(FATAL_ERROR "${quickLinkDef} not found")
endif()

# check if we are in an ATLAS environment
find_package( AnalysisBase QUIET)      
IF(${AnalysisBase_FOUND})
  # this section reflects the standard ASG way of configuring CMake
  # it is executed when compiling within an ASG environment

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
  atlas_depends_on_subdirs ( PUBLIC RooFitExtensions )
  
  set(INSTTARG quickFitLib)
  find_package( GTest )  
  set(CMAKE_INSTALL_PREFIX /InstallArea/${ATLAS_PLATFORM})
  atlas_add_root_dictionary( quickFitLib quickFitLibCintDict
    ROOT_HEADERS ${quickFitHeaders} ${quickLinkDef}
    EXTERNAL_PACKAGES ROOT )
  atlas_add_library( quickFitLib quickFitLibCintDict
    ${quickFitHeaders} ${quickFitSources}
    PUBLIC_HEADERS inc
    INCLUDE_DIRS ${RooFitExtensions_INCLUDE_DIRS} 
    LINK_LIBRARIES RooFitExtensionsLib
    PRIVATE_INCLUDE_DIRS ${ROOT_INCLUDE_DIRS}
    PRIVATE_LINK_LIBRARIES ${ROOT_LIBRARIES} 
  )

  foreach (_exePath ${quickFitExecs})
    get_filename_component(_exeName ${_exePath} NAME_WE)
    get_filename_component(_exeFile ${_exePath} NAME)
    atlas_add_executable( ${_exeName} app/${_exeFile} LINK_LIBRARIES ${ROOT_LIBRARIES} quickFitLib Boost::program_options)
  endforeach() 
  
else()
  set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
  set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
  set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
  if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
    set(CMAKE_INSTALL_PREFIX ${PROJECT_SOURCE_DIR} CACHE PATH "..." FORCE)
  endif()
  set(CMAKE_INSTALL_LIBDIR ${CMAKE_INSTALL_PREFIX}/lib)
  
  file(MAKE_DIRECTORY ${PROJECT_SOURCE_DIR}/lib)
  file(MAKE_DIRECTORY ${PROJECT_SOURCE_DIR}/bin)
  
  if(REQUIRE_ROOFITEXTENSIONS)
    if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/RooFitExtensions)
      add_subdirectory(RooFitExtensions)
    endif()
    find_package(RooFitExtensions REQUIRED CONFIG PATHS ${PROJECT_SOURCE_DIR}/cmake ${CMAKE_BINARY_DIR} ${PROJECT_SOURCE_DIR}/RooFitExtensions)
    include_directories(${RooFitExtensions_INCLUDE_DIRS} ${incdirs})
    link_directories(${RooFitExtensions_LIBRARY_DIRS})
  else()
    message(STATUS "Skipping RooFitExtensions.")
  endif()

  # generate the dictionary source code
  message(${quickLinkDef})
  message(G__quick ${quickFitHeaders} LINKDEF ${quickLinkDef})
  
  add_library( quick SHARED ${quickFitSources} G__quick.cxx )
  target_link_libraries( quick ${ROOT_LIBRARIES} ${RooFitExtensions_LIBRARIES} )
  ROOT_GENERATE_DICTIONARY(G__quick ${quickFitHeaders} LINKDEF ${quickLinkDef})
  
  # Build executables
  foreach (_exePath ${quickFitExecs})
    get_filename_component(_exeName ${_exePath} NAME_WE)
    get_filename_component(_exeFile ${_exePath} NAME)
    add_executable( ${_exeName} app/${_exeFile} )
    set_target_properties( ${_exeName} PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
    target_link_libraries( ${_exeName} quick Boost::program_options )
    list(APPEND quickApp ${_exeName})
  endforeach()

  install(TARGETS quick LIBRARY DESTINATION lib)
  install(TARGETS ${quickApp} DESTINATION bin)  
endif()

enable_testing()



