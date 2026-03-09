#ifndef LESSONVIEWER_H
#define LESSONVIEWER_H

#include <QWidget>
#include <QLabel>
#include <QTextEdit>
#include <QPushButton>
#include <QStackedWidget>
#include <QProgressBar>
#include <QSlider>
#include <QComboBox>
#include <QScrollBar>
#include <QMediaPlayer>
#include <QVideoWidget>
#include <QAudioOutput>
#include "models/curriculum/Lesson.h"

class LessonViewer : public QWidget
{
    Q_OBJECT

public:
    explicit LessonViewer(QWidget* parent = nullptr);
    ~LessonViewer();

    void setLesson(const Lesson& lesson);
    void clear();
    int getCurrentPosition() const;

signals:
    void bookmarkToggled(bool bookmarked);
    void noteAdded(const QString& note);
    void videoPositionChanged(int position);

private slots:
    void onBookmarkClicked();
    void onNoteClicked();
    void onFontSizeChanged(int size);
    void onVideoPositionChanged(qint64 position);
    void onVideoDurationChanged(qint64 duration);
    void onPlayPause();
    void onMediaStatusChanged(QMediaPlayer::MediaStatus status);
    void onPreviousBlock();
    void onNextBlock();
    void onVolumeChanged(int volume);
    void onMuteToggled();

private:
    void setupUI();
    void setupMediaPlayer();
    void updateContentBlocks();
    void showContentBlock(int index);
    void updateNavigationButtons();

    // UI Components
    QLabel* m_titleLabel;
    QLabel* m_descriptionLabel;
    QLabel* m_estimatedTimeLabel;
    QPushButton* m_bookmarkButton;
    QPushButton* m_noteButton;
    QComboBox* m_fontSizeCombo;
    QProgressBar* m_readingProgress;

    // Content area
    QStackedWidget* m_contentStack;
    QTextEdit* m_textViewer;
    QWidget* m_videoWidget;
    QMediaPlayer* m_mediaPlayer;
    QAudioOutput* m_audioOutput;
    QVideoWidget* m_videoDisplay;
    QSlider* m_videoSlider;
    QSlider* m_volumeSlider;
    QPushButton* m_muteButton;
    QLabel* m_timeLabel;
    QPushButton* m_playPauseButton;
    QPushButton* m_prevBlockButton;
    QPushButton* m_nextBlockButton;

    // Data
    Lesson m_currentLesson;
    QVector<ContentBlock> m_contentBlocks;
    int m_currentBlockIndex = -1;
    bool m_isBookmarked = false;
    bool m_isMuted = false;
    int m_lastVolume = 50;

    // Constants
    static constexpr int READING_PROGRESS_UPDATE_MS = 1000;
};

#endif // LESSONVIEWER_H
