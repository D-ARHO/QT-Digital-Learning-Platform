#include "LessonViewer.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QScrollArea>
#include <QFile>
#include <QTextStream>
#include <QTimer>
#include <QAudioOutput>
#include <QMediaFormat>
#include <QDebug>

LessonViewer::LessonViewer(QWidget* parent)
    : QWidget(parent)
    , m_mediaPlayer(nullptr)
    , m_audioOutput(nullptr)
    , m_videoDisplay(nullptr)
{
    setupUI();
    setupMediaPlayer();
}

LessonViewer::~LessonViewer()
{
    if (m_mediaPlayer) {
        m_mediaPlayer->stop();
    }
    // Qt parent-child cleanup will handle the rest
}

void LessonViewer::setupUI()
{
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(10);

    // Header section
    QWidget* headerWidget = new QWidget(this);
    QHBoxLayout* headerLayout = new QHBoxLayout(headerWidget);
    headerLayout->setContentsMargins(0, 0, 0, 0);

    QVBoxLayout* titleLayout = new QVBoxLayout();
    m_titleLabel = new QLabel(this);
    m_titleLabel->setObjectName("titleLabel");
    titleLayout->addWidget(m_titleLabel);

    m_descriptionLabel = new QLabel(this);
    m_descriptionLabel->setWordWrap(true);
    m_descriptionLabel->setStyleSheet("color: #888; font-size: 12px;");
    titleLayout->addWidget(m_descriptionLabel);

    headerLayout->addLayout(titleLayout);
    headerLayout->addStretch();

    m_estimatedTimeLabel = new QLabel(this);
    m_estimatedTimeLabel->setStyleSheet("color: #0d7377; font-weight: bold;");
    headerLayout->addWidget(m_estimatedTimeLabel);

    m_bookmarkButton = new QPushButton(QIcon(":/icons/bookmark.svg"), "", this);
    m_bookmarkButton->setCheckable(true);
    m_bookmarkButton->setMaximumWidth(40);
    connect(m_bookmarkButton, &QPushButton::clicked, this, &LessonViewer::onBookmarkClicked);
    headerLayout->addWidget(m_bookmarkButton);

    m_noteButton = new QPushButton(QIcon(":/icons/note.svg"), "", this);
    m_noteButton->setMaximumWidth(40);
    connect(m_noteButton, &QPushButton::clicked, this, &LessonViewer::onNoteClicked);
    headerLayout->addWidget(m_noteButton);

    m_fontSizeCombo = new QComboBox(this);
    m_fontSizeCombo->addItems({"Small", "Normal", "Large", "Extra Large"});
    m_fontSizeCombo->setCurrentIndex(1);
    m_fontSizeCombo->setMaximumWidth(100);
    connect(m_fontSizeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &LessonViewer::onFontSizeChanged);
    headerLayout->addWidget(m_fontSizeCombo);

    mainLayout->addWidget(headerWidget);

    // Content area
    m_contentStack = new QStackedWidget(this);

    // Text viewer
    m_textViewer = new QTextEdit(this);
    m_textViewer->setReadOnly(true);
    m_textViewer->setFrameStyle(QFrame::NoFrame);
    m_contentStack->addWidget(m_textViewer);

    // Video widget container
    m_videoWidget = new QWidget(this);
    QVBoxLayout* videoLayout = new QVBoxLayout(m_videoWidget);
    videoLayout->setContentsMargins(0, 0, 0, 0);

    m_videoDisplay = new QVideoWidget(this);
    videoLayout->addWidget(m_videoDisplay);

    // Video controls
    QWidget* videoControls = new QWidget(this);
    QHBoxLayout* controlsLayout = new QHBoxLayout(videoControls);
    controlsLayout->setContentsMargins(0, 5, 0, 0);

    m_playPauseButton = new QPushButton(QIcon(":/icons/play.svg"), "", this);
    m_playPauseButton->setMaximumWidth(40);
    connect(m_playPauseButton, &QPushButton::clicked, this, &LessonViewer::onPlayPause);
    controlsLayout->addWidget(m_playPauseButton);

    m_videoSlider = new QSlider(Qt::Horizontal, this);
    m_videoSlider->setRange(0, 0);
    connect(m_videoSlider, &QSlider::sliderMoved, this, [this](int position) {
        if (m_mediaPlayer) m_mediaPlayer->setPosition(position);
    });
    controlsLayout->addWidget(m_videoSlider);

    m_timeLabel = new QLabel("00:00 / 00:00", this);
    controlsLayout->addWidget(m_timeLabel);

    // Volume control
    m_muteButton = new QPushButton(QIcon(":/icons/unmuted.svg"), "", this);
    m_muteButton->setMaximumWidth(30);
    connect(m_muteButton, &QPushButton::clicked, this, &LessonViewer::onMuteToggled);
    controlsLayout->addWidget(m_muteButton);

    m_volumeSlider = new QSlider(Qt::Horizontal, this);
    m_volumeSlider->setRange(0, 100);
    m_volumeSlider->setValue(50);
    m_volumeSlider->setMaximumWidth(80);
    connect(m_volumeSlider, &QSlider::valueChanged, this, &LessonViewer::onVolumeChanged);
    controlsLayout->addWidget(m_volumeSlider);

    videoLayout->addWidget(videoControls);
    m_contentStack->addWidget(m_videoWidget);

    mainLayout->addWidget(m_contentStack, 1);

    // Reading progress bar
    m_readingProgress = new QProgressBar(this);
    m_readingProgress->setRange(0, 100);
    m_readingProgress->setValue(0);
    m_readingProgress->setTextVisible(false);
    m_readingProgress->setMaximumHeight(3);
    m_readingProgress->setStyleSheet(
        "QProgressBar { border: none; background-color: #333; }"
        "QProgressBar::chunk { background-color: #0d7377; }"
        );
    mainLayout->addWidget(m_readingProgress);

    // Block navigation buttons
    QWidget* navWidget = new QWidget(this);
    QHBoxLayout* navLayout = new QHBoxLayout(navWidget);
    navLayout->setContentsMargins(0, 0, 0, 0);
    navLayout->addStretch();

    m_prevBlockButton = new QPushButton("← Previous", this);
    m_prevBlockButton->setEnabled(false);
    connect(m_prevBlockButton, &QPushButton::clicked, this, &LessonViewer::onPreviousBlock);
    navLayout->addWidget(m_prevBlockButton);

    m_nextBlockButton = new QPushButton("Next →", this);
    m_nextBlockButton->setEnabled(false);
    connect(m_nextBlockButton, &QPushButton::clicked, this, &LessonViewer::onNextBlock);
    navLayout->addWidget(m_nextBlockButton);

    mainLayout->addWidget(navWidget);

    // Timer for reading progress
    QTimer* progressTimer = new QTimer(this);
    connect(progressTimer, &QTimer::timeout, [this]() {
        if (m_textViewer->isVisible()) {
            QScrollBar* scrollBar = m_textViewer->verticalScrollBar();
            int value = scrollBar->value();
            int max = scrollBar->maximum();
            if (max > 0) {
                int progress = (value * 100) / max;
                m_readingProgress->setValue(progress);
            }
        }
    });
    progressTimer->start(READING_PROGRESS_UPDATE_MS);
}

