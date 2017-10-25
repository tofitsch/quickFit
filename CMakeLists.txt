#########################################################################################################
# Package: SFrame #######################################################################################
cmake_minimum_required( VERSION 2.8 )

# Declare the package name:
project( SFrame )

# require ROOT
find_package( ROOT REQUIRED COMPONENTS RooFitCore RooFit HistFactory RooStats )
include(${ROOT_USE_FILE})
include_directories(${ROOT_INCLUDE_DIRS})

find_package( RooFitExtensions QUIET )
if(${RooFitExtensions_FOUND})
  include_directories(${RooFitExtensions_INCLUDE_DIRS})
  link_directories(${RooFitExtensions_LIBRARY_DIRS})
endif()

find_package(Boost REQUIRED COMPONENTS program_options )
include_directories(${Boost_INCLUDE_DIRS})


set(SFrameHeaders AlgoBase.h CommonHead.h FlexibleInterpVarExt.h HggMG5aMCNLOLineShapePdf.h RooFitHead.h RooStatsHead.h auxUtils.h fitTool.h FlexibleInterpVarMkII.h HggTwoSidedCBPdf.h RooFormulaVarExt.h utils.h)
set(SFrameSources src/FlexibleInterpVarExt.cxx src/FlexibleInterpVarMkII.cxx src/HggMG5aMCNLOLineShapePdf.cxx src/HggTwoSidedCBPdf.cxx src/RooFormulaVarExt.cxx src/fitTool.cxx)

include_directories(${PROJECT_SOURCE_DIR} ${PROJECT_SOURCE_DIR}/inc)

# generate the dictionary source code
ROOT_GENERATE_DICTIONARY(G__SFrame ${SFrameHeaders} LINKDEF inc/quickFit_LinkDef.h)

add_library( SFrame SHARED ${SFrameSources} G__SFrame.cxx)

SET(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${PROJECT_SOURCE_DIR}/bin")
add_executable( quickFit app/quickFit.cxx)
target_link_libraries( quickFit SFrame ${ROOT_LIBRARIES} ${Boost_LIBRARIES} ${RooFitExtensions_LIBRARIES})
