#ifndef LESSON_H
#define LESSON_H

#include <QString>
#include <QVector>
#include <QDateTime>
#include <QJsonObject>
#include <QJsonArray>    // Add this for QJsonArray
#include <QUuid>

struct ContentBlock {
    QString id;
    QString type; // video, text, image, code, quiz, file
    QString title;
    QString content;
    QString assetUrl;
    int order = 0;
    QJsonObject metadata;

    QJsonObject toJson() const;
    static ContentBlock fromJson(const QJsonObject& obj);

    // Helper methods
    bool isVideo() const;
    bool isText() const;
    bool isImage() const;
    bool isCode() const;
    bool isQuiz() const;
    bool isFile() const;
};

struct Lesson {
    int id = 0;
    int courseId = 0;
    QString slug;
    QString title;
    QString description;
    int order = 0;
    int prerequisiteId = 0;
    QStringList objectives;
    QString status; // draft, published, archived
    QDateTime publishedAt;
    QString coverAssetUrl;
    int estimatedMinutes = 0;
    QDateTime createdAt;
    QDateTime updatedAt;

    QVector<ContentBlock> contentBlocks;

    bool isValid() const { return id > 0 && !title.isEmpty(); }

    QJsonObject toJson() const;
    static Lesson fromJson(const QJsonObject& obj);

    // Helper methods
    bool isPublished() const;
    bool hasPrerequisite() const;
    QString getFirstContentType() const;
    int getContentBlockCount() const;
    int getVideoCount() const;
    int getQuizCount() const;
    QStringList getObjectiveList() const;
};

#endif // LESSON_H
