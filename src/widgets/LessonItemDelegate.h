#ifndef LESSONITEMDELEGATE_H
#define LESSONITEMDELEGATE_H

#include <QStyledItemDelegate>
#include <QPainter>
#include <QFontMetrics>

struct LessonItemData {
    QString title;
    QString description;
    QString status; // completed, in_progress, not_started
    int estimatedMinutes;
    int progress; // 0-100
    bool isBookmarked;
    bool hasPrerequisite;
};

class LessonItemDelegate : public QStyledItemDelegate
{
    Q_OBJECT

public:
    explicit LessonItemDelegate(QObject* parent = nullptr);

    void paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override;
    QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const override;

    // Custom roles for lesson data
    enum LessonRoles {
        TitleRole = Qt::UserRole + 1,
        DescriptionRole,
        StatusRole,
        EstimatedMinutesRole,
        ProgressRole,
        BookmarkedRole,
        PrerequisiteRole
    };

    void setShowDescription(bool show) { m_showDescription = show; }
    void setShowDuration(bool show) { m_showDuration = show; }
    void setShowProgress(bool show) { m_showProgress = show; }

private:
    void drawLessonItem(QPainter* painter, const QStyleOptionViewItem& option,
                        const LessonItemData& data) const;
    void drawStatusIcon(QPainter* painter, const QRect& rect, const QString& status) const;
    void drawBookmarkIcon(QPainter* painter, const QRect& rect, bool bookmarked) const;
    void drawProgressRing(QPainter* painter, const QRect& rect, int progress) const;

    bool m_showDescription = true;
    bool m_showDuration = true;
    bool m_showProgress = true;

    static constexpr int ICON_SIZE = 24;
    static constexpr int PADDING = 8;
    static constexpr int SPACING = 4;
};

#endif // LESSONITEMDELEGATE_H
