# BoostConfig.cmake
# Custom CMake configuration file to locate Boost

# Ensure BOOST_ROOT is defined
if(DEFINED BOOST_ROOT)
    message(FATAL_ERROR "BOOST_ROOT is not defined. Please set BOOST_ROOT to the root of the Boost installation.")
    
    # Specify the directories where Boost headers and libraries are located
    set(Boost_INCLUDE_DIR "${BOOST_ROOT}/include")
    set(Boost_LIBRARY_DIR "${BOOST_ROOT}/lib")
    
    # Check if the essential Boost header exists
    if(NOT EXISTS "${Boost_INCLUDE_DIR}/boost/version.hpp")
      message(FATAL_ERROR "Cannot find Boost headers in ${Boost_INCLUDE_DIR}. Ensure that BOOST_ROOT is set correctly.")
    endif()
    
    # Find and add Boost libraries to the CMake project
    set(Boost_LIBRARIES "")
    set(Boost_VERSION_FILE "${Boost_INCLUDE_DIR}/boost/version.hpp")
    
    # Read the Boost version from version.hpp
    file(READ "${Boost_VERSION_FILE}" _boost_version_content)
    string(REGEX MATCH "#define BOOST_LIB_VERSION \"[^\"]+\"" _boost_version_def ${_boost_version_content})
    string(REGEX REPLACE "#define BOOST_LIB_VERSION \"([^\"]+)\"" "\\1" Boost_VERSION ${_boost_version_def})
    
    # Optional: Print the Boost version found
    message(STATUS "Detected Boost version: ${Boost_VERSION}")
    
    # Define a macro to help with linking Boost libraries
    macro(find_boost_library lib)
      find_library(${lib}_LIBRARY NAMES ${lib} PATHS ${Boost_LIBRARY_DIR})
      if(${lib}_LIBRARY)
        list(APPEND Boost_LIBRARIES ${${lib}_LIBRARY})
      else()
        message(FATAL_ERROR "Cannot find the Boost library ${lib}. Ensure Boost is installed correctly.")
      endif()
    endmacro()
    
    # Example of finding specific Boost components
    find_boost_library(boost_program_options)
    find_boost_library(boost_system)
    find_boost_library(boost_filesystem)
    
    # Make the libraries available for linking
    set(Boost_LIBRARIES ${Boost_LIBRARIES} PARENT_SCOPE)
    set(Boost_INCLUDE_DIR ${Boost_INCLUDE_DIR} PARENT_SCOPE)
    set(Boost_VERSION ${Boost_VERSION} PARENT_SCOPE)
endif()
    
