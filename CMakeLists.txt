cmake_minimum_required(VERSION 3.21)

project(MatryoshkaV2
    VERSION 0.5.0
    DESCRIPTION "Video library and media center for MKV collections"
    LANGUAGES CXX)

if(WIN32)
    enable_language(RC)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 6.8 REQUIRED COMPONENTS Core Gui Concurrent Network OpenGL Qml Quick QuickControls2 Svg)
qt_standard_project_setup(REQUIRES 6.8)
qt_policy(SET QTP0001 NEW)
# Lets the QML language server in the editor resolve the module's own types.
set(QT_QML_GENERATE_QMLLS_INI ON)

option(MATRYOSHKA_BUILD_TESTS "Build the unit tests" ON)
option(MATRYOSHKA_BUILD_TOOLS "Build developer tools (icon baker)" OFF)

set(MATRYOSHKA_GENERATED_DIR ${CMAKE_BINARY_DIR}/generated)
configure_file(cmake/version.h.in ${MATRYOSHKA_GENERATED_DIR}/version.h @ONLY)

# Regenerated on every build so the About dialog always shows the real build date.
add_custom_target(matryoshka_buildinfo
    COMMAND ${CMAKE_COMMAND}
        -DOUTPUT=${MATRYOSHKA_GENERATED_DIR}/buildinfo.cpp
        -P ${CMAKE_SOURCE_DIR}/cmake/BuildInfo.cmake
    BYPRODUCTS ${MATRYOSHKA_GENERATED_DIR}/buildinfo.cpp
    COMMENT "Updating build date")

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra)
endif()

add_subdirectory(third_party/miniz)
add_subdirectory(src/core)

# ── Application ────────────────────────────────────────────────────────────
# Defined here (not in src/app) so qml/ and resources/ map 1:1 into the QML
# module: qrc:/qt/qml/MatryoshkaV2/qml/..., .../resources/...
qt_add_executable(matryoshkav2 WIN32
    src/app/main.cpp
)

