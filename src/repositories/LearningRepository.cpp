#include "LearningRepository.h"
#include "core/DatabaseManager.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QCoreApplication>

LearningRepository::LearningRepository(QObject* parent)
    : QObject(parent)
{
}

LearningRepository& LearningRepository::instance()
{
    static LearningRepository repository;
    return repository;
}

LessonProgress LearningRepository::getLessonProgress(int studentId, int lessonId)
{
    QString query = R"(
        SELECT lp.*
        FROM learning.lessonprogress lp
        JOIN admissions.courseenrollment ce ON lp.course_enrollment_id = ce.id
        WHERE ce.student_id = $1 AND lp.lesson_id = $2
        ORDER BY lp.last_accessed_at DESC
        LIMIT 1
    )";

    auto results = DatabaseManager::instance().executeQuery(query, {studentId, lessonId});

    if (!results.isEmpty()) {
        const auto& row = results.first();
        LessonProgress progress;
        progress.progressId = row["progress_id"].toInt();
        progress.courseEnrollmentId = row["course_enrollment_id"].toInt();
        progress.lessonId = row["lesson_id"].toInt();
        progress.status = row["status"].toString();
        progress.timeSpentSeconds = row["time_spent_seconds"].toInt();
        progress.startedAt = row["started_at"].toDateTime();
        progress.completedAt = row["completed_at"].toDateTime();
        progress.lastAccessedAt = row["last_accessed_at"].toDateTime();
        progress.createdAt = row["created_at"].toDateTime();
        progress.updatedAt = row["updated_at"].toDateTime();
        return progress;
    }

    return LessonProgress();
}

QVector<LessonProgress> LearningRepository::getCourseProgress(int studentId, int courseId)
{
    QVector<LessonProgress> progressList;

    QString query = R"(
        SELECT lp.*
        FROM learning.lessonprogress lp
        JOIN admissions.courseenrollment ce ON lp.course_enrollment_id = ce.id
        JOIN curriculum.lesson l ON lp.lesson_id = l.id
        WHERE ce.student_id = $1 AND l.course = $2
        ORDER BY l."order"
    )";

    auto results = DatabaseManager::instance().executeQuery(query, {studentId, courseId});

    for (const auto& row : results) {
        LessonProgress progress;
        progress.progressId = row["progress_id"].toInt();
        progress.courseEnrollmentId = row["course_enrollment_id"].toInt();
        progress.lessonId = row["lesson_id"].toInt();
        progress.status = row["status"].toString();
        progress.timeSpentSeconds = row["time_spent_seconds"].toInt();
        progress.startedAt = row["started_at"].toDateTime();
        progress.completedAt = row["completed_at"].toDateTime();
        progress.lastAccessedAt = row["last_accessed_at"].toDateTime();
        progress.createdAt = row["created_at"].toDateTime();
        progress.updatedAt = row["updated_at"].toDateTime();

        progressList.append(progress);
    }

    return progressList;
}

void LearningRepository::updateLessonProgress(const LessonProgress& progress)
{
    QString query = R"(
        INSERT INTO learning.lessonprogress
        (course_enrollment_id, lesson_id, status, time_spent_seconds,
         started_at, completed_at, last_accessed_at, updated_at)
        VALUES ($1, $2, $3, $4, $5, $6, $7, NOW())
        ON CONFLICT (course_enrollment_id, lesson_id)
        DO UPDATE SET
            status = EXCLUDED.status,
            time_spent_seconds = EXCLUDED.time_spent_seconds,
            completed_at = EXCLUDED.completed_at,
            last_accessed_at = EXCLUDED.last_accessed_at,
            updated_at = NOW()
    )";

    DatabaseManager::instance().executeQuery(query, {
                                                        progress.courseEnrollmentId,
                                                        progress.lessonId,
                                                        progress.status,
                                                        progress.timeSpentSeconds,
                                                        progress.startedAt,
                                                        progress.completedAt,
                                                        progress.lastAccessedAt
                                                    });
}

void LearningRepository::saveLessonProgressAsync(const LessonProgress& progress, std::function<void(bool)> callback)
{
    if (QCoreApplication::closingDown()) {
        if (callback) callback(false);
        return;
    }

    QString query = R"(
        INSERT INTO learning.lessonprogress
        (course_enrollment_id, lesson_id, status, time_spent_seconds,
         started_at, completed_at, last_accessed_at, created_at, updated_at)
        VALUES ($1, $2, $3, $4, $5, $6, $7, NOW(), NOW())
        ON CONFLICT (course_enrollment_id, lesson_id)
        DO UPDATE SET
            status = EXCLUDED.status,
            time_spent_seconds = EXCLUDED.time_spent_seconds,
            completed_at = EXCLUDED.completed_at,
            last_accessed_at = EXCLUDED.last_accessed_at,
            updated_at = NOW()
    )";

    auto callbackCopy = callback;
    DatabaseManager::instance().executeAsync(query, {
                                                        progress.courseEnrollmentId,
                                                        progress.lessonId,
                                                        progress.status,
                                                        progress.timeSpentSeconds,
                                                        progress.startedAt,
                                                        progress.completedAt,
                                                        progress.lastAccessedAt
                                                    }, [callbackCopy](const QList<QMap<QString, QVariant>>& /*results*/) {
                                                 if (!QCoreApplication::closingDown() && callbackCopy) {
                                                     callbackCopy(true);
                                                 }
                                             });
}

