cmake_minimum_required(VERSION 3.21)
project(KKore VERSION 0.3.1 LANGUAGES CXX)

if(NOT WIN32)
    message(FATAL_ERROR "KKore supports Windows only.")
endif()

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)
include(CTest)

option(KKORE_MENU "Build the ImGui MenuKit API" ON)

if(KKORE_MENU)
    set(KKORE_IMGUI_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui")
    add_library(kkore_imgui STATIC
        ${KKORE_IMGUI_DIR}/imgui.cpp
        ${KKORE_IMGUI_DIR}/imgui_draw.cpp
        ${KKORE_IMGUI_DIR}/imgui_tables.cpp
        ${KKORE_IMGUI_DIR}/imgui_widgets.cpp
        ${KKORE_IMGUI_DIR}/imgui_demo.cpp
        ${KKORE_IMGUI_DIR}/misc/cpp/imgui_stdlib.cpp
        ${KKORE_IMGUI_DIR}/backends/imgui_impl_win32.cpp
        ${KKORE_IMGUI_DIR}/backends/imgui_impl_dx11.cpp)
    target_include_directories(kkore_imgui PUBLIC
        $<BUILD_INTERFACE:${KKORE_IMGUI_DIR}>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/KKore/vendor/imgui>)
    target_compile_definitions(
        kkore_imgui PUBLIC IMGUI_DISABLE_OBSOLETE_FUNCTIONS)
endif()

add_library(KKore STATIC src/Client.cpp)
add_library(KKore::Library ALIAS KKore)

target_compile_features(KKore PUBLIC cxx_std_20)
target_include_directories(KKore
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
target_compile_definitions(KKore PUBLIC
    WIN32_LEAN_AND_MEAN
    NOMINMAX
    UNICODE
    _UNICODE)

if(KKORE_MENU)
    target_sources(KKore PRIVATE src/UI/MenuHost.cpp)
    target_link_libraries(KKore PUBLIC kkore_imgui)
    target_link_libraries(KKore PUBLIC d3d11 dxgi)
    target_compile_definitions(KKore PUBLIC KKORE_MENU=1)
endif()

if(MSVC)
    target_compile_options(KKore PRIVATE /W4 /permissive- /utf-8 /MP)
endif()

if(BUILD_TESTING)
    add_executable(KKoreTests tests/KKoreTests.cpp)
    target_link_libraries(KKoreTests PRIVATE KKore::Library)
    if(MSVC)
        target_compile_options(KKoreTests PRIVATE /W4 /permissive- /utf-8)
    endif()
    add_test(NAME KKoreTests COMMAND KKoreTests)
endif()

set(KKORE_EXPORT_TARGETS KKore)
if(KKORE_MENU)
    list(APPEND KKORE_EXPORT_TARGETS kkore_imgui)
endif()

install(TARGETS ${KKORE_EXPORT_TARGETS}
    EXPORT KKoreTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

install(DIRECTORY include/KKore DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
if(KKORE_MENU)
    install(
        DIRECTORY third_party/imgui/
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/KKore/vendor/imgui
        FILES_MATCHING PATTERN "*.h")
    install(
        FILES third_party/imgui/LICENSE.txt
        DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/KKore/licenses)
endif()

# vcpkg and normal installs carry the audited driver scaffold as source. The
# kernel binary itself must be built and signed with the WDK by its owner.
install(DIRECTORY kernel/
    DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/KKore/kernel
    FILES_MATCHING
        PATTERN "build" EXCLUDE
        PATTERN "*.cpp"
        PATTERN "*.hpp"
        PATTERN "*.inf"
        PATTERN "*.md"
        PATTERN "*.vcxproj")

install(DIRECTORY docs/
    DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/KKore/docs)
install(FILES README.md CHANGELOG.md LICENSE
    DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/KKore)

install(EXPORT KKoreTargets
    FILE KKoreTargets.cmake
    NAMESPACE KKore::
    DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/KKore)

write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/KKoreConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion)

configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/KKoreConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/KKoreConfig.cmake"
    INSTALL_DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/KKore)

install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/KKoreConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/KKoreConfigVersion.cmake"
    DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/KKore)
