cmake_minimum_required(VERSION 3.21)

project(MakeMKVAutoKey VERSION 0.1.2 LANGUAGES CXX)

option(MAKEMKVAUTOKEY_STATIC_WINDOWS_BUILD
       "Exclude the optional network information plugin in static Windows builds"
       OFF)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTORCC ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Network Widgets)
include(GNUInstallDirs)

qt_standard_project_setup()

qt_add_executable(MakeMKVAutoKey
    src/key_store.cpp
    src/key_store.h
    src/main.cpp
    resources/app_assets.qrc
)

target_link_libraries(MakeMKVAutoKey PRIVATE Qt6::Network Qt6::Widgets)
target_compile_definitions(MakeMKVAutoKey PRIVATE APP_VERSION=\"${PROJECT_VERSION}\")

if(WIN32 AND MAKEMKVAUTOKEY_STATIC_WINDOWS_BUILD)
    qt_import_plugins(MakeMKVAutoKey EXCLUDE_BY_TYPE networkinformation)
    set_property(TARGET MakeMKVAutoKey PROPERTY MSVC_RUNTIME_LIBRARY MultiThreaded)

    get_target_property(_makemkv_plugin_sources MakeMKVAutoKey SOURCES)
    foreach(_makemkv_plugin_source IN LISTS _makemkv_plugin_sources)
        if(_makemkv_plugin_source MATCHES "_init\\.cpp$")
            set_property(SOURCE "${_makemkv_plugin_source}"
                         APPEND PROPERTY COMPILE_OPTIONS /MT)
        endif()
    endforeach()
endif()

set(MAKEMKVAUTOKEY_OUTPUT_NAME "MakeMKV-AutoKey")
if(WIN32)
    set(MAKEMKVAUTOKEY_OUTPUT_NAME "MakeMKV-AutoKey-${PROJECT_VERSION}")
endif()

set_target_properties(MakeMKVAutoKey PROPERTIES
    OUTPUT_NAME "${MAKEMKVAUTOKEY_OUTPUT_NAME}"
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

install(TARGETS MakeMKVAutoKey
    BUNDLE DESTINATION .
    RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
)

if(WIN32)
    enable_language(RC)
    configure_file(resources/windows_icon.rc.in
                   ${CMAKE_CURRENT_BINARY_DIR}/windows_icon.rc @ONLY)
    set_source_files_properties(${CMAKE_CURRENT_BINARY_DIR}/windows_icon.rc
        PROPERTIES OBJECT_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/assets/app_icon.ico")
    target_sources(MakeMKVAutoKey PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/windows_icon.rc)
endif()

if(APPLE)
    set_target_properties(MakeMKVAutoKey PROPERTIES MACOSX_BUNDLE_ICON_FILE "app_icon.icns")
    set_source_files_properties(assets/app_icon.icns PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
    target_sources(MakeMKVAutoKey PRIVATE assets/app_icon.icns)
endif()

if(UNIX AND NOT APPLE)
    install(FILES assets/app_icon.svg
            DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/icons/hicolor/scalable/apps"
            RENAME makemkv-autokey.svg)
    install(FILES resources/makemkv-autokey.desktop
            DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/applications")
endif()
