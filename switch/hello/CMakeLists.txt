# Stage 1 of AyuGram Desktop for the Switch: a Qt Widgets window on the
# console, to prove Qt (and the horizon platform plugin) works there before
# building AyuGram Desktop itself on it.
cmake_minimum_required(VERSION 3.22)
project(qt_nx_test VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)

qt_add_executable(qt_nx_test main.cpp)
target_link_libraries(qt_nx_test PRIVATE Qt6::Widgets)
qt_import_plugins(qt_nx_test INCLUDE Qt6::QHorizonIntegrationPlugin)
# The SVG image plugin (imported by default) inflates .svgz with zlib.
# Static libraries resolve left to right: zlib must come after QtSvg, so it
# rides on QtCore, which is linked last.
set_property(TARGET Qt6::Core APPEND PROPERTY INTERFACE_LINK_LIBRARIES z)


nx_generate_nacp(qt_nx_test.nacp
    NAME "Qt NX Test"
    AUTHOR "AyuGram Desktop NX"
    VERSION ${PROJECT_VERSION})
# The keyboard's dictionaries go in romfs:/ime.
file(COPY ${CMAKE_CURRENT_SOURCE_DIR}/../ime-data/dict_pinyin.dat
          ${CMAKE_CURRENT_SOURCE_DIR}/../ime-data/SKK-JISYO.L.utf8
     DESTINATION ${CMAKE_CURRENT_BINARY_DIR}/romfs/ime)

nx_create_nro(qt_nx_test
    NACP qt_nx_test.nacp
    ROMFS ${CMAKE_CURRENT_BINARY_DIR}/romfs
    ICON ${CMAKE_CURRENT_SOURCE_DIR}/icon.jpg)
