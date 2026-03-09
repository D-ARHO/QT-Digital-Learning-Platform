#ifndef LESSONPROGRESS_H
#define LESSONPROGRESS_H

#include <QString>
#include <QDateTime>
#include <QJsonObject>
#include <QJsonValue>

struct LessonProgress {
    int progressId = 0;
    int courseEnrollmentId = 0;
    int lessonId = 0;
    QString status; // not_started, in_progress, completed
    int timeSpentSeconds = 0;
    QDateTime startedAt;
    QDateTime completedAt;
    QDateTime lastAccessedAt;
    QDateTime createdAt;
    QDateTime updatedAt;

    bool isValid() const { return progressId > 0; }

    bool isCompleted() const { return status == "completed"; }
    bool isInProgress() const { return status == "in_progress"; }

    // JSON serialization
    QJsonObject toJson() const;
    static LessonProgress fromJson(const QJsonObject& obj);

    // Status helpers
    enum Status { NotStarted, InProgress, Completed };
    Status statusEnum() const;
    QString statusString() const;
    void setStatus(Status newStatus);
};

#endif // LESSONPROGRESS_H
