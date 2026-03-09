#include "LessonProgress.h"
#include <QJsonObject>
#include <QJsonValue>
#include <QJsonDocument>

LessonProgress LessonProgress::fromJson(const QJsonObject& obj)
{
    LessonProgress progress;
    progress.progressId = obj["progressId"].toInt();
    progress.courseEnrollmentId = obj["courseEnrollmentId"].toInt();
    progress.lessonId = obj["lessonId"].toInt();
    progress.status = obj["status"].toString();
    progress.timeSpentSeconds = obj["timeSpentSeconds"].toInt();
    progress.startedAt = QDateTime::fromString(obj["startedAt"].toString(), Qt::ISODate);
    progress.completedAt = QDateTime::fromString(obj["completedAt"].toString(), Qt::ISODate);
    progress.lastAccessedAt = QDateTime::fromString(obj["lastAccessedAt"].toString(), Qt::ISODate);
    progress.createdAt = QDateTime::fromString(obj["createdAt"].toString(), Qt::ISODate);
    progress.updatedAt = QDateTime::fromString(obj["updatedAt"].toString(), Qt::ISODate);
    return progress;
}

QJsonObject LessonProgress::toJson() const
{
    QJsonObject obj;
    obj["progressId"] = progressId;
    obj["courseEnrollmentId"] = courseEnrollmentId;
    obj["lessonId"] = lessonId;
    obj["status"] = status;
    obj["timeSpentSeconds"] = timeSpentSeconds;
    obj["startedAt"] = startedAt.toString(Qt::ISODate);
    obj["completedAt"] = completedAt.toString(Qt::ISODate);
    obj["lastAccessedAt"] = lastAccessedAt.toString(Qt::ISODate);
    obj["createdAt"] = createdAt.toString(Qt::ISODate);
    obj["updatedAt"] = updatedAt.toString(Qt::ISODate);
    return obj;
}

LessonProgress::Status LessonProgress::statusEnum() const
{
    if (status == "not_started") return Status::NotStarted;
    if (status == "in_progress") return Status::InProgress;
    if (status == "completed") return Status::Completed;
    return Status::NotStarted;
}

QString LessonProgress::statusString() const
{
    switch (statusEnum()) {
    case Status::NotStarted: return "Not Started";
    case Status::InProgress: return "In Progress";
    case Status::Completed: return "Completed";
    default: return "Unknown";
    }
}

void LessonProgress::setStatus(Status newStatus)
{
    switch (newStatus) {
    case Status::NotStarted: status = "not_started"; break;
    case Status::InProgress: status = "in_progress"; break;
    case Status::Completed: status = "completed"; break;
    }
}
