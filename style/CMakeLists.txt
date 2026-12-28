# The style as a Qt plugin: produces luna.dll / libluna.so
qt_add_plugin(LunaStylePlugin CLASS_NAME LunaStylePlugin)
target_sources(LunaStylePlugin PRIVATE
    lunastyleplugin.h lunastyleplugin.cpp
    lunastyle.h lunastyle.cpp lunametrics.cpp
    lunapaint.h lunapaint.cpp
    lunaprimitives.cpp lunacontrols.cpp lunacomplexcontrols.cpp
    lunaautoframe.h lunaautoframe.cpp)
set_target_properties(LunaStylePlugin PROPERTIES
    AUTOMOC ON
    OUTPUT_NAME luna
    LIBRARY_OUTPUT_DIRECTORY "${LUNA_PLUGIN_ROOT}/styles"
    RUNTIME_OUTPUT_DIRECTORY "${LUNA_PLUGIN_ROOT}/styles")
target_link_libraries(LunaStylePlugin PRIVATE Qt6::Widgets LunaFrame)

# Also refresh the examples when only the plugin target was selected in Creator.
if(LUNA_BUILD_EXAMPLE)
    # Qt clears the module prefix on Windows, even for MinGW where CMake's
    # default is "lib". A missing byproduct would force Ninja to relink forever.
    set(luna_prefix "${CMAKE_SHARED_MODULE_PREFIX}")
    if(WIN32)
        set(luna_prefix "")
    endif()
    add_custom_command(TARGET LunaStylePlugin POST_BUILD
        BYPRODUCTS "${LUNA_EXAMPLE_DIR}/styles/${luna_prefix}luna${CMAKE_SHARED_MODULE_SUFFIX}"
        COMMAND ${CMAKE_COMMAND} -E make_directory "${LUNA_EXAMPLE_DIR}/styles"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "$<TARGET_FILE:LunaStylePlugin>" "${LUNA_EXAMPLE_DIR}/styles/"
        VERBATIM)
endif()

# Author, version and licence inside the plugin metadata (readable via QPluginLoader::metaData())
configure_file(luna.json.in "${CMAKE_CURRENT_BINARY_DIR}/luna.json" @ONLY)
target_include_directories(LunaStylePlugin PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
# ... and as a Windows version resource (Explorer: Properties > Details)
luna_add_version_resource(LunaStylePlugin luna luna.dll "Luna Style for Qt - Windows XP look for Qt Widgets")

# Destination: the "styles" folder of the Qt installation (every Qt program finds it there)
set(LUNA_PLUGIN_DESTINATION "${QT6_INSTALL_PREFIX}/${QT6_INSTALL_PLUGINS}/styles"
    CACHE PATH "Destination folder for 'cmake --install'")
install(TARGETS LunaStylePlugin
    LIBRARY DESTINATION "${LUNA_PLUGIN_DESTINATION}"
    RUNTIME DESTINATION "${LUNA_PLUGIN_DESTINATION}")
