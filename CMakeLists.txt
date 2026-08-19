cmake_minimum_required(VERSION 3.21)
project(PulseLibrary VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Sql)

qt_add_executable(PulseLibrary
    src/main.cpp
    src/database.h
    src/database.cpp
    src/mainwindow.h
    src/mainwindow.cpp
)

target_link_libraries(PulseLibrary PRIVATE
    Qt6::Widgets
    Qt6::Sql
)

target_include_directories(PulseLibrary PRIVATE src)

if (WIN32)
    set_target_properties(PulseLibrary PROPERTIES WIN32_EXECUTABLE TRUE)
endif()

install(TARGETS PulseLibrary RUNTIME DESTINATION bin)

message(STATUS "Configuring Pulse Library ${PROJECT_VERSION}")
message(STATUS "Qt version: ${Qt6_VERSION}")
message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