set_source_files_properties(qml/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(matryoshkav2
    URI MatryoshkaV2
    VERSION 1.0
    SOURCES
        src/app/qmlforeign.h
        src/app/buildinfo.h src/app/buildinfo.cpp
        src/app/windowhelper.h src/app/windowhelper.cpp
        src/app/mediakeyfilter.h src/app/mediakeyfilter.cpp
        src/app/pointerhider.h src/app/pointerhider.cpp
        src/app/foldersmodel.h src/app/foldersmodel.cpp src/app/folderswake.cpp
        src/app/librarymodel.h src/app/librarymodel.cpp src/app/librarydetails.cpp src/app/libraryshows.cpp src/app/libraryremap.cpp
        src/app/libraryfilterproxy.h src/app/libraryfilterproxy.cpp
        src/app/seriesmodel.h src/app/seriesmodel.cpp
        src/app/seriesfilterproxy.h src/app/seriesfilterproxy.cpp
        src/app/scancontroller.h src/app/scancontroller.cpp
        src/app/mediainfostatus.h src/app/mediainfostatus.cpp
        src/app/playercontroller.h src/app/playercontroller.cpp src/app/playerresume.cpp
        src/app/mpvitem.h src/app/mpvitem_p.h src/app/mpvitem.cpp src/app/mpvitem_events.cpp
        src/app/playerwindow.h
        src/app/displaykeepawake.h src/app/displaykeepawake.cpp
        src/app/applog.h src/app/applog.cpp
        src/app/tmdbcontroller.h src/app/tmdbcontroller.cpp
        src/app/backuprestorecontroller.h src/app/backuprestorecontroller.cpp
        src/app/wakecontroller.h src/app/wakecontroller.cpp
    QML_FILES
        qml/Main.qml
        qml/Theme.qml
        qml/TopBar.qml
        qml/LibraryView.qml
        qml/MediaCenterView.qml
        qml/FoldersPanel.qml
        qml/FolderRow.qml
        qml/SettingsDialog.qml
        qml/RenameVolumeDialog.qml
        qml/WakeDialog.qml
        qml/LibraryToolbar.qml
        qml/ScanProgressBar.qml
        qml/LibraryTable.qml
        qml/LibraryRow.qml
        qml/DetailsPane.qml
        qml/DetailsHeader.qml
        qml/LibraryStatsCard.qml
        qml/ScanSettingsPage.qml
        qml/PlayerSettingsPage.qml
        qml/AudioVideoSettingsPage.qml
        qml/MovieCard.qml
        qml/AlphabetStrip.qml
        qml/MediaCenterDetail.qml
        qml/MediaCenterSeriesDetail.qml
        qml/SeriesCard.qml
        qml/LibraryGrid.qml
        qml/LibraryCardList.qml
        qml/LibraryCard.qml
        qml/TmdbProgressLine.qml
        qml/TmdbInfo.qml
        qml/FixMatchDialog.qml
        qml/FixMatchResult.qml
        qml/TmdbSettingsPage.qml
        qml/TmdbAttribution.qml
        qml/AboutDialog.qml
        qml/RemoteKeysPage.qml
        qml/BackupDialog.qml
        qml/RestoreDialog.qml
        qml/BackupSettingsPage.qml
        qml/PlayerView.qml
        qml/ResumeDialog.qml
        qml/components/ThemedButton.qml
        qml/components/ChipScroller.qml
        qml/components/IconButton.qml
        qml/components/SvgIcon.qml
        qml/components/StatusDot.qml
        qml/components/SectionLabel.qml
        qml/components/ThemedSwitch.qml
        qml/components/ThemedRadio.qml
        qml/components/ThemedSlider.qml
        qml/components/ThemedTextField.qml
        qml/components/ThemedPopup.qml
        qml/components/ConfirmDialog.qml
        qml/components/Toast.qml
        qml/components/SpaceBar.qml
        qml/components/EmptyState.qml
        qml/components/Badge.qml
        qml/components/FilterChip.qml
        qml/components/PosterPlaceholder.qml
        qml/components/PosterImage.qml
        qml/components/ProgressTrack.qml
        qml/components/SegmentedControl.qml
        qml/components/BigChip.qml
        qml/components/BusyRing.qml
    RESOURCES
        resources/fonts/manrope.ttf
        resources/fonts/inter.ttf
        resources/fonts/jetbrainsmono.ttf
        resources/icons/matryoshka.svg
        resources/icons/matryoshka.png
        resources/icons/add.svg
        resources/icons/power.svg
        resources/icons/close.svg
        resources/icons/minimize.svg
        resources/icons/fullscreen.svg
        resources/icons/play.svg
        resources/icons/pause.svg
        resources/icons/stop.svg
        resources/icons/seekback.svg
        resources/icons/seekforward.svg
        resources/icons/volume.svg
        resources/icons/mute.svg
        resources/icons/subtitles.svg
        resources/icons/audio.svg
        resources/icons/windowed.svg
        resources/icons/settings.svg
        resources/icons/info.svg
        resources/icons/library.svg
        resources/icons/mediacenter.svg
        resources/icons/refresh.svg
        resources/icons/edit.svg
        resources/icons/trash.svg
        resources/icons/drive.svg
        resources/icons/usb.svg
        resources/icons/network.svg
        resources/icons/folder.svg
        resources/icons/search.svg
        resources/icons/backup.svg
        resources/icons/link.svg
        resources/icons/cards.svg
        resources/logos/tmdb_short.svg
        resources/logos/tmdb_long.svg
        resources/logos/qt_logo.svg
        resources/logos/claude_logo.png
        resources/logos/crucifythemadness_logo.png
)

# The generated QML type registrations include the headers by file name.
target_include_directories(matryoshkav2 PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src/app)

target_link_libraries(matryoshkav2 PRIVATE
    matryoshka_core
    Qt6::Gui Qt6::OpenGL Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::Svg)

if(WIN32)
    target_sources(matryoshkav2 PRIVATE src/app/playerwindow_win.cpp src/app/displaykeepawake_win.cpp)
    target_compile_definitions(matryoshkav2 PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
else()
    # D-Bus only for the screensaver inhibition while a movie plays.
    find_package(Qt6 REQUIRED COMPONENTS DBus)
    target_sources(matryoshkav2 PRIVATE src/app/playerwindow_other.cpp src/app/displaykeepawake_other.cpp)
    target_link_libraries(matryoshkav2 PRIVATE Qt6::DBus)
endif()

if(WIN32)
    set_target_properties(matryoshkav2 PROPERTIES OUTPUT_NAME MatryoshkaV2)
    configure_file(resources/app.rc.in ${MATRYOSHKA_GENERATED_DIR}/app.rc @ONLY)
    target_sources(matryoshkav2 PRIVATE ${MATRYOSHKA_GENERATED_DIR}/app.rc)
    if(MINGW)
        target_compile_options(matryoshkav2 PRIVATE -Wa,-mbig-obj)
    endif()
endif()

install(TARGETS matryoshkav2 RUNTIME DESTINATION bin)

# Linux package (docker/bundle-linux.sh): Qt's deploy script copies the Qt
# libraries, plugins and QML modules into the install prefix. Windows uses
# windeployqt instead (scripts/deploy-windows.ps1).
if(UNIX AND NOT APPLE)
    qt_generate_deploy_qml_app_script(TARGET matryoshkav2 OUTPUT_SCRIPT matryoshka_deploy_script)
    install(SCRIPT ${matryoshka_deploy_script})
    # The app's own module description, as next to MatryoshkaV2.exe on Windows.
    install(FILES ${CMAKE_BINARY_DIR}/MatryoshkaV2/qmldir ${CMAKE_BINARY_DIR}/MatryoshkaV2/matryoshkav2.qmltypes
            DESTINATION bin/MatryoshkaV2)
endif()

# MediaInfoLib is loaded at run time (MediaInfoReader); keep the shipped DLL
# next to the app and the tests in the build tree.
if(WIN32)
    file(COPY ${CMAKE_SOURCE_DIR}/third_party/mediainfo/windows/MediaInfo.dll
         DESTINATION ${CMAKE_BINARY_DIR})
    # libmpv (integrated player) is loaded at run time as well. It is not in
    # git (scripts/fetch-libmpv.ps1); without it the integrated player is off.
    set(MATRYOSHKA_LIBMPV_DLL ${CMAKE_SOURCE_DIR}/third_party/mpv/windows/libmpv-2.dll)
    if(EXISTS ${MATRYOSHKA_LIBMPV_DLL})
        file(COPY ${MATRYOSHKA_LIBMPV_DLL} DESTINATION ${CMAKE_BINARY_DIR})
    else()
        message(STATUS "libmpv-2.dll not found - run scripts/fetch-libmpv.ps1 for the integrated player")
    endif()
endif()

if(MATRYOSHKA_BUILD_TESTS)
    find_package(Qt6 REQUIRED COMPONENTS Test)
    enable_testing()
    add_subdirectory(tests)
endif()

if(MATRYOSHKA_BUILD_TOOLS)
    add_subdirectory(tools/iconbake)
endif()
