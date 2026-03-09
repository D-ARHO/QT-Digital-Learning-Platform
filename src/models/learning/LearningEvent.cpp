#include "LearningEvent.h"
#include <QJsonDocument>

LearningEvent LearningEvent::fromJson(const QJsonObject& obj)
{
    LearningEvent event;
    event.eventId = obj["eventId"].toInt();
    event.userId = obj["userId"].toInt();
    event.courseEnrollmentId = obj["courseEnrollmentId"].toInt();
    event.eventType = obj["eventType"].toString();
    event.entityType = obj["entityType"].toString();
    event.entityId = obj["entityId"].toString();
    event.metadata = obj["metadata"].toObject();
    event.createdAt = QDateTime::fromString(obj["createdAt"].toString(), Qt::ISODate);
    return event;
}

QJsonObject LearningEvent::toJson() const
{
    QJsonObject obj;
    obj["eventId"] = eventId;
    obj["userId"] = userId;
    obj["courseEnrollmentId"] = courseEnrollmentId;
    obj["eventType"] = eventType;
    obj["entityType"] = entityType;
    obj["entityId"] = entityId;
    obj["metadata"] = metadata;
    obj["createdAt"] = createdAt.toString(Qt::ISODate);
    return obj;
}

QString LearningEvent::eventTypeString() const
{
    if (eventType == "lesson_viewed") return "Lesson Viewed";
    if (eventType == "lesson_started") return "Lesson Started";
    if (eventType == "lesson_completed") return "Lesson Completed";
    if (eventType == "video_played") return "Video Played";
    if (eventType == "video_paused") return "Video Paused";
    if (eventType == "quiz_attempted") return "Quiz Attempted";
    if (eventType == "assignment_submitted") return "Assignment Submitted";
    if (eventType == "bookmark_added") return "Bookmark Added";
    if (eventType == "note_created") return "Note Created";
    return eventType;
}
