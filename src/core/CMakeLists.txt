# Non-GUI logic: no QML here, so everything can be unit tested.
qt_add_library(matryoshka_core STATIC
    appinfo.h appinfo.cpp
    paths.h paths.cpp
    jsonfile.h jsonfile.cpp
    appconfig.h appconfig.cpp
    volumeid.h volumeid.cpp
    volumeregistry.h volumeregistry.cpp
    folderremap.h folderremap.cpp
    wakeonlan.h wakeonlan.cpp
    volumemonitor.h volumemonitor.cpp
    mediafile.h mediafile.cpp
    languages.h languages.cpp
    badgeclassifier.h badgeclassifier.cpp
    titleparser.h titleparser.cpp
    libraryentry.h libraryentry.cpp
    searchquery.h searchquery.cpp
    duplicatedetector.h duplicatedetector.cpp
    seriesgrouper.h seriesgrouper.cpp
    librarystore.h librarystore.cpp
    mediainforeader.h mediainforeader.cpp
    libraryscanner.h libraryscanner.cpp
    playerprofile.h playerprofile.cpp
    mpvipcwatcher.h mpvipcwatcher.cpp
    libmpv.h libmpv.cpp
    resumepolicy.h resumepolicy.cpp
    instancechannel.h instancechannel.cpp
    tmdbcache.h tmdbcache.cpp
    tmdbshowcache.h tmdbshowcache.cpp
    tmdbmatcher.h tmdbmatcher.cpp
    tmdbclient.h tmdbclient.cpp
    tmdbservice.h tmdbservice.cpp tmdbservice_fetch.cpp tmdbservice_tv.cpp
    backuparchive.h backuparchive_p.h backuparchive.cpp backuprestore.cpp
    ${MATRYOSHKA_GENERATED_DIR}/buildinfo.cpp
)

if(WIN32)
    target_sources(matryoshka_core PRIVATE volumeid_win.cpp wakeonlan_win.cpp)
    target_compile_definitions(matryoshka_core PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
    target_link_libraries(matryoshka_core PRIVATE mpr iphlpapi ws2_32)   # WNetGetConnectionW, SendARP
else()
    target_sources(matryoshka_core PRIVATE volumeid_linux.cpp wakeonlan_linux.cpp)
endif()

add_dependencies(matryoshka_core matryoshka_buildinfo)

target_include_directories(matryoshka_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${MATRYOSHKA_GENERATED_DIR}
    ${CMAKE_SOURCE_DIR}/third_party/mpv/include)   # libmpv headers only (loaded at run time)

target_link_libraries(matryoshka_core PUBLIC Qt6::Core Qt6::Concurrent Qt6::Network)
target_link_libraries(matryoshka_core PRIVATE miniz)
