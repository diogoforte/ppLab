cmake_minimum_required(VERSION 3.21)

project(ParkOut VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

option(PARKOUT_BUILD_TESTS "Build the unit tests" ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Gui Qml Quick Concurrent)
if(PARKOUT_BUILD_TESTS)
    find_package(Qt6 6.5 REQUIRED COMPONENTS Test)
endif()

qt_standard_project_setup(REQUIRES 6.5)

# ---------------------------------------------------------------------------
# parkout_core : pure C++17 game core (no Qt). Reused by the app and the tests.
# ---------------------------------------------------------------------------
add_library(parkout_core STATIC
    src/core/Types.cpp
    src/core/GameState.cpp
    src/core/Rules.cpp
    src/core/Level.cpp
    src/core/Solver.cpp
    src/core/LevelGenerator.cpp
)
target_include_directories(parkout_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
set_target_properties(parkout_core PROPERTIES AUTOMOC OFF)

# ---------------------------------------------------------------------------
# parkout_app : Qt service/controller layer (Core + Concurrent only, no UI).
# Kept separate so the logic can be unit tested without a running GUI.
# ---------------------------------------------------------------------------
add_library(parkout_app STATIC
    src/app/Persistence.cpp
    src/app/BusModel.cpp
    src/app/LevelManager.cpp
    src/app/GameController.cpp
)
target_link_libraries(parkout_app PUBLIC parkout_core Qt6::Core Qt6::Concurrent)
target_include_directories(parkout_app PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)

# ---------------------------------------------------------------------------
# appParkOut : the QML application.
# ---------------------------------------------------------------------------
qt_add_executable(appParkOut src/main.cpp)
target_link_libraries(appParkOut PRIVATE parkout_app Qt6::Quick Qt6::Qml Qt6::Gui)

# Theme.qml is a QML singleton.
set_source_files_properties(src/qml/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(appParkOut
    URI ParkOut
    VERSION 1.0
    QML_FILES
        src/qml/Main.qml
        src/qml/Theme.qml
        src/qml/LevelSelectPage.qml
        src/qml/GamePage.qml
        src/qml/BoardView.qml
        src/qml/BusItem.qml
        src/qml/PlatformsView.qml
        src/qml/QueueView.qml
        src/qml/ControlsBar.qml
        src/qml/OptionsToggles.qml
        src/qml/ResultOverlay.qml
        src/qml/AnalysisPanel.qml
)

# Levels + icons live under a classic resource prefix so LevelManager can find
# them with QDirIterator(":/levels").
file(GLOB PARKOUT_LEVEL_FILES "${CMAKE_CURRENT_SOURCE_DIR}/levels/*.json")
qt_add_resources(appParkOut "parkout_assets"
    PREFIX "/"
    BASE "${CMAKE_CURRENT_SOURCE_DIR}"
    FILES
        ${PARKOUT_LEVEL_FILES}
        ${CMAKE_CURRENT_SOURCE_DIR}/icons/appicon.svg
)

set_target_properties(appParkOut PROPERTIES
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
)

# ---- Android packaging ----------------------------------------------------
if(ANDROID)
    set_target_properties(appParkOut PROPERTIES
        QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android"
        QT_ANDROID_TARGET_SDK_VERSION 34
        QT_ANDROID_MIN_SDK_VERSION 28
    )
endif()

# ---- iOS packaging (build on macOS with Xcode + "Qt for iOS") -------------
if(APPLE AND CMAKE_SYSTEM_NAME STREQUAL "iOS")
    set_target_properties(appParkOut PROPERTIES
        XCODE_ATTRIBUTE_PRODUCT_BUNDLE_IDENTIFIER "org.pplab.parkout"
        XCODE_ATTRIBUTE_TARGETED_DEVICE_FAMILY "1,2"      # 1 = iPhone, 2 = iPad
        XCODE_ATTRIBUTE_IPHONEOS_DEPLOYMENT_TARGET "15.0"
        # For a real device, set your Apple developer team id (free account works):
        #   -DQT_IOS_TEAM_ID=XXXXXXXXXX  or set it here:
        # XCODE_ATTRIBUTE_DEVELOPMENT_TEAM "XXXXXXXXXX"
    )
endif()

if(PARKOUT_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

install(TARGETS appParkOut
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION bin
)
