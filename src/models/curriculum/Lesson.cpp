#include "Lesson.h"
#include <QJsonArray>

Lesson Lesson::fromJson(const QJsonObject& obj)
{
    Lesson lesson;
    lesson.id = obj["id"].toInt();
    lesson.courseId = obj["courseId"].toInt();
    lesson.slug = obj["slug"].toString();
    lesson.title = obj["title"].toString();
    lesson.description = obj["description"].toString();
    lesson.order = obj["order"].toInt();
    lesson.prerequisiteId = obj["prerequisiteId"].toInt();

    QJsonArray objectivesArray = obj["objectives"].toArray();
    for (const auto& value : objectivesArray) {
        lesson.objectives.append(value.toString());
    }

    lesson.status = obj["status"].toString();
    lesson.publishedAt = QDateTime::fromString(obj["publishedAt"].toString(), Qt::ISODate);
    lesson.coverAssetUrl = obj["coverAssetUrl"].toString();
    lesson.estimatedMinutes = obj["estimatedMinutes"].toInt();
    lesson.createdAt = QDateTime::fromString(obj["createdAt"].toString(), Qt::ISODate);
    lesson.updatedAt = QDateTime::fromString(obj["updatedAt"].toString(), Qt::ISODate);

    QJsonArray blocksArray = obj["contentBlocks"].toArray();
    for (const auto& value : blocksArray) {
        lesson.contentBlocks.append(ContentBlock::fromJson(value.toObject()));
    }

    return lesson;
}

QJsonObject Lesson::toJson() const
{
    QJsonObject obj;
    obj["id"] = id;
    obj["courseId"] = courseId;
    obj["slug"] = slug;
    obj["title"] = title;
    obj["description"] = description;
    obj["order"] = order;
    obj["prerequisiteId"] = prerequisiteId;

    QJsonArray objectivesArray;
    for (const auto& objective : objectives) {
        objectivesArray.append(objective);
    }
    obj["objectives"] = objectivesArray;

    obj["status"] = status;
    obj["publishedAt"] = publishedAt.toString(Qt::ISODate);
    obj["coverAssetUrl"] = coverAssetUrl;
    obj["estimatedMinutes"] = estimatedMinutes;

    QJsonArray blocksArray;
    for (const auto& block : contentBlocks) {
        blocksArray.append(block.toJson());
    }
    obj["contentBlocks"] = blocksArray;

    return obj;
}

bool Lesson::isPublished() const
{
    return status == "published" && publishedAt.isValid() && publishedAt <= QDateTime::currentDateTime();
}

bool Lesson::hasPrerequisite() const
{
    return prerequisiteId > 0;
}

QString Lesson::getFirstContentType() const
{
    if (contentBlocks.isEmpty()) return "empty";
    return contentBlocks.first().type;
}

int Lesson::getContentBlockCount() const
{
    return contentBlocks.size();
}

int Lesson::getVideoCount() const
{
    int count = 0;
    for (const auto& block : contentBlocks) {
        if (block.type == "video") count++;
    }
    return count;
}

int Lesson::getQuizCount() const
{
    int count = 0;
    for (const auto& block : contentBlocks) {
        if (block.type == "quiz") count++;
    }
    return count;
}

QStringList Lesson::getObjectiveList() const
{
    return objectives;
}

// ContentBlock implementations
ContentBlock ContentBlock::fromJson(const QJsonObject& obj)
{
    ContentBlock block;
    block.id = obj["id"].toString();
    block.type = obj["type"].toString();
    block.title = obj["title"].toString();
    block.content = obj["content"].toString();
    block.assetUrl = obj["assetUrl"].toString();
    block.order = obj["order"].toInt();
    block.metadata = obj["metadata"].toObject();
    return block;
}

QJsonObject ContentBlock::toJson() const
{
    QJsonObject obj;
    obj["id"] = id;
    obj["type"] = type;
    obj["title"] = title;
    obj["content"] = content;
    obj["assetUrl"] = assetUrl;
    obj["order"] = order;
    obj["metadata"] = metadata;
    return obj;
}

bool ContentBlock::isVideo() const { return type == "video"; }
bool ContentBlock::isText() const { return type == "text"; }
bool ContentBlock::isImage() const { return type == "image"; }
bool ContentBlock::isCode() const { return type == "code"; }
bool ContentBlock::isQuiz() const { return type == "quiz"; }
bool ContentBlock::isFile() const { return type == "file"; }
