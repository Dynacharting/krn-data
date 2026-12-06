# ===========================================================================
# krn_data — L1 schema, codec and (later) shim (ENC-1481)
#
# Design: specs/2026-10-14-krn-data-layer/SPEC.md; docs/data-layer.md.
#
# LAYERING, WHICH IS THE ONE THING NOT TO GET WRONG:
#
#     krn_data  ->  krn_engine          (this direction only)
#
# `krn_engine` depends on neither this library nor any connector, and ARROW
# AND THE CLICKHOUSE CLIENT MUST NEVER BECOME ENGINE DEPENDENCIES (SPEC D14,
# docs/data-layer.md §4 rule 6). That is not style. D14's client profile is
# "live-only OR reads a central L1 over the wire with no local store" — two
# variants: the LIVE-ONLY one omits this library entirely, so `krn_server` must
# link and run with KRN_BUILD_DATA=OFF and nothing missing, while the
# over-the-wire one needs Arrow IPC and therefore does ship krn_data. The
# invariant holds for both because it constrains krn_engine, not the product.
#
# The invariant is asserted, not asserted-about: `tools/check_engine_isolation.py`
# runs as the ctest case `krn_engine_isolation` and fails the build if an Arrow
# or ClickHouse include appears in engine code, if a `data/` header becomes
# reachable from the engine's include path, or if krn_data / Arrow appears
# anywhere in krn_engine's or krn_server's TRANSITIVE link closure (the
# umbrella `krn` target is where a one-level check was blind).
#
# The record PODs (`krn/data/TickRecord.hpp`, `BookRecord.hpp`) and the
# record-to-field adapter (`krn/data/RecordFieldSource.hpp`) are here: since
# ENC-1557 `Dispatcher::onRecord` takes an `engine::FieldSource`, so the
# engine names no record type (purity SPEC D4, D10).
# ===========================================================================

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(KrnDataArrow)

# ---------------------------------------------------------------------------
# clickhouse-cpp -- the native-protocol client of L1's read path (ENC-1771).
# ---------------------------------------------------------------------------
# THE DEPENDENCY DECISION. Nothing already vendored or fetched speaks the
# native protocol: Arrow has no ClickHouse reader, Boost has no ClickHouse
# client, and a hand-rolled native client would be a second, untested
# implementation of a binary protocol. clickhouse-cpp is ClickHouse's own C++
# client, Apache-2.0, pinned here by commit (v2.6.2) like googletest. B1
# (ENC-1485, ENC-1662) measured it 1.8-2.5x faster than HTTP ArrowStream on the
# NVDA month, so ClickHouseL1Store reads over it (chart-fill SPEC §3 krn-data
# row). Until ENC-1771 it was fetched only for the benchmarks.
#
# It is linked PRIVATE into krn_data, and its headers are named by one header,
# krn/data/ClickHouseNative.hpp, which no public header includes: krn_data's
# consumers do not get its include path, and krn_engine acquires nothing (SPEC
# D14; check_engine_isolation.py refuses `clickhouse/` includes in engine
# code). WITH_OPENSSL stays OFF (loopback, no TLS).
#
# LZ4 IS ARROW'S, NOT A SECOND COPY. With the IPC codecs on (the default),
# Arrow's own FetchContent of lz4 already defines a target named `lz4`, and
# clickhouse-cpp's bundled contrib/lz4 dies on CMP0002 trying to define the
# same name. So clickhouse-cpp is pointed at the lz4 this build already has:
# WITH_SYSTEM_LZ4=ON, with `lz4::lz4` pre-defined as an alias of Arrow's
# `lz4_static` (its Findlz4.cmake keeps an existing `lz4::lz4`). One lz4 in the
# binary, not two archives racing for the same symbols. absl int128, cityhash
# and zstd come from clickhouse-cpp's contrib as shipped.
include(FetchContent)
set(BUILD_BENCHMARK OFF CACHE BOOL "" FORCE)
set(BUILD_TESTS     OFF CACHE BOOL "" FORCE)
set(WITH_OPENSSL    OFF CACHE BOOL "" FORCE)
set(DEBUG_DEPENDENCIES OFF CACHE BOOL "" FORCE)
if (TARGET lz4_static)
  FetchContent_GetProperties(lz4 SOURCE_DIR _kd_lz4_src)
  if (NOT EXISTS "${_kd_lz4_src}/lib/lz4.h")
    message(FATAL_ERROR "krn-data: Arrow's lz4 has no lib/lz4.h under '${_kd_lz4_src}'")
  endif()
  add_library(lz4::lz4 ALIAS lz4_static)
  set(WITH_SYSTEM_LZ4 ON CACHE BOOL "" FORCE)
  set(lz4_INCLUDE_DIR "${_kd_lz4_src}/lib" CACHE PATH "" FORCE)
  set(lz4_LIBRARY lz4_static CACHE STRING "" FORCE)
  message(STATUS "krn-data: clickhouse-cpp uses Arrow's lz4 (${_kd_lz4_src})")
