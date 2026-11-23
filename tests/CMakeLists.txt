# ---------------------------------------------------------------------------
# Tests unitaires et d'integration (Qt5::Test + CTest)
# Chaque fichier tst_*.cpp dans ce dossier devient automatiquement un test.
# ---------------------------------------------------------------------------
file(GLOB TEST_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/tst_*.cpp)

foreach(TEST_SOURCE ${TEST_SOURCES})
    get_filename_component(TEST_NAME ${TEST_SOURCE} NAME_WE)
    add_executable(${TEST_NAME} ${TEST_SOURCE})
    target_link_libraries(${TEST_NAME} PRIVATE cashflood_core Qt5::Test Qt5::Sql)
    add_test(NAME ${TEST_NAME} COMMAND ${TEST_NAME})
endforeach()
