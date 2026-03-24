#include "MainWindow.h"
#include "CourseTreeWidget.h"
#include "LessonViewer.h"
#include "core/NavigationStack.h"
#include "core/ProgressTracker.h"
#include "core/DatabaseManager.h"
#include "services/CourseLoader.h"
#include "services/ProgressService.h"
#include "repositories/LearningRepository.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QSettings>
#include <QToolBar>
#include <QStatusBar>
#include <QMenuBar>
#include <QShortcut>
#include <QKeySequence>
#include <QApplication>
#include <QStyleFactory>
#include <QDateTime>
#include <QDebug>
#include <QFile>
#include <QCloseEvent>
#include <QKeyEvent>
#include <QLatin1String>
#include <QIcon>
#include <QTimer>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QProgressBar>
#include <QSplitter>
#include <QStackedWidget>
#include <QAction>
#include <QMenu>
#include <QPointer>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_navigationStack(std::make_unique<NavigationStack>())
    , m_progressTracker(std::make_unique<ProgressTracker>())
    , m_courseLoader(std::make_unique<CourseLoader>())
    , m_autoSaveTimer(new QTimer(this))
{
    setupUI();
    createMenuBar();
    createToolBar();
    createStatusBar();
    setupKeyboardShortcuts();
    loadSettings();

    // Database signals
    connect(&DatabaseManager::instance(), &DatabaseManager::connectionError,
            this, &MainWindow::onDatabaseError);
    connect(&DatabaseManager::instance(), &DatabaseManager::connectionStatusChanged,
            this, [this](bool connected) {
                statusBar()->showMessage(
                    connected ? "Connected to database" : "Database disconnected", 3000);
            });

    // UI signals
    connect(m_courseTree, &CourseTreeWidget::lessonSelected,
            this, &MainWindow::onLessonSelected);
    connect(m_courseTree, &CourseTreeWidget::bookmarkToggled,
            this, &MainWindow::onBookmarkToggled);

    connect(m_backButton,     &QPushButton::clicked, this, &MainWindow::onBackClicked);
    connect(m_nextButton,     &QPushButton::clicked, this, &MainWindow::onNextClicked);
    connect(m_completeButton, &QPushButton::clicked, this, &MainWindow::onCompleteClicked);

    connect(m_searchBox, &QLineEdit::textChanged,
            this, &MainWindow::onSearchTextChanged);

    // Progress tracker signals
    connect(m_progressTracker.get(), &ProgressTracker::progressUpdated,
            this, &MainWindow::onProgressUpdated);
    connect(m_progressTracker.get(), &ProgressTracker::milestoneReached,
            this, &MainWindow::onMilestoneReached);

    // Auto-save
    connect(m_autoSaveTimer, &QTimer::timeout, this, &MainWindow::autoSave);
    m_autoSaveTimer->start(AUTO_SAVE_INTERVAL);

    // Load initial data
    loadStudentData(1);

    // Apply stylesheet
    QFile styleFile(":/styles/dark-theme.qss");
    if (styleFile.open(QFile::ReadOnly)) {
        qApp->setStyleSheet(QLatin1String(styleFile.readAll()));
    }

    setMinimumSize(1024, 768);
    showMaximized();
}

MainWindow::~MainWindow()
{
    // m_isClosing is already true if closeEvent fired, but set it here too
    // in case the destructor is called directly (e.g. stack unwind in tests)
    m_isClosing = true;
    saveSettings();
}

