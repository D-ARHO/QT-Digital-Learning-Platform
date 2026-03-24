#include "CourseLoader.h"
#include "repositories/CurriculumRepository.h"
#include "repositories/LearningRepository.h"
#include <QDebug>
#include <QAtomicInt>
#include <memory>

CourseLoader::CourseLoader(QObject* parent)
    : QObject(parent)
{
}

void CourseLoader::loadAll(std::function<void(const QVector<Program>&)> callback)
{
    CurriculumRepository::instance().loadAllProgramsAsync(
        [this, callback](const QVector<Program>& programs) {

            if (programs.isEmpty()) {
                if (callback) callback(programs);
                emit loadCompleted();
                return;
            }

            // ── All shared mutable state lives in a heap-allocated struct ──
            // Each lambda captures a shared_ptr to it, so it stays alive
            // until the last callback fires — no dangling references.
            struct LoadState {
                QVector<Program>  fullPrograms;
                QAtomicInt        loadedCourses{0};   // counts individual course-loads done
                int               totalCourses{0};    // total courses across ALL programs
                std::function<void(const QVector<Program>&)> callback;
            };

            // Count total courses up front so we know when everything is done
            int totalCourses = 0;
            for (const auto& p : programs)
                totalCourses++;   // we'll refine this once we know course counts

            auto state = std::make_shared<LoadState>();
            state->fullPrograms = programs;
            state->callback     = callback;

            // First pass: count how many course-loads we'll fire
            // (one per program, each of which may fire N lesson-loads)
            // We track at the lesson level for accuracy.
            // Use a two-level counter: wait for ALL lesson callbacks.

            // Simpler and correct approach: count total async leaf operations
            // We won't know total lessons until courses load, so use a
            // two-phase shared_ptr approach.

            struct ProgramLoad {
                QVector<Program>& fullPrograms;
                QAtomicInt&       loadedPrograms;
                int               totalPrograms;
                std::function<void(const QVector<Program>&)> callback;
                CourseLoader*     loader;
            };

            struct Phase {
                QVector<Program> fullPrograms;
                QAtomicInt       loadedPrograms{0};
                int              totalPrograms{0};
                std::function<void(const QVector<Program>&)> callback;
                CourseLoader*    loader;
            };

            auto phase = std::make_shared<Phase>();
            phase->fullPrograms   = programs;
            phase->totalPrograms  = programs.size();
            phase->callback       = callback;
            phase->loader         = this;

            for (int i = 0; i < programs.size(); ++i) {
                int programId = programs[i].id;

                CurriculumRepository::instance().loadCoursesByProgramAsync(programId,
                                                                           [this, i, phase](const QVector<Course>& courses) {

                                                                               phase->fullPrograms[i].courses = courses;

                                                                               if (courses.isEmpty()) {
                                                                                   // No courses → this program is done
                                                                                   int done = phase->loadedPrograms.fetchAndAddOrdered(1) + 1;
                                                                                   emit loadProgressChanged((done * 100) / phase->totalPrograms);

                                                                                   if (done == phase->totalPrograms) {
                                                                                       updateTotalLessons();
                                                                                       if (phase->callback)
                                                                                           phase->callback(phase->fullPrograms);
                                                                                       emit loadCompleted();
                                                                                   }
                                                                                   return;
                                                                               }

                                                                               // Track lesson-loads for this program with its own shared counter
                                                                               struct CoursePhase {
                                                                                   QAtomicInt loadedCourses{0};
                                                                                   int        totalCourses{0};
                                                                               };
                                                                               auto cp = std::make_shared<CoursePhase>();
                                                                               cp->totalCourses = courses.size();

                                                                               for (const auto& course : courses) {
                                                                                   int courseId = course.id;

                                                                                   CurriculumRepository::instance().loadLessonsByCourseAsync(courseId,
                                                                                                                                             [this, i, courseId, phase, cp]
                                                                                                                                             (const QVector<Lesson>& lessons) {

                                                                                                                                                 // Find the course slot and store lessons
                                                                                                                                                 for (auto& c : phase->fullPrograms[i].courses) {
                                                                                                                                                     if (c.id == courseId) {
                                                                                                                                                         c.lessons = lessons;
                                                                                                                                                         for (const auto& l : lessons)
                                                                                                                                                             cacheLesson(l);
                                                                                                                                                         break;
                                                                                                                                                     }
                                                                                                                                                 }

                                                                                                                                                 // Check if all courses for this program are done
                                                                                                                                                 int coursesDone =
                                                                                                                                                     cp->loadedCourses.fetchAndAddOrdered(1) + 1;

                                                                                                                                                 if (coursesDone == cp->totalCourses) {
                                                                                                                                                     // This program is fully loaded
                                                                                                                                                     int progDone =
                                                                                                                                                         phase->loadedPrograms.fetchAndAddOrdered(1) + 1;
                                                                                                                                                     emit loadProgressChanged(
                                                                                                                                                         (progDone * 100) / phase->totalPrograms);

                                                                                                                                                     if (progDone == phase->totalPrograms) {
                                                                                                                                                         updateTotalLessons();
                                                                                                                                                         if (phase->callback)
                                                                                                                                                             phase->callback(phase->fullPrograms);
                                                                                                                                                         emit loadCompleted();
                                                                                                                                                     }
                                                                                                                                                 }
                                                                                                                                             });
                                                                               }
                                                                           });
            }
        });
}

