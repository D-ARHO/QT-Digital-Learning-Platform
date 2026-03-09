#ifndef NAVIGATIONSTACK_H
#define NAVIGATIONSTACK_H

#include <QObject>
#include <QStack>
#include <QString>

class NavigationStack : public QObject
{
    Q_OBJECT

public:
    explicit NavigationStack(QObject* parent = nullptr);

    void push(const QString& lessonId);
    QString pop();
    QString back();
    QString forward();

    bool canGoBack() const;
    bool canGoForward() const;

    void clear();
    int size() const;
    QString current() const;

signals:
    void stackChanged();
    void navigationPerformed(const QString& from, const QString& to);

private:
    QStack<QString> m_backStack;
    QStack<QString> m_forwardStack;
    QString m_currentLesson;
};

#endif // NAVIGATIONSTACK_H
