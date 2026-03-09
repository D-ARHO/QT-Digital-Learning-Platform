#ifndef PROGRESSTRACKER_H
#define PROGRESSTRACKER_H

#include <QObject>
#include <QMap>
#include <QElapsedTimer>
#include <QMutex>
#include <QDateTime>
#include <QSet>

struct LessonProgressData {
    bool completed = false;
    qint64 timeSpentMs = 0;
    QDateTime startedAt;
    QDateTime completedAt;
    QDateTime lastAccessedAt;
    int lastPosition = 0;
    int videoPosition = 0;
};

class ProgressTracker : public QObject
{
    Q_OBJECT

public:
    explicit ProgressTracker(QObject* parent = nullptr);
    ~ProgressTracker();

    void setTotalLessons(int total);
    void lessonStarted(const QString& lessonId);
    void lessonCompleted(const QString& lessonId);
    void lessonPaused(const QString& lessonId);
    void updatePosition(const QString& lessonId, int position);
    void updateVideoPosition(const QString& lessonId, int position);

    float getOverallProgress() const;
    int getCompletedLessons() const;
    int getTotalLessons() const { return m_totalLessons; }
    qint64 getTotalTimeSpent() const;
    qint64 getCurrentLessonTimeSpent() const;
    bool isLessonCompleted(const QString& lessonId) const;
    QDateTime getLastAccessTime() const { return m_lastAccessTime; }
    int getLastPosition(const QString& lessonId) const;
    int getVideoPosition(const QString& lessonId) const;

    QMap<QString, LessonProgressData> getAllProgress() const { return m_progress; }

signals:
    void progressUpdated(float progress);
    void lessonCompletedSignal(const QString& lessonId);
    void milestoneReached(int percentage);

private:
    void checkMilestones();

    QMap<QString, LessonProgressData> m_progress;
    mutable QMutex m_mutex;
    QString m_currentLessonId;
    QElapsedTimer m_lessonTimer;
    int m_totalLessons = 0;
    int m_completedLessons = 0;
    QDateTime m_lastAccessTime;
    QSet<int> m_milestonesReached;
};

#endif // PROGRESSTRACKER_H
