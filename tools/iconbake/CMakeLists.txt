# Builds standalone (cmake -S tools/iconbake) or as part of the main project
# with -DMATRYOSHKA_BUILD_TOOLS=ON.
if(NOT DEFINED PROJECT_NAME)
    cmake_minimum_required(VERSION 3.21)
    project(MatryoshkaIconBake LANGUAGES CXX)
    set(CMAKE_CXX_STANDARD 20)
    find_package(Qt6 REQUIRED COMPONENTS Gui Svg)
endif()

qt_add_executable(matryoshka-iconbake main.cpp)
target_link_libraries(matryoshka-iconbake PRIVATE Qt6::Gui Qt6::Svg)
set_target_properties(matryoshka-iconbake PROPERTIES WIN32_EXECUTABLE FALSE)
