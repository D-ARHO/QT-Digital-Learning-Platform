#include "CurriculumRepository.h"
#include "core/DatabaseManager.h"
#include <QDebug>

CurriculumRepository::CurriculumRepository(QObject* parent)
    : QObject(parent)
{
}

CurriculumRepository::~CurriculumRepository()
{
}

CurriculumRepository& CurriculumRepository::instance()
{
    static CurriculumRepository repository;
    return repository;
}

QVector<Program> CurriculumRepository::getAllPrograms()
{
    if (m_cacheEnabled && !m_programCache.isEmpty()) {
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

    QSqlQuery result = DatabaseManager::instance().executeQuery(query);

    while (result.next()) {
        Program program;
        program.id = result.value("id").toInt();
        program.title = result.value("title").toString();
        program.slug = result.value("slug").toString();
        program.imageAssetUrl = result.value("image_asset").toString();
        program.description = result.value("description").toString();
        program.categoryId = result.value("category").toInt();
        program.categoryName = result.value("category_name").toString();
        program.level = result.value("level").toString();
        program.format = result.value("format").toString();
        program.prerequisites = result.value("prerequisites").toString();
        program.curriculumOverview = result.value("curriculum_overview").toString();
        program.outcomes = result.value("outcomes").toString();
        program.totalCredits = result.value("total_credits").toInt();
        program.isFeatured = result.value("is_featured").toBool();
        program.createdAt = result.value("created_at").toDateTime();
        program.updatedAt = result.value("updated_at").toDateTime();

        programs.append(program);
    }

    if (m_cacheEnabled) {
        m_programCache = programs;
    }

    return programs;
}

Program CurriculumRepository::getProgramById(int programId)
{
    for (const auto& program : m_programCache) {
        if (program.id == programId) {
            return program;
        }
    }

    QString query = R"(
        SELECT p.*, c.name as category_name
        FROM curriculum.program p
        LEFT JOIN curriculum.category c ON p.category = c.id
        WHERE p.id = $1 AND p.deleted_at IS NULL
    )";

    QSqlQuery result = DatabaseManager::instance().executeQuery(query, {programId});

    if (result.next()) {
        Program program;
        program.id = result.value("id").toInt();
        program.title = result.value("title").toString();
        program.slug = result.value("slug").toString();
        program.imageAssetUrl = result.value("image_asset").toString();
        program.description = result.value("description").toString();
        program.categoryId = result.value("category").toInt();
        program.categoryName = result.value("category_name").toString();
        program.level = result.value("level").toString();
        program.format = result.value("format").toString();
        program.prerequisites = result.value("prerequisites").toString();
        program.curriculumOverview = result.value("curriculum_overview").toString();
        program.outcomes = result.value("outcomes").toString();
        program.totalCredits = result.value("total_credits").toInt();
        program.isFeatured = result.value("is_featured").toBool();
        return program;
    }

    return Program();
}

void CurriculumRepository::loadAllProgramsAsync(std::function<void(const QVector<Program>&)> callback)
{
    DatabaseManager::instance().executeAsync(
        R"(
            SELECT p.*, c.name as category_name
            FROM curriculum.program p
            LEFT JOIN curriculum.category c ON p.category = c.id
            WHERE p.deleted_at IS NULL
            ORDER BY p.title
        )",
        {},
        [this, callback](QSqlQuery& result) {
            QVector<Program> programs;

            while (result.next()) {
                Program program;
                program.id = result.value("id").toInt();
                program.title = result.value("title").toString();
                program.slug = result.value("slug").toString();
                program.imageAssetUrl = result.value("image_asset").toString();
                program.description = result.value("description").toString();
                program.categoryId = result.value("category").toInt();
                program.categoryName = result.value("category_name").toString();
                program.level = result.value("level").toString();
                program.format = result.value("format").toString();
                program.prerequisites = result.value("prerequisites").toString();
                program.curriculumOverview = result.value("curriculum_overview").toString();
                program.outcomes = result.value("outcomes").toString();
                program.totalCredits = result.value("total_credits").toInt();
                program.isFeatured = result.value("is_featured").toBool();

                programs.append(program);
            }

            if (m_cacheEnabled) {
                m_programCache = programs;
            }

            if (callback) {
                callback(programs);
            }
        }
        );
}

