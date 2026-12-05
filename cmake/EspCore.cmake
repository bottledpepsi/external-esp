# The part of src/ that builds without the Windows UI: one list, used by the Windows build (../CMakeLists.txt) and by the host
# tests (../tests/CMakeLists.txt). The including file sets compile options.
set(ESP_SRC ${CMAKE_CURRENT_LIST_DIR}/../src)
find_package(Threads REQUIRED)

add_library(esp_core STATIC
  ${ESP_SRC}/Json.cpp
  ${ESP_SRC}/SetupChecks.cpp
  ${ESP_SRC}/Hud.cpp
  ${ESP_SRC}/Shutdown.cpp
  ${ESP_SRC}/CliSpec.cpp
  ${ESP_SRC}/SingleInstance.cpp
  ${ESP_SRC}/AgentJar.cpp
  ${ESP_SRC}/Hotkeys.cpp
  ${ESP_SRC}/HotkeyRegistry.cpp
  ${ESP_SRC}/Tunables.cpp
  ${ESP_SRC}/ConfigStore.cpp
  ${ESP_SRC}/ConfigSchema.cpp
  ${ESP_SRC}/LegacyImport.cpp
  ${ESP_SRC}/Presets.cpp
  ${ESP_SRC}/EspConfig.cpp
  ${ESP_SRC}/FriendList.cpp
  ${ESP_SRC}/ProfileManager.cpp
  ${ESP_SRC}/Wire.cpp
  ${ESP_SRC}/Logger.cpp
  ${ESP_SRC}/EspRec.cpp
  ${ESP_SRC}/StreamIngest.cpp
  ${ESP_SRC}/Recorder.cpp
  ${ESP_SRC}/Replay.cpp
  ${ESP_SRC}/Token.cpp
  ${ESP_SRC}/Diagnostics.cpp
  ${ESP_SRC}/DiagnosticsApp.cpp
  ${ESP_SRC}/SysInfo.cpp
  ${ESP_SRC}/Clipboard.cpp
)
target_include_directories(esp_core PUBLIC ${ESP_SRC})
target_link_libraries(esp_core PUBLIC Threads::Threads)
if(WIN32)
  target_link_libraries(esp_core PUBLIC bcrypt) # Token.cpp: BCryptGenRandom
endif()
