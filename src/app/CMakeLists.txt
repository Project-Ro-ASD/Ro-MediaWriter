
include_directories(
    ${CMAKE_SOURCE_DIR}/src/lib
)

set(MEDIAWRITER_SRCS
    appearance.cpp
    crashhandler.cpp
    downloadmanager.cpp
    drivemanager.cpp
    localimage.cpp
    main.cpp
    notifications.cpp
    portalfiledialog.cpp
    releasemanager.cpp
    roasdcatalog.cpp
    roasdverification.cpp
    utilities.cpp
    writepermission.cpp
)

if (UNIX)
    set (MEDIAWRITER_SRCS ${MEDIAWRITER_SRCS} linuxdrivemanager.cpp)
endif()


if (WIN32)
    add_definitions(-DUNICODE)
    set (MEDIAWRITER_SRCS ${MEDIAWRITER_SRCS} windrivemanager.cpp)
endif()

qt6_add_resources(MEDIAWRITER_SRCS roasdkeys.qrc assets.qrc qml.qrc ${CMAKE_SOURCE_DIR}/src/translations/translations.qrc)

if (WIN32)
    qt6_add_resources(MEDIAWRITER_SRCS windowsicon.qrc)
endif()

add_executable(mediawriter ${MEDIAWRITER_SRCS})
set_target_properties(mediawriter PROPERTIES OUTPUT_NAME ro-mediawriter)

if (WIN32)
    # NOTE: QProcess::start() can not start a new process with UAC level
    # requireAdministrator, since it is using CreateProcess. There is one
    # API that can trigger the UAC prompt, ShellExecute or ShellExecuteEx,
    # but process started by them can not be managed by QProcess.
    # There are some workarounds but since the QProcess instance is connected
    # to various slots, it would require a rewrite to apply the workarounds.
    # We simply specify the main app to require administrator privilege in
    # the manifest.
    set_target_properties(mediawriter PROPERTIES WIN32_EXECUTABLE TRUE
        LINK_FLAGS "/MANIFESTUAC:\"level='requireAdministrator' uiAccess='false'\"")
endif()

if (WIN32)
    # HACK: we need to remove -std=c++11 definition for manifest file, otherwise
    # it will complain about undefined option "s" (as first letter from -Std=c++11)
    remove_definitions(-std=c++11)
    set(FILE_NAME "ro-mediawriter.exe")
    set(FILE_DESCRIPTION "Ro-ASD MediaWriter")
    configure_file(data/version.rc.in ${CMAKE_CURRENT_BINARY_DIR}/version.rc @ONLY)
    target_sources(mediawriter PRIVATE data/windows.rc ${CMAKE_CURRENT_BINARY_DIR}/version.rc)
endif()


target_link_libraries(mediawriter
    Qt6::Core
    Qt6::Network
    Qt6::Svg
    Qt6::QuickControls2
    Qt6::Widgets
    isomd5
)

if (UNIX)
    target_link_libraries(mediawriter 
    Qt6::DBus
)
endif()

if (WIN32)
    target_link_libraries(mediawriter dbghelp libwindisk)
endif()



install(TARGETS mediawriter
    DESTINATION ${CMAKE_INSTALL_FULL_BINDIR}
)

if (UNIX)
    install(DIRECTORY data/icons/hicolor/ DESTINATION ${CMAKE_INSTALL_FULL_DATADIR}/icons/hicolor)
    install(FILES data/org.roasd.MediaWriter.desktop DESTINATION ${CMAKE_INSTALL_FULL_DATADIR}/applications)
    install(FILES data/org.roasd.MediaWriter.metainfo.xml DESTINATION ${CMAKE_INSTALL_FULL_DATADIR}/metainfo)
endif()
