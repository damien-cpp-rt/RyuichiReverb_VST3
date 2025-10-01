cmake_minimum_required(VERSION 3.14.0)

option(SMTG_ENABLE_VST3_PLUGIN_EXAMPLES "Enable VST 3 Plug-in Examples" OFF)
option(SMTG_ENABLE_VST3_HOSTING_EXAMPLES "Enable VST 3 Hosting Examples" OFF)

set(CMAKE_OSX_DEPLOYMENT_TARGET 10.13 CACHE STRING "")

set(vst3sdk_SOURCE_DIR "C:/VST_SDK/vst3sdk")
if(NOT vst3sdk_SOURCE_DIR)
    message(FATAL_ERROR "Path to VST3 SDK is empty!")
endif()

project(RyuichiReverb
    # This is your plug-in version number. Change it here only.
    # Version number symbols usable in C++ can be found in
    # source/version.h and ${PROJECT_BINARY_DIR}/projectversion.h.
    VERSION 1.0.0.0 
    DESCRIPTION "RyuichiReverb VST 3 Plug-in"
)

set(SMTG_VSTGUI_ROOT "${vst3sdk_SOURCE_DIR}")

add_subdirectory(${vst3sdk_SOURCE_DIR} ${PROJECT_BINARY_DIR}/vst3sdk)
smtg_enable_vst3_sdk()

smtg_add_vst3plugin(RyuichiReverb
    source/version.h
    source/RyuichiReverbcids.h
    source/RyuichiReverbprocessor.h
    source/RyuichiReverbprocessor.cpp
    source/RyuichiReverbcontroller.h
    source/RyuichiReverbcontroller.cpp
    source/RyuichiReverbentry.cpp
)

#- VSTGUI Wanted ----
if(SMTG_ENABLE_VSTGUI_SUPPORT)
    target_sources(RyuichiReverb
        PRIVATE
            resource/RyuichiReverbeditor.uidesc
    )
    target_link_libraries(RyuichiReverb
        PRIVATE
            vstgui_support
    )
    smtg_target_add_plugin_resources(RyuichiReverb
        RESOURCES
            "resource/RyuichiReverbeditor.uidesc"
    )
endif(SMTG_ENABLE_VSTGUI_SUPPORT)
# -------------------

smtg_target_add_plugin_snapshots (RyuichiReverb
    RESOURCES
        resource/CE30B38433625FECB531146F72AB1CD7_snapshot.png
        resource/CE30B38433625FECB531146F72AB1CD7_snapshot_2.0x.png
)

target_link_libraries(RyuichiReverb
    PRIVATE
        sdk
)

smtg_target_configure_version_file(RyuichiReverb)

if(SMTG_MAC)
    smtg_target_set_bundle(RyuichiReverb
        BUNDLE_IDENTIFIER com.damien.RyuichiReverb
        COMPANY_NAME "damien"
    )
    smtg_target_set_debug_executable(RyuichiReverb
        "/Applications/VST3PluginTestHost.app"
        "--pluginfolder;$(BUILT_PRODUCTS_DIR)"
    )
elseif(SMTG_WIN)
    target_sources(RyuichiReverb PRIVATE 
        resource/win32resource.rc
    )
    if(MSVC)
        set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT RyuichiReverb)

        smtg_target_set_debug_executable(RyuichiReverb
            "$(ProgramW6432)/Steinberg/VST3PluginTestHost/VST3PluginTestHost.exe"
            "--pluginfolder \"$(OutDir)/\""
        )
    endif()
endif(SMTG_MAC)
