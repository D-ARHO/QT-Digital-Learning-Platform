#ifndef LEARNINGEVENT_H
#define LEARNINGEVENT_H

#include <QString>
#include <QDateTime>
#include <QJsonObject>
#include <QJsonValue>

struct LearningEvent {
    int eventId = 0;
    int userId = 0;
    int courseEnrollmentId = 0;
    QString eventType;
    QString entityType;
    QString entityId;
    QJsonObject metadata;
    QDateTime createdAt;

    bool isValid() const { return eventId > 0; }

    // JSON serialization
    QJsonObject toJson() const;
    static LearningEvent fromJson(const QJsonObject& obj);

    // Helper
    QString eventTypeString() const;
};

#endif // LEARNINGEVENT_H
