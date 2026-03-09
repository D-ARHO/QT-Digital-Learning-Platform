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
#include <QFile>           // ADD THIS
#include <QCloseEvent>     // ADD THIS
#include <QKeyEvent>       // ADD THIS
#include <QLatin1String>   // ADD THIS
#include <QIcon>           // ADD THIS
#include <QTimer>          // ADD THIS
#include <QLabel>          // ADD THIS
#include <QLineEdit>       // ADD THIS
#include <QPushButton>     // ADD THIS
#include <QProgressBar>    // ADD THIS
#include <QSplitter>       // ADD THIS
#include <QStackedWidget>  // ADD THIS
#include <QAction>         // ADD THIS
#include <QMenu>           // ADD THIS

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

    // Connect database signals
    connect(&DatabaseManager::instance(), &DatabaseManager::connectionError,
            this, &MainWindow::onDatabaseError);
    connect(&DatabaseManager::instance(), &DatabaseManager::connectionStatusChanged,
            [this](bool connected) {
                statusBar()->showMessage(connected ? "Connected to database" : "Database disconnected", 3000);
            });

    // Connect UI signals
    connect(m_courseTree, &CourseTreeWidget::lessonSelected,
            this, &MainWindow::onLessonSelected);
    connect(m_courseTree, &CourseTreeWidget::bookmarkToggled,
            this, &MainWindow::onBookmarkToggled);

    connect(m_backButton, &QPushButton::clicked,
            this, &MainWindow::onBackClicked);
    connect(m_nextButton, &QPushButton::clicked,
            this, &MainWindow::onNextClicked);
    connect(m_completeButton, &QPushButton::clicked,
            this, &MainWindow::onCompleteClicked);

    connect(m_searchBox, &QLineEdit::textChanged,
            this, &MainWindow::onSearchTextChanged);

    // Connect progress tracker
    connect(m_progressTracker.get(), &ProgressTracker::progressUpdated,
            this, &MainWindow::onProgressUpdated);
    connect(m_progressTracker.get(), &ProgressTracker::milestoneReached,
            this, &MainWindow::onMilestoneReached);

    // Auto-save timer
    connect(m_autoSaveTimer, &QTimer::timeout,
            this, &MainWindow::autoSave);
    m_autoSaveTimer->start(AUTO_SAVE_INTERVAL);

    // Load initial data for demo student
    loadStudentData(1);

    // Apply stylesheet
    QFile styleFile(":/styles/dark-theme.qss");
    if (styleFile.open(QFile::ReadOnly)) {
        QString styleSheet = QLatin1String(styleFile.readAll());
        qApp->setStyleSheet(styleSheet);
    }

    setMinimumSize(1024, 768);
    showMaximized();
}

MainWindow::~MainWindow()
{
    saveSettings();
}

void MainWindow::setupUI()
{
    setWindowTitle("DARHO Digital Learning Platform");
    setWindowIcon(QIcon(":/icons/logo.svg"));

    // Create central widget
    QWidget* centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);

    QVBoxLayout* mainLayout = new QVBoxLayout(centralWidget);
    mainLayout->setContentsMargins(5, 5, 5, 5);
    mainLayout->setSpacing(5);

    // Create top toolbar area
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

    // Create main splitter
    m_mainSplitter = new QSplitter(Qt::Horizontal, this);

    // Left panel - Course tree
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

    // Center panel - Stacked widget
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

    // Set splitter proportions
    m_mainSplitter->setSizes({300, 700});

    mainLayout->addWidget(m_mainSplitter, 1);

    // Bottom navigation bar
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
        "QPushButton:disabled { background-color: #7f8c8d; }"
        );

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

