#include "ProgressService.h"
#include "repositories/LearningRepository.h"
#include "repositories/CurriculumRepository.h"
#include "core/DatabaseManager.h"
#include <QTimer>
#include <QJsonArray>
#include <QJsonObject>
#include <QDebug>

ProgressService::ProgressService(QObject* parent)
    : QObject(parent)
{
    m_syncTimer = new QTimer(this);
    connect(m_syncTimer, &QTimer::timeout, [this]() {
        QList<int> students = m_progressCache.keys();
        for (int studentId : students) {
            syncProgress(studentId);
        }
    });
    m_syncTimer->start(AUTO_SYNC_INTERVAL);
}

ProgressService& ProgressService::instance()
{
    static ProgressService service;
    return service;
}

void ProgressService::trackLessonStart(int studentId, int courseEnrollmentId, int lessonId)
{
    LessonProgress progress;
    progress.courseEnrollmentId = courseEnrollmentId;
    progress.lessonId = lessonId;
    progress.setStatus(LessonProgress::Status::InProgress);
    progress.startedAt = QDateTime::currentDateTime();
    progress.lastAccessedAt = progress.startedAt;

    // Update cache
    m_lessonProgressCache[studentId][lessonId] = progress;

    // Save asynchronously
    LearningRepository::instance().saveLessonProgressAsync(progress);

    // Log event
    QJsonObject metadata;
    metadata["courseEnrollmentId"] = courseEnrollmentId;
    metadata["timestamp"] = progress.startedAt.toString(Qt::ISODate);
    logEvent(studentId, "lesson_started", metadata);
}

void ProgressService::trackLessonProgress(int studentId, int lessonId, int timeSpentSeconds, int position)
{
    if (!m_lessonProgressCache.contains(studentId) ||
        !m_lessonProgressCache[studentId].contains(lessonId)) {
        return;
    }

    auto& progress = m_lessonProgressCache[studentId][lessonId];
    progress.timeSpentSeconds += timeSpentSeconds;
    progress.lastAccessedAt = QDateTime::currentDateTime();

    // Update progress in database
    LearningRepository::instance().saveLessonProgressAsync(progress);

    // Update student progress
    if (!m_progressCache.contains(studentId)) {
        m_progressCache[studentId] = StudentProgress();
        m_progressCache[studentId].studentId = studentId;
    }

    auto& studentProgress = m_progressCache[studentId];
    studentProgress.totalTimeSpentSeconds += timeSpentSeconds;
    studentProgress.lastActivity = QDateTime::currentDateTime();
}

void ProgressService::trackLessonComplete(int studentId, int lessonId)
{
    if (!m_lessonProgressCache.contains(studentId) ||
        !m_lessonProgressCache[studentId].contains(lessonId)) {
        return;
    }

    auto& progress = m_lessonProgressCache[studentId][lessonId];
    progress.setStatus(LessonProgress::Status::Completed);
    progress.completedAt = QDateTime::currentDateTime();
    progress.lastAccessedAt = progress.completedAt;

    // Update cache
    if (!m_progressCache.contains(studentId)) {
        m_progressCache[studentId] = StudentProgress();
        m_progressCache[studentId].studentId = studentId;
    }

    auto& studentProgress = m_progressCache[studentId];
    studentProgress.completedLessons++;

    // Calculate new overall progress
    if (studentProgress.totalLessons > 0) {
        studentProgress.overallProgress =
            (static_cast<float>(studentProgress.completedLessons) / studentProgress.totalLessons) * 100.0f;
    }

    // Save to database
    LearningRepository::instance().saveLessonProgressAsync(progress);

    // Log event
    QJsonObject metadata;
    metadata["timeSpentSeconds"] = progress.timeSpentSeconds;
    metadata["completedAt"] = progress.completedAt.toString(Qt::ISODate);
    logEvent(studentId, "lesson_completed", metadata);

    emit lessonCompleted(studentId, lessonId);
    emit progressUpdated(studentId, studentProgress.overallProgress);

    // Check for milestones
    checkMilestones(studentId, studentProgress.overallProgress);
}

void ProgressService::trackVideoProgress(int studentId, int lessonId, int position, bool isPlaying)
{
    if (!m_lessonProgressCache.contains(studentId) ||
        !m_lessonProgressCache[studentId].contains(lessonId)) {
        return;
    }

    auto& progress = m_lessonProgressCache[studentId][lessonId];

    // Log video event
    QJsonObject metadata;
    metadata["position"] = position;
    metadata["isPlaying"] = isPlaying;
    metadata["lessonId"] = lessonId;
    logEvent(studentId, isPlaying ? "video_played" : "video_paused", metadata);
}

