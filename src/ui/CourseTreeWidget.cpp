#include "CourseTreeWidget.h"
#include <QHeaderView>
#include <QMouseEvent>
#include <QMenu>
#include <QAction>
#include <QDebug>

CourseTreeWidget::CourseTreeWidget(QWidget* parent)
    : QTreeWidget(parent)
{
    setHeaderHidden(true);
    setAlternatingRowColors(true);
    setIndentation(20);
    setExpandsOnDoubleClick(false);
    setSelectionMode(QAbstractItemView::SingleSelection);

    // Load icons
    m_completedIcon = QIcon(":/icons/complete.svg");
    m_inProgressIcon = QIcon(":/icons/progress.svg");
    m_notStartedIcon = QIcon(":/icons/not-started.svg");
    m_bookmarkIcon = QIcon(":/icons/bookmark.svg");

    connect(this, &QTreeWidget::itemClicked, this, &CourseTreeWidget::onItemClicked);
}

void CourseTreeWidget::setPrograms(const QVector<Program>& programs)
{
    m_programs = programs;
    clear();
    m_lessonItems.clear();

    for (const auto& program : programs) {
        addProgramToTree(program);
    }

    expandAll();
    applyFilter();
}

void CourseTreeWidget::addProgramToTree(const Program& program)
{
    QTreeWidgetItem* programItem = new QTreeWidgetItem(this);
    programItem->setText(0, program.title);
    programItem->setData(0, Qt::UserRole, "program");
    programItem->setData(0, Qt::UserRole + 1, program.id);
    programItem->setIcon(0, QIcon(":/icons/program.svg"));

    QFont programFont = programItem->font(0);
    programFont.setBold(true);
    programItem->setFont(0, programFont);

    for (const auto& course : program.courses) {
        addCourseToTree(programItem, course);
    }
}

void CourseTreeWidget::addCourseToTree(QTreeWidgetItem* parentItem, const Course& course)
{
    QTreeWidgetItem* courseItem = new QTreeWidgetItem(parentItem);
    courseItem->setText(0, course.title);
    courseItem->setData(0, Qt::UserRole, "course");
    courseItem->setData(0, Qt::UserRole + 1, course.id);
    courseItem->setIcon(0, QIcon(":/icons/course.svg"));

    QFont courseFont = courseItem->font(0);
    courseFont.setBold(true);
    courseItem->setFont(0, courseFont);

    // Calculate course progress
    int completed = 0;
    int total = course.lessons.size();
    for (const auto& lesson : course.lessons) {
        QString lessonId = QString::number(lesson.id);
        if (m_completedLessons.contains(lessonId)) {
            completed++;
        }
    }

    if (total > 0) {
        int progress = (completed * 100) / total;
        courseItem->setText(0, QString("%1 (%2% complete)").arg(course.title).arg(progress));
    }

    for (const auto& lesson : course.lessons) {
        addLessonToTree(courseItem, lesson);
    }
}

void CourseTreeWidget::addLessonToTree(QTreeWidgetItem* parentItem, const Lesson& lesson)
{
    QTreeWidgetItem* lessonItem = new QTreeWidgetItem(parentItem);
    QString lessonId = QString::number(lesson.id);
    lessonItem->setText(0, lesson.title);
    lessonItem->setData(0, Qt::UserRole, "lesson");
    lessonItem->setData(0, Qt::UserRole + 1, lesson.id);
    lessonItem->setData(0, Qt::UserRole + 2, lessonId);

    // Set icon based on status
    if (m_completedLessons.contains(lessonId)) {
        lessonItem->setIcon(0, m_completedIcon);
        lessonItem->setText(0, "✓ " + lesson.title);
    } else if (lessonId == m_currentLessonId) {
        lessonItem->setIcon(0, m_inProgressIcon);
        lessonItem->setText(0, "▶ " + lesson.title);
    } else {
        lessonItem->setIcon(0, m_notStartedIcon);
        lessonItem->setText(0, "○ " + lesson.title);
    }

    // Add duration if available
    if (lesson.estimatedMinutes > 0) {
        lessonItem->setText(0, lessonItem->text(0) + QString(" (%1 min)").arg(lesson.estimatedMinutes));
    }

    // Store reference
    m_lessonItems[lessonId] = lessonItem;
}

void CourseTreeWidget::updateLessonStatus(const QString& lessonId, bool completed)
{
    if (completed) {
        m_completedLessons.insert(lessonId);
    } else {
        m_completedLessons.remove(lessonId);
    }

    QTreeWidgetItem* item = findLessonItem(lessonId);
    if (item) {
        if (completed) {
            item->setIcon(0, m_completedIcon);
            QString text = item->text(0);
            if (!text.startsWith("✓")) {
                item->setText(0, "✓ " + text);
            }
        } else {
            item->setIcon(0, m_notStartedIcon);
            QString text = item->text(0);
            if (text.startsWith("✓")) {
                item->setText(0, text.mid(2));
            }
        }
    }
}