else()
  set(WITH_SYSTEM_LZ4 OFF CACHE BOOL "" FORCE)
endif()
FetchContent_Declare(clickhouse_cpp
  GIT_REPOSITORY https://github.com/ClickHouse/clickhouse-cpp.git
  GIT_TAG        001025cd72d904104c15657e85e0fb6b0ec58e14  # v2.6.2
)
FetchContent_MakeAvailable(clickhouse_cpp)
# clickhouse-cpp's headers through SYSTEM, so its warnings are not ours.
get_target_property(_kd_chcpp_inc clickhouse-cpp-lib INTERFACE_INCLUDE_DIRECTORIES)
message(STATUS "krn-data: clickhouse-cpp v2.6.2 @ 001025cd (L1 read path)")

add_library(krn_data STATIC
  "${CMAKE_CURRENT_SOURCE_DIR}/src/Schema.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/include/krn/data/Schema.hpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/include/krn/data/BookRecord.hpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/TickRecord.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/include/krn/data/TickRecord.hpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/include/krn/data/RecordFieldSource.hpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/include/krn/data/BookRecordFieldSource.hpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/DatabentoAdapter.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/include/krn/data/DatabentoAdapter.hpp"
  # Promoted out of DatabentoAdapterTest.cpp (ENC-1483, begun under the
  # cancelled ENC-1498). The byte-for-byte gate against the five real vendor
  # fixtures still compares THIS code, so the non-circularity argument is
  # unchanged -- see DbnEncoder.hpp.
  "${CMAKE_CURRENT_SOURCE_DIR}/src/DbnEncoder.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/include/krn/data/DbnEncoder.hpp"
  # ENC-1483: the ingest job.
  # Verdict first, because everything below classifies its refusals through it:
  # a finding (exit 1) is not an inability to run (exit 2).
  "${CMAKE_CURRENT_SOURCE_DIR}/src/Verdict.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/include/krn/data/Verdict.hpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/DatabentoCsv.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/include/krn/data/DatabentoCsv.hpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/ClickHouseHttp.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/include/krn/data/ClickHouseHttp.hpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/IngestWindows.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/include/krn/data/IngestWindows.hpp"
  # ENC-1506: what krn.gaps may be written from (nothing seq-derived today).
  "${CMAKE_CURRENT_SOURCE_DIR}/src/Gaps.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/include/krn/data/Gaps.hpp"
  # ENC-1664: the venue calendar a closed day is recorded complete-and-empty on.
  "${CMAKE_CURRENT_SOURCE_DIR}/src/VenueCalendar.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/include/krn/data/VenueCalendar.hpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/IngestJob.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/include/krn/data/IngestJob.hpp"
  # ENC-1771: IL1Store over the native protocol, with isComplete(kind).
  "${CMAKE_CURRENT_SOURCE_DIR}/src/ClickHouseL1Store.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/include/krn/data/IHistoryBackend.hpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/include/krn/data/ClickHouseNative.hpp"
  # ENC-1772: the SELECT renderer (out of ClickHouseL1Store.cpp, so it needs no
  # clickhouse-cpp), krn_shim_sql_lint's check, and the region planner.
  "${CMAKE_CURRENT_SOURCE_DIR}/src/L1Select.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/include/krn/data/L1Select.hpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/SqlLint.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/include/krn/data/SqlLint.hpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/L1Planner.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/include/krn/data/L1Planner.hpp"
)

