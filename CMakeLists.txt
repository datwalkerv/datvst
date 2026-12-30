cmake_minimum_required(VERSION 3.22)
set(CMAKE_OSX_DEPLOYMENT_TARGET 11.0 CACHE STRING "")
set(CMAKE_OSX_ARCHITECTURES arm64 CACHE STRING "")
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()
# Static MSVC runtime, so Windows users need no Visual C++ redistributable.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
project(Kickstop VERSION 1.0.0)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 9.0.7 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

# The Windows VST3 folder needs admin rights, so only the Mac build installs itself.
if(APPLE)
  set(install_plugin TRUE)
else()
  set(install_plugin FALSE)
endif()
juce_add_plugin(Kickstop
  PRODUCT_NAME "Kickstop"
  COMPANY_NAME "datwalkerv"
  BUNDLE_ID com.datwalkerv.kickstop
  # These two codes form the plugin ID. Projects made under the old name (Undertow) need them unchanged.
  PLUGIN_MANUFACTURER_CODE Datw
  PLUGIN_CODE Undt
  FORMATS VST3
  VST3_CATEGORIES Fx Dynamics
  COPY_PLUGIN_AFTER_BUILD ${install_plugin})
target_sources(Kickstop PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_definitions(Kickstop PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(Kickstop
  PRIVATE juce::juce_audio_utils
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

juce_add_plugin(EndlessCry
  PRODUCT_NAME "Endless Cry"
  COMPANY_NAME "datwalkerv"
  BUNDLE_ID com.datwalkerv.endlesscry
  PLUGIN_MANUFACTURER_CODE Datw
  PLUGIN_CODE Ecry
  FORMATS VST3
  VST3_CATEGORIES Fx
  COPY_PLUGIN_AFTER_BUILD ${install_plugin})
target_sources(EndlessCry PRIVATE Source/EndlessCry/PluginProcessor.cpp Source/EndlessCry/PluginEditor.cpp)
target_compile_definitions(EndlessCry PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(EndlessCry
  PRIVATE juce::juce_audio_utils juce::juce_dsp
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

juce_add_plugin(ValkyrieRoom
  PRODUCT_NAME "Valkyrie Room"
  COMPANY_NAME "datwalkerv"
  BUNDLE_ID com.datwalkerv.valkyrieroom
  PLUGIN_MANUFACTURER_CODE Datw
  PLUGIN_CODE Vkrm
  FORMATS VST3
  VST3_CATEGORIES Fx Reverb
  COPY_PLUGIN_AFTER_BUILD ${install_plugin})
target_sources(ValkyrieRoom PRIVATE Source/ValkyrieRoom/PluginProcessor.cpp Source/ValkyrieRoom/PluginEditor.cpp)
target_compile_definitions(ValkyrieRoom PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(ValkyrieRoom
  PRIVATE juce::juce_audio_utils juce::juce_dsp
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

enable_testing()
add_executable(DuckerTest Tests/DuckerTest.cpp)
add_test(NAME DuckerTest COMMAND DuckerTest)
add_executable(PluginCheck Tests/PluginCheck.cpp)
target_include_directories(PluginCheck PRIVATE $<TARGET_PROPERTY:Kickstop,INCLUDE_DIRECTORIES>)
target_compile_definitions(PluginCheck PRIVATE $<TARGET_PROPERTY:Kickstop,COMPILE_DEFINITIONS>)
target_link_libraries(PluginCheck PRIVATE Kickstop)
add_test(NAME PluginCheck COMMAND PluginCheck)
add_executable(EndlessCryCheck Tests/EndlessCryCheck.cpp)
target_include_directories(EndlessCryCheck PRIVATE $<TARGET_PROPERTY:EndlessCry,INCLUDE_DIRECTORIES>)
target_compile_definitions(EndlessCryCheck PRIVATE $<TARGET_PROPERTY:EndlessCry,COMPILE_DEFINITIONS>)
target_link_libraries(EndlessCryCheck PRIVATE EndlessCry)
add_test(NAME EndlessCryCheck COMMAND EndlessCryCheck)
add_executable(ValkyrieRoomCheck Tests/ValkyrieRoomCheck.cpp)
target_include_directories(ValkyrieRoomCheck PRIVATE $<TARGET_PROPERTY:ValkyrieRoom,INCLUDE_DIRECTORIES>)
target_compile_definitions(ValkyrieRoomCheck PRIVATE $<TARGET_PROPERTY:ValkyrieRoom,COMPILE_DEFINITIONS>)
target_link_libraries(ValkyrieRoomCheck PRIVATE ValkyrieRoom)
add_test(NAME ValkyrieRoomCheck COMMAND ValkyrieRoomCheck)
foreach(rate 44100 48000 96000)
  add_test(NAME ValkyrieRoomCheck${rate} COMMAND ValkyrieRoomCheck ${rate})
endforeach()
