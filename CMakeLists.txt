cmake_minimum_required(VERSION 3.20)
project(GaokaoAdvisor VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# ─── Qt 6 dependencies ───────────────────────────────────────
find_package(Qt6 REQUIRED COMPONENTS
    Core
    Gui
    Widgets
    Sql
    Charts
    Network
    PrintSupport
)

# ─── Source files ────────────────────────────────────────────
set(SOURCES
    src/main.cpp

    # App
    src/app/Application.h
    src/app/Application.cpp

    # Models (header-only structs)
    src/models/College.h
    src/models/AdmissionRecord.h
    src/models/ScoreRank.h
    src/models/ProvinceStats.h
    src/models/User.h

    # Database layer
    src/db/Database.h
    src/db/Database.cpp
    src/db/UserDao.h
    src/db/UserDao.cpp
    src/db/CollegeDao.h
    src/db/CollegeDao.cpp
    src/db/AdmissionDao.h
    src/db/AdmissionDao.cpp
    src/db/ScoreRankDao.h
    src/db/ScoreRankDao.cpp
    src/db/FavoriteDao.h
    src/db/FavoriteDao.cpp

    # Services
    src/services/AuthService.h
    src/services/AuthService.cpp
    src/services/CollegeService.h
    src/services/CollegeService.cpp
    src/services/RankConversionService.h
    src/services/RankConversionService.cpp
    src/services/RecommendationService.h
    src/services/RecommendationService.cpp
    src/services/ReportService.h
    src/services/ReportService.cpp

    # Import / Export
    src/import/ExcelImporter.h
    src/import/ExcelImporter.cpp
    src/import/PdfImporter.h
    src/import/PdfImporter.cpp
    src/import/ExcelExporter.h
    src/import/ExcelExporter.cpp
    src/import/WebScraper.h
    src/import/WebScraper.cpp

    # UI
    src/ui/MainWindow.h
    src/ui/MainWindow.cpp
    src/ui/LoginDialog.h
    src/ui/LoginDialog.cpp
    src/ui/SubjectDialog.h
    src/ui/SubjectDialog.cpp
    src/ui/DashboardWidget.h
    src/ui/DashboardWidget.cpp
    src/ui/CollegeQueryWidget.h
    src/ui/CollegeQueryWidget.cpp
    src/ui/ComparisonWidget.h
    src/ui/ComparisonWidget.cpp
    src/ui/RankConverterWidget.h
    src/ui/RankConverterWidget.cpp
    src/ui/RecommendationWidget.h
    src/ui/RecommendationWidget.cpp
    src/ui/DataImportDialog.h
    src/ui/DataImportDialog.cpp
    src/ui/ReportDialog.h
    src/ui/ReportDialog.cpp
    src/ui/UserManagerWidget.h
    src/ui/UserManagerWidget.cpp

    # Utils
    src/utils/Constants.h
    src/utils/HtmlParser.h
    src/utils/HtmlParser.cpp
)

set(RESOURCES
    resources/resources.qrc
)

# ─── Executable ──────────────────────────────────────────────
qt_add_executable(${PROJECT_NAME}
    ${SOURCES}
    ${RESOURCES}
)

target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_SOURCE_DIR}/src
)

target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Sql
    Qt6::Charts
    Qt6::Network
    Qt6::PrintSupport
)

# ─── Platform specific ───────────────────────────────────────
if(WIN32)
    set_target_properties(${PROJECT_NAME} PROPERTIES
        WIN32_EXECUTABLE FALSE
    )
endif()

# ─── Install ─────────────────────────────────────────────────
install(TARGETS ${PROJECT_NAME}
    BUNDLE DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

# ─── Tests (optional) ────────────────────────────────────────
option(BUILD_TESTS "Build unit tests" OFF)
if(BUILD_TESTS)
    enable_testing()
    find_package(Qt6 REQUIRED COMPONENTS Test)
    add_subdirectory(tests)
endif()
