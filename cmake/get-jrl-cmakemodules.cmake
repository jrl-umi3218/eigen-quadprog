# Get jrl-cmakemodules v2.

set(JRL_CMAKEMODULES_USE_V2
    ON
    CACHE BOOL "Use jrl-cmakemodules v2")

if(JRL_CMAKEMODULES_SOURCE_DIR)
  add_subdirectory("${JRL_CMAKEMODULES_SOURCE_DIR}" jrl-cmakemodules)
  return()
endif()

if(DEFINED ENV{JRL_CMAKEMODULES_SOURCE_DIR})
  add_subdirectory("$ENV{JRL_CMAKEMODULES_SOURCE_DIR}" jrl-cmakemodules)
  return()
endif()

find_package(jrl-cmakemodules 2.0.0 CONFIG QUIET)
if(jrl-cmakemodules_FOUND)
  return()
endif()

include(FetchContent)
FetchContent_Declare(
  jrl-cmakemodules
  GIT_REPOSITORY https://github.com/jrl-umi3218/jrl-cmakemodules
  GIT_TAG master)
FetchContent_MakeAvailable(jrl-cmakemodules)
