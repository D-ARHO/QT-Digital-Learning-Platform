#ifndef LEARNINGREPOSITORY_H
#define LEARNINGREPOSITORY_H

#include <QObject>
#include <functional>
#include "models/learning/LessonProgress.h"
#include "models/learning/LearningEvent.h"

class LearningRepository : public QObject
{
    Q_OBJECT

public:
    static LearningRepository& instance();

    // Progress operations
    LessonProgress getLessonProgress(int studentId, int lessonId);
    QVector<LessonProgress> getCourseProgress(int studentId, int courseId);
    void updateLessonProgress(const LessonProgress& progress);
    void saveLessonProgressAsync(const LessonProgress& progress, std::function<void(bool)> callback = nullptr);

    // Event logging
    void logEvent(const LearningEvent& event);
    void logEventAsync(const LearningEvent& event, std::function<void(bool)> callback = nullptr);

    // Statistics
    int getCompletedLessonsCount(int studentId, int courseId);
    int getTotalTimeSpent(int studentId, int courseId);
    QVector<LearningEvent> getRecentEvents(int studentId, int limit = 50);

private:
    explicit LearningRepository(QObject* parent = nullptr);
};

#endif // LEARNINGREPOSITORY_H
