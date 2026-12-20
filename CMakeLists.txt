cmake_minimum_required(VERSION 3.20)
project(ChessMasterGUI LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SFML 3 REQUIRED COMPONENTS Graphics)

add_executable(ChessMasterGUI
    src/gui/main.cpp
    src/gui/GuiApp.cpp
    src/gui/ChessSession.cpp
    src/gui/PieceRenderer.cpp
    include/chessmaster/RuleValidator.cpp
)

target_include_directories(ChessMasterGUI PRIVATE include src/gui)
target_link_libraries(ChessMasterGUI PRIVATE SFML::Graphics)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(ChessMasterGUI PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Copy required SFML and MinGW runtime DLLs next to the executable on Windows
# so ChessMasterGUI.exe can be launched directly from Explorer too.
if(WIN32 AND MINGW)
    get_filename_component(MINGW_BIN_DIR "${CMAKE_CXX_COMPILER}" DIRECTORY)
    set(RUNTIME_DLLS
        "${MINGW_BIN_DIR}/libsfml-graphics-3.dll"
        "${MINGW_BIN_DIR}/libsfml-window-3.dll"
        "${MINGW_BIN_DIR}/libsfml-system-3.dll"
        "${MINGW_BIN_DIR}/libstdc++-6.dll"
        "${MINGW_BIN_DIR}/libgcc_s_seh-1.dll"
        "${MINGW_BIN_DIR}/libwinpthread-1.dll"
        "${MINGW_BIN_DIR}/libharfbuzz-0.dll"
        "${MINGW_BIN_DIR}/libfreetype-6.dll"
        "${MINGW_BIN_DIR}/libpng16-16.dll"
        "${MINGW_BIN_DIR}/libbrotlidec.dll"
        "${MINGW_BIN_DIR}/libbrotlicommon.dll"
        "${MINGW_BIN_DIR}/libbz2-1.dll"
        "${MINGW_BIN_DIR}/zlib1.dll"
        "${MINGW_BIN_DIR}/libgraphite2.dll"
        "${MINGW_BIN_DIR}/libglib-2.0-0.dll"
        "${MINGW_BIN_DIR}/libintl-8.dll"
        "${MINGW_BIN_DIR}/libpcre2-8-0.dll"
        "${MINGW_BIN_DIR}/libiconv-2.dll"
    )
    foreach(DLL ${RUNTIME_DLLS})
        if(EXISTS "${DLL}")
            add_custom_command(TARGET ChessMasterGUI POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${DLL}"
                    "$<TARGET_FILE_DIR:ChessMasterGUI>"
            )
        endif()
    endforeach()
endif()
