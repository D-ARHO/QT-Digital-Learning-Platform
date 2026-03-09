#ifndef INTAKE_H
#define INTAKE_H

#include <QString>
#include <QDateTime>
#include <QJsonObject>

struct Intake {
    int id = 0;
    QString name;
    QDateTime deadline;
    QDateTime startDate;
    int durationWeeks = 0;
    QString status; // draft, open, closed, full, archived
    QDateTime createdAt;
    QDateTime updatedAt;

    bool isValid() const { return id > 0 && !name.isEmpty(); }

    // JSON serialization
    QJsonObject toJson() const;
    static Intake fromJson(const QJsonObject& obj);

    // Status helpers
    enum Status { Draft, Open, Closed, Full, Archived };
    Status statusEnum() const;
    QString statusString() const;

    // Utility methods
    bool isOpen() const;
    int daysUntilDeadline() const;
    int daysSinceStart() const;
    float progressPercentage() const;
};

#endif // INTAKE_H
