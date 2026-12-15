cmake_minimum_required(VERSION 3.16)

project(supermarket
    VERSION 2.0.0
    DESCRIPTION "Supermarket management system: core library, command line front end, Qt Widgets GUI"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

option(SUPERMARKET_BUILD_GUI "Build the Qt 6 Widgets GUI" ON)
option(SUPERMARKET_BUILD_TESTS "Build the test suite" ON)

set(SUPERMARKET_WARNINGS
    $<$<CXX_COMPILER_ID:GNU,Clang,AppleClang>:-Wall;-Wextra;-Wpedantic>)

# ---------------------------------------------------------------- core library
# No console input or output lives in here, and nothing in it depends on Qt.
add_library(supermarket_core STATIC
    src/Date.cpp
    src/Json.cpp
    src/LegacyImport.cpp
    src/Persistence.cpp
    src/Status.cpp
    src/Store.cpp)

target_include_directories(supermarket_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_options(supermarket_core PRIVATE ${SUPERMARKET_WARNINGS})

# ------------------------------------------------------------ command line app
add_executable(supermarket-cli apps/cli/main.cpp)
target_link_libraries(supermarket-cli PRIVATE supermarket_core)
target_compile_options(supermarket-cli PRIVATE ${SUPERMARKET_WARNINGS})

# ------------------------------------------------------------------- Qt 6 GUI
if(SUPERMARKET_BUILD_GUI)
    find_package(Qt6 6.2 COMPONENTS Widgets QUIET)
    if(Qt6_FOUND)
        set(CMAKE_AUTOMOC ON)
        set(CMAKE_AUTORCC ON)
        add_executable(supermarket-gui
            apps/gui/main.cpp
            apps/gui/MainWindow.cpp
            apps/gui/MainWindow.h
            apps/gui/LoginPage.cpp
            apps/gui/LoginPage.h
            apps/gui/AdminPages.cpp
            apps/gui/AdminPages.h
            apps/gui/ShopPages.cpp
            apps/gui/ShopPages.h
            apps/gui/Theme.cpp
            apps/gui/Theme.h
            apps/gui/Session.h)
        target_link_libraries(supermarket-gui PRIVATE supermarket_core Qt6::Widgets)
        target_include_directories(supermarket-gui PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/apps/gui)
        target_compile_options(supermarket-gui PRIVATE ${SUPERMARKET_WARNINGS})
        if(WIN32)
            # No console window behind the GUI on Windows.
            set_target_properties(supermarket-gui PROPERTIES WIN32_EXECUTABLE TRUE)
        endif()
    else()
        message(STATUS "Qt 6 Widgets not found: skipping supermarket-gui. "
                       "Install Qt 6 and set CMAKE_PREFIX_PATH, or configure with "
                       "-DSUPERMARKET_BUILD_GUI=OFF.")
    endif()
endif()

# ----------------------------------------------------------------------- tests
if(SUPERMARKET_BUILD_TESTS)
    enable_testing()

    add_executable(test_store tests/test_store.cpp)
    target_link_libraries(test_store PRIVATE supermarket_core)
    target_include_directories(test_store PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/tests)
    add_test(NAME store.rules COMMAND test_store)

    add_executable(test_json tests/test_json.cpp)
    target_link_libraries(test_json PRIVATE supermarket_core)
    target_include_directories(test_json PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/tests)
    add_test(NAME json.format COMMAND test_json)

    add_executable(test_persistence tests/test_persistence.cpp)
    target_link_libraries(test_persistence PRIVATE supermarket_core)
    target_include_directories(test_persistence PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/tests)
    add_test(NAME persistence.round-trip COMMAND test_persistence)

    add_executable(test_legacy tests/test_legacy.cpp)
    target_link_libraries(test_legacy PRIVATE supermarket_core)
    target_include_directories(test_legacy PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/tests)
    target_compile_definitions(test_legacy PRIVATE
        SUPERMARKET_LEGACY_FIXTURE="${CMAKE_CURRENT_SOURCE_DIR}/tests/data/legacy")
    add_test(NAME legacy.import COMMAND test_legacy)

    add_executable(test_cli tests/test_cli.cpp)
    target_link_libraries(test_cli PRIVATE supermarket_core)
    target_include_directories(test_cli PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/tests)
    target_compile_definitions(test_cli PRIVATE SUPERMARKET_CLI="$<TARGET_FILE:supermarket-cli>")
    add_dependencies(test_cli supermarket-cli)
    add_test(NAME cli.behaviour COMMAND test_cli)

    set_tests_properties(store.rules json.format persistence.round-trip legacy.import cli.behaviour
        PROPERTIES TIMEOUT 120)
endif()
