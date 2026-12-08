# COPYRIGHT_BEGIN
#
# The MIT License (MIT)
#
# Copyright (c) 2025 Wizzer Works
#
# Permission is hereby granted, free of charge, to any person obtaining a copy
# of this software and associated documentation files (the "Software"), to deal
# in the Software without restriction, including without limitation the rights
# to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
# copies of the Software, and to permit persons to whom the Software is
# furnished to do so, subject to the following conditions:
#
# The above copyright notice and this permission notice shall be included in all
# copies or substantial portions of the Software.
#
# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
# AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
# LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
# OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
# SOFTWARE.
#
#  For information concerning this header file, contact Mark S. Millard,
#  of Wizzer Works at msm@wizzerworks.com.
#
#  More information concerning Wizzer Works may be found at
#
#  For information concerning this header file, contact Mark S. Millard,
#  of Wizzer Works at msm@wizzerworks.com.
#

# Unit tests of the Magic Lantern Authoring Toolkit (ATK), see
# ATK/test/doc/mle-atk-Test-Plan.docx.
#
#   cmake -S ATK/test/linux/libAtk-test -B build/test -DCMAKE_BUILD_TYPE=Debug \
#         -DCMAKE_PREFIX_PATH="$MLE_ROOT"
#   cmake --build build/test
#   ctest --test-dir build/test --output-on-failure

