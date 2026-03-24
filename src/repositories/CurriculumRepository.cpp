#include "CurriculumRepository.h"
#include "core/DatabaseManager.h"
#include <QDebug>
#include <QJsonDocument>
#include <QCoreApplication>

CurriculumRepository::CurriculumRepository(QObject* parent)
    : QObject(parent)
{
}

CurriculumRepository::~CurriculumRepository()
{
    qDebug() << "CurriculumRepository destroyed";
}

CurriculumRepository& CurriculumRepository::instance()
{
    static CurriculumRepository repository;
    return repository;
}

QVector<Program> CurriculumRepository::getAllPrograms()
{
    if (!QCoreApplication::closingDown() && m_cacheEnabled && !m_programCache.isEmpty()) {
        return m_programCache;
    }

    QVector<Program> programs;

    QString query = R"(
        SELECT p.*, c.name as category_name
        FROM curriculum.program p
        LEFT JOIN curriculum.category c ON p.category = c.id
        WHERE p.deleted_at IS NULL
        ORDER BY p.title
    )";

    auto results = DatabaseManager::instance().executeQuery(query);

    for (const auto& row : results) {
        Program program;
        program.id = row["id"].toInt();
        program.title = row["title"].toString();
        program.slug = row["slug"].toString();
        program.imageAssetUrl = row["image_asset"].toString();
        program.description = row["description"].toString();
        program.categoryId = row["category"].toInt();
        program.categoryName = row["category_name"].toString();
        program.level = row["level"].toString();
        program.format = row["format"].toString();
        program.prerequisites = row["prerequisites"].toString();
        program.curriculumOverview = row["curriculum_overview"].toString();
        program.outcomes = row["outcomes"].toString();
        program.totalCredits = row["total_credits"].toInt();
        program.isFeatured = row["is_featured"].toBool();
        program.createdAt = row["created_at"].toDateTime();
        program.updatedAt = row["updated_at"].toDateTime();

        programs.append(program);
    }

    if (!QCoreApplication::closingDown() && m_cacheEnabled) {
        m_programCache = programs;
    }

    return programs;
}

Program CurriculumRepository::getProgramById(int programId)
{
    if (!QCoreApplication::closingDown()) {
        for (const auto& program : m_programCache) {
            if (program.id == programId) {
                return program;
            }
        }
    }

    QString query = R"(
        SELECT p.*, c.name as category_name
        FROM curriculum.program p
        LEFT JOIN curriculum.category c ON p.category = c.id
        WHERE p.id = $1 AND p.deleted_at IS NULL
    )";

    auto results = DatabaseManager::instance().executeQuery(query, {programId});

    if (!results.isEmpty()) {
        const auto& row = results.first();
        Program program;
        program.id = row["id"].toInt();
        program.title = row["title"].toString();
        program.slug = row["slug"].toString();
        program.imageAssetUrl = row["image_asset"].toString();
        program.description = row["description"].toString();
        program.categoryId = row["category"].toInt();
        program.categoryName = row["category_name"].toString();
        program.level = row["level"].toString();
        program.format = row["format"].toString();
        program.prerequisites = row["prerequisites"].toString();
        program.curriculumOverview = row["curriculum_overview"].toString();
        program.outcomes = row["outcomes"].toString();
        program.totalCredits = row["total_credits"].toInt();
        program.isFeatured = row["is_featured"].toBool();
        return program;
    }

    return Program();
}

void CurriculumRepository::loadAllProgramsAsync(std::function<void(const QVector<Program>&)> callback)
{
    if (QCoreApplication::closingDown()) {
        return;
    }

    DatabaseManager::instance().executeAsync(
        R"(
            SELECT p.*, c.name as category_name
            FROM curriculum.program p
            LEFT JOIN curriculum.category c ON p.category = c.id
            WHERE p.deleted_at IS NULL
            ORDER BY p.title
        )",
        {},
        [this, callback](const QList<QMap<QString, QVariant>>& results) {
            if (QCoreApplication::closingDown()) return;

            QVector<Program> programs;

            for (const auto& row : results) {
                Program program;
                program.id = row["id"].toInt();
                program.title = row["title"].toString();
                program.slug = row["slug"].toString();
                program.imageAssetUrl = row["image_asset"].toString();
                program.description = row["description"].toString();
                program.categoryId = row["category"].toInt();
                program.categoryName = row["category_name"].toString();
                program.level = row["level"].toString();
                program.format = row["format"].toString();
                program.prerequisites = row["prerequisites"].toString();
                program.curriculumOverview = row["curriculum_overview"].toString();
                program.outcomes = row["outcomes"].toString();
                program.totalCredits = row["total_credits"].toInt();
                program.isFeatured = row["is_featured"].toBool();

                programs.append(program);
            }

            if (!QCoreApplication::closingDown() && m_cacheEnabled) {
                m_programCache = programs;
            }

            if (callback && !QCoreApplication::closingDown()) {
                callback(programs);
            }
        }
        );
}