# ENC-1772: SqlLint names aggregates from the SERVER-DERIVED vocabulary the DDL
# lint already reads (schema/clickhouse_aggregates.txt), generated into the
# build here so the two lints share one list. Re-configures when it changes.
set(_kd_agg_list "${CMAKE_CURRENT_SOURCE_DIR}/schema/clickhouse_aggregates.txt")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_kd_agg_list}")
file(STRINGS "${_kd_agg_list}" _kd_agg_names REGEX "^[A-Za-z_][A-Za-z0-9_]*$")
list(LENGTH _kd_agg_names _kd_agg_count)
if (_kd_agg_count LESS 100)
  message(FATAL_ERROR "krn-data: ${_kd_agg_list} yields ${_kd_agg_count} aggregate names; "
                      "the SQL lint would be naming almost nothing")
endif()
set(_kd_agg_inc "")
foreach (_n IN LISTS _kd_agg_names)
  string(APPEND _kd_agg_inc "\"${_n}\",\n")
endforeach()
set(_kd_gen_dir "${CMAKE_CURRENT_BINARY_DIR}/generated")
file(CONFIGURE OUTPUT "${_kd_gen_dir}/krn/data/generated/ClickHouseAggregates.inc"
     CONTENT "// Generated from data/schema/clickhouse_aggregates.txt. Do not edit.\n${_kd_agg_inc}")

