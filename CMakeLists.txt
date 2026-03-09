cmake_minimum_required(VERSION 3.16)

project(Digital-Learning-Platform VERSION 0.1 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets Sql Network Concurrent Multimedia)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Sql Network Concurrent Multimedia)

# For Qt6, also find MultimediaWidgets
if(${QT_VERSION_MAJOR} EQUAL 6)
    find_package(Qt6 REQUIRED COMPONENTS MultimediaWidgets)
endif()

# 1. ADD INCLUDE PATHS
include_directories(
    src
    src/core
    src/models/admissions
    src/models/curriculum
    src/models/learning
    src/repositories
    src/services
    src/ui
    src/widgets
)

set(RESOURCES
    resources/assets.qrc
)

# 2. UPDATE ALL FILE PATHS
set(PROJECT_SOURCES
    src/main.cpp

    # Core
    src/core/DatabaseManager.h      src/core/DatabaseManager.cpp
    src/core/NavigationStack.h     src/core/NavigationStack.cpp
    src/core/ProgressTracker.h     src/core/ProgressTracker.cpp

    # Models
    src/models/admissions/Intake.h      src/models/admissions/Intake.cpp
    src/models/admissions/Enrollment.h  src/models/admissions/Enrollment.cpp
    src/models/curriculum/Program.h     src/models/curriculum/Program.cpp
    src/models/curriculum/Course.h      src/models/curriculum/Course.cpp
    src/models/curriculum/Lesson.h      src/models/curriculum/Lesson.cpp
    src/models/learning/LessonProgress.h src/models/learning/LessonProgress.cpp
    src/models/learning/LearningEvent.h  src/models/learning/LearningEvent.cpp

    # Repositories & Services
    src/repositories/CurriculumRepository.h src/repositories/CurriculumRepository.cpp
    src/repositories/LearningRepository.h   src/repositories/LearningRepository.cpp
    src/services/CourseLoader.h             src/services/CourseLoader.cpp
    src/services/ProgressService.h          src/services/ProgressService.cpp

    # UI & Widgets
    src/ui/MainWindow.h           src/ui/MainWindow.cpp
    src/ui/LessonViewer.h         src/ui/LessonViewer.cpp
    src/ui/CourseTreeWidget.h     src/ui/CourseTreeWidget.cpp
    src/widgets/ProgressBarDelegate.h src/widgets/ProgressBarDelegate.cpp
    src/widgets/LessonItemDelegate.h  src/widgets/LessonItemDelegate.cpp
)

if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)
    qt_add_executable(Digital-Learning-Platform
        MANUAL_FINALIZATION
        ${PROJECT_SOURCES}
        ${RESOURCES}
    )
else()
    if(ANDROID)
        add_library(Digital-Learning-Platform SHARED
            ${PROJECT_SOURCES}
            ${RESOURCES}
        )
    else()
        add_executable(Digital-Learning-Platform
            ${PROJECT_SOURCES}
            ${RESOURCES}
        )
    endif()
endif()

# Link ALL required Qt libraries - conditional for MultimediaWidgets
if(${QT_VERSION_MAJOR} EQUAL 6)
    target_link_libraries(Digital-Learning-Platform PRIVATE
        Qt${QT_VERSION_MAJOR}::Widgets
        Qt${QT_VERSION_MAJOR}::Sql
        Qt${QT_VERSION_MAJOR}::Network
        Qt${QT_VERSION_MAJOR}::Concurrent
        Qt${QT_VERSION_MAJOR}::Multimedia
        Qt6::MultimediaWidgets
    )
else()
    # For Qt5, MultimediaWidgets is part of Multimedia
    target_link_libraries(Digital-Learning-Platform PRIVATE
        Qt${QT_VERSION_MAJOR}::Widgets
        Qt${QT_VERSION_MAJOR}::Sql
        Qt${QT_VERSION_MAJOR}::Network
        Qt${QT_VERSION_MAJOR}::Concurrent
        Qt${QT_VERSION_MAJOR}::Multimedia
    )
endif()

if(${QT_VERSION} VERSION_LESS 6.1.0)
  set(BUNDLE_ID_OPTION MACOSX_BUNDLE_GUI_IDENTIFIER com.example.Digital-Learning-Platform)
endif()

set_target_properties(Digital-Learning-Platform PROPERTIES
    ${BUNDLE_ID_OPTION}
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

include(GNUInstallDirs)
install(TARGETS Digital-Learning-Platform
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(Digital-Learning-Platform)
endif()
