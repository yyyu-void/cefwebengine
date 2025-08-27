cmake_minimum_required(VERSION 3.14)
project(CefWebEngineProcess)

include(../../cmake/qt.cmake)

find_package(Qt6 COMPONENTS Core)

include_directories(../../include/)

file(GLOB SOURCE_FILE_LIST 
    *.h *.cpp
)

add_executable(${PROJECT_NAME} ${SOURCE_FILE_LIST})

target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt6::Core CefWebEngineCore
)

set_target_properties(${PROJECT_NAME} PROPERTIES
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
)