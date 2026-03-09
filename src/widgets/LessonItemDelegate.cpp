#include "LessonItemDelegate.h"
#include <QApplication>
#include <QPainterPath>
#include <QDateTime>

LessonItemDelegate::LessonItemDelegate(QObject* parent)
    : QStyledItemDelegate(parent)
{
}

void LessonItemDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    // Extract lesson data from model
    LessonItemData data;
    data.title = index.data(TitleRole).toString();
    data.description = index.data(DescriptionRole).toString();
    data.status = index.data(StatusRole).toString();
    data.estimatedMinutes = index.data(EstimatedMinutesRole).toInt();
    data.progress = index.data(ProgressRole).toInt();
    data.isBookmarked = index.data(BookmarkedRole).toBool();
    data.hasPrerequisite = index.data(PrerequisiteRole).toBool();

    // If no title, use display role
    if (data.title.isEmpty()) {
        data.title = index.data(Qt::DisplayRole).toString();
    }

    drawLessonItem(painter, option, data);
}

void LessonItemDelegate::drawLessonItem(QPainter* painter, const QStyleOptionViewItem& option,
                                        const LessonItemData& data) const
{
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);

    QRect rect = option.rect;
    QPalette palette = option.palette;

    // Draw selection/hover background
    if (option.state & QStyle::State_Selected) {
        painter->fillRect(rect, palette.highlight());
        painter->setPen(palette.highlightedText().color());
    } else if (option.state & QStyle::State_MouseOver) {
        painter->fillRect(rect, palette.alternateBase());
        painter->setPen(palette.text().color());
    } else {
        painter->fillRect(rect, palette.base());
        painter->setPen(palette.text().color());
    }

    // Draw left border for current lesson
    if (option.state & QStyle::State_HasFocus) {
        painter->fillRect(rect.left(), rect.top(), 3, rect.height(), QColor(13, 115, 119));
    }

    // Calculate layout
    int currentX = rect.left() + PADDING;
    int iconSize = ICON_SIZE;

    // Draw status icon
    QRect iconRect(currentX, rect.center().y() - iconSize/2, iconSize, iconSize);
    drawStatusIcon(painter, iconRect, data.status);
    currentX += iconSize + SPACING;

    // Draw bookmark icon if bookmarked
    if (data.isBookmarked) {
        QRect bookmarkRect(currentX, rect.center().y() - iconSize/2, iconSize, iconSize);
        drawBookmarkIcon(painter, bookmarkRect, true);
        currentX += iconSize + SPACING;
    }

    // Draw prerequisite warning
    if (data.hasPrerequisite) {
        QRect prereqRect(currentX, rect.center().y() - iconSize/2, iconSize, iconSize);
        painter->setPen(QColor(231, 76, 60)); // Red color
        painter->drawText(prereqRect, Qt::AlignCenter, "⚠");
        currentX += iconSize + SPACING;
    }

    // Text area
    int textWidth = rect.width() - currentX - PADDING - (m_showProgress ? 60 : 0);
    QRect textRect(currentX, rect.top() + PADDING/2, textWidth, rect.height() - PADDING);

    // Draw title
    QFont titleFont = painter->font();
    titleFont.setBold(true);
    painter->setFont(titleFont);
    painter->drawText(textRect, Qt::AlignLeft | Qt::AlignTop, data.title);

    // Draw description
    if (m_showDescription && !data.description.isEmpty()) {
        QFont descFont = painter->font();
        descFont.setBold(false);
        descFont.setPointSize(descFont.pointSize() - 1);
        painter->setFont(descFont);
        painter->setPen(palette.color(QPalette::Disabled, QPalette::Text));

        QRect descRect(textRect.left(), textRect.top() + 20, textRect.width(), 20);
        QString description = data.description;
        QFontMetrics fm(descFont);
        description = fm.elidedText(description, Qt::ElideRight, descRect.width());
        painter->drawText(descRect, Qt::AlignLeft | Qt::AlignTop, description);
    }

    // Draw duration
    if (m_showDuration && data.estimatedMinutes > 0) {
        painter->setPen(QColor(13, 115, 119));
        QRect durationRect(textRect.left(), textRect.bottom() - 20, textRect.width(), 20);
        painter->drawText(durationRect, Qt::AlignLeft | Qt::AlignBottom,
                          QString("⏱️ %1 min").arg(data.estimatedMinutes));
    }

    // Draw progress ring
    if (m_showProgress && data.progress > 0) {
        QRect progressRect(rect.right() - 50, rect.center().y() - 20, 40, 40);
        drawProgressRing(painter, progressRect, data.progress);
    }

    painter->restore();
}