// ─────────────────────────────────────────────────────────────────────────────
void MainWindow::setupUI()
{
    setWindowTitle("DARHO Digital Learning Platform");
    setWindowIcon(QIcon(":/icons/logo.svg"));

    QWidget* centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);

    QVBoxLayout* mainLayout = new QVBoxLayout(centralWidget);
    mainLayout->setContentsMargins(5, 5, 5, 5);
    mainLayout->setSpacing(5);

    // Top bar
    QHBoxLayout* topLayout = new QHBoxLayout();

    m_searchBox = new QLineEdit(this);
    m_searchBox->setPlaceholderText("Search lessons...");
    m_searchBox->setMaximumWidth(300);
    topLayout->addWidget(m_searchBox);
    topLayout->addStretch();

    m_streakLabel = new QLabel(this);
    m_streakLabel->setStyleSheet("QLabel { color: #f39c12; }");
    topLayout->addWidget(m_streakLabel);

    mainLayout->addLayout(topLayout);

    // Main splitter
    m_mainSplitter = new QSplitter(Qt::Horizontal, this);

    // Left panel
    QWidget* leftPanel = new QWidget(this);
    QVBoxLayout* leftLayout = new QVBoxLayout(leftPanel);
    leftLayout->setContentsMargins(0, 0, 0, 0);

    QLabel* coursesLabel = new QLabel("Course Structure", this);
    coursesLabel->setStyleSheet("font-weight: bold; padding: 5px;");
    leftLayout->addWidget(coursesLabel);

    m_courseTree = new CourseTreeWidget(this);
    m_courseTree->setHeaderLabel("Lessons");
    leftLayout->addWidget(m_courseTree);

    m_mainSplitter->addWidget(leftPanel);

    // Center stack
    m_centerStack = new QStackedWidget(this);

    // Welcome widget
    m_welcomeWidget = new QWidget(this);
    QVBoxLayout* welcomeLayout = new QVBoxLayout(m_welcomeWidget);

    QLabel* welcomeLabel = new QLabel("Welcome to DARHO Digital Learning Platform", this);
    welcomeLabel->setObjectName("titleLabel");
    welcomeLabel->setAlignment(Qt::AlignCenter);
    welcomeLayout->addWidget(welcomeLabel);

    QLabel* instructionLabel = new QLabel("Select a lesson from the course structure to begin", this);
    instructionLabel->setStyleSheet("font-size: 16px; color: #888;");
    instructionLabel->setAlignment(Qt::AlignCenter);
    welcomeLayout->addWidget(instructionLabel);

    m_centerStack->addWidget(m_welcomeWidget);

    // Lesson viewer
    m_lessonViewer = new LessonViewer(this);
    m_centerStack->addWidget(m_lessonViewer);

    m_mainSplitter->addWidget(m_centerStack);
    m_mainSplitter->setSizes({300, 700});

    mainLayout->addWidget(m_mainSplitter, 1);

    // Bottom bar
    QWidget* bottomBar = new QWidget(this);
    QHBoxLayout* bottomLayout = new QHBoxLayout(bottomBar);
    bottomLayout->setContentsMargins(5, 5, 5, 5);

    m_backButton = new QPushButton(QIcon(":/icons/back.svg"), "Back", this);
    m_backButton->setEnabled(false);
    m_backButton->setMinimumWidth(100);

    m_nextButton = new QPushButton(QIcon(":/icons/forward.svg"), "Next", this);
    m_nextButton->setEnabled(false);
    m_nextButton->setMinimumWidth(100);

    m_completeButton = new QPushButton(QIcon(":/icons/complete.svg"), "Complete Lesson", this);
    m_completeButton->setEnabled(false);
    m_completeButton->setMinimumWidth(150);
    m_completeButton->setStyleSheet(
        "QPushButton { background-color: #27ae60; }"
        "QPushButton:hover { background-color: #2ecc71; }"
        "QPushButton:disabled { background-color: #7f8c8d; }");

    m_progressBar = new QProgressBar(this);
    m_progressBar->setRange(0, 100);
    m_progressBar->setValue(0);
    m_progressBar->setTextVisible(true);
    m_progressBar->setFormat("%p%");
    m_progressBar->setMinimumWidth(200);

    m_progressLabel = new QLabel("0/0 lessons completed", this);

    bottomLayout->addWidget(m_backButton);
    bottomLayout->addWidget(m_nextButton);
    bottomLayout->addWidget(m_completeButton);
    bottomLayout->addStretch();
    bottomLayout->addWidget(m_progressBar);
    bottomLayout->addWidget(m_progressLabel);

    mainLayout->addWidget(bottomBar);
}

