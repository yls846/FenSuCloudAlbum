cmake_minimum_required(VERSION 3.22)
project(FenSuCloudAlbum VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 6.4 REQUIRED COMPONENTS
    Core Gui Quick Qml Network Sql Concurrent Multimedia Svg
)

file(GLOB_RECURSE CORE_SOURCES CONFIGURE_DEPENDS
    src/core/*/*.cpp src/core/*/*.h
)
file(GLOB_RECURSE APP_SOURCES CONFIGURE_DEPENDS
    src/app/*.cpp src/app/*.h
)

if(ANDROID)
    file(GLOB_RECURSE PLATFORM_SOURCES CONFIGURE_DEPENDS
        src/platform/android/*.cpp src/platform/android/*.h
    )
elseif(WIN32)
    file(GLOB_RECURSE PLATFORM_SOURCES CONFIGURE_DEPENDS
        src/platform/windows/*.cpp src/platform/windows/*.h
    )
else()
    file(GLOB_RECURSE PLATFORM_SOURCES CONFIGURE_DEPENDS
        src/platform/linux/*.cpp src/platform/linux/*.h
    )
endif()

qt_add_executable(FenSuAlbumApp
    ${CORE_SOURCES}
    ${APP_SOURCES}
    ${PLATFORM_SOURCES}
)

set_target_properties(FenSuAlbumApp PROPERTIES
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
)

qt_add_qml_module(FenSuAlbumApp
    URI FenSuCloudAlbum
    VERSION 1.0
    QML_FILES
        qml/main.qml
        qml/pages/TabShell.qml
        qml/pages/AlbumsPage.qml
        qml/pages/PhotosPage.qml
        qml/pages/AlbumDetailPage.qml
        qml/pages/SearchPage.qml
        qml/pages/CreatePage.qml
        qml/pages/SettingsPage.qml
        qml/viewer/ViewerPage.qml
        qml/viewer/PinchImage.qml
        qml/editor/EditorPage.qml
        qml/components/AlbumCard.qml
        qml/components/PhotoCard.qml
        qml/components/DateSectionHeader.qml
        qml/components/SelectionTopBar.qml
        qml/components/BottomActionBar.qml
        qml/components/MoreSheet.qml
        qml/components/DateChips.qml
        qml/components/EmptyState.qml
        qml/dialogs/ConfirmDialog.qml
        qml/dialogs/InputDialog.qml
        qml/dialogs/DateChangeDialog.qml
        qml/dialogs/AlbumPickerDialog.qml
        qml/dialogs/MediaInfoSheet.qml
)

qt_add_resources(FenSuAlbumApp "config"
    PREFIX "/"
    FILES resources/qtquickcontrols2.conf
)

target_include_directories(FenSuAlbumApp PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core
    ${CMAKE_CURRENT_SOURCE_DIR}/src/app
    ${CMAKE_CURRENT_SOURCE_DIR}/src/platform
)

target_link_libraries(FenSuAlbumApp PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Quick
    Qt6::Qml
    Qt6::Network
    Qt6::Sql
    Qt6::Concurrent
    Qt6::Multimedia
    Qt6::Svg
)

if(ANDROID)
    set_target_properties(FenSuAlbumApp PROPERTIES
        QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android"
    )
endif()

# Android 平台不构建测试 APK（测试需真机运行，桌面 CI 已覆盖）
if(NOT ANDROID)
    enable_testing()
    add_subdirectory(tests)
endif()

# Android 部署由 apk 目标处理，不需要 install；桌面平台保留
if(NOT ANDROID)
    install(TARGETS FenSuAlbumApp
        RUNTIME DESTINATION bin
    )
endif()
