#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTreeWidget>
#include <QTextEdit>
#include <QPushButton>
#include <QProgressBar>
#include <QLabel>
#include <QSplitter>
#include <QStackedWidget>
#include <QLineEdit>
#include <QTimer>
#include <QPointer>
#include <memory>

class NavigationStack;
class ProgressTracker;
class CourseLoader;
class LessonViewer;
class CourseTreeWidget;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    void closeEvent(QCloseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

private slots:
    void onLessonSelected(const QString& lessonId);
    void onBackClicked();
    void onNextClicked();
    void onCompleteClicked();
    void onSearchTextChanged(const QString& text);
    void onBookmarkToggled(const QString& lessonId, bool bookmarked);
    void onProgressUpdated(float progress);
    void onMilestoneReached(int percentage);
    void onDatabaseError(const QString& error);
    void autoSave();
    void refreshView();

private:
    void setupUI();
    void createMenuBar();
    void createToolBar();
    void createStatusBar();
    void loadSettings();
    void saveSettings();
    void showWelcomeMessage();
    void updateNavigationButtons();
    void showError(const QString& title, const QString& message);
    void setupKeyboardShortcuts();
    void loadStudentData(int studentId = 1);

    // UI Components
    QSplitter*       m_mainSplitter  = nullptr;
    CourseTreeWidget* m_courseTree   = nullptr;
    QStackedWidget*  m_centerStack   = nullptr;
    LessonViewer*    m_lessonViewer  = nullptr;
    QWidget*         m_welcomeWidget = nullptr;

    // Navigation
    QPushButton*  m_backButton     = nullptr;
    QPushButton*  m_nextButton     = nullptr;
    QPushButton*  m_completeButton = nullptr;
    QProgressBar* m_progressBar    = nullptr;
    QLabel*       m_progressLabel  = nullptr;
    QLineEdit*    m_searchBox      = nullptr;
    QLabel*       m_streakLabel    = nullptr;

    // Core components
    std::unique_ptr<NavigationStack> m_navigationStack;
    std::unique_ptr<ProgressTracker> m_progressTracker;
    std::unique_ptr<CourseLoader>    m_courseLoader;

    // State
    QString m_currentLessonId;
    QString m_currentCourseId;
    int     m_currentStudentId = 1;
    bool    m_isClosing        = false;   // guard against callbacks after close

    QTimer* m_autoSaveTimer = nullptr;
    QMap<QString, QVariant> m_userSettings;

    static constexpr int AUTO_SAVE_INTERVAL = 60000;
};

#endif // MAINWINDOW_H