cmake_minimum_required(VERSION 3.10 FATAL_ERROR)
project(libatktest VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if (DEFINED ENV{MLE_ROOT})
  message(STATUS "MLE_ROOT=" $ENV{MLE_ROOT})
else()
  message(STATUS "MLE_ROOT NOT SET")
  set(ENV{MLE_ROOT} "/opt/MagicLantern")
  message(STATUS "Using " $ENV{MLE_ROOT})
endif()
set(ATK_LIB_DIR $ENV{MLE_ROOT}/lib/rehearsal)

find_package(GTest REQUIRED)
find_package(Threads REQUIRED)
find_package(X11 REQUIRED)

# A Debug library has the postfix d (libmleatkd.so, libmlertd.so).
if (CMAKE_BUILD_TYPE STREQUAL "Debug")
  set(ATK_POSTFIX d)
else()
  set(ATK_POSTFIX "")
endif()

# libmleatk, and the libraries that its undefined symbols need: the Runtime
# Engine (in lib/rehearsal) and the Core libraries (in lib).
foreach(lib mleatk mlert dwp mlmath mlutil)
  string(TOUPPER ${lib} upper)
  if (lib MATCHES "^(mleatk|mlert)$")
    set(hint ${ATK_LIB_DIR})
  else()
    set(hint $ENV{MLE_ROOT}/lib)
  endif()
  find_library(${upper}_LIBRARY NAMES ${lib}${ATK_POSTFIX} HINTS ${hint} NO_DEFAULT_PATH)
  if (NOT ${upper}_LIBRARY)
    message(FATAL_ERROR "Could not find lib${lib}${ATK_POSTFIX} in ${hint}. "
      "Install mle-core-util, mle-core-math, mle-core-dwp, mle-core-mlert and mle-atk into MLE_ROOT first.")
  endif()
  message(STATUS "Using ${${upper}_LIBRARY}")
  list(APPEND ATK_LIBRARIES ${${upper}_LIBRARY})
endforeach()

add_compile_definitions(
  MLE_REHEARSAL
  MLE_DIGITAL_WORKPRINT
  MLE_NOT_UTIL_DLL
  MLE_NOT_MATH_DLL
  MLE_NOT_DWP_DLL
  MLE_NOT_RUNTIME_DLL
  MLE_NOT_3DCAMERACARRIER_DLL
  MLE_NOT_3DSET_DLL
  $<$<CONFIG:Debug>:MLE_DEBUG>)

set(ATK_TESTS
  libatktest/testChild.cpp
  libatktest/testWireMsg.cpp
  libatktest/testWire.cpp
  libatktest/testBasicArray.cpp
  libatktest/testWired.cpp
  libatktest/testPlayerProtocol.cpp
  libatktest/testActorMessages.cpp
  libatktest/testPlayerLife.cpp)

add_executable(exampleProgram exampleProgram/exampleProgram.cpp libatktest/fixtures.cpp ${ATK_TESTS})
target_include_directories(exampleProgram PRIVATE
  libatktest
  $ENV{MLE_ROOT}/include
  $<TARGET_PROPERTY:GTest::gtest,INTERFACE_INCLUDE_DIRECTORIES>)
target_link_libraries(exampleProgram
  ${ATK_LIBRARIES}
  ${X11_X11_LIB}
  GTest::gtest
  ${CMAKE_DL_LIBS}
  Threads::Threads)

# The wire function modules that the tests load. A module is not linked with
# the ATK: it uses the one of the program that loads it.
set(ATK_PLUGIN_DIR ${CMAKE_CURRENT_BINARY_DIR}/plugins)
foreach(module MleEchoWireFunc MleBrokenWireFunc)
  add_library(${module} MODULE libatktest/${module}.cpp)
  target_include_directories(${module} PRIVATE $ENV{MLE_ROOT}/include)
  set_target_properties(${module} PROPERTIES
    PREFIX "" LIBRARY_OUTPUT_DIRECTORY ${ATK_PLUGIN_DIR})
  add_dependencies(exampleProgram ${module})
endforeach()
target_compile_definitions(exampleProgram PRIVATE
  ATK_TEST_PLUGIN_DIR="${ATK_PLUGIN_DIR}")

# The tests of the stage (PlayerStageDisplayTest) are a program of their own:
# they need Coin, SoXt, the stage and sets of mle-parts, and a display (Xvfb in
# CI). The modules of mle-parts have no soname, no lib prefix and no postfix
# that find_library knows: they are linked by file name, as the player is.
option(ATK_STAGE_TESTS "Build the tests that need a stage and a display" OFF)
if (ATK_STAGE_TESTS)
  find_library(COIN_LIBRARY NAMES Coin REQUIRED)
  find_library(SOXT_LIBRARY NAMES SoXt REQUIRED)
  find_library(FREEIMAGE_LIBRARY NAMES freeimage REQUIRED)
  find_library(XT_LIBRARY NAMES Xt REQUIRED)
  # Motif must be loaded before Xt, or SoXt fails with an X error.
  find_library(XM_LIBRARY NAMES Xm REQUIRED)
  find_path(COIN_INCLUDE_DIR Inventor/SoDB.h REQUIRED)
  find_path(SOXT_INCLUDE_DIR Inventor/Xt/SoXt.h REQUIRED)
  # The tests load through the tool, with the loaders of mle-loaders.
  find_library(MLLOADERS_LIBRARY NAMES mlloaders${ATK_POSTFIX}
    HINTS ${ATK_LIB_DIR} NO_DEFAULT_PATH REQUIRED)
  foreach(part Mle3dRole Mle2dRole Mle3dColorMapMediaRef Mle3dModelMediaRef
      Mle3dTextureMapMediaRef Mle3dSet Mle2dSet MleIvStage)
    list(APPEND PARTS_LIBRARIES -l:${part}${ATK_POSTFIX}.so)
  endforeach()

  add_executable(stageProgram exampleProgram/exampleProgram.cpp
    libatktest/fixtures.cpp libatktest/testPlayerStage.cpp)
  target_include_directories(stageProgram PRIVATE
    libatktest
    $ENV{MLE_ROOT}/include
    ${COIN_INCLUDE_DIR}
    ${SOXT_INCLUDE_DIR}
    $<TARGET_PROPERTY:GTest::gtest,INTERFACE_INCLUDE_DIRECTORIES>)
  target_compile_definitions(stageProgram PRIVATE
    MLE_NOT_IVSTAGE_DLL MLE_INTERNAL ML_MATH_DEBUG=0 ML_FIXED_POINT=0)
  target_link_options(stageProgram PRIVATE -Wl,--no-as-needed -L${ATK_LIB_DIR})
  target_link_libraries(stageProgram
    ${PARTS_LIBRARIES}
    ${MLLOADERS_LIBRARY}
    ${ATK_LIBRARIES}
    ${SOXT_LIBRARY}
    ${COIN_LIBRARY}
    ${FREEIMAGE_LIBRARY}
    ${XM_LIBRARY}
    ${XT_LIBRARY}
    ${X11_X11_LIB}
    GTest::gtest
    ${CMAKE_DL_LIBS}
    Threads::Threads)
endif()

# The fuzz target of what a player reads from the other process
# (fuzz/fuzzAtk.cxx). With -DATKTEST_LIBFUZZER=ON and clang it is a libFuzzer
# fuzzer; otherwise it is built with a driver that replays the files it is given
# (and can mutate them), and ctest replays the seeds in fuzz/seeds through it.
option(ATKTEST_LIBFUZZER "Build fuzzAtk with libFuzzer (needs clang)" OFF)
add_executable(fuzzAtk fuzz/fuzzAtk.cxx)
target_include_directories(fuzzAtk PRIVATE libatktest $ENV{MLE_ROOT}/include)
target_link_libraries(fuzzAtk
  ${ATK_LIBRARIES}
  ${X11_X11_LIB}
  ${CMAKE_DL_LIBS}
  Threads::Threads)
if (ATKTEST_LIBFUZZER)
  if (NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    message(FATAL_ERROR "ATKTEST_LIBFUZZER needs clang (libFuzzer)")
  endif()
  target_compile_options(fuzzAtk PRIVATE -fsanitize=fuzzer)
  target_link_options(fuzzAtk PRIVATE -fsanitize=fuzzer)
else()
  target_sources(fuzzAtk PRIVATE fuzz/standaloneDriver.cxx)
endif()

# Register each test with ctest, so a failure is reported for the test that
# failed and tests can be selected with "ctest -R". A test of the stage has
# Display in the name of its fixture (ctest -E Display).
include(GoogleTest)
enable_testing()
gtest_discover_tests(exampleProgram
  DISCOVERY_TIMEOUT 30
  PROPERTIES ENVIRONMENT
    "MLE_ROOT=$ENV{MLE_ROOT};LD_LIBRARY_PATH=${ATK_LIB_DIR}:$ENV{MLE_ROOT}/lib")

if (NOT ATKTEST_LIBFUZZER)
  file(GLOB FUZZ_SEEDS ${CMAKE_CURRENT_SOURCE_DIR}/fuzz/seeds/*)
  list(SORT FUZZ_SEEDS)
  add_test(NAME fuzz-replay COMMAND fuzzAtk ${FUZZ_SEEDS})
  add_test(NAME fuzz-mutate COMMAND fuzzAtk -mutate=20000 -seed=1 ${FUZZ_SEEDS})
  set_tests_properties(fuzz-replay fuzz-mutate PROPERTIES TIMEOUT 600 ENVIRONMENT
    "MLE_ROOT=$ENV{MLE_ROOT};LD_LIBRARY_PATH=${ATK_LIB_DIR}:$ENV{MLE_ROOT}/lib")
endif()

if (ATK_STAGE_TESTS)
  get_filename_component(COIN_LIB_DIR ${COIN_LIBRARY} DIRECTORY)
  get_filename_component(SOXT_LIB_DIR ${SOXT_LIBRARY} DIRECTORY)
  # A reply that never comes fails the test.
  gtest_discover_tests(stageProgram
    DISCOVERY_TIMEOUT 30
    PROPERTIES TIMEOUT 60 ENVIRONMENT
      "MLE_ROOT=$ENV{MLE_ROOT};LD_LIBRARY_PATH=${ATK_LIB_DIR}:$ENV{MLE_ROOT}/lib:${COIN_LIB_DIR}:${SOXT_LIB_DIR}")
endif()
