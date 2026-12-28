cmake_minimum_required(VERSION 3.16)
project(LunaStyle VERSION 1.3.2 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

# Adds the Windows version resource (author, version, description) to a DLL target.
# Does nothing on other systems.
function(luna_add_version_resource target internal filename description)
    if(WIN32)
        enable_language(RC)
        set(LUNA_RC_INTERNAL "${internal}")
        set(LUNA_RC_FILENAME "${filename}")
        set(LUNA_RC_DESCRIPTION "${description}")
        configure_file("${PROJECT_SOURCE_DIR}/cmake/luna.rc.in"
                       "${CMAKE_CURRENT_BINARY_DIR}/${internal}.rc" @ONLY)
        target_sources(${target} PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/${internal}.rc")
    endif()
endfunction()

option(LUNA_BUILD_EXAMPLE "Build the example program" ON)

set(LUNA_PLUGIN_ROOT "${CMAKE_BINARY_DIR}/plugins")
set(LUNA_EXAMPLE_DIR "${CMAKE_BINARY_DIR}/example")
if(CMAKE_CONFIGURATION_TYPES)
    string(APPEND LUNA_PLUGIN_ROOT "/$<CONFIG>")
    string(APPEND LUNA_EXAMPLE_DIR "/$<CONFIG>")
endif()

add_subdirectory(frame)      # XP window frame (LunaFrame), static library
add_subdirectory(style)      # the style plugin  ->  luna.dll / libluna.so
if(LUNA_BUILD_EXAMPLE)
    add_subdirectory(example)
endif()

option(LUNA_BUILD_TESTS "Build window, input and style regression tests" OFF)
if(LUNA_BUILD_TESTS)
    enable_testing()
    add_executable(LunaFrameCheck tests/framecheck.cpp)
    target_link_libraries(LunaFrameCheck PRIVATE Qt6::Widgets LunaFrame)
    add_dependencies(LunaFrameCheck LunaStylePlugin)
    add_test(NAME LunaFrameCheck COMMAND LunaFrameCheck)
    if(TARGET LunaWidgetExplorer)
        add_test(NAME LunaExplorerCheck COMMAND LunaWidgetExplorer --check)
        set_tests_properties(LunaExplorerCheck PROPERTIES TIMEOUT 60
            ENVIRONMENT "QT_FORCE_STDERR_LOGGING=1")
    endif()
    set_tests_properties(LunaFrameCheck PROPERTIES TIMEOUT 20
        ENVIRONMENT "QT_PLUGIN_PATH=${LUNA_PLUGIN_ROOT};QT_FORCE_STDERR_LOGGING=1")
endif()
