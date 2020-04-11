# - Try to find RooFitExtensions
# Once done this will define
#  RooFitExtensions_FOUND - System has RooFitExtensions
#  RooFitExtensions_INCLUDE_DIRS - The RooFitExtensions include directories
#  RooFitExtensions_LIBRARIES - The libraries needed to use RooFitExtensions
#  RooFitExtensions_DEFINITIONS - Compiler switches required for using RooFitExtensions

FIND_PATH(RooFitExtensions_INCLUDE_DIR HINTS) # Add your path here

FIND_LIBRARY(RooFitExtensions_LIBRARY NAMES RooFitExtensions RooFitExtensions.so RooFitExtensions.dylib HINTS) # Add your path here

INCLUDE(FindPackageHandleStandardArgs)
# handle the QUIETLY and REQUIRED arguments and set RooFitExtensions_FOUND to TRUE
# if all listed variables are TRUE
FIND_PACKAGE_HANDLE_STANDARD_ARGS(RooFitExtensions DEFAULT_MSG
  RooFitExtensions_LIBRARY RooFitExtensions_INCLUDE_DIR)

MARK_AS_ADVANCED(RooFitExtensions_INCLUDE_DIR RooFitExtensions_LIBRARY )

SET(RooFitExtensions_LIBRARIES ${RooFitExtensions_LIBRARY} )
SET(RooFitExtensions_INCLUDE_DIRS ${RooFitExtensions_INCLUDE_DIR} )
