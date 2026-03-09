#ifndef PROGRAM_H
#define PROGRAM_H

#include <QString>
#include <QVector>
#include <QDateTime>
#include <QJsonObject>
#include <QJsonArray>
#include "Course.h"

struct Program {
    int id = 0;
    QString title;
    QString slug;
    QString imageAssetUrl;
    QString description;
    int categoryId = 0;
    QString categoryName;
    QString level; // beginner, intermediate, advanced
    QString format; // online, hybrid, in_person
    QString prerequisites;
    QString curriculumOverview;
    QString outcomes;
    int totalCredits = 0;
    bool isFeatured = false;
    QDateTime createdAt;
    QDateTime updatedAt;

    QVector<Course> courses;

    bool isValid() const { return id > 0 && !title.isEmpty(); }

    // Move implementations to cpp file
    QJsonObject toJson() const;
    static Program fromJson(const QJsonObject& obj);

    // Helper methods
    QString levelString() const;
    QString formatString() const;
    int totalCourses() const;
    int totalLessons() const;
    int totalDurationHours() const;
    QStringList getLearningOutcomes() const;
    bool hasPrerequisites() const;
};

#endif // PROGRAM_H
