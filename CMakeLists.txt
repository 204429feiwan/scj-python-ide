cmake_minimum_required(VERSION 3.16)
project(SCJdesign03_for_python_IDE)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

set(CMAKE_PREFIX_PATH "D:/QT/6.11.1/mingw_64")

find_package(Qt6 COMPONENTS
        Core
        Gui
        Widgets
        Svg
        Network
        REQUIRED)

set(SOURCES
        main.cpp
        src/MainWindow.cpp
        src/EditorPage.cpp
        src/CodeEditor.cpp
        src/CodePlainTextEdit.cpp
        src/ConsolePlainTextEdit.cpp
        src/CompletionEngine.cpp
        src/CompletionController.cpp
        src/LineNumberArea.cpp
        src/PythonSyntaxHighlighter.cpp
        src/FindReplaceBar.cpp
        src/PythonRuntime.cpp
        src/PythonRunner.cpp
        src/SettingsManager.cpp
        src/SettingsDialog.cpp
        src/WorkspaceManager.cpp
        src/ProjectExplorer.cpp
        src/OutputPanel.cpp
        src/AiAssistantPanel.cpp
        src/AiAssistantClient.cpp
        src/StyleManager.cpp
        src/FileEncoding.cpp
        src/UiStrings.cpp
        resources/resources.qrc
)

add_executable(SCJdesign03_for_python_IDE ${SOURCES})

target_include_directories(SCJdesign03_for_python_IDE PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(SCJdesign03_for_python_IDE
        Qt::Core
        Qt::Gui
        Qt::Widgets
        Qt::Svg
        Qt::Network
)

if (WIN32 AND NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    set(DEBUG_SUFFIX)
    if (MSVC AND CMAKE_BUILD_TYPE MATCHES "Debug")
        set(DEBUG_SUFFIX "d")
    endif ()

    set(QT_INSTALL_PATH "${CMAKE_PREFIX_PATH}")
    if (NOT EXISTS "${QT_INSTALL_PATH}/bin")
        set(QT_INSTALL_PATH "${QT_INSTALL_PATH}/..")
        if (NOT EXISTS "${QT_INSTALL_PATH}/bin")
            set(QT_INSTALL_PATH "${QT_INSTALL_PATH}/..")
        endif ()
    endif ()

    set(QT_BIN_DIR "${QT_INSTALL_PATH}/bin")
    set(QT_PLUGINS_DIR "${QT_INSTALL_PATH}/plugins")
    set(APP_OUTPUT_DIR "$<TARGET_FILE_DIR:${PROJECT_NAME}>")

    if (EXISTS "${QT_PLUGINS_DIR}/platforms/qwindows${DEBUG_SUFFIX}.dll")
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E make_directory "${APP_OUTPUT_DIR}/plugins/platforms")
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${QT_PLUGINS_DIR}/platforms/qwindows${DEBUG_SUFFIX}.dll"
                "${APP_OUTPUT_DIR}/plugins/platforms/")
    endif ()

    foreach (QT_LIB Core Gui Widgets Svg Network)
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${QT_BIN_DIR}/Qt6${QT_LIB}${DEBUG_SUFFIX}.dll"
                "${APP_OUTPUT_DIR}")
    endforeach ()

    find_program(WINDEPLOYQT_EXECUTABLE windeployqt HINTS "${QT_BIN_DIR}")
    if (WINDEPLOYQT_EXECUTABLE)
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                COMMAND "${WINDEPLOYQT_EXECUTABLE}"
                --no-translations
                --no-system-d3d-compiler
                --no-opengl-sw
                "$<TARGET_FILE:${PROJECT_NAME}>"
                COMMENT "Deploying Qt runtime...")
    endif ()

    if (EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/python/python.exe")
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_directory
                "${CMAKE_CURRENT_SOURCE_DIR}/python"
                "${APP_OUTPUT_DIR}/python"
                COMMENT "Copying bundled Python runtime...")
    endif ()
endif ()