void CourseLoader::loadProgram(int programId,
                               std::function<void(const Program&)> callback)
{
    if (m_cacheEnabled && m_programCache.contains(programId)) {
        if (callback) callback(m_programCache[programId]);
        return;
    }

    Program program = CurriculumRepository::instance().getProgramById(programId);
    if (!program.isValid()) {
        if (callback) callback(Program());
        return;
    }

    program.courses = CurriculumRepository::instance().getCoursesByProgram(programId);
    for (auto& course : program.courses) {
        course.lessons = CurriculumRepository::instance().getLessonsByCourse(course.id);
        for (const auto& lesson : course.lessons)
            cacheLesson(lesson);
    }

    if (m_cacheEnabled)
        m_programCache[programId] = program;

    updateTotalLessons();
    if (callback) callback(program);
}

void CourseLoader::loadCourse(int courseId,
                              std::function<void(const Course&)> callback)
{
    if (m_cacheEnabled && m_courseCache.contains(courseId)) {
        if (callback) callback(m_courseCache[courseId]);
        return;
    }

    Course course = CurriculumRepository::instance().getCourseById(courseId);
    if (!course.isValid()) {
        if (callback) callback(Course());
        return;
    }

    course.lessons = CurriculumRepository::instance().getLessonsByCourse(courseId);
    for (const auto& lesson : course.lessons)
        cacheLesson(lesson);

    if (m_cacheEnabled)
        m_courseCache[courseId] = course;

    if (callback) callback(course);
}

void CourseLoader::loadLesson(int lessonId,
                              std::function<void(const Lesson&)> callback)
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

void CourseLoader::loadLesson(const QString& lessonId,
                              std::function<void(const Lesson&)> callback)
{
    bool ok;
    int id = lessonId.toInt(&ok);
    if (ok) {
        loadLesson(id, callback);
    } else if (m_lessonIdMap.contains(lessonId)) {
        loadLesson(m_lessonIdMap[lessonId], callback);
    } else if (callback) {
        callback(Lesson());
    }
}

QString CourseLoader::getNextLesson(const QString& currentLessonId)
{
    bool ok;
    int id = currentLessonId.toInt(&ok);
    if (!ok || !m_lessonCache.contains(id))
        return {};

    const Lesson& current = m_lessonCache[id];

    for (const auto& course : m_courseCache) {
        if (course.id != current.courseId) continue;
        for (int i = 0; i < course.lessons.size(); ++i) {
            if (course.lessons[i].id == id) {
                if (i + 1 < course.lessons.size())
                    return QString::number(course.lessons[i + 1].id);
                break;
            }
        }
        break;
    }
    return {};
}

QString CourseLoader::getPreviousLesson(const QString& currentLessonId)
{
    bool ok;
    int id = currentLessonId.toInt(&ok);
    if (!ok || !m_lessonCache.contains(id))
        return {};

    const Lesson& current = m_lessonCache[id];

    for (const auto& course : m_courseCache) {
        if (course.id != current.courseId) continue;
        for (int i = 0; i < course.lessons.size(); ++i) {
            if (course.lessons[i].id == id) {
                if (i > 0)
                    return QString::number(course.lessons[i - 1].id);
                break;
            }
        }
        break;
    }
    return {};
}

float CourseLoader::getCourseProgress(int studentId, int courseId)
{
    if (!m_courseCache.contains(courseId)) return 0.0f;

    int totalLessons = m_courseCache[courseId].lessons.size();
    if (totalLessons == 0) return 0.0f;

    auto progress = LearningRepository::instance().getCourseProgress(studentId, courseId);
    int completed = 0;
    for (const auto& p : progress)
        if (p.status == "completed") completed++;

    return (static_cast<float>(completed) / totalLessons) * 100.0f;
}

bool CourseLoader::arePrerequisitesMet(int studentId, int lessonId)
{
    if (!m_lessonCache.contains(lessonId)) return false;
    const Lesson& lesson = m_lessonCache[lessonId];
    if (lesson.prerequisiteId == 0) return true;

    auto progress = LearningRepository::instance()
                        .getLessonProgress(studentId, lesson.prerequisiteId);
    return progress.status == "completed";
}

void CourseLoader::updateTotalLessons()
{
    m_totalLessons = 0;
    for (const auto& course : m_courseCache)
        m_totalLessons += course.lessons.size();
}

void CourseLoader::cacheLesson(const Lesson& lesson)
{
    m_lessonCache[lesson.id] = lesson;
    m_lessonIdMap[lesson.slug]                  = lesson.id;
    m_lessonIdMap[QString::number(lesson.id)]   = lesson.id;
}