void LessonViewer::setupMediaPlayer()
{
    m_mediaPlayer = new QMediaPlayer(this);
    m_audioOutput = new QAudioOutput(this);
    m_mediaPlayer->setAudioOutput(m_audioOutput);

    if (m_videoDisplay) {
        m_mediaPlayer->setVideoOutput(m_videoDisplay);
    }

    // Connect signals
    connect(m_mediaPlayer, &QMediaPlayer::positionChanged, this, &LessonViewer::onVideoPositionChanged);
    connect(m_mediaPlayer, &QMediaPlayer::durationChanged, this, &LessonViewer::onVideoDurationChanged);
    connect(m_mediaPlayer, &QMediaPlayer::mediaStatusChanged, this, &LessonViewer::onMediaStatusChanged);

    // Initialize volume
    if (m_audioOutput) {
        m_audioOutput->setVolume(0.5); // 50% volume
    }
}

void LessonViewer::setLesson(const Lesson& lesson)
{
    m_currentLesson = lesson;
    m_contentBlocks = lesson.contentBlocks;

    m_titleLabel->setText(lesson.title);
    m_descriptionLabel->setText(lesson.description);

    if (lesson.estimatedMinutes > 0) {
        m_estimatedTimeLabel->setText(QString("⏱️ %1 min").arg(lesson.estimatedMinutes));
    } else {
        m_estimatedTimeLabel->clear();
    }

    updateContentBlocks();

    if (!m_contentBlocks.isEmpty()) {
        showContentBlock(0);
    }
}