void CourseTreeWidget::setCurrentLesson(const QString& lessonId)
{
    // Clear previous current lesson indicator
    if (!m_currentLessonId.isEmpty()) {
        QTreeWidgetItem* oldItem = findLessonItem(m_currentLessonId);
        if (oldItem) {
            QString text = oldItem->text(0);
            if (text.startsWith("▶")) {
                text = "○ " + text.mid(2);
                oldItem->setText(0, text);
            }
            if (m_completedLessons.contains(m_currentLessonId)) {
                oldItem->setIcon(0, m_completedIcon);
            } else {
                oldItem->setIcon(0, m_notStartedIcon);
            }
        }
    }

    m_currentLessonId = lessonId;

    // Set new current lesson indicator
    QTreeWidgetItem* newItem = findLessonItem(lessonId);
    if (newItem) {
        QString text = newItem->text(0);
        if (text.startsWith("✓")) {
            text = "▶ " + text.mid(2);
        } else if (text.startsWith("○")) {
            text = "▶ " + text.mid(2);
        } else {
            text = "▶ " + text;
        }
        newItem->setText(0, text);
        newItem->setIcon(0, m_inProgressIcon);

        expandAllParents(newItem);
        scrollToItem(newItem);
    }
}

void CourseTreeWidget::filterLessons(const QString& searchText)
{
    m_currentFilter = searchText;
    applyFilter();
}

void CourseTreeWidget::showBookmarkedOnly(bool show)
{
    m_showBookmarkedOnly = show;
    applyFilter();
}

void CourseTreeWidget::toggleBookmark(const QString& lessonId)
{
    if (m_bookmarkedLessons.contains(lessonId)) {
        m_bookmarkedLessons.remove(lessonId);
    } else {
        m_bookmarkedLessons.insert(lessonId);
    }

    emit bookmarkToggled(lessonId, m_bookmarkedLessons.contains(lessonId));
    applyFilter();
}

void CourseTreeWidget::applyFilter()
{
    for (int i = 0; i < topLevelItemCount(); ++i) {
        QTreeWidgetItem* programItem = topLevelItem(i);
        bool programVisible = false;

        for (int j = 0; j < programItem->childCount(); ++j) {
            QTreeWidgetItem* courseItem = programItem->child(j);
            bool courseVisible = false;

            for (int k = 0; k < courseItem->childCount(); ++k) {
                QTreeWidgetItem* lessonItem = courseItem->child(k);
                bool lessonVisible = true;

                // Apply search filter
                if (!m_currentFilter.isEmpty()) {
                    QString lessonText = lessonItem->text(0);
                    lessonVisible = lessonText.contains(m_currentFilter, Qt::CaseInsensitive);
                }

                // Apply bookmark filter
                if (lessonVisible && m_showBookmarkedOnly) {
                    QString lessonId = lessonItem->data(0, Qt::UserRole + 2).toString();
                    lessonVisible = m_bookmarkedLessons.contains(lessonId);
                }

                lessonItem->setHidden(!lessonVisible);
                if (lessonVisible) {
                    courseVisible = true;
                }
            }

            courseItem->setHidden(!courseVisible);
            if (courseVisible) {
                programVisible = true;
            }
        }

        programItem->setHidden(!programVisible);
    }
}

void CourseTreeWidget::onItemClicked(QTreeWidgetItem* item, int column)
{
    if (!item) return;

    QString type = item->data(0, Qt::UserRole).toString();
    if (type == "lesson") {
        QString lessonId = QString::number(item->data(0, Qt::UserRole + 1).toInt());
        emit lessonSelected(lessonId);
    } else if (type == "course") {
        // Toggle expansion on course click
        item->setExpanded(!item->isExpanded());
    } else if (type == "program") {
        // Toggle expansion on program click
        item->setExpanded(!item->isExpanded());
    }
}

void CourseTreeWidget::mousePressEvent(QMouseEvent* event)
{
    QTreeWidget::mousePressEvent(event);
}

void CourseTreeWidget::contextMenuEvent(QContextMenuEvent* event)
{
    QTreeWidgetItem* item = itemAt(event->pos());
    if (!item) return;

    QString type = item->data(0, Qt::UserRole).toString();
    if (type != "lesson") return;

    QString lessonId = item->data(0, Qt::UserRole + 2).toString();

    QMenu menu(this);
    QAction* bookmarkAction = menu.addAction(m_bookmarkIcon,
                                             m_bookmarkedLessons.contains(lessonId) ? "Remove Bookmark" : "Add Bookmark");

    connect(bookmarkAction, &QAction::triggered, [this, lessonId]() {
        toggleBookmark(lessonId);
    });

    menu.exec(event->globalPos());
}

QTreeWidgetItem* CourseTreeWidget::findLessonItem(const QString& lessonId)
{
    return m_lessonItems.value(lessonId, nullptr);
}

void CourseTreeWidget::expandAllParents(QTreeWidgetItem* item)
{
    if (!item) return;

    QTreeWidgetItem* parent = item->parent();
    while (parent) {
        parent->setExpanded(true);
        parent = parent->parent();
    }
}
