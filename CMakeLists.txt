cmake_minimum_required(VERSION 3.16)

project(FocusTomato VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

qt_add_executable(FocusTomato WIN32
    src/main.cpp
    src/mainwindow.h
    src/mainwindow.cpp
    src/settingspage.h
    src/settingspage.cpp
    src/settingspage.ui
    src/taskpage.h
    src/taskpage.cpp
    src/taskpage.ui
    src/statspage.h
    src/statspage.cpp
    src/statspage.ui
    src/barchart.h
    src/barchart.cpp
    src/tomatotimer.h
    src/tomatotimer.cpp
    src/taskmodel.h
    src/taskmodel.cpp
    src/storage.h
    src/storage.cpp
    src/statistics.h
    src/statistics.cpp
    src/ambientsound.h
    src/ambientsound.cpp
)

target_link_libraries(FocusTomato PRIVATE Qt6::Widgets)

# .ui 生成的 ui_*.h 里有 #include "barchart.h"，需要把 src 加进搜索路径
target_include_directories(FocusTomato PRIVATE ${CMAKE_SOURCE_DIR}/src)

if(WIN32)
    target_link_libraries(FocusTomato PRIVATE winmm)
    set_target_properties(FocusTomato PROPERTIES WIN32_EXECUTABLE ON)
endif()

# 构建后把 sounds 目录拷贝到 exe 同级，白噪音音频放这里即可被程序找到
add_custom_command(TARGET FocusTomato POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/sounds" "$<TARGET_FILE_DIR:FocusTomato>/sounds")