void LessonViewer::updateContentBlocks()
{
    // Clear existing blocks (keep first two: text and video)
    while (m_contentStack->count() > 2) {
        QWidget* widget = m_contentStack->widget(2);
        m_contentStack->removeWidget(widget);
        delete widget;
    }

    // Add new blocks
    for (const auto& block : m_contentBlocks) {
        if (block.type == "text") {
            QTextEdit* textEdit = new QTextEdit(this);
            textEdit->setReadOnly(true);
            textEdit->setFrameStyle(QFrame::NoFrame);
            textEdit->setHtml(block.content);
            m_contentStack->addWidget(textEdit);
        } else if (block.type == "image") {
            QLabel* imageLabel = new QLabel(this);
            imageLabel->setAlignment(Qt::AlignCenter);
            if (!block.assetUrl.isEmpty()) {
                imageLabel->setText("[Image: " + block.title + "]");
            } else {
                imageLabel->setText(block.content);
            }
            QScrollArea* scrollArea = new QScrollArea(this);
            scrollArea->setWidget(imageLabel);
            scrollArea->setWidgetResizable(true);
            scrollArea->setFrameStyle(QFrame::NoFrame);
            m_contentStack->addWidget(scrollArea);
        } else if (block.type == "code") {
            QTextEdit* codeEdit = new QTextEdit(this);
            codeEdit->setReadOnly(true);
            codeEdit->setFrameStyle(QFrame::NoFrame);
            codeEdit->setFontFamily("Courier New");
            codeEdit->setText(block.content);
            m_contentStack->addWidget(codeEdit);
        } else if (block.type == "quiz") {
            QLabel* quizLabel = new QLabel("Quiz: " + block.title, this);
            quizLabel->setAlignment(Qt::AlignCenter);
            m_contentStack->addWidget(quizLabel);
        }
    }
}

void LessonViewer::showContentBlock(int index)
{
    if (index < 0 || index >= m_contentBlocks.size()) return;

    m_currentBlockIndex = index;
    m_contentStack->setCurrentIndex(index + 2); // +2 for text and video viewers

    updateNavigationButtons();

    // Handle video block
    if (m_contentBlocks[index].type == "video") {
        QString videoUrl = m_contentBlocks[index].assetUrl;
        if (!videoUrl.isEmpty() && m_mediaPlayer) {
            m_mediaPlayer->setSource(QUrl(videoUrl));
            m_contentStack->setCurrentWidget(m_videoWidget);
        }
    }
}

void LessonViewer::updateNavigationButtons()
{
    m_prevBlockButton->setEnabled(m_currentBlockIndex > 0);
    m_nextBlockButton->setEnabled(m_currentBlockIndex < m_contentBlocks.size() - 1);
}

void LessonViewer::onPreviousBlock()
{
    if (m_currentBlockIndex > 0) {
        showContentBlock(m_currentBlockIndex - 1);
    }
}

