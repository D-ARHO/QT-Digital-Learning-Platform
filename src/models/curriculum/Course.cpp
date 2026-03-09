#include "Course.h"
#include <QJsonArray>

Course Course::fromJson(const QJsonObject& obj)
{
    Course course;
    course.id = obj["id"].toInt();
    course.title = obj["title"].toString();
    course.slug = obj["slug"].toString();
    course.description = obj["description"].toString();
    course.courseType = obj["courseType"].toString();
    course.categoryId = obj["categoryId"].toInt();
    course.categoryName = obj["categoryName"].toString();
    course.imageAssetUrl = obj["imageAssetUrl"].toString();
    course.credits = obj["credits"].toInt();
    course.isTopCourse = obj["isTopCourse"].toBool();
    course.createdAt = QDateTime::fromString(obj["createdAt"].toString(), Qt::ISODate);
    course.updatedAt = QDateTime::fromString(obj["updatedAt"].toString(), Qt::ISODate);

    QJsonArray lessonsArray = obj["lessons"].toArray();
    for (const auto& value : lessonsArray) {
        course.lessons.append(Lesson::fromJson(value.toObject()));
    }

    return course;
}

QJsonObject Course::toJson() const
{
    QJsonObject obj;
    obj["id"] = id;
    obj["title"] = title;
    obj["slug"] = slug;
    obj["description"] = description;
    obj["courseType"] = courseType;
    obj["categoryId"] = categoryId;
    obj["categoryName"] = categoryName;
    obj["imageAssetUrl"] = imageAssetUrl;
    obj["credits"] = credits;
    obj["isTopCourse"] = isTopCourse;

    QJsonArray lessonsArray;
    for (const auto& lesson : lessons) {
        lessonsArray.append(lesson.toJson());
    }
    obj["lessons"] = lessonsArray;

    return obj;
}

QString Course::typeString() const
{
    if (courseType == "core") return "Core";
    if (courseType == "elective") return "Elective";
    if (courseType == "supplemental") return "Supplemental";
    return courseType;
}

int Course::getLessonCount() const
{
    return lessons.size();
}

int Course::getPublishedLessonCount() const
{
    int count = 0;
    for (const auto& lesson : lessons) {
        if (lesson.status == "published") count++;
    }
    return count;
}

int Course::getTotalDurationMinutes() const
{
    int total = 0;
    for (const auto& lesson : lessons) {
        total += lesson.estimatedMinutes;
    }
    return total;
}

QString Course::getDifficultyLevel() const
{
    int totalMinutes = getTotalDurationMinutes();
    int lessonCount = getLessonCount();

    if (lessonCount == 0) return "Unknown";

    int avgMinutesPerLesson = totalMinutes / lessonCount;

    if (avgMinutesPerLesson < 15) return "Easy";
    if (avgMinutesPerLesson < 30) return "Medium";
    return "Hard";
}

bool Course::hasVideoContent() const
{
    for (const auto& lesson : lessons) {
        for (const auto& block : lesson.contentBlocks) {
            if (block.type == "video") return true;
        }
    }
    return false;
}

bool Course::hasQuizzes() const
{
    for (const auto& lesson : lessons) {
        for (const auto& block : lesson.contentBlocks) {
            if (block.type == "quiz") return true;
        }
    }
    return false;
}
