#include "CourseLoader.h"
#include "repositories/CurriculumRepository.h"
#include "repositories/LearningRepository.h"
#include <QDebug>
#include <QMutableVectorIterator>
#include <QAtomicInt>

CourseLoader::CourseLoader(QObject* parent)
    : QObject(parent)
{
}

void CourseLoader::loadAll(std::function<void(const QVector<Program>&)> callback)
{
    CurriculumRepository::instance().loadAllProgramsAsync([this, callback](const QVector<Program>& programs) {
        QVector<Program> fullPrograms = programs;
        int totalPrograms = programs.size();
        QAtomicInt loadedPrograms = 0;
        QAtomicInt coursesLoaded = 0;

        if (totalPrograms == 0) {
            if (callback) callback(fullPrograms);
            emit loadCompleted();
            return;
        }

        for (int i = 0; i < programs.size(); ++i) {
            int programId = programs[i].id;

            CurriculumRepository::instance().loadCoursesByProgramAsync(programId,
                                                                       [this, i, &fullPrograms, &loadedPrograms, &coursesLoaded, totalPrograms, callback](const QVector<Course>& courses) {
                                                                           // Modify the program at index i
                                                                           if (i < fullPrograms.size()) {
                                                                               fullPrograms[i].courses = courses;

                                                                               if (courses.isEmpty()) {
                                                                                   coursesLoaded++;
                                                                               } else {
                                                                                   for (const auto& course : courses) {
                                                                                       // Load lessons for each course
                                                                                       CurriculumRepository::instance().loadLessonsByCourseAsync(course.id,
                                                                                                                                                 [this, course, i, &fullPrograms, &coursesLoaded, &loadedPrograms, totalPrograms, callback](const QVector<Lesson>& lessons) {
                                                                                                                                                     // Find the course in the program and add lessons
                                                                                                                                                     for (auto& progCourse : fullPrograms[i].courses) {
                                                                                                                                                         if (progCourse.id == course.id) {
                                                                                                                                                             progCourse.lessons = lessons;

                                                                                                                                                             // Cache lessons
                                                                                                                                                             for (const auto& lesson : lessons) {
                                                                                                                                                                 cacheLesson(lesson);
                                                                                                                                                             }
                                                                                                                                                             break;
                                                                                                                                                         }
                                                                                                                                                     }

                                                                                                                                                     coursesLoaded++;

                                                                                                                                                     // Check if all courses for this program are loaded
                                                                                                                                                     if (coursesLoaded == fullPrograms[i].courses.size()) {
                                                                                                                                                         loadedPrograms++;
                                                                                                                                                         emit loadProgressChanged((loadedPrograms * 100) / totalPrograms);

                                                                                                                                                         if (loadedPrograms == totalPrograms) {
                                                                                                                                                             updateTotalLessons();
                                                                                                                                                             if (callback) callback(fullPrograms);
                                                                                                                                                             emit loadCompleted();
                                                                                                                                                         }
                                                                                                                                                     }
                                                                                                                                                 }
                                                                                                                                                 );
                                                                                   }
                                                                               }
                                                                           }
                                                                       }
                                                                       );
        }
    });
}

void CourseLoader::loadProgram(int programId, std::function<void(const Program&)> callback)
{
    if (m_cacheEnabled && m_programCache.contains(programId)) {
        if (callback) callback(m_programCache[programId]);
        return;
    }

    Program program = CurriculumRepository::instance().getProgramById(programId);
    if (program.isValid()) {
        auto courses = CurriculumRepository::instance().getCoursesByProgram(programId);
        program.courses = courses;

        for (auto& course : program.courses) {
            course.lessons = CurriculumRepository::instance().getLessonsByCourse(course.id);

            // Cache lessons
            for (const auto& lesson : course.lessons) {
                cacheLesson(lesson);
            }
        }

        if (m_cacheEnabled) {
            m_programCache[programId] = program;
        }

        updateTotalLessons();

        if (callback) callback(program);
    } else if (callback) {
        callback(Program());
    }
}

