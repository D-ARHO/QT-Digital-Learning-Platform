#ifndef COURSETREEWIDGET_H
#define COURSETREEWIDGET_H

#include <QTreeWidget>
#include <QMap>
#include <QSet>
#include "models/curriculum/Program.h"

class CourseTreeWidget : public QTreeWidget
{
    Q_OBJECT

public:
    explicit CourseTreeWidget(QWidget* parent = nullptr);

    void setPrograms(const QVector<Program>& programs);
    void updateLessonStatus(const QString& lessonId, bool completed);
    void setCurrentLesson(const QString& lessonId);
    void filterLessons(const QString& searchText);
    void showBookmarkedOnly(bool show);
    void toggleBookmark(const QString& lessonId);

signals:
    void lessonSelected(const QString& lessonId);
    void bookmarkToggled(const QString& lessonId, bool bookmarked);

protected:
    void mousePressEvent(QMouseEvent* event) override;
    void contextMenuEvent(QContextMenuEvent* event) override;

private slots:
    void onItemClicked(QTreeWidgetItem* item, int column);

private:
    void populateTree();
    void addProgramToTree(const Program& program);
    void addCourseToTree(QTreeWidgetItem* parentItem, const Course& course);
    void addLessonToTree(QTreeWidgetItem* parentItem, const Lesson& lesson);
    QTreeWidgetItem* findLessonItem(const QString& lessonId);
    void expandAllParents(QTreeWidgetItem* item);
    void applyFilter();

    QMap<QString, QTreeWidgetItem*> m_lessonItems;
    QSet<QString> m_bookmarkedLessons;
    QSet<QString> m_completedLessons;
    QVector<Program> m_programs;
    QString m_currentLessonId;
    QString m_currentFilter;
    bool m_showBookmarkedOnly = false;
    QIcon m_completedIcon;
    QIcon m_inProgressIcon;
    QIcon m_notStartedIcon;
    QIcon m_bookmarkIcon;
};

#endif // COURSETREEWIDGET_H