QVector<Course> CurriculumRepository::getCoursesByProgram(int programId)
{
    if (!QCoreApplication::closingDown() && m_cacheEnabled && m_courseCache.contains(programId)) {
        return m_courseCache[programId];
    }

    QVector<Course> courses;

    QString query = R"(
        SELECT c.*, cat.name as category_name
        FROM curriculum.course c
        JOIN curriculum.programcourse pc ON c.id = pc.course
        LEFT JOIN curriculum.category cat ON c.category = cat.id
        WHERE pc.program = $1 AND c.deleted_at IS NULL
        ORDER BY pc.order
    )";

    auto results = DatabaseManager::instance().executeQuery(query, {programId});

    for (const auto& row : results) {
        Course course;
        course.id = row["id"].toInt();
        course.title = row["title"].toString();
        course.slug = row["slug"].toString();
        course.description = row["description"].toString();
        course.courseType = row["course_type"].toString();
        course.categoryId = row["category"].toInt();
        course.categoryName = row["category_name"].toString();
        course.imageAssetUrl = row["image_asset"].toString();
        course.credits = row["credits"].toInt();
        course.isTopCourse = row["is_top_course"].toBool();

        courses.append(course);
    }

    if (!QCoreApplication::closingDown() && m_cacheEnabled) {
        m_courseCache[programId] = courses;
    }

    return courses;
}

Course CurriculumRepository::getCourseById(int courseId)
{
    QString query = R"(
        SELECT c.*, cat.name as category_name
        FROM curriculum.course c
        LEFT JOIN curriculum.category cat ON c.category = cat.id
        WHERE c.id = $1 AND c.deleted_at IS NULL
    )";

    auto results = DatabaseManager::instance().executeQuery(query, {courseId});

    if (!results.isEmpty()) {
        const auto& row = results.first();
        Course course;
        course.id = row["id"].toInt();
        course.title = row["title"].toString();
        course.slug = row["slug"].toString();
        course.description = row["description"].toString();
        course.courseType = row["course_type"].toString();
        course.categoryId = row["category"].toInt();
        course.categoryName = row["category_name"].toString();
        course.imageAssetUrl = row["image_asset"].toString();
        course.credits = row["credits"].toInt();
        course.isTopCourse = row["is_top_course"].toBool();
        return course;
    }

    return Course();
}

QVector<Lesson> CurriculumRepository::getLessonsByCourse(int courseId)
{
    QVector<Lesson> lessons;

    QString query = R"(
        SELECT * FROM curriculum.lesson
        WHERE course = $1 AND status = 'published'
        ORDER BY "order"
    )";

    auto results = DatabaseManager::instance().executeQuery(query, {courseId});

    for (const auto& row : results) {
        Lesson lesson;
        lesson.id = row["id"].toInt();
        lesson.courseId = row["course"].toInt();
        lesson.slug = row["slug"].toString();
        lesson.title = row["title"].toString();
        lesson.description = row["description"].toString();
        lesson.order = row["order"].toInt();
        lesson.prerequisiteId = row["prerequisite"].toInt();

        QString objectives = row["objectives"].toString();
        if (!objectives.isEmpty()) {
            lesson.objectives = objectives.split('\n');
        }

        lesson.status = row["status"].toString();
        lesson.publishedAt = row["published_at"].toDateTime();
        lesson.coverAssetUrl = row["cover_asset"].toString();
        lesson.estimatedMinutes = row["estimated_minutes"].toInt();
        lesson.createdAt = row["created_at"].toDateTime();
        lesson.updatedAt = row["updated_at"].toDateTime();

        lessons.append(lesson);
    }

    return lessons;
}