# PUBLIC: a consumer of krn_data sees the L1 schema headers.
target_include_directories(krn_data PUBLIC
  "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_include_directories(krn_data PRIVATE "${_kd_gen_dir}")

# krn_engine, and not `krn`: this library needs the engine's FieldSource and
# SymbolTable, and must not acquire the market connector by accident.
target_link_libraries(krn_data PUBLIC krn_engine krn::arrow)
# ENC-1771: PRIVATE, see the clickhouse-cpp block above.
target_include_directories(krn_data SYSTEM PRIVATE ${_kd_chcpp_inc})
target_link_libraries(krn_data PRIVATE clickhouse-cpp-lib)

krn_apply_warnings(krn_data)

message(STATUS "krn_data: enabled (Arrow: ${KRN_DATA_ARROW_PROVENANCE})")

# ---------------------------------------------------------------------------
# krn_ingest -- the ENC-1483 ingest job's command line.
# ---------------------------------------------------------------------------
# An EXECUTABLE in `data/`, not a ctest case, and that is deliberate. It talks
# to a live ClickHouse, and a test that SKIPS when the server is absent looks
# exactly like a test that passed -- the ENC-1095 failure, where three sessions
# read a green 188/188 as renderer coverage. So the logic that can be wrong
# (the krn.ingest_windows read rule, the CSV parse, the window arithmetic) is
# unit-tested in krn_data_tests with no server at all, and the live exercise is
# this binary, whose exit code is the verdict: 0 clean, 1 a finding, 2 COULD
# NOT RUN. A missing server exits 2 and cannot be mistaken for a pass.
#
# It is not registered with ctest for the same reason.
add_executable(krn_ingest "${CMAKE_CURRENT_SOURCE_DIR}/tools/krn_ingest_main.cpp")
target_link_libraries(krn_ingest PRIVATE krn_data)
krn_apply_warnings(krn_ingest)

# krn_l1_read -- reads one (symbol, kind, range) through ClickHouseL1Store
# (ENC-1771). An executable for krn_ingest's reason: it needs a live server, and
# its exit code is the verdict (0 read, 1 a finding -- L1 not complete, or a row
# count other than --expect-rows -- 2 could not run).
add_executable(krn_l1_read "${CMAKE_CURRENT_SOURCE_DIR}/tools/krn_l1_read_main.cpp")
target_link_libraries(krn_l1_read PRIVATE krn_data)
krn_apply_warnings(krn_l1_read)

# krn_shim_sql_lint -- no generated L1 statement carries computation (ENC-1772;
# chart-fill SPEC §2.2 I1, D-d; data-layer D2; docs/data-layer.md §5.4). Its
# ctest cases are below with the tests: the planner's generated statements, the
# clean fixture, the forbidden fixture line by line, and the WILL_FAIL case.
add_executable(krn_shim_sql_lint "${CMAKE_CURRENT_SOURCE_DIR}/tools/krn_shim_sql_lint_main.cpp")
target_link_libraries(krn_shim_sql_lint PRIVATE krn_data)
krn_apply_warnings(krn_shim_sql_lint)

# krn_replay_parity -- the engine replay parity gate (ENC-1776; chart-fill SPEC
# §2.5, D-o). ENGINE ONLY: it links krn_data (TickRecord, RecordFieldSource,
# the header-only ReplayCapture) and never krn-common's market plugin, because
# plugin parity is the plugin owner's (D-e). Its ctest cases are with the tests.
add_executable(krn_replay_parity "${CMAKE_CURRENT_SOURCE_DIR}/tools/krn_replay_parity_main.cpp")
target_link_libraries(krn_replay_parity PRIVATE krn_data)
krn_apply_warnings(krn_replay_parity)

# ---------------------------------------------------------------------------
# krn_data_replay -- ReplaySource (ENC-1773; chart-fill SPEC D-l, §2.4).
# ---------------------------------------------------------------------------
# L1 rows into a pool-less Dispatcher through krn-common's market plugin
# (RecordAdapter -> IngressApplier). A SEPARATE library from krn_data, so the
# plugin is acquired only by what replays (krn_fill, D-e) and never by
# krn_data, krn_ingest or krn_data_tests: the edge is krn-data -> krn-common
# (D-w), and it stays out of the L1 codec.
add_library(krn_data_replay STATIC
  "${CMAKE_CURRENT_SOURCE_DIR}/src/ReplaySource.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/include/krn/data/ReplaySource.hpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/include/krn/data/ReplayCapture.hpp"
  # ENC-1774: the region evaluator and its krn_fill-only process guard.
  "${CMAKE_CURRENT_SOURCE_DIR}/src/RegionEvaluator.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/include/krn/data/RegionEvaluator.hpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/FillProcess.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/include/krn/data/FillProcess.hpp"
  # ENC-1775: the krn_fill server (WebSocket JSON, one evaluation at a time).
  "${CMAKE_CURRENT_SOURCE_DIR}/src/FillServer.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/include/krn/data/FillServer.hpp"
  # ENC-1777: the light D-i check, MBO-derived trades against `trades`.
  "${CMAKE_CURRENT_SOURCE_DIR}/src/MboTradesCheck.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/include/krn/data/MboTradesCheck.hpp"
)
target_include_directories(krn_data_replay PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(krn_data_replay PUBLIC krn_data krn_connector_market)
krn_apply_warnings(krn_data_replay)

# krn_replay -- replays one (symbol, kind, day) out of L1 twice through
# ReplaySource and compares the captured bytes (ENC-1773). An executable for
# krn_ingest's reason: it needs a live server, and its exit code is the
# verdict (0 identical and no timer armed, 1 a finding, 2 could not run).
add_executable(krn_replay "${CMAKE_CURRENT_SOURCE_DIR}/tools/krn_replay_main.cpp")
target_link_libraries(krn_replay PRIVATE krn_data_replay)
krn_apply_warnings(krn_replay)

# krn_region -- evaluates one region of one tree out of L1 twice with the
# region evaluator and compares the answers (ENC-1774). A live check, like
# krn_replay: 0 identical, 1 a finding, 2 could not run.
add_executable(krn_region "${CMAKE_CURRENT_SOURCE_DIR}/tools/krn_region_main.cpp")
target_link_libraries(krn_region PRIVATE krn_data_replay)
krn_apply_warnings(krn_region)

# krn_mbo_trades_check -- the light chart-fill D-i check (ENC-1777): one
# (symbol, day) of trades derived from book_events' MBO executions against
# the trades table, both out of L1. A report, never a gate: 0 ran, 2 could
# not run. Results: bench/mbo-trades-check-nvda.md.
add_executable(krn_mbo_trades_check
  "${CMAKE_CURRENT_SOURCE_DIR}/tools/krn_mbo_trades_check_main.cpp")
target_link_libraries(krn_mbo_trades_check PRIVATE krn_data_replay)
krn_apply_warnings(krn_mbo_trades_check)

# krn_fill -- the chart fill's region server (ENC-1775; chart-fill SPEC D-e):
# its own process, apart from live krn. Wire and port contract:
# include/krn/data/FillServer.hpp, tools/krn_fill_main.cpp.
add_executable(krn_fill "${CMAKE_CURRENT_SOURCE_DIR}/tools/krn_fill_main.cpp")
target_link_libraries(krn_fill PRIVATE krn_data_replay)
krn_apply_warnings(krn_fill)

# ---------------------------------------------------------------------------
# krn_b2_bench -- B2, rows/sec through the DAG per step (ENC-1487).
# ---------------------------------------------------------------------------
# Behind KRN_DATA_BUILD_BENCHMARKS and NOT registered with ctest, for the same
# reason as krn_ingest: its input is the retained sample DBN outside this repo,
# and its exit code is the verdict (0 byte-identical across steps, 1 a
# mismatch, 2 could not run). data/bench/run_b2.sh runs it and its
# falsifications. Build it -DCMAKE_BUILD_TYPE=Release; no FP-changing flags.
if (KRN_DATA_BUILD_BENCHMARKS)
  add_executable(krn_b2_bench "${CMAKE_CURRENT_SOURCE_DIR}/bench/krn_b2_bench.cpp")
  target_link_libraries(krn_b2_bench PRIVATE krn_data)
  krn_apply_warnings(krn_b2_bench)
  message(STATUS "krn-data: KRN_DATA_BUILD_BENCHMARKS=ON, krn_b2_bench enabled")
endif()

# ---------------------------------------------------------------------------
# krn_b1_transport -- benchmark B1 (ENC-1485), behind KRN_DATA_BUILD_BENCHMARKS.
# ---------------------------------------------------------------------------
# Rows/sec ClickHouse -> this process, transport only: native protocol
# (clickhouse-cpp) vs HTTP `FORMAT ArrowStream` (Boost.Beast, already in the
# build through krn_engine, decoded by the fetched Arrow's IPC module). Not a
# ctest case, for krn_ingest's reason: it needs a live server. Driven by
# data/bench/b1.sh, which pins cores and reads the D13 caps back. clickhouse-cpp
# is fetched above for krn_data's read path (ENC-1771); B1 links the same one.
if (KRN_DATA_BUILD_BENCHMARKS)

  add_executable(krn_b1_transport "${CMAKE_CURRENT_SOURCE_DIR}/bench/b1_transport_main.cpp")
  target_include_directories(krn_b1_transport SYSTEM PRIVATE ${_kd_chcpp_inc})
  target_link_libraries(krn_b1_transport PRIVATE krn_data clickhouse-cpp-lib ${CMAKE_DL_LIBS})
  krn_apply_warnings(krn_b1_transport)
  message(STATUS "krn-data: KRN_DATA_BUILD_BENCHMARKS=ON, krn_b1_transport enabled "
                 "(clickhouse-cpp v2.6.2 @ 001025cd)")

  # krn_sql_baseline -- the SQL baseline for B2 (ENC-1751; chart-fill SPEC D-d).
  # B2's graph as ClickHouse window functions (data/bench/sql_baseline/*.sql),
  # timed over the native protocol under the D13 caps it reads back. A bench
  # yardstick only: no library target links it and nothing outside data/bench/
  # names the .sql files (data-layer D1, D2 stand). data/bench/run_sql_baseline.sh
  # pins cores and runs it.
  add_executable(krn_sql_baseline "${CMAKE_CURRENT_SOURCE_DIR}/bench/sql_baseline_main.cpp")
  target_include_directories(krn_sql_baseline SYSTEM PRIVATE ${_kd_chcpp_inc})
  target_link_libraries(krn_sql_baseline PRIVATE krn_data clickhouse-cpp-lib)
  krn_apply_warnings(krn_sql_baseline)
  message(STATUS "krn-data: KRN_DATA_BUILD_BENCHMARKS=ON, krn_sql_baseline enabled")

  # krn_b3_bench -- B3 (ENC-1778; chart-fill SPEC D-y, §2.5): fill latency end to
  # end through a running krn_fill, cold and warm, under the D13 caps it reads
  # back. A client of krn_fill's wire only; links no fill code.
  # data/bench/run_b3.sh starts krn_fill, pins cores and runs the cells.
  add_executable(krn_b3_bench "${CMAKE_CURRENT_SOURCE_DIR}/bench/krn_b3_bench.cpp")
  target_include_directories(krn_b3_bench SYSTEM PRIVATE ${_kd_chcpp_inc})
  target_link_libraries(krn_b3_bench PRIVATE krn_data clickhouse-cpp-lib)
  krn_apply_warnings(krn_b3_bench)
  message(STATUS "krn-data: KRN_DATA_BUILD_BENCHMARKS=ON, krn_b3_bench enabled")
endif()

# ---------------------------------------------------------------------------
# Tests — a SEPARATE binary from krn_tests, on purpose.
# ---------------------------------------------------------------------------
# Linking krn_data into `krn_tests` would put Arrow in the same executable as
# every engine test, so a stray `#include <arrow/...>` in engine test code
# would compile. Keeping the binaries apart means the engine test suite is
# still built against an Arrow-free include path, which is the thing being
# protected.
if (KRN_DATA_BUILD_TESTS AND TARGET GTest::gtest_main)
  file(GLOB KRN_DATA_TEST_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/tests/*.cpp")
  add_executable(krn_data_tests ${KRN_DATA_TEST_SOURCES})
  # krn_plugin_reference for RecordIngressParityTest's computer (ENC-1557);
  # never krn_connector_market (purity SPEC D9, D13).
  target_link_libraries(krn_data_tests PRIVATE
    krn_data krn_plugin_reference GTest::gtest_main)
  # ClickHouseL1StoreTest drives ClickHouseNative.hpp with in-memory blocks.
  target_include_directories(krn_data_tests SYSTEM PRIVATE ${_kd_chcpp_inc})
  target_link_libraries(krn_data_tests PRIVATE clickhouse-cpp-lib)
  # The DBN fixtures are REAL VENDOR BYTES (data/tests/fixtures/dbn/, see
  # PROVENANCE.md there) and are read from the source tree rather than copied
  # beside the binary: a copy step is one more thing that can silently copy
  # nothing and leave a test skipping instead of failing. The path is absolute
  # so it holds regardless of the test's working directory, and the fixture
  # test FAILS (never skips) when a file is missing.
  # ENC-1506: the real T5 sample's retained DBN files, which GapsTest.cpp reads
  # to show the gap refusal holds on real venue sequence numbers. Licensed
  # vendor data OUTSIDE every working tree (docs/data-layer.md §14.2), so it is
  # a path, never a fixture. A missing file FAILS the case, never skips it: a
  # skip reads exactly like a pass (ENC-1095).
  set(KRN_DATA_SAMPLE_DIR "$ENV{HOME}/market-data/databento/XNAS.ITCH/MSFT/20220610"
    CACHE PATH "directory holding the retained T5 sample DBN files (ENC-1506)")
  # ENC-1640: Nick's delivered NVDA trades DBN job, read by IngestDbnJobTest.
  # Licensed vendor data outside every working tree, like the sample above;
  # a missing job FAILS the case, never skips it.
  set(KRN_DATA_NVDA_TRADES_JOB
    "$ENV{HOME}/market-data/databento/XNAS.ITCH/NVDA/trades-dbn-XNAS-20261117-R7EH4L6T8P"
    CACHE PATH "a delivered vendor DBN trades job directory (ENC-1640)")
  # ENC-1663: the delivered NVDA mbo job, whose day files open with the
  # vendor's start-of-day snapshot. Same rule: a missing job FAILS the case.
  set(KRN_DATA_NVDA_MBO_JOB
    "$ENV{HOME}/market-data/databento/XNAS.ITCH/NVDA/mbo-dbn-XNAS-20261117-4NJAJ5R9RQ"
    CACHE PATH "a delivered vendor DBN mbo job directory (ENC-1663)")
  target_compile_definitions(krn_data_tests PRIVATE
    KRN_DATA_SAMPLE_DIR="${KRN_DATA_SAMPLE_DIR}"
    KRN_DATA_NVDA_TRADES_JOB="${KRN_DATA_NVDA_TRADES_JOB}"
    KRN_DATA_NVDA_MBO_JOB="${KRN_DATA_NVDA_MBO_JOB}"
    KRN_DATA_DBN_FIXTURE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/dbn"
    KRN_DATA_SQL_LINT_FIXTURE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/sql_lint"
    KRN_DATA_SCHEMA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/schema"
    KRN_TEST_SOURCE_DIR="${_kd_test_source_root}")
  krn_apply_warnings(krn_data_tests)
  add_test(NAME krn_data_tests
    COMMAND krn_data_tests
    WORKING_DIRECTORY "$<TARGET_FILE_DIR:krn_data_tests>")

  # ENC-1772: krn_shim_sql_lint as ctest cases. Every statement the planner
  # generates over its grid must pass, and the run must have checked at least
  # one (exit 2 otherwise). The forbidden fixture must be rejected LINE BY
  # LINE (--expect-violation exits 1 on any line the lint passes), and, as
  # docs/data-layer.md §5.4 asks, the same fixture linted plainly is a
  # WILL_FAIL case -- the deliberately-violating fixture.
  set(_kd_lint_fx "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/sql_lint")
  add_test(NAME krn_shim_sql_lint_planner COMMAND krn_shim_sql_lint --planner)
  add_test(NAME krn_shim_sql_lint_clean
    COMMAND krn_shim_sql_lint "${_kd_lint_fx}/clean.sql")
  add_test(NAME krn_shim_sql_lint_forbidden
    COMMAND krn_shim_sql_lint --expect-violation "${_kd_lint_fx}/forbidden.sql")
  add_test(NAME krn_shim_sql_lint_violation_fails
    COMMAND krn_shim_sql_lint "${_kd_lint_fx}/forbidden.sql")
  set_tests_properties(krn_shim_sql_lint_violation_fails PROPERTIES WILL_FAIL TRUE)

  # ENC-1776: the engine replay parity gate (chart-fill SPEC §2.5, D-o;
  # docs/data-layer.md §14.2). Live against replay over the committed
  # feed-simulator recording, byte-identical. The falsification runs the live
  # side on the wall clock and is WILL_FAIL; it exits 1 only when its mutation
  # applied to every tick and the outputs differ, and 0 (red) otherwise.
  set(_kd_feedsim_rec "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/feedsim/nexo-valt-60s.jsonl")
  add_test(NAME krn_replay_parity COMMAND krn_replay_parity "${_kd_feedsim_rec}")
  add_test(NAME krn_replay_parity_wallclock
    COMMAND krn_replay_parity "${_kd_feedsim_rec}" --falsify-wallclock)
  set_tests_properties(krn_replay_parity_wallclock PROPERTIES WILL_FAIL TRUE)

  # ENC-1773: ReplaySource links the market plugin, which krn_data_tests must
  # never link (above), so its cases are a binary of their own. It reads the
  # delivered NVDA trades job and the MSFT sample; a missing file FAILS.
  file(GLOB KRN_DATA_REPLAY_TEST_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/tests/replay/*.cpp")
  add_executable(krn_data_replay_tests ${KRN_DATA_REPLAY_TEST_SOURCES})
  target_link_libraries(krn_data_replay_tests PRIVATE krn_data_replay GTest::gtest_main)
  target_compile_definitions(krn_data_replay_tests PRIVATE
    KRN_DATA_SAMPLE_DIR="${KRN_DATA_SAMPLE_DIR}"
    KRN_DATA_NVDA_TRADES_JOB="${KRN_DATA_NVDA_TRADES_JOB}")
  krn_apply_warnings(krn_data_replay_tests)
  add_test(NAME krn_data_replay_tests
    COMMAND krn_data_replay_tests
    WORKING_DIRECTORY "$<TARGET_FILE_DIR:krn_data_replay_tests>")

  # ENC-1774: the region evaluator. A binary of its own because the evaluator
  # runs only in a process that entered the fill process before any plugin
  # registered (FillProcess.hpp), and krn_data_replay_tests registers the
  # market plugin in cases that would run first. The guard's own cases are
  # death tests: each runs in a fresh child process.
  file(GLOB KRN_FILL_TEST_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/tests/fill/*.cpp")
  add_executable(krn_fill_tests ${KRN_FILL_TEST_SOURCES})
  target_include_directories(krn_fill_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/tests")
  target_link_libraries(krn_fill_tests PRIVATE krn_data_replay GTest::gtest_main)
  krn_apply_warnings(krn_fill_tests)
  add_test(NAME krn_fill_tests
    COMMAND krn_fill_tests
    WORKING_DIRECTORY "$<TARGET_FILE_DIR:krn_fill_tests>")
endif()
