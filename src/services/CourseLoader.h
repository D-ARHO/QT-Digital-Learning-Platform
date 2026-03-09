#ifndef COURSELOADER_H
#define COURSELOADER_H

#include <QObject>
#include <QVector>
#include <functional>
#include "models/curriculum/Program.h"
#include "models/curriculum/Course.h"
#include "models/curriculum/Lesson.h"

class CourseLoader : public QObject
{
    Q_OBJECT

public:
    explicit CourseLoader(QObject* parent = nullptr);

    // Load all programs with their courses and lessons
    void loadAll(std::function<void(const QVector<Program>&)> callback);

    // Load specific program
    void loadProgram(int programId, std::function<void(const Program&)> callback);

    // Load course with lessons
    void loadCourse(int courseId, std::function<void(const Course&)> callback);

    // Load single lesson
    void loadLesson(int lessonId, std::function<void(const Lesson&)> callback);
    void loadLesson(const QString& lessonId, std::function<void(const Lesson&)> callback);

    // Get next/previous lesson in course
    QString getNextLesson(const QString& currentLessonId);
    QString getPreviousLesson(const QString& currentLessonId);

    // Get total lessons count across all courses
    int getTotalLessons() const { return m_totalLessons; }

    // Get course progress for student
    float getCourseProgress(int studentId, int courseId);

    // Check prerequisites
    bool arePrerequisitesMet(int studentId, int lessonId);

signals:
    void loadProgressChanged(int percentage);
    void loadCompleted();
    void errorOccurred(const QString& error);

private:
    void updateTotalLessons();
    void cacheLesson(const Lesson& lesson);

    QMap<int, Program> m_programCache;
    QMap<int, Course> m_courseCache;
    QMap<int, Lesson> m_lessonCache;
    QMap<QString, int> m_lessonIdMap; // Maps string ID to int ID
    int m_totalLessons = 0;
    bool m_cacheEnabled = true;
};

#endif // COURSELOADER_H
