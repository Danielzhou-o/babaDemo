cmake_minimum_required(VERSION 3.19)
project(BabaDemo LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets)

qt_standard_project_setup()

qt_add_executable(BabaDemo
    WIN32 MACOSX_BUNDLE
    main.cpp
    widget.cpp
    widget.h
    widget.ui
    boardwidget.cpp
    boardwidget.h
    game.cpp
    game.h
    levelrepository.cpp
    levelrepository.h
    levelselectwidget.cpp
    levelselectwidget.h
    editorcanvas.cpp
    editorcanvas.h
    leveleditorwidget.cpp
    leveleditorwidget.h
    entitypainter.cpp
    entitypainter.h
)

target_link_libraries(BabaDemo
    PRIVATE
        Qt::Core
        Qt::Widgets
)

install(TARGETS BabaDemo
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET BabaDemo
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})
