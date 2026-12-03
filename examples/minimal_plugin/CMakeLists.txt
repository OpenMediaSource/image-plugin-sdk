cmake_minimum_required(VERSION 3.16)
project(ivp_minimal_plugin LANGUAGES C)

add_library(ivp_minimal_plugin SHARED plugin.c)
target_include_directories(ivp_minimal_plugin PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
target_compile_definitions(ivp_minimal_plugin PRIVATE IVP_PLUGIN_BUILD)
set_target_properties(ivp_minimal_plugin PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    OUTPUT_NAME "ivp_minimal_plugin")