// ─────────────────────────────────────────────────────────────────────────────
void MainWindow::createMenuBar()
{
    QMenuBar* menuBar = new QMenuBar(this);

    // File
    QMenu* fileMenu = menuBar->addMenu("&File");

    QAction* refreshAction = fileMenu->addAction(QIcon(":/icons/refresh.svg"), "&Refresh");
    refreshAction->setShortcut(QKeySequence::Refresh);
    connect(refreshAction, &QAction::triggered, this, &MainWindow::refreshView);

    fileMenu->addSeparator();

    QAction* exitAction = fileMenu->addAction(QIcon(":/icons/exit.svg"), "E&xit");
    exitAction->setShortcut(QKeySequence::Quit);
    connect(exitAction, &QAction::triggered, this, &QWidget::close);

    // View
    QMenu* viewMenu = menuBar->addMenu("&View");

    QAction* toggleTreeAction = viewMenu->addAction("Toggle Course Tree");
    toggleTreeAction->setCheckable(true);
    toggleTreeAction->setChecked(true);
    toggleTreeAction->setShortcut(QKeySequence("Ctrl+T"));
    connect(toggleTreeAction, &QAction::toggled, this, [this](bool checked) {
        m_mainSplitter->widget(0)->setVisible(checked);
    });

    viewMenu->addSeparator();

    QAction* fullscreenAction = viewMenu->addAction("Fullscreen");
    fullscreenAction->setShortcut(QKeySequence::FullScreen);
    fullscreenAction->setCheckable(true);
    connect(fullscreenAction, &QAction::toggled, this, [this](bool checked) {
        checked ? showFullScreen() : showMaximized();
    });

    // Progress
    QMenu* progressMenu = menuBar->addMenu("&Progress");

    QAction* summaryAction = progressMenu->addAction("View Summary");
    connect(summaryAction, &QAction::triggered, this, [this]() {
        auto sp     = ProgressService::instance().getStudentProgress(m_currentStudentId);
        int  streak = ProgressService::instance().getStreakDays(m_currentStudentId);
        QMessageBox::information(this, "Progress Summary",
                                 QString("<h3>Learning Progress</h3>"
                                         "<p><b>Overall Progress:</b> %1%</p>"
                                         "<p><b>Completed Lessons:</b> %2/%3</p>"
                                         "<p><b>Total Time Spent:</b> %4 hours</p>"
                                         "<p><b>Current Streak:</b> %5 days</p>")
                                     .arg(sp.overallProgress, 0, 'f', 1)
                                     .arg(sp.completedLessons)
                                     .arg(sp.totalLessons)
                                     .arg(sp.totalTimeSpentSeconds / 3600)
                                     .arg(streak));
    });

    progressMenu->addSeparator();

    QAction* syncAction = progressMenu->addAction("Sync Progress");
    connect(syncAction, &QAction::triggered, this, [this]() {
        ProgressService::instance().syncProgress(m_currentStudentId);
        statusBar()->showMessage("Progress synced", 2000);
    });

    // Help
    QMenu* helpMenu = menuBar->addMenu("&Help");

    QAction* aboutAction = helpMenu->addAction("&About");
    connect(aboutAction, &QAction::triggered, this, [this]() {
        QMessageBox::about(this, "About DARHO Learning Platform",
                           "<h2>DARHO Digital Learning Platform</h2>"
                           "<p>Version 1.0.0</p>"
                           "<p>Enterprise-grade learning management system</p>"
                           "<p>&copy; 2024 DARHO. All rights reserved.</p>");
    });

    setMenuBar(menuBar);
}

