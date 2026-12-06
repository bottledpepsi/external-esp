# Host-side tests for the platform-independent core (config/JSON/friends/profiles/wire/camera/smoother).
# A separate CMake project on purpose: the main project is Windows-only (Direct2D), this one builds with any C++20
# compiler - Linux g++/clang, or MinGW on Windows (CI builds it in both places).
#
#   cmake -S tests -B build/tests && cmake --build build/tests -j && ctest --test-dir build/tests --output-on-failure
#
# (tests/run-tests.sh does exactly that.)
cmake_minimum_required(VERSION 3.16)
project(McEspTests LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Sanitizers (GCC/Clang):  -DESP_SANITIZE=address,undefined   or   -DESP_SANITIZE=thread
#   address,undefined also enables float-cast-overflow (NOT part of -fsanitize=undefined, and it is what found the nan -> int cast in the
#   wire parser) and aborts on the first finding. thread cannot be combined with address.
set(ESP_SANITIZE "" CACHE STRING "Sanitizers to build the tests with: address,undefined | thread | empty for none")
if(ESP_SANITIZE)
  if(NOT CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    message(FATAL_ERROR "ESP_SANITIZE needs GCC or Clang")
  endif()
  if(ESP_SANITIZE MATCHES "thread" AND ESP_SANITIZE MATCHES "address")
    message(FATAL_ERROR "ESP_SANITIZE: thread cannot be combined with address")
  endif()
  set(_san "${ESP_SANITIZE}")
  if(_san MATCHES "undefined")
    string(APPEND _san ",float-cast-overflow")
  endif()
  add_compile_options(-fsanitize=${_san} -fno-sanitize-recover=all -fno-omit-frame-pointer -O1 -g)
  add_link_options(-fsanitize=${_san})
  # more rounds for the fuzzer, the one test where extra work finds extra bugs
  set(ESP_FUZZ_ITERS_ENV "ESP_FUZZ_ITERS=200000")
  message(STATUS "Sanitizers: ${_san}")
endif()

# esp_core: the part of src/ that builds without the Windows UI (../cmake/EspCore.cmake).
include(${CMAKE_CURRENT_SOURCE_DIR}/../cmake/EspCore.cmake)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(esp_core PUBLIC -Wall -Wextra -O1 -g)
  target_compile_options(esp_platform PRIVATE -Wall -Wextra -O1 -g)
  target_compile_options(esp_app PRIVATE -Wall -Wextra -O1 -g)
endif()

enable_testing()

# the core dependency rule: the real core passes, and the check is shown to reject both kinds of violation
add_test(NAME core_rule COMMAND ${CMAKE_COMMAND} -DCORE_DIR=${ESP_SRC}/core -P ${CMAKE_CURRENT_SOURCE_DIR}/../cmake/check_core_includes.cmake)
foreach(bad rule_violation rule_escape)
  add_test(NAME core_${bad}_is_rejected COMMAND ${CMAKE_COMMAND} -DCORE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/${bad} -P ${CMAKE_CURRENT_SOURCE_DIR}/../cmake/check_core_includes.cmake)
  set_tests_properties(core_${bad}_is_rejected PROPERTIES PASS_REGULAR_EXPRESSION "breaks its dependency rule")
endforeach()

# Adds a test executable and runs it through run_clean.cmake: every run starts in an empty directory with a fresh
# copy of the executable, because the tests write esp_config.json / friends.json / profiles next to the exe
# (Windows) or into the working directory (elsewhere) and must not see files from a previous run.
function(esp_add_test name)
  add_executable(${name} ${ARGN})
  target_link_libraries(${name} PRIVATE esp_app)
  add_test(NAME ${name}
    COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:${name}> -DWORKDIR=${CMAKE_CURRENT_BINARY_DIR}/run/${name}
            -P ${CMAKE_CURRENT_SOURCE_DIR}/run_clean.cmake)
endfunction()

esp_add_test(unit_tests unit_tests.cpp)
esp_add_test(config_paths_test config_paths_test.cpp)
esp_add_test(config_schema_test config_schema_test.cpp)
esp_add_test(config_store_test config_store_test.cpp)
esp_add_test(profiles_test profiles_test.cpp)
esp_add_test(smoother_tuning_test smoother_tuning_test.cpp)
esp_add_test(tunables_test tunables_test.cpp)
esp_add_test(player_cull_test player_cull_test.cpp)
esp_add_test(ui_nav_test ui_nav_test.cpp)
esp_add_test(rate_apply_test rate_apply_test.cpp)
esp_add_test(hotkeys_test hotkeys_test.cpp)
esp_add_test(hotkey_registry_test hotkey_registry_test.cpp)
esp_add_test(agent_jar_test agent_jar_test.cpp)
esp_add_test(single_instance_test single_instance_test.cpp)
esp_add_test(cli_spec_test cli_spec_test.cpp)
esp_add_test(shutdown_test shutdown_test.cpp)
esp_add_test(hud_test hud_test.cpp)
esp_add_test(version_handshake_test version_handshake_test.cpp)
esp_add_test(wire_doc_test wire_doc_test.cpp)
target_compile_definitions(wire_doc_test PRIVATE ESP_WIRE_DOC="${CMAKE_CURRENT_SOURCE_DIR}/../docs/wire-format.md")
esp_add_test(label_layout_test label_layout_test.cpp)
esp_add_test(item_filter_test item_filter_test.cpp)
esp_add_test(perf_stats_test perf_stats_test.cpp)
esp_add_test(view_test view_test.cpp)
target_link_libraries(perf_stats_test PRIVATE esp_golden) # the live jitter meter is checked against the golden metric

# The renderer and the config window on Canvas, without Windows drawing. ConfigUi.cpp needs only the VK_* codes from windows.h, so it is
# compile-checked here against tests/stubs/windows.h (on Windows the real header is used). SkinCache has no host implementation: a fake.
add_library(esp_render STATIC ${ESP_SRC}/EspRenderer.cpp ${CMAKE_CURRENT_SOURCE_DIR}/fake/SkinCacheNone.cpp)
target_link_libraries(esp_render PUBLIC esp_app)
add_library(esp_configui_check OBJECT ${ESP_SRC}/ConfigUi.cpp)
target_link_libraries(esp_configui_check PRIVATE esp_app)
if(NOT WIN32)
  target_include_directories(esp_configui_check BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/stubs)
endif()
esp_add_test(label_render_test label_render_test.cpp)
target_include_directories(label_render_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(label_render_test PRIVATE esp_render)
esp_add_test(inspector_test inspector_test.cpp)
target_compile_definitions(inspector_test PRIVATE ESP_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data")
target_include_directories(inspector_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(inspector_test PRIVATE esp_render)
esp_add_test(setup_checks_test setup_checks_test.cpp)
target_compile_definitions(cli_spec_test PRIVATE ESP_SRC_DIR="${ESP_SRC}")
esp_add_test(esprec_test esprec_test.cpp)
esp_add_test(ingest_test ingest_test.cpp)
esp_add_test(recorder_test recorder_test.cpp)
esp_add_test(replay_test replay_test.cpp)
esp_add_test(replay_seek_test replay_seek_test.cpp)
esp_add_test(wire_validation_test wire_validation_test.cpp)
esp_add_test(wire_version_test wire_version_test.cpp)
esp_add_test(clipboard_test clipboard_test.cpp)
esp_add_test(diagnostics_test diagnostics_test.cpp)
esp_add_test(logger_test logger_test.cpp)
esp_add_test(stress_test stress_test.cpp)
target_compile_definitions(stress_test PRIVATE ESP_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data")
esp_add_test(interval_stats_test interval_stats_test.cpp)
esp_add_test(adapter_choice_test adapter_choice_test.cpp)
esp_add_test(window_state_test window_state_test.cpp)
esp_add_test(dpi_format_test dpi_format_test.cpp)
esp_add_test(gpu_recovery_test gpu_recovery_test.cpp)
esp_add_test(inject_policy_test inject_policy_test.cpp)
esp_add_test(procselect_test procselect_test.cpp)
esp_add_test(selftest_test selftest_test.cpp)
target_compile_definitions(selftest_test PRIVATE ESP_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data")
esp_add_test(seq_test seq_test.cpp)
target_compile_definitions(seq_test PRIVATE ESP_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data")
esp_add_test(token_test token_test.cpp)
target_compile_definitions(token_test PRIVATE ESP_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data")
esp_add_test(wire_fuzz_test wire_fuzz_test.cpp)
target_compile_definitions(wire_fuzz_test PRIVATE ESP_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data")
esp_add_test(entity_tracker_test entity_tracker_test.cpp)
esp_add_test(theme_test theme_test.cpp)
esp_add_test(death_tracker_test death_tracker_test.cpp)
esp_add_test(entity_settings_test entity_settings_test.cpp)
esp_add_test(wire_entities_test wire_entities_test.cpp)
target_compile_definitions(wire_entities_test PRIVATE ESP_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data")
if(ESP_FUZZ_ITERS_ENV)
  set_tests_properties(wire_fuzz_test PROPERTIES ENVIRONMENT "${ESP_FUZZ_ITERS_ENV}")
endif()

# ---- golden tests: replay a recording through parser + smoother + camera on a fake clock and compare the pixel jitter ----
add_library(esp_golden STATIC golden.cpp)
target_link_libraries(esp_golden PUBLIC esp_core)
esp_add_test(golden_selftest golden_selftest.cpp)
target_link_libraries(golden_selftest PRIVATE esp_golden)
add_executable(golden_runner golden_runner.cpp)
target_link_libraries(golden_runner PRIVATE esp_golden)
add_executable(golden_sensitivity golden_sensitivity.cpp)
target_link_libraries(golden_sensitivity PRIVATE esp_golden)
# one ctest entry per tests/data/<name>.esprec that has a <name>.golden.json next to it
file(GLOB ESP_RECORDINGS ${CMAKE_CURRENT_SOURCE_DIR}/data/*.esprec)
foreach(rec IN LISTS ESP_RECORDINGS)
  get_filename_component(base ${rec} NAME_WE)
  set(gold ${CMAKE_CURRENT_SOURCE_DIR}/data/${base}.golden.json)
  add_test(NAME golden_${base}
    COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:golden_runner> -DWORKDIR=${CMAKE_CURRENT_BINARY_DIR}/run/golden_${base}
            "-DARGS=${rec}|${gold}" -P ${CMAKE_CURRENT_SOURCE_DIR}/run_clean.cmake)
  # ...and proof that it can fail: the same recording without motion smoothing must be rejected
  add_test(NAME golden_sensitivity_${base}
    COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:golden_sensitivity> -DWORKDIR=${CMAKE_CURRENT_BINARY_DIR}/run/golden_sensitivity_${base}
            "-DARGS=${rec}|${gold}" -P ${CMAKE_CURRENT_SOURCE_DIR}/run_clean.cmake)
endforeach()

# gen_recording writes the synthetic recording(s) under tests/data (see tests/regen-recordings.sh); not run by ctest.
add_executable(gen_recording tools/gen_recording.cpp)
target_link_libraries(gen_recording PRIVATE esp_core)

# ---- are the sanitizers live? Each deliberate bug must be stopped; WILL_FAIL turns "stopped" into a pass and "ran to the end" into a failure ----
if(ESP_SANITIZE)
  add_executable(sanitizer_selfcheck sanitizer_selfcheck.cpp)
  target_link_libraries(sanitizer_selfcheck PRIVATE Threads::Threads)
  if(ESP_SANITIZE MATCHES "thread")
    add_test(NAME selfcheck_tsan_catches_a_race COMMAND sanitizer_selfcheck race)
    set_tests_properties(selfcheck_tsan_catches_a_race PROPERTIES WILL_FAIL TRUE)
  endif()
  if(ESP_SANITIZE MATCHES "address")
    add_test(NAME selfcheck_asan_catches_an_overflow COMMAND sanitizer_selfcheck heap)
    set_tests_properties(selfcheck_asan_catches_an_overflow PROPERTIES WILL_FAIL TRUE)
  endif()
  if(ESP_SANITIZE MATCHES "undefined")
    add_test(NAME selfcheck_ubsan_catches_nan_to_int COMMAND sanitizer_selfcheck ub)
    set_tests_properties(selfcheck_ubsan_catches_nan_to_int PROPERTIES WILL_FAIL TRUE)
  endif()
endif()

# no per-frame allocation through the Canvas interface
esp_add_test(canvas_alloc_test canvas_alloc_test.cpp)
target_include_directories(canvas_alloc_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(canvas_alloc_test PRIVATE esp_render)

# cost of the Canvas virtual call; run by hand (docs/architecture.md)
add_executable(canvas_bench tools/canvas_bench.cpp tools/canvas_bench_sinks.cpp)
target_include_directories(canvas_bench PRIVATE ${ESP_SRC}/core)

# datagram size / rate / parse cost; run by hand (docs/transport.md)
add_executable(wire_stats tools/wire_stats.cpp)
target_link_libraries(wire_stats PRIVATE esp_core)

esp_add_test(clock_injection_test clock_injection_test.cpp)
target_compile_definitions(clock_injection_test PRIVATE ESP_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data")

esp_add_test(invariants_test invariants_test.cpp)

esp_add_test(check_test check_test.cpp)
