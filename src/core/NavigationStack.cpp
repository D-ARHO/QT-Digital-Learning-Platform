#include "NavigationStack.h"

NavigationStack::NavigationStack(QObject* parent)
    : QObject(parent)
{
}

void NavigationStack::push(const QString& lessonId)
{
    if (!m_currentLesson.isEmpty()) {
        m_backStack.push(m_currentLesson);
    }

    QString previous = m_currentLesson;
    m_currentLesson = lessonId;
    m_forwardStack.clear();

    emit stackChanged();
    if (!previous.isEmpty()) {
        emit navigationPerformed(previous, lessonId);
    }
}

QString NavigationStack::pop()
{
    if (!m_backStack.isEmpty()) {
        QString previous = m_currentLesson;
        QString popped = m_backStack.pop();
        m_forwardStack.push(m_currentLesson);
        m_currentLesson = popped;

        emit stackChanged();
        emit navigationPerformed(previous, popped);
        return popped;
    }
    return QString();
}

QString NavigationStack::back()
{
    if (canGoBack()) {
        m_forwardStack.push(m_currentLesson);
        m_currentLesson = m_backStack.pop();
        emit stackChanged();
        return m_currentLesson;
    }
    return QString();
}

QString NavigationStack::forward()
{
    if (canGoForward()) {
        m_backStack.push(m_currentLesson);
        m_currentLesson = m_forwardStack.pop();
        emit stackChanged();
        return m_currentLesson;
    }
    return QString();
}

bool NavigationStack::canGoBack() const
{
    return !m_backStack.isEmpty();
}

bool NavigationStack::canGoForward() const
{
    return !m_forwardStack.isEmpty();
}

void NavigationStack::clear()
{
    m_backStack.clear();
    m_forwardStack.clear();
    m_currentLesson.clear();
    emit stackChanged();
}

int NavigationStack::size() const
{
    return m_backStack.size() + m_forwardStack.size() + (m_currentLesson.isEmpty() ? 0 : 1);
}

QString NavigationStack::current() const
{
    return m_currentLesson;
}