void MainWindow::createMenuBar()
{
    QMenuBar* menuBar = new QMenuBar(this);

    // File menu
    QMenu* fileMenu = menuBar->addMenu("&File");

    QAction* refreshAction = fileMenu->addAction(QIcon(":/icons/refresh.svg"), "&Refresh");
    refreshAction->setShortcut(QKeySequence::Refresh);
    connect(refreshAction, &QAction::triggered, this, &MainWindow::refreshView);

    fileMenu->addSeparator();

    QAction* exitAction = fileMenu->addAction(QIcon(":/icons/exit.svg"), "E&xit");
    exitAction->setShortcut(QKeySequence::Quit);
    connect(exitAction, &QAction::triggered, this, &QWidget::close);

    // View menu
    QMenu* viewMenu = menuBar->addMenu("&View");

    QAction* toggleTreeAction = viewMenu->addAction("Toggle Course Tree");
    toggleTreeAction->setCheckable(true);
    toggleTreeAction->setChecked(true);
    toggleTreeAction->setShortcut(QKeySequence("Ctrl+T"));
    connect(toggleTreeAction, &QAction::toggled, [this](bool checked) {
        m_mainSplitter->widget(0)->setVisible(checked);
    });

    viewMenu->addSeparator();

    QAction* fullscreenAction = viewMenu->addAction("Fullscreen");
    fullscreenAction->setShortcut(QKeySequence::FullScreen);
    fullscreenAction->setCheckable(true);
    connect(fullscreenAction, &QAction::toggled, [this](bool checked) {
        if (checked) {
            showFullScreen();
        } else {
            showMaximized();
        }
    });

    // Progress menu
    QMenu* progressMenu = menuBar->addMenu("&Progress");

    QAction* summaryAction = progressMenu->addAction("View Summary");
    connect(summaryAction, &QAction::triggered, [this]() {
        auto studentProgress = ProgressService::instance().getStudentProgress(m_currentStudentId);
        int streak = ProgressService::instance().getStreakDays(m_currentStudentId);

        QMessageBox::information(this, "Progress Summary",
                                 QString("<h3>Learning Progress</h3>"
                                         "<p><b>Overall Progress:</b> %1%</p>"
                                         "<p><b>Completed Lessons:</b> %2/%3</p>"
                                         "<p><b>Total Time Spent:</b> %4 hours</p>"
                                         "<p><b>Current Streak:</b> %5 days</p>")
                                     .arg(studentProgress.overallProgress, 0, 'f', 1)
                                     .arg(studentProgress.completedLessons)
                                     .arg(studentProgress.totalLessons)
                                     .arg(studentProgress.totalTimeSpentSeconds / 3600)
                                     .arg(streak));
    });

    progressMenu->addSeparator();

    QAction* syncAction = progressMenu->addAction("Sync Progress");
    connect(syncAction, &QAction::triggered, [this]() {
        ProgressService::instance().syncProgress(m_currentStudentId);
        statusBar()->showMessage("Progress synced", 2000);
    });

    // Help menu
    QMenu* helpMenu = menuBar->addMenu("&Help");

    QAction* aboutAction = helpMenu->addAction("&About");
    connect(aboutAction, &QAction::triggered, [this]() {
        QMessageBox::about(this, "About DARHO Learning Platform",
                           "<h2>DARHO Digital Learning Platform</h2>"
                           "<p>Version 1.0.0</p>"
                           "<p>Enterprise-grade learning management system</p>"
                           "<p>Complete database schema with Admissions, Curriculum, and Learning domains</p>"
                           "<p>&copy; 2024 DARHO. All rights reserved.</p>");
    });

    setMenuBar(menuBar);
}

void MainWindow::createToolBar()
{
    QToolBar* toolBar = new QToolBar("Main Toolbar", this);
    toolBar->setMovable(false);
    toolBar->setIconSize(QSize(24, 24));

    toolBar->addAction(QIcon(":/icons/home.svg"), "Home", [this]() {
        m_centerStack->setCurrentWidget(m_welcomeWidget);
        m_currentLessonId.clear();
        updateNavigationButtons();
    });

    toolBar->addSeparator();

    toolBar->addAction(QIcon(":/icons/bookmark.svg"), "Bookmarks", [this]() {
        m_courseTree->showBookmarkedOnly(true);
    });

    toolBar->addAction(QIcon(":/icons/progress.svg"), "Progress Chart", [this]() {
        auto summary = ProgressService::instance().getActivitySummary(m_currentStudentId, 7);

        QString report = "<h3>Weekly Activity</h3><table>";
        for (auto it = summary.begin(); it != summary.end(); ++it) {
            report += QString("<tr><td>%1</td><td>%2 activities</td></tr>")
            .arg(it.key()).arg(it.value());
        }
        report += "</table>";

        QMessageBox::information(this, "Activity Report", report);
    });

    addToolBar(toolBar);
}