void LearningRepository::logEvent(const LearningEvent& event)
{
    QString query = R"(
        INSERT INTO learning.learningevent
        (user_id, course_enrollment_id, event_type, entity_type, entity_id, metadata, created_at)
        VALUES ($1, $2, $3, $4, $5, $6::jsonb, NOW())
    )";

    QJsonDocument doc(event.metadata);
    QString metadataStr = QString::fromUtf8(doc.toJson(QJsonDocument::Compact));

    DatabaseManager::instance().executeQuery(query, {
                                                        event.userId,
                                                        event.courseEnrollmentId,
                                                        event.eventType,
                                                        event.entityType,
                                                        event.entityId,
                                                        metadataStr
                                                    });
}

void LearningRepository::logEventAsync(const LearningEvent& event, std::function<void(bool)> callback)
{
    if (QCoreApplication::closingDown()) {
        if (callback) callback(false);
        return;
    }

    QString query = R"(
        INSERT INTO learning.learningevent
        (user_id, course_enrollment_id, event_type, entity_type, entity_id, metadata, created_at)
        VALUES ($1, $2, $3, $4, $5, $6::jsonb, NOW())
    )";

    QJsonDocument doc(event.metadata);
    QString metadataStr = QString::fromUtf8(doc.toJson(QJsonDocument::Compact));

    auto callbackCopy = callback;
    DatabaseManager::instance().executeAsync(query, {
                                                        event.userId,
                                                        event.courseEnrollmentId,
                                                        event.eventType,
                                                        event.entityType,
                                                        event.entityId,
                                                        metadataStr
                                                    }, [callbackCopy](const QList<QMap<QString, QVariant>>& /*results*/) {
                                                 if (!QCoreApplication::closingDown() && callbackCopy) {
                                                     callbackCopy(true);
                                                 }
                                             });
}

int LearningRepository::getCompletedLessonsCount(int studentId, int courseId)
{
    QString query = R"(
        SELECT COUNT(*) as count
        FROM learning.lessonprogress lp
        JOIN admissions.courseenrollment ce ON lp.course_enrollment_id = ce.id
        JOIN curriculum.lesson l ON lp.lesson_id = l.id
        WHERE ce.student_id = $1 AND l.course = $2 AND lp.status = 'completed'
    )";

    auto results = DatabaseManager::instance().executeQuery(query, {studentId, courseId});

    if (!results.isEmpty()) {
        return results.first()["count"].toInt();
    }

    return 0;
}

int LearningRepository::getTotalTimeSpent(int studentId, int courseId)
{
    QString query = R"(
        SELECT COALESCE(SUM(lp.time_spent_seconds), 0) as total
        FROM learning.lessonprogress lp
        JOIN admissions.courseenrollment ce ON lp.course_enrollment_id = ce.id
        JOIN curriculum.lesson l ON lp.lesson_id = l.id
        WHERE ce.student_id = $1 AND l.course = $2
    )";

    auto results = DatabaseManager::instance().executeQuery(query, {studentId, courseId});

    if (!results.isEmpty()) {
        return results.first()["total"].toInt();
    }

    return 0;
}

QVector<LearningEvent> LearningRepository::getRecentEvents(int studentId, int limit)
{
    QVector<LearningEvent> events;

    QString query = R"(
        SELECT * FROM learning.learningevent
        WHERE user_id = $1
        ORDER BY created_at DESC
        LIMIT $2
    )";

    auto results = DatabaseManager::instance().executeQuery(query, {studentId, limit});

    for (const auto& row : results) {
        LearningEvent event;
        event.eventId = row["event_id"].toInt();
        event.userId = row["user_id"].toInt();
        event.courseEnrollmentId = row["course_enrollment_id"].toInt();
        event.eventType = row["event_type"].toString();
        event.entityType = row["entity_type"].toString();
        event.entityId = row["entity_id"].toString();

        QByteArray metadataBytes = row["metadata"].toByteArray();
        if (!metadataBytes.isEmpty()) {
            QJsonDocument doc = QJsonDocument::fromJson(metadataBytes);
            if (!doc.isNull()) {
                event.metadata = doc.object();
            }
        }

        event.createdAt = row["created_at"].toDateTime();

        events.append(event);
    }

    return events;
}
