cmake_minimum_required(VERSION 3.20)
project(KRN_DATA LANGUAGES CXX)

# ---- Default build type (ENC-1586, as krn ENC-1548) ----
# An empty CMAKE_BUILD_TYPE breaks the fetched Arrow's configure (an unquoted
# string(TOLOWER ${CMAKE_BUILD_TYPE} ...)), so default it to Release, as krn
# does. Top-level and single-config only; a non-empty -DCMAKE_BUILD_TYPE
# always wins.
get_property(_kd_multi_config GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if (CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR AND NOT _kd_multi_config AND "${CMAKE_BUILD_TYPE}" STREQUAL "")
  set(CMAKE_BUILD_TYPE Release CACHE STRING
    "Build type (single-config generators). Defaulted to Release when empty." FORCE)
  message(STATUS "krn-data: CMAKE_BUILD_TYPE was empty, defaulted to Release")
endif()

# krn-data's own options are spelled KRN_DATA_BUILD_* and KRN_DATA_KRN_*.
# Never KRN_BUILD_*, which the engine reads, and never KRN_DATA_ARROW_*,
# KRN_DATA_DBN_* or KRN_DATA_TEST_*, which the engine's data/ already uses.
option(KRN_DATA_BUILD_TESTS "Build krn_data_tests and register it with ctest" ON)
# ENC-1487. The B2 harness (data/bench/). OFF by default and never a ctest case:
# it needs the retained sample DBN, which is not in this repo, and a benchmark
# that skips when its input is absent looks exactly like one that passed.
# ENC-1485 adds krn_b1_transport (B1) under the same option; it fetches
# clickhouse-cpp and needs a live ClickHouse to run.
option(KRN_DATA_BUILD_BENCHMARKS
  "Build krn_b2_bench (B2) and krn_b1_transport (B1, fetches clickhouse-cpp)" OFF)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ---- The engine pin: krn only through krn-common (chart fill SPEC D-w) ----
# krn-data fetches ONE thing, krn-common at a full 40-character commit of its
# main, and takes the engine (Dynacharting/krn) transitively from krn-common's
# own pin. The edge is krn-data -> krn-common -> krn, never the reverse.
#
# KRN_DATA_KRN_COMMIT is not fetched. It is the engine SHA this repo is
# written against, and cmake/KrnEngine.cmake fails the configure unless it
# equals krn-common's KRN_COMMON_KRN_COMMIT and the engine HEAD actually
# fetched: one engine SHA, or no build. Engine upgrades go to krn-common
# first; the krn-data bump is then one diff naming both SHAs (plus
# KRN_DATA_KRN_TARGETS if the engine's consumed-mode targets changed).
set(_kd_pin_common_repository "https://github.com/Dynacharting/krn-common.git")
set(_kd_pin_common_commit     "9890b29fe55ffb8ce677b1b23a62bf1ab94d800a")
set(_kd_pin_commit            "b73328662f8deadb556261370f48dd7a9062869a")
set(KRN_DATA_KRN_TARGETS krn_engine krn_host krn_plugin_reference)

# Before D-w this repo fetched krn itself from KRN_DATA_KRN_REPOSITORY. A
# value left in an old build tree's cache would now be silently ignored.
if (DEFINED KRN_DATA_KRN_REPOSITORY)
  message(FATAL_ERROR
    "krn-data: KRN_DATA_KRN_REPOSITORY='${KRN_DATA_KRN_REPOSITORY}' is set, but "
    "krn-data no longer fetches krn: it takes the engine through krn-common's "
    "pin (chart fill SPEC D-w). Clear it with -U KRN_DATA_KRN_REPOSITORY; to "
    "build another engine use -DKRN_DATA_KRN_COMMON_COMMIT=<krn-common sha> or "
    "-DFETCHCONTENT_SOURCE_DIR_KRN=<krn checkout>.")
endif()

# ENC-1633, carried to krn-common. -DKRN_DATA_KRN_COMMON_COMMIT=<sha> (and
# -DKRN_DATA_KRN_COMMON_REPOSITORY=<url>) build another krn-common without
# editing this file; -DKRN_DATA_KRN_COMMIT=<sha> asserts another engine SHA.
# Every check in cmake/KrnEngine.cmake still applies, so an engine SHA that
# disagrees with krn-common's pin fails. The defaults are deliberately NOT
# cache entries: a cached default would survive a pin bump in an existing
# build tree. A -D value is cached, so it sticks to that build tree until
# `-U <name>`, and every configure says so.
foreach (_kd_v IN ITEMS COMMON_REPOSITORY COMMON_COMMIT COMMIT)
  string(TOLOWER "${_kd_v}" _kd_lc)
  if (DEFINED KRN_DATA_KRN_${_kd_v} AND NOT KRN_DATA_KRN_${_kd_v} STREQUAL _kd_pin_${_kd_lc})
    message(WARNING
      "krn-data: KRN_DATA_KRN_${_kd_v} overridden to '${KRN_DATA_KRN_${_kd_v}}'; "
      "the repository pins '${_kd_pin_${_kd_lc}}'. Clear it with -U KRN_DATA_KRN_${_kd_v}.")
  elseif (NOT DEFINED KRN_DATA_KRN_${_kd_v})
    set(KRN_DATA_KRN_${_kd_v} "${_kd_pin_${_kd_lc}}")
  endif()
endforeach()

include("${PROJECT_SOURCE_DIR}/cmake/KrnEngine.cmake")

if (KRN_DATA_BUILD_TESTS)
  include(FetchContent)
  # googletest v1.14.0, the engine's own test framework version, by commit.
  FetchContent_Declare(googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        f8d7d77c06936315286eb55f8de22cd23c188571
  )
  set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
  set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
  FetchContent_MakeAvailable(googletest)

  enable_testing()

  # RecordIngressParityTest reads data/include/krn/data/RecordFieldSource.hpp
  # (here) and include/krn/engine/JsonFieldSource.hpp (the engine) under one
  # KRN_TEST_SOURCE_DIR, so that root is a build-tree overlay of both.
  set(_kd_test_source_root "${CMAKE_BINARY_DIR}/krn_test_source_dir")
  file(MAKE_DIRECTORY "${_kd_test_source_root}")
  file(CREATE_LINK "${PROJECT_SOURCE_DIR}/data" "${_kd_test_source_root}/data" SYMBOLIC)
  file(CREATE_LINK "${krn_SOURCE_DIR}/include" "${_kd_test_source_root}/include" SYMBOLIC)

  # The L1 schema gate and its self-test, as the engine registered them.
  find_package(Python3 COMPONENTS Interpreter)
  if (NOT Python3_Interpreter_FOUND)
    message(FATAL_ERROR
      "krn-data: no Python3 interpreter, so krn_schema_no_compute cannot run. "
      "Install one, or pass -DKRN_DATA_BUILD_TESTS=OFF.")
  endif()
  add_test(NAME krn_schema_no_compute
    COMMAND "${Python3_EXECUTABLE}"
            "${PROJECT_SOURCE_DIR}/data/schema/check_no_compute.py"
            lint "${PROJECT_SOURCE_DIR}/data/schema/clickhouse.sql")
  set_tests_properties(krn_schema_no_compute PROPERTIES TIMEOUT 120)
  add_test(NAME krn_schema_no_compute_selftest
    COMMAND "${Python3_EXECUTABLE}"
            "${PROJECT_SOURCE_DIR}/data/schema/check_no_compute.py"
            self-test)
  set_tests_properties(krn_schema_no_compute_selftest PROPERTIES TIMEOUT 120)
else()
  message(STATUS "krn-data: KRN_DATA_BUILD_TESTS=OFF, no tests registered")
endif()

# krn_data, krn_ingest and (with KRN_DATA_BUILD_TESTS) krn_data_tests.
add_subdirectory(data)
