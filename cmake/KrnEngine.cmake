# Fetch krn-common at KRN_DATA_KRN_COMMON_COMMIT, take the engine (krn)
# transitively from krn-common's own pin, and assert ONE engine SHA
# (chart fill SPEC D-w; purity SPEC D5). Included from the root
# CMakeLists.txt, which sets KRN_DATA_KRN_COMMON_REPOSITORY,
# KRN_DATA_KRN_COMMON_COMMIT, KRN_DATA_KRN_COMMIT and KRN_DATA_KRN_TARGETS.
#
# The one engine SHA: KRN_DATA_KRN_COMMIT (what this repo is written against)
# == krn-common's KRN_COMMON_KRN_COMMIT (what it fetches) == the fetched
# engine HEAD. Any disagreement fails the configure naming the SHAs.
#
# Unmerged work: -DFETCHCONTENT_SOURCE_DIR_KRN_COMMON=<krn-common checkout>
# and -DFETCHCONTENT_SOURCE_DIR_KRN=<krn checkout> build against those trees
# instead of the pins. Nothing is written into either.
#
# Must run before add_subdirectory(data): krn-common's own consumed-mode guard
# fails if a target named krn_data, krn_ingest or krn_data_tests exists when
# it configures (it is looking for the engine defining them).

# CMake regexes have no {n} repetition, so the length is checked separately.
foreach (_kd_v IN ITEMS KRN_DATA_KRN_COMMON_COMMIT KRN_DATA_KRN_COMMIT)
  string(LENGTH "${${_kd_v}}" _kd_len)
  if (NOT _kd_len EQUAL 40 OR NOT ${_kd_v} MATCHES "^[0-9a-f]+$")
    message(FATAL_ERROR
      "krn-data: ${_kd_v} must be a full 40-character commit, "
      "got '${${_kd_v}}'")
  endif()
endforeach()

# D5: a FetchContent base dir outside this build tree is shared state between
# worktrees, and a green build against another ticket's engine.
if (DEFINED FETCHCONTENT_BASE_DIR)
  file(REAL_PATH "${FETCHCONTENT_BASE_DIR}" _kd_base)
  file(REAL_PATH "${CMAKE_BINARY_DIR}" _kd_bin)
  string(FIND "${_kd_base}/" "${_kd_bin}/" _kd_pos)
  if (NOT _kd_pos EQUAL 0)
    message(FATAL_ERROR
      "krn-data: FETCHCONTENT_BASE_DIR=${FETCHCONTENT_BASE_DIR} is outside "
      "this build tree. Never share it across worktrees (SPEC D5).")
  endif()
endif()

include(FetchContent)

# krn is declared by krn-common and by nobody else. Catch a krn already
# fetched here; an earlier bare Declare (which would win FetchContent's
# first-declaration rule) is caught by the engine HEAD check below.
FetchContent_GetProperties(krn)
if (krn_POPULATED)
  message(FATAL_ERROR
    "krn-data: krn was fetched before krn-common; krn-data takes the engine "
    "only through krn-common's pin (chart fill SPEC D-w)")
endif()

# krn-common in consumed mode: its library and its engine, not its tests or
# benchmarks. Normal variables, honoured by its option() (CMP0077 NEW).
set(KRN_COMMON_BUILD_TESTS OFF)
set(KRN_COMMON_BUILD_BENCHMARKS OFF)
FetchContent_Declare(krn_common
  GIT_REPOSITORY "${KRN_DATA_KRN_COMMON_REPOSITORY}"
  GIT_TAG        "${KRN_DATA_KRN_COMMON_COMMIT}"
)
FetchContent_MakeAvailable(krn_common)

# Returns the HEAD of <dir> in <out>, or "" when it is not a git checkout.
function(_kd_git_head dir out)
  execute_process(COMMAND git -C "${dir}" rev-parse HEAD
    OUTPUT_VARIABLE _h OUTPUT_STRIP_TRAILING_WHITESPACE
    RESULT_VARIABLE _rc ERROR_QUIET)
  if (NOT _rc EQUAL 0)
    set(_h "")
  endif()
  set(${out} "${_h}" PARENT_SCOPE)
endfunction()