QVector<Course> CurriculumRepository::getCoursesByProgram(int programId)
{
    if (m_cacheEnabled && m_courseCache.contains(programId)) {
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

    QSqlQuery result = DatabaseManager::instance().executeQuery(query, {programId});

    while (result.next()) {
        Course course;
        course.id = result.value("id").toInt();
        course.title = result.value("title").toString();
        course.slug = result.value("slug").toString();
        course.description = result.value("description").toString();
        course.courseType = result.value("course_type").toString();
        course.categoryId = result.value("category").toInt();
        course.categoryName = result.value("category_name").toString();
        course.imageAssetUrl = result.value("image_asset").toString();
        course.credits = result.value("credits").toInt();
        course.isTopCourse = result.value("is_top_course").toBool();

        courses.append(course);
    }

    if (m_cacheEnabled) {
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

    QSqlQuery result = DatabaseManager::instance().executeQuery(query, {courseId});

    if (result.next()) {
        Course course;
        course.id = result.value("id").toInt();
        course.title = result.value("title").toString();
        course.slug = result.value("slug").toString();
        course.description = result.value("description").toString();
        course.courseType = result.value("course_type").toString();
        course.categoryId = result.value("category").toInt();
        course.categoryName = result.value("category_name").toString();
        course.imageAssetUrl = result.value("image_asset").toString();
        course.credits = result.value("credits").toInt();
        course.isTopCourse = result.value("is_top_course").toBool();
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

    QSqlQuery result = DatabaseManager::instance().executeQuery(query, {courseId});

    while (result.next()) {
        Lesson lesson;
        lesson.id = result.value("id").toInt();
        lesson.courseId = result.value("course").toInt();
        lesson.slug = result.value("slug").toString();
        lesson.title = result.value("title").toString();
        lesson.description = result.value("description").toString();
        lesson.order = result.value("order").toInt();
        lesson.prerequisiteId = result.value("prerequisite").toInt();

        QString objectives = result.value("objectives").toString();
        if (!objectives.isEmpty()) {
            lesson.objectives = objectives.split('\n');
        }

        lesson.status = result.value("status").toString();
        lesson.publishedAt = result.value("published_at").toDateTime();
        lesson.coverAssetUrl = result.value("cover_asset").toString();
        lesson.estimatedMinutes = result.value("estimated_minutes").toInt();
        lesson.createdAt = result.value("created_at").toDateTime();
        lesson.updatedAt = result.value("updated_at").toDateTime();

        lessons.append(lesson);
    }

    return lessons;
}

Lesson CurriculumRepository::getLessonById(int lessonId)
{
    if (m_cacheEnabled && m_lessonCache.contains(lessonId)) {
        return m_lessonCache[lessonId];
    }

    QString query = R"(
        SELECT * FROM curriculum.lesson
        WHERE id = $1
    )";

    QSqlQuery result = DatabaseManager::instance().executeQuery(query, {lessonId});

    if (result.next()) {
        Lesson lesson;
        lesson.id = result.value("id").toInt();
        lesson.courseId = result.value("course").toInt();
        lesson.slug = result.value("slug").toString();
        lesson.title = result.value("title").toString();
        lesson.description = result.value("description").toString();
        lesson.order = result.value("order").toInt();
        lesson.prerequisiteId = result.value("prerequisite").toInt();

        QString objectives = result.value("objectives").toString();
        if (!objectives.isEmpty()) {
            lesson.objectives = objectives.split('\n');
        }

        lesson.status = result.value("status").toString();
        lesson.publishedAt = result.value("published_at").toDateTime();
        lesson.coverAssetUrl = result.value("cover_asset").toString();
        lesson.estimatedMinutes = result.value("estimated_minutes").toInt();

        // Load content blocks
        lesson.contentBlocks = getContentBlocksByLesson(lessonId);

        if (m_cacheEnabled) {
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

    QSqlQuery result = DatabaseManager::instance().executeQuery(query, {lessonId});

    while (result.next()) {
        ContentBlock block;
        block.id = QString::number(result.value("id").toInt());
        block.type = result.value("block_type").toString();
        block.title = result.value("title").toString();
        block.content = result.value("content_data").toString();
        block.order = result.value("order").toInt();

        QByteArray metadataBytes = result.value("content_data").toByteArray();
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
    DatabaseManager::instance().executeAsync(
        R"(
            SELECT * FROM curriculum.lesson
            WHERE course = $1 AND status = 'published'
            ORDER BY "order"
        )",
        {courseId},
        [callback](QSqlQuery& result) {
            QVector<Lesson> lessons;

            while (result.next()) {
                Lesson lesson;
                lesson.id = result.value("id").toInt();
                lesson.courseId = result.value("course").toInt();
                lesson.slug = result.value("slug").toString();
                lesson.title = result.value("title").toString();
                lesson.description = result.value("description").toString();
                lesson.order = result.value("order").toInt();
                lesson.estimatedMinutes = result.value("estimated_minutes").toInt();

                lessons.append(lesson);
            }

            if (callback) {
                callback(lessons);
            }
        }
        );
}

void CurriculumRepository::loadLessonByIdAsync(int lessonId, std::function<void(const Lesson&)> callback)
{
    DatabaseManager::instance().executeAsync(
        R"(
            SELECT * FROM curriculum.lesson
            WHERE id = $1
        )",
        {lessonId},
        [this, callback](QSqlQuery& result) {
            if (result.next()) {
                Lesson lesson;
                lesson.id = result.value("id").toInt();
                lesson.courseId = result.value("course").toInt();
                lesson.slug = result.value("slug").toString();
                lesson.title = result.value("title").toString();
                lesson.description = result.value("description").toString();
                lesson.order = result.value("order").toInt();
                lesson.estimatedMinutes = result.value("estimated_minutes").toInt();

                // Load content blocks asynchronously
                loadContentBlocksAsync(lesson.id, [lesson, callback](const QVector<ContentBlock>& blocks) {
                    Lesson lessonWithBlocks = lesson;
                    lessonWithBlocks.contentBlocks = blocks;
                    if (callback) {
                        callback(lessonWithBlocks);
                    }
                });
            } else if (callback) {
                callback(Lesson());
            }
        }
        );
}

void CurriculumRepository::loadContentBlocksAsync(int lessonId, std::function<void(const QVector<ContentBlock>&)> callback)
{
    DatabaseManager::instance().executeAsync(
        R"(
            SELECT * FROM curriculum.lesson_content_block
            WHERE lesson = $1
            ORDER BY "order"
        )",
        {lessonId},
        [callback](QSqlQuery& result) {
            QVector<ContentBlock> blocks;

            while (result.next()) {
                ContentBlock block;
                block.id = QString::number(result.value("id").toInt());
                block.type = result.value("block_type").toString();
                block.title = result.value("title").toString();
                block.order = result.value("order").toInt();

                QByteArray metadataBytes = result.value("content_data").toByteArray();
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

            if (callback) {
                callback(blocks);
            }
        }
        );
}

void CurriculumRepository::loadCoursesByProgramAsync(int programId, std::function<void(const QVector<Course>&)> callback)
{
    // Check cache first
    if (m_cacheEnabled && m_courseCache.contains(programId)) {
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

    DatabaseManager::instance().executeAsync(query, {programId},
                                             [this, programId, callback](QSqlQuery& result) {
                                                 QVector<Course> courses;

                                                 while (result.next()) {
                                                     Course course;
                                                     course.id = result.value("id").toInt();
                                                     course.title = result.value("title").toString();
                                                     course.slug = result.value("slug").toString();
                                                     course.description = result.value("description").toString();
                                                     course.courseType = result.value("course_type").toString();
                                                     course.categoryId = result.value("category").toInt();
                                                     course.categoryName = result.value("category_name").toString();
                                                     course.imageAssetUrl = result.value("image_asset").toString();
                                                     course.credits = result.value("credits").toInt();
                                                     course.isTopCourse = result.value("is_top_course").toBool();

                                                     courses.append(course);
                                                 }

                                                 if (m_cacheEnabled) {
                                                     m_courseCache[programId] = courses;
                                                 }

                                                 if (callback) {
                                                     callback(courses);
                                                 }
                                             }
                                             );
}
