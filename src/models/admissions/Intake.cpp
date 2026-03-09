#include "Intake.h"
#include <QJsonObject>
#include <QJsonValue>
#include <QJsonDocument>

Intake Intake::fromJson(const QJsonObject& obj)
{
    Intake intake;
    intake.id = obj["id"].toInt();
    intake.name = obj["name"].toString();
    intake.deadline = QDateTime::fromString(obj["deadline"].toString(), Qt::ISODate);
    intake.startDate = QDateTime::fromString(obj["startDate"].toString(), Qt::ISODate);
    intake.durationWeeks = obj["durationWeeks"].toInt();
    intake.status = obj["status"].toString();
    intake.createdAt = QDateTime::fromString(obj["createdAt"].toString(), Qt::ISODate);
    intake.updatedAt = QDateTime::fromString(obj["updatedAt"].toString(), Qt::ISODate);
    return intake;
}

QJsonObject Intake::toJson() const
{
    QJsonObject obj;
    obj["id"] = id;
    obj["name"] = name;
    obj["deadline"] = deadline.toString(Qt::ISODate);
    obj["startDate"] = startDate.toString(Qt::ISODate);
    obj["durationWeeks"] = durationWeeks;
    obj["status"] = status;
    obj["createdAt"] = createdAt.toString(Qt::ISODate);
    obj["updatedAt"] = updatedAt.toString(Qt::ISODate);
    return obj;
}

Intake::Status Intake::statusEnum() const
{
    if (status == "draft") return Status::Draft;
    if (status == "open") return Status::Open;
    if (status == "closed") return Status::Closed;
    if (status == "full") return Status::Full;
    if (status == "archived") return Status::Archived;
    return Status::Draft;
}

QString Intake::statusString() const
{
    switch (statusEnum()) {
    case Status::Draft: return "Draft";
    case Status::Open: return "Open";
    case Status::Closed: return "Closed";
    case Status::Full: return "Full";
    case Status::Archived: return "Archived";
    default: return "Unknown";
    }
}

bool Intake::isOpen() const
{
    return statusEnum() == Status::Open && QDateTime::currentDateTime() < deadline;
}

int Intake::daysUntilDeadline() const
{
    return QDateTime::currentDateTime().daysTo(deadline);
}

int Intake::daysSinceStart() const
{
    return startDate.daysTo(QDateTime::currentDateTime());
}

float Intake::progressPercentage() const
{
    if (durationWeeks <= 0) return 0.0f;

    int totalDays = durationWeeks * 7;
    int daysPassed = daysSinceStart();

    if (daysPassed < 0) return 0.0f;
    if (daysPassed > totalDays) return 100.0f;

    return (static_cast<float>(daysPassed) / totalDays) * 100.0f;
}
