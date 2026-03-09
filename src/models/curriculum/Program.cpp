#include "Program.h"
#include <QJsonArray>

Program Program::fromJson(const QJsonObject& obj)
{
    Program program;
    program.id = obj["id"].toInt();
    program.title = obj["title"].toString();
    program.slug = obj["slug"].toString();
    program.imageAssetUrl = obj["imageAssetUrl"].toString();
    program.description = obj["description"].toString();
    program.categoryId = obj["categoryId"].toInt();
    program.categoryName = obj["categoryName"].toString();
    program.level = obj["level"].toString();
    program.format = obj["format"].toString();
    program.prerequisites = obj["prerequisites"].toString();
    program.curriculumOverview = obj["curriculumOverview"].toString();
    program.outcomes = obj["outcomes"].toString();
    program.totalCredits = obj["totalCredits"].toInt();
    program.isFeatured = obj["isFeatured"].toBool();
    program.createdAt = QDateTime::fromString(obj["createdAt"].toString(), Qt::ISODate);
    program.updatedAt = QDateTime::fromString(obj["updatedAt"].toString(), Qt::ISODate);

    QJsonArray coursesArray = obj["courses"].toArray();
    for (const auto& value : coursesArray) {
        program.courses.append(Course::fromJson(value.toObject()));
    }

    return program;
}

QJsonObject Program::toJson() const
{
    QJsonObject obj;
    obj["id"] = id;
    obj["title"] = title;
    obj["slug"] = slug;
    obj["imageAssetUrl"] = imageAssetUrl;
    obj["description"] = description;
    obj["categoryId"] = categoryId;
    obj["categoryName"] = categoryName;
    obj["level"] = level;
    obj["format"] = format;
    obj["prerequisites"] = prerequisites;
    obj["curriculumOverview"] = curriculumOverview;
    obj["outcomes"] = outcomes;
    obj["totalCredits"] = totalCredits;
    obj["isFeatured"] = isFeatured;

    QJsonArray coursesArray;
    for (const auto& course : courses) {
        coursesArray.append(course.toJson());
    }
    obj["courses"] = coursesArray;

    return obj;
}

QString Program::levelString() const
{
    if (level == "beginner") return "Beginner";
    if (level == "intermediate") return "Intermediate";
    if (level == "advanced") return "Advanced";
    return level;
}

QString Program::formatString() const
{
    if (format == "online") return "Online";
    if (format == "hybrid") return "Hybrid";
    if (format == "in_person") return "In Person";
    return format;
}

int Program::totalCourses() const
{
    return courses.size();
}

int Program::totalLessons() const
{
    int count = 0;
    for (const auto& course : courses) {
        count += course.lessons.size();
    }
    return count;
}

int Program::totalDurationHours() const
{
    int totalMinutes = 0;
    for (const auto& course : courses) {
        for (const auto& lesson : course.lessons) {
            totalMinutes += lesson.estimatedMinutes;
        }
    }
    return totalMinutes / 60;
}

QStringList Program::getLearningOutcomes() const
{
    return outcomes.split('\n', Qt::SkipEmptyParts);
}

bool Program::hasPrerequisites() const
{
    return !prerequisites.isEmpty();
}