void MainWindow::createStatusBar()
{
    QStatusBar* statusBar = new QStatusBar(this);

    QLabel* connectionStatus = new QLabel(this);
    connectionStatus->setPixmap(QIcon(":/icons/connected.svg").pixmap(16, 16));

    connect(&DatabaseManager::instance(), &DatabaseManager::connectionStatusChanged,
            [connectionStatus](bool connected) {
                connectionStatus->setPixmap(QIcon(connected ? ":/icons/connected.svg" : ":/icons/disconnected.svg")
                                                .pixmap(16, 16));
                connectionStatus->setToolTip(connected ? "Connected to database" : "Disconnected");
            });

    statusBar->addPermanentWidget(connectionStatus);
    statusBar->addPermanentWidget(new QLabel("Student: Demo Learner"), 1);

    setStatusBar(statusBar);
}

void MainWindow::loadStudentData(int studentId)
{
    m_currentStudentId = studentId;

    // Load courses
    m_courseLoader->loadAll([this](const QVector<Program>& programs) {
        m_courseTree->setPrograms(programs);
        m_progressTracker->setTotalLessons(m_courseLoader->getTotalLessons());

        // Load existing progress
        for (const auto& program : programs) {
            for (const auto& course : program.courses) {
                auto progress = LearningRepository::instance().getCourseProgress(m_currentStudentId, course.id);
                for (const auto& prog : progress) {
                    if (prog.status == "completed") {
                        m_progressTracker->lessonCompleted(QString::number(prog.lessonId));
                    }
                }
            }
        }

        showWelcomeMessage();
    });

    // Update streak
    int streak = ProgressService::instance().getStreakDays(studentId);
    m_streakLabel->setText(QString("🔥 %1 day streak").arg(streak));
}

void MainWindow::onLessonSelected(const QString& lessonId)
{
    if (lessonId.isEmpty()) return;

    // Save current lesson to navigation stack
    if (!m_currentLessonId.isEmpty()) {
        m_navigationStack->push(m_currentLessonId);
    }

    m_currentLessonId = lessonId;

    // Load lesson content - FIXED LAMBDA CAPTURE
    m_courseLoader->loadLesson(lessonId, [this, lessonId](const Lesson& lesson) {
        if (lesson.isValid()) {
            m_lessonViewer->setLesson(lesson);
            m_centerStack->setCurrentWidget(m_lessonViewer);

            // Track start time
            m_progressTracker->lessonStarted(lessonId);

            // Update UI
            m_currentCourseId = QString::number(lesson.courseId);
            updateNavigationButtons();
            m_courseTree->setCurrentLesson(lessonId);

            // Log event
            ProgressService::instance().trackLessonStart(m_currentStudentId, 1, lesson.id);
        }
    });
}

void MainWindow::onBackClicked()
{
    if (m_navigationStack->canGoBack()) {
        QString previousLesson = m_navigationStack->back();
        onLessonSelected(previousLesson);
    }
}

void MainWindow::onNextClicked()
{
    if (m_navigationStack->canGoForward()) {
        QString nextLesson = m_navigationStack->forward();
        onLessonSelected(nextLesson);
    } else {
        // Try to get next lesson from course
        QString nextLesson = m_courseLoader->getNextLesson(m_currentLessonId);
        if (!nextLesson.isEmpty()) {
            onLessonSelected(nextLesson);
        }
    }
}

