#ifndef PROGRESSSERVICE_H
#define PROGRESSSERVICE_H

#include <QObject>
#include <QMap>
#include "models/learning/LessonProgress.h"
#include "models/learning/LearningEvent.h"

struct StudentProgress {
    int studentId;
    int totalLessons = 0;
    int completedLessons = 0;
    int inProgressLessons = 0;
    int totalTimeSpentSeconds = 0;
    float overallProgress = 0.0f;
    QMap<int, float> courseProgress; // courseId -> progress percentage
    QDateTime lastActivity;
};

class ProgressService : public QObject
{
    Q_OBJECT

public:
    static ProgressService& instance();

    // Progress tracking
    void trackLessonStart(int studentId, int courseEnrollmentId, int lessonId);
    void trackLessonProgress(int studentId, int lessonId, int timeSpentSeconds, int position = 0);
    void trackLessonComplete(int studentId, int lessonId);
    void trackVideoProgress(int studentId, int lessonId, int position, bool isPlaying);

    // Progress retrieval
    StudentProgress getStudentProgress(int studentId);
    float getLessonProgress(int studentId, int lessonId);
    QVector<LessonProgress> getPendingLessons(int studentId, int courseId);

    // Analytics
    QMap<QString, int> getActivitySummary(int studentId, int days = 7);
    int getStreakDays(int studentId);
    QDateTime getEstimatedCompletionDate(int studentId, int courseId);

    // Sync
    void syncProgress(int studentId);
    void saveLocalProgress();

signals:
    void progressUpdated(int studentId, float overallProgress);
    void milestoneReached(int studentId, int milestone);
    void lessonCompleted(int studentId, int lessonId);
    void syncCompleted(bool success);

private:
    explicit ProgressService(QObject* parent = nullptr);

    void checkMilestones(int studentId, float newProgress);
    void logEvent(int studentId, const QString& eventType, const QJsonObject& metadata);

    QMap<int, StudentProgress> m_progressCache;
    QMap<int, QMap<int, LessonProgress>> m_lessonProgressCache; // studentId -> (lessonId -> progress)
    bool m_autoSync = true;
    QTimer* m_syncTimer = nullptr;

    static constexpr int AUTO_SYNC_INTERVAL = 300000; // 5 minutes
};

#endif // PROGRESSSERVICE_H