// ─────────────────────────────────────────────────────────────────────────────
void MainWindow::createToolBar()
{
    QToolBar* toolBar = new QToolBar("Main Toolbar", this);
    toolBar->setMovable(false);
    toolBar->setIconSize(QSize(24, 24));

    toolBar->addAction(QIcon(":/icons/home.svg"), "Home", this, [this]() {
        m_centerStack->setCurrentWidget(m_welcomeWidget);
        m_currentLessonId.clear();
        updateNavigationButtons();
    });

    toolBar->addSeparator();

    toolBar->addAction(QIcon(":/icons/bookmark.svg"), "Bookmarks", this, [this]() {
        m_courseTree->showBookmarkedOnly(true);
    });

    toolBar->addAction(QIcon(":/icons/progress.svg"), "Progress Chart", this, [this]() {
        auto summary = ProgressService::instance().getActivitySummary(m_currentStudentId, 7);
        QString report = "<h3>Weekly Activity</h3><table>";
        for (auto it = summary.cbegin(); it != summary.cend(); ++it)
            report += QString("<tr><td>%1</td><td>%2 activities</td></tr>")
                          .arg(it.key()).arg(it.value());
        report += "</table>";
        QMessageBox::information(this, "Activity Report", report);
    });

    addToolBar(toolBar);
}

// ─────────────────────────────────────────────────────────────────────────────
void MainWindow::createStatusBar()
{
    QStatusBar* sb = new QStatusBar(this);

    QLabel* connectionStatus = new QLabel(this);
    connectionStatus->setPixmap(QIcon(":/icons/connected.svg").pixmap(16, 16));

    // Use QPointer so the lambda doesn't dangle if the label is destroyed
    QPointer<QLabel> safeStatus(connectionStatus);
    connect(&DatabaseManager::instance(), &DatabaseManager::connectionStatusChanged,
            this, [safeStatus](bool connected) {
                if (!safeStatus) return;
                safeStatus->setPixmap(
                    QIcon(connected ? ":/icons/connected.svg" : ":/icons/disconnected.svg")
                        .pixmap(16, 16));
                safeStatus->setToolTip(connected ? "Connected" : "Disconnected");
            });

    sb->addPermanentWidget(connectionStatus);
    sb->addPermanentWidget(new QLabel("Student: Demo Learner"), 1);
    setStatusBar(sb);
}

// ─────────────────────────────────────────────────────────────────────────────
void MainWindow::loadStudentData(int studentId)
{
    m_currentStudentId = studentId;

    // *** KEY FIX: capture QPointer, not raw 'this' ***
    QPointer<MainWindow> self(this);

    m_courseLoader->loadAll([self](const QVector<Program>& programs) {
        // If the window was destroyed while the async load was in flight, bail
        if (!self || self->m_isClosing) return;

        self->m_courseTree->setPrograms(programs);
        self->m_progressTracker->setTotalLessons(self->m_courseLoader->getTotalLessons());

        for (const auto& program : programs) {
            for (const auto& course : program.courses) {
                auto progress = LearningRepository::instance()
                .getCourseProgress(self->m_currentStudentId, course.id);
                for (const auto& prog : progress) {
                    if (prog.status == "completed")
                        self->m_progressTracker->lessonCompleted(
                            QString::number(prog.lessonId));
                }
            }
        }

        self->showWelcomeMessage();
    });

    int streak = ProgressService::instance().getStreakDays(studentId);
    m_streakLabel->setText(QString("🔥 %1 day streak").arg(streak));
}

