cmake_minimum_required(VERSION 3.16)

project(ImagePluginSdk VERSION 1.0.0 LANGUAGES CXX)

# Header-only SDK. Consumers (the ImageViewer host and every image plugin)
# link this interface target so they always compile against the same ABI.
add_library(ImagePluginSdk INTERFACE)
add_library(ImagePluginSdk::ImagePluginSdk ALIAS ImagePluginSdk)

target_include_directories(ImagePluginSdk INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>)

target_compile_features(ImagePluginSdk INTERFACE cxx_std_17)

include(GNUInstallDirs)
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(TARGETS ImagePluginSdk EXPORT ImagePluginSdkTargets)
install(EXPORT ImagePluginSdkTargets
    NAMESPACE ImagePluginSdk::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/ImagePluginSdk)
