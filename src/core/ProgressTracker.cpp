#include "ProgressTracker.h"
#include <QDebug>

ProgressTracker::ProgressTracker(QObject* parent)
    : QObject(parent)
{
    m_milestonesReached.insert(0);
}

ProgressTracker::~ProgressTracker()
{
    m_progress.clear();
}

void ProgressTracker::setTotalLessons(int total)
{
    m_totalLessons = total;
}

void ProgressTracker::lessonStarted(const QString& lessonId)
{
    QMutexLocker locker(&m_mutex);

    if (!m_currentLessonId.isEmpty()) {
        lessonPaused(m_currentLessonId);
    }

    m_currentLessonId = lessonId;
    m_lessonTimer.start();
    m_lastAccessTime = QDateTime::currentDateTime();

    if (!m_progress.contains(lessonId)) {
        LessonProgressData data;
        data.startedAt = m_lastAccessTime;
        data.lastAccessedAt = m_lastAccessTime;
        m_progress[lessonId] = data;
    } else {
        m_progress[lessonId].lastAccessedAt = m_lastAccessTime;
    }
}

void ProgressTracker::lessonCompleted(const QString& lessonId)
{
    QMutexLocker locker(&m_mutex);

    if (m_progress.contains(lessonId) && !m_progress[lessonId].completed) {
        m_progress[lessonId].completed = true;
        m_progress[lessonId].completedAt = QDateTime::currentDateTime();
        m_completedLessons++;

        if (lessonId == m_currentLessonId) {
            m_progress[lessonId].timeSpentMs += m_lessonTimer.elapsed();
            m_lessonTimer.invalidate();
            m_currentLessonId.clear();
        }

        emit lessonCompletedSignal(lessonId);

        float progress = getOverallProgress();
        emit progressUpdated(progress);
        checkMilestones();
    }
}

void ProgressTracker::lessonPaused(const QString& lessonId)
{
    if (lessonId == m_currentLessonId && m_lessonTimer.isValid()) {
        m_progress[lessonId].timeSpentMs += m_lessonTimer.elapsed();
        m_lessonTimer.invalidate();
    }
}

void ProgressTracker::updatePosition(const QString& lessonId, int position)
{
    if (m_progress.contains(lessonId)) {
        m_progress[lessonId].lastPosition = position;
        m_progress[lessonId].lastAccessedAt = QDateTime::currentDateTime();
    }
}

void ProgressTracker::updateVideoPosition(const QString& lessonId, int position)
{
    if (m_progress.contains(lessonId)) {
        m_progress[lessonId].videoPosition = position;
        m_progress[lessonId].lastAccessedAt = QDateTime::currentDateTime();
    }
}

float ProgressTracker::getOverallProgress() const
{
    if (m_totalLessons == 0) return 0.0f;
    return (static_cast<float>(m_completedLessons) / m_totalLessons) * 100.0f;
}

int ProgressTracker::getCompletedLessons() const
{
    return m_completedLessons;
}

qint64 ProgressTracker::getTotalTimeSpent() const
{
    qint64 total = 0;
    for (const auto& data : m_progress) {
        total += data.timeSpentMs;
    }
    return total / 1000; // Return in seconds
}

qint64 ProgressTracker::getCurrentLessonTimeSpent() const
{
    if (m_currentLessonId.isEmpty() || !m_progress.contains(m_currentLessonId)) {
        return 0;
    }

    qint64 timeSpent = m_progress[m_currentLessonId].timeSpentMs;
    if (m_lessonTimer.isValid()) {
        timeSpent += m_lessonTimer.elapsed();
    }
    return timeSpent / 1000; // Return in seconds
}

bool ProgressTracker::isLessonCompleted(const QString& lessonId) const
{
    return m_progress.contains(lessonId) && m_progress[lessonId].completed;
}

int ProgressTracker::getLastPosition(const QString& lessonId) const
{
    return m_progress.contains(lessonId) ? m_progress[lessonId].lastPosition : 0;
}

int ProgressTracker::getVideoPosition(const QString& lessonId) const
{
    return m_progress.contains(lessonId) ? m_progress[lessonId].videoPosition : 0;
}

void ProgressTracker::checkMilestones()
{
    int progressPercent = static_cast<int>(getOverallProgress());
    int milestone = (progressPercent / 10) * 10;

    if (milestone > 0 && !m_milestonesReached.contains(milestone)) {
        m_milestonesReached.insert(milestone);
        emit milestoneReached(milestone);
    }
}
