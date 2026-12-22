cmake_minimum_required(VERSION 3.17)

if(APPLE)
    message(FATAL_ERROR "Ro-ASD MediaWriter is built for Linux and Windows only")
endif()

project(RoMediaWriter)

# Ro-ASD component version: VERSION = release tag vX.Y.Z = RPM Version.
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" RO_ASD_VERSION LIMIT_COUNT 1)
if (NOT RO_ASD_VERSION MATCHES "^([0-9]+)\\.([0-9]+)\\.([0-9]+)$")
    message(FATAL_ERROR "VERSION must be X.Y.Z, got '${RO_ASD_VERSION}'")
endif()
set(MEDIAWRITER_MAJOR_VERSION "${CMAKE_MATCH_1}")
set(MEDIAWRITER_MINOR_VERSION "${CMAKE_MATCH_2}")
# MICRO_VERSION >= 50 means a development version
set(MEDIAWRITER_MICRO_VERSION "${CMAKE_MATCH_3}")
set(MEDIAWRITER_VERSION "${MEDIAWRITER_MAJOR_VERSION}.${MEDIAWRITER_MINOR_VERSION}.${MEDIAWRITER_MICRO_VERSION}")

set(QT_MIN_VERSION "6.10.2")
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)
set(CMAKE_AUTOMOC ON)

if (WIN32)
    cmake_policy(SET CMP0020 NEW) # to use winmain to avoid opening a console window when starting
endif()

include(GNUInstallDirs)
include(FeatureSummary)


if (${MEDIAWRITER_MICRO_VERSION} GREATER_EQUAL 50)
    execute_process(COMMAND git rev-parse --short HEAD OUTPUT_VARIABLE MEDIAWRITER_LAST_COMMIT OUTPUT_STRIP_TRAILING_WHITESPACE)
    add_definitions(-DMEDIAWRITER_VERSION="${MEDIAWRITER_VERSION}-${MEDIAWRITER_LAST_COMMIT}")
else()
    add_definitions(-DMEDIAWRITER_VERSION="${MEDIAWRITER_VERSION}")
endif()

if (UNIX)
    # FIXME: this is not ideal
    add_definitions(-DLIBEXECDIR="${CMAKE_INSTALL_FULL_LIBEXECDIR}/ro-mediawriter")
endif()

find_package(Qt6 ${QT_MIN_VERSION} CONFIG REQUIRED Core DBus Gui Network Svg Qml Quick QuickControls2 Widgets)

add_subdirectory(src)
include(CTest)
if (BUILD_TESTING)
    add_executable(roasdcatalog-test tests/roasdcatalog.cpp src/app/roasdcatalog.cpp)
    target_include_directories(roasdcatalog-test PRIVATE src/app)
    target_link_libraries(roasdcatalog-test PRIVATE Qt6::Core)
    add_test(NAME roasdcatalog COMMAND roasdcatalog-test)
    add_executable(localimage-test tests/localimage.cpp src/app/localimage.cpp)
    target_include_directories(localimage-test PRIVATE src/app)
    target_link_libraries(localimage-test PRIVATE Qt6::Core)
    add_test(NAME localimage COMMAND localimage-test)
    add_executable(appname-test tests/appname.cpp)
    target_link_libraries(appname-test PRIVATE Qt6::Core)
    add_test(NAME appname COMMAND appname-test "${CMAKE_CURRENT_SOURCE_DIR}")
    if (CMAKE_SYSTEM_NAME STREQUAL "Linux")
        qt6_add_resources(ROASD_TEST_KEYS src/app/roasdkeys.qrc)
        add_executable(roasdverification-test tests/roasdverification.cpp src/app/roasdverification.cpp ${ROASD_TEST_KEYS})
        target_include_directories(roasdverification-test PRIVATE src/app src/lib)
        target_link_libraries(roasdverification-test PRIVATE Qt6::Core Qt6::Network)
        add_test(NAME roasdverification COMMAND roasdverification-test "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures")
        add_executable(download-test tests/download.cpp src/app/downloadmanager.cpp src/app/downloadmanager.h src/app/utilities.cpp src/app/utilities.h)
        target_include_directories(download-test PRIVATE src/app)
        target_link_libraries(download-test PRIVATE Qt6::Widgets Qt6::Network Qt6::Qml)
        add_test(NAME download COMMAND download-test)
        set_tests_properties(download PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_FORCE_STDERR_LOGGING=1")
        qt6_add_resources(PAGE_TEST_RESOURCES src/app/qml.qrc src/app/assets.qrc src/translations/translations.qrc)
        add_executable(pagelayout-test tests/pagelayout.cpp ${PAGE_TEST_RESOURCES})
        target_link_libraries(pagelayout-test PRIVATE Qt6::Widgets Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::Svg)
        add_test(NAME pagelayout COMMAND pagelayout-test)
        set_tests_properties(pagelayout PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;QT_FORCE_STDERR_LOGGING=1")
    endif()
endif()

feature_summary(WHAT ALL INCLUDE_QUIET_PACKAGES FATAL_ON_MISSING_REQUIRED_PACKAGES)
