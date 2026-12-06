# esp_platform: the few operating-system calls the core needs (Windows and host-test variants). esp_core never includes windows.h through it.
# The libraries of the parts of src/ that build without the Windows UI: one list, used by the Windows build (../CMakeLists.txt) and by the host
# tests (../tests/CMakeLists.txt). The including file sets compile options.
set(ESP_SRC ${CMAKE_CURRENT_LIST_DIR}/../src)

# The release version: the VERSION file in the repository root is its only source (the agent build scripts and build-all.bat read the same file).
file(STRINGS ${CMAKE_CURRENT_LIST_DIR}/../VERSION ESP_RELEASE_VERSION LIMIT_COUNT 1)
string(STRIP "${ESP_RELEASE_VERSION}" ESP_RELEASE_VERSION)
if(NOT ESP_RELEASE_VERSION MATCHES "^[0-9]+\\.[0-9]+\\.[0-9]+(-[0-9A-Za-z.]+)?$")
  message(FATAL_ERROR "VERSION must contain MAJOR.MINOR.PATCH, got '${ESP_RELEASE_VERSION}'")
endif()
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${CMAKE_CURRENT_LIST_DIR}/../VERSION)
find_package(Threads REQUIRED)

add_library(esp_core STATIC
  ${ESP_SRC}/core/Json.cpp
  ${ESP_SRC}/core/Hud.cpp
  ${ESP_SRC}/core/Hotkeys.cpp
  ${ESP_SRC}/core/Tunables.cpp
  ${ESP_SRC}/core/ConfigSchema.cpp
  ${ESP_SRC}/core/LegacyImport.cpp
  ${ESP_SRC}/core/Presets.cpp
  ${ESP_SRC}/core/EspConfig.cpp
  ${ESP_SRC}/core/FriendList.cpp
  ${ESP_SRC}/core/ProfileManager.cpp
  ${ESP_SRC}/core/Wire.cpp
  ${ESP_SRC}/core/Logger.cpp
  ${ESP_SRC}/core/EspRec.cpp
  ${ESP_SRC}/core/StreamIngest.cpp
  ${ESP_SRC}/core/Recorder.cpp
  ${ESP_SRC}/core/Replay.cpp
  ${ESP_SRC}/core/Token.cpp
)
target_include_directories(esp_core PUBLIC ${ESP_SRC} ${ESP_SRC}/core)

target_compile_definitions(esp_core PUBLIC ESP_VERSION="${ESP_RELEASE_VERSION}")

add_library(esp_platform STATIC
  ${ESP_SRC}/platform/ConfigStore.cpp
  ${ESP_SRC}/platform/Paths.cpp
  ${ESP_SRC}/platform/TokenRandom.cpp)
target_include_directories(esp_platform PUBLIC ${ESP_SRC} ${ESP_SRC}/core)
if(WIN32)
  target_link_libraries(esp_platform PUBLIC bcrypt) # TokenRandom.cpp: BCryptGenRandom
endif()

# The two call each other (platform logs through the core's Logger): CMake handles the cycle of static libraries.
target_link_libraries(esp_core PUBLIC esp_platform Threads::Threads)
target_link_libraries(esp_platform PUBLIC esp_core)

# The dependency rule of docs/architecture.md: building esp_core fails if a file in src/core includes anything but standard and core headers.
add_custom_target(esp_core_rule
  COMMAND ${CMAKE_COMMAND} -DCORE_DIR=${ESP_SRC}/core -P ${CMAKE_CURRENT_LIST_DIR}/check_core_includes.cmake
  COMMENT "Checking the core dependency rule" VERBATIM)
add_dependencies(esp_core esp_core_rule)

# esp_app: application logic outside the core that still builds on any host (some of it has Windows branches, so it is not core).
add_library(esp_app STATIC
  ${ESP_SRC}/SetupChecks.cpp
  ${ESP_SRC}/Shutdown.cpp
  ${ESP_SRC}/CliSpec.cpp
  ${ESP_SRC}/SingleInstance.cpp
  ${ESP_SRC}/AgentJar.cpp
  ${ESP_SRC}/HotkeyRegistry.cpp
  ${ESP_SRC}/Diagnostics.cpp
  ${ESP_SRC}/DiagnosticsApp.cpp
  ${ESP_SRC}/SysInfo.cpp
  ${ESP_SRC}/Clipboard.cpp
)
target_link_libraries(esp_app PUBLIC esp_core)
