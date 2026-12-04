cmake_minimum_required(VERSION 3.21)

project(MakeMKVAutoKey VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 6.5 REQUIRED COMPONENTS Network Widgets)

qt_standard_project_setup()

qt_add_executable(MakeMKVAutoKey
    src/key_store.cpp
    src/key_store.h
    src/main.cpp
)

target_link_libraries(MakeMKVAutoKey PRIVATE Qt6::Network Qt6::Widgets)

set_target_properties(MakeMKVAutoKey PROPERTIES
    OUTPUT_NAME "MakeMKV-AutoKey"
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)
