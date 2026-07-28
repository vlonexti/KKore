cmake_minimum_required(VERSION 3.21)
project(KKore VERSION 0.2.0 LANGUAGES CXX)

if(NOT WIN32)
    message(FATAL_ERROR "KKore supports Windows only.")
endif()

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)
include(CTest)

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

install(TARGETS KKore
    EXPORT KKoreTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

install(DIRECTORY include/KKore DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

# vcpkg and normal installs carry the audited driver scaffold as source. The
# kernel binary itself must be built and signed with the WDK by its owner.
install(DIRECTORY kernel/
    DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/KKore/kernel
    FILES_MATCHING
        PATTERN "build" EXCLUDE
        PATTERN "*.cpp"
        PATTERN "*.inf"
        PATTERN "*.md"
        PATTERN "*.vcxproj")

install(DIRECTORY docs/
    DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/KKore/docs)
install(FILES README.md CHANGELOG.md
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
