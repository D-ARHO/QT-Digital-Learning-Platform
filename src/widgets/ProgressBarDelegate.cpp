#include "ProgressBarDelegate.h"
#include <QPainter>
#include <QStyleOptionProgressBar>

ProgressBarDelegate::ProgressBarDelegate(QObject* parent)
    : QStyledItemDelegate(parent)
{
}

void ProgressBarDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    // Get progress data
    int progress = index.data(m_progressRole).toInt();
    int maxValue = index.data(m_maxRole).toInt();

    if (maxValue > 0 && progress >= 0) {
        // Calculate percentage
        int percentage = (progress * 100) / maxValue;

        // Save painter state
        painter->save();

        // Draw background
        if (option.state & QStyle::State_Selected) {
            painter->fillRect(option.rect, option.palette.highlight());
        } else {
            painter->fillRect(option.rect, option.palette.base());
        }

        // Draw progress bar
        QStyleOptionProgressBar progressBarOption;
        progressBarOption.rect = option.rect.adjusted(2, 2, -2, -2);
        progressBarOption.minimum = 0;
        progressBarOption.maximum = 100;
        progressBarOption.progress = percentage;
        progressBarOption.text = QString("%1%").arg(percentage);
        progressBarOption.textVisible = true;

        QApplication::style()->drawControl(QStyle::CE_ProgressBar, &progressBarOption, painter);

        // Restore painter state
        painter->restore();
    } else {
        // No progress data, use default painting
        QStyledItemDelegate::paint(painter, option, index);
    }
}

QSize ProgressBarDelegate::sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    QSize size = QStyledItemDelegate::sizeHint(option, index);

    // Increase height for progress bar
    if (size.height() < 30) {
        size.setHeight(30);
    }

    return size;
}