// ─────────────────────────────────────────────────────────────────────────────
void MainWindow::onLessonSelected(const QString& lessonId)
{
    if (lessonId.isEmpty() || m_isClosing) return;

    if (!m_currentLessonId.isEmpty())
        m_navigationStack->push(m_currentLessonId);

    m_currentLessonId = lessonId;

    QPointer<MainWindow> self(this);

    m_courseLoader->loadLesson(lessonId, [self, lessonId](const Lesson& lesson) {
        if (!self || self->m_isClosing) return;

        if (lesson.isValid()) {
            self->m_lessonViewer->setLesson(lesson);
            self->m_centerStack->setCurrentWidget(self->m_lessonViewer);
            self->m_progressTracker->lessonStarted(lessonId);
            self->m_currentCourseId = QString::number(lesson.courseId);
            self->updateNavigationButtons();
            self->m_courseTree->setCurrentLesson(lessonId);
            ProgressService::instance().trackLessonStart(
                self->m_currentStudentId, 1, lesson.id);
        }
    });
}

// ─────────────────────────────────────────────────────────────────────────────
void MainWindow::onBackClicked()
{
    if (m_navigationStack->canGoBack())
        onLessonSelected(m_navigationStack->back());
}

void MainWindow::onNextClicked()
{
    if (m_navigationStack->canGoForward()) {
        onLessonSelected(m_navigationStack->forward());
    } else {
        QString next = m_courseLoader->getNextLesson(m_currentLessonId);
        if (!next.isEmpty())
            onLessonSelected(next);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
void MainWindow::onCompleteClicked()
{
    if (m_currentLessonId.isEmpty()) return;

    m_progressTracker->lessonCompleted(m_currentLessonId);

    bool ok;
    int lessonId = m_currentLessonId.toInt(&ok);
    if (ok)
        ProgressService::instance().trackLessonComplete(m_currentStudentId, lessonId);

    float progress = m_progressTracker->getOverallProgress();
    m_progressBar->setValue(static_cast<int>(progress));
    m_progressLabel->setText(QString("%1/%2 lessons completed")
                                 .arg(m_progressTracker->getCompletedLessons())
                                 .arg(m_progressTracker->getTotalLessons()));

    m_courseTree->updateLessonStatus(m_currentLessonId, true);

    QString next = m_courseLoader->getNextLesson(m_currentLessonId);
    if (!next.isEmpty()) {
        auto btn = QMessageBox::information(this, "Lesson Completed",
                                            "Great job! Ready for the next lesson?",
                                            QMessageBox::Yes | QMessageBox::No);
        if (btn == QMessageBox::Yes)
            onLessonSelected(next);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
void MainWindow::updateNavigationButtons()
{
    m_backButton->setEnabled(m_navigationStack->canGoBack());
    m_nextButton->setEnabled(m_navigationStack->canGoForward() ||
                             !m_courseLoader->getNextLesson(m_currentLessonId).isEmpty());
    m_completeButton->setEnabled(!m_currentLessonId.isEmpty() &&
                                 !m_progressTracker->isLessonCompleted(m_currentLessonId));
}

void MainWindow::onProgressUpdated(float progress)
{
    m_progressBar->setValue(static_cast<int>(progress));
    m_progressLabel->setText(QString("%1/%2 lessons completed")
                                 .arg(m_progressTracker->getCompletedLessons())
                                 .arg(m_progressTracker->getTotalLessons()));
}

void MainWindow::onMilestoneReached(int percentage)
{
    statusBar()->showMessage(
        QString("🎉 Congratulations! You've reached %1% completion!").arg(percentage), 5000);
    QMessageBox::information(this, "Milestone Reached",
                             QString("You've reached %1% of your learning journey! Keep it up!").arg(percentage));
}

void MainWindow::onDatabaseError(const QString& error)
{
    statusBar()->showMessage("Database error: " + error, 5000);
    if (error.contains("connection", Qt::CaseInsensitive) ||
        error.contains("authentication", Qt::CaseInsensitive)) {
        QMessageBox::warning(this, "Database Connection",
                             "Database connection issue. Some features may be limited.\n\n" + error);
    }
}

void MainWindow::onSearchTextChanged(const QString& text)
{
    m_courseTree->filterLessons(text);
}

void MainWindow::onBookmarkToggled(const QString& lessonId, bool bookmarked)
{
    statusBar()->showMessage(bookmarked ? "Lesson bookmarked" : "Bookmark removed", 2000);
}

// ─────────────────────────────────────────────────────────────────────────────
void MainWindow::autoSave()
{
    if (m_currentLessonId.isEmpty() || m_isClosing) return;

    bool ok;
    int lessonId = m_currentLessonId.toInt(&ok);
    if (ok) {
        int timeSpent = m_progressTracker->getCurrentLessonTimeSpent();
        int position  = m_lessonViewer->getCurrentPosition();
        ProgressService::instance().trackLessonProgress(
            m_currentStudentId, lessonId, timeSpent, position);
    }

    statusBar()->showMessage("Progress auto-saved", 2000);
}

// ─────────────────────────────────────────────────────────────────────────────
void MainWindow::refreshView()
{
    QPointer<MainWindow> self(this);

    m_courseLoader->loadAll([self](const QVector<Program>& programs) {
        if (!self || self->m_isClosing) return;
        self->m_courseTree->setPrograms(programs);
        self->m_progressTracker->setTotalLessons(self->m_courseLoader->getTotalLessons());
        self->statusBar()->showMessage("Content refreshed", 2000);
    });
}

// ─────────────────────────────────────────────────────────────────────────────
void MainWindow::showWelcomeMessage()
{
    statusBar()->showMessage("Ready - Select a lesson to begin", 3000);
}

void MainWindow::showError(const QString& title, const QString& message)
{
    QMessageBox::critical(this, title, message);
}

void MainWindow::setupKeyboardShortcuts()
{
    new QShortcut(QKeySequence("Ctrl+Left"),  this, [this]() { onBackClicked(); });
    new QShortcut(QKeySequence("Ctrl+Right"), this, [this]() { onNextClicked(); });
    new QShortcut(QKeySequence("Ctrl+Space"), this, [this]() { onCompleteClicked(); });
    new QShortcut(QKeySequence("Ctrl+F"),     this, [this]() { m_searchBox->setFocus(); });
    new QShortcut(QKeySequence("Ctrl+B"),     this, [this]() {
        if (!m_currentLessonId.isEmpty())
            m_courseTree->toggleBookmark(m_currentLessonId);
    });
}

// ─────────────────────────────────────────────────────────────────────────────
void MainWindow::loadSettings()
{
    QSettings settings("DARHO", "LearningPlatform");
    restoreGeometry(settings.value("geometry").toByteArray());
    restoreState(settings.value("windowState").toByteArray());
    if (settings.contains("splitterSizes"))
        m_mainSplitter->restoreState(settings.value("splitterSizes").toByteArray());
    m_userSettings = settings.value("userSettings").toMap();
}

void MainWindow::saveSettings()
{
    QSettings settings("DARHO", "LearningPlatform");
    settings.setValue("geometry",      saveGeometry());
    settings.setValue("windowState",   saveState());
    settings.setValue("splitterSizes", m_mainSplitter->saveState());
    settings.setValue("userSettings",  QVariant(m_userSettings));
}

// ─────────────────────────────────────────────────────────────────────────────
void MainWindow::closeEvent(QCloseEvent* event)
{
    qDebug() << "MainWindow::closeEvent — starting cleanup";

    // Set flag FIRST so any in-flight async callbacks bail immediately
    m_isClosing = true;

    // Stop auto-save timer before it fires again during cleanup
    m_autoSaveTimer->stop();

    autoSave();
    saveSettings();
    ProgressService::instance().saveLocalProgress();

    qDebug() << "MainWindow::closeEvent — accepting";
    event->accept();
}

void MainWindow::keyPressEvent(QKeyEvent* event)
{
    QMainWindow::keyPressEvent(event);
}
