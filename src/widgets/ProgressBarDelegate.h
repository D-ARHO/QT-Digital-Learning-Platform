#ifndef PROGRESSBARDELEGATE_H
#define PROGRESSBARDELEGATE_H

#include <QStyledItemDelegate>
#include <QProgressBar>
#include <QApplication>

class ProgressBarDelegate : public QStyledItemDelegate
{
    Q_OBJECT

public:
    explicit ProgressBarDelegate(QObject* parent = nullptr);

    void paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override;
    QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const override;

    void setProgressRole(int role) { m_progressRole = role; }
    void setMaxRole(int role) { m_maxRole = role; }

private:
    int m_progressRole = Qt::UserRole + 10;
    int m_maxRole = Qt::UserRole + 11;
};

#endif // PROGRESSBARDELEGATE_H