Lesson CurriculumRepository::getLessonById(int lessonId)
{
    if (!QCoreApplication::closingDown() && m_cacheEnabled && m_lessonCache.contains(lessonId)) {
        return m_lessonCache[lessonId];
    }

    QString query = R"(
        SELECT * FROM curriculum.lesson
        WHERE id = $1
    )";

    auto results = DatabaseManager::instance().executeQuery(query, {lessonId});

    if (!results.isEmpty()) {
        const auto& row = results.first();
        Lesson lesson;
        lesson.id = row["id"].toInt();
        lesson.courseId = row["course"].toInt();
        lesson.slug = row["slug"].toString();
        lesson.title = row["title"].toString();
        lesson.description = row["description"].toString();
        lesson.order = row["order"].toInt();
        lesson.prerequisiteId = row["prerequisite"].toInt();

        QString objectives = row["objectives"].toString();
        if (!objectives.isEmpty()) {
            lesson.objectives = objectives.split('\n');
        }

        lesson.status = row["status"].toString();
        lesson.publishedAt = row["published_at"].toDateTime();
        lesson.coverAssetUrl = row["cover_asset"].toString();
        lesson.estimatedMinutes = row["estimated_minutes"].toInt();

        // Load content blocks
        lesson.contentBlocks = getContentBlocksByLesson(lessonId);

        if (!QCoreApplication::closingDown() && m_cacheEnabled) {
            m_lessonCache[lessonId] = lesson;
        }

        return lesson;
    }

    return Lesson();
}

QVector<ContentBlock> CurriculumRepository::getContentBlocksByLesson(int lessonId)
{
    QVector<ContentBlock> blocks;

    QString query = R"(
        SELECT * FROM curriculum.lesson_content_block
        WHERE lesson = $1
        ORDER BY "order"
    )";

    auto results = DatabaseManager::instance().executeQuery(query, {lessonId});

    for (const auto& row : results) {
        ContentBlock block;
        block.id = QString::number(row["id"].toInt());
        block.type = row["block_type"].toString();
        block.title = row["title"].toString();
        block.content = row["content_data"].toString();
        block.order = row["order"].toInt();

        QByteArray metadataBytes = row["content_data"].toByteArray();
        if (!metadataBytes.isEmpty()) {
            QJsonDocument doc = QJsonDocument::fromJson(metadataBytes);
            if (!doc.isNull()) {
                block.metadata = doc.object();
            }
        }

        blocks.append(block);
    }

    return blocks;
}

void CurriculumRepository::loadLessonsByCourseAsync(int courseId, std::function<void(const QVector<Lesson>&)> callback)
{
    if (QCoreApplication::closingDown()) {
        return;
    }

    DatabaseManager::instance().executeAsync(
        R"(
            SELECT * FROM curriculum.lesson
            WHERE course = $1 AND status = 'published'
            ORDER BY "order"
        )",
        {courseId},
        [callback](const QList<QMap<QString, QVariant>>& results) {
            if (QCoreApplication::closingDown()) return;

            QVector<Lesson> lessons;

            for (const auto& row : results) {
                Lesson lesson;
                lesson.id = row["id"].toInt();
                lesson.courseId = row["course"].toInt();
                lesson.slug = row["slug"].toString();
                lesson.title = row["title"].toString();
                lesson.description = row["description"].toString();
                lesson.order = row["order"].toInt();
                lesson.estimatedMinutes = row["estimated_minutes"].toInt();

                lessons.append(lesson);
            }

            if (callback && !QCoreApplication::closingDown()) {
                callback(lessons);
            }
        }
        );
}

