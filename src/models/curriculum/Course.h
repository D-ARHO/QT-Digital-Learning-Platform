#ifndef COURSE_H
#define COURSE_H

#include <QString>
#include <QVector>
#include <QDateTime>
#include <QJsonObject>
#include <QJsonArray>
#include "Lesson.h"

struct Course {
    int id = 0;
    QString title;
    QString slug;
    QString description;
    QString courseType; // core, elective, supplemental
    int categoryId = 0;
    QString categoryName;
    QString imageAssetUrl;
    int credits = 0;
    bool isTopCourse = false;
    QDateTime createdAt;
    QDateTime updatedAt;

    QVector<Lesson> lessons;

    bool isValid() const { return id > 0 && !title.isEmpty(); }

    // Move implementations to cpp file
    QJsonObject toJson() const;
    static Course fromJson(const QJsonObject& obj);

    // Helper methods
    QString typeString() const;
    int getLessonCount() const;
    int getPublishedLessonCount() const;
    int getTotalDurationMinutes() const;
    QString getDifficultyLevel() const;
    bool hasVideoContent() const;
    bool hasQuizzes() const;
};

#endif // COURSE_H