StudentProgress ProgressService::getStudentProgress(int studentId)
{
    if (m_progressCache.contains(studentId)) {
        return m_progressCache[studentId];
    }

    StudentProgress progress;
    progress.studentId = studentId;

    // Load from database - this would need implementation
    // For now, return empty progress

    m_progressCache[studentId] = progress;
    return progress;
}

float ProgressService::getLessonProgress(int studentId, int lessonId)
{
    if (m_lessonProgressCache.contains(studentId) &&
        m_lessonProgressCache[studentId].contains(lessonId)) {
        const auto& progress = m_lessonProgressCache[studentId][lessonId];
        if (progress.status == "completed") return 100.0f;
        if (progress.status == "in_progress") {
            // Calculate based on estimated minutes vs time spent
            // This is a simplified version
            return 50.0f;
        }
    }
    return 0.0f;
}

QVector<LessonProgress> ProgressService::getPendingLessons(int studentId, int courseId)
{
    QVector<LessonProgress> pending;

    // Get all lessons for course
    auto course = CurriculumRepository::instance().getCourseById(courseId);
    auto lessons = CurriculumRepository::instance().getLessonsByCourse(courseId);

    for (const auto& lesson : lessons) {
        if (m_lessonProgressCache.contains(studentId) &&
            m_lessonProgressCache[studentId].contains(lesson.id)) {
            const auto& progress = m_lessonProgressCache[studentId][lesson.id];
            if (progress.status != "completed") {
                pending.append(progress);
            }
        } else {
            // Not started
            LessonProgress progress;
            progress.lessonId = lesson.id;
            progress.setStatus(LessonProgress::Status::NotStarted);
            pending.append(progress);
        }
    }

    return pending;
}

QMap<QString, int> ProgressService::getActivitySummary(int studentId, int days)
{
    QMap<QString, int> summary;

    // Get recent events
    auto events = LearningRepository::instance().getRecentEvents(studentId, 1000);

    QDateTime cutoff = QDateTime::currentDateTime().addDays(-days);

    for (const auto& event : events) {
        if (event.createdAt < cutoff) continue;

        QString date = event.createdAt.date().toString(Qt::ISODate);
        summary[date] = summary.value(date, 0) + 1;
    }

    return summary;
}

int ProgressService::getStreakDays(int studentId)
{
    auto summary = getActivitySummary(studentId, 30);

    int streak = 0;
    QDate currentDate = QDate::currentDate();

    while (streak < 30) {
        QString dateStr = currentDate.addDays(-streak).toString(Qt::ISODate);
        if (!summary.contains(dateStr)) {
            break;
        }
        streak++;
    }

    return streak;
}

QDateTime ProgressService::getEstimatedCompletionDate(int studentId, int courseId)
{
    // Simplified estimation based on average pace
    auto progress = getStudentProgress(studentId);

    if (progress.completedLessons == 0 || progress.totalTimeSpentSeconds == 0) {
        return QDateTime();
    }

    // Calculate average time per lesson
    int avgTimePerLesson = progress.totalTimeSpentSeconds / progress.completedLessons;
    int remainingLessons = progress.totalLessons - progress.completedLessons;

    // Estimate remaining time
    int remainingSeconds = remainingLessons * avgTimePerLesson;

    return QDateTime::currentDateTime().addSecs(remainingSeconds);
}

void ProgressService::syncProgress(int studentId)
{
    if (!m_lessonProgressCache.contains(studentId)) {
        emit syncCompleted(true);
        return;
    }

    int pending = 0;
    int success = 0;
    auto progresses = m_lessonProgressCache[studentId].values();

    for (const auto& progress : progresses) {
        pending++;
        LearningRepository::instance().saveLessonProgressAsync(progress,
                                                               [this, studentId, &success, pending](bool saved) {
                                                                   if (saved) success++;

                                                                   if (success == pending) {
                                                                       emit syncCompleted(true);
                                                                   }
                                                               }
                                                               );
    }
}

void ProgressService::saveLocalProgress()
{
    // In a real app, this would save to local SQLite or file
    // For now, just sync to server
    QList<int> students = m_progressCache.keys();
    for (int studentId : students) {
        syncProgress(studentId);
    }
}

void ProgressService::checkMilestones(int studentId, float newProgress)
{
    static const QVector<int> milestones = {10, 25, 50, 75, 90, 100};

    for (int milestone : milestones) {
        if (newProgress >= milestone) {
            // Check if we already triggered this milestone
            // This would need persistent storage
            emit milestoneReached(studentId, milestone);
        }
    }
}

void ProgressService::logEvent(int studentId, const QString& eventType, const QJsonObject& metadata)
{
    LearningEvent event;
    event.userId = studentId;
    event.eventType = eventType;
    event.metadata = metadata;
    event.createdAt = QDateTime::currentDateTime();

    LearningRepository::instance().logEventAsync(event);
}