void LessonViewer::onNextBlock()
{
    if (m_currentBlockIndex < m_contentBlocks.size() - 1) {
        showContentBlock(m_currentBlockIndex + 1);
    }
}

void LessonViewer::onBookmarkClicked()
{
    m_isBookmarked = !m_isBookmarked;
    m_bookmarkButton->setChecked(m_isBookmarked);
    emit bookmarkToggled(m_isBookmarked);
}

void LessonViewer::onNoteClicked()
{
    emit noteAdded("Sample note");
}

void LessonViewer::onFontSizeChanged(int index)
{
    int sizes[] = {10, 12, 14, 16};
    int size = sizes[index];

    QFont font = m_textViewer->font();
    font.setPointSize(size);
    m_textViewer->setFont(font);
}

void LessonViewer::onVideoPositionChanged(qint64 position)
{
    if (!m_videoSlider->isSliderDown()) {
        m_videoSlider->setValue(static_cast<int>(position));
    }

    int seconds = static_cast<int>(position / 1000);
    int minutes = seconds / 60;
    seconds %= 60;

    int totalSeconds = static_cast<int>(m_mediaPlayer->duration() / 1000);
    int totalMinutes = totalSeconds / 60;
    totalSeconds %= 60;

    m_timeLabel->setText(QString("%1:%2 / %3:%4")
                             .arg(minutes, 2, 10, QChar('0'))
                             .arg(seconds, 2, 10, QChar('0'))
                             .arg(totalMinutes, 2, 10, QChar('0'))
                             .arg(totalSeconds, 2, 10, QChar('0')));

    emit videoPositionChanged(static_cast<int>(position));
}

void LessonViewer::onVideoDurationChanged(qint64 duration)
{
    m_videoSlider->setRange(0, static_cast<int>(duration));
}

void LessonViewer::onPlayPause()
{
    if (!m_mediaPlayer) return;

    if (m_mediaPlayer->playbackState() == QMediaPlayer::PlayingState) {
        m_mediaPlayer->pause();
        m_playPauseButton->setIcon(QIcon(":/icons/play.svg"));
    } else {
        m_mediaPlayer->play();
        m_playPauseButton->setIcon(QIcon(":/icons/pause.svg"));
    }
}

void LessonViewer::onMediaStatusChanged(QMediaPlayer::MediaStatus status)
{
    if (status == QMediaPlayer::EndOfMedia) {
        m_playPauseButton->setIcon(QIcon(":/icons/play.svg"));
        m_videoSlider->setValue(0);
    }
}

void LessonViewer::onVolumeChanged(int volume)
{
    if (m_audioOutput) {
        m_audioOutput->setVolume(volume / 100.0);
        m_lastVolume = volume;
    }
}

void LessonViewer::onMuteToggled()
{
    if (!m_audioOutput) return;

    m_isMuted = !m_isMuted;
    if (m_isMuted) {
        m_lastVolume = m_volumeSlider->value();
        m_audioOutput->setMuted(true);
        m_muteButton->setIcon(QIcon(":/icons/muted.svg"));
        m_volumeSlider->setEnabled(false);
    } else {
        m_audioOutput->setMuted(false);
        m_muteButton->setIcon(QIcon(":/icons/unmuted.svg"));
        m_volumeSlider->setEnabled(true);
        m_volumeSlider->setValue(m_lastVolume);
    }
}

void LessonViewer::clear()
{
    m_titleLabel->clear();
    m_descriptionLabel->clear();
    m_estimatedTimeLabel->clear();
    m_textViewer->clear();
    m_currentLesson = Lesson();
    m_contentBlocks.clear();
    m_currentBlockIndex = -1;
    m_readingProgress->setValue(0);
}

int LessonViewer::getCurrentPosition() const
{
    if (m_videoWidget->isVisible() && m_mediaPlayer) {
        return static_cast<int>(m_mediaPlayer->position());
    } else if (m_textViewer->isVisible()) {
        return m_textViewer->verticalScrollBar()->value();
    }
    return 0;
}
