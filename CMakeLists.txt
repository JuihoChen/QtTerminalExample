cmake_minimum_required(VERSION 3.10)
project(QtTerminalExample VERSION 0.9.0)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Debug" CACHE STRING "Choose the build type." FORCE)
endif()

set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -g")

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt5 COMPONENTS Core Widgets Gui Network REQUIRED)

# libssh provides SFTP for the file browser
find_package(PkgConfig REQUIRED)
pkg_check_modules(LIBSSH REQUIRED IMPORTED_TARGET libssh>=0.9)

option(USE_STATIC_QTERMWIDGET "Use static QTermWidget with fixes" ON)

add_executable(QtTerminalExample
    main.cpp
    terminalwindow.cpp
    terminalwindow_ui.cpp
    terminalwindow_terminal.cpp
    terminalwindow_appearance.cpp
    terminalwindow_connections.cpp
    terminalwindow_ssh.cpp
    terminalwindow_tunnels.cpp
    terminalwindow_filetransfer.cpp
    terminalwindow_filebrowser.cpp
    terminalwindow_menus.cpp
    sftpworker.cpp
    remotefilemodel.cpp
    filebrowserpane.cpp
    connectiondialog.cpp
    tunnelsdialog.cpp
    proxybrowser.cpp
    bmcpower.cpp
    bmcnames.cpp
    hostscantab.cpp
    enhanced_qtermwidget.cpp
    AboutDialog.cpp
    inwindowdialog.cpp
    resources.qrc
    ${CMAKE_CURRENT_BINARY_DIR}/buildinfo.cpp
)

# Regenerate the git commit and build time on every build, not only when
# CMake reruns, so the About dialog never shows a stale build
add_custom_target(buildinfo
    COMMAND ${CMAKE_COMMAND}
        -DSOURCE_DIR=${CMAKE_CURRENT_SOURCE_DIR}
        -DOUTPUT_FILE=${CMAKE_CURRENT_BINARY_DIR}/buildinfo.cpp
        -P ${CMAKE_CURRENT_SOURCE_DIR}/buildinfo.cmake
    BYPRODUCTS ${CMAKE_CURRENT_BINARY_DIR}/buildinfo.cpp
    COMMENT "Updating build info"
)
add_dependencies(QtTerminalExample buildinfo)
# buildinfo.cpp is generated in the build folder but includes buildinfo.h from here
target_include_directories(QtTerminalExample PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

# The About dialog shows this, so the version lives only in project() above
target_compile_definitions(QtTerminalExample PRIVATE
    APP_VERSION="${QtTerminalExample_VERSION}"
)

if(USE_STATIC_QTERMWIDGET)
    message(STATUS "Using static QTermWidget with fixes")
 
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/qtermwidget/CMakeLists.txt")
        add_subdirectory(qtermwidget)
        
        # This is the crucial fix.
        # It adds the build directory of the sub-project to the include paths.
        target_include_directories(QtTerminalExample PRIVATE
            qtermwidget/lib  
        )

        set(QTERMWIDGET_LIBRARY qtermwidget5)
        
    else()
        message(FATAL_ERROR "qtermwidget subdirectory not found! Please run: git clone https://github.com/lxqt/qtermwidget.git")
    endif()
    
else()
    message(STATUS "Using system QTermWidget library")
    
    link_directories(/usr/local/lib)
    
    find_path(QTERMWIDGET_INCLUDE_DIR qtermwidget.h
        PATHS /usr/include/qtermwidget5 /usr/local/include/qtermwidget5
    )
    
    if(QTERMWIDGET_INCLUDE_DIR)
        target_include_directories(QtTerminalExample PRIVATE ${QTERMWIDGET_INCLUDE_DIR})
    else()
        target_include_directories(QtTerminalExample PRIVATE /usr/include/qtermwidget5)
    endif()
    
    set(QTERMWIDGET_LIBRARY qtermwidget5)
endif()

target_link_libraries(QtTerminalExample 
    PRIVATE
    Qt5::Core
    Qt5::Widgets 
    Qt5::Gui
    Qt5::Network
    PkgConfig::LIBSSH
    # Link directly to the target, which resolves dependencies automatically
    ${QTERMWIDGET_LIBRARY}
)

if(UNIX AND NOT APPLE)
    target_link_libraries(QtTerminalExample PRIVATE dl util)
endif()

# The embedded qtermwidget only looks for color schemes in its install path,
# which stays empty until "make install" is run. Copy the bundled schemes next
# to the executable after each build; main.cpp adds that folder as a search path.
if(USE_STATIC_QTERMWIDGET)
    add_custom_command(TARGET QtTerminalExample POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/qtermwidget/lib/color-schemes"
            "$<TARGET_FILE_DIR:QtTerminalExample>/color-schemes"
        COMMENT "Copying qtermwidget color schemes next to the executable"
    )
endif()

# Copies of the app icon next to the executable, for the desktop launcher's
# Icon=. The PNG is what the README uses: every desktop, WSLg included, reads it.
add_custom_command(TARGET QtTerminalExample POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/icons/qtterminal.svg"
        "$<TARGET_FILE_DIR:QtTerminalExample>/qtterminal.svg"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/icons/qtterminal-256.png"
        "$<TARGET_FILE_DIR:QtTerminalExample>/qtterminal.png"
)

# Unit tests and a startup smoke test: build, then run "ctest" in the build folder
option(BUILD_TESTS "Build the unit tests" ON)
if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "Using QTermWidget library: ${QTERMWIDGET_LIBRARY}")
if(USE_STATIC_QTERMWIDGET)
    message(STATUS "QTermWidget source location: ${CMAKE_CURRENT_SOURCE_DIR}/qtermwidget")
endif()