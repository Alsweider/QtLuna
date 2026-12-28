# Example 1: style "luna-frame" from the plugin, no frame code in the program
qt_add_executable(LunaExample main.cpp mainwindow.cpp mainwindow.h mainwindow.ui)
set_target_properties(LunaExample PROPERTIES AUTOUIC ON WIN32_EXECUTABLE TRUE)
target_include_directories(LunaExample PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(LunaExample PRIVATE Qt6::Widgets)

# Example 2: style "luna" from the plugin plus LunaFrame compiled into the program
qt_add_executable(LunaExampleManual main_manual.cpp mainwindow.cpp mainwindow.h mainwindow.ui)
set_target_properties(LunaExampleManual PROPERTIES AUTOUIC ON WIN32_EXECUTABLE TRUE)
target_include_directories(LunaExampleManual PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(LunaExampleManual PRIVATE Qt6::Widgets LunaFrame)

# Interactive context help and a pair of tab pages for visual checks.
qt_add_executable(LunaControls controls.cpp)
set_target_properties(LunaControls PROPERTIES WIN32_EXECUTABLE TRUE)
target_link_libraries(LunaControls PRIVATE Qt6::Widgets)

qt_add_executable(LunaWidgetExplorer
    explorer/main.cpp explorer/pages.cpp explorer/pages.h explorer/pagebuilders.h
    explorer/controlpages.cpp explorer/viewpages.cpp
    explorer/containerpages.cpp explorer/windowpages.cpp)
set_target_properties(LunaWidgetExplorer PROPERTIES WIN32_EXECUTABLE TRUE)
target_include_directories(LunaWidgetExplorer PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(LunaWidgetExplorer PRIVATE Qt6::Widgets)

# All examples use the exact plugin staged by LunaStylePlugin.
foreach(example LunaExample LunaExampleManual LunaControls LunaWidgetExplorer)
    set_target_properties(${example} PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${LUNA_EXAMPLE_DIR}")
    target_sources(${example} PRIVATE localstyle.h)
    target_compile_definitions(${example} PRIVATE LUNA_LIBRARY="$<TARGET_FILE_NAME:LunaStylePlugin>")
    add_dependencies(${example} LunaStylePlugin)
endforeach()
