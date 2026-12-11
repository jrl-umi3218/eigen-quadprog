cmake_minimum_required(VERSION 3.22)

if(NOT DEFINED CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 17)
endif()
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CXX_DISABLE_WERROR True)
set(DOXYGEN_USE_MATHJAX "YES")

project(
  eigen-quadprog
  VERSION 1.1.5
  DESCRIPTION "QuadProg QP solver through Eigen3 library."
  HOMEPAGE_URL "https://github.com/jrl-umi3218/eigen-quadprog"
  LANGUAGES C CXX)

include(cmake/get-jrl-cmakemodules.cmake)
jrl_configure_defaults()

jrl_option(BUILD_TESTING "Build unit tests." ON)
jrl_option(USE_F2C "Use f2c converted code (usually slower)." OFF)
if(WIN32)
  set(USE_FORTRAN_SUBDIRECTORY_DEFAULT ON)
else()
  set(USE_FORTRAN_SUBDIRECTORY_DEFAULT OFF)
endif()
option(USE_FORTRAN_SUBDIRECTORY
       "Use cmake to generate sub project for fortran parts"
       ${USE_FORTRAN_SUBDIRECTORY_DEFAULT})

jrl_find_package(Eigen3 REQUIRED EXPECTED_TARGETS Eigen3::Eigen)

if(MSVC)
  if(USE_FORTRAN_SUBDIRECTORY)
    set(CMAKE_MSVCIDE_RUN_PATH
        "\$(SolutionDir)/src/\$(Configuration);\$(SolutionDir)/src/quadprog_fortran"
    )
  else()
    set(CMAKE_MSVCIDE_RUN_PATH "\$(SolutionDir)/src/\$(Configuration)")
  endif()
endif(MSVC)

# ##############################################################################

add_subdirectory(src)

if(BUILD_TESTING)
  enable_testing()
  add_subdirectory(tests)
endif()

jrl_export_package()
jrl_print_options_summary()
