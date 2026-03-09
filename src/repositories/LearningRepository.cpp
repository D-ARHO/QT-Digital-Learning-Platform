#include "LearningRepository.h"
#include "core/DatabaseManager.h"
#include <QJsonDocument>
#include <QJsonObject>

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

    QSqlQuery result = DatabaseManager::instance().executeQuery(query, {studentId, lessonId});

    if (result.next()) {
        LessonProgress progress;
        progress.progressId = result.value("progress_id").toInt();
        progress.courseEnrollmentId = result.value("course_enrollment_id").toInt();
        progress.lessonId = result.value("lesson_id").toInt();
        progress.status = result.value("status").toString();
        progress.timeSpentSeconds = result.value("time_spent_seconds").toInt();
        progress.startedAt = result.value("started_at").toDateTime();
        progress.completedAt = result.value("completed_at").toDateTime();
        progress.lastAccessedAt = result.value("last_accessed_at").toDateTime();
        progress.createdAt = result.value("created_at").toDateTime();
        progress.updatedAt = result.value("updated_at").toDateTime();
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

    QSqlQuery result = DatabaseManager::instance().executeQuery(query, {studentId, courseId});

    while (result.next()) {
        LessonProgress progress;
        progress.progressId = result.value("progress_id").toInt();
        progress.courseEnrollmentId = result.value("course_enrollment_id").toInt();
        progress.lessonId = result.value("lesson_id").toInt();
        progress.status = result.value("status").toString();
        progress.timeSpentSeconds = result.value("time_spent_seconds").toInt();
        progress.startedAt = result.value("started_at").toDateTime();
        progress.completedAt = result.value("completed_at").toDateTime();
        progress.lastAccessedAt = result.value("last_accessed_at").toDateTime();
        progress.createdAt = result.value("created_at").toDateTime();
        progress.updatedAt = result.value("updated_at").toDateTime();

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

    DatabaseManager::instance().executeAsync(query, {
                                                        progress.courseEnrollmentId,
                                                        progress.lessonId,
                                                        progress.status,
                                                        progress.timeSpentSeconds,
                                                        progress.startedAt,
                                                        progress.completedAt,
                                                        progress.lastAccessedAt
                                                    }, [callback](QSqlQuery& result) {
                                                 if (callback) {
                                                     callback(result.lastError().type() == QSqlError::NoError);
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
    QString query = R"(
        INSERT INTO learning.learningevent
        (user_id, course_enrollment_id, event_type, entity_type, entity_id, metadata, created_at)
        VALUES ($1, $2, $3, $4, $5, $6::jsonb, NOW())
    )";

    QJsonDocument doc(event.metadata);
    QString metadataStr = QString::fromUtf8(doc.toJson(QJsonDocument::Compact));

    DatabaseManager::instance().executeAsync(query, {
                                                        event.userId,
                                                        event.courseEnrollmentId,
                                                        event.eventType,
                                                        event.entityType,
                                                        event.entityId,
                                                        metadataStr
                                                    }, [callback](QSqlQuery& result) {
                                                 if (callback) {
                                                     callback(result.lastError().type() == QSqlError::NoError);
                                                 }
                                             });
}

int LearningRepository::getCompletedLessonsCount(int studentId, int courseId)
{
    QString query = R"(
        SELECT COUNT(*)
        FROM learning.lessonprogress lp
        JOIN admissions.courseenrollment ce ON lp.course_enrollment_id = ce.id
        JOIN curriculum.lesson l ON lp.lesson_id = l.id
        WHERE ce.student_id = $1 AND l.course = $2 AND lp.status = 'completed'
    )";

    QSqlQuery result = DatabaseManager::instance().executeQuery(query, {studentId, courseId});

    if (result.next()) {
        return result.value(0).toInt();
    }

    return 0;
}

int LearningRepository::getTotalTimeSpent(int studentId, int courseId)
{
    QString query = R"(
        SELECT COALESCE(SUM(lp.time_spent_seconds), 0)
        FROM learning.lessonprogress lp
        JOIN admissions.courseenrollment ce ON lp.course_enrollment_id = ce.id
        JOIN curriculum.lesson l ON lp.lesson_id = l.id
        WHERE ce.student_id = $1 AND l.course = $2
    )";

    QSqlQuery result = DatabaseManager::instance().executeQuery(query, {studentId, courseId});

    if (result.next()) {
        return result.value(0).toInt();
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

    QSqlQuery result = DatabaseManager::instance().executeQuery(query, {studentId, limit});

    while (result.next()) {
        LearningEvent event;
        event.eventId = result.value("event_id").toInt();
        event.userId = result.value("user_id").toInt();
        event.courseEnrollmentId = result.value("course_enrollment_id").toInt();
        event.eventType = result.value("event_type").toString();
        event.entityType = result.value("entity_type").toString();
        event.entityId = result.value("entity_id").toString();

        QByteArray metadataBytes = result.value("metadata").toByteArray();
        if (!metadataBytes.isEmpty()) {
            QJsonDocument doc = QJsonDocument::fromJson(metadataBytes);
            if (!doc.isNull()) {
                event.metadata = doc.object();
            }
        }

        event.createdAt = result.value("created_at").toDateTime();

        events.append(event);
    }

    return events;
}
