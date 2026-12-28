# XP window chrome, shared between manual use and the plugin.
qt_add_library(LunaFrame STATIC lunaframe.h lunaframe.cpp lunatitlebar.h lunatitlebar.cpp)
target_include_directories(LunaFrame PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(LunaFrame PUBLIC Qt6::Widgets)
set_target_properties(LunaFrame PROPERTIES POSITION_INDEPENDENT_CODE ON)
