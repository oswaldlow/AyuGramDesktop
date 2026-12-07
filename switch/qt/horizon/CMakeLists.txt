# Nintendo Switch (Horizon OS, libnx) platform plugin: a software compositor
# on the console's framebuffer, touch screen and controller input, and the
# console's shared system fonts.

qt_find_package(WrapFreetype MODULE PROVIDED_TARGETS WrapFreetype::WrapFreetype)

qt_internal_add_plugin(QHorizonIntegrationPlugin
    OUTPUT_NAME qhorizon
    PLUGIN_TYPE platforms
    DEFAULT_IF "horizon" IN_LIST QT_QPA_PLATFORMS
    SOURCES
        main.cpp
        qhorizonintegration.cpp qhorizonintegration.h
        qhorizoncompositor.cpp qhorizoncompositor.h
        qhorizoninput.cpp qhorizoninput.h
        qhorizonfontdatabase.cpp qhorizonfontdatabase.h
        qhorizoninputcontext.cpp qhorizoninputcontext.h
        qhorizonkeyboard.cpp qhorizonkeyboard.h
        ime/input_method.cpp ime/input_method.hpp ime/utf8.hpp
        ime/pinyin_engine.cpp
        ime/japanese_engine.cpp
    LIBRARIES
        Qt::Core
        Qt::CorePrivate
        Qt::Gui
        Qt::GuiPrivate
        WrapFreetype::WrapFreetype
        nx
)

# Google Pinyin (AOSP, Apache-2.0, as carried by Qt Virtual Keyboard): reads
# its dictionary with QFile, so it builds here against the real QtCore.
file(GLOB googlepinyin_sources ${CMAKE_CURRENT_SOURCE_DIR}/ime/googlepinyin/share/*.cpp)
set_source_files_properties(${googlepinyin_sources} PROPERTIES COMPILE_OPTIONS "-w")
target_sources(QHorizonIntegrationPlugin PRIVATE ${googlepinyin_sources})
target_include_directories(QHorizonIntegrationPlugin PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/ime
    ${CMAKE_CURRENT_SOURCE_DIR}/ime/googlepinyin/include)
