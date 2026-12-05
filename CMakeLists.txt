cmake_minimum_required(VERSION 3.16)

project(ImagePluginSdk VERSION 2.1.0 LANGUAGES C CXX)

# Public headers are valid C11 and C++17. The interface target only advertises
# the C++ standard; C consumers should set C_STANDARD 11 themselves.

# Header-only SDK. Consumers (the ImageViewer host and every image plugin)
# link this interface target so they always compile against the same ABI.
add_library(ImagePluginSdk INTERFACE)
add_library(ImagePluginSdk::ImagePluginSdk ALIAS ImagePluginSdk)

target_include_directories(ImagePluginSdk INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>)

target_compile_features(ImagePluginSdk INTERFACE cxx_std_17)

# Minimal plugin used only to validate the exported C ABI. Not built by default.
option(IVP_BUILD_EXAMPLES "Build the example plugin" OFF)
if(IVP_BUILD_EXAMPLES)
    add_subdirectory(examples/minimal_plugin)
endif()

include(GNUInstallDirs)
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(DIRECTORY docs/ DESTINATION ${CMAKE_INSTALL_DATADIR}/ImagePluginSdk)
install(TARGETS ImagePluginSdk EXPORT ImagePluginSdkTargets)
install(EXPORT ImagePluginSdkTargets
    NAMESPACE ImagePluginSdk::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/ImagePluginSdk)