void MainWindow::onCompleteClicked()
{
    if (m_currentLessonId.isEmpty()) return;

    m_progressTracker->lessonCompleted(m_currentLessonId);

    // Track in service
    bool ok;
    int lessonId = m_currentLessonId.toInt(&ok);
    if (ok) {
        ProgressService::instance().trackLessonComplete(m_currentStudentId, lessonId);
    }

    // Update UI
    float progress = m_progressTracker->getOverallProgress();
    m_progressBar->setValue(static_cast<int>(progress));
    m_progressLabel->setText(QString("%1/%2 lessons completed")
                                 .arg(m_progressTracker->getCompletedLessons())
                                 .arg(m_progressTracker->getTotalLessons()));

    m_courseTree->updateLessonStatus(m_currentLessonId, true);

    // Check for next lesson
    QString nextLesson = m_courseLoader->getNextLesson(m_currentLessonId);
    if (!nextLesson.isEmpty()) {
        QMessageBox::information(this, "Lesson Completed",
                                 "Great job! Ready for the next lesson?",
                                 QMessageBox::Yes | QMessageBox::No);
    }
}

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
    statusBar()->showMessage(QString("🎉 Congratulations! You've reached %1% completion!").arg(percentage), 5000);

    QMessageBox::information(this, "Milestone Reached",
                             QString("You've reached %1% of your learning journey! Keep up the great work!").arg(percentage));
}

void MainWindow::onDatabaseError(const QString& error)
{
    statusBar()->showMessage("Database error: " + error, 5000);

    if (error.contains("connection") || error.contains("authentication")) {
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
    bool ok;
    int id = lessonId.toInt(&ok);
    if (ok) {
        QJsonObject metadata;
        metadata["lessonId"] = id;
        metadata["bookmarked"] = bookmarked;

        // FIXED: logEvent is private, use public methods instead
        if (bookmarked) {
            // You might want to add a bookmark tracking method to ProgressService
            // For now, just show status message
            statusBar()->showMessage("Lesson bookmarked", 2000);
        } else {
            statusBar()->showMessage("Bookmark removed", 2000);
        }
    }
}

void MainWindow::autoSave()
{
    if (m_currentLessonId.isEmpty()) return;

    // Save current progress
    bool ok;
    int lessonId = m_currentLessonId.toInt(&ok);
    if (ok) {
        int timeSpent = m_progressTracker->getCurrentLessonTimeSpent();
        int position = m_lessonViewer->getCurrentPosition();

        ProgressService::instance().trackLessonProgress(m_currentStudentId, lessonId, timeSpent, position);
    }

    statusBar()->showMessage("Progress auto-saved", 2000);
}

void MainWindow::refreshView()
{
    m_courseLoader->loadAll([this](const QVector<Program>& programs) {
        m_courseTree->setPrograms(programs);
        m_progressTracker->setTotalLessons(m_courseLoader->getTotalLessons());
        statusBar()->showMessage("Content refreshed", 2000);
    });
}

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
    new QShortcut(QKeySequence("Ctrl+Left"), this, [this]() { onBackClicked(); });
    new QShortcut(QKeySequence("Ctrl+Right"), this, [this]() { onNextClicked(); });
    new QShortcut(QKeySequence("Ctrl+Space"), this, [this]() { onCompleteClicked(); });
    new QShortcut(QKeySequence("Ctrl+F"), this, [this]() { m_searchBox->setFocus(); });
    new QShortcut(QKeySequence("Ctrl+B"), this, [this]() {
        if (!m_currentLessonId.isEmpty()) {
            m_courseTree->toggleBookmark(m_currentLessonId);
        }
    });
}

void MainWindow::loadSettings()
{
    QSettings settings("DARHO", "LearningPlatform");

    restoreGeometry(settings.value("geometry").toByteArray());
    restoreState(settings.value("windowState").toByteArray());

    if (settings.contains("splitterSizes")) {
        m_mainSplitter->restoreState(settings.value("splitterSizes").toByteArray());
    }

    m_userSettings = settings.value("userSettings").toMap();
}

void MainWindow::saveSettings()
{
    QSettings settings("DARHO", "LearningPlatform");

    settings.setValue("geometry", saveGeometry());
    settings.setValue("windowState", saveState());
    settings.setValue("splitterSizes", m_mainSplitter->saveState());
    settings.setValue("userSettings", QVariant(m_userSettings));
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    autoSave();
    saveSettings();
    ProgressService::instance().saveLocalProgress();
    DatabaseManager::instance().shutdown();
    event->accept();
}

void MainWindow::keyPressEvent(QKeyEvent* event)
{
    QMainWindow::keyPressEvent(event);
}
