# ---------------------------------------------------------------------------
# Ca$hfl00d - configuration de build (CMake + Qt 5.12.12)
# ---------------------------------------------------------------------------
cmake_minimum_required(VERSION 3.12)
project(Cashflood VERSION 0.1.0 LANGUAGES CXX)

# Standard C++ commun a toute l'equipe (compatible Qt 5.12, MinGW 7.3, GCC et MSVC)
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Force l'encodage UTF-8 sous MSVC pour preserver les caracteres accentues dans QStringLiteral
if(MSVC)
    add_compile_options(/utf-8)
endif()

# Qt genere automatiquement le code moc, ui et qrc
# (qt5_add_resources est utilise pour .qrc afin de supporter le '$' dans le chemin Ca$hfl00d)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)

# Modules Qt utilises par le projet (socle + bonus : Charts, Network, PrintSupport, Multimedia)
find_package(Qt5 5.12 REQUIRED COMPONENTS Core Gui Widgets Sql Test Charts Network PrintSupport Multimedia MultimediaWidgets)

# ---------------------------------------------------------------------------
# Bibliotheque "coeur" : tout ce qui n'a PAS besoin de fenetres
# (modeles, base de donnees, services, modeles Qt). Elle est testable seule.
# Les nouveaux fichiers sont detectes automatiquement : pas besoin de modifier
# ce fichier quand on ajoute une classe (cela evite les conflits Git).
# ---------------------------------------------------------------------------
file(GLOB_RECURSE CORE_FILES CONFIGURE_DEPENDS
    ${CMAKE_SOURCE_DIR}/src/models/*.h   ${CMAKE_SOURCE_DIR}/src/models/*.cpp
    ${CMAKE_SOURCE_DIR}/src/db/*.h       ${CMAKE_SOURCE_DIR}/src/db/*.cpp
    ${CMAKE_SOURCE_DIR}/src/services/*.h ${CMAKE_SOURCE_DIR}/src/services/*.cpp
    ${CMAKE_SOURCE_DIR}/src/qtmodels/*.h ${CMAKE_SOURCE_DIR}/src/qtmodels/*.cpp
    ${CMAKE_SOURCE_DIR}/src/utils/*.h    ${CMAKE_SOURCE_DIR}/src/utils/*.cpp)

qt5_add_resources(CORE_QRC_SOURCES ${CMAKE_SOURCE_DIR}/resources/resources.qrc)

add_library(cashflood_core STATIC
    ${CORE_FILES}
    ${CORE_QRC_SOURCES})

# Les #include se font depuis src/ : #include "models/Account.h"
target_include_directories(cashflood_core PUBLIC ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(cashflood_core PUBLIC Qt5::Core Qt5::Gui Qt5::Sql Qt5::Network)

# ---------------------------------------------------------------------------
# Application : fenetre principale et ecrans (dossier src/views)
# ---------------------------------------------------------------------------
file(GLOB_RECURSE VIEW_FILES CONFIGURE_DEPENDS
    ${CMAKE_SOURCE_DIR}/src/views/*.h
    ${CMAKE_SOURCE_DIR}/src/views/*.cpp
    ${CMAKE_SOURCE_DIR}/src/views/*.ui)

set(APP_ICON_RESOURCE "")
if(WIN32)
    set(APP_ICON_RESOURCE ${CMAKE_SOURCE_DIR}/resources/cashflood.rc)
    set_source_files_properties(${APP_ICON_RESOURCE} PROPERTIES
        OBJECT_DEPENDS ${CMAKE_SOURCE_DIR}/resources/icons/app_icon.ico)
endif()

add_executable(Cashflood ${CMAKE_SOURCE_DIR}/src/main.cpp ${VIEW_FILES} ${APP_ICON_RESOURCE})
target_link_libraries(Cashflood PRIVATE cashflood_core Qt5::Widgets Qt5::Charts Qt5::PrintSupport Qt5::Multimedia Qt5::MultimediaWidgets)

if(WIN32)
    target_link_libraries(Cashflood PRIVATE ole32 mfuuid)
endif()

# Sous Windows : pas de console noire derriere la fenetre
if(WIN32)
    set_target_properties(Cashflood PROPERTIES WIN32_EXECUTABLE ON)
endif()

# ---------------------------------------------------------------------------
# Tests automatiques (ctest) : chaque fichier tests/tst_*.cpp devient un test
# ---------------------------------------------------------------------------
enable_testing()
add_subdirectory(tests)
