#ifndef CURRICULUMREPOSITORY_H
#define CURRICULUMREPOSITORY_H

#include <QObject>
#include <QVector>
#include <functional>
#include "models/curriculum/Program.h"
#include "models/curriculum/Course.h"
#include "models/curriculum/Lesson.h"

class CurriculumRepository : public QObject
{
    Q_OBJECT

public:
    static CurriculumRepository& instance();

    // Program operations
    QVector<Program> getAllPrograms();
    Program getProgramById(int programId);
    Program getProgramBySlug(const QString& slug);
    void loadAllProgramsAsync(std::function<void(const QVector<Program>&)> callback);

    // Course operations
    QVector<Course> getCoursesByProgram(int programId);
    Course getCourseById(int courseId);
    Course getCourseBySlug(const QString& slug);
    void loadCoursesByProgramAsync(int programId, std::function<void(const QVector<Course>&)> callback);

    // Lesson operations
    QVector<Lesson> getLessonsByCourse(int courseId);
    Lesson getLessonById(int lessonId);
    Lesson getLessonBySlug(int courseId, const QString& slug);
    void loadLessonByIdAsync(int lessonId, std::function<void(const Lesson&)> callback);
    void loadLessonsByCourseAsync(int courseId, std::function<void(const QVector<Lesson>&)> callback);

    // Content block operations
    QVector<ContentBlock> getContentBlocksByLesson(int lessonId);
    void loadContentBlocksAsync(int lessonId, std::function<void(const QVector<ContentBlock>&)> callback);

private:
    explicit CurriculumRepository(QObject* parent = nullptr);
    ~CurriculumRepository();

    QVector<Program> m_programCache;
    QMap<int, QVector<Course>> m_courseCache;
    QMap<int, Lesson> m_lessonCache;
    bool m_cacheEnabled = true;
};

#endif // CURRICULUMREPOSITORY_H