void CurriculumRepository::loadLessonByIdAsync(int lessonId, std::function<void(const Lesson&)> callback)
{
    if (QCoreApplication::closingDown()) {
        return;
    }

    DatabaseManager::instance().executeAsync(
        R"(
            SELECT * FROM curriculum.lesson
            WHERE id = $1
        )",
        {lessonId},
        [this, callback](const QList<QMap<QString, QVariant>>& results) {
            if (QCoreApplication::closingDown()) return;

            if (!results.isEmpty()) {
                const auto& row = results.first();
                Lesson lesson;
                lesson.id = row["id"].toInt();
                lesson.courseId = row["course"].toInt();
                lesson.slug = row["slug"].toString();
                lesson.title = row["title"].toString();
                lesson.description = row["description"].toString();
                lesson.order = row["order"].toInt();
                lesson.estimatedMinutes = row["estimated_minutes"].toInt();

                // Load content blocks asynchronously
                auto callbackCopy = callback;
                loadContentBlocksAsync(lesson.id, [lesson, callbackCopy](const QVector<ContentBlock>& blocks) {
                    if (QCoreApplication::closingDown()) return;

                    Lesson lessonWithBlocks = lesson;
                    lessonWithBlocks.contentBlocks = blocks;
                    if (callbackCopy) {
                        callbackCopy(lessonWithBlocks);
                    }
                });
            } else if (callback && !QCoreApplication::closingDown()) {
                callback(Lesson());
            }
        }
        );
}

void CurriculumRepository::loadContentBlocksAsync(int lessonId, std::function<void(const QVector<ContentBlock>&)> callback)
{
    if (QCoreApplication::closingDown()) {
        return;
    }

    DatabaseManager::instance().executeAsync(
        R"(
            SELECT * FROM curriculum.lesson_content_block
            WHERE lesson = $1
            ORDER BY "order"
        )",
        {lessonId},
        [callback](const QList<QMap<QString, QVariant>>& results) {
            if (QCoreApplication::closingDown()) return;

            QVector<ContentBlock> blocks;

            for (const auto& row : results) {
                ContentBlock block;
                block.id = QString::number(row["id"].toInt());
                block.type = row["block_type"].toString();
                block.title = row["title"].toString();
                block.order = row["order"].toInt();

                QByteArray metadataBytes = row["content_data"].toByteArray();
                if (!metadataBytes.isEmpty()) {
                    QJsonDocument doc = QJsonDocument::fromJson(metadataBytes);
                    if (!doc.isNull()) {
                        block.metadata = doc.object();
                        block.content = block.metadata["content"].toString();
                        block.assetUrl = block.metadata["assetUrl"].toString();
                    }
                }

                blocks.append(block);
            }

            if (callback && !QCoreApplication::closingDown()) {
                callback(blocks);
            }
        }
        );
}

void CurriculumRepository::loadCoursesByProgramAsync(int programId, std::function<void(const QVector<Course>&)> callback)
{
    if (QCoreApplication::closingDown()) {
        return;
    }

    // Check cache first
    if (!QCoreApplication::closingDown() && m_cacheEnabled && m_courseCache.contains(programId)) {
        if (callback) callback(m_courseCache[programId]);
        return;
    }

    QString query = R"(
        SELECT c.*, cat.name as category_name
        FROM curriculum.course c
        JOIN curriculum.programcourse pc ON c.id = pc.course
        LEFT JOIN curriculum.category cat ON c.category = cat.id
        WHERE pc.program = $1 AND c.deleted_at IS NULL
        ORDER BY pc.order
    )";

    auto callbackCopy = callback;
    DatabaseManager::instance().executeAsync(query, {programId},
                                             [this, programId, callbackCopy](const QList<QMap<QString, QVariant>>& results) {
                                                 if (QCoreApplication::closingDown()) return;

                                                 QVector<Course> courses;

                                                 for (const auto& row : results) {
                                                     Course course;
                                                     course.id = row["id"].toInt();
                                                     course.title = row["title"].toString();
                                                     course.slug = row["slug"].toString();
                                                     course.description = row["description"].toString();
                                                     course.courseType = row["course_type"].toString();
                                                     course.categoryId = row["category"].toInt();
                                                     course.categoryName = row["category_name"].toString();
                                                     course.imageAssetUrl = row["image_asset"].toString();
                                                     course.credits = row["credits"].toInt();
                                                     course.isTopCourse = row["is_top_course"].toBool();

                                                     courses.append(course);
                                                 }

                                                 if (!QCoreApplication::closingDown() && m_cacheEnabled) {
                                                     m_courseCache[programId] = courses;
                                                 }

                                                 if (callbackCopy && !QCoreApplication::closingDown()) {
                                                     callbackCopy(courses);
                                                 }
                                             }
                                             );
}