void LessonItemDelegate::drawStatusIcon(QPainter* painter, const QRect& rect, const QString& status) const
{
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);

    QRect iconRect = rect.adjusted(2, 2, -2, -2);

    if (status == "completed") {
        // Draw green checkmark
        painter->setBrush(QColor(46, 204, 113));
        painter->setPen(Qt::NoPen);
        painter->drawEllipse(iconRect);

        // Draw checkmark
        painter->setPen(QPen(Qt::white, 2));
        QPoint points[] = {
            QPoint(iconRect.left() + 6, iconRect.center().y()),
            QPoint(iconRect.center().x() - 2, iconRect.bottom() - 6),
            QPoint(iconRect.right() - 4, iconRect.top() + 6)
        };
        painter->drawPolyline(points, 3);

    } else if (status == "in_progress") {
        // Draw orange half-circle
        painter->setBrush(QColor(243, 156, 18));
        painter->setPen(Qt::NoPen);
        painter->drawPie(iconRect, 90 * 16, 180 * 16);

    } else if (status == "locked") {
        // Draw gray lock
        painter->setBrush(QColor(149, 165, 166));
        painter->setPen(Qt::NoPen);
        painter->drawRoundedRect(iconRect.adjusted(4, 6, -4, -2), 2, 2);
        painter->drawEllipse(iconRect.adjusted(6, 0, -6, -8));

    } else {
        // Draw gray circle for not started
        painter->setBrush(QColor(189, 195, 199));
        painter->setPen(Qt::NoPen);
        painter->drawEllipse(iconRect);
    }

    painter->restore();
}

void LessonItemDelegate::drawBookmarkIcon(QPainter* painter, const QRect& rect, bool bookmarked) const
{
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);

    QRect iconRect = rect.adjusted(2, 2, -2, -2);

    if (bookmarked) {
        // Draw filled bookmark
        painter->setBrush(QColor(241, 196, 15)); // Yellow
        painter->setPen(Qt::NoPen);

        QPainterPath path;
        path.moveTo(iconRect.left() + iconRect.width()/2, iconRect.top());
        path.lineTo(iconRect.right() - 2, iconRect.top() + 4);
        path.lineTo(iconRect.right() - 2, iconRect.bottom() - 4);
        path.lineTo(iconRect.left() + iconRect.width()/2, iconRect.bottom() - 8);
        path.lineTo(iconRect.left() + 2, iconRect.bottom() - 4);
        path.lineTo(iconRect.left() + 2, iconRect.top() + 4);
        path.closeSubpath();

        painter->drawPath(path);
    } else {
        // Draw outline only
        painter->setBrush(Qt::NoBrush);
        painter->setPen(QPen(QColor(241, 196, 15), 1));

        QPainterPath path;
        path.moveTo(iconRect.left() + iconRect.width()/2, iconRect.top());
        path.lineTo(iconRect.right() - 2, iconRect.top() + 4);
        path.lineTo(iconRect.right() - 2, iconRect.bottom() - 4);
        path.lineTo(iconRect.left() + iconRect.width()/2, iconRect.bottom() - 8);
        path.lineTo(iconRect.left() + 2, iconRect.bottom() - 4);
        path.lineTo(iconRect.left() + 2, iconRect.top() + 4);
        path.closeSubpath();

        painter->drawPath(path);
    }

    painter->restore();
}

void LessonItemDelegate::drawProgressRing(QPainter* painter, const QRect& rect, int progress) const
{
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);

    int penWidth = 3;
    QRect ringRect = rect.adjusted(penWidth, penWidth, -penWidth, -penWidth);

    // Draw background ring
    painter->setBrush(Qt::NoBrush);
    painter->setPen(QPen(QColor(52, 73, 94), penWidth));
    painter->drawEllipse(ringRect);

    // Draw progress arc
    if (progress > 0) {
        painter->setPen(QPen(QColor(46, 204, 113), penWidth));
        int startAngle = 90 * 16; // Start from top
        int spanAngle = -progress * 3.6 * 16; // Convert percentage to angle
        painter->drawArc(ringRect, startAngle, spanAngle);
    }

    // Draw percentage text
    painter->setPen(Qt::white);
    painter->drawText(rect, Qt::AlignCenter, QString("%1%").arg(progress));

    painter->restore();
}

QSize LessonItemDelegate::sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    QSize size = QStyledItemDelegate::sizeHint(option, index);

    // Make items taller for better visibility
    int height = 60;
    if (m_showDescription) {
        height += 20; // Extra space for description
    }

    size.setHeight(height);
    return size;
}
