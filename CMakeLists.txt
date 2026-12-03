cmake_minimum_required(VERSION 3.19)
project(PostSubscription LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets)

qt_standard_project_setup()

qt_add_executable(PostSubscription
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp mainwindow.h
    macui.cpp macui.h
    effects.cpp effects.h
    publication.h publication.cpp
    subscriber.h subscriber.cpp
    subscription.h subscription.cpp
    postoffice.h postoffice.cpp
)

target_link_libraries(PostSubscription
    PRIVATE
        Qt::Core
        Qt::Widgets
)

install(TARGETS PostSubscription
    BUNDLE DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET PostSubscription
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})