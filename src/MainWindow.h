#pragma once
#include <QMainWindow>
#include <QStackedWidget>
#include <QLabel>
#include <QPushButton>
#include <QProgressBar>
#include <QListWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QScrollArea>
#include "DataLoader.h"
#include "QuizManager.h"
#include "StatisticsManager.h"

#include <QPainter>

class BackgroundWidget : public QWidget {
public:
    BackgroundWidget(const QString& imagePath, QWidget* parent = nullptr)
        : QWidget(parent) { background.load(imagePath); }
protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        if (!background.isNull()) {
            QPixmap scaled = background.scaled(size(), Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
            p.drawPixmap((width()-scaled.width())/2, (height()-scaled.height())/2, scaled);
            p.fillRect(rect(), QColor(18, 18, 31, 70));
        } else {
            p.fillRect(rect(), QColor(18, 18, 31));
        }
    }
private:
    QPixmap background;
};

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

private slots:
    void showHome();
    void showTicketSelect();
    void showExam();
    void showStatistics();
    void startTicket(int ticketNumber);
    void startExam();
    void onQuestionChanged(int index);
    void onAnswerChecked(bool correct, int correctIndex);
    void onTimerTick(int secondsLeft);
    void onQuizFinished(AttemptResult result);
    void onAnswerButtonClicked(int index);
    void onNextClicked();

private:
    // Данные
    DataLoader* dataLoader;
    QuizManager* quizManager;
    StatisticsManager* statsManager;
    QString sessionPath;

    // Экраны
    QStackedWidget* stack;
    QWidget* homeScreen;
    QWidget* ticketSelectScreen;
    QWidget* quizScreen;
    QWidget* resultScreen;
    QWidget* statsScreen;

    // Элементы главного экрана
    QWidget* buildHomeScreen();
    QWidget* buildTicketSelectScreen();
    QWidget* buildQuizScreen();
    QWidget* buildResultScreen();
    QWidget* buildStatsScreen();

    // Элементы экрана теста
    QLabel* questionLabel;
    QLabel* categoryLabel;
    QLabel* timerLabel;
    QLabel* scoreLabel;
    QLabel* counterLabel;
    QLabel* explanationLabel;
    QLabel* imageLabel;
    QProgressBar* progressBar;
    QPushButton* answerButtons[4];
    QPushButton* nextButton;

    // Элементы экрана результата
    QLabel* resultTitleLabel;
    QLabel* resultCorrectLabel;
    QLabel* resultWrongLabel;
    QLabel* resultPercentLabel;
    QLabel* resultBestLabel;

    // Экран выбора билетов
    QGridLayout* ticketsGrid;

    void updateTicketButtons();
    void resetAnswerButtons();
    void updateQuizScreen(int index);

    QString formatTime(int seconds);
    QString getStyleSheet();
};