void CourseLoader::loadCourse(int courseId, std::function<void(const Course&)> callback)
{
    if (m_cacheEnabled && m_courseCache.contains(courseId)) {
        if (callback) callback(m_courseCache[courseId]);
        return;
    }

    Course course = CurriculumRepository::instance().getCourseById(courseId);
    if (course.isValid()) {
        course.lessons = CurriculumRepository::instance().getLessonsByCourse(courseId);

        // Cache lessons
        for (const auto& lesson : course.lessons) {
            cacheLesson(lesson);
        }

        if (m_cacheEnabled) {
            m_courseCache[courseId] = course;
        }

        if (callback) callback(course);
    } else if (callback) {
        callback(Course());
    }
}

void CourseLoader::loadLesson(int lessonId, std::function<void(const Lesson&)> callback)
{
    if (m_cacheEnabled && m_lessonCache.contains(lessonId)) {
        if (callback) callback(m_lessonCache[lessonId]);
        return;
    }

    Lesson lesson = CurriculumRepository::instance().getLessonById(lessonId);
    if (lesson.isValid()) {
        cacheLesson(lesson);
        if (callback) callback(lesson);
    } else if (callback) {
        callback(Lesson());
    }
}

void CourseLoader::loadLesson(const QString& lessonId, std::function<void(const Lesson&)> callback)
{
    bool ok;
    int id = lessonId.toInt(&ok);
    if (ok) {
        loadLesson(id, callback);
    } else if (m_lessonIdMap.contains(lessonId)) {
        loadLesson(m_lessonIdMap[lessonId], callback);
    } else {
        if (callback) callback(Lesson());
    }
}

QString CourseLoader::getNextLesson(const QString& currentLessonId)
{
    bool ok;
    int id = currentLessonId.toInt(&ok);
    if (!ok || !m_lessonCache.contains(id)) {
        return QString();
    }

    Lesson current = m_lessonCache[id];

    // Find course
    for (const auto& course : m_courseCache) {
        if (course.id == current.courseId) {
            // Find current lesson index
            for (int i = 0; i < course.lessons.size(); ++i) {
                if (course.lessons[i].id == id) {
                    if (i + 1 < course.lessons.size()) {
                        return QString::number(course.lessons[i + 1].id);
                    }
                    break;
                }
            }
            break;
        }
    }

    return QString();
}

QString CourseLoader::getPreviousLesson(const QString& currentLessonId)
{
    bool ok;
    int id = currentLessonId.toInt(&ok);
    if (!ok || !m_lessonCache.contains(id)) {
        return QString();
    }

    Lesson current = m_lessonCache[id];

    // Find course
    for (const auto& course : m_courseCache) {
        if (course.id == current.courseId) {
            // Find current lesson index
            for (int i = 0; i < course.lessons.size(); ++i) {
                if (course.lessons[i].id == id) {
                    if (i - 1 >= 0) {
                        return QString::number(course.lessons[i - 1].id);
                    }
                    break;
                }
            }
            break;
        }
    }

    return QString();
}

float CourseLoader::getCourseProgress(int studentId, int courseId)
{
    auto progress = LearningRepository::instance().getCourseProgress(studentId, courseId);

    if (m_courseCache.contains(courseId)) {
        int totalLessons = m_courseCache[courseId].lessons.size();
        if (totalLessons == 0) return 0.0f;

        int completed = 0;
        for (const auto& prog : progress) {
            if (prog.status == "completed") completed++;
        }

        return (static_cast<float>(completed) / totalLessons) * 100.0f;
    }

    return 0.0f;
}

bool CourseLoader::arePrerequisitesMet(int studentId, int lessonId)
{
    if (!m_lessonCache.contains(lessonId)) {
        return false;
    }

    Lesson lesson = m_lessonCache[lessonId];
    if (lesson.prerequisiteId == 0) {
        return true; // No prerequisite
    }

    auto progress = LearningRepository::instance().getLessonProgress(studentId, lesson.prerequisiteId);
    return progress.status == "completed";
}

void CourseLoader::updateTotalLessons()
{
    m_totalLessons = 0;
    for (const auto& course : m_courseCache) {
        m_totalLessons += course.lessons.size();
    }
}

void CourseLoader::cacheLesson(const Lesson& lesson)
{
    m_lessonCache[lesson.id] = lesson;
    m_lessonIdMap[lesson.slug] = lesson.id;
    m_lessonIdMap[QString::number(lesson.id)] = lesson.id;
}
