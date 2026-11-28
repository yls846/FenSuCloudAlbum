find_package(Qt6 6.4 REQUIRED COMPONENTS Test)

# 数据库测试
qt_add_executable(tst_database
    tst_database.cpp
    ../src/core/Database/DatabaseManager.cpp
    ../src/core/Database/DatabaseManager.h
    ../src/core/Database/MediaRepository.cpp
    ../src/core/Database/MediaRepository.h
    ../src/core/Database/AlbumRepository.cpp
    ../src/core/Database/AlbumRepository.h
    ../src/core/Media/Media.cpp
    ../src/core/Media/Media.h
)
target_include_directories(tst_database PRIVATE ../src/core ../src)
target_link_libraries(tst_database PRIVATE Qt6::Test Qt6::Core Qt6::Sql)
add_test(NAME tst_database COMMAND tst_database)

# 媒体工具测试
qt_add_executable(tst_media
    tst_media.cpp
    ../src/core/Media/Media.cpp
    ../src/core/Media/Media.h
)
target_include_directories(tst_media PRIVATE ../src/core ../src)
target_link_libraries(tst_media PRIVATE Qt6::Test Qt6::Core Qt6::Gui)
add_test(NAME tst_media COMMAND tst_media)