# Warns that FETCHCONTENT_SOURCE_DIR_<var> replaced <what>'s pin <pin>.
function(_kd_warn_override var dir head pin what)
  execute_process(COMMAND git -C "${dir}" status --porcelain
    OUTPUT_VARIABLE _d OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
  if (_d)
    set(_s "with uncommitted changes")
  else()
    set(_s "clean")
  endif()
  message(WARNING
    "krn-data: ${what} OVERRIDDEN by FETCHCONTENT_SOURCE_DIR_${var}=${dir} "
    "(HEAD '${head}', ${_s}); the pin ${pin} is NOT what this build compiles.")
endfunction()

# ---- krn-common is at its pin ----
file(REAL_PATH "${krn_common_SOURCE_DIR}" _kd_csrc)
_kd_git_head("${_kd_csrc}" _kd_chead)
if (FETCHCONTENT_SOURCE_DIR_KRN_COMMON)
  _kd_warn_override(KRN_COMMON "${_kd_csrc}" "${_kd_chead}"
    "${KRN_DATA_KRN_COMMON_COMMIT}" "krn-common")
elseif (NOT _kd_chead STREQUAL KRN_DATA_KRN_COMMON_COMMIT)
  message(FATAL_ERROR
    "krn-data: fetched krn-common at ${_kd_csrc} is at '${_kd_chead}', "
    "not the pin ${KRN_DATA_KRN_COMMON_COMMIT}")
endif()

# ---- One engine SHA: krn-data's == krn-common's pin ----
# Read from krn-common's own directory scope: the value its fetch used.
get_directory_property(_kd_common_krn DIRECTORY "${krn_common_SOURCE_DIR}"
  DEFINITION KRN_COMMON_KRN_COMMIT)
if (NOT _kd_common_krn STREQUAL KRN_DATA_KRN_COMMIT)
  message(FATAL_ERROR
    "krn-data: engine pin mismatch. krn-data expects krn "
    "${KRN_DATA_KRN_COMMIT} (KRN_DATA_KRN_COMMIT), but krn-common "
    "${_kd_chead} pins krn '${_kd_common_krn}' (KRN_COMMON_KRN_COMMIT). "
    "krn-data takes krn only through krn-common (chart fill SPEC D-w): bump "
    "krn-common's pin first, then KRN_DATA_KRN_COMMON_COMMIT and "
    "KRN_DATA_KRN_COMMIT together.")
endif()

# ---- ... == the engine actually fetched ----
FetchContent_GetProperties(krn)
if (NOT krn_POPULATED)
  message(FATAL_ERROR "krn-data: krn-common ${_kd_chead} did not fetch krn")
endif()
file(REAL_PATH "${krn_SOURCE_DIR}" _kd_src)
_kd_git_head("${_kd_src}" _kd_head)
if (FETCHCONTENT_SOURCE_DIR_KRN)
  _kd_warn_override(KRN "${_kd_src}" "${_kd_head}" "${KRN_DATA_KRN_COMMIT}" "engine")
else()
  if (NOT _kd_head STREQUAL KRN_DATA_KRN_COMMIT)
    message(FATAL_ERROR
      "krn-data: fetched engine at ${_kd_src} is at '${_kd_head}', not the "
      "pin ${KRN_DATA_KRN_COMMIT} that krn-data and krn-common ${_kd_chead} "
      "agree on")
  endif()
  message(STATUS "krn-data: engine pinned at ${KRN_DATA_KRN_COMMIT} "
    "(through krn-common ${_kd_chead}; fetched HEAD ${_kd_head})")
endif()

# ---- krn-common's market plugin is available (chart fill SPEC D-e) ----
if (NOT TARGET krn_connector_market)
  message(FATAL_ERROR
    "krn-data: krn-common ${_kd_chead} defines no krn_connector_market")
endif()
# Neither is built by `all`: krn-common's server is not krn-data's to build,
# and the plugin is built only as a dependency of whatever links it (krn_fill,
# ENC-1773/1775). Nothing here links it yet.
foreach (_kd_t IN ITEMS krn_server krn_connector_market)
  if (TARGET ${_kd_t})
    set_target_properties(${_kd_t} PROPERTIES EXCLUDE_FROM_ALL ON)
  endif()
endforeach()

# ---- The engine defines exactly its library targets (krn's consumed-mode
# guard, ENC-1553), checked from here as the engine's own consumer smoke does.
# Only the engine's directories are walked, so this project's own
# krn_data_tests is not counted; an engine-side one would be.
set(_kd_dirs "${krn_SOURCE_DIR}")
set(_kd_all "")
while (_kd_dirs)
  list(POP_FRONT _kd_dirs _kd_d)
  get_directory_property(_kd_t DIRECTORY "${_kd_d}" BUILDSYSTEM_TARGETS)
  get_directory_property(_kd_sub DIRECTORY "${_kd_d}" SUBDIRECTORIES)
  list(APPEND _kd_all ${_kd_t})
  list(APPEND _kd_dirs ${_kd_sub})
endwhile()
list(SORT _kd_all)
set(_kd_expected ${KRN_DATA_KRN_TARGETS})
list(SORT _kd_expected)
if (NOT _kd_all STREQUAL _kd_expected)
  message(FATAL_ERROR
    "krn-data: the engine defines [${_kd_all}], expected exactly "
    "[${_kd_expected}] (KRN_DATA_KRN_TARGETS)")
endif()
foreach (_kd_x IN ITEMS krn_data krn_data_tests krn_ingest krn_tests
                        krn_server krn_connector_market)
  if (_kd_x IN_LIST _kd_all)
    message(FATAL_ERROR "krn-data: the engine defines ${_kd_x}")
  endif()
endforeach()
message(STATUS "krn-data: engine targets [${_kd_all}]")

# ---- Capture: every engine library SOURCE sits under the fetched tree. ----
# A non-relocatable engine binds its globs to this repo's src/ (SPEC D5).
foreach (_kd_lib IN LISTS _kd_expected)
  get_target_property(_kd_srcs ${_kd_lib} SOURCES)
  list(LENGTH _kd_srcs _kd_n)
  if (_kd_n EQUAL 0)
    message(FATAL_ERROR "krn-data: ${_kd_lib} has no SOURCES")
  endif()
  foreach (_kd_s IN LISTS _kd_srcs)
    file(REAL_PATH "${_kd_s}" _kd_rs BASE_DIRECTORY "${_kd_src}")
    string(FIND "${_kd_rs}" "${_kd_src}/" _kd_p)
    if (NOT _kd_p EQUAL 0)
      message(FATAL_ERROR
        "krn-data: ${_kd_lib} SOURCE ${_kd_rs} is outside the engine tree ${_kd_src}")
    endif()
  endforeach()
  message(STATUS "krn-data: ${_kd_lib}: ${_kd_n} SOURCES, all under ${_kd_src}")
endforeach()
